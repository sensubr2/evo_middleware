/*****************************************************************************
*  Copyright (c) 2004  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core
*  Task/Module Name    :    DBManager
*  File Name           :    oct_tb.c
*  Author              :    Chris Power
*  Creation Date       :    21/06/04
*
*  Description         :    This file contains the Out Of Band Configuration
*                      :    table (OCT).
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.2  $$Author:   natarajanb  $$Date:   Aug 14 2007 16:03:30  $
*
******************************************************************************/
#ifdef OCT_USED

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
#include "apiinit.h"
#include "apidbm.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apierror.h"
#include "apisvm.h"
#include "apirtc.h"

/*Intermodule Include*/
#include "xt_t048.h"
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "dbconfig.h"
#include "rtc.h"
#include "database.h"
#include "coredbg.h"
#include "enqutils.h"
#include "diagerror.h"
#include "core_cfg.h"

/* Intramodule includes */
#include "dbm_if.h"
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "dbman.h"
#include "schduler.h"
#include "freelist.h"
#include "oct_tb.h"

static void NewTransportStreamOCT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection );
static void OctSubTableComplete(TABLE *self, SUB_TABLE *sub_table);
static STATUS EnableOct(TABLE *self, USHORT region_id);
static STATUS DisableOct(TABLE *self, USHORT region_id);
static TABLE *OctMatchTableId(USHORT table_id);

OCT_TABLE_CLASS oct_class =
{
    InitialiseTable,
    ScheduleTable,
    DescheduleTable,
    XconnectionCreated,
    XconnectionDestroyed,
    NewTransportStreamOCT,
    OctSubTableComplete,
    GetFirstSubTable,
    GetTableId,
    GetTimeout,
    GetPid,
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,
#endif
    OctMatchTableId,
    EnableOct,
    DisableOct
};

/* Out-of-Band Configuration Table object instantiation */
OCT_TABLE oob_configuration_table =
{
    &oct_class,
    OCT,
    0,
    0,
    NULL,
    (ACQUISITION_CONTROLLER *)&scheduler,
    NULL
};

/*******************************************************************************
 *
 *  Function Name : NewTransportStream
 *  Description   : This function will be called when the STB changes transport
 *                : stream.
 *
 *  Parameters    : TABLE *self
 *                :     - reference to self.
 *                : TRANSPORT_REF *transport_ref
 *                :     - reference of new S
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void NewTransportStreamOCT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
    OOB_CONFIG_PARAM    oob_cfg_param;
    SUB_TABLE *sub_table;
    TID_EXTENSIONS st_extensions = {0, 0, 0, EXTENSIONS_NONE};

    if((GetCommonXconnectionNumber() == xconnection) && (self->sub_table != NULL) &&
        (self->acquisition_control == (ACQUISITION_CONTROLLER *)&scheduler))
    {
        sub_table = self->sub_table;
        if(ActionStopSIAcquire(self,transport_ref) != OK)
        {
            while (sub_table != NULL)
            {
                SET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
            }
            return;
        }
        else
        {
            while (sub_table != NULL)
            {
                RESET_STATUS(sub_table->status, ST_NO_SI_ACQUIRE);
                sub_table = (*sub_table->class->GetNextSubTable)(sub_table);
            }
        }

        if(!transport_ref->valid) /* unknown network */
        {
            CoreGetOOBCfgParams(&oob_cfg_param);

            st_extensions.table_id_extension_1 = oob_cfg_param.oct_region_id;
            st_extensions.sub_table_id_mask = EXTENSIONS_1;
            if((sub_table = RemoveSubTable(self, &st_extensions, xconnection)) != NULL)
            {
                (*sub_table->class->SetExtensions)(sub_table, &st_extensions);

                (*sub_table->class->FreeSections)(sub_table);
                /* we can now use this free sub_table */

                AddSubTable(self, sub_table);

                (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
            }
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : OctSubTableComplete
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void OctSubTableComplete(TABLE *self, SUB_TABLE *sub_table)
{

    DIAG_ERROR_INFO error_info = {0};
    /*
     *  Check that the version number has changed.
     */
    if((*sub_table->class->Status)(sub_table, ST_NEW_VERSION))
    {
        OCT_TB_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "OctSubTableComplete", "OCT Complete region %d", sub_table->table_id_extension_1));

        NewOct();
		error_info.error_code = DIAG_NO_ERROR;
		StoreDiagErrorInfo(OCT_ACQUISITION, &error_info, 1);
    }

    /*If OCT is through Satellite, then we schedule it again */
    if (self->acquisition_control == (ACQUISITION_CONTROLLER *)&scheduler)
    {
        if((*sub_table->class->Status)(sub_table, ST_COMPLETE))
        {
            (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, NORMAL_PRIORITY);
        }
        else
        {
            (void)(*self->acquisition_control->class->ScheduleSubTable)(sub_table, sub_table->priority);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : EnableOct
 *  Description   : This function will enable the reception of an OCT table
 *                : specified by the region_id.
 *
 *  Parameters    : TABLE *self
 *                :     - pointer to table object
 *                : USHORT region_id
 *                :     - region id we are interested in
 *
 *  Changes       : free_oct_sub_tables, self
 *  Returns       : STATUS OK/NOT_OK
 *
 ******************************************************************************/
static STATUS EnableOct(TABLE *self, USHORT region_id)
{
    SUB_TABLE *sub_table;
    TID_EXTENSIONS tid_extensions = {0, 0, 0, EXTENSIONS_NONE};
    STATUS status = NOT_OK;
    DIAG_ERROR_INFO error_info = {0};

    OCT_TB_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "EnableOct", "EnableOct+ %d", region_id));

    tid_extensions.sub_table_id_mask = EXTENSIONS_1;
    tid_extensions.table_id_extension_1 = region_id;

    sub_table = SearchForSubTable(self, &tid_extensions, NULL, GetCommonXconnectionNumber());

    if(sub_table == NULL)
    {
        OCT_TB_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "EnableOct", "Popping OCT off freelist"));

        sub_table = (*free_oct_sub_tables.Pop)(&free_oct_sub_tables);

        if(sub_table != NULL)
        {
            (*sub_table->class->SetExtensions)(sub_table, &tid_extensions);

            OCT_TB_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "EnableOct", "Scheduling OCT"));

            AddSubTable(self, sub_table);

            status = (*self->acquisition_control->class->ScheduleSubTable)(sub_table, HIGH_PRIORITY);
        }
    }

    OCT_TB_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "EnableOct", "status %d", status));

    if(status == NOT_OK)
    {
        error_info.error_code = OCT_ACQUISITION_UNSPECIFIED;
    }
    else if(OK == status)
    {
        error_info.error_code = OCT_NOT_RECEIVED;
    }
    StoreDiagErrorInfo(OCT_ACQUISITION, &error_info, 1);

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : DisableOct
 *  Description   : This function will disable and remove an OCT from the DB
 *                : Manager.
 *
 *  Parameters    : TABLE *self
 *                :     - pointer to table object
 *                : USHORT region_id
 *                :     - region id we are interested in
 *  Changes       : free_oct_sub_tables, self
 *  Returns       : STATUS OK/NOT_OK
 *
 ******************************************************************************/
static STATUS DisableOct(TABLE *self, USHORT region_id)
{
    SUB_TABLE *sub_table;
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;

    OCT_TB_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "DisableOct", "DisableOct+"));

    tid_extensions.sub_table_id_mask = EXTENSIONS_1;
    tid_extensions.table_id_extension_1 = region_id;

    if((sub_table = RemoveSubTable(self, &tid_extensions, GetCommonXconnectionNumber())) != NULL)
    {
        (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
        (*sub_table->class->FreeSections)(sub_table);

        OCT_TB_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "DisableOct", "Pushing OCT to freelist"));
        (*free_oct_sub_tables.Push)(&free_oct_sub_tables, sub_table);

        status = OK;
    }

    OCT_TB_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "DisableOct", "DisableOct- %d", status));

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : OctMatchTableId
 *  Description   : This function will return a pointer to the table object if
 *                : the table_id matches that of the table, otherwise it will
 *                : return NULL.
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *OctMatchTableId(USHORT table_id)
{
    if(table_id == TID_OCT)
    {
        return((TABLE *)&oob_configuration_table);
    }

    return(NULL);
}

/*******************************************************************************
 *
 *  Function Name : DBMAN_OCT_GetLocalRegionId
 *  Description   : This function returns the caller the local region id of
 *                : the OCT.  The local region is the table with a non-
 *                : GLOBAL_REGION_ID table_id_extension, if this cannot be
 *                : found then we must be operating in only the global region.
 *
 *  Parameters    : USHORT *region_id
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS DBMAN_OCT_GetLocalRegionId(USHORT *region_id)
{
    TID_EXTENSIONS tid_extensions;
    DB_ACCESS_CONTROL access;
    STATUS status = ERROR;

    if(OpenTable(&access, OCT, 0, GetCommonXconnectionNumber()) == OK)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;

        if(LocateSubTable(&access, &tid_extensions) == OK)
        {
            do
            {
                if(access.sub_table->table_id_extension_1 != OOB_SI_GLOBAL_REGION_ID)
                {
                    *region_id = access.sub_table->table_id_extension_1;
                    status = OK;
                    break;
                }
            }
            while((status != OK) &&
                  (LocateNextSubTable(&access, &tid_extensions) == OK));
        }

        CloseTable(&access);
    }

#ifdef OCT_TB_DBG
    if(status != OK)
    {
        OCT_TB_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "DBMAN_OCT_GetLocalRegionId", "Can't find local region id from OCT"));
    }
#endif /* OCT_TB_DBG */

    return(status);
}
#else
static unsigned char dummy = 0;
#endif

