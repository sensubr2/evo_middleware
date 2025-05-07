/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : Download
*  File Name           : procdpmt
*  Author              : Mike Ertl
*  Originated          : findcode.c
*
*  Description         : process download PMTs
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   COXD  $$Date:   Jul 31 1997 11:55:46  $
*
******************************************************************************/

#include "type.h"

#include "ucos.h"

#include "apitype.h"

#include "database.h"

#include "dldtype.h"
#include "dlddbm.h"
#include "dldstore.h"
#include "dlderror.h"
#include "dldstate.h"
#include "dldtimer.h"
#include "dldmpeg.h"

#include "procdpmt.h"

static DLD_STATE *InitState(STATUS *ptr_initial_condition);
static STATUS ProcessPmt(void);
static STATUS ProcessPmtHeader(UBYTE *pmt);
static STATUS ProcessESInfo(UBYTE *pmt);

/*******************  State Machine Transitions  ************************/
/* Condition            Transition                      State           */
/************************************************************************/

extern const DLD_STATE Initial_Findcode_State[];
extern const DLD_STATE Processing_Pmt[];

const DLD_STATE Initial_Findcode_State[] = /* FindDldCode() */
{
 {DLD_PMT_RECEIVED,   ProcessPmt,      (DLD_STATE *)Processing_Pmt},
 {NULL_EVENT,         NULL,            (DLD_STATE *)No_New_State}
};

const DLD_STATE Processing_Pmt[] =
{
 {DLD_LISTED,               NULL,     (DLD_STATE *)Exiting_State_Machine},
 {DLD_NOT_LISTED,           NULL,     (DLD_STATE *)Exiting_State_Machine},
 {DLD_PMT_HEADER_NOT_VALID, NULL,     (DLD_STATE *)Exiting_State_Machine},
 {NEW_CODE_ID,              NULL,     (DLD_STATE *)Exiting_State_Machine},
 {DLD_TIMER_UNAVAILABLE,    NULL,     (DLD_STATE *)Exiting_State_Machine},
 {DBM_TABLE_LOST,           NULL,     (DLD_STATE *)Exiting_State_Machine},
 {NULL_EVENT,               NULL,     (DLD_STATE *)No_New_State}
};

/***************************************************************************
 Function Name  : InitState
 Description    : Initialise State Machine for Find Download Code
 Pre            : 
 Post           : 
 Parameters:    :
 Global Effects :
 Returns:       : 
 ***************************************************************************/

static DLD_STATE *InitState(STATUS *ptr_initial_condition)
{
  *ptr_initial_condition = DLD_PMT_RECEIVED;
  return ((DLD_STATE *)&Initial_Findcode_State[0]);
}

/***************************************************************************
 Function Name  : FindDldCode
 Description    : State Machine for Find Download Code

 Pre            : An EMM indicating that a new DLD PMT has arrived has been
                  received.
 Post           : 
 Parameters:    : The above DLD PMT has been read and processed (i.e. checked
                  for matching version numbers etc)

 Global Effects :
 Returns:       : See state machine definitions at top of this file
 ***************************************************************************/

STATUS FindDldCode(void)
{
  STATUS status;
  STATUS initial_condition; /* enum used to start the machine off */
  DLD_STATE  *initial_state;    /* Pointer to one line of the const definitions */
  PROGRAM_FLOW_CONTROL *ptr_flow_control;

  ptr_flow_control = AccessProgramFlowControl();

  initial_state = InitState( &initial_condition);
  status = TraverseState(initial_state, initial_condition);

  if ((status != DLD_LISTED) && (status != DBM_TABLE_LOST))
  {
    ptr_flow_control->dld_in_progress = FALSE;
  }

  return (status);
}

/***************************************************************************
 Function Name  : ProcessPmt
 Description    : Process the PMT. If the header is found to be invalid
                  report the error otherwise process the ES info loop to
                  determine if a valid download is listed. If listed store
                  the location of the download within the multiplex.

 Pre            : Download PMT has been locked
 Post           : PMT has been processed and is left unlocked
                  
 Parameters:    : 
 Global Effects : 
 Returns:       : DLD_LISTED or DLD_PMT_HEADER_NOT_VALID 
                  or DLD_NOT_LISTED or NEW_CODE_ID or DBM_TABLE_LOST

 ***************************************************************************/

static STATUS ProcessPmt(void) 
{
  STATUS status;
  UBYTE *ptr_pmt;
  DB_ACCESS_CONTROL access;

  status = LockDbmTable(PMT, DOWNLOAD_SERVICE_ID, 0, &access, &ptr_pmt);

  if (status == DBM_TABLE_LOCKED)
  {
    status = ProcessPmtHeader(ptr_pmt);

    if (status == DLD_PMT_HEADER_VALID)
    {
      status = ProcessESInfo(ptr_pmt);
    }

    UnlockDbmTable(&access);
  }
  else
  {
    DldError(DLD_RECOVERABLE_ERROR,
             DLD_PMT_ERROR,
             DLD_CANNOT_LOCK_SECTION,
             "ProcessPmt");
  }

  return (status);
}

/***************************************************************************
 Function Name  : ProcessPmtHeader
 Description    : Validate the Download PMT Header, checking it for correct
                  fields.
 Pre            : Unvalidated PMT table
 Post           : Validated PMT table, dld_error_store updated if necessary
 Parameters:    : Pointer to a stored PMT table header
 Global Effects :
 Returns:       : DLD_PMT_HEADER_VALID or DLD_PMT_HEADER_NOT_VALID
 ***************************************************************************/

static STATUS ProcessPmtHeader(UBYTE *pmt)
{
  PMT_HEADER pmt_hdr;
  USHORT     size_hdr;
  STATUS status = DLD_PMT_HEADER_NOT_VALID;             /* default */

  GetPmtHeader (pmt, &pmt_hdr, &size_hdr);

  if ((pmt_hdr.table_id == PMT_TABLE_ID) &&
      (pmt_hdr.section_syntax_indicator == 1) &&
      (pmt_hdr.section_length <= (MAX_PMT_LENGTH - 3)) &&
      (pmt_hdr.section_number == 0) &&
      (pmt_hdr.last_section_number == 0)) 
  {                                    
    status = DLD_PMT_HEADER_VALID;
  }

  else 
  {
    DldError(DLD_RECOVERABLE_ERROR,
             DLD_PMT_ERROR,
             DLD_INVALID_HEADER,
             "ProcessPmtHeader");
  }
 
  return (status);
}

/***************************************************************************
 Function Name  : ProcessESInfo
 Description    : Search through the ES info loop of the PMT, check the
                  information in the code descriptor against the DTC.
                  Returns TRUE when a valid code_descriptor found or FALSE
                  when all the ES loop searched through without a match.

 Pre            : The PMT header is valid
 Post           : The location of a suitable download is stored
 Parameters:    : A PMT
 Global Effects : 
 Returns:       : DLD_LISTED or DLD_NOT_LISTED or NEW_CODE_ID  
                  or DLD_TIMER_UNAVAILABLE
 ***************************************************************************/

static STATUS ProcessESInfo(UBYTE *pmt)
{
  UBYTE *ptr_eos;                   /* Pointer to CRC at end of section */
  UBYTE *ptr_t1;                    /* Working pointer */
  UBYTE *ptr_cd;                    /* Working pointer */
  UBYTE *ptr_scd;                   /* Working pointer */
  USHORT size_hdr; 
  USHORT size_t1; 
  USHORT size_cd; 
  USHORT size_scd;
  CODE_DESCRIPTOR pmt_cd;                    
  SUB_CODE_DESCRIPTOR pmt_scd;                  
  PMT_TEMPLATE_1 pmt_t1;           
  PMT_HEADER pmt_hdr;
  DTC *ptr_dtc;
  SUBTABLE_INFO *ptr_subtable_info;
  PROGRAM_FLOW_CONTROL *ptr_flow_control;
  STATUS status = DLD_NOT_LISTED; /* default */
  BOOLEAN continue_loop = TRUE;

  ptr_dtc              = AccessDtc();
  ptr_subtable_info    = AccessSubTable();
  ptr_flow_control     = AccessProgramFlowControl();

  GetPmtHeader (pmt, &pmt_hdr, &size_hdr); 

  ptr_eos = pmt + (pmt_hdr.section_length+3-4); /*3 bytes at start,4 = CRC */
          
  ptr_t1 =  pmt + size_hdr + pmt_hdr.program_info_length;  

  /* ------ Loop through PMT_TEMPLATE_1's ------ */

  while ((ptr_t1 < ptr_eos) && continue_loop) 
  {
    GetPmtTemplate1 (ptr_t1, &pmt_t1, &size_t1);

    ptr_cd = ptr_t1 + size_t1;

    /* ------ Loop CODE_DESCRIPTORS only if stream type matches ------ */

    while ((pmt_t1.stream_type == CODE_DLD_STREAM_TYPE) &&
           (ptr_cd < (ptr_t1+size_t1+pmt_t1.ES_info_length)) && continue_loop)
    {
      GetCodeDescriptor (ptr_cd, &pmt_cd, &size_cd);
      if ((pmt_cd.descriptor_tag == EXTENDED_CODE_DESCRIPTOR_TAG) &&
          (pmt_cd.manufacturer_id == ptr_dtc->rx_type.manufacturer_id))

      { /* loop sub_code_descriptors if descriptor tag and manufac_id matches */

        ptr_scd = ptr_cd + size_cd;

        /* ------ Loop SUB_CODE_DESCRIPTORs ------ */

        while ((ptr_scd < (ptr_cd + pmt_cd.descriptor_length + 2))
                && continue_loop) /* +2 for descriptor_tag and _length */
        {
          GetSubCodeDescriptor (ptr_scd, &pmt_scd, &size_scd);
          if ( (pmt_scd.model_id == ptr_dtc->rx_type.model_id) && 
               (pmt_scd.hardware_id == ptr_dtc->rx_type.hardware_id) )
          {
            status = DLD_LISTED; 

            /* Check the code_id against last PMT's code_id */

            if (ptr_flow_control->dld_in_progress)
            { 
              if ((ptr_subtable_info->extended_code_id != 
                   pmt_scd.extended_code_id) ||
                  (ptr_subtable_info->last_cdt_subtable_id !=
                   pmt_scd.last_cdt_subtable_id))
              {
                status = NEW_CODE_ID;
              }
            }
            else
            {
              /* Start the timeout if it is a new download */
              if (DldTimerStart((USHORT)pmt_scd.download_timeout * 
                    EXTENDED_DLD_TIMEOUT_FACTOR) == DLD_TIMER_UNAVAILABLE)
              {
                status = DLD_TIMER_UNAVAILABLE;
              }
            }

            /* Record the PMT information in the appropriate store */
            ptr_subtable_info->extended_code_id = pmt_scd.extended_code_id;
            ptr_subtable_info->last_cdt_subtable_id = 
              pmt_scd.last_cdt_subtable_id;
            ptr_subtable_info->elementary_pid = pmt_t1.elementary_PID;
            ptr_subtable_info->cds_timeout = 
              (USHORT)pmt_scd.cds_timeout * EXTENDED_CDT_TIMEOUT_FACTOR;
            ptr_dtc->download_timeout = 
              (USHORT)pmt_scd.download_timeout * EXTENDED_DLD_TIMEOUT_FACTOR;

            continue_loop = FALSE; /* Come out of function */
          }          

          ptr_scd += size_scd;
        }
      }

      ptr_cd += (size_cd + pmt_cd.descriptor_length -1); /*-1 manufacturer_id */
    }

    ptr_t1 += (size_t1 + pmt_t1.ES_info_length);
  }

  if (status == DLD_NOT_LISTED)
  {
    DldError(DLD_RECOVERABLE_ERROR,
             DLD_PMT_ERROR,
             DLD_NOT_IN_SERVICE,
             "ProcessESInfo");
  }

  return (status);
}
