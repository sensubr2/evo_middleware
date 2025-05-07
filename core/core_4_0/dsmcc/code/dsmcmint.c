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
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apixdbg.h"

/* Intramodule includes */
#include "cmi_cmm.h"
#include "dsmevent.h"
#include "dsm_pu.h"
#include "dsm_nq.h"
#include "dsm_err.h"
#include "dsmccdbm.h"
#include "dbconfig.h"
#include "coredbg.h"

/* Intermodule includes */
#include "dsmmcm.h"
#include "dsmcmint.h"

/*MCM shared global data*/
static MCM_DATA f_mcm_data;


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
 *  Returns       :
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
  for(mod_cache_index = 0 ; mod_cache_index < MCM_MAX_CACHE_MODULES ; mod_cache_index++ )
  {
    /*If module resident in cache and of correct carousel ID*/
    if((f_mcm_data.mod_cache[mod_cache_index].arrival_state == MCM_MESSAGE_IN_CACHE)&&
       (f_mcm_data.mod_cache[mod_cache_index].carousel_id == carousel_id))
    {
      /*Determine if module is described by this new DII*/
      mod_found = SIENQGetModuleVersionNoFromDii(dii_pid, dii_tid_ext, f_mcm_data.mod_cache[mod_cache_index].tid_ext,
                                                 &new_mod_version, DSM_SI_TIMEOUT);

      /*If this module described by new DII*/
      if(mod_found == OK)
      {
        /*NOTE:This module may have been described by an older DII previously
               This old DII should now be removed from cache*/
        if(dii_tid_ext != f_mcm_data.mod_cache[mod_cache_index].dii_tid_ext)
        {
          if(MCMFindCachedDii(f_mcm_data.mod_cache[mod_cache_index].dii_tid_ext, dii_pid, &old_dii_index) == OK)
          {
            if(MCMDiscardDii(old_dii_index)!=OK)
            {
              status = ERROR;
              break;
            }
          }
        }

        /*If module up to date*/
        if(f_mcm_data.mod_cache[mod_cache_index].version == new_mod_version)
        {
          /*Store the DII Table ID Ext of DII that refers to this module in mod_cache structure*/
          f_mcm_data.mod_cache[mod_cache_index].dii_tid_ext = dii_tid_ext;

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
 *  Returns       :
 *
 ******************************************************************************/
STATUS MCMDiscardOldModule(USHORT mod_cache_index)
{
  STATUS status = OK;

 /*In the MCM_DISCARD_PENDING update_state, the DII mod count will already have been
   resolved in MCMUpdateCachedModules() for this out of date module
   Therefor DII mod_count decrement not needed here.*/

 /*In the MCM_UPDATE_PENDING update_state, the DII mod count will NOT have been
   resolved, therefor mod_count decrement will be required by this call*/


  /*************Discard Old Module********************************/

  /*If this module can be discarded now*/
  if( (f_mcm_data.mod_cache[mod_cache_index].arrival_state == MCM_MESSAGE_IN_CACHE)&&
      (f_mcm_data.mod_cache[mod_cache_index].open_count == 0) )
  {
    /*Discard the old module*/
    DSMCCDisableMsg(f_mcm_data.mod_cache[mod_cache_index].pid,
                    DOWNLOAD_DATA_BLOCK_MSG,
                    f_mcm_data.mod_cache[mod_cache_index].tid_ext);

    f_mcm_data.mod_cache[mod_cache_index].arrival_state = MCM_UNUSED_CACHE_ELEMENT;


  /***************Reschedule Module Acquisition (if necessary)***/

    /*If new version of this module is required immediately then begin its acquisition*/
    /*This state would have been set by MCMUpdateModuleOnClosure()*/
    if(f_mcm_data.mod_cache[mod_cache_index].update_state == MCM_UPDATE_PENDING)
    {

      status = MCMExtractModule(f_mcm_data.mod_cache[mod_cache_index].pid,
                                f_mcm_data.mod_cache[mod_cache_index].tid_ext,
                                NDS_DEFAULT_ACQ_TIMEOUT,
                                FALSE,
                                f_mcm_data.mod_cache[mod_cache_index].size,
                                f_mcm_data.mod_cache[mod_cache_index].carousel_id,
                                mod_cache_index );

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
 *  Function Name : MCMDiscardDii
 *  Description   : Discard a DII from cache that no lnger describes any modules
 *                  that reside in cache
 *
 *  Parameters    : mod_cache_index
 *  Changes       : f_mcm_data.mod_cache
 *  Returns       :
 *
 ******************************************************************************/
STATUS MCMDiscardDii(USHORT dii_cache_index)
{
  DSMCCDisableMsg( f_mcm_data.dii_cache[dii_cache_index].pid,
                   DOWNLOAD_INFO_INDICATION_MSG,
                   f_mcm_data.dii_cache[dii_cache_index].tid_ext );

  f_mcm_data.dii_cache[dii_cache_index].arrival_state = MCM_UNUSED_CACHE_ELEMENT;

  return (OK);
}


/*******************************************************************************
 *
 *  Function Name : MCMFindCachedModule
 *  Description   : Looks for requested module in cache and returns its
 *                  cache_index if successful
 *  Parameters    : mod_id		- module id value
 *                  cache_index - array index to module's associated info
 *  Changes       :
 *  Returns       : MSG_NOT_CACHED or MSG_ALREADY_IN_CACHE
 *
 ******************************************************************************/
STATUS MCMFindCachedModule(USHORT mod_id, USHORT pid, USHORT *cache_index)
{
  STATUS mod_state = MSG_NOT_CACHED;
  USHORT array_index;

  for(array_index = 0 ; array_index < MCM_MAX_CACHE_MODULES ; array_index++ )
  {
    /*If match then module has been requested by engine*/
    if( (f_mcm_data.mod_cache[array_index].tid_ext == mod_id)&&
        (f_mcm_data.mod_cache[array_index].pid == pid)&&
        (f_mcm_data.mod_cache[array_index].arrival_state != MCM_UNUSED_CACHE_ELEMENT) )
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
 *  Parameters    : tid_ext		  - table id ext value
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

  for(array_index = 0 ; array_index < MCM_MAX_CACHE_DII ; array_index++ )
  {
    /*If match then DII has been requested by engine*/
    if( (f_mcm_data.dii_cache[array_index].tid_ext == dii_tid_ext) &&
        (f_mcm_data.dii_cache[array_index].pid == pid) &&
        (f_mcm_data.dii_cache[array_index].arrival_state != MCM_UNUSED_CACHE_ELEMENT) )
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
 *  Function Name : MCMFindCachedDSI
 *  Description   : Looks for requested DSI in cache and returns its
 *                  cache_index if successful
 *  Parameters    : tid_ext		  - table id ext value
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
 *  Function Name : MCMFindModuleCacheVacancy
 *  Description   : Returns index to a vacancy in cache if existent. This checks
 *                  that the size of the module will not exceed the section memory
 *                  left.
 *  Parameters    : cache_index - array index to module's associated info
 *  Changes       :
 *  Returns       : TRUE or FALSE
 *
 ******************************************************************************/
BOOLEAN MCMFindModuleCacheVacancy(ULONG mod_size, USHORT *cache_index)
{
  BOOLEAN found_vacancy = FALSE;
  USHORT array_index;
  ULONG cache_memory_used = 0;

  /*Determine amount of cache_memory_used*/
  for(array_index = 0 ; array_index < MCM_MAX_CACHE_MODULES ; array_index++ )
  {
    if(f_mcm_data.mod_cache[array_index].arrival_state != MCM_UNUSED_CACHE_ELEMENT)
    {
      cache_memory_used += f_mcm_data.mod_cache[array_index].size;
    }
  }

  /* Need to consider the dii and dsi sections size for the cache memory used*/
  for(array_index = 0 ; array_index < MCM_MAX_CACHE_DII; array_index++ )
  {
    if(f_mcm_data.dii_cache[array_index].arrival_state != MCM_UNUSED_CACHE_ELEMENT)
    {
        cache_memory_used += MCM_MAX_SECTION_SIZE ;
    }
  }

  /*If enough memory for this module*/
  if((cache_memory_used + mod_size) < MCM_CACHE_MEMORY)
  {
    /*Search each module_id of the f_module_id_array for a cache vacancy*/
    for(array_index = 0 ; array_index < MCM_MAX_CACHE_MODULES ; array_index++ )
    {
      if(f_mcm_data.mod_cache[array_index].arrival_state == MCM_UNUSED_CACHE_ELEMENT)
      {
        found_vacancy = TRUE;
        *cache_index = array_index;
        break;
      }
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

  /*Search each tid_ext of the array for a vacancy*/
  for(array_index = 0 ; array_index < MCM_MAX_CACHE_DII ; array_index++ )
  {
    if(f_mcm_data.dii_cache[array_index].arrival_state == MCM_UNUSED_CACHE_ELEMENT)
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
 *  Function Name : MCMExtractModule
 *  Description   : Extract required module from carousel and place in cache
 *  Parameters    : mod_id		- module id value
 *                  cache_index - array index to module's associated info
 *                  es_pid		- ID of packet where mod resides
 *                  timeout		- Acquisition timeout
 *                  update		- If TRUE, after acq of subtable, reschedules acq
 *                              for next version number automatically.
 *  Changes       :
 *  Returns       : OK or any returned 'DSMCCEnableMsg' error code
 *
 ******************************************************************************/
STATUS MCMExtractModule(USHORT es_pid, USHORT mod_id, ULONG timeout, BOOLEAN update, ULONG mod_size, ULONG carousel_id, USHORT cache_index )
{
  STATUS mod_acquire;

  /*Acquire the module from carousel*/
  mod_acquire = DSMCCEnableMsg(	es_pid,
                                DOWNLOAD_DATA_BLOCK_MSG,
                                mod_id,
                                (USHORT)timeout,
                                update );
  if(mod_acquire == OK)
  {
    /*Update cache records*/
    f_mcm_data.mod_cache[cache_index].pid = es_pid;
    f_mcm_data.mod_cache[cache_index].tid_ext = mod_id;
    f_mcm_data.mod_cache[cache_index].carousel_id = carousel_id;
    f_mcm_data.mod_cache[cache_index].open_count = 0;
    f_mcm_data.mod_cache[cache_index].arrival_state = MCM_AWAITING_MESSAGE_ARRIVAL;
    f_mcm_data.mod_cache[cache_index].update_state = MCM_MSG_UP_TO_DATE;
    f_mcm_data.mod_cache[cache_index].priority = 0;
    f_mcm_data.mod_cache[cache_index].size = mod_size;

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
 *  Parameters    : tid_ext		- table id ext value
 *                  cache_index - array index to DII's associated info
 *                  es_pid		- ID of packet where DII resides
 *                  timeout		- Acquisition timeout
 *                  update		-
 *  Changes       :
 *  Returns       : OK or any returned 'DSMCCEnableMsg' error code
 *
 ******************************************************************************/
STATUS MCMExtractDii(USHORT es_pid, USHORT dii_tid_ext, ULONG timeout, BOOLEAN update,  ULONG carousel_id, USHORT cache_index )
{
  STATUS dii_acquire;

  /*Acquire the DII from carousel*/
  dii_acquire = DSMCCEnableMsg(	es_pid,
                                DOWNLOAD_INFO_INDICATION_MSG,
                                dii_tid_ext,
                                (USHORT)timeout,
                                update );

  if(dii_acquire == OK)
  {
    /*Update cache records*/
    f_mcm_data.dii_cache[cache_index].pid = es_pid;
    f_mcm_data.dii_cache[cache_index].tid_ext = dii_tid_ext;
    f_mcm_data.dii_cache[cache_index].priority = 0;
    f_mcm_data.dii_cache[cache_index].carousel_id = carousel_id;
    f_mcm_data.dii_cache[cache_index].arrival_state = MCM_AWAITING_MESSAGE_ARRIVAL;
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
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void MCMDsiTimedOut(DSM_PL_DSMCC_TIMEOUT_MSG* payload)
{
  DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"MCMDsiTimedOut", "Warning: DSI Timeout for payload->es_pid: %lu, payload->identity: %lu, payload->dsmcc_msg_type: %lu",
			payload->es_pid, payload->identity, payload->dsmcc_msg_type));

  /*Take request off section filter*/
  f_mcm_data.dsi_desc[payload->identity].arrival_state = MCM_UNUSED_CACHE_ELEMENT;

  DSMCCDisableMsg(payload->es_pid, DOWNLOAD_SERVER_INITIATE_MSG, payload->identity);
}

/*******************************************************************************
 *
 *  Function Name : MCMDiiTimedOut
 *  Description   : A DII acquisition timed out
 *  Parameters    : payload
 *  Changes       :
 *  Returns       :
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
    f_mcm_data.dii_cache[cache_index].arrival_state = MCM_UNUSED_CACHE_ELEMENT;
  }
  else /*Error : DII timed out that no record of request exists for*/
  {
    DSMError(DSM_RECOVERABLE_ERROR | MCM_UNSCHEDULED_DII_TIMEOUT);
  }

  /*Take request off section filter*/
  DSMCCDisableMsg(payload->es_pid, DOWNLOAD_INFO_INDICATION_MSG, payload->identity);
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
  if(MCMFindCachedModule(payload->identity, payload->es_pid, &cache_index) == OK)
  {
    f_mcm_data.mod_cache[cache_index].arrival_state = MCM_UNUSED_CACHE_ELEMENT;
  }
  else /*Error : Module timed out that no record of request exists for*/
  {
    DSMError(DSM_RECOVERABLE_ERROR | MCM_UNSCHEDULED_MOD_TIMEOUT);
  }

  /*Take request off section filter*/
  DSMCCDisableMsg(payload->es_pid, DOWNLOAD_DATA_BLOCK_MSG, payload->identity);
}


/*******************************************************************************
 *
 *  Function Name : MCMFindLowestPriorityModule
 *  Description   : Returns cache index of lowest priority module in cache with
 *					        zero 'open count'.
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
  for(array_index = 0 ; array_index < MCM_MAX_CACHE_MODULES ; array_index++ )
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
  for(array_index = 0 ; array_index < MCM_MAX_CACHE_DII ; array_index++ )
  {
    /*If this dii has the lowest priority seen so far*/
    if( (f_mcm_data.dii_cache[array_index].priority < lowest_mod_priority)&&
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
  for(array_index = 0; array_index < MCM_MAX_CACHE_MODULES; array_index++)
  {
    /*If the cache address contains a valid module*/
    if(f_mcm_data.mod_cache[array_index].arrival_state == MCM_MESSAGE_IN_CACHE)
		{
      /*Shift the 'priority_number' to the right thereby creating a new window*/
      f_mcm_data.mod_cache[array_index].priority  = (f_mcm_data.mod_cache[array_index].priority)>>MCM_BITS_PER_WINDOW;
    }
  }

  /*For each cached DII*/
  for(array_index = 0; array_index < MCM_MAX_CACHE_DII; array_index++)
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
  BOOLEAN vacancy_in_cache;
  USHORT cache_index;
  ULONG carousel_id;
  ULONG timeout;
  ULONG mod_size;
  USHORT tid_ext;
  USHORT dii_tid_ext;
  USHORT pid;
  UBYTE version;
  STATUS get_mod_status;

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

    /*Determine if vacancy in cache to place requested module*/
    vacancy_in_cache = MCMFindModuleCacheVacancy(mod_size, &cache_index);

    if(vacancy_in_cache == FALSE)
    {
      /*Determine the lowest priority mod in cache and remove this from cache*/
      if(MCMFindLowestPriorityModule(&cache_index) == OK)
      {
        if(MCMDiscardOldModule(cache_index) == OK)
        {
          /*Is there space now perhaps*/
          vacancy_in_cache = MCMFindModuleCacheVacancy(mod_size, &cache_index);
        }
      }
    }

    /*If cache vacancy now (block above may provide vacancy)*/
    if(vacancy_in_cache == TRUE)
    {
      /*Extract required module from carousel and place in cache*/
      get_mod_status = MCMExtractModule(pid, tid_ext, timeout, FALSE, mod_size, carousel_id, cache_index );

      if((get_mod_status == ACQUIRING_MSG_NOW)||
         (get_mod_status == MSG_ALREADY_IN_CACHE))
      {

        /*Store the table_id of the DII describing this module for updating purposes and also version*/
        f_mcm_data.mod_cache[cache_index].dii_tid_ext = dii_tid_ext;
        f_mcm_data.mod_cache[cache_index].version = version;

        /*Delete this entry from the queue of modules to be acquired*/
        f_mcm_data.mod_acq_queue[f_mcm_data.head_queued_module_index].state = MCM_QUEUE_ENTRY_UNUSED;
        f_mcm_data.head_queued_module_index++;
        if(f_mcm_data.head_queued_module_index == MCM_MAX_MOD_ACQ_QUEUE)
          f_mcm_data.head_queued_module_index = 0;
      }
    }
  }
}


/*******************************************************************************
 *
 *  Function Name : MCMQueueModuleAcqRequest
 *  Description   : Called to queue the request of a module
 *
 *					        NOTE: Params below possibly out of date by time can get on filter
 *                  This would be case if update occured affecting this module between
 *                  being queued and scheduled. Consequences are timeout or buffer overflow.
 *
 *  Parameters    :
 *                  es_pid
 *                  mod_id
 *                  timeout
 *                  version
 *                  dii_tid_ext
 *                  mod_size
 *  Changes       :
 *  Returns       : MSG_LOCK_FAILURE or ACQUIRING_MSG_NOW
 *
 ******************************************************************************/
STATUS MCMQueueModuleAcqRequest(USHORT es_pid, USHORT mod_id, ULONG timeout, UBYTE version, USHORT dii_tid_ext, ULONG carousel_id, ULONG mod_size)
{
  STATUS status = MSG_LOCK_FAILURE;
  UBYTE index = 0;
  USHORT count = 0;

  /*If the module is of suitable size*/
  if(mod_size < MCM_CACHE_MEMORY)
  {
    /*Check we dont have this in the queue already*/
    for(index=0 ; index<MCM_MAX_MOD_ACQ_QUEUE ; index++)
    {
      if(f_mcm_data.mod_acq_queue[index].state == MCM_QUEUE_ENTRY_USED)
      {
        if(mod_id == f_mcm_data.mod_acq_queue[index].tid_ext)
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
      index = f_mcm_data.head_queued_module_index;

      /*Find place at the end of the FIFO queue*/
      while(count < MCM_MAX_MOD_ACQ_QUEUE && index < MCM_MAX_MOD_ACQ_QUEUE)
      {
        if(f_mcm_data.mod_acq_queue[index].state == MCM_QUEUE_ENTRY_UNUSED)
        {
          /*place into queue*/
          f_mcm_data.mod_acq_queue[index].size = mod_size;
          f_mcm_data.mod_acq_queue[index].tid_ext = mod_id;
          f_mcm_data.mod_acq_queue[index].pid = es_pid;
          f_mcm_data.mod_acq_queue[index].dii_tid_ext = dii_tid_ext;
          f_mcm_data.mod_acq_queue[index].version = version;
          f_mcm_data.mod_acq_queue[index].timeout = timeout;
          f_mcm_data.mod_acq_queue[index].carousel_id = carousel_id;
          f_mcm_data.mod_acq_queue[index].state = MCM_QUEUE_ENTRY_USED;
          status = ACQUIRING_MSG_NOW;
          break;
        }

        /*Point to next queue entry*/
        count++;
        index++;
        if(index == MCM_MAX_MOD_ACQ_QUEUE)
        {
          index = 0;
        }
      }/*while*/
    }
  }

  return (status);
}



