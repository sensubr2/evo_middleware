/****************************************************************************
 *     Copyright (c) 1998-2011, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hdirs232.c $
 * $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1 $
 * $brcm_Date: 10/13/11 2:44p $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/rs232/hdirs232.c $
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1   10/13/11 2:44p ksk
 * CSP463699: Check RS232 optional feature.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/sureshkn_97358_NDS_HDI4_M3.1/1   8/18/11 6:43p sureshkn
 * CSP447275: Port Nexus based HDI4 for 7358
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/M3_NDS_HDI4/2   6/11/09 1:33p agadre
 * CSP229359: Make changes to the serial driver to match the NDS
 * explanation that the a buffer returned with CORERS232RxDataTransferred
 * must not be re-used. There are changes to nexus_uart.c and
 * core_faked_rs232.c that match changes in here.
 * Now the qctools test rs2323r20.scr passes.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/M3_NDS_HDI4/1   5/7/09 8:15a agadre
 * CSP228432: Disable SW flow control to match the customization document.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/13   4/29/09 3:57p cnovak
 * CSP226228: Move towards a standard naming convention for our functions.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/12   3/20/09 1:40p cnovak
 * CSP196911: Detab. NO CODE CHANGES.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/11   3/19/09 6:23p cnovak
 * CSP218306: Fix release build compile warnings.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/10   3/5/09 5:15p cnovak
 * CSP196181: Change Nexus callback txReady to txDone.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/9   2/27/09 3:41p cnovak
 * CSP196181: Final clean-up and bug fixes.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/8   2/23/09 10:22a cnovak
 * CSP196181: Move supported baud rates to bspcfg.c. Clean out unused
 * context data.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/7   2/20/09 3:16p cnovak
 * CSP196181: Checkpoint. Driver development ongoing.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/6   1/9/09 1:22p cnovak
 * CSP196181: Checkpoint. This is still far from completion.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/5   8/27/08 6:45p cnovak
 * CSP174702: Change names for consistency.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/4   7/23/08 5:32p cnovak
 * CSP174702: Clean up the build warnings even though we still have work
 * to do.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/3   7/22/08 6:18p cnovak
 * CSP174702: Use new BSPCFG routine to retrieve rs232 configuration.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/2   7/21/08 1:08p cnovak
 * CSP174702: Change to UART channel 1 and enable TX interrupts. UART
 * channel  define needs to be moved to the board level.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1   7/14/08 3:07p cnovak
 * CSP174702: Checkpoint. Porting to 7325.
 * 
 * 97454_NDS_HDI4_Integration/yonglu_97454_NDS_HDI4/3   12/9/07 4:16p yonglu
 * CSP142245: workaround the FIFO full issue in rs232 driver via calling
 * BURT_Send
 * 
 * cnovak_97454_NDS_HDI4/7   12/5/07 2:46p cnovak
 * CSP115844: Rework RX task. Use interrupt-based RX instead of task
 * based.
 * 
 * cnovak_97454_NDS_HDI4/6   11/15/07 4:46p cnovak
 * CSP115844: Enable RX/TX interrupt mode. Work on RX script.
 * 
 * cnovak_97454_NDS_HDI4/5   10/15/07 5:17p cnovak
 * CSP115844: Working on RS232 implmenetation. Using BURT interface
 * instead of direct-to-hardware.
 * 
 * cnovak_97454_NDS_HDI4/4   10/1/07 1:51p cnovak
 * CSP115844: Fix compile warnings.
 * 
 * cnovak_97454_NDS_HDI4/3   9/28/07 6:14p cnovak
 * CSP115844: Implement most of RS232 support.
 * 
 * cnovak_97454_NDS_HDI4/2   9/27/07 2:30p cnovak
 * CSP115844: Change return type & use BDBG.
 * 
 ***************************************************************************/

#include "ucos.h"

#include "type.h"
#include "hditype.h"
#include "hdievent.h"
#include "hdirs232.h"

#include "nexus_uart_init.h"
#include "nexus_uart.h"

#include "bstd.h"
#include "bdbg.h"
#include "bkni.h"
#include "bkni_multi.h"
#include "blst_squeue.h"
#include "bspcfg.h"

BDBG_MODULE(hdirs232);

/****************************************************************************
    Defines and Constants
****************************************************************************/
#define HDI_RS232_MSG_LIMIT        8	/* Defined by NDS spec */
#define CORE_RX_MIN_REQUEST	16
#define CORE_RX_MAX_REQUEST     64   /* Bytes requested for RS232 xfer */

typedef enum {
    BCMRS232_P_Callback_eRxDataReady,
    BCMRS232_P_Callback_eTxDataReady,
    BCMRS232_P_Callback_eError,
} BCMRS232_P_Callback;

/****************************************************************************
    Structures
****************************************************************************/
typedef struct BCMRS232_P_TxMessage {
    BLST_SQ_ENTRY(BCMRS232_P_TxMessage) link;
    UBYTE     *buffer_p;
    USHORT    num_bytes;
    TAG       request_tag;
    UBYTE     event_qualifier;
    USHORT    rem_bytes;
} BCMRS232_P_TxMessage;

/****************************************************************************
    Context
****************************************************************************/
typedef struct {

    BKNI_MutexHandle hRs232Mutex;

    LOW_SPEED_BAUD_RATES eBaudRate; 
    FLOW_CONTROL_METHODS eFlowControl;

    /* Create our list head pointers */
    BLST_SQ_HEAD(BCMRS232_P_TxMessageList, BCMRS232_P_TxMessage) txMessageList;
    BLST_SQ_HEAD(BCMRS232_P_TxMessagePool, BCMRS232_P_TxMessage) txMessagePool;
    BCMRS232_P_TxMessage msgArray[HDI_RS232_MSG_LIMIT];

    unsigned  uartChannelNo;

    PACKET_TRANSFER_PARAMS xferParams;

    ULONG coreBytesAvailable;

    NEXUS_UartHandle uart;
    NEXUS_UartSettings uartSettings;
	uint8_t buffer[CORE_RX_MAX_REQUEST];
    
} BCMRS232_Context;

typedef BCMRS232_Context * BCMRS232_Handle;

static BCMRS232_Context g_rs232;

/****************************************************************************
    Local Function Prototypes
****************************************************************************/
static void BCMRS232_P_DataReadyCallback(void * context, int param);

/****************************************************************************
    Initialize the RS232 driver
****************************************************************************/
HDI_STATUS 
BCMRS232_Init(void)
{
    int i;
    BERR_Code rc;
    const BSPCFG_Rs232Config * pRs232Config;

	if((bool)BSPCFG_FEATURE_SUPPORT(RS232) == FALSE){
		/*Nothing to do*/
		return OK;
	}


    //BDBG_SetModuleLevel("hdirs232", BDBG_eMsg);
    //BDBG_SetModuleLevel("nexus_uart", BDBG_eMsg);

    BDBG_MSG(("HDIRs232Init"));

    BKNI_Memset(&g_rs232, 0, sizeof(g_rs232));

    BLST_SQ_INIT(&g_rs232.txMessageList);
    BLST_SQ_INIT(&g_rs232.txMessagePool);

    for (i = 0; i < HDI_RS232_MSG_LIMIT; i++) {
        BLST_SQ_INSERT_HEAD(&g_rs232.txMessagePool, &(g_rs232.msgArray[i]), link);
    }

    rc = BKNI_CreateMutex(&(g_rs232.hRs232Mutex));
    if (rc != BERR_SUCCESS) {
        rc = BERR_TRACE(rc);
        return NOT_OK;
    }

    /* Set a default baud */
    g_rs232.eBaudRate = -1;
    g_rs232.eFlowControl = NO_FLOW_CONTROL;

    /* Grab the UART channel number from bspcfg */
    BSPCFG_GetRs232Config(&pRs232Config);
    BDBG_ASSERT(pRs232Config);
    g_rs232.uartChannelNo = pRs232Config->uartChannel;

    /* Load the default values on init */
    NEXUS_Uart_GetDefaultSettings(&g_rs232.uartSettings);

    g_rs232.uartSettings.rxReady.callback = BCMRS232_P_DataReadyCallback;
    g_rs232.uartSettings.rxReady.context = &g_rs232;
    g_rs232.uartSettings.rxReady.param = BCMRS232_P_Callback_eRxDataReady;
    
    g_rs232.uartSettings.txDone.callback = BCMRS232_P_DataReadyCallback;
    g_rs232.uartSettings.txDone.context = &g_rs232;
    g_rs232.uartSettings.txDone.param = BCMRS232_P_Callback_eTxDataReady;

    g_rs232.uartSettings.error.callback = BCMRS232_P_DataReadyCallback;
    g_rs232.uartSettings.error.context = &g_rs232;
    g_rs232.uartSettings.error.param = BCMRS232_P_Callback_eError;

    /* Give our UART a little more breathing room */
    g_rs232.uartSettings.rxBufferSize = 1024;
    g_rs232.uartSettings.txBufferSize = 1024;


    return OK;
}

/****************************************************************************
    Allows the core to control the baud rate of the RS232 port
****************************************************************************/
HDI_STATUS 
HDISetRS232BaudRate(LOW_SPEED_BAUD_RATES baud_rate)
{
    int i;
    NEXUS_Error err = NEXUS_SUCCESS;
    HDI_STATUS hdiStatus = OK;
    const BSPCFG_Rs232Config * pRs232Config;
    /* Map HDI baud rate to Nexus */
    const unsigned nexusBaudRate[] = {
        110, 300, 600, 1200, 1800, 2400, 3600, 4800, 7200, 9600, 
        14400, 19200, 28800, 38400, 57600, 76800, 115200,
    };

	BSPCFG_FEATURE_CHECK(RS232);
	BSPCFG_FEATURE_CHECK(HDISetRS232BaudRate);

    BDBG_MSG(("HDISetRS232BaudRate: %d", baud_rate));

    /* Compile-time assert -- an attempt to make sure the list hasn't changed */
    BDBG_CASSERT(BAUD_115200 == 16);

    if ((baud_rate < BAUD_110) || (baud_rate > BAUD_115200)){
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }

    /* See if requested rate is in our list of supported rates */
    BSPCFG_GetRs232Config(&pRs232Config);
    BDBG_ASSERT(pRs232Config);

    i = 0;
    while (pRs232Config->eHdiBaudRate[i] != -1) {
        if (pRs232Config->eHdiBaudRate[i] == baud_rate) {
            break;
        }
        i++;
    }

    if (pRs232Config->eHdiBaudRate[i] == -1) {
        /* Not supported */
        hdiStatus = BERR_TRACE(HARDWARE_RESTRICTION);
        goto errComplete;
    }

    /* If already configured, there's nothing to do */
    if (baud_rate == g_rs232.eBaudRate) {
        goto noErrComplete;
    }

    /* Store requested HDI baudrate */
    g_rs232.eBaudRate = baud_rate;
    /* Store actual baudrate which is passed into Nexus */
    g_rs232.uartSettings.baudRate = nexusBaudRate[pRs232Config->eHdiBaudRate[i]];

    /* If we've already opened Nexus UART, just reconfigure. If this is the 
       first time we've configured it, we need to open the channel 
    */    
    if (g_rs232.uart) {
        err = NEXUS_Uart_SetSettings(g_rs232.uart, &g_rs232.uartSettings);
        if (err) {
            err = BERR_TRACE(err);
            hdiStatus = NOT_OK;
            goto errComplete;
        }
    } else {
        g_rs232.uart = NEXUS_Uart_Open(g_rs232.uartChannelNo, &g_rs232.uartSettings);
        if (g_rs232.uart == NULL) {
            hdiStatus = BERR_TRACE(NOT_OK);
            goto errComplete;
        }
    }

errComplete:
noErrComplete:

    return hdiStatus;
}

/****************************************************************************
    Sets athe flow control method for the RS232 port
****************************************************************************/
HDI_STATUS 
HDISetRS232FlowControl(FLOW_CONTROL_METHODS flow_control)
{
    HDI_STATUS hdiStatus = OK;

	BSPCFG_FEATURE_CHECK(RS232);
	BSPCFG_FEATURE_CHECK(HDISetRS232FlowControl);

    BDBG_MSG(("HDISetRS232FlowControl: %d", flow_control));

    if ((flow_control < NO_FLOW_CONTROL) || (flow_control > HW_FLOW_CONTROL)) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    switch (flow_control) {
        case NO_FLOW_CONTROL:
            g_rs232.eFlowControl = flow_control;
            break;
        case SW_FLOW_CONTROL:
        case HW_FLOW_CONTROL:
        default:
            hdiStatus = HARDWARE_RESTRICTION;
    }

    return hdiStatus;	
}

/****************************************************************************
    Request transmission of data via RS232 port
****************************************************************************/
HDI_STATUS 
HDIRequestRS232Tx(UBYTE *buffer_p, USHORT num_bytes, TAG request_tag, UBYTE event_qualifier)
{
    bool txNow = false;
    NEXUS_Error error;
    HDI_STATUS hdiStatus = OK;
    BCMRS232_P_TxMessage * txMsg;

	BSPCFG_FEATURE_CHECK(RS232);
	BSPCFG_FEATURE_CHECK(HDIRequestRS232Tx);

    BDBG_MSG(("HDIRequestRS232Tx: %d bytes @ %x", num_bytes, buffer_p));

    if ((buffer_p == NULL) || (!num_bytes)) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    BKNI_AcquireMutex(g_rs232.hRs232Mutex);

    /* Spec only allows us to store a fixed number of outstanding requests. If
       our Tx pool is empty, we've max'd out
    */
    if (BLST_SQ_EMPTY(&g_rs232.txMessagePool)) {
        hdiStatus = BERR_TRACE(RS232_TX_REQUEST_OVERFLOW);
        goto errComplete;
    }

    /* If there are no outstanding Tx requests, send this request now. We 
       still need to add the request to our list so we can clear it when
       Tx is complete, and just in case we can't send everything now 
    */
    if (BLST_SQ_EMPTY(&g_rs232.txMessageList)) {
        txNow = true;
    } 
    
    /* Grab a message from the pool & add it to the list */
    txMsg = BLST_SQ_FIRST(&g_rs232.txMessagePool);
    BLST_SQ_REMOVE_HEAD(&g_rs232.txMessagePool, link);

    txMsg->buffer_p = buffer_p;
    txMsg->num_bytes = num_bytes;
    txMsg->rem_bytes = num_bytes;
    txMsg->request_tag = request_tag;
    txMsg->event_qualifier = event_qualifier;
    
    BLST_SQ_INSERT_TAIL(&g_rs232.txMessageList, txMsg, link);

    if (txNow) {
        size_t bytesWritten;
        error = NEXUS_Uart_Write(g_rs232.uart, buffer_p, num_bytes, &bytesWritten);
        if (error) {
            error = BERR_TRACE(error);
            hdiStatus = NOT_OK;
            goto errComplete;
        }
        txMsg->rem_bytes -= bytesWritten;
    }

errComplete:
    BKNI_ReleaseMutex(g_rs232.hRs232Mutex);

    return hdiStatus;
}

/****************************************************************************
    Cancels all outstanding RS232 transimiision requests
****************************************************************************/
HDI_STATUS 
HDICancelRS232Tx(void)
{
    BCMRS232_P_TxMessage * txMsg;

	BSPCFG_FEATURE_CHECK(RS232);
	BSPCFG_FEATURE_CHECK(HDICancelRS232Tx);

    BDBG_MSG(("HDICancelRS232Tx"));

    if (!g_rs232.uart) {
        return OK;
    }

    BKNI_AcquireMutex(g_rs232.hRs232Mutex);
    
    /* If our Tx Q isn't empty, flush it now. It's possible (and likely) that
       we've sent the first msg in the list. If so, leave it in the list so we
       can do proper cleanup once TX is complete.
    */
    if (!BLST_SQ_EMPTY(&g_rs232.txMessageList)) {
        txMsg = BLST_SQ_FIRST(&g_rs232.txMessageList);
        while (txMsg) {
            BLST_SQ_REMOVE_HEAD(&g_rs232.txMessageList, link);
            BLST_SQ_INSERT_HEAD(&g_rs232.txMessagePool, txMsg, link);
            txMsg = BLST_SQ_FIRST(&g_rs232.txMessageList);
        }
    }
    
    BKNI_ReleaseMutex(g_rs232.hRs232Mutex);


    return OK;
}

/****************************************************************************
****************************************************************************/
static void 
BCMRS232_P_RxDataReady(BCMRS232_Handle rs232, int param)
{
	size_t bytesRead;
	HDI_STATUS hdiStatus;
	NEXUS_Error err;
	bool	moreToRead;			
	
	PACKET_TRANSFER_PARAMS * pkt = &(g_rs232.xferParams);

    BKNI_AcquireMutex(g_rs232.hRs232Mutex);

	moreToRead = TRUE;

	while (moreToRead)
	{
		/*Maxium bytesRead size shoud be CORE_RX_MAX_REQUEST*/
		err = NEXUS_Uart_Read(g_rs232.uart, g_rs232.buffer, CORE_RX_MAX_REQUEST, &bytesRead);
		if (err) {
			err = BERR_TRACE(err);
			goto errComplete;
		}

		if (bytesRead == 0) {
			moreToRead = false;
			goto noErrComplete;
		}
		/*19.5.2 RS_232 Data reception*/
		/* If bytesRead is less than or equal to 16byte, request buffer 16byte to Core*/
		else if( bytesRead <= CORE_RX_MIN_REQUEST){
			hdiStatus = CORERequestRS232RxDataBuffer(CORE_RX_MIN_REQUEST, pkt);
			if (hdiStatus) hdiStatus = BERR_TRACE(hdiStatus);
		}
		/*19.5.2 RS_232 Data reception*/
		/*If bytesRead is over than 16byte, request buffer size must be same to transfer buffer size*/
		else if( bytesRead > CORE_RX_MIN_REQUEST && bytesRead <= CORE_RX_MAX_REQUEST){
			hdiStatus = CORERequestRS232RxDataBuffer(bytesRead, pkt);
			if (hdiStatus) hdiStatus = BERR_TRACE(hdiStatus);		
		}
		else
		{
			BDBG_ERR(("Error : bytesRead (%d) greater than CORE_RX_MAX_REQUEST (%d)",
				  bytesRead, CORE_RX_MAX_REQUEST ));
		goto errComplete;
		}
		/*Do not turn on this message to pass rs232r20.scr*/
		BDBG_MSG(("bytesead = %d, pkt->main_transfer_size = %d, pkt->additional_transfer_size = %d", bytesRead, pkt->main_transfer_size, pkt->additional_transfer_size));

		if((bytesRead <= pkt->main_transfer_size) && (pkt->additional_transfer_size == 0x0))
		{
			BKNI_Memcpy(pkt->write_p, g_rs232.buffer, bytesRead);
		}
		else if(bytesRead > pkt->main_transfer_size)
		{
			BKNI_Memcpy(pkt->write_p, g_rs232.buffer, bytesRead - pkt->main_transfer_size);
			if(pkt->additional_transfer_size)
			{
				BKNI_Memcpy(pkt->buffer_start_p, &(g_rs232.buffer[pkt->main_transfer_size]), pkt->additional_transfer_size);		
			}
			else
			{
				BDBG_ERR(("Error : Insufficient CORE buffer space"));
				goto errComplete;
			}
		}
		/* Transfer buffer size must be same to bytesRead always.*/
		hdiStatus = CORERS232RxDataTransferred(bytesRead);
		if (hdiStatus) hdiStatus = BERR_TRACE(hdiStatus);

		/* If we were returned all that we asked for then there is probably more data 
	   	we need to read */
		if (bytesRead == CORE_RX_MAX_REQUEST) {
			moreToRead = true;   
		} else {
			moreToRead = false;
		}
	}


noErrComplete:
errComplete:
    BKNI_ReleaseMutex(g_rs232.hRs232Mutex);
	
}

/****************************************************************************
****************************************************************************/
static void 
BCMRS232_P_TxDataReady(BCMRS232_Handle rs232, int param)
{
    bool bTxSuccess = false;
    BCMRS232_P_TxMessage * txMsg;
    HDI_PL_RS232_TX_COMPLETE payload;

    BDBG_MSG(("BCMRS232_P_TxDataReady"));
    
    BKNI_AcquireMutex(g_rs232.hRs232Mutex);
    
    /* If our Tx Q is empty, we're either done or the TX Q was flushed */
    if (BLST_SQ_EMPTY(&g_rs232.txMessageList)) {
        goto noErrComplete;
    }
    
    txMsg = BLST_SQ_FIRST(&g_rs232.txMessageList);
    if (txMsg->rem_bytes) {
        NEXUS_Error error;
        size_t bytesWritten;
        /* We still have data to send before we're done with this message */
        error = NEXUS_Uart_Write(g_rs232.uart, txMsg->buffer_p, txMsg->rem_bytes, &bytesWritten);
        if (error) {
            error = BERR_TRACE(error);
        } 
        txMsg->rem_bytes -= bytesWritten;
        goto noErrComplete;
    } 

    /* This message is complete */
    payload.request_tag = txMsg->request_tag;
    payload.event_qualifier = txMsg->event_qualifier;

    BLST_SQ_REMOVE_HEAD(&g_rs232.txMessageList, link);
    BLST_SQ_INSERT_HEAD(&g_rs232.txMessagePool, txMsg, link);
    bTxSuccess = true;

    /* Check for more data to send */
    if (!BLST_SQ_EMPTY(&g_rs232.txMessageList)) {
        NEXUS_Error error;
        size_t bytesWritten;
        txMsg = BLST_SQ_FIRST(&g_rs232.txMessageList);
        error = NEXUS_Uart_Write(g_rs232.uart, txMsg->buffer_p, txMsg->num_bytes, &bytesWritten);
        if (error) {
            error = BERR_TRACE(error);
        }
        txMsg->rem_bytes -= bytesWritten;
    }
    
noErrComplete:	
    BKNI_ReleaseMutex(g_rs232.hRs232Mutex);

    if (bTxSuccess) {
        OSQPostToCore(HDI_EV_RS232_TX_COMPLETE, &payload, sizeof(HDI_PL_RS232_TX_COMPLETE));
    }
    
    return;
}

/****************************************************************************
****************************************************************************/
static void 
BCMRS232_P_DataReadyCallback(void * context, int param)
{
    NEXUS_Error err;
    NEXUS_UartStatus status;
    BCMRS232_Handle rs232 = (BCMRS232_Handle)context;
    
    //BDBG_ERR(("Callback %d", param));

    switch (param) {
        case BCMRS232_P_Callback_eRxDataReady:
            BCMRS232_P_RxDataReady(rs232, param);
            break;
        case BCMRS232_P_Callback_eTxDataReady:
            BCMRS232_P_TxDataReady(rs232, param);
            break;
        case BCMRS232_P_Callback_eError:
            NEXUS_Uart_GetStatus(g_rs232.uart, &status);
            BDBG_ERR(("Rx Error - "));
            BDBG_ERR(("RX: %d\n TX: %d\n OV: %d\n FR: %d\n PA: %d", 
                status.rxBytes, status.txBytes, status.rxOverrun, status.rxFrameError, status.rxParityError));
            break;
        default:
            err = BERR_TRACE(NEXUS_INVALID_PARAMETER);
        
    }
}

