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
*  Task/Module Name    :  DBManager: PMT Sub-table
*  File Name           :  pmt_st.c
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  PMT subtable methods. PMT is acquired for every
*                         xconnections if the service monitor requests
*                         it selecting a service.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.13  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:59:24  $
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
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apisienq.h"

/* Intermodule includes */
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "si_nq.h"
#include "coredbg.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "pmt_st.h"
#include "schduler.h"

static void SetPmtPid(SUB_TABLE *self);
static void ResetPmtPid(SUB_TABLE *self);
static void AcquisitionParamsPMT(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout);
static void SubTableSectionAcquiredPMT(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
static void SubTableParamsPMT(SUB_TABLE *self, SUB_TABLE_PARAMS *sub_table_params);

/* service monitor pmt sub-table class instantiation */

const SUB_TABLE_CLASS_PMT sub_table_class_pmt =
{
    LockSubTable,
    UnlockSubTable,
    SetNextSubTable,
    GetNextSubTable,
    SetExtensions,
    GetExtensions,
    AllocationState,
    SubTableParamsPMT,
    AcquisitionParamsPMT,
    SubTableSectionAcquiredPMT,
    SubTableStatus,
    FreeSections,
    GetFirstSection,
    SetPriority,
    GetPriority,
    SetXconnectionSubTable,
    GetXconnectionSubTable,
    GetNextXlink,
    SetPmtPid,
    ResetPmtPid
};


/*******************************************************************************
 *
 *  Function Name : SetPmtPid
 *  Description   : Get PID of PMT from the PAT and store the value in given
 *                  subtable.
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       : table_pmt
 *  Returns       : None.
 *
 ******************************************************************************/
static void SetPmtPid(SUB_TABLE *self)
{
    STATUS pid_status;
    USHORT pmt_pid;

    pid_status = ExtractServicePmtPID(self->table_id_extension_1,
                                      &pmt_pid,
                                      (*self->class->GetXconnection)(self));
    if (pid_status == OK)
    {
        ((SUB_TABLE_PMT *)self)->pid = pmt_pid;
        SET_STATUS(self->status, ST_VALID_PID);
    }
    else
    {
        ((SUB_TABLE_PMT *)self)->pid = 0;
        RESET_STATUS(self->status, ST_VALID_PID);
    }
    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetPmtPid","XCONN_DBG - at[%u] SetPmtPid xconn %d %d", OSTimeGet(), self->xconnection, ((SUB_TABLE_PMT *)self)->pid ));
}


/*******************************************************************************
 *
 *  Function Name : ResetPmtPid
 *  Description   : Clear PID of given subtable.
 *
 *  Parameters    : SUB_TABLE *self
 *  Changes       : table_pmt
 *  Returns       : None
 *
 ******************************************************************************/
static void ResetPmtPid(SUB_TABLE *self)
{
    ((SUB_TABLE_PMT *)self)->pid = 0;
    RESET_STATUS(self->status, ST_VALID_PID);
}


/*******************************************************************************
 *
 *  Function Name : AcquisitionParamsPMT
 *  Description   : Get the acquisition params of given subtable and store
 *                  the values in "acq_params".
 *
 *  Parameters    : SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params,
 *                  USHORT *timeout
 *  Changes       : table_pmt
 *  Returns       : None.
 *
 ******************************************************************************/
static void AcquisitionParamsPMT(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout)
{
    ACQUISITION_PARAMS * acquisition_params = &acq_params->params.acq_params;

    acq_params->type = ACQUISITION_PARAMS_TYPE_ACQ_PARAMS;

    acquisition_params->pid = ((SUB_TABLE_PMT *)self)->pid;
    *timeout = (*self->parent->class->GetTimeout)(self->parent, self);
    /* Added & moved for the more stringent HDI checks */
    acquisition_params->version_number = self->version_number;
    acquisition_params->first_section_number = 0;

    PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AcquisitionParamsPMT", "SubTable Status(%x) Negfilter(%x)",
        self->status,
        ((TABLE*)(self->parent))->use_negative_filter));

    if ((STATUS_SET(self->status, ST_COMPLETE)) && (!STATUS_SET(self->status, ST_MISSING)) && (!STATUS_SET(self->status, ST_CACHE)))
    {
        /* Check for negative filter flag */
        if ((((TABLE*)(self->parent))->use_negative_filter == TRUE) 
#ifdef ENABLE_DATA_SERVICE
            && (FALSE == IsThisDataServiceId(self->table_id_extension_1)) /* negative filter is not required for data service pmt request */
#endif /* ENABLE_DATA_SERVICE */
            )
        {
            acquisition_params->acquisition_mask = ACQUIRE_SUB_TABLE_VERSION_NEGATIVE;

            NEG_FILT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "AcquisitionParamsPMT", "PID:%d acquisition_mask:%d -veFilter:%d",
                acquisition_params->pid,
                acquisition_params->acquisition_mask,
                ((TABLE*)(self->parent))->use_negative_filter ));

        }
        else
        {
            acquisition_params->acquisition_mask = ACQUIRE_SUB_TABLE_VERSION;
        }
    }
    else
    {
        acquisition_params->acquisition_mask = ACQUIRE_SUB_TABLE;
    }
}


/*******************************************************************************
 *
 *  Function Name : SubTableSectionAcquiredPMT
 *  Description   : Control the arrival of a PMT section.
 *
 *  Parameters    : SUB_TABLE *self, BOOLEAN new_version,
 *                  SECTION *section, XCONNECTION xconnection
 *  Changes       : table_pmt, scheduler...
 *  Returns       : None
 *
 ******************************************************************************/
static void SubTableSectionAcquiredPMT(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection)
{
    UBYTE new_version_number;

    if (!STATUS_SET(self->status, ST_MISSING))
    {
        if (new_version)
        {
            if (section != NULL)
            {            
                if ((STATUS_SET(self->status, ST_SUPPLEMENTARY))||(*section->class->TestCrcOk)(section, xconnection,TRUE))
                {
                  if((*self->class->GetXconnection)(self) == xconnection)
                  {
                    if (!STATUS_SET(self->status, ST_UPDATING))
                    {
                        if ((*self->class->Lock)(self, DB_MAN_LOCK_TIMEOUT))
                        {
                            SET_STATUS(self->status, ST_UPDATING);
                        }
                    }
                    if (STATUS_SET(self->status, ST_UPDATING))       /* parent table locked */
                    {
                        new_version_number = (*section->class->GetVersionNumber)(section);
                        if (!STATUS_SET(self->status, ST_EMPTY))
                        {
                            PMT_CACHE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubTableSectionAcquiredPMT", "ST_CACHE SubTable Status(%x) Ver{Old(%d)-New(%d)}",
                                    self->status,
                                self->version_number,
                                new_version_number));

                            if ((self->version_number != new_version_number) || (STATUS_SET(self->status, ST_CACHE)))
                            {
#ifdef ENABLE_PMT_CACHING_SUPPORT
                                /*
                                 * Reset the cache ptr to NULL here, since in multi section case we free the sections and if we channel change
                                 * before subtable completes and we will end up the cache sections pointing to invalid pointer. Hence we need to update
                                 * NULL to the pointer in cache.
                                 * Also this fn should be called before FreeSections() called, since we use subtable pinter as cache pointer to calculate
                                 * the f_free_mem_available_for_pmt_cache.
                                 */
                                ResetCachedPMTSectionsForCurrTSRef(xconnection, self);
#endif /* ENABLE_PMT_CACHING_SUPPORT */
                                FreeSections(self);
                                self->version_number = new_version_number;
                            }
                        }
                        else
                        {
                            self->version_number = new_version_number;
                        }
                        AddSection(self, section);

                        /* Handled for multiple pmt sections */
                        RESET_STATUS(self->status, ST_CACHE);

                        if (STATUS_SET(self->status, ST_COMPLETE))
                        {
                            (void)(*self->class->Unlock)(self);
                            RESET_STATUS(self->status, ST_UPDATING);
                            (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
                        }
                    }
                    else    /* unable to lock parent table */
                    {
                        (void) FreeSectionBuffer(section);
                    }
                  }
                  else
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
            if (STATUS_SET(self->status, ST_UPDATING))
            {
                (void)(*self->class->Unlock)(self);
                RESET_STATUS(self->status, ST_UPDATING);
            }
            (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
        }
    }
    else
    {
        if (section != NULL)
        {
           if ((STATUS_SET(self->status, ST_SUPPLEMENTARY))||(*section->class->TestCrcOk)(section, xconnection,TRUE))
            {
                if (!STATUS_SET(self->status, ST_UPDATING))
                {
                    if ((*self->class->Lock)(self, DB_MAN_LOCK_TIMEOUT))
                    {
                        SET_STATUS(self->status, ST_UPDATING);
                    }
                }
                if (STATUS_SET(self->status, ST_UPDATING))       /* parent table locked */
                {
                    new_version_number = (*section->class->GetVersionNumber)(section);
                    if (!STATUS_SET(self->status, ST_EMPTY))
                    {
                        FreeSections(self);
                    }
                    self->version_number = new_version_number;
                    AddSection(self, section);
                    if (STATUS_SET(self->status, ST_COMPLETE))
                    {
                        (void)(*self->class->Unlock)(self);
                        RESET_STATUS(self->status, ST_UPDATING);
                        RESET_STATUS(self->status, ST_MISSING);
                        (*self->parent->acquisition_control->class->AllocationComplete)(self, self->priority, self->parent);
                    }
                }
                else    /* unable to lock parent table */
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
}

/*******************************************************************************
 *
 *  Function Name : SubTableParamsPMT
 *  Description   : Get sub_table_params of PMT subtable
 *
 *  Parameters    : SUB_TABLE *self, SUB_TABLE_PARAMS *sub_table_params
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void SubTableParamsPMT(SUB_TABLE *self, SUB_TABLE_PARAMS *sub_table_params)
{
    if(NULL != self)
    {
        sub_table_params->table_id = (*self->parent->class->GetTableId)(self->parent, self);

        if (IP_VOD_DEFAULT_SERVICE_ID == self->table_id_extension_1)
        {
            sub_table_params->sub_table_id_mask = EXTENSIONS_NONE;
        }
        else
        {
          /* The follow through in the switch statement below is intentional;
             the usage of any particular table id extension necessarily entails
             the usage of those which follow in the switch. */
/*lint -e616*/
            switch (self->type)
            {
                case EXTENSIONS_123:
                    sub_table_params->table_id_extension_3 = self->table_id_extension_3;
                case EXTENSIONS_12:
                    sub_table_params->table_id_extension_2 = self->table_id_extension_2;
                case EXTENSIONS_1:
                    sub_table_params->table_id_extension_1 = self->table_id_extension_1;
                case EXTENSIONS_NONE:
                    sub_table_params->sub_table_id_mask = self->type;
                    break;
                default:
                    break;
            }
/*lint +e616*/
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : GetServicePmtPID
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS GetServicePmtPID(USHORT service_id, USHORT *pid, XCONNECTION xconnection)
{
    STATUS status = PID_NOT_PRESENT;
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    USHORT timeout = PMT_TIMEOUT;

    tid_extensions.table_id_extension_1 = service_id;
    tid_extensions.sub_table_id_mask = EXTENSIONS_1;

    status = OpenTable(&access, PMT, PMT_TIMEOUT, xconnection);
    if (status == OK)
    {
        status = LocateSubTable(&access, &tid_extensions);
        if (status == OK)
        {
            *pid =((SUB_TABLE_PMT *)access.sub_table)->pid;
        }
        CloseTable(&access);
    }

    return status;
}

