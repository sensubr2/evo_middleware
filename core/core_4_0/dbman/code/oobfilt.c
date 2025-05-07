/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd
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
*  File Name           :    oob_filt.c
*  Author              :    Chris Power
*  Originated          :    05-09-02
*
*  Description         :    This file contains two classes used to realise
*                      :    OOB-SI section acquisition.
*                      :
*                      :    OOB_ACQUISITION_CONTROLLER is referenced by TABLE
*                      :    structures that are designated as OOB, and provides
*                      :    the interface of the IB scheduler.
*                      :
*                      :    OOB_ACQUISITION_CONTROLLER is used to control an
*                      :    array of OOB_ACQUISITION_CONTROLLERs and to resolve
*                      :    sections to OOB_ACQUISITION_CONTROLLER classes
*
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.1  $$Author:   dharmendrap  $$Date:   Jul 04 2007 14:42:42  $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdisectn.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apisvm.h"
#include "apisienq.h"

/* Intermodule includes */
#include "database.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "coretask.h"
#include "socket.h"
#include "oobfilt.h"
#include "oobsisvr.h"
#include "oob_nq.h"
#include "enqutils.h"
#include "trgsvm.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#ifdef EITSC_OPEN_FILTER_MONITORING
#include "ts_db.h"
#include "svc_db.h"
#endif /* #ifdef EITSC_OPEN_FILTER_MONITORING */
#include "eitsc_tb.h"
#include "schduler.h"
#include "dbman.h"

/* put these into socket.h */
extern int tfRegisterSocketCB(int socketDescriptor, void(*ttUserSocketCBFuncPtr)(int socketDescriptor, int flags), int flags);

/*********************************************/
/* OOB_ACQUISITION_CONTROLLER class member functions */
/*********************************************/

/* PUBLIC members */
static STATUS OOBDescheduleTable(struct table *table);
static STATUS ScheduleSubTable(SUB_TABLE *sub_table, UBYTE priority);
static STATUS DescheduleSubTable(SUB_TABLE *sub_table);
static void AllocationGranted(SUB_TABLE *sub_table, UBYTE priority);
static void AllocationSuspended(SUB_TABLE *sub_table, UBYTE priority);
static void AllocationComplete(SUB_TABLE *sub_table, UBYTE priority, struct table *table);
static void TableSectionAcquired(OOB_ACQUISITION_CONTROLLER *self, SECTION *section);

/* PRIVATE members */
static void NewSection(SUB_TABLE *sub_table, SECTION *section);
static void VersionUnchanged(SUB_TABLE *sub_table, SECTION *section);

const OOB_ACQUISITION_CONTROLLER_CLASS oob_acq_ctrl_clsss =
{
    OOBDescheduleTable,
    ScheduleSubTable,
    DescheduleSubTable,
    AllocationGranted,
    AllocationSuspended,
    AllocationComplete,
    TableSectionAcquired
};

/* NOTE:
 * there is no class instance defined as these are defined in f_oob_acq_array below */

/*******************************************/
/* END of OOB_ACQUISITION_CONTROLLER class */
/*******************************************/

/*********************************************/
/* OOB_CONFIGURATION_CONTROLLER class        */
/*********************************************/
/* configuration control data */
#define OOB_CFG_PID         (0x21)
#define OOB_CFG_TABLE_ID    (0x80)

#define DEFAULT_CFG_PORT     (1314)
#define INVALID_REGION_ID    (0xFFFF)
#define INVALID_OOB_CFG_ADDR (0xFFFF)
#define INVALID_VERSION_NUM  (0xFF)
#define GLOBAL_REGION_ID     (0)


/* PUBLIC member functions */
static void Initialise(OOB_CONFIGURATION_CONTROLLER *self);
static void SetupConfigurationSource(OOB_CONFIGURATION_CONTROLLER *self);
static STATUS AddOOBTableDescription(OOB_CONFIGURATION_CONTROLLER *self, UBYTE table_id, USHORT pid, ULONG group, USHORT port);
static void RemoveOOBTableDescriptors(OOB_CONFIGURATION_CONTROLLER *self);
static STATUS SetupMulticastSocket(OOB_CONFIGURATION_CONTROLLER *self, OOB_ACQUISITION_CONTROLLER *p_acq_ctrl);
static void CloseMulticastSocket(OOB_CONFIGURATION_CONTROLLER *self, OOB_ACQUISITION_CONTROLLER *p_acq_ctrl);
static void SocketCallbackFunction(int skt, int flags);
static void SocketCallbackHandler(OOB_CONFIGURATION_CONTROLLER *self, int skt_ref);
static void SocketErrorHandler(OOB_CONFIGURATION_CONTROLLER *self, int skt_ref);
static void CfgTableSectionAcquired(OOB_CONFIGURATION_CONTROLLER *self, SECTION *section);
static BOOLEAN Access(OOB_CONFIGURATION_CONTROLLER *self, USHORT wait_time);
static BOOLEAN Release(OOB_CONFIGURATION_CONTROLLER *self);
/* PRIVATE member funcitons */
static OOB_ACQUISITION_CONTROLLER *GetOOBArrayPointer(OOB_CONFIGURATION_CONTROLLER *self, int skt_ref);

/* PRIVATE data */
static OOB_ACQUISITION_CONTROLLER f_oob_acq_array[MAX_OOB_SOCKETS];

/* object instanciation */
const OOB_CONFIGURATION_CONTROLLER_CLASS oob_cfg_ctrl_class =
{
    Initialise,
    SetupConfigurationSource,
    AddOOBTableDescription,
    RemoveOOBTableDescriptors,
    SetupMulticastSocket,
    CloseMulticastSocket,
    SocketCallbackFunction,
    SocketCallbackHandler,
    SocketErrorHandler,
    CfgTableSectionAcquired,
    Access,
    Release
};

OOB_CONFIGURATION_CONTROLLER oob_cfg_ctrl =
{
    &oob_cfg_ctrl_class,
    f_oob_acq_array,
    -1,
    0,
    DEFAULT_CFG_PORT,
    INVALID_REGION_ID,
    {INVALID_VERSION_NUM, NULL,{0,0}},
    {INVALID_VERSION_NUM, NULL,{0,0}},
    0,
    {{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0}},
    0xFF,
    0,
    NULL
};

/*********************************************/
/* END of OOB_CONFIGURATION_CONTROLLER class */
/*********************************************/

typedef struct _quick_sock_array
{
    int skt_ref;
    BOOLEAN ev_in_q;
}QUICK_SOCKET_ARRAY;

QUICK_SOCKET_ARRAY quick_sock_array[MAX_OOB_SOCKETS];

static UBYTE f_oob_startup_flags = 0x00;

#define OOB_SI_CFG_PORT_FLAG        (0x01)
#define OOB_SI_CFG_ADDR_FLAG        (0x02)
#define OOB_SI_CFG_REGION_ID_FLAG   (0x04)
#define OOB_SI_CFG_ALL_FLAGS        (OOB_SI_CFG_PORT_FLAG | \
                                     OOB_SI_CFG_ADDR_FLAG | \
                                     OOB_SI_CFG_REGION_ID_FLAG)


/*********************************************/
/* OOB_ACQUISITION_CONTROLLER class member functions */
/*********************************************/
/* BASE CLASS PUBLIC */

/*******************************************************************************
 *
 *  Function Name : OOBDescheduleTable
 *  Description   : Deschedule all OOB tables associated with this table.
 *                : We don't give this option with OOB tables as the table holds
 *                : the controls over requests, not the allocation.
 *
 *  Parameters    : struct table *table
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS OOBDescheduleTable(struct table *table)
{
/*lint -e715*/
    return(OK);
}

/*******************************************************************************
 *
 *  Function Name : ScheduleSubTable
 *  Description   : Schedule a sub-table for acquisition on an OOB port,
 *                : priority is unused and only needed to keep a consistant
 *                : signature.
 *                : All we need to do is alter the state of the sub-table, as
 *                : the table is filtering because it was set to do so when the
 *                : table was registered as OOB.
 *
 *  Parameters    : SUB_TABLE *sub_table
 *                : UBYTE priority
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ScheduleSubTable(SUB_TABLE *sub_table, UBYTE priority)
{
    OOB_ACQUISITION_CONTROLLER *p_oob_acq_ctrl = ((OOB_ACQUISITION_CONTROLLER *)sub_table->parent->acquisition_control);
    STATUS status = ERROR;

    if(p_oob_acq_ctrl)
    {
        if(p_oob_acq_ctrl->filtering == TRUE)
        {
            (*sub_table->class->AllocationState)(sub_table, ALLOCATION_GRANTED);
            status = OK;
        }
        else
        {
            if((*oob_cfg_ctrl.class->SetupSource)(&oob_cfg_ctrl, p_oob_acq_ctrl) == OK)
            {
                p_oob_acq_ctrl->filtering = TRUE;
                (*sub_table->class->AllocationState)(sub_table, ALLOCATION_GRANTED);
                status = OK;
            }
            else
            {
                (*sub_table->class->AllocationState)(sub_table, ALLOCATION_CANCELLED);
            }
        }
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : DescheduleSubTable
 *  Description   : Deschedule a sub-table acquisition on an OOB port.
 *                : All we need to do is alter the state of the sub-table, when
 *                : a sub-table section appears on the port it is down to the
 *                : table to decide if it is required or not, if it is not it
 *                : will be released there.
 *
 *  Parameters    : SUB_TABLE *sub_table
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DescheduleSubTable(SUB_TABLE *sub_table)
{
    OOB_ACQUISITION_CONTROLLER *p_oob_acq_ctrl = ((OOB_ACQUISITION_CONTROLLER *)sub_table->parent->acquisition_control);
    USHORT i;

    if(p_oob_acq_ctrl)
    {
        for(i = 0; i < MAX_OOB_TABLES_PER_SOCKET; i++)
        {
            if(p_oob_acq_ctrl->table[i] == sub_table->parent)
            {
                (*sub_table->class->AllocationState)(sub_table, ALLOCATION_CANCELLED);
                return(OK);
            }
        }
    }

    return(ERROR);
}

/*******************************************************************************
 *
 *  Function Name : AllocationGranted
 *  Description   : No function for OOB tables, only here to keep a common
 *                : signature.
 *
 *  Parameters    : SUB_TABLE *sub_table
 *                : UBYTE priority
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void AllocationGranted(SUB_TABLE *sub_table, UBYTE priority)
{
}

/*******************************************************************************
 *
 *  Function Name : AllocationSuspended
 *  Description   : No function for OOB tables, only here to keep a common
 *                : signature.
 *
 *  Parameters    : SUB_TABLE *sub_table
 *                : UBYTE priority
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void AllocationSuspended(SUB_TABLE *sub_table, UBYTE priority)
{
}

/*******************************************************************************
 *
 *  Function Name : AllocationComplete
 *  Description   : No function for OOB tables, only here to keep a common
 *                : signature.
 *
 *  Parameters    : SUB_TABLE *sub_table
 *                : UBYTE priority
 *                : struct table *table)
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void AllocationComplete(SUB_TABLE *sub_table, UBYTE priority, struct table *table)
{
    (*table->class->SubTableComplete)(table, sub_table);
}

/*******************************************************************************
 *
 *  Function Name : TableSectionAcquired
 *  Description   : A sub-table section has arrived, we have found the correct
 *                : acquisition controller, now we find the table for this section
 *                : and attempt to add it to the database.
 *
 *  Parameters    : OOB_ACQUISITION_CONTROLLER *self
 *                : SECTION *section
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void TableSectionAcquired(OOB_ACQUISITION_CONTROLLER *self, SECTION *section)
{
    TID_EXTENSIONS tid_ext;
    ACQUISITION_PARAMETERS acq_params;
    SUB_TABLE *sub_table = NULL;
    SUB_TABLE *offset_st;
    USHORT i, j;
    UBYTE table_id;
    USHORT timeout;
    BOOLEAN free_section = TRUE;
    XCONNECTION dbm_xconn;

    if(section)
    {
        GetSubTableIdExtensionsFromSection((*section->class->GetSectionData)(section), &table_id, &tid_ext);
        for(i = 0; i < MAX_OOB_TABLES_PER_SOCKET; i++)
        {
            if(self->table[i] == NULL)
            {
                continue;
            }

            if((*self->table[i]->class->MatchTableId)(table_id))
            {
                /*
                 * Send section to all open xconnections in DBMAN that have a matching subtable
                 */
                for(j = 0; j < MAX_OPEN_XCONNECTIONS; j++)
                {
                    dbm_xconn = GetXconnectionByIndex(j);
                    if (dbm_xconn != XCONNECTION_INVALID)
                    {
                       /*
                        * For EIT we must pass in the correct first day-group subtable as offset
                        * subtable to SearchForSubtable(). If self->table[i] is not an EIT subtable
                        * then offset subtable is set to NULL and SearchForSubtable() will start
                        * as normal from the first subtable
                        */
                        offset_st = NULL;
                        sub_table = NULL;
                        if (self->table[i]->type == EIT_SCHED)
                        {
                            offset_st = GetFirstEitScSubtable(self->table[i], table_id);
                        }

                tid_ext.sub_table_id_mask = FindIdealExtensions(self->table[i], NULL, table_id);
                        sub_table = (*self->table[i]->class->SearchForSubTable)(self->table[i],
                                                                                &tid_ext,
                                                                                offset_st,
                                                                                dbm_xconn);

                        if(sub_table != NULL)
                {
                    free_section = FALSE;

                    (*sub_table->class->AcquisitionParams)(sub_table, &acq_params, &timeout);

                    SET_STATUS(sub_table->status, ST_NO_CRC_CHECK);

                    /*
                     * Determine what to filter on...
                     *
                     *  ACQUIRE_SUB_TABLE
                     *      Acquire the complete sub-table, filter on PID only.
                     *
                     *  ACQUIRE_SUB_TABLE_VERSION
                     *      Acquire versions of complete the sub-table other than
                     *      the version specified; filter table_id and
                     *      version_number only
                     *
                     *  ACQUIRE_SECTIONS
                     *      Acquire the specified sections from the sub-table
                     *      filter on table_id, first_section_number and
                     *      last_section_number.
                     *
                     *  ACQUIRE_SECTIONS_VERSION
                     *      Acquire versions of the specified sections from the
                     *      sub-table other than the version specified; filter on
                     *      table_id, version_number, first_section_number and
                     *      last_section_number.
                     */

                    switch(acq_params.params.acq_params.acquisition_mask)
                    {
                        case ACQUIRE_SUB_TABLE:
                            NewSection(sub_table, section);
                        break;
                        case ACQUIRE_SUB_TABLE_VERSION:
                            if((*section->class->GetVersionNumber)(section) != acq_params.params.acq_params.version_number)
                            {
                                NewSection(sub_table, section);
                            }
                            else
                            {
                                VersionUnchanged(sub_table, section);
                            }
                        break;
                        case ACQUIRE_SECTIONS:
                            if(((*section->class->GetSectionNumber)(section) >= acq_params.params.acq_params.first_section_number) &&
                               ((*section->class->GetLastSectionNumber)(section) <= acq_params.params.acq_params.last_section_number))
                            {
                                NewSection(sub_table, section);
                            }
                            else
                            {
                                VersionUnchanged(sub_table, section);
                            }
                        break;
                        case ACQUIRE_SECTIONS_VERSION:
                            if(((*section->class->GetSectionNumber)(section) >= acq_params.params.acq_params.first_section_number) &&
                               ((*section->class->GetLastSectionNumber)(section) <= acq_params.params.acq_params.last_section_number) &&
                               ((*section->class->GetVersionNumber)(section) != acq_params.params.acq_params.version_number))
                            {
                                NewSection(sub_table, section);
                            }
                            else
                            {
                                VersionUnchanged(sub_table, section);
                            }
                        break;
                        default:
                            free_section = TRUE;
                    }
                    break;
                }
            }
        }
            }
        }

        if(free_section == TRUE)
        {
            COREFreeSectionBuffer(section);
        }
    }
    else
    {
        OSQEasyPost(NULL, 0, DBM_EV_QUEUE, OSGetTaskID(), DBM_TASK, OOB_EV_NO_SECTION_BUFFER);
    }
    return;
}
/* BASE CLASS PUBLIC END */

/*******************************************************************************
 *
 *  Function Name : NewSection
 *  Description   : This function posts an event to the DBM task indicating that
 *                : a section has arrived and it should be processed as a new
 *                : section.
 *
 *  Parameters    : SUB_TABLE *sub_table
 *                : SECTION *section
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void NewSection(SUB_TABLE *sub_table, SECTION *section)
{
    OOB_PL_SECTION_ACQUIRED pld;

    pld.request_tag = sub_table;
    pld.section_buffer_id = section;
    pld.xconnection = sub_table->class->GetXconnection(sub_table);

    OSQEasyPost(&pld, sizeof(pld), DBM_EV_QUEUE, OSGetTaskID(), DBM_TASK, OOB_EV_SECTION_ACQUIRED);
}

/*******************************************************************************
 *
 *  Function Name : VersionUnchanged
 *  Description   : This function posts an event to the DBM task indicating that
 *                : a section has arrived but the version is unchanged from that
 *                : requested and should be processed such.
 *
 *  Parameters    : SUB_TABLE *sub_table
 *                : SECTION *section
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void VersionUnchanged(SUB_TABLE *sub_table, SECTION *section)
{
    OOB_PL_SECTION_VERSION_UNCHANGED pld;

    pld.request_tag = sub_table;
    pld.xconnection = sub_table->class->GetXconnection(sub_table);

    OSQEasyPost(&pld, sizeof(pld), DBM_EV_QUEUE, OSGetTaskID(), DBM_TASK, OOB_EV_SECTION_VERSION_UNCHANGED);

    COREFreeSectionBuffer(section);
}

/*******************************************/
/* OOB_CONFIGURATION_CONTROLLER class */
/*******************************************/
/* API setup functions */
/*******************************************************************************
 *
 *  Function Name : APISetOobSiConfigurationPort
 *  Description   : This function will set the port number to listenm on for
 *                : broadcast configuration sections.  This operation should be
 *                : called before the applciation starts up as it is
 *                : NOT THREAD SAFE.
 *
 *  Parameters    : USHORT port - port number for configuration section
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APISetOobSiConfigurationPort(USHORT port)
{
    oob_cfg_ctrl.cfg_port = port;

    OSQEasyPost(NULL,
                0,
                DBM_EV_QUEUE,
                OSGetTaskID(),
                DBM_TASK,
                DBM_EV_START_OOB_SI);

    return(OK);
}


/****************************************************************************
 *
 *  Function Name : ProcessSetOobCfgRegionId
 *  Description   : This function is called following the localisation process
 *                  to inform the oob_cfg_ctrl object that the region id has been
 *                  set. If the the oob cfg addr has also been configured then
 *                  we can start to listen for oob cfg sections.
 *
 *  Arguments In  : payload - contains region id for STB learnt via localisation
 *
 *  Modifies      : Nothing
 *
 *  Returns       : Nothing
 *
 ******************************************************************************/

void ProcessSetOobCfgRegionId(DBM_PL_SET_REGION_ID *payload)
{
    /* Note: for phase 1 region_id will be in the range 0 - 15 and this will have
     *       been validated in APIRegisterRegion
     */

    /* are we changing region? */
    if (oob_cfg_ctrl.region_id != payload->region_id)
    {
        /* yes we are, so force acquisition of sections so that we will update
         * the oob config.
         */
        oob_cfg_ctrl.local_cfg.version_number  = INVALID_VERSION_NUM;
        oob_cfg_ctrl.global_cfg.version_number = INVALID_VERSION_NUM;

        /* if we're now in the global region we can now free the local region section */
        if (oob_cfg_ctrl.region_id == GLOBAL_REGION_ID)
        {
            if (oob_cfg_ctrl.local_cfg.section != NULL)
            {
                COREFreeSectionBuffer(oob_cfg_ctrl.local_cfg.section);
                oob_cfg_ctrl.local_cfg.section = NULL;
            }
        }

        /* if the oob cfg addr has been configured and this is the first time
         * the region id has been set i.e. at power on then start listening
         * for the OOB cfg sections.
         */

        /* yes, so start listening for OOB cfg sections */
        f_oob_startup_flags |= OOB_SI_CFG_REGION_ID_FLAG;
        (*oob_cfg_ctrl.class->SetupConfigurationSource)(&oob_cfg_ctrl);

        oob_cfg_ctrl.region_id = payload->region_id;
    }

}


/****************************************************************************
 *
 *  Function Name : DBMAN_SetOobCfgAddr
 *  Description   : This function is called following the localisation process
 *                  to inform Dbman that the oob cfg addr has changed.
 *
 *  Arguments In  : ob_cfg_addr - multicast address to listen to for the oob cfg
 *
 *  Modifies      : Nothing
 *
 *  Returns       : Nothing
 *
 ******************************************************************************/

void DBMAN_SetOobCfgAddr(ULONG oob_cfg_addr)
{
    DBM_PL_SET_OOB_CFG_ADDR pld;

    pld.oob_cfg_addr = oob_cfg_addr;

    OSQEasyPost(&pld, sizeof(DBM_PL_SET_OOB_CFG_ADDR), DBM_EV_QUEUE, OSGetTaskID(), DBM_TASK, DBM_EV_SET_OOB_CFG_ADDR);
}


/****************************************************************************
 *
 *  Function Name : DBMAN_GetOobEmmConfig
 *  Description   : This function is called by the diagnostics code to get
 *                  the OOB EMM configuration.
 *
 *  Arguments In  : UBYTE instance - config instance number
 *
 *  Modifies      : ULONG  *p_group - multicast address
 *                  USHORT *p_port  - UDP port number
 *
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/

STATUS DBMAN_GetOobEmmConfig(UBYTE instance, ULONG *p_group, USHORT *p_port)
{
    STATUS status = ERROR;


    if((*oob_cfg_ctrl.class->Access)(&oob_cfg_ctrl, 0) != FALSE)
    {
        if (instance < MAX_NUM_EMMS && instance < oob_cfg_ctrl.num_oob_emms)
        {
            *p_group = oob_cfg_ctrl.oob_emms_config[instance].group;
            *p_port  = oob_cfg_ctrl.oob_emms_config[instance].port;
            status = OK;
        }

        (*oob_cfg_ctrl.class->Release)(&oob_cfg_ctrl);
    }

    return status;
}


/****************************************************************************
 *
 *  Function Name : DBMAN_GetOobSiConfig
 *  Description   : This function is called by the diagnostics code to get
 *                  the OOB SI configuration.
 *
 *  Arguments In  : UBYTE group_instance - instance of socket
 *                  UBYTE table_instance - instance of SI table
 *
 *  Modifies      : ULONG  *p_group - multicast address
 *                  USHORT *p_port  - UDP port number
 *                  TABLE_TYPE *p_table_type - type of table
 *                  USHORT *p_pid - pid of table
 *
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/

STATUS DBMAN_GetOobSiConfig(UBYTE      group_instance,
                            UBYTE      table_instance,
                            ULONG      *p_group,
                            USHORT     *p_port,
                            TABLE_TYPE *p_table_type,
                            USHORT     *p_pid)
{
    STATUS status = ERROR;
    struct table *p_table;


    if((*oob_cfg_ctrl.class->Access)(&oob_cfg_ctrl, 0) != FALSE)
    {
        if (group_instance < MAX_OOB_SOCKETS && table_instance < MAX_OOB_TABLES_PER_SOCKET)
        {
            if (oob_cfg_ctrl.oob_ctrl_array[group_instance].table[table_instance] != NULL)
            {
                *p_group = oob_cfg_ctrl.oob_ctrl_array[group_instance].source_s_addr;
                *p_port  = oob_cfg_ctrl.oob_ctrl_array[group_instance].source_port;
                p_table =  oob_cfg_ctrl.oob_ctrl_array[group_instance].table[table_instance];

                *p_table_type = p_table->type;
                *p_pid = p_table->class->GetPid(p_table->class->GetFirstSubTable(p_table, GetCommonXconnectionNumber()));
                status = OK;
            }
        }

        (*oob_cfg_ctrl.class->Release)(&oob_cfg_ctrl);
    }

    return status;
}



/****************************************************************************
 *
 *  Function Name : ProcessSetOobCfgAddr
 *  Description   : This function is called following the localisation process
 *                  to inform the oob_cfg_ctrl object about the oob cfg multicast
 *                  addr. If the region id has also been configured then we can
 *                  start to listen for oob cfg sections.
 *
 *  Arguments In  : payload - contains the oob cfg address learnt via localisation
 *
 *  Modifies      : Nothing
 *
 *  Returns       : Nothing
 *
 ******************************************************************************/

void ProcessSetOobCfgAddr(DBM_PL_SET_OOB_CFG_ADDR *payload)
{
    /* has the address changed ? */
    if (oob_cfg_ctrl.cfg_addr != payload->oob_cfg_addr)
    {
        oob_cfg_ctrl.cfg_addr = payload->oob_cfg_addr;

        /* has the region id been configured yet? */
        if (oob_cfg_ctrl.region_id != INVALID_REGION_ID)
        {
            /* yes. Are we already listening for sections? */
            if (oob_cfg_ctrl.cfg_socket != -1)
            {
                /* yes we are so close it */
                closesocket(oob_cfg_ctrl.cfg_socket);
            }

            /* now start listening again using the new address */
            f_oob_startup_flags |= OOB_SI_CFG_ADDR_FLAG;
            (*oob_cfg_ctrl.class->SetupConfigurationSource)(&oob_cfg_ctrl);
        }
    } /* end if oob cfg address has cahanged */

}

/*******************************************************************************
 *
 *  Function Name : ProcessStartOobSi
 *  Description   : This function will attempt to start oob si. For oob si to
 *                : start we must have registered the region, set the bouquet,
 *                : and set the OOB cfg port.
 *
 *                : The oob si should only be enabled once the bouquet and tot
 *                : have been enabled.  This is because if the configuration
 *                : section comes in and the sub-table does not exist then the
 *                : box will attempt to dereference a NULL pointer in the
 *                : DBM_GetTableFromTid() function when getting the first
 *                : sub-table of the tyable concerned.
 *
 *                : In this case we assume that the EPG calls this function
 *                : after it has initialised the BAT and the TOT.
 *
 *  Parameters    : void
 *
 *  Changes       : f_oob_startup_flags
 *  Returns       : void
 *
 ******************************************************************************/
void ProcessStartOobSi(void)
{
    f_oob_startup_flags |= OOB_SI_CFG_PORT_FLAG;
    (*oob_cfg_ctrl.class->SetupConfigurationSource)(&oob_cfg_ctrl);
}

/* PUBLIC members */
/*******************************************************************************
 *
 *  Function Name : Initialise
 *  Description   : This function initialises the OOB table acquisition
 *                : controllers held in the f_oob_acq_array
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void Initialise(OOB_CONFIGURATION_CONTROLLER *self)
{
    USHORT i;
    USHORT j;

    if(self->semaphore == NULL)
    {
        self->semaphore = OSSemCreate(1);
    }

    if((*self->class->Access)(self, 0) != FALSE)
    {
        for (i = 0; i < MAX_OOB_SOCKETS; i++)
        {
            f_oob_acq_array[i].class = (OOB_ACQUISITION_CONTROLLER_CLASS *)&oob_acq_ctrl_clsss;
            f_oob_acq_array[i].socket = -1;
            f_oob_acq_array[i].source_port = 0;
            f_oob_acq_array[i].source_s_addr = 0;
            f_oob_acq_array[i].filtering = FALSE;

            for(j = 0; j < MAX_OOB_TABLES_PER_SOCKET; j++)
            {
                f_oob_acq_array[i].table[j] = NULL;
            }
        }

        self->num_oob_emms = 0;

        for(i = 0; i < MAX_OOB_SOCKETS; i++)
        {
            quick_sock_array[i].skt_ref = -1;
            quick_sock_array[i].ev_in_q = FALSE;
        }

        self->cfg_socket = -1;
        self->cfg_port = DEFAULT_CFG_PORT;
        self->region_id = INVALID_REGION_ID;
        self->cfg_addr = INVALID_OOB_CFG_ADDR;

        self->local_cfg.version_number = INVALID_VERSION_NUM;
        self->local_cfg.section = NULL;
        self->local_cfg.nonce_time.mutc = 0;
        self->local_cfg.nonce_time.mjd= 0;

        self->global_cfg.version_number = INVALID_VERSION_NUM;
        self->global_cfg.section = NULL;
        self->global_cfg.nonce_time.mutc = 0;
        self->global_cfg.nonce_time.mjd= 0;

        (*self->class->Release)(self);
    }
}

/*******************************************************************************
 *
 *  Function Name : SetupConfigurationSource
 *  Description   : This function initialises the OOB configurationb source,
 *                : this can only be done once the IP stack is up.
 *
 *  Parameters    : OOB_CONFIGURATION_CONTROLLER *self
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void SetupConfigurationSource(OOB_CONFIGURATION_CONTROLLER *self)
{
    struct sockaddr_in bind_sockaddr_in;
    struct ip_mreq multicast_options;
    int non_blocking = 1;
    int skt_ref;
    STATUS status = ERROR;

    if((*self->class->Access)(self, 0) != FALSE)
    {
        if((f_oob_startup_flags & OOB_SI_CFG_ALL_FLAGS) == OOB_SI_CFG_ALL_FLAGS)
        {
            /* set the multicast socket for reception of the configuration packet */
            if((skt_ref = socket(AF_INET, SOCK_DGRAM, 0)) != -1)
            {
                if(ioctlsocket(skt_ref, FIONBIO, (unsigned long *)&non_blocking) != -1)
                {
                    bind_sockaddr_in.sin_addr = INADDR_ANY;
                    bind_sockaddr_in.sin_family = AF_INET;
                    bind_sockaddr_in.sin_port = htons(self->cfg_port);

                    if(bind(skt_ref, (PSOCKADDR)(&bind_sockaddr_in), sizeof(bind_sockaddr_in)) != -1)
                    {
                        /* join the multicast group */
                        multicast_options.imr_multiaddr.s_addr = htonl(self->cfg_addr);
                        multicast_options.imr_interface.s_addr = htonl(INADDR_ANY);

                        if(setsockopt(skt_ref, IP_PROTOIP, IPO_ADD_MEMBERSHIP, (PFCCHAR)&multicast_options, sizeof(multicast_options)) != -1)
                        {

                            /* register the socklet for callback */
                            if(tfRegisterSocketCB(skt_ref,
                                                  (*self->class->SourceCallbackFunction),
                                                  (TM_CB_SOCKET_ERROR | TM_CB_RECV)) != -1)
                            {
                                self->cfg_socket = skt_ref;
                                status = OK;
                            }
                        } /* end if setsockopt */
                    } /* end if bind */
                } /* end if ioctlsocket */

                /* if there has been an error close the socket */
                if (status == ERROR)
                {
                    closesocket(skt_ref);
                    self->cfg_socket = -1;
                }

            } /* end if socket */
        }

        (*self->class->Release)(self);
    }
}

/*******************************************************************************
 *
 *  Function Name : AddOOBTableDescription
 *  Description   : This function adds a table to the list of tables to be
 *                : received OOB. If the source is not initialised to receive it
 *                : will setup the socket connection.
 *
 *  Parameters    : OOB_CONFIGURATION_CONTROLLER *self
 *                : UBYTE table_id
 *                : USHORT pid
 *                : ULONG group
 *                : USHORT port
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static STATUS AddOOBTableDescription(OOB_CONFIGURATION_CONTROLLER *self, UBYTE table_id, USHORT pid, ULONG group, USHORT port)
{
    OOB_ACQUISITION_CONTROLLER *p_acq_ctrl = NULL;
    TABLE *p_table;
    STATUS status = ERROR;
    USHORT i;

    if((*self->class->Access)(self, 0) != FALSE)
    {

        /* look for this port and group combination in the array we have */
        p_acq_ctrl = self->oob_ctrl_array;

        for(i = 0; i < MAX_OOB_SOCKETS; i++)
        {
            if((p_acq_ctrl->source_port == port) &&
               (p_acq_ctrl->source_s_addr == group))
            {
                status = OK;
                break;
            }
            p_acq_ctrl++;
        }

        if(status != OK)
        {
            /* we have not found the port and group combination, so look for a place
               to enter it as a new item. */
            p_acq_ctrl = self->oob_ctrl_array;

            for(i = 0; i < MAX_OOB_SOCKETS; i++, p_acq_ctrl++)
            {
                if((p_acq_ctrl->source_port == 0) &&
                   (p_acq_ctrl->source_s_addr == 0))
                {
                    p_acq_ctrl->source_port = port;
                    p_acq_ctrl->source_s_addr = group;

                    status = OK;
                    break;
                }
            }
        }

        if((status == OK) &&
           ((p_table = DBM_GetTableFromTid(table_id)) != NULL))
        {
            status = ERROR;
            /* Ok! we have found the correct entry, and the table_id */
            for(i = 0; i < MAX_OOB_TABLES_PER_SOCKET; i++)
            {
                if(p_acq_ctrl->table[i] == p_table)
                {
                    if((*p_table->class->GetAcqController)(p_table) != (ACQUISITION_CONTROLLER *)p_acq_ctrl)
                    {
                        /* the section acquiasition controller is not assigned as OOB, so the
                           table has not been found in the list for this acquiasition controller.
                           Lets add it to the list if there is space. */

                        (*p_table->class->SetAcqController)(p_table, (ACQUISITION_CONTROLLER *)p_acq_ctrl);
                    }
                    status = OK;
                    break;
                }
            }

            if(status != OK)
            {
                /* the table has not been found, so create a new entry for it. */
                for(i = 0; i < MAX_OOB_TABLES_PER_SOCKET; i++)
                {
                    if(p_acq_ctrl->table[i] == NULL)
                    {
                        p_acq_ctrl->table[i] = p_table;
                        (*p_table->class->SetAcqController)(p_table, (ACQUISITION_CONTROLLER *)p_acq_ctrl);
                        status = OK;
                        break;
                    }
                }
            }
        }
        else
        {
            status = ERROR;
        }

        if(status == OK)
        {
            if(p_acq_ctrl->filtering == FALSE)
            {
                if((*self->class->SetupSource)(self, p_acq_ctrl) == OK)
                {
                    p_acq_ctrl->filtering = TRUE;
                }
            }

            /* this initialises the quick search used within the IP task */
            status = NOT_OK;

            for(i = 0; i < MAX_OOB_SOCKETS; i++)
            {
                if(quick_sock_array[i].skt_ref == p_acq_ctrl->socket)
                {
                    status = OK;
                    break;
                }
            }

            if(status != OK)
            {
                for(i = 0; i < MAX_OOB_SOCKETS; i++)
                {
                    if(quick_sock_array[i].skt_ref == -1)
                    {
                        quick_sock_array[i].skt_ref = p_acq_ctrl->socket;
                        status = OK;
                        break;
                    }
                }
            }
        }

        (*self->class->Release)(self);
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : RemoveOOBTableDescriptor
 *  Description   : This function removes all tables from the list of tables to be
 *                : received OOB. The source will also be closed.
 *
 *  Parameters    : UBYTE table_id
 *                : USHORT pid
 *                : ULONG group
 *                : USHORT port
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void RemoveOOBTableDescriptors(OOB_CONFIGURATION_CONTROLLER *self)
{
    OOB_ACQUISITION_CONTROLLER *p_acq_ctrl = oob_cfg_ctrl.oob_ctrl_array;
    USHORT i;
    USHORT j;

    if((*self->class->Access)(self, 0) != FALSE)
    {

        /*
         * Run through the f_oob_skt_list removing table assignments
         * and closing multicast sockets
         */
        p_acq_ctrl = self->oob_ctrl_array;

        for(i = 0; i < MAX_OOB_SOCKETS; i++)
        {
            for(j = 0; j < MAX_OOB_TABLES_PER_SOCKET;j++)
            {
                if(p_acq_ctrl->table[j] != NULL)
                {
                    (*p_acq_ctrl->table[j]->class->SetAcqController)(p_acq_ctrl->table[j], (ACQUISITION_CONTROLLER *)&scheduler);
                    p_acq_ctrl->table[j] = NULL;
                }
            }

            (*oob_cfg_ctrl.class->CloseSource)(&oob_cfg_ctrl, p_acq_ctrl);

            /* set entry to not used */
            p_acq_ctrl->source_s_addr = 0;
            p_acq_ctrl->source_port   = 0;
            p_acq_ctrl->filtering     = FALSE;

            p_acq_ctrl++;
        }

        (*self->class->Release)(self);
    }
}

/* PRIVATE members */
/*******************************************************************************
 *
 *  Function Name : GetOOBArrayPointer
 *  Description   : This function will return a pointer to the
 *                : acquisition_controller for the given sockert.
 *                : NOTE: each socket can have only one acquisition_controller
 *                : associated with it.
 *
 *  Parameters    : SOCKET skt_ref
 *
 *  Changes       :
 *  Returns       : OOB_ACQUISITION_CONTROLLER*
 *
 ******************************************************************************/
static OOB_ACQUISITION_CONTROLLER *GetOOBArrayPointer(OOB_CONFIGURATION_CONTROLLER *self, int skt_ref)
{
    USHORT i;
    OOB_ACQUISITION_CONTROLLER *p_acq_ctrl = self->oob_ctrl_array;

    for(i = 0; i < MAX_OOB_SOCKETS; i++, p_acq_ctrl++)
    {
        if(p_acq_ctrl->socket == skt_ref)
        {
            return(p_acq_ctrl);
        }
    }
    return(NULL);
}

/*******************************************************************************
 *
 *  Function Name : SetupMulticastSocket
 *  Description   : This function will setup a multicast socket for use by the
 *                : OOB filtering mechanism.
 *
 *  Parameters    : OOB_CONFIGURATION_CONTROLLER *self
 *                : OOB_ACQUISITION_CONTROLLER *p_acq_ctrl
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS SetupMulticastSocket(OOB_CONFIGURATION_CONTROLLER *self, OOB_ACQUISITION_CONTROLLER *p_acq_ctrl)
{
    STATUS status = ERROR;

    struct ip_mreq multicast_options;
    int non_blocking = 1;
    struct sockaddr_in bind_sockaddr_in;

    if((*self->class->Access)(self, 0) != FALSE)
    {

        /* the table has been found, but it is not
           currently being filtered for, so lets
           switch it on */
        if((p_acq_ctrl->socket = socket(AF_INET, SOCK_DGRAM, 0)) != -1)
        {
            if(ioctlsocket(p_acq_ctrl->socket, FIONBIO, (unsigned long *)&non_blocking) != -1)
            {
                bind_sockaddr_in.sin_addr = INADDR_ANY;
                bind_sockaddr_in.sin_family = AF_INET;
                bind_sockaddr_in.sin_port = htons(p_acq_ctrl->source_port);

                if(bind(p_acq_ctrl->socket, (PSOCKADDR)(&bind_sockaddr_in), sizeof(bind_sockaddr_in)) != -1)
                {
                    /* join the multicast group */
                    multicast_options.imr_multiaddr.s_addr = htonl(p_acq_ctrl->source_s_addr);
                    multicast_options.imr_interface.s_addr = htonl(INADDR_ANY);

                    if(setsockopt(p_acq_ctrl->socket, IP_PROTOIP, IPO_ADD_MEMBERSHIP, (PFCCHAR)&multicast_options, sizeof(multicast_options)) != -1)
                    {
                        /* register the socklet for callback */
                        if(tfRegisterSocketCB(p_acq_ctrl->socket, (*self->class->SourceCallbackFunction), (TM_CB_SOCKET_ERROR | TM_CB_RECV)) != -1)
                        {
                            status = OK;
                        }
                    }
                }
            }
        }

        (*self->class->Release)(self);
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : CloseMulticastSocket
 *  Description   : This function drop membership of a multicast group and close
 *                : the multicast socket
 *
 *  Parameters    : OOB_CONFIGURATION_CONTROLLER *self
 *                : OOB_ACQUISITION_CONTROLLER *p_acq_ctrl
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void CloseMulticastSocket(OOB_CONFIGURATION_CONTROLLER *self, OOB_ACQUISITION_CONTROLLER *p_acq_ctrl)
{
    struct ip_mreq multicast_options;

    if((*self->class->Access)(self, 0) != FALSE)
    {
        if(p_acq_ctrl->socket != -1)
        {
            multicast_options.imr_interface.s_addr = htonl(INADDR_ANY);
            multicast_options.imr_multiaddr.s_addr = htonl(p_acq_ctrl->source_s_addr);

            setsockopt(p_acq_ctrl->socket, IP_PROTOIP, IPO_DROP_MEMBERSHIP, (PFCCHAR)&multicast_options, sizeof(struct ip_mreq));
            closesocket(p_acq_ctrl->socket);

            p_acq_ctrl->socket = -1;
        }

        (*self->class->Release)(self);
    }
}

/*******************************************************************************
 *
 *  Function Name : SocketCallbackFunction
 *  Description   : This function is called int the context of the IP task when
 *                : data is presented on a multicast port, it then posts an
 *                : event to the DBM task to handle this new data.
 *
 *  Parameters    : int skt_ref
 *                : int flags
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void SocketCallbackFunction(int skt_ref, int flags)
{
    OOB_PL_MESSAGE_RECIEVED pld;
    sockaddr_in recv_sin;
    int from_len = sizeof(recv_sin);
    BOOLEAN en_in_q = FALSE;
    USHORT i;

    if((*oob_cfg_ctrl.class->Access)(&oob_cfg_ctrl, 0) != FALSE)
    {
        pld.skt_ref = skt_ref;
        pld.flags = flags;

        if(flags & TM_CB_SOCKET_ERROR)
        {
            /* inform the DB Manager that we have had a socket error */
            OSQEasyPost(&pld, sizeof(pld), DBM_EV_QUEUE, OSGetTaskID(), DBM_TASK, OOB_EV_SOCKET_ERROR);
        }
        else if(flags & TM_CB_RECV)
        {
            for(i = 0; (i < MAX_OOB_SOCKETS) && (en_in_q == FALSE); i++)
            {
                if(quick_sock_array[i].skt_ref == skt_ref)
                {
                    if(quick_sock_array[i].ev_in_q == TRUE)
                    {
                        en_in_q = TRUE;
                    }
                    else
                    {
                        quick_sock_array[i].ev_in_q = TRUE;
                    }
                }

            }

            if(en_in_q == FALSE)
            {
                if(OSQEasyPost(&pld, sizeof(pld), DBM_EV_QUEUE, OSGetTaskID(), DBM_TASK, OOB_EV_MESSAGE_RECIEVED) != OK)
                {
                    char c;
                    /* the dbm event queue is full, we cannot leave this packet in the IP buffers */
                    /* read away the data in the socket (as this is a UDP socket reading 1
                       byte will do and the rest of the packet will be lost) */
                    recvfrom(skt_ref,
                             (PFCHAR)&c,
                             1,
                             0,
                             (struct sockaddr *)&recv_sin,
                             &from_len);

                    /*
                     * lets also remove the TRUE entry in the socket array, otherwise
                     * the IP stack will think that there is an event pending for
                     * the DBM and not post again, meanwhile the DBM will be
                     * waiting for an event from the IP context for new section
                     * information.
                     */
                    for(i = 0; i < MAX_OOB_SOCKETS; i++)
                    {
                        if(quick_sock_array[i].skt_ref == skt_ref)
                        {
                            quick_sock_array[i].ev_in_q = FALSE;
                        }

                    }
                }
            }
        }

        (*oob_cfg_ctrl.class->Release)(&oob_cfg_ctrl);
    }
}

/*******************************************************************************
 *
 *  Function Name : SocketCallbackHandler
 *  Description   : This function is called in responce to the
 *                : SocketCallbackFunction() and is used to handle the reception
 *                : of new data on a multicast socket. Initialy it will find the
 *                : acquisition_controller for the socket, get a section buffer
 *                : and read the data into it. Then it will call the
 *                : acquisition_controller table acquired function to process the
 *                : section. If the acquisition_controller does not exist the UDP
 *                : data will be read away and the table acquired function passed
 *                : a NULL pointer.
 *
 *  Parameters    : int skt_ref
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void SocketCallbackHandler(OOB_CONFIGURATION_CONTROLLER *self, int skt_ref)
{
    OOB_ACQUISITION_CONTROLLER *oob_acq;
    SECTION *section = NULL;
    sockaddr_in recv_sin;
    int section_size;
    int from_len = sizeof(recv_sin);
    int read_size = 0;
    USHORT j;
    UBYTE *setion_data;

    if((*self->class->Access)(self, 0) != FALSE)
    {
        if(((oob_acq = GetOOBArrayPointer(self, skt_ref)) != NULL) ||
            (skt_ref == self->cfg_socket))
        {
            while((section_size = tfGetUdpDataLength(skt_ref)) > 0)
            {
                /*CQ 882883 - separating the section memory pool from the existing section memory pool*/
                /*
                 * COREGetSectionBuffer should not be called. added this error as
                 * this code is not used. In future if this function is used,
                 * the call to CoreGetSectionBuffer has to be replaced with
                 * call to GetSupplementarySectionBuffer".
                 */
                #error "COREGetSectionBuffer should not be called in SocketCallbackHandler()"
                if((COREGetSectionBuffer((USHORT)section_size, &setion_data, (void *)&section) == OK))
                {
                    if((read_size = recvfrom(skt_ref,
                                             (PFCHAR)(*section->class->GetSectionData)(section),
                                             section_size,
                                             0,
                                             (struct sockaddr *)&recv_sin,
                                             &from_len)) == -1)
                    {
                        COREFreeSectionBuffer(section);
                        section = NULL;
                    }
                }
                else
                {
                    char c;
                    /* we have an error, we cannot get the initial buffer for the section */
                    /* read away the data in the socket (as this is a UDP socket reading 1
                       byte will do and the rest of the packet will be lost) */
                    recvfrom(skt_ref,
                             (PFCHAR)&c,
                             1,
                             0,
                             (struct sockaddr *)&recv_sin,
                             &from_len);
                }

                if(read_size != section_size)
                {
                    COREFreeSectionBuffer(section);
                    section = NULL;
                }

                if(skt_ref == self->cfg_socket)
                {
                    (*self->class->CfgTableSectionAcquired)(self, section);
                }
                else if(oob_acq)
                {
                    (*oob_acq->class->TableSectionAcquired)(oob_acq, section);
                }
            }

            for(j = 0; j < MAX_OOB_SOCKETS; j++)
            {
                if(quick_sock_array[j].skt_ref == skt_ref)
                {
                    quick_sock_array[j].ev_in_q = FALSE;
                }
            }
        }
        else
        {
            char c;

            /*
             * we have an error, we cannot find the structure which this socket
             * reference relates to read away the data in the socket (as this
             * is a UDP socket reading 1 byte will do and the rest of the
             * packet will be lost)
             */
            recvfrom(skt_ref,
                     (PFCHAR)&c,
                     1,
                     0,
                     (struct sockaddr *)&recv_sin,
                     &from_len);
        }

        (*self->class->Release)(self);
    }
}

/*******************************************************************************
 *
 *  Function Name : SocketErrorHandler
 *  Description   : This function will close and reopen the socket passed to it.
 *
 *  Parameters    : OOB_CONFIGURATION_CONTROLLER *self
 *                : int skt_ref
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void SocketErrorHandler(OOB_CONFIGURATION_CONTROLLER *self, int skt_ref)
{
    OOB_ACQUISITION_CONTROLLER *p_acq_ctrl;

    if((*self->class->Access)(self, 0) != FALSE)
    {
        if((p_acq_ctrl = GetOOBArrayPointer(self, skt_ref)) != NULL)
        {
            (*oob_cfg_ctrl.class->CloseSource)(&oob_cfg_ctrl, p_acq_ctrl);

            if((*self->class->SetupSource)(self, p_acq_ctrl) == OK)
            {
                p_acq_ctrl->filtering = TRUE;
            }
            else
            {
                /*
                 * we cannot open the socket, lets force the
                 * configuration sections to be parsed
                 */
                self->local_cfg.version_number  = INVALID_VERSION_NUM;
                self->global_cfg.version_number = INVALID_VERSION_NUM;
            }
        }
        else if(self->cfg_socket == skt_ref)
        {
            /* reset the configuration information */
            self->local_cfg.nonce_time.mutc = 0;
            self->local_cfg.nonce_time.mjd= 0;

            self->global_cfg.nonce_time.mutc = 0;
            self->global_cfg.nonce_time.mjd= 0;

            self->local_cfg.version_number  = INVALID_VERSION_NUM;
            self->global_cfg.version_number = INVALID_VERSION_NUM;

            if (self->local_cfg.section != NULL)
            {
                COREFreeSectionBuffer(self->local_cfg.section);
                self->local_cfg.section = NULL;
            }

            if (self->global_cfg.section != NULL)
            {
                COREFreeSectionBuffer(self->global_cfg.section);
                self->global_cfg.section = NULL;
            }

            /* configuration port */
            closesocket(self->cfg_socket);

            (*self->class->SetupConfigurationSource)(self);
        }

        (*self->class->Release)(self);
    }
}


/*******************************************************************************
 *
 *  Function Name : ProcessSectionDescriptors
 *  Description   : This function processes the descriptors in a section
 *
 *  Parameters    : OOB_CONFIGURATION_CONTROLLER *self
 *                : SECTION *section
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/

static STATUS ProcessSectionDescriptors(OOB_CFG_SECTION *p_oob_section, USHORT *p_descriptors)
{
    UBYTE   *p_section_data;
    SECTION *p_section;
    STATUS  status = ERROR;

    /* get pointer to section data */
    p_section = (SECTION*)(p_oob_section->section);
    p_section_data = (*p_section->class->GetSectionData)(p_section);

    /* now process descriptors in the section */
    if (OOB_CFG_ProcessRegionDescriptors(p_section_data, p_descriptors) == OK)
    {
        /* update nonce time */
        OOB_CFG_GetNonceFieldData(p_section_data, &p_oob_section->nonce_time);

        /* update version number */
        p_oob_section->version_number = (*p_section->class->GetVersionNumber)(p_section);

        status = OK;
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : CfgTableSectionAcquired
 *  Description   : This function will parse a new confiuration section
 *
 *  Parameters    : OOB_CONFIGURATION_CONTROLLER *self
 *                : SECTION *section
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void CfgTableSectionAcquired(OOB_CONFIGURATION_CONTROLLER *self, SECTION *section)
{
    NDS_TIME nonce_time;
    BOOLEAN free_section = TRUE;
    UBYTE *p_section_data;
    UBYTE *p_local_section_data;
    UBYTE *p_global_section_data;
    USHORT region_id;
    UBYTE  version_number;
    OOB_CFG_SECTION *p_oob_cfg;
    OOB_CFG_SECTION *p_other_oob_cfg;
    USHORT descriptors;
    SECTION *p_temp_section;
    STATUS status;

    if((*self->class->Access)(self, 0) != FALSE)
    {
        if(section)
        {
            p_section_data = (*section->class->GetSectionData)(section);

            /* extract the region id out of the section. This is 16 bits and lies
             * on an odd memory boundary so access it a byte at a time
             */
            region_id = (*(p_section_data + TABLE_ID_EXTENSION_1_OFFSET)) << 8;
            region_id += *(p_section_data + TABLE_ID_EXTENSION_1_OFFSET + 1);

            /* extract the version number out of the section */
            version_number = (*section->class->GetVersionNumber)(section);

            /* set up a pointer to the appropriate local or global section data
             * depending on whether this section refers to global or local config.
             */
            if (region_id == GLOBAL_REGION_ID)
            {
                p_oob_cfg = &self->global_cfg;
                p_other_oob_cfg = &self->local_cfg;
            }
            else
            {
                p_oob_cfg = &self->local_cfg;
                p_other_oob_cfg = &self->global_cfg;
            }

            /* check it's the oob cfg table, check that we're interested in this region
             *  and that the version number has changed.
             */
            if((p_section_data[TABLE_ID_OFFSET] == OOB_CFG_TABLE_ID) &&
               ((region_id == GLOBAL_REGION_ID) || (region_id == self->region_id)) &&
               (version_number != p_oob_cfg->version_number))
            {
                if(OOB_CFG_CheckHmacHash(p_section_data))
                {
                    OOB_CFG_GetNonceFieldData(p_section_data, &nonce_time);

                    if((nonce_time.mjd >= p_oob_cfg->nonce_time.mjd) &&
                       (nonce_time.mutc > p_oob_cfg->nonce_time.mutc))
                    {
                        /* descriptors defined in our local region take precedence over those
                         * defined in the global region. To make this processing easier, we ensure
                         * that we've acquired both sections before processing the local section first
                         * followed by the global one.
                         */

                        if (p_oob_cfg->section != NULL)
                        {
                            /* free last version of section */
                            COREFreeSectionBuffer(p_oob_cfg->section);
                            p_oob_cfg->section = NULL;
                        }

                        /* store section for future reference */
                        p_oob_cfg->section = section;
                        free_section = FALSE;

                        /* have we acquired both sections or are we in region 0? */
                        if ((self->local_cfg.section != NULL && self->global_cfg.section != NULL) ||
                            (self->region_id == GLOBAL_REGION_ID && self->global_cfg.section != NULL))
                        {
                              /* remove all the current oob tables and reinitialise the TFTP server */
                            (*oob_cfg_ctrl.class->RemoveOOBTableDescriptors)(&oob_cfg_ctrl);
                            (*oob_server.class->Initialise)(&oob_server);

                            /* start off by looking for all descriptors */
                            descriptors = ALL_DESCS_MASK;

                            /* process the local section first if we're not in region 0 */
                            status = OK;

                            if (self->region_id != GLOBAL_REGION_ID)
                            {
                                status = ProcessSectionDescriptors(&self->local_cfg, &descriptors);
                            }

                            if (status == OK)
                            {
                                /* now process global section */
                                status = ProcessSectionDescriptors(&self->global_cfg, &descriptors);
                            }

                            /* we've finished processing the section(s) so we might as well free them */
                            if (self->local_cfg.section != NULL)
                            {
                                COREFreeSectionBuffer(self->local_cfg.section);
                                self->local_cfg.section = NULL;
                            }

                            if (self->global_cfg.section != NULL)
                            {
                                COREFreeSectionBuffer(self->global_cfg.section);
                                self->global_cfg.section = NULL;
                            }

                        } /* end if we've acquired relevant sections */

                        /* if we're not in region 0 then we must also acquire the other section */
                        else if (self->region_id != GLOBAL_REGION_ID)
                        {
                            /* force the acquisition of the other section by invalidating the
                             * the version number.
                             */
                            p_other_oob_cfg->version_number = INVALID_VERSION_NUM;
                        }

                    } /* end if nonce valid */

                } /* end if HMAC hash valid */

            } /* end if table id, region and version numbers are ok */

            /* free the section ? */
            if (free_section == TRUE)
            {
                COREFreeSectionBuffer(section);
            }

        } /* end if section isn't NULL */

        (*self->class->Release)(self);
    }
}

/*******************************************************************************
 *
 *  Function Name : Access
 *  Description   : This function is used to control access to the OOB
 *                : configuration controller object.  This fucntion will pend on
 *                : the semaphore associated with the object until the time
 *                : (wait_time in 10ms units) expires. If wait_time is zero the
 *                : function will pend indefinatly until the semaphore is
 *                : available. The function is paired with the below Release
 *                : function.
 *
 *  Parameters    : OOB_CONFIGURATION_CONTROLLER *self
 *                : USHORT wait_time
 *
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN Access(OOB_CONFIGURATION_CONTROLLER *self, USHORT wait_time)
{
    BOOLEAN ret_val = FALSE;
    UBYTE err;
    UBYTE task_id;

    task_id = OSGetTaskID();

    if(self->semaphore != NULL)
    {
        if (self->locked)
        {
            if (task_id == self->task_id)
            {
                self->locked++;
                ret_val = TRUE;
            }
        }

        if(ret_val == FALSE)
        {
            OSSemPend (self->semaphore, wait_time, &err);
            if (err != OS_TIMEOUT)
            {
                self->locked++;
                self->task_id = task_id;
                ret_val = TRUE;
            }
        }
    }

    return(ret_val);
}

/*******************************************************************************
 *
 *  Function Name : Release
 *  Description   : This function is used to control access to the OOB
 *                : configuration controller object.  This fucntion will release
 *                : the semaphore associated with the object.  The function is
 *                : paired with the below Release.
 *
 *  Parameters    : OOB_CONFIGURATION_CONTROLLER *self
 *                : USHORT wait_time
 *
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN Release(OOB_CONFIGURATION_CONTROLLER *self)
{
    BOOLEAN ret_val = FALSE;
    UBYTE task_id;

    task_id = OSGetTaskID();

    if(self->semaphore != NULL)
    {
        if (self->locked)
        {
            if (self->task_id == task_id)
            {
                self->locked--;
                if (self->locked == 0)
                {
                    OSSemPost (self->semaphore);
                    ret_val = TRUE;
                }
            }
            else
            {
                ret_val = TRUE;
            }
        }
        else
        {
            ret_val = TRUE;
        }
    }

    return(ret_val);
}

/*********************************************/
/* END of OOB_CONFIGURATION_CONTROLLER class */
/*********************************************/

