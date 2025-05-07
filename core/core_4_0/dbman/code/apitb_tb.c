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
*  Task/Module Name    :  DBManager: Code Download Table acquisition
*  File Name           :  apit_tb.c
*  Author              :  Jason Cui
*  Originated          :  24-Jun-2013
*
*  Description         :  Table methods of APIT table.
*                         APIT is acquired only in one xconnection, normally
*                         in live-viewing or in live-pause. The application
*                         is responsible to disable the acquisition.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.14  $$Author:   dharmendrap  $$Date:   Jul 03 2007 14:50:22  $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include "string.h"

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#include "hdievent.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apisectn.h"

/* External Includes */
#include "xt_t048.h"

/* Intermodule includes */
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "database.h"
#include "apit_int.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "dbman.h"
#include "table.h"
#include "schduler.h"
#include "apitb_tb.h"
#include "apitb_st.h"
#include "allocwdg.h"
#include "freelist.h"
#include "xconn.h"
#include "coredbg.h"
#include "tot_tb.h"
#include "enqutils.h"

typedef struct _SECTION_INFO_
{
    SECTION *section;
    BOOLEAN in_use;
} SECTION_INFO;

typedef struct _RING_FILTERING_INFO_
{
    TAG           tag;
    FILTER_TYPE   type;
    SECTION_INFO  sec_info[MAX_NUM_SECTIONS_PER_REQUEST];
    BOOLEAN       in_use;
    USHORT        max_number_of_sections;
    USHORT        slot_to_fill;
} RING_FILTERING_INFO;

static RING_FILTERING_INFO ring_filter_info[MAX_NUM_SECTION_REQUESTS];

STATUS ResetSectionSlot( TAG tag, USHORT slot_number );
static STATUS GetSectionInSlot( TAG tag, USHORT section_number, SECTION **section );

static void NewTransportStreamAPIT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection);
static void SubTableCompleteAPIT(TABLE *self, SUB_TABLE *sub_table);
static STATUS EnableServiceAPIT(TABLE *self, TAG tag, FILTER_PARAMS *filter_params, REQUEST_NOTIFICATION callback);
static STATUS DisableServiceAPIT(TABLE *self, TAG tag);
static TABLE *ApitMatchTableId(USHORT table_id);
SUB_TABLE* GetFirstSubTableAPIT(TABLE *self, XCONNECTION xconnection);
SUB_TABLE * RemoveAPITSubTable(TABLE *self, TID_EXTENSIONS *tid_extensions, TAG tag);
static STATUS DeleteSectionAPIT( TABLE *self, TAG tag, USHORT section_number );
static void XconnectionCreatedAPIT(TABLE *self, XCONNECTION xconnection);
static void XconnectionDestroyedAPIT(TABLE *self, XCONNECTION xconnection);

const TABLE_CLASS_APIT class_apit =
{
    InitialiseTable,
    ScheduleTable,
    DescheduleTable,
    XconnectionCreatedAPIT,
    XconnectionDestroyedAPIT,
    NewTransportStreamAPIT,
    SubTableCompleteAPIT,
    GetFirstSubTableAPIT,
    GetTableId,
    NULL,                   /* timeout defined in sub-table */
    NULL,                   /* pid defined in sub-table */
#ifdef NORTH_AMERICAN_CABLE
    SearchForSubTable,
    SetAcqController,
    GetAcqController,
#endif /* NORTH_AMERICAN_CABLE */
    ApitMatchTableId,
    EnableServiceAPIT,
    DisableServiceAPIT,
    DeleteSectionAPIT,
};

TABLE_APIT table_apit =
{
  &class_apit,
  APIT,
  0,
  0,
  NULL,
  (ACQUISITION_CONTROLLER*)&scheduler,
  NULL,
  FALSE           /* negative filtering */
};

/*******************************************************************************
 *
 *  Function Name : NewTransportStreamAPIT
 *  Description   : If the xconnection given is the one used to acquire the APIT
 *                    and the network is unknown. APIT is re-scheduled.
 *
 *  Parameters    : TABLE *self
 *                    TRANSPORT_REF *transport_ref
 *                    XCONNECTION xconnection
 *  Changes       : table_apit and scheduler
 *  Returns       : None.
 *
 ******************************************************************************/
static void NewTransportStreamAPIT(TABLE *self, TRANSPORT_REF *transport_ref, XCONNECTION xconnection)
{
    SUB_TABLE *sub_table;

    if(self->acquisition_control == (ACQUISITION_CONTROLLER *)&scheduler)
    {
        LockTable(self, 0);
        sub_table = (*self->class->GetFirstSubTable) (self, xconnection);

        while (sub_table != NULL)
        {
            (void) (*self->acquisition_control->class->DescheduleSubTable) (sub_table);

            (*sub_table->class->FreeSections) (sub_table);
            if(transport_ref->valid)
            {
                /* re-schedule sub-table */
                (void) (*self->acquisition_control->class->ScheduleSubTable) (sub_table, SYSTEM_PRIORITY);
            }
            sub_table = (*sub_table->class->GetNextXlink) (sub_table);
        }
        UnlockTable(self);
    }
}

/*******************************************************************************
 *
 *  Function Name : SubTableCompleteAPIT
 *  Description   : Notify download module of the arrival of this APIT subtable.
 *
 *  Parameters    : TABLE *self
 *                    SUB_TABLE *sub_table
 *  Changes       : None.
 *  Returns       : None.
 *
 ******************************************************************************/
static void SubTableCompleteAPIT(TABLE *self, SUB_TABLE *sub_table)
{
    /* The parameter self is unused, but it is passed in to maintain
    a common signature for the subTableComplete functions. */
    SUB_TABLE_APIT* apit_subtable = (SUB_TABLE_APIT*)sub_table;

    if ( (*sub_table->class->Status)(sub_table, ST_UNAVAILABLE) )
    {
        (*apit_subtable->notify)(apit_subtable->tag, 0xFF, FILTER_STATUS_TIMED_OUT, 0);
    }

    CORE_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SubTableCompleteAPIT",
               "WARNING: Should not be here Ideally; Tag:%d", apit_subtable->tag ));
}


/*******************************************************************************
 *
 *  Function Name : EnableServiceAPIT
 *  Description   : Request the acquisition of the APIT with the parameters
 *                    given (pid, section_number, etc).
 *
 *  Parameters    :     TABLE *self,
 *                      USHORT pid,
                        UBYTE table_id,
                        TRANSPORT_REF ts_ref,
 *                      UBYTE section_number,
 *                      USHORT time_period,
 *  Changes       :     table_apit and scheduler
 *  Returns       :     STATUS
 *
 ******************************************************************************/
static STATUS EnableServiceAPIT(TABLE *self, TAG tag, FILTER_PARAMS *filter_params, REQUEST_NOTIFICATION callback)
{
    TID_EXTENSIONS st_extensions;
    USHORT timeout;
    STATUS status = APIT_SECTION_REQUEST_ENABLED;
    SUB_TABLE *sub_table;
    XCONNECTION xconnection;

    st_extensions.sub_table_id_mask = EXTENSIONS_NONE;
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableServiceAPIT","PID: 0x%X", filter_params->pid));

    if((sub_table = (*free_apit_sub_tables.Pop)(&free_apit_sub_tables)) != NULL)
    {
        (*sub_table->class->SetExtensions)(sub_table, &st_extensions);

        /*
             * The value given by application will be in milli-seconds.
             * Divide by 100 to convert into value as required by watchdog timer
             * Resolution of timer is value 10 = 1 second.
             */
        timeout = filter_params->timeout / 100;

        /* APIT Specific */
        ((SUB_TABLE_APIT *)sub_table)->num_of_sections = filter_params->num_of_sections;
        if(filter_params->num_of_sections == 1)
        {
            ((SUB_TABLE_APIT *)sub_table)->filter_request_type = FILTER_TYPE_SIMPLE;
        }
        else if(filter_params->num_of_sections <=  MAX_NUM_SECTIONS_PER_REQUEST)
        {
            ((SUB_TABLE_APIT *)sub_table)->filter_request_type = FILTER_TYPE_RING;
        }


        (((SUB_TABLE_APIT *)sub_table)->class->SetAcquisitionParams)(sub_table, tag, filter_params, timeout, callback);
        xconnection = XCGetLiveXconnectionValue();
        (*sub_table->class->SetXconnection)(sub_table, xconnection);
        AddSubTable(self, sub_table);
        (void)(*self->acquisition_control->class->ScheduleSubTable)(self->sub_table, SYSTEM_PRIORITY);
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EnableServiceAPIT","APIT_MAX_REQUESTS_ENABLED"));
        status = APIT_MAX_REQUESTS_ENABLED;
    }
    return (status);

}

/*******************************************************************************
 *
 *  Function Name : DisableServiceAPIT
 *  Description   :    Disable the acquisition of the APIT with table_id given.
 *
 *  Parameters    :    TABLE *self
 *                    USHORT code_id
 *  Changes       : table_apit and scheduler
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS DisableServiceAPIT(TABLE *self, TAG tag)
{
  SUB_TABLE *sub_table;
  TID_EXTENSIONS st_extensions;
  STATUS status = APIT_SECTION_REQUEST_DISABLED;

  st_extensions.sub_table_id_mask = EXTENSIONS_NONE;

  if((sub_table = RemoveAPITSubTable(self, &st_extensions, tag)) != NULL)
  {
    (void)(*self->acquisition_control->class->DescheduleSubTable)(sub_table);
    (*sub_table->class->FreeSections)(sub_table);
    (*free_apit_sub_tables.Push)(&free_apit_sub_tables, sub_table);
  }
  else
  {
    status = APIT_SECTION_REQUEST_NOT_ENABLED;
  }
  return (status);
}
/*******************************************************************************
 *
 *  Function Name : XconnectionCreatedAPIT
 *  Description   : Empty function to be used if no action need.
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void XconnectionCreatedAPIT(TABLE *self, XCONNECTION xconnection)
{

}

/*******************************************************************************
 *
 *  Function Name : XconnectionDestroyedAPIT
 *  Description   :
 *
 *  Parameters    : TABLE *self
 *                : XCONNECTION xconnection
 *
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void XconnectionDestroyedAPIT(TABLE *self, XCONNECTION xconnection)
{

}
/*******************************************************************************
 *
 *  Function Name : ApitMatchTableId
 *  Description   :
 *                :
 *                :
 *
 *  Parameters    : USHORT table_id
 *  Changes       :
 *  Returns       : TABLE *
 *
 ******************************************************************************/
static TABLE *ApitMatchTableId(USHORT table_id)
{
    return ((TABLE*)&table_apit);
}

/*******************************************************************************
 *
 *  Function Name : RemoveAPITSubTable
 *  Description   : This function will remove the APIT subtable table associated
 *                : with the tag from subtable linked list of the APIT table
 *                : return removed subtable_pointer.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
SUB_TABLE * RemoveAPITSubTable(TABLE *self, TID_EXTENSIONS *tid_extensions, TAG tag)
{
    SUB_TABLE_APIT *sub_table;
    SUB_TABLE_APIT *prev_sub_table = NULL;
    BOOLEAN sub_table_found = FALSE;

    sub_table = (SUB_TABLE_APIT*)self->sub_table;

    while((sub_table != NULL) && (sub_table_found == FALSE))
    {
      if(sub_table->tag == tag)
      {
        sub_table_found = TRUE;
      }

      if(!sub_table_found)
      {
        prev_sub_table = sub_table;
        sub_table = (SUB_TABLE_APIT*)(*sub_table->class->GetNextSubTable)((SUB_TABLE*)sub_table);
      }
    }

    /* remove from sub-table list */
    if(sub_table_found && (sub_table != NULL))
    {
        (*sub_table->class->Lock)((SUB_TABLE*)sub_table, 0);
        if(prev_sub_table == NULL)
        {
            self->sub_table = (*sub_table->class->GetNextSubTable)((SUB_TABLE*)sub_table);
        }
        else
        {
            (*prev_sub_table->class->SetNextSubTable)((SUB_TABLE*)prev_sub_table, (*sub_table->class->GetNextSubTable)((SUB_TABLE*)sub_table));
        }
        (*sub_table->class->Unlock)((SUB_TABLE*)sub_table);
    }
    return((SUB_TABLE*)sub_table);
}

/*******************************************************************************
 *
 *  Function Name : GetFirstSubTableAPIT
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
SUB_TABLE* GetFirstSubTableAPIT(TABLE *self, XCONNECTION xconnection)
{
    return self->sub_table;
}

/*******************************************************************************
 *
 *  Function Name : DeleteSectionAPIT
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS DeleteSectionAPIT( TABLE *self, TAG tag, USHORT section_number )
{
    STATUS status = OK;
    if ( section_number == 0xFF )
    {
        ResetAllSectionSlots(tag);
    }
    else
    {
        ResetSectionSlot( tag, section_number );
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : SlotInit
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void SlotInit( void )
{
    UBYTE count;
    UBYTE sec_count;

    for ( count = 0; count < MAX_NUM_SECTION_REQUESTS; count++ )
    {
        ring_filter_info[count].in_use = FALSE;
        ring_filter_info[count].max_number_of_sections = 0;
        ring_filter_info[count].slot_to_fill = 0;

        for ( sec_count = 0; sec_count < MAX_NUM_SECTIONS_PER_REQUEST; sec_count++)
        {
            ring_filter_info[count].sec_info[sec_count].in_use = FALSE;
            ring_filter_info[count].sec_info[sec_count].section = NULL;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : RegisterAPITSlot
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS RegisterAPITSlot( TAG tag, FILTER_TYPE type, USHORT num_sections )
{
    UBYTE count;
    STATUS status = NOT_OK;
    static BOOLEAN slot_struct_initialised = FALSE;

    if ( slot_struct_initialised == FALSE )
    {
        SlotInit();
        slot_struct_initialised = TRUE;
    }

    for ( count = 0; count < MAX_NUM_SECTION_REQUESTS; count++ )
    {
        if ( ring_filter_info[count].in_use == FALSE )
        {
            ring_filter_info[count].in_use = TRUE;
            ring_filter_info[count].tag    = tag;
            ring_filter_info[count].type   = type;
            ring_filter_info[count].max_number_of_sections = num_sections;
            ring_filter_info[count].slot_to_fill = 0;
            status = OK;
            break;
        }
    }

    CORE_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "RegisterAPITSlot:",
               "Tag:%d, given slot:%d, Status:%d",
               tag, count, status));

    return ( status );
}

/*******************************************************************************
 *
 *  Function Name : DeRegisterAPITSlot
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS DeRegisterAPITSlot( TAG tag )
{
    UBYTE count, max_num_sections, sec_count;
    STATUS status = NOT_OK;

    for ( count = 0; count < MAX_NUM_SECTION_REQUESTS; count++ )
    {
        if ( ( ring_filter_info[count].in_use == TRUE ) &&
             ( ring_filter_info[count].tag == tag ) )
        {
            ring_filter_info[count].in_use = FALSE;
            max_num_sections = ring_filter_info[count].max_number_of_sections;

            for ( sec_count = 0; sec_count < max_num_sections; sec_count++ )
            {
                if ( ring_filter_info[count].sec_info[sec_count].in_use == TRUE )
                {
                    (void)FreeSectionBuffer(ring_filter_info[count].sec_info[sec_count].section);
                    ring_filter_info[count].sec_info[sec_count].section = NULL;
                }
                ring_filter_info[count].sec_info[sec_count].in_use = FALSE;
            }

            status = OK;
            break;
        }
    }

    CORE_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "DeRegisterAPITSlot:",
               "tag:%d, count:%d, status:%d",
               tag, count, status));

    return ( status );
}

/*******************************************************************************
 *
 *  Function Name : SetSectionSlot
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STORE_SECTION_STATUS SetSectionSlot( TAG tag, SECTION *section, USHORT *slot_number )
{
    UBYTE count = 0;
    UBYTE sec_count = 0;
    STORE_SECTION_STATUS status = STORE_SECTION_NOT_OK;
    USHORT max_num_sections = 0;

    for ( count = 0; count < MAX_NUM_SECTION_REQUESTS; count++ )
    {
        if ( ( ring_filter_info[count].in_use == TRUE ) &&
             ( ring_filter_info[count].tag == tag ) )
        {
            max_num_sections = ring_filter_info[count].max_number_of_sections;
            sec_count = ring_filter_info[count].slot_to_fill;

            if ( ring_filter_info[count].sec_info[sec_count].in_use == FALSE )
            {
                ring_filter_info[count].sec_info[sec_count].in_use = TRUE;
                ring_filter_info[count].sec_info[sec_count].section = section;
                *slot_number = sec_count;
                status = STORE_SECTION_OK;
            }
            else
            {
                for ( sec_count = 0; sec_count < max_num_sections; sec_count++ )
                {
                    if ( ring_filter_info[count].sec_info[sec_count].in_use == FALSE )
                    {
                        ring_filter_info[count].sec_info[sec_count].in_use = TRUE;
                        ring_filter_info[count].sec_info[sec_count].section = section;
                        *slot_number = sec_count;
                        status = STORE_SECTION_OK;
                        break;
                    }
                }
            }

            if ( status == STORE_SECTION_OK )
            {
                sec_count = ( ( sec_count + 1 ) % max_num_sections );
                ring_filter_info[count].slot_to_fill = sec_count;
            }

            if ( ( status != STORE_SECTION_OK ) &&
                 ( sec_count == max_num_sections ) )
            {
                status = STORE_SECTION_MAX_SECTIONS_COLLECTED;
            }

            break;
        }
    }

    if ( count == MAX_NUM_SECTION_REQUESTS )
    {
        status = STORE_SECTION_INVALID_TAG;
    }

    CORE_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SetSectionSlot",
               "count:%d, sec_count:%d, status:%d",
               count, sec_count, status));

    return ( status );

}

/*******************************************************************************
 *
 *  Function Name : ResetSectionSlot
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ResetSectionSlot( TAG tag, USHORT slot_number )
{
    UBYTE count = 0;
    STATUS status = NOT_OK;
    USHORT max_num_sections;

    for ( count = 0; count < MAX_NUM_SECTION_REQUESTS; count++ )
    {
        if ( ( ring_filter_info[count].in_use == TRUE ) &&
             ( ring_filter_info[count].tag == tag ) )
        {
            max_num_sections = ring_filter_info[count].max_number_of_sections;

            if ( slot_number < max_num_sections )
            {
                if ( ring_filter_info[count].sec_info[slot_number].in_use == TRUE )
                {
                    (void)FreeSectionBuffer(ring_filter_info[count].sec_info[slot_number].section);
                    ring_filter_info[count].sec_info[slot_number].section = NULL;
                    ring_filter_info[count].sec_info[slot_number].in_use = FALSE;
                    status = OK;
                    break;
                }
            }
            break;
        }
    }

    return ( status );

}

/*******************************************************************************
 *
 *  Function Name : GetFilteringType
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS GetFilteringType( TAG tag, FILTER_TYPE *type )
{
    UBYTE count = 0;
    STATUS status = NOT_OK;

    for ( count = 0; count < MAX_NUM_SECTION_REQUESTS; count++ )
    {
        if ( ( ring_filter_info[count].in_use == TRUE ) &&
             ( ring_filter_info[count].tag == tag ) )
        {
            *type = ring_filter_info[count].type;
            status = OK;
            break;
        }
    }

    return ( status );
}

/*******************************************************************************
 *
 *  Function Name : ResetAllSectionSlots
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void ResetAllSectionSlots( TAG tag )
{
    UBYTE count = 0;
    UBYTE sec_count = 0;
    USHORT max_num_sections;

    for ( count = 0; count < MAX_NUM_SECTION_REQUESTS; count++ )
    {
        if ( ( ring_filter_info[count].in_use == TRUE ) &&
             ( ring_filter_info[count].tag == tag ) )
        {
            max_num_sections = ring_filter_info[count].max_number_of_sections;

            for ( sec_count = 0; sec_count < max_num_sections; sec_count++ )
            {
                if ( ring_filter_info[count].sec_info[sec_count].in_use == TRUE )
                {
                    (void)FreeSectionBuffer(ring_filter_info[count].sec_info[sec_count].section);
                    ring_filter_info[count].sec_info[sec_count].section = NULL;
                    ring_filter_info[count].sec_info[sec_count].in_use = FALSE;
                }
            }
            break;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : GetSectionInSlot
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS GetSectionInSlot( TAG tag, USHORT section_number, SECTION **section )
{
    UBYTE count = 0;
    STATUS status = NOT_OK;
    USHORT max_num_sections;

    for ( count = 0; count < MAX_NUM_SECTION_REQUESTS; count++ )
    {
        if ( ( ring_filter_info[count].in_use == TRUE ) &&
             ( ring_filter_info[count].tag == tag ) )
        {
            max_num_sections = ring_filter_info[count].max_number_of_sections;

            if ( section_number < max_num_sections )
            {
                if ( ring_filter_info[count].sec_info[section_number].in_use == TRUE )
                {
                    *section = ring_filter_info[count].sec_info[section_number].section;
                    status = OK;
                    break;
                }
            }
        }
    }

    CORE_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "GetSectionInSlot",
               "section:0x%02x, status:%d",
               *section, status));
    return ( status );

}

/*******************************************************************************
 *
 *  Function Name : IsValidSectionInSlot
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS IsValidSectionInSlot(TAG tag, USHORT slot_number, BOOLEAN *is_valid_section_present )
{
    UBYTE count = 0;
    STATUS status = NOT_OK;
    USHORT max_num_sections = 0;

    *is_valid_section_present = FALSE;

    for ( count = 0; count < MAX_NUM_SECTION_REQUESTS; count++ )
    {
        if ( ( ring_filter_info[count].in_use == TRUE ) &&
             ( ring_filter_info[count].tag == tag ) )
        {
            max_num_sections = ring_filter_info[count].max_number_of_sections;

            if ( slot_number < max_num_sections )
            {
                if ( ring_filter_info[count].sec_info[slot_number].in_use == TRUE )
                {
                    *is_valid_section_present = TRUE;
                    status = OK;
                    break;
                }
            }

            break;
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIT_GetSectionData
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIT_GetSectionData(TAG tag, USHORT section_number, UBYTE *section, USHORT *size)
{
    SECTION *section_ptr;
    STATUS status = NOT_OK;
    UBYTE* section_p;
    USHORT section_len = 0;

    status = GetSectionInSlot( tag, section_number, &section_ptr );

    if(status == OK)
    {
        section_p = (*section_ptr->class->GetSectionData)(section_ptr);
        section_len = GET_SECTION_LENGTH(section_p) + 3;
        if(*size >= section_len)
        {
            memcpy(section, section_p, section_len);
            *size = section_len;
        }
        else
        {
            memcpy(section, section_p, *size);
        }
        status = OK;
    }
    else
    {
        status = NOT_OK;
    }

    return ( status );
}

/*******************************************************************************
 *
 *  Function Name : APIT_GetSectionLength
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIT_GetSectionLength(TAG tag, USHORT section_number, USHORT *size)
{
    SECTION *section_ptr;
    STATUS status = NOT_OK;
    UBYTE* section_p;

    status = GetSectionInSlot( tag, section_number, &section_ptr );

    if(status == OK)
    {
        section_p = (*section_ptr->class->GetSectionData)(section_ptr);
        *size = GET_SECTION_LENGTH(section_p) + 3;
        status = OK;
    }
    else
    {
        status = NOT_OK;
    }

    return ( status );
}

