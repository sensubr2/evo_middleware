/*****************************************************************************
*  Copyright (c) 2000 - 2002 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    CORE
*  Task/Module Name    :    Service Monitor
*  File Name           :    tngtable.c
*  Author              :    M.R. Watson
*  Creation Date       :    22/10/2002
*
*  Description         :    This file provides a lookuptable for the transport
*                           streams identified by the stepscan module
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   ramaraom  $$Date:   Nov 13 2006 17:28:22  $
*
******************************************************************************/

/* general includes */
#include "xtvtypes.h"

/* HDI includes */
#include "type.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "dvb.h"
#include "tngtable.h"



#define MAXTABLESIZE 500

typedef struct tuning_table_entry
{
    USHORT ts_id;
    USHORT orig_network_id;
    DELIVERY_DESC descriptor;
} TUNING_TABLE_ENTRY;

static BOOLEAN f_table_created = FALSE;
static USHORT f_next_free_entry = 0;

static UBYTE *f_tuning_table = NULL;
static MEMORY_TAG f_tuning_table_tag = NULL;

static USHORT f_table_size = 0;


static TUNING_TABLE_ENTRY *GetEntryPtr(USHORT entry_required);

/****************************************************************************
 *
 *  Function Name : GetEntryPtr
 *  Description   : Gets the address of the the required entry in the table
 *
 *  Arguments     : entry_required  The index into the table
 *  Modifies      : Nothing
 *  Returns       : A pointer to the entry
 *
 ******************************************************************************/
static TUNING_TABLE_ENTRY *GetEntryPtr(USHORT entry_required)
{
    size_t offset;
    TUNING_TABLE_ENTRY *entry;

    offset = entry_required * (sizeof(TUNING_TABLE_ENTRY));
    entry = (TUNING_TABLE_ENTRY *)(f_tuning_table + offset);

    return(entry);
}


/****************************************************************************
 *
 *  Function Name : DestroyTable
 *  Description   : Deletes all the elements on the tuning table by reseting
 *                  the index
 *
 *  Arguments     : None
 *  Modifies      : f_next_free_entry   Reset to zero
 *                  f_table_size        Reset to zero
 *                  f_table_created     Set to FALSE
 *  Returns       : None
 *
 ******************************************************************************/
void TuningTable_DestroyTable(void)
{
    if (f_table_created == TRUE)
    {
        (void)CMIMemoryRelease(&f_tuning_table_tag);
        f_table_created = FALSE;
        f_table_size = 0;
        f_next_free_entry = 0;
        f_tuning_table_tag = NULL;
    }
}

/****************************************************************************
 *
 *  Function Name : TuningTable_Create
 *  Description   : Creates the Tuning Table with a dummy entries
 *
 *  Arguments     : num_of_entries  The number of entries to be created in the table
 *  Modifies      : f_tuning_table
 *  Returns       : TRUE            If the table is sucessfully created
 *                  FALSE           If not
 *
 ******************************************************************************/
BOOLEAN TuningTable_Create(USHORT num_of_entries)
{
    USHORT table_entry;
    TUNING_TABLE_ENTRY *entry;

    /* create the table and lock it - it will be unlocked by UpdateComplete from the calling routine */
    if (f_table_created == FALSE)
    {
        /* check max table size is not exceeded */
        if(num_of_entries > MAXTABLESIZE)
        {
            num_of_entries = MAXTABLESIZE;
        }

        if (CMIMemoryRequest(&f_tuning_table_tag, 0, (num_of_entries * sizeof(TUNING_TABLE_ENTRY))) == OK)
        {
            if (CMIMemoryLock(f_tuning_table_tag, (void**)&f_tuning_table) == OK)
            {

                /* store the requested number of entries in the table */
                f_table_size = num_of_entries;

                /* Initialise table to zeros and DT_FORBIDDEN*/
                for (table_entry = 0; table_entry < f_table_size; table_entry++)
                {
                    /*offset = table_entry * (sizeof(TUNING_TABLE_ENTRY));
                    entry = (TUNING_TABLE_ENTRY *)(f_tuning_table + offset);*/
                    entry = GetEntryPtr(table_entry);
                    entry->ts_id = 0;
                    entry->orig_network_id = 0;
                    entry->descriptor.tag = (UBYTE)DT_FORBIDDEN;
                    f_table_created = TRUE;
                }
            }
            else
            {
                (void)CMIMemoryRelease(&f_tuning_table_tag);
                f_tuning_table_tag = NULL;
            }
        }
    }
    return f_table_created;
}

/****************************************************************************
 *
 *  Function Name : TuningTable_UpdateComplete
 *  Description   : Unlocks the Tuning Table for compacting memory
 *
 *  Arguments     : None
 *  Modifies      : The memory lock on the tuning table
 *  Returns       : none
 *
 ******************************************************************************/
void TuningTable_UpdateComplete(void)
{
    if (f_tuning_table_tag != NULL)
    {
        (void)CMIMemoryUnlock(f_tuning_table_tag);
    }

    return;
}

/****************************************************************************
 *
 *  Function Name : TuningTable_AddEntry
 *  Description   : Adds an entry to the Tuning Table with a dummy descriptor
 *
 *  Arguments     : ts_id           The transport stream id
 *                  orig_network_id The original network id for the stream
 *  Modifies      : f_tuning_table
 *  Returns       : TRUE            If the entry is sucessfully added
 *                  FALSE           If not
 *
 ******************************************************************************/
BOOLEAN TuningTable_AddEntry(USHORT ts_id, USHORT orig_network_id)
{
    BOOLEAN ret_status = FALSE;
    BOOLEAN already_stored = FALSE;
    USHORT table_entry;
    TUNING_TABLE_ENTRY *entry;


    if (f_next_free_entry < f_table_size)
    {
        /* Check that the transport stream is not already stored in the table */
        for (table_entry = 0; table_entry < f_next_free_entry; table_entry++)
        {
            entry = GetEntryPtr(table_entry);
            if ((entry->ts_id == ts_id)
                && (entry->orig_network_id == orig_network_id))
            {
                already_stored = TRUE;
                break;
            }
        }

        /* Only store the entry if it is not already in the table */
        if (already_stored == FALSE)
        {
            entry = GetEntryPtr(table_entry);
            entry->ts_id = ts_id;
            entry->orig_network_id = orig_network_id;
            entry->descriptor.tag = (UBYTE)DT_FORBIDDEN;
            ret_status = TRUE;
            f_next_free_entry++;
        }
    }

    return(ret_status);
}

/****************************************************************************
 *
 *  Function Name : TuningTable_UpdateEntry
 *  Description   : Searches for an entry in the Tuning Table with the same
 *                  transport stream and original network ID, if it find one
 *                  then it updates the table else it doesn't!
 *
 *  Arguments     : ts_id           The transport stream id
 *                  orig_network_id The original network id for the stream
 *                  descriptor      A pointer to the delivery descriptor
 *  Modifies      : nothing
 *  Returns       : TRUE          If the entry was found
 *                  FALSE         If not
 ******************************************************************************/
BOOLEAN TuningTable_UpdateEntry(USHORT ts_id, USHORT orig_network_id, DELIVERY_DESC *delivery_desc)
{
    BOOLEAN entry_found = FALSE;
    USHORT table_entry;
    TUNING_TABLE_ENTRY *entry;

    /* Search for the transport stream and original network id in the table */
    for (table_entry = 0; table_entry < f_next_free_entry; table_entry++)
    {
        entry = GetEntryPtr(table_entry);
        if ((entry->ts_id == ts_id)
            && (entry->orig_network_id == orig_network_id))
        {
            /* only update the entry once */
            if (entry->descriptor.tag == (UBYTE)DT_FORBIDDEN)
            {
                entry_found = TRUE;
                entry->descriptor = *delivery_desc;
            }
            break;
        }
    }

    return(entry_found);
}

/****************************************************************************
 *
 *  Function Name : TuningTable_LookupEntry
 *  Description   : Searches the tuning table for an entry with the specified
 *                  ts_id and returns (by reference) the corresponding delivery
 *                  descriptor.
 *
 *  Arguments     : ts_id           The transport stream id
 *                  orig_network_id The original network id for the stream
 *                  descriptor      A pointer to the delivery descriptor (if found)
 *  Modifies      : nothing
 *  Returns       : TRUE          If the entry was found
 *                  FALSE         If not
 ******************************************************************************/
BOOLEAN TuningTable_LookupEntry(USHORT ts_id, USHORT orig_network_id, DELIVERY_DESC *delivery_desc)
{
    BOOLEAN entry_found = FALSE;
    USHORT table_entry;
    TUNING_TABLE_ENTRY *entry;

    if (f_tuning_table_tag != NULL)
    {
        /* lock the table so nothing else can update it whilst we're reading it */
        if (CMIMemoryLock(f_tuning_table_tag, (void**)&f_tuning_table) == OK)
        {
            /* Search for the transport stream and original network id in the table */
            for (table_entry = 0; table_entry < f_next_free_entry; table_entry++)
            {
                entry = GetEntryPtr(table_entry);
                if ((entry->ts_id == ts_id)
                    && (entry->orig_network_id == orig_network_id))
                {
                    /* if the delivery descriptor is not invalid, i.e. has been updated */
                    if (entry->descriptor.tag != (UBYTE)DT_FORBIDDEN)
                    {
                        entry_found = TRUE;
                        *delivery_desc = entry->descriptor;
                    }
                    break;
                }
            }
        }
        else
        {
            /* if the memory cannot be locked then the tag is invalid and the memory should be released
            in which case the table should be discarded*/
            TuningTable_DestroyTable();
        }

        (void)CMIMemoryUnlock(f_tuning_table_tag);

    }

    return(entry_found);
}


