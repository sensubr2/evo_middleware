/*****************************************************************************

*  Copyright (c) 2009  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :  
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name                  :  shim_modem_usb.c
*  Author                      :  vedhanayagamg
*  Originated                 :  Jan 3 2012
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   vedhanayagamg    $$Date:   Jan 3 2012 14:14:00  $
******************************************************************************/
/*
CQ=> ULive00979419-Implementation of USB Serial Modem feature support in SHIM - v2.48
CQ=> ULive01749199-Support for configuring any inserted usb modem device's AT command list during run time -CI_382
CQ=> ULive01916714 - reset usb modem internal structures for every new configuration read CI_427
*/

#include<stdio.h>
#include<stdlib.h>
#include <ctype.h>
#include "shim_modem.h"

#if defined(SHIM_USB_MODEM_SUPPORT)  
#include "osw_serial.h"
#endif

#define USB_MODEM_DUMMY_BUFFER_SIZE                     (25)
#define USB_MODEM_DEFAULT_SERIAL_STOP_BITS           (SERIAL_STOP_BITS_1)
#define USB_MODEM_DEFAULT_SERIAL_PARITY                 (SERIAL_PARITY_NONE)
#define USB_MODEM_DEFAULT_SERIAL_DATA_BITS           (SERIAL_DATA_BITS_8)
#define USB_MODEM_DEFAULT_SERIAL_BAUD_RATE          (SERIAL_BAUD_RATE_9600)
#define USB_MODEM_DEFAULT_SERIAL_FLOW_CONTROL   (SERIAL_FLOW_CONTROL_XON_XOFF)

extern modemStatusStruct modemStatus[];
extern ModemDeviceInfoStruct ModemDeviceInfo; 
extern OS_EVENT *driver_sync_sem;

extern HDI_STATUS SHIM_getModemConfigParam(int modemIndex,char *parameter, char *option);
extern HDI_STATUS SHIM_getModemData(int modemIndex,unsigned char * buffer,int * bufferSize,int timeout);
extern HDI_STATUS SHIM_dial_Number(int modemIndex);
extern int SHIM_modemOpenFifo( char *filename,int *read_fd, int *write_fd);

#if defined(SHIM_USB_MODEM_SUPPORT)  
static ULONG UsbModemTaskStack[MODEM_STACK_SIZE/ 4];
static unsigned char data_Buffer[MAX_READ_LENGTH]; /*buffer for reading incoming data from the remote modem*/
HDI_STATUS usbModemInit(void);
HDI_STATUS SHIM_ConfigUsbModem(USHORT configFileIndex);


static void usbModemTask(void *data);

/* This will perform polling on the line state as well as on the data lines. */
static void usbModemTask(void *data)
{
    UBYTE os_err;
    int num_devices=0;
    int rv=0;
    int num_bytes=0;
    struct   pollfd pollfds;
    uint32_t poll_timer=0;
    int rval=0;
    char dummy_buff[USB_MODEM_DUMMY_BUFFER_SIZE];
    
    BOOLEAN isActivated = FALSE, isCfgRead = FALSE, DialNumber = FALSE;
    
    MODEM_DBG(FEATURE_MODEM_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"Entered ModemTask ");

    OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
    OSSemPost(driver_sync_sem);

    memset(dummy_buff,0,sizeof(dummy_buff));
   
    if (MAX_USB_MODEM_DEVICE != 0)
    {
        num_devices=0;
        while(true)
        {
            OSSemPend(modemStatus[num_devices].modemSem,0,&os_err);

            if(os_err != OS_NO_ERR)
            {
                MODEM_DBG(FEATURE_MODEM_REST_ALL,SHIM_LOG_FATAL," Not able to get semaphore");
            }

        /* Get the current state of the modem to Check if there is any data to transfer */
            if( ( modemStatus[num_devices].currentModemState == MODEM_STATE_CONNECTED_DATA_MODE ) ||
            ( modemStatus[num_devices].currentModemState == MODEM_STATE_CONNECTED_COMMAND_MODE ) )
            {
                MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"State = cmd or data mode outstanding_tx_req:%d", modemStatus[num_devices].out_standing_transfer_requests);
                
                /* Check is there any datat to transfer and for this modem should be in connected state. */
                /* If there is any out standing data which needs to be transfered then
                perform transfer of data to the modem */
                if( modemStatus[num_devices].out_standing_transfer_requests >0 )
                {
                    if(modemStatus[num_devices].currentModemState == MODEM_STATE_CONNECTED_COMMAND_MODE )
                    {
                        /* perform escape sequence send to switch back to data mode in connect state. */
                        if(SHIM_switchToDataMode(num_devices) == OK)
                        {
                            modemStatus[num_devices].currentModemState = MODEM_STATE_CONNECTED_DATA_MODE;
                        }
                        else
                        {
                            /* Not able to bring back modem to data transfer mode. */
                            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"unable to send escape sequence to modem to bring it back to data mode");
                            OSSemPost(modemStatus[num_devices].modemSem);
                            continue;
                        }
                    }

                    /* Send the data */
                    if(SHIM_modemTransfer(num_devices) != OK)
                    {
                        MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_ERROR," Error in sending the data to the modem.....!");
                    }

                }
                /* Check is there any data to read from the modem since it is in the connected state
                and it is the user data, */

                if( modemStatus[num_devices].currentModemState == MODEM_STATE_CONNECTED_DATA_MODE )
                {
                    num_bytes=MAX_READ_LENGTH;
                    memset(data_Buffer,0,MAX_READ_LENGTH);
                    if(SHIM_getModemData(num_devices,data_Buffer, &num_bytes,POLL_FOR_DATA_PERIOD) != OK)
                    {
                        MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_ERROR,"SHIM_getModemData failed on dataBuffer");
                    }
                    else
                    {
                        /*read is done into dataBuffer. we have to copy the data to core buffers*/
                        if(num_bytes>0)
                        {
                            MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"Before calling SHIM_sendDataToCore");
                            rv=SHIM_sendDataToCore(num_devices, (char *)data_Buffer,num_bytes);
                            if(rv!=OK)
                            {
                                MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_ERROR,"SHIM_sendDataToCore failed on dataBuffer");
                            }
                        }
                    }
                }
            }

            /* There is a request for dialing a new number */
            if(modemStatus[num_devices].dialRequest ==  TRUE)
            {
                MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"Processing the dial request");
                /* Process the new request which has come from core - SHIM_processDialRequest */

                if( modemStatus[num_devices].currentModemState== MODEM_STATE_ON_HOOK )
                {
                    /* If modem is in On-Hook state then perform configuration of the modem. then perform
                        dialing of new number. */   
                        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"Modem is configured and it is ready for dialing new number");
                        DialNumber = TRUE;/* Set the variable to indicate that dialing can be performed. */
                }
                
                /* Depending on the configuration perform dialing.*/
                if( DialNumber == TRUE 
                    && SHIM_dial_Number(num_devices) != OK)
                {
                    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR, "not able to process the request- check the LOG..........!");
                    /* Placing modem back in on-hook state */
                    if(SHIM_placeModemOn_Hook(num_devices) != OK)
                    {
                        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR," No Dial Tone Not able to place modem in On-Hook Still setting the state to ON-Hook Config.......!");
                    }
                }
                else
                {
                    /* Setting modem state to connected data mode modem is ready in data transfer modem. */
                    modemStatus[num_devices].currentModemState = MODEM_STATE_CONNECTED_DATA_MODE;
                    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH," Able to dial the requested number");
                }
                
                /* Processed the dail request, and notified the core also, reset the flag.*/
                modemStatus[num_devices].dialRequest = FALSE;
            }        

            OSSemPost(modemStatus[num_devices].modemSem);

            /* This is set to default 2sec because shim is required to get line status for every 2sec. */
            /* If a project needs to reduce this period, the same can be configured at modem.cfg */
            if (modemStatus[num_devices].currentModemState == MODEM_STATE_CONNECTED_DATA_MODE)
            {
                poll_timer = POLL_PERIOD_IN_DATA_MODE * MILLISEC_PER_TICK;
            }
            else if (isCfgRead == FALSE)
            {
                /* timeout period is INFINITIVE till the cfg file read */    
                poll_timer = (uint32_t)-1U; /* modemStatus[num_devices].modem_task_poll_period * MILLISEC_PER_TICK; */
            }

            pollfds.fd = modemStatus[num_devices].read_fifo_fd;
            pollfds.events = POLLIN;
            pollfds.revents = 0;

            rval = poll(&pollfds, 1, poll_timer);

            if (rval > 0)
            {
                /* Clear the read buffer */
                MODEM_DBG(FEATURE_MODEM_REST_ALL,SHIM_LOG_DEBUG_HIGH,"after poll read_fifo_fd:%d", modemStatus[num_devices].read_fifo_fd);        

                read(modemStatus[num_devices].read_fifo_fd,dummy_buff,USB_MODEM_DUMMY_BUFFER_SIZE);
            }
            else if (rval < 0)
            {
                MODEM_DBG(FEATURE_MODEM_REST_ALL,SHIM_LOG_FATAL,"Poll failed. Critical error");
                continue;
            }            
                   
            if (isActivated == FALSE)
            {
                if (strcmp(dummy_buff,ACTIVATE_USB_MODEM) == 0)
                {
                    isActivated     = TRUE;
                    memset(dummy_buff,0,sizeof(dummy_buff));                

                    /* Perform Modem configuration by issuing the AT commands to the modem. */
                    OSSemPend(modemStatus[num_devices].modemSem,0,&os_err);
                    if(os_err != OS_NO_ERR)
                    {
                        MODEM_DBG(FEATURE_MODEM_REST_ALL,SHIM_LOG_ERROR," Not able to get semaphore");
                    }
                    
                    if(SHIM_performModemInit(num_devices) == NOT_OK)
                    {
                        MODEM_DBG(FEATURE_MODEM_REST_ALL,SHIM_LOG_ERROR," SHIM_performModemInit returned error ...!");
                    }

                    poll_timer = modemStatus[num_devices].modem_task_poll_period * MILLISEC_PER_TICK; 
                    isCfgRead = TRUE;
                    OSSemPost(modemStatus[num_devices].modemSem);
                
                    MODEM_DBG(FEATURE_MODEM_REST_ALL,SHIM_LOG_DEBUG_HIGH,"Usb modem activated");                    
                }                
                else if (strcmp(dummy_buff,DEACTIVATE_USB_MODEM) == 0)
                {
                    /* todo: DEACTIVATE_USB_MODEM 
                        Need to check the caller sequence.. 
                    */
                }
            }            
        }
    }    
    
    MODEM_DBG(FEATURE_MODEM_REST_ALL,SHIM_LOG_INTERNAL_EXIT," exiting from ModemTask");
}

extern HDI_STATUS SHIM_resetCDIResponse(int modemIndex);
        
/* This is the init function which performs opening of USB modem */
HDI_STATUS usbModemInit(void)
{
    UBYTE os_err, count = 0;
    int num_devices=0;
    HDI_STATUS status = OK;
    int num_fd_opened=0;
    char modem_fifo[30];
    int rv;
        
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_ENTRY ,"modemfun:usbModemInit invoked");

    /* Perform opening of USB modem. */
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," Performing modem device open, startIndex:%d", ModemDeviceInfo.usbModemStartIndex);
    
    for (num_devices=ModemDeviceInfo.usbModemStartIndex;num_devices<MAX_MODEM_DEVICE;num_devices++)
    {
        memset (&modemStatus[num_devices],0,sizeof (modemStatusStruct));

        /* Create semaphore which will be used while performing operation on the modem device.*/
        modemStatus[num_devices].modemSem = OSSemCreate(1);
        
        modemStatus[num_devices].modem_class = MODEM_USB;
        modemStatus[num_devices].modemFd  = -1;  
        modemStatus[num_devices].isDeviceOpened = FALSE;

	 SHIM_resetCDIResponse(num_devices);	

        /* enable softwrae flow control */

        sprintf(modem_fifo,"/fifo/usb-modem%d",num_devices);

        if((rv=SHIM_modemOpenFifo(modem_fifo,&modemStatus[num_devices].read_fifo_fd,
                      &modemStatus[num_devices].write_fifo_fd))==-1)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG, SHIM_LOG_ERROR, "Failed to create Modem Fifo");
        }

        /*increment the num of fds opened and configured*/
        num_fd_opened++;        
        count++;

        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," /fifo/usb-modem0 opened! num_devices: %d read_fifo_fd:%d write_fifo_fd:%d", 
            num_devices,
            modemStatus[num_devices].read_fifo_fd,
            modemStatus[num_devices].write_fifo_fd);        
    }

    ModemDeviceInfo.numModemDevices += count;

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," modem_class: MODEM_USB ! startIndex:%d", ModemDeviceInfo.usbModemStartIndex);
    
    if((os_err = (UBYTE)OSAddTask(usbModemTask, MODEM_PRIORITY, UsbModemTaskStack, MODEM_STACK_SIZE)) != OS_NO_ERR)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"can't create ModemTask thread errno = %d", os_err);
        status = NOT_OK;
    }

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_EXIT," Exiting from usbModemInit(): status: %d", status);
    return status;
}


/* This is the init function which performs opening of PSTN modem if it is
	supported by drivers. */
HDI_STATUS SHIM_ConfigUsbModem(USHORT configFileIndex)
{
    HDI_STATUS status=OK;
    int num_devices;
    uint8_t lines=0;
    char modem_configuration[AT_CMD_LIST_LEN];
    OSW_PNP_SERIAL_DEVICE_CONFIG serialModemConfig;

    num_devices = MODEM_INDEX;
    
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_ENTRY ,"modemIndex:%d configFileIndex:%d", num_devices, configFileIndex);
    
    /* Perform opening of PSTN modem. */
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," Configuring modem configFileIndex:%d", configFileIndex);
    do 
    {
        modemStatus[num_devices].currentModemState = MODEM_STATE_ON_HOOK; /* This will be the default state */
        modemStatus[num_devices].out_standing_transfer_requests=0;
        modemStatus[num_devices].current_request=0;
        modemStatus[num_devices].caller_id_support_enabled=FALSE;
        modemStatus[num_devices].caller_id_session_tag=1;
        modemStatus[num_devices].caller_id_poll_count=5;

        /* Perform Reading of modem config file. */
        if(SHIM_ReadUsbModemConfig(configFileIndex,&modemStatus[num_devices].modemCfgListSize, MODEM_USB) == NOT_OK)
        {
            /* Reading of modem config file is failure, not able to progress further. */
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," Error in reading the modem config file ");
            status = NOT_OK;
        }
        
        /* Reading always_dial_in_tone mode configuration */
        modemStatus[num_devices].always_dial_in_tone_mode = FALSE;
        
        if (SHIM_getModemConfigParam(num_devices, "ALWAYS_DIAL_IN_TONE_MODE", modem_configuration) == OK)
        {
            if(strstr(modem_configuration, "YES"))
                modemStatus[num_devices].always_dial_in_tone_mode= TRUE;
            else
                modemStatus[num_devices].always_dial_in_tone_mode = FALSE;
        }
        
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"ALWAYS_DIAL_IN_TONE_MODE is set to %d", 
            modemStatus[num_devices].always_dial_in_tone_mode);       

        if (SHIM_getModemConfigParam(num_devices, "GROUP_AT_COMMANDS", modem_configuration) != OK)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"Unable to find GROUP_AT_COMMANDS from modem.cfg, using default configuration");
            modemStatus[num_devices].group_at_cmds = DEFAULT_AT_CMDS_GROUPING;
        }
        else
        {
            if (strstr(modem_configuration,ENABLE_AT_CMDS_STRING) !=NULL)
            {
                modemStatus[num_devices].group_at_cmds = TRUE;
            }
            else if (strstr(modem_configuration,DISABLE_AT_CMDS_STRING) !=NULL)
            {
                modemStatus[num_devices].group_at_cmds = FALSE;
            }
        }

        if (SHIM_getModemConfigParam(num_devices, "SERIAL_STOP_BITS", modem_configuration) != OK)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"SERIAL_STOP_BITS is not specified in modem.cfg");
            serialModemConfig.stopBits = USB_MODEM_DEFAULT_SERIAL_STOP_BITS;
        }
        else
        {
            serialModemConfig.stopBits = atoi(modem_configuration);
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"SERIAL_STOP_BITS : %#x",serialModemConfig.stopBits);
        }

        if (SHIM_getModemConfigParam(num_devices, "SERIAL_PARITY", modem_configuration) != OK)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"SERIAL_PARITY is not specified in modem.cfg");
            serialModemConfig.parity = USB_MODEM_DEFAULT_SERIAL_PARITY;
        }
        else
        {
            serialModemConfig.parity = atoi(modem_configuration);
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"SERIAL_PARITY : %#x",serialModemConfig.parity);
        }

        if (SHIM_getModemConfigParam(num_devices, "SERIAL_DATA_BITS", modem_configuration) != OK)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"SERIAL_DATA_BITS is not specified in modem.cfg");
            serialModemConfig.dataBits = USB_MODEM_DEFAULT_SERIAL_DATA_BITS;            
        }
        else
        {
            serialModemConfig.dataBits = atoi(modem_configuration);
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"SERIAL_DATA_BITS : %#x",serialModemConfig.dataBits);
        }

        if (SHIM_getModemConfigParam(num_devices, "SERIAL_BAUD_RATE", modem_configuration) != OK)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"SERIAL_BAUD_RATE is not specified in modem.cfg");
            serialModemConfig.baudRate = USB_MODEM_DEFAULT_SERIAL_BAUD_RATE;             
        }
        else
        {
            serialModemConfig.baudRate = atoi(modem_configuration); 
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"SERIAL_BAUD_RATE : %#x",serialModemConfig.baudRate);
        }

        if (SHIM_getModemConfigParam(num_devices, "SERIAL_FLOW_CONTROL", modem_configuration) != OK)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"SERIAL_FLOW_CONTROL is not specified in modem.cfg");
            serialModemConfig.flowControl = USB_MODEM_DEFAULT_SERIAL_FLOW_CONTROL;
        }
        else
        {
            serialModemConfig.flowControl = atoi(modem_configuration); 
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"SERIAL_FLOW_CONTROL : %#x",serialModemConfig.flowControl);
        }

        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,
            "Baudrate:0x%x, FlowCtrl:0x%x, dataBits:0x%x, parity: 0x%x, stopbits: 0x%x",
             serialModemConfig.baudRate,serialModemConfig.flowControl,serialModemConfig.dataBits, 
             serialModemConfig.parity,serialModemConfig.stopBits);                

        /* Issue Serial configure ioctl. */            
        if(SHIM_SerialConfigureDevice(modemStatus[num_devices].modemFd,&serialModemConfig) != OK)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," SHIM_SerialConfigureDevice failure");
            status = NOT_OK;
            break;
        }
        else
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," serial  configuration of modem is successful");
        }
        
        if(SHIM_SerialGetLines (modemStatus[num_devices].modemFd,&lines) != OK)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," SHIM_SerialGetLines failure");
            status = NOT_OK;
            break;            
        }
        else
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," serial  line info is available lines=0x%X",lines);
        }
#if 0 /*  set line is failing for reliance ZTE dongle. commented since this is not mandatory */
        /* Perform line configuration. */        
        lines = SERIAL_FLOW_CONTROL_XON_XOFF;
        if(SHIM_SerialSetLines(modemStatus[num_devices].modemFd,&lines) != OK)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"SHIM_SerialSetLines failure, not able to set line standard ");
            status |= NOT_OK;
        }
        else
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"serial  line setting for modem is successful");
        }
#endif		

        /* Get the default speed, error correction, compression */
        if (SHIM_getModemConfigParam(num_devices, "DEFAULT_SPEED", modem_configuration) != OK)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Default speed is not specified in modem.cfg");
            modemStatus[num_devices].default_speed= DEFAULT_MODEM_CONNECTION_SPEED;
        }
        else
        {
            modemStatus[num_devices].default_speed= atoi(modem_configuration);
            /* TBD - Code needs to be written to validate it */
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"Default speed : %d",modemStatus[num_devices].default_speed);
        }

        if (SHIM_getModemConfigParam(num_devices, "DEFAULT_ERROR_CORRECTION", modem_configuration) != OK)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Default Error correction is not specified in modem.cfg");
            modemStatus[num_devices].default_ec_mode= DEFAULT_MODEM_ERROR_CORRECTION;
        }
        else
        {
            modemStatus[num_devices].default_ec_mode= atoi(modem_configuration);
            /* TBD - Code needs to be written to validate it */
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"Default error correction : %d",modemStatus[num_devices].default_ec_mode);
        }

        if (SHIM_getModemConfigParam(num_devices, "DEFAULT_DATA_COMPRESSION", modem_configuration) != OK)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Default data compression is not specified in modem.cfg");
            modemStatus[num_devices].default_dc_mode= DEFAULT_MODEM_DATA_COMPRESSION;
        }
        else
        {
            modemStatus[num_devices].default_dc_mode= atoi(modem_configuration);
            /* TBD - Code needs to be written to validate it */
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"Default data compression : %d",modemStatus[num_devices].default_dc_mode);
        }

        if (SHIM_getModemConfigParam(num_devices, "TIMEOUT_FOR_DIAL_TONE_RESPONSE", modem_configuration) != OK)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"TIMEOUT_FOR_DIAL_TONE_RESPONSE is not specified in modem.cfg");
            modemStatus[num_devices].timeout_for_dial_tone= DEFAULT_TIMEOUT_FOR_DIAL_TONE_RESPONSE;
        }
        else
        {
            modemStatus[num_devices].timeout_for_dial_tone= atoi(modem_configuration);
            /* TBD - Code needs to be written to validate it */
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"TIMEOUT_FOR_DIAL_TONE_RESPONSE : %d",modemStatus[num_devices].timeout_for_dial_tone);
        }

        if (SHIM_getModemConfigParam(num_devices, "TIMEOUT_FOR_DIAL_COMPLETE_RESPONSE", modem_configuration) != OK)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"TIMEOUT_FOR_DIAL_COMPLETE_RESPONSE is not specified in modem.cfg");
            modemStatus[num_devices].timeout_for_dial_complete= DEFAULT_TIMEOUT_FOR_DIAL_COMPLETE_RESPONSE;
        }
        else
        {
            modemStatus[num_devices].timeout_for_dial_complete= atoi(modem_configuration);
            /* TBD - Code needs to be written to validate it */
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"TIMEOUT_FOR_DIAL_COMPLETE_RESPONSE : %d",modemStatus[num_devices].timeout_for_dial_complete);
        }

        if (SHIM_getModemConfigParam(num_devices, "AT_CMD_POLL_TIMEOUT", modem_configuration) != OK)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"AT_CMD_POLL_TIMEOUT is not specified in modem.cfg");
            modemStatus[num_devices].at_cmd_polltimeout= DEFAULT_AT_CMD_POLL_TIMEOUT;
        }
        else
        {
            modemStatus[num_devices].at_cmd_polltimeout= atoi(modem_configuration);
            /* TBD - Code needs to be written to validate it */
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"AT_CMD_POLL_TIMEOUT : %d",modemStatus[num_devices].at_cmd_polltimeout);
        }

        if (SHIM_getModemConfigParam(num_devices, "DIAL_RESPONSE_TIMEOUT", modem_configuration) != OK)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"DIAL_RESPONSE_TIMEOUT is not specified in modem.cfg");
            modemStatus[num_devices].complete_dial_response_timeout= DEFAULT_TIMEOUT_FOR_DIAL_RESPONSE;
        }
        else
        {
            modemStatus[num_devices].complete_dial_response_timeout= atoi(modem_configuration);
            /* TBD - Code needs to be written to validate it */
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"DIAL_RESPONSE_TIMEOUT : %d",modemStatus[num_devices].complete_dial_response_timeout);
        }

        if (SHIM_getModemConfigParam(num_devices, "MODEM_TASK_POLL_PERIOD", modem_configuration) != OK)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"MODEM_TASK_POLL_PERIOD is not specified in modem.cfg");
            modemStatus[num_devices].modem_task_poll_period= DEFAULT_MODEM_TASK_POLL_PERIOD;
        }
        else
        {
            modemStatus[num_devices].modem_task_poll_period= atoi(modem_configuration);
            /* TBD - Code needs to be written to validate it */
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"MODEM_TASK_POLL_PERIOD : %d",modemStatus[num_devices].modem_task_poll_period);
        }

        if (SHIM_getModemConfigParam(num_devices, "ESCAPE_SEQUENCE_DELAY", modem_configuration) != OK)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"ESCAPE_SEQUENCE_DELAY is not specified in modem.cfg");
            modemStatus[num_devices].escape_sequence_delay= DEFAULT_ESCE_SEQ_DELAY;
        }
        else
        {
            modemStatus[num_devices].escape_sequence_delay= atoi(modem_configuration);
            /* TBD - Code needs to be written to validate it */
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"ESCAPE_SEQUENCE_DELAY : %d",modemStatus[num_devices].escape_sequence_delay);
        }
 
        if (SHIM_getModemConfigParam(num_devices, "WILD_CHARACTER", modem_configuration) != OK)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"WILD_CHARACTER is not specified in modem.cfg");
            modemStatus[num_devices].wild_char= DEFAULT_WILD_CHARACTER;
        }
        else
        {
            modemStatus[num_devices].wild_char= modem_configuration[0];
            /* TBD - Code needs to be written to validate it */
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"WILD_CHARACTER : %c",modemStatus[num_devices].wild_char);
        }

        /* After all the serial configuration is successfull we need to perform actual modem configuration through AT's command */
    }while(0);
    
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_EXIT," Exiting from SHIM_ConfigUsbModem()");
    return status;
}

#endif

