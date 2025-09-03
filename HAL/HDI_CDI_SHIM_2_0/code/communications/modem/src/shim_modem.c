/*
CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=> ULive00662496 - Poll wakes up even before the complete modem response is available v1.36
CQ=>ULive00539620 - Modem doesn’t hang up after sending 25 ippvs v1.36
CQ ULive00780733-> Enhance the modem implementation to provide configurability for newer modems v1.58 
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72 
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81 
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00979419-Implementation of USB Serial Modem feature support in SHIM - v2.48
CQ=>ULive01253408-data transfer failed since unable to close and open the device multiple times -v2.60
CQ=>ULive01269193-Error handling needed when reading data buffer for modem v2.75
CQ=>ULive01721808 - used this CQ to update the DeviceName CI_350
CQ=> ULive01749199-Support for configuring any inserted usb modem device's AT command list during run time -CI_382
CQ=> ULive01916714 - reset usb modem internal structures for every new configuration read CI_427
*/

#include "shim_modem.h"
#if defined(SHIM_USB_MODEM_SUPPORT)
#include "osw_serial.h"
#endif

#if defined(PSTN_MODEM_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT)
extern HDI_STATUS SHIM_ValidModemParams(MODEM_PARAMS *pCfg);
extern HDI_STATUS SHIM_ValidateDialNumber(UBYTE *number_string_p, int *piLen);
extern modemStatusStruct  modemStatus[];
extern ModemDeviceInfoStruct ModemDeviceInfo; 
#endif /* PSTN_MODEM_SUPPORT || SHIM_USB_MODEM_SUPPORT */

#if defined(SHIM_USB_MODEM_SUPPORT)
extern HDI_STATUS SHIM_ConfigUsbModem(USHORT configFileIndex);
#endif /* SHIM_USB_MODEM_SUPPORT */


/***********************************************************************************************
FUNCTION    :   HDISetModemParameters()                                                         *
DESCRIPTION :   This function configures the modem with parameters the core sends               *
INPUTS      :   modem_configuration_p structure containing values for different                 *
                modem params                                                                    *
VALID RANGE :   none                                                                            *
OUTPUTS     :   none                                                                            *
RETURNS     :   HDISTATUS                                                                       *
                OK Success                                                                      *
                NOT_OK                                                                          *
                FEATURE_NOT_SUPPORTED                                                           *
                PARAMETER_ERROR                                                                 *
NOTES       :   none                                                                            *
Called By   :   core                                                                            *
************************************************************************************************/
HDI_STATUS HDISetModemParameters (MODEM_PARAMS *modem_configuration_p)
{
#if defined(PSTN_MODEM_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT)
    UBYTE os_err = OS_NO_ERR;

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERFACE_ENTRY,"");
    OSSemPend(modemStatus[MODEM_INDEX].modemSem,0,&os_err);
    if(os_err != OS_NO_ERR)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Not able to get semaphore");
        return NOT_OK;
    }

    /* do parameter checking here */
    if( SHIM_ValidModemParams(modem_configuration_p) != OK )
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Parameter error");
        return NOT_OK;
    }

    /* Perform modem configuration */    
    if(SHIM_setModemParameters(MODEM_INDEX,modem_configuration_p) != OK)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"modem parameters configuration failure");
    }
    
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Modem parameter configuration is successful");
    OSSemPost(modemStatus[MODEM_INDEX].modemSem);

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERFACE_EXIT,"Status : OK");
    return OK;    
#endif /* PSTN_MODEM_SUPPORT || SHIM_USB_MODEM_SUPPORT */
    
#if !defined(PSTN_MODEM_SUPPORT) && !defined(SHIM_USB_MODEM_SUPPORT) /*real driver */
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif /*real driver*/
}    /* end of HDISetModemParameters () */

/***********************************************************************************************
FUNCTION    :   HDISetLineTxLevel()                                                             *
DESCRIPTION :   This function configures the modem to set transmit level with the given         *
                value                                                                           *
INPUTS      :   tx_level :value to set the transmit level                                       *
VALID RANGE :   none                                                                            *
OUTPUTS     :   none                                                                            *
RETURNS     :   HDISTATUS                                                                       *
                OK Success                                                                      *
                NOT_OK                                                                          *
                FEATURE_NOT_SUPPORTED                                                           *
NOTES       :   none                                                                            *
Called By   :   core                                                                            *
************************************************************************************************/
HDI_STATUS HDISetLineTxLevel (UBYTE tx_level)
{
#if defined(PSTN_MODEM_SUPPORT)
    UBYTE os_err = OS_NO_ERR;
    HDI_STATUS retVal = NOT_OK;

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERFACE_ENTRY,"tx_level :%d",tx_level);
    
    OSSemPend(modemStatus[MODEM_INDEX].modemSem,0,&os_err);
    if(os_err != OS_NO_ERR)
    {
       MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Not able to get semaphore");
        return NOT_OK;
    }

    /*real driver */
    /* This function will do the actual conversion and sends
    the line level to the device.*/

    retVal = SHIM_setPstnModemLineTxLevel(MODEM_INDEX,tx_level);

    OSSemPost(modemStatus[MODEM_INDEX].modemSem);

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERFACE_EXIT,"Status : %s",(retVal == OK)?"OK":"NOT_OK");
    return retVal;
#endif /* PSTN_MODEM_SUPPORT */

#if !defined(PSTN_MODEM_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT) /*real driver */
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif /* !PSTN_MODEM_SUPPORT */
}

/***********************************************************************************************
FUNCTION    :   HDIDisableOffHookDetection()                                                    *
DESCRIPTION :   This function enable / disable parallel intrusion                               *
                i.e detecting STB user's call while modem is using the line                     *
INPUTS      :   disabled :  FALSE Parallel intrusion is enabled                                 *
                            TRUE  Parallel intrusion is disabled                                *
VALID RANGE :   none                                                                            *
OUTPUTS     :   none                                                                            *
RETURNS     :   HDISTATUS                                                                       *
                OK Success                                                                      *
                NOT_OK                                                                          *
                FEATURE_NOT_SUPPORTED                                                           *
NOTES       :   none                                                                            *
Called By   :   core                                                                            *
************************************************************************************************/
HDI_STATUS HDIDisableOffHookDetection(BOOLEAN disabled)
{
#if defined(PSTN_MODEM_SUPPORT) 
    HDI_STATUS retVal = NOT_OK;
    UBYTE os_err = OS_NO_ERR;

    MODEM_DBG(FEATURE_MODEM_PARALLEL_INTRUSION,SHIM_LOG_INTERFACE_ENTRY,"disabled :%d",disabled);
    
    OSSemPend(modemStatus[MODEM_INDEX].modemSem,0,&os_err);
    if(os_err != OS_NO_ERR)
    {
        MODEM_DBG(FEATURE_MODEM_PARALLEL_INTRUSION,SHIM_LOG_ERROR,"Not able to get semaphore");
        return NOT_OK;
    }
    
    /* do parameter checking here */
    if ((disabled != TRUE) && (disabled != FALSE))
    {
        MODEM_DBG(FEATURE_MODEM_PARALLEL_INTRUSION,SHIM_LOG_ERROR,"Parameter error unknown value");
        return PARAMETER_ERROR;
    }
    
    /* Call DisableOffHookDetection function and return what ever it returns.*/
    retVal = SHIM_disableOffHookDetection(MODEM_INDEX,disabled);
    OSSemPost(modemStatus[MODEM_INDEX].modemSem);

    MODEM_DBG(FEATURE_MODEM_PARALLEL_INTRUSION,SHIM_LOG_INTERFACE_EXIT,"Status : %s",(retVal == OK)?"OK":"NOT_OK");
    return retVal;
#endif /* PSTN_MODEM_SUPPORT */

#if !defined(PSTN_MODEM_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT) /*real driver */
    MODEM_DBG(FEATURE_MODEM_PARALLEL_INTRUSION,SHIM_LOG_ERROR,"FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif /*real driver*/
}

/***********************************************************************************************
FUNCTION    :   HDIGetLineStatus()                                                              *
DESCRIPTION :   This function queries the current state of the line                             *
INPUTS      :   none                                                                            *
VALID RANGE :   none                                                                            *
OUTPUTS     :   status_p :  current state of the line                                           *
                LINE_NOT_IN_USE                 = 0,                                            *
                LINE_IN_USE_NOT_CONNECTED       = 1,                                            *
                LINE_IN_USE_CONNECTED           = 2,                                            *
                LINE_IN_USE_OTHER               = 3                                             *
RETURNS     :   HDISTATUS                                                                       *
                OK Success                                                                      *
                NOT_OK                                                                          *
                FEATURE_NOT_SUPPORTED                                                           *
                PARAMETER_ERROR                                                                 *
NOTES       :   none                                                                            *
Called By   :   core                                                                            *
************************************************************************************************/
HDI_STATUS HDIGetLineStatus (LINE_STATUSES *status_p)
{
#if defined(PSTN_MODEM_SUPPORT) 
    UBYTE os_err = OS_NO_ERR;
    HDI_STATUS retVal = NOT_OK;

    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_INTERFACE_ENTRY,"");
    
    OSSemPend(modemStatus[MODEM_INDEX].modemSem,0,&os_err);
    if(os_err != OS_NO_ERR)
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"Not able to get semaphore");
        return NOT_OK;
    }

    /* do parameter checking here */
    if(status_p == NULL)
    {
        return(PARAMETER_ERROR);
    }

    /* get the current state of the line */
    retVal = SHIM_getPstnModemLineStatus(MODEM_INDEX,status_p);

    if (retVal != OK)
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"Not able to get line status");
    }

    OSSemPost(modemStatus[MODEM_INDEX].modemSem);

    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_INTERFACE_EXIT,"Status : %s, Linestate : %d",(retVal == OK)?"OK":"NOT_OK",*status_p);
    return retVal;
#else /* !PSTN_MODEM_SUPPORT */
    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif /*real driver*/
}

/***********************************************************************************************
FUNCTION    :   HDIDialNumber()                                                                 *
DESCRIPTION :   This function raises a request for dialing the given number                     *
INPUTS      :   number_string_p : number string to dial                                         *
VALID RANGE :   none                                                                            *
OUTPUTS     :   none                                                                            *
RETURNS     :   HDISTATUS                                                                       *
                OK Success                                                                      *
                NOT_OK                                                                          *
                FEATURE_NOT_SUPPORTED                                                           *
                PARAMETER_ERROR                                                                 *
                MODEM_BUSY                                                                      *
NOTES       :   none                                                                            *
Called By   :   core                                                                            *
************************************************************************************************/
HDI_STATUS HDIDialNumber (UBYTE *number_string_p)
{
#if defined(PSTN_MODEM_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT)

    HDI_STATUS status=NOT_OK;
    int    iLen;
    UBYTE os_err = OS_NO_ERR;
   
    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_INTERFACE_ENTRY,"");
    
    OSSemPend(modemStatus[MODEM_INDEX].modemSem,0,&os_err);

    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH," Got the semaphore");

    if(os_err != OS_NO_ERR)
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"Not able to get semaphore");
        return NOT_OK;
    }

    /* do parameter checking here */
    if ((status = SHIM_ValidateDialNumber(number_string_p, &iLen)) != OK)
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"Inavlid number requested for dialing");
        return status;
    }

    /*GURU :  get the semaphore here*/
    status= SHIM_dial_Request(MODEM_INDEX,number_string_p,iLen);
    OSSemPost(modemStatus[MODEM_INDEX].modemSem); 

    if (status == OK)
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"Waking up the modem task");
        /* Wake up the modem task from polling */
        SHIM_WakeupModemTask(MODEM_INDEX);
    }
    
    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_INTERFACE_EXIT,"Status : %s",(status == OK)?"OK":"NOT_OK");

    return status;
#endif /* PSTN_MODEM_SUPPORT || SHIM_USB_MODEM_SUPPORT */

#if !defined(PSTN_MODEM_SUPPORT) && !defined(SHIM_USB_MODEM_SUPPORT) /*real driver */
	MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif /*real driver*/
}

/***********************************************************************************************
FUNCTION    :   HDIRequestModemTx()                                                             *
DESCRIPTION :   After a connection is established with a remote modem                           *
                core calls this function to transfer a chunk of data                            *
                there can be 8 outstanding tranfer requests                                     *
INPUTS      :   buffer_p : data to be transfered                                                *
                num_bytes:num of bytes to transfer                                              *
                request_tag : used for notifying the core when the transfer is complete         *
                event_qualifier:used for notifying the core when the transfer is complete       *
VALID RANGE :   none                                                                            *
OUTPUTS     :   none                                                                            *
RETURNS     :   HDISTATUS                                                                       *
                OK Success                                                                      *
                NOT_OK                                                                          *
                FEATURE_NOT_SUPPORTED                                                           *
                PARAMETER_ERROR                                                                 *
                NO_MODEM_CONNECTION                                                             *
                MODEM_TX_REQUEST_OVERFLOW                                                       *
NOTES       :   none                                                                            *
Called By   :   core                                                                            *
************************************************************************************************/
HDI_STATUS HDIRequestModemTx (UBYTE  *buffer_p,
                                     USHORT num_bytes,
                                     TAG    request_tag,
                                     UBYTE  event_qualifier)
{
#if defined(PSTN_MODEM_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT)
    UBYTE os_err = OS_NO_ERR;
    HDI_STATUS retVal = NOT_OK;

    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_INTERFACE_ENTRY ,"CORE to MODEM: num_bytes:%d, Tag: %p",num_bytes,request_tag);
    
    OSSemPend(modemStatus[MODEM_INDEX].modemSem,0,&os_err); /*GURU avoid */
    if(os_err != OS_NO_ERR)
    {
        MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_ERROR,"Not able to get semaphore");
        return NOT_OK;
    }

    /* do parameter checking here */
    if((buffer_p == NULL) || (num_bytes == 0) || (request_tag == NULL))
    {
        MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_ERROR,"Error in Input parameter");
        return(PARAMETER_ERROR);
    }

    /* This function will put the new data into the buffer Queue.*/
    retVal = SHIM_requestModemTx(MODEM_INDEX,buffer_p,num_bytes,request_tag,event_qualifier);
    OSSemPost(modemStatus[MODEM_INDEX].modemSem);

    if (retVal == OK)
    {
        MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"Waking up the modem task");
        /* Wake up the modem task from polling */
        SHIM_WakeupModemTask(MODEM_INDEX);
    }

    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_INTERFACE_EXIT,"Status : %s",(retVal == OK)?"OK":"NOT_OK");
    
    return retVal;
#endif /* PSTN_MODEM_SUPPORT || SHIM_USB_MODEM_SUPPORT */

#if !defined(PSTN_MODEM_SUPPORT) && !defined(SHIM_USB_MODEM_SUPPORT) /*real driver */
	MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_ERROR,"FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif /*real driver*/

}
/***********************************************************************************************
FUNCTION    :   HDICancelModemTx()                                                              *
DESCRIPTION :   This function is called by the core when it decides to cancel all               *
                the outstanding tranfer requests                                                *
INPUTS      :   none                                                                            *
VALID RANGE :   none                                                                            *
OUTPUTS     :   none                                                                            *
RETURNS     :   HDISTATUS                                                                       *
                OK Success                                                                      *
                NOT_OK                                                                          *
                FEATURE_NOT_SUPPORTED                                                           *
NOTES       :   none                                                                            *
Called By   :   core                                                                            *
************************************************************************************************/

HDI_STATUS HDICancelModemTx (void)
{
#if defined(PSTN_MODEM_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT)
    UBYTE os_err = OS_NO_ERR;
    HDI_STATUS retVal = NOT_OK;

    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_INTERFACE_ENTRY  ,"");
    
    /* This will call the CancelModemTX function which will clear the current
        queue buffers which are not sent. */
    OSSemPend(modemStatus[MODEM_INDEX].modemSem,0,&os_err);
    if(os_err != OS_NO_ERR)
    {
       MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_ERROR,"Not able to get semaphore");
        return NOT_OK;
    }
    retVal = SHIM_cancelModemTx(MODEM_INDEX);
    OSSemPost(modemStatus[MODEM_INDEX].modemSem);
    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_INTERFACE_EXIT,"Status : %s",(retVal == OK)?"OK":"NOT_OK");
    
    return retVal;
#endif /* PSTN_MODEM_SUPPORT || SHIM_USB_MODEM_SUPPORT */

#if !defined(PSTN_MODEM_SUPPORT) && !defined(SHIM_USB_MODEM_SUPPORT) /*real driver */
	MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_ERROR,"FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif /*real driver*/

}
/***********************************************************************************************
FUNCTION    :   HDIPlaceModemOnHook()                                                           *
DESCRIPTION :   This function places the modem on hook                                          *
INPUTS      :   none                                                                            *
VALID RANGE :   none                                                                            *
OUTPUTS     :   hook_status_p : MODEM_ON_HOOK(if the modem is successfully hanged up)           *
                                MODEM_OFF_HOOK                                                  *                       *
RETURNS     :   HDISTATUS                                                                       *
                OK Success                                                                      *
                NOT_OK                                                                          *
                PARAMETER_ERROR                                                                 *
                FEATURE_NOT_SUPPORTED                                                           *
NOTES       :   none                                                                            *
Called By   :   core                                                                            *
************************************************************************************************/
HDI_STATUS HDIPlaceModemOnHook (MODEM_HOOK_STATUSES *hook_status_p)
{    
#if defined(PSTN_MODEM_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT)
    UBYTE os_err = OS_NO_ERR;

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERFACE_ENTRY ,"");
    
    OSSemPend(modemStatus[MODEM_INDEX].modemSem,0,&os_err);
    if(os_err != OS_NO_ERR)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Not able to get semaphore");
        return NOT_OK;
    }

    if (hook_status_p == NULL)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Null pointer parameter");
        return PARAMETER_ERROR;
    }
    /* If this function returns OK then modem is placed in ON-Hook state otherwise
        modem is still in OFF-Hook state. */
    if(SHIM_placeModemOn_Hook(MODEM_INDEX) == OK)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"modem is placed in On-Hook state");
        *hook_status_p = MODEM_ON_HOOK;
    }
    else
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"modem is still in Off-Hook state");
        *hook_status_p = MODEM_OFF_HOOK;
    }
    OSSemPost(modemStatus[MODEM_INDEX].modemSem);

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERFACE_EXIT,"Status : OK, hook_status_p : %d",*hook_status_p);

    return OK;/* Return success to indicate that the call is successfull */
#endif /* PSTN_MODEM_SUPPORT || SHIM_USB_MODEM_SUPPORT */

#if !defined(PSTN_MODEM_SUPPORT) && !defined(SHIM_USB_MODEM_SUPPORT) /*real driver */
	MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif /*real driver*/

}
/***********************************************************************************************
FUNCTION    :   HDIResetModem()                                                                 *
DESCRIPTION :   This function resets the modem                                                  *
INPUTS      :   none                                                                            *
VALID RANGE :   none                                                                            *
OUTPUTS     :   none                                                                            *
RETURNS     :   HDISTATUS                                                                       *
                OK Success                                                                      *
                NOT_OK                                                                          *
                FEATURE_NOT_SUPPORTED                                                           *
NOTES       :   none                                                                            *
Called By   :   core                                                                            *
************************************************************************************************/
HDI_STATUS HDIResetModem (void)
{
    
#if defined(PSTN_MODEM_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT)
    HDI_STATUS retVal;
    UBYTE os_err = OS_NO_ERR;

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERFACE_ENTRY,"");
    
    OSSemPend(modemStatus[MODEM_INDEX].modemSem,0,&os_err);
    if(os_err != OS_NO_ERR)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Not able to get semaphore");
        return NOT_OK;
    }

    /* Perform modem reset and initialise the modem back to it's intial state */
    if((retVal = SHIM_resetModem(MODEM_INDEX)) == OK)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"Modem reset is Successful");
    }
    else
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Failed to reset the modem");
    }
    OSSemPost(modemStatus[MODEM_INDEX].modemSem);

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERFACE_EXIT,"Status : %s",(retVal == OK)?"OK":"NOT_OK");
    
    return retVal;
#endif /* PSTN_MODEM_SUPPORT || SHIM_USB_MODEM_SUPPORT */

#if !defined(PSTN_MODEM_SUPPORT) && !defined(SHIM_USB_MODEM_SUPPORT) /*real driver */
	MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif /*real driver*/
}

/***********************************************************************************************
FUNCTION    :   HDISetModemATConfiguration()                                                    *
DESCRIPTION :   This function provides the interface for the core to issuse an ATcommand type   *
                to configure a specific parameter of the modem with the given value             *
                using  them to configure the modem                                              *
INPUTS      :   command : enum value identifying an ATcommand                                   *
                value   : value to be set for the configuration parameter                       *
VALID RANGE :   none                                                                            *
OUTPUTS     :   none                                                                            *
RETURNS     :   HDISTATUS                                                                       *
                OK Success                                                                      *
                NOT_OK                                                                          *
                PARAMETER_ERROR                                                                 *
                FEATURE_NOT_SUPPORTED                                                           *
                HARDWARE_RESTRICTION                                                            *
NOTES       :   none                                                                            *
Called By   :   HDISetModemParameters                                                           *
************************************************************************************************/
#ifndef ADAPT_SHIM_2_HDI_4_0
HDI_STATUS HDISetModemATConfiguration(HDI_MODEM_AT_COMMAND command, UBYTE value)
{
#if defined(PSTN_MODEM_SUPPORT) || defined(SHIM_USB_MODEM_SUPPORT)
    /* TODO This will just send the command which is sent by core,
        need to map this to the appropriate AT command token. */
    return(SHIM_sendATCommand(MODEM_INDEX,command,value));
#endif /* PSTN_MODEM_SUPPORT || SHIM_USB_MODEM_SUPPORT */

#if !defined(PSTN_MODEM_SUPPORT) && !defined(SHIM_USB_MODEM_SUPPORT) /*real driver */
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif /*real driver*/
}
#endif

#if defined(SHIM_USB_MODEM_SUPPORT)  && defined(NO_CODE)
UBYTE SHIM_GetFreeModemIndex(MODEM_CLASS modemClass)
{
    UBYTE modemIndex, isModemFound = FALSE;
   
    for (modemIndex=0;modemIndex<MAX_MODEM_DEVICE;modemIndex++)
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"modemIndex:%d class:%d",
            modemIndex, modemStatus[modemIndex].modem_class); 
    
        if (modemClass == modemStatus[modemIndex].modem_class
            && -1 == modemStatus[modemIndex].modemFd)
        {
            isModemFound = TRUE;
            break;
        }
    }

    if (FALSE == isModemFound)
    {
       modemIndex = MODEM_INVALID_INDEX;
    }

    return modemIndex;    
}

UBYTE SHIM_GetModemIndex(MODEM_CLASS modemClass,char* deviceName)
{
    UBYTE modemIndex, isModemFound = FALSE;
   
    for (modemIndex=0;modemIndex<MAX_MODEM_DEVICE;modemIndex++)
    {
        if (modemClass == modemStatus[modemIndex].modem_class
            && strcmp(deviceName,modemStatus[modemIndex].device_name) == 0)
        {
            isModemFound = TRUE;
            break;
        }
    }

    if (FALSE == isModemFound)
    {
       modemIndex = MODEM_INVALID_INDEX;
    }

    return modemIndex;    
}
#endif /* SHIM_USB_MODEM_SUPPORT && NO_CODE */


HDI_STATUS HDISHIM_ControlUsbDevice_Ex(SHIMDeviceName deviceName, BOOLEAN isEnable)
{
#if defined(SHIM_USB_MODEM_SUPPORT)   
	HDI_STATUS retVal = OK;
	DeviceName devName;
	MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERFACE_ENTRY,"Modem:%s isEnable:%d",deviceName.name, isEnable);
	devName.name	=	(char *)deviceName.name;
	devName.length	=	deviceName.length;	

	retVal= HDISHIM_ControlUsbDevice(devName,  isEnable);	 

	MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERFACE_EXIT,"Status : %s",(retVal == OK)?"OK":"NOT_OK");
	return retVal;    
#else
	MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"FEATURE_NOT_SUPPORTED");
	return FEATURE_NOT_SUPPORTED;
#endif /* SHIM_USB_MODEM_SUPPORT */    

	
}


/* CORE has to pass the deviceName which posted from osw_pnp interface */
HDI_STATUS HDISHIM_ControlUsbDevice(DeviceName deviceName, BOOLEAN isEnable)
{
#if defined(SHIM_USB_MODEM_SUPPORT)    
    HDI_STATUS retVal = OK;
    UBYTE num_devices, os_err;
    int32_t tmpFd = -1;
    OSW_PNP_SERIAL_DEVICE_INFO serialDeviceInfo;

    SHIM_DEV_INFO *pShim_dev_info;
    OSW_PNP_DEV_INFO *pnp_dev_info;
    USHORT configFileIndex;
	
    char buffer[USB_MODEM_FD_BUFFER_SIZE]={0};
    
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERFACE_ENTRY,"Modem:%s isEnable:%d",deviceName.name, isEnable);
    
    OSSemPend(modemStatus[MODEM_INDEX].modemSem,0,&os_err);
    if(os_err != OS_NO_ERR)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Not able to get semaphore");
        return NOT_OK;
    }
    
#ifdef NO_CODE
    num_devices = SHIM_GetFreeModemIndex(MODEM_USB);

    if (num_devices == MODEM_INVALID_INDEX)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"MODEM_USB not found");
        OSSemPost(modemStatus[MODEM_INDEX].modemSem);        
        return NOT_OK;        
    }
#else
	num_devices = MODEM_INDEX;
#endif

    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"SHIM_SerialOpenDevice name:%s", deviceName.name);        

    if (isEnable == TRUE)
    {
    	if (modemStatus[num_devices].isDeviceOpened == TRUE)
    	{
    		MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Device already Opened");
    		OSSemPost(modemStatus[MODEM_INDEX].modemSem);        
    		return NOT_OK;
    	}
	
	 if (SHIM_SerialOpenDevice(deviceName, &tmpFd) != OK )
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"SHIM_SerialOpenDevice failed");
            OSSemPost(modemStatus[MODEM_INDEX].modemSem);        
            return NOT_OK;                
        }

        modemStatus[num_devices].isDeviceOpened = TRUE;

        /* Initialize storage device info */
        serialDeviceInfo.device.name = (char *)malloc(NDS_MAX_DEV_LENGTH);
        if (!serialDeviceInfo.device.name)
        {
            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"Failed to allocate memory of size %d bytes",NDS_MAX_DEV_LENGTH);
        }
        
        strncpy(serialDeviceInfo.device.name, deviceName.name,(strlen(deviceName.name) +1));
        serialDeviceInfo.device.length = (strlen(deviceName.name) +1);        

	pShim_dev_info = SHIMgetDeviceFromList(deviceName); 
	if(pShim_dev_info != NULL)
	{
	    pnp_dev_info = pShim_dev_info->pnpDevInfo;
           configFileIndex = pnp_dev_info->bus.usb.configIndex;
           MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"configFileIndex: %d ",configFileIndex);
	}
	else
	{
            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_FATAL,"configFileIndex not found! Failed to retrieve modem device name(%s) from devicelist",deviceName);		
		OSSemPost(modemStatus[MODEM_INDEX].modemSem);        
		return NOT_OK;
	}

        SHIM_SerialGetDeviceInfoByName(deviceName, &serialDeviceInfo);

#ifdef NO_CODE
        for(num_devices=ModemDeviceInfo.usbModemStartIndex;num_devices<MAX_MODEM_DEVICE;num_devices++)
#endif			
        {
            modemStatus[num_devices].modemFd = tmpFd;

            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"num_devices:%d modemFd:%d write_fifo_fd: %d, [read_fifo_fd:%d] Activate USB modem",
                num_devices, modemStatus[num_devices].modemFd, modemStatus[num_devices].write_fifo_fd, modemStatus[num_devices].read_fifo_fd);

            strncpy(modemStatus[num_devices].device_name, deviceName.name,(strlen(deviceName.name) +1));
            
            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"SHIM_SerialOpenDevice fd:%d name:%s",
                modemStatus[num_devices].modemFd, modemStatus[num_devices].device_name);        

            modemStatus[num_devices].modemCaps.stopBits = serialDeviceInfo.stopBits;
            modemStatus[num_devices].modemCaps.parities = serialDeviceInfo.parities;
            modemStatus[num_devices].modemCaps.dataBits = serialDeviceInfo.dataBits;
            modemStatus[num_devices].modemCaps.flowControls = serialDeviceInfo.flowControls;
            modemStatus[num_devices].modemCaps.baudRates = serialDeviceInfo.baudRates;
            modemStatus[num_devices].modemCaps.readableLines = serialDeviceInfo.readableLines;
            modemStatus[num_devices].modemCaps.writeableLines = serialDeviceInfo.writeableLines;
            
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"\n----------------------\nModem Capabilities\n---------------------------");
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,
                "\nbaudRates:0x%X dataBits: 0x%X flowControls: 0x%X parities :0x%X\n readableLines: 0x%X\n stopBits : 0x%X\n writeableLines 0x%X",
                        modemStatus[num_devices].modemCaps.baudRates,
                        modemStatus[num_devices].modemCaps.dataBits,
                        modemStatus[num_devices].modemCaps.flowControls,
                        modemStatus[num_devices].modemCaps.parities,
                        modemStatus[num_devices].modemCaps.readableLines,
                        modemStatus[num_devices].modemCaps.stopBits,
                        modemStatus[num_devices].modemCaps.writeableLines);

            if (SHIM_ConfigUsbModem(configFileIndex) != OK)
            {
                MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"SHIM_ConfigUsbModem failed, modem Index:%d",num_devices);
                
                retVal = NOT_OK;
            }        
    
            memset(buffer,0,sizeof(buffer));
            strncpy(buffer,ACTIVATE_USB_MODEM,sizeof(buffer));

            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"num_devices:%d modemFd:%d write_fifo_fd: %d, [read_fifo_fd:%d] Activate USB modem",
                num_devices, modemStatus[num_devices].modemFd, modemStatus[num_devices].write_fifo_fd, modemStatus[num_devices].read_fifo_fd);

            write(modemStatus[num_devices].write_fifo_fd,buffer,strlen(buffer)); 
        }        

	 free(serialDeviceInfo.device.name);
    }
    else
    {
        if (modemStatus[num_devices].modemFd == -1)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"Serial device is already closed or not opened, invalid request");
            retVal = NOT_OK;
        }

        memset(buffer,0,sizeof(buffer));
        strncpy(buffer,DEACTIVATE_USB_MODEM,sizeof(buffer));
        write(modemStatus[num_devices].write_fifo_fd,buffer,strlen(buffer)); 
        
        modemStatus[num_devices].isDeviceOpened = FALSE;            
        modemStatus[num_devices].currentModemState = MODEM_STATE_ON_HOOK;
        
        if (retVal != NOT_OK && 
            SHIM_SerialCloseDevice(modemStatus[num_devices].modemFd) != OK )
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"SHIM_SerialCloseDevice failed");
        }
    }

    OSSemPost(modemStatus[MODEM_INDEX].modemSem);
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERFACE_EXIT,"Status : %s",(retVal == OK)?"OK":"NOT_OK");
    
    return retVal;    
#else
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif /* SHIM_USB_MODEM_SUPPORT */    
}

