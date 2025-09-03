/****************************************************************************/
/*                                                                          */
/*       CAHDIVER.H                                                         */
/*       ----------                                                         */
/*                                                                          */
/*  Description: Include file between CA HDI Interface and Jupiter Verifier */
/*                                                                          */
/*  $Revision:   2.0  $$Author :  $$Date:   07 Jan 1999 19:50:10  $	        */
/****************************************************************************/

#ifndef BICM_CAHDIVER
#define BICM_CAHDIVER

#include "cahdiver.h"

#ifndef CA_INFO_NOT_AVAILABLE

#define CA_INFO_NOT_AVAILABLE		7
#define CA_INSUFFICIENT_BUFFER 		8
#define CA_SCHEME_NOT_SUPPORTED	9
#define CA_FUNCTIONALITY_NOT_AVAILABLE_UNTIL_RESTART	10
#define CA_FUNCTIONALITY_PERMANENTLY_NOT_AVAILABLE	11
#define CA_FEATURE_NOT_SUPPORTED 12

#endif

#ifndef ICAM_22
#define ICAM_22   0x22
#endif

#ifndef HDICA_VCC_3V
NDS_STATUS HDICA_SetVccLevel(NDS_BYTE vcc_level);

/*  VCC LEVEL  */
#define HDICA_VCC_3V    0
#define HDICA_VCC_5V    1

#endif


#ifndef HDICA_UART_COMMAND_C4_ON
#define HDICA_UART_COMMAND_C4_ON 	0x20
#define HDICA_UART_COMMAND_C4_OFF	0x00

/* HDICA_UART_COMMAND_C8_MASK */
#define HDICA_UART_COMMAND_C8_ON 	0x40
#define HDICA_UART_COMMAND_C8_OFF  	0x00

/* HDICA_UART_COMMAND_MEM_CLOCK_MASK */

#define HDICA_UART_COMMAND_MEM_CLOCK_ON 	0x80
#define HDICA_UART_COMMAND_MEM_CLOCK_OFF	0x00
#endif


#ifndef HDICA_UART_COMMAND_ACTIVATE_C4
#define HDICA_UART_COMMAND_ACTIVATE_C4  0x08
#define HDICA_UART_COMMAND_ACTIVATE_C8  0x10
#endif

#ifndef DVB_CSA_DESC
#define DVB_CSA_DESC 0
#define NSA_DESC 1
#define DES_DESC 2
#define AES_DESC 3
#endif

extern NDS_BYTE GetCaValue_1 (void);
extern NDS_BYTE GetCaValue_2 (void);

extern NDS_STATUS XHDICA_DefineDescramblerType (
							NDS_ULONG x_connection,
							NDS_BYTE descrambler_type);


extern NDS_STATUS XHDICA_GetResponseToChallenge(
	NDS_BYTE	*nonce,
	NDS_BYTE	nonce_length,
	int			descrambling_key_length,
	NDS_BYTE 	*descrambling_key_descrip,
	NDS_BYTE	*response,
	NDS_BYTE	*response_length
);

extern NDS_STATUS XHDICA_EncryptData(
	void			*encrypt_in_params,
	unsigned	int	*out_data_buf_len,
	NDS_BYTE 	*out_data_buf
);


#endif




