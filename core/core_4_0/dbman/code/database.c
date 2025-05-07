/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DBManager: database access
*  File Name           :  database.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  Functions to access the database of PSI-SI tables.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:50:44  $
*
******************************************************************************/

/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdisectn.h"
#include "hdifront.h"
#include "hdidemux.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apidbm.h"
#include "apisvm.h"
#include "apisienq.h"
#ifdef ENABLE_SECTION_FILTER_SUPPORT
#include "apisectn.h"
#endif

/* Intermodule includes */
#include "database.h"
#include "xt_t048.h"
#include "xconn.h"
#include "eitscan.h"
#include "eitsc.h"
#include "ca_core.h"
#ifdef DSMCC_USED
#ifdef CORE_DSMCC_OPEN_FILTER
#include "dsmccdbm_of.h"
#else
#include "dsmccdbm.h"
#endif /* CORE_DSMCC_OPEN_FILTER */
#endif /* DSMCC_USED */

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "pmt_tb.h"
#if (defined (ENABLE_EITPF_OTHERS_SUPPORT) || defined (EITSC_OPEN_FILTER_MONITORING))
#include "ts_db.h"
#include "svc_db.h"
#include "ts_clnt_db.h"
#endif /* ENABLE_EITPF_OTHERS_SUPPORT/EITSC_OPEN_FILTER_MONITORING */
#include "sdt_tb.h"
#include "sdta_tb.h"
#include "eitpf_tb.h"
#include "eitrf_tb.h"
#include "eitsc_tb.h"
#include "cdt_tb.h"
#include "bat_tb.h"
#include "pdt_tb.h"
#include "tdt_tb.h"
#include "tot_tb.h"
#include "nit_tb.h"
#include "dbman.h"
#ifdef SKEVT_B_SCHEDULE
#include "skevtb_tb.h"
#endif

#ifdef AZ_MODULE
#include "lmt_tb.h"
#include "smt_tb.h"
#include "emt_tb.h"
#endif

#ifdef NORTH_AMERICAN_CABLE
#include "dea_tb.h"
#endif /* NORTH_AMERICAN_CABLE */

#ifdef DSMCC_USED
#ifdef CORE_DSMCC_OPEN_FILTER
#include "dsmcc_tb_of.h"
#include "dsmcc_st_of.h"
#else
#include "dsmcc_tb.h"
#include "dsmcc_st.h"
#endif /* CORE_DSMCC_OPEN_FILTER */
#endif /*(DSMCC_USED)*/
#ifdef PPV_MULTIOFFER_SUPPORT
#include "moe_tb.h"
#include "moo_tb.h"
#include "mox_tb.h"
#include "moc_tb.h"
#endif /* PPV_MULTIOFFER_SUPPORT */

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
#include "eitpfo_tb.h"
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */

#ifdef OCT_USED
#include "oct_tb.h"
#endif

#ifdef HBBTV_AIT_SUPPORT
#include "ait_tb.h"
#endif /* HBBTV_AIT_SUPPORT */

#ifdef ENABLE_SCTE_SUBTITLES
#ifdef ENABLE_MHC_SUPPORT
#include "mhcmwif.h"
#endif /* ENABLE_MHC_SUPPORT */
#include "dbmevent.h"
#include "sctesub_tb.h"
#endif /* ENABLE_SCTE_SUBTITLES */

#ifdef ENABLE_ATSC_SUPPORT
#include "tvct_tb.h"
#endif

#ifdef ENABLE_SECTION_FILTER_SUPPORT
#include "apitb_tb.h"
#include "apitb_st.h"
#endif

/* Extern functions */
extern STATUS XCGetXconnByType (XCONNECTION *xconnection,  XCONNTYPE xconn_type);


/*******************************************************************************
 *
 *  Function Name : OpenTable
 *  Description   : Open the table requested with table_type. This function
 *					is used to access to common tables and also to xconnection
 *					dependant tables. In the case of being used to access to
 *					common tables, XCONNECTION_INVALID is given so the function
 *					get the common xconnection number internally. It also update
 *					the structure "access" to be used later to unlock the table.
 *
 *  Parameters    :	DB_ACCESS_CONTROL *access
 *					TABLE_TYPE table_type
 *					USHORT timeout
 *					XCONNECTION xconnection
 *  Changes       : Lock the requested table.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OpenTable(DB_ACCESS_CONTROL *access, TABLE_TYPE table_type, USHORT timeout, XCONNECTION xconnection)
{
  STATUS status = DB_TABLE_INVALID;
  TABLE *open_table = NULL;
  access->table = NULL;
  access->sub_table = NULL;
  access->section = NULL;

  switch(table_type)
  {
    case PMT:
      open_table = (TABLE *)&table_pmt;
      break;
    case PAT:
      open_table = &table_pat;
      break;
    case NIT:
      open_table = (TABLE *)&table_nit;
      break;
#ifdef NORTH_AMERICAN_CABLE
    case DEA:
      open_table = &table_dea;
      break;
#endif  /* NORTH_AMERICAN_CABLE */
    case SDT:
      open_table = (TABLE *)&table_sdt;
      break;
    case SDTA:
      open_table = (TABLE *)&table_sdta;
      break;
    case EIT_PF:
      open_table = (TABLE *)&table_eit_pf;
      /* EITPF is xconnection dependent. Hence the caller must
       * provide the xconnection number. In case, it is not
       * provided, we assume this call is coming from application
       * and hence we take the Live xconn value. */
      if ( xconnection == XCONNECTION_INVALID )
      {
          XCGetXconnByType(&xconnection, XCONNTYPE_LIVE_VIEWING);
      }

      break;

#ifndef CORE_DISABLE_DVBSI
    case EIT_SCHED:
      open_table = (TABLE *)&table_eit_sc;
      break;
#endif /* !CORE_DISABLE_DVBSI */

    case EIT_REF:
      open_table = (TABLE *)&table_eit_ref;
      break;
    case CDT:
      open_table = (TABLE *)&table_cdt;
      break;
    case BAT:
      open_table = (TABLE *)&table_bat;
      break;
    case TDT:
      open_table = &table_tdt;
      break;
    case PDT:
      /* Do NOT ALLOW ACCESS TO PDT TYPE SUBTABLE VIA OpenTable() */
      /* open_table = (TABLE *)&private_data_table; */
      break;
    case TOT:
      open_table = (TABLE *)&table_tot;
      break;
#ifdef DSMCC_USED
    case DSMCC:
      open_table = (TABLE *)&table_dsmcc;
      break;
#endif /*(DSMCC_USED)*/
#ifdef OCT_USED
    case OCT:
      open_table = (TABLE *)&oob_configuration_table;
      break;
#endif /*(OCT_USED)*/
#ifdef AZ_MODULE
    case LMT:
      open_table = (TABLE*)&language_module_table;
      break;
    case SMT:
      open_table = (TABLE*)&service_module_table;
      break;
    case EMT:
      open_table = (TABLE*)&event_module_table;
      break;
#endif

#ifdef PPV_MULTIOFFER_SUPPORT
    case MOE:
      open_table = (TABLE*)&table_moe;
      break;
    case MOO:
      open_table = (TABLE*)&table_moo;
      break;
    case MOX:
      open_table = (TABLE*)&table_mox;
      break;
    case MOC:
      open_table = (TABLE*)&table_moc;
      break;
#endif /* PPV_MULTIOFFER_SUPPORT */

#ifdef ENABLE_EITPF_OTHERS_SUPPORT
    case EIT_PFO:
      open_table = (TABLE*)&table_eit_pfo;
      break;
#endif /* ENABLE_EITPF_OTHERS_SUPPORT */

#ifdef HBBTV_AIT_SUPPORT
    case AIT:
      open_table = (TABLE*)(void *)&table_ait;
      break;
#endif /* HBBTV_AIT_SUPPORT */

#ifdef ENABLE_SCTE_SUBTITLES
    case SCTE_SUB:
        open_table = (TABLE*)(void*)&table_scte_subtitles;
        break;
#endif

#ifdef ENABLE_ATSC_SUPPORT
    case TVCT:
        open_table = &table_tvct;
        break;
#endif

#ifdef ENABLE_SECTION_FILTER_SUPPORT
    case APIT:
        open_table = (TABLE*)&table_apit;
        break;
#endif
#ifdef SKEVT_B_SCHEDULE
    case SKEVT_B:
        open_table = (TABLE*)&table_skevtb_sc;
        break;
#endif
    default:
      break;
  }

  if(open_table != NULL)
  {
    if(LockTable(open_table, timeout))
    {
      if(table_type == NIT)
      {
        /* CQ773482 */
        BringNITActualSubtableToHead(open_table);
      }

      access->table = open_table;
      access->sub_table = (*open_table->class->GetFirstSubTable)(open_table, xconnection);
      status = DB_TABLE_OPEN;
    }
    else
    {
      status = DB_TABLE_TIMEOUT;
    }
  }
  return(status);
}


/*******************************************************************************
 *
 *  Function Name : CloseTable
 *  Description   : Close the table referenced by the structure "access" given
 *					as a parameter.
 *
 *  Parameters    :	DB_ACCESS_CONTROL *access
 *  Changes       :	Unlock the table
 *  Returns       :	STATUS
 *
 ******************************************************************************/
STATUS CloseTable(DB_ACCESS_CONTROL *access)
{
  STATUS status;

  if(access->table != NULL)
  {
    if(UnlockTable(access->table))
    {
      access->table = NULL;
      status = DB_TABLE_CLOSED;
    }
    else
    {
      status = DB_TABLE_STILL_OPEN;
    }
  }
  else
  {
    status = DB_TABLE_INVALID;
  }
  return(status);
}


/*******************************************************************************
 *
 *  Function Name : LocateSubTable
 *  Description   :	Locate in the table reference by "access" the subtable which
 *					matches with the extensions given.
 *
 *  Parameters    :	DB_ACCESS_CONTROL *access
 *					TID_EXTENSIONS *tid_extensions
 *  Changes       :	None.
 *  Returns       :	STATUS.
 *
 ******************************************************************************/
STATUS LocateSubTable(DB_ACCESS_CONTROL *access, TID_EXTENSIONS *tid_extensions)
{
  STATUS status = DB_SUB_TABLE_UNAVAILABLE;
  SUB_TABLE *sub_table;
  TID_EXTENSIONS st_extensions;

  if(access->table != NULL)
  {
    sub_table = access->sub_table;

    while(sub_table != NULL)
    {
      (*sub_table->class->GetExtensions)(sub_table, &st_extensions);

      /* The follow through in the switch statement below is intentional;
         the usage of any particular table id extension necessarily entails
         the usage of those which follow in the switch. */

/* CQ 897288*/
/*Since fallthrough intentional in the switch , we can supress PCLint with -e616*/

/*lint -e616*/
      switch(tid_extensions->sub_table_id_mask)
      {
        case EXTENSIONS_123:
          if(st_extensions.table_id_extension_3 != tid_extensions->table_id_extension_3)
            break;
        case EXTENSIONS_12:
          if(access->table->type != EIT_REF)
          {
            if(st_extensions.table_id_extension_2 != tid_extensions->table_id_extension_2)
              break;
          }
        case EXTENSIONS_1:
          if(st_extensions.table_id_extension_1 != tid_extensions->table_id_extension_1)
              break;
        case EXTENSIONS_NONE:
          access->sub_table = sub_table;
          access->section = NULL;
          status = DB_SUB_TABLE_AVAILABLE;

          /*  The following are EIT Schedule specific. */
          access->day_offset = 0;
          access->start_date = 0;
          break;
      }

/*lint +e616*/

      if(status != DB_SUB_TABLE_AVAILABLE)
      {
        sub_table = (*sub_table->class->GetNextXlink)(sub_table);
      }
      else
      {
          break;
      }
    }
  }
  else
  {
    status = DB_TABLE_INVALID;
  }
  return(status);
}


/*******************************************************************************
 *
 *  Function Name : LocateNextSubTable
 *  Description   :	Locate the next subtable matching the extensions given.
 *
 *  Parameters    :	DB_ACCESS_CONTROL *access
 *					TID_EXTENSIONS *tid_extensions
 *  Changes       :	None.
 *  Returns       :	STATUS
 *
 ******************************************************************************/
STATUS LocateNextSubTable(DB_ACCESS_CONTROL *access, TID_EXTENSIONS *tid_extensions)
{
  STATUS status = DB_SUB_TABLE_UNAVAILABLE;
  SUB_TABLE *sub_table;
  TID_EXTENSIONS st_extensions;

  if(access->table != NULL)
  {
    sub_table = access->sub_table;

    if(sub_table != NULL)
    {
      sub_table = (*sub_table->class->GetNextXlink)(sub_table);
    }

    while(sub_table != NULL)
    {
      (*sub_table->class->GetExtensions)(sub_table, &st_extensions);

      /* The follow through in the switch statement below is intentional;
         the usage of any particular table id extension necessarily entails
         the usage of those which follow in the switch. */
/* CQ 897288*/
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
          access->sub_table = sub_table;
          access->section = NULL;
          status = DB_SUB_TABLE_AVAILABLE;
          break;
      }
/*lint +e616*/

      if(status != DB_SUB_TABLE_AVAILABLE)
      {
        sub_table = (*sub_table->class->GetNextXlink)(sub_table);
      }
      else
      {
        break;
      }
    }
  }
  else
  {
    status = DB_TABLE_INVALID;
  }
  return(status);
}


/*******************************************************************************
 *
 *  Function Name : LocateFirstSection
 *  Description   :	Provide a pointer to the first section of the sub_table
 *					given as parameter inside "access".
 *
 *  Parameters    :	DB_ACCESS_CONTROL *access
 *					UBYTE **section_data
 *  Changes       :	None.
 *  Returns       :	STATUS
 *
 ******************************************************************************/
STATUS LocateFirstSection(DB_ACCESS_CONTROL *access, UBYTE **section_data)
{
  STATUS status = DB_SECTION_UNAVAILABLE;
  SECTION *section;

  if(access->table != NULL)
  {
    if(access->sub_table != NULL)
    {
      section = (*access->sub_table->class->GetFirstSection)(access->sub_table);

      if(section != NULL)
      {
        access->section = section;
        *section_data = (*section->class->GetSectionData)(section);
        status = DB_SECTION_AVAILABLE;
      }
    }
    else
    {
      status = DB_SUB_TABLE_UNAVAILABLE;
    }
  }
  else
  {
    status = DB_TABLE_INVALID;
  }
  return(status);
}


/*******************************************************************************
 *
 *  Function Name : LocateSection
 *  Description   :	Locate section of the subtable given as parameter in
 *					"access", matching the section_number also given.
 *
 *  Parameters    :	DB_ACCESS_CONTROL *access
 *					UBYTE section_number
 *					UBYTE **section_data
 *  Changes       :	None.
 *  Returns       :	STATUS
 *
 ******************************************************************************/
STATUS LocateSection(DB_ACCESS_CONTROL *access, UBYTE section_number, UBYTE **section_data)
{
  STATUS status = DB_SECTION_UNAVAILABLE;
  SECTION *section;

  if(access->table != NULL)
  {
    if(access->sub_table != NULL)
    {
      section = (*access->sub_table->class->GetFirstSection)(access->sub_table);
      while(section != NULL)
      {
        if(section_number == (*section->class->GetSectionNumber)(section))
        {
          access->section = section;
          *section_data = (*section->class->GetSectionData)(section);
          status = DB_SECTION_AVAILABLE;
          break;
        }
        section = (*section->class->GetNextSection)(section);
      }
    }
    else
    {
      status = DB_SUB_TABLE_UNAVAILABLE;
    }
  }
  else
  {
    status = DB_TABLE_INVALID;
  }
  return(status);
}


/*******************************************************************************
 *
 *  Function Name : LocateNextSection
 *  Description   :	Locate the next section of the subtable given as parameter
 *					inside the structure "access".
 *
 *  Parameters    :	DB_ACCESS_CONTROL *access
 *					UBYTE **section_data
 *  Changes       :	None.
 *  Returns       :	STATUS.
 *
 ******************************************************************************/
STATUS LocateNextSection(DB_ACCESS_CONTROL *access, UBYTE **section_data)
{
  STATUS status = DB_SECTION_UNAVAILABLE;
  SECTION *section;

  if(access->table != NULL)
  {
    if(access->sub_table != NULL)
    {
      if(access->section != NULL)
      {
        section = access->section;
        section = (*section->class->GetNextSection)(section);
        if(section != NULL)
        {
          access->section = section;
          *section_data = (*section->class->GetSectionData)(section);
          status = DB_SECTION_AVAILABLE;
        }
      }
    }
    else
    {
      status = DB_SUB_TABLE_UNAVAILABLE;
    }
  }
  else
  {
    status = DB_TABLE_INVALID;
  }
  return(status);
}


#ifdef DSMCC_USED
/*******************************************************************************
 *
 *  Function Name : LocateDsmccSubTable
 *  Description   :	Locate DSMCC subtable matching table extensions and table_id
 *					given as parameters.
 *
 *  Parameters    :	DB_ACCESS_CONTROL *access
 *					TID_EXTENSIONS *tid_extensions
 *					USHORT es_pid
 *					UBYTE dsmcc_msg_type
 *  Changes       :	None.
 *  Returns       :	STATUS.
 *
 ******************************************************************************/
STATUS LocateDsmccSubTable(DB_ACCESS_CONTROL *access, TID_EXTENSIONS *tid_extensions, USHORT es_pid, UBYTE dsmcc_msg_type)
{
  STATUS status = DB_SUB_TABLE_UNAVAILABLE;
  SUB_TABLE *sub_table;
  TID_EXTENSIONS st_extensions;

  if(access->table != NULL)
  {
    /* sub_table is already of the correct X-Connection
       due to previous call to OpenTable() */
    sub_table = access->sub_table;

    while(sub_table != NULL)
    {
      (*sub_table->class->GetExtensions)(sub_table, &st_extensions);

      /* The follow through in the switch statement below is intentional;
         the usage of any particular table id extension necessarily entails
         the usage of those which follow in the switch. */
/* CQ 897288*/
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
          if((((SUB_TABLE_DSMCC *)sub_table)->pid == es_pid) && (((SUB_TABLE_DSMCC *)sub_table)->table_id == dsmcc_msg_type))
          {
            access->sub_table = sub_table;
            access->section = NULL;
            status = DB_SUB_TABLE_AVAILABLE;
            break;
          }
          else
            break;
      }
/*lint +e616*/

      if(status != DB_SUB_TABLE_AVAILABLE)
      {
        sub_table = (*sub_table->class->GetNextXlink)(sub_table);
      }
      else
      {
          break;
      }
    }
  }
  else
  {
    status = DB_TABLE_INVALID;
  }
  return(status);
}


/*******************************************************************************
 *
 *  Function Name : LocateDsmccNextSubTable
 *  Description   :	Locate the subtable which is following the one given as
 *					parameter inside the strucuter "access".
 *
 *  Parameters    :	DB_ACCESS_CONTROL *access
 *					TID_EXTENSIONS *tid_extensions
 *					USHORT es_pid
 *					UBYTE dsmcc_msg_type
 *  Changes       :	None.
 *  Returns       :	STATUS.
 *
 ******************************************************************************/
STATUS LocateNextDsmccSubTable(DB_ACCESS_CONTROL *access, TID_EXTENSIONS *tid_extensions, USHORT es_pid, UBYTE dsmcc_msg_type)
{
  STATUS status = DB_SUB_TABLE_UNAVAILABLE;
  SUB_TABLE *sub_table;
  TID_EXTENSIONS st_extensions;

  if(access->table != NULL)
  {
    sub_table = access->sub_table;
    if(sub_table != NULL)
    {
      sub_table = (*sub_table->class->GetNextXlink)(sub_table);
    }
    while(sub_table != NULL)
    {
      (*sub_table->class->GetExtensions)(sub_table, &st_extensions);
      /* The follow through in the switch statement below is intentional;
         the usage of any particular table id extension necessarily entails
         the usage of those which follow in the switch. */
/* CQ 897288*/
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
          if((((SUB_TABLE_DSMCC *)sub_table)->pid == es_pid) && (((SUB_TABLE_DSMCC *)sub_table)->table_id == dsmcc_msg_type))
          {
            access->sub_table = sub_table;
            access->section = NULL;
            status = DB_SUB_TABLE_AVAILABLE;
            break;
          }
          else
            break;
      }
/*lint +e616*/

      if(status != DB_SUB_TABLE_AVAILABLE)
      {
        sub_table = (*sub_table->class->GetNextXlink)(sub_table);
      }
      else
      {
        break;
      }
    }
  }
  else
  {
    status = DB_TABLE_INVALID;
  }
  return(status);
}


#ifdef CORE_DSMCC_OPEN_FILTER
/*******************************************************************************
 *
 *  Function Name : LocateDsmccSection
 *  Description   : Locate section of the subtable given as parameter in
 *                  "access", matching the module_block_number also given.
 *
 *  Parameters    : DB_ACCESS_CONTROL *access
 *                  UBYTE module_block_number
 *                  UBYTE **p_mod_block_data
 *  Changes       : None.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS LocateDsmccSection(DB_ACCESS_CONTROL *access, USHORT module_block_number, UBYTE **p_mod_block_data)
{
    STATUS status = DB_SECTION_UNAVAILABLE;
    SECTION *section;
    USHORT mod_block_num = 0;

    if(access->table != NULL)
    {
        if(access->sub_table != NULL)
        {
            section = (*access->sub_table->class->GetFirstSection)(access->sub_table);
            while(section != NULL)
            {
                DSMCCGetModBlockNumFromSection((*section->class->GetSectionData)(section), &mod_block_num);
                
                if(module_block_number == mod_block_num)
                {
                    access->section = section;
                    *p_mod_block_data = (*section->class->GetSectionData)(section);
                    status = DB_SECTION_AVAILABLE;
                    break;
                }
                section = (*section->class->GetNextSection)(section);
            }
        }
        else
        {
            status = DB_SUB_TABLE_UNAVAILABLE;
        }
    }
    else
    {
        status = DB_TABLE_INVALID;
    }
    
    return(status);
}
#endif /* CORE_DSMCC_OPEN_FILTER */

#endif /*(DSMCC_USED)*/

/*******************************************************************************
 *
 *  Function Name : GenerateHashKey
 *  Description   : Generates the hashkey value
 *  Parameters    : UBYTE *key, size_t key_len
 *  Changes       : none
 *  Returns       : hash_key
 *
  ******************************************************************************/
ULONG GenerateHashKey(UBYTE *key, size_t key_len)
{
    ULONG hash = 0;
    size_t i;

    for (i = 0; i < key_len; i++)
    {
        hash += key[i];
        hash += (hash << 10);
        hash ^= (hash >> 6);
    }

    hash += (hash << 3);
    hash ^= (hash >> 11);
    hash += (hash << 15);

    return hash;
}

#ifdef ENABLE_SECTION_FILTER_SUPPORT
/*******************************************************************************
 *
 *  Function Name : LocateAPITSubTable
 *  Description   :	Locate the subtable which is following the one given as
 *					parameter inside the strucuter "access".
 *
 *  Parameters    :	DB_ACCESS_CONTROL *access_ctrl
 *                : TAG tag
 *  Returns       :	STATUS.
 *
 ******************************************************************************/
STATUS LocateAPITSubtable(DB_ACCESS_CONTROL *access_ctrl, TAG tag)
{
	STATUS status = DB_SUB_TABLE_UNAVAILABLE;
	if(access_ctrl != NULL)
	{
		SUB_TABLE_APIT *sub_table;
		sub_table = (SUB_TABLE_APIT*)access_ctrl->sub_table;
		while(sub_table != NULL)
		{
			if(sub_table->tag == tag)
			{
				status = DB_SUB_TABLE_AVAILABLE;
				access_ctrl->sub_table = (SUB_TABLE*)sub_table;
				break;
			}
			sub_table = sub_table->next;
		}
	}
	return status;
}
#endif
