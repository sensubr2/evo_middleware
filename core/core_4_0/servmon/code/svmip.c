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
*  File Name           :    vodlkptb.c
*  Author              :    Umesh NS
*  Creation Date       :    01/Aug/2005
*
*  Description         :    This file stores lookuptable for the VOD services
*                           added by IP Player.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   aravindan  $$Date:   Feb 02 2007 21:11:24  $
*
******************************************************************************/
/* ANSI includes */
#include <string.h>
#include <stdio.h>
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif

/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"

/* HDI includes */
#include "hditype.h"
#include "hdivideo.h"
#include "hdiaudio.h"
#include "hdiscart.h"
#include "hdievent.h"
#include "hdiipstr.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apievent.h"
#include "apicagen.h"
#include "apiplay.h"
#include "apihdtv.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apisienq.h"
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apicontext.h"

/* Intermodule includes*/
#include "coretask.h"
#include "xt_t048.h"
#include "play.h"
#include "plevent.h"
#include "pfm.h"
#include "coredbg.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "database.h"
#include "sienq.h"
#include "xconn.h"
#include "svmip.h"

/* Intramodule includes*/
#include "svmevent.h"
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"

#define MAX_TABLE_ENTRIES (10)

static IP_SERVICE_LOOKUP_TABLE_ENTRY f_ip_service_lookup_table[MAX_TABLE_ENTRIES];

static USHORT f_num_of_entries = 0;

BOOLEAN f_ip_streaming_mode = FALSE;

/****************************************************************************
 *
 *  Function Name      :  SetIPServiceLookupTable
 *  Description        :  Populates the IP service lookup table
 *
 *  Arguments          :  num_of_entries            Number of entries
 *                        ip_service_lookup_table     Array of lookup table entries
 *  Modifies           :  nothing
 *  Returns            :  OK       On success
 *                        ERROR    If the no. of entries requested is more than the no.
 *                                 supported.
 ***********************************************************************************/
STATUS SetIPServiceLookupTable (USHORT num_of_entries, IP_SERVICE_LOOKUP_TABLE_ENTRY *ip_service_lookup_table)
{
    STATUS status = ERROR;

    if (num_of_entries < MAX_TABLE_ENTRIES)
    {
        f_num_of_entries = num_of_entries;
        memcpy((void *)f_ip_service_lookup_table, (const void *)ip_service_lookup_table, (num_of_entries * sizeof(IP_SERVICE_LOOKUP_TABLE_ENTRY)));
        f_ip_streaming_mode = TRUE;

        IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetIPServiceLookupTable", "Added successfully."));
        status = OK;
    }

    return status;
}

/****************************************************************************
 *
 *  Function Name    : ClearIPServiceLookupTable
 *  Description      : Clears the IP Service lookup table
 *
 *  Arguments        : None
 *  Modifies         : nothing
 *  Returns          : OK          On success
 *                     ERROR       If the table is not added
 *
 ******************************************************************************/
STATUS ClearIPServiceLookupTable (void)
{
    STATUS status = ERROR;

    if (f_num_of_entries > 0)
    {
        memset(f_ip_service_lookup_table, 0, (f_num_of_entries * sizeof(IP_SERVICE_LOOKUP_TABLE_ENTRY)));
        f_num_of_entries = 0;
        f_ip_streaming_mode = FALSE;

        IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ClearIPServiceLookupTable", "Cleared successfully "));
        status = OK;
    }
    return status;
}

/****************************************************************************
 *
 *  Function Name    :     GetIPServiceDescriptor
 *  Description      :     Searches the IP service lookup table for an entry with the
 *                         specified service reference for the corresponding delivery
 *                         descriptor.
 *
 *  Arguments        :     service_ref    The Service reference
 *                         descriptor     A pointer to the delivery descriptor (if found)
 *  Modifies         :     nothing
 *  Returns          :     OK             If the entry was found
 *                         ERROR          Otherwise
 ******************************************************************************/
STATUS GetIPServiceDescriptor(const SERVICE_REF *service_ref, DELIVERY_DESC *delivery_desc)
{
    STATUS entry_found = ERROR;
    USHORT table_entry;
    IP_SERVICE_LOOKUP_TABLE_ENTRY *entry;

    if (f_num_of_entries > 0)
    {
        /* Search for the transport stream and original network id in the table */
        for (table_entry = 0, entry = &f_ip_service_lookup_table[0]; table_entry < f_num_of_entries; table_entry++, entry++)
        {
            if ((entry->service_ref.service_id == service_ref->service_id) &&
                (entry->service_ref.transport_stream_id == service_ref->transport_stream_id) &&
                (entry->service_ref.original_network_id == service_ref->original_network_id)
               )
            {
                entry_found = OK;
                memcpy((void *)delivery_desc, (void *)&(entry->delivery), sizeof(DELIVERY_DESC));

                IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetIPServiceDescriptor", "Found entry \n"));
                break;
            }
        }
    }
    return(entry_found);
}

/****************************************************************************
 *
 *  Function Name    :     IsIPStreamingMode
 *  Description      :     Tells whether box is in IP streaming mode
 *
 *  Arguments        :     None
 *
 *  Modifies         :     nothing
 *  Returns          :     TRUE    If box is in streaming mode
 *                         FALSE   Otherwise
 ******************************************************************************/
BOOLEAN IsIPStreamingMode(void)
{
    return f_ip_streaming_mode;
}

