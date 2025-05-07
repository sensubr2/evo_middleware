/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DB Manager: Table
*  File Name           :  table.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  Gemeric methods of TABLE_CLASS. Every instantation
*                         will have some of these methods and some private
*                         methods.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.31  $$Author:   rameshbabup  $$Date:   Jul 19 2007 15:00:34  $
*
******************************************************************************/

/*ANSI includes */
#include <stdio.h>
#include <string.h>

/*General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/*HDI Includes */
#include "hditype.h"
#include "hdisectn.h"
#include "device.h"
#include "hdifront.h"
#include "hdidemux.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/*API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apixdbg.h"

#ifdef HBBTV_AIT_SUPPORT
#include "api_ait.h"
#endif /* HBBTV_AIT_SUPPORT */

#ifdef ENABLE_SECTION_FILTER_SUPPORT
#include "apisectn.h"
#endif 

/*Intermodule includes */
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "sienq.h"
#include "core_cfg.h"
#include "si_nq.h"
#include "ca_core.h"
#include "enqutils.h"
#include "dvb.h"

/*Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "pmt_tb.h"
#if defined (ENABLE_EITPF_OTHERS_SUPPORT) || defined (EITSC_OPEN_FILTER_MONITORING)
#include "ts_db.h"
#include "svc_db.h"
#include "ts_clnt_db.h"
#endif /* EITSC_OPEN_FILTER_MONITORING/ENABLE_EITPF_OTHERS_SUPPORT */
#include "sdt_tb.h"
#include "sdta_tb.h"
#include "eitpf_tb.h"
#include "eitsc_tb.h"
#ifdef SKEVT_B_SCHEDULE
#include "skevtb_tb.h"
#endif
#include "eitrf_tb.h"
#include "cdt_tb.h"
#include "bat_tb.h"
#include "pdt_tb.h"
#include "tdt_tb.h"
#include "tot_tb.h"
#include "nit_tb.h"
#include "allocwdg.h"
#include "coredbg.h"
#include "pdt_st.h"
#ifdef DSMCC_USED
#ifdef CORE_DSMCC_OPEN_FILTER
#include "dsmcc_tb_of.h"
#include "dsmcc_st_of.h"
#else
#include "dsmcc_tb.h"
#include "dsmcc_st.h"
#endif /* CORE_DSMCC_OPEN_FILTER */

#endif /*(DSMCC_USED)*/
#include "freelist.h"
#include "schduler.h"
#include "dbman.h"
#ifdef AZ_MODULE
#include "lmt_tb.h"
#include "smt_tb.h"
#include "emt_tb.h"
#endif

#ifdef PPV_MULTIOFFER_SUPPORT
#include "moe_tb.h"
#include "moo_tb.h"
#include "mox_tb.h"
#include "moc_tb.h"
#endif /* PPV_MULTIOFFER_SUPPORT */

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
#include "eitpfo_tb.h"
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */

#ifdef ENABLE_MHC_SUPPORT
#include "mhcmwif.h"
#include "mhc_tb.h"
#include "mhc_st.h"
#endif /* ENABLE_MHC_SUPPORT */
#ifdef NORTH_AMERICAN_CABLE
#include "dea_tb.h"
#include "pdt_st.h"
#endif /* NORTH_AMERICAN_CABLE */

#ifdef OCT_USED
#include "oct_tb.h"
#endif

#ifdef HBBTV_AIT_SUPPORT
#include "ait_tb.h"
#endif /* HBBTV_AIT_SUPPORT */

#ifdef ENABLE_SCTE_SUBTITLES
#include "dbmevent.h"
#include "sctesub_tb.h"
#endif

#ifdef ENABLE_ATSC_SUPPORT
#include "tvct_tb.h"
#endif

#ifdef ENABLE_SECTION_FILTER_SUPPORT
#include "apitb_tb.h"
#endif

/* List of PSI/SI Other Tables */
typedef enum
{
    NIT_OTHER,
    EIT_SCHED_OTHER,
    EIT_PF_OTHER,
    EIT_REF_OTHER,
    TOTAL_NUMBER_OF_OTHERS_TABLE_TYPES
} OTHER_TABLE_TYPE;

/*Local variables*/

/* Assign default pid value otherwise assign 0xFFFF */
static USHORT table_pids [ TOTAL_NUMBER_OF_TABLE_TYPES ] = {
                                                                0xFFFF,     /* PMT */
                                                                PID_PAT,    /* PAT */
                                                                PID_CAT,    /* CAT */
                                                                PID_NIT,    /* NIT */
                                                                PID_SDT,    /* SDT */
                                                                PID_BAT,    /* BAT */
                                                                PID_EIT,    /* EIT_SCHED */
                                                                PID_EIT,    /* EIT_PF */
                                                                PID_TDT,    /* TDT */
                                                                0xFFFF,     /* CDT */
                                                                PID_PDT,    /* PDT */
                                                                PID_TDT,    /* TOT */
                                                                PID_EIT,    /* EIT_REF */
                                                                0xFFFF,     /* DSMCC */
                                                                PID_SDT,    /* SDTA */
                                                                PID_DEA,    /* DEA */
                                                                PID_LMT,    /* LMT */
                                                                PID_SMT,    /* SMT */
                                                                PID_EMT,    /* EMT */
                                                                PID_OCT,    /* OCT */
                                                                PID_MOE,    /* MOE */
                                                                PID_MOO,    /* MOO */
                                                                PID_MOX,    /* MOX */
                                                                PID_MOC,    /* MOC */
                                                                PID_EIT,    /* EIT_PFO */
                                                                0xFFFF,     /* MHC */
                                                                PID_NDS_PDT,/* NDS_PDT_PID */
                                                                0xFFFF,     /* AIT */
                                                                0xFFFF,     /* SCTE-SUB */
                                                                PID_TVCT,    /* TVCT */
                                                                PID_SKEVTB   /*SKEVT B*/
                                                            };

/* Array of DVB std pids that are constant thorugh out. */
const USHORT dvb_std_table_pids [ TOTAL_NUMBER_OF_TABLE_TYPES ] = {
                                                                0xFFFF,     /* PMT */
                                                                PID_PAT,    /* PAT */
                                                                PID_CAT,    /* CAT */
                                                                PID_NIT,    /* NIT */
                                                                PID_SDT,    /* SDT */
                                                                PID_BAT,    /* BAT */
                                                                PID_EIT,    /* EIT_SCHED */
                                                                PID_EIT,    /* EIT_PF */
                                                                PID_TDT,    /* TDT */
                                                                0xFFFF,     /* CDT */
                                                                PID_PDT,    /* PDT */
                                                                PID_TDT,    /* TOT */
                                                                PID_EIT,    /* EIT_REF */
                                                                0xFFFF,     /* DSMCC */
                                                                PID_SDT,    /* SDTA */
                                                                PID_DEA,    /* DEA */
                                                                PID_LMT,    /* LMT */
                                                                PID_SMT,    /* SMT */
                                                                PID_EMT,    /* EMT */
                                                                PID_OCT,    /* OCT */
                                                                PID_MOE,    /* MOE */
                                                                PID_MOO,    /* MOO */
                                                                PID_MOX,    /* MOX */
                                                                PID_MOC,    /* MOC */
                                                                PID_EIT,    /* EIT_PFO */
                                                                0xFFFF,     /* MHC */
                                                                PID_NDS_PDT,/* NDS_PDT_PID */
                                                                0xFFFF,     /* AIT */
                                                                0xFFFF,     /*SCTE_SUB*/
                                                                PID_TVCT,    /* TVCT */
                                                                0xFFFF
                                                            };


/* Assign default pid value otherwise assign 0xFFFF */
static USHORT table_timeouts [ TOTAL_NUMBER_OF_TABLE_TYPES ] = {
                                                                AWD_PMT_TIMEOUT, /* PMT */
                                                                AWD_PAT_TIMEOUT, /* PAT */
                                                                AWD_CAT_TIMEOUT, /* CAT */
                                                                AWD_NIT_ACTUAL_TIMEOUT, /* NIT */
                                                                AWD_SDT_OTHER_TIMEOUT, /* SDT */
                                                                AWD_BAT_TIMEOUT, /* BAT */
                                                                AWD_EIT_SC_DAYS_0_7_TIMEOUT, /* EIT_SCHED */
                                                                AWD_EIT_PF_ACTUAL_TIMEOUT, /* EIT_PF */
                                                                AWD_TDT_TIMEOUT, /* TDT */
                                                                AWD_INVALID_TIMEOUT, /* CDT */
                                                                AWD_PDT_TIMEOUT, /* PDT */
                                                                AWD_TOT_TIMEOUT, /* TOT */
                                                                AWD_EIT_PF_ACTUAL_TIMEOUT, /* EIT_REF */
                                                                AWD_INVALID_TIMEOUT, /* DSMCC */
             /*CAUTION : SDTA is dummy. only SDT is valid */    AWD_SDT_ACTUAL_TIMEOUT, /* SDTA */
                                                                AWD_DEA_TIMEOUT, /* DEA */
                                                                AWD_LMT_TIMEOUT, /* LMT */
                                                                AWD_SMT_TIMEOUT, /* SMT */
                                                                AWD_EMT_TIMEOUT, /* EMT */
                                                                AWD_OCT_TIMEOUT, /* OCT */
                                                                AWD_MOE_TIMEOUT, /* MOE */
                                                                AWD_MOO_TIMEOUT, /* MOO */
                                                                AWD_MOX_TIMEOUT, /* MOX */
                                                                AWD_MOC_TIMEOUT, /* MOC */
                                                                AWD_EIT_PF_OTHER_TIMEOUT,
                                                                AWD_INFINITE_TIMEOUT, /* MHC */
                                                                AWD_PDT_TIMEOUT, /* Bug : Put proper PID_NDS_PDT Timeout value */
                                                                AWD_AIT_TIMEOUT, /* AIT */
                                                                AWD_INFINITE_TIMEOUT, /* SCTE-27 Subtitles */
                                                                AWD_TVCT_TIMEOUT, /*TVCT*/
                                                                AWD_SKEVTB_TIMEOUT, /*SKEVT B*/
                                                                AWD_INFINITE_TIMEOUT /* SCTE_35_RULE_SPLICE For substitution*/
                                                           };

static  USHORT other_table_timeouts [ TOTAL_NUMBER_OF_OTHERS_TABLE_TYPES ] = {
                                                                  AWD_INVALID_TIMEOUT,  /* NIT_OTHER*/
                                                                  AWD_INVALID_TIMEOUT,  /*EIT_SCHED_OTHER*/
                                                                  AWD_EIT_PF_OTHER_TIMEOUT, /* EIT_PF_OTHER*/
                                                                  AWD_EIT_REF_OTHER_TIMEOUT,/* EIT_REF_OTHER*/
                                                           };



static void CheckAndInitSubTable(SUB_TABLE *sub_table, UBYTE table_id, USHORT pid);
static USHORT FindMinimalSectionLength(TABLE_ID_COMBINATIONS tid_combination);
extern STATUS XCGetXconnByType (XCONNECTION *xconnection,  XCONNTYPE xconn_type);

#ifdef AZ_MODULE
extern SERVICE_MODULE_TABLE service_module_table;
extern LANG_MODULE_TABLE language_module_table;
extern EVENT_MODULE_TABLE event_module_table;
#endif /* AZ_MODULE */

extern CORE_CONFIG_PARAMS core_config_params;

typedef TABLE* (*TableMatch_Handlers)(UBYTE table_id);

static TABLE* FindTOTMatchTableID(UBYTE table_id);
static TABLE* FindNITMatchTableID(UBYTE table_id);
static TABLE* FindSDTMatchTableID(UBYTE table_id);
static TABLE* FindBATMatchTableID(UBYTE table_id);
static TABLE* FindEITPFMatchTableID(UBYTE table_id);
#ifndef CORE_DISABLE_DVBSI
static TABLE* FindEITSCMatchTableID(UBYTE table_id);
#endif /* !CORE_DISABLE_DVBSI */
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
static TABLE* FindEITPFOMatchTableID(UBYTE table_id);
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
static TABLE* FindTDTMatchTableID(UBYTE table_id);
static TABLE* FindMHCMatchTableID(UBYTE table_id);
static TABLE* FindPDTMatchTableID(UBYTE table_id);
static TABLE* FindAITMatchTableID(UBYTE table_id);
#ifdef ENABLE_SECTION_FILTER_SUPPORT
static STATUS CalculateTableSize(SUB_TABLE *subtable, ULONG *size);
static STATUS TableSize(TABLE_TYPE table, TID_EXTENSIONS tid_extensions, ULONG* size, XCONNECTION xconn, USHORT timeout);
static STATUS CopyTableData(SECTION *section, ULONG* length, UBYTE* data);
#endif /*ENABLE_SECTION_FILTER_SUPPORT*/

#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
extern ULONG CLIENT_GetStreamAuxPrivateDataTimeout(void);
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */

static TableMatch_Handlers  f_SI_TableMatch[] = {
                                                    FindTOTMatchTableID,
                                                    FindNITMatchTableID,
                                                    FindSDTMatchTableID,
                                                    FindBATMatchTableID,
                                                    FindEITPFMatchTableID,
#ifndef CORE_DISABLE_DVBSI
                                                    FindEITSCMatchTableID,
#endif /* !CORE_DISABLE_DVBSI */
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
                                                    FindEITPFOMatchTableID,
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
                                                    FindTDTMatchTableID,
                                                    FindMHCMatchTableID,
                                                    FindPDTMatchTableID,
                                                    FindAITMatchTableID,
                                                    NULL
                                                  };


/*******************************************************************************
 *
 *  Function Name : InitialiseTables
 *  Description   : Function called before the DBM task is running to initialise
 *                  all the tables, mainly the semaphores to control the access.
 *
 *  Parameters    : none
 *  Changes       : all tables
 *  Returns       : none
 *
 ******************************************************************************/
void InitialiseTables(void)
{
    (*table_pmt.class->Initialise)((TABLE *)&table_pmt);
    (*table_pat.class->Initialise)(&table_pat);
    (*table_nit.class->Initialise)((TABLE *)&table_nit);
    (*table_sdt.class->Initialise)((TABLE *)&table_sdt);
    (*table_sdta.class->Initialise)((TABLE *)&table_sdta);
    (*table_eit_pf.class->Initialise)((TABLE *)&table_eit_pf);
#ifndef CORE_DISABLE_DVBSI
    (*table_eit_sc.class->Initialise)((TABLE *)&table_eit_sc);
#endif /* !CORE_DISABLE_DVBSI */
#ifdef SKEVT_B_SCHEDULE
    (*table_skevtb_sc.class->Initialise)((TABLE *)&table_skevtb_sc);
#endif /* SKEVT_B_SCHEDULE */
    (*table_eit_ref.class->Initialise)((TABLE*)&table_eit_ref); /*MDC080197*/
    (*table_bat.class->Initialise)((TABLE *)&table_bat);
    (*table_cdt.class->Initialise)((TABLE *)&table_cdt);
    (*table_tdt.class->Initialise)(&table_tdt);
    (*table_tot.class->Initialise)((TABLE *)&table_tot);
    (*table_pdt.class->Initialise)((TABLE *)&table_pdt);

#ifdef VG_SESSION_SUPPORT
    (*table_cat.class->Initialise)((TABLE *)&table_cat);
#endif

#ifdef HBBTV_AIT_SUPPORT
    (*table_ait.class->Initialise)((TABLE *)(void *)&table_ait);
#endif /* HBBTV_AIT_SUPPORT */

#ifdef DSMCC_USED
    (*table_dsmcc.class->Initialise)((TABLE *)&table_dsmcc);
#endif  /*(DSMCC_USED)*/
#ifdef NORTH_AMERICAN_CABLE
    (*table_dea.class->Initialise)(&table_dea);
#endif /* NORTH_AMERICAN_CABLE */
#ifdef AZ_MODULE
    (*language_module_table.class->Initialise)((TABLE *)&language_module_table);
    (*service_module_table.class->Initialise)((TABLE*)&service_module_table);
    (*event_module_table.class->Initialise)((TABLE*)&event_module_table);
#endif

#ifdef OCT_USED
    (*oob_configuration_table.class->Initialise)((TABLE*)&oob_configuration_table);
#endif

#ifdef PPV_MULTIOFFER_SUPPORT
    (*table_moe.class->Initialise)((TABLE *)&table_moe);
    (*table_moo.class->Initialise)((TABLE *)&table_moo);
    (*table_mox.class->Initialise)((TABLE *)&table_mox);
    (*table_moc.class->Initialise)((TABLE *)&table_moc);
#endif /* PPV_MULTIOFFER_SUPPORT */
#ifdef ENABLE_EITPF_OTHERS_SUPPORT
    (*table_eit_pfo.class->Initialise)((TABLE *)&table_eit_pfo);
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
#ifdef ENABLE_MHC_SUPPORT
    (*table_mhc.class->Initialise)((TABLE *)&table_mhc);
#endif /* ENABLE_MHC_SUPPORT */

#ifdef ENABLE_SCTE_SUBTITLES
    (*table_scte_subtitles.class->Initialise)((TABLE *)(void *)&table_scte_subtitles);
#endif /* HBBTV_AIT_SUPPORT */

#ifdef ENABLE_ATSC_SUPPORT
    (*table_tvct.class->Initialise)(&table_tvct);
#endif
   
#ifdef ENABLE_SECTION_FILTER_SUPPORT
    (*table_apit.class->Initialise)((TABLE *)&table_apit);
#endif
}


/*******************************************************************************
 *
 *  Function Name : InitialiseTable
 *  Description   : Generic function to initialise a table. It initialise the
 *                  semaphore. It should be called by every tables although
 *                  they can have extra code in their own initialisation
 *                  function
 *
 *  Parameters    : TABLE *self
 *  Changes       : self
 *  Returns       : none
 *
 ******************************************************************************/
void InitialiseTable(TABLE *self)
{
#ifdef USE_OSAL_INTERFACE_API
    OSAL_CreateMutex(&self->mutex,NULL);
#else
  self->semaphore = OSSemCreate(1);
#endif
}


/*******************************************************************************
 *
 *  Function Name : LockTable
 *  Description   : Lock access to given table. If it is not posible, wait
 *                  a maximum of "wait_time".
 *
 *  Parameters    : TABLE *self, USHORT wait_time
 *  Changes       : self
 *  Returns       : BOOLEAN (locked or not locked)
 *
 ******************************************************************************/
BOOLEAN LockTable(TABLE *self, USHORT wait_time)
{
#ifdef USE_OSAL_INTERFACE_API
    OSAL_STATUS status;
    status = OSAL_LOCK_MUTEX(self->mutex);
    if (status == OSAL_STATUS_OK)
        return TRUE;
    else
        return FALSE;
#else
    UBYTE err;
    UBYTE task_id;

    task_id = OSGetTaskID();
    if(self->locked)
    {
        if(task_id == self->task_id)
        {
            self->locked++;
            return(TRUE);
        }
    }
    OSSemPend (self->semaphore, wait_time, &err);
    if(err == OS_TIMEOUT)
    {
        return(FALSE);
    }
    else
    {
        self->locked++;
        self->task_id = task_id;
        return(TRUE);
    }
#endif
}


/*******************************************************************************
 *
 *  Function Name : UnlockTable
 *  Description   : Unlock access to given table
 *
 *  Parameters    : TABLE *self
 *  Changes       : self
 *  Returns       : BOOLEAN (the remaining status of table: locked, unlocked)
 *
 ******************************************************************************/
BOOLEAN UnlockTable(TABLE *self)
{
#ifdef USE_OSAL_INTERFACE_API
    OSAL_STATUS status;
    status = OSAL_UNLOCK_MUTEX(self->mutex);
    if (status == OSAL_STATUS_OK)
        return TRUE;
    else
        return FALSE;
#else
    UBYTE task_id;

    task_id = OSGetTaskID();
    if(self->locked)
    {
        if(self->task_id == task_id)
        {
            self->locked--;
            if(self->locked == 0)
            {
                OSSemPost (self->semaphore);
                return(TRUE);
            }
            else
            {
                return(FALSE);
            }
        }
        else
        {
            return(TRUE);
        }
    }
    else
    {
        return(TRUE);
    }
#endif
}


/*******************************************************************************
 *
 *  Function Name : GetTableId
 *  Description   : Return table_id of given table. Not to be used with SDT,
 *                  EIT and PDT.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : none
 *  Returns       : UBYTE (Table_id)
 *
 ******************************************************************************/
UBYTE GetTableId(TABLE *self, SUB_TABLE *sub_table)
{
  UBYTE table_id = 0;

  switch(self->type)
  {
      case PAT:
          table_id = TID_PAT;
          break;
      case CAT:
          table_id = TID_CAT;
          break;
      case NIT:
          table_id = TID_NIT_ACTUAL;
          break;
      case BAT:
          table_id = TID_BAT;
          break;
      case PMT:
          table_id = TID_PMT;
          break;
      case CDT:
          table_id = TID_CDT;
          break;
      case TDT:
          table_id = TID_TDT;
          break;
      case TOT:
          table_id = TID_TOT;
          break;
      case SDTA:
          table_id = TID_SDT_ACTUAL;
          break;
      case SDT:
          table_id = TID_SDT_OTHER;
          break;

#ifdef OCT_USED
      case OCT:
          table_id = TID_OCT;
          break;
#endif /* OCT_USED */

#ifdef DSMCC_USED
      case DSMCC:
          table_id = ((SUB_TABLE_DSMCC *)sub_table)->table_id;
          break;
#endif /* DSMCC_USED */
#ifdef ENABLE_MHC_SUPPORT
      case MHC:
          table_id = ((SUB_TABLE_MHC *)sub_table)->table_id;
          break;
#endif /* ENABLE_MHC_SUPPORT */
#ifdef AZ_MODULE
        case LMT:
            table_id = TID_LMT;
            break;
        case SMT:
            table_id = TID_SMT;
            break;
        case EMT:
            table_id = TID_EMT;
            break;
#endif
#ifdef PPV_MULTIOFFER_SUPPORT
        case MOE:
            table_id = TID_MOE;
            break;
        case MOO:
            table_id = TID_MOO;
            break;
        case MOX:
            table_id = TID_MOX;
            break;
        case MOC:
            table_id = TID_MOC;
            break;
#endif /* PPV_MULTIOFFER_SUPPORT */
#ifdef HBBTV_AIT_SUPPORT
        case AIT:
            table_id = TID_AIT;
            break;
#endif /* HBBTV_AIT_SUPPORT */

#ifdef ENABLE_SCTE_SUBTITLES
        case SCTE_SUB:
            table_id = TID_SCTE_SUB;
            break;
#endif
#ifdef ENABLE_ATSC_SUPPORT
        case TVCT:
            table_id = TID_TVCT;
            break;
#endif
#ifdef SKEVT_B_SCHEDULE
        case SKEVT_B:
            table_id = TID_SKEVTB;
            break;
#endif /*SKEVT_B_SCHEDULE*/
        default:
            break;
  }
  return(table_id);
}


/*******************************************************************************
 *
 *  Function Name : GetTimeout
 *  Description   : Not to be used with SDT, EIT-PF and EIT-REF.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : none
 *  Returns       : USHORT (timeout)
 *
 ******************************************************************************/
USHORT GetTimeout(TABLE *self, SUB_TABLE *sub_table)
{
    /* The parameter sub_table is unused, but it is passed in to maintain
       a common signature for the GetTimeout functions. */
   TABLE_TYPE  table_type;
   USHORT timeout;

   table_type = self->type;

   if((table_type < 0) || (table_type >= TOTAL_NUMBER_OF_TABLE_TYPES))
   {
      timeout = AWD_INVALID_TIMEOUT;
   }
   else
   {
      timeout = table_timeouts[table_type];
   }

   return(timeout);
}

/*******************************************************************************
 *
 *  Function Name : GetPDTTimeout
 *  Description   : Get time out values for PDT tables
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : none
 *  Returns       : USHORT (timeout)
 *
 ******************************************************************************/
USHORT GetPDTTimeout(TABLE *self, SUB_TABLE *sub_table)
{
    /* The parameter sub_table is unused, but it is passed in to maintain
        a common signature for the GetTimeout functions. */
    TABLE_TYPE  table_type;
    USHORT timeout;

    table_type = self->type;

#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
    if(((SUB_TABLE_PDT*)sub_table)->ComnXConnBased == FALSE)
    {
        timeout = (USHORT)CLIENT_GetStreamAuxPrivateDataTimeout();
    }
    else
#endif /* ENABLE_USER_PRIVATE_DATA */
    {
        if(((SUB_TABLE_PDT *)sub_table)->table_id == TID_SCTE_35_RULE_SPLICE)
        {
            timeout = table_timeouts[SCTE_35_RULE_SPLICE];
        }
        else
        {
            if((table_type < 0) || (table_type >= TOTAL_NUMBER_OF_TABLE_TYPES))
            {
                timeout = AWD_INVALID_TIMEOUT;
            }
            else
            {
                timeout = table_timeouts[table_type];
            }
        }
    }
    return(timeout);
}
/*******************************************************************************
 *
 *  Function Name : GetOtherTableTimeout
 *  Description   :  This function should only be used for SDT, EIT-PF and EIT-REF.
 *
 *  Parameters    : TABLE *self, SUB_TABLE *sub_table
 *  Changes       : none
 *  Returns       : USHORT (timeout)
 *
 ******************************************************************************/
USHORT GetOtherTableTimeout(TABLE *self, SUB_TABLE *sub_table)
{
 /* The parameter sub_table is unused, but it is passed in to maintain
       a common signature for the GetTimeout functions. */
   USHORT timeout;

   switch(self->type)
    {
       case NIT:
            timeout = other_table_timeouts[NIT_OTHER];
            break;
#ifndef CORE_DISABLE_DVBSI
       case EIT_SCHED:
            timeout = other_table_timeouts[EIT_SCHED_OTHER];
            break;
#endif /* !CORE_DISABLE_DVBSI */
       case EIT_PF:
           timeout = other_table_timeouts[EIT_PF_OTHER];
           break;
       case EIT_REF:
            timeout = other_table_timeouts[EIT_REF_OTHER];
            break;
        default:
            timeout = AWD_INVALID_TIMEOUT;
            break;
    }
    return timeout;
}

/*******************************************************************************
 *
 *  Function Name : GetPid
 *  Description   : Get PID of given table.
 *
 *  Parameters    : TABLE *self
 *  Changes       : none
 *  Returns       : USHORT (PID)
 *
 ******************************************************************************/
USHORT GetPid(SUB_TABLE *self)
{
    TABLE_TYPE  table_type = self->parent->type;
    USHORT table_pid = 0;
    NETWORK_TYPE type = NT_INVALID;
    XCONNECTION xcon = (*self->class->GetXconnection)(self);

    table_type = self->parent->type;

    if((table_type < 0) || (table_type >= TOTAL_NUMBER_OF_TABLE_TYPES))
    {
        table_pid = 0xFFFF;
    }
    else
    {
        type = GetNetworkType(xcon);

        switch(type)
        {
            case NT_INVALID:
            case NT_HOME_NETWORK:
                table_pid = table_pids[table_type];
                if (table_type == NIT)
                {
                    TUNE_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetPid", "PID used for NIT = 0x%x",table_pid));
                }
                break;

            case NT_OTHER_NETWORK:
                table_pid = dvb_std_table_pids[table_type];
                break;

            default:
                break;
        }
    }

    return table_pid;
}


/*******************************************************************************
 *
 *  Function Name : GetFirstSubTable
 *  Description   : Locates the first sub table of the XCONNECTION is it
 *                : exists, otherwise returns NULL
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : None
 *  Returns       : SUB_TABLE
 *
 ******************************************************************************/
SUB_TABLE * GetFirstSubTable(TABLE *self, XCONNECTION xconnection)
{
  SUB_TABLE *sub_table = NULL;

  /* locate the same x-connection */
  sub_table = self->sub_table;

  if (xconnection == XCONNECTION_INVALID)
  {
      /* Access to a common table, common xconnection number to be used */
      xconnection = GetCommonXconnectionNumber();
  }

  while(sub_table != NULL)
  {
    if((*sub_table->class->GetXconnection)(sub_table) == xconnection)
    {
      return(sub_table);
    }

    sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
  }

  return(NULL);
}


/*******************************************************************************
 *
 *  Function Name : GetSubTable
 *  Description   : Get subtable that matches table extensions given and
 *                  xconnection number.
 *
 *  Parameters    : TABLE *self, TID_EXTENSIONS *tid_extensions,
 *                  XCONNECTION xconnection
 *  Changes       : None
 *  Returns       : SUB_TABLE*
 *
 ******************************************************************************/
SUB_TABLE * GetSubTable(TABLE *self, TID_EXTENSIONS *tid_extensions, XCONNECTION xconnection)
{
  BOOLEAN sub_table_found = FALSE;
  TID_EXTENSIONS st_extensions;
  SUB_TABLE *sub_table;

  sub_table = self->sub_table;

  while(sub_table != NULL)
  {
    if((*sub_table->class->GetXconnection)(sub_table) == xconnection)
    {
      (*sub_table->class->GetExtensions)(sub_table, &st_extensions);

      /* The follow through in the switch statement below is intentional;
         the usage of any particular table id extension necessarily entails
         the usage of those which follow in the switch. */
/*CQ 897288*/
/*Since fallthrough intentional in the switch , we can supress PCLint with -e616*/

/*lint -e616*/
      switch(tid_extensions->sub_table_id_mask)
      {
        case EXTENSIONS_123:
          if(st_extensions.table_id_extension_3 != tid_extensions->table_id_extension_3)
            break;
        case EXTENSIONS_12:
          if(st_extensions.table_id_extension_2 != tid_extensions->table_id_extension_2)
            break;
        case EXTENSIONS_1:
          if(st_extensions.table_id_extension_1 != tid_extensions->table_id_extension_1)
            break;
        case EXTENSIONS_NONE:
          sub_table_found = TRUE;
          break;
        default:
          break;
      }
/*lint +e616*/
    }

    if(!sub_table_found)
    {
      sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
    else
    {
      break;
    }
  }

  return(sub_table);
}


/*******************************************************************************
 *
 *  Function Name : RemoveSubTable
 *  Description   : Remove subtable that matches given table extensions and
 *                  xconnection number. It returns a pointer to the removed
 *                  sub_table.
 *
 *  Parameters    : TABLE *self, TID_EXTENSIONS *tid_extensions,
 *                  XCONNECTION xconnection
 *  Changes       : self
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
SUB_TABLE * RemoveSubTable(TABLE *self, TID_EXTENSIONS *tid_extensions, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    SUB_TABLE *prev_sub_table = NULL;
    TID_EXTENSIONS st_extensions;
    BOOLEAN sub_table_found = FALSE;

    sub_table = self->sub_table;

    while((sub_table != NULL) && (sub_table_found == FALSE))
    {
      if((*sub_table->class->GetXconnection)(sub_table) == xconnection)
      {
        (*sub_table->class->GetExtensions)(sub_table, &st_extensions);

        /* The follow through in the switch statement below is intentional;
           the usage of any particular table id extension necessarily entails
           the usage of those which follow in the switch. */
/*CQ 897288*/
/*Since fallthrough intentional in the switch , we can supress PCLint with -e616*/

/*lint -e616*/
        switch(tid_extensions->sub_table_id_mask)
        {
            case EXTENSIONS_123:
                if(st_extensions.table_id_extension_3 != tid_extensions->table_id_extension_3)
                    break;
            case EXTENSIONS_12:
                if(st_extensions.table_id_extension_2 != tid_extensions->table_id_extension_2)
                    break;
            case EXTENSIONS_1:
                if(st_extensions.table_id_extension_1 != tid_extensions->table_id_extension_1)
                    break;
            case EXTENSIONS_NONE:
                sub_table_found = TRUE;
                break;
            default:
                break;
        }
/*lint +e616*/
      }

      if(!sub_table_found)
      {
        prev_sub_table = sub_table;
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
      }
    }

    /* remove from sub-table list */
/*CQ 897288*/
/*lint -e613*/
    if(sub_table_found)
    {
        (*sub_table->class->Lock)(sub_table, 0);
        if(prev_sub_table == NULL)
        {
            self->sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }
        else
        {
            (*prev_sub_table->class->SetNextSubTable)(prev_sub_table, (*sub_table->class->GetNextSubTable)(sub_table));
        }
        (*sub_table->class->Unlock)(sub_table);
/*lint +e613*/
    }
    return(sub_table);
}


/*******************************************************************************
 *
 *  Function Name : RemoveThisSubTable
 *  Description   : Remove subtable given in "this_sub_table" and update
 *                  pointer of the previous one.
 *
 *  Parameters    : SUB_TABLE *prev_sub_table, SUB_TABLE *this_sub_table
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void RemoveThisSubTable(SUB_TABLE *prev_sub_table, SUB_TABLE *this_sub_table)
{
    TABLE *parent_table = this_sub_table->parent;
    SUB_TABLE *sub_table;

    sub_table = prev_sub_table ? prev_sub_table : parent_table->sub_table;
    while (sub_table != NULL)
    {
        if (sub_table == this_sub_table)
        {
            /*
             * Need to remove reference to LockTable() here since
             * this fn is called by DisablePdtSubTable() and the semaphore field
             * of the PDT is not otherwise used and remains uninitialised.
             * Call sub_table Lock method instead.
             */

            /* **WARNING** For the PDT table case the sub-table class method is
             * overidden to provide true individual sub-table locking (i.e. in all but
             * this case a sub-table lock actually locks the entire table via
             * LockTable()). The use of RemoveThisSubTable() for any table type
             * that offers individual sub-table locking (i.e PDT's) should be made
             * with caution. The adding and removal of sub-tables is always performed
             * in the DB manager context. The referencing of sub-table pointers via
             * OpenTable() is performed in the calling task context and has been disabled
             * when attempting to search for a PDT sub-table. Thus in the PDT case
             * it is safe to operate on the previous sub-table's next sub-table pointer
             * without first locking it. This is currently NOT the case for any other
             * table type that allows access through OpenTable().
             */

            (*sub_table->class->Lock)(sub_table, 0);
            if (prev_sub_table == NULL)
            {
                parent_table->sub_table = GetNextSubTable(sub_table);
            }
            else
            {
                SetNextSubTable(prev_sub_table, GetNextSubTable(sub_table));
            }
            (*sub_table->class->Unlock)(sub_table);

            break;
        }

        prev_sub_table = sub_table;
        sub_table = GetNextSubTable(sub_table);
    }
}


/*******************************************************************************
 *
 *  Function Name : AddSubTable
 *  Description   : Adds sub-table's to table, and creates Virtual X-Connections
 *
 *  Parameters    : TABLE *self
 *                : SUB_TABLE *sub_table
 *  Changes       : self
 *  Returns       : void
 *
 ******************************************************************************/
void AddSubTable(TABLE *self, SUB_TABLE *sub_table)
{
  (*sub_table->class->Lock)(sub_table, 0);

  /* add to front of list */
  (*sub_table->class->SetNextSubTable)(sub_table, self->sub_table);
  self->sub_table = sub_table;

  (*sub_table->class->Unlock)(sub_table);
}


/*******************************************************************************
 *
 *  Function Name : XconnectionCreated
 *  Description   : Empty function to be used if no action need.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
void XconnectionCreated(TABLE *self, XCONNECTION xconnection)
{

}


/*******************************************************************************
 *
 *  Function Name : XconnectionCreated
 *  Description   : Empty function to be used if no action need.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
void XconnectionDestroyed(TABLE *self, XCONNECTION xconnection)
{

}


/*******************************************************************************
 *
 *  Function Name : ScheduleTable
 *  Description   : Schedule the subtables of given table which have as
 *                  xconnection the provided value.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
void ScheduleTable(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;
    TRANSPORT_REF transport_ref;

    (void)CurrentTransportReference(&transport_ref, xconnection);

    sub_table = self->sub_table;

    while(sub_table != NULL)
    {
        if(ActionStopSIAcquire(self,&transport_ref) != OK)
        {
            SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
        }
        else
        {
            RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
        }

        if ((*sub_table->class->GetXconnection)(sub_table) == xconnection)
        {
            (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, (*sub_table->class->GetPriority)(sub_table));
        }
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
}


/*******************************************************************************
 *
 *  Function Name : DescheduleTable
 *  Description   : Dechedule the subtables of given table which have
 *                  been acquired in "xconnection".
 *                  To be used when
 *                  the xconnection to acquire global tables changes. The
 *                  subtable structures remain in TABLE.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : Scheduler
 *  Returns       : None
 *
 ******************************************************************************/
void DescheduleTable(TABLE *self, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;

    sub_table = self->sub_table;

    while(sub_table != NULL)
    {
        if ((*sub_table->class->GetXconnection)(sub_table) == xconnection)
        {
            (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
        }

        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }

}


/*******************************************************************************
 *
 *  Function Name : SearchForSubTable
 *  Description   : This function will search a given table for a sub-table
 *                : based on the table-id extensions and xConnection.
 *                  Will start from 'offset' subtable unless offset is NULL
 *                  when it starts from the first subtable for the specified
 *                  table
 *
 *  Parameters    : TABLE *self
 *                : TID_EXTENSIONS *tid_extensions
 *                : SUB_TABLE *offset
 *  Changes       :
 *  Returns       : SUB_TABLE *
 *
 ******************************************************************************/
SUB_TABLE *SearchForSubTable(TABLE *self, TID_EXTENSIONS *tid_extensions, SUB_TABLE *offset, XCONNECTION xconnection)
{
    BOOLEAN sub_table_found = FALSE;
    SUB_TABLE_PARAMS sub_table_params;
    SUB_TABLE *sub_table;

    /* CP TEMP */
    /* we need to implement the logrithmic search algorithm for this
     * function,  But we may also need to search for ALL instances that
     * match the TID_EXTENSIONS to this end we give the offset sub_table
     * which is a pointer to the last instance found.
     */

    sub_table = offset;

    if (sub_table == NULL)
    {
        /* if sub_table is NULL then begin search at 1st subtable */
        sub_table = self->sub_table;
    }

    while(sub_table)
    {
        (*sub_table->class->SubTableParams)(sub_table, &sub_table_params);

        /* switch (tid_extensions->sub_table_id_mask) */
/*CQ 897288*/
/*Since fallthrough intentional in the switch , we can supress PCLint with -e616*/

/*lint -e616*/
        switch(sub_table->type)
        {
            case EXTENSIONS_123:
                if (sub_table_params.table_id_extension_3 != tid_extensions->table_id_extension_3)
                    break;
            case EXTENSIONS_12:
                if (sub_table_params.table_id_extension_2 != tid_extensions->table_id_extension_2)
                    break;
            case EXTENSIONS_1:
                if (sub_table_params.table_id_extension_1 != tid_extensions->table_id_extension_1)
                    break;
            case EXTENSIONS_NONE:
                    if (sub_table->class->GetXconnection(sub_table) == xconnection)
                    {
                        sub_table_found = TRUE;
                    }
                break;
            default:
                break;
        }
/*lint +e616*/

        if(sub_table_found)
            break;

        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }

    if(sub_table_found)
    {
        return(sub_table);
    }
    else
    {
        return(NULL);
    }
}

/*******************************************************************************
 *
 *  Function Name : SetAcqController
 *  Description   : This function will set the acquisition controller of a
 *                : table object.
 *
 *  Parameters    : TABLE *self
 *                : ACQUISITION_CONTROLLER *new_acq_ctrl
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void SetAcqController(TABLE *self, ACQUISITION_CONTROLLER *new_acq_ctrl)
{
    SUB_TABLE *sub_table;

    /* deschedule sub tables on the old acquisition controller
       regardless of xconnection */
    sub_table = self->sub_table;
    while(sub_table != NULL)
    {
        (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
        }

    /* set acquistion controller */
    self->acquisition_control = new_acq_ctrl;

    /* re-schedule sub tables on new acquistion controller */
    sub_table = self->sub_table;
    while(sub_table != NULL)
    {
        (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, (*sub_table->class->GetPriority)(sub_table));
        sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
    }
}

/*******************************************************************************
 *
 *  Function Name : GetAcqController
 *  Description   : This function will get the acquisition controller of a
 *                : table object.
 *
 *  Parameters    : TABLE *self
 *
 *  Changes       :
 *  Returns       : ACQUISITION_CONTROLLER *
 *
 ******************************************************************************/
ACQUISITION_CONTROLLER *GetAcqController(TABLE *self)
{
    return(self->acquisition_control);
}


/*******************************************************************************
 *
 *  Function Name : DBM_GetTableFromTid
 *  Description   : This function will attempt to determine the table from a
 *                : given table_id.  If the table cannot be found a
 *                : NULL pointer will be returned, otherwise a pointer to the
 *                : table object will be returned.
 *
 *  Parameters    : UBYTE table_id
 *
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
TABLE *DBM_GetTableFromTid(UBYTE table_id)
{
    TABLE *table = NULL;

    /* try each table method looking for a match */

    if(table == NULL)
        table = (*table_tot.class->MatchTableId)(table_id);  /* Time Offset Table */
    if(table == NULL)
        table = (*table_pat.class->MatchTableId)(table_id);  /* Program Assocation Table */
    if(table == NULL)
        table = (*table_pmt.class->MatchTableId)(table_id);  /* Programme Map Table */
    if(table == NULL)
        table = (*table_nit.class->MatchTableId)(table_id);  /* Network Information Table */
    if(table == NULL)
        table = (*table_sdt.class->MatchTableId)(table_id);  /* Service Description Table */
    if(table == NULL)
        table = (*table_bat.class->MatchTableId)(table_id);  /* Bouquet Association Table */
    if(table == NULL)
        table = (*table_eit_pf.class->MatchTableId)(table_id);  /* EIT Present/Following Table */
    if(table == NULL)
#ifndef CORE_DISABLE_DVBSI
        table = (*table_eit_sc.class->MatchTableId)(table_id);  /* EIT Schedule Table */
#endif /* !CORE_DISABLE_DVBSI */
#ifdef SKEVT_B_SCHEDULE
    if(table == NULL)
        table = (*table_skevtb_sc.class->MatchTableId)(table_id);  /* SKEVT-B Table */
#endif /* SKEVT_B_SCHEDULE */

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
    if(table == NULL)
        table = (*table_eit_pfo.class->MatchTableId)(table_id); /* EIT Schedule Table */
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */
    if(table == NULL)
        table = (*table_tdt.class->MatchTableId)(table_id);     /* Time & Date Table */
    if(table == NULL)
        table = (*table_cdt.class->MatchTableId)(table_id);     /* Code Download Table */
#ifdef ENABLE_MHC_SUPPORT
    if(table == NULL)
        table = (*table_mhc.class->MatchTableId)(table_id);     /* MHC Table */
#endif  /*ENABLE_MHC_SUPPORT*/
#ifdef NORTH_AMERICAN_CABLE
    if(table == NULL)
        table = (*table_dea.class->MatchTableId)(table_id);     /* Digital Emergency Alert */
#endif  /*NORTH_AMERICAN_CABLE*/
    if(table == NULL)
        table = (*table_pdt.class->MatchTableId)(table_id);     /* Private Data Table -- this includes the CAT! */
#ifdef HBBTV_AIT_SUPPORT
    if(table == NULL)
        table = (*table_ait.class->MatchTableId)(table_id);     /* Application Information Table */
#endif /* HBBTV_AIT_SUPPORT */
#ifdef ENABLE_SCTE_SUBTITLES
    if(table == NULL)
        table = (*table_scte_subtitles.class->MatchTableId)(table_id);
#endif
#ifdef ENABLE_ATSC_SUPPORT
    if(table == NULL)
        table = (*table_tvct.class->MatchTableId)(table_id);
#endif
#ifdef VG_SESSION_SUPPORT
    if (table==NULL)
        table = (*table_cat.class->MatchTableId)(table_id);
#endif


    return(table);
}



/* GET - IP  CQ1134276 */
/* Find Matching Table IDs */
static TABLE* FindTOTMatchTableID(UBYTE table_id)
{
   return (*table_tot.class->MatchTableId)(table_id);  /* Time Offset Table */
}

static TABLE* FindNITMatchTableID(UBYTE table_id)
{
   return (*table_nit.class->MatchTableId)(table_id);  /* Network Information Table */
}

static TABLE* FindSDTMatchTableID(UBYTE table_id)
{
   return (*table_sdt.class->MatchTableId)(table_id);  /* Service Description Table */
}

static TABLE* FindBATMatchTableID(UBYTE table_id)
{
   return (*table_bat.class->MatchTableId)(table_id);  /* Bouquet Association Table */
}

static TABLE* FindEITPFMatchTableID(UBYTE table_id)
{
   return (*table_eit_pf.class->MatchTableId)(table_id);  /* EIT Present/Following Table */
}

#ifndef CORE_DISABLE_DVBSI
static TABLE* FindEITSCMatchTableID(UBYTE table_id)
{
   return (*table_eit_sc.class->MatchTableId)(table_id);  /* EIT Schedule Table */
}
#endif /* !CORE_DISABLE_DVBSI */

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
static TABLE* FindEITPFOMatchTableID(UBYTE table_id)
{
   return (*table_eit_pfo.class->MatchTableId)(table_id);  /* EIT Present/Following Others Table */
}
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */

static TABLE* FindTDTMatchTableID(UBYTE table_id)
{
   return (*table_tdt.class->MatchTableId)(table_id);  /* Time & Date Table */
}

static TABLE* FindMHCMatchTableID(UBYTE table_id)
{
#ifdef ENABLE_MHC_SUPPORT
   return (*table_mhc.class->MatchTableId)(table_id);   /* MHC Table */
#else
    return NULL;
#endif
}

static TABLE* FindPDTMatchTableID(UBYTE table_id)
{
   return (*table_pdt.class->MatchTableId)(table_id);   /* Private Data Table -- this includes the CAT! */
}

static TABLE* FindAITMatchTableID(UBYTE table_id)
{
#ifdef HBBTV_AIT_SUPPORT
   return (*table_ait.class->MatchTableId)(table_id);   /* Application Information Table */
#else
    return NULL;
#endif
}


/* This is used in GET IPTV Projects, we are interested only in SI tables */
/*******************************************************************************
 *
 *  Function Name : DBM_CheckSITableFromTid
 *  Description   : This function will attempt to determine the table availability from a
 *                : given table_id.  If the table cannot be found 
 *                : FALSE will be returned, otherwise TRUE will be returned. 
 *
 *  Parameters    : UBYTE table_id
 *
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
BOOLEAN DBM_CheckSITableFromTid(UBYTE table_id)
{
    TABLE *table = NULL;
    BOOLEAN  table_exist = FALSE;
    TableMatch_Handlers *GetSITableFromTid = f_SI_TableMatch;

    /* try each table method looking for a match */
    while((table == NULL) && (*GetSITableFromTid != NULL))
    {
        table = (*GetSITableFromTid)(table_id);
        GetSITableFromTid++;
    }

    if (table != NULL)
    {
         table_exist = TRUE;
    }
	
    return(table_exist);

}

/*******************************************************************************
 *
 *  Function Name : AddSupplementarySection
 *  Description   : This function will force the addition of a new section to
 *                : a particular table.
 *                :
 *                : The function will perform the following steps to achieve
 *                : this,
 *                :
 *                : 1) The section passed to the function will be used to
 *                : retrieve the table_id and the table id extensions.
 *                : 2) We will then retrieve the table object pointer using the
 *                : table id only
 *                : 3) We will search the tables sub-table list for the table
 *                : id extensions we are looking for.
 *                : 4) If we don't find the sub-table we are looking for we
 *                : will create a new association using the function
 *                : GetFreeSubTable().
 *                : 5) Having found or created the sub-table we will set the
 *                : ST_NO_CRC_CHECK flag to allow the STB to not check the
 *                : section CRC, and then we will inform the syub-table that a
 *                : new section has arrived for it.
 *
 *  Parameters    : SECTION *section
 *                  XCONNECTION dbm_xconn
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS AddSupplementarySection(SECTION *section, XCONNECTION dbm_xconn)
{
    TID_EXTENSIONS tid_extensions;
    TID_EXTENSIONS new_st_tid_extensions;
    TABLE *table = NULL;
    SUB_TABLE *sub_table = NULL;
    UBYTE *p_section_data;
    STATUS status = ERROR;
    USHORT min_length;
    UBYTE table_id;

    if(section != NULL)
    {
        p_section_data = (*section->class->GetSectionData)(section);

        GetSubTableIdExtensionsFromSection(p_section_data,
                                           &table_id,
                                           &new_st_tid_extensions);

        table = DBM_GetTableFromTid(table_id);

        if(table != NULL)
        {
            if (dbm_xconn == XCONNECTION_INVALID)
            {
                dbm_xconn = GetCommonXconnectionNumber();
            }

            new_st_tid_extensions.sub_table_id_mask = FindIdealExtensions(table, sub_table, table_id);

#ifndef CORE_DISABLE_DVBSI
            if (table->type == EIT_SCHED)
            {
                sub_table = GetFirstEitScSubtable(table, table_id);
            }
            else
#endif /* !CORE_DISABLE_DVBSI */
            {
                sub_table = (*table->class->GetFirstSubTable)(table, dbm_xconn);
            }
            while((sub_table != NULL) &&
                  (status != OK))
            {
                (*sub_table->class->GetExtensions)(sub_table, &tid_extensions);

                new_st_tid_extensions.sub_table_id_mask = FindIdealExtensions(table, sub_table, table_id);

                switch(new_st_tid_extensions.sub_table_id_mask)
                {
                    case EXTENSIONS_123:
                        if(new_st_tid_extensions.table_id_extension_3 != tid_extensions.table_id_extension_3)
                        {
                            break;
                        }
                        /* fall through intentional */
                    case EXTENSIONS_12:
                        if(new_st_tid_extensions.table_id_extension_2 != tid_extensions.table_id_extension_2)
                        {
                            break;
                        }
                        /* fall through intentional */
                    case EXTENSIONS_1:
                        if(new_st_tid_extensions.table_id_extension_1 != tid_extensions.table_id_extension_1)
                        {
                            break;
                        }
                        /* fall through intentional */
                    case EXTENSIONS_NONE:
                        status = OK;
                        break;
                }

                if(status != OK)
                {
                    sub_table = (*sub_table->class->GetNextXlink)(sub_table);
                }
            }

            /*
             * determine if we are adding or removing the sub-table.
             * we can tell if we are removing it because the section
             * will have minimal length 5 or 9 depending on the
             * section syntax indicator.
             */
            min_length = FindMinimalSectionLength(new_st_tid_extensions.sub_table_id_mask);
#ifdef HOME_NETWORK_SCAN
            if((table_id == TID_NIT_OTHER) && (new_st_tid_extensions.sub_table_id_mask == EXTENSIONS_NONE))
            {
                min_length += 2; /* Network id is avalaible in the section */
            }
#endif /*HOME_NETWORK_SCAN*/
            if(SECTION_SYNTAX_INDICATOR_SET(p_section_data[SECTION_LENGTH_OFFSET]))
            {
                min_length += LEN_CRC;
            }

            if((((p_section_data[SECTION_LENGTH_OFFSET] & SI_LOWER_NIBBLE_MASK) * BYTE_OFFSET) +
               (p_section_data[SECTION_LENGTH_OFFSET + 1])) == min_length)
            {
                if(status == OK)
                {
/*CQ 897288*/
/*lint -e613*/
                    SUPP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AddSupplementarySection", "SUPP_DEBUG - SuppSection() Remove %u, version %u xconn %u", sub_table->table_id_extension_1, sub_table->version_number, dbm_xconn));
                    RESET_STATUS (sub_table->status, ST_SUPPLEMENTARY);
/*lint +e613*/
                    /* remove the subtable, free its sections etc. */
                    (void)(*table->acquisition_control->class->DescheduleSubTable)(sub_table);

                    if((sub_table = RemoveSubTable(table, &new_st_tid_extensions, dbm_xconn)) != NULL)
                    {
                        (*sub_table->class->FreeSections)(sub_table);

                        ReturnFreeSubTable(sub_table);
                    }
                }
                COREFreeSectionBuffer(section);
            }
            else
            {
                if(status != OK)
                {
                    /* alas this is a new sub-table */
                    sub_table = GetFreeSubTable(table);

                    /* we will only adjust the mask of sub-tables we add */
                    if(sub_table != NULL)
                    {
                        (*sub_table->class->SetExtensions)(sub_table, &new_st_tid_extensions);

                        /* CheckAndInitSubTable() currently handles PDT and EIT PF initialisation */
                        CheckAndInitSubTable(sub_table, table_id, NULL_PACKET_PID);

                        /* must set xconn - common xconn handled in SetCommonXconnection() if needed */
                        (sub_table->class->SetXconnection)(sub_table, dbm_xconn);

                        AddSubTable(table, sub_table);
                        SUPP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AddSupplementarySection", "SUPP_DEBUG SuppSection() add subtable %u mask %i version %u, xconn %u", sub_table->table_id_extension_1, sub_table->type, sub_table->version_number, dbm_xconn));
                    }
                }

                if(sub_table != NULL)
                {
                    /* set the subtable state to not check the CRC */
                    SET_STATUS(sub_table->status, ST_NO_CRC_CHECK);
                    SUPP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AddSupplementarySection", "SUPP_DEBUG SuppSection() add section %u NEW = TRUE version %u, old version %u, xconn %u", sub_table->table_id_extension_1, (section->class->GetVersionNumber)(section), sub_table->version_number, dbm_xconn));
                    SET_STATUS(sub_table->status, ST_SUPPLEMENTARY);
                    (*sub_table->class->SectionAcquired)(sub_table, TRUE, section, dbm_xconn);
                    status = OK;
                }
                else
                {
                    /* something has gone terribly wrong! */
                    status = ERROR;
                }
            }
        }
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : FindIdealExtensions
 *  Description   : This funciton will return the ideal table extensions mask
 *                : for a given table. This function should only be used for
 *                : suplimentary section matching and NOT for filter allocation.
 *                : The sub-table is present for the case of the PDT where we
 *                : don't know the extensions mask for each individual table
 *                : from the table object.
 *
 *  Parameters    : TABLE *table            - table to examine
 *                : SUB_TABLE *sub_table    - sub-table object if table == PDT
 *
 *  Changes       : None
 *  Returns       : TABLE_ID_COMBINATIONS
 *
 ******************************************************************************/
TABLE_ID_COMBINATIONS FindIdealExtensions(TABLE *table, SUB_TABLE *sub_table, UBYTE table_id)
{
    TID_EXTENSIONS tid_extensions;

    tid_extensions.sub_table_id_mask = EXTENSIONS_123;

    if(table != NULL)
    {
        switch(table->type)
        {
            case NIT:
             tid_extensions.sub_table_id_mask = EXTENSIONS_1;

                break;
            case CAT:
            case TDT:
            case TOT:
            case DEA:
                tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;
                break;

            case CDT:
            case PMT:
            case PAT:
            case DSMCC:
            case BAT:
                tid_extensions.sub_table_id_mask = EXTENSIONS_1;
                break;

            /* CQ247531: LP and RB does not work on third party FTA channels in BAT with SI. */
            case EIT_PF:
                tid_extensions.sub_table_id_mask = EXTENSIONS_123;  /* For EIT PF all three extensions are needed */
                break;

            case SDT:
                tid_extensions.sub_table_id_mask = EXTENSIONS_12;
                break;

            case EIT_REF:
            case EIT_SCHED:
                tid_extensions.sub_table_id_mask = EXTENSIONS_123;
                break;
            case PDT:
                /* extensions depend on table id */
                switch(table_id)
                {
                    case TID_FIRST_FECM:
                        tid_extensions.sub_table_id_mask = EXTENSIONS_123;
                        break;

                    case TID_MULTI_PRICING:
                        tid_extensions.sub_table_id_mask = EXTENSIONS_1;
                        break;

                    default:
                        break;
                }
                break;

            case MHC:
                tid_extensions.sub_table_id_mask = EXTENSIONS_12;
                break;

            default: /* fall through */
                break;
        }
    }

    return(tid_extensions.sub_table_id_mask);
}

/*******************************************************************************
 *
 *  Function Name : FindMinimalSectionLength
 *  Description   : This funciton will return the minimal allowed section
 *                : length based on the tablke id combinations provided
 *                : for this type of table.
 *
 *  Parameters    : TABLE_ID_COMBINATIONS tid_combination
 *
 *  Changes       : None
 *  Returns       : USHORT  - minimal sectiuon length
 *
 ******************************************************************************/
static USHORT FindMinimalSectionLength(TABLE_ID_COMBINATIONS tid_combination)
{
    USHORT length = 0;

    switch(tid_combination)
    {
        case EXTENSIONS_NONE:
            break;

        case EXTENSIONS_1:
            length = 2;
            break;

        case EXTENSIONS_12:
            length = 7;
            break;

        case EXTENSIONS_123:
            length = 9;
            break;
    }

    return(length);
}

/*******************************************************************************
 *
 *  Function Name : CheckAndInitSubTable
 *  Description   : This function checks to see if the subtable needs special
 *                  initialisation
 *
 *  Parameters    : SUB_TABLE *sub_table
 *                : UBYTE table_id
 *                : USHORT pid
 *  Changes       : Nothing
 *  Returns       : Nothing
 *
 ******************************************************************************/

static void CheckAndInitSubTable(SUB_TABLE *sub_table, UBYTE table_id, USHORT pid)
{
    if (sub_table != NULL)
    {
        switch (sub_table->parent->type)
        {
            case PDT:
                CheckForAndInitPdtSubTable(sub_table, table_id, pid);
                break;

            case EIT_PF:
                CheckForAndInitPfSubTable(sub_table, table_id, pid);
                break;

            default:
               break;  /* do nothing */

        }
    }

}


/*******************************************************************************
*
* Function Name : ActionStopSIAcquire
*  Description   :Checks whether the transport stream reference is from other network
*                 or not.
*
*  Parameters    :TABLE                        - table
*                 TRANSPORT_REF *transport_ref - transport reference
*
*  Changes       :
*  Returns       : STATUS
*
******************************************************************************/
STATUS ActionStopSIAcquire(TABLE *self, TRANSPORT_REF *transport_ref)
{
    STATUS ret_status = OK;
    BOOLEAN is_home_network = FALSE;

    if(core_config_params.no_si_acquire_for_other_network == TRUE)
    {
        /*CQ01254096*/
        is_home_network = IsHomeNetwork(transport_ref->original_network_id);

        if((transport_ref->valid == TRUE) &&
           (is_home_network == FALSE))
        {
            ret_status = NOT_OK;
        }
    }
    return(ret_status);
}

/*******************************************************************************
*
*  Function Name : SetTablePID
*  Description   : To set Non Standard PID values to the tables
*
*  Parameters    :TABLE_TYPE table_type - Table Type
*                 USHORT pid - Table PID value
*
*  Changes       :
*  Returns       : STATUS
*
******************************************************************************/
STATUS SetTablePID(TABLE_TYPE table_type, USHORT pid)
{
    STATUS ret_status;

    if((table_type < 0) || (table_type >= TOTAL_NUMBER_OF_TABLE_TYPES))
    {
        ret_status = INVALID_PARAMETER;
    }
    else
    {
        table_pids[table_type] = pid;
        ret_status = OK;
    }
    return ret_status;
}

/*******************************************************************************
*
*  Function Name : SetTableTimeout
*  Description   : To set Table timeout values to the tables
*
*  Parameters    :TABLE_TYPE table_type - Table Type
                 :USHORT  timeout - Table Timeout
                 :BOOLEAN Other -it will be FALSE if Table is of Type ACTUAL
                  and TRUE if Table Type is  OTHERS
*
*  Changes       :
*  Returns       : STATUS
*
******************************************************************************/

STATUS SetTableTimeout(TABLE_TYPE table_type,BOOLEAN  Other,USHORT timeout)
{
    STATUS ret_status;
    USHORT default_timeout;

    if( ( table_type < 0 ) ||
        ( table_type >= TOTAL_NUMBER_OF_TABLE_TYPES ) ||
        (table_type == SCTE_SUB ) )
    {
       ret_status = INVALID_PARAMETER;
    }
    else
    {
        /* SDT tables are special CASE */
        if (table_type == SDTA || table_type == SDT)
        {
            /* If App treats SDT to set Actual & Other through SDT enum, change SDT table type to SDTA if ?other? is set to FALSE */
            if (table_type == SDT && Other == FALSE)
            {
                table_type = SDTA;
            }
            /* SDT tables are special case always get into standard timeout table set, not the other one*/
            Other = FALSE;
        }

        if(Other == FALSE) /* Actual Tables */
        {
            if ((table_type == DSMCC )||(table_type == OCT) ||(table_type == CDT) ||(table_type == MHC))
            {
                ret_status = FEATURE_NOT_SUPPORTED;
            }
            else
            {
                default_timeout =  table_timeouts[table_type];

                /*Not allowed to set the Timeout value less then the Default*/
                if((timeout < default_timeout) && (table_type != EIT_SCHED))
                {
                     ret_status = INVALID_PARAMETER;
                }
                else
                {
                     table_timeouts[table_type] = timeout;
                     ret_status = OK;
                }
            }
        }
        else /*Others Tables*/
        {
             ret_status = SetOtherTableTimeout(table_type,Other,timeout);
        }
    }

    return ret_status;
}

/*******************************************************************************
*
*  Function Name : SetOtherTableTimeout
*  Description   : To set Timeouts value of table type OTHERS
*
* Parameters    :TABLE_TYPE table_type - Table Type
                             :USHORT  timeout - Table Timeout
                             :BOOLEAN Other -it will be FALSE if Table is of Type ACTUAL
                              and TRUE if Table Type is  OTHERS
*  Changes       :
*  Returns       : STATUS
*
******************************************************************************/

STATUS SetOtherTableTimeout(TABLE_TYPE table_type,BOOLEAN Actual,USHORT timeout)
{

    STATUS ret_status = OK;
    USHORT default_timeout;
    OTHER_TABLE_TYPE other_table_type;

    switch(table_type)
    {
        case EIT_SCHED:
            other_table_type = EIT_SCHED_OTHER;
            break;
        case EIT_PF:
            other_table_type = EIT_PF_OTHER;
            break;
        case EIT_REF:
            other_table_type = EIT_REF_OTHER;
            break;
        case NIT:
            ret_status = FEATURE_NOT_SUPPORTED;
            break;
        default:
            ret_status = INVALID_PARAMETER;
            break;
    }

    if(ret_status == OK)
    {
          default_timeout =  other_table_timeouts[other_table_type];
          if((timeout < default_timeout ) && (table_type != EIT_SCHED))
          {
                  ret_status = INVALID_PARAMETER;
          }
          else
          {
                  other_table_timeouts[other_table_type] = timeout;
          }
     }

    return ret_status;
}

/*******************************************************************************
*
*  Function Name : GetTableTimeout
*  Description   : To set Table timeout values to the tables
*
*  Parameters    : TABLE_TYPE table_type - Table Type
                 : USHORT  timeout - Table Timeout
                 : BOOLEAN Other -it will be FALSE if Table is of Type ACTUAL
                   and TRUE if Table Type is  OTHERS
*
*  Changes       : timeout
*  Returns       : STATUS
*
******************************************************************************/

STATUS GetTableTimeout(TABLE_TYPE table_type,BOOLEAN  Other,USHORT *timeout)
{
    STATUS ret_status = NOT_OK;

    if((table_type < (TABLE_TYPE)0)||(table_type >= TOTAL_NUMBER_OF_TABLE_TYPES) || (timeout == NULL))
    {
       ret_status = INVALID_PARAMETER;
    }
    else
    {
        /* SDT tables are special CASE */
        if (table_type == SDTA || table_type == SDT)
        {
            /* If App treats SDT to set Actual & Other through SDT enum, change SDT table type to SDTA if ?other? is set to FALSE */
            if (table_type == SDT && Other == FALSE)
            {
                table_type = SDTA;
            }
            /* SDT tables are special case always get into standard timeout table set, not the other one*/
            Other = FALSE;
        }

        if(Other == FALSE) /* Actual Tables */
        {
            if ((table_type == DSMCC )||(table_type == OCT) ||(table_type == CDT) ||(table_type == MHC))
            {
                ret_status = FEATURE_NOT_SUPPORTED;
            }
            else
            {
                *timeout =  table_timeouts[table_type];
                ret_status = OK;
            }
        }
        else /*Others Tables*/
        {
             ret_status = GetOtherTableTimeoutByTableType(table_type, timeout);
        }
    }
    return ret_status;
}

/*******************************************************************************
*
*  Function Name : GetOtherTableTimeoutByTableType
*  Description   : To set Timeouts value of table type OTHERS
*  Parameters    : TABLE_TYPE table_type - Table Type
                 : USHORT  timeout - Table Timeout
*  Changes       : timeout
*  Returns       : STATUS
*
******************************************************************************/

STATUS GetOtherTableTimeoutByTableType(TABLE_TYPE table_type, USHORT *timeout)
{

    STATUS ret_status = OK;
    OTHER_TABLE_TYPE other_table_type;

    switch(table_type)
    {
        case EIT_SCHED:
            other_table_type = EIT_SCHED_OTHER;
            break;
        case EIT_PF:
            other_table_type = EIT_PF_OTHER;
            break;
        case EIT_REF:
            other_table_type = EIT_REF_OTHER;
            break;
        case NIT:
            ret_status = FEATURE_NOT_SUPPORTED;
            break;
        default:
            ret_status = INVALID_PARAMETER;
            break;
    }

    if(ret_status == OK)
    {
          *timeout =  other_table_timeouts[other_table_type];
    }
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : GetTableVersion
 *  Description   : This function returns the version of the given table that is cached
 *                  in Core.
 *
 *  Parameters    : TABLE_TYPE table_type : table type whose version is required.
 *                  TABLE_PARAMS          : union which gives the details of the table
 *                                          The value of the union is dependent on the table type.
 *                  UBYTE* version_number: this variable is assigned the actual version
 *                                         number for a successful call
 *  Changes       : UBYTE* version_number : call by reference parameter. will have the version number for a successful call.
 *  Returns       : OK                    :Successful Call.
 *                  ERROR                 :Unsuccessful Call.
 *                  PARAMETER_ERROR       :for invalid parameters
 *                  FEATURE_NOT_SUPPORTED : if feature is not supported for given table type.
 *                  DATA_NOT_AVAILABLE    :if the data is not available and all parameters are correct.
 *
 ******************************************************************************/
STATUS GetTableVersion (const TABLE_TYPE table_type,TABLE_PARAMS *table_params,
                                 UBYTE *version_number,XCONNECTION xconn)
{
   STATUS status = DATA_NOT_AVAILABLE;
   DB_ACCESS_CONTROL access;
   TID_EXTENSIONS tid_extensions;
   SECTION *section = NULL;
   UBYTE *section_data;
   SUB_TABLE *subtable;
   BOOLEAN table_params_available;
   UBYTE table_timeout;
   USHORT table_parameter = 0; /* common variable to hold the table param
                              as only one table is requested at a time */

   table_params_available = FALSE;
   if ((version_number != NULL) &&
       (((table_type == PAT || table_type == PMT) && (xconn != XCONNECTION_INVALID)) ||
       ((table_type != PAT) && (table_type != PMT))))
       /* Xconnection value is necessary for PAT & PMT.
        * Hence it cannot be invalid.
        * For rest of the tables we do not use it
        * and hence it is not validated. */
   {
      if (table_type == NIT || table_type == PAT)
      {
          tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;
          if (table_params != NULL)
          {
              table_params_available = TRUE;
              ((table_type == NIT) ? (table_parameter = table_params->network_id) :
               (table_parameter = table_params->event_ref->transport_stream_id));
          }
          ((table_type == NIT)? (table_timeout = NIT_TIMEOUT) : (table_timeout = PAT_TIMEOUT));
          if (OpenTable( &access, table_type, table_timeout, xconn) == OK)
          {
              if (LocateSubTable(&access, &tid_extensions) == OK)
              {
                 do
                 {
                     subtable = (SUB_TABLE *)(access.sub_table);
                     section = GetFirstSection(subtable);
                     if (section != NULL)
                     {
                         section_data = (*section->class->GetSectionData)(section);
                         if (((table_params_available == TRUE) &&
                              ((((*(section_data + 3)) << 8) + (*(section_data + 4))) == table_parameter)) ||
                             ((table_params_available == FALSE) && (*section_data == TID_NIT_ACTUAL)) ||
                             ((table_params_available == FALSE) && (table_type == PAT)))
                         {
                            *version_number = subtable->version_number;
                            status = OK;
                         }
                         else
                         {
                             status = DATA_NOT_AVAILABLE;
                         }
                     }
                     else
                     {
                        status = DATA_NOT_AVAILABLE;
                     }
                 }
                 while((status != OK) && (LocateNextSubTable(&access,&tid_extensions) == OK));
              }
              CloseTable(&access);
          }
      }
      else
      {
          switch (table_type)
          {
              case BAT:
                  tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;
                  if (table_params != NULL)
                  {
                      table_params_available = TRUE;
                      tid_extensions.table_id_extension_1 = table_params->bouquet_id;
                      tid_extensions.sub_table_id_mask = EXTENSIONS_1;
                  }
                  status = OpenTable( &access, BAT, BAT_TIMEOUT, XCONNECTION_INVALID);
                  break;

              case PMT:
                  tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;
                  if (table_params != NULL)
                  {
                      table_params_available = TRUE;
                      table_parameter = table_params->event_ref->service_id;
                      tid_extensions.table_id_extension_1 = table_params->event_ref->service_id;
                      tid_extensions.sub_table_id_mask = EXTENSIONS_1;
                  }
                  status = OpenTable(&access, PMT, PMT_TIMEOUT, xconn);
                  break;

              default:
                  status = FEATURE_NOT_SUPPORTED;
                  break;
          }
          if (status == OK)
          {
            if (LocateSubTable(&access,&tid_extensions) == OK)
            {
              subtable = (SUB_TABLE *)(access.sub_table);
              if (!( STATUS_SET(subtable->status, ST_EMPTY)))
              {
                  *version_number = subtable->version_number;
                  status = OK;
              }
            }
            else
            {
             status = DATA_NOT_AVAILABLE;
            }
            CloseTable(&access);
          }
      }
   }
   else
   {
       status = PARAMETER_ERROR;
   }
   return (status);
}

/*******************************************************************************
 *
 *  Function Name : CORE_GetNdsPdtPid
 *  Description   : This function returns the NDS_PDT_CA table PID
 *
 *  Parameters    : NONE
 *
 *  Returns       : NDS_PDT_CA table PID
 *
 ******************************************************************************/
USHORT CORE_GetNdsPdtPid(void)
{
    /* CQ779742 */
    return table_pids[NDS_PDT_CA];
}

/*******************************************************************************
 *
 *  Function Name : GetTableIdOfSubTable
 *  Description   : This function takes a sub-table as input, parses the first
 *                  section, determines & returns the table_id.
 *
 *  Parameters    : sub_table
 *
 *  Returns       : table_id (success case)
 *                  0xFF     ( error case )
 *
 ******************************************************************************/
UBYTE GetTableIdOfSubTable(void *sub_table )
{
    UBYTE table_id = 0xFF; /* invalid value initialised. */
    TID_EXTENSIONS tid_extensions = { 0, 0, 0, EXTENSIONS_NONE };
    SECTION *section = NULL;
    UBYTE *section_data = NULL;

    if ( sub_table != NULL )
    {
        section = GetFirstSection(sub_table);
        if ( section != NULL )
        {
            section_data = (*section->class->GetSectionData)(section);
            GetSubTableIdExtensionsFromSection(section_data, &table_id,&tid_extensions);
        }
    }

    return ( table_id );
}

#ifdef ENABLE_SECTION_FILTER_SUPPORT
static STATUS CalculateTableSize(SUB_TABLE *subtable, ULONG *size)
{
    STATUS status = NOT_OK;
    SECTION *section = NULL;
    UBYTE *section_data = NULL;

    *size = 0;
    section = GetFirstSection(subtable);
    while (section)
    {
        section_data = (*section->class->GetSectionData)(section);
        *size += GET_SECTION_LENGTH(section_data);
        *size += 3;
        section = section->next;
    }
    status = OK;

    return status;
}

static STATUS TableSize(TABLE_TYPE table, TID_EXTENSIONS tid_extensions, ULONG* size, XCONNECTION xconn, USHORT timeout)
{
    STATUS status = NOT_OK;
    DB_ACCESS_CONTROL access;
    SUB_TABLE *subtable = NULL;

    if (OpenTable( &access, table, timeout, xconn) == OK)
    {
        if (LocateSubTable(&access, &tid_extensions) == OK)
        {
            subtable = (SUB_TABLE *)(access.sub_table);
            status = CalculateTableSize(subtable, size);
        }
        CloseTable(&access);
    }

    return status;
}

static STATUS CopyTableData(SECTION *section, ULONG* length, UBYTE* data)
{
    STATUS status = NOT_OK;
    UBYTE *section_data = NULL;
    ULONG offset = 0;

    while (section)
    {
        section_data = (*section->class->GetSectionData)(section);
        memcpy(&data[offset], section_data, (3 + GET_SECTION_LENGTH(section_data)));
        offset += (3 + GET_SECTION_LENGTH(section_data));
        section = section->next;
    }

    *length = offset;
    status = OK;

    return status;
}

STATUS GetTableSize (TABLE_TYPE table, TID_EXTENSIONS tid_extensions, ULONG* size, XCONNECTION xconn)
{
    STATUS status = NOT_OK;

    switch (table)
    {
        case PAT: 
            if(XCONNECTION_INVALID == xconn)
            {
                status = XCGetXconnByType(&xconn, XCONNTYPE_LIVE_VIEWING);
                if (OK != status)
                {
                    status = NOT_OK;
                    break;
                }
            }
            status = TableSize(table, tid_extensions, size, xconn, PAT_TIMEOUT);
            break;

        default:
            status = FEATURE_NOT_SUPPORTED;
            break;
    }

    return status;
}

STATUS GetTableData (TABLE_TYPE table, TID_EXTENSIONS tid_extensions, ULONG* length, UBYTE* data, XCONNECTION xconn)
{
    STATUS status = NOT_OK;
    DB_ACCESS_CONTROL access;
    SECTION *section = NULL;
    SUB_TABLE *subtable = NULL;
    ULONG size = 0;

    switch (table)
    {
        case PAT: 
            if(XCONNECTION_INVALID == xconn)
            {
                status = XCGetXconnByType(&xconn, XCONNTYPE_LIVE_VIEWING);
                if (OK != status)
                {
                    status = NOT_OK;
                    break;
                }
            }
            if (OpenTable( &access, table, PAT_TIMEOUT, xconn) == OK)
            {
                if (LocateSubTable(&access, &tid_extensions) == OK)
                {
                    subtable = (SUB_TABLE *)(access.sub_table);
                    status = CalculateTableSize(subtable, &size);
                }
                if( (OK == status) && (*length <= size))
                {
                    section = GetFirstSection(subtable);
                    if (section)
                    {
                        status = CopyTableData(section, length, data);
                    }
                }
                else
                {
                    status = NOT_OK;
                }
                CloseTable(&access);
            }
            break;

        default:
            status = FEATURE_NOT_SUPPORTED;
            break;
    }

    return status;  
}
#endif /*ENABLE_SECTION_FILTER_SUPPORT*/

