/* Experimental software x87 state; distributed under the Fiwix License. */
#ifndef _FIWIX_MATH387_STATE_H
#define _FIWIX_MATH387_STATE_H
struct math387_state {
    unsigned long long sig[8];
    unsigned short exp[8];
    unsigned int ip, dp;
    unsigned short cw, sw, tag, cs, ds, fop;
    unsigned char top, used, initialized;
};
#endif
