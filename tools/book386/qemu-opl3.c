/*
 * ISA OPL3 adapter for the local Book386 QEMU build.
 * SPDX-License-Identifier: MIT
 */
#include "qemu/osdep.h"
#include "qapi/error.h"
#include "qemu/audio.h"
#include "qemu/module.h"
#include "qemu/timer.h"
#include "hw/isa/isa.h"
#include "hw/qdev-properties.h"
#include "qom/object.h"
#include "book386-nuked/opl3.h"

#define TYPE_BOOK386_OPL3 "book386-opl3"
#define OPL3_IO_BASE 0x388
#define OPL3_RATE 44100
#define OPL3_FRAMES 256
#define OPL3_FRAME_SIZE (2 * sizeof(int16_t))

OBJECT_DECLARE_SIMPLE_TYPE(Book386OPL3State, BOOK386_OPL3)

struct Book386OPL3State {
    ISADevice parent_obj;
    MemoryRegion io;
    AudioBackend *audio_be;
    SWVoiceOut *voice;
    opl3_chip chip;
    uint8_t address[2];
    uint8_t timer_value[2];
    uint8_t timer_control;
    uint8_t timer_status;
    int64_t timer_deadline[2];
    int16_t samples[OPL3_FRAMES * 2];
    size_t pending;
    size_t consumed;
    bool audio_active;
};

static int64_t opl3_period(Book386OPL3State *s, int timer)
{
    return (256 - s->timer_value[timer]) * (timer ? 320000 : 80000);
}

static void opl3_update_timers(Book386OPL3State *s, int64_t now)
{
    for (int timer = 0; timer < 2; timer++) {
        if ((s->timer_control & (1 << timer)) && now >= s->timer_deadline[timer]) {
            int64_t period = opl3_period(s, timer);
            int mask = 0x40 >> timer;

            if (!(s->timer_control & mask)) {
                s->timer_status |= mask;
            }
            s->timer_deadline[timer] = now + period -
                                      (now - s->timer_deadline[timer]) % period;
        }
    }
}

static uint64_t opl3_read(void *opaque, hwaddr offset, unsigned size)
{
    Book386OPL3State *s = opaque;

    if (offset != 0) {
        return 0xff;
    }
    opl3_update_timers(s, qemu_clock_get_ns(QEMU_CLOCK_VIRTUAL));
    return s->timer_status ? s->timer_status | 0x80 : 0;
}

static void opl3_timer_control(Book386OPL3State *s, uint8_t value)
{
    int64_t now = qemu_clock_get_ns(QEMU_CLOCK_VIRTUAL);
    uint8_t started = value & ~s->timer_control;

    opl3_update_timers(s, now);
    if (value & 0x80) {
        s->timer_status = 0;
        return;
    }
    s->timer_control = value & 0x63;
    s->timer_status &= ~s->timer_control;
    for (int timer = 0; timer < 2; timer++) {
        if (started & (1 << timer)) {
            s->timer_deadline[timer] = now + opl3_period(s, timer);
        }
    }
}

static void opl3_write(void *opaque, hwaddr offset, uint64_t value, unsigned size)
{
    Book386OPL3State *s = opaque;
    unsigned bank = offset >> 1;
    unsigned reg = (bank << 8) | s->address[bank];

    if (!(offset & 1)) {
        s->address[bank] = value;
    } else if (reg == 2 || reg == 3) {
        s->timer_value[reg - 2] = value;
    } else if (reg == 4) {
        opl3_timer_control(s, value);
    } else {
        OPL3_WriteRegBuffered(&s->chip, reg, value);
        if (!s->audio_active) {
            s->audio_active = true;
            AUD_set_active_out(s->voice, 1);
        }
    }
}

static const MemoryRegionOps opl3_io_ops = {
    .read = opl3_read,
    .write = opl3_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid.min_access_size = 1,
    .valid.max_access_size = 1,
    .impl.min_access_size = 1,
    .impl.max_access_size = 1,
};

static void opl3_audio(void *opaque, int free_bytes)
{
    Book386OPL3State *s = opaque;
    size_t available = free_bytes > 0 ? free_bytes / OPL3_FRAME_SIZE * OPL3_FRAME_SIZE : 0;

    while (available) {
        size_t written;

        if (!s->pending) {
            s->pending = MIN(available, sizeof(s->samples));
            s->consumed = 0;
            OPL3_GenerateStream(&s->chip, s->samples, s->pending / OPL3_FRAME_SIZE);
        }
        written = AUD_write(s->voice, (uint8_t *)s->samples + s->consumed,
                            MIN(available, s->pending));

        if (!written) {
            return;
        }
        s->consumed += written;
        s->pending -= written;
        available -= written;
    }
}

static void opl3_reset(DeviceState *dev)
{
    Book386OPL3State *s = BOOK386_OPL3(dev);

    AUD_set_active_out(s->voice, 0);
    s->audio_active = false;
    s->pending = 0;
    s->address[0] = s->address[1] = 0;
    s->timer_value[0] = s->timer_value[1] = 0;
    s->timer_control = s->timer_status = 0;
    OPL3_Reset(&s->chip, OPL3_RATE);
}

static void opl3_realize(DeviceState *dev, Error **errp)
{
    Book386OPL3State *s = BOOK386_OPL3(dev);
    struct audsettings settings = {
        .freq = OPL3_RATE, .nchannels = 2,
        .fmt = AUDIO_FORMAT_S16, .endianness = HOST_BIG_ENDIAN,
    };

    if (!AUD_backend_check(&s->audio_be, errp)) {
        return;
    }
    s->voice = AUD_open_out(s->audio_be, NULL, TYPE_BOOK386_OPL3, s, opl3_audio, &settings);
    if (!s->voice) {
        error_setg(errp, "could not open the Book386 OPL3 audio output");
        return;
    }
    opl3_reset(dev);
    memory_region_init_io(&s->io, OBJECT(s), &opl3_io_ops, s, TYPE_BOOK386_OPL3, 4);
    isa_register_ioport(ISA_DEVICE(dev), &s->io, OPL3_IO_BASE);
}

static void opl3_unrealize(DeviceState *dev)
{
    Book386OPL3State *s = BOOK386_OPL3(dev);

    memory_region_del_subregion(isa_address_space_io(ISA_DEVICE(dev)), &s->io);
    AUD_close_out(s->audio_be, s->voice);
}

static const Property opl3_properties[] = {
    DEFINE_AUDIO_PROPERTIES(Book386OPL3State, audio_be),
};

static void opl3_class_init(ObjectClass *klass, const void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);

    dc->realize = opl3_realize;
    dc->unrealize = opl3_unrealize;
    dc->desc = "Yamaha YMF262 (OPL3) for Book386";
    set_bit(DEVICE_CATEGORY_SOUND, dc->categories);
    device_class_set_props(dc, opl3_properties);
    device_class_set_legacy_reset(dc, opl3_reset);
}

static const TypeInfo opl3_info = {
    .name = TYPE_BOOK386_OPL3,
    .parent = TYPE_ISA_DEVICE,
    .instance_size = sizeof(Book386OPL3State),
    .class_init = opl3_class_init,
};

static void opl3_register_types(void)
{
    type_register_static(&opl3_info);
}

type_init(opl3_register_types);
