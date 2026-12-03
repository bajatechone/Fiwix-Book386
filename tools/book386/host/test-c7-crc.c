#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "crc.inc"
int main(void){unsigned c;init();assert(~crc_update(~0U,(const unsigned char *)"123456789",9)==0xcbf43926U);c=crc_update(~0U,(const unsigned char *)"1234",4);c=crc_update(c,(const unsigned char *)"56789",5);assert(~c==0xcbf43926U);assert(~crc_update(~0U,(const unsigned char *)"",0)==0);puts("PASS: guest CRC32 algorithm, standard vector and split input");return 0;}
