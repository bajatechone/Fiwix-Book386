/* Virtual Sound Blaster 2.0 DMA/DSP and OPL3 output for the DOS monitor. */
#include <fiwix/types.h>
#include <fiwix/errno.h>
#include <fiwix/fcntl.h>
#include <fiwix/opl3.h>
#include <fiwix/oss.h>
#include <fiwix/time.h>
#include <fiwix/unistd.h>
#include "dos-audio.h"
#include "dos-midi.h"

#define SB_BASE 0x220
#define MPU_BASE 0x330

static struct {
	unsigned short offset, count;
	unsigned int position;
	unsigned char page, high, masked, auto_init;
} dma = { .masked = 1 };

static struct {
	int pcm, fm, speed, playing, repeat, paused, irq;
	unsigned int length, sent, block, next_irq, block_duration;
	int clock_started, prime;
	unsigned char command, arg[2], remaining, reset;
	unsigned char answer[2], answer_pos, answer_length;
	unsigned char fm_select[2], fm_timer[2], fm_control;
	unsigned char fm_extended, fm_routing[9];
	unsigned int fm_started[2];
} sb = { .pcm = -1, .fm = -1, .speed = 8000 };

static struct {
	unsigned char ack, uart, status, first, count;
} mpu;

static int sys(int number, int a, int b, int c)
{
	int result;
	__asm__ volatile("int $0x80" : "=a"(result)
			 : "0"(number), "b"(a), "c"(b), "d"(c) : "memory", "cc");
	return result;
}

static unsigned int micros(void)
{
	struct timeval tv;
	if(sys(SYS_gettimeofday, (int)&tv, 0, 0)) return 0;
	return (unsigned int)tv.tv_sec * 1000000U + tv.tv_usec;
}

static void pcm_stop(void)
{
	sb.playing = sb.paused = 0;
	if(sb.pcm >= 0) sys(SYS_ioctl, sb.pcm, SNDCTL_DSP_RESET, 0);
}

static void pcm_start(unsigned int count, int repeat)
{
	pcm_stop();
	if(sb.pcm == -1) {
		sb.pcm = sys(SYS_open, (int)"/dev/dsp1", O_WRONLY | O_NONBLOCK, 0);
		if(sb.pcm < 0) sb.pcm = -2;
	}
	if(sb.pcm < 0) return;

	int format = AFMT_U8, channels = 1, speed = sb.speed;
	if(sys(SYS_ioctl, sb.pcm, SNDCTL_DSP_SETFMT, (int)&format) < 0 ||
	   sys(SYS_ioctl, sb.pcm, SNDCTL_DSP_CHANNELS, (int)&channels) < 0 ||
	   sys(SYS_ioctl, sb.pcm, SNDCTL_DSP_SPEED, (int)&speed) < 0 ||
	   sys(SYS_ioctl, sb.pcm, SNDCTL_DSP_NONBLOCK, 0) < 0) return;

	sb.repeat = repeat;
	sb.length = count;
	sb.sent = 0;
	unsigned int scaled = count * 1000;
	sb.block_duration = scaled / speed * 1000 + scaled % speed * 1000 / speed;
	/* A second short block gives the OSS consumer enough lead to cover
	 * guest interrupt service and the monitor's polling interval. */
	sb.prime = repeat && sb.block_duration <= 40000;
	sb.clock_started = 0;
	sb.irq = 0;
	sb.playing = 1;
}

static void answer(unsigned int first, unsigned int second, int count)
{
	sb.answer_pos = 0;
	sb.answer_length = count;
	sb.answer[0] = first;
	sb.answer[1] = second;
}

static void dsp_command(unsigned int cmd)
{
	switch(cmd) {
	case 0x14: case 0x48: sb.remaining = 2; break;
	case 0x40: case 0xe0: sb.remaining = 1; break;
	case 0x1c: case 0x90: if(sb.block) pcm_start(sb.block, 1); break;
	case 0xd0: sb.paused = 1; break;
	case 0xd4:
		if(sb.paused && sb.clock_started) sb.next_irq = micros() + sb.block_duration;
		sb.paused = 0;
		break;
	case 0xda:
		sb.repeat = 0;
		if(sb.playing && sb.sent == sb.length) sys(SYS_ioctl, sb.pcm, SNDCTL_DSP_POST, 0);
		break;
	case 0xe1: answer(2, 1, 2); break;
	default: break;
	}
	sb.command = cmd;
}

static void dsp_write(unsigned int value)
{
	if(!sb.remaining) {
		dsp_command(value);
		return;
	}
	sb.arg[--sb.remaining] = value;
	if(sb.remaining) return;
	unsigned int length = (sb.arg[0] << 8 | sb.arg[1]) + 1;
	switch(sb.command) {
	case 0x14: pcm_start(length, 0); break;
	case 0x40:
		sb.speed = 1000000 / (256 - value);
		if(sb.speed < 8000) sb.speed = 8000;
		if(sb.speed > 48000) sb.speed = 48000;
		break;
	case 0x48: sb.block = length; break;
	case 0xe0: answer(value ^ 255, 0, 1); break;
	}
}

static int fm_status(void)
{
	if(!(sb.fm_control & 3)) return 0;
	unsigned int status = 0, now = micros();
	if((sb.fm_control & 0x41) == 1 &&
	   now - sb.fm_started[0] >= (256U - sb.fm_timer[0]) * 80)
		status |= 0x40;
	if((sb.fm_control & 0x22) == 2 &&
	   now - sb.fm_started[1] >= (256U - sb.fm_timer[1]) * 320)
		status |= 0x20;
	return status ? status | 0x80 : 0;
}

static int fm_open(void)
{
	if(sb.fm == -1) {
		sb.fm = sys(SYS_open, (int)"/dev/opl3", O_WRONLY, 0);
		if(sb.fm < 0) sb.fm = -2;
	}
	return sb.fm;
}

static void fm_register(unsigned int bank, unsigned int reg, unsigned int value)
{
	if(fm_open() >= 0) {
		unsigned char packet[] = {reg, bank, value};
		sys(SYS_write, sb.fm, (int)packet, sizeof(packet));
	}
}

static void fm_write(unsigned int port, unsigned int value)
{
	unsigned int bank = (port >> 1) & 1;
	if(!(port & 1)) {
		sb.fm_select[bank] = value;
		return;
	}
	unsigned int reg = sb.fm_select[bank];
	if(bank && reg == 5) {
		/* The host driver keeps OPL3 mode enabled. Route legacy OPL2
		 * channels to both speakers; preserve panning for OPL3 clients. */
		if(sb.fm_extended != (value & 1)) {
			sb.fm_extended = value & 1;
			for(unsigned int channel = 0; channel < 9; channel++)
				fm_register(0, 0xc0 + channel, sb.fm_routing[channel] |
					    (sb.fm_extended ? 0 : 0x30));
		}
		return;
	}
	if(!bank && reg >= 2 && reg <= 4) {
		if(reg != 4) sb.fm_timer[reg - 2] = value;
		else {
			sb.fm_control = value & 0x80 ? 0 : value;
			sb.fm_started[0] = sb.fm_started[1] = micros();
		}
		return;
	}
	if(!bank && reg >= 0xc0 && reg <= 0xc8) {
		sb.fm_routing[reg - 0xc0] = value;
		if(!sb.fm_extended) value |= 0x30;
	}
	fm_register(bank, reg, value);
}

static void mpu_data(unsigned int value)
{
	if(!mpu.uart || value >= 0xf8) return;
	if(value & 0x80) {
		mpu.count = 0;
		mpu.status = value < 0xf0 ? value : 0;
		return;
	}
	if(!mpu.status) return;
	unsigned int kind = mpu.status & 0xf0;
	if(kind == 0xc0 || kind == 0xd0) {
		dos_midi_event(mpu.status, value, 0);
	} else if(!mpu.count) {
		mpu.first = value;
		mpu.count = 1;
	} else {
		dos_midi_event(mpu.status, mpu.first, value);
		mpu.count = 0;
	}
}

int dos_audio_read(unsigned int port)
{
	switch(port) {
	case 2: case 3: {
		unsigned short value = port == 2 ? dma.offset + dma.position : dma.count - dma.position;
		if(dma.high) value >>= 8;
		dma.high ^= 1;
		return value & 255;
	}
	case 0x83: return dma.page;
	case SB_BASE: case SB_BASE + 2: case SB_BASE + 8:
	case OPL3_BASE: case OPL3_BASE + 2:
		return fm_status();
	case SB_BASE + 0x0a:
		return sb.answer_pos < sb.answer_length ? sb.answer[sb.answer_pos++] : 0xff;
	case SB_BASE + 0x0c:
		return 0; /* DSP ready to accept a byte. */
	case SB_BASE + 0x0e:
		sb.irq = 0; /* Acknowledge the 8-bit DSP interrupt. */
		return sb.answer_pos < sb.answer_length ? 0x80 : 0;
	case MPU_BASE + 1:
		return mpu.ack ? 0 : 0x80; /* Bit 7: no byte waiting. */
	case MPU_BASE:
		if(!mpu.ack) return 0xff;
		mpu.ack = 0;
		return 0xfe;
	default:
		return -1;
	}
}

void dos_audio_write(unsigned int port, unsigned int value)
{
	switch(port) {
	case 2: case 3: {
		unsigned short *word = port == 2 ? &dma.offset : &dma.count;
		*word = dma.high ? (*word & 255) | (value << 8) : (*word & 0xff00) | value;
		dma.high ^= 1;
		dma.position = 0;
		break;
	}
	case 0x0a:
		if((value & 3) == 1) dma.masked = !!(value & 4);
		break;
	case 0x0b:
		if((value & 3) == 1) dma.auto_init = !!(value & 0x10);
		break;
	case 0x0c: dma.high = 0; break;
	case 0x83: dma.page = value; break;
	case SB_BASE + 0x06:
		if(!value && sb.reset) {
			pcm_stop();
			sb.remaining = sb.irq = 0;
			answer(0xaa, 0, 1);
		}
		sb.reset = value & 1;
		break;
	case SB_BASE + 0x0c: dsp_write(value); break;
	case MPU_BASE + 1:
		if(value == 0xff || value == 0x3f) {
			mpu.ack = 1;
			mpu.uart = value == 0x3f;
			mpu.status = mpu.count = 0;
			int fd = fm_open();
			if(fd >= 0) dos_midi_begin(fd);
		}
		break;
	case MPU_BASE: mpu_data(value); break;
	case SB_BASE: case SB_BASE + 1: case SB_BASE + 2: case SB_BASE + 3:
	case SB_BASE + 8: case SB_BASE + 9:
	case OPL3_BASE: case OPL3_BASE + 1: case OPL3_BASE + 2: case OPL3_BASE + 3:
		fm_write(port, value);
		break;
	}
}

int dos_audio_service(const volatile unsigned char *memory, unsigned int size, unsigned int now)
{
	if(!sb.playing || sb.paused || dma.masked || sb.irq) return 0;
	if(sb.sent == sb.length) {
		/* Complete on the virtual DSP clock. OSS delay may retain a
		 * fractional resampler frame after all output has played. */
		if((int)(now - sb.next_irq) < 0) return 0;
		sb.next_irq += sb.block_duration;
		if((int)(now - sb.next_irq) >= 0)
			sb.next_irq = now + sb.block_duration;
		if(!sb.repeat) sb.playing = 0;
		sb.sent = 0;
		sb.irq = 1;
		return 1;
	}
	unsigned int dma_length = (unsigned int)dma.count + 1;
	if(dma.position == dma_length) return 0;
	unsigned int offset = (unsigned short)(dma.offset + dma.position);
	unsigned int address = ((unsigned int)dma.page << 16) | offset;
	unsigned int count = sb.length - sb.sent;
	if(count > dma_length - dma.position) count = dma_length - dma.position;
	if(count > 65536U - offset) count = 65536U - offset;
	if(count > 1024) count = 1024;
	if(address >= size || count > size - address) {
		pcm_stop();
		return 0;
	}
	int sent = sys(SYS_write, sb.pcm, (int)(memory + address), count);
	if(sent > 0) {
		if(!sb.clock_started) {
			sb.next_irq = now + sb.block_duration;
			sb.clock_started = 1;
		}
		sb.sent += sent;
		dma.position += sent;
		if(dma.auto_init && dma.position == dma_length) dma.position = 0;
		if(sb.sent == sb.length) {
			if(!sb.prime || !sb.repeat) sys(SYS_ioctl, sb.pcm, SNDCTL_DSP_POST, 0);
			sb.prime = 0;
		}
	} else if(sent != -EAGAIN && sent != -EINTR) {
		pcm_stop();
	}
	return 0;
}
