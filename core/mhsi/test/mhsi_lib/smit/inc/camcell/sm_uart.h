/*---------------------------------------------------------------------------
//
//	Copyright(C) SMIT Corporation, 2000-2010.
//
//  File	:	sm_uart.h
//	Purpose	:	uart driver
//	History	:
//				2006-02-20 created by pmy
//
---------------------------------------------------------------------------*/

#ifndef __SM_UART_H
#define __SM_UART_H

#include "sm_version.h"

#define UART_ERR_BASE   0x00300000

typedef enum
{
    UART_ERR_NOT_INIT = UART_ERR_BASE,
    UART_ERR_ARGUMENT,
    UART_ERR_NULL_POINTER,
    UART_ERR_BUF_EMPTY,
    UART_ERR_BUF_OVERFLOW,
    UART_ERR_BUF_UNDERFLOW,
    UART_ERR_TIME_OUT,
    UART_ERR_NO_RESOURCE,
}uart_err_t;

typedef enum
{
   UART_FIFOS_OFF,
   UART_FIFOS_ON
}uartFifo_t;

typedef enum
{
   UART_TRIGGER_ONE      = 0x00,
   UART_TRIGGER_FOUR     = 0x40,
   UART_TRIGGER_EIGHT    = 0x80,
   UART_TRIGGER_FOURTEEN = 0xC0
}uartFifoTrigger_t;

typedef enum
{
   UART_PARITY_OFF,     	//无校验位
   UART_PARITY_ANY_EVEN, 	//校验位为任意值（发送时为偶校验）
   UART_PARITY_ANY_ODD,  	//校验位为任意值（发送时为奇校验）
   UART_PARITY_ODD,   		//奇校验（ODD）
   UART_PARITY_EVEN,   		//偶校验（EVEN）
   UART_PARITY_ZERO,   		//校验位为"0"
   UART_PARITY_ONE,      	//校验位为"1"
   UART_PARITY_HIGH = (0x1c0<<12),//follow just for 1658
   UART_PARITY_LOW  = (0x180<<12)
}uartParity_t;

typedef enum
{
   UART_WORDLENGTH_5,
   UART_WORDLENGTH_6,
   UART_WORDLENGTH_7,
   UART_WORDLENGTH_8
}uartWordLength_t;

typedef enum
{
   UART_STOP_BITS_ONE = 1,
   UART_STOP_BITS_TWO,
   UART_STOP_BITS_ONE_AND_HALF = (0x01<<12) //follow just for 1658
}uartStopBits_t;

/*******************************************************************************
 * Description
 *    Start comunications with a device
 * Parameters                  Description
 *    i_baudrate               Baudrate to the transfer
 *    i_length                 Number of bits per character
 *    i_polarity               Parity selected for comunnication
 *    i_stop_bit               Stop Bits
 * Returns
 *    OK
 *    UART_ERROR_NOT_FOUND
 *    UART_ERROR_WRONG_STATE
 * Notes
 ******************************************************************************/
unsigned long SM_UartOpen(unsigned long i_baudrate, 
                          uartWordLength_t i_length,
                          uartParity_t i_polarity,
                          uartStopBits_t i_stop_bit);
unsigned long SM_UartClose(void);
unsigned long SM_UartByteRead(unsigned char* o_byte);
unsigned long SM_UartDataRead(unsigned char *o_buf, unsigned long *io_size);
unsigned long SM_UartByteWrite(unsigned char i_byte);
unsigned long SM_UartDataWrite(unsigned char *i_buf, unsigned long i_len);
unsigned long SM_UartBuffersReset(void);
unsigned long SM_UartDataReady(void);
unsigned long SM_UartTransmiterEmpty(void);

#endif // __SM_UART_H
