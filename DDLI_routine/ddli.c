#include "VIN.h"
#include "patch_preprocessor.h"
#include <reg167.h>

void ddli(void);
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

#define BASE_RAM_ADDR  (CFG.base_ram_addr)
#define VAR_BUFFER     ((unsigned int near *)CFG.var_buffer)
#define TX_I           (*(volatile unsigned char near *)CFG.tx_i)
#define VIN            ((unsigned char near *)CFG.vin)
#define MAX_READ_RAM   (CFG.max_read_ram)
#define TX      ((volatile unsigned char near *)(*(volatile unsigned int near *)CFG.tx_ptr))
#define TX_END  (*(volatile unsigned int near *)CFG.tx_end)
#define RX      ((volatile unsigned char near *)(*(volatile unsigned int near *)CFG.rx_ptr))
#define ECU_SRC (*(volatile unsigned char near *)CFG.ecu_src)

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
			jmps 0xB, 0x4702
	 kill_last_cmp:
			cmpb rl4, #0x28
			jmpr cc_z, coden
			jmps 0xB, 0x4708
	 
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
		#pragma ENDASM
		ddli();
		#pragma ASM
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
			JMPS 0xB, 0x4710
		#pragma ENDASM
}

static volatile const struct REPLACE_BLOCK far CFG = {
    REPLACE_BLOCK_MAGIC,
    0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
    0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
    0xFF,
    { 0xFF, 0xFF, 0xFF, 0xFF },
    0xFF,
    0xFF
};

void ddli(void){	
	
	unsigned long h = fnv1a(VIN, 17, 0xDEADBEEF);
	

	
	unsigned int near* var_array = VAR_BUFFER; // The buffer containing all the variables to log
	unsigned char sub;
	unsigned char near* rx_array = RX;
	int i = 0;
	
	if(h != 0x5B8EBCA1){
		
		send_error(ERROR_FUNCTION_NOT_SUPPORTED);
		return;
		
	}
	
	
	sub = rx_array[RX_SUB_OFFSET];
	TX_I = 0;
	
	if(var_array[0] == 0xFFFF){
		var_array[0] = 0;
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
				default:
						send_error(ERROR_SUBFUNCTION_NOT_SUPPORTED);
    }
	
}

void set_vars_for_logging(){
		unsigned char near* rx_array = RX;
		unsigned int near* var_array = VAR_BUFFER;
		unsigned i = 0;
		if (get_rx_data_size() & 1){
			send_error(ERROR_INCORRECT_MESSAGE_LENGTH_OR_INVALID_FORMAT);
			return;
		}
		if(get_rx_data_size() > 58){
			send_error(ERROR_REQUEST_OUT_OF_RANGE);
			return;
		}
		var_array[0] = get_rx_data_size() / 2;
		for(; i < get_rx_data_size(); i+=2){
			var_array[1 + (i/2)] = (unsigned int)(rx_array[RX_DATA_START_OFFSET+i] << 8) + rx_array[RX_DATA_START_OFFSET+i+1];
		}
		send_success();
		close();
}

void clear_vars_for_logging(){
		unsigned int near* var_array = VAR_BUFFER;
		unsigned i = 0;
		for(; i < var_array[0]; i++){
			var_array[1 + i] = 0;
		}
		var_array[0] = 0;
		send_success();
		close();
}

void get_vars_for_logging(){
		unsigned int near* var_array = VAR_BUFFER;
		unsigned i = 0;
		unsigned char var_size = (unsigned char)(var_array[0]);
		if (var_size == 0){
			send_error(ERROR_CONDITIONS_NOT_CORRECT);
			return;
		}
		
		send_success();
		for(; i < var_size; i++){
			unsigned int value = *((unsigned int near*)(var_array[1 + i]));
			send((unsigned char)(value >> 8));
			send((unsigned char)(value));
		}
		close();
}

unsigned char get_rx_data_size(){
	unsigned char near* rx_array = RX;
	return (rx_array[0] & 0x3F) - 2;
}

void send(unsigned char val){
	unsigned char near* tx_array = TX;
	// Format Source Target SID DATA
	tx_array[3 + TX_I++] = val;
}

void send_success(){
	unsigned char near* rx_array = RX;
	send(rx_array[RX_SID_OFFSET] + 0x40);
}

void close(){
	unsigned char near* tx_array = TX;
	tx_array[0] = 0x80 | TX_I;
	tx_array[1] = RX[2];
	tx_array[2] = ECU_SRC;
	
	TX_END = (unsigned int)(tx_array + TX_I + 3);
}

void read_ram(){
	
	// Format Source Target 0x28 0x04 0x00 0xC8 0x28 0x02
	unsigned char near* tx_array = TX;
	unsigned char near* rx_array = RX;
	
	volatile unsigned char huge* addr = (volatile unsigned char huge*)(
				((unsigned long)rx_array[RX_DATA_START_OFFSET] << 16)
			| ((unsigned long)rx_array[RX_DATA_START_OFFSET + 1] << 8)
			|  (unsigned long)rx_array[RX_DATA_START_OFFSET + 2]
	);
	
	unsigned char read_size = rx_array[RX_DATA_START_OFFSET + 3];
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
		tx_array[4 + i] = addr[i]; // instead manipulate directly tx
	}
	
	TX_I += read_size;
	
	close();
}

void send_error(unsigned char errno){
	unsigned char near* rx_array = RX;
	send(ERROR_SID);
	send(rx_array[RX_SID_OFFSET]);
	send(errno);
	close();
}

void send_error_command_not_found(void){
	send_error(ERROR_SUBFUNCTION_NOT_SUPPORTED);
}


