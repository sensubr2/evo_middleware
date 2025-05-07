/****************************************************************************/
/*                                                                          */
/*          CAHDIVER.H                                                      */
/*          ----------                                                      */
/*                                                                          */
/*  Description: Stubs include file between CA HDI4 Interface and Verifier  */
/*                                                                          */
/****************************************************************************/

#ifndef CAHDIVER_HEADER
#define CAHDIVER_HEADER

typedef unsigned char CAHDI_BOOLEAN;
#define CAHDI_TRUE  ( (unsigned char) 1 )
#define CAHDI_FALSE ( (unsigned char) 0 )


#ifndef DEFSTATUS				/* use for verifier */
typedef USHORT STATUS;
#endif

/*******************/
/* Value of status */
/*******************/
#define CA_OK                                   0
#define CA_REQUEST_NOT_SUPPORTED_BY_DRIVER      1
#define CA_DRIVER_CAN_NOT_PERFORM_FUNCTION_NOW  2
#define CA_GLOBAL_HARDWARE_FAILURE              3

#define MAX_PIDS           (0x08)

/****************************************************************************/
/*                                                                          */
/*                    XCORECA_CbModuleType                                  */
/*                                                                          */
/****************************************************************************/

typedef struct
{
	UBYTE  ca_module_type;
	UBYTE  ca_module_version;
	USHORT uart_module_version;
	UBYTE *ecm_buffers_ptr;
	UBYTE *emm_buffers_ptr;
	UBYTE num_emm_buffers;
	UBYTE num_ecm_buffer_pairs;
	CAHDI_BOOLEAN auto_odd_to_even_ecm_filter;
	UBYTE num_descramblers;
    UBYTE hw_module_id;
	UBYTE reserved[9];
}
CA_MODULE_TYPE;

extern STATUS XCORECA_CbModuleType (int num_of_modules, CA_MODULE_TYPE * ca_module_type);

/****************************************************************************/
/*                                                                          */
/*                      ECM INTERFACE                                       */
/*                                                                          */
/****************************************************************************/

typedef struct xecm_msg_struct
{
	UBYTE rcv_status;
    UBYTE ecm_filter_num;
	UBYTE ecm_polarity;
	UBYTE *ecm_buf_ptr;
}
XECM_MSG;

extern STATUS XCORECA_EcmReceived (ULONG x_connection, XECM_MSG * ecm_msg, ULONG hi_counter, ULONG lo_counter);


/****************************************************************************/
/*                                                                          */
/*                      EMM INTERFACE                                       */
/*                                                                          */
/****************************************************************************/

typedef struct emm_msg_struct
{
	UBYTE receive_status;
	UBYTE *emm_buff;
}
XEMM_MSG;

extern STATUS XCORECA_EmmReceived (ULONG x_connection, XEMM_MSG * emm_msg);


/****************************************************************************/
/*                                                                          */
/*                Smart Card Interface                                      */
/*                                                                          */
/****************************************************************************/

extern STATUS CORECA_SmartCardComm (UBYTE smart_card_comm_msg);

#endif /* CAHDIVER_HEADER */
