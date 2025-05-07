/*****************************************************************************
*  Copyright (c) 2011  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 4.0
*  Task/Module Name    :  USB CDMA Modem
*  File Name           :  cdma_modem.c
*  Author              :  Thangarasu K
*  Originated          :  01Aug2011
*
*  Description         :  This allows core to calls to lower layer for
*                         configuration of USB CDMA modem
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   thangarasuk  $$Date:   July 25 2011 15:54:34  $
*
******************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"
#ifdef CDI
#include "common.h"
#endif /* CDI */

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apimodem.h"
#include "apidev.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coretask.h"
#include "coredbg.h"
#include "ip_util.h"
#include "in_modem.h" /* TBD dependency to be removed*/

#include "acm_device.h"
#include "ual.h"

/* Input from SHIM team is awaited. After that, this will be finalised */
AT_COMMAND at_command_list[] =
{
    {AT_COMMAMD_ID_DIAL_TONE_WAIT,      "ATS6=%d"},     
    {AT_COMMAMD_ID_CARRIER_WAIT,        "ATS7=%d"},     
    {AT_COMMAMD_ID_DIAL_PULSE_TIME,     "ATS8=%d"},     
    {AT_COMMAMD_ID_CARRIER_DETECT_TIME, "ATS9=%d"},     
    {AT_COMMAMD_ID_CARRIER_LOSS_TIME,   "ATS10=%d"},    
    {AT_COMMAMD_ID_CONN_INACT_TIME,     "ATS30=%d"},    
    {AT_COMMAMD_ID_DTMF_INTEVAL,        "ATS11=%d"},    
    {AT_COMMAMD_ID_PULSE_RATIO,         "AT&P0"},       
    {AT_COMMAMD_ID_MODULATION_TYPE,     "AT+MS=V32B,1"},
    {AT_COMMAMD_ID_DIALING_MODE,        "ATD%s"},       
    {AT_COMMAMD_ID_ERROR_CORRECTION,    "AT+ES=,,2"},   
    {AT_COMMAMD_ID_FLOW_CONTOL,         "SERIAL_FLOW_CONTROL_RTS_CTS"}, 
    {AT_COMMAMD_ID_DATA_COMPRESSION,    "AT%%C%d"},     
    {AT_COMMAMD_ID_SOFT_RESET,          "ATZ"},         
    {AT_COMMAMD_ID_CALL_HANG_UP,        "ATH0"},        
    {AT_COMMAMD_ID_QUITE_MODE,          "ATQ"},         
    {AT_COMMAMD_ID_DIAL,                "ATD"},         
    {AT_COMMAMD_ID_VERBOSE,             "ATV"},         
    {AT_COMMAMD_ID_ECHO,                "ATE"},         
    {AT_COMMAMD_ID_AUTO_ANSWER,         "ATS0=0"},      
    {AT_COMMAMD_ID_CARRIER_DETECT_MODE, "AT&C1"},       
    {AT_COMMAMD_ID_DTR_MODE,            "AT&D2"},       
    {AT_COMMAMD_ID_FAX_CLASS_MODE,      "AT+FCLASS=0"}  
};

static UBYTE f_cdma_modem_tag = 0;
static UBYTE f_cdma_modem_name[MAX_MODEM_NAME_LENGTH];

#ifdef ENABLE_JUNGO_USB_SUPPORT

/* Static functions */
static USHORT MHCMWIF_CmdCompleteStatus (USHORT status, UAL_COMMAND_PARAM *command_param);

/* Send AT command directly */
static STATUS SendAtCommand(
    AT_COMMAMD_ID command_id,
    BYTE *at_command,
    UBYTE response_flag);
#endif /* ENABLE_JUNGO_USB_SUPPORT */

#ifdef CDMA_DEBUG
static void DispCommandStatus (
    UAL_COMMAND_PARAM *cmd_param);
#endif

extern STATUS MHCMWUAL_UsbAcmDevRequestTx(
    UBYTE *buffer_p, 
    USHORT num_bytes,
    TAG request_tag,
    UBYTE event_qualifier);

extern STATUS MHCMWUAL_UsbAcmDevSendCommand(
        UAL_COMMAND_PARAM *command_param, 
        CmdComplete cmdcomplete_func);
#ifdef CDI
extern HDI_STATUS HDISHIM_ControlUsbDevice(DeviceName deviceName, BOOLEAN isEnable);
#endif
/****************************************************************************
 *
 *  Function Name      :  CdmaModemInitialise
 *  Description        :  Initialise the CDMA Modem
 *
 *  Arguments          :  dev_name : device_name
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS CdmaModemInitialise(UBYTE* dev_name)
{
    /* Store the device name */
    strcpy((char *)f_cdma_modem_name,(char *)dev_name);

    return OK;
}

/****************************************************************************
 *
 *  Function Name      :  IsThisConnectedUsbModem
 *  Description        :  It is used to get already initialised the CDMA Modem name
 *
 *  Arguments          :  [out] dev_name : device_name
 *  Modifies           :  none
 *  Returns            :  none
 ***********************************************************************************/
BOOLEAN IsThisConnectedUsbModem(UBYTE* dev_name)
{
    return ((0 == strcmp((char *)dev_name, (char *)&f_cdma_modem_name) ? TRUE:FALSE));
}

#ifdef CDI
/****************************************************************************
 *
 *  Function Name      :  CdmaModemControlUsbDevice
 *  Description        :  Enable the CDMA Modem device
 *
 *  Arguments          :  isEnable : Enable flag
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS CdmaModemControlUsbDevice(BOOLEAN isEnable)
{
    STATUS status = OK;
    UBYTE cdma_modem_name[MAX_MODEM_NAME_LENGTH];
    DeviceName usb_dev_name;

    strcpy((char *)cdma_modem_name,(char *)f_cdma_modem_name);
    usb_dev_name.name = (char *)cdma_modem_name;
    usb_dev_name.length= (strlen((char *)cdma_modem_name) + 1);

    status = HDISHIM_ControlUsbDevice(usb_dev_name,isEnable);
    if(OK != status)
    {
        UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"CdmaModemControlUsbDevice",
            "HDISHIM_ControlUsbDevice failed : Status = %d",status));
    }
    return(status);
}
#endif

/****************************************************************************
 *
 *  Function Name      :  CdmaModemAccess
 *  Description        :  Access CDMA Modem. Gives unique tag for caller.
 *                        This tag will be used for further modem calls
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS CdmaModemAccess(UBYTE *tag)
{
    STATUS status = MODEM_INVALID_PARAMETER;

    if(NULL != tag)
    {
        /* Ensure that Modem_Tag_Value has a new non-zero value */
        while (++f_cdma_modem_tag == 0){}

        /* Pass back Modem_Tag_Value in the *tag parameter */
        (*tag) = f_cdma_modem_tag;

        status = OK;
    }

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CdmaModemAccess",
        "exit with Status = %d",status));

    return(status);
}

/****************************************************************************
 *
 *  Function Name      :  GetModemTag
 *  Description        :  Get Modem tag
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS GetModemTag(UBYTE * cdma_modem_tag)
{
    STATUS status = NOT_OK;

    if(NULL != cdma_modem_tag)
    {
        *cdma_modem_tag = f_cdma_modem_tag;
        status = OK;
    }

    return status;
}

/****************************************************************************
 *
 *  Function Name      :  CdmaModemRelease
 *  Description        :  Releasing USB CDMA modem
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
/* Release Modem */
STATUS CdmaModemRelease(MODEM_HOOK_STATUSES *modem_status)
{
    STATUS status = OK;
    BOOLEAN loop_var = FALSE;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CdmaModemRelease","enter"));

    do
    {
#ifdef CDI
        status = ModemBufferDeinitialize();
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "CdmaModemRelease",
                    "ModemBufferDeinitialize call failed with status : %d\n",status));
            break;
        }

        status = HDICancelModemTx();
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "CdmaModemRelease",
                    "HDICancelModemTx call failed with status : %d\n",status));
            break;
        }

        status = HDIPlaceModemOnHook(modem_status);
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "CdmaModemRelease",
                    "HDIPlaceModemOnHook call failed with status : %d\n",status));
            break;
        }

        status = CdmaModemControlUsbDevice(FALSE);
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"CdmaModemRelease",
                "CdmaModemControlUsbDevice failed : Status = %d",status));
        }
#else /* Reset is not required only for CDI */
        status = CdmaModemReset();
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"CdmaModemRelease",
                "CdmaModemReset failed : Status = %d",status));
                break;
        }
#endif

    }while(loop_var);

    return status;
}

/****************************************************************************
 *
 *  Function Name      :  ModemDialNumber
 *  Description        :  Dialing USB CDMA modem
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS CdmaModemDialNumber(
    UBYTE *tel_number,
    MODEM_DIAL_METHODS Dial_Method,
    CONNECTION_SPEEDS *connection_speed)
{
    STATUS status = OK;
    UBYTE  err = 0;
    OSMsg  *mdm_msg;
    HDI_PL_MODEM_DIAL_STATUS  *dial_payload;
    BOOLEAN loop_var = FALSE;

    /* Ensure the Modem Queue is empty */
    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CdmaModemDialNumber",
        "Ensure modem queue is empty"));

    /*To remove PC lint warning*/
    Dial_Method = Dial_Method;
    do
    {
        /* Free the message queue */
        mdm_msg = OSQPend(MDM_EV_QUEUE, 1, &err);
        if (err != OS_TIMEOUT)
        {
            OSFreeMsgBuffer(mdm_msg);
        }
    }
    while( err != OS_TIMEOUT);

    do
    {
#ifdef CDI
        status = (STATUS)HDIDialNumber(tel_number);
#endif

#ifdef ENABLE_JUNGO_USB_SUPPORT
        status = (STATUS)UALDialNumber(tel_number);
#endif
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"CdmaModemDialNumber",
                "Dial failed : Status = %d",status));
            break;
        }

        /*
         * Pend for HDI_EV_MODEM_DIAL_STATUS event
         */
        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CdmaModemDialNumber",
            "Pend for HDI_EV_MODEM_DIAL_STATUS"));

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

        if (OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "CdmaModemDialNumber",
                "HDI_EV_MODEM_DIAL_STATUS not received"));
            break;
        }

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CdmaModemDialNumber",
            "HDI_EV_MODEM_DIAL_STATUS is received"));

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
                UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CdmaModemDialNumber",
                    "CONNECTED"));
                break;
            case NO_DIALTONE:   /* The modem could not detect a dial tone */
                status = MODEM_NO_DIAL_TONE;
                UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CdmaModemDialNumber",
                    "NO_DIALTONE"));
                break;
            case BUSY:
            case LINE_IN_USE:   /* The line is busy */
                status = MODEM_LINE_BUSY;
                UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CdmaModemDialNumber",
                    "LINE_IN_USE/BUSY"));
                break;
            case NO_CARRIER:    /* The modem could not detect a carrier signal */
                status = MODEM_NO_CARRIER;
                UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CdmaModemDialNumber",
                    "NO_CARRIER"));
                break;
            case NO_ANSWER:
            case NO_CONNECTION: /* The modem was unable to make a connection */
                status = MODEM_NO_CONNECTION;
                UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CdmaModemDialNumber",
                    "NO_CONNECTION/NO_ANSWER"));
                break;
            case MODEM_FAULT:
        /* case DIAL_TONE_DETECTED: Need to be checked with SHIM team */
            default:
                status = NOT_OK;
                UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CdmaModemDialNumber",
                    "MODEM_FAULT"));
                break;
        }
        /* finally release message buffer */
        OSFreeMsgBuffer(mdm_msg);
    }
    while(loop_var);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CdmaModemDialNumber",
        "exit with status = %d",status));

    return(status);
}

/****************************************************************************
 *
 *  Function Name      :  CdmaModemReset
 *  Description        :  Reset USB CDMA modem
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS CdmaModemReset(void)
{
    STATUS status = OK;
    OSMsg  *mdm_msg;
    UBYTE  err;
    HDI_PL_MODEM_RESET_COMPLETE *reset_payload;
    BOOLEAN loop_var = FALSE;

    do
    {
        /* Ensure the Modem Queue is empty */
        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CdmaModemReset",
            "Ensure modem queue is empty"));
        do
        {
            mdm_msg = OSQPend(MDM_EV_QUEUE, 1, &err);
            if (err != OS_TIMEOUT)
            {
                OSFreeMsgBuffer(mdm_msg);
            }
        }
        while( err != OS_TIMEOUT);

        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CdmaModemReset",
            "UALResetModem is called"));

#ifdef CDI
        status = (STATUS)HDIResetModem();
#endif
#ifdef ENABLE_JUNGO_USB_SUPPORT
        status = (STATUS)UALResetModem();
#endif
        if (OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "CdmaModemReset",
                "ResetModem failed with %d",status));
            break;
        }
        /* Pend for RESET_COMPLETE event */
        do
        {
            mdm_msg = OSQPend(MDM_EV_QUEUE, MODEM_QUE_TIMEOUT, &err);

            if (err == OS_TIMEOUT)
            {
                /* No event received within the timeout period */
                status = MODEM_OS_ERROR;
                break;
            }
            else if (mdm_msg->msg_ev != HDI_EV_MODEM_RESET_COMPLETE)
            {
                OSFreeMsgBuffer(mdm_msg);
            }
        }
        while( mdm_msg->msg_ev != HDI_EV_MODEM_RESET_COMPLETE);

        if (MODEM_OS_ERROR == status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "CdmaModemReset",
                "HDI_EV_MODEM_RESET_COMPLETE is not received"));
            break;
        }

        reset_payload = mdm_msg->msg_pl;

        if (reset_payload->modem_hook == MODEM_OFF_HOOK)
        {
            status = MODEM_FAIL_OFF_HOOK;
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "CdmaModemReset",
                "MODEM_FAIL_OFF_HOOK"));
            break;
        }

        if (reset_payload->modem_health_state == MODEM_FAIL)
        {
            /* An error occurred during the Modem Reset */
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "CdmaModemReset",
                "MODEM_FAIL_ON_HOOK"));
            status = MODEM_FAIL_ON_HOOK;
        }
        else
        {
            /* Modem was reset successfully, reset configuration */
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "CdmaModemReset",
                "Modem was reset successfully"));
            status = OK;
        }
        OSFreeMsgBuffer(mdm_msg);
    }
    while(loop_var);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CdmaModemReset",
        "exit with status = %d",status));
    return(status);
}

#ifdef ENABLE_JUNGO_USB_SUPPORT

/****************************************************************************
 *
 *  Function Name      :  UALSetModemParameters
 *  Description        :  Configuration of Modem with parameters given
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS UALSetModemParameters(MODEM_PARAMS *modem_configuration_p)
{
    STATUS status = NOT_OK;
    BYTE input_command[MAX_AT_COMMAMD_LENGTH];
    BOOLEAN loop_var = FALSE;
    do
    {
        UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "UALSetModemParameters",
            "Modem parameter configuration"));

        sprintf((char *)input_command,"%s",(char *)(at_command_list[AT_COMMAMD_ID_SOFT_RESET].at_command_format));
        status = SendAtCommand(AT_COMMAMD_ID_SOFT_RESET,input_command,UAL_ATCOMMAND_RESPONSE_REQUIRED);
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"UALSetModemParameters",
                "SendAtCommand failed for AT_COMMAMD_ID_SOFT_RESET command: Status = %d",status));
        }

        if(modem_configuration_p->update_mask & (1 << (USHORT)AT_COMMAMD_ID_DIAL_TONE_WAIT))
        {
            sprintf((char *)input_command,(char *)at_command_list[AT_COMMAMD_ID_DIAL_TONE_WAIT].at_command_format,modem_configuration_p->dial_tone_wait);
            status = SendAtCommand(AT_COMMAMD_ID_DIAL_TONE_WAIT,input_command,UAL_ATCOMMAND_RESPONSE_REQUIRED);
            if(OK != status)
            {
                UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"UALSetModemParameters",
                    "SendAtCommand failed for AT_COMMAMD_ID_DIAL_TONE_WAIT command: Status = %d",status));
                break;
            }
        }

        sprintf((char *)input_command,"%s",(char *)at_command_list[AT_COMMAMD_ID_QUITE_MODE].at_command_format);
        status = SendAtCommand(AT_COMMAMD_ID_QUITE_MODE,input_command,UAL_ATCOMMAND_RESPONSE_REQUIRED);
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"UALSetModemParameters",
                "SendAtCommand failed for AT_COMMAMD_ID_QUITE_MODE command: Status = %d",status));
        }

        sprintf((char *)input_command,"%s%d",(char *)at_command_list[AT_COMMAMD_ID_VERBOSE].at_command_format,UAL_ATCOMMAND_VERBOSEMODE_TEXT);
        status = SendAtCommand(AT_COMMAMD_ID_VERBOSE,input_command,UAL_ATCOMMAND_RESPONSE_REQUIRED);
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"UALSetModemParameters",
                "SendAtCommand failed for AT_COMMAMD_ID_VERBOSE command: Status = %d",status));
            break;
        }
        
        sprintf((char *)input_command,"%s%d",(char *)at_command_list[AT_COMMAMD_ID_ECHO].at_command_format,UAL_ATCOMMAND_ECHO_ON);
        status = SendAtCommand(AT_COMMAMD_ID_ECHO,input_command,UAL_ATCOMMAND_RESPONSE_REQUIRED);
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"UALSetModemParameters",
                "SendAtCommand failed for AT_COMMAMD_ID_ECHO command: Status = %d",status));
            break;
        }

        sprintf((char *)input_command,"%s",(char *)at_command_list[AT_COMMAMD_ID_AUTO_ANSWER].at_command_format);
        status = SendAtCommand(AT_COMMAMD_ID_AUTO_ANSWER,input_command,UAL_ATCOMMAND_RESPONSE_REQUIRED);
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"UALSetModemParameters",
                "SendAtCommand: Status = %d",status));
            break;
        }

        sprintf((char *)input_command,"%s",(char *)at_command_list[AT_COMMAMD_ID_CARRIER_DETECT_MODE].at_command_format);
        status = SendAtCommand(AT_COMMAMD_ID_CARRIER_DETECT_MODE,input_command,UAL_ATCOMMAND_RESPONSE_REQUIRED);
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"UALSetModemParameters",
                "SendAtCommand failed for AT_COMMAMD_ID_CARRIER_DETECT_MODE command: Status = %d",status));
            break;
        }

        sprintf((char *)input_command,"%s",(char *)at_command_list[AT_COMMAMD_ID_DTR_MODE].at_command_format);
        status = SendAtCommand(AT_COMMAMD_ID_DTR_MODE,input_command,UAL_ATCOMMAND_RESPONSE_REQUIRED);
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"UALSetModemParameters",
                "SendAtCommand failed for AT_COMMAMD_ID_DTR_MODE command: Status = %d",status));
            break;
        }

        sprintf((char *)input_command,"%s",(char *)at_command_list[AT_COMMAMD_ID_FAX_CLASS_MODE].at_command_format);
        status = SendAtCommand(AT_COMMAMD_ID_FAX_CLASS_MODE,input_command,UAL_ATCOMMAND_RESPONSE_REQUIRED);
        if(OK != status)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"UALSetModemParameters",
                "SendAtCommand failed for AT_COMMAMD_ID_FAX_CLASS_MODE command: Status = %d",status));
            break;
        }
    }
    while(loop_var);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "UALSetModemParameters",
        "Modem parameter configuration end with status = %d",status));

    return status;
}

/****************************************************************************
 *
 *  Function Name      :  UALRequestModemTx
 *  Description        :  This function transfer data via USB CDMA modem
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS UALRequestModemTx(
    UBYTE *TxDataBuffer,
    USHORT TxBufferLen,
    TAG Tx_Tag,
    UBYTE event_qualifier)
{
    STATUS status = NOT_OK;
    BOOLEAN loop_var = FALSE;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "UALRequestModemTx",
        "enter"));
    do
    {
        if(NULL == TxDataBuffer)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"UALRequestModemTx",
                "TxDataBuffer is NULL"));
            break;
        }

        if(0 == TxBufferLen)
        {
            status = OK;
            UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"UALRequestModemTx",
                "TxBufferLen is zero"));
            break;
        }

        status = MHCMWUAL_UsbAcmDevRequestTx(
                TxDataBuffer,
                TxBufferLen,
                Tx_Tag,
                event_qualifier);
    }
    while(loop_var);

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "UALRequestModemTx",
        "return status = %d",status));

    return status;
}

/****************************************************************************
 *
 *  Function Name      :  SendAtCommand
 *  Description        :  Send AT command to USB CDMA modem via USBware
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
static STATUS SendAtCommand(
    AT_COMMAMD_ID command_id,
    BYTE *at_command,
    UBYTE response_flag)
{
    STATUS status = NOT_OK;
    UAL_COMMAND_PARAM command_param = {0};
    UBYTE input_command[MAX_AT_COMMAMD_LENGTH] = {0};
    UBYTE exp_response[MAX_AT_COMMAMD_LENGTH]= {0};
    BOOLEAN loop_var = FALSE;

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "SendAtCommand",
        "Enter"));
    do
    {
        /* Validate input parameter */
        if(NULL == at_command)
        {
            UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "SendAtCommand",
                "at_command is NULL pointer"));
            break;
        }

        /* Fill AT command structure */
        command_param.command_id = (UBYTE)command_id;
        command_param.input_command = input_command;
        command_param.in_data_length = (USHORT)sprintf((char *)input_command,"%s%s",at_command,"\x0D\x0A");

        if(UAL_ATCOMMAND_RESPONSE_REQUIRED == response_flag)
        {
            command_param.exp_response = &exp_response[0];
            command_param.response_length = (USHORT)sprintf((char *)exp_response,"%s%s",at_command, "\x0D\x0D\x0AOK\x0D\x0A");
        }
        else
        {
            command_param.response_length = 0;
        }

#ifdef CDMA_DEBUG
        DispCommandStatus(&command_param);
#endif
        status = MHCMWUAL_UsbAcmDevSendCommand(&command_param, MHCMWIF_CmdCompleteStatus);
    }
    while(loop_var);

    return status;
}


/****************************************************************************
 *
 *  Function Name      :  UALDialNumber
 *  Description        :  Dial USB CDMA modem.
 *                        After completion, it has to post HDI_EV_MODEM_DIAL_STATUS event
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS UALDialNumber (UBYTE *number_string_p)
{
    STATUS status = NOT_OK;
    BYTE input_command[MAX_AT_COMMAMD_LENGTH];

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "UALDialNumber",
        "Enter, number_string = %s",number_string_p));

    sprintf((char *)input_command,"%s%s",at_command_list[AT_COMMAMD_ID_DIAL].at_command_format,number_string_p);

    status = SendAtCommand(AT_COMMAMD_ID_DIAL,input_command,UAL_ATCOMMAND_RESPONSE_REQUIRED);
    if(OK != status)
    {
        UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"UALSetModemParameters",
            "SendAtCommand: Status = %d",status));
    }

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "UALDialNumber",
        "done with status = %d",status));

    return status;
}

/****************************************************************************
 *
 *  Function Name      :  UALResetModem
 *  Description        :  Reset USB CDMA modem.
 *                        After reset completion, it has to post HDI_EV_MODEM_RESET_COMPLETE event
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
STATUS UALResetModem()
{
    STATUS status = NOT_OK;
    BYTE input_command[MAX_AT_COMMAMD_LENGTH];

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "UALResetModem",
        "Enter"));

    /* Send Reset command */
    sprintf((char *)input_command,"%s",at_command_list[AT_COMMAMD_ID_SOFT_RESET].at_command_format);
    status = SendAtCommand(AT_COMMAMD_ID_SOFT_RESET,input_command,UAL_ATCOMMAND_RESPONSE_REQUIRED);
    if(OK != status)
    {
        UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"UALResetModem",
            "SendAtCommand failed for AT_COMMAMD_ID_SOFT_RESET command: Status = %d",status));
    }
    
    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "UALResetModem",
        "done with status = %d",status));

    return status;
}

/****************************************************************************
 *
 *  Function Name      :  DialCompleteStatus
 *  Description        :  Analysis the response for the dial request
 *                        With the response, it posta HDI_EV_MODEM_DIAL_STATUS event
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
static STATUS DialCompleteStatus (UAL_COMMAND_PARAM *command_param)
{
    STATUS ret_status = NOT_OK;
    HDI_PL_MODEM_DIAL_STATUS  dial_payload;

    dial_payload.connection_status = NO_CONNECTION;
    dial_payload.connection_speed  = (CONNECTION_SPEEDS)0;

    if(NULL != strstr((char *)command_param->act_response , "NO CONNECTION"))
    {
        dial_payload.connection_status = NO_CONNECTION;
    }
    else if(NULL != strstr((char *)command_param->act_response,"CONNECT"))
    {
        dial_payload.connection_status = CONNECTED;
        dial_payload.connection_speed  = SPEED_9600;
    }
    else if(NULL != strstr((char *)command_param->act_response, "NO DIAL TONE"))
    {
        dial_payload.connection_status = NO_DIALTONE;
    }
    else if(NULL != strstr((char *)command_param->act_response, "NO CARRIER"))
    {
        dial_payload.connection_status = NO_CARRIER;
    }
    else 
    {
        dial_payload.connection_status = NO_ANSWER;
    }

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "DialCompleteStatus",
        "status = %s [%d, %d]",(command_param->act_response + command_param->in_data_length + 1),
        dial_payload.connection_status,dial_payload.connection_speed));

    ret_status = OSQEasyPost(
        &dial_payload,
        sizeof(HDI_PL_MODEM_DIAL_STATUS),
        MDM_EV_QUEUE,
        OSGetTaskID(),
        HTT_TASK,
        HDI_EV_MODEM_DIAL_STATUS);

    return ret_status;
}

/****************************************************************************
 *
 *  Function Name      :  ResetCompleteStatus
 *  Description        :  Analysis the response for the reset request
 *                        With the response, it posta HDI_EV_MODEM_RESET_COMPLETE event
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
static STATUS ResetCompleteStatus (UAL_COMMAND_PARAM *command_param)
{
    STATUS ret_status = NOT_OK;
    HDI_PL_MODEM_RESET_COMPLETE reset_payload;

    if((0 < command_param->act_response_length) &&
       (0 == strncmp((char *)command_param->act_response,(char *)command_param->exp_response,command_param->response_length)))
    {
        /* Actual response is matching with expected response */
        UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"ResetCompleteStatus",
            "expected response and actual response are matching"));
        ret_status = OK;
        reset_payload.modem_health_state = MODEM_OK;
        reset_payload.modem_hook = MODEM_ON_HOOK;

    }
    else
    {
        /* Actual response is not matching with expected response */
        UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"ResetCompleteStatus",
            "expected response and actual response are not matching"));
        reset_payload.modem_health_state = MODEM_FAIL;
        reset_payload.modem_hook = MODEM_OFF_HOOK;
    }

    ret_status = OSQEasyPost(
        &reset_payload,
        sizeof(HDI_PL_MODEM_RESET_COMPLETE),
        MDM_EV_QUEUE,
        OSGetTaskID(),
        HTT_TASK,
        HDI_EV_MODEM_RESET_COMPLETE);

    return ret_status;
}

/****************************************************************************
 *
 *  Function Name      :  MHCMWIF_CmdCompleteStatus
 *  Description        :  Analysis the response for the AT command
 *
 *  Arguments          :  none
 *  Modifies           :  none
 *  Returns            :  STATUS
 ***********************************************************************************/
static USHORT MHCMWIF_CmdCompleteStatus (USHORT status, UAL_COMMAND_PARAM *command_param)
{
    STATUS ret_status = NOT_OK;

#ifdef CDMA_DEBUG
    DispCommandStatus(command_param);
#endif

    UAL_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "MHCMWIF_CmdCompleteStatus",
        "status = %d",status));

    /* Based on command id, check the response */
    switch(command_param->command_id)
    {
        case AT_COMMAMD_ID_DIAL:
            /* Dial response check */
            ret_status = DialCompleteStatus(command_param);
            if(OK != ret_status)
            {
                UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"MHCMWIF_CmdCompleteStatus",
                    "DialCompleteStatus failed: Status = %d",ret_status));
            }
            break;

        case AT_COMMAMD_ID_SOFT_RESET:
            /* Reset response check */
            ret_status = ResetCompleteStatus(command_param);
            if(OK != ret_status)
            {
                UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"MHCMWIF_CmdCompleteStatus",
                    "ResetCompleteStatus failed: Status = %d",ret_status));
            }
            break;

        default:
            /* Other commands response check */
            if(OK == status)
            {
                /* Response from USBware is proper */
                if(0 == strncmp((char *)command_param->act_response, (char *)command_param->exp_response,command_param->act_response_length))
                {
                    /* Actual response is matching with expected response */
                    ret_status = OK;
                    UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"MHCMWIF_CmdCompleteStatus",
                        "expected response and actual response are matching"));
                }
                else
                {
                    /* Actual response is not matching with expected response */
                    ret_status = NOT_OK;
                    UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"MHCMWIF_CmdCompleteStatus",
                        "expected response and actual response are not matching"));
                }
            }
            else
            {
                /* Response from USBware is not proper */
                ret_status = status;
                UAL_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"MHCMWIF_CmdCompleteStatus",
                    "response is not proper"));
            }
            break;
    }
    return ret_status;
}
#endif /* ENABLE_JUNGO_USB_SUPPORT */

#ifdef CDMA_DEBUG
static void DispCommandStatus (
    UAL_COMMAND_PARAM *cmd_param)
{
    CoreDebug("DispCommandStatus : 0x%x",cmd_param->command_id);
    CoreDebug("input_command[%d] = %s",cmd_param->in_data_length, cmd_param->input_command);
    CoreDebug("exp_response[%d] = %s",cmd_param->response_length, cmd_param->exp_response);
    CoreDebug("act_response[%d] = %s",cmd_param->act_response_length, cmd_param->act_response);
}
#endif

