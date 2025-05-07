/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 3.0
*  Task/Module Name    :  Internal PSTN Modem
*  File Name           :  in_modem.c
*  Author              :  Will Fookes
*  Originated          :  15Nov2000
*
*  Description         :  Formerly ca_modem.c
*
*                         This module provides a session layer, allowing the
*                         modem to be used by different tasks at different
*                         times (eg. Verifier and IP Stack).
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.13  $$Author:   bharathirajak  $$Date:   May 31 2007 15:54:34  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdinvram.h"
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "apimodem.h"
#include "apiofs.h"
#include "apinvram.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coretask.h"
#include "nvmcore.h"
#include "in_modem.h"
#include "circ_buf.h"
#include "ip_util.h"

#ifdef EXTENDED_NVRAM_SUPPORTED
#include "core_env.h"
#else
#include "core_nv.h"
#endif /* EXTENDED_NVRAM_SUPPORTED */

#include "coredbg.h"

/* #include "hdimodem.h" */   /* HDIPlaceModemOnHook prototype */

#define MAX_ATTEMPTS_TO_RESET_MODEM  2
#define MAX_MODEMPARAMS_RWBYTES      (12)

/*   macros for modem configuration updates   */
#define CA_MODEM_CONFIG_PARAMS_DIAL_TONE_WAIT      (0X0001)
#define CA_MODEM_CONFIG_PARAMS_CARRIER_WAIT        (0X0002)
#define CA_MODEM_CONFIG_PARAMS_DIAL_PAUSE_TIME     (0X0004)
#define CA_MODEM_CONFIG_PARAMS_CARRIER_DETECT_TIME (0X0008)
#define CA_MODEM_CONFIG_PARAMS_CARRIER_LOSS_TIME   (0X0010)
#define CA_MODEM_CONFIG_PARAMS_CONN_INACT_TIME     (0X0020)
#define CA_MODEM_CONFIG_PARAMS_DTMF_INTERVAL       (0X0040)
#define CA_MODEM_CONFIG_PARAMS_PULSE_RATIO         (0x0080)
#define CA_MODEM_CONFIG_PARAMS_MODULATION_TYPE     (0x0100)
#define CA_MODEM_CONFIG_PARAMS_DIALLING_MODE       (0X0200)
#define CA_MODEM_CONFIG_PARAMS_ERR_CORRECTION      (0x0400)
#define CA_MODEM_CONFIG_PARAMS_FLOWCONTROL         (0x0800)
#define CA_MODEM_CONFIG_PARAMS_DATA_COMPRESSION    (0x1000)

#define SET_MODEMPARAM_BYTE_NINE(datacompres,dialmode)   ((datacompres << 4) | (dialmode))
#define GET_DATACOMPRESS(modemparam_nine)    ((modemparam_nine & 0xf0)>>4)
#define GET_DIALMODE(modemparam_nine)         (modemparam_nine & 0x0f)

typedef struct
{
  BOOLEAN apiControl;
  BOOLEAN disabled;
} DISABLEOFFHOOKDET;

/*
 * Set up the Data with Modem Scope
 */

/* Add this to allow conditional compilation for module test harness access. */
#ifdef _MODEM_MTEST
    BOOLEAN Modem_Available_Flag = FALSE;
    UBYTE   Modem_Control_Task = MODEM_INVALID_TASK;
#else
    static  BOOLEAN Modem_Available_Flag = FALSE;
    static  UBYTE   Modem_Control_Task = MODEM_INVALID_TASK;
#endif

static  UBYTE   Modem_Tag_Value = 0;
static  BOOLEAN Modem_Rx_Buffer_In_Use = FALSE;

static const UBYTE phone_digit_expand_table[16] = { '0', '1', '2', '3', '4', '5',
                                                    '6', '7', '8', '9', '#', '*',
                                                    ',', 0, 0,
                                                    0 };

static DISABLEOFFHOOKDET disableOffHookDetect = {FALSE, FALSE};
/*
 * Set up the Data with Global Scope
 */
OS_EVENT    *Modem_Control_Queue = NULL;
OS_EVENT    *MDM_EV_QUEUE;

void        *RxDataBuffer = NULL;

static UBYTE    err_area = NO_ERROR, err_fault = FAULT_NONE;

static STATUS _NewAccessModem(UBYTE *tag, OS_EVENT *task_q, UBYTE *RxBuffer, USHORT BufLen);

/**************************************************************************
 *  FUNCTION:       APIDisableOffHookDetection
 *
 *  FILENAME:       in_modem.c
 *
 *  PARAMETERS:     BOOLEAN disabled
 *
 *  DESCRIPTION:    Stores the API preferred Off Hook detection mode.
 *
 *  RETURNS:        STATUS
 *
***************************************************************************/

STATUS APIDisableOffHookDetection(BOOLEAN disabled)
{
  /* Applied on subsequent use of the modem */
  disableOffHookDetect.disabled = disabled;
  disableOffHookDetect.apiControl = TRUE;
  return (OK);
}

/*******************************************************************************
 *
 *  Function Name : SetExtendedError
 *  Description   : Remember the error codes
 *
 *  Parameters    : area - what we were doing when the fault occurred
 *                    fault - what went wrong
 *  Changes       : static copies of the arameters
 *  Returns       : Nothing
 *
 ******************************************************************************/
void SetExtendedError(UBYTE area, UBYTE fault)
{
#ifdef DW_IW_DEBUG
    debug_error("SEE : ", 2, area, fault);
#endif
    CORESYS_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "SetExtendedError","area = %d, fault = %d",area, fault));

    err_area = area;
    err_fault = fault;
}
/*******************************************************************************
 *
 *  Function Name : GetExtendedError
 *  Description   : Retrieves the error codes
 *
 *  Parameters    : *area - where to put what we were doing when the fault occurred
 *                    *fault - where to put what went wrong
 *  Changes       : Nothing
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS GetExtendedError(UBYTE *area, UBYTE *fault)
{
    *area = err_area;
    *fault = err_fault;

    return OK;
}

static STATUS _NewAccessModem(UBYTE *tag, OS_EVENT *task_q, UBYTE *RxBuffer, USHORT BufLen)
{
    LINE_STATUSES line_status;
    STATUS status = OK;

    if (disableOffHookDetect.apiControl == TRUE)
    {
      /* Apply API Off Hook detection mode */
      (void)HDIDisableOffHookDetection(disableOffHookDetect.disabled);
    }

    /*
     * Get the current line status of the modem
     */
    status = (STATUS)HDIGetLineStatus(&line_status);
    /*
     * There is no modem in the box, return FEATURE_NOT_SUPPORTED
     * to the calling process
     */
    if (status == FEATURE_NOT_SUPPORTED)
    {
      SetExtendedError(FAULT_DIALLING, ERR_MISSING_HARDWARE);
    }
    else if (status == OK)
    {
        if (line_status == LINE_IN_USE_OTHER)
        {
            /*
             * The telephone line is being used by another user - try later
             */
            status = MODEM_LINE_BUSY;
            SetExtendedError(FAULT_DIALLING, ERR_BUSY_LINE);
        }
        else
        {
            if ((line_status == LINE_IN_USE_NOT_CONNECTED) ||
                 (line_status == LINE_IN_USE_CONNECTED))
            {
                /*
                 * There is a fault with the modem, try resetting it to
                 * correct the fault. Make 2 attempts only.
                 */
                if (ResetModem(Modem_Tag_Value) != OK)
                {
                    if (ResetModem(Modem_Tag_Value) != OK)
                    {
                        status = HARDWARE_ERROR;
                        SetExtendedError(FAULT_DIALLING, ERR_HARDWARE);
                    }
                }
                (void)HDIGetLineStatus(&line_status);
                if(status == OK && line_status != LINE_NOT_IN_USE)
                {/* Reset worked, but we still couldn't get a free line */
                    SetExtendedError(FAULT_DIALLING, ERR_BUSY_LINE);
                    status = MODEM_LINE_BUSY;
                }
            }

            if (status == OK)
            {
                /*
                 * Now have ownership of the modem, it is ON_HOOK and ready
                 * Initialise the buffer and save its address
                 */

                RxDataBuffer = CB_INIT(RxBuffer, BufLen);  /* initialise as circular buffer (if poss) */

                /*
                 * Ensure that Modem_Tag_Value has a new non-zero value
                 */
                while (++Modem_Tag_Value == 0)
                {
                  /* loop performs double-increment when wrapping,
                     to avoid returning a zero tag value */
                }

                Modem_Control_Task = OSGetTaskID();

                Modem_Control_Queue = task_q;

                /*
                 * Pass back Modem_Tag_Value in the *tag parameter
                 */
                if (tag != 0)
                {
                    (*tag) = Modem_Tag_Value;
                }
            }
        }
    }

    return(status);
}


/*
 *  Function:       AccessModem
 *
 *  FILENAME:       modem15.c
 *
 *  PARAMETERS:     UBYTE *tag
 *                  UBYTE *RxBuffer
 *                  USHORT BufLen
 *                  USHORT timeout
 *
 *  DESCRIPTION:    This function is used to gain sole access to the modem within
 *                  the IRD, the calling process will be passed a unique tag for
 *                  modem access, and the circular buffer for data receipt will be
 *                  setup.
 *
 *  RETURNS:        Status
 *
 */

STATUS NewAccessModem(UBYTE *tag, OS_EVENT *task_q, UBYTE *RxBuffer, USHORT BufLen,
                   USHORT timeout)
{
    STATUS          status = OK;
    UBYTE           cur_task;
    UBYTE           err;

    /*
     * Check the incoming pointers
     */
    if ((task_q == NULL) || (tag == NULL))
    {
        status = MODEM_INVALID_PARAMETER;
        SetExtendedError(FAULT_DIALLING, ERR_INTERNAL);
    }
    else
    {
        /*
         * The modem control task is NOT UNUSED
         */
        if (Modem_Control_Task != MODEM_INVALID_TASK)
        {
            /*
             * Get the current task ID and compare it with the process that has
             * current control of the modem
             */
            cur_task = OSGetTaskID();
            if (Modem_Control_Task == cur_task)
            {
                status = ALREADY_GOT_MODEM_CONTROL;/* Not an error */
            }
        }
    }

    if (status == OK)
    {
        /*
         * Get the Modem Semaphore
         */
        OSSemPend(modem_sem, timeout, &err);
        if (err == OS_NO_ERR)
        {
            /*
             * The modem has not been released within the required time
             */
            if ((status = _NewAccessModem(tag, task_q, RxBuffer, BufLen)) != OK)
            {
                /* if attemp to acces failed, post semaphore back to not preclude future access */
                OSSemPost(modem_sem);
            }
        }
        else /* OS_TIMEOUT */
        {
            status = ALREADY_IN_USE;
            SetExtendedError(FAULT_DIALLING, ERR_BUSY_MODEM);
        }
    }

    return(status);
}



/*
 *  FUNCTION:       ModemGetLineStatus
 *
 *  FILENAME:       modem15.c
 *
 *  PARAMETERS:     UBYTE tag
 *                  LINE_STATUSES *line_status
 *
 *  DESCRIPTION:    This function will return the Modem Line Status
 *
 *  RETURNS:        Status
 *
 */

STATUS NewModemGetLineStatus(UBYTE tag, LINE_STATUSES *line_status)
{
    STATUS status = TAG_ERROR;

        /*
         * Get the line status of the modem.
         * line_status is checked at HDI level.
         */
        status = (STATUS)HDIGetLineStatus(line_status);

    return(status);
}



/*
 *  FUNCTION:       ModemDialNumber
 *
 *  FILENAME:       modem15.c
 *
 *  PARAMETERS:     UBYTE tag
 *                  UBYTE *number
 *                  MODEM_DIAL_METHODS Dial_Method
 *                  CONNECTION_SPEEDS *connection_speed
 *
 *  DESCRIPTION:    This function will be used to take the modem off hook and
 *                  dial a number
 *
 *  RETURNS:        Status
 *
 */

STATUS NewModemDialNumber(  UBYTE tag, UBYTE *tel_number, MODEM_DIAL_METHODS Dial_Method,
                            CONNECTION_SPEEDS *connection_speed )
{
    HDI_PL_MODEM_DIAL_STATUS  *dial_payload;
    STATUS              status = OK;
    MODEM_PARAMS        current_modem_config;
    TELEPHONE_NUMBERS   current_phone_nos;
    OSMsg               *mdm_msg;
    UBYTE               number_to_dial[PREFIX_NUMBER_SIZE + TELEPHONE_NUMBER_SIZE + 1] = {0}; /* set whole array to NULL */
    UBYTE               err;
    UBYTE prefix_copy_len;

    /*
     * Check the incoming pointers
     */
    if (connection_speed == NULL)
    {
        status = MODEM_INVALID_PARAMETER;
    }

    if (tag != Modem_Tag_Value)
    {
        status = TAG_ERROR;
    }

    if (status == OK)
    {
        status = GetCaModemConfigure(&current_modem_config, &current_phone_nos);
    }

    if (status == OK)
    {
        if (current_phone_nos.prefix_number[0] == 0)
        {
            prefix_copy_len = 0;    /* no prefix */
        }
        else
        {
            if (current_phone_nos.prefix_number[1] == 0)
            {
                prefix_copy_len = 1;    /* one prefix digit */
            }
            else
            {
                prefix_copy_len = 2;    /* two prefix digits */
            }
        }
        switch(Dial_Method)
        {
            case USE_PULSE_MODE:
            case USE_TONE_MODE:
            case USE_AUTO_MODE:
                    if (current_modem_config.dialling_mode != (DIAL_MODE)Dial_Method)
                    {
                        /*
                         * The default dial method is different from the
                         * requested method, so update modem configuration
                         * with the new Dial_Method
                         */
                        current_modem_config.dialling_mode = (DIAL_MODE)Dial_Method;
                        SetCaModemConfigure(&current_modem_config, &current_phone_nos);
                    }
                break;
            case USE_DEFAULT:
            default:
                break;
        }
       /*
        * construct full telephone number with dial prefix stored in NVRAM
        * and ...
        */
        memcpy(number_to_dial, current_phone_nos.prefix_number, prefix_copy_len);
        if (*tel_number == '\0')
        {
            /* if telephone number passed in 'tel_number' is NULL, use number stored in NVRAM */
            strcat((char *)&number_to_dial[prefix_copy_len], current_phone_nos.dial_number);
        }
        else
        {
            /* else, use telephone number passed in 'tel_number' */
            strcat((char *)&number_to_dial[prefix_copy_len], (char *)tel_number);
        }

        /*
         * Ensure the Modem Queue is empty
         */
        do
        {
            mdm_msg = OSQPend(MDM_EV_QUEUE, 1, &err);
            if (err != OS_TIMEOUT)
            {
                OSFreeMsgBuffer(mdm_msg);
            }
        }
        while( err != OS_TIMEOUT);

        status = (STATUS)HDIDialNumber(number_to_dial);

        if (status == OK)
        {
            /*
             * Pend for HDI_EV_MODEM_DIAL_STATUS event
             */
            for (;;)
            {
                mdm_msg = OSQPend(MDM_EV_QUEUE, MODEM_QUE_TIMEOUT, &err);

                if (err)
                {
                    /* No event received within the timeout period */
                    status = MODEM_OS_ERROR;
                    break;
                }
                if (mdm_msg->msg_ev == HDI_EV_MODEM_DIAL_STATUS)
                {
                    /* received event */
                    break;
                }

                OSFreeMsgBuffer(mdm_msg);
            }

            if (status == OK)
            {
                dial_payload = mdm_msg->msg_pl;

                switch(dial_payload->connection_status)
                {
                    case CONNECTED:
                            /*
                             * The modem has successfully connected,
                             * pass connection speed (contained
                             * in dial_payload->connection_speed) back to the
                             * calling task
                             */
                            status = OK;
                            *connection_speed = dial_payload->connection_speed;
                        break;
                    case NO_DIALTONE:   /* The modem could not detect a dial tone */
                            status = MODEM_NO_DIAL_TONE;
                        break;
                    case BUSY:
                    case LINE_IN_USE:   /* The line is busy */
                            status = MODEM_LINE_BUSY;
                        break;
                    case NO_CARRIER:    /* The modem could not detect a carrier signal */
                            status = MODEM_NO_CARRIER;
                        break;
                    case NO_ANSWER:
                    case NO_CONNECTION: /* The modem was unable to make a connection */
                            status = MODEM_NO_CONNECTION;
                        break;
                    case MODEM_FAULT:
                    default:
                            status = NOT_OK;
                        break;
                }
                /* finally release message buffer */
                OSFreeMsgBuffer(mdm_msg);
            }
        }
    }
    return(status);
}



/*
 *  FUNCTION:       ModemTxBuffer
 *
 *  FILENAME:       modem15.c
 *
 *  PARAMETERS:     UBYTE tag
 *                  UBYTE *TxDataBuffer
 *                  USHORT TxBufferLen
 *                  TAG Tx_Tag
 *
 *  DESCRIPTION:    This function will be called to request the modem to transmit
 *                  a buffer of a pre-determined size. It can handle up to 8
 *                  simultaneous requests. The event HDI_EV_MODEM_TX_COMPLETE will
 *                  be posted to the calling process, on completion, and it will
 *                  be up to that process to handle this event in the correct
 *                  manner.
 *
 *  RETURNS:        Status
 *
 */
STATUS NewModemTxBuffer(UBYTE tag, UBYTE *TxDataBuffer, USHORT TxBufferLen, TAG Tx_Tag)
{
    STATUS status = TAG_ERROR;

    if (tag == Modem_Tag_Value)
    {
        if (TxBufferLen == 0)
        {
            /*
             * Transmit 0 bytes ????
             */
            status = INVALID_TX_SIZE;
        }
        else
        {
            /*
             * Pass the transmit request to the driver, using modem tag as
             * the event qualifier
             */
            status = (STATUS)HDIRequestModemTx(TxDataBuffer, TxBufferLen,
                                               Tx_Tag, tag);
        }
    }

    return(status);
}



/*
 *  FUNCTION:       ReleaseModem
 *
 *  FILENAME:       modem15.c
 *
 *  PARAMETERS:     UBYTE tag
 *                  LINE_STATUSES *line_status
 *
 *  DESCRIPTION:    This function ill place the modem on hook, release the
 *                  Tx and Rx buffers and post the modem semaphore
 *
 *  RETURNS:        Status
 *
 */

STATUS ReleaseModem(UBYTE tag, MODEM_HOOK_STATUSES *modem_status)
{
    STATUS status = OK;

    if (modem_status == NULL)
    {
        status = MODEM_INVALID_PARAMETER;
    }
    else if (tag != Modem_Tag_Value)
    {
        status = TAG_ERROR;
    }

    if (status == OK)
    {
        /*
         * Place the modem back on hook, releasing all Tx and Rx Buffers
         */
        status = (STATUS)HDIPlaceModemOnHook(modem_status);

        if ((status != FEATURE_NOT_SUPPORTED) && (modem_status != NULL))
        {
            if ((status != OK) || (*modem_status != MODEM_ON_HOOK))
            {
                /*
                 * There is a fault with the modem, try resetting it to
                 * correct the fault. Make 2 attempts only.
                 */
                status = ResetModem(Modem_Tag_Value);
                if (status != OK)
                {
                    status = ResetModem(Modem_Tag_Value);
                    if (status != OK)
                    {
                        status = HARDWARE_ERROR;
                    }
                }
            }
        }
        if ((disableOffHookDetect.apiControl == TRUE) &&
            (disableOffHookDetect.disabled == FALSE))
        {
          /* Re-enable Off Hook detection after modem use */
          (void)HDIDisableOffHookDetection(FALSE);
        }

        /*
         * Set the Control Task flag back to INVALID_TASK,
         * Release the RxDataBuffer and Post the modem
         * semaphore to release the resource
         */
        Modem_Control_Task = MODEM_INVALID_TASK;
        Modem_Control_Queue  = NULL;
        RxDataBuffer = NULL;
        (void)OSSemPost(modem_sem);
    }
    return(status);
}



/*
 *  FUNCTION:       ResetModem
 *
 *  FILENAME:       modem15.c
 *
 *  PARAMETERS:     UBYTE tag
 *
 *  DESCRIPTION:    This function will perform a Hardware Reset of the Modem
 *
 *  RETURNS:        Status
 *
 */

STATUS ResetModem(UBYTE tag)
{
    MODEM_PARAMS config;
    TELEPHONE_NUMBERS phone_nos;
    HDI_PL_MODEM_RESET_COMPLETE   *reset_payload;
    STATUS                  status = TAG_ERROR;
    OSMsg                   *mdm_msg;
    UBYTE                   err;

    /*
     * Check the incoming pointers
     */
    if (tag == Modem_Tag_Value)
    {
        /*
         * Ensure the Modem Queue is empty
         */
        do
        {
            mdm_msg = OSQPend(MDM_EV_QUEUE, 1, &err);
            if (err != OS_TIMEOUT)
            {
                OSFreeMsgBuffer(mdm_msg);
            }
        }
        while( err != OS_TIMEOUT);

        status = (STATUS)HDIResetModem();
        if (status == OK)
        {
            /*
             * Pend on the RESET_COMPLETE event
             */
            do
            {
                mdm_msg = OSQPend(MDM_EV_QUEUE, MODEM_QUE_TIMEOUT, &err);

                if (err == OS_TIMEOUT)
                {
                    /*
                     * No event received within the timeout period
                     */
                    status = MODEM_OS_ERROR;
                    break;
                }
                else if (mdm_msg->msg_ev != HDI_EV_MODEM_RESET_COMPLETE)
                {
                    OSFreeMsgBuffer(mdm_msg);
                }
            }
            while( mdm_msg->msg_ev != HDI_EV_MODEM_RESET_COMPLETE);

            if (status != MODEM_OS_ERROR)
            {
                reset_payload = mdm_msg->msg_pl;

                if (reset_payload->modem_health_state == MODEM_FAIL)
                {
                    /*
                     * An error occurred during the Modem Reset
                     */
                    if (reset_payload->modem_hook == MODEM_OFF_HOOK)
                    {
                        status = MODEM_FAIL_OFF_HOOK;
                    }
                    else
                    {
                        status = MODEM_FAIL_ON_HOOK;
                    }
                }
                else
                {
                    if (reset_payload->modem_hook == MODEM_OFF_HOOK)
                    {
                        /*
                         * The Modem is still off hook, which is an
                         * error condition
                         */
                        status = MODEM_FAIL_OFF_HOOK;
                    }
                    else
                    {
                        /*
                         * Modem was reset successfully, reset configuration
                         */
                        status = OK;
                        if (GetCaModemConfigure(&config, &phone_nos) == OK)
                        {
                            config.update_mask=0x0FFF;
                            (void)HDISetModemParameters(&config);
                        }
                    }
                }

                OSFreeMsgBuffer(mdm_msg);
            }
        }
    }
    return(status);
}

/*
 *  FUNCTION        CORERequestRxDataBuffer
 *
 *  FILENAME:       modem15.c
 *
 *  PARAMETERS:     UBYTE length
 *                  PACKET_TRANSFER_PARAMS *buffer_params_p
 *
 *  DESCRIPTION:    This function will provide the modem dirvers with a buffer
 *                  in which to store incoming data from the modem. It will
 *                  work in co-operation with its sister function
 *                  COREModemRxDataTransferred.
 *
 *  RETURNS:        Status
 *
 */

STATUS CORERequestModemRxDataBuffer(UBYTE length, PACKET_TRANSFER_PARAMS *buffer_params_p)
{
    STATUS status;
    USHORT partlen;

    CORESYS_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CORERequestModemRxDataBuffer","start length: %d ",length));

    if (!RxDataBuffer)
    {
        status = NOT_OK;
    }
    else if (Modem_Rx_Buffer_In_Use == TRUE)
    {
        status = INCOMPLETE_TRANSFER;
    }
    else if ((length < 16) || (!buffer_params_p))
    {
        status = PARAMETER_ERROR;
    }
    else if (length > CB_ROOM(RxDataBuffer))
    {
        status = NO_SPACE;
    }
    else
    {
        Modem_Rx_Buffer_In_Use = TRUE;

        partlen  = CB_INBUFFTOEND(RxDataBuffer);

        if (partlen > length)
        {
          partlen = length;
        }

        /* IMPORTANT: note that we do NOT adjust the buffer pointers until
           the Driver returns the buffer to us (see COREModemRxDataTransferred) */

        buffer_params_p->write_p = CB_INPOINTER(RxDataBuffer);
        buffer_params_p->main_transfer_size = partlen;
        buffer_params_p->buffer_start_p = CB_STARTPOINTER(RxDataBuffer);
        buffer_params_p->additional_transfer_size = length - partlen;

        status = OK;
    }

    CORESYS_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CORERequestModemRxDataBuffer","end status: %d ",status));

    return(status);
}

/*
 *  FUNCTION:       COREModemRxDataTransferred
 *
 *  FILENAME:       modem15.c
 *
 *  PARAMETERS:     USHORT num_bytes_transferred
 *
 *  DESCRIPTION:    This function will inform the CORE that there is data
 *                  available which has been received by the modem. It will
 *                  work in co-operation with its sister function
 *                  CORERequestRxDataBuffer.
 *
 *  RETURNS:        Status
 *
 */

STATUS COREModemRxDataTransferred(USHORT num_bytes_transferred)
{
  CORE_PL_RX_DATA_AVAILABLE payload;
  STATUS status;

  CORESYS_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "COREModemRxDataTransferred",
    "start num_bytes_transferred: %d ",num_bytes_transferred));

  if (!RxDataBuffer)
  {
      status = NOT_OK;
  }
  else if (Modem_Control_Task == MODEM_INVALID_TASK)
  {
      status = NOT_OK;
  }
  else if (Modem_Rx_Buffer_In_Use == FALSE)
  {
      status = INCOMPLETE_TRANSFER;
  }
  else
  {
    /* Increment the buffer's write pointer (see CORERequestModemRxDataBuffer) */
    CB_MOVEINPOINTER(RxDataBuffer, num_bytes_transferred);
    /*
     * Reset the Modem_Rx_Buffer_In_Use to False
     */
    Modem_Rx_Buffer_In_Use = FALSE;

    /* Post the CORE_EV_RX_DATA_AVAILABLE event to the core */
    payload.pq = RxDataBuffer;
    payload.num_bytes_ready = num_bytes_transferred;

    CORESYS_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "COREModemRxDataTransferred",
      "CORE_EV_RX_DATA_AVAILABLE posting %d",num_bytes_transferred));

    OSQPostToCore(CORE_EV_RX_DATA_AVAILABLE, &payload, sizeof(payload));

    status = OK;
  }

  CORESYS_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "COREModemRxDataTransferred","end status: %d ",status));

  return(status);
}

/*
 *  FUNCTION:       InitialiseModem
 *
 *  FILENAME:       modem15.c
 *
 *  PARAMETERS:     HDI_PL_MODEM_RESET_COMPLETE *msg_payload
 *
 *  DESCRIPTION:    This function will initialise the Modem Shadow RAM,
 *                  and Hardware with the values it retrieves from NvRAM.
 *                  If there is invalid Data in NvRAM, then it will reset
 *                  the data in NvRAM  to "factory defaults".
 *
 *  RETURNS:        STATUS
 *
 */
STATUS InitialiseModem (HDI_PL_MODEM_RESET_COMPLETE *msg_payload)
{
    int reset_modem_attempts = 0;
    STATUS              status = OK;
    UBYTE               tag;
    MODEM_PARAMS        config;
    TELEPHONE_NUMBERS   phone_nos;
    MODEM_HOOK_STATUSES modem_hook_status;


    if (msg_payload == NULL)
    {
        status = MODEM_INVALID_PARAMETER;
    }
    else
    {
        if (msg_payload->modem_health_state == MODEM_FAIL)
        {
            Modem_Available_Flag = FALSE;
        }
        else
        {
            Modem_Available_Flag = TRUE;

            status = _NewAccessModem(&tag, NULL, NULL, 0);
            /*
             * CQ 6295 - Modem is not initialised if line
             * is busy when STB powers up.
             */
            if ( (status == OK) || (status == MODEM_LINE_BUSY ) )
            {
                status = GetNvModemParameters(&config);

                if(status == OK)
                {
                    if((config.dial_tone_wait < 5) || (config.dial_tone_wait > 7))
                        status = NOT_OK;
                }

                if (status == OK)
                {
                    status = GetNvModemPhoneNumbers(&phone_nos);
                }

                if (status != OK)
                {
                    config.dial_tone_wait      = 5;/* 5 seconds */
                    config.carrier_wait        = 40;/* 40 seconds */
                    config.dial_pause_time     = 4;/* 4 secs */
                    config.carrier_detect_time = 6;/* 0.6 secs */
                    config.carrier_loss_time   = 14;/* 1.4 secs */
                    config.conn_inact_time     = 30;/* 300 secs */
                    config.dtmf_interval       = 90;/* 0.09 secs */
                    config.pulse_ratio         = RATIO_39_61;  /* Default for USA/Canada */
                    config.modulation_type     = AUTO_MOD;
                    /*
                     * CQ 8124
                     * Default modem dialling mode set to TONE to work around race
                     * condition between INIT_Application and InitialiseModem.
                     * Same fix applies to Core 3.5.
                        config.dialling_mode       = AUTO_DIAL_MODE;
                     */
                    config.dialling_mode       = TONE_DIAL_MODE;
                    config.error_correction    = AUTO_ERROR_CORRECTION;
                    config.flow_control        = NO_MODEM_FLOW_CONTROL;
                    config.update_mask         = 0xFFF;        /*Not Strored in NVRAM */
                    config.data_compression    = NO_COMPRESSION;

                    /* Set the phone number structure to '0' */
                    memset((void *)&phone_nos, 0, sizeof(TELEPHONE_NUMBERS));

                    (void)SetNvModemParameters(&config);
                    (void)SetNvModemPhoneNumbers(&phone_nos);
                }

                /*
                 * Setup the modem with the configuration values
                 */
                config.update_mask         = 0xFFF;        /*Not Stored in NVRAM */

                while (((status = HDISetModemParameters(&config)) == NOT_OK) &&
                    (reset_modem_attempts++ < MAX_ATTEMPTS_TO_RESET_MODEM))
                {
                    /*
                     * A failure has occurred.  Attempt to reset the modem.
                     */
                    ResetModem(tag);
                }
                if (status != NOT_OK)
                {
                    ReleaseModem(tag, &modem_hook_status);
                }
                else
                {
                    /*
                     * A modem failure.  Hard-set the modem to be unavailable.
                     */
                    Modem_Available_Flag = FALSE;
                    (void)OSSemPost(modem_sem);
                }
            }
        }
    }
    return(status);
}


/*
 *  FUNCTION:       SetCaModemConfigure
 *
 *  FILENAME:       modem15.c
 *
 *  PARAMETERS:     MODEM_PARAMS *configuration
 *                  TELEPHONE_NUMBERS *phone_nos
 *
 *  DESCRIPTION:    This function will test the incoming modem configuration
 *                  and provided it is valid, store the new config in NvRAM while
 *                  also writeing it to the modem.
 *
 *  RETURNS:        STATUS
 *
 */

STATUS SetCaModemConfigure (MODEM_PARAMS *configuration, TELEPHONE_NUMBERS *phone_nos)
{
    STATUS status = MODEM_INVALID_PARAMETER;
    UBYTE  len_telephone_no, len_prefix_no;
    UBYTE  iloop;
    UBYTE  *char_ptr;
    MODEM_PARAMS NvModemconfiguration;

    /*
     * Check the incoming pointers
     */
    if ((configuration != NULL) && (phone_nos != NULL))
    {
        status =  TestModemDialToneWaitTime(configuration->dial_tone_wait);
        if (status != OK)
        {
            status = MODEM_INVALID_PARAMETER;
        }
    }

    if ((status == OK) && (configuration != NULL))
    {
        if ( configuration->carrier_wait > 59 )
        {
            status = MODEM_INVALID_PARAMETER;
        }
    }

    if ((status == OK) && (configuration != NULL))
    {
        if (configuration->dial_pause_time != 4)
        {
/*            status = MODEM_INVALID_PARAMETER;*/
        }
    }

    /* Other parameter either range 0 - 255 (therefore no check) OR PACE STB cannot do */
    if ((status == OK) && (configuration != NULL))
    {
        if ( (configuration->modulation_type == V_22_MOD) ||
             (configuration->modulation_type == V_22_BIS_MOD)  ||
             (configuration->modulation_type == BELL_212A_MOD) ||
             (configuration->modulation_type == BELL_103_MOD)  ||
             (configuration->modulation_type == AUTO_MOD)  ||
             (configuration->modulation_type == V_34_MOD)  ||
             (configuration->modulation_type == V_32_MOD)  ||
             (configuration->modulation_type == V_32_BIS_MOD)  ||
             (configuration->modulation_type == V_90_MOD))
        {
            status = OK;
        }
        else
        {
/*            status = MODEM_INVALID_PARAMETER;*/
        }
    }

    if ((status == OK) && (configuration != NULL))
    {
        if ( (configuration->dialling_mode == PULSE_DIAL_MODE) ||
             (configuration->dialling_mode == TONE_DIAL_MODE)  ||
             (configuration->dialling_mode == AUTO_DIAL_MODE) )
        {
            status = OK;
        }
        else
        {
            status = MODEM_INVALID_PARAMETER;
        }
    }

    if ((status == OK) && (configuration != NULL))
    {
        if ( (configuration->error_correction == NO_ERROR_CORRECTION) ||
             (configuration->error_correction == V_42_ERROR_CORRECTION)  ||
             (configuration->error_correction == AUTO_ERROR_CORRECTION) )
        {
            status = OK;
        }
        else
        {
            status = MODEM_INVALID_PARAMETER;
        }
    }

    if ((status == OK) && (configuration != NULL))
    {
        if ( (configuration->flow_control == NO_MODEM_FLOW_CONTROL) ||
             (configuration->flow_control == SW_MODEM_FLOW_CONTROL) )
        {
            status = OK;
        }
        else
        {
            status = MODEM_INVALID_PARAMETER;
        }
    }

    if ((status == OK) && (configuration != NULL))
    {
        if ( (configuration->data_compression == NO_COMPRESSION)  ||
             (configuration->data_compression == V_42_BIS_COMPRESSION)  ||
             (configuration->data_compression == AUTO_DATA_COMPRESSION) ||
             (configuration->data_compression == MNP5_DATA_COMPRESSION)  )
        {
            status = OK;
        }
        else
        {
            status = MODEM_INVALID_PARAMETER;
        }
    }
    if (status == OK)
    {
        if (phone_nos->prefix_number[0] == 0)
        {
            len_prefix_no = 0;          /* no prefix */
        }
        else
        {
            if (phone_nos->prefix_number[1] == 0)
            {
                len_prefix_no = 1;      /* one prefix digit */
            }
            else
            {
                len_prefix_no = 2;      /* two prefix digits */
            }
        }
        if (len_prefix_no > PREFIX_NUMBER_SIZE)
        {
            status = MODEM_INVALID_PARAMETER;
        }
        else
        {
            iloop = 0;      /* NULL is allowed but relies upon previous code to operate correctly */
            while ( (iloop < len_prefix_no) && (status == OK) && (configuration != NULL))
            {
                if (configuration->dialling_mode == TONE_DIAL_MODE)
                {
                    char_ptr = (UBYTE *) strpbrk(  &(phone_nos->prefix_number[iloop]),
                                                   "0123456789,#*");
                }
                else
                {                                          /* # and * not allowed on PULSE or AUTO */
                    char_ptr = (UBYTE *) strpbrk(  &phone_nos->prefix_number[iloop],
                                                   "0123456789,");
                }

                /*
                 * if the telephone prefix number contains invalid digits, then return an error status
                 */
                if ( (char_ptr == NULL) || (char_ptr != ((UBYTE *) &phone_nos->prefix_number[iloop])) )
                {
                    status = MODEM_INVALID_PARAMETER;
                }
                iloop++;
            }
        }
    }

    if (status == OK)
    {
        len_telephone_no = (UBYTE) strlen( &(phone_nos->dial_number[0]) );
        if (len_telephone_no > TELEPHONE_NUMBER_SIZE)
        {
            status = MODEM_INVALID_PARAMETER;
        }
        else
        {
            iloop=0;
            while ( (iloop < len_telephone_no) && (status == OK) && (configuration != NULL) )
            {
                if (configuration->dialling_mode == TONE_DIAL_MODE)
                {
                    char_ptr = (UBYTE *) strpbrk(  &phone_nos->dial_number[iloop],
                                                   "0123456789,#*");
                }
                else
                {                                      /* # and * not allowed on PULSE */
                    char_ptr = (UBYTE *) strpbrk(  &phone_nos->dial_number[iloop],
                                                   "0123456789,");
                }

                /*
                 * If the telephone number contains invalid digits, then return an error status
                 */
                if ( (char_ptr == NULL) || (char_ptr != (UBYTE *)&(phone_nos->dial_number[0 + iloop])) )
                {
                    status = MODEM_INVALID_PARAMETER;
                }
                iloop++;
            }
        }
    }

    /* Update the phone numbers in NVRAM */
    if ((status == OK) && (phone_nos != NULL))
    {
        /* Writing the NVRAM */
        (void)SetNvModemPhoneNumbers(phone_nos);
    }

    if ((status == OK) && (configuration != NULL))
    {
        /*
         * Send the Modem Configuration to the Hardware Drivers
         */
        status = GetNvModemParameters(&NvModemconfiguration);
        if(status == OK)
        {
            configuration->update_mask = 0;
            if(NvModemconfiguration.dial_tone_wait != configuration->dial_tone_wait)
            {
                configuration->update_mask |= CA_MODEM_CONFIG_PARAMS_DIAL_TONE_WAIT;
            }
            if(NvModemconfiguration.carrier_wait != configuration->carrier_wait)
            {
                configuration->update_mask |= CA_MODEM_CONFIG_PARAMS_CARRIER_WAIT;
            }
            if(NvModemconfiguration.dial_pause_time != configuration->dial_pause_time)
            {
                configuration->update_mask |= CA_MODEM_CONFIG_PARAMS_DIAL_PAUSE_TIME;
            }
            if(NvModemconfiguration.carrier_detect_time != configuration->carrier_detect_time)
            {
                configuration->update_mask |= CA_MODEM_CONFIG_PARAMS_CARRIER_DETECT_TIME;
            }
            if(NvModemconfiguration.carrier_loss_time != configuration->carrier_loss_time)
            {
                configuration->update_mask |= CA_MODEM_CONFIG_PARAMS_CARRIER_LOSS_TIME;
            }
            if(NvModemconfiguration.conn_inact_time != configuration->conn_inact_time)
            {
                configuration->update_mask |= CA_MODEM_CONFIG_PARAMS_CONN_INACT_TIME;
            }
            if(NvModemconfiguration.dtmf_interval != configuration->dtmf_interval)
            {
                configuration->update_mask |= CA_MODEM_CONFIG_PARAMS_DTMF_INTERVAL;
            }
            if(NvModemconfiguration.pulse_ratio!= configuration->pulse_ratio)
            {
               configuration->update_mask |= CA_MODEM_CONFIG_PARAMS_PULSE_RATIO;
            }
            if(NvModemconfiguration.modulation_type!= configuration->modulation_type)
            {
               configuration->update_mask |= CA_MODEM_CONFIG_PARAMS_MODULATION_TYPE;
            }
            if(NvModemconfiguration.dialling_mode != configuration->dialling_mode)
            {
                configuration->update_mask |= CA_MODEM_CONFIG_PARAMS_DIALLING_MODE;
            }
            if(NvModemconfiguration.error_correction!= configuration->error_correction)
            {
                configuration->update_mask |= CA_MODEM_CONFIG_PARAMS_ERR_CORRECTION;
            }
            if(NvModemconfiguration.flow_control != configuration->flow_control)
            {
               configuration->update_mask |= CA_MODEM_CONFIG_PARAMS_FLOWCONTROL;
            }
            if(NvModemconfiguration.data_compression != configuration->data_compression)
            {
               configuration->update_mask |= CA_MODEM_CONFIG_PARAMS_DATA_COMPRESSION;
            }
        }
        else
        {
            configuration->update_mask=0x0FFF; /* Not stored in NVRAM - SJG */
        }

        if(configuration->update_mask != 0)
        {
            status = (STATUS)HDISetModemParameters(configuration);

            if (status == OK)
            {
                /*
                 * Store the updated Modem Configuration in NvRAM
                 */
                (void)SetNvModemParameters (configuration);
            }
        }
    }
    return (status);
}



/*
 *  FUNCTION:       APISetCaModemConfigure
 *
 *  FILENAME:       modem15.c
 *
 *  PARAMETERS:     MODEM_PARAMS *configuration
 *                  TELEPHONE_NUMBERS *phone_nos
 *
 *  DESCRIPTION:    This function will test the incoming modem configuration
 *                  and provided it is valid, store the new config in NvRAM while
 *                  also writing it to the modem.
 *
 *  RETURNS:        STATUS
 *
 */

STATUS APISetCaModemConfigure (MODEM_PARAMS *configuration,    TELEPHONE_NUMBERS *phone_nos)
{
    STATUS status;

    status = SetCaModemConfigure (configuration, phone_nos);

    return(status);
}



/*
 *  FUNCTION:       GetCaModemConfigure
 *
 *  FILENAME:       modem15.c
 *
 *  PARAMETERS:     MODEM_PARAMS *configuration
 *                  TELEPHONE_NUMBERS *phone_nos
 *
 *  DESCRIPTION:    This function will test the incoming modem configuration
 *                  and provided it is valid, store the new config in NvRAM while
 *                  also writeing it to the modem.
 *
 *  RETURNS:        STATUS
 *
 */

STATUS GetCaModemConfigure(MODEM_PARAMS *configuration, TELEPHONE_NUMBERS *phone_nos)
{
     STATUS status = FEATURE_NOT_SUPPORTED;

    /*
     * Verify the Modem is supported
     */
    if (Modem_Available_Flag == TRUE)
    {
        /*
         * Check the incoming pointers
         */
        if ((configuration == NULL) || (phone_nos == NULL))
        {
            status = MODEM_INVALID_PARAMETER;
        }
        else
        {
            /*
             * Get modem parameters
             */
            status = GetNvModemParameters(configuration);
        }
    }


#ifdef UEC_WORKAROUNDS
    /*
     * Temp fix mod type to V22bis while drivers are fixed in XTV
     * Makes CRP/SRP more reliable  (temp fix??  Yeah right....)
     */
    configuration->modulation_type     = V_22_BIS_MOD;
#endif


    if ((status == OK) && (configuration != NULL))
    {
        status =  TestModemDialToneWaitTime(configuration->dial_tone_wait);
        if (status != OK)
        {
            status = MODEM_INVALID_PARAMETER;
        }
    }

    if ((status == OK) && (configuration != NULL))
    {
        if ( configuration->carrier_wait > 59 )
        {
            status = MODEM_INVALID_PARAMETER;
        }
    }

    if ((status == OK) && (configuration != NULL))
    {
        if (configuration->dial_pause_time != 4)
        {
/*            status = MODEM_INVALID_PARAMETER;*/
        }
    }

    /* other parameter either range 0 - 255 (therefore no check) OR PACE STB cannot do */

    if ((status == OK) && (configuration != NULL))
    {
        if ( (configuration->modulation_type == V_22_MOD) ||
             (configuration->modulation_type == V_22_BIS_MOD)  ||
             (configuration->modulation_type == BELL_212A_MOD) ||
             (configuration->modulation_type == BELL_103_MOD)  ||
             (configuration->modulation_type == AUTO_MOD) ||
             (configuration->modulation_type == V_34_MOD) ||
             (configuration->modulation_type == V_32_BIS_MOD) ||
             (configuration->modulation_type == V_32_MOD) ||
             (configuration->modulation_type == V_90_MOD) )
        {
            status = OK;
        }
        else
        {
/*            status = MODEM_INVALID_PARAMETER;*/
        }
    }

    if ((status == OK) && (configuration != NULL))
    {
        if ( (configuration->dialling_mode == PULSE_DIAL_MODE) ||
             (configuration->dialling_mode == TONE_DIAL_MODE)  ||
             (configuration->dialling_mode == AUTO_DIAL_MODE) )
        {
            status = OK;
        }
        else
        {
            status = MODEM_INVALID_PARAMETER;
        }
    }

    if ((status == OK) && (configuration != NULL))
    {
        if ( (configuration->error_correction == NO_ERROR_CORRECTION) ||
             (configuration->error_correction == V_42_ERROR_CORRECTION)  ||
             (configuration->error_correction == AUTO_ERROR_CORRECTION) )
        {
            status = OK;
        }
        else
        {
            status = MODEM_INVALID_PARAMETER;
        }
    }

    if ((status == OK) && (configuration != NULL))
    {
        if ( (configuration->flow_control == NO_MODEM_FLOW_CONTROL) ||
             (configuration->flow_control == SW_MODEM_FLOW_CONTROL) )
        {
            status = OK;
        }
        else
        {
            status = MODEM_INVALID_PARAMETER;
        }
    }
    if ((status == OK) && (configuration != NULL))
    {
        if ( (configuration->data_compression == NO_COMPRESSION)  ||
             (configuration->data_compression == V_42_BIS_COMPRESSION)  ||
             (configuration->data_compression == AUTO_DATA_COMPRESSION) ||
             (configuration->data_compression == MNP5_DATA_COMPRESSION)  )
        {
            status = OK;
        }
        else
        {
            status = MODEM_INVALID_PARAMETER;
        }
    }

    /*
     * get modem prefix and dial numbers
     */

    if (status == OK)
    {
        status = GetNvModemPhoneNumbers(phone_nos);
    }
    return (status);
}



/*
 *  FUNCTION:       APIGetCaModemConfigure
 *
 *  FILENAME:       modem15.c
 *
 *  PARAMETERS:     MODEM_PARAMS *configuration
 *                  TELEPHONE_NUMBERS *phone_nos
 *
 *  DESCRIPTION:    This function will test the incoming modem configuration
 *                  and provided it is valid, store the new config in NvRAM while
 *                  also writing it to the modem.
 *
 *  RETURNS:        STATUS
 *
 */

STATUS APIGetCaModemConfigure(MODEM_PARAMS *configuration, TELEPHONE_NUMBERS *phone_nos)
{
    STATUS status;

    status = GetCaModemConfigure(configuration, phone_nos);

    return(status);
}



/*******************************************************************************
 *
 *  Function Name : SetNvModemParameters
 *  Description   : Set the modem parameters to be used
 *
 *  Parameters    : UBYTES (first twelve values of this structure)
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS SetNvModemParameters (MODEM_PARAMS *configuration)
{
    STATUS status;
    UBYTE  modem_params[MAX_MODEMPARAMS_RWBYTES];

    if (configuration != NULL)
    {

        modem_params[0] = configuration->dial_tone_wait;
        modem_params[1] = configuration->carrier_wait;
        modem_params[2] = configuration->dial_pause_time;
        modem_params[3] = configuration->carrier_detect_time;
        modem_params[4] = configuration->carrier_loss_time;
        modem_params[5] = configuration->conn_inact_time;
        modem_params[6] = configuration->dtmf_interval;
        modem_params[7]  = configuration->pulse_ratio;       /* copy ENUM (type LONG) to UBYTE */
        modem_params[8]  = configuration->modulation_type;   /* copy ENUM (type LONG) to UBYTE */
        /*Adding modem_params[9] with MSB having data compression value and LSB to dialing mode value */
        modem_params[9]  = (UBYTE)SET_MODEMPARAM_BYTE_NINE((UBYTE)configuration->data_compression,(UBYTE)configuration->dialling_mode);
        modem_params[10] = configuration->error_correction;  /* copy ENUM (type LONG) to UBYTE */
        modem_params[11] = configuration->flow_control;      /* copy ENUM (type LONG) to UBYTE */
        status = NVM_WriteDataToCoreArea(NVM_MODEM_PARAMETERS, MAX_MODEMPARAMS_RWBYTES, modem_params);
    }
    else
    {
        status = ERROR;
    }
    return( status );
}

/*******************************************************************************
 *
 *  Function Name : GetNvModemParameters
 *  Description   : Gets the modem parameters to be used
 *
 *  Parameters    : UBYTES (first twelve values of this structure)
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetNvModemParameters (MODEM_PARAMS *configuration)
{
    STATUS status;
    UBYTE  modem_params[MAX_MODEMPARAMS_RWBYTES];

    if (configuration != NULL)
    {
        status = NVM_ReadDataFromCoreArea(NVM_MODEM_PARAMETERS, MAX_MODEMPARAMS_RWBYTES, modem_params);

        configuration->dial_tone_wait = modem_params[0];
        configuration->carrier_wait = modem_params[1];
        configuration->dial_pause_time = modem_params[2];
        configuration->carrier_detect_time = modem_params[3];
        configuration->carrier_loss_time = modem_params[4];
        configuration->conn_inact_time = modem_params[5];
        configuration->dtmf_interval = modem_params[6];
        configuration->pulse_ratio  = modem_params[7];        /* copy UBYTE to ENUM (type LONG) */
        configuration->modulation_type  = modem_params[8];    /* copy UBYTE to ENUM (type LONG) */
        configuration->data_compression = (UBYTE)GET_DATACOMPRESS(modem_params[9]);
        configuration->dialling_mode    = (UBYTE) GET_DIALMODE(modem_params[9]);
        configuration->error_correction = modem_params[10];   /* copy UBYTE to ENUM (type LONG) */
        configuration->flow_control = modem_params[11];       /* copy UBYTE to ENUM (type LONG) */
    }
    else
    {
        status = ERROR;
    }
    return( status );
}

/*******************************************************************************
 *
 *  Function Name : SetNvModemPhoneNumber
 *  Description   : Sets the modem telephone number to be used for dialling
 *
 *  Parameters    : MODEM TELEPHONE NUMBER
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS SetNvModemPhoneNumbers (TELEPHONE_NUMBERS *phone_nos)
{
    STATUS status;
    UBYTE  telephone_params[12];
    UBYTE  iloop;

    (void)CompressPhoneDigit ((UBYTE *)&phone_nos->prefix_number[0], &telephone_params[0]);

    status = NVM_WriteDataToCoreArea(NVM_MODEM_PREFIX_NUMBER, sizeof(UBYTE), &telephone_params[0]);

    for (iloop = 0; iloop < (TELEPHONE_NUMBER_SIZE / 2); iloop++ )
    {
        (void)CompressPhoneDigit ((UBYTE*)&phone_nos->dial_number[iloop * 2], &telephone_params[iloop]);
    }
    status = NVM_WriteDataToCoreArea(NVM_MODEM_TELEPHONE_NUMBER, (TELEPHONE_NUMBER_SIZE /2), telephone_params);

    return( status );
}


/*******************************************************************************
 *
 *  Function Name : GetNvModemPhoneNumbers
 *  Description   : Gets the modem telephone number to be used for dialling
 *
 *  Parameters    : MODEM TELEPHONE NUMBER
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetNvModemPhoneNumbers (TELEPHONE_NUMBERS *phone_nos)
{
    STATUS status;
    UBYTE  telephone_number[12];
    UBYTE  count;

    status = NVM_ReadDataFromCoreArea(NVM_MODEM_PREFIX_NUMBER,
                          sizeof(UBYTE),
                          &telephone_number[0]);

    if (status != OK)
    {
        status = MODEM_INVALID_PARAMETER;
    }
    else
    {
        status = ExpandPhoneDigit (telephone_number[0],
                                  (UBYTE*) &(phone_nos->prefix_number[0]));
        if (status != OK)
        {
            status = MODEM_INVALID_PARAMETER;
        }
    }

    if (status == OK)
    {
        status = NVM_ReadDataFromCoreArea(NVM_MODEM_TELEPHONE_NUMBER,
                              (TELEPHONE_NUMBER_SIZE / 2),
                              &telephone_number[0]);

        if (status != OK)
        {
            status = MODEM_INVALID_PARAMETER;
        }
        else
        {
            for (count = 0; count < (TELEPHONE_NUMBER_SIZE / 2); count++ )
            {
                status = ExpandPhoneDigit (telephone_number[count],
                                           (UBYTE*)&phone_nos->dial_number[count * 2]);
                if (status != OK)
                {
                    status = MODEM_INVALID_PARAMETER;
                    break;
                }
            }
        }
    }
    return( status );
}

/*******************************************************************************
 *
 *  Function Name : TestModemDialToneWaitTime
 *  Description   : Tests the incoming value to see if it it fits the allowed values
 *
 *  Parameters    : MODEM TELEPHONE NUMBER
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/


STATUS TestModemDialToneWaitTime (UBYTE value)
{
    STATUS status;

    switch (value)
    {
    case 5:
    case 6:
    case 7:
        status = OK;
        break;
    default:
        status = NOT_OK;
        break;
    }
    return(status);
}

/*
 *  FUNCTION:       ExpandPhoneDigit
 *
 *  FILENAME:       modem15.c
 *
 *  PARAMETERS:     UBYTE digit
 *                  UBYTE *return_number
 *
 *  DESCRIPTION:    This function will expand a UBYTE into 2 characters of a
 *                  telephone number
 *
 *  RETURNS:        STATUS
 *
 */
STATUS ExpandPhoneDigit (UBYTE digit, UBYTE *return_number)
{
    UBYTE count;
    UBYTE value;
    STATUS status = OK;

    for (count = 0; count < 2 ; count++ )
    {
        if (count == 0)
        {
            value = (digit & 0xF0) >> 4;
        }
        else
        {
            value = digit & 0x0F;
        }
        return_number[count] = phone_digit_expand_table[value];
        if ( (value == 0x0d) || (value == 0x0e) )
        {
           status = NOT_OK;          /* value not correctly set in NVRAM */
        }
    }
    return(status);

}

/*
 *  FUNCTION:       CompressPhoneDigit
 *
 *  FILENAME:       modem15.c
 *
 *  PARAMETERS:     UBYTE *digits
 *                  UBYTE *return_value
 *
 *  DESCRIPTION:    This function will compress 2 characters of a telephone number
 *                  into a UBYTE
 *
 *  RETURNS:        STATUS
 *
 */
STATUS CompressPhoneDigit (UBYTE *digits, UBYTE *return_value)
{
    UBYTE count, iloop;
    UBYTE value;
    STATUS status;
    UBYTE found;

    value = 0;
    *return_value = 0;          /* initialise it */
    for (count = 0; count < 2 ; count++ )
    {
        found = (UBYTE)FALSE;
        iloop = 0;
        while ( (found == (UBYTE)FALSE) && (iloop < 0x0d) )
        {
            if (digits[count] == 0)
            {
                value = 0x0f;       /* last entry in table */
                found = (UBYTE)TRUE;
            }
            else
            {
                if (digits[count] == phone_digit_expand_table[iloop])
                {
                    value = iloop;
                    found = (UBYTE)TRUE;
                }
            }
            iloop++;
        }

        if (found == (UBYTE)TRUE)
        {
            if (count == 0)
            {
                *return_value +=  ( (value << 4) & 0xF0);
            }
            else
            {
                *return_value += (value & 0x0F);
            }
            status = OK;
        }
        else
        {
            status = NOT_OK;
            break;
        }

    }
    return(status);
}

/*******************************************************************************
 *  FUNCTION:       ModemBufferInitialize
 *
 *  FILENAME:       in_modem.c
 *
 *  PARAMETERS:     OS_EVENT *task_q: Event Queue
 *                  UBYTE *RxBuffer : Buffer addr
 *                  USHORT BufLen   : Buffer length
 *
 *  DESCRIPTION:    This function initialize the circular buffer
 *
 *  RETURNS:        STATUS
 *
 ******************************************************************************/
STATUS ModemBufferInitialize(OS_EVENT *task_q, UBYTE *RxBuffer, USHORT BufLen)
{
    STATUS status = NOT_OK;

    do
    {
        if(NULL == task_q)
        {
            CORESYS_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "ModemBufferInitialize","task_q : Null pointer"));
            break;
        }

        if(NULL == RxBuffer)
        {
            CORESYS_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "ModemBufferInitialize","RxBuffer : Null pointer"));
            break;
        }

        if(0 == BufLen)
        {
            CORESYS_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "ModemBufferInitialize","BufLen : Invalid input"));
            break;
        }

        if(NULL != RxDataBuffer)
        {
            CORESYS_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "ModemBufferInitialize","buffer is already in use"));
            break;
        }

        RxDataBuffer = CB_INIT(RxBuffer, BufLen);
        Modem_Control_Task = OSGetTaskID();
        Modem_Control_Queue = task_q;
        status = OK;
    }
    while(FALSE);

    CORESYS_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "ModemBufferInitialize","exit status = %d",status));

    return(status);
}


/*******************************************************************************
 *  FUNCTION:       ModemBufferDeinitialize
 *
 *  FILENAME:       in_modem.c
 *
 *  PARAMETERS:     None
 *
 *  DESCRIPTION:    This function deinitialize the circular buffer usage
 *
 *  RETURNS:        STATUS
 *
 ******************************************************************************/
STATUS ModemBufferDeinitialize(void)
{
    RxDataBuffer = NULL;
    return OK;
}

