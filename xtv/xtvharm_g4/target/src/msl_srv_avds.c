/*
    Copyright (c) NDS Limited 2010
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
    * 
 */
 
/**
 *
 * MSL Services - Audio Video Detection Server Service Module 
 *
 *
 * @author Israel Fruchter
 * @version 1.0.0 Draft A
 * @date 07/12/2010
 *
 *
 */
 
/******************************************************************************\
  \Include files
\******************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <resolv.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <errno.h>
#include <ctype.h> /* for tolower */


#include "xstd.h" //O:\rbrook_msl_integration_gwp\CMS_INTEGRATION\msa\build\projects\fusion2\helper_libraries\network_helper\inc\nds\xstd.h

// project include files //
#include "system_common.h"
#include "system_common_avds.h"  //O:\rbrook_msl_integration_gwp\CMS_INTEGRATION\msa\build\components\system_libraries\systemcommon\inc\system_common.h
#include "systemconfig.h"   //O:\rbrook_msl_integration_gwp\CMS_INTEGRATION\msa\build\components\system_libraries\systemconfig\inc\systemconfig.h

#include "msl_srv_avds.h"

/******************************************************************************\
  \Definitions
\******************************************************************************/

static AVDS_RETURN              g_Current_return;   /**< @brief one global to hold returned info from AVDS  */
static DIAG_LOG_uiSegmentId_t   MslSrvAvdsDiagSeg;   /**< @brief Diag segment Id */
static int                      g_SocketDesc = -1;  /**< @brief one global of the Socket Descriptor for the AVDS Connection  */

/** @brief global AVDS server information  */
struct hostent* host;
struct addrinfo hints, *g_serverinfo;
#define MAX_SERVER_NAME 100
#define MAX_SERVER_PORT 10

#define PLATFROM    "platform_name=\""
#define VIDEO_INLET "video_inlet=\""
#define AUDIO_INLET "audio_inlet=\""

#define OUTLLET_TYPE "outlet_type=\""
#define DEINTERLACE "deinterlace=1"
#define SERVICE_NAME "service_name=\""

/** @brief Response parameters defines */
#define AVDS_VALUE_SEPRATOR  "="
#define AVDS_MAX_PARAMS_POSSIBLE 25
#define AVDS_PARAMS_DELIMETER " "

#define MSL_AVDS_CFG_FILE_NAME "msl_avds.cfg"
#define SERVER_SECTION "SERVER"
#define CONNECTION_SECTION "CONNECTION"
#define GLOBAL_SECTION "GLOBAL"

/** @brief macro for printing request return message */
#define print_answer(x) \
    if (g_Current_return.ack) DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("ack=%s",g_Current_return.ack)); \
    if (g_Current_return.session) DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("session=%s",g_Current_return.session)); \
    if (g_Current_return.result_text) DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("result_text=%s",g_Current_return.result_text)); \
    if (g_Current_return.frame_id) DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("frame_id=%s",g_Current_return.frame_id)); \
    if (!(g_Current_return.speed==EMPTY_RET_VALUE)) \
        DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("speed=%d",g_Current_return.speed)); \
    if (!(g_Current_return.duration_ms==EMPTY_RET_VALUE)) \
        DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("duration_ms=%d",g_Current_return.duration_ms)); \
    if (!(g_Current_return.session_id==EMPTY_RET_VALUE)) \
        DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("session_id=%d",g_Current_return.session_id)); \
    if (!(g_Current_return.result==EMPTY_RET_VALUE)) \
        DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("result=%d",g_Current_return.result)); \
    if (!(g_Current_return.session_result==EMPTY_RET_VALUE)) \
        DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("session_result=%d",g_Current_return.session_result)); \

char g_ServerAddress[MAX_SERVER_NAME] = "10.63.24.81"; 
char g_ServerPort[MAX_SERVER_PORT] = "50000";

/** @brief Maxismum buffer size, no malloc is using in this code , TODO: move this to .cfg file  */
#define MAX_BUFFER_SIZE     4096
static char g_Buffer[MAX_BUFFER_SIZE] = "\0";


/** @brief platfrom used for saving calibration .ini file  */
char  g_platfrom[MAX_SERVER_NAME] ="7335_yes";//"ManufacturerID_10_Mo";
/** @brief hardware connection selction  */
char g_video_inlet[MAX_SERVER_NAME] ="BMD0.Composite";
/** @brief hardware connection selction  */
char g_audio_inlet[MAX_SERVER_NAME] ="BMD0.LineIn";
/** @brief hardware connection selction type */
char g_outlet_type[MAX_SERVER_NAME] ="SCART";
/** @brief AVDS channel that is going to be used in next sessions */
char g_currentChannelName[MAX_SERVER_NAME] = "S102";//"S204";
/** @brief global connection selction type */
static bool g_IsConnected = false;
/** @brief global that controlled from API (AVDS_Enable) */
static bool g_IsAvdsEnabled = true; 
/** @brief global that controlled from CFG file */
static bool g_IsAvdsSupported = true; 
/** @brief global that enabled by AVDS channel name */
static bool g_IsAvdsChannelName = true;
/** @brief global tcp wait time in sec */
static uint32_t g_TCP_WaitTimeSec = 10; 
/** @brief global for saving current speed of playback */
static int32_t g_last_speed_used = 0;
/** @brief the path that AVDS logs are sent to, can be set with AVDS_SetLogsDestination*/
char g_logsDestination[MAX_SERVER_NAME] = "C:\\AVDS_Logs\\";

#define int2bytes(value, ret) \
    ret[3] = (char) value; \
    ret[2] = (char) (value >> 8u); \
    ret[1] = (char) (value >> 16u); \
    ret[0] = (char) (value >> 24u); \

#define CLEAN_RETURN_STRUCT() \
        do {\
        g_Current_return.ack =  NULL; \
        g_Current_return.session =  NULL; \
        g_Current_return.result_text = NULL; \
        g_Current_return.frame_id = NULL; \
        g_Current_return.session_id = EMPTY_RET_VALUE; \
        g_Current_return.result = EMPTY_RET_VALUE; \
        g_Current_return.speed = EMPTY_RET_VALUE; \
        g_Current_return.duration_ms = EMPTY_RET_VALUE; \
        g_Current_return.session_result = EMPTY_RET_VALUE; \
        } while(0)

#define HEADER_SIZE 4   /**< @brief header size in bytes */
#define HEADER "    \0" /**< @brief empty header for cleaning */

/** @brief macro for cleaning global header */
#define CLEAN_HEADER() strcpy((char*)g_Buffer, HEADER)

/** @brief macro for calulate request size and put it the header */
#define EMBED_REQUEST_LEN(len) \
    len = strlen( g_Buffer); \
    int2bytes( (len-HEADER_SIZE) , g_Buffer);

/** @brief macro for adding space to request  */    
#define ADD_SPACE  strncat((char*)g_Buffer, " ", sizeof(g_Buffer) - strlen((char*)g_Buffer) - 1)

/** @brief macro for string into reuqest  */   
#define APPEND_STRING(x) \
    strncat((char*)g_Buffer, (char*)x, sizeof(g_Buffer) - strlen((char*)g_Buffer) - 1); \
    ADD_SPACE;

/** @brief macro for string into reuqest  */   
#define APPEND_STRING_NO_SPACE(x) \
    strncat((char*)g_Buffer, (char*)x, sizeof(g_Buffer) - strlen((char*)g_Buffer) - 1);

/** @brief macro for adding parmerter and value into request  */     
#define APPEND_PARAMTER(param, val) \
    strncat((char*)g_Buffer, (char*)param, sizeof(g_Buffer) - strlen((char*)g_Buffer) - 1); \
    strncat((char*)g_Buffer, (char*)val, sizeof(g_Buffer) - strlen((char*)g_Buffer) - 1); \
    APPEND_STRING("\"");

/** @brief macro for adding parmerter and value into request, without appending quote in the end  */     
#define APPEND_PARAMTER_NO_CLOSE(param, val) \
    strncat((char*)g_Buffer, (char*)param, sizeof(g_Buffer) - strlen((char*)g_Buffer) - 1); \
    strncat((char*)g_Buffer, (char*)val, sizeof(g_Buffer) - strlen((char*)g_Buffer) - 1); 
    
/** @brief macro for removing a quotes mark from string and transform it to inteager  */
#define clean_value(value) atoi( replace_char(value, '"',' ' ,strlen(value) ) )    

// TODO: change all macro to be with do while loop
/******************************************************************************\
  \Private Function Delecartion
\******************************************************************************/
bool isAPICallPossible( char * session_name, unsigned long duration);
AVDS_STATUS avdsResultsCheck(void);
inline uint32_t four_bytes_to_uint32(char * in_bytes);
char * delete_char(char *src, char c, int len);
char * replace_char(char *src, char orig, char replace, int len);
void tokinize_param(char * str);
void tokinize_answer(char * str);
int send_all(int s, const void *buf, size_t len, int flags);
SYSTEM_STATUS AVDS_Connect( void );
SYSTEM_STATUS AVDS_Disconnect( void );
SYSTEM_STATUS AVDS_SendRequest(uint32_t len);
SYSTEM_STATUS AVDS_Setup_Session(void);
void CLEAN_SPACES(char * s);
/******************************************************************************\
  \Private Functions
\******************************************************************************/

/** @brief check if api can be called, also try to connect if server isn't connected */ 
bool isAPICallPossible(char * session_name, unsigned long duration) {
    SYSTEM_STATUS status = MSL_SRV_STATUS_OK;
    bool ret = (g_IsAvdsSupported && g_IsAvdsEnabled && g_IsAvdsChannelName);
	bool validSessionName = false;
	bool validDuration = false;
    
    DIAG_DECLARE_FUNCTION("isAPICallPossible");

	/* Checks if given session name valid to call AVDS API.*/
	if ((!strcmp(session_name,"PLAYBACK")) ||
		(!strcmp(session_name,"PLAYBACK_FROM_NAS")) ||
		(!strcmp(session_name,"LIVEVIEWING"))){
		validSessionName = true;
	}

	/* Checks if given duration length is long enough to call AVDS API. */
	if (duration > 4000){
		validDuration = true;
	}
	
    if ( ret && validSessionName && validDuration) {
        if (!g_IsConnected) {
            status = AVDS_Connect();
            if (! SYSTEM_STATUS_IS_OK(status) ){
				DIAG_LOG_ERROR(MslSrvAvdsDiagSeg, ("Failed to connect to server"));
				return false;
            }
        }
        return true; 
    }
    return false;
}
/** @brief convert 4 bytes into uint32, network order */   
inline uint32_t four_bytes_to_uint32(char * in_bytes){
    uint32_t ret = 0;
    
    ret |= (uint32_t) (in_bytes[0] & 0xFF);
    ret <<= 8;
    ret |= (uint32_t) (in_bytes[1] & 0xFF);
    ret <<= 8;
    ret |= (uint32_t) (in_bytes[2] & 0xFF);
    ret <<= 8;
    ret |= (uint32_t) (in_bytes[3] & 0xFF);
    return ret;
}
/** @brief replace spaces inside "" with undersocre ( _ ) */
void CLEAN_SPACES(char * s){
	char *p1 = s, *p2;
	p1=strchr(p1,'"');
	while(p1 && (*p1!=(char) 0)) {
		p2=strchr(p1+1,'"');
		while(p1 < p2) {
			if (*p1 == ' ') *p1 = '_';
			p1++;
		}
		p1=strchr(p2+1,'"');
	}
}
/**
 * Delete all occurrences of a character from a string
 *
 * The len parameter allows the function to work with non null terminated
 * strings and could also be considered a weak attempt at buffer overflow
 * protection.
 *
 * @note The original string is modified.
 *
 * @param[in] src   Pointer to string from which to remove characters
 * @param[in] c     Character to remove
 * @param[in] len   Max number of characters to process
 */
char * delete_char(char *src, char c, int len)
{
    char *dst;
    int i;

    // Do not remove NULL characters.
    if ( c == 0 )
        return NULL;

    // Small attempt to control a buffer overflow if the
    // the string is not null-terminated and a proper length
    // is not specified.
    if ( len <= 0 )
        len = MAX_BUFFER_SIZE;

    dst = src;

    for ( i = 0; i < len && *src != 0; i++, src++ )
    {
        if ( *src != c )
            *dst++ = *src;
    }

    // Ensure the string is null-terminated.
    *dst = 0;
    
    return src;
}

/** @brief find and repalce a char in string */   
char * replace_char(char *src, char orig, char replace, int len)
{
    char *dst;
    int i;

	DIAG_DECLARE_FUNCTION("replace_char");
	
    // Do not remove NULL characters.
    if ( orig == 0 )
        return NULL;
  
    // Small attempt to control a buffer overflow if the
    // the string is not null-terminated and a proper length
    // is not specified.
    if ( len <= 0 )
        len = MAX_BUFFER_SIZE;

    dst = src;

    for ( i = 0; (i < len) && (*src != 0); i++, src++ )
    {
        if ( *src == orig )
            *src = replace;
    }

    // Ensure the string is null-terminated.
    *src = 0;
//	DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("Returned string [%s].", dst));
    return dst;
}

/** @brief parse the parameters that can be in a request return message */      
void tokinize_param(char * str) {
    char *s = str;
    char *param = NULL;
    char *val = NULL;
    int i = 0;
    
    DIAG_DECLARE_FUNCTION("tokinize_param");
    
    param = strtok(s, AVDS_VALUE_SEPRATOR);
    val = strtok(NULL, AVDS_VALUE_SEPRATOR);
    
    // Keep lower case no matter how the api looks
    for (i=0;i<strlen(param);i++) { param[i] = (char)tolower((int)param[i]); }

	/* This if-else order is very important because "result" string appears in a few arrived params.    	*/
	/* Therefore before we actually want to check for the "result" param, we must make sure that all       	*/
	/* other params which include "result" string have been filtered out before we get to the original one. 	*/
	
    if (strstr(param,"ack")) 
        { g_Current_return.ack = val; }
    else if (strstr(param,"session_result_text"))
        { /* NOOP*/ }
	else if (strstr(param,"testresultmsg")) 	/* Searching for "testresultmsg" in param, enters in if found a match */
        { /* NOOP*/ }
	else if (strstr(param,"sync_analysis_textual_result"))
        { /* NOOP*/ }
    else if (strstr(param,"session_state")) 
        { g_Current_return.session_state = val; }
    else if (strstr(param,"session_result")) 
        { g_Current_return.session_result = clean_value(val);} 
    else if (strstr(param,"session_id"))  
        { g_Current_return.session_id = clean_value(val); }
    else if (strstr(param,"session_name"))  
        { g_Current_return.session = val; }
    else if (strstr(param,"result_text"))  
        { g_Current_return.result_text = val; }
    else if (strstr(param,"result")) 			/* Searching for result" in param, enters in if found a match. */
        { g_Current_return.result = clean_value(val);
//			DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("post result [%d] and param [%s]", g_Current_return.result, param));
	}
    else if (strstr(param,"speed")) 
        { g_Current_return.speed = clean_value(val); }
    else if (strstr(param,"duration_ms")) 
        { g_Current_return.duration_ms = clean_value(val); }
    else if (strstr(param,"lastimageid_id")) 
        { g_Current_return.frame_id = val; }   
}
/** @brief parse request return message */ 
void tokinize_answer(char * str) {
    char *s = str;
    char *t = NULL; 
    char *params[AVDS_MAX_PARAMS_POSSIBLE];
    int i = 0; 
    int j=0;
    
    DIAG_DECLARE_FUNCTION("tokinize_answer");
    
    while ((t = strtok(s, AVDS_PARAMS_DELIMETER)) != NULL) {
        s = NULL;
        params[i] = t;
        i++;
    }
    for (j=0; j<i; j++) {
        tokinize_param(params[j]);
    }
}

AVDS_STATUS avdsResultsCheck(void)
{
	AVDS_STATUS overall_result = AVDS_OK;

	DIAG_DECLARE_FUNCTION("avdsResultsCheck");

	if ((g_Current_return.session_result == -1) || (g_Current_return.result == -1)){
		overall_result = AVDS_ERROR;
	}else{
		if ((g_Current_return.session_result == 0) && (g_Current_return.result == 0)){
			overall_result = AVDS_OK;
		}else{
			overall_result = AVDS_WARNING;
		}
	}
	
	return overall_result;
}

/*=============================================================================*/
SYSTEM_STATUS AVDS_Setup_Session(void)
{
    DIAG_DECLARE_FUNCTION("AVDS_Setup_Session");
    
    CLEAN_HEADER();
        
    APPEND_PARAMTER(PLATFROM, g_platfrom);
    APPEND_PARAMTER(VIDEO_INLET, g_video_inlet);
    APPEND_PARAMTER(AUDIO_INLET, g_audio_inlet);
    APPEND_PARAMTER(OUTLLET_TYPE, g_outlet_type);
    APPEND_STRING(DEINTERLACE);
    APPEND_PARAMTER(SERVICE_NAME, g_currentChannelName);
        
    DIAG_LOG_INFO(MslSrvAvdsDiagSeg,(" platform = %s, video_inlet = %s, outlet_type= %s", g_platfrom, g_video_inlet, g_outlet_type));

    return MSL_SRV_STATUS_OK;
}

SYSTEM_STATUS AVDS_Connect( void )
{
    DIAG_DECLARE_FUNCTION("AVDS_Connect");

    DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("AVDS_Connect called"));
   
    host = gethostbyname((char*) g_ServerAddress);
    DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("Server %s has IP address = %s", g_ServerAddress,
        (char* )host->h_name));
        
    memset(&hints, 0, sizeof(hints) );
//    DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("after memset"));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

//    DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("before getaddrinfo"));
    getaddrinfo((char*)g_ServerAddress, (char*)g_ServerPort, &hints, &g_serverinfo);

//    DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("after getaddrinfo"));
    g_SocketDesc = socket(g_serverinfo->ai_family, 
        g_serverinfo->ai_socktype, 
        g_serverinfo->ai_protocol); /* create socket */
    if ( g_SocketDesc < 0 ) {
        DIAG_LOG_FATAL(MslSrvAvdsDiagSeg,("Failed to create a socket "));
        return MSL_SRV_STATUS_NOT_OK;
    }

//    DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("after getaddrinfo"));
    /*---If connection successful, send the message and read results---*/
    if ( connect(g_SocketDesc, g_serverinfo->ai_addr, g_serverinfo->ai_addrlen) == 0)
    {    
        g_IsConnected = true;
    }
    else {
        DIAG_LOG_FATAL(MslSrvAvdsDiagSeg,("Failed to connect: error [%s]", strerror(errno)));
        return MSL_SRV_STATUS_NOT_OK;
    }
//    DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("after connect"));
    return MSL_SRV_STATUS_OK; 
}

SYSTEM_STATUS AVDS_Disconnect( void )
{
    DIAG_DECLARE_FUNCTION("AVDS_Disconnect");
    if (g_IsConnected) {
		freeaddrinfo(g_serverinfo); // all done with this structure

    	close(g_SocketDesc);
    	g_IsConnected = false;
		DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("Disconnected from AVDS server..."));
	} else {
//        DIAG_LOG_WARN(MslSrvAvdsDiagSeg,("trying to disconnect, when not connected"));
    }
    return MSL_SRV_STATUS_OK;
}
/** @brief send all the message buffer in a loop */ 
int send_all(int s, const void *buf, size_t len, int flags) {
    int ret = 0;
    int bytes_remaining;
    DIAG_DECLARE_FUNCTION("send_all");

    bytes_remaining = len;
    while (bytes_remaining > 0) {
        ret = send(g_SocketDesc, &g_Buffer[bytes_remaining-len],  bytes_remaining, 0);
        if (ret > 0) {
            bytes_remaining = bytes_remaining - ret;
        } else {
            DIAG_LOG_ERROR(MslSrvAvdsDiagSeg,("couldn't send : error [%s]", strerror(errno) ));
            return -1;
        }
    }
    return len;
}
 /*=============================================================================*/   
SYSTEM_STATUS AVDS_SendRequest(uint32_t len)
{
    int32_t ret = 0;
    
    char response_string[MAX_BUFFER_SIZE];
    int32_t bytes_remaining = 0;
    int32_t msg_size = 0;
    struct timeval tv;
    fd_set readfds;

    DIAG_DECLARE_FUNCTION("AVDS_SendRequest");
    
    /* TODO: think what the timeout should be */
    tv.tv_sec = g_TCP_WaitTimeSec;
    tv.tv_usec = 0;
        
    CLEAN_RETURN_STRUCT();
    
    DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("msg=** %s ** len=%d", (char*)g_Buffer + 4 ,len));
    
    /* send the message */
    ret = send_all(g_SocketDesc, g_Buffer,   len, 0);
    if (ret < 0) { 
        return MSL_SRV_STATUS_NOT_OK; 
    }
        
    /* wait for return message length header  */
    FD_ZERO(&readfds);
    FD_SET(g_SocketDesc, &readfds);
    
    ret = select(g_SocketDesc+1, &readfds, NULL, NULL, &tv);
    if ((ret > 0) && FD_ISSET(g_SocketDesc, &readfds) ) {
        ret = recv(g_SocketDesc, response_string, HEADER_SIZE ,  0);
    DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("ret=%d", ret));
        msg_size = four_bytes_to_uint32(response_string);
        bytes_remaining =  msg_size;      
    } else {
        DIAG_LOG_ERROR(MslSrvAvdsDiagSeg,("select return with no data : error [%s]", strerror(errno) ));
        return MSL_SRV_STATUS_NOT_OK;
    }
    DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("msg_size=%d in header", msg_size));
    /* wait for return message body a recv all of it*/
    while (bytes_remaining > 0) {
        FD_ZERO(&readfds);
        FD_SET(g_SocketDesc, &readfds);
        ret = select(g_SocketDesc+1, &readfds, NULL, NULL, &tv);
    if ( (ret > 0) && FD_ISSET(g_SocketDesc, &readfds) ) { 
            ret = recv(g_SocketDesc, &response_string[msg_size - bytes_remaining] , len,  0);
            if (ret < 0) {
                DIAG_LOG_ERROR(MslSrvAvdsDiagSeg,("couldn't recv : error [%s]", strerror(errno) ));
                return MSL_SRV_STATUS_NOT_OK;
            } else {
                bytes_remaining = bytes_remaining - ret;
            }
        } else {
            DIAG_LOG_ERROR(MslSrvAvdsDiagSeg,("couldn't select : error [%s]", strerror(errno) ));
            return MSL_SRV_STATUS_NOT_OK;
        }
    }
    /* if all message received handle msg */
    if (ret >= 0) {
			CLEAN_SPACES(response_string);
			DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("msg=%s, msg_size=%d", response_string, msg_size));
			tokinize_answer(response_string);
			print_answer(response_string);
			//AVDS_Disconnect();
            return MSL_SRV_STATUS_OK;
    } else {
			DIAG_LOG_ERROR(MslSrvAvdsDiagSeg,("couldn't recv : error [%s]", strerror(errno) ));
		}
    
    return MSL_SRV_STATUS_NOT_OK;
}

/******************************************************************************\
  \Public Functions
\******************************************************************************/

SYSTEM_STATUS MSL_SRV_AVDS_Init(DIAG_LOG_uiSegmentId_t diagSegmentId)
{
	SYSTEM_STATUS     status = MSL_SRV_STATUS_OK;
    DIAG_DECLARE_FUNCTION("MSL_SRV_AVDS_Init");
    
    MslSrvAvdsDiagSeg = diagSegmentId;
    DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("MSL_SRV_AVDS_Init called"));

    status = AVDS_ReadConfigFile( );
    MSL_CHECK_STATUS((MslSrvAvdsDiagSeg),("Failed to read cfg file"),(status));
	
    return MSL_SRV_STATUS_OK;
}
/*=============================================================================*/

SYSTEM_STATUS AVDS_Start_Session(char * session_name,
									AVDS_SESSION_TYPE session_type,
									int32_t expected_speed,
									int32_t delay_mili_sec)
{ 
    
    uint32_t 				len = 0;
    SYSTEM_STATUS         	status = MSL_SRV_STATUS_OK;
	bool					isGHN = false;
    
    #define RUN_SESSION "action=\"RunSession\""
    #define SPEED_PRESET "speed_preset_name=\""
    #define CHECK_SPEED_SESSION  "session=\"CheckSpeed\""
    #define SESSION_NAME "session_name=\""
    #define CHECK_DURATION "time=\"60\""
    #define WORKING_FOLDER "working_folder=\".\\"
    #define GRAB_SESSION "session=GrabSave"
	#define ENABLELOOPBACKANALYSIS "EnableLoopBackAnalysis=\"1\""
    DIAG_DECLARE_FUNCTION("AVDS_Start_Session");
    
    /* check if can call api */
    if ( !isAPICallPossible(session_name, 10000) ) {
        /* false ok, for not to fail the test */
        DIAG_LOG_WARN(MslSrvAvdsDiagSeg,("AVDS isn't enabled"));
        return MSL_SRV_STATUS_OK;
    }

	DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("AVDS_Start_Session: name[%s], type[%d]",session_name, session_type));

	if (strcmp(session_name,"PLAYBACK_FROM_NAS") == 0){
		isGHN = true;
	}
    
	/* usleep is in microseconds. 
	   TODO - use sleep MSL service (when it will be deliver) instead of usleep */
	usleep(delay_mili_sec*1000);

    /* Setup the session data (i.e. read it from config file)  */  
    status= AVDS_Setup_Session();
    MSL_CHECK_STATUS((MslSrvAvdsDiagSeg),("Failed to AVDS_Setup_Session"),(status));
    
    /* build the rest of the session request */
    APPEND_STRING(RUN_SESSION);
	APPEND_STRING(ENABLELOOPBACKANALYSIS);
    APPEND_PARAMTER(SESSION_NAME, session_name);
    /* adding the folder to save results to "session_speed" i.e. "PLAYBACK_x12000"*/
    APPEND_PARAMTER_NO_CLOSE(WORKING_FOLDER, session_name);
    APPEND_STRING_NO_SPACE("_");
	
	if (isGHN){
		APPEND_STRING_NO_SPACE(SPEED_TO_PRESET_GHN(expected_speed));
	}else{
		APPEND_STRING_NO_SPACE(SPEED_TO_PRESET(expected_speed));
	}

    APPEND_STRING("\\\"");
    
    if (session_type == CheckSpeed) {
        APPEND_STRING(CHECK_SPEED_SESSION);
        /* check if need to take preset from memory */ 
        if (expected_speed == USE_SAME_SPEED_AS_BEFORE) {		
			if (isGHN){
				APPEND_PARAMTER(SPEED_PRESET, SPEED_TO_PRESET_GHN(g_last_speed_used));
			}else{
				APPEND_PARAMTER(SPEED_PRESET, SPEED_TO_PRESET(g_last_speed_used));
			}
        }else{
        	if (isGHN){
				APPEND_PARAMTER(SPEED_PRESET, SPEED_TO_PRESET_GHN(expected_speed));
			}else{
				APPEND_PARAMTER(SPEED_PRESET, SPEED_TO_PRESET(expected_speed));
			}
            g_last_speed_used = expected_speed;
        }

		DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("AVDS expects for speed [%d].", g_last_speed_used));
	
    } else if (session_type == Calibartion) {
        DIAG_LOG_ERROR(MslSrvAvdsDiagSeg,("Not Supported yet..."));
        return MSL_SRV_STATUS_NOT_OK;
    }
    else if (session_type == GrabDetect) {
        DIAG_LOG_ERROR(MslSrvAvdsDiagSeg,("Not Supported yet..."));
        return MSL_SRV_STATUS_NOT_OK;
    }
    else if (session_type == GrabSave) {
        APPEND_STRING(GRAB_SESSION);
    }
    
    EMBED_REQUEST_LEN(len);
    AVDS_SendRequest(len);
    
    return MSL_SRV_STATUS_OK;
}
/*=============================================================================*/    
SYSTEM_STATUS AVDS_Stop_Session(char * session_name)
{
    uint32_t len = 0;
    SYSTEM_STATUS    status = MSL_SRV_STATUS_OK;
        
    DIAG_DECLARE_FUNCTION("AVDS_Stop_Session");    
    
    /* check if can call api */
    if ( !isAPICallPossible(session_name, 10000) ) {
        /* false ok, for not to fail the test */
        DIAG_LOG_WARN(MslSrvAvdsDiagSeg,("AVDS isn't enabled"));
        return MSL_SRV_STATUS_OK;
    }
	//TODO: define where to save log to
    #define SHARED_FOLDER "SharedFolder=\""
    #define STOP_SESSION "action=\"Stop\""
    CLEAN_HEADER();
    APPEND_STRING(STOP_SESSION);
    APPEND_PARAMTER(SHARED_FOLDER, g_logsDestination);
    
    EMBED_REQUEST_LEN(len);
    AVDS_SendRequest(len);
    return status;
}
/*=============================================================================*/
SYSTEM_STATUS AVDS_Query_Speed(char * session_name, int32_t * speed)
{
    uint32_t len = 0;   
    SYSTEM_STATUS    status = MSL_SRV_STATUS_OK;
       
    DIAG_DECLARE_FUNCTION("AVDS_Query_Speed");
    
    /* check if can call api */
    if ( !isAPICallPossible(session_name, 10000) ) {
        /* false ok, for not to fail the test */
        DIAG_LOG_WARN(MslSrvAvdsDiagSeg,("AVDS isn't enabled"));
        return MSL_SRV_STATUS_OK;
    }
    
    #define QUERY_SPEED "action=\"RunQuery\" query=\"CheckSpeed\""
    #define SESSION_NAME "session_name=\""
    
    CLEAN_HEADER();
    APPEND_STRING(QUERY_SPEED);
    EMBED_REQUEST_LEN(len);
    AVDS_SendRequest(len);
	/* check if speed was returned */
	if (g_Current_return.speed == EMPTY_RET_VALUE) {
		DIAG_LOG_ERROR(MslSrvAvdsDiagSeg, ("speed wasn't reutrned"));
		status = MSL_SRV_STATUS_NOT_OK;
	} else{
    (*speed) = g_Current_return.speed;
    DIAG_LOG_INFO(MslSrvAvdsDiagSeg, ("the speed is: %d",g_Current_return.speed));
    }
    return status;
}
/*=============================================================================*/
SYSTEM_STATUS AVDS_Query_CurrentFrameID(char * session_name, uint32_t * frame_id)
{
    uint32_t len = 0;
    uint32_t ret_val = 0;
    char * frame_id_str = NULL;
    SYSTEM_STATUS    status = MSL_SRV_STATUS_OK;
    
    DIAG_DECLARE_FUNCTION("AVDS_Query_CurrentFrameID");
    
    /* check if can call api */
    if ( !isAPICallPossible(session_name, 10000) ) {
        /* false ok, for not to fail the test */
        DIAG_LOG_WARN(MslSrvAvdsDiagSeg,("AVDS isn't enabled"));
        return MSL_SRV_STATUS_OK;
    }
    
    #define QUERY_CURRENT_FRAME "action=\"RunQuery\" query=\"GetLastFrameId\""
    #define SESSION_NAME "session_name=\""
    
    CLEAN_HEADER();
    APPEND_STRING(QUERY_CURRENT_FRAME);
    APPEND_PARAMTER(SESSION_NAME, session_name);
    EMBED_REQUEST_LEN(len);

    AVDS_SendRequest(len);
    /* if found frame_id and covert it to return value int */
    if (g_Current_return.frame_id) {
        /* skipping the " of the frame_id_str */
        frame_id_str = strtok((char*) g_Current_return.frame_id + 1, "-");
        if (frame_id_str) {
            ret_val = atoi(frame_id_str);
            
            if (ret_val != 0) {
                (*frame_id) = ret_val; 
                return status;
            }
        }
    } 
    DIAG_LOG_ERROR(MslSrvAvdsDiagSeg,("Failed to get current frame"));
    return MSL_SRV_STATUS_NOT_OK;
}

SYSTEM_STATUS AVDS_Query_Python(char * session_name, unsigned long duration, AVDS_STATUS stat, char * script_name ) /* script_name should be the python's script name without *.py*/
{
    uint32_t 		len = 0;   
    AVDS_STATUS 	video_status = AVDS_OK;
    AVDS_STATUS 	audio_status = AVDS_OK;
	char 			str_duration[10];
    
    DIAG_DECLARE_FUNCTION("AVDS_Query_Python");
    
    /* check if can call api */
    if ( !isAPICallPossible(session_name, duration) ) {
        /* false ok, for not to fail the test */
        DIAG_LOG_WARN(MslSrvAvdsDiagSeg,("AVDS isn't enabled"));
        return MSL_SRV_STATUS_OK;
    }
    #define QUERY_PYTHON "action=\"RunQuery\" query=\"Python\""
    #define SESSION_NAME "session_name=\""
    #define SCRIPT_NAME "python_script=\""
	#define DURATION "duration=\""

	sprintf(str_duration,"%lu",duration);

	if ((g_last_speed_used == 1000) && (stat != AVDS_ERROR)){
		CLEAN_HEADER();
    	APPEND_STRING(QUERY_PYTHON);
    	APPEND_PARAMTER(SCRIPT_NAME, script_name);
    	APPEND_PARAMTER(SESSION_NAME, session_name);
		APPEND_PARAMTER(DURATION, &str_duration[0]);
	
    	EMBED_REQUEST_LEN(len);
    	AVDS_SendRequest(len);

		if (strcmp(script_name, "process_audio_beep") == 0){
			DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("Processed audio by process_audio_beep.py script. Given audio duration: = [%s] msec.", str_duration));

			audio_status = avdsResultsCheck();

			DIAG_LOG_INFO(MslSrvAvdsDiagSeg, ("Audio status=%s", AVDS_STATUS_2_STR(audio_status)));
		} else{
			DIAG_LOG_WARN(MslSrvAvdsDiagSeg,("No such python script available."));
			audio_status = AVDS_ERROR;
		}

		if ((audio_status == AVDS_OK) && (video_status == AVDS_OK)){
			DIAG_LOG_INFO(MslSrvAvdsDiagSeg, ("AVDS Query Python PASSED!"));
   		} else{
			DIAG_LOG_ERROR(MslSrvAvdsDiagSeg, ("AVDS Query Python FAILED!"));
    	}
	}else{
		DIAG_LOG_WARN(MslSrvAvdsDiagSeg,("AVDS_Query_Python() skipped the run."));
	}
	
	return MSL_SRV_STATUS_OK;
}

SYSTEM_STATUS AVDS_Query_Status(char * session_name, unsigned long duration, AVDS_STATUS * ret_status)
{
    uint32_t len = 0;   
    AVDS_STATUS video_status = AVDS_OK;
    AVDS_STATUS av_sync_status = AVDS_OK;
    uint32_t temp_timout = 0;
    
    DIAG_DECLARE_FUNCTION("AVDS_Query_Status");
    
    /* check if can call api */
    if ( !isAPICallPossible(session_name, duration) ) {
        /* false ok, for not to fail the test */
        DIAG_LOG_WARN(MslSrvAvdsDiagSeg,("AVDS isn't enabled"));
        (* ret_status) = AVDS_OK;
        return MSL_SRV_STATUS_OK;
    }
    
    #define QUERY_STATUS "action=\"RunQuery\" query=\"CheckSpeed\""
    #define SESSION_NAME "session_name=\""
    
    CLEAN_HEADER();
    APPEND_STRING(QUERY_STATUS);
    APPEND_PARAMTER(SESSION_NAME, session_name);
    EMBED_REQUEST_LEN(len);
    AVDS_SendRequest(len);

	video_status = avdsResultsCheck();
    
    DIAG_LOG_INFO(MslSrvAvdsDiagSeg, ("Video status=%s", AVDS_STATUS_2_STR(video_status)));
    
    if (g_last_speed_used == 1000)
    {
        DIAG_LOG_INFO(MslSrvAvdsDiagSeg, ("Checking Audio as well"));
        // changing timeout for this query casue it might take too long
        temp_timout = g_TCP_WaitTimeSec;
        g_TCP_WaitTimeSec = 60;
    
        len = 0;
        #define QUERY_AUDIO_SYNC "action=\"RunQuery\" query=\"SyncAnalysis\""
        #define AV_SYNC_THRESHOLDS "av_sync_threshold=\"100000\" av_diff_threshold=\"100000\""
        #define AV_SYNC_EXTRA_PARAMS "analysis_files_path=\".\\SyncAnalysisRef\\"
        CLEAN_HEADER();
        APPEND_STRING(QUERY_AUDIO_SYNC);
        APPEND_PARAMTER(SESSION_NAME, session_name);
        APPEND_STRING(AV_SYNC_THRESHOLDS);
        APPEND_PARAMTER_NO_CLOSE(AV_SYNC_EXTRA_PARAMS, g_currentChannelName);
        APPEND_STRING("c\\\"");
        EMBED_REQUEST_LEN(len);
        AVDS_SendRequest(len);
        
        // revert the timeout back
        g_TCP_WaitTimeSec = temp_timout;

		av_sync_status = avdsResultsCheck();
        
        DIAG_LOG_INFO(MslSrvAvdsDiagSeg, ("Audio status=%s", AVDS_STATUS_2_STR(av_sync_status)));
    }
    
    if ((video_status == AVDS_OK) && (av_sync_status == AVDS_OK)) {
        (* ret_status) = AVDS_OK;
		DIAG_LOG_INFO(MslSrvAvdsDiagSeg, ("AVDS PASSED! [status = %s]", AVDS_STATUS_2_STR(*ret_status)));
    }else if ((video_status != AVDS_ERROR) && (av_sync_status != AVDS_ERROR)){
    	(* ret_status) = AVDS_WARNING;
    	DIAG_LOG_WARN(MslSrvAvdsDiagSeg,("AVDS WARNING!"));
    }else{
    	(* ret_status) = AVDS_ERROR;
		DIAG_LOG_ERROR(MslSrvAvdsDiagSeg, ("AVDS ERROR!"));
    }
	return MSL_SRV_STATUS_OK;
}


/*=============================================================================*/

SYSTEM_STATUS AVDS_ReadConfigFile(void)
{
    SYSTEM_STATUS                	status = MSL_SRV_STATUS_OK;
    SYSTEMCONFIG_HANDLE            	fileHandle;
    uint32_t                   		size = 0;
	
    DIAG_DECLARE_FUNCTION("AVDS_ReadConfigFile");
    
    status = SYSTEMCONFIG_OpenFile(MSL_AVDS_CFG_FILE_NAME, &fileHandle);
    MSL_CHECK_STATUS((MslSrvAvdsDiagSeg),("failed to open MSL AVDS Config file: %s", MSL_AVDS_CFG_FILE_NAME),(status));

    DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("AVDS_ReadConfigFile called"));
    size = MAX_SERVER_NAME;
    status = SYSTEMCONFIG_GetStringValue ( fileHandle, SERVER_SECTION, 
        "name", &size , g_ServerAddress);
    MSL_CHECK_STATUS((MslSrvAvdsDiagSeg),("Failed value for name in section [%s]", SERVER_SECTION),(status));
    
    size = MAX_SERVER_PORT;
    status = SYSTEMCONFIG_GetStringValue ( fileHandle, SERVER_SECTION, 
        "port", &size, g_ServerPort);
    MSL_CHECK_STATUS((MslSrvAvdsDiagSeg),("Failed value for port in section [%s]", SERVER_SECTION),(status));

    size = MAX_SERVER_NAME;
    status = SYSTEMCONFIG_GetStringValue ( fileHandle, CONNECTION_SECTION, 
        "platfrom", &size , g_platfrom);
    MSL_CHECK_STATUS((MslSrvAvdsDiagSeg),("Failed value for platfrom in section [%s]", CONNECTION_SECTION),(status));

    size = MAX_SERVER_NAME;
    status = SYSTEMCONFIG_GetStringValue ( fileHandle, CONNECTION_SECTION, 
        "video_inlet", &size , g_video_inlet);
    MSL_CHECK_STATUS((MslSrvAvdsDiagSeg),("Failed value for video_inlet in section [%s]", CONNECTION_SECTION),(status));

    size = MAX_SERVER_NAME;
    status = SYSTEMCONFIG_GetStringValue ( fileHandle, CONNECTION_SECTION, 
        "audio_inlet", &size , g_audio_inlet);
    MSL_CHECK_STATUS((MslSrvAvdsDiagSeg),("Failed value for audio_inlet in section [%s]", CONNECTION_SECTION),(status));

    size = MAX_SERVER_NAME;
    status = SYSTEMCONFIG_GetStringValue ( fileHandle, CONNECTION_SECTION, 
        "outlet_type", &size , g_outlet_type);
    MSL_CHECK_STATUS((MslSrvAvdsDiagSeg),("Failed value for outlet_type in section [%s]", CONNECTION_SECTION),(status));

    status = SYSTEMCONFIG_GetBooleanValue( fileHandle, GLOBAL_SECTION, 
        "supported", &g_IsAvdsSupported);
    MSL_CHECK_STATUS((MslSrvAvdsDiagSeg),("Failed value for supported in section [%s]", GLOBAL_SECTION),(status));
    
    // status = SYSTEMCONFIG_GetIntegerValue( fileHandle, GLOBAL_SECTION, 
    //    "tcp_wait_time", &g_TCP_WaitTimeSec);
    MSL_CHECK_STATUS((MslSrvAvdsDiagSeg),("Failed value for supported in section [%s]", GLOBAL_SECTION),(status));

    status = SYSTEMCONFIG_CloseFile(fileHandle);
    MSL_CHECK_STATUS((MslSrvAvdsDiagSeg),("failed to close config file %s, SYSTEMCONFIG_CloseFile",
        MSL_AVDS_CFG_FILE_NAME),(status));
	
    DIAG_LOG_INFO(MslSrvAvdsDiagSeg,("AVDS_ReadConfigFile Ended"));
    return status;  
}

SYSTEM_STATUS AVDS_Enable(bool active)
{
    DIAG_DECLARE_FUNCTION("AVDS_Enable");
    
    g_IsAvdsEnabled = active;
    DIAG_LOG_INFO(MslSrvAvdsDiagSeg, ("active=%d", active));
    
    return MSL_SRV_STATUS_OK;
}

SYSTEM_STATUS AVDS_SetChannel(char * channel_name)
{
	DIAG_DECLARE_FUNCTION("AVDS_SetChannel");

	if (strcmp(channel_name, "no_avds") != 0){
		strcpy( g_currentChannelName, channel_name );
		DIAG_LOG_INFO(MslSrvAvdsDiagSeg, ("AVDS channel=[%s]", g_currentChannelName));
		g_IsAvdsChannelName = true;
	}
	else{
		g_IsAvdsChannelName = false;
		DIAG_LOG_WARN(MslSrvAvdsDiagSeg,("Not AVDS channel. Disabling AVDS test run."));
	}

	return MSL_SRV_STATUS_OK;
}

SYSTEM_STATUS AVDS_SetLogsDestination(char * destination)
{
	DIAG_DECLARE_FUNCTION("AVDS_SetLogsDestination");
	
	strcpy( g_logsDestination, destination );
	DIAG_LOG_INFO(MslSrvAvdsDiagSeg, ("destination=%s", destination));
	return MSL_SRV_STATUS_OK;
}

