/*****************************************************************************
*  Copyright (c) 2010  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  CDI Device Broker
*  File Name           :  cdidb.c
*  Author              :  Karthik S
*  Originated          :  19/11/2010
*
*  Description         :  Definition of the functions exported by CDI Device Broker
******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>
#include <stdarg.h>

#include "type.h"
#include "ucos.h"
#include "cdidb.h"
#include "cdidb_priv.h"
#include "cdidb_config.h"
#include "cdidb_dbg.h"

#ifdef CDIDB_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h" 
#endif


 #ifdef CDIDB_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(CDIDB)
XDEBUG_DEFINE_FILE("cdidb.c", CDIDB)
static const char *cdidb_ver = "CDIDB";
#endif

static OS_EVENT*   cdidb_sem = NULL; 

static CDIDB_DeviceObjectList_t *gpcdidb_devices=NULL;

#define CDIDB_PEND()  {\
    UBYTE os_err; \
    OSSemPend(cdidb_sem, CDIDB_TIMEOUT_INFINITE,&os_err);\
    if (os_err != OS_NO_ERR)\
    {\
        CDIDB_ERROR("Sem Pend (cdidb sem) failed with error %d",os_err);\
        return CDIDB_FAILURE;\
    }\
}

#define CDIDB_POST() {\
    OS_STATUS os_status; \
    os_status = OSSemPost(cdidb_sem);\
    if (os_status != OS_NO_ERR)\
    {\
        CDIDB_ERROR("OSSemPost (cdidb sem) failed with error 0x%x",os_status);\
    }\
}



/* Macro definition for acquiring accessing the CDIDB data structures */
#define CDIDB_ACQUIRE_DEVICEOBJECT_SEM(device_object) {\
    UBYTE os_err; \
    OSSemPend(device_object->access_sem, CDIDB_TIMEOUT_INFINITE,&os_err);\
    if (os_err != OS_NO_ERR)\
    {\
        CDIDB_ERROR("Sem Pend (access sem) failed with error %d",os_err);\
        return CDIDB_FAILURE;\
    }\
}

/* Macro definition for releasing the CDIDB semaphore  */
#define CDIDB_RELEASE_DEVICEOBJECT_SEM(device_object) {\
    OS_STATUS os_status; \
    os_status = OSSemPost(device_object->access_sem);\
    if (os_status != OS_NO_ERR)\
    {\
        CDIDB_ERROR("OSSemPost (access sem) failed with error 0x%x",os_status);\
    }\
}

#ifdef CDIDB_DEBUG_ENABLED
/******************************************************************************
 * Function:      cdidb_log()
 * Inputs:        loglevel,function name,line number, message
 * Ouputs:        None
 * Returns:       None
 * Description:   Output the log message in a specified format on the console.
 ******************************************************************************/
void cdidb_log(int loglevel,const char *function, int line, char *msg,...)
{
    char buffer[CDIDB_LOG_BUFFER_LENGTH]="";
    va_list argptr;
    int bufferlen=0;


#ifdef CDIDB_ENABLE_XDEBUG_SUPPORT
    int stat = 0;
    static int xdebug_setup=FALSE;
    
    XDEBUG_DEFINE_FUNC(cdidb_log)

    /* register with XDEBUG if not registered before */
    if (xdebug_setup == FALSE)
    {
        stat = XDEBUG_REGISTER(CDIDB_DEBUG, XTRUE, NORMAL_DEBUG, cdidb_ver, XDEBUG_UNIT_TEST_NONE);
        if (stat == XSTATUS_OK)
        {
            xdebug_setup = TRUE;
        }
    }

#endif  

    if (loglevel & CDIDB_LOG_FUNCTION_ENTRY)
    {
        bufferlen=sprintf(buffer,"CDIDB: Entry %s() Line %d. ",function,line);  
    }
    else if (loglevel & CDIDB_LOG_FUNCTION_EXIT)
    {
        bufferlen=sprintf(buffer,"CDIDB: Exit %s() Line %d. ",function,line);        
    }
    else if (loglevel & CDIDB_LOG_DEBUG_MSG)
    {
        bufferlen=sprintf(buffer,"CDIDB: In %s() Line %d. ",function,line);        
    }
    else if (loglevel & CDIDB_LOG_WARNING)
    {
        bufferlen=sprintf(buffer,"CDIDB: Warning in %s() Line %d. ",function,line);        
    }
    else if (loglevel & CDIDB_LOG_ERROR)
    {
        bufferlen=sprintf(buffer,"CDIDB: Error in %s() Line %d. ",function,line);        
    }
    else if (loglevel & CDIDB_LOG_FATAL)
    {
        bufferlen=sprintf(buffer,"CDIDB: FATAL Error in %s() Line %d. ",function,line);        
    }
    else 
    {
        printf("CDIDB: Error %s() Line %d. Invalid log level (%d) passed. ",function,line,loglevel);
    }

    buffer[bufferlen++]=' ';
    va_start(argptr,msg);
    vsprintf(buffer+bufferlen,msg,argptr);
    va_end(argptr);
    strcat(buffer,"\r\n"); 
#ifdef CDIDB_ENABLE_XDEBUG_SUPPORT
    /* Use XDEBUG only if registered before */
    if (xdebug_setup==TRUE)
    {
        if ((loglevel & LOG_FUNCTION_ENTRY) || (loglevel & LOG_FUNCTION_EXIT))
        {
            XDEBUG_LOW_REPORT_0(XDEBUG_RAW_MSG_FLAG,buffer);
        }
        else if (loglevel & LOG_DEBUG_MSG)
        {
            XDEBUG_MILESTONE_0(XDEBUG_RAW_MSG_FLAG,buffer);
        }
        else if (loglevel & LOG_WARNING)
        {
            XDEBUG_WARNING_0(XDEBUG_RAW_MSG_FLAG,buffer);
        }
        else if (loglevel & LOG_ERROR)
        {
            XDEBUG_ERROR_0(XDEBUG_RAW_MSG_FLAG,buffer);
        }
        else if (loglevel & LOG_FATAL)
        {
            XDEBUG_FATAL_0(XDEBUG_RAW_MSG_FLAG,buffer);
        }
    }
    else
#endif
    {
        printf(buffer);
    }
}


#endif


/* Memory allocation is done using this API */
static void *cdidb_malloc (size_t size)
{
    void *mem = CDIDB_MALLOC(size);
    
    if (mem == NULL)
    {
        CDIDB_FATAL ("CDIDB_MALLOC Failed while allocating memory of size %d bytes",size);
        CDIDB_ASSERT();
    }
    
    return mem;
}

/* This function finds the cdiddevice name in the CDIDB structures and 
   returns the CDI device object */
static CDIDB_DeviceObject_t * cdidb_GetDeviceobjectByName(char *device_name)
{
    CDIDB_DeviceObjectList_t *cdi_devices = gpcdidb_devices;
    CDIDB_DeviceObject_t *device_object = NULL;

    int val;
    while (cdi_devices != NULL)
    {
        if ((val = strcmp(cdi_devices->cdidb_dev_object.device_name,device_name)) == STRING_MATCHED)
        {
            device_object = &cdi_devices->cdidb_dev_object;
            break;
        }

        cdi_devices = cdi_devices->next_device;
    }
    return device_object;
}


/* Adds the CDI session to the CDI Device object */
static void cdidb_AddSessionToDeviceobject (struct  CDIDB_SessionList *session_list)
{
    CDIDB_DeviceObject_t* device_object = NULL;
    CDIDB_SessionList_t **session_list_traversal = NULL;
    

    device_object = session_list->session.cdi_device_object;
    session_list_traversal = &device_object->device_session_list;


    while(*session_list_traversal != NULL)
    {
        session_list_traversal = &(*session_list_traversal)->next_session;
    }
    *session_list_traversal = session_list; 

    return;
}

/* Removes the CDI Session from the Device object */
static CDIDB_STATUS cdidb_RemoveSessionFromDeviceObject (struct  CDIDB_Session *session)
{
    CDIDB_DeviceObject_t *device_object = NULL;
    CDIDB_SessionList_t **prev_node = NULL;
    CDIDB_SessionList_t *curr_node = NULL;
    BOOL session_found = FALSE;
    uint32_t session_handle;
    CDIDB_STATUS status = CDIDB_SUCCESS;
   
    device_object = session->cdi_device_object;
    prev_node = &device_object->device_session_list;
    curr_node = device_object->device_session_list;

    while (curr_node != NULL)
    {
        session_handle =(uint32_t)&curr_node->session;
        if (session_handle == (uint32_t)session)
        {
            *prev_node = curr_node->next_session;
            CDIDB_FREE(curr_node);
            session_found = TRUE;
            break;
        }
        prev_node = &curr_node->next_session;
        curr_node = curr_node->next_session;
    }
    
    if (session_found != TRUE)
    {
        CDIDB_ERROR("session not available for removal");
        status = CDIDB_INVALID_HANDLE;
    }

    return status;
}

static BOOL cdidb_IsSessionValid(CDIDB_Session_t *session)
{
    CDIDB_DeviceObjectList_t *cdi_devices = gpcdidb_devices;
    BOOL session_valid = FALSE;
    CDIDB_SessionList_t *session_list = NULL;
    
    while (cdi_devices != NULL && session_valid == FALSE)
    {
        session_list = cdi_devices->cdidb_dev_object.device_session_list;
        
        while (session_list != NULL)
        {
            if (session == (CDIDB_Session_t *)&session_list->session)
            {
                session_valid = TRUE;
                break;
            }
            session_list = session_list->next_session;
        }

        cdi_devices = cdi_devices->next_device;
    }

    return session_valid;
}

/********************************************************************************/
/*  FUNCTION        :   CDIDB_Initialize()                                      */
/*  Description     : Initialize the CDI DB Data Structures                     */
/*  Actor           : Init Code                                                 */
/*  Pre-Conditions  : CDI Device Drivers are loaded                             */
/*  Post-Conditions : Internal Data Structures are initialized                  */
/*  Return          : CDIDB_SUCCESS   : Successful completion of the API        */
/*                    CDIDB_ENOMEM    : Memory allocation failed                */
/*                    CDIDB_FAILURE   : Generic error                           */
/********************************************************************************/


CDIDB_STATUS CDIDB_Initialize (void)
{
    CDIDB_STATUS status = CDIDB_SUCCESS;
    uint32_t idx = 0;
    uint32_t u32len = 0;
    
    CDIDB_DeviceObjectList_t *ptmp_cdi_devices;
    CDIDB_DeviceObjectList_t *pcdidb_list = NULL;
    
    CDIDB_ENTRY(" ");
    
    if (CDIDB_MAX_DEVICES <= 0)
    {
        CDIDB_DBG("No device requires CDIDB");
        return status;
    }
    if (gpcdidb_devices != NULL)
    {
        CDIDB_DBG("CDIDB is already initialised");
        return CDIDB_FAILURE;
    }

    cdidb_sem = OSSemCreate(1);
    if (cdidb_sem == NULL)
    {
        CDIDB_FATAL("Could not create the cdidb sem");
        CDIDB_ASSERT();
        return CDIDB_ENOMEM;
    }
    
    do
    {
        /* Allocate memory for one CDIDB device object */ 
        ptmp_cdi_devices = (struct CDIDB_DeviceObjectList *)cdidb_malloc (sizeof (struct CDIDB_DeviceObjectList));
        if (ptmp_cdi_devices == NULL)
        {
            status = CDIDB_ENOMEM;
            break;
        }
        
        ptmp_cdi_devices->next_device = NULL;

        CDIDB_DBG("Initialising CDIDB , device name : %s Index : %d",cdidb_def_values[idx].device_name,idx);
        /* Allocate the memory for all the members and assign the initialisation values */
        u32len = strlen(cdidb_def_values[idx].device_name);
        ptmp_cdi_devices->cdidb_dev_object.device_name = (char *) cdidb_malloc(u32len+1);
        if (ptmp_cdi_devices->cdidb_dev_object.device_name == NULL)
        {
            /* In case of failures, free up the consumed memory */
            status = CDIDB_ENOMEM;
            CDIDB_FREE(ptmp_cdi_devices);
            break;
        }
        memset (ptmp_cdi_devices->cdidb_dev_object.device_name,u32len+1,0);
        strcpy (ptmp_cdi_devices->cdidb_dev_object.device_name,cdidb_def_values[idx].device_name);

        /* Allocate the memory for state object */
        ptmp_cdi_devices->cdidb_dev_object.device_state = (CDIDeviceState *) cdidb_malloc(cdidb_def_values[idx].dev_state_size);
        if (ptmp_cdi_devices->cdidb_dev_object.device_state == NULL)
        {
            /* In case of failures, free up the consumed memory */
            status = CDIDB_ENOMEM;
            CDIDB_FREE(ptmp_cdi_devices->cdidb_dev_object.device_name);
            CDIDB_FREE(ptmp_cdi_devices);
            break;
        }
        memset (ptmp_cdi_devices->cdidb_dev_object.device_state,cdidb_def_values[idx].dev_state_size,0);
        memcpy (ptmp_cdi_devices->cdidb_dev_object.device_state,
                cdidb_def_values[idx].dev_state,
                cdidb_def_values[idx].dev_state_size);

        /* Store the device state size in CDIDB data structures */                
        ptmp_cdi_devices->cdidb_dev_object.device_state_size = cdidb_def_values[idx].dev_state_size;
        
        ptmp_cdi_devices->cdidb_dev_object.resource_sem = OSSemCreate(1);
        if (ptmp_cdi_devices->cdidb_dev_object.resource_sem == NULL)
        {
            CDIDB_FATAL("Could not create the resource sem");
            status = CDIDB_ENOMEM;
            CDIDB_FREE(ptmp_cdi_devices->cdidb_dev_object.device_name);
            CDIDB_FREE(ptmp_cdi_devices->cdidb_dev_object.device_state);
            CDIDB_FREE(ptmp_cdi_devices);
            CDIDB_ASSERT();
            break;
        }

        /* Create the CDIDB access semaphore */
        ptmp_cdi_devices->cdidb_dev_object.access_sem = OSSemCreate(1);
        if (ptmp_cdi_devices->cdidb_dev_object.access_sem == NULL)
        {
            CDIDB_FATAL("Could not create the Access sem");
            status = CDIDB_ENOMEM;
            CDIDB_FREE(ptmp_cdi_devices->cdidb_dev_object.device_name);
            CDIDB_FREE(ptmp_cdi_devices->cdidb_dev_object.device_state);
            /* TBD - Delete the resource_sem and free up the memory consumed by it */

            CDIDB_FREE(ptmp_cdi_devices);
         
            
            CDIDB_ASSERT();
            break;
        }

        /* Setup the remaining default values */
        ptmp_cdi_devices->cdidb_dev_object.device_fd = -1;
        ptmp_cdi_devices->cdidb_dev_object.device_session_list = NULL;
        ptmp_cdi_devices->cdidb_dev_object.current_session = NULL;
        ptmp_cdi_devices->cdidb_dev_object.user_count = 0;
        ptmp_cdi_devices->cdidb_dev_object.max_session = 0;

        /* Link the created node with the CDIDB device list */
        if (gpcdidb_devices == NULL)
        {
            gpcdidb_devices = ptmp_cdi_devices;
            pcdidb_list = ptmp_cdi_devices;
        }
        else
        {
            pcdidb_list->next_device = ptmp_cdi_devices;
            pcdidb_list = pcdidb_list->next_device;
        }

        idx++;
        
    }while(idx<CDIDB_MAX_DEVICES);

    CDIDB_EXIT("Status : %s : Status : 0x%x ",(status==CDIDB_SUCCESS)?"SUCCESS":"FAILED",status);
    return status;
}



/********************************************************************************/
/*  FUNCTION        : CDIDB_OpenDevice()                                        */
/*  Description     : Client makes a CDIDB_OpenDevice Call                      */
/*  Actor           : CDI Clients (SHIM or Master Slave)                        */
/*  Pre-Conditions  : CDI DB Initialized                                        */
/*  Post-Conditions : CDI Device Opened                                         */
/*  Inputs          : pcCDIDeviceName : Device name                             */
/*  Outputs         : pCDISession     : Session handle which will be returned   */
/*  Return          : CDIDB_SUCCESS   : Successful completion of the API        */
/*                    CDIDB_ENODEV    : The device does not exist               */
/*                    CDIDB_ENOMEM    : Memory allocation failed                */
/*                    CDIDB_FAILURE   : Generic error                           */
/*                    CDIDB_INVALID_HANDLE : Invalid CDI device handle          */
/********************************************************************************/



CDIDB_STATUS CDIDB_OpenDevice(  char *  pcCDIDeviceName,
                                void **  pCDISession)
                    
{
    CDIDB_STATUS status = CDIDB_SUCCESS;
    CDIDB_DeviceObject_t *device_object;
    CDIDB_SessionList_t *session_list;
    
    CDIDB_ENTRY(" ");
    
    if (pcCDIDeviceName == NULL || pCDISession == NULL)
    {
        CDIDB_ERROR("Invalid Parameter. Provide valid pointers");
        return CDIDB_INVALID_PARAMETER;
    }
    
    CDIDB_DBG("DeviceName : %s Session : %p",pcCDIDeviceName,pCDISession);

    /* Acquire the CDIDB object access sem */
    CDIDB_PEND();
    
    device_object = cdidb_GetDeviceobjectByName (pcCDIDeviceName);
    if (device_object == NULL)
    {
        CDIDB_ERROR("No matching device name found. Check the initialisation values");
        CDIDB_POST();
        return CDIDB_ENODEV;
    }

    /* Acquire the CDI device object */
    CDIDB_ACQUIRE_DEVICEOBJECT_SEM(device_object);

    do
    {

        /* Open the device if its not opened before */
        if (device_object->user_count == 0)
        {
            /* Device is not yet opened */
            device_object->device_fd = CDIDB_OPEN (pcCDIDeviceName,O_RDWR);
        }


        /* If the device is succesfully opened, create the session */
        if (device_object->device_fd != -1)
        {
            session_list = (struct  CDIDB_SessionList *)cdidb_malloc(sizeof (struct  CDIDB_SessionList));
            if (session_list == NULL)
            {
                status = CDIDB_ENOMEM;
                break;
            }
            session_list->session.cdi_device_object = device_object;
            session_list->session.session_id = device_object->max_session;
            session_list->session.acquisition_count = 0;
            session_list->next_session = NULL;

            /* Add the session to the session list for the CDIDB Device object */
            cdidb_AddSessionToDeviceobject(session_list);

            /* Increment the user count and session count */
            device_object->user_count++;
            device_object->max_session++;
            
            /* Copying the created session */
            *pCDISession = (void *)&session_list->session;
        }
        else
        {
            CDIDB_ERROR("CDI Device Open failed for %s",pcCDIDeviceName);
            status = CDIDB_INVALID_HANDLE;
            break;
        }
    }while (FALSE);

    /* RELEASE the CDI device object */
    CDIDB_RELEASE_DEVICEOBJECT_SEM(device_object);

    /* Release the access semaphore */
    CDIDB_POST ();

    if (status != CDIDB_SUCCESS)
    {
        CDIDB_ERROR("Error : 0x%x",status);
    }
    else
    {
        CDIDB_DBG("Handle : %p",*pCDISession);
    }

    CDIDB_EXIT("Status : %s : Status : 0x%x ",(status==CDIDB_SUCCESS)?"SUCCESS":"FAILED",status);
    
    return status;
}

/********************************************************************************/
/*  FUNCTION        : CDIDB_AcquireDevice()                                     */
/*  Description     : Client makes a CDIDB_AcquireDevice Call                   */
/*  Actor           : CDI Clients (SHIM or Master Slave)                        */
/*  Pre-Conditions  : CDI DB Device Session Opened                              */
/*  Post-Conditions : CDI DB Device Provided Exclusive Access                   */
/*  Inputs          : pCDISession : Session handle                              */
/*                    flags       : Support for the flags is optional.          */
/*                                  refer the CDI device specific section for   */
/*                                  further details.                            */
/*                    u32Timeout  : Timeout value in ms                         */
/*  Outputs         : cdiDeviceState  : Returns device specific state           */
/*                                      structure in buffer pointed by          */
/*                                      cdiDeviceState                          */
/*                    pu32sizeOfDeviceState :Size of device specific state      */
/*                                           structure buffer                   */
/*  Return          : CDIDB_SUCCESS   : Successful completion of the API        */
/*                    CDIDB_ETIMEOUT  : Acquire call timed out                  */
/*                    CDIDB_FAILURE   : Generic error                           */
/*                    CDIDB_INVALID_HANDLE : Passed device handle was not valid */
/*                    CDIDB_INVALID_PARAMETER : Parameter passed is invalid     */
/********************************************************************************/

CDIDB_STATUS CDIDB_AcquireDevice( void *          pCDISession,
                                CDIDB_ACQUIRE_FLAGS flags,
                                int *         p_fd,
                                CDIDeviceState  cdiDeviceState,
                                uint32_t*     pu32sizeOfDeviceState,
                                uint32_t      u32Timeout)
{
    CDIDB_STATUS status = CDIDB_SUCCESS;
    CDIDB_Session_t *session;
    CDIDB_DeviceObject_t *device_object;
    UBYTE res_err = OS_NO_ERR;
#ifdef  CDIDB_DEBUG_ENABLED 
    ULONG start_time = 0;
    ULONG release_time = 0;
    ULONG wait_time = 0;
#endif
    CDIDB_ENTRY(" ");
    
    if (pCDISession == NULL || p_fd == NULL || pu32sizeOfDeviceState == NULL || cdiDeviceState == NULL)
    {
        CDIDB_ERROR("Invalid Parameter");
        return CDIDB_INVALID_PARAMETER;
    }

    CDIDB_DBG("Session : %p Flags : 0x%x fd : %p State : %p Size : %d Timeout %u",
        pCDISession,flags,p_fd,cdiDeviceState,*pu32sizeOfDeviceState,u32Timeout);
    
    session = (CDIDB_Session_t *)pCDISession;
    
#ifdef  CDIDB_DEBUG_ENABLED 
    CDIDB_PEND();
    /* This define shall enabled only if there is any suspicion of CDIDB handle getting corrupted */
    if (cdidb_IsSessionValid(session) == FALSE)
    {
        CDIDB_POST();
        return CDIDB_INVALID_HANDLE;
    }
    CDIDB_POST();
    start_time = OSTimeGet();
#endif

    device_object = session->cdi_device_object;

    /* Acquire the CDI device object */
    CDIDB_ACQUIRE_DEVICEOBJECT_SEM(device_object);

    if (*pu32sizeOfDeviceState < device_object->device_state_size)
    {
        CDIDB_ERROR("The cdiDeviceState buffer provided does not have enough space");
        CDIDB_RELEASE_DEVICEOBJECT_SEM(device_object);
        return CDIDB_INVALID_PARAMETER;
    }
    
    if (session == device_object->current_session)
    {
        CDIDB_DBG("Acquiring the session again");
    }
    else
    {
        CDIDB_RELEASE_DEVICEOBJECT_SEM(device_object);
        
        /* Acquire the CDI device */
        OSSemPend(device_object->resource_sem, u32Timeout,&res_err);
        if (res_err != OS_NO_ERR)
        {
            CDIDB_ERROR("Sem Pend failed with error %d",res_err);
            return CDIDB_ETIMEOUT;
        }
        
        /* Acquire the CDI device object */
        CDIDB_ACQUIRE_DEVICEOBJECT_SEM(device_object);
    }

#ifdef  CDIDB_DEBUG_ENABLED 
    release_time = OSTimeGet();
    
    wait_time = release_time - start_time;
    
    CDIDB_DBG("Wait time for acquiring session : 0x%p is %ul ticks",session,wait_time);
#endif


    *p_fd = device_object->device_fd;
    *pu32sizeOfDeviceState = device_object->device_state_size;
    memcpy (cdiDeviceState,device_object->device_state,*pu32sizeOfDeviceState);

    session->acquisition_count++;   
    
    device_object->current_session = session;

    CDIDB_RELEASE_DEVICEOBJECT_SEM(device_object);

    CDIDB_EXIT("Status : %s : Status : 0x%x ",(status==CDIDB_SUCCESS)?"SUCCESS":"FAILED",status);
    
    return status;
    
}


/********************************************************************************/
/*  FUNCTION        : CDIDB_ReleaseDevice()                                     */
/*  Description     : Client makes a CDIDB_ReleaseDevice Call                   */
/*  Actor           : CDI Clients (SHIM or Master Slave)                        */
/*  Pre-Conditions  : CDI DB Device Session Acquired                            */
/*  Post-Conditions : CDI DB Device Session Released                            */
/*  Inputs          : pCDISession : Session handle                              */
/*                    cdiDeviceState : CDI device state while the client        */
/*                                     releases the CDI Device                  */
/*                    u32sizeOfDeviceState  : Size of device state structure    */
/*  Return          : CDIDB_SUCCESS   : Successful completion of the API        */
/*                    CDIDB_FAILURE   : Generic error                           */
/*                    CDIDB_DEVICE_NOT_ACQUIRED : The session is not acquired   */
/*                    CDIDB_INVALID_PARAMETER : Parameter passed is invalid     */
/********************************************************************************/


CDIDB_STATUS CDIDB_ReleaseDevice(void    *      pCDISession,
                                CDIDeviceState  cdiDeviceState,
                                uint32_t        u32sizeOfDeviceState )
{
    CDIDB_STATUS status = CDIDB_SUCCESS;
    CDIDB_Session_t *session;
    CDIDB_DeviceObject_t *device_object;
    OS_STATUS res_status;

    CDIDB_ENTRY(" ");
    
    if (pCDISession == NULL || cdiDeviceState == NULL)
    {
        CDIDB_ERROR("Invalid Parameter");
        return CDIDB_INVALID_PARAMETER;
    }

    CDIDB_DBG("Session : %p State : %p Size : %u",pCDISession,cdiDeviceState,u32sizeOfDeviceState);

    session = (CDIDB_Session_t *)pCDISession;
    
#ifdef  CDIDB_DEBUG_ENABLED 
    /* This define shall enabled only if there is any suspicion of CDIDB handle getting corrupted */
    CDIDB_PEND();
    if (cdidb_IsSessionValid(session) == FALSE)
    {
        CDIDB_POST();
        return CDIDB_INVALID_HANDLE;
    }
    CDIDB_POST();
#endif

    device_object = session->cdi_device_object;
    
    CDIDB_ACQUIRE_DEVICEOBJECT_SEM(device_object);
    
    if (session != device_object->current_session)
    {
        CDIDB_ERROR("Trying to release a device which is not acquired");
        CDIDB_RELEASE_DEVICEOBJECT_SEM(device_object);
        return CDIDB_DEVICE_NOT_ACQUIRED;
    }


    if (u32sizeOfDeviceState != device_object->device_state_size)
    {
        CDIDB_ERROR("Mismatch in the device state size CDIDB Size :%d Client Size :%d",
                    device_object->device_state_size,u32sizeOfDeviceState);
        CDIDB_RELEASE_DEVICEOBJECT_SEM(device_object);
        return CDIDB_INVALID_PARAMETER;
    }

    

    /* Decrement the number of times the same session is acquired */
    session->acquisition_count--;

   
    memcpy(device_object->device_state,cdiDeviceState,u32sizeOfDeviceState);

    /* Release the device Finally */
    if (session->acquisition_count == 0)
    {

        device_object->current_session = NULL;

        CDIDB_RELEASE_DEVICEOBJECT_SEM(device_object);

        CDIDB_DBG("Releasing the sem for handle : %p",session);
        res_status = OSSemPost(device_object->resource_sem);
        if (res_status != OS_NO_ERR)
        {
            CDIDB_ERROR("OSSemPost failed with error 0x%x",res_status);
            status = CDIDB_FAILURE;
        }
    }
    else
    {
        CDIDB_RELEASE_DEVICEOBJECT_SEM(device_object);
    }

    CDIDB_EXIT("Status : %s : Status : 0x%x ",(status==CDIDB_SUCCESS)?"SUCCESS":"FAILED",status);
    
    return status;
}



/********************************************************************************/
/*  FUNCTION        : CDIDB_CloseDevice()                                       */
/*  Description     : Client makes a CDIDB_CloseDevice Call                     */
/*  Actor           : CDI Clients (SHIM or Master Slave)                        */
/*  Pre-Conditions  : CDI DB Opened & Not Acquired                              */
/*  Post-Conditions : CDI Device Closed                                         */
/*  Inputs          : pCDISession : Session handle to be closed                 */
/*  Return          : CDIDB_SUCCESS   : Successful completion of the API        */
/*                    CDIDB_FAILURE   : Generic error                           */
/*                    CDIDB_INVALID_PARAMETER : Parameter passed is invalid     */
/********************************************************************************/



CDIDB_STATUS CDIDB_CloseDevice (void * pCDISession)
{

    CDIDB_STATUS status = CDIDB_SUCCESS;
    CDIDB_Session_t *session = NULL;
    CDIDB_DeviceObject_t *device_object = NULL;
    int32_t rval = 0;
    

    CDIDB_ENTRY(" ");

    if (pCDISession == NULL)
    {
        CDIDB_ERROR("Invalid Parameter");
        return CDIDB_INVALID_PARAMETER;
    }
    session = (CDIDB_Session_t *)pCDISession;
    
    
    CDIDB_PEND();
    
#ifdef  CDIDB_DEBUG_ENABLED 
    /* This define shall enabled only if there is any suspicion of CDIDB handle getting corrupted */
    if (cdidb_IsSessionValid(session) == FALSE)
    {
        return CDIDB_INVALID_HANDLE;
    }
#endif
    
    device_object = session->cdi_device_object;

    CDIDB_ACQUIRE_DEVICEOBJECT_SEM(device_object);
    
    if (session == device_object->current_session)
    {
        CDIDB_ERROR("Session is not released before closing");
        CDIDB_RELEASE_DEVICEOBJECT_SEM(device_object);
        CDIDB_POST();
        return CDIDB_FAILURE;
    }

    status = cdidb_RemoveSessionFromDeviceObject(session);

    if (status == CDIDB_SUCCESS)
    {
        device_object->user_count--;
        
        if (device_object->user_count == 0)
        {
            rval = CDIDB_CLOSE(device_object->device_fd);
        }
    }

    if (rval != 0)
    {
        CDIDB_ERROR("CDIDB_CLOSE Failed for device %d, errno : %d",device_object->device_fd,errno);
        status = CDIDB_FAILURE;
    }

    CDIDB_RELEASE_DEVICEOBJECT_SEM(device_object);
    
    CDIDB_POST();

    CDIDB_EXIT("Status : %s : Status : 0x%x ",(status==CDIDB_SUCCESS)?"SUCCESS":"FAILED",status);
    
    return status;
}



/********************************************************************************/
/*  FUNCTION        : CDIDB_Terminate()                                         */
/*  Description     : Cleanup  the CDI DB Data Structures                       */
/*  Actor           : Exit Code                                                 */
/*  Pre-Conditions  : CDI Device Drivers are loaded and CDI DB is initialised   */
/*  Post-Conditions : CDI DB resources are freed                                */
/*  Return          : CDIDB_SUCCESS   : Successful completion of the API        */
/*                    CDIDB_FAILURE   : Generic error                           */
/********************************************************************************/

CDIDB_STATUS	CDIDB_Terminate (void)
{
    /* TBD - Implement this once semaphore delete API is implemented */
    CDIDB_ERROR("Not Implemented");
    return CDIDB_FAILURE;
}


#if defined TEST_STUBS

static void print_all_data()
{
    CDIDB_DeviceObjectList_t *list =  gpcdidb_devices;
    CDIDB_SessionList_t* ses_list;
    int idx = 0,jdx=0;

    CDIDB_DBG("========== Dump All Data Start  =========");
    
    while (list != NULL)
    {
        
        CDIDB_DBG("========== Element %d =========",idx);
        CDIDB_DBG("Name : %s Address : %p",list->cdidb_dev_object.device_name,&list->cdidb_dev_object);
        CDIDB_DBG("Device fd : 0x%x",list->cdidb_dev_object.device_fd);
        CDIDB_DBG("resource_sem : %p",list->cdidb_dev_object.resource_sem);
        CDIDB_DBG("device_state : %p",list->cdidb_dev_object.device_state);
        CDIDB_DBG("device_state_size : %d ",list->cdidb_dev_object.device_state_size);

        ses_list = list->cdidb_dev_object.device_session_list;

        CDIDB_DBG("========== Session Start =========");
        jdx=0;
        while (ses_list != NULL)
        {
            CDIDB_DBG("========== Session %d =========",jdx);
            CDIDB_DBG("Session Object : %p ",&ses_list->session);
            CDIDB_DBG("CDI Device Object : %p ",ses_list->session.cdi_device_object);
            CDIDB_DBG("Session id : %d",ses_list->session.session_id); 
            CDIDB_DBG("acquisition_count : %d",ses_list->session.acquisition_count); 
            ses_list = ses_list->next_session;
            jdx++;
        }
        CDIDB_DBG("========== Session End =========");
        
        CDIDB_DBG("user_count : %d",list->cdidb_dev_object.user_count);
        CDIDB_DBG("current_session : %p ",list->cdidb_dev_object.current_session);
        CDIDB_DBG("max_session : %d",list->cdidb_dev_object.max_session);

        idx++;
        list = list->next_device;
    }

    CDIDB_DBG("========== Dump All Data END  =========");
}

void Testapp()
{

    int ret = 0;


    void *session1_handle;
    void *session2_handle;

    void *session3_handle;
    void *session4_handle;


    int fd1;
    int fd2;

    CDIDB_LNBState state1;
    uint32_t size1 = sizeof(CDIDB_LNBState);

    CDIDB_LNBState state2;
    uint32_t size2 = sizeof(CDIDB_LNBState);


        print_all_data();

    
    ret = CDIDB_Initialize ();

    if (ret != CDIDB_SUCCESS)
    {
        CDIDB_ERROR("CDIDB_Initialize Failed\n");
    }
    else
    {
        CDIDB_DBG("CDIDB_Initialize Succeded\n");
    }

    print_all_data();

    ret = CDIDB_OpenDevice( LNB_DEVICE_NAME"0",&session1_handle);

    if (ret != CDIDB_SUCCESS)
    {
        CDIDB_ERROR("CDIDB_OpenDevice Failed\n");
    }
    else
    {
        CDIDB_DBG("CDIDB_OpenDevice Succeded : %p\n",session1_handle);
    }

    print_all_data();

    
    ret = CDIDB_OpenDevice( LNB_DEVICE_NAME"0",&session2_handle);

    if (ret != CDIDB_SUCCESS)
    {
        CDIDB_ERROR("CDIDB_OpenDevice Failed\n");
    }
    else
    {
        CDIDB_DBG("CDIDB_OpenDevice Succeded : %p\n",session2_handle);
    }

    print_all_data();
    
    ret = CDIDB_AcquireDevice( session1_handle,
                                0,
                                &fd1,
                                (CDIDeviceState)  &state1,
                                &size1,
                                100);

    if (ret != CDIDB_SUCCESS)
    {
        CDIDB_ERROR("CDIDB_AcquireDevice Failed\n");
    }
    else
    {
        CDIDB_DBG("CDIDB_AcquireDevice Succeded : %p\n",session1_handle);
    }
    print_all_data();

    ret = CDIDB_ReleaseDevice(session1_handle,
                              (CDIDeviceState) &state1,
                               size1);

    if (ret != CDIDB_SUCCESS)
    {
        CDIDB_ERROR("CDIDB_ReleaseDevice Failed\n");
    }
    else
    {
        CDIDB_DBG("CDIDB_ReleaseDevice Succeded : %p\n",session1_handle);
    }

    print_all_data();

    ret = CDIDB_AcquireDevice( session2_handle,
                                0,
                                &fd2,
                                (CDIDeviceState)  &state2,
                                &size2,
                                100);

    if (ret != CDIDB_SUCCESS)
    {
        CDIDB_ERROR("CDIDB_AcquireDevice Failed\n");
    }
    else
    {
        CDIDB_DBG("CDIDB_AcquireDevice Succeded : %p\n",session2_handle);
    }

    print_all_data();
    
    ret = CDIDB_ReleaseDevice(session2_handle,
                              (CDIDeviceState) &state2,
                               size2);

    if (ret != CDIDB_SUCCESS)
    {
        CDIDB_ERROR("CDIDB_ReleaseDevice Failed\n");
    }
    else
    {
        CDIDB_DBG("CDIDB_ReleaseDevice Succeded : %p\n",session2_handle);
    }

    print_all_data();

    ret = CDIDB_OpenDevice( LNB_DEVICE_NAME"0",&session3_handle);

    if (ret != CDIDB_SUCCESS)
    {
        CDIDB_ERROR("CDIDB_OpenDevice Failed\n");
    }
    else
    {
        CDIDB_DBG("CDIDB_OpenDevice Succeded : %p\n",session3_handle);
    }

    print_all_data();

    


    ret = CDIDB_CloseDevice (session2_handle);
    if (ret != CDIDB_SUCCESS)
    {
        CDIDB_ERROR("CDIDB_CloseDevice Failed\n");
    }
    else
    {
        CDIDB_DBG("CDIDB_CloseDevice Succeded : %p\n",session2_handle);
    }
    
    print_all_data();


    ret = CDIDB_CloseDevice (session1_handle);
    if (ret != CDIDB_SUCCESS)
    {
        CDIDB_ERROR("CDIDB_CloseDevice Failed\n");
    }
    else
    {
        CDIDB_DBG("CDIDB_CloseDevice Succeded : %p\n",session1_handle);
    }
    print_all_data();
    
        ret = CDIDB_OpenDevice( LNB_DEVICE_NAME"0",&session4_handle);

    if (ret != CDIDB_SUCCESS)
    {
        CDIDB_ERROR("CDIDB_OpenDevice Failed\n");
    }
    else
    {
        CDIDB_DBG("CDIDB_OpenDevice Succeded : %p\n",session4_handle);
    }

    print_all_data();

    
}
#endif


