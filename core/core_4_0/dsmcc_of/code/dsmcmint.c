/*****************************************************************************
*  Copyright (c) 1995-1999  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core 3
*  Task/Module Name    :    DSMCC
*  File Name           :    DsmCmInt.c
*  Author              :    Nick Howroyd
*  Originated          :
*
*  Description         :    Message Cache Manager (internal)
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.5  $$Author:   HOWROYDN  $$Date:   May 04 2001 14:45:08  $
*
******************************************************************************/

/* General includes */
#include <string.h>
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apixdbg.h"
#include "apirtc.h"

/* Intramodule includes */
#include "cmi_cmm.h"
#include "dsmevent.h"
#include "dsm_pu_of.h"
#include "dsm_nq_of.h"
#include "dsm_err.h"
#include "dsmccdbm_of.h"
#include "dbconfig.h"
#include "coredbg.h"
#include "rtc.h"

/* Intermodule includes */
#include "dsmmcm.h"
#include "dsmcmint.h"

/*MCM shared global data*/
static MCM_DATA f_mcm_data;
static ULONG f_module_memory_used;

static void MCMDescheduleModule(USHORT mod_cache_index);
static void MCMDescheduleDii(USHORT dii_cache_index);
static void MCMDescheduleDsi(USHORT dsi_cache_index);

#ifdef CORE_DSMCC_OPEN_FILTER
static void MCMCreateInternalModuleRequests(UBYTE *p_module_data);

extern STATUS ProcessIorInDir(UBYTE *p_data, ULONG *p_bits_processed, IOP_IOR *p_obj_ior);
#endif /* CORE_DSMCC_OPEN_FILTER */

/*******************************************************************************
 *
 *  Function Name : MCMGetPointerToInternalData
 *  Description   : Called on initialisation to give access to internal arrays
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
MCM_DATA *MCMGetPointerToInternalData(void)
{
    return (&f_mcm_data);
}


/*******************************************************************************
 *
 *  Function Name : MCMUpdateCachedModules
 *  Description   : On receipt of a new DII, check how many modules in cache this
 *                  DII describes, discard old modules and update all associated
 *                  cache records.
 *  Parameters    : dii_tid_ext
 *                  dii_pid
 *  Changes       : f_mcm_data.dii_cache
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS MCMUpdateCachedModules(USHORT dii_cache_index)
{
    STATUS mod_found;
    USHORT mod_cache_index;
    USHORT old_dii_index;
    USHORT dii_pid;
    USHORT dii_tid_ext;
    UBYTE new_mod_version;
    ULONG carousel_id;
    STATUS status = OK;

    dii_pid = f_mcm_data.dii_cache[dii_cache_index].pid;
    dii_tid_ext = f_mcm_data.dii_cache[dii_cache_index].tid_ext;
    carousel_id = f_mcm_data.dii_cache[dii_cache_index].carousel_id;

    /*For each module in cache*/
    for(mod_cache_index = 0; mod_cache_index < f_mcm_data.mcm_cache_count; mod_cache_index++)
    {
        /*If module resident in cache and of correct carousel ID*/
        if((f_mcm_data.mod_cache[mod_cache_index].arrival_state == MCM_MESSAGE_IN_CACHE) &&
           (f_mcm_data.mod_cache[mod_cache_index].carousel_id == carousel_id))
        {
            mod_found = SIENQGetModuleVersionNoFromDii(dii_pid, 
                                                       dii_tid_ext, 
                                                       f_mcm_data.mod_cache[mod_cache_index].tid_ext,
                                                       &new_mod_version, 
                                                       DSM_SI_TIMEOUT);

            /*If this module described by new DII*/
            if(mod_found == OK)
            {
                /*NOTE:This module may have been described by an older DII previously
                This old DII should now be removed from cache*/
                if(dii_tid_ext != f_mcm_data.mod_cache[mod_cache_index].dii_tid_ext)
                {
                    if(MCMFindCachedDii(f_mcm_data.mod_cache[mod_cache_index].dii_tid_ext, dii_pid, &old_dii_index) == OK)
                    {
                        MCMDiscardDii(old_dii_index);
                    }
                }

                /*If module up to date*/
                if(f_mcm_data.mod_cache[mod_cache_index].version == new_mod_version)
                {
                    /*Store the DII Table ID Ext of DII that refers to this module in mod_cache structure*/
                    f_mcm_data.mod_cache[mod_cache_index].dii_tid_ext = dii_tid_ext;

                    (void)MCMOpenFilterModAcquired(f_mcm_data.mod_cache[mod_cache_index].pid, 
                                                   f_mcm_data.mod_cache[mod_cache_index].tid_ext);
                }
                else
                {
                    /*Discard out of date module */
                    if(MCMDiscardOldModule(mod_cache_index)!=OK)
                    {
                        status = ERROR;
                        break;
                    }
                }
            }
            else if(mod_found == DSM_MODULE_NOT_FOUND)
            {
                /*If module in cache was previously described by this DII*/
                if(f_mcm_data.mod_cache[mod_cache_index].dii_tid_ext == dii_tid_ext)
                {
                    /*Module was previously described by this DII but is no longer*/
                    /*Discard out of date module*/
                    if(MCMDiscardOldModule(mod_cache_index)!=OK)
                    {
                        status = ERROR;
                        break;
                    }
                }
            }
            else /*Error - Failed to perform sienq on DII*/
            {
                DSMError(DSM_UNRECOVERABLE_ERROR | MCM_DII_SIENQ_FAILURE);
                status = ERROR;
                break;
            }
        }
    }/*for*/

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : MCMDiscardOldModule
 *  Description   : Discard an old / out of date module from cache and schedule
 *                  the acquisition of new version if required.
 *
 *  Parameters    : mod_cache_index
 *  Changes       : f_mcm_data.mod_cache
 *  Returns       : void
 *
 ******************************************************************************/
STATUS MCMDiscardOldModule(USHORT mod_cache_index)
{
    STATUS status = OK;
    ULONG time_stamp = 0;
    

    /*In the MCM_DISCARD_PENDING update_state, the DII mod count will already have been
      resolved in MCMUpdateCachedModules() for this out of date module
      Therefor DII mod_count decrement not needed here.*/

    /*In the MCM_UPDATE_PENDING update_state, the DII mod count will NOT have been
      resolved, therefor mod_count decrement will be required by this call*/


    /*************Discard Old Module********************************/

    /*If this module can be discarded now*/
    if((f_mcm_data.mod_cache[mod_cache_index].arrival_state == MCM_MESSAGE_IN_CACHE)&&
       (f_mcm_data.mod_cache[mod_cache_index].open_count == 0))
    {
        time_stamp = f_mcm_data.mod_cache[mod_cache_index].time_stamp;
        
        /*Discard the old module*/
        MCMDiscardModule(mod_cache_index);

        /***************Reschedule Module Acquisition (if necessary)***/

        /*If new version of this module is required immediately then begin its acquisition*/
        /*This state would have been set by MCMUpdateModuleOnClosure()*/
        if(f_mcm_data.mod_cache[mod_cache_index].update_state == MCM_UPDATE_PENDING)
        {
            f_mcm_data.mod_cache[mod_cache_index].time_stamp = time_stamp;
            
            status = MCMExtractModule(f_mcm_data.mod_cache[mod_cache_index].pid,
                                      f_mcm_data.mod_cache[mod_cache_index].tid_ext,
                                      f_mcm_data.mod_cache[mod_cache_index].timeout,
                                      FALSE,
                                      f_mcm_data.mod_cache[mod_cache_index].size,
                                      f_mcm_data.mod_cache[mod_cache_index].block_size,
                                      mod_cache_index,
                                      DSMCCGetSubtableRequestType(DOWNLOAD_DATA_BLOCK_MSG, TRUE));

            if(status == ACQUIRING_MSG_NOW)
            {
                status = OK;
            }
            /*NOTE: Correct version field has already been set in MCMUpdateModuleOnClosure()*/
        }
    }
    else /*Mark this module for discarding as soon as possible*/
    {
        f_mcm_data.mod_cache[mod_cache_index].update_state = MCM_DISCARD_PENDING;
    }

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : MCMDiscardAllModule
 *  Description   : Discard all the modules from cache 
 *
 *  Parameters    : void
 *  Changes       : Nil
 *  Returns       : void
 *
 ******************************************************************************/
void MCMDiscardAllModule(UBYTE module_removal_from_cache)
{
    USHORT indx;

    for(indx = 0; indx < f_mcm_data.mcm_cache_count; indx++)
    {
        if(f_mcm_data.mod_cache[indx].arrival_state != MCM_UNUSED_CACHE_ELEMENT)
        {
            if(module_removal_from_cache == TRUE)
            {
                /*Discard the module*/
                MCMDiscardModule(indx);
            }
            else
            {
                /*Deschedule All the module filters*/
                MCMDescheduleModule(indx);
            }
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : MCMDiscardAllModuleTimers
 *  Description   : Discard all the modules Timer from cache
 *
 *  Parameters    : void
 *  Changes       : Nil
 *  Returns       : void
 *
 ******************************************************************************/
void MCMDiscardAllModuleTimers(void)
{
    USHORT indx;
    UBYTE taskId = OSGetTaskID();

    for(indx = 0; indx < f_mcm_data.mcm_cache_count; indx++)
    {
        if(f_mcm_data.mod_cache[indx].arrival_state != MCM_UNUSED_CACHE_ELEMENT)
        {
            if (f_mcm_data.mod_cache[indx].srg_timer_id != INVALID_TIMER_ID)
            {
                (void)TimerClearTimerEx(taskId, f_mcm_data.mod_cache[indx].srg_timer_id);
                f_mcm_data.mod_cache[indx].srg_timer_id = INVALID_TIMER_ID;
            }
            
            MCMClearObjectTimer(&f_mcm_data.mod_cache[indx].timer_id);
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : MCMDiscardModule
 *  Description   : Discard a module from cache 
 *
 *  Parameters    : mod_cache_index
 *  Changes       : f_mcm_data.mod_cache
 *  Returns       : void
 *
 ******************************************************************************/
void MCMDiscardModule(USHORT mod_cache_index)
{
    UBYTE taskId = OSGetTaskID();

    /*Discard the module*/
    DSMCCDisableMsg(f_mcm_data.mod_cache[mod_cache_index].pid,
                    DOWNLOAD_DATA_BLOCK_MSG,
                    f_mcm_data.mod_cache[mod_cache_index].tid_ext,
                    DSMCCGetSubtableRequestType(DOWNLOAD_DATA_BLOCK_MSG, FALSE));

    if(f_module_memory_used > 0)
    {
        f_module_memory_used -= f_mcm_data.mod_cache[mod_cache_index].size;
    }

    if (f_mcm_data.mod_cache[mod_cache_index].srg_timer_id != INVALID_TIMER_ID)
    {
        (void)TimerClearTimerEx(taskId, f_mcm_data.mod_cache[mod_cache_index].srg_timer_id);
        f_mcm_data.mod_cache[mod_cache_index].srg_timer_id  = INVALID_TIMER_ID;
    }
    
    MCMClearObjectTimer(&f_mcm_data.mod_cache[mod_cache_index].timer_id);
    f_mcm_data.mod_cache[mod_cache_index].time_stamp    = 0;
    f_mcm_data.mod_cache[mod_cache_index].arrival_state = MCM_UNUSED_CACHE_ELEMENT;
}


/*******************************************************************************
 *
 *  Function Name : MCMDescheduleModule
 *  Description   : Deschedule All the module filters 
 *
 *  Parameters    : mod_cache_index
 *  Changes       : f_mcm_data.mod_cache
 *  Returns       : void
 *
 ******************************************************************************/
static void MCMDescheduleModule(USHORT mod_cache_index)
{
    /*Discard the module*/
    DSMCCDisableMsg(f_mcm_data.mod_cache[mod_cache_index].pid,
                    DOWNLOAD_DATA_BLOCK_MSG,
                    f_mcm_data.mod_cache[mod_cache_index].tid_ext,
                    DSM_SUBTABLE_DESCHEDULE_REQUEST);
}


/*******************************************************************************
 *
 *  Function Name : MCMDiscardAllDii
 *  Description   : Discard All DII from cache
 *
 *  Parameters    : void
 *  Changes       : Nil
 *  Returns       : void
 *
 ******************************************************************************/
void MCMDiscardAllDii(UBYTE dii_removal_from_cache)
{
    USHORT indx;

    for(indx = 0; indx < f_mcm_data.dii_cache_count; indx++)
    {
        if(f_mcm_data.dii_cache[indx].arrival_state != MCM_UNUSED_CACHE_ELEMENT)
        {
            if(dii_removal_from_cache == TRUE)
            {
                MCMDiscardDii(indx);
            }
            else
            {
                MCMDescheduleDii(indx);
            }
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : MCMDiscardAcqQueue
 *  Description   : Discard All acquision queue from cache
 *
 *  Parameters    : void
 *  Changes       : Nil
 *  Returns       : void
 *
 ******************************************************************************/
void MCMDiscardAcqQueue(void)
{
    USHORT indx;

    for(indx = 0; indx < MCM_MAX_MOD_ACQ_QUEUE; indx++)
    {
        if(f_mcm_data.mod_acq_queue[indx].state != MCM_QUEUE_ENTRY_UNUSED)
        {
            f_mcm_data.mod_acq_queue[indx].state = MCM_QUEUE_ENTRY_UNUSED;
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : MCMDiscardInAcqModules
 *  Description   : Discard All in acquision modules from cache
 *
 *  Parameters    : void
 *  Changes       : Nil
 *  Returns       : void
 *
 ******************************************************************************/
void MCMDiscardInAcqModules(void)
{
    USHORT indx;

    for(indx = 0; indx < f_mcm_data.mcm_cache_count; indx++)
    {
        if(f_mcm_data.mod_cache[indx].arrival_state != MCM_UNUSED_CACHE_ELEMENT)
        {
            /*If this module is not in cache yet or is not upto date*/
            if((f_mcm_data.mod_cache[indx].arrival_state != MCM_MESSAGE_IN_CACHE)||
               (f_mcm_data.mod_cache[indx].update_state != MCM_MSG_UP_TO_DATE))
            {      
                /*Discard the module*/
                MCMDiscardModule(indx);
            }
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : MCMDiscardDii
 *  Description   : Discard a DII from cache that no lnger describes any modules
 *                  that reside in cache
 *
 *  Parameters    : dii_cache_index
 *  Changes       : f_mcm_data.dii_cache
 *  Returns       : void
 *
 ******************************************************************************/
void MCMDiscardDii(USHORT dii_cache_index)
{
    DSMCCDisableMsg(f_mcm_data.dii_cache[dii_cache_index].pid,
                    DOWNLOAD_INFO_INDICATION_MSG,
                    f_mcm_data.dii_cache[dii_cache_index].tid_ext,
                    DSMCCGetSubtableRequestType(DOWNLOAD_INFO_INDICATION_MSG, FALSE));

    if(f_module_memory_used > 0)
    {
        f_module_memory_used -= DSM_DSI_DII_DEFAULT_SIZE;
    }
    
    MCMClearObjectTimer(&f_mcm_data.dii_cache[dii_cache_index].timer_id);
    f_mcm_data.dii_cache[dii_cache_index].time_stamp    = 0;
    f_mcm_data.dii_cache[dii_cache_index].arrival_state = MCM_UNUSED_CACHE_ELEMENT;
}


/*******************************************************************************
 *
 *  Function Name : MCMDescheduleDii
 *  Description   : Deschedule DII from cache 
 *
 *  Parameters    : dii_cache_index
 *  Changes       : f_mcm_data.dii_cache
 *  Returns       : void
 *
 ******************************************************************************/
static void MCMDescheduleDii(USHORT dii_cache_index)
{
    DSMCCDisableMsg(f_mcm_data.dii_cache[dii_cache_index].pid,
                    DOWNLOAD_INFO_INDICATION_MSG,
                    f_mcm_data.dii_cache[dii_cache_index].tid_ext,
                    DSM_SUBTABLE_DESCHEDULE_REQUEST);
}
    

/*******************************************************************************
 *
 *  Function Name : MCMDiscardAllDsi
 *  Description   : Discard a All DSI from cache
 *
 *  Parameters    : void
 *  Changes       : Nil
 *  Returns       : void
 *
 ******************************************************************************/
void MCMDiscardAllDsi(UBYTE dsi_removal_from_cache)
{
    USHORT indx;

    for(indx = 0; indx < MCM_MAX_CACHE_DSI; indx++)
    {
        if(f_mcm_data.dsi_desc[indx].arrival_state != MCM_UNUSED_CACHE_ELEMENT)
        {
            if(dsi_removal_from_cache == TRUE)
            {
                MCMDiscardDsi(indx);
            }
            else
            {
                MCMDescheduleDsi(indx);
            }
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : MCMDiscardDsi
 *  Description   : Discard a DSI from cache
 *
 *  Parameters    : dsi_cache_index
 *  Changes       : f_mcm_data.dsi_desc
 *  Returns       : void
 *
 ******************************************************************************/
void MCMDiscardDsi(USHORT dsi_cache_index)
{
    DSMCCDisableMsg(f_mcm_data.dsi_desc[dsi_cache_index].pid, 
                    DOWNLOAD_SERVER_INITIATE_MSG, 
                    f_mcm_data.dsi_desc[dsi_cache_index].tid_ext,
                    DSMCCGetSubtableRequestType(DOWNLOAD_SERVER_INITIATE_MSG, FALSE));

    (void)memset((void*)&f_mcm_data.dsi_desc[dsi_cache_index], 0, sizeof(DSI_MESSAGE_CACHE));
}


/*******************************************************************************
 *
 *  Function Name : MCMDescheduleDsi
 *  Description   : Deschedule DSI from cache
 *
 *  Parameters    : dsi_cache_index
 *  Changes       : f_mcm_data.dsi_desc
 *  Returns       : void
 *
 ******************************************************************************/
static void MCMDescheduleDsi(USHORT dsi_cache_index)
{
    DSMCCDisableMsg(f_mcm_data.dsi_desc[dsi_cache_index].pid, 
                    DOWNLOAD_SERVER_INITIATE_MSG, 
                    f_mcm_data.dsi_desc[dsi_cache_index].tid_ext,
                    DSM_SUBTABLE_DESCHEDULE_REQUEST);
}

    
/*******************************************************************************
 *
 *  Function Name : MCMFindCachedModuleByEsPid
 *  Description   : Looks for requested module in cache and returns its
 *                  cache_index if successful
 *  Parameters    : mod_id      - module id value
 *                  cache_index - array index to module's associated info
 *                  pid         - PID of the module
 *  Changes       :
 *  Returns       : MSG_NOT_CACHED or MSG_ALREADY_IN_CACHE
 *
 ******************************************************************************/
STATUS MCMFindCachedModuleByEsPid(USHORT mod_id, USHORT pid, USHORT *cache_index)
{
    STATUS mod_state = MSG_NOT_CACHED;
    USHORT array_index;

    for(array_index = 0; array_index < f_mcm_data.mcm_cache_count; array_index++)
    {
        /*If match then module has been requested by engine*/
        if((f_mcm_data.mod_cache[array_index].tid_ext == mod_id)&&
           (f_mcm_data.mod_cache[array_index].pid == pid)&&
           (f_mcm_data.mod_cache[array_index].arrival_state != MCM_UNUSED_CACHE_ELEMENT))
        {
            mod_state = MSG_ALREADY_IN_CACHE;
            *cache_index = array_index;
            break;
        }
    }

    return (mod_state);
}


/*******************************************************************************
 *
 *  Function Name : MCMFindCachedModuleByTimerId
 *  Description   : Looks for requested module in cache and returns its
 *                  cache_index if successful
 *  Parameters    : timer_id    - timer id for that module 
 *                  cache_index - array index to module's associated info
 *  Changes       :
 *  Returns       : MSG_NOT_CACHED or MSG_ALREADY_IN_CACHE
 *
 ******************************************************************************/
STATUS MCMFindCachedModuleByTimerId(ULONG timer_id, USHORT *cache_index)
{
    STATUS mod_state = MSG_NOT_CACHED;
    USHORT array_index;

    for(array_index = 0; array_index < f_mcm_data.mcm_cache_count; array_index++)
    {
        /*If match then module has been requested by engine*/
        if((f_mcm_data.mod_cache[array_index].timer_id == timer_id)&&
           (f_mcm_data.mod_cache[array_index].arrival_state != MCM_UNUSED_CACHE_ELEMENT))
        {
            mod_state = MSG_ALREADY_IN_CACHE;
            *cache_index = array_index;
            break;
        }
    }

    return (mod_state);
}

/*******************************************************************************
 *
 *  Function Name : MCMFindCachedModuleBySRGTimerId
 *  Description   : Looks for requested module in cache and returns its
 *                  cache_index if successful
 *  Parameters    : timer_id    - timer id for that module 
 *                  cache_index - array index to module's associated info
 *  Changes       :
 *  Returns       : MSG_NOT_CACHED or MSG_ALREADY_IN_CACHE
 *
 ******************************************************************************/
STATUS MCMFindCachedModuleBySRGTimerId(ULONG timer_id, USHORT *cache_index)
{
    STATUS mod_state = MSG_NOT_CACHED;
    USHORT array_index;

    for(array_index = 0; array_index < f_mcm_data.mcm_cache_count; array_index++)
    {
        /*If match then module has been requested by engine*/
        if((f_mcm_data.mod_cache[array_index].srg_timer_id == timer_id)&&
           (f_mcm_data.mod_cache[array_index].arrival_state != MCM_UNUSED_CACHE_ELEMENT))
        {
            mod_state = MSG_ALREADY_IN_CACHE;
            *cache_index = array_index;
            break;
        }
    }

    return (mod_state);
}


/*******************************************************************************
 *
 *  Function Name : MCMFindCachedModuleByCarouselId
 *  Description   : Looks for requested module in cache and returns its
 *                  cache_index if successful
 *  Parameters    : mod_id      - module id value
 *                  cache_index - array index to module's associated info
 *                  carousel_id - carousel id of the module
 *  Changes       :
 *  Returns       : MSG_NOT_CACHED or MSG_ALREADY_IN_CACHE
 *
 ******************************************************************************/
STATUS MCMFindCachedModuleByCarouselId(USHORT mod_id, ULONG carousel_id, USHORT *cache_index)
{
    STATUS mod_state = MSG_NOT_CACHED;
    USHORT array_index;

    for(array_index = 0; array_index < f_mcm_data.mcm_cache_count; array_index++)
    {
        /*If match then module has been requested by engine*/
        if((f_mcm_data.mod_cache[array_index].tid_ext == mod_id)&&
           (f_mcm_data.mod_cache[array_index].carousel_id == carousel_id)&&
           (f_mcm_data.mod_cache[array_index].arrival_state != MCM_UNUSED_CACHE_ELEMENT))
        {
            mod_state = MSG_ALREADY_IN_CACHE;
            *cache_index = array_index;
            break;
        }
    }

    return (mod_state);
}


/*******************************************************************************
 *
 *  Function Name : MCMFindCachedDII
 *  Description   : Looks for requested DII in cache and returns its
 *                  cache_index if successful
 *  Parameters    : tid_ext       - table id ext value
 *                  pid         - pid of DII
 *                  cache_index - array index to DII's associated info
 *  Changes       :
 *  Returns       : MSG_NOT_CACHED or MSG_ALREADY_IN_CACHE
 *
 ******************************************************************************/
STATUS MCMFindCachedDii(USHORT dii_tid_ext, USHORT pid, USHORT *cache_index)
{
    STATUS dii_state = MSG_NOT_CACHED;
    USHORT array_index;

    for(array_index = 0 ; array_index < f_mcm_data.dii_cache_count ; array_index++)
    {
        /*If match then DII has been requested by engine*/
        if((f_mcm_data.dii_cache[array_index].tid_ext == dii_tid_ext) &&
           (f_mcm_data.dii_cache[array_index].pid == pid) &&
           (f_mcm_data.dii_cache[array_index].arrival_state != MCM_UNUSED_CACHE_ELEMENT))
        {
            dii_state = MSG_ALREADY_IN_CACHE;
            *cache_index = array_index;
            break;
        }
    }

    return (dii_state);
}


/*******************************************************************************
 *
 *  Function Name : MCMFindCachedDiiByTimerId
 *  Description   : Looks for requested DII in cache and returns its
 *                  cache_index if successful
 *  Parameters    : timer_id    - timer id for that module 
 *                  cache_index - array index to module's associated info
 *  Changes       :
 *  Returns       : MSG_NOT_CACHED or MSG_ALREADY_IN_CACHE
 *
 ******************************************************************************/
STATUS MCMFindCachedDiiByTimerId(ULONG timer_id, USHORT *cache_index)
{
    STATUS mod_state = MSG_NOT_CACHED;
    USHORT array_index;

    for(array_index = 0; array_index < f_mcm_data.dii_cache_count; array_index++)
    {
        /*If match then module has been requested by engine*/
        if((f_mcm_data.dii_cache[array_index].timer_id == timer_id)&&
           (f_mcm_data.dii_cache[array_index].arrival_state != MCM_UNUSED_CACHE_ELEMENT))
        {
            mod_state = MSG_ALREADY_IN_CACHE;
            *cache_index = array_index;
            break;
        }
    }

    return (mod_state);
}


/*******************************************************************************
 *
 *  Function Name : MCMFindCachedDSI
 *  Description   : Looks for requested DSI in cache and returns its
 *                  cache_index if successful
 *  Parameters    : tid_ext       - table id ext value
 *                  pid         - pid of DSI
 *                  cache_index - array index to DSI's associated info
 *  Changes       :
 *  Returns       : MSG_NOT_CACHED or MSG_ALREADY_IN_CACHE
 *
 ******************************************************************************/
STATUS MCMFindCachedDsi(USHORT dsi_tid_ext, USHORT pid, USHORT *cache_index)
{
    STATUS dsi_state = MSG_NOT_CACHED;
    USHORT array_index;

    for(array_index = 0 ; array_index < MCM_MAX_CACHE_DSI ; array_index++ )
    {
        /*If match then DSI has been requested by engine*/
        if( (f_mcm_data.dsi_desc[array_index].tid_ext == dsi_tid_ext) &&
            (f_mcm_data.dsi_desc[array_index].pid == pid) &&
            (f_mcm_data.dsi_desc[array_index].arrival_state != MCM_UNUSED_CACHE_ELEMENT) )
        {
            dsi_state = MSG_ALREADY_IN_CACHE;
            *cache_index = array_index;
            break;
        }
    }

    return (dsi_state);
}


/*******************************************************************************
 *
 *  Function Name : MCMFindModuleMemoryAvail
 *  Description   : 
 *  Parameters    : mod_size - size of the module
 *                  p_avail_module_size -  free modile size
 *  Changes       :
 *  Returns       : TRUE or FALSE
 *
 ******************************************************************************/
BOOLEAN MCMFindModuleMemoryFree(ULONG mod_size, ULONG *p_free_module_size)
{
    BOOLEAN b_found_memory_avail = FALSE;
    
    if((f_module_memory_used + mod_size) < MCM_CACHE_MEMORY)
    {
        b_found_memory_avail = TRUE;

        *p_free_module_size = MCM_CACHE_MEMORY - f_module_memory_used + mod_size;
    }
    else
    {
        *p_free_module_size = MCM_CACHE_MEMORY - f_module_memory_used;
    }

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMFindModuleMemoryFree", "mod_size: %lu *p_free_module_size: %lu b_found_memory_avail: %d",
                 mod_size, *p_free_module_size, b_found_memory_avail));
                 
    return b_found_memory_avail;
}


/*******************************************************************************
 *
 *  Function Name : MCMFindModuleCacheVacancy
 *  Description   : Returns index to a vacancy in cache if existent. This checks
 *                  that the size of the module will not exceed the section memory
 *                  left.
 *  Parameters    : cache_index - array index to module's associated info
 *  Changes       :
 *  Returns       : TRUE or FALSE
 *
 ******************************************************************************/
BOOLEAN MCMFindModuleCacheVacancy(USHORT *cache_index)
{
    BOOLEAN found_vacancy = FALSE;
    USHORT array_index;

    while(found_vacancy == FALSE)
    {
        /*Search each module_id of the f_module_id_array for a cache vacancy*/
        for(array_index = 0; array_index < f_mcm_data.mcm_cache_count; array_index++)
        {
            if(f_mcm_data.mod_cache[array_index].arrival_state == MCM_UNUSED_CACHE_ELEMENT)
            {
                found_vacancy = TRUE;
                *cache_index = array_index;
                f_mcm_data.mod_cache[array_index].timer_id = INVALID_TIMER_ID;
                f_mcm_data.mod_cache[array_index].srg_timer_id = INVALID_TIMER_ID;
                break;
            }
        }

        if((found_vacancy == TRUE) || (MCMAllocMemForModCache(MCM_MAX_RUNTIME_CACHE_MODULES) != OK))
        {           
            break;
        }
    }

    return (found_vacancy);
}


/*******************************************************************************
 *
 *  Function Name : MCMFindDsiCacheVacancy
 *  Description   : Returns index to a vacancy in cache if existent
 *  Parameters    : cache_index - array index to dsi's associated info
 *  Changes       :
 *  Returns       : TRUE or FALSE
 *
 ******************************************************************************/
BOOLEAN MCMFindDsiCacheVacancy(USHORT *cache_index)
{
  BOOLEAN found_vacancy = FALSE;
  USHORT array_index;

  /*Search each tid_ext of the array for a vacancy*/
  for(array_index = 0 ; array_index < MCM_MAX_CACHE_DSI ; array_index++ )
  {
    if(f_mcm_data.dsi_desc[array_index].arrival_state == MCM_UNUSED_CACHE_ELEMENT)
    {
      found_vacancy = TRUE;
      *cache_index = array_index;
      break;
    }
  }

  return (found_vacancy);
}


/*******************************************************************************
 *
 *  Function Name : MCMFindDiiCacheVacancy
 *  Description   : Returns index to a vacancy in cache if existent
 *  Parameters    : cache_index - array index to dii's associated info
 *  Changes       :
 *  Returns       : TRUE or FALSE
 *
 ******************************************************************************/
BOOLEAN MCMFindDiiCacheVacancy(USHORT *cache_index)
{
    BOOLEAN found_vacancy = FALSE;
    USHORT array_index;

    while(found_vacancy == FALSE)
    {
        /*Search each tid_ext of the array for a vacancy*/
        for(array_index = 0 ; array_index < f_mcm_data.dii_cache_count; array_index++)
        {
            if(f_mcm_data.dii_cache[array_index].arrival_state == MCM_UNUSED_CACHE_ELEMENT)
            {
                found_vacancy = TRUE;
                f_mcm_data.dii_cache[array_index].timer_id = INVALID_TIMER_ID;
                *cache_index = array_index;
                break;
            }
        }

        if((found_vacancy == TRUE) || (MCMAllocMemForDiiCache(MCM_MAX_RUNTIME_CACHE_DII) != OK))
        {           
            break;
        }
    }

    return (found_vacancy);
}


/*******************************************************************************
 *
 *  Function Name : MCMExtractModule
 *  Description   : Extract required module from carousel and place in cache
 *  Parameters    : mod_id      - module id value
 *                  cache_index - array index to module's associated info
 *                  es_pid      - ID of packet where mod resides
 *                  timeout     - Acquisition timeout
 *                  update      - If TRUE, after acq of subtable, reschedules acq
 *                              for next version number automatically.
 *  Changes       :
 *  Returns       : OK or any returned 'MCMDSMCCAcquireMsg' error code
 *
 ******************************************************************************/
STATUS MCMExtractModule(USHORT es_pid, USHORT mod_id, ULONG timeout, BOOLEAN update, ULONG mod_size, USHORT block_size, USHORT cache_index, DSM_TABLE_REQ_TYPE dsmcc_req_type)
{
    STATUS mod_acquire = OK;
    
    /*Acquire the module from carousel*/
    mod_acquire = MCMDSMCCAcquireMsg(es_pid,
                                     DOWNLOAD_DATA_BLOCK_MSG,
                                     mod_id,
                                     (USHORT)timeout,
                                     update,
                                     mod_size,
                                     block_size,
                                     dsmcc_req_type);
    
    if(mod_acquire == OK)
    {
        /*Update cache records*/    
        f_mcm_data.mod_cache[cache_index].tid_ext = mod_id;
        f_mcm_data.mod_cache[cache_index].open_count = 0;
        f_mcm_data.mod_cache[cache_index].arrival_state = MCM_AWAITING_MESSAGE_ARRIVAL;
        f_mcm_data.mod_cache[cache_index].update_state = MCM_MSG_UP_TO_DATE;
        f_mcm_data.mod_cache[cache_index].priority = 0;    
        f_mcm_data.mod_cache[cache_index].size = mod_size;
        f_mcm_data.mod_cache[cache_index].block_size = block_size;

        f_module_memory_used += f_mcm_data.mod_cache[cache_index].size;

        /*'divide by 100' to convert into percentage*/
        if(MCMCheckOpenFilterToBeDone() == FALSE)
        {
            MCMDisableOpenFilterDataMessage(es_pid);
        }

        mod_acquire = ACQUIRING_MSG_NOW;
    }
    else /*Error Failed to schedule acq of Mod*/
    {
        DSMError(DSM_UNRECOVERABLE_ERROR | MCM_MOD_SCHED_ACQ_FAILURE);
    }

    return (mod_acquire);
}


/*******************************************************************************
 *
 *  Function Name : MCMExtractDii
 *  Description   : Extract required DII from carousel and place in cache
 *  Parameters    : tid_ext     - table id ext value
 *                  cache_index - array index to DII's associated info
 *                  es_pid      - ID of packet where DII resides
 *                  timeout     - Acquisition timeout
 *                  update      -
 *  Changes       :
 *  Returns       : OK or any returned 'MCMDSMCCAcquireMsg' error code
 *
 ******************************************************************************/
STATUS MCMExtractDii(USHORT es_pid, USHORT dii_tid_ext, ULONG timeout, BOOLEAN update,  ULONG carousel_id, USHORT cache_index, DSM_TABLE_REQ_TYPE dsmcc_req_type)
{
    STATUS dii_acquire = OK;

    /*Acquire the DII from carousel*/
    dii_acquire = MCMDSMCCAcquireMsg(es_pid,
                                     DOWNLOAD_INFO_INDICATION_MSG,
                                     dii_tid_ext,
                                     (USHORT)timeout,
                                     update,
                                     DSM_DSI_DII_DEFAULT_SIZE,
                                     DSM_DDB_BLOCK_SIZE,
                                     dsmcc_req_type);

    if(dii_acquire == OK)
    {
        /*Update cache records*/        
        f_mcm_data.dii_cache[cache_index].priority = 0;
        f_mcm_data.dii_cache[cache_index].carousel_id = carousel_id;

        f_module_memory_used += DSM_DSI_DII_DEFAULT_SIZE;

        dii_acquire = ACQUIRING_MSG_NOW;
    }
    else /*Error -Failed to schedule acq of DII*/
    {
        DSMError(DSM_UNRECOVERABLE_ERROR | MCM_DII_SCHED_ACQ_FAILURE);
    }

    return (dii_acquire);
}


/*******************************************************************************
 *
 *  Function Name : MCMDsiTimedOut
 *  Description   : A DSI acquisition timed out
 *  Parameters    : payload
 *  Changes       : Nil
 *  Returns       : void
 *
 ******************************************************************************/
void MCMDsiTimedOut(DSM_PL_DSMCC_TIMEOUT_MSG* payload)
{
    USHORT cache_index;
    
    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMDsiTimedOut", "Warning: DSI Timeout for payload->es_pid: %lu, payload->identity: %lu, payload->dsmcc_msg_type: %lu",
                 payload->es_pid, payload->identity, payload->dsmcc_msg_type));

    /*Determine cache index of this DII*/
    if(MCMFindCachedDsi(payload->identity, payload->es_pid, &cache_index) == OK)
    {
        /*Take request off section filter*/
        MCMDiscardDsi(cache_index);
    }
}


/*******************************************************************************
 *
 *  Function Name : MCMDiiTimedOut
 *  Description   : A DII acquisition timed out
 *  Parameters    : payload
 *  Changes       : Nil
 *  Returns       : void
 *
 ******************************************************************************/
void MCMDiiTimedOut(DSM_PL_DSMCC_TIMEOUT_MSG* payload)
{
    USHORT cache_index;

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMDsiTimedOut", "Warning: DII Timeout for payload->es_pid: %lu, payload->identity: %lu, payload->dsmcc_msg_type: %lu",
                 payload->es_pid, payload->identity, payload->dsmcc_msg_type));

    /*Determine cache index of this DII*/
    if(MCMFindCachedDii(payload->identity, payload->es_pid, &cache_index) == OK)
    {   
        /*Take request off section filter*/
        MCMDiscardDii(cache_index);
    }
    else /*Error : DII timed out that no record of request exists for*/
    {
        DSMError(DSM_RECOVERABLE_ERROR | MCM_UNSCHEDULED_DII_TIMEOUT);
    }
}


/*******************************************************************************
 *
 *  Function Name : MCMModTimedOut
 *  Description   : A module acquisition timed out
 *  Parameters    : payload
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void MCMModTimedOut(DSM_PL_DSMCC_TIMEOUT_MSG* payload)
{
    USHORT cache_index;

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMModTimedOut", "Warning: Module Timeout for payload->es_pid: %lu, payload->identity: %lu, payload->dsmcc_msg_type: %lu",
                 payload->es_pid, payload->identity, payload->dsmcc_msg_type));

    /*Determine cache index of this DII*/
    if(MCMFindCachedModuleByEsPid(payload->identity, payload->es_pid, &cache_index) == OK)
    {
        /*Take request off section filter*/
        MCMDiscardModule(cache_index);
    }
    else /*Error : Module timed out that no record of request exists for*/
    {
        DSMError(DSM_RECOVERABLE_ERROR | MCM_UNSCHEDULED_MOD_TIMEOUT);
    }
}


/*******************************************************************************
 *
 *  Function Name : MCMFindLowestPriorityModule
 *  Description   : Returns cache index of lowest priority module in cache with
 *                          zero 'open count'.
 *  Parameters    : cache_index - array index to module's associated info
 *  Changes       :
 *  Returns       : OK or MSG_LOCK_FAILURE
 *
 ******************************************************************************/
STATUS MCMFindLowestPriorityModule(USHORT *cache_index)
{
  ULONG lowest_priority = 0xFFFFFFFF;
  STATUS status = MSG_LOCK_FAILURE;
  USHORT array_index;

  /*Search for module in cache with lowest priority*/
  for(array_index = 0; array_index <  f_mcm_data.mcm_cache_count; array_index++)
  {
    /*If module is lowest priority seen so far, it has arrived and all objects in module closed*/
    if( (f_mcm_data.mod_cache[array_index].open_count == 0)&&
        (f_mcm_data.mod_cache[array_index].priority < lowest_priority)&&
        (f_mcm_data.mod_cache[array_index].arrival_state == MCM_MESSAGE_IN_CACHE)&&
        (f_mcm_data.mod_cache[array_index].update_state != MCM_UPDATE_PENDING))
    {
      /*Register this module's cache index*/
      lowest_priority = f_mcm_data.mod_cache[array_index].priority;
      *cache_index = array_index;

      status = OK;
    }
  }

  return (status);
}


/*******************************************************************************
 *
 *  Function Name : MCMFindLowestPriorityDii
 *  Description   : Returns cache index of lowest priority DII in cache
 *  Parameters    : cache_index - array index to module's associated info
 *  Changes       :
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS MCMFindLowestPriorityDii(USHORT *cache_index)
{
    ULONG lowest_mod_priority = 0xFFFFFFFF;
    STATUS status = MSG_LOCK_FAILURE;
    USHORT array_index;

    /*Search for DII in cache with lowest module count (i.e. describes least number of mods in cache)*/
    for(array_index = 0 ; array_index < f_mcm_data.dii_cache_count; array_index++ )
    {
        /*If this dii has the lowest priority seen so far*/
        if((f_mcm_data.dii_cache[array_index].priority < lowest_mod_priority)&&
           (f_mcm_data.dii_cache[array_index].arrival_state == MCM_MESSAGE_IN_CACHE))
        {
            /*Register this module's cache index*/
            lowest_mod_priority = f_mcm_data.dii_cache[array_index].priority;
            *cache_index = array_index;
            status = OK;
        }
    }

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : MCMIncAccessCount
 *  Description   : Increments a module's current access count
 *
 *  Module Priority Number:
 *
 *  The module priority number is used to determine which
 *  modules in cache have been accessed most. This info is
 *  required so as to know which module to discard when
 *  cache is full.
 *
 *  Each module in cache has a priority number. The
 *  Priority Number is composed of 4 windows,
 *  each 2 bits long. The current access count is
 *  incremented every time that module is accessed.
 *  The whole priority number for each module in cache
 *  is shifted to the left by a window (2 bits) every
 *  time the current acces count is on the verge of
 *  overflowing (i.e. 3 accesses).
 *
 *
 *  MSB 2 bits         2bits          2 bits     2 bits  LSB
 *  <------------><-------------><------------><------------>
 *
 *  ---------------------------------------------------------
 *  |current      | previous     | older       | oldest      |
 *  |access       | access       | access      | window      |
 *  |count        | count        | count       | count       |
 *  ---------------------------------------------------------
 *
 *  Parameters    : piority
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void MCMIncAccessCount(ULONG *p_priority)
{
    ULONG window_no;

    /*Get access count for current window, increment and set*/
    window_no = *p_priority >> MCM_BITS_TO_PRESENT_WINDOW;

    /*Determine if increment will cause overflow*/
    if(window_no != MCM_WINDOW_OVERFLOW_THRESHOLD)
    {
        window_no++;

        /*Set incremented window count*/
        *p_priority &= (~MCM_PRESENT_WINDOW_MASK);
        *p_priority |= (window_no << MCM_BITS_TO_PRESENT_WINDOW);
    }
    else
    {
        MCMCreateNewTimeWindows();
    }
}


/*******************************************************************************
 *
 *  Function Name : MCMCreateNewTimeWindows
 *  Description   : Called periodically to shift every cached module/DIIs
 *                  'priority number
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void MCMCreateNewTimeWindows(void)
{
    USHORT array_index;

    /*For each cached module*/
    for(array_index = 0; array_index < f_mcm_data.mcm_cache_count; array_index++)
    {
        /*If the cache address contains a valid module*/
        if(f_mcm_data.mod_cache[array_index].arrival_state == MCM_MESSAGE_IN_CACHE)
        {
            /*Shift the 'priority_number' to the right thereby creating a new window*/
            f_mcm_data.mod_cache[array_index].priority  = (f_mcm_data.mod_cache[array_index].priority)>>MCM_BITS_PER_WINDOW;
        }
    }

    /*For each cached DII*/
    for(array_index = 0; array_index < f_mcm_data.dii_cache_count; array_index++)
    {
        /*If the cache address contains a valid DII*/
        if(f_mcm_data.dii_cache[array_index].arrival_state == MCM_MESSAGE_IN_CACHE)
        {
            /*Shift the 'priority_number' to the right thereby creating a new window*/
            f_mcm_data.dii_cache[array_index].priority  = (f_mcm_data.dii_cache[array_index].priority)>>MCM_BITS_PER_WINDOW;
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : MCMServiceRequestQueue
 *  Description   : The Module has been freed from the cache. Schedule acq of
 *                  any modules that have been queued for acq.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void MCMServiceRequestQueue(void)
{
    BOOLEAN vacancy_in_cache = FALSE;
    USHORT cache_index = 0;
    ULONG carousel_id = 0;
    ULONG timeout = 0;
    ULONG mod_size = 0;
    USHORT tid_ext = 0;
    USHORT dii_tid_ext = 0;
    USHORT pid = 0;
    USHORT block_size = 0;
    UBYTE version = 0;
    STATUS get_mod_status = MSG_NOT_CACHED;
    STATUS status = NOT_OK;
    ULONG free_module_size = 0;
    ULONG time_stamp = 0;

    /*If any modules queued for acquisition*/
    if(f_mcm_data.mod_acq_queue[f_mcm_data.head_queued_module_index].state == MCM_QUEUE_ENTRY_USED)
    {
        /*Extract data on next module to go*/
        mod_size = f_mcm_data.mod_acq_queue[f_mcm_data.head_queued_module_index].size;
        tid_ext = f_mcm_data.mod_acq_queue[f_mcm_data.head_queued_module_index].tid_ext;
        pid = f_mcm_data.mod_acq_queue[f_mcm_data.head_queued_module_index].pid;
        dii_tid_ext = f_mcm_data.mod_acq_queue[f_mcm_data.head_queued_module_index].dii_tid_ext;
        version = f_mcm_data.mod_acq_queue[f_mcm_data.head_queued_module_index].version;
        timeout = f_mcm_data.mod_acq_queue[f_mcm_data.head_queued_module_index].timeout;
        carousel_id = f_mcm_data.mod_acq_queue[f_mcm_data.head_queued_module_index].carousel_id;
        block_size = f_mcm_data.mod_acq_queue[f_mcm_data.head_queued_module_index].block_size;
        time_stamp = f_mcm_data.mod_acq_queue[f_mcm_data.head_queued_module_index].time_stamp;

        /*Determine if vacancy in cache to place requested module*/
        if(MCMFindModuleMemoryFree(mod_size, &free_module_size) == TRUE)
        {
            vacancy_in_cache = MCMFindModuleCacheVacancy(&cache_index);
        }

        if(vacancy_in_cache == FALSE)
        {
            if(time_stamp != 0)
            {
                /*Determine the lowest priority mod in cache and remove this from cache*/
                if((MCMFindLowestPriorityModule(&cache_index) == OK) &&
                   (NAVFindSrgModule(f_mcm_data.mod_cache[cache_index].pid,
                                     f_mcm_data.mod_cache[cache_index].tid_ext) != OK))
                {
                    status = MCMDiscardOldModule(cache_index);
                }
                else
                {
                    status = MCMDiscardOldModuleFromCache(mod_size, free_module_size, FALSE);
                }

                if((status == OK) && (MCMFindModuleMemoryFree(mod_size, &free_module_size) == TRUE))
                {
                    vacancy_in_cache = MCMFindModuleCacheVacancy(&cache_index);
                }
            }
        }

        /*If cache vacancy now (block above may provide vacancy)*/
        if(vacancy_in_cache == TRUE)
        {
            f_mcm_data.mod_cache[cache_index].tid_ext = tid_ext;
            f_mcm_data.mod_cache[cache_index].pid  = pid;
            f_mcm_data.mod_cache[cache_index].time_stamp  = time_stamp;

            /*Extract required module from carousel and place in cache*/
            get_mod_status = MCMExtractModule(pid, 
                                              tid_ext, 
                                              timeout, 
                                              FALSE, 
                                              mod_size, 
                                              block_size, 
                                              cache_index,  
                                              DSMCCGetSubtableRequestType(DOWNLOAD_DATA_BLOCK_MSG, TRUE));

            if(get_mod_status == ACQUIRING_MSG_NOW)
            {
                /*Store the table_id of the DII describing this module for updating purposes and also version*/
                f_mcm_data.mod_cache[cache_index].dii_tid_ext = dii_tid_ext;
                f_mcm_data.mod_cache[cache_index].version = version;
                f_mcm_data.mod_cache[cache_index].carousel_id = carousel_id;

                /*Delete this entry from the queue of modules to be acquired*/
                //f_mcm_data.mod_acq_queue[f_mcm_data.head_queued_module_index].state = MCM_QUEUE_ENTRY_UNUSED;
                (void)memset((void*)&f_mcm_data.mod_acq_queue[f_mcm_data.head_queued_module_index], 0, sizeof(MOD_ACQ_QUEUE));
                f_mcm_data.head_queued_module_index++;

                if(f_mcm_data.head_queued_module_index == MCM_MAX_MOD_ACQ_QUEUE)
                f_mcm_data.head_queued_module_index = 0;
            }
            else
            {
                f_mcm_data.mod_cache[cache_index].arrival_state = MCM_UNUSED_CACHE_ELEMENT;
                f_mcm_data.mod_cache[cache_index].time_stamp    = 0;
                f_mcm_data.mod_cache[cache_index].timer_id      = INVALID_TIMER_ID;
                f_mcm_data.mod_cache[cache_index].srg_timer_id  = INVALID_TIMER_ID;
            }
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : MCMQueueModuleAcqRequest
 *  Description   : Called to queue the request of a module
 *
 *                          NOTE: Params below possibly out of date by time can get on filter
 *                  This would be case if update occured affecting this module between
 *                  being queued and scheduled. Consequences are timeout or buffer overflow.
 *
 *  Parameters    :
 *                  mod_id
 *                  mod_size
 *                  carousel_id
 *  Changes       :
 *  Returns       : MSG_LOCK_FAILURE or ACQUIRING_MSG_NOW
 *
 ******************************************************************************/
STATUS MCMQueueModuleAcqRequest(USHORT mod_id, ULONG carousel_id, ULONG mod_size)
{
    STATUS status = MSG_LOCK_FAILURE;
    USHORT indx;
    USHORT count;

    /*If the module is of suitable size*/
    if(mod_size < MCM_CACHE_MEMORY)
    {
        /*Check we dont have this in the queue already*/
        for(indx=0 ; indx<MCM_MAX_MOD_ACQ_QUEUE ; indx++)
        {
            if(f_mcm_data.mod_acq_queue[indx].state == MCM_QUEUE_ENTRY_USED)
            {
                if(mod_id == f_mcm_data.mod_acq_queue[indx].tid_ext)
                {
                    /*We already have this module queued for acq*/
                    status = ACQUIRING_MSG_NOW;
                    break;
                }
            }
        }

        if(status != ACQUIRING_MSG_NOW)
        {
            count = 0;
            indx = f_mcm_data.head_queued_module_index;

            /*Find place at the end of the FIFO queue*/
            while(count < MCM_MAX_MOD_ACQ_QUEUE)
            {
                if(f_mcm_data.mod_acq_queue[indx].state == MCM_QUEUE_ENTRY_UNUSED)
                {
                    /*place into queue*/
                    f_mcm_data.mod_acq_queue[indx].tid_ext = mod_id;
                    f_mcm_data.mod_acq_queue[indx].carousel_id = carousel_id;
                    f_mcm_data.mod_acq_queue[indx].state = MCM_QUEUE_ENTRY_USED;
                    f_mcm_data.mod_acq_queue[indx].wait_for_size = FALSE;
                    status = ACQUIRING_MSG_NOW;
                    break;
                }

                /*Point to next queue entry*/
                count++;
                indx++;
                if(indx == MCM_MAX_MOD_ACQ_QUEUE)
                {
                    indx = 0;
                }
            }/*while*/
        }
    }

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : MCMFindCachedModInQueue
 *  Description   : To find the cached index for the matched carousel_id and mod_id from Queue.
 *  Parameters    : USHORT mod_id, ULONG carousel_id
 *  Changes       : USHORT *cached_indx
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS MCMFindCachedModInQueue(USHORT mod_id, ULONG carousel_id, USHORT *cached_indx)
{
    STATUS mod_state = MSG_NOT_CACHED;
    USHORT array_index;

    for(array_index = 0 ; array_index < MCM_MAX_MOD_ACQ_QUEUE; array_index++)
    {
        if((f_mcm_data.mod_acq_queue[array_index].tid_ext == mod_id) &&
           (f_mcm_data.mod_acq_queue[array_index].carousel_id == carousel_id) &&
           (f_mcm_data.mod_acq_queue[array_index].state != MCM_QUEUE_ENTRY_UNUSED))
        {
            mod_state = MSG_ALREADY_IN_QUEUE;
            *cached_indx = array_index;
            break;
        }
    }

    return(mod_state);
}


/*******************************************************************************
 *
 *  Function Name : MCMSetTimeStampInModCache
 *  Description   : To Set the current time stamp in module cache
 *  Parameters    : USHORT mod_id, ULONG carousel_id
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void MCMSetTimeStampInModCache(USHORT mod_id, ULONG carousel_id)
{
    USHORT cache_index = 0;

    if(MCMFindCachedModuleByCarouselId(mod_id, carousel_id, &cache_index) == OK)
    {
        f_mcm_data.mod_cache[cache_index].time_stamp = OSTimeGet();
    }
}

/*******************************************************************************
 *
 *  Function Name : MCMSetTimeStampInModQueue
 *  Description   : To Set the current time stamp
 *  Parameters    : USHORT mod_id, ULONG carousel_id
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void MCMSetTimeStampInModQueue(USHORT mod_id, ULONG carousel_id)
{
    USHORT cache_index = 0;

    if(MCMFindCachedModInQueue(mod_id, carousel_id, &cache_index) == OK)
    {
        f_mcm_data.mod_acq_queue[cache_index].time_stamp = OSTimeGet();
    }
}


/*******************************************************************************
 *
 *  Function Name : MCMDiscardOldModuleFromCache
 *  Description   : Discard the old module cache when there is no memory for new module
 *                  This function will be to flush the module based on the argument discard_any_module
 *
 *                  discard_any_module is TRUE - Atleast discard any one module 
 *                                               from MCM cache and discard the corresponding module's subtable.
 *                                               This become as TRUE when ther is no subtable for the new 
 *                                               application requseted module
 *
 *                  discard_any_module is FALSE - Discard the module until freesize comes to the requested module size.
 *
 *  Parameters    : module_size - size of module 
 *                  free_module_size - Free module size
 *                  discard_any_module -  TRUE or FALSE
 *  Changes       :
 *  Returns       : STATUS 
 *
 ******************************************************************************/
STATUS MCMDiscardOldModuleFromCache(ULONG mod_size, ULONG free_module_size, BOOLEAN discard_any_module)
{
    STATUS status = NOT_OK;

#ifdef CORE_DSMCC_OPEN_FILTER
    USHORT prev_big_mod_size_indx_in_appl_acquired_list = 0;
    USHORT prev_big_mod_size_indx_in_internal_acquired_list = 0;
    USHORT prev_big_mod_size_indx_in_internal_acquiring_list = 0;
    USHORT array_index;
    BOOLEAN b_prev_big_mod_size_found_in_appl_acquired_list = FALSE;
    BOOLEAN b_prev_big_mod_size_found_in_inter_acquired_list = FALSE;
    BOOLEAN b_prev_big_mod_size_found_in_inter_acquiring_list = FALSE;
    BOOLEAN b_appl_req_mod_awaiting_arrival = FALSE;
    ULONG discarded_module_size = 0;
    USHORT srg_module_cache_indx = ERROR;
    USHORT cache_index = 0;

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMDiscardOldModuleFromCache", "entered with mod_size: %lu, free_module_size: %lu, discard_any_module: %lu",
                 mod_size, free_module_size, discard_any_module));

    /* 
     * Priority order for module deletion
     * ##################################
     *
     * 1. Appliaction requested module already in cache and there is no request pending(open_count == 0) for the module
     * 2. collection inprogress module which should be requested by intenal, Because we should not flush the apllication requested module
     * 3. Internal requested module already in cache.
     */

    while(TRUE)
    {
        status = NOT_OK;
        array_index = 0;
        
        /*search all the modules available in MCM cache one by one*/
        for(;array_index < f_mcm_data.mcm_cache_count; array_index++)
        {
            /*As per new design, CORE will not cache the SRG object in CMI memory and
              it will be available as subtable only, So CORE should not flush the SRG 
              object avaiable subtable at any cost. So, whenever trying to flush the module, 
              CORE will check whether flushing module is SRG module, if so CORE will not flush it*/
            if((srg_module_cache_indx == array_index) ||
               ((srg_module_cache_indx == ERROR) &&
                (NAVFindSrgModule(f_mcm_data.mod_cache[array_index].pid, f_mcm_data.mod_cache[array_index].tid_ext) == OK)))
            {
                srg_module_cache_indx = array_index;
                continue;
            }
            
            if((f_mcm_data.mod_cache[array_index].arrival_state == MCM_MESSAGE_IN_CACHE) &&
               (f_mcm_data.mod_cache[array_index].open_count == 0))
            {
                /*time_stamp tells whether module request is done by application or CORE itself*/
                /*Appliaction requested module already in cache and there is no request pending(open_count == 0) for the module*/
                if(f_mcm_data.mod_cache[array_index].time_stamp)
                {
                    if(f_mcm_data.mod_cache[array_index].update_state != MCM_UPDATE_PENDING)
                    {
                        if((b_prev_big_mod_size_found_in_appl_acquired_list == TRUE) && 
                           (f_mcm_data.mod_cache[prev_big_mod_size_indx_in_appl_acquired_list].size > f_mcm_data.mod_cache[array_index].size))
                        {
                            prev_big_mod_size_indx_in_appl_acquired_list = array_index;
                        }
                        else
                        {
                            prev_big_mod_size_indx_in_appl_acquired_list = array_index;
                            b_prev_big_mod_size_found_in_appl_acquired_list = TRUE;
                        }
                    }
                }
                /*Internal requested module already in cache*/
                else
                {
                    if((b_prev_big_mod_size_found_in_inter_acquired_list == TRUE) && 
                       (f_mcm_data.mod_cache[prev_big_mod_size_indx_in_internal_acquired_list].size > f_mcm_data.mod_cache[array_index].size))
                    {
                        prev_big_mod_size_indx_in_internal_acquired_list = array_index;
                    }
                    else
                    {
                        prev_big_mod_size_indx_in_internal_acquired_list = array_index;
                        b_prev_big_mod_size_found_in_inter_acquired_list = TRUE;
                    }
                }
            }

            if((f_mcm_data.mod_cache[array_index].arrival_state == MCM_AWAITING_MESSAGE_ARRIVAL) &&
               (f_mcm_data.mod_cache[array_index].open_count == 0))
            {   
                /*collection inprogress module which should be requested by intenal, Because we should not flush the apllication requested module*/
                if(f_mcm_data.mod_cache[array_index].time_stamp == 0)
                {
                    if((b_prev_big_mod_size_found_in_inter_acquiring_list== TRUE) && 
                       (f_mcm_data.mod_cache[prev_big_mod_size_indx_in_internal_acquiring_list].size > f_mcm_data.mod_cache[array_index].size))
                    {
                        prev_big_mod_size_indx_in_internal_acquiring_list = array_index;
                    }
                    else
                    {
                        prev_big_mod_size_indx_in_internal_acquiring_list = array_index;
                        b_prev_big_mod_size_found_in_inter_acquiring_list = TRUE;
                    }
                }
                else
                {
                    b_appl_req_mod_awaiting_arrival = TRUE;
                }
            }       
        }

        /*Appliaction requested module already in cache and there is no request pending(open_count == 0) for the module*/
        if(b_prev_big_mod_size_found_in_appl_acquired_list == TRUE)
        {
            cache_index = prev_big_mod_size_indx_in_appl_acquired_list;
            status = OK;

            b_prev_big_mod_size_found_in_appl_acquired_list = FALSE;
        }

        /*collection inprogress module which should be requested by intenal, Because we should not flush the apllication requested module*/
        if((status != OK) &&
           (b_prev_big_mod_size_found_in_inter_acquiring_list == TRUE))
        {
            cache_index = prev_big_mod_size_indx_in_internal_acquiring_list;
            status = OK;

            b_prev_big_mod_size_found_in_inter_acquiring_list = FALSE;
        }

        /*Internal requested module already in cache*/
        if((status != OK) &&
           (b_prev_big_mod_size_found_in_inter_acquired_list == TRUE))
        {
            cache_index = prev_big_mod_size_indx_in_internal_acquired_list;
            status = OK;

            b_prev_big_mod_size_found_in_inter_acquired_list = FALSE;
        }

        if(status == OK)
        {
            discarded_module_size += f_mcm_data.mod_cache[cache_index].size;
            
            DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMDiscardOldModuleFromCache", "entered with mod_size: %lu, free_module_size: %lu, discard_any_module: %lu freed mod_id: %lu freed mod_size: %lu",
                 mod_size, free_module_size, discard_any_module, f_mcm_data.mod_cache[cache_index].tid_ext, f_mcm_data.mod_cache[cache_index].size));
            
            MCMDiscardModule(cache_index);

            if((discard_any_module == TRUE) || ((discarded_module_size + free_module_size) >= mod_size))
            {
                break;
            }
        }
        else
        {
            break;
        }
    }

    /* while looking for the module, if there is no module in discarded stage and 
       one application requested module in awaiting arrival, then this module will 
       be flushed while reading the module after acquition, so this if condition was 
       made to avoid the restart DSMCC engine*/
    if(b_appl_req_mod_awaiting_arrival == TRUE)
    {
        status = OK;
    }
#endif /* CORE_DSMCC_OPEN_FILTER */

    return status;
}


#ifdef CORE_DSMCC_OPEN_FILTER
/*******************************************************************************
 *
 *  Function Name : MCMFindModuleAwaitingSizeInCache
 *  Description   : Looks for requested module in cache and returns its
 *                  cache_index if successful
 *  Parameters    : mod_id      - module id value
 *                  cache_index - array index to module's associated info
 *  Changes       :
 *  Returns       : MSG_NOT_CACHED or MSG_ALREADY_IN_CACHE
 *
 ******************************************************************************/
STATUS MCMFindModuleAwaitingSizeInCache(ULONG carousel_id, USHORT *mod_id, USHORT *cache_index)
{
    STATUS mod_state = NOT_OK;
    USHORT array_index;

    for(array_index =(*cache_index); array_index < f_mcm_data.mcm_cache_count; array_index++)
    {
        /*If match then module has been requested by engine*/
        if((f_mcm_data.mod_cache[array_index].arrival_state == MCM_AWAITING_DII_ARRIVAL)&&
           (f_mcm_data.mod_cache[array_index].carousel_id == carousel_id))
        {
            mod_state = OK;
            *mod_id = f_mcm_data.mod_cache[array_index].tid_ext;
            *cache_index = array_index;
            break;
        }
    }

    return (mod_state);
}


/*******************************************************************************
 *
 *  Function Name : MCMFindModuleAwaitingSizeInWaitQueue
 *  Description   : Looks for requested module in wait queue and returns its
 *                  cache_index
 *  Parameters    : mod_id      - module id value
 *                  cache_index - array index to module's associated info
 *                  carousel_id - carousel id of the requested module
 *  Changes       :
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
STATUS MCMFindModuleAwaitingSizeInWaitQueue(ULONG carousel_id, USHORT *mod_id, USHORT *cache_index)
{
    STATUS mod_state = NOT_OK;
    USHORT array_index;

    for(array_index =(*cache_index); array_index < MCM_MAX_MOD_ACQ_QUEUE; array_index++)
    {
        /*If match then module has been requested by engine*/
        if((f_mcm_data.mod_acq_queue[array_index].state != MCM_UNUSED_CACHE_ELEMENT)&&
           (f_mcm_data.mod_acq_queue[array_index].carousel_id == carousel_id) &&
           (f_mcm_data.mod_acq_queue[array_index].wait_for_size == FALSE))
        {
            mod_state = OK;
            *mod_id = f_mcm_data.mod_cache[array_index].tid_ext;
            *cache_index = array_index;
            break;
        }
    }

    return (mod_state);
}


/*******************************************************************************
*
*  Function Name : MCMProcessOpenFilterModuleAcquired
*  Description   : Processing of arrived module and put the internal MCM request for 
*                  all bindings if arrived module is DIR kind.
*                  
*  Parameters    : mod_id      - Module id value
*                  es_pid      - ID of packet where mod resides
*
*  Changes       : 
*  Returns       : STATUS
*    
******************************************************************************/
STATUS MCMProcessOpenFilterModuleAcquired(USHORT es_pid, USHORT mod_id)
{
    STATUS status = OK;
    DSMCC_OBJECT_REF target_obj_ref;    
    UBYTE *buffer_tag = NULL;
    UBYTE *buffer = NULL;
    ULONG buffer_size;
    DSM_PARSE_MOD_INFO dsm_parse_mod_info = { 0 };

    (void)memset((void*)&target_obj_ref, 0 , sizeof(DSMCC_OBJECT_REF));

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMProcessOpenFilterModuleAcquired", "entered with es_pid: %lu, mod_id: %lu",
                es_pid, mod_id));

    target_obj_ref.mod_data.es_pid = es_pid;
    target_obj_ref.ior.object_location.module_id = mod_id;

    if(SIENQGetObjInfoFromMod(&target_obj_ref, DSM_SI_TIMEOUT) == OK)
    {
        while(status == OK)
        {   
            if((target_obj_ref.obj_data.object_kind == SRG_OBJECT_KIND) ||
               (target_obj_ref.obj_data.object_kind == DIR_OBJECT_KIND))
            {
                buffer_size = target_obj_ref.obj_data.object_size;
                    
                if(buffer_size == 0)
                {
                    SIENQSkipObjContents(&target_obj_ref,
                                     &dsm_parse_mod_info,
                                     DSM_SI_TIMEOUT);
                }
                else
                {
                    /*Lock the memory and get the address */
                    if((CMIMemoryRequest( (void**)&buffer_tag, NO_DISCARD, buffer_size) == OK) &&
                       (CMIMemoryLock(buffer_tag, (void **)&buffer) == OK))
                    {
                        status = SIENQReadObjContents(&target_obj_ref,
                                                      buffer,
                                                      buffer_size,
                                                      &dsm_parse_mod_info,
                                                      DSM_SI_TIMEOUT);

                        if(status == OK)
                        {
                            (void)MCMCreateInternalModuleRequests(buffer);              
                        }
                    }
                    
                    if(MCMFlushCMIMemory(&buffer_tag, &buffer) != OK)
                    {
                        status = NOT_OK;
                        break;
                    }
                }
            }
            else
            {
                SIENQSkipObjContents(&target_obj_ref,
                                     &dsm_parse_mod_info,
                                     DSM_SI_TIMEOUT);
            }

            status = SIENQGetNextObjInfoFromMod(&target_obj_ref, &dsm_parse_mod_info, DSM_SI_TIMEOUT);
        }
    }

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMProcessOpenFilterModuleAcquired", "exit with status: %lu for es_pid: %lu, mod_id: %lu",
                status, es_pid, mod_id));
    
    return status;
}


/*******************************************************************************
*
*  Function Name : MCMCreateInternalModuleRequests
*  Description   : Create the internal MCM request for 
*                  all bindings if arrived module is DIR kind.
*                  
*  Parameters    : p_module_data       - Module id value
*                  es_pid      - ID of packet where mod resides
*
*  Changes       : 
*  Returns       : STATUS
*    
******************************************************************************/
static void MCMCreateInternalModuleRequests(UBYTE *p_module_data)
{
    ULONG bits_processed = 0;
    USHORT number_of_bindings;
    USHORT binding_count = 0;
    STATUS status = DSM_OBJECT_NOT_FOUND;
    IOP_IOR obj_ior = {{ 0 }};

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMCreateInternalModuleRequests", "entered with p_module_data: 0x%X",
                 p_module_data));

    number_of_bindings = ULRetrieveShortFromSection(p_module_data, &bits_processed);

    status = DSM_OBJECT_NOT_FOUND;

    /*Search all object bindings*/
    while(binding_count < number_of_bindings)
    {       
        status = ProcessIorInDir(p_module_data,
                                 &bits_processed,
                                 &obj_ior);
        if(status == OK)
        {
            (void)NAVScheduleOpenFilterModAcq(obj_ior.conn_binder.assoc_tag, 
                                              obj_ior.conn_binder.trans_id, 
                                              obj_ior.conn_binder.timeout, 
                                              obj_ior.object_location.module_id, 
                                              obj_ior.object_location.carousel_id);
        }
        
        binding_count++;
    }

    if(binding_count == 0)
    {
        DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMCreateInternalModuleRequests", "ERROR: No SRG Objects, binding_count: %lu, number_of_bindings: %lu",
                     binding_count, number_of_bindings));
    }

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMCreateInternalModuleRequests", "exit with p_module_data: 0x%X status: %lu",
                 p_module_data, status));

}

/*******************************************************************************
*
*  Function Name : MCMProcessRequestModule
*  Description   : Create the internal MCM request for 
*                  all bindings if arrived module is DIR kind.
*                  
*  Parameters    : p_module_data       - Module id value
*                  es_pid      - ID of packet where mod resides
*
*  Changes       : 
*  Returns       : STATUS
*    
******************************************************************************/
STATUS MCMProcessRequestModule(DSMCC_OBJECT_REF *p_object_ref)
{
    STATUS status = NOT_OK;

    status = SIENQGetObjInfoFromMod(p_object_ref, DSM_SI_TIMEOUT);

    return status;
}


/*******************************************************************************
*
*  Function Name : MCMCheckOpenFilterToBeDone
*  Description   : Check the open filter can be created or not
*                  
*  Parameters    : void
*
*  Changes       : 
*  Returns       : BOOLEAN
*    
******************************************************************************/
BOOLEAN MCMCheckOpenFilterToBeDone(void)
{
    BOOLEAN open_filter_creation_to_be_done = TRUE;
    
    if(((MCM_CACHE_MEMORY_LIMIT * MCM_CACHE_MEMORY)/100) < f_module_memory_used)
    {
        open_filter_creation_to_be_done = FALSE;
    }

    return open_filter_creation_to_be_done;
}
#endif /* CORE_DSMCC_OPEN_FILTER */


