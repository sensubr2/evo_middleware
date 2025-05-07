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
*  File Name           :    DsmNvInt.c
*  Author              :    Nick Howroyd
*  Originated          :
*
*  Description         :    DSM Navigator (Internal)
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.16  $$Author:   MCKEER  $$Date:   Jul 02 2003 13:03:08  $
*
******************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apiofs.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "dsm_pu.h"
#include "dsm_err.h"
#ifdef HTTPC_USED
#include "ip_util.h"
#endif
#include "ofs.h"
#include "ofsevent.h"
#include "dsmevent.h"
#include "cmi_cmm.h"
#include "coredbg.h"

/* Intramodule includes */
#include "dsm_nq.h"
#include "dsmnvint.h"
#include "dsmmcm.h"
#include "dsmnavi.h"
#include "dsmtask.h"

/*Global dynamic buffer to store SRG object (for more efficient SRG si-enquiries)*/
static MEMORY_TAG f_srg_buffer_tag = NULL;

static NAV_DATA f_nav_data;

static DSMCC_OBJECT_REF f_sentinel_obj_ref;
static DSMCC_OBJECT_REF *pf_sentinel_obj_ref = &f_sentinel_obj_ref;
static DSMCC_OBJECT_REF *pf_last_obj_ref = &f_sentinel_obj_ref;

/*******************************************************************************
 *
 *  Function Name : NAVGetPointerToInternalData
 *  Description   : Called on initialisation to give access to internal arrays
 *  Parameters    : 
 *  Changes       : 
 *  Returns       : 
 *    
 ******************************************************************************/
NAV_DATA *NAVGetPointerToInternalData(void)
{
  return (&f_nav_data);
}

/*******************************************************************************
 *
 *  Function Name : NAVGetMemTagToSrgBuffer
 *  Description   : Called to get MEMORY_TAG for SRG
 *  Parameters    : 
 *  Changes       : 
 *  Returns       : 
 *    
 ******************************************************************************/
MEMORY_TAG NAVGetMemTagToSrgBuffer(void)
{
  return (f_srg_buffer_tag);
}
  
/****************************************************************************
 *
 *  Function Name : NAVObjectInSectionMemory
 *  Description   : Verifies object can be found ok in module and posts acq
 *                  message to OFS.
 *
 *  Input Params  : p_obj_ref
 *  Output Params : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
STATUS NAVObjectInSectionMemory(DSMCC_OBJECT_REF *p_obj_ref)
{
  STATUS status = ERROR;
  OFS_PL_DSMCC_OBJECT_ACQUIRED ofs_payload;

  /*Verify object can be found in module and extract its info*/
  if(SIENQGetObjInfoFromMod(p_obj_ref, DSM_SI_TIMEOUT) == OK)
  {
    p_obj_ref->acq_status = OBJ_ACQUIRED;

    /*Notify MCM that this object's module is now open and cant be discarded until read*/
    if(MCMObjectInModuleOpened(p_obj_ref->ior.object_location.module_id, 
                               p_obj_ref->mod_data.es_pid, 
                               p_obj_ref->ior.object_location.carousel_id)==OK)
    {
      /*Pack payload and send 'object acquired' msg to OFS*/
      ofs_payload.object_tag = p_obj_ref->object_tag;
      ofs_payload.object_size = p_obj_ref->obj_data.object_size;
      ofs_payload.version = p_obj_ref->mod_data.version;
      PostMsgToOfs(OFS_EV_DSMCC_OBJECT_ACQUIRED, &ofs_payload, sizeof(OFS_PL_DSMCC_OBJECT_ACQUIRED));

      status = OK;
    }
    /*else error - MCM handles*/
  }
  else /*Error - object couldnt be found in the module*/
  {
    DSMError(DSM_UNRECOVERABLE_ERROR | NAV_OBJECT_NOT_FOUND_IN_MOD);
  }

  return (status);
}

/****************************************************************************
 *
 *  Function Name : NAVObjectNotInSectionMemory
 *  Description   : Updates object's acquisition status to indicate that the object 
 *                  is waiting for the containing module to arrive.
 *
 *  Input Params  : p_obj_ref
 *  Output Params : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
STATUS NAVObjectNotInSectionMemory(DSMCC_OBJECT_REF *p_obj_ref)
{
  STATUS status;

  p_obj_ref->acq_status = OBJ_AWAITING_MODULE;
 
  status = OK;

  return (status);
}

/****************************************************************************
 *
 *  Function Name : NAVDiiNotInSectionMemory
 *  Description   : Updates object's acquisition status to indicate that the object 
 *                  is waiting for the DII describing the containing module to arrive.
 *
 *  Input Params  : p_obj_ref
 *  Output Params : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
STATUS NAVDiiNotInSectionMemory(DSMCC_OBJECT_REF *p_obj_ref)
{
  STATUS status;
 
  /*Save obj ref and set its state accordingly (awaiting DII)*/
  p_obj_ref->acq_status = OBJ_AWAITING_DII;
  status = OK;

  return (status);
}


/****************************************************************************
 *
 *  Function Name : NAVProcessStartUpDsi
 *  Description   : Handles first DSI arrival for this carousel (e.g in start up)
 *
 *  Input Params  : payload  
 *  Output Params : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
STATUS NAVProcessStartUpDsi(DSM_PL_NEW_DSMCC_MSG *payload)
{
  USHORT toggled_table_id;
  STATUS status = ERROR;

  DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"NAVProcessStartUpDsi", "entered with payload->es_pid: %lu, payload->identity: %lu",
				payload->es_pid, payload->identity));

  /*Get details of the SRG from the DSI*/
  if( SIENQGetSrgAcqParamsFromDsi( payload->es_pid, 
                                   payload->identity, 
                                   &f_nav_data.srg_object_ref.ior, 
                                   DSM_SI_TIMEOUT) == OK)
  {
    /*Schedule acquisition of DII describing the SRG*/
    if(NAVScheduleDiiAcqForSrg() == OK)
    {
      toggled_table_id = 1 - payload->identity;
  
      /*Schedule acquisition of the alternate DSI*/
      status = MCMAcquireDsi( payload->es_pid, toggled_table_id, NDS_DEFAULT_ACQ_TIMEOUT);
  
      if(status == ACQUIRING_MSG_NOW)
      {
        status = OK;
      }
    }
  }
  else /*Error - Extraction of DII acquisition params from DSI failed*/
  {
    DSMError(DSM_UNRECOVERABLE_ERROR | NAV_DSI_SIENQ_FAILURE);
  }

  DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"NAVProcessStartUpDsi", "exit with status: 0x%X for payload->es_pid: %lu, payload->identity: %lu",
				status, payload->es_pid, payload->identity));

  return (status);
}

/****************************************************************************
 *
 *  Function Name : NAVProcessUpdatedDsi
 *  Description   : Handles subsequent DSI arrivals for present carousel after 
 *                  start up DSI acquired. (e.g. carousel update occured) 
 *
 *  Input Params  : payload  
 *  Output Params : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
STATUS NAVProcessUpdatedDsi(DSM_PL_NEW_DSMCC_MSG *payload)
{
  USHORT toggled_table_id;
  STATUS status = ERROR;
  ULONG previous_carousel_id;

  /*Store previous carousel ID before update to f_nav_data*/
  previous_carousel_id = f_nav_data.srg_object_ref.ior.object_location.carousel_id;

  /*Get details of the SRG from the DSI*/
  if( SIENQGetSrgAcqParamsFromDsi( payload->es_pid, 
                                   payload->identity, 
                                   &f_nav_data.srg_object_ref.ior, 
                                   DSM_SI_TIMEOUT) == OK)
  {
    /*If the carousel ID is the same as last time*/
    if(previous_carousel_id == f_nav_data.srg_object_ref.ior.object_location.carousel_id)
    {  
      /*Flush all DII from cache and cancel all pending acqs*/
      MCMFlushAllCachedDii(previous_carousel_id);

      /*Cancel all pending module requests*/
      MCMCancelAllPendingModAcqs(previous_carousel_id);

      /*Schedule SRGs DII to determine if SRG needs to be updated*/
      if(NAVScheduleDiiAcqForSrg() == OK)
      {
        toggled_table_id = 1 - payload->identity;
    
        /*Schedule acquisition of the alternate DSI*/
        status = MCMAcquireDsi( f_nav_data.srg_object_ref.mod_data.es_pid, toggled_table_id, NDS_DEFAULT_ACQ_TIMEOUT);
  
        if(status == ACQUIRING_MSG_NOW)
        {
          status = OK;
        }
      }
    }
    else /*Carousel ID is different to last time*/
    {
      /*A completely different carousel has been witnessed on this PID!*/
      /*Restart navigation on this service*/
      NAVRestartDsmccEngine(SEMI_FLUSH); /*to maintain module cache*/
    }
  }
  else /*Error - Extraction of DII acquisition params from DSI failed*/
  {
    DSMError(DSM_UNRECOVERABLE_ERROR | NAV_DSI_SIENQ_FAILURE);
  }

  return (status);
}

/****************************************************************************
 *
 *  Function Name : NAVScheduleDiiAcqForSrg
 *  Description   : Process newly arrived DSI, get details of SRG and then 
 *                  schedule acquisition of SRG's DII.
 *
 *  Input Params  :   
 *  Output Params : 
 *  Changes       : 
 *  Returns       :OK ERROR
 *    
 ******************************************************************************/
STATUS NAVScheduleDiiAcqForSrg(void)
{
  USHORT dii_pid;
  USHORT dii_tid_ext;
  USHORT dii_assoc_tag;
  ULONG dii_timeout;
  STATUS internal_status;
  STATUS status = ERROR;

  dii_tid_ext = GET_LSB_16(f_nav_data.srg_object_ref.ior.conn_binder.trans_id);
  dii_timeout = f_nav_data.srg_object_ref.ior.conn_binder.timeout;
  dii_assoc_tag = f_nav_data.srg_object_ref.ior.conn_binder.assoc_tag;

  /*Request acquisition of the DII*/
  internal_status = NAVAcquireDii(dii_assoc_tag, dii_tid_ext, dii_timeout, &dii_pid);

  if(internal_status == ACQUIRING_MSG_NOW)
  { 
    f_nav_data.srg_object_ref.acq_status = OBJ_AWAITING_DII;
    status = OK;
  }
  
  return (status);
}

/****************************************************************************
 *
 *  Function Name : NAVAcquireDii
 *  Description   : Request DII. Dii may be sceduled for acquisition or already
 *                  resident in cache.  
 *
 *  Input Params  : dii_assoc_tag
 *                  dii_tid_ext
 *                  dii_timeout
 *  Output Params : p_dii_pid
 *  Changes       : 
 *  Returns       : MSG_ALREADY_CACHED
 *                  ACQUIRING_MSG_NOW  
 *    
 ******************************************************************************/
STATUS NAVAcquireDii(USHORT dii_assoc_tag, USHORT dii_tid_ext, ULONG dii_timeout, USHORT *p_dii_pid)
{
  STATUS status = ERROR;
  ULONG carousel_id;
  
  DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"NAVAcquireDii", "entered with dii_assoc_tag: %lu, dii_tid_ext: %lu, dii_timeout: %lu, p_dii_pid: 0x%X",
				dii_assoc_tag, dii_tid_ext, dii_timeout, p_dii_pid));

  /*Extract PID for DII association tag from PMT mappings*/
  if( SIENQGetPidFromPmt(  f_nav_data.service_ref.service_id,
                           dii_assoc_tag,
                           p_dii_pid) == OK)
  {
    /*Convert timeout to NDS ticks*/
    ConvertDvbMicroSecToNds(&dii_timeout);

    carousel_id = f_nav_data.srg_object_ref.ior.object_location.carousel_id;
            
    /*Request acquisition of DII describing requested object*/
    status = MCMAcquireDii(*p_dii_pid, dii_tid_ext, dii_timeout, carousel_id);
  }
  else /*Error - Assoc tag to PID mapping failed*/
  {
    DSMError(DSM_UNRECOVERABLE_ERROR | NAV_PID_FROM_PMT_FAILURE);
  }

  DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"NAVAcquireDii", "exit with status: 0x%X, for dii_assoc_tag: %lu, dii_tid_ext: %lu, dii_timeout: %lu, *p_dii_pid: %d",
				status, dii_assoc_tag, dii_tid_ext, dii_timeout, *p_dii_pid));

  return (status);
}


/****************************************************************************
 *
 *  Function Name : NAVProcessStartUpDii
 *  Description   : Handles first DII arrival for this carousel (e.g in start up)
 *
 *  Input Params  : payload  
 *  Output Params : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
STATUS NAVProcessStartUpDii(DSM_PL_NEW_DSMCC_MSG *payload)
{
  STATUS status;

  /*Schedule acquisition of SRG*/
  status = NAVScheduleModAcqForNewObj(payload->es_pid, payload->identity, &f_nav_data.srg_object_ref);

  return (status);
}



/****************************************************************************
 *
 *  Function Name : NAVProcessUpdatedDii
 *  Description   : Handles updated DII arrival after a new DSI indicated
 *                  carousel update. 
 *                  
 *                  NOTE: If SRGs module is described by this DII then this fn will 
 *                  schedule the acquisition of an upto date SRG module.
 *
 *  Input Params  : payload  
 *  Output Params : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
STATUS NAVProcessUpdatedDii(DSM_PL_NEW_DSMCC_MSG *payload)
{
  UBYTE  srg_mod_version;
  USHORT srg_mod_id;
  STATUS status = ERROR;

  /*If this DII describes SRG*/
  if(payload->identity == GET_LSB_16(f_nav_data.srg_object_ref.ior.conn_binder.trans_id))
  {
    srg_mod_id = f_nav_data.srg_object_ref.ior.object_location.module_id;

    if(SIENQGetModuleVersionNoFromDii(payload->es_pid, payload->identity, srg_mod_id, 
                                      &srg_mod_version, DSM_SI_TIMEOUT)== OK)
    {
      /*If SRGs module has been updated*/
      if(f_nav_data.srg_object_ref.mod_data.version != srg_mod_version)
      {
        /*Acquire updated module with SRG*/
        status = NAVScheduleModAcqForNewObj(payload->es_pid, payload->identity, &f_nav_data.srg_object_ref);
      }
      else /*SRG in buffer is upto date - no further action required*/
      {
        /*Set state to DSM_RUNNING*/
        f_nav_data.dsm_state = DSM_RUNNING;
        f_nav_data.srg_object_ref.acq_status = OBJ_ACQUIRED;
        status = OK;
      }
    }
    else /*Error -Extraction of SRG aqcuisition params from DII failed*/
    {
      DSMError(DSM_UNRECOVERABLE_ERROR | NAV_DII_SIENQ_FAILURE);    
    }
  }

  return (status);
}

/****************************************************************************
 *
 *  Function Name : NAVProcessRequestedModDii
 *  Description   : Handles DII arrival for a requested object's module.
 *
 *  Input Params  : payload
 *  Output Params : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
STATUS NAVProcessRequestedModDii(DSM_PL_NEW_DSMCC_MSG *payload)
{
  /*
    Search for objects in saved list waiting for this DII arrival
    and if found, schedule acquistion of these object's modules.
    If a module is already in module cache then check that the
    object can be found in the module and if so, send msg to OFS. 
    Update object's acquisition status accordingly before msg to OFS.
    
  */

  DSMCC_OBJECT_REF *p_obj_ref;
  
  /*Traverse from start to end*/
  p_obj_ref = pf_sentinel_obj_ref;

  if(p_obj_ref->next != END_OF_LINKED_LIST)
  {
    do
    {
     p_obj_ref = p_obj_ref->next;

      /*If request awaiting arrrival of a DII*/
      if(p_obj_ref->acq_status == OBJ_AWAITING_DII)
      {
        /*If this is the DII the object is waiting for*/
        if(payload->identity == GET_LSB_16(p_obj_ref->ior.conn_binder.trans_id))
        {
          NAVScheduleModAcqForObj(payload->es_pid, payload->identity, p_obj_ref);
        }
      }
    }
    while(p_obj_ref->next != END_OF_LINKED_LIST);
  }

  return (OK);
}


/****************************************************************************
 *
 *  Function Name : NAVAcquireModule
 *  Description   : Request module for an object. Module may be scheduled for 
 *                  acquisition or already resident in cache.  
 *
 *  Input Params  : dii_pid 
 *                  dii_tid_ext
 *                  mod_id 
 *                  p_obj_ref
 *  Output Params : p_obj_ref
 *  Changes       : 
 *  Returns       : MSG_ALREADY_IN_CACHE
 *                  ACQUIRING_MSG_NOW
 *    
 ******************************************************************************/
STATUS NAVAcquireModule(USHORT dii_pid, USHORT dii_tid_ext, USHORT mod_id, DSMCC_OBJECT_REF *p_obj_ref)
{
  STATUS status = ERROR;
  USHORT mod_assoc_tag;
  USHORT mod_pid;
  ULONG mod_timeout;
  ULONG mod_size;
  UBYTE mod_version;
  ULONG carousel_id;

  DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"NAVAcquireModule", "entered with dii_pid: %lu, dii_tid_ext: %lu, mod_id: %lu, p_obj_ref: 0x%X",
				dii_pid, dii_tid_ext, mod_id, p_obj_ref));

  /*Extract target module's association tag and timeout from DII*/
  if(SIENQGetModuleAcqParamsFromDii(  dii_pid,
                                      dii_tid_ext,
                                      mod_id,
                                      &mod_assoc_tag,
                                      &mod_timeout,
                                      &mod_size,
                                      &mod_version,
                                      DSM_SI_TIMEOUT ) == OK)
  {
   DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"NAVAcquireModule", "SIENQGetModuleAcqParamsFromDii() dii_pid: %lu, dii_tid_ext: %lu, mod_id: %lu, mod_assoc_tag: %lu, mod_timeout: %lu, mod_size: %lu, mod_version: %lu",
 				dii_pid, dii_tid_ext, mod_id, mod_assoc_tag, mod_timeout, mod_size, mod_version));

    /*Store this mod_version in object ref for update purposes*/
    p_obj_ref->mod_data.version = mod_version;

    /*Extract PID for module's association tag from PMT mappings*/
    if(SIENQGetPidFromPmt( f_nav_data.service_ref.service_id,
                           mod_assoc_tag, 
                           &mod_pid) == OK)
    {
      /*Store this pid in objects reference*/
      p_obj_ref->mod_data.es_pid = mod_pid;  

      /*Convert timeout to NDS ticks*/
      ConvertDvbMicroSecToNds(&mod_timeout);

      carousel_id = p_obj_ref->ior.object_location.carousel_id;

      /*Request acquisition of module containing requested object*/
      status = MCMAcquireModule(mod_pid, mod_id, mod_timeout, mod_version, dii_tid_ext, carousel_id, mod_size);
    }
    else /*Error - Assoc tag to PID mapping failed*/
    {
     DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"NAVAcquireModule", "ERROR: PID from PMT failes for dii_pid: %lu, dii_tid_ext: %lu, mod_id: %lu, p_obj_ref: 0x%X",
				dii_pid, dii_tid_ext, mod_id, p_obj_ref));

      DSMError(DSM_UNRECOVERABLE_ERROR | NAV_PID_FROM_PMT_FAILURE);
    }
  } 
  else /*Error - DII SI enquiries failed*/
  {
   DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"NAVAcquireModule", "ERROR: DII SIENQ failed for dii_pid: %lu, dii_tid_ext: %lu, mod_id: %lu, p_obj_ref: 0x%X",
				dii_pid, dii_tid_ext, mod_id, p_obj_ref));

    DSMError(DSM_UNRECOVERABLE_ERROR | NAV_DII_SIENQ_FAILURE);
  }

  DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"NAVAcquireModule", "exit with status: %lu for dii_pid: %lu, dii_tid_ext: %lu, mod_id: %lu, p_obj_ref: 0x%X",
				status, dii_pid, dii_tid_ext, mod_id, p_obj_ref));

  return (status);
}




/****************************************************************************
 *
 *  Function Name : NAVAcquireObjectModule
 *  Description   : Request module for an object. Module may be scheduled for 
 *                  acquisition or already resident in cache.  
 *
 *  Input Params  : dii_pid 
 *                  dii_tid_ext
 *                  mod_id 
 *                  carousel_id 
 *  Changes       : 
 *  Returns       : MSG_ALREADY_IN_CACHE
 *                  ACQUIRING_MSG_NOW
 *    
 ******************************************************************************/
STATUS NAVAcquireObjectModule(USHORT dii_pid, USHORT dii_tid_ext, USHORT mod_id,ULONG carousel_id)
{
  STATUS status = ERROR;
  USHORT mod_assoc_tag;
  USHORT mod_pid;
  ULONG mod_timeout;
  ULONG mod_size;
  UBYTE mod_version;
  

  DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"NAVAcquireModule", "entered with dii_pid: %lu, dii_tid_ext: %lu, mod_id: %lu,",
				dii_pid, dii_tid_ext, mod_id));

  /*Extract target module's association tag and timeout from DII*/
  if(SIENQGetModuleAcqParamsFromDii(  dii_pid,
                                      dii_tid_ext,
                                      mod_id,
                                      &mod_assoc_tag,
                                      &mod_timeout,
                                      &mod_size,
                                      &mod_version,
                                      DSM_SI_TIMEOUT ) == OK)
  {
   DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"NAVAcquireModule", "SIENQGetModuleAcqParamsFromDii() dii_pid: %lu, dii_tid_ext: %lu, mod_id: %lu, mod_assoc_tag: %lu, mod_timeout: %lu, mod_size: %lu, mod_version: %lu",
 				dii_pid, dii_tid_ext, mod_id, mod_assoc_tag, mod_timeout, mod_size, mod_version));

    

    /*Extract PID for module's association tag from PMT mappings*/
    if(SIENQGetPidFromPmt( f_nav_data.service_ref.service_id,
                           mod_assoc_tag, 
                           &mod_pid) == OK)
    {
      

      /*Convert timeout to NDS ticks*/
      ConvertDvbMicroSecToNds(&mod_timeout);

      

      /*Request acquisition of module containing requested object*/
      status = MCMAcquireModule(mod_pid, mod_id, mod_timeout, mod_version, dii_tid_ext, carousel_id, mod_size);
    }
    else /*Error - Assoc tag to PID mapping failed*/
    {
     DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"NAVAcquireModule", "ERROR: PID from PMT failes for dii_pid: %lu, dii_tid_ext: %lu, mod_id: %lu, ",
				dii_pid, dii_tid_ext, mod_id));

      DSMError(DSM_UNRECOVERABLE_ERROR | NAV_PID_FROM_PMT_FAILURE);
    }
  } 
  else /*Error - DII SI enquiries failed*/
  {
   DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"NAVAcquireModule", "ERROR: DII SIENQ failed for dii_pid: %lu, dii_tid_ext: %lu, mod_id: %lu, ",
				dii_pid, dii_tid_ext, mod_id));

    DSMError(DSM_UNRECOVERABLE_ERROR | NAV_DII_SIENQ_FAILURE);
  }

  DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"NAVAcquireModule", "exit with status: %lu for dii_pid: %lu, dii_tid_ext: %lu, mod_id: %lu",
				status, dii_pid, dii_tid_ext, mod_id));

  return (status);
}


/****************************************************************************
 *
 *  Function Name : NAVProcessSrgModule
 *  Description   : Handles SRG arrival and copies SRG into buffer
 *
 *  Input Params  : payload  
 *  Output Params : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
STATUS NAVProcessSrgModule(DSM_PL_NEW_DSMCC_MSG *payload)
{
  STATUS status = ERROR;
  OFS_PL_DSMCC_SRG_ACQUIRED ofs_payload;

  /*Check mod_id of newly arrived module matches that described in DSI*/
  if(f_nav_data.srg_object_ref.ior.object_location.module_id == payload->identity)
  {
    /*Free dynamic buffer for any older SRG existing*/
    NAVDeleteDynamicSrgBuffer();
  
    /*Copy SRG from section memory into the SRG buffer*/
    if(NAVGetSrgFromSectionMemory()==OK)
    {
      f_nav_data.srg_object_ref.acq_status = OBJ_ACQUIRED;
      status = OK;
      ofs_payload.carousel_id = f_nav_data.srg_object_ref.ior.object_location.carousel_id;
      ofs_payload.component_tag = f_nav_data.component_tag;

      PostMsgToOfs(OFS_EV_DSMCC_SRG_ACQUIRED, &ofs_payload, sizeof(OFS_PL_DSMCC_SRG_ACQUIRED));
    }
  }
  else /*Error -Some module arrived before SRG's module arrived*/
  {
    DSMError(DSM_RECOVERABLE_ERROR | NAV_UNSCHEDULED_MOD_ARRIVAL);
  }

  return (status);
}

/****************************************************************************
 *
 *  Function Name : NAVProcessUpdatedModule
 *  Description   : Handles receipt of module that updated SRG may be contained 
 *                  within. If so, copy new SRG to buffer.
 *
 *  Input Params  : payload  
 *  Output Params : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
STATUS NAVProcessUpdatedModule(DSM_PL_NEW_DSMCC_MSG *payload)
{
  STATUS status = ERROR;

  if( (f_nav_data.srg_object_ref.ior.object_location.module_id == payload->identity)&&
      (f_nav_data.srg_object_ref.acq_status == OBJ_AWAITING_MODULE)  )
  {
    /*Copy new SRG from section memory into the SRG buffer*/
    status = NAVProcessSrgModule(payload);
  }

  return (status);
}

/****************************************************************************
 *
 *  Function Name : NAVScheduleModAcqForNewObj
 *  Description   : Process DII, get details of OBJ and then schedule acquisition
 *                  of NEW OBJ - Even if already in cache!!!!!
 *
 *  Input Params  : dii_pid
 *                  dii_tide
 *                  *p_obj_ref
 *  Output Params : 
 *  Changes       : 
 *  Returns       : OK, ERROR
 *    
 ******************************************************************************/
STATUS NAVScheduleModAcqForNewObj(USHORT dii_pid, USHORT dii_tide, DSMCC_OBJECT_REF *p_obj_ref)
{
  USHORT mod_id;
  STATUS internal_status;
  STATUS status = ERROR;

  mod_id = p_obj_ref->ior.object_location.module_id;

  /*Request acquisition of SRG's module*/
  internal_status = NAVAcquireModule(dii_pid, dii_tide, mod_id, p_obj_ref);

  if(internal_status == ACQUIRING_MSG_NOW)
  {
    p_obj_ref->acq_status = OBJ_AWAITING_MODULE;
    status = OK;
  }
  else if(internal_status == MSG_ALREADY_IN_CACHE)
  {
    /*This return can occur if we are in the process of updating and the old
      module containing the OBJ is still in cache, out of date and still open. 
      Therfor tell MCM that as soon as the module containing this object is closed, 
      schedule the acquisition of the new module immediately.
    */
    if(MCMUpdateModuleOnClosure(mod_id, 
                                p_obj_ref->mod_data.es_pid,
                                p_obj_ref->ior.object_location.carousel_id,
                                p_obj_ref->mod_data.version)==OK)
    {
      p_obj_ref->acq_status = OBJ_AWAITING_MODULE;
      status = OK;
    }
  }
 
  return (status);
}


/****************************************************************************
 *
 *  Function Name : NAVScheduleModAcqForObj
 *  Description   : Process DII, get details of OBJ and then schedule acquisition
 *                  of OBJ if not already in cache.
 *
 *  Input Params  : dii_pid
 *                  dii_tide
 *                  *p_obj_ref
 *  Output Params : 
 *  Changes       : 
 *  Returns       : OK, ERROR
 *    
 ******************************************************************************/
STATUS NAVScheduleModAcqForObj(USHORT dii_pid, USHORT dii_tide, DSMCC_OBJECT_REF *p_obj_ref)
{
  USHORT mod_id;
  STATUS intern_status;
  STATUS status = ERROR;

  mod_id = p_obj_ref->ior.object_location.module_id;

  /*Request acquisition of module containing requested object*/
  intern_status = NAVAcquireModule(dii_pid, dii_tide, mod_id, p_obj_ref);
  
  /*If module already in cache*/
  if(intern_status == MSG_ALREADY_IN_CACHE)
  {
    /*Verify object can be found in module OK and post acq to OFS*/
    status = NAVObjectInSectionMemory(p_obj_ref);
  }
  else if(intern_status ==  ACQUIRING_MSG_NOW) /*Acquiring module now*/
  {
   /*Update obj ref state accordingly and place in list*/
    status = NAVObjectNotInSectionMemory(p_obj_ref);
  }

  return(status);
}


/****************************************************************************
 *
 *  Function Name : NAVProcessRequestedObjModule
 *  Description   : Handles requested objects module arrival
 *
 *  Input Params  : payload  
 *  Output Params : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
STATUS NAVProcessRequestedObjModule(DSM_PL_NEW_DSMCC_MSG *payload)
{
  STATUS status = ERROR;

  /*
    Search for objects in list waiting for this module
    For each found; verify obj can be found in mod, call MCMOpenObjInModule(), 
    send msg to APP and then update object's acquisition status 
    accordingly.
  */

  DSMCC_OBJECT_REF *p_obj_ref;
  
  /*Traverse from start to end*/
  p_obj_ref = pf_sentinel_obj_ref;

  if(p_obj_ref->next != END_OF_LINKED_LIST)
  {
    do
    {
     p_obj_ref = p_obj_ref->next;

      /*If request awaiting arrrival of a module*/
      if(p_obj_ref->acq_status == OBJ_AWAITING_MODULE)
      {
        /*If this is the module the object is waiting for*/
        if(payload->identity == GET_LSB_16(p_obj_ref->ior.object_location.module_id))
        {
          NAVObjectInSectionMemory(p_obj_ref);
        }
      }
    }
    while(p_obj_ref->next != END_OF_LINKED_LIST);
  }

  return (status);
}

/****************************************************************************
 *
 *  Function Name : NAVGetSrgFromSectionMemory
 *  Description   : Copies SRG from section memory to a buffer for effiecent 
 *                  subsequent SRG enquiries.
 *
 *  Input Params  :   
 *  Output Params : 
 *  Changes       : 
 *  Returns       : ERROR
 *                  OK
 *    
 ******************************************************************************/
STATUS NAVGetSrgFromSectionMemory(void)
{
  STATUS status = ERROR;
  UBYTE *p_srg_buffer = NULL;

  /*Get information on SRG object e.g. location, size.. etc*/
  if(SIENQGetObjInfoFromMod(&f_nav_data.srg_object_ref, DSM_SI_TIMEOUT) == OK)
  {
    /*Dynamically allocate SRG buffer of size 'f_nav_data.srg_object_ref.obj_data.object_size'*/
    if(CMIMemoryRequest(&f_srg_buffer_tag, 
                        0, 
                        (size_t)f_nav_data.srg_object_ref.obj_data.object_size) == OK)
    {

      /*Lock the buffer*/
      if(CMIMemoryLock(f_srg_buffer_tag, (void**)&p_srg_buffer)==OK)
      {
        /*Copy SRG from section memory to buffer*/
        status = SIENQReadObjContents( &f_nav_data.srg_object_ref,
                                       p_srg_buffer,
                                       f_nav_data.srg_object_ref.obj_data.object_size,
                                       DSM_SI_TIMEOUT);

        /*Unlock buffer as now finished with*/
        CMIMemoryUnlock(f_srg_buffer_tag);
          
        if(status !=OK)
        {
          DSMError(DSM_UNRECOVERABLE_ERROR | NAV_READ_SECTIONS_FAILURE);
        }
      }
      else /*Error -Dynamic memory lock failed*/
      {
        DSMError(DSM_UNRECOVERABLE_ERROR | GEN_DYNAMIC_MEMORY_FAILURE);  
      }
    }
    else /*Error -Dynamic memory request failed*/
    {
      f_srg_buffer_tag =  NULL;
      DSMError(DSM_UNRECOVERABLE_ERROR | GEN_DYNAMIC_MEMORY_FAILURE);  
    }
  }
  else /*Error - SRG not found in this module*/
  {
    DSMError(DSM_UNRECOVERABLE_ERROR | NAV_OBJECT_NOT_FOUND_IN_MOD);
  }

  return (status);
}

/****************************************************************************
 *
 *  Function Name : NAVProcessTimedOutDii
 *  Description   : Processe Time out for requested DII.
 *                  If any objects are awaiting this DII's acquisition then 
 *                  notify OFS that we cannot acquire these objects.
 *                  
 *  Input Params  :   
 *  Output Params : 
 *  Changes       : 
 *  Returns       : OK
 *    
 ******************************************************************************/
STATUS NAVProcessTimedOutDii(DSM_PL_DSMCC_TIMEOUT_MSG *payload)
{
  OFS_PL_DSMCC_OBJECT_NOT_ACQUIRED ofs_payload;
  DSMCC_OBJECT_REF *p_obj_ref;

  /*Traverse from start to end*/
  p_obj_ref = pf_sentinel_obj_ref;

  if(p_obj_ref->next != END_OF_LINKED_LIST)
  {
    do
    {
      p_obj_ref = p_obj_ref->next;

      /*If request awaiting arrrival of a DII*/
      if(p_obj_ref->acq_status == OBJ_AWAITING_DII)
      {
        /*If this is the DII the object is waiting for*/
        if(payload->identity == GET_LSB_16(p_obj_ref->ior.conn_binder.trans_id))
        {
          ofs_payload.object_tag = p_obj_ref->object_tag;
          ofs_payload.status = DSM_CAROUSEL_NOT_AVAILABLE;
          PostMsgToOfs(OFS_EV_DSMCC_OBJECT_NOT_ACQUIRED, &ofs_payload, sizeof(OFS_PL_DSMCC_OBJECT_NOT_ACQUIRED));
        }
      }
    }
    while(p_obj_ref->next != END_OF_LINKED_LIST);
  }

  return (OK);
}

/****************************************************************************
 *
 *  Function Name : NAVProcessTimedOutMod
 *  Description   : Processes Time out for requested Module.
 *                  If any objects are awaiting this module's acquisition then 
 *                  notify OFS that we cannot acquire these objects.
 *                  
 *  Input Params  :   
 *  Output Params : 
 *  Changes       : 
 *  Returns       : OK
 *    
 ******************************************************************************/
STATUS NAVProcessTimedOutMod(DSM_PL_DSMCC_TIMEOUT_MSG *payload)
{
  OFS_PL_DSMCC_OBJECT_NOT_ACQUIRED ofs_payload;
  DSMCC_OBJECT_REF *p_obj_ref;

  /*Traverse from start to end*/
  p_obj_ref = pf_sentinel_obj_ref;

  if(p_obj_ref->next != END_OF_LINKED_LIST)
  {
    do
    {
      p_obj_ref = p_obj_ref->next;

      /*If request awaiting arrrival of a Mod*/
      if(p_obj_ref->acq_status == OBJ_AWAITING_MODULE)
      {
        /*If this is the module the object is waiting for*/
        if(payload->identity == GET_LSB_16(p_obj_ref->ior.object_location.module_id))
        {
          ofs_payload.object_tag = p_obj_ref->object_tag;
          ofs_payload.status = DSM_CAROUSEL_NOT_AVAILABLE;
          PostMsgToOfs(OFS_EV_DSMCC_OBJECT_NOT_ACQUIRED, &ofs_payload, sizeof(OFS_PL_DSMCC_OBJECT_NOT_ACQUIRED));
        }
      }
    }
    while(p_obj_ref->next != END_OF_LINKED_LIST);
  }

  return (OK);
}

/****************************************************************************
 *
 *  Function Name : NAVStartUpComplete
 *  Description   : Start up is complete (SRG acquired) - notify OFS
 *
 *  Input Params  : 
 *  Output Params : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
void NAVStartUpComplete(void)
{
  OFS_PL_DSMCC_START_URL ofs_payload;
  UBYTE start_object_name[MAX_OBJECT_NAME_LENGTH];
  UBYTE carousel_id_string[CAROUSEL_ID_LEN + 2]; /*+2 for  "/" "\0" chars*/
  UBYTE start_object_name_len;
  ULONG dsi_trans_id;
  UBYTE *url_ptr = NULL;
  STATUS status = ERROR;
  
  /*Determine start object name*/
  /*NOTE: Need 1 byte of buffer for null term, hence the -1*/
  if( SIENQGetObjCarouselDetails( &f_nav_data.service_ref,
                                  &dsi_trans_id,
                                  start_object_name,
                                  &start_object_name_len,
                                  (MAX_OBJECT_NAME_LENGTH-1))== OK)
  {
    if((start_object_name_len > 0) && (start_object_name_len < MAX_OBJECT_NAME_LENGTH))
    {
      /*Place NULL terminator at end of string for OFS*/
      start_object_name[start_object_name_len] = 0x00;
      start_object_name_len++;

      /*Need to place "dsmcc:/[carousel_id]/"  at front of URL*/
      start_object_name_len += FULL_OBJECT_NAME_START_INDEX;
    
      /* Request some memory to store the url in */
      if(CMIMemoryRequest(&f_nav_data.url_memory,
                          0,
                          start_object_name_len) == OK)
      {
        /*Lock the memory and get the address */
        status = CMIMemoryLock(f_nav_data.url_memory,
                      (void **)&url_ptr);
      }

      if((status == OK) && (url_ptr != NULL))
      {
        /*Convert Carousel_ID to string*/
#ifdef ENABLE_LP64_SUPPORT
        sprintf((void*)carousel_id_string, "%8.8X/", f_nav_data.srg_object_ref.ior.object_location.carousel_id);
#else
        sprintf((void*)carousel_id_string, "%8.8lX/", f_nav_data.srg_object_ref.ior.object_location.carousel_id);
#endif

        /*Construct URL: "dsmcc:/[carousel_id]/[start_object_name]"*/
        sprintf((void*)url_ptr, (void*)"dsmcc:/");
        strcat((void*)url_ptr, (void*)carousel_id_string);
        strcat((void*)url_ptr, (void*)start_object_name);

        ofs_payload.carousel_id = f_nav_data.srg_object_ref.ior.object_location.carousel_id;
        ofs_payload.service_ref = f_nav_data.service_ref;
        ofs_payload.payload_len = start_object_name_len;
        
        /*Send OFS the trigger*/
        PostMsgToOfs(OFS_EV_DSMCC_START_URL, &ofs_payload, sizeof(OFS_PL_DSMCC_START_URL));

        CMIMemoryUnlock(f_nav_data.url_memory);

        status = OK;

      }
      else
      {
        DSMError(DSM_RECOVERABLE_ERROR|GEN_DYNAMIC_MEMORY_FAILURE);
      }
    }
  }
  
  if(status != OK) 
  {
    /* ULive01107281 - Suppressing DSMCC default start object notification */
#ifndef FEATURE_CORE_SUPPRESS_DSMCC_DEFAULT_START_OBJECT_NOTIFICATION
    /*Error: No start object name defined/ found/ mem allocated for*/ 
    DSMError(DSM_UNRECOVERABLE_ERROR|NAV_NO_START_OBJECT);
#else
    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"NAVStartUpComplete",
               "AVOIDING DSMCC DEFAULT START OBJECT NOTIFICATION enabled "));

#endif /* FEATURE_CORE_SUPPRESS_DSMCC_DEFAULT_START_OBJECT_NOTIFICATION */
  }
#ifdef FEATURE_DEBUG_DIAGNOSTICS
  UpdateInteractiveUrl(url_ptr);
#endif /*  FEATURE_DEBUG_DIAGNOSTICS */
}

/****************************************************************************
 *
 *  Function Name : NAVUpdateComplete
 *  Description   : An update is complete - notify OFS.
 *                  
 *  Input Params  : 
 *  Output Params : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
void NAVUpdateComplete(void)
{
  PostMsgToOfs(OFS_EV_DSMCC_CAROUSEL_UPDATED, NULL, 0);
}

/****************************************************************************
 *
 *  Function Name : NAVDeleteDynamicSrgBuffer
 *  Description   : Free the dynamic memory used for SRG buffer.
 *                  
 *  Input Params  : 
 *  Output Params : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
void NAVDeleteDynamicSrgBuffer(void)
{
  if(f_srg_buffer_tag != NULL)
  {
    CMIMemoryRelease(&f_srg_buffer_tag);
    f_srg_buffer_tag = NULL;
  }
}

/****************************************************************************
 *
 *  Function Name : ConvertDvbMicroSecToNds
 *  Description   : Convert DVB Micro sec timeout to NDS ticks
 *
 *  Input Params  : p_msg_timeout   DVB timeout
 *                 
 *  Output Params : p_msg_timeout   NDS ticks
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
void ConvertDvbMicroSecToNds(ULONG *p_msg_timeout)
{
  /*Ignore conversion if no timeout specified*/
  if(*p_msg_timeout == UNSPECIFIED_DVB_TIMEOUT)
  {
    *p_msg_timeout = NDS_DEFAULT_ACQ_TIMEOUT;
  }
  else 
  {
    /*DVB timeout in microseconds units (1*10e-6) */
    /*NDS ticks in 10 millisecond units (1*10e-2) */
    *p_msg_timeout = (ULONG)(*p_msg_timeout / 10000); /* (1*10e-4) */ 
  }
}


/****************************************************************************
 *
 *  Function Name : NAVCreateLinkedObjRef
 *  Description   : Dynamically creates a linked object reference
 *                  NOTE: All linked list editing in DSM thread only!
 *                  
 *
 *  Input Params  : 
 *                 
 *  Output Params : pp_obj_ref     pointer to dynamically allocated dsm obj ref
 *  Changes       : 
 *  Returns       : OK, ERROR
 *    
 ******************************************************************************/
STATUS NAVCreateLinkedObjRef(DSMCC_OBJECT_REF **pp_obj_ref)
{
  STATUS status = ERROR;

  /*Dynamically create DSMCC object reference*/
  *pp_obj_ref = APIPseudoMalloc(sizeof(DSMCC_OBJECT_REF));

  if(*pp_obj_ref != NULL)
  {
    pf_last_obj_ref->next = *pp_obj_ref;
   
    (*pp_obj_ref)->next = END_OF_LINKED_LIST;
    (*pp_obj_ref)->previous = pf_last_obj_ref;
    pf_last_obj_ref = *pp_obj_ref;

    status = OK;
  }
  else /*Error: Dynamic memory allocation error*/
  {
    DSMError(DSM_RECOVERABLE_ERROR|GEN_DYNAMIC_MEMORY_FAILURE);
  }

  return (status);
}


/****************************************************************************
 *
 *  Function Name : NAVDeleteLinkedObjRef
 *  Description   : Deletes dynamically allocated obj ref from linked list
 *                  NOTE: All linked list editing in DSM thread only!
 *                  
 *
 *  Input Params  : p_obj_ref     Ptr to obj ref to delete
 *                 
 *  Output Params : 
 *  Changes       : 
 *  Returns       : OK, ERROR
 *    
 ******************************************************************************/
STATUS NAVDeleteLinkedObjRef(DSMCC_OBJECT_REF *p_obj_ref)
{
  STATUS status = ERROR;

  /*Verfify this ref as unrecoverable error may have previously freed all refs*/
  if(NAVVerifyObjectRefLink(p_obj_ref) == OK)
  {
    p_obj_ref->previous->next = p_obj_ref->next;

    if(p_obj_ref->next != END_OF_LINKED_LIST)
    {
      p_obj_ref->next->previous = p_obj_ref->previous;
    }
    else
    {
      pf_last_obj_ref = p_obj_ref->previous;
    }

    /*Delete any allocated memory for the object name*/
    if(p_obj_ref->object_name_tag != NULL)
    {
      CMIMemoryRelease(&p_obj_ref->object_name_tag); /*Memory allocated for requested object name in DSMRequestDsmccObject()*/
    }

    /*Make sure that this ref will definetely fail NAVVerifyObjectRefLink() if tried again*/
    memset((void*)p_obj_ref, 0, sizeof(DSMCC_OBJECT_REF));
    APIPseudoFree(p_obj_ref);

    status = OK;
  }
  
  return (status);
}

/****************************************************************************
 *
 *  Function Name : NAVDeleteAllLinkedObjRefs
 *  Description   : Delete all dynamically allocated object references
 *                  NOTE: All linked list editing in DSM thread only!
 *                 
 *
 *  Input Params  : 
 *                 
 *  Output Params : 
 *  Changes       : 
 *  Returns       : 
 *    
 ******************************************************************************/
void NAVDeleteAllLinkedObjRefs(void)
{
  DSMCC_OBJECT_REF *p_obj_ref;
  DSMCC_OBJECT_REF *p_obj_target;
  
  /*Traverse from end to start, deleting records on the way*/
  p_obj_ref = pf_last_obj_ref;

  while(p_obj_ref != pf_sentinel_obj_ref)
  {
    p_obj_target = p_obj_ref;
    p_obj_ref = p_obj_ref->previous;
   
    /*Delete any allocated memory for the object name*/
    if(p_obj_target->object_name_tag != NULL)
    {
      CMIMemoryRelease(&p_obj_target->object_name_tag); /*Memory allocated for requested object name in DSMRequestDsmccObject()*/
    }

    /*Make sure that this ref will definetely fail NAVVerifyObjectRefLink() if tried again*/
    memset((void*)p_obj_target, 0, sizeof(DSMCC_OBJECT_REF));
    APIPseudoFree(p_obj_target);
  }

  /*Sentinel now one and only reference*/
  pf_sentinel_obj_ref->next = END_OF_LINKED_LIST;
  pf_last_obj_ref = pf_sentinel_obj_ref;
  
}


/****************************************************************************
 *
 *  Function Name : NAVVerifyObjectRefLink
 *  Description   : Verify Object Ref
 * 
 *  Input Params  : 
 *                 
 *  Output Params : 
 *  Changes       : 
 *  Returns       : OK, NOT_OK
 *    
 ******************************************************************************/
STATUS NAVVerifyObjectRefLink(DSMCC_OBJECT_REF *p_obj_ref)
{
  STATUS status = NOT_OK;

  if(p_obj_ref != NULL)
  {
    /*Confirm next and previous link integrity*/
    if(p_obj_ref != pf_sentinel_obj_ref)
    {
      if(p_obj_ref->previous->next == p_obj_ref)
      {
        if(p_obj_ref->next == END_OF_LINKED_LIST)
        {
          status = OK;
        }
        else if(p_obj_ref->next->previous == p_obj_ref)
        {
          status = OK;
        }
      }
    }
  }

  return (status);
}


/****************************************************************************
 *
 *  Function Name : NAVGetObjectRefFromObjTag
 *  Description   : Given an object tag, get dsm object reference.
 *   
 *  Input Params  : 
 *                 
 *  Output Params : 
 *  Changes       : 
 *  Returns       : OK, NOT_OK
 *    
 ******************************************************************************/

STATUS NAVGetObjectRefFromObjTag(OBJ_TAG object_tag, DSMCC_OBJECT_REF **pp_matched_obj_ref)
{
  STATUS status = NOT_OK;
  DSMCC_OBJECT_REF *p_obj_ref;

  /*Traverse from end to start*/
  p_obj_ref = pf_last_obj_ref;

  while(p_obj_ref != pf_sentinel_obj_ref)
  {
    if(p_obj_ref->object_tag == object_tag)
    {
      *pp_matched_obj_ref = p_obj_ref;
      status = OK;
      break;
    }
    else
    {
      p_obj_ref = p_obj_ref->previous;
    }
  }

  return (status);
}


/****************************************************************************
 *
 *  Function Name : NAVServiceLinkedObjRefs
 *  Description   : Go through list of object requests pending and kick off 
 *                  acquisition process. 
 *                  The acquistion process will have been halted while an 
 *                  update occured.
 *   
 *  Input Params  : 
 *                 
 *  Output Params : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
void NAVServiceLinkedObjRefs(void)
{
  DSMCC_OBJECT_REF *p_obj_ref;

  /*Traverse from end to start*/
  p_obj_ref = pf_last_obj_ref;

  while(p_obj_ref != pf_sentinel_obj_ref)
  {
    /*If we do not have the object*/
    if(p_obj_ref->acq_status != OBJ_ACQUIRED)
    {
      /*Reset acq status*/
      p_obj_ref->acq_status = OBJ_AWAITING_SRG;
    
      /*Acquire the object*/
      NAVRequestObject(p_obj_ref);    
      
      p_obj_ref = p_obj_ref->previous;
    }
  }
}

