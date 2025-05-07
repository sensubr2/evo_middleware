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

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "dsmevent.h"
#include "dsm_pu.h"
#include "dsm_nq.h"
#include "dsm_err.h"
#include "dsmccdbm.h"
#include "coredbg.h"

/* Intramodule includes */
#include "dsmmcm.h"
#include "dsmcmint.h"
#include "dsmtask.h"


static MCM_DATA *pf_mcm_data;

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
}

 /*******************************************************************************
 *
 *  Function Name : MCMAcquireDsi
 *  Description   : Request for DSMCC DSI
 *					
 *  Parameters    : dsi_tid_ext- DSI table id ext value (0, 1 or 0xFFFF)
 *                  es_pid		- ID of packet where DSI resides
 *                  timeout		- Acquisition timeout
 *                  carousel_id		- Carousel ID of this DSI
 *  Changes       : 
 *  Returns       : ACQUIRING_MSG_NOW or 'DSMCCEnableMsg' error code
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
    DSMCCDisableMsg(pf_mcm_data->dsi_desc[cache_index].pid, DOWNLOAD_SERVER_INITIATE_MSG, DSI_TABLE_ID_EXT_0);
    pf_mcm_data->dsi_desc[cache_index].arrival_state = MCM_UNUSED_CACHE_ELEMENT;
  }

  if(MCMFindCachedDsi(DSI_TABLE_ID_EXT_1, es_pid, &cache_index) == MSG_ALREADY_IN_CACHE)
  {
    /*Clear cache of present version of this DSI (it could have incorrect carousel ID)*/
    DSMCCDisableMsg(pf_mcm_data->dsi_desc[cache_index].pid, DOWNLOAD_SERVER_INITIATE_MSG, DSI_TABLE_ID_EXT_1);
    pf_mcm_data->dsi_desc[cache_index].arrival_state = MCM_UNUSED_CACHE_ELEMENT;
  }

  /*****Schedule New DSI(s)********/

  /*If unknown start DSI table ID*/
  if(dsi_tid_ext == DONT_CARE_TABLE_ID)
  {  
    /*Enable dual DSI acquisition*/
    
    if(MCMFindDsiCacheVacancy(&cache_index) == TRUE)
    {
      get_dsi_status = DSMCCEnableMsg( es_pid,
                                       DOWNLOAD_SERVER_INITIATE_MSG,
                                       DSI_TABLE_ID_EXT_0,
                                       (USHORT)timeout,
                                       FALSE );
      if(get_dsi_status == OK)
      {
        pf_mcm_data->dsi_desc[cache_index].pid = es_pid;
        pf_mcm_data->dsi_desc[cache_index].tid_ext = DSI_TABLE_ID_EXT_0;
        pf_mcm_data->dsi_desc[cache_index].arrival_state = MCM_AWAITING_MESSAGE_ARRIVAL;
        get_dsi_status = ACQUIRING_MSG_NOW;

        if(MCMFindDsiCacheVacancy(&cache_index) == TRUE)
        {
          if(DSMCCEnableMsg( es_pid,
                             DOWNLOAD_SERVER_INITIATE_MSG,
                             DSI_TABLE_ID_EXT_1,
                             (USHORT)timeout,
                             FALSE ) == OK)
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
      get_dsi_status = DSMCCEnableMsg( es_pid,
                                       DOWNLOAD_SERVER_INITIATE_MSG,
                                       dsi_tid_ext,
                                       (USHORT)timeout,
                                       FALSE );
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
 *                  es_pid		- ID of packet where DII resides
 *                  timeout		- Acquisition timeout
 *                  carousel_id		- Carousel ID of this DII
 *  Changes       : 
 *  Returns       : MSG_ALREADY_IN_CACHE, ACQUIRING_MSG_NOW, MSG_LOCK_FAILURE, 
 *					'DSMCCDisableMsg' error code or 'DSMCCEnableMsg' error code
 *    
 ******************************************************************************/
STATUS MCMAcquireDii(USHORT es_pid, USHORT dii_tid_ext, ULONG timeout, ULONG carousel_id)
{
  BOOLEAN vacancy_in_cache;
  STATUS get_dii_status;
  USHORT cache_index;
	
  DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMAcquireDii", "entered with es_pid: %lu, dii_tid_ext: %lu, timeout: %lu, carousel_id: %lu",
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
      if(pf_mcm_data->dii_cache[cache_index].arrival_state == MCM_AWAITING_MESSAGE_ARRIVAL )
      {
        get_dii_status = ACQUIRING_MSG_NOW;
      }
    }
    else /*We have a DII with correct PID and TIDE but it belongs to incorrect carousel*/
    {
      DSMError(DSM_RECOVERABLE_ERROR | MCM_INCORRECT_DII_CACHED);
    
      /*Discard the present DII*/    
      DSMCCDisableMsg(pf_mcm_data->dii_cache[cache_index].pid, 
                      DOWNLOAD_INFO_INDICATION_MSG,
                      pf_mcm_data->dii_cache[cache_index].tid_ext);
    
      pf_mcm_data->dii_cache[cache_index].arrival_state = MCM_UNUSED_CACHE_ELEMENT;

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
      /*Extract required DII from carousel and place in cache*/
      get_dii_status = MCMExtractDii(es_pid, dii_tid_ext, timeout, FALSE, carousel_id, cache_index );

    }
  }
  else/*DII already cached or still awaiting arrival*/
  {
    /*Increment this DIIs priority (re-use mod cache scoring method)*/
    MCMIncAccessCount(&(pf_mcm_data->dii_cache[cache_index].priority));
      
    /*Determine whether DII is present or if still awaiting its arrival*/
    if(pf_mcm_data->dii_cache[cache_index].arrival_state == MCM_AWAITING_MESSAGE_ARRIVAL )
    {
      get_dii_status = ACQUIRING_MSG_NOW;
    }
  }

  DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMAcquireDii", "exit with get_dii_status: 0x%X for es_pid: %lu, dii_tid_ext: %lu, timeout: %lu, carousel_id: %lu",
				get_dii_status, es_pid, dii_tid_ext, timeout, carousel_id));

  return(get_dii_status);
}


 /*******************************************************************************
 *
 *  Function Name : MCMAcquireModule
 *  Description   : Request for DSMCC module which is required now
 *					
 *  Parameters    : mod_id		- Module id value
 *                  es_pid		- ID of packet where mod resides
 *                  timeout		- Acquisition timeout
 *                  version   - Version of this module
 *                  dii_tid_ext- Table ID of DII describing this module
 *                  mod_size    - SIze of module (bytes)
 *                  carousel_id		- Carousel ID of this DII
 *
 *  Changes       : 
 *  Returns       : MSG_ALREADY_IN_CACHE, ACQUIRING_MSG_NOW, MSG_LOCK_FAILURE, 
 *					'DSMCCDisableMsg' error code or 'DSMCCEnableMsg' error code
 *    
 ******************************************************************************/
STATUS MCMAcquireModule(USHORT es_pid, USHORT mod_id, ULONG timeout, UBYTE version, USHORT dii_tid_ext, ULONG carousel_id, ULONG mod_size)
{
  BOOLEAN vacancy_in_cache = FALSE;
  STATUS get_mod_status;
  USHORT cache_index;
	
  DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMAcquireModule", "entered with es_pid: %lu, mod_id: %lu, timeout: %lu, version: %lu, dii_tid_ext: %lu, carousel_id: %lu, mod_size: %lu",
				es_pid, mod_id, timeout, version, dii_tid_ext, carousel_id, mod_size));

  /*Determine if requested module already in cache/ requested already*/
  get_mod_status = MCMFindCachedModule(mod_id, es_pid, &cache_index);

  /*If Mod already cached or still awaiting arrival*/
  if(get_mod_status != MSG_NOT_CACHED)
  {
    /*If cached module has correct carousel_id and the version is correct*/
    if((pf_mcm_data->mod_cache[cache_index].carousel_id == carousel_id)&&
       (pf_mcm_data->mod_cache[cache_index].version == version))
    {
      /*Determine whether module is present or if still awaiting its arrival*/
      if(pf_mcm_data->mod_cache[cache_index].arrival_state == MCM_AWAITING_MESSAGE_ARRIVAL )
      {
        get_mod_status = ACQUIRING_MSG_NOW;
      }
    }
    else /*We have a module with correct PID and TIDE but it belongs to incorrect carousel*/
    {
      DSMError(DSM_RECOVERABLE_ERROR | MCM_INCORRECT_MODULE_CACHED);
    
      /*Discard the present module*/    
      DSMCCDisableMsg(pf_mcm_data->mod_cache[cache_index].pid, 
                      DOWNLOAD_DATA_BLOCK_MSG,
                      pf_mcm_data->mod_cache[cache_index].tid_ext);
    
      pf_mcm_data->mod_cache[cache_index].arrival_state = MCM_UNUSED_CACHE_ELEMENT;

      /*Set status so that next block will acquire correct module*/
      get_mod_status = MSG_NOT_CACHED;
    }
  }

  /*If requested module not in cache/ requested already*/
  if(get_mod_status == MSG_NOT_CACHED)
  {
    while(vacancy_in_cache == FALSE)
    {
      /*Determine if vacancy and spare memory in cache to place requested module*/
      vacancy_in_cache = MCMFindModuleCacheVacancy(mod_size, &cache_index);
		
      if(vacancy_in_cache == FALSE)
      {
        /*Determine the lowest priority mod in cache and remove this from cache*/
        if(MCMFindLowestPriorityModule(&cache_index) == OK)
        {
          MCMDiscardOldModule(cache_index);
        }
        else /*Module cache locked up! */
        {
          /*Queue this request for a module acquisition. 
            Will service this when section memory frees up - */          
          get_mod_status = MCMQueueModuleAcqRequest( es_pid, 
                                                     mod_id, 
                                                     timeout, 
                                                     version, 
                                                     dii_tid_ext,
                                                     carousel_id,
                                                     mod_size);
          
          DSMError(DSM_RECOVERABLE_ERROR | MCM_MOD_LOCK_FAILURE);
          break;
        }
      }
    } /*end of while*/  
 
    /*If cache vacancy now (block above may provide vacancy)*/
    if(vacancy_in_cache == TRUE)
    {
      /*Extract required module from carousel and place in cache*/
      get_mod_status = MCMExtractModule(es_pid, mod_id, timeout, FALSE, mod_size, carousel_id, cache_index );

      if((get_mod_status == ACQUIRING_MSG_NOW)||
         (get_mod_status == MSG_ALREADY_IN_CACHE))
      {
        pf_mcm_data->mod_cache[cache_index].version = version;

        /*Store the table_id of the DII describing this module for updating purposes*/
        pf_mcm_data->mod_cache[cache_index].dii_tid_ext = dii_tid_ext;
      }
    }
  }

  DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMAcquireModule", "entered with get_mod_status: 0x%X for es_pid: %lu, mod_id: %lu, timeout: %lu, version: %lu, dii_tid_ext: %lu, carousel_id: %lu, mod_size: %lu",
				get_mod_status, es_pid, mod_id, timeout, version, dii_tid_ext, carousel_id, mod_size));

  return(get_mod_status);
}


/*******************************************************************************
 *
 *  Function Name : MCMClearAllCache
 *  Description   : Clears all module, DSI and DII caches
 *  Parameters    :  
 *  Changes       : 
 *  Returns       : 
 *    
 ******************************************************************************/
void MCMClearAllCache(void)
{
  USHORT indx;

  /*Clear out all DSI*/
  for(indx = 0; indx < MCM_MAX_CACHE_DSI ; indx++)
  {
    if(pf_mcm_data->dsi_desc[indx].arrival_state != MCM_UNUSED_CACHE_ELEMENT)
    {
      DSMCCDisableMsg(pf_mcm_data->dsi_desc[indx].pid, 
                      DOWNLOAD_SERVER_INITIATE_MSG, 
                      pf_mcm_data->dsi_desc[indx].tid_ext);
                      
      pf_mcm_data->dsi_desc[indx].arrival_state = MCM_UNUSED_CACHE_ELEMENT;
    }
  }

  /*Clear out all DII*/
  for(indx = 0; indx < MCM_MAX_CACHE_DII ; indx++)
  {
    if(pf_mcm_data->dii_cache[indx].arrival_state != MCM_UNUSED_CACHE_ELEMENT)
    {
      DSMCCDisableMsg(pf_mcm_data->dii_cache[indx].pid, 
                      DOWNLOAD_INFO_INDICATION_MSG, 
                      pf_mcm_data->dii_cache[indx].tid_ext);

      pf_mcm_data->dii_cache[indx].arrival_state = MCM_UNUSED_CACHE_ELEMENT;
    }
  }

  /*Clear out module acquisition queue*/
  for(indx = 0; indx < MCM_MAX_MOD_ACQ_QUEUE; indx++)
  {
    if(pf_mcm_data->mod_acq_queue[indx].state != MCM_QUEUE_ENTRY_UNUSED)
    {
      pf_mcm_data->mod_acq_queue[indx].state = MCM_QUEUE_ENTRY_UNUSED;
    }
  }

  /*Clear out all modules*/
  for(indx = 0; indx < MCM_MAX_CACHE_MODULES ; indx++)
  {
    if(pf_mcm_data->mod_cache[indx].arrival_state != MCM_UNUSED_CACHE_ELEMENT)
    {
      /*Discard the module*/
      DSMCCDisableMsg(pf_mcm_data->mod_cache[indx].pid, 
                      DOWNLOAD_DATA_BLOCK_MSG, 
                      pf_mcm_data->mod_cache[indx].tid_ext);
 
      pf_mcm_data->mod_cache[indx].arrival_state = MCM_UNUSED_CACHE_ELEMENT;
    }
  }
}

/*******************************************************************************
 *
 *  Function Name : MCMClearAllDsiAndDii
 *  Description   : Clears all DSI, DII, modules that are pending for discard and
 *                  modules that are queued for acq. 
 *  Parameters    :  
 *  Changes       : 
 *  Returns       : 
 *    
 ******************************************************************************/
void MCMClearAllDsiAndDii(void)
{
  USHORT indx;
  
  /*Clear out all DSI*/
  for(indx = 0; indx < MCM_MAX_CACHE_DSI ; indx++)
  {
    if(pf_mcm_data->dsi_desc[indx].arrival_state != MCM_UNUSED_CACHE_ELEMENT)
    {
      DSMCCDisableMsg(pf_mcm_data->dsi_desc[indx].pid, 
                      DOWNLOAD_SERVER_INITIATE_MSG, 
                      pf_mcm_data->dsi_desc[indx].tid_ext);
                      
      pf_mcm_data->dsi_desc[indx].arrival_state = MCM_UNUSED_CACHE_ELEMENT;
    }
  }

  /*Clear out all DII*/
  for(indx = 0; indx < MCM_MAX_CACHE_DII ; indx++)
  {
    if(pf_mcm_data->dii_cache[indx].arrival_state != MCM_UNUSED_CACHE_ELEMENT)
    {
      DSMCCDisableMsg(pf_mcm_data->dii_cache[indx].pid, 
                      DOWNLOAD_INFO_INDICATION_MSG, 
                      pf_mcm_data->dii_cache[indx].tid_ext);

      pf_mcm_data->dii_cache[indx].arrival_state = MCM_UNUSED_CACHE_ELEMENT;
    }
  }

  /*Clear out module acquisition queue*/
  for(indx = 0; indx < MCM_MAX_MOD_ACQ_QUEUE; indx++)
  {
    if(pf_mcm_data->mod_acq_queue[indx].state != MCM_QUEUE_ENTRY_UNUSED)
    {
      pf_mcm_data->mod_acq_queue[indx].state = MCM_QUEUE_ENTRY_UNUSED;
    }
  }

  /*Clear out all modules that are not present or upto date*/
  for(indx = 0; indx < MCM_MAX_CACHE_MODULES ; indx++)
  {
    if(pf_mcm_data->mod_cache[indx].arrival_state != MCM_UNUSED_CACHE_ELEMENT)
    {
      /*If this module is not in cache yet or is not upto date*/
      if((pf_mcm_data->mod_cache[indx].arrival_state != MCM_MESSAGE_IN_CACHE)||
         (pf_mcm_data->mod_cache[indx].update_state != MCM_MSG_UP_TO_DATE))
      {      
        /*Discard the module*/
        DSMCCDisableMsg(pf_mcm_data->mod_cache[indx].pid, 
                        DOWNLOAD_DATA_BLOCK_MSG, 
                        pf_mcm_data->mod_cache[indx].tid_ext);
   
        pf_mcm_data->mod_cache[indx].arrival_state = MCM_UNUSED_CACHE_ELEMENT;
      }
    }
  }
}



/*******************************************************************************
 *
 *  Function Name : MCMCancelAllPendingModAcqs
 *  Description   : cancel the acq of all modules that have not yet arrived
 *  Parameters    : carousel_id 
 *  Changes       : 
 *  Returns       : 
 *    
 ******************************************************************************/
void MCMCancelAllPendingModAcqs(ULONG carousel_id)
{
  USHORT indx;

  for(indx = 0; indx < MCM_MAX_CACHE_MODULES ; indx++)
  {
    /*If this module is not in cache yet and belongs to the correct carousel*/
    if((pf_mcm_data->mod_cache[indx].arrival_state == MCM_AWAITING_MESSAGE_ARRIVAL)&&
       (pf_mcm_data->mod_cache[indx].carousel_id == carousel_id))
    {      
      /*Discard the module*/
      DSMCCDisableMsg(pf_mcm_data->mod_cache[indx].pid, 
                      DOWNLOAD_DATA_BLOCK_MSG, 
                      pf_mcm_data->mod_cache[indx].tid_ext);
 
      pf_mcm_data->mod_cache[indx].arrival_state = MCM_UNUSED_CACHE_ELEMENT;
    }
  }
}




/*******************************************************************************
 *
 *  Function Name : MCMDsiAcquired
 *  Description   : Handle DSI acquisition event
 *  Parameters    : payload
 *  Changes       : 
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS MCMDsiAcquired(DSM_PL_NEW_DSMCC_MSG *payload)
{
  USHORT cache_index;
  STATUS status = OK;

  DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMDsiAcquired", "entered with payload->es_pid: %lu, payload->identity: %lu, payload->dsmcc_msg_type: %lu",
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

  DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMDsiAcquired", "exit with status: 0x%X for payload->es_pid: %lu, payload->identity: %lu, payload->dsmcc_msg_type: %lu",
				status, payload->es_pid, payload->identity, payload->dsmcc_msg_type));

  return (status);
}

/*******************************************************************************
 *
 *  Function Name : MCMDiiAcquired
 *  Description   : Handle DII acquisition event
 *  Parameters    : payload 
 *  Changes       : f_dii_cache
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS MCMDiiAcquired(DSM_PL_NEW_DSMCC_MSG *payload)
{
  USHORT cache_index;
  STATUS status = ERROR;

  DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMDiiAcquired", "entered with payload->es_pid: %lu, payload->identity: %lu, payload->dsmcc_msg_type: %lu",
				payload->es_pid, payload->identity, payload->dsmcc_msg_type));

  /*Determine cache index of this DII*/
  if(MCMFindCachedDii(payload->identity, payload->es_pid, &cache_index) == OK)
  {
    pf_mcm_data->dii_cache[cache_index].arrival_state = MCM_MESSAGE_IN_CACHE;
    
    /*Update all modules that this DII describes if needed*/
    status = MCMUpdateCachedModules(cache_index);
  }
  else /*Error : DII arrived that no record of request exists for*/
  {
    DSMError(DSM_RECOVERABLE_ERROR | MCM_UNSCHEDULED_DII_ACQ);
  }

  DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMDiiAcquired", "exit with status: 0x%X for payload->es_pid: %lu, payload->identity: %lu, payload->dsmcc_msg_type: %lu",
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

  DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMModAcquired", "entered with payload->es_pid: %lu, payload->identity: %lu, payload->dsmcc_msg_type: %lu",
				payload->es_pid, payload->identity, payload->dsmcc_msg_type));

  /*Determine cache index of this module*/
  if(MCMFindCachedModule(payload->identity, payload->es_pid, &mod_cache_index) == OK)
  {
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
  
      }
      else /*Error - Module acquired but is of incorrect version number*/
      {
        DSMError(DSM_RECOVERABLE_ERROR | MCM_INCORRECT_VERSION_MOD_ACQUIRED);

        /*Discard this incorrect module and reschedule new*/
        MCMUpdateModuleOnClosure( payload->identity,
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

  DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMModAcquired", "exit with status: 0x%X for payload->es_pid: %lu, payload->identity: %lu, payload->dsmcc_msg_type: %lu",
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
	
  for(array_index=0 ;array_index < MCM_MAX_CACHE_DII ;array_index++)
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
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS MCMObjectInModuleOpened(USHORT mod_id, USHORT pid, ULONG carousel_id)
{
  USHORT cache_index;
  STATUS status = ERROR;

  /*Increment open count and increment priority so module less likely to be discarded*/
  if(MCMFindCachedModule(mod_id, pid, &cache_index) == OK)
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
 *  Returns       : 
 *    
 ******************************************************************************/
STATUS MCMObjectInModuleClosed(USHORT mod_id, USHORT pid, ULONG carousel_id)
{
  USHORT mod_cache_index;
  STATUS status = ERROR;

  /*Decrement open count*/
  if(MCMFindCachedModule(mod_id, pid, &mod_cache_index) == OK)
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
          if( (pf_mcm_data->mod_cache[mod_cache_index].update_state == MCM_DISCARD_PENDING)||
              (pf_mcm_data->mod_cache[mod_cache_index].update_state == MCM_UPDATE_PENDING)   )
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

  if(MCMFindCachedModule(mod_id, pid, &mod_cache_index) == OK)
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

