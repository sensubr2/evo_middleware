/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Provide portable alarm functions for use by various STB components

  ===========================================================================
  VSS file:    $Workfile: alarm.h $    $Revision: 11 $
  VSS last change:    $Author: Dtoubian $    $Date: 3/30/04 12:33p $    $Modtime: 3/28/04 12:04p $
  
\*****************************************************************************/

#ifndef _ALARM_H_
#define _ALARM_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

struct _ALARM_ABS;
struct _ALARM_REL;

#ifndef min
#	define min(a,b)	((a)>(b)?(b):(a))
#endif

#ifndef max
#	define max(a,b)		((a)<(b)?(b):(a))
#endif

/*===========================================================================*/
/**  @brief Callback function for relative timer
  *
  *  @param[out] pTimer Timer object {SIZECONST(1)}
  *
  *  @see ALARM_REL
  *  @see ALARM_SetREL
  *  @see ALARM_ClearREL
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise  
  */
typedef XSTATUS (*ALARM_REL_PROC)(struct _ALARM_REL *pTimer);

/*===========================================================================*/
/**  @brief Callback function for absolute timer
  *
  *  @param[out] pTimer Timer object {SIZECONST(1)}
  *
  *  @see ALARM_ABS
  *  @see ALARM_SetABS
  *  @see ALARM_ClearABS
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise  
  */
typedef XSTATUS (*ALARM_ABS_PROC)(struct _ALARM_ABS *pTimer);

/** @brief Data structure for absolute timer 
  * Absolute timer alarms once at UTC time supplied to ALARM_SetABS function
*/
typedef struct _ALARM_ABS
{
   XTIME	   time;/*!< @brief The absolute time when the timer should alarm */
   ALARM_ABS_PROC  timer_proc; /*!< @brief The callback function, which should be called when timer alarms */
   void           *userdata; /*!< @brief The user data which will be given as parameter to the callback function {SIZECONST(1)}*/
} ALARM_ABS;

/** @brief Data structure for relative timer 
  * Relative timer alarms in the given period of time in milliseconds supplied to ALARM_SetREL function
  * The same timer can alarm more then once if the alarm is set as repeating
*/
typedef struct _ALARM_REL
{
   XLONG            milli;/*!< @brief The period in milliseconds. When it elapsed the timer alarms */
   XBOOL            repeat;/*!< @brief Defines if the alarm is repeating or not.
  * If the repeat set to XTRUE, then timer alarms every 'milli' milliseconds,
  * otherwise the timer alarms just once 
  */
   ALARM_REL_PROC   timer_proc;/*!< @brief The callback function, which should be called when timer alarms */
   void            *userdata;/*!< @brief The user data which will be given as parameter to the callback function {SIZECONST(1)}*/
} ALARM_REL;

/* for the ALARM XMSG structure */
#define ALARM_MSG_TAG info.l[0]

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**  @brief Used by XTV Services to initialize the Alarm module.
  *
  *  The function creates semaphores at this stage for further use
  *
  *  @return XSTATUS_OK if succeded, X_ERROR status code otherwise  
  *
  *  @see ALARM_Term
  */
XSTATUS ALARM_Init(void);

/*===========================================================================*/
/**  @brief Used by XTV Services to terminate the Alarm module.
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise  
  *
  *  @see ALARM_Init
  */
XSTATUS ALARM_Term(void);

/*===========================================================================*/
/**  @brief Creates an absolute timer
  *
  *  Absolute timer alarms once at UTC time supplied in the pTimer parameter
  *  
  *  @param[in] pTimer The data structure containing the required data for 
  *   timer creation and functioning
  *  NOTE: The parameter MUST point to a static location !!!{SIZECONST(1)}
  *
  *  @see ALARM_ClearABS
  *  @see ALARM_SetREL
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
XSTATUS ALARM_SetABS(ALARM_ABS *pTimer);

/*===========================================================================*/
/**  @brief Destroys an absolute timer
  *
  *  @param[in] pTimer The data structure containing the required data for 
  *   timer creation and functioning
  *  NOTE: The parameter MUST point to a static location !!!{SIZECONST(1)}
  *
  *  @see ALARM_SetABS
  *  @see ALARM_ClearREL
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
XSTATUS ALARM_ClearABS(ALARM_ABS *pTimer);

/*===========================================================================*/
/**  @brief Creates an relative timer
  *
  *  Relative timer alarms in the given period of time in milliseconds. 
  *  The same timer can alarm more then once if the alarm is set as repeating.
  *  
  *  @param[in] pTimer The data structure containing the required data for 
  *   timer creation and functioning
  *  NOTE: The parameter MUST point to a static location !!!{SIZECONST(1)}
  *
  *  @see ALARM_ClearREL
  *  @see ALARM_SetABS
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
XSTATUS ALARM_SetREL(ALARM_REL *pTimer);

/*===========================================================================*/
/**  @brief Destroys an relative timer
  *
  *  @param[in] pTimer The data structure containing the required data for 
  *   timer creation and functioning
  *  NOTE: The parameter MUST point to a static location !!!{SIZECONST(1)}
  *
  *  @see ALARM_SetREL
  *  @see ALARM_ClearABS
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
XSTATUS ALARM_ClearREL(ALARM_REL *pTimer);

/*===========================================================================*/
/**  @brief Used by XTV Services to deliver asynchronous messages relevant to Alarm module.
  *
  *  The function is responsible to handle the messages sent to Alarm module. 
  *  This function must be called from within the "context" of the module itself. 
  *
  *  @param[in] msg The message identifier and payload {SIZECONST(1)} 
  *
  *  @return XSTATUS_OK if succeded, another status code otherwise 
  */
XSTATUS ALARM_ReceiveMessage(XMSG *msg);
/*===========================================================================*/

/*===========================================================================*/

XSTATUS ALARM_SetRELByTicks(_in_out_ ALARM_REL *pTimer);

#endif /* _ALARM_H_ */
