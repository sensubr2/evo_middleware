/*
CQ=> ULive00979419-Implementation of USB Serial Modem feature support in SHIM - v2.48
CQ=>ULive01274982 - Close funtions needs to be implemenated for CDI devices opened by SHIM - v2.82
*/

#include<stdio.h>
#include<stdlib.h>
#include <ctype.h>
#include "shim_modem.h"
/* Issue 806 */

#define MODEM_DUMMY_BUFFER_SIZE                     (10)

extern modemStatusStruct modemStatus[MAX_MODEM_DEVICE];
static ULONG ModemTaskStack[MODEM_STACK_SIZE/ 4];
extern OS_EVENT *driver_sync_sem;
extern transferElements modemQueue[MAX_MODEM_DEVICE][MAX_REQUESTS];
static unsigned char data_Buffer[MAX_READ_LENGTH];/*buffer for reading incoming data from the remote modem*/

int  flush_driver_buffers(int device_num);

HDI_STATUS SHIM_getCurrentLineState(int modemIndex,uint8_t *lineState);
HDI_STATUS pstnModemInit(uint32_t *numModemDevices);
HDI_STATUS   SHIM_check_for_incoming_ring(int device_num);

static void pstnModemTask(void *data);
HDI_STATUS SHIMCloseModemDevice(void);
extern HDI_STATUS SHIM_getModemConfigParam(int modemIndex,char *parameter, char *option);
extern HDI_STATUS SHIM_isBaudrateValid (uint32_t *baud_rate);
extern HDI_STATUS SHIM_getModemData(int modemIndex,unsigned char * buffer,int * bufferSize,int timeout);
extern HDI_STATUS SHIM_sendATCommand(int modemIndex,char *AT_CMD_Token,int value,char *success_response, char *error_response,BOOLEAN at_cmd_is_framed);
extern HDI_STATUS SHIM_isFlowControlValid (const char *flowctrl_str, uint32_t *flow_control);
extern HDI_STATUS   SHIM_ModemGetLines (int device_num, uint8_t *read_lines);
extern HDI_STATUS SHIM_extractCallerIdDetails(char *caller_id_data, int buff_size,int device_num);
extern HDI_STATUS SHIM_dial_Number(int modemIndex);

extern int SHIM_modemOpenFifo( char *filename,int *read_fd, int *write_fd);

/******************************************************************************/
/* This function returns the current state of the line
	by issuing SERIAL_GET_CONNECTION_STATUS ioctl on the device.*/
HDI_STATUS SHIM_getCurrentLineState(int modemIndex,uint8_t *lineState)
{
    HDI_STATUS retVal=OK;

    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_INTERNAL_ENTRY," Entered  -- modemIndex:%d",modemIndex);
    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"modemFd:%d", modemStatus[modemIndex].modemFd);

    /* Check whether device is opened and it's capabilities are retrieved if it is then check for the line state.*/
    if( modemStatus[modemIndex].modemFd != -1 )
    {                
        /* Get the current state of the line. */
        if(MODEM_PI_IOCTL(modemStatus[modemIndex].modemFd,SERIAL_GET_CONNECTION_STATUS,lineState) == -1)
        {
            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"IOCTL SERIAL_GET_CONNECTION_STATUS failed Error = %d",errno);
            retVal = NOT_OK;
        }
        else
        {
            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"Current LineState = %u",*lineState);
        }            
    }
    else
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"dev/nds/modem%d device is not opened",modemIndex);
        retVal = NOT_OK;
    }
    
    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_INTERNAL_EXIT," exiting  with return value= %d",retVal);

    return retVal;
}


/* This function will set the line standard to the given tx_level value. */
HDI_STATUS SHIM_setPstnModemLineTxLevel(int32_t modemIndex, UBYTE tx_level)
{
    HDI_STATUS retVal=OK;
    int cdiTxlevel=0;
    char AT_Resp[AT_CMD_STR_LEN];
    char success_response[MAX_SUCCESS_RESPONSE_LENGTH];
    char fail_response[MAX_ERROR_RESPONSE_LENGTH];
    
    memset(success_response,0,MAX_SUCCESS_RESPONSE_LENGTH);
    strcpy(success_response,EXP_OK_RESP);         /*this is for commands for whick OK response is expected*/

    memset(fail_response,0,MAX_ERROR_RESPONSE_LENGTH);
    strcpy(fail_response,EXP_ERROR_RESP);         /*this is for commands for whick ERROR response is expected*/

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"entered modemIndex:%d tx_level:%d ",modemIndex,tx_level);

    /* Setting the TX level, the conversion rate supported by device is 0 to 15 but HDI
        values are from 0 to 255. so the conversion factor is tx_level / 17. */
        
    if (modemStatus[modemIndex].modem_Type != BRCM_SOFTMODEM)
    {   
        cdiTxlevel = (tx_level/17);
    }
    else
    {
        /* Tx Level : 0dB to -6dB Only */
        cdiTxlevel = tx_level % 6;
    }

    memset(AT_Resp,0,AT_CMD_STR_LEN);
    strcpy(AT_Resp,EXP_OK_RESP);

    if(SHIM_sendATCommand(modemIndex,"PSTN_TRANSMIT_SIGNAL_LEVEL",cdiTxlevel,success_response,fail_response,FALSE) == NOT_OK)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG, SHIM_LOG_ERROR,"setting PSTN transmit signal level failed.......!");
        retVal = NOT_OK;
    }
    else
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"setting PSTN transmit signal level is Successfull...!");
    }

    /* Its required for BRCM Soft modem */
    if(SHIM_sendATCommand(modemIndex,"DTMF_TRANSMIT_SIGNAL_LEVEL",cdiTxlevel,success_response,fail_response,FALSE) == NOT_OK)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," setting DTMF transmit signal level failed.......!");
    }
    else
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"setting DTMF transmit signal level is Successfull...!");
    }

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_EXIT,"exiting with return state %d",retVal);

    return retVal;
}

/* This will update the parameter with the current status of the line. */
HDI_STATUS SHIM_getPstnModemLineStatus(int32_t modemIndex, LINE_STATUSES *status_p)
{
    uint8_t lineState=0;
    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_INTERNAL_ENTRY,"modemIndex %d",modemIndex);

    /* Get the current state of the line. */
    if(SHIM_getCurrentLineState(modemIndex,&lineState) != OK)
    {
        /* Error in getting the current state of the line. */
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"Not able to get the current state of the line");
        return NOT_OK;
    }

    /* Check whether modem is off-hook if it is then get the current state of the line. */
    if(lineState == SERIAL_CONNECTION_STATUS_NOT_CONNECTED) 
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH," Line not connected");
                /*TBD send the new HDI state */
        *status_p = LINE_IN_USE_OTHER;
    }
    else if( lineState == SERIAL_CONNECTION_STATUS_BUSY)
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH," Line in use by STB user");
        *status_p = LINE_IN_USE_OTHER;
    }
    else
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH," Line is idle");
        *status_p = LINE_NOT_IN_USE;
    }
    
     MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_INTERNAL_EXIT,"lineState : %d",lineState);

    return OK;
}

HDI_STATUS   SHIM_check_for_incoming_ring(int device_num)
{
    uint8_t read_lines=0;
    int buff_size=0;
    HDI_PL_MODEM_LINE_STATUS_CHANGE modem_line_status;
    char *mesg,*ref,*caller_id_buff;

    static int ring_count=0,ring_msg_count=0,callbuff_index=0;
    static bool posted_ring=FALSE, posted_offhook=FALSE;

    caller_id_buff=modemStatus[device_num].caller_id_buffer;

    if(SHIM_ModemGetLines(device_num,&read_lines) == NOT_OK)
    {
        MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_ERROR,"SHIM_ModemGetLines failed");
        return NOT_OK;
    }

    MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_DEBUG_HIGH,"read_lines 0x%x",read_lines);
    /****************************************
    Detecting incoming ring and posting it core
    *****************************************/ 
    if(read_lines & SERIAL_LINE_RI)
    {
        MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_DEBUG_HIGH," Detected Ring SERIAL_LINE_RI is 1");
        ring_count=0; /*count number of rings*/

        if(!posted_ring)
        {

            if(modemStatus[device_num].caller_id_session_tag == MAX_SESSON_TAG)
            {
                modemStatus[device_num].caller_id_session_tag=1;
            }

            modemStatus[device_num].caller_id_session_tag++;
            /*post INCOMING RING to core*/
            modem_line_status.line_status= INCOMING_RINGING;
            modem_line_status.session_tag=(TAG *)modemStatus[device_num].caller_id_session_tag;
            if(OSQPostToCore(HDI_EV_MODEM_LINE_STATUS_CHANGE, &modem_line_status,
                             sizeof(modem_line_status))!=OS_NO_ERR)
            {

                MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_ERROR,"FAILED to post HDI_EV_MODEM_DIAL_STATUS NC/BUSY to core");
                return NOT_OK;
            }
            else
            {
                posted_ring=TRUE;
                ring_msg_count=0;
                callbuff_index=0;

                memset(caller_id_buff,0,CALLER_ID_BUF_SIZE);
                MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_DEBUG_HIGH,"SUCCEESS posted HDI_EV_MODEM_DIAL_STATUS NC/BUSY to core");
            }
        }

    }
    else
    {          
        /****************************************
        Detecting ring termination before user answered the call
        and posting it core
        *****************************************/ 
                    
        if(posted_ring)
        {
            ring_count++;
            if(ring_count >= modemStatus[device_num].ring_cadence_count)
            {                                 

                modem_line_status.line_status= RING_TERMINATION;
                modem_line_status.session_tag=(TAG *)modemStatus[device_num].caller_id_session_tag;
                if(OSQPostToCore(HDI_EV_MODEM_LINE_STATUS_CHANGE, &modem_line_status,
                                    sizeof(modem_line_status))!=OS_NO_ERR)
                {
                    MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_ERROR,"FAILED to post HDI_EV_MODEM_LINE_STATUS_CHANGE  RING_TERMINATION to core");
                    return NOT_OK;
                }
                else
                {
                    posted_ring=FALSE;
                    flush_driver_buffers(device_num);
                    MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_DEBUG_HIGH,"SUCCEESS posted HDI_EV_MODEM_LINE_STATUS_CHANGE  RING_TERMINATION to core");
                }
            }
        }
    }

    /****************************************
    extracting caller id details and constructing sdmf/mdmf
    *****************************************/ 
    if(posted_ring && ring_msg_count < NUM_RINGS_TO_GET_CALLER_ID)
    {
        /*read modem response*/
        buff_size=100;
        if(SHIM_getModemData(device_num,(unsigned char *)&caller_id_buff[callbuff_index], &buff_size,500 ) == OK) // 500
        {

            if(buff_size>0)
            {
                /*if we have recieved two RING messages..it means we have got the caller id data
                caller id data is sent between first and second rings*/
                if(ring_msg_count<NUM_RINGS_TO_GET_CALLER_ID)
                {                                  
                    mesg=&caller_id_buff[callbuff_index];
                    while((ref=strstr(mesg,modemStatus[device_num].ring_msg)))
                    {
                        ring_msg_count++;                       
                        MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_DEBUG_HIGH," Found RING    ring count  %d",ring_msg_count);

                        if(ring_msg_count==NUM_RINGS_TO_GET_CALLER_ID)
                        {
                            break;
                        }

                        mesg=ref+strlen(modemStatus[device_num].ring_msg);                                
                    }
                    if(ring_msg_count>0 && ring_msg_count<=NUM_RINGS_TO_GET_CALLER_ID)
                    {
                        callbuff_index+=buff_size;      /*increment the buff for next poll*/
                        if(callbuff_index > CALLER_ID_BUF_SIZE)
                        {
                            MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_ERROR,"you are trying to access beyond  caller_id_buffer  index  %d  max %d",callbuff_index,CALLER_ID_BUF_SIZE);
                            exit(0);      
                        }

                        if(ring_msg_count==NUM_RINGS_TO_GET_CALLER_ID) 
                        {
                            /*caller id data comes before the second ring*/
                            SHIM_extractCallerIdDetails(caller_id_buff,callbuff_index,device_num);
                            ring_count=0; 
                            callbuff_index=0;

                        }

                    }

                }
            }
            else
            {
                MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_DEBUG_HIGH,"Poll timed out no message read");
            }
        }

    }
       
    /*******************************************
    checking whether user has lifted his phone after it rang
    and posting it to core
    *****************************************/ 

    if(posted_ring)
    {
        if(read_lines & SERIAL_LINE_PARALLEL_INTRUSION)
        {

            MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_DEBUG_HIGH,"SERIAL_LINE_PARALLEL_INTRUSION detected ");
            modem_line_status.line_status= LINE_OFF_HOOK;
            modem_line_status.session_tag=(TAG *)modemStatus[device_num].caller_id_session_tag;
            if(OSQPostToCore(HDI_EV_MODEM_LINE_STATUS_CHANGE, &modem_line_status,
                    sizeof(modem_line_status))!=OS_NO_ERR)
            {
                MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_ERROR,"FAILED to post HDI_EV_MODEM_LINE_STATUS_CHANGE  LINE_OFF_HOOK  to core USER LIFTED PHONE");
                return NOT_OK;
            }
            else
            {
                posted_ring=FALSE;
                posted_offhook=TRUE;
                flush_driver_buffers(device_num); 
                MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_DEBUG_HIGH,"SUCCEESS posted HDI_EV_MODEM_LINE_STATUS_CHANGE  LINE_OFF_HOOK to core  USER LIFTED PHONE");
            }
        }
    }

    /*******************************************
    checking whether user has hung up his phone after 
    he answered the call and posting it to core
    *****************************************/ 

    if(posted_offhook)
    {
        if(!(read_lines & SERIAL_LINE_PARALLEL_INTRUSION))
        {
            MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_DEBUG_HIGH,"SERIAL_LINE_PARALLEL_INTRUSION is cleared ");

            modem_line_status.line_status= LINE_ON_HOOK;
            modem_line_status.session_tag=(TAG *)modemStatus[device_num].caller_id_session_tag;
            if(OSQPostToCore(HDI_EV_MODEM_LINE_STATUS_CHANGE, &modem_line_status,
                            sizeof(modem_line_status))!=OS_NO_ERR)
            {
                MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_ERROR,"FAILED to post HDI_EV_MODEM_LINE_STATUS_CHANGE  LINE_ON_HOOK to core USER HANGED UP");
                return NOT_OK;
            }
            else
            {
                posted_offhook=FALSE;
                MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_DEBUG_HIGH,"SUCCEESS posted HDI_EV_MODEM_LINE_STATUS_CHANGE  LINE_ON_HOOK to core USER HANGED UP");
            }
        }
    }
      
    return OK;

}

/* This will perform polling on the line state as well as on the data lines. */
static void pstnModemTask(void *data)
{
    UBYTE os_err;
    int num_devices=0;
    /*  char dataBuffer[MAX_READ_LENGTH];*/
    int rv=0;
    int num_bytes=0;
    struct   pollfd pollfds;
    uint32_t poll_timer=0;
    int rval=0;
    char dummy_buff[MODEM_DUMMY_BUFFER_SIZE];
    
    MODEM_DBG(FEATURE_MODEM_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"Entered ModemTask ");

    OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
    OSSemPost(driver_sync_sem);

    /* Perform Modem configuration by issuing the AT commands to the modem. */
    for(num_devices=0;num_devices<MAX_PSTN_MODEM_DEVICE;num_devices++)
    {
        OSSemPend(modemStatus[num_devices].modemSem,0,&os_err);
        if(os_err != OS_NO_ERR)
        {
            MODEM_DBG(FEATURE_MODEM_REST_ALL,SHIM_LOG_ERROR," Not able to get semaphore");
        }
        if(SHIM_performModemInit(num_devices) == NOT_OK)
        {
            MODEM_DBG(FEATURE_MODEM_REST_ALL,SHIM_LOG_ERROR," SHIM_performModemInit returned error ...!");
        }
        OSSemPost(modemStatus[num_devices].modemSem);

    }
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

            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"State = cmd or data mode");
            /*check for parallel intrusion or carrier drop*/ /*SATISH*/
            SHIM_check_parallel_intrusion_carrier_drop( num_devices);
            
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
                SHIM_check_parallel_intrusion_carrier_drop(num_devices);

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
        else
        {
            if( modemStatus[num_devices].caller_id_support_enabled)
            {
                /*check for incoming calls and extract caller id details*/
                SHIM_check_for_incoming_ring(num_devices);
            }    
        }

        /* There is a request for dialing a new number */
        if(modemStatus[num_devices].dialRequest ==  TRUE)
        {
            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"Processing the dial request");
            /* Process the new request which has come from core */
            SHIM_processDialRequest(num_devices);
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
        else
        {
            poll_timer = modemStatus[num_devices].modem_task_poll_period * MILLISEC_PER_TICK;
        }
        
        pollfds.fd = modemStatus[num_devices].read_fifo_fd;
        pollfds.events=POLLIN;
        pollfds.revents = 0;
        rval = poll(&pollfds, 1, poll_timer);
        
        
        if (rval > 0)
        {
            /* Clear the read buffer */
            read(modemStatus[num_devices].read_fifo_fd,dummy_buff,MODEM_DUMMY_BUFFER_SIZE);
            MODEM_DBG(FEATURE_MODEM_REST_ALL,SHIM_LOG_DEBUG_HIGH,"Modem Poll wake up");
        }
        else if (rval < 0)
        {
            MODEM_DBG(FEATURE_MODEM_REST_ALL,SHIM_LOG_FATAL,"Poll failed. Critical error");
        }
    }
    
    MODEM_DBG(FEATURE_MODEM_REST_ALL,SHIM_LOG_INTERNAL_EXIT," exiting from ModemTask");

}

/******************************************************************************
 * Function:      SHIMCloseModemDevice
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will close the PSTN Modem device.
 ******************************************************************************/

HDI_STATUS SHIMCloseModemDevice(void)
{
   
    HDI_STATUS usRetVal=OK;
	int i;

    for(i = 0; i < MAX_PSTN_MODEM_DEVICE; ++i)
    {	
    
        usRetVal = MODEM_CLOSE(modemStatus[i].modemFd);
        if(usRetVal != 0)
        {
            MODEM_DBG(FEATURE_MODEM_REST_ALL,SHIM_LOG_ERROR,"Failed to Close PSTN Modem Device ");
    		usRetVal = NOT_OK;
    		
        }
        else
        {
            modemStatus[i].modemFd = -1;
    		MODEM_DBG(FEATURE_MODEM_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED PSTN Modem Device Successfully");    
        }
    }
    return usRetVal;
}
        
/* This is the init function which performs opening of PSTN modem if it is
	supported by drivers. */
HDI_STATUS pstnModemInit(uint32_t *numModemDevices)
{
    char modem_path[NDS_MAX_DEV_LENGTH];
    HDI_STATUS status=OK;
    int modem_fd=0;
    UBYTE os_err;
    int num_devices=0;
    int num_fd_opened=0;
    SerialConfiguration modem_config;
    uint8_t lines=0;
    char modem_configuration[AT_CMD_LIST_LEN];
    unsigned int baud_rate = 0xFF;
    unsigned int flow_control = 0xFF;
    char modem_fifo[30];
    int rv;
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_ENTRY ,"modemfun:modemint invoked");

    /* Perform opening of PSTN modem. */
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," Performing modem device open");
    for(num_devices=0;num_devices<MAX_PSTN_MODEM_DEVICE;num_devices++)
    {
        memset (&modemStatus[num_devices],0,sizeof(modemStatusStruct));

        modemStatus[num_devices].modem_class = MODEM_PSTN;

        /* This will be the default state of the modem device. */
        modemStatus[num_devices].currentModemState = MODEM_STATE_ON_HOOK;
        /* The file descriptor should be negative since device is nto yet opened. */
        modemStatus[num_devices].modemFd  = -1;
        /*initialize outstanding requests to 0*/
        modemStatus[num_devices].out_standing_transfer_requests=0;
        /*initialize current_request to 0*/
        modemStatus[num_devices].current_request=0;
              modemStatus[num_devices].caller_id_support_enabled=FALSE;
        modemStatus[num_devices].caller_id_session_tag=1;

        modemStatus[num_devices].caller_id_poll_count=5;

        /* Reset the queue */
        memset(modemQueue,0,sizeof(modemQueue));

        /* Perform Reading of modem config file. */
        if(SHIM_ReadModemConfig(num_devices,&modemStatus[num_devices].modemCfgListSize, MODEM_PSTN) == NOT_OK)
        {
            /* Reading of modem config file is failure, not able to progress further. */
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," Error in reading the modem config file ");
            status = NOT_OK;
            continue;
        }

        /* Reading Peer modem reset support configuration */
        modemStatus[num_devices].peer_modem_reset_support = FALSE;
        if (SHIM_getModemConfigParam(num_devices, "PEER_MODEM_RESET_SUPPORT", modem_configuration) == OK)
        {
            if(strstr(modem_configuration, "YES"))
            {
                modemStatus[num_devices].peer_modem_reset_support = TRUE;
            }
            else
            {
                modemStatus[num_devices].peer_modem_reset_support = FALSE;
            }
        }
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"PEER_MODEM_RESET_SUPPORT is set to %d", modemStatus[num_devices].peer_modem_reset_support);      

        /* Reading always_dial_in_tone mode configuration */
            modemStatus[num_devices].always_dial_in_tone_mode = FALSE;
        if (SHIM_getModemConfigParam(num_devices, "ALWAYS_DIAL_IN_TONE_MODE", modem_configuration) == OK)
        {
            if(strstr(modem_configuration, "YES"))
                modemStatus[num_devices].always_dial_in_tone_mode= TRUE;
            else
                modemStatus[num_devices].always_dial_in_tone_mode = FALSE;
        }
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"ALWAYS_DIAL_IN_TONE_MODE is set to %d", modemStatus[num_devices].always_dial_in_tone_mode);
        /* Read the modem type */
        if (SHIM_getModemConfigParam(num_devices, "MODEM_TYPE", modem_configuration) != OK)
        {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"Modem Type not specified defaulting to SILICON_2401");
                modemStatus[num_devices].modem_Type = SILICON_2401;
        }
        else
        {
            if (strstr(modem_configuration, CNXT_MODEM))
            {
                modemStatus[num_devices].modem_Type = CNXT_MODEM93011;
            }
            else if (strstr(modem_configuration, BRCM_MODEM))
            {
                modemStatus[num_devices].modem_Type = BRCM_SOFTMODEM;
            }
            else if (strstr(modem_configuration, SI2401_V42MODEM))
            {
                modemStatus[num_devices].modem_Type = SILICON_2401_V42;
            }
            else if (strstr(modem_configuration, SI2457_MODEM))
            {
                modemStatus[num_devices].modem_Type = SILICON_2457;
            }
            else 
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"Unknown Modem Type defaulting to SILICON_2401");
                modemStatus[num_devices].modem_Type = SILICON_2401;
            }
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"Modem Type is %d", modemStatus[num_devices].modem_Type);
        }
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"Modem Type is %d", modemStatus[num_devices].modem_Type);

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

        memset(modem_path, 0, NDS_MAX_DEV_LENGTH);
        sprintf(modem_path, "%s%u", MODEM_DEVICE, num_devices);

        if(( modem_fd= MODEM_OPEN(modem_path, O_RDWR|O_NONBLOCK)) == -1)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," Unable to open() Modem%d device, errno = %d modem path : %s",num_devices,errno,modem_path);
            status = NOT_OK;
        }
        else
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," modem%d device openend successfully",num_devices);
            /* Get the capabilities of the modem. */
            if(MODEM_CONFIG_IOCTL(modem_fd,SERIAL_GET_CAPS,&modemStatus[num_devices].modemCaps) == -1)
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"IOCTL SERIAL_GET_CAPS failure");
                close(modem_fd);
                status = NOT_OK;
                continue;
            }
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"----------------------------\nModem Capabilities\n----------------------------");
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"baudRates:0x%X \ndataBits: 0x%X \n flowControls: 0x%X\n parities :0x%X\n readableLines: 0x%X\n stopBits : 0x%X\n writeableLines 0x%X",\
                        modemStatus[num_devices].modemCaps.baudRates,modemStatus[num_devices].modemCaps.dataBits,modemStatus[num_devices].modemCaps.flowControls,\
                        modemStatus[num_devices].modemCaps.parities,modemStatus[num_devices].modemCaps.readableLines,modemStatus[num_devices].modemCaps.stopBits,\
                        modemStatus[num_devices].modemCaps.writeableLines);
            /* Perform modem configuration. these are the default configuration which is
                going to performed, since this is a serial communication. */
            if (SHIM_getModemConfigParam(num_devices, "BAUD_RATE", modem_configuration) != OK)
            {         
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Baud rate is not specified in modem.cfg");
                baud_rate = MODEM_DEFAULT_BAUD_RATE;
            }
            else
            {
                baud_rate = atoi(modem_configuration);
                if (SHIM_isBaudrateValid(&baud_rate) != OK)
                {
                    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Baud rate specified in modem.cfg is invalid. Using Default Baud rate");
                    baud_rate = MODEM_DEFAULT_BAUD_RATE;
                }
            }

            if (SHIM_getModemConfigParam(num_devices, "FLOW_CONTROL", modem_configuration) != OK)
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Flow control is not specified in modem.cfg");
                flow_control = MODEM_DEFAULT_FLOW_CONTROL;
            }
            else
            {
                if (SHIM_isFlowControlValid(modem_configuration,&flow_control) != OK)
                {
                    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Flow Control specified in modem.cfg is invalid. Using Default Baud rate");
                    flow_control = MODEM_DEFAULT_FLOW_CONTROL;
                }
            }

            modem_config.baudRate = baud_rate;
            modem_config.flowControl = flow_control;
            modem_config.dataBits = MODEM_DEFAULT_DATA_BITS;
            modem_config.parity = MODEM_DEFAULT_PARITIES;
            modem_config.stopBits = MODEM_DEFAULT_STOP_BITS;

            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"Baudrate : 0x%x , Flow Control : 0x%x, dataBits : 0x%x, parity : 0x%x , stopbits : 0x%x",
                        modem_config.baudRate,modem_config.flowControl,modem_config.dataBits, modem_config.parity,modem_config.stopBits);
                

            /* Issue Serial configure ioctl. */
            if(MODEM_CONFIG_IOCTL(modem_fd,SERIAL_CONFIGURE,&modem_config) == -1)
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," SERIAL_CONFIGURE IOCTL failure");
                close(modem_fd);
                status = NOT_OK;
                continue;
            }
            else
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," serial  configuration of modem is successful");
            }
            if(MODEM_CONFIG_IOCTL (modem_fd,SERIAL_GET_LINES,&lines) == -1)
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," SERIAL_GET_LINES IOCTL failure");
                close(modem_fd);
                status = NOT_OK;
                continue;
            }
            else
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," serial  line info is available lines=0x%X",lines);
            }
            if (flow_control == SERIAL_FLOW_CONTROL_RTS_CTS)
            {
                /* Perform line configuration. */
                lines = SERIAL_LINE_RTS |SERIAL_LINE_DTR;
                if(MODEM_CONFIG_IOCTL(modem_fd,SERIAL_SET_LINES,&lines) == -1)
                {
                    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"SERIAL_SET_LINES IOCTL failure, not able to set line standard ");
                    close(modem_fd);
                    status |= NOT_OK;
                    continue;
                }
                else
                {
                    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"serial  line setting for modem is successful");
                }
            }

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
     
            modemStatus[num_devices].modemFd = modem_fd;

            /*by default we enable parallel intrusion. Core decides later to enable/disable parallel intrusion by
            calling HDIdisableOffhookDetection(disabled)*/

            if(SHIM_disableOffHookDetection(num_devices, FALSE)!=OK)
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Failed to enable parallel intrusion");
            }


            /* enable softwrae flow control */

            /* Create semaphore which will be used while performing operation on the modem device.*/
            modemStatus[num_devices].modemSem = OSSemCreate(1);

            sprintf(modem_fifo,"/fifo/modem%d",num_devices);

            if((rv=SHIM_modemOpenFifo(modem_fifo,&modemStatus[num_devices].read_fifo_fd,
                          &modemStatus[num_devices].write_fifo_fd))==-1)
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG, SHIM_LOG_ERROR, "Failed to create Modem Fifo");
            }

            /*increment the num of fds opened and configured*/
            num_fd_opened++;
        }
        /* After all the serial configuration is successfull we need to perform
            actual modem configuration through AT's command */
    }

    *numModemDevices    = num_devices;
    
    if(num_fd_opened>0)  /*Create the task only if atleast one fd is opened and configured*/
    {
        if((os_err = (UBYTE)OSAddTask(pstnModemTask, MODEM_PRIORITY, ModemTaskStack, MODEM_STACK_SIZE)) != OS_NO_ERR)
        {
            for(num_devices=0;num_devices<MAX_PSTN_MODEM_DEVICE;num_devices++)
            {
                if(modemStatus[num_devices].modemFd !=-1)
                {
                    close(modemStatus[num_devices].modemFd);
                    modemStatus[num_devices].modemFd=-1;
                }
            }
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"can't create ModemTask thread errno = %d", os_err);
            status = NOT_OK;
        }
    }

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_EXIT," Exiting from pstnModemInit()");
    return status;
}

/* This function will process the new request for dialing which has come from the core. */
void SHIM_processDialRequest(int modemIndex)
{
#if defined(PSTN_MODEM_SUPPORT) 
    BOOLEAN DialNumber = FALSE;
    HDI_PL_MODEM_DIAL_STATUS modem_dial_status_pl;
    uint8_t lineState=0;

    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_INTERNAL_ENTRY," Entered modemIndex[%d] mode[%d]",modemIndex, modemStatus[modemIndex].currentModemState);
     if( ( modemStatus[modemIndex].currentModemState == MODEM_STATE_CONNECTED_DATA_MODE ) ||
            ( modemStatus[modemIndex].currentModemState == MODEM_STATE_CONNECTED_COMMAND_MODE ) )
    {
        /* If modem is in connected state then close the connection and place the modem in
            ON-Hook Configured state and then perform OFF-HOOK and dial the number. */
        if(SHIM_placeModemOn_Hook(modemIndex) != OK)
        {
            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR," not able to palce the modem in ON-Hook state..........!");
        }
        else
        {
            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH," existing connection is disconencted ");
            DialNumber = TRUE;/* Set teh variable to indicate that dialing can be performed. */
        }
    }
    else if( modemStatus[modemIndex].currentModemState== MODEM_STATE_ON_HOOK )
    {
        /* If modem is in On-Hook state then perform configuration of the modem. then perform
            dialing of new number. */   
            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"Modem is configured and it is ready for dialing new number");
            DialNumber = TRUE;/* Set the variable to indicate that dialing can be performed. */
    }

    /* If the line is not conencted then we need to report this to the Core, with the busy indication, or if the
        line is used paralley by the STB user then we need to report line busy state to core.*/
    if( SHIM_getCurrentLineState(modemIndex,&lineState) == OK )
    {
        /* If the line is in use or no telephone line is connected then report it to core. */
        if( ( lineState == SERIAL_CONNECTION_STATUS_NOT_CONNECTED ) ||
            ( lineState == SERIAL_CONNECTION_STATUS_BUSY) )
        {
            /*TBD : use the new marco of HDI for SERIAL_CONNECTION_STATUS_NOT_CONNECTED */
            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH, "Line is in use or not connected reporting LINE_IN_USE event to core");
            modem_dial_status_pl.hook_status = MODEM_ON_HOOK;
            modem_dial_status_pl.connection_status = LINE_IN_USE;
            if(OSQPostToCore(HDI_EV_MODEM_DIAL_STATUS, &modem_dial_status_pl,
                        sizeof(modem_dial_status_pl))!=OS_NO_ERR)
            {
                MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR, "FAILED to post HDI_EV_MODEM_DIAL_STATUS LINE_IN_USE to core");
            }
            else
            {
                MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH, "SUCCESS to post HDI_EV_MODEM_DIAL_STATUS LINE_IN_USE to core");
            }
            DialNumber = FALSE;
        }
    }
    else
    {
        /* Not able to get current line state */
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR, " not able to get current line status reporting it to core");
        modem_dial_status_pl.hook_status = MODEM_ON_HOOK;
        modem_dial_status_pl.connection_status = LINE_IN_USE;
        if(OSQPostToCore(HDI_EV_MODEM_DIAL_STATUS, &modem_dial_status_pl,
                    sizeof(modem_dial_status_pl))!=OS_NO_ERR)
        {
            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR, "FAILED to post HDI_EV_MODEM_DIAL_STATUS LINE_IN_USE to core");
        }
        else
        {
            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"SUCCESS to post HDI_EV_MODEM_DIAL_STATUS LINE_IN_USE to core");
        }
    }

    /* Perform Dialing of new number. */
    if(DialNumber == TRUE)   
    {
        /* Depending on the configuration perform dialing.*/
        if( SHIM_dial_Number(modemIndex) != OK)
        {
            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR, "not able to process the request- check the LOG..........!");
            /* Placing modem back in on-hook state */
            if(SHIM_placeModemOn_Hook(modemIndex) != OK)
            {
                MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR," No Dial Tone Not able to place modem in On-Hook Still setting the state to ON-Hook Config.......!");
            }
        }
        else
        {
            /* Setting modem state to connected data mode modem is ready in data transfer modem. */
            modemStatus[modemIndex].currentModemState = MODEM_STATE_CONNECTED_DATA_MODE;
            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH," Able to dial the requested number");
        }
    }
    else
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR," Not able to process dialing check the LOG for reason.............!");
    }
#endif /* PSTN_MODEM_SUPPORT */    
    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_INTERNAL_EXIT," exiting   "); 
}

/* This function will set the global disable_Off_Hook_Detection depending on the request. */
HDI_STATUS SHIM_disableOffHookDetection(int modemIndex, BOOLEAN disabled)
{
    /* Update the data structure which will be used to give up the line when there is a parallel intrusion
        by STB user. */
    HDI_STATUS retVal=OK;
#if defined(PSTN_MODEM_SUPPORT)
    int intrusion_control = (disabled == TRUE) ?0:1;
#endif /* PSTN_MODEM_SUPPORT */

    MODEM_DBG(FEATURE_MODEM_PARALLEL_INTRUSION,SHIM_LOG_INTERNAL_ENTRY,"entered modemIndex:%d disabled %d",modemIndex,disabled);

    if(modemStatus[modemIndex].modemCaps.readableLines & SERIAL_LINE_PARALLEL_INTRUSION)
    {
#if defined(PSTN_MODEM_SUPPORT)
        if(MODEM_PI_IOCTL(modemStatus[modemIndex].modemFd,SERIAL_INTRUSION_DETECT_CONTROL,intrusion_control) == -1 )
        {
            modemStatus[modemIndex].disable_Off_Hook_Detection=TRUE;
            MODEM_DBG(FEATURE_MODEM_PARALLEL_INTRUSION,SHIM_LOG_ERROR,"Error In issuing the IOCTL SERIAL_INTRUSION_DETECT_CONTROL");
            retVal = NOT_OK;
        }
        else
        {
            MODEM_DBG(FEATURE_MODEM_PARALLEL_INTRUSION,SHIM_LOG_DEBUG_HIGH," intrusion_control = %d",intrusion_control);
            modemStatus[modemIndex].disable_Off_Hook_Detection = disabled;
        }
#endif /* PSTN_MODEM_SUPPORT */
/*  Todo: USB_MODEM */
    }
    else
    {
        modemStatus[modemIndex].disable_Off_Hook_Detection=TRUE;
        MODEM_DBG(FEATURE_MODEM_PARALLEL_INTRUSION,SHIM_LOG_ERROR," Parallel Intrusion detection is not supported");
        retVal=FEATURE_NOT_SUPPORTED;
    }
    
    MODEM_DBG(FEATURE_MODEM_PARALLEL_INTRUSION,SHIM_LOG_INTERNAL_EXIT,"exiting with retval%d",retVal);
    return retVal;
}

/* This function wakes up the modem task */
HDI_STATUS SHIM_check_parallel_intrusion_carrier_drop(int32_t modemIndex)
{
    uint8_t read_lines=0;
    bool connect_dropped=FALSE;
    HDI_PL_MODEM_CONNECTION_LOST modem_connection_lost_pl;
    HDI_STATUS status=OK;
    int off_hook=0;
    MODEM_DBG(FEATURE_MODEM_PARALLEL_INTRUSION,SHIM_LOG_INTERNAL_ENTRY,"modemIndex %d",modemIndex);

    if(SHIM_ModemGetLines(modemIndex,&read_lines) == NOT_OK)
    {
        MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_ERROR,"SHIM_ModemGetLines failed");
        status = NOT_OK;
    }
    else
    {
        /*check for parallel intrusion if it is enabled*/
        if(modemStatus[modemIndex].disable_Off_Hook_Detection == FALSE)
        {
            /*check if the bit SERIAL_LINE_PARALLEL_INTRUSION is set*/
            if(read_lines & SERIAL_LINE_PARALLEL_INTRUSION)
            {
                MODEM_DBG(FEATURE_MODEM_PARALLEL_INTRUSION,SHIM_LOG_DEBUG_HIGH," GREAT Parallel Intrusion detected ,giving up the line");

                connect_dropped=TRUE;
                modem_connection_lost_pl.connection_error = ERR_OFF_HOOK_DET;
                off_hook=ERR_OFF_HOOK_DET;
            }
        }
        
        if(read_lines & SERIAL_LINE_DCD)
        {
                MODEM_DBG(FEATURE_MODEM_PARALLEL_INTRUSION,SHIM_LOG_DEBUG_HIGH," SERIAL_LINE_DCD is 1");
        }
        else
        {
                MODEM_DBG(FEATURE_MODEM_PARALLEL_INTRUSION,SHIM_LOG_DEBUG_HIGH," SERIAL_LINE_DCD is 0");
        }
        
        /*def SAMSUNG_ZAPPER*/ /*only samsung driver have the support for carrire drop as of now*/
        if((modemStatus[modemIndex].currentModemState == MODEM_STATE_CONNECTED_DATA_MODE) ||
            (modemStatus[modemIndex].currentModemState == MODEM_STATE_CONNECTED_COMMAND_MODE))
        {
            if((connect_dropped == FALSE) && !(read_lines & SERIAL_LINE_DCD))
            {
                MODEM_DBG(FEATURE_MODEM_PARALLEL_INTRUSION,SHIM_LOG_DEBUG_HIGH,"great carrier is dropped,giving up the line");

                connect_dropped=TRUE;

                modem_connection_lost_pl.connection_error=ERR_NO_CARRIER;
            }
        }

        if(connect_dropped == TRUE)
        {
            /*cancel all the outstanding transfer requests*/
            SHIM_cancelModemTx(modemIndex);

            /*place the modem onhook*/
            if( SHIM_placeModemOn_Hook(modemIndex) != OK)
            {
                MODEM_DBG(FEATURE_MODEM_PARALLEL_INTRUSION,SHIM_LOG_ERROR," Not able to place modem On-Hook");
                status=NOT_OK;
            }
            /*post to the core the connection is lost*/
            modem_connection_lost_pl.hook_status = MODEM_ON_HOOK;

            MODEM_DBG(FEATURE_MODEM_PARALLEL_INTRUSION,SHIM_LOG_DEBUG_HIGH,"Posting FAILED HDI_EV_MODEM_CONNECTION_LOST to core hook_status : %d connection_error : %d",
                      modem_connection_lost_pl.hook_status,
                      modem_connection_lost_pl.connection_error);
            
            if(OSQPostToCore(HDI_EV_MODEM_CONNECTION_LOST, &modem_connection_lost_pl,
                                    sizeof(modem_connection_lost_pl))!=OS_NO_ERR)
            {
                MODEM_DBG(FEATURE_MODEM_PARALLEL_INTRUSION,SHIM_LOG_ERROR,"FAILED to post HDI_EV_MODEM_CONNECTION_LOST to core");
                status=NOT_OK;
            }
            else
            {
                MODEM_DBG(FEATURE_MODEM_PARALLEL_INTRUSION,SHIM_LOG_DEBUG_HIGH,"SUCCEESS posted HDI_EV_MODEM_CONNECTION_LOST to core");
            }
            if(off_hook==ERR_OFF_HOOK_DET)
            {
                SHIM_disableOffHookDetection(modemIndex, TRUE);
            }
        }
    }
    
    MODEM_DBG(FEATURE_MODEM_PARALLEL_INTRUSION,SHIM_LOG_INTERNAL_EXIT,"status %d",status);

    return status;
}

/*This is used flsuh the data that is left in the drivers which is unread*/
int  flush_driver_buffers(int device_num)   
{
    unsigned char temp_buf[500];
    int temp_buff_size;

    /*flush the stale data if any in the drivers*/
                            
    temp_buff_size=500; /*read 500 bytes at a time*/
    while(1)
    {            
        if(SHIM_getModemData(device_num,temp_buf, &temp_buff_size, 100) == OK)
        {
            if(temp_buff_size==0)
            {
                break;
            }
        }
        else
        {
            break;
        }
    }  

    return OK;
}

