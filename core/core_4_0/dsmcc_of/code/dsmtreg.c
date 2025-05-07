/*****************************************************************************
*  Copyright (c) 2000  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core 3
*  Task/Module Name    :    DSMCC
*  File Name           :    DsmTReg.c
*  Author              :    Nick Howroyd
*  Originated          :
*
*  Description         :    Handles Registered triggers
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.6  $$Author:   MCKEER  $$Date:   Jul 02 2003 13:04:14  $
*
******************************************************************************/

#include "type.h"
#include "apitype.h"
#include "apiofs.h"

/*HDI includes*/
#include "hditype.h"

#include "cmi_cmm.h"
#include "ucos.h"
#ifdef HTTPC_USED
#include "ip_util.h"
#endif
#include "ofs.h"
#include "ofsevent.h"
#include "dsmevent.h"
#include "dsmtask.h"
#include "dsm_pu_of.h"
#include "dsm_nq_of.h"
#include "dsm_err.h"
#include "dsmccdbm_of.h"
#include "dsmmcm.h"
#include "dsmtreg.h"

/*Internal data*/
static TRIGGER_STATE f_trig_state;
static ULONG f_next_trigger_id;             /*ID for trigger to look for next*/
static ULONG f_trigger_loop_version;        /*Present trigger loop version*/
static USHORT f_trg_pid = PID_NOT_PRESENT;  /*PID trigger table presetnly on*/

/*Local function prototypes*/
static STATUS ProcessNdsTriggerTablesTrgLoopForAllAtvefTrgs(USHORT trg_pid, ULONG trigger_loop_version, ULONG new_highest_trigger_id);
static STATUS EnableTriggerTableAcq(USHORT pid);
static STATUS DisableTriggerTableAcq(void);
static void ResetAllTriggerData(void);


/*******************************************************************************
 *
 *  Function Name : TRGEnableAtvefTriggers
 *  Description   : Initialise Trigger Handler
 *
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
void TRGEnableAtvefTriggers(DSM_PL_ENABLE_TRIGGER_HANDLER *payload)
{
  /*Initialise registration data*/
  ResetAllTriggerData();

  /*Acquire the trigger table*/
  if(EnableTriggerTableAcq(payload->es_pid) == OK)
  {
    f_trig_state = TRG_START_UP_AWAITING_TT;
  }
}

/*******************************************************************************
 *
 *  Function Name : TRGDisableAtvefTriggers
 *  Description   : Disable Trigger Handler
 *
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
void TRGDisableAtvefTriggers(void)
{
  /*Deschedule the Trigger Table*/
  DisableTriggerTableAcq();

  /*Re-initialise all globals*/
  ResetAllTriggerData();
}


/******************************************************************************
*
*  Function Name : TRGNdsTriggerTableAcquired
*  Description   : Handle for new NDS Trigger Table acquistion
*                  
*  Parameters    : payload
*  Changes       :
*  Returns       :           
*    
******************************************************************************/
void TRGNdsTriggerTableAcquired(DSM_PL_NEW_DSMCC_MSG *payload)
{
  ULONG highest_trigger_id = f_next_trigger_id;
  ULONG trigger_loop_version = f_trigger_loop_version;
  USHORT number_of_table_triggers = 0;

  /*Get details about the NDS Trigger Table*/
  if(SIENQGetAtvefTriggerTableDetails(payload->es_pid,
                                      TRIGGER_TABLE_ID_EXT,
                                      &trigger_loop_version,
                                      &highest_trigger_id,
                                      &number_of_table_triggers,
                                      DSM_SI_TIMEOUT) == OK)
  {
    switch(f_trig_state)
    {
      case TRG_START_UP_AWAITING_TT:

        /*Store this information so only new triggers are acted upon in next table*/
        f_trig_state = TRG_RUNNING;
        f_trigger_loop_version = trigger_loop_version;
        if(number_of_table_triggers > 0)
        {
          f_next_trigger_id = highest_trigger_id + 1;
        }
        break;
        
      case TRG_RUNNING:
      
        if(trigger_loop_version > f_trigger_loop_version)
        {
          /*Process the new Triggers present in the new table*/
          if(number_of_table_triggers > 0)
          {
            ProcessNdsTriggerTablesTrgLoopForAllAtvefTrgs(payload->es_pid,
                                                          trigger_loop_version,
                                                          highest_trigger_id);
          }
        }
        else if(trigger_loop_version < f_trigger_loop_version)
        {
          /*Assume an event boundary has occured*/
          /*Process all triggers in this table for the new event*/
          f_trigger_loop_version = 0;
          f_next_trigger_id = 0;

          if(number_of_table_triggers > 0)
          {
            ProcessNdsTriggerTablesTrgLoopForAllAtvefTrgs(payload->es_pid,
                                                          trigger_loop_version,
                                                          highest_trigger_id);
          }
        }
        break;
        
      default:
        DSMError(DSM_RECOVERABLE_ERROR|TRG_UNRECOGNISED_STATE);
        break;
    }
  }
  else
  {
    DSMError(DSM_RECOVERABLE_ERROR|TRG_DETAILS_SIENQ_FAILURE);
  }
}

/******************************************************************************
*
*  Function Name : ResetAllTriggerData
*  Description   : Reset all filescope gloabal
*                  
*  Parameters    :
*  Changes       :
*  Returns       :           
*    
******************************************************************************/
static void ResetAllTriggerData(void)
{
  f_trig_state = TRG_SLEEPING;
  f_next_trigger_id = 0;
  f_trigger_loop_version = 0;
  f_trg_pid = PID_NOT_PRESENT;
}

/******************************************************************************
*
*  Function Name : ProcessNdsTriggerTablesTrgLoopForAllAtvefTrgs
*  Description   : Processes the trigger table for all instances of ATVEF triggers.
*                  
*  Parameters    : trg_pid
*                  trigger_tag 
*                  new_highest_trigger_id
*  Changes       :
*  Returns       : OK, ERROR         
*    
******************************************************************************/
static STATUS ProcessNdsTriggerTablesTrgLoopForAllAtvefTrgs(USHORT trg_pid,
                                                            ULONG trigger_loop_version,
                                                            ULONG new_highest_trigger_id)
{
  STATUS status = OK;
  OFS_PL_TRG_ATVEF_TRIGGER ofs_pld;
  ATVEF_TRIGGER_DATA *p_new_trg_list;
  USHORT new_number_of_triggers;
  USHORT i;
  
  /*If the Trigger Table loop is new*/
  if(f_trigger_loop_version != trigger_loop_version)
  {
    /*Update global so we do not process this version again*/
    f_trigger_loop_version = trigger_loop_version;
    
    /*Process new entries resident in the Trigger Table*/

    /*Determine the number of new triggers in the Trigger Table*/
    /*Assume qualifier does not wrap around!*/
    if(new_highest_trigger_id >= f_next_trigger_id)
    {
      /* must add one to account that trigger_id starts at zero */
      new_number_of_triggers = (USHORT)(new_highest_trigger_id - f_next_trigger_id + 1);

      /*Allocate some memory to extract new triggers from the Trigger Table*/
      p_new_trg_list = APIPseudoMalloc((size_t)(sizeof(ATVEF_TRIGGER_DATA) * new_number_of_triggers));

      if(p_new_trg_list != NULL)
      {
        if(SIENQGetAtvefTriggersFromTriggerTable(trg_pid, 
                                                 TRIGGER_TABLE_ID_EXT,
                                                 p_new_trg_list, 
                                                 &new_number_of_triggers,
                                                 f_next_trigger_id,
                                                 DSM_SI_TIMEOUT) == OK)
        { 
          for(i=0;i<new_number_of_triggers;i++)
          {
            /* copy into correct structure for event */
            ofs_pld.version = p_new_trg_list[i].version;
            ofs_pld.payload_len = p_new_trg_list[i].payload_len;

            /*Fire off the new trigger*/
            PostMsgToOfs(OFS_EV_TRG_ATVEF_TRIGGER,
                         &ofs_pld,
                         sizeof(OFS_PL_TRG_ATVEF_TRIGGER));
          }
          /*Update global*/
          f_next_trigger_id = new_highest_trigger_id + 1;
        }
        else
        {
          DSMError(DSM_RECOVERABLE_ERROR|TRG_TRIGGER_SIENQ_FAIL);
          status = ERROR;
        }
        APIPseudoFree(p_new_trg_list);
      }
      else
      {
        DSMError(DSM_RECOVERABLE_ERROR|GEN_DYNAMIC_MEMORY_FAILURE);
        status = ERROR;
      }
    }
  }
  return (status);
}

/******************************************************************************
*
*  Function Name : EnableTriggerTableAcq
*  Description   : Schedule acquisition of trigger table
*                  
*  Parameters    : 
*  Changes       :
*  Returns       : OK, ERROR           
*    
******************************************************************************/
static STATUS EnableTriggerTableAcq(USHORT trg_pid)
{
  STATUS status = ERROR;

  /*Determine PID of the Trigger Table*/
  if(MCMDSMCCAcquireMsg(trg_pid,
                        NDS_TRIGGER_MSG,
                        TRIGGER_TABLE_ID_EXT,
                        (USHORT)NDS_DEFAULT_ACQ_TIMEOUT,
                        TRUE,
                        DSM_DSI_DII_DEFAULT_SIZE,
                        DSM_DDB_BLOCK_SIZE,
                        DSM_INDIVIDUAL_SUBTABLE_REQUEST) == OK)
  {
    status = OK;
    f_trg_pid = trg_pid; /*Need to know this for De-schedule (store in filescope)*/
  }
  else
  {
    DSMError(DSM_RECOVERABLE_ERROR | TRG_SCHED_ACQ_FAILURE);
  }

  return (status);
}

/******************************************************************************
*
*  Function Name : DisableTriggerTableAcq
*  Description   : Disables acquisition of trigger table
*                  
*  Parameters    : 
*  Changes       :
*  Returns       : OK, ERROR           
*    
******************************************************************************/
static STATUS DisableTriggerTableAcq(void)
{
  STATUS status = ERROR;

  /*f_trg_pid is initialised to zero so if still zero then no 
    trigger table could have been scheduled*/
    
  if(f_trg_pid != PID_NOT_PRESENT)
  {
    if(DSMCCDisableMsg(f_trg_pid, 
                       NDS_TRIGGER_MSG, 
                       TRIGGER_TABLE_ID_EXT,
                       DSM_INDIVIDUAL_SUBTABLE_REQUEST) == OK)
    {
      status = OK;
      f_trg_pid = PID_NOT_PRESENT;
    }
    else
    {
      DSMError(DSM_RECOVERABLE_ERROR | TRG_DESCHED_ACQ_FAILURE);
    }
   
  }
  return (status);
}

/******************************************************************************
*
*  Function Name : TRGReadAtvefTriggerPayload
*  Description   : OFS Read an ATVEF trigger payload 
*                  
*  Parameters    : ULONG tag
*                : UBYTE *ptr
*                : payload_len
*
*  Changes       :
*  Returns       : OK, ERROR           
*    
******************************************************************************/
STATUS TRGReadAtvefTriggerPayload(ULONG trigger_id, UBYTE *ptr, UBYTE ptr_len)
{
  STATUS status = ERROR;
    
  if(f_trig_state == TRG_RUNNING)
  {
    if(SIENQGetAtvefTriggerPayload(f_trg_pid, 
                                   TRIGGER_TABLE_ID_EXT,
                                   trigger_id, 
                                   ptr,
                                   ptr_len,
                                   DSM_SI_TIMEOUT) == OK)
    {
      status = OK;
    }
    else
    {
      DSMError(DSM_RECOVERABLE_ERROR | TRG_TRIGGER_SIENQ_FAIL);
    }
  }
  else
  {
    DSMError(DSM_RECOVERABLE_ERROR | TRG_SCHED_ACQ_FAILURE);
    status = ERROR;
  }
  return(status);
}
