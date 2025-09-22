/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the license that you have entered into with NDS Limited.
Use of this material without an express license from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*
 * Usage in MSL services:
 * 1. Start Live/Playback: after MSL started live/playback
 * 		 
 * 		 ret = AVDS_Start_Session(session_id, CheckSpeed, 1000, 500);
 * 
 * 2. Stop Live/Playback : before MSL stops live/playback
 * 
 *  	ret = AVDS_Stop_Session(session_id);
 *    ret = AVDS_Query_Status(session_id, &session_status);
 * 
 * 3. Change Speed : before changing speed
 * 
 *  	ret = AVDS_Stop_Session(session_id);
 *    ret = AVDS_Query_Status(session_id, &session_status);
 * 
 * 4. Change Speed : after changing speed
 * 
 *      ret = AVDS_Start_Session(session_id, CheckSpeed, 30000, 500 );
 * 
 * 5. Set position: before as in #4 , after:
 * 		 
 *      ret = AVDS_Start_Session(session_id, CheckSpeed, USE_SAME_SPEED_AS_BEFORE, 500 );
 * 
 * Activation Control:
 *		via API: AVDS_Enable(true/false);
 * 		via CFG file: supported in [SERVER] 
 * 
 * Config file sample:
 *	[GLOBAL]
 *	supported=TRUE
 *	tcp_wait_time=10 # wait time before each recv call  
 *	[SERVER]
 *	name="10.63.116.1" # could use dns name also
 *	port="1234"
 *
 *	[CONNECTION]
 *	platfrom="ManufacturerID_10_Mo"
 *	video_inlet="BMD0.Composite"
 *	audio_inlet="BMD0.HDMIAudio"
 *	outlet_type="SCART"

 * Issues: 
 * 	1. can we use macros in LabRat ? casue we need to decide where to convert speed numbers to presets
 * 		workable soultion can that we change API to numbers only, and the mapping to presets is in the code only
 *  2. how do we treat warning ? print them out in log, and send o.k. to labrat, are there warning is labrat ?
 *  3. AVDS_Query_Python, is currently very limited, the only thing relvent exposed to python are the log files,
 * 		it might be usable to integrate code from FrameHunter, when it's need for Dyanmic. 
 */
#ifndef MSL_SRV_AVDS_H_
#define MSL_SRV_AVDS_H_

/*****************************************************************************\
Include files
\*****************************************************************************/
#include <stdint.h>
 //AVI
#include "system_common_avds.h" //O:\rbrook_msl_integration_gwp\CMS_INTEGRATION\msa\build\components\system_libraries\systemcommon\inc\system_common.h
#include "diag_log.h"      //O:\rbrook_msl_integration_gwp\CMS_INTEGRATION\msa\build\components\system_libraries\diag\inc\diag_log.h
#include "msl_srv.h"       //O:\rbrook_msl_integration_gwp\CMS_INTEGRATION\msa\build\integration\msl\inc\msl_srv.h
#include "mcm_common.h"    //O:\rbrook_msl_integration_gwp\CMS_INTEGRATION\msa\build\components\system_libraries\systemconfig\inc\systemconfig.h


/*****************************************************************************\
  Definitions
\*****************************************************************************/

#define EMPTY_RET_VALUE -1111

/** @brief session type supported by AVDS Server   */
typedef enum AVDS_SESSION_TYPE_ {
    Calibartion,
    GrabDetect,
    CheckSpeed,
    GrabSave,
} AVDS_SESSION_TYPE;

/** @brief holds session inforamtion   */
typedef struct AVDS_SESSION_ {
    char * session_name;
    AVDS_SESSION_TYPE type;
} AVDS_SESSION;

/** @brief holds the return value from AVDS  */
typedef enum AVDS_STATUS_ {
   AVDS_EMPTY = EMPTY_RET_VALUE,
   AVDS_ERROR = -1,
   AVDS_OK	  = 0,
   AVDS_WARNING = 1 //TODO: check real warning status from AVDS server
} AVDS_STATUS;

#define AVDS_STATUS_2_STR(x) \
	(x==AVDS_ERROR) 	? "AVDS_ERROR" 	: \
	(x==AVDS_OK) 		? "AVDS_OK" 	: \
	(x==AVDS_WARNING) 	? "AVDS_WARNING": \
	(x==AVDS_EMPTY) 	? "AVDS_EMPTY" 	: \
	"UNKNOWN_AVDS_STATUS"
	
/** @brief convert speed to presets  */
#define SPEED_TO_PRESET(x) \
	(x==500) 	? (char*) "x500":	\
	(x==1000) 	? (char*) "x1000":	\
	(x==2000) 	? (char*) "x2000":	\
	(x==4000) 	? (char*) "x4000":	\
	(x==6000) 	? (char*) "x6000":	\
	(x==12000) 	? (char*) "x12000_I":	\
	(x==30000) 	? (char*) "x30000_I":	\
	(x==-1000) 	? (char*) "x-1000_I":	\
	(x==-2000) 	? (char*) "x-2000_I":	\
	(x==-4000) 	? (char*) "x-4000_I":	\
	(x==-6000) 	? (char*) "x-6000_I":	\
	(x==-12000)	? (char*) "x-12000_I":\
	(x==-30000) ? (char*) "x-30000_I":\
	(x==0) 		? (char*) "PAUSE":	\
	(x==USE_SAME_SPEED_AS_BEFORE) 		? (char*) "USE_SAME_SPEED_AS_BEFORE":	\
	(char*) "NO_SUCH_PRESET"
//TODO: add more needed presets as needed

/** @brief convert speed to GHN presets  */
#define SPEED_TO_PRESET_GHN(x) \
	(x==1000) 	? (char*) "x1000":	\
	(x==2000) 	? (char*) "x2000":	\
	(x==4000) 	? (char*) "ghn4000":	\
	(x==6000) 	? (char*) "ghn6000":	\
	(x==12000) 	? (char*) "ghn12000":	\
	(x==30000) 	? (char*) "ghn30000":	\
	(x==-2000) 	? (char*) "ghn-2000":	\
	(x==-4000) 	? (char*) "ghn-4000":	\
	(x==-6000) 	? (char*) "ghn-6000":	\
	(x==-12000)	? (char*) "ghn-12000":\
	(x==-30000) ? (char*) "ghn-30000":\
	(x==0) 		? (char*) "PAUSE":	\
	(x==USE_SAME_SPEED_AS_BEFORE) 		? (char*) "USE_SAME_SPEED_AS_BEFORE":	\
	(char*) "NO_SUCH_PRESET"

#define USE_SAME_SPEED_AS_BEFORE 	123456
	
/** @brief holds the return value from AVDS  */
typedef struct AVDS_RETURN_ {
    char * ack;
    char * session;
    int32_t result;
    int32_t speed;
    int32_t duration_ms;
    char * frame_id;
    char * result_text;
    AVDS_STATUS session_result;
    int32_t session_id;
    char * session_state;
} AVDS_RETURN;

/*****************************************************************************\
Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
/**  @brief Initialize the service.
*
*  @param[in]  diagSegmentId
*
*  @return MSL_SRV_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS MSL_SRV_AVDS_Init(DIAG_LOG_uiSegmentId_t diagSegmentId);


/*===========================================================================*/
/**  brief Terminate the service.
*
*  return MSL_SRV_STATUS_OK if completed successfully, other status value if an error occurred.
*/
/*SYSTEM_STATUS MSL_SRV_AVDS_Terminate(void);*/

/*===========================================================================*/
/**  @brief Read the configuration files (MSL_AVDS_CFG_FILE_NAME "msl_avds.cfg").
*
*  @return MSL_SRV_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS AVDS_ReadConfigFile(void);
/*===========================================================================*/
/**  @brief Start a session with AVDS Server
*  
*  @param[in]  session_name {SIZENULL SIZECONST(35)} 
*  @param[in]  session_type 
*  @param[in]  expected_speed  if USE_SAME_SPEED_AS_BEFORE will use saved preset from last time 
* 		(for usage in Set postions, when speed is unknown)
*  @param[in] delay_mili_sec - the delay time in miliseconds till starting the function.
*                               Used when starting live/playback, and need to wait till the video
*							    starts.
*							    If AVDS is disabled, there will be no delay
*
*  @return MSL_SRV_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS AVDS_Start_Session(char * session_name,
									AVDS_SESSION_TYPE session_type,
									int32_t expected_speed,
									int32_t delay_mili_sec);
/*===========================================================================*/
/**  @brief Stop a session with AVDS Server
*  
*  @param[in]  session_name {SIZENULL SIZECONST(35)} 
*
*  @return MSL_SRV_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS AVDS_Stop_Session(char * session_name);
/*===========================================================================*/
/**  @brief Query current speed, need to call AVDS_Start_Session before this call 
*  
*  @param[in]  session_name {SIZENULL SIZECONST(35)} 
*  @param[out] speed
*
*  @return MSL_SRV_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS AVDS_Query_Speed(char * session_name, int32_t * speed);
/*===========================================================================*/
/**  @brief Query current frame id, need to call AVDS_Start_Session before this call 
*  
*  @param[in]  session_name {SIZENULL SIZECONST(35)} 
*  @param[out] frame_id    
*
*  @return MSL_SRV_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS AVDS_Query_CurrentFrameID(char * session_name, uint32_t * frame_id);
/*===========================================================================*/
/**  @brief Query using a python script 
*  
*  @param[in] session_name {SIZENULL SIZECONST(35)} 
*  @param[in] duration AVDS session duration
*  @param[in] stat extra flag
*  @param[in] script_name {SIZENULL SIZECONST(45)} the name of the script (with no .py)
*
*  @return MSL_SRV_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS AVDS_Query_Python(char * session_name, unsigned long duration, AVDS_STATUS stat, char * script_name );
/*===========================================================================*/
/**  @brief Query status of a session, will print the error string to log if any.
*  
*  @param[in] session_name {SIZENULL SIZECONST(35)} 
*  @param[in] duration AVDS session duration
*  @param[out] ret_status status returned from AVDS server session    
*
*  @return MSL_SRV_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS AVDS_Query_Status(char * session_name, unsigned long duration, AVDS_STATUS * ret_status);

/*===========================================================================*/
/**  @brief A way to disable/enable AVDS client API, it will be check on each API call
*  
*  @param[in] active 
*
*  @return MSL_SRV_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS AVDS_Enable(bool active);
/*===========================================================================*/
/**  @brief Setup on which channel the next sessions are going to be used,
*            need to be called before starting any sessions
*            for msl it can be used with MSL_CH_2_AVDS_NAME macro
*  
*  @param[in] channel_name {SIZENULL SIZECONST(15)} 
*
*  @return MSL_SRV_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS AVDS_SetChannel(char * channel_name);
/*===========================================================================*/
/**  @brief Setup on where the AVDS log will be sent
*  
*  @param[in] destination {SIZENULL SIZECONST(100)} 
*
*  @return MSL_SRV_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS AVDS_SetLogsDestination(char * destination);
/*===========================================================================*/

#endif /* MSL_SRV_AVDS_H_ */
