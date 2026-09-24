#ifndef PATCH_PREPROCESSOR_H
#define PATCH_PREPROCESSOR_H

#define REPLACE_BLOCK_MAGIC { 0x8, 0x0, 0xF, 0xF, 0xA, 0x13, 0x26, 0x98}
#define REPLACE_BLOCK_MAGIC_SIZE 8

struct REPLACE_BLOCK {
	uint8_t  magic[8];    

	/*** Purely useful for the protocol ***/
	uint16_t   tx_ptr;        /* 0xCF9A */
	uint16_t   tx_end;        /* 0xCF9C */
	uint16_t   rx_ptr;        /* 0xD510 */
	uint16_t   ecu_src;       /* 0xC43C */

	/*** Fixed ram addresses ***/
	uint16_t var_buffer;
	uint16_t vin_addr;
	uint16_t tx_i;

	/*** Some settings ***/
	uint16_t  max_read_ram;
};

#endif