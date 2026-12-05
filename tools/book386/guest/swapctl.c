/* Toggle the requested swap store. Keep the old scratch-device default. */
static int sys(int n, int a, int b, int c)
{
    int r;
    __asm__ volatile("int $0x80" : "=a"(r) : "0"(n), "b"(a), "c"(b), "d"(c) : "memory");
    return r;
}

static void say(const char *s)
{
    int n = 0;
    while(s[n]) n++;
    sys(4, 1, (int)s, n);
}

void entry(unsigned int *stack)
{
    char **argv = (char **)(stack + 1);
    const char *path = stack[0] == 3 ? argv[2] : "/dev/hdb1";
    int r = -1;
    if(stack[0] == 2 || stack[0] == 3) {
        if(argv[1][0] == 'o' && argv[1][1] == 'n' && !argv[1][2])
            r = sys(87, (int)path, 0, 0);
        else if(argv[1][0] == 'o' && argv[1][1] == 'f' && argv[1][2] == 'f' && !argv[1][3])
            r = sys(115, (int)path, 0, 0);
    }
    if(r) say("FAIL: swapctl on|off [/swapfile or /dev/hdb1]\n");
    else say("PASS: swapctl\n");
    sys(1, r ? 1 : 0, 0, 0);
    for(;;) {}
}
