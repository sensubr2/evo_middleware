/*****************************************************************************
*  Copyright (c) 2003  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    NDS Core
*  Task/Module Name    :    Database Manager
*  File Name           :    sdt_st.c
*  Author              :    Ian Moore
*  Originated          :    06-01-2003
*
*  Description         :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.2  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:59:26  $
*
******************************************************************************/

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#include "hdievent.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "database.h"
#include "coretask.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "schduler.h"

#ifdef EITSC_OPEN_FILTER_MONITORING
#include "ts_db.h"
#include "ts_clnt_db.h"
#endif /* EITSC_OPEN_FILTER_MONITORING */

#include "sdt_st.h"
#include "sdt_tb.h"
#include "coredbg.h"

#ifdef ENABLE_SDT_FAST_LOAD
static void SubtableSectionAcquiredSDTGlobal(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
#endif /* ENABLE_SDT_FAST_LOAD */

#ifdef SDT_OPEN_FILTER_MONITORING
extern SDTOFM_ACQUISITION_STATE g_sdt_ofm_acquisition_state;
static STATUS LocateSDTSubtableInDBFromSection(SECTION *section, SUB_TABLE_SDT** sub_table);
static void SDTOpenFilterMonitoringSectionAcquired(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
static void CORESDTFillTableIdMask(UBYTE table_id, UBYTE *val, UBYTE *mask, UBYTE *mode);
static void CORESDTFillSectionNumberMask(UBYTE *val, UBYTE *mask, UBYTE *mode);
BOOLEAN SDTIsSectionRequired (HDI_PL_SECTION_ACQUIRED_XT  *pld);
#endif /* SDT_OPEN_FILTER_MONITORING */

static void SubTableSectionAcquiredSDT(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
static void SDTSectionAcquired(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
static void AcquisitionParamsSDT(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout);
static void AddSectionSDT(SUB_TABLE *self, SECTION *section);
BOOLEAN HandleSectionSdt(HDI_PL_SECTION_ACQUIRED_XT *pld, OS_EVENT **event, UBYTE *dest_id, ULONG *msg_ev);
void FreeSectionsSDT(SUB_TABLE_SDT *self);
static void FreeOldSections(SUB_TABLE *self);
static void FreeIncomingSDTSections(SUB_TABLE *self);
void SetVersion(SUB_TABLE *self, UBYTE version_number);
UBYTE GetVersion(SUB_TABLE *self);

const SUB_TABLE_CLASS_SDT sub_table_class_sdt =
{
    LockSubTable,
    UnlockSubTable,
    SetNextSubTable,
    GetNextSubTable,
    SetExtensions,
    GetExtensions,
    AllocationState,
    SubTableParams,
    AcquisitionParamsSDT,
    SubTableSectionAcquiredSDT,
    SubTableStatus,
    FreeSectionsSDT,
    GetFirstSection,
    SetPriority,
    GetPriority,
    SetXconnectionCommon,
    GetXconnectionCommon,
    GetNextSubTable,
    SetVersion,
    GetVersion
};


#ifdef ENABLE_SDT_FAST_LOAD
/*******************************************************************************
 *
 *  Function Name : SubtableSectionAcquiredSDTGlobal
 *  Description   : Process the arrival of a new SDT Other section with open filter
 *
 *  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
 *                  SECTION *section, XCONNECTION xconnection
 *  Returns       : None
 *
 ******************************************************************************/
static void SubtableSectionAcquiredSDTGlobal(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
{
    USHORT ver_no;
    TID_EXTENSIONS  st_extensions = {0};
    SUB_TABLE *sub_table;

    if ( new_version )
    {
        if (section != NULL)
        {
            st_extensions.sub_table_id_mask = EXTENSIONS_12;
            (*section->class->GetSectionExtensions)(&st_extensions,section);

            sub_table = GetSubTable((TABLE*)self->parent, (TID_EXTENSIONS *)&st_extensions, xconnection);

            if (sub_table != NULL)
            {
                ver_no = (*section->class->GetVersionNumber)(section);

                 /* Subtable is already completed and the version is of same as previous
                  * hence free the section
                  */
                if((STATUS_SET (sub_table->status, ST_COMPLETE)) &&
                    (ver_no == sub_table->version_number))
                {
                    (void) FreeSectionBuffer(section);
                }
                else
                {
                    SDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubtableSectionAcquiredSDTGlobal"," ver_no %d ext <%d %d>",ver_no,st_extensions.table_id_extension_1,st_extensions.table_id_extension_2));

                    SDTSectionAcquired(sub_table, new_version, section, xconnection);
                }
            }
            else
            {
                (void) FreeSectionBuffer(section);
            }
        }
    }
    else    /* version unchanged */
    {
        if (section != NULL)
        {
            (void) FreeSectionBuffer(section);
        }
    }
}

#endif /* ENABLE_SDT_FAST_LOAD */

/*******************************************************************************
 *
*  Function Name : AcquisitionParamsSDT
*  Description   : Get acquisition params of given subtable.
*
*  Parameters    : SUB_TABLE *self, ACQUISITION_PARAMS *acquisition_params,
*                  USHORT *timeout
*  Changes       : None.
*  Returns       : None.
*
******************************************************************************/
static void AcquisitionParamsSDT(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout)
{
#ifdef SDT_OPEN_FILTER_MONITORING

    UBYTE table_id;
    table_id = (*self->parent->class->GetTableId)(self->parent, self);
    *timeout = (*self->parent->class->GetTimeout)(self->parent, self);

    if ((SDTOFM_MONITORING_STARTED == g_sdt_ofm_acquisition_state)
        && (self->type == EXTENSIONS_NONE))
    {
         acq_params->type = ACQUISITION_PARAMS_TYPE_SEC_FILT_PARAMS;
         acq_params->params.sec_filt.control_word = DEMUX_SECT_FILTER_CW_IS_CRC_REQUIRED;
         acq_params->params.sec_filt.pid = (*self->parent->class->GetPid)(self);
         acq_params->params.sec_filt.value[0] = table_id;
         acq_params->params.sec_filt.mask[0]  = 0xFF;

         CORESDTFillTableIdMask(table_id,
                             &acq_params->params.sec_filt.value[0],
                             &acq_params->params.sec_filt.mask[0],
                             &acq_params->params.sec_filt.mode[0]);
         CORESDTFillSectionNumberMask(&acq_params->params.sec_filt.value[4],
                                     &acq_params->params.sec_filt.mask[4],
                                     &acq_params->params.sec_filt.mode[4]);
    }
    else
#endif /* SDT_OPEN_FILTER_MONITORING */
    {

        acq_params->type = ACQUISITION_PARAMS_TYPE_ACQ_PARAMS;
        *timeout = (*self->parent->class->GetTimeout)(self->parent, self);
        acq_params->params.acq_params.pid = (*self->parent->class->GetPid)(self);
        acq_params->params.acq_params.version_number = self->version_number;
        acq_params->params.acq_params.first_section_number = 0;

        /* what about new version needed  */
        if (STATUS_SET(self->status, ST_COMPLETE))
        {
            /* Check for negative filter flag */
            if ( ((TABLE*)(self->parent))->use_negative_filter == TRUE)
            {
                acq_params->params.acq_params.acquisition_mask = ACQUIRE_SUB_TABLE_VERSION_NEGATIVE;

                NEG_FILT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "AcquisitionParams", "Type:%d PID:%d",
                        ((TABLE*)(self->parent))->type,
                        acq_params->params.acq_params.pid));
            }
            else
            {
                acq_params->params.acq_params.acquisition_mask = ACQUIRE_SUB_TABLE_VERSION;
            }
        }
        else
        {
            acq_params->params.acq_params.acquisition_mask = ACQUIRE_SUB_TABLE;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : SubTableSectionAcquiredSDT
*  Description   : Process the arrival of a new SDT section.
*
*  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
*                  SECTION *section, XCONNECTION xconnection
*  Changes       : table_sdt, scheduler.
*  Returns       : None.
*
******************************************************************************/
static void SubTableSectionAcquiredSDT(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
{
#ifdef SDT_OPEN_FILTER_MONITORING
    if ((SDTOFM_MONITORING_STARTED == g_sdt_ofm_acquisition_state)
        && (EXTENSIONS_NONE == self->type))
    {
        SDTOpenFilterMonitoringSectionAcquired(self, new_version, section,  xconnection);
    }
    else
#endif /* #ifdef SDT_OPEN_FILTER_MONITORING */
    {
        SDTSectionAcquired(self, new_version, section, xconnection);
    }
}

 /*******************************************************************************
 *
 *  Function Name : SDTSectionAcquired
 *  Description   : Processes the arrival of an SDT section.
 *                  Adds incoming sections to an alternate section list,
 *                  then swaps subtables over when complete. This means
 *                  Service Data is constantly available - even during table update
 *
 *  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
 *                  SECTION *section, XCONNECTION xconnection
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void SDTSectionAcquired(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
{
    UBYTE new_version_number;

#ifdef ENABLE_SDT_FAST_LOAD
    if (EXTENSIONS_NONE == self->type)
    {
        SubtableSectionAcquiredSDTGlobal(self, new_version, section,  xconnection);
        return;
    }
#endif /* ENABLE_SDT_FAST_LOAD */

    if (new_version)   /* so only if this a new version */
    {
        if (section != NULL)
        {
            if ((STATUS_SET(self->status, ST_SUPPLEMENTARY))||(*section->class->TestCrcOk)(section, xconnection,TRUE))
            {
              if((*self->class->GetXconnection)(self) == xconnection)
              {
                  if ((*self->class->Lock)(self, DB_MAN_LOCK_TIMEOUT))  /* attempt to lock table */
                  {
                      if (!STATUS_SET(self->status, ST_UPDATING))   /* if not already ST_UPDATING */
                      {
                          /* Must be a new sub-table so set/reset the flags */
                          SET_STATUS(self->status, ST_EMPTY);
                          RESET_STATUS(self->status, ST_COMPLETE);
                          RESET_STATUS(self->status, ST_NEW_VERSION);
                          SET_STATUS(self->status, ST_UPDATING);
                      }

                      if (STATUS_SET(self->status, ST_UPDATING))       /* parent table locked */
                      {
                          /* get new_version_number from new section */
                          new_version_number = (*section->class->GetVersionNumber)(section);

                          if (!STATUS_SET(self->status, ST_EMPTY))
                          {
                              if (self->version_number != new_version_number)
                              {
                                  /* CQ695035: free the incoming sections on version change.*/
                                  FreeIncomingSDTSections(self);
                                  self->version_number = new_version_number;
                              }
                          }
                          else
                          {
                              /* CQ695035: First attempt to acquire might have timedout but few sections
                               * might be there in incoming sections, which needs to be freed as the
                               * ST status is ST_EMPTY */
                              FreeIncomingSDTSections(self);
                              self->version_number = new_version_number;
                          }

                          AddSectionSDT(self, section);     /* use modified version of AddSection */
                          if (STATUS_SET(self->status, ST_COMPLETE))
                          {
                              /* free current (old) sections */
                              FreeOldSections(self);
                              /* swap in the incoming_section section list */
                              self->section       = ((SUB_TABLE_SDT *)self)->incoming_section;
                              self->section_count = ((SUB_TABLE_SDT *)self)->incoming_section_count;
                              ((SUB_TABLE_SDT *)self)->incoming_section = NULL;
                              ((SUB_TABLE_SDT *)self)->incoming_section_count = 0;
                              RESET_STATUS(self->status, ST_UPDATING);

#ifdef SDT_OPEN_FILTER_MONITORING
                              /* Resetting flag ST_SCHEDULED_FOR_ACQ once all section acuired for a
                              sub table i.e. ST_COMPLETE is set*/
                              RESET_STATUS(self->status, ST_SCHEDULED_FOR_ACQ);
#endif
                              (void)(*self->class->Unlock)(self);

                              (*self->parent->acquisition_control->class->AllocationComplete)(
                                                                                        self,
                                                                        self->priority, self->parent);
                          }
                          else
                          {
                              (void)(*self->class->Unlock)(self);
                          }
                      }
                  }
                  else    /* unable to lock parent table */
                  {
                      (void) FreeSectionBuffer(section);
                  }
              }
              else      /* unable to get xconnection */
              {
                (void) FreeSectionBuffer(section);
              }
            }
            else    /* crc failure */
            {
                (void) FreeSectionBuffer(section);
            }
        }
        else    /* no memory available for acquisition */
        {
            /* some memory freeing based upon priority */
        }
    }
    else    /* version unchanged */
    {
#ifdef ENABLE_SDT_FAST_LOAD
        /* Do the AllocationComplete only for Normal Subtables and not the Global Subtable*/
        if (self->table_id_extension_1 != 0)
#endif /* ENABLE_SDT_FAST_LOAD */
        {
            if (STATUS_SET(self->status, ST_UPDATING))
            {
                /* (void)(*self->class->Unlock)(self);  shouldn't need to unlock */
                RESET_STATUS(self->status, ST_UPDATING);
            }

            (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : AddSectionSDT
 *  Description   : Add the SDT section to the alternate subtable list
 *
 *  Parameters    : SUB_TABLE *self, SECTION *section
 *  Changes       : self
 *  Returns       : none
 *
 ******************************************************************************/
void AddSectionSDT(SUB_TABLE *self, SECTION *section)
{
    UBYTE new_section_number;
    UBYTE next_section_number;
    SECTION *this_section = NULL;
    SECTION *next_section;

    new_section_number = (*section->class->GetSectionNumber)(section);
    next_section = ((SUB_TABLE_SDT *)self)->incoming_section;

    /* starting with the section currently pointed to in SubTable */
    while (next_section != NULL)
    {
        next_section_number = (*next_section->class->GetSectionNumber)(next_section); /* get its number */
        if (new_section_number <= next_section_number) /* is it <= the number of the new section */
        {
            break;    /* if so, jump out */
        }

        this_section = next_section;
        next_section = (*this_section->class->GetNextSection)(this_section); /* get the next section */
    }

    if (next_section == NULL) /* this is first new section or section num > current highest */
    {
        if (this_section == NULL)  /* must be first new section */
        {
            ((SUB_TABLE_SDT *)self)->incoming_section = section;
        }
        else    /* must be the highest section - numerically */
        {
            /* so set the next pointer of the previous section to this one */
            (*this_section->class->SetNextSection)(this_section, section);
        }

        /* set this section's next pointer to NULL, increment counter and set statuses */
        (*section->class->SetNextSection)(section, NULL);
        ((SUB_TABLE_SDT *)self)->incoming_section_count++;

        if (((SUB_TABLE_SDT *)self)->incoming_section_count == ((*section->class->GetLastSectionNumber)(section) + 1))
        {
            /* if we now have all the sections */
            SET_STATUS(self->status, ST_COMPLETE);
        }

        RESET_STATUS(self->status, ST_EMPTY);
        SET_STATUS(self->status, ST_NEW_VERSION);
    }
    else if (next_section_number != new_section_number)   /* new section must be < next section */
    {
        /* this_section can only be NULL if the 'while' loop above broke on first pass,
           i.e. this new section must be lower numerically than the current minimum */
        if (this_section == NULL)
        {
            /* so set the SubTable start pointer to this new one */
            ((SUB_TABLE_SDT *)self)->incoming_section = section;
        }
        else
        {
            /* so set the 'next' pointer of the section below to point to this one */
            (*this_section->class->SetNextSection)(this_section, section);
        }
        /* set this section's 'next' pointer to the one above it, increment counter, etc. */
        (*section->class->SetNextSection)(section, next_section);
        ((SUB_TABLE_SDT *)self)->incoming_section_count++;

        if (((SUB_TABLE_SDT *)self)->incoming_section_count == ((*section->class->GetLastSectionNumber)(section) + 1))
        {
            /* if we now have all the sections */
            SET_STATUS(self->status, ST_COMPLETE);
        }

        RESET_STATUS(self->status, ST_EMPTY);
        SET_STATUS(self->status, ST_NEW_VERSION);
    }
    else  /* new section number == an existing section number */
    {
        /* free the section */
        (void) FreeSectionBuffer(section);
    }
}

/*******************************************************************************
 *
 *  Function Name : FreeSectionsSDT
 *  Description   : Free sections of SDT - both current and new sections
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       : self
 *  Returns       : none.
 *
 ******************************************************************************/
void FreeSectionsSDT(SUB_TABLE_SDT *self)
{
    SECTION *free_section;
    SECTION *next_section;

    /* free current sections */
    free_section = self->section;
    while (free_section != NULL)
    {
        next_section = (*free_section->class->GetNextSection)(free_section);
        (void) FreeSectionBuffer(free_section);
        free_section = next_section;
    }
    self->section_count = 0;
    self->section = NULL;

    /* free incoming sections */
    free_section = self->incoming_section;
    while (free_section != NULL)
    {
        next_section = (*free_section->class->GetNextSection)(free_section);
        (void) FreeSectionBuffer(free_section);
        free_section = next_section;
    }
    self->incoming_section_count = 0;
    self->incoming_section = NULL;


    SET_STATUS(self->status, ST_EMPTY);       /* set sub-table empty */
    RESET_STATUS(self->status, ST_COMPLETE);
    RESET_STATUS(self->status, ST_NEW_VERSION);
}

/*******************************************************************************
 *
 *  Function Name : FreeOldSections
 *  Description   : Frees just the obsolete sections of an SDT sub-table
 *                  without modifying the status flags.
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       : self
 *  Returns       : none.
 *
 ******************************************************************************/
void FreeOldSections(SUB_TABLE *self)
{
    SECTION *free_section;
    SECTION *next_section;

    free_section = self->section;
    while (free_section != NULL)
    {
        next_section = (*free_section->class->GetNextSection)(free_section);
        (void) FreeSectionBuffer(free_section);
        free_section = next_section;
    }
    self->section_count = 0;
    self->section = NULL;
}

/*******************************************************************************
 *  Added for CQ695035.
 *  Function Name : FreeIncomingSDTSections
 *  Description   : Until ST_COMPLETE is set, the incoming sections are stored at
 *                : self->incoming_section. If there is change in version or first
 *                : attempt to acquire fails (subtable state is empty) then free the
 *                  entire incoming sections
 *  Parameters    : SUB_TABLE *self
 *  Changes       : self
 *  Returns       : none.
 *
 ******************************************************************************/
static void FreeIncomingSDTSections(SUB_TABLE *self)
{
    SECTION *free_section;
    SECTION *next_section;

    free_section = ((SUB_TABLE_SDT *)self)->incoming_section;
    while (free_section != NULL)
    {
        next_section = (*free_section->class->GetNextSection)(free_section);
        (void) FreeSectionBuffer(free_section);
        free_section = next_section;
    }
    ((SUB_TABLE_SDT*)self)->incoming_section_count = 0;
    ((SUB_TABLE_SDT *)self)->incoming_section = NULL;
}

 /*******************************************************************************
 *
 *  Function Name : SetVersion
 *  Description   : Set Version to given subtable
 *
 *  Parameters    : SUB_TABLE *self, version_number
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
 void SetVersion(SUB_TABLE *self, UBYTE version_number)
 {
  self->version_number = version_number;
 }

 /*******************************************************************************
 *
 *  Function Name : GetVersion
 *  Description   : Get Version of a given subtable
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       : none
 *  Returns       : version_number
 *
 ******************************************************************************/
 UBYTE GetVersion(SUB_TABLE *self)
 {
   return (self->version_number);
 }

/*******************************************************************************
*
*  Function Name : HandleSectionSdt
*  Description   : Checks for incoming SDT section whether required/not.
*  Parameters    : void *msg
*  Changes       : none
*  Returns       : BOOLEAN
*
  ******************************************************************************/
 BOOLEAN HandleSectionSdt(HDI_PL_SECTION_ACQUIRED_XT *pld, OS_EVENT **event, UBYTE *dest_id, ULONG *msg_ev)
 {
     BOOLEAN is_required = TRUE;

#ifdef SDT_OPEN_FILTER_MONITORING
     is_required = SDTIsSectionRequired(pld);
#endif

     if (TRUE == is_required)
     {
         *event = DBM_EV_QUEUE;
         *dest_id = DBM_TASK;
         *msg_ev = HDI_EV_SECTION_ACQUIRED_XT;
     }

     return is_required;
 }

#ifdef SDT_OPEN_FILTER_MONITORING
 /*******************************************************************************
 *
 *  Function Name : SDTOpenFilterMonitoringSectionAcquired
 *  Description   : Process the arrival of a new SDT Other section with open filter
 *
 *  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
 *                  SECTION *section, XCONNECTION xconnection
 *  Returns       : None
 *
 ******************************************************************************/
static void SDTOpenFilterMonitoringSectionAcquired(SUB_TABLE *self, BOOLEAN new_version,
                                                SECTION *section, XCONNECTION xconnection)
{
    UBYTE ver_no;
    SUB_TABLE *sub_table = NULL;
    STATUS     status = NOT_OK;

    if (section != NULL)
    {
        /* Locating the subtable based on extension in the ts database */
        status = LocateSDTSubtableInDBFromSection(section,(SUB_TABLE_SDT **)&sub_table);

        /*Subtable located*/
        if((status == TS_DB_STATUS_OK) && (sub_table != NULL))
        {
            ver_no = (*section->class->GetVersionNumber)(section);

            /*Subtable is already complete or version is not changed*/
            if((STATUS_SET (sub_table->status, ST_COMPLETE))
                &&(ver_no == (*((SUB_TABLE_SDT *)sub_table)->class->GetVersion)(sub_table)))
            {
                (void) FreeSectionBuffer(section);
            }
            else
            {
                SDTSectionAcquired(sub_table, new_version, section, xconnection);

                /*Need not schedule the subtable if it is completed by adding just one section*/
                if((!(STATUS_SET(sub_table->status, ST_SCHEDULED_FOR_ACQ))
                      && !(STATUS_SET(sub_table->status, ST_COMPLETE))))
                {
                   (*sub_table->parent->acquisition_control->class->ScheduleSubTable)(
                                                                    sub_table,
                                                                    NORMAL_PRIORITY);

                    SET_STATUS(sub_table->status, ST_SCHEDULED_FOR_ACQ);
                }
            }
        }
        else
        {
           (void) FreeSectionBuffer(section);
        }
    }
}

/*******************************************************************************
*
*  Function Name : LocateSDTSubtableInDBFromSection
*  Description   : Locate the subtable based on subtable extension in the
*                  database.
*
*  Parameters    : SECTION *section, SUB_TABLE_SDT** sub_table
*  Changes       : none
*  Returns       : status
*
******************************************************************************/
static STATUS LocateSDTSubtableInDBFromSection(SECTION *section, SUB_TABLE_SDT** sub_table)
{
    TID_EXTENSIONS  st_extensions = {0};
    TS_REF     ts_ref = {0};
    STATUS     status = NOT_OK;

    st_extensions.sub_table_id_mask = EXTENSIONS_12;

    (*section->class->GetSectionExtensions)(&st_extensions,section);

    ts_ref.ts_id  = st_extensions.table_id_extension_1;
    ts_ref.nw_id = st_extensions.table_id_extension_2;

    /* Locating the subtable based on extension in the ts database */

    status = (*table_sdt.sdt_ts_clnt_db->LocateItem)(
                                                     table_sdt.sdt_ts_clnt_db,
                                                     (const TS_REF *)&ts_ref,
                                                     (void *)sub_table);
    return status;

}
 /*******************************************************************************
 *
 *  Function Name : SDTIsSectionRequired
 *  Description   : Check whether incoming section is required/NOT.
 *
 *  Parameters    : void *msg
 *  Changes       : none
 *  Returns       : is_required
 *
 ******************************************************************************/
BOOLEAN SDTIsSectionRequired (HDI_PL_SECTION_ACQUIRED_XT  *pld)
 {
    BOOLEAN                     is_section_required = TRUE;
    SECTION                     *section = NULL;
    SUB_TABLE                   *sub_table = NULL;
    STATUS                      status = NOT_OK;
    UBYTE                       ver_no;

    if(SDTOFM_FTA_STARTED == g_sdt_ofm_acquisition_state)
    {
        is_section_required = TRUE;
    }
    else if(SDTOFM_MONITORING_STARTED == g_sdt_ofm_acquisition_state)
    {
        if (pld != NULL)
        {
            section = (SECTION *)pld->section_buffer_id;

            if(section != NULL)
            {
                status = LocateSDTSubtableInDBFromSection(section, (SUB_TABLE_SDT **)&sub_table);

                if((status == TS_DB_STATUS_OK) && (sub_table != NULL))
                {
                    ver_no = (*section->class->GetVersionNumber)(section);

                    if(ver_no == (*((SUB_TABLE_SDT *)sub_table)->class->GetVersion)(sub_table))
                    {
                        /* if Table is already schedule allow the section */
                        if(STATUS_SET(sub_table->status, ST_SCHEDULED_FOR_ACQ))
                        {
                            is_section_required = TRUE;
                        }
                        else
                        {
                            /* version unchanged */
                            is_section_required = FALSE;
                        }
                    }
                    else
                    {
                    /* Version mismatch Allow Normal flow!! */
                        is_section_required = TRUE;
                    }
                }
                else
                {
                    /* Not able to locate subtable*/
                    is_section_required = FALSE;
                }
            }
            else
            {
                /* Section is NULL*/
                is_section_required = FALSE;
            }
        }
    }

    return is_section_required;
 }

 /*******************************************************************************
 *
 *  Function Name : CORESDTFillTableIdMask
 *  Description   : Set TableId Mask
 *
 *  Parameters    : UBYTE table_id,UBYTE *val, UBYTE *mask, UBYTE *mode
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void CORESDTFillTableIdMask(UBYTE table_id, UBYTE *val, UBYTE *mask, UBYTE *mode)
{
    /* In mode 0 represents positive filtering and 1 represents negative filtering
     * 0x46 - 0100 1100
     *
     * Value shall be 0100 1100 mode shall be 0000 0000
     *
     */

    if (table_id == 0x46)
    {
        *val = 0x46; /*  0100 1100*/
        *mode = 0x00; /* 0000 0000 */
        *mask = 0xFF;
    }
}
 /*******************************************************************************
 *
 *  Function Name : CORESDTFillSectionNumberMask
 *  Description   : Set Section Number Mask
 *
 *  Parameters    : UBYTE *val, UBYTE *mask, UBYTE *mode
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void CORESDTFillSectionNumberMask(UBYTE *val, UBYTE *mask, UBYTE *mode)
{
   /* In mode 0 represents positive filtering and 1 represents negative filtering
    * section number 0x00 - 0000 0000 is expected
    *
    * Value should be 0000 000(1) and mode shall be 0000 000(1)
    * Hence 0000 000(*), if this * is not 1, it will allow, thus section 0
    * will arrive
    */

    *mask = 0xFF; /* 1111 1111 - here all bits has to considered */
    *val = 0x00; /* 0000 000(1) - bracketed is expected to be 0 in resulting sections */
    *mode = 0x00; /* 0000 000(1) - bracketed is negatively filtered */

}
#endif /* SDT_OPEN_FILTER_MONITORING */

