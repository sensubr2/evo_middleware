/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:			daVinci CDI
  Component:		daVinci Graphics Library for CDI Builds
  CVS Module		middleware/davinciCDI

  $Id: daVinciGLOB.h,v 1.2 2005/08/17 08:57:56 james Exp $

*************************************************************************** */

#ifndef __DAVINCIGLOB_H__
#define __DAVINCIGLOB_H__

/**
 * Magic constant for an invalid client.
 */
#define INVALID_WINDOW_MANAGER_CLIENT_ID	((unsigned int)-1)

/**
 * Magic constant - the caller is the engine itself.
 */
#define SYSTEM_CLIENT_ID					((unsigned int)-2)

/**
 * Magic constant - single process model client.
 */
#define DUMMY_WINDOWMANAGER_CLIENT_ID	(0)

/************************************* DAVINCI_MUTEX_SEMAPHORE - START ********************************/

#ifdef DAVINCI_MUTEXSEM_DEBUG_ENABLE
    extern void CoreDebug(const char *msg_str, ...);
    #define DAVINCI_MUTEXSEM_DEBUG(s)   CoreDebug s
#else
    #define DAVINCI_MUTEXSEM_DEBUG(s) 
#endif /* DAVINCI_MUTEXSEM_DEBUG_ENABLE */

/* used by DAVINCI_MUTEX_WRAP */
#define DAVINCI_INVALID_TASK_ID         (0xFFFFFFFF)

/* BRB - To simulate Mutex, which would be used by Davinci component instead of actual Mutex object */
typedef struct davinci_mutex_wrap{
    ULONG       ownedTaskID;            /* semaphore's current owned task */
    ULONG       lockCount;              /* lockcount of owned task */
    OS_EVENT    *sem;                   /* OS sempahore */
} DAVINCI_MUTEX_WRAP;

/********************************************************************************************************************************
 *																			  												 	*	
 *  Function Name : daVinciGLOB_OSWrapMutexSemWait																						*
 *																															  	*
 *  Description   : API to Wait on MutexSem. This is dv3 os wrapper to simulate mutex with ucos semaphore                       *
 *  Parameters    : 																											*
 *					1>  DAVINCI_MUTEX_WRAP *mutexSem	:  MutexSem to wait							                            *	
 *					2>  uint16_t timeout	            :  TimeOut value to wait							                    *	
 *																																*
 *  Returns       : Returns ERR_DAVINCI_OK on success, else ERR_DAVINCI_FAILED													*
 *																			 												  	*
 ********************************************************************************************************************************/                                
int32_t daVinciGLOB_OSWrapMutexSemWait(DAVINCI_MUTEX_WRAP *mutexSem, uint16_t timeout);

/********************************************************************************************************************************
 *																			  												 	*	
 *  Function Name : daVinciGLOB_OSWrapMutexSemSignal																						*
 *																															  	*
 *  Description   : API to signal on MutexSem. This is dv3 os wrapper to simulate mutex with ucos semaphore                     *
 *  Parameters    : 																											*
 *					1>  DAVINCI_MUTEX_WRAP *mutexSem	:  MutexSem to signal							                        *	
 *																																*
 *  Returns       : Returns ERR_DAVINCI_OK on success, else ERR_DAVINCI_FAILED													*
 *																			 												  	*
 ********************************************************************************************************************************/                                
int32_t daVinciGLOB_OSWrapMutexSemSignal(DAVINCI_MUTEX_WRAP *mutexSem);

/********************************** *** DAVINCI_MUTEX_SEMAPHORE - END **********************************/


/* ************************************************************************ */

extern WINDOW_MANAGER_CLIENT_ID daVinciGLOB_CurrentClient( void );
extern int32_t daVinciGLOB_Boot( void );
extern int32_t daVinciGLOB_Lock( WINDOW_MANAGER_CLIENT_ID id );
extern int32_t daVinciGLOB_Unlock( void );
extern int32_t  daVinciGLOB_dynLock(uint16_t timeout);
extern void     daVinciGLOB_dynUnLock( void);
extern int32_t daVinciGLOB_SetFeaturesMask( WINDOW_MANAGER_CLIENT_ID id, uint32_t featuresMask );
extern uint32_t daVinciGLOB_GetFeaturesMask(void);
extern int32_t hdiTransition_Lock(uint16_t timeout);
extern void hdiTransition_UnLock( void);
extern int32_t hdiBlt_Lock(uint16_t timeout);
extern void hdiBlt_UnLock( void);
extern int32_t daVinciGLOB_MutexLock(uint16_t timeout);
extern void daVinciGLOB_MutexUnLock( void);

/* ************************************************************************ */
#endif /* __DAVINCIGLOB_H__ */
/* ************************************************************************ */

