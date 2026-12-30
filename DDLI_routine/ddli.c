#include "patch_preprocessor.h"
#include <reg167.h>

unsigned int ddli(void);
void send_error(unsigned char errno);
void send_success(void);
void read_ram(void);
void close(void);
void send_error_command_not_found(void);
unsigned char get_rx_data_size();
void set_vars_for_logging(void);
void get_vars_for_logging(void);
void send(unsigned char val);
void clear_vars_for_logging(void);
unsigned int change_codeblock(void);

#define TX_I           (*(volatile unsigned char near *)CFG.tx_i)
#define MAX_READ_RAM   (CFG.max_read_ram)
#define TX_END         (*(volatile unsigned int near *)CFG.tx_end)
#define ECU_SRC        (*(volatile unsigned char near *)CFG.ecu_src)

#define ERROR_SID 0x7F
#define ERROR_INCORRECT_MESSAGE_LENGTH_OR_INVALID_FORMAT 0x13
#define ERROR_FUNCTION_NOT_SUPPORTED 0x11
#define ERROR_SUBFUNCTION_NOT_SUPPORTED 0x12
#define ERROR_REQUEST_OUT_OF_RANGE 0x31
#define ERROR_CONDITIONS_NOT_CORRECT 0x22

#define RX_SID_OFFSET 0x03
#define RX_SUB_OFFSET RX_SID_OFFSET + 1
#define RX_DATA_START_OFFSET RX_SUB_OFFSET + 1

 void save_reg(void){

		#pragma ASM
			cmpb rl4, #0x10
			jmpr cc_NZ, kill_last_cmp
			jmps 0xAA, 0xFF01
	 kill_last_cmp:
			cmpb rl4, #0x28
			jmpr cc_z, coden
			jmps 0xBB, 0xFF02
	 
	 coden:
			PUSH DPP2
			mov DPP2, #0x3
			PUSH R0
			PUSH R1
			PUSH R2
			PUSH R3
			PUSH R4
			PUSH R5
			PUSH R6
			PUSH R7
			PUSH R8
			PUSH R9
			PUSH R10
			PUSH R11
			PUSH R12
		#pragma ENDASM
			ddli();
		#pragma ASM
			CMP R4, #0
			JMPR CC_Z, no_codeblock_change
			MOV R6, R4
			ADD R6, #1
			MOV R7, R4
			ADD R7, #2
			; Saved DPP2 is above the 13 pushed registers
			MOV R5, SP
			ADD R5, #26
			MOV [R5], R7
			ATOMIC #2
			MOV DPP0, R4
			MOV DPP1, R6
		no_codeblock_change:
			POP R12
			POP R11
			POP R10
			POP R9
			POP R8
			POP R7
			POP R6
			POP R5
			POP R4
			POP R3
			POP R2
			POP R1
			POP R0
			POP DPP2
			JMPS 0xCC, 0xFF03
		#pragma ENDASM
}
 


static volatile const struct REPLACE_BLOCK far CFG = {
    REPLACE_BLOCK_MAGIC,
    0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
    0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF
};

volatile unsigned char near* g_rx_array;
volatile unsigned char near* g_tx_array;
volatile unsigned int near* g_var_array;

unsigned int ddli(void){	
	
	unsigned char sub;
	unsigned int new_dpp0 = 0;
	
	g_var_array = (unsigned int near *)(CFG.var_buffer); // The buffer containing all the variables to log
	g_rx_array = (unsigned char near *)*((volatile unsigned int near *)(CFG.rx_ptr));
	g_tx_array = (unsigned char near *)*((volatile unsigned int near *)(CFG.tx_ptr));
	
	sub = g_rx_array[RX_SUB_OFFSET];
	TX_I = 0;
	
	if(g_var_array[0] == 0xFFFF){
		g_var_array[0] = 0;
	}
	
	switch(sub)
    {
        case 0x01: // Set vars CMD
						set_vars_for_logging();
						break;
        case 0x02: // Read vars CMD
						get_vars_for_logging();
            break;
        case 0x03: // Clear vars CMD
            clear_vars_for_logging();
            break;
        case 0x04:
            read_ram();
						break;
					case 0x05:
            new_dpp0 = change_codeblock();
						break;
				default:
						send_error(ERROR_SUBFUNCTION_NOT_SUPPORTED);
    }
		
		return new_dpp0;
	
}

/* Returns the new DPP0 page, or 0 if unchanged */
unsigned int change_codeblock(void){
	unsigned int codeblock;
	unsigned int dpp0;

	if (get_rx_data_size() != 1){
		send_error(ERROR_INCORRECT_MESSAGE_LENGTH_OR_INVALID_FORMAT);
		return 0;
	}

	/* 0 = A, 1 = B, 2 = C */
	codeblock = g_rx_array[RX_DATA_START_OFFSET];

	if (codeblock > 2){
		send_error(ERROR_REQUEST_OUT_OF_RANGE);
		return 0;
	}

	if (CFG.is_old_ecu){
		/* 0x36, 0x39, 0x3C (no MUL: MDL/MDH are not saved) */
		dpp0 = 0x36 + (codeblock << 1) + codeblock;
	}else{
		/* 0x34, 0x38, 0x3C */
		dpp0 = 0x34 + (codeblock << 2);
	}

	send_success();
	close();

	return dpp0;
}

void set_vars_for_logging(){
		unsigned i = 0;
		if (get_rx_data_size() & 1){
			send_error(ERROR_INCORRECT_MESSAGE_LENGTH_OR_INVALID_FORMAT);
			return;
		}
		if(get_rx_data_size() > 58){
			send_error(ERROR_REQUEST_OUT_OF_RANGE);
			return;
		}
		g_var_array[0] = get_rx_data_size() / 2;
		for(; i < get_rx_data_size(); i+=2){
			g_var_array[1 + (i/2)] = (unsigned int)(g_rx_array[RX_DATA_START_OFFSET+i] << 8) + g_rx_array[RX_DATA_START_OFFSET+i+1];
		}
		send_success();
		close();
}

void clear_vars_for_logging(){
		unsigned i = 0;
		for(; i < g_var_array[0]; i++){
			g_var_array[1 + i] = 0;
		}
		g_var_array[0] = 0;
		send_success();
		close();
}

void get_vars_for_logging(){
		unsigned i = 0;
		unsigned char var_size = (unsigned char)(g_var_array[0]);
		if (var_size == 0){
			send_error(ERROR_CONDITIONS_NOT_CORRECT);
			return;
		}
		
		send_success();
		for(; i < var_size; i++){
			unsigned int value = *((unsigned int near*)(g_var_array[1 + i]));
			send((unsigned char)(value >> 8));
			send((unsigned char)(value));
		}
		close();
}

unsigned char get_rx_data_size(){
	return (g_rx_array[0] & 0x3F) - 2;
}

void send(unsigned char val){
	// Format Source Target SID DATA
	g_tx_array[3 + TX_I++] = val;
}

void send_success(){
	send(g_rx_array[RX_SID_OFFSET] + 0x40);
}

void close(){
	g_tx_array[0] = 0x80 | TX_I;
	g_tx_array[1] = g_rx_array[2];
	g_tx_array[2] = ECU_SRC;
	
	TX_END = (unsigned int)(g_tx_array + TX_I + 3);
}

void read_ram(){
	
	// Format Source Target 0x28 0x04 0x00 0xC8 0x28 0x02
	
	volatile unsigned char huge* addr = (volatile unsigned char huge*)(
				((unsigned long)g_rx_array[RX_DATA_START_OFFSET] << 16)
			| ((unsigned long)g_rx_array[RX_DATA_START_OFFSET + 1] << 8)
			|  (unsigned long)g_rx_array[RX_DATA_START_OFFSET + 2]
	);
	
	unsigned char read_size = g_rx_array[RX_DATA_START_OFFSET + 3];
	unsigned i;
			
	if(get_rx_data_size() != 4){
		send_error(ERROR_INCORRECT_MESSAGE_LENGTH_OR_INVALID_FORMAT);
		return;
	}
	
	if(read_size > MAX_READ_RAM){
		send_error(ERROR_REQUEST_OUT_OF_RANGE);
		return;
	}
	send_success();
	for(i=0; i < read_size; i++){
		//send(addr[i]); Send is not called for speed reasons
		g_tx_array[4 + i] = addr[i]; // instead manipulate directly tx
	}
	
	TX_I += read_size;
	
	close();
}

void send_error(unsigned char errno){
	send(ERROR_SID);
	send(g_rx_array[RX_SID_OFFSET]);
	send(errno);
	close();
}

void send_error_command_not_found(void){
	send_error(ERROR_SUBFUNCTION_NOT_SUPPORTED);
}


