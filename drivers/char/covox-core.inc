/* Book386 PCM queue, shared by the driver and host regression fixture. */
struct covox_stream {
	unsigned char ring[COVOX_CAPACITY];
	unsigned int head, tail, underrun, running, eof;
};
static void covox_clear(struct covox_stream *s)
{
	s->head = s->tail = s->underrun = s->running = s->eof = 0;
}
/* Monotonic positions: tail counts played samples, head counts published samples.
 * Driver caps head at INT_MAX per open (discarded bytes can be reused). */
static unsigned int covox_used(const struct covox_stream *s) { return s->head - s->tail; }
/* Single producer reserves free space, copies with IRQs enabled, then
 * publishes atomically. IRQ consumer can only reduce used during copy. */
static unsigned int covox_reserve(struct covox_stream *s, unsigned int n)
{
	if(n > COVOX_CAPACITY - covox_used(s)) n = COVOX_CAPACITY - covox_used(s);
	return n;
}
static void covox_copy(struct covox_stream *s, unsigned int head, const unsigned char *p, unsigned int n)
{
	unsigned int first;
	head &= COVOX_CAPACITY - 1;
	first = COVOX_CAPACITY - head;
	if(first > n) first = n;
	if(first) COVOX_COPY(s->ring + head, p, first);
	if(n > first) COVOX_COPY(s->ring, p + first, n - first);
}
static void covox_publish(struct covox_stream *s, unsigned int n)
{
	s->head += n;
}
static int covox_sample(struct covox_stream *s)
{
	int result;
	if(!s->running) return -1;
	if(s->head == s->tail) {
		if(!s->eof && s->underrun < 0x7fffffffU) s->underrun++;
		return 128;
	}
	result = s->ring[s->tail & (COVOX_CAPACITY - 1)];
	s->tail++;
	return result;
}
static int covox_rtc_rate(unsigned int hz)
{
	switch(hz) {
		case 2048: return 5;
		case 4096: return 4;
		case 8192: return 3;
		default: return -1;
	}
}

/* Rounded PIT divisor. High-rate modes are experimental and opt-in. */
static unsigned int covox_pit_rate(unsigned int hz)
{
 switch(hz) {
  case 2048: case 4096: case 8192: case 11025: case 16000: case 22050: case 32000: case 44100:
   return (1193182U + hz/2U)/hz;
  default: return 0;
 }
}
