/*
 * Realtek RTL8019AS ISA Plug and Play Ethernet for the Book386.
 * The packet engine is shared with QEMU's NE2000.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "qemu/osdep.h"
#include "hw/irq.h"
#include "hw/isa/isa.h"
#include "migration/vmstate.h"
#include "qapi/error.h"
#include "qemu/module.h"
#include "ne2000.h"

#define TYPE_RTL8019AS "rtl8019as"
OBJECT_DECLARE_SIMPLE_TYPE(RTL8019State, RTL8019AS)

#define PNP_ADDRESS 0x279
#define PNP_WRITE   0xa79
#define PNP_IRQS    0x9e38  /* IRQ 3, 4, 5, 9, 10, 11, 12, 15 */

enum PnpState {
    WAIT_FOR_KEY, SLEEP, ISOLATION, CONFIG,
};

struct RTL8019State {
    ISADevice parent_obj;
    NE2000State nic;
    MemoryRegion address_io, write_io, read_io;
    uint8_t key_pos, key;
    bool realtek_key;
    uint8_t state, index, csn, ldn;
    uint8_t serial_pos, resource_pos;
    uint16_t read_port, iobase;
    uint8_t irq, irq_type, active;
    uint8_t serial[9];
    uint8_t resource[28];
};

static bool card_present;

static uint8_t pnp_lfsr(uint8_t value, unsigned bit)
{
    return (value >> 1) | (((value ^ (value >> 1) ^ bit) & 1) << 7);
}

static void rtl8019_resources(RTL8019State *s)
{
    static const uint8_t resource[] = {
        0x0a, 0x10, 0x10,                         /* PnP version */
        0x15, 0x4a, 0x8c, 0x80, 0x19, 0x00,       /* Logical device RTK8019 */
        0x1c, 0x41, 0xd0, 0x80, 0xd6,             /* Compatible ID PNP80D6 */
        0x47, 0x01, 0x20, 0x02, 0x80, 0x03, 0x20, 0x20, /* I/O range */
        0x23, PNP_IRQS & 0xff, PNP_IRQS >> 8, 0x01,     /* Edge-triggered IRQ */
        0x79,                                      /* End tag */
    };
    uint8_t checksum = 0x6a;

    QEMU_BUILD_BUG_ON(sizeof(resource) + 1 != sizeof(s->resource));
    s->serial[0] = 0x4a; /* RTK8019, followed by four MAC-derived bytes */
    s->serial[1] = 0x8c;
    s->serial[2] = 0x80;
    s->serial[3] = 0x19;
    memcpy(s->serial + 4, s->nic.c.macaddr.a + 2, 4);
    for (unsigned i = 0; i < 64; i++) {
        checksum = pnp_lfsr(checksum, (s->serial[i / 8] >> (i % 8)) & 1);
    }
    s->serial[8] = checksum;
    memcpy(s->resource, resource, sizeof(resource));
    checksum = 0;
    for (unsigned i = 0; i < sizeof(resource); i++) {
        checksum -= resource[i];
    }
    s->resource[sizeof(resource)] = checksum;
}

static void rtl8019_map(RTL8019State *s)
{
    ISADevice *isa = ISA_DEVICE(s);
    unsigned irq = s->irq == 2 ? 9 : s->irq;
    bool enabled = s->active && (PNP_IRQS & (1U << irq)) &&
                   s->iobase >= 0x220 && s->iobase <= 0x380 &&
                   !(s->iobase & 0x1f);
    static const uint8_t config_irqs[] = {9, 3, 4, 5, 10, 11, 12, 15};

    memory_region_transaction_begin();
    memory_region_set_enabled(&s->nic.io, enabled);
    if (enabled) {
        memory_region_set_address(&s->nic.io, s->iobase);
    }
    memory_region_set_enabled(&s->read_io, s->read_port != 0);
    if (s->read_port) {
        memory_region_set_address(&s->read_io, s->read_port);
    }
    memory_region_transaction_commit();

    qemu_irq line = enabled ? isa_get_irq(isa, irq) : NULL;
    if (line != s->nic.irq) {
        qemu_irq_lower(s->nic.irq);
        s->nic.irq = line;
    }
    qemu_set_irq(line, !!(s->nic.isr & s->nic.imr & 0x7f));
    for (unsigned i = 0; i < ARRAY_SIZE(config_irqs); i++) {
        if (config_irqs[i] == irq) {
            s->nic.rtl8019_config1 = i << 4;
            break;
        }
    }
}

static void rtl8019_reset_resources(RTL8019State *s)
{
    s->active = 0;
    s->iobase = 0x300;
    s->irq = 10;
    s->irq_type = 2; /* High-true edge triggered */
    s->ldn = 0;
    rtl8019_map(s);
}

static void rtl8019_reset_key(RTL8019State *s)
{
    s->state = WAIT_FOR_KEY;
    s->key_pos = 0;
    s->key = 0x6a;
    s->realtek_key = false;
}

static void rtl8019_reset(DeviceState *dev)
{
    RTL8019State *s = RTL8019AS(dev);

    rtl8019_reset_key(s);
    s->index = s->csn = s->serial_pos = s->resource_pos = 0;
    s->read_port = 0;
    rtl8019_reset_resources(s);
    ne2000_reset(&s->nic);
}

static void pnp_address_write(void *opaque, hwaddr addr, uint64_t value,
                              unsigned size)
{
    static const uint8_t realtek_key[] = {
        0xda, 0x6d, 0x36, 0x1b, 0x8d, 0x46, 0x23, 0x91,
        0x48, 0xa4, 0xd2, 0x69, 0x34, 0x9a, 0x4d, 0x26,
        0x13, 0x89, 0x44, 0xa2, 0x51, 0x28, 0x94, 0xca,
        0x65, 0x32, 0x19, 0x0c, 0x86, 0x43, 0xa1, 0x50,
    };
    RTL8019State *s = opaque;

    if (s->state != WAIT_FOR_KEY) {
        s->index = value;
        return;
    }
    if (!s->key_pos) {
        s->realtek_key = value == realtek_key[0];
    }
    if (value == (s->realtek_key ? realtek_key[s->key_pos] : s->key)) {
        s->key = pnp_lfsr(s->key, 0);
        if (++s->key_pos == ARRAY_SIZE(realtek_key)) {
            s->state = SLEEP;
        }
    } else {
        rtl8019_reset_key(s);
    }
}

static void pnp_data_write(void *opaque, hwaddr addr, uint64_t value,
                           unsigned size)
{
    RTL8019State *s = opaque;

    if (s->state == WAIT_FOR_KEY) {
        return;
    }
    switch (s->index) {
    case 0x00: /* Set READ_DATA address */
        if (s->state == ISOLATION || s->state == CONFIG) {
            unsigned port = (value << 2) | 3;
            s->read_port = port >= 0x203 && port <= 0x3ff ? port : 0;
            rtl8019_map(s);
        }
        return;
    case 0x02: /* Configuration control */
        if (value & 1) {
            rtl8019_reset_resources(s);
        }
        if (value & 2) {
            rtl8019_reset_key(s);
        }
        if (value & 4) {
            s->csn = 0;
        }
        return;
    case 0x03: /* Wake[CSN] */
        s->state = value != s->csn ? SLEEP : value ? CONFIG : ISOLATION;
        s->serial_pos = s->resource_pos = 0;
        return;
    case 0x06: /* Assign card select number */
        if (s->state == ISOLATION) {
            s->csn = value;
            s->state = CONFIG;
        }
        return;
    case 0x07:
        if (s->state == CONFIG) {
            s->ldn = value;
        }
        return;
    }
    if (s->state != CONFIG || s->ldn != 0) {
        return;
    }
    switch (s->index) {
    case 0x30: s->active = value & 1; break;
    case 0x60: s->iobase = (s->iobase & 0xff) | (value << 8); break;
    case 0x61: s->iobase = (s->iobase & 0xff00) | value; break;
    case 0x70: s->irq = value & 15; break;
    case 0x71: s->irq_type = value & 3; return;
    default: return;
    }
    rtl8019_map(s);
}

static uint64_t pnp_data_read(void *opaque, hwaddr addr, unsigned size)
{
    RTL8019State *s = opaque;

    if (s->state == ISOLATION && s->index == 1) {
        unsigned pos = s->serial_pos;
        if (pos < 16 * sizeof(s->serial)) {
            s->serial_pos++;
            if (s->serial[pos / 16] & (1 << ((pos / 2) % 8))) {
                return pos % 2 ? 0xaa : 0x55;
            }
            return 0;
        }
    }
    if (s->state != CONFIG) {
        return 0xff;
    }
    switch (s->index) {
    case 0x04: /* Resource stream begins with the serial identifier. */
        if (s->resource_pos < sizeof(s->serial)) {
            return s->serial[s->resource_pos++];
        }
        if (s->resource_pos < sizeof(s->serial) + sizeof(s->resource)) {
            return s->resource[s->resource_pos++ - sizeof(s->serial)];
        }
        return 0xff;
    case 0x05: return s->resource_pos < sizeof(s->serial) + sizeof(s->resource);
    case 0x06: return s->csn;
    case 0x07: return s->ldn;
    }
    if (s->ldn != 0) {
        return 0xff;
    }
    switch (s->index) {
    case 0x30: return s->active;
    case 0x31: return 0; /* I/O range check disabled */
    case 0x60: return s->iobase >> 8;
    case 0x61: return s->iobase & 0xff;
    case 0x70: return s->irq;
    case 0x71: return s->irq_type;
    default: return 0xff;
    }
}

static const MemoryRegionOps pnp_address_ops = {
    .write = pnp_address_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 1, .max_access_size = 1 },
};

static const MemoryRegionOps pnp_write_ops = {
    .write = pnp_data_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 1, .max_access_size = 1 },
};

static const MemoryRegionOps pnp_read_ops = {
    .read = pnp_data_read,
    .endianness = DEVICE_LITTLE_ENDIAN,
    .valid = { .min_access_size = 1, .max_access_size = 1 },
};

static ssize_t rtl8019_receive(NetClientState *nc, const uint8_t *buf,
                               size_t size)
{
    NE2000State *nic = qemu_get_nic_opaque(nc);

    return nic->irq ? ne2000_receive(nc, buf, size) : size;
}

static NetClientInfo rtl8019_net_info = {
    .type = NET_CLIENT_DRIVER_NIC,
    .size = sizeof(NICState),
    .receive = rtl8019_receive,
};

static void rtl8019_realize(DeviceState *dev, Error **errp)
{
    RTL8019State *s = RTL8019AS(dev);
    ISADevice *isa = ISA_DEVICE(dev);
    MemoryRegion *io = isa_address_space_io(isa);

    if (card_present) {
        error_setg(errp, "Only one RTL8019AS ISA Plug and Play card is supported");
        return;
    }
    card_present = true;
    s->nic.rtl8019 = true;
    ne2000_setup_io(&s->nic, dev, 0x20);
    memory_region_init_io(&s->address_io, OBJECT(dev), &pnp_address_ops, s,
                          "rtl8019as-pnp-address", 1);
    memory_region_init_io(&s->write_io, OBJECT(dev), &pnp_write_ops, s,
                          "rtl8019as-pnp-write", 1);
    memory_region_init_io(&s->read_io, OBJECT(dev), &pnp_read_ops, s,
                          "rtl8019as-pnp-read", 1);
    isa_register_ioport(isa, &s->address_io, PNP_ADDRESS);
    isa_register_ioport(isa, &s->write_io, PNP_WRITE);
    memory_region_set_enabled(&s->nic.io, false);
    memory_region_set_enabled(&s->read_io, false);
    memory_region_add_subregion_overlap(io, 0, &s->nic.io, -2);
    memory_region_add_subregion_overlap(io, 0, &s->read_io, -1);

    qemu_macaddr_default_if_unset(&s->nic.c.macaddr);
    rtl8019_resources(s);
    rtl8019_reset(dev);
    s->nic.nic = qemu_new_nic(&rtl8019_net_info, &s->nic.c, TYPE_RTL8019AS,
                             dev->id, &dev->mem_reentrancy_guard, &s->nic);
    qemu_format_nic_info_str(qemu_get_queue(s->nic.nic), s->nic.c.macaddr.a);
}

static int rtl8019_post_load(void *opaque, int version_id)
{
    RTL8019State *s = opaque;

    if (s->irq > 15 || s->state > CONFIG ||
        (s->state == WAIT_FOR_KEY && s->key_pos >= 32) || (s->read_port &&
        (s->read_port < 0x203 || s->read_port > 0x3ff ||
         (s->read_port & 3) != 3))) {
        return -EINVAL;
    }
    rtl8019_map(s);
    return 0;
}

static const VMStateDescription vmstate_rtl8019 = {
    .name = TYPE_RTL8019AS,
    .version_id = 1,
    .minimum_version_id = 1,
    .post_load = rtl8019_post_load,
    .fields = (const VMStateField[]) {
        VMSTATE_STRUCT(nic, RTL8019State, 1, vmstate_ne2000, NE2000State),
        VMSTATE_UINT8(key_pos, RTL8019State),
        VMSTATE_UINT8(key, RTL8019State),
        VMSTATE_BOOL(realtek_key, RTL8019State),
        VMSTATE_UINT8(state, RTL8019State),
        VMSTATE_UINT8(index, RTL8019State),
        VMSTATE_UINT8(csn, RTL8019State),
        VMSTATE_UINT8(ldn, RTL8019State),
        VMSTATE_UINT8(serial_pos, RTL8019State),
        VMSTATE_UINT8(resource_pos, RTL8019State),
        VMSTATE_UINT16(read_port, RTL8019State),
        VMSTATE_UINT16(iobase, RTL8019State),
        VMSTATE_UINT8(irq, RTL8019State),
        VMSTATE_UINT8(irq_type, RTL8019State),
        VMSTATE_UINT8(active, RTL8019State),
        VMSTATE_END_OF_LIST()
    },
};

static const Property rtl8019_properties[] = {
    DEFINE_NIC_PROPERTIES(RTL8019State, nic.c),
};

static void rtl8019_class_init(ObjectClass *klass, const void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);

    dc->desc = "Realtek RTL8019AS ISA Plug and Play Ethernet";
    dc->realize = rtl8019_realize;
    dc->hotpluggable = false;
    dc->vmsd = &vmstate_rtl8019;
    device_class_set_legacy_reset(dc, rtl8019_reset);
    device_class_set_props(dc, rtl8019_properties);
    set_bit(DEVICE_CATEGORY_NETWORK, dc->categories);
}

static const TypeInfo rtl8019_type = {
    .name = TYPE_RTL8019AS,
    .parent = TYPE_ISA_DEVICE,
    .instance_size = sizeof(RTL8019State),
    .class_init = rtl8019_class_init,
};

static void rtl8019_register_types(void)
{
    type_register_static(&rtl8019_type);
}

type_init(rtl8019_register_types)
