/*
 * Parallel-port Covox DAC for the local Book386 QEMU build.
 * SPDX-License-Identifier: MIT
 */
#include "qemu/osdep.h"
#include "hw/isa/isa.h"
#include "hw/qdev-properties.h"
#include "qapi/error.h"
#include "qemu/audio.h"
#include "qemu/host-utils.h"
#include "qemu/module.h"
#include "qemu/timer.h"

#define TYPE_BOOK386_COVOX "book386-covox"
#define COVOX_PORT 0x278
#define COVOX_RATE 44100
#define COVOX_BUFFER 8192
#define COVOX_SILENCE 128

OBJECT_DECLARE_SIMPLE_TYPE(Book386CovoxState, BOOK386_COVOX)

struct Book386CovoxState {
    ISADevice parent_obj;
    MemoryRegion io;
    AudioBackend *audio_be;
    SWVoiceOut *voice;
    uint64_t played;
    uint64_t rendered;
    uint8_t level;
    uint8_t samples[COVOX_BUFFER];
    bool active;
};

static uint64_t covox_frame(void)
{
    return muldiv64(qemu_clock_get_ns(QEMU_CLOCK_VIRTUAL),
                    COVOX_RATE, NANOSECONDS_PER_SECOND);
}

/* Hold the last parallel-port value until the next write. */
static void covox_render(Book386CovoxState *s, uint64_t until)
{
    if (until <= s->rendered) {
        return;
    }
    if (until - s->played > COVOX_BUFFER) {
        s->played = until - COVOX_BUFFER;
        s->rendered = MAX(s->rendered, s->played);
    }

    while (s->rendered < until) {
        size_t offset = s->rendered % COVOX_BUFFER;
        size_t count = MIN(until - s->rendered, COVOX_BUFFER - offset);

        memset(s->samples + offset, s->level - COVOX_SILENCE, count);
        s->rendered += count;
    }
}

static void covox_audio(void *opaque, int free_bytes)
{
    Book386CovoxState *s = opaque;

    covox_render(s, covox_frame());
    while (free_bytes > 0 && s->played < s->rendered) {
        size_t offset = s->played % COVOX_BUFFER;
        size_t count = MIN(s->rendered - s->played, COVOX_BUFFER - offset);
        size_t written = AUD_write(s->voice, s->samples + offset,
                                   MIN(count, (size_t)free_bytes));

        if (!written) {
            return;
        }
        s->played += written;
        free_bytes -= written;
    }
}

static uint64_t covox_read(void *opaque, hwaddr offset, unsigned size)
{
    Book386CovoxState *s = opaque;

    return s->level;
}

static void covox_write(void *opaque, hwaddr offset, uint64_t value, unsigned size)
{
    Book386CovoxState *s = opaque;
    uint64_t frame = covox_frame();

    if (!s->active) {
        s->played = s->rendered = frame;
        s->active = true;
        AUD_set_active_out(s->voice, 1);
    }
    covox_render(s, frame);
    s->level = value;
}

static const MemoryRegionOps covox_io_ops = {
    .read = covox_read,
    .write = covox_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid.min_access_size = 1,
    .valid.max_access_size = 1,
    .impl.min_access_size = 1,
    .impl.max_access_size = 1,
};

static void covox_reset(DeviceState *dev)
{
    Book386CovoxState *s = BOOK386_COVOX(dev);

    AUD_set_active_out(s->voice, 0);
    s->active = false;
    s->level = COVOX_SILENCE;
}

static void covox_realize(DeviceState *dev, Error **errp)
{
    Book386CovoxState *s = BOOK386_COVOX(dev);
    struct audsettings settings = {
        .freq = COVOX_RATE, .nchannels = 1,
        .fmt = AUDIO_FORMAT_S8, .endianness = HOST_BIG_ENDIAN,
    };

    if (!AUD_backend_check(&s->audio_be, errp)) {
        return;
    }
    s->voice = AUD_open_out(s->audio_be, NULL, TYPE_BOOK386_COVOX, s,
                            covox_audio, &settings);
    if (!s->voice) {
        error_setg(errp, "could not open the Book386 Covox audio output");
        return;
    }
    covox_reset(dev);
    memory_region_init_io(&s->io, OBJECT(s), &covox_io_ops, s, TYPE_BOOK386_COVOX, 1);
    isa_register_ioport(ISA_DEVICE(dev), &s->io, COVOX_PORT);
}

static void covox_unrealize(DeviceState *dev)
{
    Book386CovoxState *s = BOOK386_COVOX(dev);

    memory_region_del_subregion(isa_address_space_io(ISA_DEVICE(dev)), &s->io);
    AUD_close_out(s->audio_be, s->voice);
}

static const Property covox_properties[] = {
    DEFINE_AUDIO_PROPERTIES(Book386CovoxState, audio_be),
};

static void covox_class_init(ObjectClass *klass, const void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);

    dc->realize = covox_realize;
    dc->unrealize = covox_unrealize;
    dc->desc = "Covox parallel-port DAC for Book386";
    set_bit(DEVICE_CATEGORY_SOUND, dc->categories);
    device_class_set_props(dc, covox_properties);
    device_class_set_legacy_reset(dc, covox_reset);
}

static const TypeInfo covox_info = {
    .name = TYPE_BOOK386_COVOX,
    .parent = TYPE_ISA_DEVICE,
    .instance_size = sizeof(Book386CovoxState),
    .class_init = covox_class_init,
};

static void covox_register_types(void)
{
    type_register_static(&covox_info);
}

type_init(covox_register_types);
