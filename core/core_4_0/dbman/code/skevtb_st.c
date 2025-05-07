/*****************************************************************************
*  Copyright (c) 2019  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DBManager: SKEVTB Sub-table
*  File Name           :  skevtb_st.c
*  Author              :  Surya Bhagavan Surampudi
*  Originated          :  23/12/2019
*
*  Description         :  SKEVTB-SC subtable methods.
*                      :
*****************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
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
#include "api_cmm.h"
#include "apidbm.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "database.h"

#include "coredbg.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"

#include "skevtb_tb.h"
#include "skevtb_st.h"
#include "schduler.h"
#include "system_common.h"
#include "saevtb_sqlite.h"

#include "asp_init.h"
#include "asp_cfg.h"

static void SubTableSectionAcquiredSKEVTBSC(SUB_TABLE *self,
              BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
static void AddSKEVTBScSection(SUB_TABLE *self, SECTION *section);
static void AcquisitionParamsSKEVTBSC(SUB_TABLE *self,
                    ACQUISITION_PARAMETERS *acq_params, USHORT *timeout);

const SUB_TABLE_CLASS_SKEVTB_SC sub_table_class_skevtb_sc =
{
  LockSubTable,
  UnlockSubTable,
  SetNextSubTable,
  GetNextSubTable,
  SetExtensions,
  GetExtensions,
  AllocationState,
  SubTableParams,
  AcquisitionParamsSKEVTBSC,
  SubTableSectionAcquiredSKEVTBSC,
  SubTableStatus,
  FreeSections,
  GetFirstSection,
  SetPriority,
  GetPriority,
  SetXconnectionCommon,
  GetXconnectionCommon,
  GetNextSubTable,
};

/*******************************************************************************
*
*  Function Name : SubTableSectionAcquiredSKEVTBSC
*  Description   : Process the arrival of a new SKEVTB-SC section.
*
*  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
*                  SECTION *section, XCONNECTION xconnection
*  Changes       : table_skevtb_sch, scheduler...
*  Returns       : None.
*
******************************************************************************/
static void SubTableSectionAcquiredSKEVTBSC(SUB_TABLE *self,
                BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
{
    UBYTE new_version_number = 0;
    UBYTE skevtb_table_id    = INVALID_TABLE_ID;
    BOOLEAN table_changed    = FALSE;
    UBYTE dummy_payload = 0;

    if (new_version)
    {
        if (section != NULL)
        {
            if((*self->class->GetXconnection)(self) == xconnection)
            {
                if(STATUS_SET (self->status, ST_NO_SI_ACQUIRE))
                {
                    if (STATUS_SET(self->status, ST_UPDATING))
                    {
                        FreeSections(self);
                        (void)(*self->class->Unlock)(self);
                        RESET_STATUS(self->status, ST_UPDATING);
                    }
                    else
                    {
                        RESET_STATUS(self->status, ST_NEW_VERSION);
                    }
                    /* moved out common for if and else case */
                    (void) FreeSectionBuffer(section);
                    (*self->parent->acquisition_control->class
                            ->AllocationComplete)(self, self->priority,
                            self->parent);
                    return;
                }
            }
            if ((*section->class->TestCrcOk)(section, xconnection,TRUE))
            {
                if((*self->class->GetXconnection)(self) == xconnection)
                {
                    if (!STATUS_SET(self->status, ST_UPDATING))
                    {
                        if((*self->class->Lock)(self, DB_MAN_LOCK_TIMEOUT))
                        {
                            SET_STATUS(self->status, ST_UPDATING);
                        }
                    }
                    if (STATUS_SET(self->status, ST_UPDATING)) /* parent table locked */
                    {
                        skevtb_table_id = GetTableIdOfSubTable(self);
                        if(skevtb_table_id!= INVALID_TABLE_ID)
                        {
                            if(skevtb_table_id != (*section->class->GetSectionData)(section)[0])
                            {
                               SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                   "SubTableSectionAcquiredSKEVTBSC",
                                   "SKEVTB Table transition [%X->%X]",skevtb_table_id,(*section->class->GetSectionData)(section)[0]));
                               table_changed = TRUE;
                             }
                        }
                        new_version_number = (*section->class->GetVersionNumber)(section);
                        if (!STATUS_SET(self->status, ST_EMPTY))
                        {
                            if (self->version_number != new_version_number)
                            {
                                if(table_changed)
                                {
                                    /*If table transition happened delete records based on time*/
                                    ASP_PostEvent(ASP_EV_DELETE_EXPIRED_ROWS_IN_DB,
                                             (void *)&dummy_payload, sizeof(UBYTE));
                                }
                                else
                                {
                                    /* notify the version update */
                                      ASP_PostEvent(ASP_EV_VERSION_UPDATE_RECEIVED,
                                                 (void *)&dummy_payload, sizeof(UBYTE));

                                }
                                FreeSections(self);
                                self->version_number = new_version_number;
                            }
                            /*If version is same*/
                            else
                            {
                                 if(table_changed)
                                 {
                                    /*If table transition happened delete records based on time*/
                                    ASP_PostEvent(ASP_EV_DELETE_EXPIRED_ROWS_IN_DB,
                                           (void *)&dummy_payload, sizeof(UBYTE));
                                    FreeSections(self);
                                    self->version_number = new_version_number;
                                 }
                            }
                        }
                        else
                        {
                            self->version_number = new_version_number;
                        }
                        AddSKEVTBScSection(self, section);
                        if (STATUS_SET(self->status, ST_COMPLETE))
                        {
                            (void)(*self->class->Unlock)(self);
                            RESET_STATUS(self->status, ST_UPDATING);
                            (*self->parent->acquisition_control->class
                                     ->AllocationComplete)(self,
                                     self->priority, self->parent);
                        }
                    }
                    else	/* unable to lock parent table */
                    {
                        (void) FreeSectionBuffer(section);
                        SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                       "Unable lock parent table, ",
                                       "Section buffer freed."));
                    }
                }
                else
                {
                    (void) FreeSectionBuffer(section);
                    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "xconnection issue, ",
                                " Section buffer freed."));
                }
            }
            else /* crc failure */
            {
                (void) FreeSectionBuffer(section);
                SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CRC Check ",
                                         " Failed, Section buffer freed."));
            }
        }
    }
    else	/* version unchanged */
    {
        if (STATUS_SET(self->status, ST_UPDATING))
        {
            (void)(*self->class->Unlock)(self);
            RESET_STATUS(self->status, ST_UPDATING);
        }

        (*self->parent->acquisition_control->class->AllocationComplete)(self,
                 self->priority, self->parent);
    }
}

/*******************************************************************************
 *
 *  Function Name : AddSectionBAT
 *  Description   : Add the BAT section to the alternate subtable list
 *
 *  Parameters    : SUB_TABLE *self, SECTION *section
 *  Changes       : self
 *  Returns       : none
 *
 ******************************************************************************/
void AddSKEVTBScSection(SUB_TABLE *self, SECTION *section)
{
    UBYTE new_section_number = 0;
    UBYTE next_section_number = 0;
    SECTION *this_section = NULL;
    SECTION *next_section = NULL;
    DB_ACCESS_CONTROL access;
    uint32_t  payload = self->version_number;

    new_section_number = (*section->class->GetSectionNumber)(section);
    next_section = self->section;
    while (next_section != NULL)
    {
        next_section_number = (*next_section->class
                               ->GetSectionNumber)(next_section);
        if (new_section_number <= next_section_number)
        {
            break;
        }
        this_section = next_section;
        next_section = (*this_section->class->GetNextSection)(this_section);
    }
    if (next_section == NULL)
    {
        /* add the section */
        if (this_section == NULL)
        {
            self->section = section;
        }
        else
        {
            (*this_section->class->SetNextSection)(this_section, section);
        }
        (*section->class->SetNextSection)(section, NULL);
        self->section_count++;

        printSKEVTBSectionData((*section->class->GetSectionData)(section), SECTION_RANDOM_LENGTH);

        /* setup access structure */
        access.table = (TABLE*)&table_skevtb_sc;
        access.sub_table = self;
        access.section = NULL;
        access.day_offset = 0;
        access.start_date = 0;

        SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddSKEVTBScSection",
                                                      "DistillSectionSKEVTB()"));

        if (OK != DistillSectionSKEVTB(&access,
                                       (*section->class->GetSectionData)(section)))
        {
            SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddSKEVTBScSection",
                                                "DistillSectionSKEVTB() ERROR"));
        }
        else
        {
            SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddSKEVTBScSection",
                                             "DistillSectionSKEVTB() Completed"));
        }

        if (self->section_count == ((*section->class
                                 ->GetLastSectionNumber)(section) + 1))
        {
            SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                           "AddSKEVTBScSection",
                                           "SKEVTB Schedule ST_COMPLETE"));

            SET_STATUS(self->status, ST_COMPLETE);

            /* Posting the schedule update event to ASP Task, payload is holding version number */
            ASP_PostEvent(ASP_EV_DB_SCHEDULE_UPDATE, (void *)&payload, sizeof(payload));
        }
        RESET_STATUS(self->status, ST_EMPTY);
        SET_STATUS(self->status, ST_NEW_VERSION);
    }
    else if (next_section_number != new_section_number)
    {
        /* add the section */
        if (this_section == NULL)
        {
            self->section = section;
        }
        else
        {
            (*this_section->class->SetNextSection)(this_section, section);
        }
        (*section->class->SetNextSection)(section, next_section);
        self->section_count++;

        printSKEVTBSectionData((*section->class->GetSectionData)(section), SECTION_RANDOM_LENGTH);

        /* setup access structure */
        access.table = (TABLE*)&table_skevtb_sc;
        access.sub_table = self;
        access.section = NULL;
        access.day_offset = 0;
        access.start_date = 0;

        SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddSKEVTBScSection",
                                                  "DistillSectionSKEVTB()"));

        if (OK != DistillSectionSKEVTB(&access,
                                    (*section->class->GetSectionData)(section)))
        {
            SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddSKEVTBScSection",
                                              "DistillSectionSKEVTB() ERROR"));
        }
        else
        {
            SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddSKEVTBScSection",
                                              "DistillSectionSKEVTB() Completed"));
        }

        if (self->section_count
              == ((*section->class->GetLastSectionNumber)(section) + 1))
        {
            SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                   "AddSKEVTBScSection",
                   "SKEVTB Schedule ST_COMPLETE"));

            SET_STATUS(self->status, ST_COMPLETE);

            /* Posting the schedule update event to ASP Task, payload is holding version number */
            ASP_PostEvent(ASP_EV_DB_SCHEDULE_UPDATE, (void *)&payload, sizeof(payload));
        }
        RESET_STATUS(self->status, ST_EMPTY);
        SET_STATUS(self->status, ST_NEW_VERSION);
    }
    else
    {
        (void) FreeSectionBuffer(section);
    }
}

/*******************************************************************************
*
*  Function Name : AcquisitionParamsSKEVTBSC
*  Description   : Get acquisition params of given subtable.
*
*  Parameters    : SUB_TABLE *self, ACQUISITION_PARAMS *acquisition_params,
*                  USHORT *timeout
*  Changes       : None.
*  Returns       : None.
*
******************************************************************************/
static void AcquisitionParamsSKEVTBSC(SUB_TABLE *self,
                          ACQUISITION_PARAMETERS *acq_params, USHORT *timeout)
{
    UBYTE table_id = INVALID_TABLE_ID;

    AcquisitionParams (self, acq_params, timeout);

    table_id = (*self->parent->class->GetTableId)(self->parent, self);
    acq_params->type = ACQUISITION_PARAMS_TYPE_SEC_FILT_PARAMS;
    acq_params->params.sec_filt.control_word = DEMUX_SECT_FILTER_CW_IS_CRC_REQUIRED;
    acq_params->params.sec_filt.pid = (*self->parent->class->GetPid)(self);
    acq_params->params.sec_filt.value[0] = table_id;
    acq_params->params.sec_filt.mask[0]  = 0xFC;
    acq_params->params.sec_filt.mode[0] = 0x00;
    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AcquisitionParamsSKEVTBSC",
                                   "table_id[0x%x] pid[0x%x]",
                                   table_id, acq_params->params.sec_filt.pid));
}

/*******************************************************************************
 *
 *  Function Name : SKEVTBScScheduleSubTable
 *  Description   : schedule SKEVTB SC sub table
 *  Parameters    : SUB_TABLE_SKEVTB_SC *self
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SKEVTBScScheduleSubTable(SUB_TABLE_SKEVTB_SC *self)
{
    STATUS status = OK;

    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "SKEVTBScScheduleSubTable ",
                                  "Enter priority[%u]", (*self->class->GetPriority)(self)));

    (*self->parent->acquisition_control->class
            ->ScheduleSubTable)((SUB_TABLE *)self,
            (*self->class->GetPriority)(self));

    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "SKEVTBScScheduleSubTable ",
                                  "Exit"));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SKEVTBScDescheduleSubTable
 *  Description   : Deschedule SKEVTB SC sub table
 *  Parameters    : SUB_TABLE_SKEVTB_SC *self
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SKEVTBScDescheduleSubTable(SUB_TABLE_SKEVTB_SC *self)
{
    STATUS status = OK;

    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "SKEVTBScDescheduleSubTable ",
                                  "Enter"));

    (void)(*self->parent->acquisition_control->class
                                ->DescheduleSubTable)((SUB_TABLE *)self);

    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "SKEVTBScDescheduleSubTable ",
                                  "Exit"));

    return status;
}

