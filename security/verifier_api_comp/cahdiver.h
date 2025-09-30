/****************************************************************************/
/*                                                                          */
/*       CAHDIVER.H                                                         */
/*       ----------                                                         */
/*                                                                          */
/*  Description: Include file between CA HDI Interface and Jupiter Verifier */
/*                                                                          */
/*  $Revision:   2.0  $$Author :  $$Date:   07 Jan 1999 19:50:10  $	        */
/****************************************************************************/

#ifndef N3_282_H
#define N3_282_H
#include "ndstypes.h"

typedef unsigned char CAHDI_BOOLEAN;

#define CAHDI_TRUE  ( (unsigned char) 1 )
#define CAHDI_FALSE ( (unsigned char) 0 )



/*******************/
/* Value of status */
/*******************/
#define CA_OK                                   0
#define CA_REQUEST_NOT_SUPPORTED_BY_DRIVER      1
#define CA_DRIVER_CAN_NOT_PERFORM_FUNCTION_NOW  2
#define CA_GLOBAL_HARDWARE_FAILURE              3
#define CA_ECM_PID_FILTER_ALREADY_DEFINED       4
#define CA_DRIVER_INVALID_DATA_STREAM           5
#define CA_DRIVER_INVALID_LOGICAL_STREAM_ID     6
#define CA_INSUFICIENT_BUFFER					7


#define MAX_PIDS                              (0x08)

/****************************************************************************/
/*                                                                          */
/*                    XCORECA_CbModuleType                                  */
/*                                                                          */
/****************************************************************************/

typedef struct {
   NDS_BYTE	ca_module_type;
   NDS_BYTE	ca_module_version;
   NDS_USHORT  uart_module_version;
   NDS_BYTE    *ecm_buffers_ptr;
   NDS_BYTE    *emm_buffers_ptr;
   NDS_BYTE    num_emm_buffers;
   NDS_BYTE    num_ecm_buffer_pairs;
   CAHDI_BOOLEAN auto_odd_to_even_ecm_filter;
   NDS_BYTE    num_descramblers;
   NDS_BYTE	   hw_module_id;
   NDS_BYTE    reserved[9];
}  CA_MODULE_TYPE;

extern NDS_STATUS XCORECA_CbModuleType (int num_of_modules,
                                        CA_MODULE_TYPE *ca_module_type);

/* Define values of ca_module_version (or icam version) */
#define ICAM_1   0x1
#define ICAM_2   0x2
#define LSI      0x11

extern NDS_STATUS XHDICA_GetLogicalStreamId (int request_type,
                                             NDS_ULONG x_connection,
                                             NDS_BYTE *hw_module_id);
#define HDICA_GET_EMM_STREAM         1
#define HDICA_GET_ECM_STREAM         2
#define HDICA_GET_DESCRAMBLER_STREAM 3

/****************************************************************************/
/*                                                                          */
/*                      ECM INTERFACE                                       */
/*                                                                          */
/****************************************************************************/
/*  HDICA_ECM_RECEPTION_MASK */
#define HDICA_ECM_RECEPTION_DISABLE 0x00
#define HDICA_ECM_RECEPTION_ENABLE  0x80

#define HDICA_ECM_DISABLE_RECEPTION 0x00   /* it's multiply because of mismatch in the document */
#define	HDICA_ECM_ENABLE_RECEPTION  0x80


extern NDS_STATUS XHDICA_DefineEcmPid (NDS_ULONG x_connection,
                                       NDS_BYTE ecm_buf_pair_num,
                                       NDS_USHORT pid,
                                       NDS_BYTE odd_ecm_table_id,
                                       NDS_BYTE even_ecm_table_id);

extern NDS_STATUS XHDICA_DefineEcmFilter (NDS_ULONG x_connection,
                                          NDS_BYTE ecm_filter_num,
                                          NDS_BYTE ecm_filter_control);

/*  HDICA_ECM_FILTER_CONTROL_ODD_RECEPTION_MASK */
#define HDICA_ECM_FILTER_CONTROL_DISABLE_ODD_RECEPTION  0x00
#define HDICA_ECM_FILTER_CONTROL_ENABLE_ODD_RECEPTION   0x20

/*  HDICA_ECM_FILTER_CONTROL_EVEN_RECEPTION_MASK */
#define HDICA_ECM_FILTER_CONTROL_DISABLE_EVEN_RECEPTION 0x00
#define HDICA_ECM_FILTER_CONTROL_ENABLE_EVEN_RECEPTION  0x40

extern NDS_STATUS XHDICA_ReleaseEcmBuffer (NDS_ULONG obsolete,
                                           NDS_BYTE ecm_filter_num,
                                           NDS_BYTE ecm_polarity,
                                           NDS_BYTE *ecm_buf);
extern NDS_STATUS XHDICA_ReleaseAllEcmBuffers (NDS_ULONG x_connection);

/* CORECA_EcmReceived Return Status */
#define CA_ECM_CHECKSUM_ERROR           1
#define CA_INVALID_BUFFER_NUMBER        2
#define CA_ECM_WAS_NOT_USED             3

 /* ECM_RECEIVED_STATUS */
#define ECM_OK          0
#define ECM_OVERFLOW	1

   /* ECM BUFFER */
#define HDICA_EVEN_BUFFER     1
#define HDICA_ODD_BUFFER      2


typedef struct {
   NDS_BYTE	rcv_status; /* ECM_OK or ECM_OVERFLOW */
   NDS_BYTE	ecm_filter_num;
   NDS_BYTE	ecm_polarity; /* HDICA_ODD_BUFFER or HDICA_EVEN_BUFFER */
   NDS_BYTE *ecm_buf_ptr; /* pointer to the ECM payload*/
}XECM_MSG;


extern NDS_STATUS XCORECA_EcmReceived (NDS_ULONG x_connection,
                                       XECM_MSG *ecm_msg,
                                       NDS_ULONG hi_counter,
                                       NDS_ULONG lo_counter);

/****************************************************************************/
/*                                                                          */
/*                      EMM INTERFACE                                       */
/*                                                                          */
/****************************************************************************/
extern NDS_STATUS XHDICA_SetEmmPid (NDS_ULONG x_connection,
                                    NDS_USHORT pid,
                                    NDS_BYTE emm_filter_control);

/*  HDICA_EMM_RECEPTION_MASK */
#define HDICA_EMM_RECEPTION_DISABLE 0x00
#define	HDICA_EMM_RECEPTION_ENABLE  0x80

#define HDICA_EMM_DISABLE_RECEPTION 0x00   /* it's multiply because of mismatch in the document */
#define	HDICA_EMM_ENABLE_RECEPTION  0x80

/*  HDICA_TABLE_ID_FILTERING_MASK    */
#define HDICA_TABLE_ID_FILTERING_IGNORE	0x00
#define	HDICA_TABLE_ID_FILTERING_USE 	0x40

extern NDS_STATUS XHDICA_EmmSetTableIdFilter (NDS_ULONG x_connection,
                                              NDS_BYTE table_id[4]);

/* TABLE ID FILTER CONTROL NDS_BYTE */
#define	IGNORE_THIS_ID	0x00
#define RECEIVE_ALL		0x01
#define	FILTER_BY_NDC 	0x10

typedef struct {
   NDS_BYTE reg1_address[4];
   NDS_BYTE reg1_mask[4];
   NDS_BYTE reg2_address[4];
   NDS_BYTE reg2_mask[4];
   NDS_BYTE reg3_address[4];
   NDS_BYTE reg3_mask[4];
} EMM_REG;

extern NDS_STATUS XHDICA_SetPrivateEmmFilter (NDS_ULONG x_connection,
                                             EMM_REG *emm_reg);

extern NDS_STATUS XHDICA_ReleaseEmmBuffer(NDS_ULONG obsolete,
                                         NDS_BYTE *emm_buf);

/* CORECA_EmmReceivedMsg Return Status */
#define CA_EMM_WAS_NOT_USED             3

/* EMM_RECEIVED_STATUS */
#define  EMM_OK          0
#define  EMM_OVERFLOW	 1

typedef struct
{
   NDS_BYTE	 receive_status;
   NDS_BYTE *emm_buf;
} XEMM_MSG;

extern NDS_STATUS XCORECA_EmmReceived (NDS_ULONG x_connection,
                                       XEMM_MSG *emm_msg);


/****************************************************************************/
/*                                                                          */
/*                Descrambling Elementary Streams                           */
/*                                                                          */
/****************************************************************************/
extern NDS_STATUS XHDICA_DefineDescramblerEs (NDS_ULONG x_connection,
                                              NDS_BYTE descrambler_num,
                                              NDS_USHORT pid,
                                              NDS_BYTE filter_control);
#define HDICA_DESCRAMBLER_CONTROL_ENABLE_DESCRAMBLING	0x80
#define HDICA_DESCRAMBLER_CONTROL_DISABLE_DESCRAMBLING  0x00

#define HDICA_DESCRAMBLE_TRANSPORT_PACKET_LEVEL 0x00
#define HDICA_DESCRAMBLE_PES_PACKET_LEVEL       0x40

extern NDS_STATUS XHDICA_DefineDescramblerType(NDS_ULONG x_connection,
										NDS_BYTE descrambler_type);

#define DVB_CSA_2    0	
#define NSA				1
#define DES				2
#define AES_LEGACY          3   /* will not be supported ; only for old projects as KT */
#define SYN_AES		 4
#define DVB_CSA_CONFORMANCE 5
#define AES		            6  /* used for Sky Mexico */
#define AV_AES       7
#define DVB_CSA_3    8

#ifndef AV_CHIP
extern NDS_STATUS XHDICA_SetEvenKey (NDS_ULONG x_connection,
                                     NDS_BYTE descrambler_num,
                                     NDS_BYTE *key_ptr);
extern NDS_STATUS XHDICA_SetOddKey  (NDS_ULONG x_connection,
                                     NDS_BYTE descrambler_num,
                                     NDS_BYTE *key_ptr);

#else /* ICAM + AV.  Relevant when per N3-T082 section "Descrambling of Elementary Streams" is replaced by 
                     "Descrambling of Elementary Streams (ICAM + AV)"  */

extern NDS_STATUS XHDICA_GetSecurityChipNumber(NDS_BYTE *scn);
extern NDS_STATUS XHDICA_SetEvenKey (NDS_ULONG x_connection,
                                     NDS_BYTE descrambler_num,
                                     NDS_BYTE *key_ptr,
                                     NDS_BYTE av_flags);
extern NDS_STATUS XHDICA_SetOddKey  (NDS_ULONG x_connection,
                                     NDS_BYTE descrambler_num,
                                     NDS_BYTE *key_ptr,
                                     NDS_BYTE av_flags);
#endif

/****************************************************************************/
/*                                                                          */
/*                Smart Card Interface                                      */
/*                                                                          */
/****************************************************************************/

#define SC_INSERTED        0
#define SC_REMOVED         1
#define SC_COMM_OK         2
#define SC_COMM_OVERFLOW   3
#define SC_PARITY          4
#define SC_ERROR           5

extern NDS_STATUS CORECA_SmartCardComm (NDS_BYTE smart_card_comm_msg);


extern NDS_STATUS HDICA_SetCardId(NDS_ULONG card_id);
extern NDS_STATUS HDICA_SetIrdId(NDS_ULONG ird_id);
extern NDS_STATUS HDICA_SetCardClockDivisor(NDS_BYTE clock_divisor);

/*  CLOCK_DIVISOR */
#define HIGHEST_CLOCK  1
#define MEDIUM_CLOCK   2
#define LOWEST_CLOCK   3

#define DIVIDE_BY_2    1
#define DIVIDE_BY_4    2
#define DIVIDE_BY_6    3
#define DIVIDE_BY_8    4

extern NDS_STATUS HDICA_SetVccLevel(NDS_BYTE vcc_level);

/*  VCC LEVEL  */
#define HDICA_VCC_3V    0
#define HDICA_VCC_5V    1


extern NDS_STATUS HDICA_SetConvention (NDS_BYTE convention);

/* TRANSMISSION_CONVENTION */
#define HDICA_CONVENTION_INVERSE	0x00
#define	HDICA_CONVENTION_DIRECT		0x01

extern NDS_STATUS HDICA_SetUartBaudRate (NDS_BYTE baud_rate);

#define HDICA_BAUD_RATE_9600 	1
#define HDICA_BAUD_RATE_19200	2
#define HDICA_BAUD_RATE_38400	3
#define HDICA_BAUD_RATE_76800	4
#define HDICA_BAUD_RATE_153600 	5
#define HDICA_BAUD_RATE_223200  6  /* F= 512; D= 32 */
#define HDICA_BAUD_RATE_178560  0x0F

extern NDS_STATUS HDICA_SetVcc (NDS_BYTE vcc_switch);

#define HDICA_VCC_ON	0
#define HDICA_VCC_OFF	1

extern NDS_STATUS HDICA_SetVpp (NDS_BYTE vpp_switch);

#define HDICA_VPP_ON	0
#define HDICA_VPP_OFF	1

extern NDS_STATUS HDICA_SetGuardTime (NDS_BYTE guard_time);

extern NDS_STATUS HDICA_GetInputByte (NDS_BYTE *input_byte);
extern NDS_STATUS HDICA_PutOutputByte (NDS_BYTE output_byte);
extern NDS_STATUS HDICA_ResetCard (NDS_BYTE reset_switch);

#define INACTIVE	0
#define	ACTIVE		1
#define RESET_CYCLE	2

extern NDS_STATUS HDICA_GetUartStatus (NDS_BYTE *uart_status);

/* HDICA_UART_STATUS_TX_READY_MASK */
#define HDICA_UART_STATUS_TX_IS_READY			0x01   	/* bit 0 */
#define HDICA_UART_STATUS_TX_IS_NOT_READY		0x00

/* HDICA_UART_RX_READY_MASK */
#define HDICA_UART_STATUS_RX_IS_READY			0x02  	/* bit 1 */
#define HDICA_UART_STATUS_RX_IS_NOT_READY		0x00

/* HDICA_UART_STATUS_PARITY_ERROR_LAST_BYTE_RCVD_MASK */
#define HDICA_UART_STATUS_RCV_PARITY_ERROR		0x04	/* bit 2 */
#define HDICA_UART_STATUS_RCV_NO_PARITY_ERROR	0x00

/* HDICA_UART_STATUS_RCV_BUFFER_OVERFLOW_MASK */
#define HDICA_UART_STATUS_OVERFLOW				0x08	/* bit 3 */
#define HDICA_UART_STATUS_NO_OVERFLOW			0x00

/* HDICA_UART_STATUS_PARITY_ERROR_LAST_BYTE_TRANSMITTED_MASK */
#define HDICA_UART_STATUS_TX_PARITY_ERROR		0x10	/* bit 4 */
#define HDICA_UART_STATUS_TX_NO_PARITY_ERROR	0x00

/* HDICA_UART_STATUS_CONVENTION_MASK */
#define HDICA_UART_STATUS_CONVENTION_INVERSE	0x00
#define HDICA_UART_STATUS_CONVENTION_DIRECT		0x20	/* bit 5 */

/* HDICA_UART_STATUS_INTERRUPT_PENDING_MASK */
#define HDICA_UART_STATUS_INTERRUPT_PENDING		0x40	/* bit 6 */
#define HDICA_UART_STATUS_INTERRUPT_NOT_PENDING	0x00

/* HDICA_UART_STATUS_CARD_DETECT_MASK */
#define HDICA_UART_STATUS_CARD_INSERTED			0x80	/* bit 7 */
#define HDICA_UART_STATUS_CARD_NOT_INSERTED		0x00

extern NDS_STATUS HDICA_SetCaValue (NDS_BYTE ca_value);
extern NDS_STATUS XHDICA_SetCaValue (NDS_ULONG x_connection , NDS_BYTE ca_value);
extern NDS_STATUS HDICA_SetUartCommand (NDS_BYTE pin_mask);
extern NDS_STATUS HDICA_GetUartCommand (NDS_BYTE *pin_mask);
#define HDICA_UART_COMMAND_C4_ON 	    0x20
#define HDICA_UART_COMMAND_C4_OFF	    0x00
#define HDICA_UART_COMMAND_IO_C4_ON         0x08
/* HDICA_UART_COMMAND_C8_MASK */
#define HDICA_UART_COMMAND_C8_ON     	0x40
#define HDICA_UART_COMMAND_C8_OFF  	0x00
#define HDICA_UART_COMMAND_IO_C8_ON 	0x10

extern NDS_STATUS HDICA_SendAndReceiveBytesSession (NDS_BYTE *xmt_ptr,
                              NDS_BYTE      xmit_length,
                              CAHDI_BOOLEAN   null_filter,
                              CAHDI_BOOLEAN   use_flow_control,
                              NDS_BYTE      *rcv_ptr,
                              NDS_BYTE      rcv_length
                              );

extern NDS_STATUS HDICA_ReceiveBytesSession (CAHDI_BOOLEAN null_filter,
                                      CAHDI_BOOLEAN use_flow_control,
                                      NDS_BYTE    *rcv_ptr,
                                      NDS_BYTE    rcv_length);

extern NDS_STATUS HDICA_AbortSmartCardCommSession (void);

/****************************************************************************/
/*                                                                          */
/*                Recording control interface                               */
/*                                                                          */
/****************************************************************************/
#define CA_OP_BASE_KEY  0x00
#define CA_OP_READING   0x01
#define CA_OP_WRITING   0x02

extern NDS_STATUS XHDICA_ECMCorruptionSettings (NDS_BYTE CorruptDataByte,
                                           NDS_BYTE FromByte);
extern NDS_STATUS XHDICA_EnableECMCorruption (NDS_ULONG x_connection,
                                              NDS_USHORT pid,
                                              NDS_BYTE enable_corruption);
extern NDS_STATUS XHDICA_SecondaryScramblingKey (NDS_ULONG x_connection,
                                                 NDS_BYTE operation,
                                                 NDS_BYTE* key_ptr);

#define CA_OP_SCRAMBLE      CA_OP_WRITING   
#define CA_OP_DESCRAMBLE    CA_OP_READING


#define HDICA_SECONDARY_SCRAM_SCRAMBLING_BLOCK_SIZE_TAG         0x01
#define HDICA_SECONDARY_SCRAM_CRYPTO_BLOCK_SIZE_TAG             0x02
#define HDICA_SECONDARY_SCRAM_ALGORITHM_TYPE_TAG                0x03
#define HDICA_SECONDARY_SCRAM_TERMINATION_TYPE_TAG              0x04
#define HDICA_SECONDARY_SCRAM_PACKET_MODE_TAG                   0x05


#define CA_SECONDARY_SCRAMBLING_ALGORITHM_AES_ECB 1

#define CA_SECONDARY_SCRAMBLING_ALIGNMENT_PACKET    (0x01U)
#define CA_SECONDARY_SCRAMBLING_ALIGNMENT_BLOCK     (0x02U)

#define CA_SECONDARY_SCRAMBLING_TERMINATION_CLEAR                   (0x01U)
#define CA_SECONDARY_SCRAMBLING_TERMINATION_CYPHER_TEXT_STEALING    (0x02U)
#define CA_SECONDARY_SCRAMBLING_TERMINATION_XOR                     (0x03U)

#define CA_SECONDARY_SCRAMBLING_PACKET_MODE_ADAPTIVE           (0x01U)
#define CA_SECONDARY_SCRAMBLING_PACKET_MODE_FIXED_PARTITION    (0x02U)


NDS_STATUS XHDICA_ExtendedSecondaryScramblingKey(
                                              NDS_ULONG	x_connection,
                                              NDS_BYTE		operation,
                                              NDS_BYTE		*operation_desc,
                                              NDS_ULONG 	operation_desc_len,
                                              NDS_BYTE		*key_desc,
                                              NDS_ULONG 	key_desc_length);
NDS_STATUS  XHDICA_ExtendedSecondaryScramblingKeyRelease(
   NDS_ULONG	x_connection,
   NDS_BYTE	operation);

NDS_STATUS XHDICA_GetResponseToChallenge(NDS_BYTE *nonce,
                                         NDS_BYTE nonce_length,
                                         int descrambling_key_length,
                                         NDS_BYTE *descrambling_key_descrip,
                                         NDS_BYTE *response ,
                                         NDS_BYTE *response_length);
#endif

