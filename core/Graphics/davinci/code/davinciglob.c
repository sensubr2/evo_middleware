/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI

  $Id: daVinciGLOB.c,v 1.2 2005/08/17 08:57:56 james Exp $

*************************************************************************** */

#include "type.h"
#include "apitype.h"
#include "ucos.h"

#include "davinciapi.h"
#include "davinciglob.h"
#include "davinciconfig.h"
#include "davinci2d.h"
#include "davincidecoder.h"
#include "davinci_genericlist.h"
#include "asyncimagedecode.h"
#include "coretask.h"
#include "davinciintraheader.h"
#include "dal_init.h"
#include "cdi.h"
#ifdef GRAPHICS_CONFIG_POWER_MANAGEMENT_SUPPORT
#include "power_mgr_interface.h"
#endif

static
WINDOW_MANAGER_CLIENT_ID        current =   INVALID_WINDOW_MANAGER_CLIENT_ID;

/* Global data associated with each window manager client. Currently only features mask */
static
uint32_t f_WindowManagerClientFeaturesMask[DAVINCI_MAX_CLIENTS];
int32_t hdiBlt_Lock(uint16_t timeout);
void    hdiBlt_UnLock( void);


OS_EVENT *hdiblt_lock;
OS_EVENT *hdiTransition_lock ;
static OS_EVENT * dv_dynCanvasLock;

#ifdef GRAPHICS_CONFIG_POWER_MANAGEMENT_SUPPORT
static OS_EVENT *dv_powerLock; /*This is used to put all graphics task into suspend mode after power shutdown is called*/
static OPERATING_MODES graphicsPowerState = NORMAL_MODE;
 #define CHECK_GRAPHICS_POWER_STATE( isStandBy)\
{ \
    daVinciGLOB_MutexLock(OS_NO_TIMEOUT);\
    isStandBy = graphicsPowerState; /*NORMAL_MODE    = 0, STANDBY_MODE   = 1, SHUTDOWN_MODE  = 2, PASSIVE_STANDBY_MODE = 3*/\
    daVinciGLOB_MutexUnLock();;\
}
 #endif
/**
 * Currently active client id - who owns the engine lock?
 */
static DAVINCI_MUTEX_WRAP dv_Lock;
/**
 * Initialisation code.
 */
int32_t daVinciGLOB_Boot( void )
{
    int32_t err = ERR_DAVINCI_OK;
    OS_EVENT *dv_LockSem    = NULL;
    dv_LockSem = OSSemCreate(1);
    if(dv_LockSem == NULL)
    {
        err = ERR_DAVINCI_FAILED;
    }
    dv_Lock.ownedTaskID = DAVINCI_INVALID_TASK_ID;
    dv_Lock.lockCount = 0;
    dv_Lock.sem = dv_LockSem;

    hdiblt_lock =  OSSemCreate(1);
    if(hdiblt_lock == NULL)
    {
        err = ERR_DAVINCI_FAILED;
    }

    hdiTransition_lock   =  OSSemCreate(1);
    if(hdiTransition_lock == NULL)
    {
        err = ERR_DAVINCI_FAILED;
    }

    dv_dynCanvasLock = OSSemCreate(1);
    if(dv_dynCanvasLock == NULL)
    {
        err = ERR_DAVINCI_FAILED;
    }
#ifdef GRAPHICS_CONFIG_POWER_MANAGEMENT_SUPPORT
    dv_powerLock = OSSemCreate(0);
    if(dv_powerLock == NULL)
    {
        err = ERR_DAVINCI_FAILED;
    }
#endif

    err = initialise();
    err = daVinci2D_InitCanvasListSem();
    asyncImageDecoder_createLock();
    genericlist_createLock();

#ifdef GRAPHICS_CONFIG_POWER_MANAGEMENT_SUPPORT
    err = PowerManager_RegisterCallback(POWER_MGR_CLIENT_GRAPHICS, daVinci3GLOB_PowMGRCB); /*Prototype:POWER_MGR_RET_STATUS PowerManager_RegisterCallback(POWER_MGR_CLIENT_ID client_id, POWER_MANAGER_CALLBACK pwr_man_callback);*/
    if (err != POWER_MGR_STAT_OK)
    {
        DBG((CVR_MJR, MOD_DAL, "Register Callback with core for power shutdown failed\n"));/*This is not a big feature to add a different module name*/
    }
#endif



    return err;
}

int32_t hdiBlt_Lock(uint16_t timeout)
{
    int32_t err = ERR_DAVINCI_OK;

    OSSemPend(hdiblt_lock, timeout, (UBYTE *) &err);

    return err == OK? ERR_DAVINCI_OK: ERR_DAVINCI_FAILED;

}

void hdiBlt_UnLock( void)
{
    OSSemPost(hdiblt_lock);
}

/************************************************************/
/* Transition between 8-bit to 16-bit formats */
/************************************************************/
int32_t hdiTransition_Lock(uint16_t timeout)
{
    int32_t err = ERR_DAVINCI_OK;

    if(hdiTransition_lock)
        OSSemPend(hdiTransition_lock, timeout, (UBYTE *)&err);

    return err == OK? ERR_DAVINCI_OK: ERR_DAVINCI_FAILED;
}

void hdiTransition_UnLock( void)
{
    if(hdiTransition_lock)
        OSSemPost(hdiTransition_lock);
}

#ifdef	ANDROIDTV_SUPPORT_TEMP_FIX
/************************************************************/
/* We have temporarily added this modification to overcome the 
 * crash issue in bootup and we will fix this issue in the 
 * upcoming sprint and after that we will remove this temp fix.
 */
/************************************************************/

int32_t daVinciGLOB_OSWrapMutexSemWait(DAVINCI_MUTEX_WRAP *mutexSem, uint16_t timeout)
{
	return ERR_DAVINCI_OK;
}

int32_t daVinciGLOB_OSWrapMutexSemSignal(DAVINCI_MUTEX_WRAP *mutexSem)
{
	return ERR_DAVINCI_OK;
}

#else
/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciGLOB_OSWrapMutexSemWait                                                                                      *
 *                                                                                                                              *
 *  Description   : API to Wait on MutexSem. This is a dv3 os wrapper to simulate mutex with ucos semaphore                       *
 *  Parameters    :                                                                                                             *
 *                  1>  DAVINCI_MUTEX_WRAP *mutexSem    :  MutexSem to wait                                                     *
 *                  2>  uint16_t timeout                :  TimeOut value to wait                                                *
 *                                                                                                                              *
 *  Returns       : Returns ERR_DAVINCI_OK on success, else ERR_DAVINCI_FAILED                                                  *
 *                                                                                                                              *
 ********************************************************************************************************************************/
int32_t daVinciGLOB_OSWrapMutexSemWait(DAVINCI_MUTEX_WRAP *mutexSem, uint16_t timeout)
{
    OS_STATUS status = OS_NO_ERR;

    if(mutexSem != NULL)
    {
        ULONG contxTaskID = OSThreadSelf();

        DAVINCI_MUTEXSEM_DEBUG(("davinciglob.c:: Before daVinciGLOB_OSWrapMutexSemWait() osEvent[0x%x] ownedTaskID[%d] contxTaskID[%d] lockCount[%d]\n", mutexSem->sem, mutexSem->ownedTaskID, contxTaskID, mutexSem->lockCount));
        if(mutexSem->ownedTaskID != contxTaskID)
        {
            OSSemPend(mutexSem->sem, timeout, (UBYTE *) &status);
            mutexSem->ownedTaskID = contxTaskID;
    }
        mutexSem->lockCount++;

        DAVINCI_MUTEXSEM_DEBUG(("davinciglob.c:: After daVinciGLOB_OSWrapMutexSemWait() osEvent[0x%x]  ownedTaskID[%d] contxTaskID[%d] lockCount[%d]\n", mutexSem->sem, mutexSem->ownedTaskID, contxTaskID, mutexSem->lockCount));
    }
    else
    {
        status = OS_FAILURE;
	}
    return status == OS_NO_ERR? ERR_DAVINCI_OK: ERR_DAVINCI_FAILED;
}

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciGLOB_OSWrapMutexSemSignal                                                                                        *
 *                                                                                                                              *
 *  Description   : API to signal on MutexSem. This is a dv3 os wrapper to simulate mutex with ucos semaphore                     *
 *  Parameters    :                                                                                                             *
 *                  1>  DAVINCI_MUTEX_WRAP *mutexSem    :  MutexSem to signal                                                   *
 *                                                                                                                              *
 *  Returns       : Returns ERR_DAVINCI_OK on success, else ERR_DAVINCI_FAILED                                                  *
 *                                                                                                                              *
 ********************************************************************************************************************************/
int32_t daVinciGLOB_OSWrapMutexSemSignal(DAVINCI_MUTEX_WRAP *mutexSem)
{
   OS_STATUS status = OS_NO_ERR;

    if(mutexSem != NULL)
    {
        ULONG contxTaskID = OSThreadSelf();
        DAVINCI_MUTEXSEM_DEBUG(("davinciglob.c:: Before daVinciGLOB_OSWrapMutexSemSignal() osEvent[0x%x]  ownedTaskID[%d] contxTaskID[%d] lockCount[%d]\n", mutexSem->sem, mutexSem->ownedTaskID, contxTaskID, mutexSem->lockCount));
        if(mutexSem->ownedTaskID == contxTaskID)
    {
        mutexSem->lockCount--;
        if(mutexSem->lockCount == 0)
        {
            mutexSem->ownedTaskID = DAVINCI_INVALID_TASK_ID;
            status = OSSemPost(mutexSem->sem);
        }
    }
        DAVINCI_MUTEXSEM_DEBUG(("davinciglob.c:: After daVinciGLOB_OSWrapMutexSemSignal() osEvent[0x%x] ownedTaskID[%d] contxTaskID[%d] lockCount[%d]\n", mutexSem->sem, mutexSem->ownedTaskID, contxTaskID, mutexSem->lockCount));
    }
    else
    {
        status = OS_FAILURE;
    }
    return status == OS_NO_ERR? ERR_DAVINCI_OK: ERR_DAVINCI_FAILED;
}

#endif

/****************************************************************************************/
/* DV3 API Lock for Thread safe access, which is used to lock and unlock dynamic canvas */
/****************************************************************************************/

int32_t daVinciGLOB_MutexLock(uint16_t timeout)
{
    int32_t status = ERR_DAVINCI_OK;
    status = daVinciGLOB_OSWrapMutexSemWait(&dv_Lock, timeout);
    return status;
}
void daVinciGLOB_MutexUnLock( void)
{
    daVinciGLOB_OSWrapMutexSemSignal(&dv_Lock);
}
void daVinciGLOB_dynUnLock(void)
{
    OSSemPost(dv_dynCanvasLock);
}

int32_t daVinciGLOB_dynLock(uint16_t timeout)
{
    int32_t err = ERR_DAVINCI_OK;
    OSSemPend(dv_dynCanvasLock, timeout, (UBYTE *) &err);
    return err == OK? ERR_DAVINCI_OK: ERR_DAVINCI_FAILED;
}

/**
 * Lock the engine for a given client.
 */
int32_t daVinciGLOB_Lock( WINDOW_MANAGER_CLIENT_ID id )
{
    UBYTE err;
#ifdef GRAPHICS_CONFIG_POWER_MANAGEMENT_SUPPORT
    BOOLEAN isStandBy = NORMAL_MODE;
    CHECK_GRAPHICS_POWER_STATE(isStandBy);
    if (isStandBy == SHUTDOWN_MODE)/* OR the Passive Standby Suspend mode also in case it is implemented in future*/
    {
        return ERR_DAVINCI_FAILED;
    }
    else
#endif
    {
        err = daVinciGLOB_MutexLock(OS_NO_TIMEOUT);
        current = id;
        return err;
    }
}

/**
 * Unlock the engine.
 */
int32_t daVinciGLOB_Unlock( void )
{
    current = INVALID_WINDOW_MANAGER_CLIENT_ID;
    daVinciGLOB_MutexUnLock();
    return ERR_DAVINCI_OK;
}

/**
 * Who has the engine locked?
 */
WINDOW_MANAGER_CLIENT_ID daVinciGLOB_CurrentClient( void )
{
    return current;
}

/**
 * Update features mask for this window manager client
 */
int32_t daVinciGLOB_SetFeaturesMask( WINDOW_MANAGER_CLIENT_ID id, uint32_t featuresMask )
{
    int32_t rc;
    if (id < DAVINCI_MAX_CLIENTS)
    {
        f_WindowManagerClientFeaturesMask[id] = featuresMask;
        rc = ERR_DAVINCI_OK;
    }
    else
    {
        rc = ERR_DAVINCI_BADPARAM;
    }
    return rc;
}

/**
 * Query features mask for current window manager client
 */
uint32_t daVinciGLOB_GetFeaturesMask(void)
{
    return f_WindowManagerClientFeaturesMask[current];
}

#ifdef GRAPHICS_CONFIG_POWER_MANAGEMENT_SUPPORT
POWER_MGR_RET_STATUS daVinci3GLOB_PowMGRCB(POWER_STATES states, POWER_MGR_CLIENT_ID client_id)
{
    OS_EVENT *OSDEventQueue = NULL;
    OS_EVENT *GFXEventQueue = NULL;
    int32_t status = 0;
    int32_t retVal = ERR_DAVINCI_OK;

    DBG((CVR_MJR, MOD_DAL, "daVinci3GLOB_PowMGRCB() : Power Manager Callback Enter state = %d\n",states));
    switch(states)
    {
        case STANDBY_TO_SHUTDOWN:
        case STANDBY_TO_SUSPEND:
            /* No Graphics API will be served after shutdown */
            status = daVinciGLOB_MutexLock(OS_NO_TIMEOUT);
            graphicsPowerState = SHUTDOWN_MODE;
            daVinciGLOB_MutexUnLock();

            /*Put All the Graphics task into sleep mode :- Explicitly - refreshtask and gfxtask. Internally as refreshtask is not suspended- fliptask will never awake*/

            OSDEventQueue = getPointerToOSDEventQueue();
            GFXEventQueue = getPointerToGFXEventQueue();
            status = OSQEasyPostSync(NULL, 0, OSDEventQueue, APP_TASK, OSD_REFRESH_TASK, GRAPHICS_POWERSTANDBY_EVENT, NULL, NULL, 0);
            status = OSQEasyPostSync(NULL, 0, GFXEventQueue, APP_TASK, GFX_TASK, GRAPHICS_POWERSTANDBY_EVENT, NULL, NULL, 0);

            DBG((CVR_MJR, MOD_DAL, "daVinci3GLOB_PowMGRCB() : Graphics Power Shutdown Mode - Message posting success\n"));

            /*As all two tasks of graphics are in suspend mode(pend on powerLock) proceed to memory cleanup close down of the devices */

            CDIGraphicsDevices_DeInit();  /*This function is implemented for cdi platform as the power management feature is only for cdi platform*/

            DBG((CVR_MJR, MOD_DAL, "daVinci3GLOB_PowMGRCB() : Graphics  Power Shutdown Mode Exit\n"));
            DBG((CVR_MJR, MOD_DAL, "daVinci3GLOB_PowMGRCB() : Caution: None of the Graphics APIs will be serviced from this point.\n"));
            retVal = ERR_DAVINCI_OK;
            break;

        case SUSPEND_TO_STANDBY:
        case SUSPEND_TO_NORMAL:
            DBG((CVR_MJR, MOD_DAL, "daVinci3GLOB_PowMGRCB() : Graphics  Power Resume Mode Enter\n"));
            /* All the CDI devices are initialised */
            status = CDIGraphicsInitOnPowerSaveModeOff();
            if (status != ERR_DAVINCI_OK)
            {
                DBG((CVR_MJR, MOD_DAL, "daVinci3GLOB_PowMGRCB() : Graphics Power Resume Mode CDI Devices not Initialised, status = %d", status));
                retVal = ERR_DAVINCI_FAILED;
            }

            /* Unlocking the GFX and Refresh Thread */
            daVinciGLOB_PowerUnLock();
            daVinciGLOB_PowerUnLock();

            OSDEventQueue = getPointerToOSDEventQueue();
            GFXEventQueue = getPointerToGFXEventQueue();
            status = OSQEasyPostSync(NULL, 0, OSDEventQueue, APP_TASK, OSD_REFRESH_TASK, GRAPHICS_POWERRESUME_EVENT, NULL, NULL, 0);
            status = OSQEasyPostSync(NULL, 0, GFXEventQueue, APP_TASK, GFX_TASK, GRAPHICS_POWERRESUME_EVENT, NULL, NULL, 0);

            status = daVinciGLOB_MutexLock(OS_NO_TIMEOUT);
            graphicsPowerState = states;
            daVinciGLOB_MutexUnLock();
            DBG((CVR_MJR, MOD_DAL, "daVinci3GLOB_PowMGRCB() : Graphics  Power Resume Mode Exit\n"));
            retVal = ERR_DAVINCI_OK;
            break;

        default:
            DBG((CVR_ERR, MOD_DAL, "daVinci3GLOB_PowMGRCB() : Operating Mode not supported\n"));
            retVal = ERR_DAVINCI_BADPARAM;
            break;
    }

    return retVal;
}


/*Caution:Powerlock added to put all graphics task into sleep mode. Add unlock in case Passive Standby (Hibernate) mode is implemented
    Take care of initializing all the gfx cdi devices, initializing the contig mem partition and and then awake the task*/
int32_t daVinciGLOB_PowerLock(uint16_t timeout)
{
    int32_t err = ERR_DAVINCI_OK;
    OSSemPend(dv_powerLock, timeout, (UBYTE *) &err);
    return err == OK? ERR_DAVINCI_OK: ERR_DAVINCI_FAILED;
}

int32_t daVinciGLOB_PowerUnLock(void)
{
    OSSemPost(dv_powerLock);
    return ERR_DAVINCI_OK;
}
#endif

