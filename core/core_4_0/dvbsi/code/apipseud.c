/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Core
*  Task/Module Name    : DVBSI: Pseudo-channel
*  File Name           : APIPSEUD.c
*  Author              : M D Collyer
*  Originated          : 20.01.97
*
*  Description         : API functions and processing functions to support
*                        pseudo-channels, using BAT or NIT.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.11  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:08:12  $
*
******************************************************************************/

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "api_cmm.h"
#include "apirtc.h"

/* Intermodule includes */
#include "enqutils.h"
#include "dvb.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "si_nq.h"
#include "coredbg.h"
#include "rtc.h"
#include "oob.h"
#include "cal_sienq.h"

static STATUS PseudoChNum(DB_ACCESS_CONTROL *access, UBYTE *section, PSEUDO_STORAGE *pseudo_store);
static STATUS BatNitGetPseudoChannel(UBYTE *section, PSEUDO_STORAGE *pseudo_store);


/*******************************************************************************
 *
 *  Function Name : PseudoChNum
 *  Description   : Get pseudo channel info
 *
 *  Parameters    : DB_ACCESS_CONTROL *access, UBYTE *section,
 *                  PSEUDO_STORAGE *pseudo_store
 *  Changes       : pseudo_store
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS PseudoChNum(DB_ACCESS_CONTROL *access, UBYTE *section, PSEUDO_STORAGE *pseudo_store)
{
    STATUS current_status, status;

    pseudo_store->first_ch = LOGICAL_CHANNEL_MAX;
    pseudo_store->prev_ch = LOGICAL_CHANNEL_MIN;
    pseudo_store->next_ch = LOGICAL_CHANNEL_MAX;
    pseudo_store->last_ch = LOGICAL_CHANNEL_MIN;

    status = BatNitGetPseudoChannel(section, pseudo_store);

    current_status = LocateNextSection(access, &section);
    while (current_status == OK)
    {
        current_status = BatNitGetPseudoChannel(section, pseudo_store);
        if (current_status == OK)
        {
            status = OK;
        }

        current_status = LocateNextSection(access, &section);
    }

    /* We shall return OK provided that at LEAST ONE section contained a logical channel descriptor. */
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : APINextPseudoChNum
 *  Description   : Get next pseudo channel
 *
 *  Parameters    : USHORT this_ch, USHORT *next_ch, USHORT bouquet_id,
 *                  TABLE_TYPE table
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APINextPseudoChNum(USHORT this_ch, USHORT *next_ch, USHORT bouquet_id, TABLE_TYPE table)
{
    STATUS status = NOT_OK;
    DB_ACCESS_CONTROL access;
    PSEUDO_STORAGE pseudo_store;
    UBYTE *section;
    TID_EXTENSIONS tid_extensions = { 0, 0, 0, EXTENSIONS_NONE };
#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
    BOUQUET_INFO *bouquet_info = NULL;
#endif /* IP_CMDC_SI_CLIENT && !ENABLE_EMD_SUPPORT */

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APINextPseudoChNum", "Called by task %03lu",CORE_GET_TASK_ID));

    if(NULL != next_ch)
    {
#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
        bouquet_info = (BOUQUET_INFO*)GetBouquetInfo(bouquet_id);

        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "APINextPseudoChNum",
                 "bouquet_id %u this_ch %u",
                 bouquet_id, this_ch));

        if((NULL != bouquet_info) && (IP_FRONTEND == bouquet_info->bouquet.source) &&  ((table == BAT) || (table == NIT))  )
        {
            status = Cal_GetNextPseudoChNum(this_ch, next_ch);
        }
        else if(NULL != bouquet_info)
#endif /* IP_CMDC_SI_CLIENT && !ENABLE_EMD_SUPPORT */
        {
            if (table == BAT)
            {
                /* BAT and NIT are common table, no xconnection given */
              status = InitTableAccess(&access, &section, table, bouquet_id, XCONNECTION_INVALID);

                if (status == OK)
                {
                    pseudo_store.this_ch = this_ch;
                    status = PseudoChNum(&access, section, &pseudo_store);
                    if (pseudo_store.this_ch >= pseudo_store.last_ch)
                    {
                        next_ch[0] = pseudo_store.first_ch;
                    }
                    else
                    {
                        next_ch[0] = pseudo_store.next_ch;
                    }

                    CloseTable(&access);

                }
            }
            else if(table == NIT)
            {
                /* BAT and NIT are common table, no xconnection given */
                status = InitTableAccess(&access, &section, table, UNUSED_EXTENSION, XCONNECTION_INVALID);

                if ( status  == OK )
                {   /* ulive00755279 */
                    while ( status == OK )
                    {
                        pseudo_store.this_ch = this_ch;
                        status = PseudoChNum(&access, section, &pseudo_store);
                        if(status == OK)
                        {
                            if (pseudo_store.this_ch >= pseudo_store.last_ch)
                            {
                                next_ch[0] = pseudo_store.first_ch;
                            }
                            else
                            {
                                next_ch[0] = pseudo_store.next_ch;
                            }
                            next_ch[0] = next_ch[0] & LOGICAL_CH_NUMBER_LENGTH_IN_BITS;
                            break;
                        }

                        status = LocateNextSection(&access, &section );

                        if ( status == DB_SECTION_UNAVAILABLE )
                        {
                            while ( ( status != OK ) &&
                                    ( LocateNextSubTable(&access, &tid_extensions )  == OK ) )
                            {
                                status = LocateFirstSection(&access, &section);
                            }
                        }
                    }

                    CloseTable(&access);
                }
            }
            else
            {
              status = DB_TABLE_INVALID;
            }
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APINextPseudoChNum", "Called by task %03lu Status = 0x%X",CORE_GET_TASK_ID, status));

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : APIPrevPseudoChNum
 *  Description   : Get previous pseudo channel
 *
 *  Parameters    : USHORT this_ch, USHORT *prev_ch,
 *                  USHORT bouquet_id, TABLE_TYPE table
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIPrevPseudoChNum(USHORT this_ch, USHORT *prev_ch, USHORT bouquet_id, TABLE_TYPE table)
{
    STATUS status = ERROR;
    DB_ACCESS_CONTROL access;
    PSEUDO_STORAGE pseudo_store;
    UBYTE *section;
    TID_EXTENSIONS tid_extensions = { 0, 0, 0, EXTENSIONS_NONE };
#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
    BOUQUET_INFO *bouquet_info = NULL;
#endif /* IP_CMDC_SI_CLIENT && !ENABLE_EMD_SUPPORT */

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIPrevPseudoChNum", "Called by task %03lu",CORE_GET_TASK_ID));

    if(NULL != prev_ch)
    {
#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
        bouquet_info = GetBouquetInfo(bouquet_id);

        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "APIPrevPseudoChNum",
                 "bouquet_id %u this_ch %u",
                 bouquet_id, this_ch));

        if((NULL != bouquet_info) && (IP_FRONTEND == bouquet_info->bouquet.source) &&  ((table == BAT) || (table == NIT))  )
        {
            status = Cal_GetPrevPseudoChNum(this_ch, prev_ch);
        }
        else if(NULL != bouquet_info)
#endif /* IP_CMDC_SI_CLIENT && !ENABLE_EMD_SUPPORT */
        {
            if (table == BAT)
            {
                /* BAT and NIT are common table, xconnection not given */
                status = InitTableAccess(&access, &section, table, bouquet_id, XCONNECTION_INVALID);

                if(status == OK)
                {
                    pseudo_store.this_ch = this_ch;
                    status = PseudoChNum(&access, section, &pseudo_store);
                    if (pseudo_store.first_ch >= pseudo_store.this_ch)
                    {
                        prev_ch[0] = pseudo_store.last_ch;
                    }
                    else
                    {
                        prev_ch[0] = pseudo_store.prev_ch;
                    }
                    CloseTable(&access);
                }
            }
            else if (table == NIT)
            {
                /* BAT and NIT are common table, no xconnection given */
                status = InitTableAccess(&access, &section, table, UNUSED_EXTENSION, XCONNECTION_INVALID);

                if ( status  == OK )
                {   /* ulive00755279 */
                    while ( status == OK )
                    {
                        pseudo_store.this_ch = this_ch;
                        status = PseudoChNum(&access, section, &pseudo_store);
                        if(status == OK)
                        {
                            if (pseudo_store.first_ch >= pseudo_store.this_ch)
                            {
                                prev_ch[0] = pseudo_store.last_ch;
                            }
                            else
                            {
                                prev_ch[0] = pseudo_store.prev_ch;
                            }
                            prev_ch[0] = prev_ch[0] & LOGICAL_CH_NUMBER_LENGTH_IN_BITS;
                            break;
                        }

                        status = LocateNextSection(&access, &section);

                        if ( status == DB_SECTION_UNAVAILABLE )
                        {
                            while ( ( status != OK ) &&
                                    ( LocateNextSubTable(&access, &tid_extensions )  == OK ) )
                            {
                                status = LocateFirstSection(&access, &section);
                            }
                        }
                    }

                    CloseTable(&access);
                }
            }
            else
            {
               status = DB_TABLE_INVALID;
            }
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIPrevPseudoChNum", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : BatNitGetPseudoChannel
 *  Description   : Get pseudo channel information (first, prev, next, last)
 *
 *  Parameters    : UBYTE *section, PSEUDO_STORAGE *pseudo_store
 *  Changes       : pseudo_store
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS BatNitGetPseudoChannel(UBYTE *section, PSEUDO_STORAGE *pseudo_store)
{
    STATUS status = ERR_NO_DESCRIPTOR;
    USHORT bits_processed = 0;
    DESCRIPTOR_HEAD desc;
    BAT_NIT_HEADER b_n_head;
    TRANSPORT_HEADER ts_head;
    USHORT logical_number;
    USHORT logical_channel_number;	

    ExtractBatNitHeader(section, &bits_processed, &b_n_head);
    bits_processed = b_n_head.end_of_network_info;
    bits_processed += (BITS_RESERVED_4 + BITS_RESERVED_4 + BITS_RESERVED_8);
    while (bits_processed < b_n_head.end_of_section)
    {
        ExtractTransportStreamHeader(section, &bits_processed, &ts_head);
        while (bits_processed < ts_head.end_of_ts_descriptor)
        {
            ExtractDescriptorHeader(section, &bits_processed, &desc);
            if (desc.tag == DT_LOGICAL_CHANNEL)
            {
                status = OK;
                while (bits_processed < desc.end_of_descriptor)
                {
                    bits_processed += BITS_SERVICE_ID;
                    logical_channel_number = RetrieveShortFromSection(section, &bits_processed);
                    logical_number  = (logical_channel_number & LOGICAL_CH_NUMBER_LENGTH_IN_BITS);
#ifdef ENABLE_ROSA_SI_SUPPORT
                    if(logical_channel_number & LOGICAL_CHANNEL_NUMBER_1K_MASK)
                    {
                        logical_number+=LOGICAL_CHANNEL_NUMBER_OFFSET;
                    }
#endif
                    if (logical_number < pseudo_store->first_ch)
                    {
                        pseudo_store->first_ch = logical_number;
                    }
                    if ((logical_number < pseudo_store->this_ch) && (logical_number > pseudo_store->prev_ch))
                    {
                        pseudo_store->prev_ch = logical_number;
                    }
                    if ((logical_number > pseudo_store->this_ch) && (logical_number < pseudo_store->next_ch))
                    {
                        pseudo_store->next_ch = logical_number;
                    }
                    if (logical_number > pseudo_store->last_ch)
                    {
                        pseudo_store->last_ch = logical_number;
                    }
                }
            }
            bits_processed = desc.end_of_descriptor;
        }
    }
    return (status);
}

