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
*  File Name           :    dsmmcm.c
*  Author              :    Nick Howroyd
*  Originated          :
*
*  Description         :    Message Cache Manager
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.7  $$Author:   HOWROYDN  $$Date:   Mar 06 2002 17:41:58  $
*
******************************************************************************/

/* General includes */
#include <string.h>

/* General includes */
#include "type.h"

/* General Includes */
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apixdbg.h"
#include "apirtc.h"

/* Intermodule includes */
#include "enqutils.h"
#include "cmi_cmm.h"
#include "dsmevent.h"
#include "dsm_pu_of.h"
#include "dsm_nq_of.h"
#include "dsm_err.h"
#include "dsmccdbm_of.h"
#include "coredbg.h"
#include "rtc.h"

/* Intramodule includes */
#include "dsmmcm.h"
#include "dsmcmint.h"
#include "dsmtask.h"

#define DSMCC_OBJECT_ACQ_TIMEOUT (2*TIMER_TICKS_PER_SEC)

static MCM_DATA *pf_mcm_data;

static BOOLEAN MCMFindAndDiscardLowPriorityModule(USHORT es_pid, 
                                                  USHORT mod_id, 
                                                  ULONG timeout, 
                                                  UBYTE version, 
                                                  USHORT dii_tid_ext, 
                                                  ULONG carousel_id, 
                                                  ULONG mod_size, 
                                                  ULONG free_module_size, 
                                                  USHORT *srg_module_cache_indx);

static void MCMOpenFilterDiiAcquired(USHORT dii_pid, 
                                     USHORT dii_tid_ext, 
                                     ULONG carousel_id);

#ifdef CORE_DSMCC_OPEN_FILTER
static void MCMEnableOpenFilterControlMessage(USHORT es_pid);

static void MCMEnableOpenFilterDataMessage(USHORT es_pid);

static STATUS MCMCreateOpenFilterControlMessage(USHORT dsmcc_pid);

static STATUS MCMCreateOpenFilterDataMessage(USHORT dsmcc_pid);
#endif /* CORE_DSMCC_OPEN_FILTER */

/*DSMCC event queue*/
extern OS_EVENT *DSM_EV_QUEUE;
static UBYTE f_dsmcc_object_timer_count;

/*******************************************************************************
 *
 *  Function Name : MCMInit
 *  Description   : Initialise MCM
 *                  
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
void MCMInit(void)
{
    /*Get pointer to data from dsmcmint.c*/ 
    pf_mcm_data = MCMGetPointerToInternalData();

    /*Initialse MCM data*/
    memset((void*)pf_mcm_data, 0x00, sizeof(MCM_DATA));

#ifdef CORE_DSMCC_OPEN_FILTER
    if((MCMAllocMemForDiiCache(MCM_MAX_INITIAL_CACHE_DII) != OK) ||
       (MCMAllocMemForModCache(MCM_MAX_INITIAL_CACHE_MODULES) != OK))
    {
        DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMInit", "DSM Memory Allocation failed for DII and MOD cache"));

    }
#else
    pf_mcm_data->mcm_cache_count = MCM_MAX_CACHE_MODULES;
    pf_mcm_data->dii_cache_count = MCM_MAX_CACHE_DII;
#endif /* CORE_DSMCC_OPEN_FILTER */
}


 /*******************************************************************************
 *
 *  Function Name : MCMAcquireDsi
 *  Description   : Request for DSMCC DSI
 *                  
 *  Parameters    : dsi_tid_ext- DSI table id ext value (0, 1 or 0xFFFF)
 *                  es_pid      - ID of packet where DSI resides
 *                  timeout     - Acquisition timeout
 *                  carousel_id     - Carousel ID of this DSI
 *  Changes       : 
 *  Returns       : ACQUIRING_MSG_NOW or 'MCMDSMCCAcquireMsg' error code
 *    
 ******************************************************************************/
STATUS MCMAcquireDsi(USHORT es_pid, USHORT dsi_tid_ext, ULONG timeout)
{
    STATUS get_dsi_status = ERROR;
    USHORT cache_index;

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMAcquireDsi", "entered with es_pid: %lu, dsi_tid_ext: %lu, timeout: %lu",
                 es_pid, dsi_tid_ext, timeout));

    /*****Clear out old DSI(s) on this PID if existent ******/
    if(MCMFindCachedDsi(DSI_TABLE_ID_EXT_0, es_pid, &cache_index) == MSG_ALREADY_IN_CACHE)
    {
        /*Clear cache of present version of this DSI (it could have incorrect carousel ID)*/
        MCMDiscardDsi(cache_index);
    }

    if(MCMFindCachedDsi(DSI_TABLE_ID_EXT_1, es_pid, &cache_index) == MSG_ALREADY_IN_CACHE)
    {
        /*Clear cache of present version of this DSI (it could have incorrect carousel ID)*/
        MCMDiscardDsi(cache_index);
    }

    /*****Schedule New DSI(s)********/

    /*If unknown start DSI table ID*/
    if(dsi_tid_ext == DONT_CARE_TABLE_ID)
    {  
        /*Enable dual DSI acquisition*/

        if(MCMFindDsiCacheVacancy(&cache_index) == TRUE)
        {
            get_dsi_status = MCMDSMCCAcquireMsg(es_pid,
                                                DOWNLOAD_SERVER_INITIATE_MSG,
                                                DSI_TABLE_ID_EXT_0,
                                                (USHORT)timeout,
                                                FALSE,
                                                DSM_DSI_DII_DEFAULT_SIZE,
                                                DSM_DDB_BLOCK_SIZE,
                                                DSMCCGetSubtableRequestType(DOWNLOAD_SERVER_INITIATE_MSG, TRUE));

            if(get_dsi_status == OK)
            {
                pf_mcm_data->dsi_desc[cache_index].pid = es_pid;
                pf_mcm_data->dsi_desc[cache_index].tid_ext = DSI_TABLE_ID_EXT_0;
                pf_mcm_data->dsi_desc[cache_index].arrival_state = MCM_AWAITING_MESSAGE_ARRIVAL;
                get_dsi_status = ACQUIRING_MSG_NOW;

                if(MCMFindDsiCacheVacancy(&cache_index) == TRUE)
                {
                    if(MCMDSMCCAcquireMsg(es_pid,
                                          DOWNLOAD_SERVER_INITIATE_MSG,
                                          DSI_TABLE_ID_EXT_1,
                                          (USHORT)timeout,
                                          FALSE,
                                          DSM_DSI_DII_DEFAULT_SIZE,
                                          DSM_DDB_BLOCK_SIZE,
                                          DSMCCGetSubtableRequestType(DOWNLOAD_SERVER_INITIATE_MSG, TRUE)) == OK)
                    {
                        pf_mcm_data->dsi_desc[cache_index].pid = es_pid;
                        pf_mcm_data->dsi_desc[cache_index].tid_ext = DSI_TABLE_ID_EXT_1;
                        pf_mcm_data->dsi_desc[cache_index].arrival_state = MCM_AWAITING_MESSAGE_ARRIVAL;
                    }
                    else /*Failed to schedule acq of DSI*/
                    {
                        DSMError(DSM_RECOVERABLE_ERROR | MCM_DSI_SCHED_ACQ_FAILURE);
                    }
                }
                else /*No cache slots available for a DSI*/
                {
                    DSMError(DSM_RECOVERABLE_ERROR | MCM_DSI_LOCK_FAILURE);
                }
            }
            else /*Failed to schedule acq of DSI*/
            {
                DSMError(DSM_UNRECOVERABLE_ERROR | MCM_DSI_SCHED_ACQ_FAILURE);
            }
        }
        else /*No cache slots available for a DSI*/
        {
            DSMError(DSM_UNRECOVERABLE_ERROR | MCM_DSI_LOCK_FAILURE);
        }
    }
    else 
    {
        /*Enable single specified DSI*/
        if(MCMFindDsiCacheVacancy(&cache_index) == TRUE)
        {
            get_dsi_status = MCMDSMCCAcquireMsg(es_pid,
                                                DOWNLOAD_SERVER_INITIATE_MSG,
                                                dsi_tid_ext,
                                                (USHORT)timeout,
                                                FALSE,
                                                DSM_DSI_DII_DEFAULT_SIZE,
                                                DSM_DDB_BLOCK_SIZE,
                                                DSMCCGetSubtableRequestType(DOWNLOAD_SERVER_INITIATE_MSG, TRUE));
            if(get_dsi_status == OK)
            {
                pf_mcm_data->dsi_desc[cache_index].pid = es_pid;
                pf_mcm_data->dsi_desc[cache_index].tid_ext = dsi_tid_ext;
                pf_mcm_data->dsi_desc[cache_index].arrival_state = MCM_AWAITING_MESSAGE_ARRIVAL;
                get_dsi_status = ACQUIRING_MSG_NOW;
            }
            else /*Failed to schedule acq of DSI*/
            {
                DSMError(DSM_UNRECOVERABLE_ERROR | MCM_DSI_SCHED_ACQ_FAILURE);
            }
        }    
        else /*No cache slots available for a DSI*/
        {
            DSMError(DSM_UNRECOVERABLE_ERROR | MCM_DSI_LOCK_FAILURE);
        }
    }

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMAcquireDsi", "exit with get_dsi_status: 0x%X for es_pid: %lu, dsi_tid_ext: %lu, timeout: %lu",
                 get_dsi_status, es_pid, dsi_tid_ext, timeout));

    return (get_dsi_status);
}


 /*******************************************************************************
 *
 *  Function Name : MCMAcquireDii
 *  Description   : Request for DSMCC DII
 *                  
 *  Parameters    : dii_tid_ext- DII table id ext value
 *                  es_pid      - ID of packet where DII resides
 *                  timeout     - Acquisition timeout
 *                  carousel_id     - Carousel ID of this DII
 *  Changes       : 
 *  Returns       : MSG_ALREADY_IN_CACHE, ACQUIRING_MSG_NOW, MSG_LOCK_FAILURE, 
 *                  'DSMCCDisableMsg' error code or 'MCMDSMCCAcquireMsg' error code
 *    
 ******************************************************************************/
STATUS MCMAcquireDii(USHORT es_pid, USHORT dii_tid_ext, ULONG timeout, ULONG carousel_id, UBYTE appl_req_module)
{
    BOOLEAN vacancy_in_cache;
    STATUS get_dii_status;
    USHORT cache_index;

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMAcquireDii", "entered with es_pid: %lu, dii_tid_ext: %lu, timeout: %lu, carousel_id: 0x%X",
                 es_pid, dii_tid_ext, timeout, carousel_id));

    /*Determine if requested DII already in cache/ requested already*/
    get_dii_status = MCMFindCachedDii(dii_tid_ext, es_pid, &cache_index);

    /*If DII already cached or still awaiting arrival*/
    if(get_dii_status != MSG_NOT_CACHED)
    {
        /*NOTE: We do not need to qualify the version of a DII (as for modules) because
                if a DII is changed then it's TIDE should also change!*/

        /*If cached DII has correct carousel_id*/
        if(pf_mcm_data->dii_cache[cache_index].carousel_id == carousel_id)
        {
            /*Determine whether DII is present or if still awaiting its arrival*/
            if(pf_mcm_data->dii_cache[cache_index].arrival_state == MCM_AWAITING_MESSAGE_ARRIVAL)
            {
                get_dii_status = ACQUIRING_MSG_NOW;
            }
        }
        else /*We have a DII with correct PID and TIDE but it belongs to incorrect carousel*/
        {
            DSMError(DSM_RECOVERABLE_ERROR | MCM_INCORRECT_DII_CACHED);

            MCMDiscardDii(cache_index);

            /*Set status so that next block will acquire correct DII*/
            get_dii_status = MSG_NOT_CACHED;
        }
    }

    /*If requested DII not in cache or requested already*/
    if(get_dii_status == MSG_NOT_CACHED)
    {
        /*Determine if vacancy in cache to place requested DII*/
        vacancy_in_cache = MCMFindDiiCacheVacancy(&cache_index);

        if(vacancy_in_cache == FALSE)
        {       
            /*Determine the lowest priority DII in cache and remove this from cache*/
            if(MCMFindLowestPriorityDii(&cache_index) == OK)
            {
                MCMDiscardDii(cache_index);
                vacancy_in_cache = TRUE;
            }
            else
            {
                /*Error: DII cache locked up! */
                DSMError(DSM_RECOVERABLE_ERROR | MCM_DII_LOCK_FAILURE);
                get_dii_status = MSG_LOCK_FAILURE;
            }
        }

        /*If cache vacancy now exists (block above may provide vacancy)*/
        if(vacancy_in_cache == TRUE)
        {
            pf_mcm_data->dii_cache[cache_index].pid = es_pid;
            pf_mcm_data->dii_cache[cache_index].tid_ext = dii_tid_ext;
            pf_mcm_data->dii_cache[cache_index].arrival_state = MCM_AWAITING_MESSAGE_ARRIVAL;

            if(appl_req_module == TRUE)
            {
                /* Set the Time stamp for all the application requested module */
                pf_mcm_data->dii_cache[cache_index].time_stamp = OSTimeGet();
            }
            
            get_dii_status = MCMExtractDii(es_pid, 
                                           dii_tid_ext, 
                                           timeout, 
                                           FALSE, 
                                           carousel_id, 
                                           cache_index, 
                                           DSMCCGetSubtableRequestType(DOWNLOAD_INFO_INDICATION_MSG, TRUE));

            if(get_dii_status != ACQUIRING_MSG_NOW)
            {               
                pf_mcm_data->dii_cache[cache_index].arrival_state = MCM_UNUSED_CACHE_ELEMENT;
                pf_mcm_data->dii_cache[cache_index].time_stamp  = 0;
            }
        }
    }
    else/*DII already cached or still awaiting arrival*/
    {
        /*Increment this DIIs priority (re-use mod cache scoring method)*/
        MCMIncAccessCount(&(pf_mcm_data->dii_cache[cache_index].priority));

    }

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMAcquireDii", "exit with get_dii_status: 0x%X for es_pid: %lu, dii_tid_ext: %lu, timeout: %lu, carousel_id: 0x%X",
                 get_dii_status, es_pid, dii_tid_ext, timeout, carousel_id));

    return(get_dii_status);
}


 /*******************************************************************************
 *
 *  Function Name : MCMAcquireModule
 *  Description   : Request for DSMCC module which is required now
 *                  
 *  Parameters    : mod_id      - Module id value
 *                  es_pid      - ID of packet where mod resides
 *                  timeout     - Acquisition timeout
 *                  version   - Version of this module
 *                  dii_tid_ext- Table ID of DII describing this module
 *                  mod_size    - SIze of module (bytes)
 *                  carousel_id     - Carousel ID of this DII
 *                  appl_req_module - tells the application requested module
 *
 *  Changes       : 
 *  Returns       : MSG_ALREADY_IN_CACHE, ACQUIRING_MSG_NOW, MSG_LOCK_FAILURE, 
 *                  'DSMCCDisableMsg' error code or 'MCMDSMCCAcquireMsg' error code
 *    
 ******************************************************************************/
STATUS MCMAcquireModule(USHORT es_pid, 
                        USHORT mod_id, 
                        ULONG timeout, 
                        UBYTE version, 
                        USHORT dii_tid_ext, 
                        ULONG carousel_id, 
                        ULONG mod_size)
{
    BOOLEAN vacancy_in_cache = FALSE;
    STATUS get_mod_status;
    USHORT cache_index;

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMAcquireModule", "entered with es_pid: %lu, mod_id: %lu, timeout: %lu, version: %lu, dii_tid_ext: 0x%X, carousel_id: 0x%X, mod_size: %lu",
                 es_pid, mod_id, timeout, version, dii_tid_ext, carousel_id, mod_size));

    /*Determine if requested module already in cache/ requested already*/
    get_mod_status = MCMFindCachedModuleByCarouselId(mod_id, carousel_id, &cache_index);

    /*If Mod already cached or still awaiting arrival*/
    if(get_mod_status != MSG_NOT_CACHED)
    {
        /*If cached module has correct carousel_id and the version is correct*/
        if(pf_mcm_data->mod_cache[cache_index].version == version)
        {
            /*Determine whether module is present or if still awaiting its arrival*/
            if((pf_mcm_data->mod_cache[cache_index].arrival_state == MCM_AWAITING_MESSAGE_ARRIVAL) ||
               (pf_mcm_data->mod_cache[cache_index].arrival_state == MCM_AWAITING_DII_ARRIVAL))
            {
                get_mod_status = ACQUIRING_MSG_NOW;
            }
        }
        else /*We have a module with correct PID and TIDE but it belongs to incorrect carousel*/
        {
            DSMError(DSM_RECOVERABLE_ERROR | MCM_INCORRECT_MODULE_CACHED);

            /*Discard the present module*/   
            MCMDiscardModule(cache_index);

            /*Set status so that next block will acquire correct module*/
            get_mod_status = MSG_NOT_CACHED;
        }
    }

    /*If requested module not in cache/ requested already*/
    if(get_mod_status == MSG_NOT_CACHED)
    {
        vacancy_in_cache = MCMFindModuleCacheVacancy(&cache_index);

        if(vacancy_in_cache == FALSE)
        {
            /*Queue this request for a module acquisition. 
            Will service this when section memory frees up - */       
            get_mod_status = MCMQueueModuleAcqRequest(mod_id, carousel_id, mod_size);

            DSMError(DSM_RECOVERABLE_ERROR | MCM_MOD_LOCK_FAILURE);
        }
        else/*If cache vacancy now (block above may provide vacancy)*/
        {
            /*Update cache records*/    
            pf_mcm_data->mod_cache[cache_index].tid_ext = mod_id;
            pf_mcm_data->mod_cache[cache_index].carousel_id = carousel_id;
            pf_mcm_data->mod_cache[cache_index].arrival_state = MCM_AWAITING_DII_ARRIVAL;
            get_mod_status = ACQUIRING_MSG_NOW;
        }

    }
    
    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMAcquireModule", "exit with get_mod_status: 0x%X for es_pid: %lu, mod_id: %lu, timeout: %lu, version: %lu, dii_tid_ext: %lu, carousel_id: 0x%X, mod_size: %lu ",
                 get_mod_status, es_pid, mod_id, timeout, version, dii_tid_ext, carousel_id, mod_size));

    return get_mod_status;
}


/*******************************************************************************
*
*  Function Name : MCMAddSubtableForModule
*  Description   : Add the module in MCM cache
*                  
*  Parameters    : mod_id      - Module id value
*                  es_pid      - ID of packet where mod resides
*                  timeout     - Acquisition timeout
*                  version   - Version of this module
*                  dii_tid_ext- Table ID of DII describing this module
*                  mod_size    - SIze of module (bytes)
*                  carousel_id - Carousel ID of the Module
*                  block_size  - Block size of the Module
*
*  Changes       : 
*  Returns       : MSG_ALREADY_IN_CACHE, ACQUIRING_MSG_NOW, MSG_LOCK_FAILURE, 
*                  'DSMCCDisableMsg' error code or 'MCMDSMCCAcquireMsg' error code
*    
******************************************************************************/
STATUS MCMAddSubtableForModule(USHORT es_pid, 
                               USHORT mod_id, 
                               ULONG timeout, 
                               UBYTE version, 
                               USHORT dii_tid_ext, 
                               ULONG mod_size, 
                               ULONG carousel_id, 
                               USHORT block_size)
{
    STATUS get_mod_status;
    STATUS intern_status;
    USHORT cache_index;
    BOOLEAN b_found_memory_free = TRUE;
    ULONG free_module_size = 0;
    USHORT srg_module_cache_indx = ERROR;
    BOOLEAN is_search_index_for_memory = TRUE;
    UBYTE dsmcc_object_timer_count;

    /*Determine if requested module already in cache/ requested already*/
    get_mod_status = MCMFindCachedModuleByCarouselId(mod_id, carousel_id, &cache_index);

    if(get_mod_status != MSG_NOT_CACHED)
    {
        if(pf_mcm_data->mod_cache[cache_index].arrival_state == MCM_AWAITING_DII_ARRIVAL)
        {
            pf_mcm_data->mod_cache[cache_index].pid = es_pid;

            while(((b_found_memory_free = MCMFindModuleMemoryFree(mod_size, &free_module_size)) == FALSE) &&
                  (is_search_index_for_memory == TRUE))
            {
                is_search_index_for_memory = FALSE;
                
                /*Determine the lowest priority mod in cache and remove this from cache*/
                if(MCMFindApplRequestedModuleInCache(es_pid, mod_id) == OK)
                {
                    if(MCMFindAndDiscardLowPriorityModule(es_pid, 
                                                          mod_id, 
                                                          timeout, 
                                                          version, 
                                                          dii_tid_ext, 
                                                          carousel_id, 
                                                          mod_size, 
                                                          free_module_size, 
                                                          &srg_module_cache_indx) == FALSE)
                    {
                        break;
                    }
                }
                else /*Module cache locked up! */
                {
                    break;
                }
            }

            if(b_found_memory_free == TRUE)
            {
                pf_mcm_data->mod_cache[cache_index].pid = es_pid;
                pf_mcm_data->mod_cache[cache_index].timeout = timeout;
                
                /*Extract required module from carousel and place in cache*/
                get_mod_status = MCMExtractModule(es_pid, 
                                                  mod_id, 
                                                  timeout, 
                                                  FALSE, 
                                                  mod_size, 
                                                  block_size, 
                                                  cache_index, 
                                                  DSMCCGetSubtableRequestType(DOWNLOAD_DATA_BLOCK_MSG, TRUE));

                if(get_mod_status == ACQUIRING_MSG_NOW)
                {
                    pf_mcm_data->mod_cache[cache_index].version = version;

                    /*Store the table_id of the DII describing this module for updating purposes*/
                    pf_mcm_data->mod_cache[cache_index].dii_tid_ext = dii_tid_ext;
                }
                else
                {
                    (void)memset((void*)&pf_mcm_data->mod_cache[cache_index], 0, sizeof(MOD_MESSAGE_CACHE));

                    get_mod_status = MSG_NOT_CACHED;
                }
            }
            else
            {                
                (void)memset((void*)&pf_mcm_data->mod_cache[cache_index], 0, sizeof(MOD_MESSAGE_CACHE));
                
                get_mod_status = MSG_NOT_CACHED;
            }
        }
        /*Determine whether Module is present or if still awaiting its arrival*/
        else if(pf_mcm_data->mod_cache[cache_index].arrival_state == MCM_AWAITING_MESSAGE_ARRIVAL)
        {
            get_mod_status = ACQUIRING_MSG_NOW;

            if((intern_status = MCMFindApplRequestedModuleInCache(es_pid, mod_id)) == OK)
            {
                dsmcc_object_timer_count = GetDsmccObjectTimerCount();
                    
                 if(dsmcc_object_timer_count < DSMCC_OBJECT_TIMER_LIMIT)
                 {
                     if(OK == MCMSetDsmccObjectTimer(es_pid, DOWNLOAD_DATA_BLOCK_MSG, mod_id, timeout))
                     {
                         ++dsmcc_object_timer_count;
                         
                         SetDsmccObjectTimerCount(dsmcc_object_timer_count);
                     }
                 }
            }
        }
    }

    return get_mod_status;
}


/*******************************************************************************
 *
*  Function Name : MCMFillModuleInfoInWaitQueue
*  Description   : Add the module in MCM wait queue
*                  
*  Parameters    : mod_id      - Module id value
*                  es_pid      - ID of packet where mod resides
*                  timeout     - Acquisition timeout
*                  version   - Version of this module
*                  dii_tid_ext- Table ID of DII describing this module
*                  mod_size    - SIze of module (bytes)
*                  carousel_id - Carousel ID of the Module
*                  block_size  - Block size of the Module
*                  appl_request_module - tells the application requested module
*
*  Changes       : 
*  Returns       : get_mod_status
*    
******************************************************************************/
STATUS MCMFillModuleInfoInWaitQueue(USHORT es_pid, 
                                    USHORT mod_id, 
                                    ULONG timeout, 
                                    UBYTE version, 
                                    USHORT dii_tid_ext, 
                                    ULONG mod_size, 
                                    ULONG carousel_id, 
                                    USHORT block_size,
                                    UBYTE appl_request_module)
{
    STATUS get_mod_status;
    USHORT cache_index;
    
    get_mod_status = MCMFindCachedModInQueue(mod_id, carousel_id, &cache_index);

    if(get_mod_status != MSG_NOT_CACHED)
    {
        if(pf_mcm_data->mod_acq_queue[cache_index].wait_for_size == (UBYTE)FALSE)
        {
            pf_mcm_data->mod_acq_queue[cache_index].wait_for_size = (UBYTE)TRUE;
            pf_mcm_data->mod_acq_queue[cache_index].size = mod_size;
            pf_mcm_data->mod_acq_queue[cache_index].block_size = block_size;
            pf_mcm_data->mod_acq_queue[cache_index].pid = es_pid;
            pf_mcm_data->mod_acq_queue[cache_index].dii_tid_ext = dii_tid_ext;
            pf_mcm_data->mod_acq_queue[cache_index].version = version;
            pf_mcm_data->mod_acq_queue[cache_index].timeout = timeout;
        }

        if(appl_request_module == (UBYTE)TRUE)
        {
            MCMSetTimeStampInModQueue(mod_id, carousel_id);
        }
        
        get_mod_status = ACQUIRING_MSG_NOW;
    }

    return get_mod_status;
}


/*******************************************************************************
 *
 *  Function Name : MCMClearAllCache
 *  Description   : Clears all module, DSI and DII caches
 *  Parameters    : discard_module (1 - discard all modules in cache, 0 - discard all acquision modules)
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
void MCMClearAllCache(UBYTE discard_module)
{
    /*Clear out all DSI*/
    MCMDiscardAllDsi((UBYTE)TRUE);

    /*Clear out all DII*/
    MCMDiscardAllDii((UBYTE)TRUE);

    /*Clear out module acquisition queue*/
    MCMDiscardAcqQueue();

    if(discard_module == (UBYTE)TRUE)
    {
        /*Clear out all modules*/
        MCMDiscardAllModule((UBYTE)TRUE);
    }
    else
    {
        /*Clear out all modules that are not present or upto date*/
        MCMDiscardInAcqModules();
    }
}


/*******************************************************************************
 *
 *  Function Name : MCMCancelAllPendingModAcqs
 *  Description   : cancel the acq of all modules that have not yet arrived
 *  Parameters    : carousel_id 
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
void MCMCancelAllPendingModAcqs(ULONG carousel_id)
{
  USHORT indx;

  for(indx = 0; indx < pf_mcm_data->mcm_cache_count; indx++)
  {
    /*If this module is not in cache yet and belongs to the correct carousel*/
    if(((pf_mcm_data->mod_cache[indx].arrival_state == MCM_AWAITING_MESSAGE_ARRIVAL)||
        (pf_mcm_data->mod_cache[indx].arrival_state == MCM_AWAITING_DII_ARRIVAL))&&
       (pf_mcm_data->mod_cache[indx].carousel_id == carousel_id))
    {      
      /*Discard the module*/
      MCMDiscardModule(indx);
    }
  }
}


/*******************************************************************************
 *
 *  Function Name : MCMDsiAcquired
 *  Description   : Handle DSI acquisition event
 *  Parameters    : payload
 *  Changes       : Nil
 *  Returns       : STATUS
 *    
 ******************************************************************************/
STATUS MCMDsiAcquired(DSM_PL_NEW_DSMCC_MSG *payload)
{
    USHORT cache_index;
    STATUS status = OK;

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMDsiAcquired", "entered with payload->es_pid: %lu, payload->identity: %lu, payload->dsmcc_msg_type: 0x%X",
                 payload->es_pid, payload->identity, payload->dsmcc_msg_type));

    /*Determine cache index of this DSI*/
    if(MCMFindCachedDsi(payload->identity, payload->es_pid, &cache_index) == OK)
    {
        pf_mcm_data->dsi_desc[cache_index].arrival_state = MCM_MESSAGE_IN_CACHE;
    }
    else /*Error : DSI arrived that no record of request exists for*/
    {
        DSMError(DSM_RECOVERABLE_ERROR | MCM_UNSCHEDULED_DSI_ACQ);
        status = ERROR;
    }

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMDsiAcquired", "exit with status: 0x%X for payload->es_pid: %lu, payload->identity: %lu, payload->dsmcc_msg_type: 0x%0X",
                 status, payload->es_pid, payload->identity, payload->dsmcc_msg_type));

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : MCMDiiAcquired
 *  Description   : Handle DII acquisition event
 *  Parameters    : payload 
 *  Changes       : f_dii_cache
 *  Returns       : STATUS
 *    
 ******************************************************************************/
STATUS MCMDiiAcquired(DSM_PL_NEW_DSMCC_MSG *payload)
{
    USHORT cache_index;
    STATUS status = ERROR;

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMDiiAcquired", "entered with payload->es_pid: %lu, payload->identity: %lu, payload->dsmcc_msg_type: 0x%X",
                 payload->es_pid, payload->identity, payload->dsmcc_msg_type));

    /*Determine cache index of this DII*/
    if(MCMFindCachedDii(payload->identity, payload->es_pid, &cache_index) == OK)
    {
        pf_mcm_data->dii_cache[cache_index].arrival_state = MCM_MESSAGE_IN_CACHE;

        /* If the timer is set, clear the timer */
        MCMClearObjectTimer(&pf_mcm_data->dii_cache[cache_index].timer_id);

        /*Update all modules that this DII describes if needed*/
        status = MCMUpdateCachedModules(cache_index);

        MCMOpenFilterDiiAcquired(payload->es_pid, payload->identity, pf_mcm_data->dii_cache[cache_index].carousel_id);
    }
    else /*Error : DII arrived that no record of request exists for*/
    {
        DSMError(DSM_RECOVERABLE_ERROR | MCM_UNSCHEDULED_DII_ACQ);
    }

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMDiiAcquired", "exit with status: 0x%X for payload->es_pid: %lu, payload->identity: %lu, payload->dsmcc_msg_type: 0x%X",
                 status, payload->es_pid, payload->identity, payload->dsmcc_msg_type));

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : MCMModAcquired
 *  Description   : Handle Module acquisition event
 *  Parameters    : payload 
 *  Changes       : f_mod_cache
 *  Returns       : OK, ERROR
 *    
 ******************************************************************************/
STATUS MCMModAcquired(DSM_PL_NEW_DSMCC_MSG *payload)
{
    USHORT mod_cache_index;
    STATUS status = ERROR;
    UBYTE new_mod_version;
    UBYTE taskId = OSGetTaskID();

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMModAcquired", "entered with payload->es_pid: %lu, payload->identity: %lu, payload->dsmcc_msg_type: 0x%X",
                 payload->es_pid, payload->identity, payload->dsmcc_msg_type));

    /*Determine cache index of this module*/
    if(MCMFindCachedModuleByEsPid(payload->identity, payload->es_pid, &mod_cache_index) == OK)
    {
        /* If the timer is set, clear the timer */
        MCMClearObjectTimer(&pf_mcm_data->mod_cache[mod_cache_index].timer_id);

        /*Determine the version number of the module acquired*/
        if(SIENQGetModuleVersionNoFromModule(payload->es_pid,
                                             payload->identity,
                                             &new_mod_version,
                                             DSM_SI_TIMEOUT) == OK)
        {
            pf_mcm_data->mod_cache[mod_cache_index].arrival_state = MCM_MESSAGE_IN_CACHE;

            /*If this module is the module expected*/
            if(new_mod_version == pf_mcm_data->mod_cache[mod_cache_index].version)
            {
                status = OK;

#ifdef CORE_DSMCC_OPEN_FILTER
                MCMEnableOpenFilterControlMessage(payload->es_pid);

                MCMEnableOpenFilterDataMessage(payload->es_pid);
#endif /* CORE_DSMCC_OPEN_FILTER */

                if(OK == NAVFindSrgModule(payload->es_pid, payload->identity))
                {
                    if(pf_mcm_data->mod_cache[mod_cache_index].srg_timer_id != INVALID_TIMER_ID)
                    {
                        /* If the timer is set, clear the timer */
                        (void)TimerClearTimerEx(taskId, pf_mcm_data->mod_cache[mod_cache_index].srg_timer_id);
                        pf_mcm_data->mod_cache[mod_cache_index].srg_timer_id = INVALID_TIMER_ID;
                    }
                    
                    /*Once timer expired internal request for all the bindings will be triggered if acquired object is SRG, 
                      so that, SRG acqusition notification to application will be reached quickly.
                      But, internal requests will be triggred immediately for the objects other than the SRG*/
                    (void)TimerSetTimerEx(&(pf_mcm_data->mod_cache[mod_cache_index].srg_timer_id), DSMCC_OBJECT_ACQ_TIMEOUT, DSM_EV_QUEUE, taskId, taskId, DSM_EV_DSMCC_SRG_OBJECT_TIMER_EXPIRED);              
                }
                else
                {
                    (void)MCMOpenFilterModAcquired(payload->es_pid, payload->identity);
                }
            }
            else /*Error - Module acquired but is of incorrect version number*/
            {
                DSMError(DSM_RECOVERABLE_ERROR | MCM_INCORRECT_VERSION_MOD_ACQUIRED);

                /*Discard this incorrect module and reschedule new*/
                MCMUpdateModuleOnClosure(payload->identity,
                                         payload->es_pid,
                                         pf_mcm_data->mod_cache[mod_cache_index].carousel_id,
                                         new_mod_version);
            }
        }
        else
        {
            DSMError(DSM_UNRECOVERABLE_ERROR | MCM_FAILED_TO_QUALIFY_VERSION_NUMBER);
        }
    }
    else /*Error - Module arrived that no record of request exists for*/
    {
        DSMError(DSM_RECOVERABLE_ERROR | MCM_UNSCHEDULED_MOD_ACQ);
    }

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMModAcquired", "exit with status: 0x%X for payload->es_pid: %lu, payload->identity: %lu, payload->dsmcc_msg_type: 0x%X",
                 status, payload->es_pid, payload->identity, payload->dsmcc_msg_type));

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : MCMFlushAllCachedDii
 *  Description   : Flush all DII from cache and cancel all pending acqs
 *  Parameters    : carousel_id     carousel ID of the updated carousel
 *
 *  Changes       : f_dii_cache
 *  Returns       : 
 *    
 ******************************************************************************/
void MCMFlushAllCachedDii(ULONG carousel_id)
{
    USHORT array_index;

    for(array_index=0 ;array_index < pf_mcm_data->dii_cache_count ;array_index++)
    {
        /*If DII present in cache or still being acquired and of correct carousel_id*/
        if((pf_mcm_data->dii_cache[array_index].arrival_state != MCM_UNUSED_CACHE_ELEMENT)&&
           (pf_mcm_data->dii_cache[array_index].carousel_id == carousel_id))
        {
            MCMDiscardDii(array_index);
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : MCMObjectInModuleOpened
 *  Description   : Object in module requested, therfor increment open count.
 *                  This is done to prevent discard of mod between object request 
 *                  an read.
 *  Parameters    : mod_id
 *                  pid
 *                  carousel_id
 *                  
 *  Changes       : f_mod_cache
 *  Returns       : STATUS
 *    
 ******************************************************************************/
STATUS MCMObjectInModuleOpened(USHORT mod_id, USHORT pid, ULONG carousel_id)
{
    USHORT cache_index;
    STATUS status = ERROR;

    /*Increment open count and increment priority so module less likely to be discarded*/
  if(MCMFindCachedModuleByEsPid(mod_id, pid, &cache_index) == OK)
    {
        if(pf_mcm_data->mod_cache[cache_index].carousel_id == carousel_id)
        {
            pf_mcm_data->mod_cache[cache_index].open_count++;
            MCMIncAccessCount(&(pf_mcm_data->mod_cache[cache_index].priority));
            status = OK;
        }
        else /*Error - Carousel ID mismatch*/
        {
            DSMError(DSM_RECOVERABLE_ERROR | MCM_CAROUSEL_ID_MISMATCH);
        }
    }
    else /*Error - Module not found in cache when it should be present*/
    {
        DSMError(DSM_UNRECOVERABLE_ERROR | MCM_MSG_NOT_FOUND_IN_CACHE);
    }

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : MCMObjectInModuleClosed
 *  Description   : Object in module read, therfor decrement open count.
 *                  This is done to prevent discard of mod between object request 
 *                  and read.
 *  Parameters    : mod_id
 *                  pid
 *                  carousel_id
 *                  
 *  Changes       : f_mod_cache
 *  Returns       : STATUS
 *    
 ******************************************************************************/
STATUS MCMObjectInModuleClosed(USHORT mod_id, USHORT pid, ULONG carousel_id)
{
    USHORT mod_cache_index;
    STATUS status = ERROR;

    /*Decrement open count*/
  if(MCMFindCachedModuleByEsPid(mod_id, pid, &mod_cache_index) == OK)
    {
        if(pf_mcm_data->mod_cache[mod_cache_index].carousel_id == carousel_id)
        {  
            status = OK;

            if(pf_mcm_data->mod_cache[mod_cache_index].open_count != 0)
            {
                pf_mcm_data->mod_cache[mod_cache_index].open_count--;

                /*If module is closed now*/
                if(pf_mcm_data->mod_cache[mod_cache_index].open_count == 0)
                {
                    /*If this module is marked for discard or update*/
                    if((pf_mcm_data->mod_cache[mod_cache_index].update_state == MCM_DISCARD_PENDING)||
                       (pf_mcm_data->mod_cache[mod_cache_index].update_state == MCM_UPDATE_PENDING))
                    {
                        /*Discard the old module and reschedule new if necessary*/
                        status = MCMDiscardOldModule(mod_cache_index);
                    }
                    else 
                    {
                        /*If we have modules scheduled for acquisition*/
                        if(pf_mcm_data->mod_acq_queue[pf_mcm_data->head_queued_module_index].state == MCM_QUEUE_ENTRY_USED)
                        {
                            /*Discard module to make space for queued module acquisition*/
                            status = MCMDiscardOldModule(mod_cache_index);

                            /*If possible, schedule acquisition of queued module*/
                            MCMServiceRequestQueue();
                        }
                    }
                }
            }
            else/*Error - Module open close mismatch*/
            {
                DSMError(DSM_RECOVERABLE_ERROR | MCM_MSG_OPEN_CLOSE_MISMATCH);
            }
        }
        else /*Error - Carousel ID mismatch*/
        {
            DSMError(DSM_RECOVERABLE_ERROR | MCM_CAROUSEL_ID_MISMATCH);
        }
    }
    else /*Error - Module not found in cache when it should be present*/
    {
        DSMError(DSM_UNRECOVERABLE_ERROR | MCM_MSG_NOT_FOUND_IN_CACHE);
    }

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : MCMUpdateModuleOnClosure
 *  Description   : Usually when a module is closed and out of date it is 
 *                  discarded form cache. A call to this Fn will makesure that 
 *                  the module is not discarded from cache but instead updated.
 *  Parameters    : mod_id
 *                  pid
 *                  carousel_id
 *                  new_mod_version
 *                  
 *  Changes       : f_mod_cache
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS MCMUpdateModuleOnClosure(USHORT mod_id, USHORT pid, ULONG carousel_id, UBYTE new_mod_version)
{
    USHORT mod_cache_index;
    STATUS status = OK;

    if(MCMFindCachedModuleByEsPid(mod_id, pid, &mod_cache_index) == OK)
    {
        if(pf_mcm_data->mod_cache[mod_cache_index].carousel_id == carousel_id)
        {
            /*NOTE: In this case, the version field stored in mod_cache[index].version 
                    is not the present version of the module but the version that this module
                    should be updated to on its closure*/
            pf_mcm_data->mod_cache[mod_cache_index].version = new_mod_version;
            pf_mcm_data->mod_cache[mod_cache_index].update_state = MCM_UPDATE_PENDING;

            /*If module is already closed*/
            if(pf_mcm_data->mod_cache[mod_cache_index].open_count == 0)
            {
                /*Discard the old module and reschedule new one*/
                status = MCMDiscardOldModule(mod_cache_index);
            }
            /*else we shall have to wait until it is closed*/
        }
        else/*Error - Carousel ID mismatch*/
        {
            DSMError(DSM_RECOVERABLE_ERROR | MCM_CAROUSEL_ID_MISMATCH);
        }
    }
    else /*Error - Module not found in cache when it should be present*/
    {
        DSMError(DSM_UNRECOVERABLE_ERROR | MCM_MSG_NOT_FOUND_IN_CACHE);
        status = ERROR;
    }

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : MCMFindApplRequestedModuleInCache
 *  Description   : To find out the module whether it is application requested module 
 *                  or internal requested module.
 *  Parameters    : USHORT pid, USHORT mod_id
 *                  
 *  Changes       : Nil
 *  Returns       : STATUS
 *    
 ******************************************************************************/
STATUS MCMFindApplRequestedDiiInCache(USHORT pid, USHORT mod_id)
{
    USHORT cache_index;
    STATUS status = NOT_OK;

    if((MCMFindCachedDii(mod_id, pid, &cache_index) == OK) &&
       (pf_mcm_data->dii_cache[cache_index].time_stamp != 0))
    {
        status = OK;
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : MCMFindApplRequestedModuleInCache
 *  Description   : To find out the module whether it is application requested module 
 *                  or internal requested module.
 *  Parameters    : USHORT pid, USHORT mod_id
 *                  
 *  Changes       : Nil
 *  Returns       : STATUS
 *    
 ******************************************************************************/
STATUS MCMFindApplRequestedModuleInCache(USHORT pid, USHORT mod_id)
{
    USHORT cache_index;
    STATUS status = NOT_OK;

    if((MCMFindCachedModuleByEsPid(mod_id, pid, &cache_index) == OK) &&
       (pf_mcm_data->mod_cache[cache_index].time_stamp != 0))
    {
        status = OK;
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : MCMFindAndDiscardLowPriorityModule
 *  Description   : Discard the low priority module after finding it.
 *
 *  Parameters    : USHORT pid, USHORT mod_id
 *                  
 *  Changes       : Nil
 *  Returns       : STATUS
 *    
 ******************************************************************************/
static BOOLEAN MCMFindAndDiscardLowPriorityModule(USHORT es_pid, 
                                                  USHORT mod_id, 
                                                  ULONG timeout, 
                                                  UBYTE version, 
                                                  USHORT dii_tid_ext, 
                                                  ULONG carousel_id, 
                                                  ULONG mod_size, 
                                                  ULONG free_module_size, 
                                                  USHORT *srg_module_cache_indx)
{
    BOOLEAN b_module_discarded = FALSE;
    USHORT cache_index = 0;

    if(MCMFindLowestPriorityModule(&cache_index) == OK)
    {
        if((*srg_module_cache_indx == cache_index) ||
           ((*srg_module_cache_indx == ERROR) &&
            (NAVFindSrgModule(pf_mcm_data->mod_cache[cache_index].pid, pf_mcm_data->mod_cache[cache_index].tid_ext) == OK)))
        {
            *srg_module_cache_indx = cache_index;
        }
        else
        {   
            if(MCMDiscardOldModule(cache_index) == OK)
            {
                b_module_discarded = TRUE;
            }
        }
    }

    if((b_module_discarded == FALSE) &&
       (MCMDiscardOldModuleFromCache(mod_size, free_module_size, FALSE) == OK))
    {
        b_module_discarded = TRUE;
    }

    return b_module_discarded;
}


/*******************************************************************************
*
*  Function Name : DSMCCGetSubtableRequestType
*  Description   : To get the subtable request type by considering the open filter
*                  
*  Parameters    : dsmcc_msg_type, b_enable_subtable
*  Changes       : 
*  Returns       : DSM_TABLE_REQ_TYPE
*    
******************************************************************************/
DSM_TABLE_REQ_TYPE DSMCCGetSubtableRequestType(UBYTE dsmcc_msg_type, BOOLEAN b_enable_subtable)
{
    DSM_TABLE_REQ_TYPE dsmcc_req_type;
    UBYTE open_filter_state = 0;

    open_filter_state = GetOpenFilterState(dsmcc_msg_type);

    if(open_filter_state == DSM_OPEN_FILTER_ACQUISITION_ENABLED)
    {
        if(b_enable_subtable == TRUE)
        {
            dsmcc_req_type = DSM_SUBTABLE_ASSOCIATION_REQUEST;
        }
        else
        {
            dsmcc_req_type = DSM_SUBTABLE_DISASSOCIATION_REQUEST;
        }
    }
    else
    {
        dsmcc_req_type = DSM_INDIVIDUAL_SUBTABLE_REQUEST;
    }

    return dsmcc_req_type;
}


/****************************************************************************
 *
 *  Function Name : MCMDiscardNotRequiredModule
 *  Description   : Discard any of the subtable and the corresponding module when 
 *                  we reach insufficient subtable for application requested module.
 *
 *  Input Params  : USHORT es_pid, USHORT mod_id, UBYTE dsmcc_msg_type, ULONG module_size, USHORT block_size
 *                  
 *  Output Params : 
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
STATUS MCMDiscardNotRequiredModule(USHORT es_pid, USHORT identity, UBYTE dsmcc_msg_type, ULONG module_size, USHORT block_size)
{   
    USHORT cache_index = 0;
    STATUS status = OK;

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMDiscardNotRequiredModule", "entered with es_pid: %lu, mod_id: %lu, module_size: %lu block_size: %lu",
                 es_pid, dsmcc_msg_type, module_size, block_size));
   
    /*Discard any of the subtable and the corresponding module when we reach insufficient subtable for application requested module*/
    if(OK == MCMDiscardOldModuleFromCache(module_size, 0, TRUE))
    {
        switch(dsmcc_msg_type)
        {
            case DOWNLOAD_CONTROL_MSG:
            {
                if(MCMFindCachedDii(identity, es_pid, &cache_index) == OK)
                {
                    /*Add the subtable for DII*/
                    (void)MCMExtractDii(es_pid, identity, DSM_SI_TIMEOUT, FALSE, pf_mcm_data->dii_cache[cache_index].carousel_id, cache_index, DSM_SUBTABLE_ASSOCIATION_REQUEST);
                }
                else
                {
                    status = NOT_OK;
                }
            }
            break;

            case DOWNLOAD_DATA_BLOCK_MSG:
            {
                if(MCMFindCachedModuleByEsPid(identity, es_pid, &cache_index) == OK)
                {
                    /*Add the subtable for Module*/
                    (void)MCMExtractModule(es_pid, identity, DSM_SI_TIMEOUT, FALSE, module_size, block_size, cache_index, DSM_SUBTABLE_ASSOCIATION_REQUEST);
                }
                else
                {
                    status = NOT_OK;
                }
            }
            break;
        }
    }
    else
    {
        status = NOT_OK;
    }

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMDiscardNotRequiredModule", "exit with status: %lu es_pid: %lu, mod_id: %lu, module_size: %lu block_size: %lu discarded cache_index: %lu",
                 status, es_pid, dsmcc_msg_type, module_size, block_size, cache_index));

    return status;
}


/*******************************************************************************
 *
 *  Function Name : MCMAllocMemForDiiCache
 *  Description   : To allocate the memory for DII cache
 *                  
 *  Parameters    : ULONG no_of_mcm_cache
 *  Changes       : None
 *  Returns       : STATUS
 *    
 ******************************************************************************/
STATUS MCMAllocMemForDiiCache(ULONG no_of_dii_cache)
{
    STATUS status = ERROR;

#ifdef CORE_DSMCC_OPEN_FILTER
    DII_MESSAGE_CACHE *p_dii_cache_ptr = NULL;
    ULONG size = ((pf_mcm_data->dii_cache_count + no_of_dii_cache) * sizeof(DII_MESSAGE_CACHE));
    
    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMAllocMemForDiiCache", "entry with no_of_dii_cache request %lu and existing DII cache count %lu",
                 no_of_dii_cache, pf_mcm_data->dii_cache_count));
    
    /* Allocate the memory for size of new request */
    p_dii_cache_ptr = (DII_MESSAGE_CACHE*)PseudoMalloc(size);
    
    if(NULL != p_dii_cache_ptr)
    {
        memset(p_dii_cache_ptr, 0, size);

        /* Copy the existing dii cache deatils to new allocated CMM memory */
        if(NULL != pf_mcm_data->dii_cache)
        {
            (void)memcpy((void*)p_dii_cache_ptr,
                         (void*)pf_mcm_data->dii_cache,
                         (pf_mcm_data->dii_cache_count * sizeof(DII_MESSAGE_CACHE)));

            /* Flush the existing dii cache memory */
            PseudoFree((void*)pf_mcm_data->dii_cache);
        }
        
        status = OK;

        pf_mcm_data->dii_cache        = p_dii_cache_ptr;
        pf_mcm_data->dii_cache_count += no_of_dii_cache;
    }
    
    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMAllocMemForDiiCache", "exit with status %lu and DII cache count %lu",
                 status, pf_mcm_data->dii_cache_count));
#endif /* CORE_DSMCC_OPEN_FILTER */

    return status;
}


/*******************************************************************************
 *
 *  Function Name : MCMAllocMemForModCache
 *  Description   : To allocate the memory for Module cache
 *                  
 *  Parameters    : ULONG no_of_mcm_cache
 *  Changes       : None
 *  Returns       : STATUS
 *    
 ******************************************************************************/
STATUS MCMAllocMemForModCache(ULONG no_of_mcm_cache)
{
    STATUS status = ERROR;

#ifdef CORE_DSMCC_OPEN_FILTER
    MOD_MESSAGE_CACHE *p_mod_cache_ptr = NULL;
    ULONG size = ((pf_mcm_data->mcm_cache_count + no_of_mcm_cache) * sizeof(MOD_MESSAGE_CACHE));
    
    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMAllocMemForModCache", "entry with no_of_mcm_cache request %lu and existing Module cache count %lu",
                 no_of_mcm_cache, pf_mcm_data->mcm_cache_count));
    
    /* Allocate the memory for size of new request */
    p_mod_cache_ptr = (MOD_MESSAGE_CACHE*)PseudoMalloc(size);
    
    if(NULL != p_mod_cache_ptr)
    {
        memset(p_mod_cache_ptr, 0, size);

        /* Copy the existing module cache deatils to new allocated CMM memory */
        if(NULL != pf_mcm_data->mod_cache)
        {
            (void)memcpy((void*)p_mod_cache_ptr,
                         (void*)pf_mcm_data->mod_cache,
                         (pf_mcm_data->mcm_cache_count * sizeof(MOD_MESSAGE_CACHE)));

            /* Flush the existing module cache memory */
            PseudoFree((void*)pf_mcm_data->mod_cache);
        }

        pf_mcm_data->mod_cache        = p_mod_cache_ptr;
        pf_mcm_data->mcm_cache_count += no_of_mcm_cache;
        
        status = OK;
    }

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMAllocMemForModCache", "exit with status %lu and Module cache count %lu",
                 status, pf_mcm_data->mcm_cache_count));
#endif /* CORE_DSMCC_OPEN_FILTER */

    return status;
}


/*******************************************************************************
*
*  Function Name : MCMOpenFilterModAcquired
*  Description   : Add the DSMCC module request in MCM cache
*                  
*  Parameters    : mod_id      - Module id value
*                  es_pid      - ID of packet where mod resides
*
*  Changes       : 
*  Returns       : STATUS
*    
******************************************************************************/
STATUS MCMOpenFilterModAcquired(USHORT es_pid, USHORT mod_id)
{
    STATUS status = NOT_OK;

#ifdef CORE_DSMCC_OPEN_FILTER
    /* Whenever new module acquired notification receives in DSMCC task 
     * then it will make the internal request for all the binding if the 
     * acquired object kind is directory 
     */
    status = MCMProcessOpenFilterModuleAcquired(es_pid, mod_id);
#endif /* CORE_DSMCC_OPEN_FILTER */

    return(status);
}


/****************************************************************************
 *
 *  Function Name : MCMOpenFilterDiiAcquired
 *  Description   : Process DII, get details of all OBJ and check if module is already 
 *                  added in MCM cache and module momory is not allocated, then allocate 
 *                  the memory for mod_size received in DII.
 *
 *  Input Params  : dii_pid
 *                  dii_tide
 *  Output Params : 
 *  Changes       : 
 *  Returns       : OK, ERROR
 *    
 ******************************************************************************/
static void MCMOpenFilterDiiAcquired(USHORT dii_pid, USHORT dii_tid_ext, ULONG carousel_id)
{
#ifdef CORE_DSMCC_OPEN_FILTER
    UBYTE *section = NULL;
    ULONG bits_processed = 0;
    ULONG local_bits_processed = 0;
    USHORT compatibility_length = 0;
    ULONG mod_timeout = 0;
    ULONG mod_size = 0;
    USHORT mod_count = 0;
    USHORT mod_id = 0;
    USHORT mod_pid = 0;
    USHORT mcm_cached_mod_id = 0;
    UBYTE mod_version = 0;
    USHORT mod_assoc_tag = 0;
    USHORT mcm_cache_array_idx = 0;
    USHORT mod_block_size = 0;
    DSMCC_SEC_HDR dsm_sec_hdr = { 0 };
    STATUS status = DSM_FAILED_TO_ACCESS_DATA;
    
    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMOpenFilterDiiAcquired", "entered with dii_pid: %lu, dii_tid_ext: %lu carousel_id: %lu",
                dii_pid, dii_tid_ext, carousel_id));
    
    /*Get the DII section from section memory*/
    if(SIENQGetDiiSection(dii_pid, dii_tid_ext, &section, DSM_SI_TIMEOUT) == OK)
    {
        /*Extract section information*/
        ProcessSectionHeader(section,
                             &bits_processed,
                             &dsm_sec_hdr);

        SkipDsmccMsgHeader(section,
                           &bits_processed);

        bits_processed  += BITS_DOWNLOAD_ID;

        /*Retrieve the block size of the module linked in DII*/
        mod_block_size = ULRetrieveShortFromSection(section, &bits_processed);
        
        bits_processed  += BITS_WINDOW_SIZE
                        +  BITS_ACK_PERIOD
                        +  BITS_CODE_DOWNLOAD_WINDOW
                        +  BITS_CODE_DOWNLOAD_SCENARIO;

        compatibility_length = ULRetrieveShortFromSection(section, &bits_processed);
        bits_processed += compatibility_length * BITS_IN_BYTE;
        mod_count =  ULRetrieveShortFromSection(section, &bits_processed);

        /* Whenever new DII acquired notification receives in DSMCC task 
         * then it will check whether we made the all module request for the module 
         * which is linked in the acquired DII by checking the subtable_request flag, 
         * if it is TRUE subtable request was done with all the information (mod_size, mod_block_size and etc), 
         * otherwise subtable request was not done due to corresponding DII was not received, 
         * but module was added in MCM cache. Similarlly, it will be added in MCM wait queue.
         */
        while(status != DSM_INSUFFICIENT_MEMORY)
        {
            status = DSM_MODULE_NOT_FOUND;
            local_bits_processed = bits_processed;

            if(MCMFindModuleAwaitingSizeInCache(carousel_id, &mcm_cached_mod_id, &mcm_cache_array_idx) == OK)
            {
                status = SIENQFindModuleFromDii(section,
                                                mod_count,
                                                mcm_cached_mod_id,
                                                &bits_processed,
                                                &mod_assoc_tag,
                                                &mod_timeout,
                                                &mod_size,
                                                &mod_version);

                if((status == OK) &&                    
                    /*Extract PID for module's association tag from PMT mappings*/
                   (NAVGetPidFromPmt(mod_assoc_tag, &mod_pid) == OK))
                {
                    /*Add the module in subtable*/
                    status = MCMAddSubtableForModule(mod_pid, 
                                                     mod_id, 
                                                     mod_timeout, 
                                                     mod_version, 
                                                     dii_tid_ext, 
                                                     mod_size, 
                                                     carousel_id, 
                                                     mod_block_size);
                }
            }
            else if(MCMFindModuleAwaitingSizeInWaitQueue(carousel_id, &mcm_cached_mod_id, &mcm_cache_array_idx) == OK)
            {
                status = MCMFillModuleInfoInWaitQueue(mod_pid, 
                                                      mod_id, 
                                                      mod_timeout, 
                                                      mod_version, 
                                                      dii_tid_ext, 
                                                      mod_size, 
                                                      carousel_id, 
                                                      mod_block_size,
                                                      FALSE);
            }
            else
            {
                break;
            }

            bits_processed = local_bits_processed;
        }
    }

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMOpenFilterDiiAcquired", "exit with dii_pid: %lu, dii_tid_ext: %lu carousel_id: %lu",
                dii_pid, dii_tid_ext, carousel_id));
#endif /* CORE_DSMCC_OPEN_FILTER */
}


/*******************************************************************************
 *
 *  Function Name : MCMDSMCCAcquireMsg
 *  Description   : Send a message to DBM task (from DSM task) to enable
 *                  DSMCC tables.
 *
 *  Parameters    : USHORT es_pid, UBYTE dsmcc_msg_type, USHORT identity,
 *                  USHORT timeout, BOOLEAN update, ULONG mod_size, USHORT block_size
 *                  DSM_TABLE_REQ_TYPE dsmcc_req_type
 *
 *  Changes       : None.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS MCMDSMCCAcquireMsg(USHORT es_pid,
                          UBYTE dsmcc_msg_type,
                          USHORT identity,
                          USHORT timeout,
                          BOOLEAN update,
                          ULONG mod_size,
                          USHORT block_size,
                          DSM_TABLE_REQ_TYPE dsmcc_req_type)
{
    STATUS status;
    STATUS dsmcc_status = MAX_DSMCC_ENABLED;
    UBYTE dsmcc_object_timer_count;
    BOOLEAN is_search_index_for_memory = TRUE;

    /*While loop was introduced to make the request once again by flushing the unwanted DII or DDB 
      when subtable unavailable condition reaches. When subtable unavailable condition meets dsmcc 
      module will get the return code as MAX_DSMCC_ENABLED */
    while(dsmcc_status == MAX_DSMCC_ENABLED)
    {
        dsmcc_status = DSMCCEnableMsg(es_pid,
                                     dsmcc_msg_type,
                                     identity,
                                     timeout,
                                     update,
                                     mod_size,
                                     block_size,
                                     dsmcc_req_type);
                                 
        if(dsmcc_status == ERROR)
        {
            break;
        }
        
        if(GetOpenFilterState(dsmcc_msg_type) == DSM_OPEN_FILTER_ACQUISITION_ENABLED)
        {            
            if(dsmcc_status != MAX_DSMCC_ENABLED)
            {
                if(((dsmcc_msg_type == DOWNLOAD_DATA_BLOCK_MSG) && 
                    ((status = MCMFindApplRequestedModuleInCache(es_pid, identity)) == OK)) ||
                    ((dsmcc_msg_type == DOWNLOAD_INFO_INDICATION_MSG) && 
                    ((status = MCMFindApplRequestedDiiInCache(es_pid, identity)) == OK)))
                {
                    dsmcc_object_timer_count = GetDsmccObjectTimerCount();
                    
                    if(dsmcc_object_timer_count < DSMCC_OBJECT_TIMER_LIMIT)
                    {
                        if(OK == MCMSetDsmccObjectTimer(es_pid, dsmcc_msg_type, identity, timeout))
                        {
                            ++dsmcc_object_timer_count;
                            SetDsmccObjectTimerCount(dsmcc_object_timer_count);
                        }
                    }
                }
                break;
            }

            /*To find the given module is application requested module or not*/
            if(((dsmcc_msg_type == DOWNLOAD_INFO_INDICATION_MSG) || 
               ((dsmcc_msg_type == DOWNLOAD_DATA_BLOCK_MSG) && 
                ((status = MCMFindApplRequestedModuleInCache(es_pid, identity)) == OK))) &&
                (is_search_index_for_memory == TRUE))
            {
                is_search_index_for_memory = FALSE;
                
                /*Discard any of the module*/
                status = MCMDiscardNotRequiredModule(es_pid, 
                                                     identity, 
                                                     dsmcc_msg_type, 
                                                     mod_size, 
                                                     block_size);
            }
            else
            {
                status = NOT_OK;
            }
        }
        else
        {
            status = NOT_OK;
        }

        if(OK != status)
        {
            break;
        }
    }
    
    return(dsmcc_status);
}


#if 0
/*******************************************************************************
 *
 *  Function Name : MCMDiscardOpenFilterDataMessage
 *  Description   : Deschedule open filter DSMCC
 *                  
 *  Parameters    : dsmcc_pid
 *  Changes       : 
 *  Returns       : STATUS
 *    
 ******************************************************************************/
void MCMDiscardOpenFilterDSMCC(USHORT dsmcc_pid)
{
#ifdef CORE_DSMCC_OPEN_FILTER
    /* Discard the open filter for DSI and DII */
    MCMDiscardOpenFilterControlMessage(dsmcc_pid);
    
    /* Discard the open filter for DDB */
    MCMDiscardOpenFilterDataMessage(dsmcc_pid);
#endif /* CORE_DSMCC_OPEN_FILTER */
}
#endif /* #if 0 */


#ifdef CORE_DSMCC_OPEN_FILTER
/*******************************************************************************
*
*  Function Name : MCMCreateOpenFilterControlMessage
*  Description   : Open filter Request for DSMCC DSI/DII
*                  
*  Parameters    : dsmcc_pid
*  Changes       : 
*  Returns       : STATUS (ERROR or DSM_OPEN_FILTER_ACQUISITION_ENABLED)
*    
******************************************************************************/
static STATUS MCMCreateOpenFilterControlMessage(USHORT dsmcc_pid)
{
    STATUS get_dsi_status = OK;

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMCreateOpenFilterControlMessage", "entered with dsmcc_pid: %lu, table_id: 0x3B",
                dsmcc_pid));

    /*****Schedule DSI(s) and DII(s)********/
    /*Enable DSI/DII open filter acquisition*/
    if(MCMDSMCCAcquireMsg(dsmcc_pid,
                          DOWNLOAD_SERVER_INITIATE_MSG,
                          DSI_TABLE_ID_EXT_0,
                          (USHORT)DSM_OPEN_FILTER_SI_INFINITE_TIMEOUT,
                          FALSE,
                          DSM_DSI_DII_DEFAULT_SIZE,
                          DSM_DDB_BLOCK_SIZE,
                          DSM_OPEN_FILTER_REQUEST) != OK)
    {
        /*Failed to schedule acq of DSI*/
        get_dsi_status = NOT_OK;
        DSMError(DSM_RECOVERABLE_ERROR | MCM_DSI_SCHED_ACQ_FAILURE);
    }

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMCreateOpenFilterControlMessage", "exit with get_dsi_status: 0x%X for es_pid: %lu",
                 get_dsi_status, dsmcc_pid));

    return (get_dsi_status);
}


/*******************************************************************************
*
*  Function Name : MCMCreateOpenFilterDataMessage
*  Description   : Open filter Request for DSMCC DDB
*                  
*  Parameters    : dsmcc_pid
*  Changes       : 
*  Returns       : STATUS (ERROR or DSM_OPEN_FILTER_ACQUISITION_ENABLED)
*    
******************************************************************************/
static STATUS MCMCreateOpenFilterDataMessage(USHORT dsmcc_pid)
{
    STATUS get_dsi_status = OK;

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMCreateOpenFilterDataMessage", "entered with dsmcc_pid: %lu, table_id: 0x3C",
                dsmcc_pid));

    /*****Schedule DDB(s)********/
    /*Enable DDB Open filter acquisition*/
    if(MCMDSMCCAcquireMsg(dsmcc_pid,
                          DOWNLOAD_DATA_BLOCK_MSG,
                          DSI_TABLE_ID_EXT_0,
                          (USHORT)DSM_OPEN_FILTER_SI_INFINITE_TIMEOUT,
                          FALSE,
                          DSM_DSI_DII_DEFAULT_SIZE,
                          DSM_DDB_BLOCK_SIZE,
                          DSM_OPEN_FILTER_REQUEST) != OK)
    {
        get_dsi_status  = NOT_OK;
    }

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMCreateOpenFilterDataMessage", "exit with get_dsi_status: 0x%X for es_pid: %lu, dsi_tid_ext: %lu, timeout: %lu",
                 get_dsi_status, dsmcc_pid));

    return (get_dsi_status);
}


/*******************************************************************************
 *
 *  Function Name : MCMDiscardOpenFilterDataMessage
 *  Description   : Deschedule open filter created for DSMCC Control MSG
 *                  
 *  Parameters    : dsmcc_pid
 *  Changes       : 
 *  Returns       : STATUS
 *    
 ******************************************************************************/
void MCMDiscardOpenFilterControlMessage(USHORT dsmcc_pid)
{
    STATUS get_dsi_status = NOT_OK;
    
    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMDiscardOpenFilterControlMessage", "entered with dsmcc_pid: %lu, table_id: 0x3B",
                dsmcc_pid));

    /*****DeSchedule DSI(s) and DII(s)********/
    /*Disable DSI & DII Open filter acquisition*/
    if(DSMCCDisableMsg(dsmcc_pid,
                       DOWNLOAD_SERVER_INITIATE_MSG,
                       DSI_TABLE_ID_EXT_0,
                       DSM_OPEN_FILTER_REQUEST) == OK)
    {
        get_dsi_status  = OK;
    }

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMDiscardOpenFilterControlMessage", "exit with get_dsi_status: 0x%X for dsmcc_pid: %lu, table_id: 0x3C",
                 get_dsi_status, dsmcc_pid));
}


/*******************************************************************************
 *
 *  Function Name : MCMDiscardOpenFilterDataMessage
 *  Description   : Deschedule open filter created for DSMCC Data MSG
 *                  
 *  Parameters    : dsmcc_pid
 *  Changes       : 
 *  Returns       : STATUS
 *    
 ******************************************************************************/
void MCMDiscardOpenFilterDataMessage(USHORT dsmcc_pid)
{
    STATUS get_dsi_status = NOT_OK;

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMDiscardOpenFilterDataMessage", "entered with dsmcc_pid: %lu, table_id: 0x3C",
                dsmcc_pid));

    /*****DeSchedule DDB(s)********/
    /*Disable DDB Open filter acquisition*/
    if(DSMCCDisableMsg(dsmcc_pid,
                       DOWNLOAD_DATA_BLOCK_MSG,
                       DSI_TABLE_ID_EXT_0,
                       DSM_OPEN_FILTER_REQUEST) == OK)
    {
        get_dsi_status  = OK;
    }

    MCMDiscardAllModuleTimers();

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMDiscardOpenFilterDataMessage", "exit with get_dsi_status: 0x%X for dsmcc_pid: %lu, table_id: 0x3C",
                 get_dsi_status, dsmcc_pid));
}


/****************************************************************************
 *
 *  Function Name : MCMFlushCMIMemory
 *  Description   : Flush the allocated CMI Memory.
 *
 *  Input Params  : UBYTE **buffer_tag, UBYTE **buffer
 *                  
 *  Output Params : 
 *  Changes       : UBYTE **buffer_tag, UBYTE **buffer
 *  Returns       : STATUS
 *    
 ******************************************************************************/
STATUS MCMFlushCMIMemory(UBYTE **buffer_tag, UBYTE **buffer)
{
    STATUS status = OK;
    
    if(NULL != *buffer)
    {
        /*unlock the already locked CMI memory*/
        if(CMIMemoryUnlock((void*)(*buffer_tag)) != OK)
        {
            DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMFlushCMIMemory", "Unable to unlock the CMI locked memory"));
            status = ERROR;
        }
    }
    
    if(NULL != *buffer_tag)
    {
        /*release the allocated CMI memory*/
        if(CMIMemoryRelease((void**)buffer_tag) != OK)
        {
            DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMFlushCMIMemory", "Unable to release the CMI locked memory"));
            status = ERROR;
        }
    }

    return status;
}


/****************************************************************************
 *
 *  Function Name : MCMSetDsmccObjectTimer
 *  Description   : Create the Object timer for module to notify module 
 *                  unavailability.
 *
 *  Input Params  : USHORT es_pid, UBYTE dsmcc_msg_type, USHORT identity, ULONG timeout
 *                  
 *  Output Params : 
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
STATUS MCMSetDsmccObjectTimer(USHORT es_pid, UBYTE dsmcc_msg_type, USHORT identity, ULONG timeout)
{
    UBYTE taskId = OSGetTaskID();
    USHORT cache_index = 0;
    STATUS status = NOT_OK;

    if(dsmcc_msg_type == DOWNLOAD_DATA_BLOCK_MSG)
    {
        if(OK == MCMFindCachedModuleByEsPid(identity, es_pid, &cache_index))
        {
            /* If the timer is set, clear the timer */
            MCMClearObjectTimer(&pf_mcm_data->mod_cache[cache_index].timer_id);

            (void)TimerSetTimerEx(&(pf_mcm_data->mod_cache[cache_index].timer_id), (timeout * 2), DSM_EV_QUEUE, taskId, taskId, DSM_EV_DSMCC_OBJECT_TIMER_EXPIRED);

            DSMCC_TRACE((CORE_SEVERITY_NONE,INS_FILE_LINE, "SetDsmccModuleTimer","Setting timer %d\n",
                        pf_mcm_data->mod_cache[cache_index].timer_id));

            status = OK;
        }
    }
    else if (dsmcc_msg_type == DOWNLOAD_INFO_INDICATION_MSG)
    {
        if(OK == MCMFindCachedDii(identity, es_pid, &cache_index))
        {
             /* If the timer is set, clear the timer */
             MCMClearObjectTimer(&pf_mcm_data->dii_cache[cache_index].timer_id);

            (void)TimerSetTimerEx(&(pf_mcm_data->dii_cache[cache_index].timer_id), (timeout * 2), DSM_EV_QUEUE, taskId, taskId, DSM_EV_DSMCC_OBJECT_TIMER_EXPIRED);

            DSMCC_TRACE((CORE_SEVERITY_NONE,INS_FILE_LINE, "SetDsmccModuleTimer","Setting timer %d\n",
                        pf_mcm_data->dii_cache[cache_index].timer_id));

            status = OK;
        }
    }

    return status;
}


/****************************************************************************
 *
 *  Function Name : MCMSRGObjectAcqTimerExpired
 *  Description   : This function tells the object timer was expired for the module.
 *
 *  Input Params  : ULONG timer_id
 *                  
 *  Output Params : 
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
void MCMSRGObjectAcqTimerExpired(ULONG timer_id)
{
    USHORT cache_index;

    if(OK == MCMFindCachedModuleBySRGTimerId(timer_id, &cache_index))
    {
        (void)MCMOpenFilterModAcquired(pf_mcm_data->mod_cache[cache_index].pid, pf_mcm_data->mod_cache[cache_index].tid_ext);

        pf_mcm_data->mod_cache[cache_index].srg_timer_id = INVALID_TIMER_ID;
    }
}


/****************************************************************************
 *
 *  Function Name : MCMObjectTimerExpired
 *  Description   : This function tells the object timer was expired for the module.
 *
 *  Input Params  : ULONG timer_id
 *                  
 *  Output Params : 
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
void MCMObjectTimerExpired(ULONG timer_id)
{
    USHORT cache_index;
    DSM_PL_DSMCC_TIMEOUT_MSG payload = { 0 };
    UBYTE taskId = OSGetTaskID();
    UBYTE dsmcc_object_timer_count;
    UBYTE dsmcc_msg_type = 0;
    USHORT es_pid = 0;
    USHORT identity = 0;
    STATUS status = OK;
    
    DSMCC_TRACE((CORE_SEVERITY_NONE,INS_FILE_LINE,
                "MCMObjectTimerExpired","timer_id %d\n", timer_id));

    if(OK == MCMFindCachedModuleByTimerId(timer_id, &cache_index))
    {
        dsmcc_msg_type  = DOWNLOAD_DATA_BLOCK_MSG;
        es_pid          = pf_mcm_data->mod_cache[cache_index].pid;
        identity        = pf_mcm_data->mod_cache[cache_index].tid_ext;
        pf_mcm_data->mod_cache[cache_index].timer_id = INVALID_TIMER_ID;
        
    }
    else if(OK == MCMFindCachedDiiByTimerId(timer_id, &cache_index))
    {
        dsmcc_msg_type  = DOWNLOAD_INFO_INDICATION_MSG;
        es_pid          = pf_mcm_data->dii_cache[cache_index].pid;
        identity        = pf_mcm_data->dii_cache[cache_index].tid_ext;
        pf_mcm_data->dii_cache[cache_index].timer_id = INVALID_TIMER_ID;
    }
    else
    {
        status = NOT_OK;
    }

    if(status == OK)
    {
        dsmcc_object_timer_count = GetDsmccObjectTimerCount();
        
        if(dsmcc_object_timer_count != 0)
        {
            --dsmcc_object_timer_count;
            
            SetDsmccObjectTimerCount(dsmcc_object_timer_count);
        }

        payload.dsmcc_msg_type = dsmcc_msg_type;
        payload.es_pid         = es_pid;
        payload.identity       = identity;
        
        OSQEasyPost(&payload,
                    sizeof(DSM_PL_NEW_DSMCC_MSG),
                    DSM_EV_QUEUE,
                    taskId,
                    taskId,
                    DSM_EV_DSMCC_TIMEOUT_MSG);
    }
}


/****************************************************************************
 *
 *  Function Name : MCMEnableOpenFilterControlMessage
 *  Description   : This function Enable the open filter for 0x3B
 *
 *  Input Params  : USHORT es_pid
 *                  
 *  Output Params : 
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
static void MCMEnableOpenFilterControlMessage(USHORT es_pid)
{
    STATUS intern_status = DSM_OPEN_FILTER_ACQUISITION_DISABLED;
    USHORT cache_index;

    if(GetOpenFilterState(DOWNLOAD_CONTROL_MSG) == DSM_OPEN_FILTER_ACQUISITION_DISABLED)
    {
        MCMDiscardAllDsi((UBYTE)FALSE);
        
        /*Deschedule all the filters reserved for DII's when open filter is disabled*/
        MCMDiscardAllDii((UBYTE)FALSE);
        
        if(OK != MCMCreateOpenFilterControlMessage(es_pid))
        {
            /*****Clear out old DSI(s) on this PID if existent ******/
            if(MCMFindCachedDsi(DSI_TABLE_ID_EXT_0, es_pid, &cache_index) == MSG_ALREADY_IN_CACHE)
            {
                /*Clear cache of present version of this DSI (it could have incorrect carousel ID)*/
                intern_status = TRUE;
            }
            else if(MCMFindCachedDsi(DSI_TABLE_ID_EXT_1, es_pid, &cache_index) == MSG_ALREADY_IN_CACHE)
            {
                /*Clear cache of present version of this DSI (it could have incorrect carousel ID)*/
                intern_status = TRUE;
            }

            if(intern_status == TRUE)
            {
                (void)MCMDSMCCAcquireMsg(es_pid,
                                         DOWNLOAD_SERVER_INITIATE_MSG,
                                         pf_mcm_data->dsi_desc[cache_index].tid_ext,
                                         (USHORT)DSM_SI_TIMEOUT,
                                         FALSE,
                                         DSM_DSI_DII_DEFAULT_SIZE,
                                         DSM_DDB_BLOCK_SIZE,
                                         DSM_SUBTABLE_SCHEDULE_REQUEST);
            }
        }
        else
        {
            UpdateOpenFilterState(DOWNLOAD_CONTROL_MSG, DSM_OPEN_FILTER_ACQUISITION_ENABLED);
        }
    }
}


/****************************************************************************
 *
 *  Function Name : MCMEnableOpenFilterDataMessage
 *  Description   : This function Enable the open filter for 0x3C
 *
 *  Input Params  : USHORT es_pid
 *                  
 *  Output Params : 
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
static void MCMEnableOpenFilterDataMessage(USHORT es_pid)
{
    if((MCMCheckOpenFilterToBeDone() == TRUE) &&
       (GetOpenFilterState(DOWNLOAD_DATA_BLOCK_MSG) == DSM_OPEN_FILTER_ACQUISITION_DISABLED))
    {
        /*Deschedule all the filters reserved for modules when open filter is disabled*/
        MCMDiscardAllModule((UBYTE)FALSE);
    
        if(OK == MCMCreateOpenFilterDataMessage(es_pid))
        {
            UpdateOpenFilterState(DOWNLOAD_DATA_BLOCK_MSG, DSM_OPEN_FILTER_ACQUISITION_ENABLED);
        }
    }
}

/****************************************************************************
 *
 *  Function Name : MCMDisableOpenFilterDataMessage
 *  Description   : This function Disable the open filter for 0x3C
 *
 *  Input Params  : USHORT es_pid
 *                  
 *  Output Params : 
 *  Changes       : 
 *  Returns       : void
 *    
 ******************************************************************************/
void MCMDisableOpenFilterDataMessage(USHORT es_pid)
{
    USHORT indx = 0;
    
    if(GetOpenFilterState(DOWNLOAD_DATA_BLOCK_MSG) == DSM_OPEN_FILTER_ACQUISITION_ENABLED)
    {
        MCMDiscardOpenFilterDataMessage(es_pid);

        UpdateOpenFilterState(DOWNLOAD_DATA_BLOCK_MSG, DSM_OPEN_FILTER_ACQUISITION_DISABLED);
        
        for(indx = 0; indx < MCM_MAX_CACHE_MODULES; indx++)
        {
            /*If this module is not in cache yet or is not upto date*/
            if(pf_mcm_data->mod_cache[indx].arrival_state == MCM_AWAITING_MESSAGE_ARRIVAL)
            {
                (void)MCMDSMCCAcquireMsg(es_pid,
                                         DOWNLOAD_DATA_BLOCK_MSG,
                                         pf_mcm_data->mod_cache[indx].tid_ext,
                                         (USHORT)pf_mcm_data->mod_cache[indx].timeout,
                                         FALSE,
                                         pf_mcm_data->mod_cache[indx].size,
                                         pf_mcm_data->mod_cache[indx].block_size,
                                         DSM_SUBTABLE_SCHEDULE_REQUEST);
            }
        }
    }
}


/*******************************************************************************
*
*  Function Name : GetDsmccObjectTimerCount
*  Description   : To get the DSMCC Object Timer Count
*                  
*  Parameters    : void
*  Changes       : 
*  Returns       : UBYTE
*    
******************************************************************************/
UBYTE GetDsmccObjectTimerCount(void)
{
    return(f_dsmcc_object_timer_count);
}


/*******************************************************************************
*
*  Function Name : SetDsmccObjectTimerCount
*  Description   : To get the DSMCC Object Timer Count
*                  
*  Parameters    : dsmcc_object_timer_count
*  Changes       : 
*  Returns       : void
*    
******************************************************************************/
void SetDsmccObjectTimerCount(UBYTE dsmcc_object_timer_count)
{
    f_dsmcc_object_timer_count = dsmcc_object_timer_count;
}


/*******************************************************************************
*
*  Function Name : MCMClearObjectTimer
*  Description   : To Clear the Object Timer
*                  
*  Parameters    : *p_timer_id
*  Changes       : 
*  Returns       : void
*    
******************************************************************************/
void MCMClearObjectTimer(ULONG *p_timer_id)
{
    UBYTE taskId = OSGetTaskID();
    UBYTE dsmcc_object_timer_count;

    /* If the timer is set, clear the timer */
    if (*p_timer_id != INVALID_TIMER_ID)
    {
        (void)TimerClearTimerEx(taskId, *p_timer_id);

        DSMCC_TRACE((CORE_SEVERITY_NONE,INS_FILE_LINE, "MCMClearObjectTimer","Clearing timer %d\n",
                    *p_timer_id));

        *p_timer_id = INVALID_TIMER_ID;
        
        dsmcc_object_timer_count = GetDsmccObjectTimerCount();
    
        if(dsmcc_object_timer_count != 0)
        {
            --dsmcc_object_timer_count;
    
            SetDsmccObjectTimerCount(dsmcc_object_timer_count);
        }
    }
}

#endif /* CORE_DSMCC_OPEN_FILTER */



