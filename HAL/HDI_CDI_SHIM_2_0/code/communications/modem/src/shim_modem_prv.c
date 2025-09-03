/*
CQ=>ULive00621527-SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00662496-Poll wakes up even before the complete modem response is available v1.36 
CQ=>ULive00539620-Modem doesn’t hang up after sending 25 ippvs v1.36 
CQ=>ULive00780733-Enhance the modem implementation to provide configurability for newer modems v1.58 
CQ=>ULive00794404-Callback is not working for WaitExact login script (Clone of ULive00712805) v1.67 
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72 
CQ=>ULive00862881-CLONE of 861442: IVG via PSTN is not working v1.75 
CQ=>ULive00865827-Compiltion warnings seen on DBS platforms v1.78
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81 
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00979419-Implementation of USB Serial Modem feature support in SHIM - v2.48
CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63
CQ=>ULive01256812- Copy USB related configuration files from project target folder path to /NDS/config path v2.64
CQ=>ULive01269193-Error handling needed when reading data buffer for modem v2.75
CQ=> ULive01749199-Support for configuring any inserted usb modem device's AT command list during run time -CI_382
CQ=> ULive01916714 - reset usb modem internal structures for every new configuration read CI_427
CQ=>ULive02092568 - CLONE of 2084479: [TataSky HDPVR][HDR5] AMS log files are not generated on succefull AMS callback CI_512
CQ=>ULive02317619 - Support for vodafone dongle in SHIM - CI_524
*/

#include<stdio.h>
#include<stdlib.h>
#include <ctype.h>
#include "shim_modem.h"
#if defined(SHIM_USB_MODEM_SUPPORT)
#include "osw_serial.h"
#endif

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h" 
#endif
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif /*ENABLE_LP64_SUPPORT */



#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(MODEM_SHIM)
XDEBUG_DEFINE_FILE("shim_modem_prv.c", MODEM_SHIM)
static const char *shim_ver = "MODEM_SHIM 2.0";
SHIM_XDebugLog(modem,MODEM_SHIM)
#endif

/* Issue 806 */

#define MODEM_DUMMY_BUFFER_SIZE                     (10)

#define MODEM_GET_DEVICE_CLASS(__MODEM_INDEX__, __MODEM_CLASS__)                 \
{\
    int deviceIndex=0;      \
    for(deviceIndex=0;deviceIndex<MAX_MODEM_DEVICE;deviceIndex++)       \
    {   \
        if ((__MODEM_INDEX__) == deviceIndex)\
        {\
            __MODEM_CLASS__ = modemStatus[deviceIndex].modem_class;\
            break;\
        }\
    }\
}

/* TBD - Sort this arrray. Frequently received status should be given priority */
/* HDI Connection status string and corresponding value */ 
static modem_status_t hdi_status_str[MAX_NB_HDI_CONNECTION_STATUS] = {
                                    {"HDI_STATUS_CONNECTED",CONNECTED},
                                    {"HDI_STATUS_NO_DIALTONE",NO_DIALTONE},
                                    {"HDI_STATUS_LINE_IN_USE",LINE_IN_USE},
                                    {"HDI_STATUS_NO_CARRIER",NO_CARRIER},
                                    {"HDI_STATUS_NO_CONNECTION",NO_CONNECTION},
                                    {"HDI_STATUS_MODEM_FAULT",MODEM_FAULT},
                                    {"HDI_STATUS_DIAL_TONE_DETECTED",DIAL_TONE_DETECTED},
                                    {"HDI_STATUS_BUSY",BUSY},
                                    {"HDI_STATUS_NO_ANSWER",NO_ANSWER}
                                };

/* HDI Connection speed string and corresponding value */ 
static modem_connect_speed_t hd_speed_str [MAX_NB_HDI_SPEED] = {
                                    {"HDI_SPEED_300",SPEED_300},
                                    {"HDI_SPEED_1200",SPEED_1200},
                                    {"HDI_SPEED_2400",SPEED_2400},
                                    {"HDI_SPEED_7200",SPEED_7200},
                                    {"HDI_SPEED_9600",SPEED_9600},
                                    {"HDI_SPEED_12000",SPEED_12000},
                                    {"HDI_SPEED_14400",SPEED_14400},
                                    {"HDI_SPEED_16800",SPEED_16800},
                                    {"HDI_SPEED_19200",SPEED_19200},
                                    {"HDI_SPEED_21600",SPEED_21600},
                                    {"HDI_SPEED_24000",SPEED_24000},
                                    {"HDI_SPEED_26400",SPEED_26400},
                                    {"HDI_SPEED_28800",SPEED_28800},
                                    {"HDI_SPEED_33600",SPEED_33600},
                                    {"HDI_SPEED_56600",SPEED_56600}
                                };
/* HDI compression string and corresponding value */                             
static modem_compreson_mode_t hdi_compresson_str [MAX_NB_HDI_DATA_COMPRESSION] = {
                                    {"HDI_DC_NONE",DC_NONE},
                                    {"HDI_DC_V42_BIS",DC_V42_BIS},
                                    {"HDI_DC_MNP5",DC_MNP5}
                                };

/* HDI Error Correction string and corresponding value */                       
static modem_error_correction_t hdi_error_correcton_str [MAX_NB_HDI_ERROR_CORRECTION] = {
                                    {"HDI_EC_NONE",EC_NONE},
                                    {"HDI_EC_V42_LAPM",EC_V42_LAPM}
                                };

/* HDI token string */ 
static modem_token_t hdi_modem_token[MAX_TOKENS] = {
                                    {"HDI_STATUS_", MODEM_STATUS_TOKEN},
                                    {"HDI_SPEED_", MODEM_SPEED_TOKEN},
                                    {"HDI_DC_",MODEM_DATA_COMPRESSION},
                                    {"HDI_EC_",MODEM_ERROR_CORRECTION},
                                    {"MODEM_CUSTOM_INIT",MODEM_CUSTOM_INIT},
                                    };

transferElements modemQueue[MAX_MODEM_DEVICE][MAX_REQUESTS];
modemStatusStruct modemStatus[MAX_MODEM_DEVICE];
extern OS_EVENT *driver_sync_sem;
ModemDeviceInfoStruct ModemDeviceInfo; 

int SHIM_modemOpenFifo( char *filename,int *read_fd, int *write_fd);
char *SHIM_MatchString(const char *big_str,const char *small_str,char wild_char);

HDI_STATUS SHIM_getModemConfigParam(int modemIndex,char *parameter, char *option);
HDI_STATUS SHIM_ValidModemParams(MODEM_PARAMS *pCfg);
HDI_STATUS SHIM_ValidateDialNumber(UBYTE *number_string_p, int *piLen);
HDI_STATUS SHIM_sendATCommand(int modemIndex,char *AT_CMD_Token,int value,char *success_response, char *error_response,BOOLEAN at_cmd_is_framed);
HDI_STATUS SHIM_isBaudrateValid (uint32_t *baud_rate);
HDI_STATUS SHIM_isFlowControlValid (const char *flowctrl_str, uint32_t *flow_control);
HDI_STATUS SHIM_dial_Number(int modemIndex);
HDI_STATUS SHIM_getModemData(int modemIndex,unsigned char * buffer,int * bufferSize,int timeout);
HDI_STATUS SHIM_ModemGetLines (int device_num, uint8_t *read_lines);
HDI_STATUS SHIM_extractCallerIdDetails(char *caller_id_data, int buff_size,int device_num);
HDI_STATUS SHIM_resetCDIResponse(int modemIndex);

#if defined(PSTN_MODEM_SUPPORT) 
static HDI_STATUS SHIM_GroupATCommands (int modemIndex,char *at_cmd_token,int value, char *grouped_string,int group_len);
#endif /* PSTN_MODEM_SUPPORT */

static HDI_STATUS SHIM_getModemResponse(int modemIndex,EXPECTED_RESPONSE *exp_response_list,unsigned char * buffer,int * bufferSize,int timeout);
static HDI_STATUS SHIM_getAT_Command(int modemIndex,char *AT_Token,char *AT_Cmd_Str);
static HDI_STATUS SHIM_ModemCustomConfiguration (int modemindex);
static HDI_STATUS SHIM_ModemPostStatusToCore(int modemindex,CONNECTION_STATUSES connect_status,
                                             MODEM_HOOK_STATUSES hook_status,
                                             CONNECTION_SPEEDS   connect_speed,
                                             ERROR_CORRECTION_MODES ec_mode,
                                             DATA_COMPRESSION_MODES dc_mode);
static void SHIM_printdata(const unsigned char *buff, int buffsize);
static void SHIM_CheckModemToken (const char *str, MODEM_TOKEN *token);
static void SHIM_ModemMapHdiCdiStatus (int modemindex,const char *token_str, const char *cmd_str);
static void SHIM_ModemMapHdiCdiSpeed (int modemindex,const char *token_str, const char *cmd_str);
static void SHIM_ModemMapHdiCdiEC (int modemindex,const char *token_str, const char *cmd_str);
static void SHIM_ModemMapHdiCdiDC (int modemindex,const char *token_str, const char *cmd_str);
static uint32_t SHIM_GetExpResponseBufferSize(int modemIndex);
static HDI_STATUS SHIM_CompareModemResponse(int modemindex,char *read_response, CONNECTION_STATUSES *connect_status);
static HDI_STATUS SHIM_GetExpectedDialResponse(int modemindex,EXPECTED_RESPONSE *response,int nb_responses);
static HDI_STATUS SHIM_CompareSpeeds(int modemindex,char *read_response, CONNECTION_SPEEDS *connect_speed);
static HDI_STATUS SHIM_CompareEC(int modemindex,char *read_response, ERROR_CORRECTION_MODES *ec_mode);
static HDI_STATUS SHIM_CompareDC(int modemindex,char *read_response, DATA_COMPRESSION_MODES *dc_mode);
static HDI_STATUS SHIM_GetExpectedSpeed(int modemindex,EXPECTED_RESPONSE *read_response,int nb_responses);
static HDI_STATUS SHIM_GetExpectedEC(int modemindex,EXPECTED_RESPONSE *read_response,int nb_responses);
static HDI_STATUS SHIM_GetExpectedDC(int modemindex,EXPECTED_RESPONSE *read_response,int nb_responses);
static HDI_STATUS SHIM_CompareCDIResponse (HDI_CDI_Mapping *hdi_cdi_map, uint32_t hdi_size, char *response, uint32_t *hdi_val,char wild_char);
static HDI_STATUS SHIM_ReadCDIResponse(HDI_CDI_Mapping *hdi_cdi_map, uint32_t hdi_size,EXPECTED_RESPONSE *read_response,int nb_responses);
static HDI_STATUS SHIM_AddCDIResponse(cdi_response_t **head, const char *str);

#if defined(PSTN_MODEM_SUPPORT)
extern HDI_STATUS pstnModemInit(uint32_t *numModemDevices);
#endif

#if defined(SHIM_USB_MODEM_SUPPORT)       
extern HDI_STATUS usbModemInit(void);
#endif

extern HDI_STATUS SHIM_getCurrentLineState(int modemIndex,uint8_t *lineState);

void SHIM_WakeupModemTask(int modemIndex)
{
    MODEM_DBG(FEATURE_MODEM_REST_ALL,SHIM_LOG_DEBUG_HIGH,"Waking up the modem task modemIndex: %d write_fifo_fd:%d", 
        modemIndex, modemStatus[modemIndex].write_fifo_fd);
    /* Wake up the modem task */
    write(modemStatus[modemIndex].write_fifo_fd,(char*)"1",1); 
}


/* This function will raise a request for dialing the number as per the request which has come from the user. */
HDI_STATUS SHIM_dial_Request(int modemIndex, unsigned char *number_string_p, int numStrLen)
{
    HDI_STATUS retVal = OK;

    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_INTERNAL_ENTRY,"function invoked");
    
    /* Check whether modem is in connected state then return busy
        notification to core. */
    if( ( modemStatus[modemIndex].currentModemState == MODEM_STATE_CONNECTED_COMMAND_MODE) ||
        ( modemStatus[modemIndex].currentModemState == MODEM_STATE_CONNECTED_DATA_MODE) )
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"Modem is in the connected state i.e. processing the old request....");
        retVal=MODEM_BUSY;
    }
    else
    {

        MODEM_DBG(FEATURE_MODEM_CALLBACK, SHIM_LOG_DEBUG_HIGH,"New Dial request Number to Dial = %s",number_string_p);
        /* store the number in the array so that it will be used during dialing of
            the number */
        if (numStrLen >= ATDIAL_STR_LEN)
        {
            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"The length of the modem string is larger than the buffer allocated for it");
            return PARAMETER_ERROR;
        }

        memset(modemStatus[modemIndex].dialNumber,0,ATDIAL_STR_LEN);
        
        strncpy((char *)modemStatus[modemIndex].dialNumber,(char *)number_string_p,(unsigned int)numStrLen);

        modemStatus[modemIndex].dialRequest = TRUE;
    }

    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_INTERNAL_EXIT,"Retval : %d",retVal);
    return retVal;
}

/*Adds the transfer request to the queue and increments out_standing_transfer_requests
max out_standing_transfer_requests can be 8*/
HDI_STATUS SHIM_requestModemTx (int modemIndex,UBYTE  *buffer_p,
                                 USHORT num_bytes,
                                 TAG    request_tag,
                                 UBYTE  event_qualifier)
{
    int Index=0;

    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_INTERNAL_ENTRY,"Bytes : %u",num_bytes);
    
    /*Set the state to MODEM_STATE_DATA_TRANSFER*/
    /*if there is no connection to remote modem*/
    if( ( modemStatus[modemIndex].currentModemState != MODEM_STATE_CONNECTED_DATA_MODE) &&
         ( modemStatus[modemIndex].currentModemState != MODEM_STATE_CONNECTED_COMMAND_MODE ) )
    {
        MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_ERROR,"Modem is not connected to remote modem");
        return  NO_MODEM_CONNECTION;
    }

    /*check the number of outstanding requests*/
    /*if it is equal to MAX_REQUESTS then there is no space to process the request. */
    if(modemStatus[modemIndex].out_standing_transfer_requests >= MAX_REQUESTS)
    {
        MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"There are 8 outstanding requests...wait");
        return MODEM_TX_REQUEST_OVERFLOW;
    }

    /*find the next empty slot in the queue*/
    Index=(modemStatus[modemIndex].current_request + modemStatus[modemIndex].out_standing_transfer_requests)%MAX_REQUESTS;

    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"Slot in the queue %d",Index);

    /*add the request to a queue*/
    modemQueue[modemIndex][Index].buffer_p = buffer_p;
    modemQueue[modemIndex][Index].num_bytes=num_bytes;
    modemQueue[modemIndex][Index].request_tag=request_tag;
    modemQueue[modemIndex][Index].event_qualifier=event_qualifier;

    /*increment outstanding requests*/
    modemStatus[modemIndex].out_standing_transfer_requests++;

    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_INTERNAL_EXIT,"Returning Success");
    
    return OK;
}


/* This function performs intial modem configuration, it will check whether the line is on-hook and
    if it is then it will perform the actual default configuration of the modem. */
HDI_STATUS SHIM_performModemInit(int modemIndex)
{
    HDI_STATUS  status = OK;
    HDI_PL_MODEM_RESET_COMPLETE modem_reset_complete_pl;

#if defined(PSTN_MODEM_SUPPORT) 
    char AT_Command_Str_format[AT_CMD_STR_LEN];
#endif /* PSTN_MODEM_SUPPORT */

    char success_response[MAX_SUCCESS_RESPONSE_LENGTH];
    char fail_response[MAX_ERROR_RESPONSE_LENGTH];
    char at_cmd_group[AT_CMD_GROUP_STR_LEN];
    
    memset(success_response,0,MAX_SUCCESS_RESPONSE_LENGTH);
    strcpy(success_response,EXP_OK_RESP);         /*this is for commands for which OK response is expected*/

    memset(fail_response,0,MAX_ERROR_RESPONSE_LENGTH);
    strcpy(fail_response,EXP_ERROR_RESP);         /*this is for commands for which ERROR response is expected*/

    memset(at_cmd_group,0,AT_CMD_GROUP_STR_LEN);

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"entered :modemfd %d",modemStatus[modemIndex].modemFd);

    /* Not required to perform checking of response. */
    SHIM_performEchoOff(modemIndex);

#if defined(PSTN_MODEM_SUPPORT)    
    SHIM_placeModemOn_Hook(modemIndex);
#endif /* PSTN_MODEM_SUPPORT */

    /* If line is on-hook then perform initial modem configuration. */
    do
    {
        /* TBD - Custom configuration for the modem */
        status = SHIM_ModemCustomConfiguration (modemIndex);
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"Custom Initialisation %s", (status == OK)?"Success":"Fail");

#if defined(PSTN_MODEM_SUPPORT) 
        /* enable software flow control */
        if (modemStatus[modemIndex].group_at_cmds == TRUE)
        {
            status = SHIM_GroupATCommands (modemIndex,"SW_FLOW_CONTROL_ENABLE",NO_COMMAND_PARAM,at_cmd_group,AT_CMD_GROUP_STR_LEN);
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"SHIM_performModemInit: SW_FLOW_CONTROL_ENABLE : %s", (status == OK)?"Success":"Fail");
            status = SHIM_GroupATCommands (modemIndex,"GUARD_TONE_DISABLE",NO_COMMAND_PARAM,at_cmd_group,AT_CMD_GROUP_STR_LEN);
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"SHIM_performModemInit: GUARD_TONE_DISABLE : %s", (status == OK)?"Success":"Fail");
            status = SHIM_GroupATCommands (modemIndex,"CALLER_ID_DETECT",20,at_cmd_group,AT_CMD_GROUP_STR_LEN);
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"SHIM_performModemInit: CALLER_ID_DETECT: %s", (status == OK)?"Success":"Fail");
        }
        else
        {
            status = SHIM_sendATCommand(modemIndex,"SW_FLOW_CONTROL_ENABLE",NO_COMMAND_PARAM,success_response,fail_response,FALSE);
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"SW_FLOW_CONTROL_ENABLE: %s", (status == OK)?"Success":"Fail");
            status = SHIM_sendATCommand(modemIndex,"GUARD_TONE_DISABLE",NO_COMMAND_PARAM,success_response,fail_response,FALSE);
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," GUARD_TONE_DISABLE: %s", (status == OK)?"Success":"Fail");
            status =SHIM_sendATCommand(modemIndex,"CALLER_ID_DETECT",20,success_response,fail_response,FALSE);
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"CALLER_ID_DETECT: %s", (status == OK)?"Success":"Fail");
        }
        
        if(SHIM_getAT_Command(modemIndex,"RING_CADENCE_COUNT", AT_Command_Str_format)==OK )
        {
            modemStatus[modemIndex].ring_cadence_count=atoi(AT_Command_Str_format);

            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," RING_CADENCE_COUNT  %d ",modemStatus[modemIndex].ring_cadence_count);

            if(SHIM_getAT_Command(modemIndex,"RING_MESG", AT_Command_Str_format)==OK )
            {
                strcpy( modemStatus[modemIndex].ring_msg,AT_Command_Str_format);    

                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"RING_MESG  %s ",modemStatus[modemIndex].ring_msg);

                if(SHIM_getAT_Command(modemIndex,"CALLER_ID_POLL_COUNT", AT_Command_Str_format)==OK )
                {
                    modemStatus[modemIndex].caller_id_poll_count=atoi(AT_Command_Str_format);
                }

                if (modemStatus[modemIndex].group_at_cmds == TRUE)
                {
                    status = SHIM_GroupATCommands (modemIndex,"CALLER_ID_ENABLE",NO_COMMAND_PARAM,at_cmd_group,AT_CMD_GROUP_STR_LEN);
                }
                else
                {                            
                    if(SHIM_sendATCommand(modemIndex,"CALLER_ID_ENABLE",NO_COMMAND_PARAM,success_response,fail_response,FALSE) == NOT_OK)
                    {
                        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," Not able to set CALLER_ID_ENABLE");
                    }
                }
                 
                modemStatus[modemIndex].caller_id_support_enabled=TRUE;                

            }
            else
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," Not able to set RING_MESG");

            }
        }
        else
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Not able to set RING_CADENCE_COUNT");
        }
#endif /* PSTN_MODEM_SUPPORT */
    }while(false);

    if (modemStatus[modemIndex].group_at_cmds == TRUE)
    {
        status = SHIM_sendATCommand (modemIndex,at_cmd_group,NO_COMMAND_PARAM,success_response,fail_response,TRUE);
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"Configuration of the grouped AT commands : %s", (status == OK)?"Success":"Fail");
    }

    /* Notify core about modem init and the current state of the line. */
    if(status == OK)
    {
        modem_reset_complete_pl.modem_health_state = MODEM_OK;
    }
    else
    {
        modem_reset_complete_pl.modem_health_state = MODEM_FAIL;
    }
    /* By default modem will be in ON-Hook state. */
    modem_reset_complete_pl.modem_hook = MODEM_ON_HOOK;

    /* Post notification to core. */
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"notifying the core about the line status");
    if(OSQPostToCore(HDI_EV_MODEM_RESET_COMPLETE, &modem_reset_complete_pl,
                    sizeof(modem_reset_complete_pl))!=OS_NO_ERR)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"FAILED to post HDI_EV_MODEM_RESET_COMPLETE to core");
        status=NOT_OK;
    }
    else
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"SUCCEESS posted HDI_EV_MODEM_RESET_COMPLETE to core");
    }
   
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_EXIT," exiting  with return state %d",status);  

    return status;
}

HDI_STATUS SHIM_performEchoOff(int modemIndex)
{
    HDI_STATUS retVal=OK;

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"modemIndex %d",modemIndex);

    /* This will send the request for placing the modem on-hook. */
    if(SHIM_sendATCommand(modemIndex,"MODEM_ECHO_OFF",NO_COMMAND_PARAM,EXP_OK_RESP,EXP_ERROR_RESP,FALSE) == NOT_OK)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," perform modem echo off failed.......! ");
        retVal = NOT_OK;
    }
    else
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"perform modem echo off is Successfull...!");
    }
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_EXIT,"retVal%d",retVal);

    return retVal;
}

/* This will force the modem to place the line on-hook by issuing the AT command. */
HDI_STATUS SHIM_placeModemOn_Hook(int modemIndex)
{
    HDI_STATUS retVal=OK;

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"modemIndex %d",modemIndex);

    /*modem should be placed on hook when core/modemtask requests irrespective of the state
    and also there is problem to place modem on hook which is already on hook*/

    /* This will send the request for placing the modem on-hook. */
    if(SHIM_sendATCommand(modemIndex,"CALL_HANG_UP",NO_COMMAND_PARAM,EXP_OK_RESP,EXP_ERROR_RESP,FALSE) == NOT_OK)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," Request set modem ON-Hook failed.......! ");
        retVal = NOT_OK;
    }
    else
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"Request for modem on-hook is Successfull...!");
    }

    /* Cancel the Tx request if any which has come from core. */
    SHIM_cancelModemTx(modemIndex);
    
    /* Set the modem state to on-hook as the command issue is suucees. */
    modemStatus[modemIndex].currentModemState = MODEM_STATE_ON_HOOK;
    
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_EXIT,"-retVal %d",retVal);

    return retVal;
}


/* This function will send the escape sequence to the modem as per the request
    to move modem from connected command mode to conencted to data mode
    and vicea versa. */
HDI_STATUS SHIM_switchToCommandMode(int modemIndex)
{
    HDI_STATUS retVal = OK;

    MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_INTERNAL_ENTRY,"modemIndex %d",modemIndex);

    if(SHIM_sendATCommand(modemIndex,"ESCAPE_CODE_SEQUENCE",ESC_SEQ_REQUEST,EXP_OK_RESP,EXP_ERROR_RESP,FALSE) == NOT_OK)
    {
        MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_ERROR," failed to send escape code sequence.......! ");
        retVal = NOT_OK;
    }
    else
    {
        MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_DEBUG_HIGH," escape code sequence  sent successfully.....!");
        retVal = OK;
    }
    MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_INTERNAL_EXIT,"-retVal %d",retVal);

    return retVal;
}
HDI_STATUS SHIM_switchToDataMode(int modemIndex)
{
    HDI_STATUS retVal = OK;
    MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_INTERNAL_ENTRY,"modemIndex %d",modemIndex);
    if(SHIM_sendATCommand(modemIndex,"REVERS_ESCAPE_CODE_SEQUENCE",NO_POLLING_FOR_RESPONSE,EXP_OK_RESP,EXP_ERROR_RESP,FALSE) == NOT_OK)
    {
        MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_ERROR,"failed to send revers escape code sequence.......! ");
        retVal = NOT_OK;
    }
    else
    {
        MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_DEBUG_HIGH,"revers escape code sequence sent successfully.....!");
        retVal = OK;
    }
    MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_INTERNAL_EXIT,"retVal %d",retVal);

    return retVal;
}

/* This function perform reseting the modem by sending the software reset. */
 HDI_STATUS SHIM_resetModem(int modemIndex)
{
    HDI_STATUS retVal=OK;

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"--modemIndex %d",modemIndex);

    /* TODO
        Release all the Rx data buffers which are recieved from the core before reseting */

    /* Cancel the Tx request if any which has come from core. */
    if(SHIM_cancelModemTx(modemIndex) == NOT_OK)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Not able to Cancel all the Tx requests which has come from core");
        return NOT_OK;
    }
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"Current Outstandign Tx requests are cleared");

    /* Depending on what ever state of the modem reset the
    modem by issuing the reset command */
    if(SHIM_sendATCommand(modemIndex,"SOFT_RESET",-1,EXP_OK_RESP,EXP_ERROR_RESP,FALSE) == NOT_OK)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," SOFT_RESET Request for modem reset failed.......! ");
        retVal = NOT_OK;
    }

    SHIM_performModemInit(modemIndex);

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," Request for modem reset Successfull..!");

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_EXIT,"-retVal %d",retVal);

    return retVal;
}

/* This function will perform configuration of modem as per client requirement. */
 HDI_STATUS SHIM_setModemParameters(int modemIndex, MODEM_PARAMS *modem_configuration_p)
{
    HDI_STATUS retVal=OK;

#if defined(PSTN_MODEM_SUPPORT)
    int value=-1;
    char tokenStr[AT_CMD_STR_LEN];

    char success_response[MAX_SUCCESS_RESPONSE_LENGTH];
    char fail_response[MAX_ERROR_RESPONSE_LENGTH];
    char at_cmd_group[AT_CMD_GROUP_STR_LEN];
    
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"modemIndex %d Update Mask 0x%x",modemIndex,modem_configuration_p->update_mask);

    memset(success_response,0,MAX_SUCCESS_RESPONSE_LENGTH);
    strcpy(success_response,EXP_OK_RESP);         /*this is for commands for whick OK response is expected*/

    memset(fail_response,0,MAX_ERROR_RESPONSE_LENGTH);
    strcpy(fail_response,EXP_ERROR_RESP);         /*this is for commands for whick ERROR response is expected*/

    memset(at_cmd_group,0,AT_CMD_GROUP_STR_LEN);

    /* configure dialtone wait to the requested value. */
    if(modem_configuration_p->update_mask & DIAL_TONE_WAIT_TIME_BITMASK)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"WAIT_FOR_DIAL_TONE_DELAY 0x%X",modem_configuration_p->dial_tone_wait);
        if (modemStatus[modemIndex].group_at_cmds == TRUE)
        {
            retVal = SHIM_GroupATCommands (modemIndex,"WAIT_FOR_DIAL_TONE_DELAY",modem_configuration_p->dial_tone_wait,at_cmd_group,AT_CMD_GROUP_STR_LEN);
        }
        else
        {
            if(SHIM_sendATCommand(modemIndex,"WAIT_FOR_DIAL_TONE_DELAY",modem_configuration_p->dial_tone_wait,success_response,fail_response,FALSE) == OK)
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"dialTonewait is set to 0x%X",modem_configuration_p->dial_tone_wait);
            }
            else
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," Failed to configure dialtonewait value= 0x%X",modem_configuration_p->dial_tone_wait);
                retVal = NOT_OK;
            }
        }
    }

    /* Configure wait for carrier detection. */
    if(modem_configuration_p->update_mask & CARRIER_WAIT_TIME_BITMASK)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"WAIT_FOR_CARRIER_DETECTION 0x%X",modem_configuration_p->carrier_wait);
        if (modemStatus[modemIndex].group_at_cmds == TRUE)
        {
            retVal = SHIM_GroupATCommands (modemIndex,"WAIT_FOR_CARRIER_DETECTION",modem_configuration_p->carrier_wait,at_cmd_group,AT_CMD_GROUP_STR_LEN);
        }
        else
        {
            if(SHIM_sendATCommand(modemIndex,"WAIT_FOR_CARRIER_DETECTION",modem_configuration_p->carrier_wait,success_response,fail_response,FALSE) == OK) 
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," carrier detection wait time is configured to 0x%X",modem_configuration_p->carrier_wait);
            }
            else
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," failed to set carrier detection wait time to 0x%X",modem_configuration_p->carrier_wait);
                retVal = NOT_OK;
            }
        }
    }

    /*configure dial_pause_time update mask bit 2*/
    if(modem_configuration_p->update_mask & DIAL_PAUSE_TIME_BITMASK)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"PAUSE_TIME_FOR_COMMA 0x%X",modem_configuration_p->dial_pause_time);
        if (modemStatus[modemIndex].group_at_cmds == TRUE)
        {
            retVal = SHIM_GroupATCommands (modemIndex,"PAUSE_TIME_FOR_COMMA",modem_configuration_p->dial_pause_time,at_cmd_group,AT_CMD_GROUP_STR_LEN);
        }
        else
        {
            if(SHIM_sendATCommand(modemIndex,"PAUSE_TIME_FOR_COMMA",modem_configuration_p->dial_pause_time,success_response,fail_response,FALSE) == OK)
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"pause time for comma is set to 0x%X",modem_configuration_p->dial_pause_time);
            }
            else
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"failed to set pause time for comma to 0x%X",modem_configuration_p->dial_pause_time);
                retVal = NOT_OK;
            }
        }
    }


    /*configure carrier_detect_time and set mask bit 3*/
    if(modem_configuration_p->update_mask & CARRIER_DETECT_TIME_BITMASK)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"CARRIER_DETECT_TIME 0x%X",modem_configuration_p->carrier_detect_time);
        if (modemStatus[modemIndex].group_at_cmds == TRUE)
        {
            retVal = SHIM_GroupATCommands (modemIndex,"CARRIER_DETECT_TIME",modem_configuration_p->carrier_detect_time,at_cmd_group,AT_CMD_GROUP_STR_LEN);
        }
        else
        {
            if(SHIM_sendATCommand(modemIndex,"CARRIER_DETECT_TIME",modem_configuration_p->carrier_detect_time,success_response,fail_response,FALSE) == OK)
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"carrier detect time is set to 0x%X",modem_configuration_p->carrier_detect_time);
            }
            else
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," failed to set carrier detect time to 0x%X",modem_configuration_p->carrier_detect_time);
                retVal = NOT_OK;
            }
        }
    }


    /*configure carrier_loss_time and set mask bit 4*/
    if(modem_configuration_p->update_mask & CARRIER_LOSS_TIME_BITMASK)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"CARRIER_LOSS_TIME 0x%X",modem_configuration_p->carrier_loss_time);
        if (modemStatus[modemIndex].group_at_cmds == TRUE)
        {
            retVal = SHIM_GroupATCommands (modemIndex,"CARRIER_LOSS_TIME",modem_configuration_p->carrier_loss_time,at_cmd_group,AT_CMD_GROUP_STR_LEN);
        }
        else
        { 
            if(SHIM_sendATCommand(modemIndex,"CARRIER_LOSS_TIME",modem_configuration_p->carrier_loss_time,success_response,fail_response,FALSE) == OK)
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," carrier loss time is set to 0x%X",modem_configuration_p->carrier_loss_time);
            }
            else
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," failed to set carrier loss time to 0x%X",modem_configuration_p->carrier_loss_time);
                retVal = NOT_OK;
            }
        }
    }

    /* Configuring dtmf_interval and set mask bit 5*/
    if(modem_configuration_p->update_mask & DTMF_INTERVAL_BITMASK)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"DTMF_INTERVAL 0x%X",modem_configuration_p->dtmf_interval);
        if (modemStatus[modemIndex].group_at_cmds == TRUE)
        {
            retVal = SHIM_GroupATCommands (modemIndex,"DTMF_INTERVAL",modem_configuration_p->dtmf_interval,at_cmd_group,AT_CMD_GROUP_STR_LEN);
        }
        else
        {         
            if(SHIM_sendATCommand(modemIndex,"DTMF_INTERVAL",modem_configuration_p->dtmf_interval,success_response,fail_response,FALSE) == OK)
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," configured DTMF-Interval to 0x%X",modem_configuration_p->dtmf_interval);
            }
            else
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," failed to config DTMF-INTERVAL to 0x%X",modem_configuration_p->dtmf_interval);
                retVal = NOT_OK;
            }
        }
    }

    /*Configuring conn_inact_time and set mask bit 6*/
    if(modem_configuration_p->update_mask & CONNECTION_INACTIVITY_TIME_BITMASK)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"INACTIVITY_TIMER 0x%X",modem_configuration_p->conn_inact_time);
        if (modemStatus[modemIndex].group_at_cmds == TRUE)
        {
            retVal = SHIM_GroupATCommands (modemIndex,"INACTIVITY_TIMER",modem_configuration_p->conn_inact_time,at_cmd_group,AT_CMD_GROUP_STR_LEN);
        }
        else
        {
            if(SHIM_sendATCommand(modemIndex,"INACTIVITY_TIMER",modem_configuration_p->conn_inact_time,success_response,fail_response,FALSE) == OK)
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," inactivity timer is set to 0x%X",modem_configuration_p->conn_inact_time);
            }
            else
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," failed to set inactivity timer 0x%X",modem_configuration_p->conn_inact_time);
                retVal = NOT_OK;
            }
        }
    }

    if(modem_configuration_p->update_mask & DIALING_MODE_BITMASK)
    {
        /*Dial mode will be set at the time of dialling
        so save the mode in dial_mode*/
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"Dialing Mode 0x%X",modem_configuration_p->dialling_mode);
        if( (modem_configuration_p->dialling_mode >= PULSE_DIAL_MODE) &&
        (modem_configuration_p->dialling_mode <= AUTO_DIAL_MODE) )
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," configured dialing mode successfully %d",modem_configuration_p->dialling_mode);
            modemStatus[modemIndex].dialing_mode = modem_configuration_p->dialling_mode;
        }
        else
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," unknown dialing mode %d",modem_configuration_p->dialling_mode);
            retVal = NOT_OK;
        }
    }

    /* configuring pulse_ratio and set mask bit 7*/
    /*assumed 20 pulses/sec*/
    if(modem_configuration_p->update_mask & PULSE_RATIO_BITMASK)
    {
        if(modem_configuration_p->pulse_ratio == RATIO_39_61)
        {
            value = 3;        
        }
        else if(modem_configuration_p->pulse_ratio == RATIO_33_67)
        {
            value = 1;       /* AT&P1 */
        }
        else
        {
            value = -1;
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," unknown pulse ratio  %d",modem_configuration_p->pulse_ratio);
            retVal = NOT_OK;
        }

        if(value != -1)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"PULSE_RATIO 0x%X",modem_configuration_p->pulse_ratio);

            if (modemStatus[modemIndex].group_at_cmds == TRUE)
            {
                retVal = SHIM_GroupATCommands (modemIndex,"PULSE_RATIO",modem_configuration_p->pulse_ratio,at_cmd_group,AT_CMD_GROUP_STR_LEN);
            }
            else
            {
                if(SHIM_sendATCommand(modemIndex,"PULSE_RATIO",value,success_response,fail_response,FALSE) == OK)
                {
                    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," Configured Pulse ratio to %d",modem_configuration_p->pulse_ratio);
                }
                else
                {
                    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," failed to Configured Pulse ratio to %d",modem_configuration_p->pulse_ratio);
                    retVal = NOT_OK;
                }
            }
        }
    }
           
    if(modem_configuration_p->update_mask &MODULATION_STANDARD_BITMASK)
    {
        value=-1;
        memset(tokenStr,0,AT_CMD_STR_LEN);
        if(modem_configuration_p->modulation_type == V_22_MOD)
            strcpy(tokenStr,"MOD_STANDARD_V22");
        else if(modem_configuration_p->modulation_type == V_22_BIS_MOD)
            strcpy(tokenStr,"MOD_STANDARD_V22BIS");
        else if(modem_configuration_p->modulation_type == V_32_MOD)
            strcpy(tokenStr,"MOD_STANDARD_V32");
        else if(modem_configuration_p->modulation_type == V_32_BIS_MOD)
            strcpy(tokenStr,"MOD_STANDARD_V32BIS");
        else if(modem_configuration_p->modulation_type == V_34_MOD)
            strcpy(tokenStr,"MOD_STANDARD_V34");
        else if(modem_configuration_p->modulation_type == V_90_MOD)
            strcpy(tokenStr,"MOD_STANDARD_V90");
        else if(modem_configuration_p->modulation_type == AUTO_MOD)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"AUTO_MOD is chosen");
            strcpy(tokenStr,"MOD_STANDARD_AUTO");
        }
        else
        {
            value=0;
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"No ATCommand for modulation type %d");
            retVal = NOT_OK;
        }

        if (value == -1)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"Modulation : %s",tokenStr); 
            /*Configure Modulation */
            if (modemStatus[modemIndex].group_at_cmds == TRUE)
            {
                retVal = SHIM_GroupATCommands (modemIndex,tokenStr,NO_COMMAND_PARAM,at_cmd_group,AT_CMD_GROUP_STR_LEN);
            }
            else
            {
                if(SHIM_sendATCommand(modemIndex,tokenStr,NO_COMMAND_PARAM,success_response,fail_response,FALSE) == OK)
                {
                    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"Modulation : %s is enabled successfully",tokenStr);
                }
                else
                {
                    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Modulation : %s is not enabled",tokenStr);
                    retVal = NOT_OK;
                }
            }
        }

    }

    /* Error Correction */
    if(modem_configuration_p->update_mask & ERROR_CORRECTION_BITMASK)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," ERROR CORRECTION %d",modem_configuration_p->error_correction);

        value = 0;
        switch (modem_configuration_p->error_correction)
        {
        case AUTO_ERROR_CORRECTION:
            strcpy(tokenStr,"AUTO_ERROR_CORRECTION");
            break;
        case V_42_ERROR_CORRECTION:
            strcpy(tokenStr,"V_42_ERROR_CORRECTION");
            break;
        case NO_ERROR_CORRECTION:
            strcpy(tokenStr,"NO_ERROR_CORRECTION");
            break;
        default:
            value = -1;
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," unknown error correction");
            break;
        }

        if (value != -1)
        {
            /*Configure error correction and set bit 12*/
            if (modemStatus[modemIndex].group_at_cmds == TRUE)
            {
                retVal = SHIM_GroupATCommands (modemIndex,tokenStr,NO_COMMAND_PARAM,at_cmd_group,AT_CMD_GROUP_STR_LEN);
            }
            else
            {
                if(SHIM_sendATCommand(modemIndex,tokenStr,NO_COMMAND_PARAM,success_response,fail_response,FALSE) == OK)
                {
                    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"Error Correction : %s is set succesfully",tokenStr);
                }
                else
                {
                    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Error Correction : %s is failed",tokenStr);
                    retVal = NOT_OK;
                }
            }
        }

    }

    if(modem_configuration_p->update_mask & DATA_COMPRESSION_BITMASK)
    {
        value=0;
        
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," DATA_COMPRESSION_MODE %d",modem_configuration_p->data_compression);
        switch(modem_configuration_p->data_compression)
        {
        case NO_COMPRESSION:
            strcpy(tokenStr,"NO_COMPRESSION");
            break;
        case AUTO_DATA_COMPRESSION:
            strcpy(tokenStr,"AUTO_DATA_COMPRESSION");
            break;
        case MNP5_DATA_COMPRESSION:
            strcpy(tokenStr,"MNP5_DATA_COMPRESSION");
            break;
        case V_42_BIS_COMPRESSION:
            strcpy(tokenStr,"V_42_BIS_COMPRESSION");
            break;
        default:
            value = -1;
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," unknown compression mode");
            break;
        }

        if( value != -1 )
        {
            /*configure data_compression mode and set bit 11*/
            if (modemStatus[modemIndex].group_at_cmds == TRUE)
            {
                retVal = SHIM_GroupATCommands (modemIndex,tokenStr,NO_COMMAND_PARAM,at_cmd_group,AT_CMD_GROUP_STR_LEN);
            }
            else
            {
                if(SHIM_sendATCommand(modemIndex,tokenStr,NO_COMMAND_PARAM,success_response,fail_response,FALSE) == OK )
                {
                    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," Configured data compression mode to %s",tokenStr);
                }
                else
                {
                    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," Configured data compression mode to %s",tokenStr);
                    retVal = NOT_OK;
                }
            }
        }
    }
        
    if(modem_configuration_p->update_mask & FLOW_CONTROL_BITMASK)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," FLOW CONTROL %d",modem_configuration_p->flow_control);
        value=0;
        if(modem_configuration_p ->flow_control == NO_MODEM_FLOW_CONTROL)
        {
            strcpy(tokenStr,"SW_FLOW_CONTROL_DISABLE");    /*AT&K0*/
        }
        else if(modem_configuration_p->flow_control == SW_MODEM_FLOW_CONTROL )
        {
            strcpy(tokenStr,"SW_FLOW_CONTROL_ENABLE");    /*AT&K0*/
        }
        else
        {
            value = -1;
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"Invalid value for sw_flow control");
            retVal = NOT_OK;
        }
        if(value != -1)
        {
            /*Configure flow_control and set bit 12*/
            if (modemStatus[modemIndex].group_at_cmds == TRUE)
            {
                retVal = SHIM_GroupATCommands (modemIndex,tokenStr,NO_COMMAND_PARAM,at_cmd_group,AT_CMD_GROUP_STR_LEN);
            }
            else
            {
                if(SHIM_sendATCommand(modemIndex,tokenStr,NO_COMMAND_PARAM,success_response,fail_response,FALSE) == OK)
                {
                    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," Software flow control is enbaled successfully");
                }
                else
                {
                    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," Software flow control is enbale failed");
                    retVal = NOT_OK;
                }
            }
        }
    }

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"Following are the mask bits which are configured %d",modem_configuration_p->update_mask);

    if (modemStatus[modemIndex].group_at_cmds == TRUE)
    {
        retVal = SHIM_sendATCommand (modemIndex,at_cmd_group,NO_COMMAND_PARAM,success_response,fail_response,TRUE);
        if (retVal == OK)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"Modem Parameters are set succesfully");
        }
        else
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Failed to set the modem parameters");
            retVal = NOT_OK;
        }
    }    
#endif /* PSTN_MODEM_SUPPORT */

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_EXIT,"retVal %d",retVal);

    return retVal;
}

HDI_STATUS SHIM_extractCallerIdDetails(char *caller_id_data, int buff_size,int device_num)
{ 
    char *ref,*ref1; 
    char date[5]={0},caller_id_time[5]={0},number[30]={0},name[50]={0};
    UBYTE mesg[59];
    int i=0,num=0,number_length=0,name_length=0;
    bool date_present=FALSE,time_present=FALSE,private_number=FALSE;
    HDI_PL_CALLER_ID_DETAILS caller_id_details;
    MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_INTERNAL_ENTRY,"--");

    if( (ref=strstr(caller_id_data,"DATE"))!=NULL)
    {
        i=0;
        MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_DEBUG_HIGH," Date is present");
        while(ref && *ref!=10)
        {
            if(*ref>='0' && *ref<='9')
            {
                date[i]=*ref;
                i++;
            }
            ref++;              
        }
        date_present=TRUE;
    }

    if( (ref=strstr(caller_id_data,"TIME")) !=NULL)
    {
        i=0;
        MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_DEBUG_HIGH,"Time is present");
        while(ref && *ref!=10)
        {
            if(*ref>='0' && *ref<='9')
            {
                caller_id_time[i]=*ref;
                i++;
            }
            ref++;              
        }
        time_present=TRUE;
    }

    if( (ref=strstr(caller_id_data,"NMBR"))!=NULL)
    {
        i=0;
        MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_DEBUG_HIGH," Number is present");
        ref=ref+sizeof("NMBR");
        while(ref && (*ref!=10))
        {
            if((*ref>='0' && *ref<='9') || (*ref >='A' && *ref <= 'Z') ||(*ref>='a' && *ref <='z' ))
            {
                number[i]=*ref;
                i++;
            }
            ref++;              
        }
        if(strstr(number,"PRIVATE")) 
        {
            private_number=TRUE;
        }
        number_length=i;
    }

    if( (ref=strstr(caller_id_data,"NAME"))!=NULL)
    {
        if((ref1=strstr(ref,"=")))
        {
            ref1+=1;
            i=0;
            while(ref1 && *ref1!=10)
            {                
                name[i]=*ref1;
                i++; 
                ref1++;              
            }
            name_length=i;
        }
    }

    /*construct MDMF format message*/

    num=0;
    if(date_present && time_present)
    {
        mesg[num++]=0x80;           /*message type MDMF*/
        mesg[num++]=0x3B;              /*message length*/

        /*date and time*/
        mesg[num++]=0x01;               /*parameter type : time*/        
        mesg[num++]=0x08;               /*parameter length*/           


        /*ASCII value for each byte in hex eg:  0 -0x30 and 1 -0x31 */                                                                            
        mesg[num++]=date[0];            
        mesg[num++]=date[1];              /*month information*/

        mesg[num++]=date[2];
        mesg[num++]=date[3];                   /*day information*/

        mesg[num++]=caller_id_time[0];
        mesg[num++]=caller_id_time[1];                 /*hour info*/          

        mesg[num++]=caller_id_time[2];  
        mesg[num++]=caller_id_time[3];               /*minute info*/
    }



    if(number_length>0 && !private_number)
    {
        mesg[num++]=0x02;                  /*mesg type for number*/
        mesg[num++]=number_length;

        for(i=0;i<number_length;i++)
        {
            mesg[num++]=number[i];                    /*ascii value in hex for each digit of the number*/
        }
    }
    
    if(name_length>0)
    {
        MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_DEBUG_HIGH," Name is also present");
        mesg[num++]=0x07;                  /*mesg type for name*/
        mesg[num++]=name_length;

        for(i=0;i<name_length;i++)
        {
            mesg[num++]=name[i];                    /*ascii value in hex for each digit of the name*/
        }

    }
    if(private_number)
    {
        MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_DEBUG_HIGH,"extractCallerIdDetails : Reason for Number is not present");
        mesg[num++]=0x04;   /*mesg */
        mesg[num++]=1;
        mesg[num++]='P';
    }

    if(num>0)
    {
        mesg[1]=num-2;   /*first byte contains message length */
        caller_id_details.length=num;
        memcpy(caller_id_details.message,mesg,num);
        caller_id_details.session_tag=(TAG *)modemStatus[device_num].caller_id_session_tag;
        if(OSQPostToCore(HDI_EV_CALLER_ID_DETAILS, &caller_id_details,
                            sizeof(caller_id_details))!=OS_NO_ERR)
        {
            MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_ERROR,"FAILED to post HDI_EV_MODEM_DIAL_STATUS NC/BUSY to core");
            return NOT_OK;
        }
    }
    else
    {
        MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_DEBUG_HIGH," SORRY Modem did not give me caller ID details");
    }

    MODEM_DBG(FEATURE_MODEM_CALLER_ID,SHIM_LOG_INTERNAL_EXIT," exiting ");

    return OK;       
        
}

HDI_STATUS   SHIM_ModemGetLines (int device_num, uint8_t *read_lines)
{
    HDI_STATUS errCode = OK;
    MODEM_CLASS modemClass = MODEM_NONE; 
    MODEM_GET_DEVICE_CLASS(device_num, modemClass);
        
    if ( modemClass == MODEM_PSTN)
    {
        if(MODEM_PI_IOCTL(modemStatus[device_num].modemFd,SERIAL_GET_LINES,read_lines) == -1)
        {
            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"ioctl SERIAL_GET_LINES failed");
            errCode = NOT_OK;
        }
    }
#ifdef SHIM_USB_MODEM_SUPPORT
    else if (modemClass == MODEM_USB)
    {
        if (SHIM_SerialGetLines(modemStatus[device_num].modemFd,read_lines) != OK)
        {
            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"SHIM_SerialGetLines failed");
            errCode = NOT_OK;            
        }
    }
#endif     
    else
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"invalid modem class");
        errCode = NOT_OK;
    }

    return errCode;
}
        
HDI_STATUS modemInit(void) 
{
    HDI_STATUS errCode = OK;
       
    ModemDeviceInfo.numModemDevices   = 0;
    ModemDeviceInfo.usbModemStartIndex = 0;
    ModemDeviceInfo.modemStatus   = &modemStatus[0];

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"");            
        
    /* Reset the queue */
    memset(modemQueue,0,sizeof(modemQueue));

#if defined(PSTN_MODEM_SUPPORT)
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"pstnModemInit");
    /* initialise the pstn modem */
    errCode = pstnModemInit (&ModemDeviceInfo.numModemDevices);
    if (errCode == OK)
    {        
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"pstnModemInit initialized:");
    }    
    else
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"pstnModemInit failed");
    }    
#endif /* PSTN_MODEM_SUPPORT */

#if defined(SHIM_USB_MODEM_SUPPORT)        
    /* initialise the usb modem */
    ModemDeviceInfo.usbModemStartIndex = ModemDeviceInfo.numModemDevices;

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"usbModemInit");
    errCode = usbModemInit();
    if (errCode != OK)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"usbModemInit failed");            
    }
    else
    {
#ifdef NO_CODE        
        ModemDeviceInfo.usbFifoReadFd = -1;
        ModemDeviceInfo.usbFifoWriteFd   = -1;
        
        if (SHIM_modemOpenFifo("/fifo/usb-modem", &ModemDeviceInfo.usbFifoReadFd, &ModemDeviceInfo.usbFifoWriteFd) == -1)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Creation of the /fifo/usb-modem failed");
            return NOT_OK;  
        }            
        
        if (ModemDeviceInfo.usbFifoReadFd == -1
            || ModemDeviceInfo.usbFifoWriteFd == -1)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"OpenFifo failed: usbFifoReadFd[%x] usbFifoWriteFd[%x]", 
                ModemDeviceInfo.usbFifoReadFd, ModemDeviceInfo.usbFifoWriteFd);
            errCode = NOT_OK;  
        }
        else
#endif             
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"usbModemInit initialized:");            
        }
    }
#endif /* SHIM_USB_MODEM_SUPPORT */

    return errCode;
}

HDI_STATUS SHIM_dial_Number(int modemIndex)
{
    HDI_STATUS retval = NOT_OK;
    char AT_Command_Str[AT_CMD_STR_LEN];
    char AT_Cmd[AT_CMD_STR_LEN + ATDIAL_STR_LEN];
    char AT_Cmd_Res[AT_CMD_RESPONSE_LEN];
    char Exp_Cmd_Res[AT_CMD_STR_LEN];/* This is for reading response for AT command. */
    int respSize=0;
    
#if defined(PSTN_MODEM_SUPPORT)    
    BOOLEAN cannotDial=FALSE;
    uint8_t lineState = 0;
#endif /* PSTN_MODEM_SUPPORT */

    EXPECTED_RESPONSE *exp_response;
    uint32_t nb_exp_response = 0;
    uint32_t size_exp_response = 0;
    CONNECTION_STATUSES connect_status = MODEM_FAULT;
    int32_t remaining_buffer=0;
    DATA_COMPRESSION_MODES dc_mode;
    ERROR_CORRECTION_MODES ec_mode;
    CONNECTION_SPEEDS connect_speed;

    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_INTERNAL_ENTRY," entered modemIndex:%d always_dial_in_tone_mode:%d dialing_mode:%d",
        modemIndex, modemStatus[modemIndex].always_dial_in_tone_mode,
        modemStatus[modemIndex].dialing_mode); 

    memset(AT_Command_Str,0,AT_CMD_STR_LEN);

    if(modemStatus[modemIndex].always_dial_in_tone_mode)
    {
        modemStatus[modemIndex].dialing_mode = TONE_DIAL_MODE;
    }

    if( ( modemStatus[modemIndex].dialing_mode == TONE_DIAL_MODE ) ||
        ( modemStatus[modemIndex].dialing_mode == AUTO_DIAL_MODE ) )
    {
        /* Core has requetsed for tone dialing and since tone wait time is set.
            we will issue tone dialing request. */
        if( (SHIM_getAT_Command(modemIndex,"DIAL_TONE",AT_Command_Str) != OK) ||
            (strlen(AT_Command_Str) == 0))
        {
            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"Not able to get AT command string for DIAL_TONE ");
            return NOT_OK;
        }
    }
    else if( modemStatus[modemIndex].dialing_mode == PULSE_DIAL_MODE )
    {
        /* Core has requested for Pulse dialing and since pulse wait time is set
            we will issue pulse dialing request. */
        if( (SHIM_getAT_Command(modemIndex,"DIAL_PULSE",AT_Command_Str) != OK) ||
            (strlen(AT_Command_Str) == 0))
        {
            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"Not able to get AT command string for DIAL_PULSE ");
            return NOT_OK;
        }
    }    

#if defined(PSTN_MODEM_SUPPORT)
    cannotDial=FALSE;
    /*REVIEW new*/
    if(SHIM_getCurrentLineState(modemIndex,&lineState) == NOT_OK)
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"SHIM_getCurrentLineState failed ");
        return NOT_OK;
    }
    
    if(lineState == SERIAL_CONNECTION_STATUS_NOT_CONNECTED)
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH," telephone line is not connected to the Box ");
        /* Post to the core with the appropriate response. */
        connect_status = NO_CONNECTION;

        cannotDial=TRUE;
    }
    else if((lineState == SERIAL_CONNECTION_STATUS_BUSY))
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"telephone line is being used by the user ");

        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH," telephone line under use.  PI is enabled.   cannot dial");
        /* Post to the core with the appropriate response. */
        connect_status = LINE_IN_USE;

        cannotDial=TRUE;
    }
    
    if(cannotDial==TRUE)
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"Invalid line state Posting MODEM FAULT to core");
        SHIM_ModemPostStatusToCore (modemIndex, connect_status,MODEM_ON_HOOK,
                                    INVALID_SPEED,INVALID_ERROR_CORRECTION,
                                    INVALID_DATA_COMPRESSION);
       
        return NOT_OK;
    }
#endif /* PSTN_MODEM_SUPPORT */

    memset(AT_Cmd,0,AT_CMD_STR_LEN);

    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"AT cmd: %s dialNumber: %s", AT_Command_Str, modemStatus[modemIndex].dialNumber);
     
    /* Attach the requested dial number to the actual command.*/
#if defined(PSTN_MODEM_SUPPORT)
    sprintf(AT_Cmd,"%s%s",AT_Command_Str,modemStatus[modemIndex].dialNumber);
#else
#if defined(SHIM_USB_MODEM_SUPPORT) /* Todo: AT command format may be differ in future */
    sprintf(AT_Cmd,"%s%s\r\n",AT_Command_Str,modemStatus[modemIndex].dialNumber);
#endif
#endif /* PSTN_MODEM_SUPPORT */

    modemStatus[modemIndex].currentModemState = MODEM_STATE_ON_HOOK;

    /* Perfom dialing of the requested number. */
    if(SHIM_sendATCommand(modemIndex,AT_Cmd,DIAL_REQUEST,NULL,NULL,FALSE) == NOT_OK)
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"Dial request failed Number is %s",AT_Cmd);
        /*******************
        Need to check is it ok to send this response.. *******************/
        /* Post to the core with the appropriate response. */
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"Failed to get DIAL. Posting MODEM FAULT to core");
        SHIM_ModemPostStatusToCore (modemIndex, MODEM_FAULT,MODEM_ON_HOOK,INVALID_SPEED,
                                    INVALID_ERROR_CORRECTION,INVALID_DATA_COMPRESSION);
        retval = NOT_OK;
    }
    else
    {
        do
        {
            /* The nb of responses is incremented by 1. this is to have extra space for the empty string */
            nb_exp_response = SHIM_GetExpResponseBufferSize(modemIndex) + 1;
            size_exp_response = nb_exp_response * sizeof (EXPECTED_RESPONSE);
            exp_response = malloc (size_exp_response);
            if (exp_response == NULL)
            {
                MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"No Memory... Malloc failed %d",modemIndex);
                return NOT_OK;
            }

            memset(Exp_Cmd_Res,0,AT_CMD_STR_LEN);            
#if defined(PSTN_MODEM_SUPPORT)        
            if(SHIM_getAT_Command(modemIndex,"DIAL_TONE_MSG",Exp_Cmd_Res) == OK)
            {
                MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"Waiting for DIAL_TONE_MSG ");
                memset (exp_response,0,size_exp_response);
                strcpy(exp_response[0].response,Exp_Cmd_Res);
                exp_response[0].response_length = strlen(exp_response[0].response);
                
                memset(AT_Cmd_Res,0,AT_CMD_RESPONSE_LEN);
                respSize = AT_CMD_RESPONSE_LEN;
                SHIM_getModemResponse(modemIndex, exp_response,(unsigned char *) AT_Cmd_Res,&respSize,modemStatus[modemIndex].timeout_for_dial_tone);
                
                if (respSize <= 0 || strstr(AT_Cmd_Res,exp_response[0].response) == NULL)
                {
                    /*  Find out the matching error code and post it to core */
                    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"Failed to get DIAL_TONE_MSG from modem. Posting NO_DIALTONE to Core");
                    SHIM_ModemPostStatusToCore (modemIndex, NO_DIALTONE,MODEM_ON_HOOK,
                                                INVALID_SPEED,INVALID_ERROR_CORRECTION,
                                                INVALID_DATA_COMPRESSION);
                    retval = NOT_OK;
                    break;
                }
                else
                {
                    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"Got DIAL_TONE_MSG from modem");
                }
            }

                memset(Exp_Cmd_Res,0,AT_CMD_STR_LEN);
            if(SHIM_getAT_Command(modemIndex,"DIALING_COMPLETE",Exp_Cmd_Res) == OK)
            {
                MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"Waiting for DIALING_COMPLETE");
                memset (exp_response,0,size_exp_response);
                strcpy(exp_response[0].response,Exp_Cmd_Res);
                exp_response[0].response_length = strlen(exp_response[0].response);
                memset(AT_Cmd_Res,0,AT_CMD_RESPONSE_LEN);
                respSize = AT_CMD_RESPONSE_LEN;
                SHIM_getModemResponse(modemIndex, exp_response,(unsigned char *) AT_Cmd_Res,&respSize,modemStatus[modemIndex].timeout_for_dial_complete);
                
                if (respSize <= 0 || strstr(AT_Cmd_Res,exp_response[0].response) == NULL)
                {
                    /*  Find out the matching error code and post it to core */
                    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"Failed to get DIALING_COMPLETE from modem. Posting MODEM_FAULT to Core");
                    SHIM_ModemPostStatusToCore (modemIndex, MODEM_FAULT,MODEM_ON_HOOK,
                                                INVALID_SPEED,INVALID_ERROR_CORRECTION,
                                                INVALID_DATA_COMPRESSION);
                    retval = NOT_OK;
                    break;
                }
                else
                {
                    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"Got DIALING_COMPLETE from modem");
                }
            }
#endif /* PSTN_MODEM_SUPPORT */            

            /* Load all the possible expected responses (Success/Failure) for the modem deviceand compare it against the modem */
            memset (exp_response,0,size_exp_response);
            retval = SHIM_GetExpectedDialResponse(modemIndex,exp_response,nb_exp_response);
            if (retval != OK)
            {
                MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"Critical error. Buffer allocated is not enough. Check nb_exp_response");
                retval = NOT_OK;
                break;
            }

            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"Waiting for the connection status from modem");
            memset(AT_Cmd_Res,0,AT_CMD_RESPONSE_LEN);
            respSize = AT_CMD_RESPONSE_LEN;

            if (SHIM_getModemResponse(modemIndex, exp_response,(unsigned char *) AT_Cmd_Res,&respSize,-1) != OK)
            {
                MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"Failed to read any response from the modem. Critical driver error. Posting Modem fault to Core");
                
                /* Post Modem Fault to core */
                SHIM_ModemPostStatusToCore (modemIndex, MODEM_FAULT,MODEM_ON_HOOK,
                                            INVALID_SPEED,INVALID_ERROR_CORRECTION,
                                            INVALID_DATA_COMPRESSION);
                retval = NOT_OK;
                break;          
            }
            
            /* Perform the response match and post the necessary information to CORE */            
            retval = SHIM_CompareModemResponse(modemIndex,AT_Cmd_Res,&connect_status);
            if (retval != OK)
            {
                MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,
                    "Failed to read the expected response. Error in modem.cfg or Drivers failed to notify. Posting Modem fault to Core");
                /* Post Modem Fault to core */
                SHIM_ModemPostStatusToCore (modemIndex, MODEM_FAULT,MODEM_ON_HOOK,
                                            INVALID_SPEED,INVALID_ERROR_CORRECTION,
                                            INVALID_DATA_COMPRESSION);
                retval = NOT_OK;
                break;          
            }
            
            /* Check if connect msg is received */
            if(connect_status == CONNECTED)
            {
                MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"Call is connected");
                retval = OK;
            }
            else
            {
                /* Connection failed . Post the appropriate event to core */
                MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"Modem is not connected. Posting the event %d to Core",connect_status);

                SHIM_ModemPostStatusToCore (modemIndex, connect_status,MODEM_ON_HOOK,
                                            INVALID_SPEED,INVALID_ERROR_CORRECTION,
                                            INVALID_DATA_COMPRESSION);
                retval = NOT_OK;
                break;
            }

            /* Callback is connected now. SO go on finding the other connection parameters */
            /* Once call is connected make sure that the retval is OK */
            /* Check if the data received already has the speeds */
            retval = SHIM_CompareSpeeds(modemIndex,AT_Cmd_Res,&connect_speed);

            if (retval == OK)
            {
                MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"Speed : %d",connect_speed);
            }
            else
            {
                /* Load the default speed */
                connect_speed = modemStatus [modemIndex].default_speed;

                /* The speed is not yet read from the modem */
                /* Load all the possible speeds for the modem device */
                memset (exp_response,0,size_exp_response);
                retval = SHIM_GetExpectedSpeed(modemIndex,exp_response,nb_exp_response);
                if (retval != OK)
                {
                    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_LOW,"Critical error. Buffer allocated is not enough. Check nb_exp_response");
                }
                else
                {
                    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_LOW,"Waiting for the connection status from modem");

                    remaining_buffer = sizeof (AT_Cmd_Res) - respSize;
                    if (SHIM_getModemResponse(modemIndex, exp_response,(unsigned char *)&AT_Cmd_Res[respSize],
                                             &remaining_buffer,POLL_PERIOD_FOR_CONNECTION_SPEED) == OK)
                    {
                        /* Do not break the loop, as these are minor failures */
                        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_LOW,"Failed to read any response from the modem. Using default speed : %d",connect_speed);
                    }
                    else
                    {
                        /* Now the AT_Cmd_Res buffer would have got more data, so its length would be */ 
                        respSize = respSize + remaining_buffer;
                        
                        /* error check need not be performed as we will not be retrying */
                        if (SHIM_CompareSpeeds(modemIndex,AT_Cmd_Res,&connect_speed) == NOT_OK)
                        {
                            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_LOW,"The speeds did not match. Using default speed : %d",connect_speed);
                        }
                        else
                        {
                            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_LOW," Connection speed : %d",connect_speed);
                        }

                    }
                }
            }

            /* Check if the error correction is already available */
            retval = SHIM_CompareEC(modemIndex,AT_Cmd_Res,&ec_mode);

            if (retval == OK)
            {
                MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_LOW,"Error Correction : %d",ec_mode);
            }
            else
            {
                /* Load the default ec mode */
                ec_mode = modemStatus [modemIndex].default_ec_mode;

                /* The EC is not read */
                /* Load all the possible error correction  for the modem device */
                memset (exp_response,0,size_exp_response);
                retval = SHIM_GetExpectedEC(modemIndex,exp_response,nb_exp_response);
                if (retval != OK)
                {
                    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_LOW,"Critical error. Buffer allocated is not enough. Check nb_exp_response");
                }
                else
                {
                    remaining_buffer = sizeof (AT_Cmd_Res) - respSize;
                    
                    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_LOW,"Waiting for the Error Correction , Left over buffer space : %d",remaining_buffer);
                    
                    if (SHIM_getModemResponse(modemIndex, 
                                        exp_response,
                                        (unsigned char *) &AT_Cmd_Res[respSize],
                                        &remaining_buffer,
                                        POLL_PERIOD_FOR_ERROR_CORRECTION) == OK)
                    {
                        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_LOW,"Failed to read any response from the modem. Using default error correction : %d",ec_mode);
                    }
                    else
                    {
                        /* Now the AT_Cmd_Res buffer would have got more data, so its length would be */ 
                        respSize = respSize + remaining_buffer;
                        
                        /* error check need not be performed as we will not be retrying */
                        if (SHIM_CompareEC(modemIndex,AT_Cmd_Res,&ec_mode) == NOT_OK)
                        {
                            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_LOW,"The error correction did not match. Using default error correction : %d",ec_mode);
                        }
                        else
                        {
                            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_LOW," Error Correction : %d",ec_mode);
                        }
                    }
                }
            }

            /* Check if data compression is already read */
            retval = SHIM_CompareDC(modemIndex,AT_Cmd_Res,&dc_mode);

            if (retval == OK)
            {
                MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_LOW,"Data Compression : %d",dc_mode);
            }
            else
            {
                /* Load the default dc mode */
                dc_mode = modemStatus [modemIndex].default_dc_mode;

                /* The speed is not read */
                /* Load all the possible data compression for the modem device */
                memset (exp_response,0,size_exp_response);
                retval = SHIM_GetExpectedDC(modemIndex,exp_response,nb_exp_response);
                if (retval != OK)
                {
                    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_LOW,"Critical error. Buffer allocated is not enough. Check nb_exp_response");
                }
                else
                {
                    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_LOW,"Waiting for the data compression");

                    remaining_buffer = sizeof (AT_Cmd_Res) - respSize;

                    if (SHIM_getModemResponse(modemIndex, exp_response,(unsigned char *) &AT_Cmd_Res[respSize],
                                              &remaining_buffer,POLL_PERIOD_FOR_DATA_COMPRESSION) == OK)
                    {
                         MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_LOW,"Failed to read any response from the modem. Using default data compression : %d",dc_mode);
                    }
                    else
                    {
                        /* Now the AT_Cmd_Res buffer would have got more data, so its length would be */ 
                        respSize = respSize + remaining_buffer;
                        
                        /* error check need not be performed as we will not be retrying */
                        if (SHIM_CompareDC(modemIndex,AT_Cmd_Res,&dc_mode) == NOT_OK)
                        {
                            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_LOW,"The error correction did not match. Using default Data Compression : %d",dc_mode);
                        }
                        else
                        {
                            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_LOW," Data Compression : %d",dc_mode);
                        }
                    }
                }
            }

            /* Its anyway connected, so don't consider the errors related to connection parameters */
            retval = OK;

            /* Updated the modem state before posting to CORE */
            modemStatus[modemIndex].currentModemState = MODEM_STATE_CONNECTED_DATA_MODE;

            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"Posting CALLBACK CONNECTED to Core");
            /* TBD - find the speed, protocol and compression */
            SHIM_ModemPostStatusToCore (modemIndex, CONNECTED,MODEM_OFF_HOOK,connect_speed,ec_mode,dc_mode);
        }while (FALSE);
        
        free(exp_response);
    }

    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_INTERNAL_EXIT," exiting SHIM_dial_Number");
    return retval;
}
    

/* This function compares the modem response against the expected connection status */
/* Returns OK on succesfull match and NOT_OK if match is not found. 
   The connect_status is updated with the hdi value corresponding to the matching string */
static HDI_STATUS SHIM_CompareModemResponse(int modemindex,char *read_response, CONNECTION_STATUSES *connect_status)
{
    HDI_STATUS retval = NOT_OK;
    
    retval = SHIM_CompareCDIResponse(modemStatus[modemindex].hdi_cdi_status_map,
                                    MAX_NB_HDI_CONNECTION_STATUS,
                                    read_response,(uint32_t *)connect_status,
                                    modemStatus[modemindex].wild_char);
    
    if (retval == NOT_OK)
    {
        *connect_status = MODEM_FAULT;
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH," Response not found. Assuming MODEM_FAULT. Status : %d",*connect_status);
    }
    else
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH," Status : %d",*connect_status);
    }
    return retval;
}


/* This function compares the modem response against the expected speeds */
/* Returns OK on succesfull match and NOT_OK if match is not found. 
   The connect_speed is updated with the hdi value corresponding to the matching string */

static HDI_STATUS SHIM_CompareSpeeds(int modemindex,char *read_response, CONNECTION_SPEEDS *connect_speed)
{
    HDI_STATUS retval = NOT_OK;
            
    retval = SHIM_CompareCDIResponse(modemStatus[modemindex].hdi_cdi_speed_map,
                                    MAX_NB_HDI_SPEED,
                                    read_response,connect_speed,
                                    modemStatus[modemindex].wild_char);

    if (retval == NOT_OK)
    {
        *connect_speed = modemStatus[modemindex].default_speed;
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH," Using default Speed : %d",*connect_speed);
    }
    else
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH," Speed : %d",*connect_speed);
    }
    
    return retval;
}


/* This function compares the modem response against the expected error correction mode string */
/* Returns OK on succesfull match and NOT_OK if match is not found. 
   The ec_mode is updated with the hdi value corresponding to the matching string */
static HDI_STATUS SHIM_CompareEC(int modemindex,char *read_response, ERROR_CORRECTION_MODES *ec_mode)
{
    HDI_STATUS retval = NOT_OK;

    retval = SHIM_CompareCDIResponse(modemStatus[modemindex].hdi_cdi_ec_map,
                                    MAX_NB_HDI_ERROR_CORRECTION,
                                    read_response,ec_mode,
                                    modemStatus[modemindex].wild_char);
    
    if (retval == NOT_OK)
    {
        *ec_mode = modemStatus[modemindex].default_ec_mode;
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH," Using default error correction mode : %d",*ec_mode);
    }
    else
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH," error correction mode : %d",*ec_mode);
    }
    return retval;
}

/* This function compares the modem response against the expected data compression mode string */
/* Returns OK on succesfull match and NOT_OK if match is not found. 
   The dc_mode is updated with the hdi value corresponding to the matching string */
static HDI_STATUS SHIM_CompareDC(int modemindex,char *read_response, DATA_COMPRESSION_MODES *dc_mode)
{
    HDI_STATUS retval = NOT_OK;
    
    retval = SHIM_CompareCDIResponse(modemStatus[modemindex].hdi_cdi_dc_map,
                                    MAX_NB_HDI_DATA_COMPRESSION,
                                    read_response,dc_mode,modemStatus[modemindex].wild_char);
            
    if (retval == NOT_OK)
    {
        *dc_mode = modemStatus[modemindex].default_dc_mode;
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH," Using default data compression mode : %d",*dc_mode);
    }
    else
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH," data compression mode : %d",*dc_mode);
    }
    
    return retval;
}

/* This function updates the read_response with the expected dial responses */
static HDI_STATUS SHIM_GetExpectedDialResponse(int modemindex,EXPECTED_RESPONSE *read_response,int nb_responses)
{
    HDI_STATUS retval = OK;
        
    retval = SHIM_ReadCDIResponse(modemStatus[modemindex].hdi_cdi_status_map,
                                    MAX_NB_HDI_CONNECTION_STATUS,
                                    read_response,nb_responses);
    

    return retval;
}

/* This function updates the read_response with the expected speeds */
static HDI_STATUS SHIM_GetExpectedSpeed(int modemindex,EXPECTED_RESPONSE *read_response,int nb_responses)
{
    HDI_STATUS retval = OK;
        
    retval = SHIM_ReadCDIResponse(modemStatus[modemindex].hdi_cdi_speed_map,
                                    MAX_NB_HDI_SPEED,
                                    read_response,nb_responses);

    return retval;
}

/* This function updates the read_response with the expected error correction strings */
static HDI_STATUS SHIM_GetExpectedEC(int modemindex,EXPECTED_RESPONSE *read_response,int nb_responses)
{
    HDI_STATUS retval = OK;
        
    retval = SHIM_ReadCDIResponse(modemStatus[modemindex].hdi_cdi_ec_map,
                                    MAX_NB_HDI_ERROR_CORRECTION,
                                    read_response,nb_responses);

    return retval;
}

/* This function updates the read_response with the expected data compression strings */
static HDI_STATUS SHIM_GetExpectedDC(int modemindex,EXPECTED_RESPONSE *read_response,int nb_responses)
{
    HDI_STATUS retval = OK;
    
    retval = SHIM_ReadCDIResponse(modemStatus[modemindex].hdi_cdi_dc_map,
                                    MAX_NB_HDI_DATA_COMPRESSION,
                                    read_response,nb_responses);
        
    return retval;
}

/* This function sends the custom modem configuration commands */
static HDI_STATUS SHIM_ModemCustomConfiguration (int modemIndex)
{
    uint32_t idx =0;
    HDI_STATUS retval = OK;
    while ((idx < MAX_NB_CUSTOM_INIT) && (strlen (modemStatus[modemIndex].modem_custom_init_cmd[idx])))
    {
        retval = SHIM_sendATCommand (modemIndex,modemStatus[modemIndex].modem_custom_init_cmd[idx],NO_COMMAND_PARAM,EXP_OK_RESP,EXP_ERROR_RESP,TRUE);       
        if (retval == OK)
        {
            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"Modem custom init Parameters are set succesfully");
        }
        else
        {
            MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"Failed to set the modem custom init parameters");
            retval = NOT_OK;
        }
        idx++;
    }
    return retval;
}
 
/* This function checks the token string and returns a token integer */
static void SHIM_CheckModemToken (const char *str, MODEM_TOKEN *token)
{
    uint32_t idx=0;
    
    *token = MODEM_INVALID_TOKEN;
    for (idx=0;idx<MAX_TOKENS;idx++)
    {
        if (strstr (str,hdi_modem_token[idx].token_str) != NULL)
        {
            *token = idx;
            break;
        }
    }
    return;
}

/* This function adds the HDI-CDI mapping for connection status to the mapping table */
static void SHIM_ModemMapHdiCdiStatus (int modemindex,const char *token_str, const char *cmd_str)
{
    int idx = 0;
    
    while (idx < MAX_NB_HDI_CONNECTION_STATUS)
    {
        if (strcmp(hdi_status_str[idx].status_str,token_str) != 0)
        {
            
        }
        /* If the string compare matches */
        else
        {

            if (modemStatus[modemindex].hdi_cdi_status_map[idx].nb_cdi_response == 0)
            {
                modemStatus[modemindex].hdi_cdi_status_map[idx].cdi_response = NULL;
            }
            if (SHIM_AddCDIResponse(&modemStatus[modemindex].hdi_cdi_status_map[idx].cdi_response,cmd_str) != OK)
            {
                return;
            }

            strcpy(modemStatus[modemindex].hdi_cdi_status_map[idx].hdi_string,token_str);

            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"HDI Status: [%s] = [%s]",
                      modemStatus[modemindex].hdi_cdi_status_map[idx].hdi_string,
                      modemStatus[modemindex].hdi_cdi_status_map[idx].cdi_response->cdi_string);
            
            modemStatus[modemindex].hdi_cdi_status_map[idx].nb_cdi_response++;
            modemStatus[modemindex].hdi_cdi_status_map[idx].hdi_value = hdi_status_str[idx].status_value;
            break;
        }
        idx++;
    }       
    if (idx == MAX_NB_HDI_CONNECTION_STATUS)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"The Read string does not match any  hdi statuses , %s",token_str);
    }
}

/* This function adds the HDI-CDI mapping for connection speeds to the mapping table */
static void SHIM_ModemMapHdiCdiSpeed (int modemindex,const char *token_str, const char *cmd_str)
{
    int idx = 0;

    while (idx < MAX_NB_HDI_SPEED)
    {
        if (strcmp(hd_speed_str[idx].speed_str,token_str) != 0)
        {
            
        }
        else
        {
            if (modemStatus[modemindex].hdi_cdi_speed_map[idx].nb_cdi_response == 0)
            {
                modemStatus[modemindex].hdi_cdi_speed_map[idx].cdi_response = NULL;
            }
            if (SHIM_AddCDIResponse(&modemStatus[modemindex].hdi_cdi_speed_map[idx].cdi_response,cmd_str) != OK)
            {
                return;
            }
            
            strcpy(modemStatus[modemindex].hdi_cdi_speed_map[idx].hdi_string,token_str);

            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," HDI Speed  [%s] = %s",
                modemStatus[modemindex].hdi_cdi_speed_map[idx].hdi_string,
                modemStatus[modemindex].hdi_cdi_speed_map[idx].cdi_response->cdi_string);
            
            modemStatus[modemindex].hdi_cdi_speed_map[idx].nb_cdi_response++;
            modemStatus[modemindex].hdi_cdi_speed_map[idx].hdi_value = hd_speed_str[idx].speed;
            break;
        }
        idx++;
    }       
    if (idx == MAX_NB_HDI_SPEED)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"The Read string does not match any  hdi speeds , %s",token_str);
    }
}

/* This function adds the HDI-CDI mapping for data compression to the mapping table */
static void SHIM_ModemMapHdiCdiDC (int modemindex,const char *token_str, const char *cmd_str)
{
    int idx = 0;

    while (idx < MAX_NB_HDI_DATA_COMPRESSION)
    {
        if (strcmp(hdi_compresson_str[idx].data_compression_str,token_str) !=0 )
        {
            
        }
        else
        {
            if (modemStatus[modemindex].hdi_cdi_dc_map[idx].nb_cdi_response == 0)
            {
                modemStatus[modemindex].hdi_cdi_dc_map[idx].cdi_response = NULL;
            }
            
            if (SHIM_AddCDIResponse(&modemStatus[modemindex].hdi_cdi_dc_map[idx].cdi_response,cmd_str) != OK)
            {
                return;
            }
            strcpy(modemStatus[modemindex].hdi_cdi_dc_map[idx].hdi_string,token_str);
            
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"HDI Data Compression [%s] = %s",
                    modemStatus[modemindex].hdi_cdi_dc_map[idx].hdi_string,
                    modemStatus[modemindex].hdi_cdi_dc_map[idx].cdi_response->cdi_string);
            modemStatus[modemindex].hdi_cdi_dc_map[idx].nb_cdi_response++;
            modemStatus[modemindex].hdi_cdi_dc_map[idx].hdi_value = hdi_compresson_str[idx].dc_mode;
            break;
        }
        idx++;
    }       
    if (idx == MAX_NB_HDI_DATA_COMPRESSION)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"The Read string does not match any  hdi compression mode , %s",token_str);
    }
}

/* This function adds the HDI-CDI mapping for error correction to the mapping table */
static void SHIM_ModemMapHdiCdiEC (int modemindex,const char *token_str, const char *cmd_str)
{
    int idx = 0;
    
    while (idx < MAX_NB_HDI_ERROR_CORRECTION)
    {
        if (strcmp(hdi_error_correcton_str[idx].error_correction_str,token_str) != 0)
        {
            
        }
        else
        {

            if (modemStatus[modemindex].hdi_cdi_ec_map[idx].nb_cdi_response == 0)
            {
                modemStatus[modemindex].hdi_cdi_ec_map[idx].cdi_response = NULL;
            }
            if (SHIM_AddCDIResponse(&modemStatus[modemindex].hdi_cdi_ec_map[idx].cdi_response,cmd_str) != OK)
            {
                return;
            }
                
            strcpy(modemStatus[modemindex].hdi_cdi_ec_map[idx].hdi_string,token_str);
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," HDI Error Correction [%s] = %s",
                modemStatus[modemindex].hdi_cdi_ec_map[idx].hdi_string,
                modemStatus[modemindex].hdi_cdi_ec_map[idx].cdi_response->cdi_string);
            
            modemStatus[modemindex].hdi_cdi_ec_map[idx].nb_cdi_response++;
            modemStatus[modemindex].hdi_cdi_ec_map[idx].hdi_value = hdi_compresson_str[idx].dc_mode;
            break;
        }
        idx++;
    }       
    if (idx == MAX_NB_HDI_ERROR_CORRECTION)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"The Read string does not match any  hdi compression mode , %s",token_str);
    }
}

/* This function adds the custom init commands to the modem structure */
static void SHIM_ModemReadCustomInitCmds (int modemindex,const char *cmd_str)
{
    if (strlen(cmd_str) > MAX_CUSTOM_CMD_LENGTH)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," Critical Error, MODEM_CUSTOM_INIT defined in modem%d.cfg is too long",modemindex);
        return;
    }
    else if (modemStatus[modemindex].cust_cmd_count >= MAX_NB_CUSTOM_INIT)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," Critical Error, the number of MODEM_CUSTOM_INIT defined in modem%d.cfg is more.",modemindex);
        return;
    }
    else
    {
        strcpy(modemStatus[modemindex].modem_custom_init_cmd[modemStatus[modemindex].cust_cmd_count],cmd_str);
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"MODEM_CUSTOM_INIT : %s",
    modemStatus[modemindex].modem_custom_init_cmd[modemStatus[modemindex].cust_cmd_count]);
        modemStatus[modemindex].cust_cmd_count++;
    }
    return;
}

/* This function compares the response withall the expected responses available in the mapping table */
static HDI_STATUS SHIM_CompareCDIResponse (HDI_CDI_Mapping *hdi_cdi_map, uint32_t hdi_size,
                                           char *response, uint32_t *hdi_val,char wild_char)
{
    HDI_STATUS retval = NOT_OK;
    int hdi_index = 0;

    cdi_response_t *head = NULL;
    
    for (hdi_index = 0; (retval == NOT_OK) && (hdi_index < hdi_size);hdi_index++)
    {
        head = hdi_cdi_map[hdi_index].cdi_response;
        
        while (head != NULL)
        {
            *hdi_val = 0xFF;
            
            if (SHIM_MatchString(response,head->cdi_string,wild_char) != NULL)
            {
                *hdi_val = hdi_cdi_map[hdi_index].hdi_value;
                MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"Response : %s CDI Response : %s : %d ",response,
                        head->cdi_string,*hdi_val);
                retval = OK;
                break;
            }
            head = head->next;
        }
    }

    return retval;
}


/* This function reads the CDI string from the HDI CDI mapping table and updates the expected response list*/
static HDI_STATUS SHIM_ReadCDIResponse(HDI_CDI_Mapping *hdi_cdi_map, uint32_t hdi_size,EXPECTED_RESPONSE *read_response,int nb_responses)
{
    HDI_STATUS retval = OK;
    uint32_t hdi_index = 0, idx=0;

    cdi_response_t *head = NULL;
    
    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"hdi_size : %d ",hdi_size);
    
    for (hdi_index = 0; (retval == OK) && (hdi_index < hdi_size);hdi_index++)
    {
        head = hdi_cdi_map[hdi_index].cdi_response;
        
        while (head != NULL)
        {
            if (idx < nb_responses)
            {
                strcpy(read_response[idx].response,head->cdi_string);
                read_response[idx].response_length = strlen (read_response[idx].response);

                MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"exp response CDI String: %s Len:%d ",
                          read_response[idx].response,read_response[idx].response_length);
                idx++;
            }
            else
            {
                MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"No more space left in expected response buffer");
                retval = NOT_OK;
                break;
            }
            
            head = head->next;
        }
    }
    if (idx == 0)
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"No response found ");
        return NOT_OK;
    }
    return OK;
}


/* Find the maximum number of expected responses for a given scenario.
1. Status 2. Speed 3. Data Compression 4. Error Correction */

static uint32_t SHIM_GetExpResponseBufferSize(int modemIndex)
{

    int hdi_idx;

    int max_size;

    int status_resp = 0, speed_resp=0, dc_resp =0, ec_resp =0;

    for (hdi_idx=0;hdi_idx<MAX_NB_HDI_CONNECTION_STATUS;hdi_idx++)
    {
        status_resp += modemStatus[modemIndex].hdi_cdi_status_map[hdi_idx].nb_cdi_response;
    }
    for (hdi_idx=0;hdi_idx<MAX_NB_HDI_SPEED;hdi_idx++)
    {
        speed_resp += modemStatus[modemIndex].hdi_cdi_speed_map[hdi_idx].nb_cdi_response;
    }
    for (hdi_idx=0;hdi_idx<MAX_NB_HDI_DATA_COMPRESSION;hdi_idx++)
    {
        dc_resp += modemStatus[modemIndex].hdi_cdi_dc_map[hdi_idx].nb_cdi_response;
    }
    for (hdi_idx=0;hdi_idx<MAX_NB_HDI_ERROR_CORRECTION;hdi_idx++)
    {
        ec_resp += modemStatus[modemIndex].hdi_cdi_ec_map[hdi_idx].nb_cdi_response;
    }

    max_size = (status_resp > speed_resp)? status_resp:speed_resp;

    max_size = (max_size > dc_resp)? max_size:dc_resp;

    max_size = (max_size > ec_resp)? max_size:ec_resp;

    return max_size;
}

HDI_STATUS SHIM_resetCDIResponse(int modemIndex)
{
    int idx;

    idx = 0;    
    while (idx < MAX_NB_HDI_CONNECTION_STATUS)
    {
        modemStatus[modemIndex].hdi_cdi_status_map[idx].cdi_response = NULL;
        idx++;
    }
    
    idx = 0;
    while (idx < MAX_NB_HDI_SPEED)
    {
        modemStatus[modemIndex].hdi_cdi_speed_map[idx].cdi_response = NULL;
        idx++;
    }

    idx = 0;    
    while (idx < MAX_NB_HDI_ERROR_CORRECTION)
    {
        modemStatus[modemIndex].hdi_cdi_ec_map[idx].cdi_response = NULL;
        idx++;        
    }

    idx = 0;    
    while (idx < MAX_NB_HDI_DATA_COMPRESSION)
    {
        modemStatus[modemIndex].hdi_cdi_dc_map[idx].cdi_response = NULL;
        idx++;        
    }
    return OK;
}

static HDI_STATUS SHIM_freeCDIResponse(int modemIndex)
{
    int idx = 0;
    cdi_response_t *head;
    cdi_response_t *temp;    

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"SHIM_freeCDIResponse:");    

    modemStatus[modemIndex].cust_cmd_count = 0;
    // reset hdi_cdi_status_map
    while (idx < MAX_NB_HDI_CONNECTION_STATUS)
    {
        if (!modemStatus[modemIndex].hdi_cdi_status_map[idx].cdi_response)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"hdi_cdi_status_map[]:cdi_response",idx);        
        }
        else
        {
            temp = modemStatus[modemIndex].hdi_cdi_status_map[idx].cdi_response;
            while (temp != NULL) 
            {
                head = temp;
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," hdi_cdi_status_map:%x", temp); 
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," hdi_cdi_status_map:%s", temp->cdi_string);        
                temp = head->next;
                free (head);
            }
        }
        modemStatus[modemIndex].hdi_cdi_status_map[idx].nb_cdi_response = 0;
        modemStatus[modemIndex].hdi_cdi_status_map[idx].cdi_response = NULL;
        idx++;
    }


    //reset hdi_cdi_speed_map
    idx = 0;
    while (idx < MAX_NB_HDI_SPEED)
    {
        if (!modemStatus[modemIndex].hdi_cdi_speed_map[idx].cdi_response)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"hdi_cdi_speed_map[]:cdi_response",idx);                
        }
        else
        {
            temp = modemStatus[modemIndex].hdi_cdi_speed_map[idx].cdi_response;
            while (temp != NULL) 
            {
                head = temp;
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," hdi_cdi_speed_map:%s", temp->cdi_string);        
                temp = head->next;
                free (head);
            }
        }
        modemStatus[modemIndex].hdi_cdi_speed_map[idx].nb_cdi_response = 0;
        modemStatus[modemIndex].hdi_cdi_speed_map[idx].cdi_response = NULL;
        idx++;
    }


    //reset hdi_cdi_ec_map
    idx = 0;
    while (idx < MAX_NB_HDI_ERROR_CORRECTION)
    {
        if (!modemStatus[modemIndex].hdi_cdi_ec_map[idx].cdi_response)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"hdi_cdi_ec_map[]:cdi_response",idx);                
        }
        else
        {
            temp = modemStatus[modemIndex].hdi_cdi_ec_map[idx].cdi_response;
            while (temp != NULL) 
            {
                head = temp;
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," hdi_cdi_ec_map:%s", temp->cdi_string);        
                temp = head->next;
                free (head);
            }
        }
        modemStatus[modemIndex].hdi_cdi_ec_map[idx].nb_cdi_response = 0;
        modemStatus[modemIndex].hdi_cdi_ec_map[idx].cdi_response = NULL;
        idx++;
    }

    //reset hdi_cdi_dc_map
    idx = 0;
    while (idx < MAX_NB_HDI_DATA_COMPRESSION)
    {
        if (!modemStatus[modemIndex].hdi_cdi_dc_map[idx].cdi_response)
        {
            MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"hdi_cdi_dc_map[]:cdi_response",idx);                        
        }
        else
        {
            temp = modemStatus[modemIndex].hdi_cdi_dc_map[idx].cdi_response;
            while (temp != NULL) 
            {
                head = temp;
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," hdi_cdi_dc_map:%s", temp->cdi_string);
                temp = head->next;
                free (head);
            }
        }
        modemStatus[modemIndex].hdi_cdi_dc_map[idx].nb_cdi_response = 0;
        modemStatus[modemIndex].hdi_cdi_dc_map[idx].cdi_response = NULL;
        idx++;
    }

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_EXIT,"");    
    return OK;
}

/* This function adds the CDI response to the CDI response list  */
static HDI_STATUS SHIM_AddCDIResponse(cdi_response_t **head, const char *str)
{
    cdi_response_t *node = NULL;
    uint32_t len = strlen (str);
    if (len >= MAX_RESPONSE_LENGTH)
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"The CDI response length is big , String : %s Len : %d",str,len);
    }

    node = malloc(sizeof (cdi_response_t));

    if (node == NULL)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"No MEMORY ... Malloc failed");
        return NOT_OK;
    }

    /* Copy the string */
    strcpy (node->cdi_string,str);
    node->next = *head;

    *head = node;

    return OK;
}

/* Read /NDS/config/modem0.cfg
and separate the tokens and commands and store them in the cmd_arr */
HDI_STATUS SHIM_ReadModemConfig(int modemIndex,int *cmd_count, MODEM_CLASS modemClass)
{
    FILE *fp;
    char line[AT_FILE_LINE_LEN];
    char modemCfgFileName[AT_FILE_LINE_LEN];
    MODEM_TOKEN modem_token=MODEM_INVALID_TOKEN;
    char *str;
    int cmdarr_index=0, str_index=0,cmd_flag=0,token_flag=0,line_no=1,increment_flag=0;
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"--modemIndex %d",modemIndex);

    /* Perform Opening of the modem0.cfg file to get the AT command and there token */
    memset(line,0,AT_FILE_LINE_LEN);
    memset(modemCfgFileName,0,AT_FILE_LINE_LEN);
#if defined(PSTN_MODEM_SUPPORT)
    if (modemClass == MODEM_PSTN)
    {
        sprintf(modemCfgFileName,SHIM_PSTN_MODEM_CONFIG_FILE,modemIndex);        
    }
#endif /* PSTN_MODEM_SUPPORT */

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," Trying to open %s file",modemCfgFileName);
    
    fp = fopen(modemCfgFileName,"r");
    if(fp == NULL)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," %s file open failed",modemCfgFileName, modemIndex);
        return NOT_OK;
    }

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," %s file opened successfully",modemCfgFileName, modemIndex);

    SHIM_freeCDIResponse(modemIndex);

    while(fgets(line,AT_FILE_LINE_LEN,fp))
    {
        if(*line == '[')
        {
            str=line;
            SHIM_CheckModemToken(str,&modem_token);

            while(*str)
            {
                if(*str == '[')
                {
                    str_index=0;
                    str++;
                    while((*str != ']') && (*str))
                    {
                        if(*str != ' ')    /*dont allow the spaces in tokens NEW*/
                        {
                            if((cmdarr_index < AT_CMD_LIST_LEN) && (str_index < AT_CMD_STR_LEN))
                                modemStatus[modemIndex].AT_CMD_List[cmdarr_index].token[str_index++]=*str;
                            else
                                break;         /*insuff array sizes*/
                        }
                        str++;
                    }
                    if(*str == '\0')
                    {
                        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"not able to find the end indicator token ] at line %d",line_no);
                        break;     /*end of string is reached without ']'*/
                    }
                    if((cmdarr_index < AT_CMD_LIST_LEN) && (str_index < AT_CMD_STR_LEN))
                    {
                        modemStatus[modemIndex].AT_CMD_List[cmdarr_index].token[str_index]= '\0';
                        token_flag=1;
                    }
                    else if (cmdarr_index >= AT_CMD_LIST_LEN)
                    {
                        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," Insufficient sizes AT_CMD_LIST_LEN");
                        fclose(fp);
                        return NOT_OK;
                    }
                    else if (str_index >= AT_CMD_STR_LEN)
                    {
                        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," Insufficient sizes AT_CMD_STR_LEN");
                        fclose(fp);
                        return NOT_OK;
                    }
                }  //endif ']'
                else if(*str == '"')
                {
                    str_index=0;
                    str++;
                    while( (*str != '"') && (*str))
                    {
                        /* Allow spaces in between the cmds. (like NO CARRIER)  But Avoid leading or trailing spaces */
                        if((cmdarr_index < AT_CMD_LIST_LEN) && (str_index < AT_CMD_STR_LEN))
                        {
                            if (*str == '\\' && *(str+1) == 'r' ) 
                            {
                                modemStatus[modemIndex].AT_CMD_List[cmdarr_index].cmd[str_index++] = '\r';
                                str++;
                            }
                            else if (*str == '\\' && *(str+1) == 'n' ) 
                            {
                                modemStatus[modemIndex].AT_CMD_List[cmdarr_index].cmd[str_index++] = '\n';
                                str++;
                            }
                            else
                            {
                                modemStatus[modemIndex].AT_CMD_List[cmdarr_index].cmd[str_index++]=*str;
                            }
                        }
                        else
                        {
                            break;
                        }
                        str++;
                    }
                    if(*str == '\0')
                    {
                        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"not able to find the end indicator token \" at line %d",line_no);
                        break;     /*end of string is reached without '" '*/
                    }
                    if((cmdarr_index < AT_CMD_LIST_LEN) && (str_index < AT_CMD_STR_LEN))
                    {
                        modemStatus[modemIndex].AT_CMD_List[cmdarr_index].cmd[str_index]= '\0';
                        cmd_flag=1;
                        break;       //dont process other chars
                    }
                    else
                    {
                        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Insufficient sizes ARR_LEN,STR_LEN ");
                        fclose(fp);
                        return NOT_OK;
                    }
                }
                str++;
            }//end of while1
            increment_flag=1;
            if((token_flag == 1) && (*modemStatus[modemIndex].AT_CMD_List[cmdarr_index].token == '\0') )
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," No token enclosed in [] at line %d",line_no);
                increment_flag=0;      //No token in[]
            }
            else if(token_flag == 0)
            {
                increment_flag=0;         //no end ]
            }

            if( (cmd_flag ==1) && (*modemStatus[modemIndex].AT_CMD_List[cmdarr_index].cmd == '\0'))
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," No command enclosed in \"\" at line %d",line_no);
                /* We will not store anything because there is no command string. */
                strcpy(modemStatus[modemIndex].AT_CMD_List[cmdarr_index].cmd,"");               //No  cmd in ""
            }
            else if(cmd_flag == 0)
            {
                /* We will not store anything because there is no command string. */
                strcpy(modemStatus[modemIndex].AT_CMD_List[cmdarr_index].cmd,"");         //no end "
            }

            if (modem_token != MODEM_INVALID_TOKEN)
            {
                increment_flag=0;         // Its a HDI CONNECTION Status string, so it has to be copied to seperate data struct
                switch (modem_token)
                {
                    case MODEM_STATUS_TOKEN:
                        SHIM_ModemMapHdiCdiStatus (modemIndex,
                                                   modemStatus[modemIndex].AT_CMD_List[cmdarr_index].token,
                                                   modemStatus[modemIndex].AT_CMD_List[cmdarr_index].cmd);
                        break;
                    case MODEM_SPEED_TOKEN:
                        SHIM_ModemMapHdiCdiSpeed (modemIndex,
                                                   modemStatus[modemIndex].AT_CMD_List[cmdarr_index].token,
                                                   modemStatus[modemIndex].AT_CMD_List[cmdarr_index].cmd);
                        break;
                    case MODEM_DATA_COMPRESSION:
                        SHIM_ModemMapHdiCdiDC (modemIndex,
                                               modemStatus[modemIndex].AT_CMD_List[cmdarr_index].token,
                                               modemStatus[modemIndex].AT_CMD_List[cmdarr_index].cmd);
                        break;
                    case MODEM_ERROR_CORRECTION:
                        SHIM_ModemMapHdiCdiEC (modemIndex,
                                               modemStatus[modemIndex].AT_CMD_List[cmdarr_index].token,
                                               modemStatus[modemIndex].AT_CMD_List[cmdarr_index].cmd);
                        break;
                    case MODEM_CUSTOM_INIT:
                        SHIM_ModemReadCustomInitCmds (modemIndex,modemStatus[modemIndex].AT_CMD_List[cmdarr_index].cmd);
                        break;
                    default:
                        break;
                }
                
            }
            
            if(increment_flag)
                cmdarr_index++;

            token_flag=cmd_flag=0;
        }//end if == '['
        line_no++;  //line no in the file
    }//end of while 2
    /* Update this in the last since it will be incremented only when there is a new string. */
    *cmd_count = cmdarr_index;

    /*for testing*/
    fclose(fp);

    for(str_index=0; str_index<*cmd_count; str_index++)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"%d %s = %s ",str_index,modemStatus[modemIndex].AT_CMD_List[str_index].token,modemStatus[modemIndex].AT_CMD_List[str_index].cmd);
    }
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_EXIT,"exiting");

    return OK;
}


/* Read /NDS/config/usbmodem%d.cfg
and separate the tokens and commands and store them in the cmd_arr */
HDI_STATUS SHIM_ReadUsbModemConfig(USHORT configFileIndex,int *cmd_count, MODEM_CLASS modemClass)
{
    FILE *fp;
    char line[AT_FILE_LINE_LEN];
    char modemCfgFileName[AT_FILE_LINE_LEN];
    MODEM_TOKEN modem_token=MODEM_INVALID_TOKEN;
    char *str;
    int cmdarr_index=0, str_index=0,cmd_flag=0,token_flag=0,line_no=1,increment_flag=0;
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"--modemIndex %d",MODEM_INDEX);

    /* Perform Opening of the modem0.cfg file to get the AT command and there token */
    memset(line,0,AT_FILE_LINE_LEN);
    memset(modemCfgFileName,0,AT_FILE_LINE_LEN);
    
    if (modemClass == MODEM_USB)
    {
        sprintf(modemCfgFileName,"%s%d.cfg", SHIM_CONFIG_USB_MODEM_CONFIG_FILE,configFileIndex);
    }

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," Trying to open %s file",modemCfgFileName);
    
    fp = fopen(modemCfgFileName,"r");
    if(fp == NULL)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," %s file open failed",modemCfgFileName);
        return NOT_OK;
    }

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH," %s file opened successfully",modemCfgFileName);

    SHIM_freeCDIResponse(configFileIndex);
    while(fgets(line,AT_FILE_LINE_LEN,fp))
    {
        if(*line == '[')
        {
            str=line;
            SHIM_CheckModemToken(str,&modem_token);

            while(*str)
            {
                if(*str == '[')
                {
                    str_index=0;
                    str++;
                    while((*str != ']') && (*str))
                    {
                        if(*str != ' ')    /*dont allow the spaces in tokens NEW*/
                        {
                            if((cmdarr_index < AT_CMD_LIST_LEN) && (str_index < AT_CMD_STR_LEN))
                                modemStatus[MODEM_INDEX].AT_CMD_List[cmdarr_index].token[str_index++]=*str;
                            else
                                break;         /*insuff array sizes*/
                        }
                        str++;
                    }
                    if(*str == '\0')
                    {
                        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"not able to find the end indicator token ] at line %d",line_no);
                        break;     /*end of string is reached without ']'*/
                    }
                    if((cmdarr_index < AT_CMD_LIST_LEN) && (str_index < AT_CMD_STR_LEN))
                    {
                        modemStatus[MODEM_INDEX].AT_CMD_List[cmdarr_index].token[str_index]= '\0';
                        token_flag=1;
                    }
                    else if (cmdarr_index >= AT_CMD_LIST_LEN)
                    {
                        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," Insufficient sizes AT_CMD_LIST_LEN");
                        fclose(fp);
                        return NOT_OK;
                    }
                    else if (str_index >= AT_CMD_STR_LEN)
                    {
                        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," Insufficient sizes AT_CMD_STR_LEN");
                        fclose(fp);
                        return NOT_OK;
                    }
                }  //endif ']'
                else if(*str == '"')
                {
                    str_index=0;
                    str++;
                    while( (*str != '"') && (*str))
                    {
                        /* Allow spaces in between the cmds. (like NO CARRIER)  But Avoid leading or trailing spaces */
                        if((cmdarr_index < AT_CMD_LIST_LEN) && (str_index < AT_CMD_STR_LEN))
                        {
                            if (*str == '\\' && *(str+1) == 'r' ) 
                            {
                                modemStatus[MODEM_INDEX].AT_CMD_List[cmdarr_index].cmd[str_index++] = '\r';
                                str++;
                            }
                            else if (*str == '\\' && *(str+1) == 'n' ) 
                            {
                                modemStatus[MODEM_INDEX].AT_CMD_List[cmdarr_index].cmd[str_index++] = '\n';
                                str++;
                            }
                            else if (*str == '\\' && *(str+1) == '"' )
                            {
                                modemStatus[MODEM_INDEX].AT_CMD_List[cmdarr_index].cmd[str_index++] = '\"';
                                str++;
                            }
                            else
                            {
                                modemStatus[MODEM_INDEX].AT_CMD_List[cmdarr_index].cmd[str_index++]=*str;
                            }
                        }
                        else
                        {
                            break;
                        }
                        str++;
                    }
                    if(*str == '\0')
                    {
                        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"not able to find the end indicator token \" at line %d",line_no);
                        break;     /*end of string is reached without '" '*/
                    }
                    if((cmdarr_index < AT_CMD_LIST_LEN) && (str_index < AT_CMD_STR_LEN))
                    {
                        modemStatus[MODEM_INDEX].AT_CMD_List[cmdarr_index].cmd[str_index]= '\0';
                        cmd_flag=1;
                        break;       //dont process other chars
                    }
                    else
                    {
                        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Insufficient sizes ARR_LEN,STR_LEN ");
                        fclose(fp);
                        return NOT_OK;
                    }
                }
                str++;
            }//end of while1
            increment_flag=1;
            if((token_flag == 1) && (*modemStatus[MODEM_INDEX].AT_CMD_List[cmdarr_index].token == '\0') )
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," No token enclosed in [] at line %d",line_no);
                increment_flag=0;      //No token in[]
            }
            else if(token_flag == 0)
            {
                increment_flag=0;         //no end ]
            }

            if( (cmd_flag ==1) && (*modemStatus[MODEM_INDEX].AT_CMD_List[cmdarr_index].cmd == '\0'))
            {
                MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," No command enclosed in \"\" at line %d",line_no);
                /* We will not store anything because there is no command string. */
                strcpy(modemStatus[MODEM_INDEX].AT_CMD_List[cmdarr_index].cmd,"");               //No  cmd in ""
            }
            else if(cmd_flag == 0)
            {
                /* We will not store anything because there is no command string. */
                strcpy(modemStatus[MODEM_INDEX].AT_CMD_List[cmdarr_index].cmd,"");         //no end "
            }

            if (modem_token != MODEM_INVALID_TOKEN)
            {
                increment_flag=0;         // Its a HDI CONNECTION Status string, so it has to be copied to seperate data struct
                switch (modem_token)
                {
                    case MODEM_STATUS_TOKEN:
                        SHIM_ModemMapHdiCdiStatus (MODEM_INDEX,
                                                   modemStatus[MODEM_INDEX].AT_CMD_List[cmdarr_index].token,
                                                   modemStatus[MODEM_INDEX].AT_CMD_List[cmdarr_index].cmd);
                        break;
                    case MODEM_SPEED_TOKEN:
                        SHIM_ModemMapHdiCdiSpeed (MODEM_INDEX,
                                                   modemStatus[MODEM_INDEX].AT_CMD_List[cmdarr_index].token,
                                                   modemStatus[MODEM_INDEX].AT_CMD_List[cmdarr_index].cmd);
                        break;
                    case MODEM_DATA_COMPRESSION:
                        SHIM_ModemMapHdiCdiDC (MODEM_INDEX,
                                               modemStatus[MODEM_INDEX].AT_CMD_List[cmdarr_index].token,
                                               modemStatus[MODEM_INDEX].AT_CMD_List[cmdarr_index].cmd);
                        break;
                    case MODEM_ERROR_CORRECTION:
                        SHIM_ModemMapHdiCdiEC (MODEM_INDEX,
                                               modemStatus[MODEM_INDEX].AT_CMD_List[cmdarr_index].token,
                                               modemStatus[MODEM_INDEX].AT_CMD_List[cmdarr_index].cmd);
                        break;
                    case MODEM_CUSTOM_INIT:
                        SHIM_ModemReadCustomInitCmds (MODEM_INDEX,modemStatus[MODEM_INDEX].AT_CMD_List[cmdarr_index].cmd);
                        break;
                    default:
                        break;
                }
                
            }
            
            if(increment_flag)
                cmdarr_index++;

            token_flag=cmd_flag=0;
        }//end if == '['
        line_no++;  //line no in the file
    }//end of while 2
    /* Update this in the last since it will be incremented only when there is a new string. */
    *cmd_count = cmdarr_index;

    /*for testing*/
    fclose(fp);

    for(str_index=0; str_index<*cmd_count; str_index++)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"%d %s = %s ",
            str_index,modemStatus[MODEM_INDEX].AT_CMD_List[str_index].token,modemStatus[MODEM_INDEX].AT_CMD_List[str_index].cmd);
    }
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_EXIT,"exiting");

    return OK;
}



/* wrapper funtion for getting modem config options */
HDI_STATUS SHIM_getModemConfigParam(int modemIndex,char *parameter, char *option)
{
    return SHIM_getAT_Command(modemIndex, parameter, option);
}

/* This function will return the AT command from the list which is read from
    the file and updated in internal data structure. */
static HDI_STATUS SHIM_getAT_Command(int modemIndex,char *AT_Token,char *AT_Cmd_Str)
{
    HDI_STATUS retVal = NOT_OK;
    int arrayIndex=0;

    /* Search through the array and find the matching command token and return the actual
        command string.*/
    for(arrayIndex=0;arrayIndex<modemStatus[modemIndex].modemCfgListSize;arrayIndex++)
    {
        /* Check whether requesting AT command token is present in the list. */
#if defined(SHIM_USB_MODEM_SUPPORT) /* todo : this condition can be avoided in caller */
        if (AT_Token == NULL)
        {
            MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_DEBUG_LOW,"[AT_Token] = NULL");            
            retVal = OK;  
        }        
        else 
#endif
        if(strcmp(modemStatus[modemIndex].AT_CMD_List[arrayIndex].token,AT_Token) == 0)
        {
            if(strcmp(modemStatus[modemIndex].AT_CMD_List[arrayIndex].cmd,"")!=0)
            {
                strcpy(AT_Cmd_Str,modemStatus[modemIndex].AT_CMD_List[arrayIndex].cmd);
                MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_DEBUG_LOW,"[%s] = %s",AT_Token,AT_Cmd_Str);
                retVal = OK;
            }
            else
            {
                MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_ERROR," AT command string is NULL Contact Manufacturer....!");
            }
            break;
        }
    }
    if(retVal == NOT_OK)
    {
        MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_ERROR,"Could not find AT Command Token %s",AT_Token);
    }

    return retVal;
}

#ifdef PSTN_MODEM_SUPPORT
/* Please make sure that the grouped_string is cleared for the first time */
/* This function groups the AT commands and outputs the same  */
HDI_STATUS SHIM_GroupATCommands (int modemIndex,char *at_cmd_token,int value, char *grouped_string,int group_len)
{
    char at_cmd_Str[AT_CMD_STR_LEN];
    char at_cmd_Str_fmt[AT_CMD_STR_LEN];
    HDI_STATUS retval = OK;
    
    if(SHIM_getAT_Command(modemIndex,at_cmd_token, at_cmd_Str_fmt)!=OK )
    {
        MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_ERROR,"Not able to get AT Command String %s from modem.cfg file..........!",at_cmd_token);
        return OK;/* This is an Hack just if this command is not supported it will continue with next operation */
    }

    /* This means Add AT to the string */
    if (*grouped_string  == '\0')
    {
        strcpy(grouped_string,AT_CMD_PREFIX);
    }
    
    /* Since there is some value this needs to be added into the string. */
    if(value > NO_COMMAND_PARAM)
    {
        sprintf(at_cmd_Str,at_cmd_Str_fmt,value);
    }
    else
    {
        strcpy(at_cmd_Str,at_cmd_Str_fmt);
    }
    
    if (strlen (grouped_string) + strlen (at_cmd_Str) >= group_len)
    {
        MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_ERROR,"Group string buffer is not big enough : %s",at_cmd_token);
        retval = NOT_OK;
    }
    else
    {
        strcat(grouped_string,&at_cmd_Str[strlen(AT_CMD_PREFIX)]);
        retval = OK;
    }

    SHIM_printdata((unsigned char *)grouped_string,strlen (grouped_string));
    
    return retval;
}
#endif /* PSTN_MODEM_SUPPORT */

/* This function sends the AT command, waits for the response, analyses the success/failure of the AT command sent  */
HDI_STATUS SHIM_sendATCommand(int modemIndex,char *AT_CMD_Token,int value,char *success_response, char *error_response,BOOLEAN at_cmd_is_framed)
{
    HDI_STATUS retVal = NOT_OK;
    int rval=0;
    char AT_Command_Str[AT_CMD_STR_LEN];
    char AT_Command_Str_format[AT_CMD_STR_LEN];
    char AT_CMD_Res[AT_CMD_RESPONSE_LEN];
#if defined(PSTN_MODEM_SUPPORT)
    char no_carrier_response[AT_CMD_STR_LEN];
    uint8_t lineState;
#endif /* PSTN_MODEM_SUPPORT */      

    unsigned char *AT_Cmd_Ptr=NULL;
    int AT_Command_Str_len=0;
    EXPECTED_RESPONSE exp_response[3] = {{"",0}};
    uint32_t resp_index =0;
    int poll_time = modemStatus[modemIndex].at_cmd_polltimeout;

    char ExpCMD_Res[AT_CMD_STR_LEN]="";/* This is for reading response for AT command. */
    int respSize=0;
    MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_INTERNAL_ENTRY,"++++++++++++++++++++modemIndex  %d AT Token : %s",modemIndex,AT_CMD_Token);

#ifdef PSTN_MODEM_SUPPORT
    /* Check whether device is in data transfer mode if it is then bring it to data transfer mode */
    if(modemStatus[modemIndex].currentModemState == MODEM_STATE_CONNECTED_DATA_MODE)
    {
        /* If it is in data transfer mode then send the escape sequence to the modem
            to bring it back to command mode */
        modemStatus[modemIndex].currentModemState = MODEM_STATE_CONNECTED_COMMAND_MODE;
        /* TBD escape sequence need to be checked. */
        if(SHIM_switchToCommandMode(modemIndex) != OK)
        {
            MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_ERROR," Not able to send escape sequence Not able to send AT command");
            /* Change state back to the connected data mode state. */
#if 0
            modemStatus[modemIndex].currentModemState = MODEM_STATE_CONNECTED_DATA_MODE;
            return NOT_OK;
#endif
        }
    }
#endif /* PSTN_MODEM_SUPPORT */

    memset(AT_Command_Str,0,AT_CMD_STR_LEN);
    
    if (modemStatus[modemIndex].peer_modem_reset_support &&
    ((strstr(AT_CMD_Token, "ESCAPE_CODE_SEQUENCE") ||
              strstr(AT_CMD_Token, "CALL_HANG_UP")) &&
      modemStatus[modemIndex].currentModemState == MODEM_STATE_ON_HOOK))
    {
        MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_DEBUG_HIGH, "Returning OK Because NO CARRIER Message was received");
        return OK;
    }
    /* Get the AT command string from the device */
    if( value == DIAL_REQUEST )
    {
        /* This is a special case where we have dial request coming so
            send the dial command */
        strcpy(AT_Command_Str,AT_CMD_Token);
    }
    else if (at_cmd_is_framed == FALSE)
    {
        memset(AT_Command_Str_format,0,AT_CMD_STR_LEN);
        if(SHIM_getAT_Command(modemIndex,AT_CMD_Token, AT_Command_Str_format)!=OK )
        {
            MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_ERROR,"Not able to get AT Command String %s from modem.cfg file..",AT_CMD_Token);
            return OK;/* This is an Hack just if this command is not supported it will continue with next operation */
        }
        /* Since there is some value this needs to be added into the string. */
        if(value > NO_COMMAND_PARAM)
        {
            MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_DEBUG_HIGH, "format string %s ",AT_Command_Str_format);

            AT_Command_Str_len = sprintf(AT_Command_Str,AT_Command_Str_format,value);
        }
        else
        {
            strcpy(AT_Command_Str,AT_Command_Str_format);
        }
    }
    else
    {
        strcpy(AT_Command_Str,AT_CMD_Token);
    }
   
    AT_Command_Str_len = strlen(AT_Command_Str);

#ifdef PSTN_MODEM_SUPPORT
    /*REVIEW*/
    if(value != ESC_SEQ_REQUEST)
    {
        AT_Command_Str[AT_Command_Str_len]=CARRIAGE_RETURN;/* Puting cariage return at the end of the string. */
        AT_Command_Str_len++;/* Since carriage return is added to the command. */
    }
#endif /* PSTN_MODEM_SUPPORT */

    AT_Cmd_Ptr = (unsigned char *)AT_Command_Str;

    OSTimeDly (modemStatus[modemIndex].escape_sequence_delay);

    MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_DEBUG_LOW, "Clearing the response buffer");
    while(TRUE)
    {
        memset (AT_CMD_Res,0, AT_CMD_RESPONSE_LEN);
        respSize=AT_CMD_RESPONSE_LEN;
        SHIM_getModemData(modemIndex, (unsigned char *)AT_CMD_Res,&respSize,100);

#if defined(PSTN_MODEM_SUPPORT)
        if ( modemStatus[modemIndex].peer_modem_reset_support)
        {
            if (SHIM_getAT_Command(modemIndex,"NO_CARRIER_MSG",no_carrier_response) == OK)
            {
                if ((strstr(AT_CMD_Token, "ESCAPE_CODE_SEQUENCE")  ||
                      strstr(AT_CMD_Token, "CALL_HANG_UP")) &&
                      strstr(AT_CMD_Res,no_carrier_response))
                {
                    MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_DEBUG_HIGH, "sendATCommand: NO CARRIER Message received from the modem");
                    MODEM_PI_IOCTL(modemStatus[modemIndex].modemFd,SERIAL_GET_CONNECTION_STATUS, &lineState);
                    if (lineState == SERIAL_CONNECTION_STATUS_IDLE)
                    {
                        modemStatus[modemIndex].currentModemState = MODEM_STATE_ON_HOOK;
                        MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_DEBUG_HIGH, "sendATCommand: Returning from the function call coz NO CARRIER Message received");
                        return OK;
                    }
                }
            }
        }
#endif /* PSTN_MODEM_SUPPORT */

        if(!respSize)
        {
            break;
        }
    }

    MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_DEBUG_HIGH," modemIndex %d modemFd:%d",modemIndex, modemStatus[modemIndex].modemFd);

    do
    {
        MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_DEBUG_HIGH," Issuing %s AT command len:%d",AT_Command_Str, AT_Command_Str_len);

        MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH," pid:%d\n",getpid());        

        SHIM_printdata(AT_Cmd_Ptr, AT_Command_Str_len);
        /* Write the AT command to the device, through write to the device.*/
        if( ( rval = write(modemStatus[modemIndex].modemFd,AT_Cmd_Ptr,AT_Command_Str_len)) == -1)
        {
            MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_ERROR," Error In writing the command to the serial device");
            break;
        }
        else if( rval < AT_Command_Str_len )
        {
            AT_Cmd_Ptr+=rval;
            AT_Command_Str_len-=rval;
            MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_DEBUG_HIGH," Number of bytes sent = %d remaining bytes = %d",rval,AT_Command_Str_len);
        }
        else if( rval == AT_Command_Str_len )
        {
            MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_DEBUG_HIGH,"Command send is successful");
            retVal = OK;
            break;
        }
    }while(true);

    if(retVal == OK)
    {
        if( (value != DIAL_REQUEST) && ( value != NO_POLLING_FOR_RESPONSE ) ) /*other than dialing and echo*/
        {
            /* Reset the return variable.*/
            retVal=NOT_OK;

            memset(exp_response,0,sizeof (exp_response));
            resp_index = 0;
            if(SHIM_getAT_Command(modemIndex,success_response,exp_response[resp_index].response) != OK)
            {
                MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_ERROR," Not able to get expected %s string from file",success_response);
            }
            else
            {
                exp_response[resp_index].response_length = strlen (exp_response[resp_index].response);
                strcpy(ExpCMD_Res,exp_response[resp_index].response);
            }
            resp_index++;
            
            if(SHIM_getAT_Command(modemIndex,error_response,exp_response[resp_index].response) != OK)
            {
                MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_ERROR," Not able to get expected error %s string from file",(error_response==NULL) ? "NULL" :error_response);
            }
            else
            {
                exp_response[resp_index].response_length = strlen (exp_response[resp_index].response);
            }

            memset(AT_CMD_Res,0,AT_CMD_RESPONSE_LEN);
            respSize=AT_CMD_RESPONSE_LEN;
            
            if((SHIM_getModemResponse(modemIndex,exp_response,(unsigned char *)AT_CMD_Res,&respSize,poll_time) == OK) && ( respSize > 0))
            {
                if(strlen(ExpCMD_Res) > 0)  /*for ATcommands expected some response. */
                {
                    if(strstr(AT_CMD_Res,ExpCMD_Res)!=NULL)
                    {
                        MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_DEBUG_HIGH,"%s executed successfully",AT_Command_Str);
                        retVal=OK;
                    }
                    else
                    {
                        MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_ERROR,"%s failed Improper response = %s Expected response = %s",AT_Command_Str,AT_CMD_Res,ExpCMD_Res);
                    }
                }
                else
                {
                    /*should we parse here it self to know its a proper number*/
                    MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_DEBUG_HIGH,"ATCommand Read Command = %s Response = %s",AT_Command_Str,AT_CMD_Res);
                    retVal=OK;
                }
            }
            else
            {
                MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_ERROR," Not able to get response for the ATcommand respSize:%d", respSize);
            }
        }
    }
    MODEM_DBG(FEATURE_MODEM_AT_CMDS,SHIM_LOG_INTERNAL_EXIT,"-----------------------------------------------------------retVal %d\n\n",retVal);

    return retVal;
}

/* SHIM_MatchString looks for the presence of small_str in big_str and returns the pointer where the pattern ends.
If small_str has wild_char then the characters in big_str will be skipped, until the character in small_str immediately next to wild_char 
matches a character in big_str */
char *SHIM_MatchString(const char *big_str,const char *small_str,char wild_char)
{
    char small_ch = *small_str;
    const char *temp_big = NULL;
    const char *temp_small = NULL;
    
    bool matched = FALSE;
   
    if((*small_str =='\0') || (*small_str == wild_char))
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"Invalid response string. Please correct modem.cfg");
        return NULL;
    }
    
    small_str++;
    
    while (*big_str != '\0')
    {
        if (small_ch == *big_str)
        {
            /* Found a first character match */
            big_str++;
            temp_big = big_str;
            temp_small = small_str;

            while (*temp_small != '\0' && *temp_big != '\0')
            {
                /* If small_str has wild char */
                if (*temp_small == wild_char)
                {
                    temp_small++;
                    /* if small_str ends immediately after a wild char, then match is succesfull */
                    if (*temp_small == '\0')
                    {
                        matched = TRUE;
                        break;
                    }
                    /* Skip all the characters untill the character in small_str immediately next to wild_char 
                       matches a character in big_str */
                    while ((*temp_big != '\0') && (*temp_big != *temp_small) && (temp_big++));
                }
                
            
                if (*temp_big != *temp_small)
                {
                    break;
                }
                else
                {
                    temp_big++; 
                    temp_small++;
                }
            }
            /* This condition is succesfull only if a proper match is found */
            if (*temp_small == '\0')
            {
                matched = TRUE;
                break;
            }
            
        }
        else
        {
            /* Increment the big_str to continue finding the position 
            where first character of small_str matches big_str */
            big_str++;
        }
    }
    if (matched == TRUE)
    {
        return (char *)temp_big;
    }
    else
    {
        return NULL;
    }
}


/* This function will read response from the modem device by performing poll on the device. */
static HDI_STATUS SHIM_getModemResponse(int modemIndex,EXPECTED_RESPONSE *exp_response_list,unsigned char * buffer,int * bufferSize,int timeout)
{
    HDI_STATUS retVal=OK;
    int respSize=0;
    struct pollfd fds[MAX_MODEM_DEVICE];
    nfds_t nfds = 0;
    nfds_t n_fds = 1;
    int rv=0;
    uint32_t time_elapsed = 0;
    uint32_t start_time = 0;
    uint32_t curr_time = 0;
    int initial_timeout = timeout;
    int total_timeout = timeout;
    BOOLEAN enable_response_verification = TRUE;
    uint32_t minimum_response_len = 0x00;
    uint32_t nb_possible_responses = 0x00;
    uint32_t required_len = 0;
    BOOLEAN response_complete = FALSE;
    uint32_t idx=0;
    char * matched_string= NULL;

    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_INTERNAL_ENTRY,"modemIndex %d Buffersize : %d  timeout %d",modemIndex, *bufferSize,timeout);
    if (exp_response_list == NULL)
    {
        enable_response_verification = FALSE;
        MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"Expected response verification is disabled, as the expected response is not available");
    }
    else
    {
        idx=0;
        minimum_response_len = exp_response_list[idx].response_length;
        MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"EXP RESP[%d] : %s",idx,exp_response_list[idx].response);

        idx++;    
        nb_possible_responses++;
        /* Calculate the minimum expected response length */
        while (exp_response_list[idx].response_length > 0)
        {
            MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"EXP RESP[%d] : %s",idx,exp_response_list[idx].response);
            if (minimum_response_len > exp_response_list[idx].response_length)
            {
                minimum_response_len = exp_response_list[idx].response_length;
            }
            nb_possible_responses++;
            idx++;
        }

        if (minimum_response_len == 0)
        {
            enable_response_verification = FALSE;
            MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"Expected response verification is disabled");
        }
    }
    /* Update the modem file descriptor */
    fds[nfds].fd =modemStatus[modemIndex].modemFd;
    fds[nfds].events = POLLIN;
    fds[nfds].revents = 0;
    /*nfds++;*/

    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_LOW,"Performing poll: unread_data_len:%d bufferSize:%d modemFd:%d", 
                        modemStatus[modemIndex].unread_data_len, *bufferSize,
                        modemStatus[modemIndex].modemFd);

    memset(buffer,0,*bufferSize);/* Reset the array. */

    start_time = OSTimeGet(); // MILLISEC_PER_TICK

    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH," pid:%d\n",getpid());                
    do
    {        
        if(modemStatus[modemIndex].unread_data_len == 0)
        {
            if((rv=poll(fds, n_fds,timeout)) == -1)
            {
                MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_ERROR,"poll failed");
                timeout = 0;
                *bufferSize = respSize;
                retVal=NOT_OK;
                    break;
            }
        }

        if (timeout == -1) // infinite timeout
        {
            start_time = OSTimeGet();
            timeout = modemStatus[modemIndex].complete_dial_response_timeout;
            initial_timeout = timeout;
            total_timeout = timeout;
            MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"timeout : %d",timeout);
        }
           
            /* Check is there any data which is available for reading from the device. */
        if( (*bufferSize > respSize) 
            && ((modemStatus[modemIndex].unread_data_len != 0) 
            || ( rv>0  && fds[nfds].revents & POLLIN)))
        {
            if (modemStatus[modemIndex].unread_data_len == 0)
            {
                rv = read(modemStatus[modemIndex].modemFd,
                                     &buffer[respSize],
                                     (*bufferSize-respSize));

                if(rv >0)
                {
                    respSize += rv;
                }
                else
                {
                    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_ERROR,"read failed!errno:%d (%s)", errno, strerror(errno));
                }
            }
            else
            {
                /* Data is already available in UNREAD DATA buffer */
                respSize = SHIM_MIN(modemStatus[modemIndex].unread_data_len,*bufferSize);
                
                memcpy(buffer,modemStatus[modemIndex].unread_data,respSize);
                       
                if (modemStatus[modemIndex].unread_data_len > *bufferSize)
                {
                    memmove(modemStatus[modemIndex].unread_data,
                            (modemStatus[modemIndex].unread_data + *bufferSize),
                            (modemStatus[modemIndex].unread_data_len - *bufferSize));
                            
                    modemStatus[modemIndex].unread_data_len -= *bufferSize;
                    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"The UNREAD DATA buffer is still not empty, len = %d",modemStatus[modemIndex].unread_data_len);
                    SHIM_printdata(modemStatus[modemIndex].unread_data,modemStatus[modemIndex].unread_data_len);
                }
                else
                {
                    modemStatus[modemIndex].unread_data_len = 0;
                }
            }

            if (enable_response_verification)
            {
                if (respSize > minimum_response_len )
                {
                    for (idx=0;idx<nb_possible_responses;idx++)
                    {
                        if (respSize >= exp_response_list[idx].response_length)
                        {
                            /* Check if the expected response matches the read data */
                            matched_string = SHIM_MatchString((char*) buffer,exp_response_list[idx].response,modemStatus[modemIndex].wild_char);
                           
                            
                            if (matched_string != NULL)
                            {
                            #ifdef ENABLE_LP64_SUPPORT
                                required_len = (uintptr_t)matched_string - (uintptr_t)buffer;
							#else
								required_len = (uint32_t)matched_string - (uint32_t)buffer;
							#endif /*ENABLE_LP64_SUPPORT*/
                                MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"Expected response found : %s",exp_response_list[idx].response);
                                
                                if (respSize > required_len)
                                {
                                    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"Backing up the unread data, len : %d",respSize - required_len);
                                    
                                    modemStatus[modemIndex].unread_data_len = SHIM_MIN(respSize - required_len,UNREAD_DATA_BUFFER_LENGTH);
                                    /* Excess data will be discarded */
                                    if ((respSize - required_len) >  UNREAD_DATA_BUFFER_LENGTH)
                                    {
                                        MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_ERROR,"Skipping excess data, len : %d",(respSize - required_len) - UNREAD_DATA_BUFFER_LENGTH);
                                    }
                                    memcpy(modemStatus[modemIndex].unread_data,&buffer[required_len],modemStatus[modemIndex].unread_data_len);
                                    
                                    respSize = required_len;
                                }
                                
                                buffer[respSize] = '\0';
                                
                                response_complete = TRUE;
                                break;
                            }
                        }
                    }
                }
            }
            if (response_complete == FALSE && initial_timeout >= 0)
            {
                curr_time = OSTimeGet();
                if (curr_time < start_time)
                {
                    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"Timer wrapped around. So resetting the time");
                    /* Not a good solution for wraparound */
                    start_time = curr_time;
                }

                /* Calculate the time difference */
                time_elapsed = (curr_time - start_time) * MILLISEC_PER_TICK;

                /* calculate the timeout left */
                timeout = (time_elapsed >= total_timeout) ? 0 : (total_timeout - time_elapsed);

                if (timeout <=0)
                {
                    *bufferSize = respSize;
                    timeout = 0;
                    break;
                }
            }

        }
        else
        {
            /* Update the number of bytes which is read from the device.*/
            *bufferSize = respSize;
            timeout = 0;
        }
    }while (response_complete == FALSE && timeout > 0);

    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"Read response Size =%d",respSize);   

    SHIM_printdata(buffer,respSize);

    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_INTERNAL_EXIT,"retVal %d",retVal);

    return retVal;
}



/* This function will read data available for reading with modem device after performing poll on the device. */
HDI_STATUS SHIM_getModemData(int modemIndex,unsigned char * buffer,int *bufferSize,int timeout)
{
    HDI_STATUS retVal=OK;
    int respSize=0;
    struct pollfd fds[MAX_MODEM_DEVICE];
    nfds_t nfds = 0;
    nfds_t n_fds = 1;
    int rv=0;

    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_INTERNAL_ENTRY,"modemIndex %d Buffer Size: %d timeout %d Unread data length : %d",modemIndex,*bufferSize,timeout,modemStatus[modemIndex].unread_data_len);

    /* Update the modem file descriptor */
    fds[nfds].fd =modemStatus[modemIndex].modemFd;
    fds[nfds].events = POLLIN;
    fds[nfds].revents = 0;
    /*nfds++;*/

    memset(buffer,0,*bufferSize);/* Reset the array. */
    do
    {
        if (modemStatus[modemIndex].unread_data_len > 0)
        {
            MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"Data available in UNREAD DATA Buffer, len : %d",modemStatus[modemIndex].unread_data_len);
            if (modemStatus[modemIndex].unread_data_len > * bufferSize)
            {
                memcpy(buffer,modemStatus[modemIndex].unread_data,*bufferSize);
                memmove(modemStatus[modemIndex].unread_data,
                        (modemStatus[modemIndex].unread_data+*bufferSize),
                        modemStatus[modemIndex].unread_data_len - * bufferSize);
                modemStatus[modemIndex].unread_data_len -=  *bufferSize;
                respSize = *bufferSize;
                MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"Complete data not copied to read buffer, remaining len : %d",modemStatus[modemIndex].unread_data_len);
                break;
            }
            else
            {
                memcpy(buffer,modemStatus[modemIndex].unread_data,modemStatus[modemIndex].unread_data_len);
                respSize = modemStatus[modemIndex].unread_data_len;
                modemStatus[modemIndex].unread_data_len=0;
            }
        }
        
        if (respSize == *bufferSize)
        {
            /* No more free space available in buffer to read, so break the execution */
            break;
        }

        MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"Performing poll on the device");        
        if ((rv=poll(fds, n_fds,timeout)) == -1)
        {
            MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_ERROR,"poll failed");
            *bufferSize = 0;
            retVal=NOT_OK;
        }
        else if( ( rv>0  && fds[nfds].revents & POLLIN))
        {
            /* Check is there any data which is available for reading from the device. */
            rv = read(modemStatus[modemIndex].modemFd,
                                         &buffer[respSize],
                                         *bufferSize);
           if(rv >0)
            {
                respSize += rv;
            }
           else
            {
                MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_ERROR,"read failed!errno:%d (%s)", errno, strerror(errno));
           }
        }
    }while (FALSE);
    /* Update the number of bytes which is read from the device.*/
    *bufferSize = respSize; 

    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"Read response Size =%d",respSize);   

    SHIM_printdata(buffer,respSize);

    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_INTERNAL_EXIT,"retVal %d",retVal);

    return retVal;
}


#if NO_CODE
/* This will convert the error response from AT Modem standard to HDI standard. */
static HDI_STATUS connLostResponseModemtoHDI(unsigned char *AT_Command_Str,CONNECTION_ERRORS *connectionError)
{
    HDI_STATUS retVal = OK;
    int ATvalue;

    #if 0
    /*when we read a S register we ll get the value in hexa decimal format*/
    ATvalue =hex_to_decimal(AT_Command_Str);
    #endif

    if(ATvalue == 0)/* Normal Disconnect no error */
    {
        /* this is a valid case so this function should not have called */
        DBG_MSG(("connLostResponseModemtoHDI: No Error Normal close of the device\n"));
    }
    else if(ATvalue== 4)/* Loss of carrier */
    {
        *connectionError = ERR_NO_CARRIER;
    }
    else if(ATvalue == 4)/* Loss of carrier */
    {
        *connectionError = ERR_NO_CARRIER;
    }

    return retVal;
}
#endif
/****************************************************************************/

/*This is invoked by modemtask if out_standing_transfer_requests>0
This takes the request in the order it is added and issues a write
once write is complete it informs the core and decrements out_standing_transfer_requests */
HDI_STATUS SHIM_modemTransfer(int modemIndex)
{
    OS_STATUS osStatus;
    HDI_PL_MODEM_TX_COMPLETE PL_modem;
    int Index=0;
    TAG    request_tag;    /*get these from the queue*/
    UBYTE  event_qualifier;
    UBYTE  *buffer_p;
    USHORT num_bytes;
    int num=0;

    HDI_STATUS retVal = OK;
    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_INTERNAL_ENTRY,"modemIndex %d",modemIndex);

    /*if the queue is not empty*/
    while(modemStatus[modemIndex].out_standing_transfer_requests>=1)
    {
        /*read the the first request in the queue*/
        Index=modemStatus[modemIndex].current_request;
        MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"current request in the queue %d",Index);

        event_qualifier=modemQueue[modemIndex][Index].event_qualifier;
        request_tag=modemQueue[modemIndex][Index].request_tag;
        buffer_p=modemQueue[modemIndex][Index].buffer_p;
        num_bytes=modemQueue[modemIndex][Index].num_bytes;

        /*issue write to the driver*/
        while(1)
        {
#if defined(PSTN_MODEM_SUPPORT)
            SHIM_check_parallel_intrusion_carrier_drop(modemIndex);
#endif /* PSTN_MODEM_SUPPORT */

            num= write(modemStatus[modemIndex].modemFd,buffer_p,num_bytes);

            if(num == -1)
            {
                MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_ERROR,"Not able to write data into the modem serial device");
                retVal = NOT_OK;
                break;
            }
            else if(num<num_bytes)
            {
                num_bytes -=num;
                buffer_p +=num;
                MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"CORE to MODEM: bytes written:%d remaining:%d",num,num_bytes);
            }
            else if(num  == num_bytes)/* If total data is sent */
            {
                MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"Data transfer is successfull number of bytes sent = %d",num_bytes);
                retVal = OK;
                break;
            }
        }

        /* If complete data is sent then notify the core about this information. */
        if(retVal == OK)
        {
            /* once transmission is complete post HDI_EV_MODEM_TX_COMPLETE */
            /* payload contains request_tag,event_qualifier */

            PL_modem.event_qualifier=event_qualifier;
            PL_modem.request_tag=request_tag;
            osStatus=OSQPostToCore(HDI_EV_MODEM_TX_COMPLETE, &PL_modem, sizeof(PL_modem));
            if(osStatus != OS_NO_ERR)
            {
                MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_ERROR,"mOSQPostToCore HDI_EV_MODEM_TX_COMPLETE failed");
                retVal = NOT_OK;
            }
            else
            {
                MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"OSQPostToCore HDI_EV_MODEM_TX_COMPLETE succeeded");
                MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_LOW,"CORE to MODEM:%d bytes written..Posted to core",num_bytes);                
            }
        }

        if(retVal == NOT_OK)
        {
            MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_ERROR,"transfer failed for slot %d in the queue",Index);
            /*break; we will not break .we will go ahead with other requests in the queue*/
        }

        /*remove the  request from the queue
        and increment the current req */
        modemStatus[modemIndex].current_request++;

        /* Once it has reached the MAX request then start from the begining. */
        if(modemStatus[modemIndex].current_request >= MAX_REQUESTS)
        {
            modemStatus[modemIndex].current_request=0;
        }

        /*decrement outstanding requests */
        modemStatus[modemIndex].out_standing_transfer_requests--;
    }
    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_INTERNAL_EXIT,"retVal %d",retVal);

    return retVal;
}

/*This cancels all the outstanding requests*/
 HDI_STATUS SHIM_cancelModemTx(int modemIndex) 
{
    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_INTERNAL_ENTRY,"modemIndex %d",modemIndex);

    /*Cancel all pending request clear the queue*/
    modemStatus[modemIndex].out_standing_transfer_requests=0;

    /*reset the current_request*/
    modemStatus[modemIndex].current_request=0;

    /*no error though all the tramssions are complete*/

    /* reset the complete queue. */
    memset(modemQueue,0,sizeof(modemQueue));

    /* */
    /*we may have to issue an AT command*/
    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_INTERNAL_EXIT,"exit");

    return OK;
}

/*this is invoked after modemtask reads data on successfull poll
core can give datasegments of size 16-64.
We ll divide the data into chunks 1-64 which can fit in datasegments 16-64
we ll request datasegments from the core
and perform memcopy in SHIM_copyToCore*/
HDI_STATUS SHIM_sendDataToCore(int32_t modemIndex, char * data_Buffer_to_core,int num_bytes_to_send)
{
    int retVal = OK;
    /* This will try to send the data in the chunks of 64 if the data is more than that,
        if it is less than that then one chunk will be sent to core. */
    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_INTERNAL_ENTRY," invoked");
    while(1)
    {
#ifdef PSTN_MODEM_SUPPORT
        SHIM_check_parallel_intrusion_carrier_drop(modemIndex);
#endif /* PSTN_MODEM_SUPPORT */

        MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"MODEM to CORE: no bytes %d",num_bytes_to_send);
        if( num_bytes_to_send >= MAX_SEGMENT_LENGTH )
        {
            /*copy to core MAX_SEGMENT_LENGTH at a time*/
            SHIM_printdata((unsigned char*) data_Buffer_to_core, MIN_SEGMENT_LENGTH);
            retVal=SHIM_copyToCore(modemIndex, data_Buffer_to_core, MAX_SEGMENT_LENGTH, MAX_SEGMENT_LENGTH);
            if(retVal !=OK)
            {
                MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_ERROR,"copy of MAX_SEGMENT_LENGTH to core failed status =%d",retVal);
                retVal = NOT_OK;
                break;
            }
            num_bytes_to_send = num_bytes_to_send - MAX_SEGMENT_LENGTH;

            /*update the read pointer*/
            data_Buffer_to_core=data_Buffer_to_core+MAX_SEGMENT_LENGTH;
            MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"increment dataBuffer by max seg");
        }
        else
        {
            if(num_bytes_to_send != 0 )
            {
                /*copy to core the remaining bytes*/
                if(num_bytes_to_send <= MIN_SEGMENT_LENGTH)
                {
                    SHIM_printdata((unsigned char*)data_Buffer_to_core, MIN_SEGMENT_LENGTH);
                    retVal=SHIM_copyToCore(modemIndex, data_Buffer_to_core, MIN_SEGMENT_LENGTH,  num_bytes_to_send);
                }
                else
                {
                    SHIM_printdata((unsigned char*)data_Buffer_to_core, num_bytes_to_send);
                    retVal=SHIM_copyToCore(modemIndex, data_Buffer_to_core, num_bytes_to_send,  num_bytes_to_send);
                }

                if(retVal !=OK)
                {
                    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_ERROR,"copy of %d data to core failed status =%d",num_bytes_to_send,retVal);
                    retVal = NOT_OK;
                    break;
                }
            }
            break;
        }
    }/*end of while*/
    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_INTERNAL_EXIT,"retVal %d",retVal);

    return retVal;
}


/* This function will send the actual data to the core. by getting the buffer from the core and copying it to the core. */
HDI_STATUS SHIM_copyToCore(int32_t modemIndex, char * buf,int segment_length,int num_bytes)
{
    HDI_STATUS hdistatus = NOT_OK;
    PACKET_TRANSFER_PARAMS  buffer_params_p;
    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_INTERNAL_ENTRY,"-- called");

    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"MODEM to CORE: num_bytes:%d seglength:%d ",num_bytes,segment_length);

    /* Request CORE for a buffer segment of given length. */
    hdistatus = CORERequestModemRxDataBuffer(segment_length,&buffer_params_p);
    if(hdistatus != OK)
    {
        MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_ERROR,"CORERequestModemRxDataBuffer failed status =%d",hdistatus);
        return hdistatus;
    }

    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"core issued a segment of  %d ",segment_length);

    if(num_bytes <= buffer_params_p.main_transfer_size)
    {
        MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"MODEM to CORE: direct copy num_bytes %d  tranfsize %d",num_bytes,buffer_params_p.main_transfer_size);
        if(buffer_params_p.write_p!=NULL)
        {
#if defined (PSTN_MODEM_SUPPORT)
            /* Copy data into the core buffer */
            SHIM_check_parallel_intrusion_carrier_drop(modemIndex);
#endif /* PSTN_MODEM_SUPPORT */
            memcpy( buffer_params_p.write_p, buf,num_bytes);
            MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"MODEM to CORE:without wrap copied to core %d",num_bytes);
        }
        else
        {
            MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_ERROR,"write_p is NULL");
            return hdistatus;
        }
    }
    else
    {
        MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"MODEM to CORE: wrap copy num_bytes %d  tranfsize %d",num_bytes,buffer_params_p.main_transfer_size);
        /*wrap up of the buffer*/
        if(buffer_params_p.write_p !=NULL && buffer_params_p.buffer_start_p !=NULL)
        {
#if defined (PSTN_MODEM_SUPPORT)
            SHIM_check_parallel_intrusion_carrier_drop(modemIndex);
#endif /* PSTN_MODEM_SUPPORT */
            /*copy till end of the buffer*/
            memcpy(buffer_params_p.write_p,buf,buffer_params_p.main_transfer_size);
            MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"MODEM to CORE:with wrap copied to core till end of buffer %d ",buffer_params_p.main_transfer_size);

            /*update the read pointer*/
            buf=buf+buffer_params_p.main_transfer_size;
            MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH," incremented buf pointer to copy additional data ");

            /*copy the remaining bytes from the start of the buffer*/
            memcpy(buffer_params_p.buffer_start_p,buf,buffer_params_p.additional_transfer_size);
            MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"MODEM to CORE:with wrap copied to core from start of buffer %d ",buffer_params_p.additional_transfer_size);
        }
        else
        {
            MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_ERROR," NULL addresses ");
            return hdistatus;
        }
    }
    /*inform the core that data has been transfered*/
    hdistatus=COREModemRxDataTransferred(num_bytes);
    if(hdistatus != OK)
    {
        MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_ERROR,"COREModemRxDataTransfered failed =%d",hdistatus);
        return hdistatus;
    }

    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_DEBUG_HIGH,"MODEM to CORE:transfered to core --- num_bytes %d",num_bytes);

    /* Return the status that was returned when the data is transfered. */
    MODEM_DBG(FEATURE_MODEM_DATA_TRANSFER,SHIM_LOG_INTERNAL_EXIT,"hdistatus %d",hdistatus);

    return hdistatus;
}

/***********************************************************************************************
FUNCTION    :   SHIM_ValidModemParams()                                                     *
DESCRIPTION :   This function validates the configuration parameters sent by core before        *
                using  them to configure the modem                                              *
INPUTS      :   none                                                                            *
VALID RANGE :   none                                                                            *
OUTPUTS     :   none                                                                            *
RETURNS     :   HDISTATUS                                                                       *
                OK Success                                                                      *
                PARAMETER_ERROR                                                                 *
NOTES       :   none                                                                            *
Called By   :   HDISetModemParameters                                                           *
************************************************************************************************/
HDI_STATUS SHIM_ValidModemParams(MODEM_PARAMS *pCfg)
{
    if(pCfg == NULL)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"pCfg is NULL");
        return(PARAMETER_ERROR);
    }

/* dial_tone_wait: dial tone wait time */
    if(3 > pCfg->dial_tone_wait) 
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"invalid  dial_tone_wait %d",pCfg->dial_tone_wait);
        return(PARAMETER_ERROR);
    }

/* carrier_wait: carrier wait time */
    if(1 > pCfg->carrier_wait)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," invalid carrier_wait  %d",pCfg->carrier_wait);
        return(PARAMETER_ERROR);
    }
#if 0
/* dial_pause_time: dial pause time */
    if(0 > pCfg->dial_pause_time)  {
    DBG_ERR(("SHIM_ValidModemParams : invalid  dial_pause_time %d\n",pCfg->dial_pause_time));
        return(PARAMETER_ERROR);
    }
#endif
/* carrier_detect_time: carrier detect time (in unit of 0.1 sec) */
    if(1 > pCfg->carrier_detect_time)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"invalid carrier_detect_time %d",pCfg->carrier_detect_time);
        return(PARAMETER_ERROR);
    }
#if 0
/* carrier_loss_time: carrier loss time (in unit of 0.1 sec) */
    if(0 > pCfg->carrier_loss_time)  {
    DBG_ERR(("SHIM_ValidModemParams : invalid  carrier_loss_time %d\n",pCfg->carrier_loss_time));
        return(PARAMETER_ERROR);
    }

/* conn_inact_time: connection inactivity time (in unit of 10 sec) */
    if(0 > pCfg->conn_inact_time) {
    DBG_ERR(("SHIM_ValidModemParams : invalid conn_inact_time %d\n",pCfg->conn_inact_time));
        return(PARAMETER_ERROR);
    }
#endif
/* dtmf_interval: DTMF interval */
    if(50 > pCfg->dtmf_interval)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"invalid  dtmf_interval %d",pCfg->dtmf_interval);
        return(PARAMETER_ERROR);
    }

/* pulse_ratio: pulse ratio */
    if((pCfg->pulse_ratio != RATIO_39_61) &&    /* UK pulse dialling */
        (pCfg->pulse_ratio != RATIO_33_67)     /* USA pulse dialling */
        && (pCfg->pulse_ratio != RATIO_35_65)    /* INDIA pulse dialling */
        ) 
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," invalid  %d",pCfg->pulse_ratio);
        return(PARAMETER_ERROR);
    }

/* Need to identify the supported modulation type. */

/* modulation_type: modulation type */
    if((pCfg->modulation_type < V_22_MOD) ||
        (pCfg->modulation_type > V_90_MOD))
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," invalid modulation_type %d",pCfg->modulation_type);
        return(PARAMETER_ERROR);
    }
    else if ((pCfg->modulation_type == BELL_212A_MOD) ||
            (pCfg->modulation_type == V_34_MOD) ||
            (pCfg->modulation_type == V_32_MOD) ||
            (pCfg->modulation_type == V_32_BIS_MOD) ||
            (pCfg->modulation_type == V_90_MOD))
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," unsupported modulation_type %d",pCfg->modulation_type);
        return FEATURE_NOT_SUPPORTED;
    }

/* dialling_mode: dial mode */
    if((pCfg->dialling_mode != PULSE_DIAL_MODE) &&
        (pCfg->dialling_mode != TONE_DIAL_MODE) &&
        (pCfg->dialling_mode != AUTO_DIAL_MODE)) 
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"invalid dialling_mode %d",pCfg->dialling_mode);
        return(PARAMETER_ERROR);
    }

/* error_correction: error correction */
    if((pCfg->error_correction != NO_ERROR_CORRECTION) &&
        (pCfg->error_correction != V_42_ERROR_CORRECTION) &&
        (pCfg->error_correction != AUTO_ERROR_CORRECTION)) 
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," invalid error_correction %d",pCfg->error_correction);
        return(PARAMETER_ERROR);
    }

/* flow_control: flow control */
    if((pCfg->flow_control != NO_MODEM_FLOW_CONTROL) &&
        (pCfg->flow_control != SW_MODEM_FLOW_CONTROL)) 
    {
       MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," invalid flow_control %d",pCfg->flow_control);
        return(PARAMETER_ERROR);
    }

/* TODO: update_mask: */
    if(pCfg->update_mask == 0)
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR," invalid  update_mask %d",pCfg->update_mask);
        return(PARAMETER_ERROR);
    }

/* data_compression: */
    if((pCfg->data_compression < NO_COMPRESSION) ||
        (pCfg->data_compression > MNP5_DATA_COMPRESSION)) 
    {
        MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_ERROR,"invalid data_compression  %d",pCfg->data_compression);
        return(PARAMETER_ERROR);
    }
    return(OK);
}    /* end of SHIM_ValidModemParams() */

/***********************************************************************************************
FUNCTION    :   SHIM_ValidateDialNumber()                                                   *
DESCRIPTION :   This function validates the string provided to check it contains a valid number *
INPUTS      :   none                                                                            *
VALID RANGE :   none                                                                            *
OUTPUTS     :   none                                                                            *
RETURNS     :   HDISTATUS                                                                       *
                OK Success                                                                      *
                PARAMETER_ERROR                                                                 *
NOTES       :   none                                                                            *
Called By   :   HDIDialNumber                                                                   *
************************************************************************************************/
HDI_STATUS SHIM_ValidateDialNumber(UBYTE *number_string_p, int *piLen)
{
    UBYTE    *pStr;
    int    iLen;
    if(number_string_p == NULL)
    {
        return(PARAMETER_ERROR);
    }

/* validate number_string_p */
    iLen = 0;
    pStr = number_string_p;
    while(pStr[0] != 0)
    {
        /* if not numeric charaters and not ',', then check further;
         * otherwise OK;
         * if dialling mode is pulse or auto,
         * then PARAMETER_ERROR for any character.
         * if dialling mode is tone and (not # and not '*'),
         * then PARAMTER_ERROR.
         */
        if(((pStr[0] < '0') || (pStr[0] > '9')) && (pStr[0] != ',')) {
            if((pStr[0] != '#') && (pStr[0] != '*')) {
                    return(PARAMETER_ERROR);
            }
        }
        pStr++;
        iLen++;
    }

    /* return the length of number_string_p */
    *piLen = iLen;
    return(OK);
}    /* end of Modem_p_ValidateDialNumber() */


static void SHIM_printdata(const unsigned char *buff, int buffsize)
{
#if ((defined SHIM_COMPILE_TIME_DEBUG_SUPPORT) || (defined SHIM_RUNTIME_DEBUG_SUPPORT))
    unsigned char tmpbuffer[MAX_LINE_LENGTH_FOR_MODEM_RESPONSE]={0};
    int32_t tmpbuffer_length = 0;
    int32_t idx = 0,jdx = 0;
    int32_t buff_idx = 0;

    while (buffsize)
    {

        tmpbuffer_length=0;
        /* Convert the data in to hex format - 16 bytes at a time */
        /* Read 16 bytes or Complete buffer is read (whichever is lesser)*/
        for (idx = 0; (idx<16) && (buffsize > 0); idx++)
        {
            tmpbuffer_length += sprintf((char *)(tmpbuffer + tmpbuffer_length),"%02X  ",buff[buff_idx + idx]);
            buffsize--;
        }

        tmpbuffer_length += sprintf((char *)(tmpbuffer + tmpbuffer_length),"  |  ");

        /* idx has the length thats read, So re-read the same length again to display it in character format */
        for (jdx = 0; jdx<idx; jdx++)
        {
            if(isprint(buff[buff_idx + jdx]))
            {
                tmpbuffer_length += sprintf((char *)(tmpbuffer + tmpbuffer_length),"%c ",buff[buff_idx + jdx]);
            }
            else
            {
                tmpbuffer_length += sprintf((char *) (tmpbuffer + tmpbuffer_length),"  ");
            }
        }

        tmpbuffer[tmpbuffer_length] = '\0';
        buff_idx += idx;
        MODEM_DBG(FEATURE_MODEM_REST_ALL,SHIM_LOG_DEBUG_HIGH,"%s",tmpbuffer);
    }
#endif
}

/* This function posts the Dial status to CORE */

static HDI_STATUS SHIM_ModemPostStatusToCore(int modemIndex, CONNECTION_STATUSES connect_status,
                                             MODEM_HOOK_STATUSES hook_status,
                                             CONNECTION_SPEEDS   connect_speed,
                                             ERROR_CORRECTION_MODES ec_mode,
                                             DATA_COMPRESSION_MODES dc_mode)
{
    HDI_PL_MODEM_DIAL_STATUS modem_dial_status_pl = {0};
    
    HDI_STATUS rval = OK;
    
    modem_dial_status_pl.connection_status = connect_status;
    modem_dial_status_pl.hook_status = hook_status;
    modem_dial_status_pl.connection_speed = connect_speed;
    modem_dial_status_pl.correction_mode = ec_mode;
    modem_dial_status_pl.compression_mode = dc_mode;

    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"Posting modem event HDI_EV_MODEM_DIAL_STATUS to Core, connect_status:%d hook_status:%d connect_speed:%d ec_mode:%d dc_mode:%d",
              connect_status,hook_status,connect_speed,ec_mode,dc_mode);

    MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"NO_DIALTONE:%d , LINE_IN_USE:%d NO_CARRIER:%d NO_CONNECTION:%d MODEM_FAULT:%d DIAL_TONE_DETECTED:%d BUSY:%d NO_ANSWER:%d",
              NO_DIALTONE,LINE_IN_USE,NO_CARRIER,NO_CONNECTION,MODEM_FAULT,DIAL_TONE_DETECTED,
              BUSY,NO_ANSWER);
     
    rval = OSQPostToCore(HDI_EV_MODEM_DIAL_STATUS, &modem_dial_status_pl,
                sizeof(modem_dial_status_pl));
    if(rval != OS_NO_ERR)
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_ERROR,"FAILED to post HDI_EV_MODEM_DIAL_STATUS");
    }
    else
    {
        MODEM_DBG(FEATURE_MODEM_CALLBACK,SHIM_LOG_DEBUG_HIGH,"SUCCEESS posted HDI_EV_MODEM_DIAL_STATUS");
    }
    return rval;
}

/* This function validates the Baud rate */
HDI_STATUS SHIM_isBaudrateValid (uint32_t *baud_rate)
{
    HDI_STATUS retval = OK;
    switch (*baud_rate)
    {
        case 110:
            *baud_rate = SERIAL_BAUD_RATE_110;
            break;
        case 300:
            *baud_rate = SERIAL_BAUD_RATE_300;
            break;
        case 600:
            *baud_rate = SERIAL_BAUD_RATE_600;
            break;
        case 1200:
            *baud_rate = SERIAL_BAUD_RATE_1200;
            break;
        case 2400:
            *baud_rate = SERIAL_BAUD_RATE_2400;
            break;
        case 4800:
            *baud_rate = SERIAL_BAUD_RATE_4800;
            break;
        case 9600:
            *baud_rate = SERIAL_BAUD_RATE_9600;
            break;
        case 19200:
            *baud_rate = SERIAL_BAUD_RATE_19200;
            break;
        case 38400:
            *baud_rate = SERIAL_BAUD_RATE_38400;
            break;
        case 57600:
            *baud_rate = SERIAL_BAUD_RATE_57600;
            break;
        case 115200:
            *baud_rate = SERIAL_BAUD_RATE_115200;
            break;
        case 230400:
            *baud_rate = SERIAL_BAUD_RATE_230400;
            break;
        case 460800:
            *baud_rate = SERIAL_BAUD_RATE_460800;
            break;
        default:
            *baud_rate = MODEM_DEFAULT_BAUD_RATE;
            retval = NOT_OK;
            break;
    }
    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"Baud rate : %d",*baud_rate);
    return retval;
}

/* This function validates the flow control */
HDI_STATUS SHIM_isFlowControlValid (const char *flowctrl_str, uint32_t *flow_control)
{
    HDI_STATUS retval = OK;
    if ((strcmp(flowctrl_str,"SERIAL_FLOW_CONTROL_NONE"))==0)
    {
        *flow_control = SERIAL_FLOW_CONTROL_NONE;
    }
    else if ((strcmp(flowctrl_str,"SERIAL_FLOW_CONTROL_XON_XOFF"))==0)
    {
        *flow_control = SERIAL_FLOW_CONTROL_XON_XOFF;
    }
    else if ((strcmp(flowctrl_str,"SERIAL_FLOW_CONTROL_RTS_CTS"))==0)
    {
        *flow_control = SERIAL_FLOW_CONTROL_RTS_CTS;
    }
    else if ((strcmp(flowctrl_str,"SERIAL_FLOW_CONTROL_DSR_DTR"))==0)
    {
        *flow_control = SERIAL_FLOW_CONTROL_DSR_DTR;
    }
    else
    {
        *flow_control = MODEM_DEFAULT_FLOW_CONTROL;
        retval = NOT_OK;
    }

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_DEBUG_HIGH,"flow_control : %d",*flow_control);
    return retval;
}

    
/******************************************************************************
 * Function:      SHIM_modemOpenFifo()
 * Inputs:         filename, readfd, writefd.
 * Ouputs:        poll_timer
 * Returns:       
 * Description:  
 ******************************************************************************/
int SHIM_modemOpenFifo( char *filename,int *read_fd, int *write_fd)
{
    int  rv=-1;

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_ENTRY,"  ");

    rv = mkfifo((char *)filename, S_IRWXU);
    *read_fd = open((char*)filename, O_NONBLOCK|O_RDONLY);
    *write_fd = open((char*)filename, O_WRONLY);
    unlink((char*)filename);

    MODEM_DBG(FEATURE_MODEM_CONFIG,SHIM_LOG_INTERNAL_EXIT,"  ");
    return (rv);
}

