/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : DUPM(Device User Profile Manager)
*  File Name         : dupm_api.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "apiprov.h"
#include "memman.h"
#include "http_api_async.h"
#include "netutils.h"
#include "systemlocator.h"
#include "systemstring.h"
#include "systemutil_dlist.h"
#include "dupm_api.h"
#include "dupm_task.h"
#include "dupm_int.h"
#include "dupmc_int.h"
#include "dupmc_cache.h"
#include "dupm_prop_listener.h"
#include "systemutil_thread.h"
/*For debugs*/
#include "coredbg.h"
#include "apixdbg.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/


static SYSTEMUTIL_THR_Mutex_t dupmc_prop_listener_mutex;
static DUPM_PROP_LISTENER f_prop_listeners[(UBYTE)DUPM_API_PROPERTY_LAST_VALUE - 1];
static UBYTE f_num_of_prop_registered = 0;

#define PropListenerMutexUnLock()    SYSTEMUTIL_THR_MutexUnlock(&dupmc_prop_listener_mutex);

/******************************************************************************
 *  Function Name : DUPMPropChangeListenerMutexInit
 *  Description   : Intialises a mutex. This is used for protecting the read and write for
 *                  the propety change listener list
 *
 *  Parameters    : None
 *
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 *****************************************************************************/
SYSTEM_STATUS DUPMPropChangeListenerMutexInit()
{
    SYSTEM_STATUS status;

    status = SYSTEMUTIL_THR_MutexInit(&dupmc_prop_listener_mutex,NULL,NULL);

    return status;
}

/******************************************************************************
 *  Function Name : DUPMPropChangeListenerMutexDestroy
 *  Description   : Destorys the property change listener mutex.
 *
 *  Parameters    : None
 *
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 *****************************************************************************/
SYSTEM_STATUS DUPMPropChangeListenerMutexDestroy()
{
    SYSTEM_STATUS status;

    status = SYSTEMUTIL_THR_MutexDestroy(&dupmc_prop_listener_mutex);

    return status;
}

/******************************************************************************
 *  Function Name : IsCallbackSlotFree
 *  Description   : Returns if the slot for storing a listener callback is free or not
 *
 *  Parameters    : [in] prop_listener => property listener structure for the property
 *                  [in] Clbk => Property listener callback
 *
 *  Changes       :
 *  Returns       : TRUE if free else FALSE
 *****************************************************************************/
static BOOLEAN IsCallbackSlotFree(DUPM_PROP_LISTENER *prop_listener,DUPM_API_PropertyListenerCb Clbk)
{
    BOOLEAN clbk_slot_free = TRUE;
    UBYTE clbk_idx = 0;

    for(;clbk_idx < prop_listener->num_of_listeners;clbk_idx++)
    {
        if(prop_listener->listeners[clbk_idx] == Clbk)
        {
            break;
        }
    }

    if((clbk_idx == prop_listener->num_of_listeners)&&(prop_listener->num_of_listeners == DUPM_MAX_NUM_LISTENER_CBS))
    {
        clbk_slot_free = FALSE;
    }
    return clbk_slot_free;
}

/******************************************************************************
 *  Function Name : IsListenerSlotsFree
 *  Description   : Returns if the slot for storing a listener callback is free or not
 *
 *  Parameters    : [in] request => Listener request
 *
 *  Changes       :
 *  Returns       : TRUE if free else FALSE
 *****************************************************************************/
BOOLEAN IsListenerSlotsFree(DUPM_PROP_LISTENER_REQUEST *request)
{
    BOOLEAN slots_free = TRUE;
    UBYTE prop_idx = 0;
    ULONG req_prop_idx = 0;
    DUPM_PROP_LISTENER *prop_listeners = f_prop_listeners;
    UBYTE num_props_registered = f_num_of_prop_registered;

    if(num_props_registered > 0)
    {
        for(;(req_prop_idx < request->num_of_props)&&(slots_free == TRUE);req_prop_idx++)
        {
            for(;(prop_idx < num_props_registered)&&(slots_free == TRUE);prop_idx++)
            {
                if(prop_listeners[prop_idx].prop == request->prop_list[req_prop_idx])
                {
                    slots_free = IsCallbackSlotFree(&prop_listeners[prop_idx],request->Clbk);
                    break;
                }
            }
        }
    }
    return slots_free;
}

/******************************************************************************
 *  Function Name : PropListenerMutexLock
 *  Description   : Locks the property change listener mutex
 *
 *  Parameters    : None
 *
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 *****************************************************************************/
static SYSTEM_STATUS PropListenerMutexLock(void)
{
    SYSTEM_STATUS sys_status;

    sys_status = SYSTEMUTIL_THR_MutexLock(&dupmc_prop_listener_mutex);

    return sys_status;
}

/******************************************************************************
 *  Function Name : NotifyPropertyInfoChange
 *  Description   : Notifies any change in the property information by calling the
 *                  notify change callbacks
 *
 *  Parameters    : [in] prop_info => Property info
 *
 *  Changes       :
 *  Returns       : None
 *****************************************************************************/
void NotifyPropertyInfoChange(DUPM_API_PROPERTY_INFO *prop_info,DUPM_API_PropertyListenerCb specific_listener)
{
    SYSTEM_STATUS status;
    UBYTE listener_prop_idx = 0;
    UBYTE listener_idx = 0;
    DUPM_PROP_LISTENER *prop_listeners = f_prop_listeners;

    status = PropListenerMutexLock();
    if(SYSTEM_STATUS_IS_OK(status))
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NotifyPropertyInfoChange","Num of properties registered for listener: %d",
                                                                              f_num_of_prop_registered));
        if(f_num_of_prop_registered)
        {
            for(;listener_prop_idx < ((UBYTE)DUPM_API_PROPERTY_LAST_VALUE - 1);listener_prop_idx++)
            {
                if(prop_listeners[listener_prop_idx].prop == prop_info->type)
                {
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NotifyPropertyInfoChange","Property type:%d",prop_info->type));
                    break;
                }
            }

            if(listener_prop_idx < ((UBYTE)DUPM_API_PROPERTY_LAST_VALUE - 1))
            {
                /*If a specific listener is passed, then notify only that listener and ignore the rest*/
                if(specific_listener != NULL)
                {
                    specific_listener(prop_info);
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NotifyPropertyInfoChange","Notified specified listener"));
                }
                else
                {
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NotifyPropertyInfoChange","Notify %d listeners",
                                                                                          prop_listeners[listener_prop_idx].num_of_listeners));
                    for(;listener_idx < prop_listeners[listener_prop_idx].num_of_listeners;listener_idx++)
                    {
                        prop_listeners[listener_prop_idx].listeners[listener_idx](prop_info);
                    }
                }
            }
        }
        PropListenerMutexUnLock();
    }
}

/******************************************************************************
 *  Function Name : NotifyChangeOnRegistration
 *  Description   : Notifies any change when the listener callback is first registered
 *
 *  Parameters    : [in] request => Property info listener request
 *
 *  Changes       :
 *  Returns       : None
 *****************************************************************************/
static void NotifyChangeOnRegistration(DUPM_PROP_LISTENER_REQUEST *request)
{
    PL_DUPM_TASK_MSG msg = {DUPM_EV_INVALID,NULL};
    DUPM_PROP_LISTENER_REQUEST *prop_listener_request;
    ULONG prop_list_size;
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    prop_listener_request = (DUPM_PROP_LISTENER_REQUEST *)DUPMC_MALLOC(sizeof(DUPM_PROP_LISTENER_REQUEST));
    if(prop_listener_request != NULL)
    {
        prop_list_size = request->num_of_props * sizeof(DUPM_API_PROPERTY);
        prop_listener_request->prop_list = (DUPM_API_PROPERTY *)DUPMC_MALLOC(prop_list_size);
        if(prop_listener_request->prop_list != NULL)
        {
            prop_listener_request->num_of_props = request->num_of_props;
            memcpy(prop_listener_request->prop_list,request->prop_list,prop_list_size);
            prop_listener_request->Clbk = request->Clbk;

            /*Fill the msg details*/
            msg.event = DUPM_EV_PROP_LISTENER_REG;
            msg.payload = prop_listener_request;

            status = DUPM_PostEvent(&msg);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DUPMC_FREE(prop_listener_request->prop_list);
                DUPMC_FREE(prop_listener_request);
            }
            else
            {
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"RegisterPropertyListener","Posting success to DUPM task"));
            }
        }
        else
        {
            DUPMC_FREE(prop_listener_request);
        }
    }
}


/******************************************************************************
 *  Function Name : RegisterPropertyListener
 *  Description   : Resgisters the property listener
 *
 *  Parameters    : [in] request => Property info listener request
 *
 *  Changes       :
 *  Returns       : None
 *****************************************************************************/
void RegisterPropertyListener(DUPM_PROP_LISTENER_REQUEST *request)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    ULONG prop_listener_idx = 0;
    UBYTE clbk_idx = 0;
    DUPM_PROP_LISTENER *prop_listener = f_prop_listeners;
    UBYTE num_of_props_registered = f_num_of_prop_registered;
    UBYTE prop_idx = 0;

    status = PropListenerMutexLock();
    if(SYSTEM_STATUS_IS_OK(status))
    {
        for(;prop_listener_idx < request->num_of_props;prop_listener_idx++)
        {
            for(prop_idx = 0;prop_idx < num_of_props_registered;prop_idx++)
            {
                if(prop_listener[prop_idx].prop == request->prop_list[prop_listener_idx])
                {
                    break;
                }
            }

            if(prop_idx < num_of_props_registered)
            {
                for(;clbk_idx < prop_listener[prop_idx].num_of_listeners;clbk_idx++)
                {
                    if(prop_listener[prop_idx].listeners[clbk_idx] == request->Clbk)
                    {
                        break;
                    }
                }

                if(clbk_idx == prop_listener[prop_idx].num_of_listeners)
                {
                    prop_listener[prop_idx].listeners[clbk_idx] = request->Clbk;
                    prop_listener[prop_idx].num_of_listeners++;
                }
            }
            else
            {
                prop_listener[prop_idx].prop = request->prop_list[prop_listener_idx];
                prop_listener[prop_idx].listeners[0] = request->Clbk;
                prop_listener[prop_idx].num_of_listeners++;
                num_of_props_registered++;
            }
        }

        PropListenerMutexUnLock();
        f_num_of_prop_registered = num_of_props_registered;

        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"RegisterPropertyListener","Posting registration to DUPM"));

        /*Callbacks are registered. Post a message to DUPM task to notify the property changes by the callback*/
        NotifyChangeOnRegistration(request);
    }
}

/******************************************************************************
 *  Function Name : DUPMC_NotifyPropInfoRegistered
 *  Description   : Notifies about property information change by calling the
 *                  callback function
 *
 *  Parameters    : [in] msg => Payload
 *
 *  Changes       :
 *  Returns       : None
 *****************************************************************************/
STATUS DUPMC_NotifyPropInfoRegistered(PL_DUPM_TASK_MSG *msg)
{
    STATUS status = OK;
    DUPM_PROP_LISTENER_REQUEST *listener_reg_req = (DUPM_PROP_LISTENER_REQUEST *)msg->payload;
    ULONG prop_idx = 0;
    SYSTEM_STATUS sys_status;

    /*Lock the cache before accessing the cache*/
    sys_status = DUPMCCacheLock();
    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        for(;prop_idx < listener_reg_req->num_of_props;prop_idx++)
        {
            switch(listener_reg_req->prop_list[prop_idx])
            {
                case DUPM_API_PROPERTY_PROVISIONING_INFO:
                {
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_NotifyPropInfoRegistered","Fetching prov info"));
                    NotifyProvPropResponseFromCache(listener_reg_req->Clbk);
                    break;
                }
                default:
                    break;
            }
        }
        DUPMCCacheUnLock();
    }

    /*Free the memory used in payload*/
    DUPMC_FREE(listener_reg_req->prop_list);
    DUPMC_FREE(listener_reg_req);

    return status;
}

