#ifndef PATCH_PREPROCESSOR_H
#define PATCH_PREPROCESSOR_H

#define REPLACE_BLOCK_MAGIC { 0x8, 0x0, 0xF, 0xF, 0xA, 0x13, 0x26, 0x98}
#define REPLACE_BLOCK_MAGIC_SIZE 8

struct REPLACE_BLOCK {
    /* +0  */ unsigned char  magic[8];    

    /* +8  */ unsigned int   base_ram_addr; /* 0xC820 */
    /* +10 */ unsigned int   var_buffer;    /* 0xD6E0 */
    /* +12 */ unsigned int   tx_i;          /* 0xC82A */
    /* +14 */ unsigned int   vin;           /* 0xC940 */
    /* +16 */ unsigned int   tx_ptr;        /* 0xCF9A */
    /* +18 */ unsigned int   tx_end;        /* 0xCF9C */
    /* +20 */ unsigned int   rx_ptr;        /* 0xD510 */
    /* +22 */ unsigned int   ecu_src;       /* 0xC43C */

    /* +24 */ unsigned char  max_read_ram;  /* 60 */
    /* +25 */ unsigned char  c_sub[4];
    /* +29 */ unsigned char  c_pos;
    /* +30 */ unsigned char  pad;
};

#endif