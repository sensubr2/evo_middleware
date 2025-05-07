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
*  Task/Module Name    : DVBSI: BAT/NIT processing
*  File Name           : BATNITNQ.c
*  Author              : Chris Power
*  Originated          : 27/6/01
*
*  Description         : Functions to access BAT/NIT header and descriptors.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.14  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:08:12  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"


/* HDI includes */
#include "hditype.h"
#include "device.h"
#include "hdivideo.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apiinit.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "enqutils.h"
#include "database.h"
#include "dldcore.h"
#include "dvb.h"
#include "xt_t048.h"
#include "sienq.h"
#include "si_nq.h"
#include "coreid.h"
#include "coredbg.h"
#include "core_cfg.h"
#include "xconn.h"
#include "dldcore.h"

#define STB_IDENTITY_DATA_LENGTH (0x0C)
#define DUPLICATE (1)

#ifdef ENABLE_SARFT_SUPPORT
#define MAX_NETWORK_NAME_LENGTH     (80)
#endif /* ENABLE_SARFT_SUPPORT */

/* Default SUB BOUQUET ID */
#define  DEFAULT_SUB_BOUQUET_ID     (0xFFFF)

extern OS_EVENT *DLD_EV_QUEUE;

static STATUS CountNumberOfTransportRefs(UBYTE *section, USHORT *transport_count);
static STATUS ProcessValidTransportRef(TRANSPORT_REF *transport_ref, UBYTE *section);
static STATUS ProcessGetTransportRefs(USHORT transport_number, TRANSPORT_REF *transport_ref, UBYTE *section, USHORT *transport_count);
STATUS ProcessSsuLinkageDescriptor (UBYTE *section, USHORT *bits_processed, ULONG oui, RX_TYPE stb_bca, SERVICE_REF  *linkage_service, BOOLEAN* zero_selector_link, RX_STB_INFO* ssu_stb_info);
STATUS SSU_UpdateDownloadTuningTable(DLD_TUNING_TABLE_ENTRY* dld_tuning_table, USHORT tuning_table_size);
ULONG GetOuiForSsuProvider(void);

/*******************************************************************************
 *
 *  Function Name : ExtractBatNitHeader
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ExtractBatNitHeader(UBYTE *section, USHORT *bits_processed, BAT_NIT_HEADER *b_n_head)
{
  bits_processed[0] += (BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND + BITS_RESERVED_3);
  b_n_head->end_of_section = ((RetrieveThreeNibblesFromSection(section, bits_processed)  - LEN_CRC + LEN_SEC_START) * BITS_IN_BYTE);
  b_n_head->subtable_id =  RetrieveShortFromSection(section, bits_processed);
  bits_processed[0] += (BITS_RESERVED_2 + BITS_VERSION_NUMBER + BITS_CURRENT_NEXT + BITS_SECTION_NUMBER + BITS_LAST_SECTION_NUM + BITS_RESERVED_4);
  b_n_head->end_of_network_info = RetrieveThreeNibblesFromSection(section, bits_processed);
  b_n_head->end_of_network_info = ((b_n_head->end_of_network_info * BITS_IN_BYTE) + bits_processed[0]);
  return(OK);
}

/*******************************************************************************
 *
 *  Function Name : ExtractTransportStreamHeader
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ExtractTransportStreamHeader(UBYTE *section, USHORT *bits_processed, TRANSPORT_HEADER *ts_head)
{
  ts_head->transport_stream_id = RetrieveShortFromSection(section, bits_processed);
  ts_head->original_network_id = RetrieveShortFromSection(section, bits_processed);
  bits_processed[0] += BITS_RESERVED_4;
  ts_head->end_of_ts_descriptor = RetrieveThreeNibblesFromSection(section, bits_processed);
  ts_head->end_of_ts_descriptor = ((ts_head->end_of_ts_descriptor * BITS_IN_BYTE) + bits_processed[0]);
  return(OK);
}

/*******************************************************************************
 *
 *  Function Name : BatNitCountNumServices
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS BatNitCountNumServices(UBYTE *section, UBYTE service_type, USHORT *service_count)
{
    STATUS status = ERR_NO_DESCRIPTOR;
    USHORT bits_processed = 0;
    DESCRIPTOR_HEAD desc;
    DESCRIPTOR_HEAD prv_desc;
    BAT_NIT_HEADER b_n_head;
    TRANSPORT_HEADER ts_head;
    USHORT sub_bouquet_id = 0;
    ExtractBatNitHeader(section, &bits_processed, &b_n_head);
    bits_processed = b_n_head.end_of_network_info;
    bits_processed += (BITS_RESERVED_4 + BITS_RESERVED_4 + BITS_RESERVED_8);

    while(bits_processed < b_n_head.end_of_section)
    {
        ExtractTransportStreamHeader(section, &bits_processed, &ts_head);

        while(bits_processed < ts_head.end_of_ts_descriptor)
        {
            ExtractDescriptorHeader(section, &bits_processed, &desc);
            if((desc.tag == (UBYTE)DT_SERVICE_LIST) && (desc.length > 0))
            {
                status = OK;
                while(bits_processed < desc.end_of_descriptor)
                {
                    if(service_type == ST_ALL_TYPES)
                    {
                        service_count[0]++;
                        bits_processed += (BITS_SERVICE_ID + BITS_SERVICE_TYPE);
                    }
                    else
                    {
                        bits_processed += BITS_SERVICE_ID;
                        if(service_type == RetrieveByteFromSection(section, &bits_processed))
                        {
                            service_count[0]++;
                        }
                    }
                }
                break;
            }
            else if(desc.tag == DT_PRIVATE_DATA_SPECIFIER)
            {
                /* We no need to process this descriptor, whereas we need to look for next project specific descriptors */
                /* DT_PRIVATE_DATA_SPECIFIER states that next descriptors will be start of private descriptors */
                bits_processed = desc.end_of_descriptor;
                while(bits_processed < ts_head.end_of_ts_descriptor)
                {
                    ExtractDescriptorHeader(section, &bits_processed, &prv_desc);
                    /* Check for Sub Bouquet List in Private Data Specifier */
                    if(prv_desc.tag == (UBYTE)DT_PRIVATE_SUB_BOUQUET_LIST)
                    {
                        status = OK;
                        sub_bouquet_id = RetrieveShortFromSection(section, &bits_processed);
                        CORE_DBG((CORE_SEVERITY_NONE,
                                            INS_FILE_LINE,
                                            "BatNitCountNumServices",
                                            "si sub_bouquet_id = 0x%x, DEFAULT_SUB_BOUQUET_ID: 0x%x, app sub bouquet id 0x%x", sub_bouquet_id,DEFAULT_SUB_BOUQUET_ID,core_config_params.sub_bouquet_id));

                        if ((DEFAULT_SUB_BOUQUET_ID == sub_bouquet_id) || (sub_bouquet_id == core_config_params.sub_bouquet_id))
                        {
                            while(bits_processed < prv_desc.end_of_descriptor)
                            {
                                if(service_type == ST_ALL_TYPES)
                                {
                                    service_count[0]++;
                                    bits_processed += (BITS_SERVICE_ID + BITS_SERVICE_TYPE);
                                }
                                else
                                {
                                    bits_processed += BITS_SERVICE_ID;
                                    /* If the service type is application specific, get the service type from the section*/
                                    if(service_type == RetrieveByteFromSection(section, &bits_processed))
                                    {
                                        service_count[0]++;
                                    }
                                }
                                bits_processed += (BITS_SERVICE_KEY + BITS_LOGICAL_CH_NO + BITS_ORDER_NUMBER + BITS_RESERVED_4);
                            }
                        }
                    }
                    /* if there is no DT_PRIVATE_SUB_BOUQUET_LIST in DT_PRIVATE_DATA_SPECIFIER, move to end_of_descriptor */
                    bits_processed = prv_desc.end_of_descriptor;
                }
            }
            /* if there is no DT_PRIVATE_DATA_SPECIFIER, move to end_of_descriptor */
            bits_processed = desc.end_of_descriptor;
        }
        bits_processed = ts_head.end_of_ts_descriptor;
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : BatNitServiceRef
 *  Description   : Return the service reference of the service_number'th service
 *                : in the BAT/NIT table using  the service descriptor table.
 *                : If the private descriptor table DT_SERVICE_ORDER_LIST is present then
 *                : use this instead of the DVB's DT_SERVICE_LIST descriptor table.
 *                : In either case the first service is numbered ZERO.
 *
 *  Parameters    : section - Area to put the table
 *                : service_number - the n'th service required
 *                : service_type - ST_ALL_TYPES if all types to be searched for
 *                : service_ref - returned once service found
 *                : service_count - When the DVB service list descriptor is used this
 *                : is the offset used in counting the n'th service, it starts at
 *                : zero for the first section and is maintained by the calling function.
 *                : (Not relevent if using DT_SERVICE_ORDER_LIST)
 *  Changes       :
 *  Returns       : ERR_NO_DESCRIPTOR or OK
 *
 ******************************************************************************/
STATUS BatNitServiceRef(UBYTE *section, USHORT service_number, UBYTE service_type, SERVICE_REF *service_ref, USHORT *service_count)
{
  STATUS status = ERR_NO_DESCRIPTOR;
  STATUS type_status;
  BOOLEAN ok_order_desc = FALSE; /* Set to true if the service_order descriptor table is present */
  USHORT bits_processed = 0;
  USHORT bits_at_ts_head;  /* no. bits_processed once ts_header has been reached */
  DESCRIPTOR_HEAD desc;
  DESCRIPTOR_HEAD prv_desc;
  BAT_NIT_HEADER b_n_head;
  TRANSPORT_HEADER ts_head;
  USHORT service_id = 0;
  UBYTE local_service_type;
  USHORT general_order;
  USHORT order_by_type;
  USHORT sub_bouquet_id = 0;
  ExtractBatNitHeader(section, &bits_processed, &b_n_head);
  bits_processed = b_n_head.end_of_network_info;
  bits_processed += (BITS_RESERVED_4 + BITS_RESERVED_4 + BITS_RESERVED_8);

  bits_at_ts_head = bits_processed;  /* code returns to this point in the table for another parse */

  /* Loop through the transport_stream_loop looking for a service_order_descriptor table */
  while((bits_processed < b_n_head.end_of_section) && (ok_order_desc != TRUE))
  {
    ExtractTransportStreamHeader(section, &bits_processed, &ts_head);

    while((bits_processed < ts_head.end_of_ts_descriptor) && (ok_order_desc != TRUE))
    {
      ExtractDescriptorHeader(section, &bits_processed, &desc);

      if(desc.tag == DT_SERVICE_ORDER_LIST)
      {
        ok_order_desc = TRUE;
      }
      bits_processed = desc.end_of_descriptor;
    }
    bits_processed = ts_head.end_of_ts_descriptor;
  }

  bits_processed = bits_at_ts_head; /* prepare bits_processed for another parse of transport_stream_loop */
  while((bits_processed < b_n_head.end_of_section) && (status != OK))
  {
    ExtractTransportStreamHeader(section, &bits_processed, &ts_head);

    while((bits_processed < ts_head.end_of_ts_descriptor) && (status != OK))
    {
      ExtractDescriptorHeader(section, &bits_processed, &desc);
      if((ok_order_desc != TRUE) && ((desc.tag == (UBYTE)DT_SERVICE_LIST) && (desc.length > 0)))
      /* No service_order_descriptor table. Use order of entries in service_list_descriptor table */
      {
        status = ERR_NOT_AVAILABLE;
        while(bits_processed < desc.end_of_descriptor)
        {
          service_id = RetrieveShortFromSection(section, &bits_processed);
          local_service_type = RetrieveByteFromSection(section, &bits_processed);

          if((service_type == ST_ALL_TYPES) || (service_type == local_service_type))
          {
            if(service_count[0] == service_number)
            {
              status = OK;
              break;
            }
            service_count[0]++;
          }
        }
      }

      /* Use the service_order_descriptor table */
      else if((ok_order_desc == TRUE) && (desc.tag == (UBYTE)DT_SERVICE_ORDER_LIST))
      {
        status = ERR_NOT_AVAILABLE;

        while(bits_processed < desc.end_of_descriptor)
        {
          service_id = RetrieveShortFromSection(section, &bits_processed);
          general_order = RetrieveThreeNibblesFromSection(section, &bits_processed);
          order_by_type = RetrieveThreeNibblesFromSection(section, &bits_processed);

          if((service_type == ST_ALL_TYPES)) /* type is irrelevant */
          {
            if(general_order == service_number)
            {
              status = OK;
              break;
            }
          }
          else  /* a matching type is required */
          {
            if(order_by_type == service_number)
            {
              service_ref->transport_stream_id = ts_head.transport_stream_id;
              service_ref->original_network_id = ts_head.original_network_id;
              service_ref->service_id =  service_id;

              type_status = BatNitServiceType(section, service_ref, &local_service_type);
              if((type_status == OK) && (local_service_type == service_type) )
              {
                status = OK;
                break;
              }
            }
          }
        }
      }

      else if(desc.tag == DT_PRIVATE_DATA_SPECIFIER)
      {
          status = ERR_NOT_AVAILABLE;
          /* We no need to process this descriptor, whereas we need to look for next project specific descriptors */
          /* DT_PRIVATE_DATA_SPECIFIER states that next descriptors will be start of private descriptors */
          bits_processed = desc.end_of_descriptor;
          while((bits_processed < ts_head.end_of_ts_descriptor) && (status == ERR_NOT_AVAILABLE))
          {
            ExtractDescriptorHeader(section, &bits_processed, &prv_desc);
            /* Check for Sub Bouquet List in Private Data Specifier */
            if ( prv_desc.tag == (UBYTE)DT_PRIVATE_SUB_BOUQUET_LIST )
            {
              sub_bouquet_id = RetrieveShortFromSection(section, &bits_processed);
              CORE_DBG((CORE_SEVERITY_NONE,
                                  INS_FILE_LINE,
                                   "BatNitServiceRef",
                                   "si sub_bouquet_id = 0x%x, app sub bouquet id 0x%x", sub_bouquet_id,core_config_params.sub_bouquet_id));

              if ((DEFAULT_SUB_BOUQUET_ID == sub_bouquet_id) || (sub_bouquet_id == core_config_params.sub_bouquet_id))
              {
                 while((bits_processed < prv_desc.end_of_descriptor) && (status != OK))
                 {
                   service_id = RetrieveShortFromSection(section, &bits_processed);
                   local_service_type = RetrieveByteFromSection(section, &bits_processed);
                   if((service_type == ST_ALL_TYPES) || (service_type == local_service_type))
                   {
                       if(service_count[0] == service_number)
                       {
                         status = OK;
                       }
                       else
                       {
                         service_count[0]++;
                       }
                   }
                   bits_processed += (BITS_SERVICE_KEY + BITS_LOGICAL_CH_NO + BITS_ORDER_NUMBER + BITS_RESERVED_4);
                 }
               }
            }
            /* if there is no DT_PRIVATE_SUB_BOUQUET_LIST in DT_PRIVATE_DATA_SPECIFIER, move to end_of_descriptor */
            bits_processed = prv_desc.end_of_descriptor;
          }
      }
      /* if there is no DT_PRIVATE_DATA_SPECIFIER, move to end_of_descriptor */
      bits_processed = desc.end_of_descriptor;
    }
    bits_processed = ts_head.end_of_ts_descriptor;
  }

  if(status == OK)
  {
    service_ref->transport_stream_id = ts_head.transport_stream_id;
    service_ref->original_network_id = ts_head.original_network_id;
    service_ref->service_id =  service_id;
  }

  return(status);
}

/*******************************************************************************
 *
 *  Function Name : BatNitServiceType
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS BatNitServiceType(UBYTE *section, SERVICE_REF *service_ref, UBYTE *service_type)
{
    STATUS status = ERR_NO_TRANSPORT_STREAM;
    USHORT bits_processed = 0;
    DESCRIPTOR_HEAD desc;
    DESCRIPTOR_HEAD prv_desc;
    BAT_NIT_HEADER b_n_head;
    TRANSPORT_HEADER ts_head;
    USHORT service_id;
    USHORT sub_bouquet_id = 0;
    ExtractBatNitHeader(section, &bits_processed, &b_n_head);
    bits_processed = b_n_head.end_of_network_info;
    bits_processed += (4 + 12);

    while((bits_processed < b_n_head.end_of_section) && (status != OK))
    {
      ExtractTransportStreamHeader(section, &bits_processed, &ts_head);
      if((ts_head.transport_stream_id == service_ref->transport_stream_id) &&
         (ts_head.original_network_id == service_ref->original_network_id))
      {
        status = ERR_NO_DESCRIPTOR;
        while((bits_processed < ts_head.end_of_ts_descriptor) && (status != OK))
        {
            ExtractDescriptorHeader(section, &bits_processed, &desc);
            if((desc.tag == (UBYTE)DT_SERVICE_LIST) && (desc.length>0))
            {
                status = ERR_NOT_AVAILABLE;

                while((bits_processed < desc.end_of_descriptor) && (status != OK))
                {
                    service_id = RetrieveShortFromSection(section, &bits_processed);
                    if(service_id == service_ref->service_id)
                    {
                        service_type[0] = RetrieveByteFromSection(section, &bits_processed);
                        status = OK;
                        break;
                    }
                    else
                    {
                        bits_processed += BITS_SERVICE_TYPE;
                    }
                }
            }
            else if(desc.tag == DT_PRIVATE_DATA_SPECIFIER)
            {
                status = ERR_NOT_AVAILABLE;
                /* We no need to process this descriptor, whereas we need to look for next project specific descriptors */
                /* DT_PRIVATE_DATA_SPECIFIER states that next descriptors will be start of private descriptors */
                bits_processed = desc.end_of_descriptor;
                   while((bits_processed < ts_head.end_of_ts_descriptor) && (status == ERR_NOT_AVAILABLE))
                   {
                       ExtractDescriptorHeader(section, &bits_processed, &prv_desc);
                       /* Check for Sub Bouquet List in Private Data Specifier */
                       if ( prv_desc.tag == (UBYTE)DT_PRIVATE_SUB_BOUQUET_LIST )
                       {
                           sub_bouquet_id = RetrieveShortFromSection(section, &bits_processed);
                           CORE_DBG((CORE_SEVERITY_NONE,
                                             INS_FILE_LINE,
                                             "BatNitServiceType",
                                              "si sub_bouquet_id = 0x%x, app sub bouquet id 0x%x", sub_bouquet_id,core_config_params.sub_bouquet_id));

                           if ((DEFAULT_SUB_BOUQUET_ID == sub_bouquet_id) || (sub_bouquet_id == core_config_params.sub_bouquet_id))
                           {
                              while((bits_processed < prv_desc.end_of_descriptor) && (status != OK))
                              {
                                  service_id = RetrieveShortFromSection(section, &bits_processed);
                                  if(service_id == service_ref->service_id)
                                  {
                                      service_type[0] = RetrieveByteFromSection(section, &bits_processed);
                                      status = OK;
                                  }
                                  else
                                  {
                                      bits_processed += BITS_SERVICE_TYPE;
                                  }
                                  bits_processed += (BITS_SERVICE_KEY + BITS_LOGICAL_CH_NO + BITS_ORDER_NUMBER + BITS_RESERVED_4);
                              }
                          }
                    }
                    /* if there is no DT_PRIVATE_SUB_BOUQUET_LIST in DT_PRIVATE_DATA_SPECIFIER, move to end_of_descriptor */
                    bits_processed = prv_desc.end_of_descriptor;
                }
            }
            /* if there is no DT_PRIVATE_DATA_SPECIFIER, move to end_of_descriptor */
            bits_processed = desc.end_of_descriptor;
        }
    }
    else
    {
      bits_processed = ts_head.end_of_ts_descriptor;
    }
  }
  return(status);
}

/*******************************************************************************
 *
 *  Function Name : NumberOfTransportReferences
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS NumberOfTransportReferences(USHORT *transport_count, TABLE_TYPE table)
{
    STATUS status = NOT_OK;
    DB_ACCESS_CONTROL access;
    UBYTE *section = NULL;
    UBYTE table_id = 0;
    TID_EXTENSIONS tid_extensions = { 0, 0, 0, EXTENSIONS_NONE };

    transport_count[0] = 0;

    /* Both NIT and BAT are common, no xconnection used */
    status = InitTableAccess(&access, &section, table, 0, XCONNECTION_INVALID);

    if(status == OK)
    {
        do
        {   /* ulive00755279 */
            table_id = GetTableIdOfSubTable(access.sub_table);
            status = LocateFirstSection(&access, &section);

            if ( ( table_id == NIT_ACTUAL_TABLE_ID ) ||
                 ( table_id == BAT_TID ) )
            {
                while ( status == OK )
                {
                  status = CountNumberOfTransportRefs(section, transport_count);
                  status = LocateNextSection(&access, &section);
                }
            }

        } while ( ( status != OK ) && ( LocateNextSubTable(&access, &tid_extensions )  == OK ) );

        if (status == DB_SECTION_UNAVAILABLE)
        {
            status = OK;
        }

        CloseTable(&access);
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : CountNumberOfTransportRefs
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS CountNumberOfTransportRefs(UBYTE *section, USHORT *transport_count)
{
  USHORT bits_processed = 0,transport_loop_length;
  BAT_NIT_HEADER b_n_head;
  USHORT transport_descriptors_length;

  ExtractBatNitHeader(section, &bits_processed, &b_n_head);
  bits_processed = b_n_head.end_of_network_info;
  bits_processed += BITS_RESERVED_4;
  transport_loop_length = RetrieveThreeNibblesFromSection(section, &bits_processed);
  transport_loop_length = ((transport_loop_length * BITS_IN_BYTE) + bits_processed);

  while(bits_processed < transport_loop_length)
  {
    bits_processed += (BITS_TS_ID + BITS_ON_ID + BITS_RESERVED_4);
    transport_descriptors_length = RetrieveThreeNibblesFromSection(section, &bits_processed);
    bits_processed +=  (transport_descriptors_length * BITS_IN_BYTE);
    transport_count[0] ++;
  }
  return(OK);
}

/*******************************************************************************
 *
 *  Function Name : GetTransportReference
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS GetTransportReference(USHORT transport_number, TRANSPORT_REF *transport_ref, TABLE_TYPE table)
{
    STATUS status = NOT_OK;
    DB_ACCESS_CONTROL access;
    UBYTE *section = NULL;
    USHORT transport_count = 0;
    TID_EXTENSIONS tid_extensions = { 0, 0, 0, EXTENSIONS_NONE };

    transport_ref->valid = FALSE;

    /* Both BAT and NIT are common, xconnection not used */
    status = InitTableAccess(&access, &section, table, 0, XCONNECTION_INVALID);

    if ( status == OK )
    {   /* ulive00755279 */
        while ( status == OK )
        {
            status = ProcessGetTransportRefs(transport_number, transport_ref, section, &transport_count);
            if(status == OK)
            {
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
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessGetTransportRefs
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ProcessGetTransportRefs(USHORT transport_number, TRANSPORT_REF *transport_ref, UBYTE *section, USHORT *transport_count)
{
  STATUS status = ERR_NOT_AVAILABLE;
  USHORT bits_processed = 0,transport_loop_length;
  BAT_NIT_HEADER b_n_head;
  USHORT transport_descriptors_length;

  ExtractBatNitHeader(section, &bits_processed, &b_n_head);
  bits_processed = b_n_head.end_of_network_info;
  bits_processed += BITS_RESERVED_4;
  transport_loop_length = RetrieveThreeNibblesFromSection(section, &bits_processed);
  transport_loop_length = ((transport_loop_length * BITS_IN_BYTE) + bits_processed);

  while(bits_processed < transport_loop_length)
  {
    if(transport_count[0] == transport_number)
    {
      transport_ref->transport_stream_id = RetrieveShortFromSection(section, &bits_processed);
      transport_ref->original_network_id = RetrieveShortFromSection(section, &bits_processed);
      transport_ref->valid = TRUE;
      status = OK;
      break;
    }
    else
    {
      bits_processed += (BITS_TS_ID + BITS_ON_ID + BITS_RESERVED_4);
      transport_descriptors_length = RetrieveThreeNibblesFromSection(section, &bits_processed);
      bits_processed +=  (transport_descriptors_length * BITS_IN_BYTE);
      transport_count[0] ++;
    }
  }
  return(status);
}

/*******************************************************************************
 *
 *  Function Name : ValidTransportRef
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ValidTransportRef(TRANSPORT_REF *transport_ref, TABLE_TYPE table)
{
    STATUS status = NOT_OK;
    DB_ACCESS_CONTROL access;
    UBYTE *section = NULL;
    TID_EXTENSIONS tid_extensions = { 0, 0, 0, EXTENSIONS_NONE };

    transport_ref->valid = FALSE;

    /* This is extracted from NIT or BAT, and they are global. Xconnection not necessary */
    status = InitTableAccess(&access, &section, table, 0, XCONNECTION_INVALID);

    if(status == OK)
    {   /* ulive00755279 */
        while(status == OK)
        {
            status = ProcessValidTransportRef(transport_ref, section);

            if(transport_ref->valid == TRUE)
            {
                status = OK;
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

        if ( status == DB_SECTION_UNAVAILABLE )
        {
            status = OK;
        }

        CloseTable(&access);
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessValidTransportRef
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ProcessValidTransportRef(TRANSPORT_REF *transport_ref, UBYTE *section)
{
  STATUS status;
  USHORT bits_processed = 0,transport_loop_length, transport_stream_id;
  USHORT trasnport_descriptors_length, original_network_id;
  BAT_NIT_HEADER b_n_head;

  ExtractBatNitHeader(section, &bits_processed, &b_n_head);
  bits_processed = b_n_head.end_of_network_info;
  bits_processed += BITS_RESERVED_4;
  transport_loop_length = RetrieveThreeNibblesFromSection(section, &bits_processed);
  transport_loop_length = ((transport_loop_length * BITS_IN_BYTE) + bits_processed);
  status = OK;

  while((bits_processed < transport_loop_length) && (transport_ref->valid != TRUE))
  {
    transport_stream_id = RetrieveShortFromSection(section, &bits_processed);
    original_network_id = RetrieveShortFromSection(section, &bits_processed);

    if((transport_stream_id == transport_ref->transport_stream_id) && (original_network_id == transport_ref->original_network_id))
    {
      transport_ref->valid = TRUE;
    }
    else
    {
      bits_processed += BITS_RESERVED_4;
      trasnport_descriptors_length = RetrieveThreeNibblesFromSection(section, &bits_processed);
      bits_processed += (trasnport_descriptors_length * BITS_IN_BYTE);
    }
  }
  return(status);
}

/*******************************************************************************
 *
 *  Function Name : BatNitServiceRefToPseudoCh
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS BatNitServiceRefToPseudoCh(UBYTE *section, SERVICE_REF *service_ref, USHORT *ch_no)
{
    STATUS status = ERR_NO_TRANSPORT_STREAM;
    USHORT bits_processed = 0;
    DESCRIPTOR_HEAD desc;
    DESCRIPTOR_HEAD prv_desc;
    BAT_NIT_HEADER b_n_head;
    TRANSPORT_HEADER ts_head;
    USHORT service_id;
    USHORT logical_channel_number;
    USHORT sub_bouquet_id = 0;
    ExtractBatNitHeader(section, &bits_processed, &b_n_head);
    bits_processed = b_n_head.end_of_network_info;
    bits_processed += (BITS_RESERVED_4 + BITS_RESERVED_4 + BITS_RESERVED_8);

    while((bits_processed < b_n_head.end_of_section) && (status != OK))
    {
        ExtractTransportStreamHeader(section, &bits_processed, &ts_head);

        if((ts_head.transport_stream_id == service_ref->transport_stream_id)
            && ( ts_head.original_network_id == service_ref->original_network_id))
        {
            status = ERR_NO_DESCRIPTOR;

            while((bits_processed < ts_head.end_of_ts_descriptor) && (status != OK))
            {
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if(desc.tag == DT_LOGICAL_CHANNEL)
                {
                    status = ERR_NOT_AVAILABLE;

                    while((bits_processed < desc.end_of_descriptor) && (status != OK))
                    {
                        service_id = RetrieveShortFromSection(section, &bits_processed);
                        if(service_id == service_ref->service_id)
                        {
                            logical_channel_number = RetrieveShortFromSection(section, &bits_processed);
                            ch_no[0] = (logical_channel_number & LOGICAL_CH_NUMBER_LENGTH_IN_BITS);
#ifdef ENABLE_ROSA_SI_SUPPORT
                            if(logical_channel_number & LOGICAL_CHANNEL_NUMBER_1K_MASK)
                             {
                                ch_no[0]+=LOGICAL_CHANNEL_NUMBER_OFFSET;
                             }
#endif
                             status = OK;
                            break;
                        }
                        else
                        {
                            bits_processed += BITS_LOGICAL_CH_NO;
                        }
                    }
                }

                else if(desc.tag == DT_PRIVATE_DATA_SPECIFIER)
                {
                    status = ERR_NOT_AVAILABLE;
                    /* We no need to process this descriptor, whereas we need to look for next project specific descriptors */
                    /* DT_PRIVATE_DATA_SPECIFIER states that next descriptors will be start of private descriptors */
                    bits_processed = desc.end_of_descriptor;
                    while((bits_processed < ts_head.end_of_ts_descriptor) && (status == ERR_NOT_AVAILABLE))
                    {
                        ExtractDescriptorHeader(section, &bits_processed, &prv_desc);
                        /* Check for Sub Bouquet List in Private Data Specifier */
                        if(prv_desc.tag == DT_PRIVATE_SUB_BOUQUET_LIST)
                        {
                            sub_bouquet_id = RetrieveShortFromSection(section, &bits_processed);
                            CORE_DBG((CORE_SEVERITY_NONE,
                                               INS_FILE_LINE,
                                               "BatNitServiceRefToPseudoCh",
                                               "si sub_bouquet_id = 0x%x, app sub bouquet id 0x%x", sub_bouquet_id,core_config_params.sub_bouquet_id));

                            if ((DEFAULT_SUB_BOUQUET_ID == sub_bouquet_id) || (sub_bouquet_id == core_config_params.sub_bouquet_id))
                            {
                                while((bits_processed < prv_desc.end_of_descriptor) && (status != OK))
                                {
                                    service_id = RetrieveShortFromSection(section, &bits_processed);
                                    if(service_id == service_ref->service_id)
                                    {
                                        bits_processed += (BITS_SERVICE_TYPE + BITS_SERVICE_KEY);
                                        ch_no[0] = RetrieveShortFromSection(section, &bits_processed);
                                        status = OK;
                                    }
                                    else
                                    {
                                        bits_processed += (BITS_SERVICE_TYPE + BITS_SERVICE_KEY +
                                        BITS_LOGICAL_CH_NO + BITS_ORDER_NUMBER + BITS_RESERVED_4);
                                    }
                                }
                            }
                        }
                        /* if there is no DT_PRIVATE_SUB_BOUQUET_LIST in DT_PRIVATE_DATA_SPECIFIER, move to end_of_descriptor */
                        bits_processed = prv_desc.end_of_descriptor;
                    }
                }
                /* if there is no DT_PRIVATE_DATA_SPECIFIER, move to end_of_descriptor */
                bits_processed = desc.end_of_descriptor;
            }
        }
        else
        {
            bits_processed = ts_head.end_of_ts_descriptor;
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : BatNitPseudoChToServiceRef
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS BatNitPseudoChToServiceRef(UBYTE *section, USHORT ch_no, SERVICE_REF *service)
{
  STATUS status = ERR_NO_TRANSPORT_STREAM;
  USHORT bits_processed = 0;
  DESCRIPTOR_HEAD desc;
  DESCRIPTOR_HEAD prv_desc;
  BAT_NIT_HEADER b_n_head;
  TRANSPORT_HEADER ts_head;
  USHORT service_id;
  USHORT logical_channel_number;
  USHORT logical_number;
  USHORT sub_bouquet_id = 0;

  ExtractBatNitHeader(section, &bits_processed, &b_n_head);
  bits_processed = b_n_head.end_of_network_info;
  bits_processed += (BITS_RESERVED_4 + BITS_RESERVED_4 + BITS_RESERVED_8);

  while((bits_processed < b_n_head.end_of_section) && (status != OK))
  {
    ExtractTransportStreamHeader(section, &bits_processed, &ts_head);

    status = ERR_NO_DESCRIPTOR;

    while((bits_processed < ts_head.end_of_ts_descriptor) && (status != OK))
    {
      ExtractDescriptorHeader(section, &bits_processed, &desc);
      if(desc.tag == DT_LOGICAL_CHANNEL)
      {
        status = ERR_NOT_AVAILABLE;

        while((bits_processed < desc.end_of_descriptor) && (status != OK))
        {
          service_id = RetrieveShortFromSection(section, &bits_processed);
          logical_number = RetrieveShortFromSection(section, &bits_processed);
          logical_channel_number = (logical_number & LOGICAL_CH_NUMBER_LENGTH_IN_BITS);
#ifdef ENABLE_ROSA_SI_SUPPORT
          if(logical_number & LOGICAL_CHANNEL_NUMBER_1K_MASK)
          {
              logical_channel_number+=LOGICAL_CHANNEL_NUMBER_OFFSET;
          }
#endif
          if(logical_channel_number == ch_no)
          {
            service->transport_stream_id = ts_head.transport_stream_id;
            service->original_network_id = ts_head.original_network_id;
            service->service_id = service_id;
            status = OK;
            break;
          }
        }
      }
      else if(desc.tag == DT_PRIVATE_DATA_SPECIFIER)
      {
          status = ERR_NOT_AVAILABLE;
          /* We no need to process this descriptor, whereas we need to look for next project specific descriptors */
          /* DT_PRIVATE_DATA_SPECIFIER states that next descriptors will be start of private descriptors */
          bits_processed = desc.end_of_descriptor;
          while((bits_processed < ts_head.end_of_ts_descriptor) && (status == ERR_NOT_AVAILABLE))
          {
                ExtractDescriptorHeader(section, &bits_processed, &prv_desc);
                /* Check for Sub Bouquet List in Private Data Specifier */
                if(prv_desc.tag == DT_PRIVATE_SUB_BOUQUET_LIST)
                {
                    sub_bouquet_id = RetrieveShortFromSection(section, &bits_processed);
                    CORE_DBG((CORE_SEVERITY_NONE,
                                       INS_FILE_LINE,
                                       "BatNitPseudoChToServiceRef",
                                       "si sub_bouquet_id = 0x%x, app sub bouquet id 0x%x", sub_bouquet_id,core_config_params.sub_bouquet_id));

                    if ((DEFAULT_SUB_BOUQUET_ID == sub_bouquet_id) || (sub_bouquet_id == core_config_params.sub_bouquet_id))
                    {
                        while((bits_processed < prv_desc.end_of_descriptor)&& (status != OK))
                        {
                            service_id = RetrieveShortFromSection(section, &bits_processed);
                            bits_processed += (BITS_SERVICE_TYPE + BITS_SERVICE_KEY);
                            logical_channel_number = RetrieveShortFromSection(section, &bits_processed);
                            bits_processed += (BITS_ORDER_NUMBER + BITS_RESERVED_4);
                            if(logical_channel_number == ch_no)
                            {
                                service->transport_stream_id = ts_head.transport_stream_id;
                                service->original_network_id = ts_head.original_network_id;
                                service->service_id = service_id;
                                status = OK;
                            }
                        }
                    }
                }
                /* if there is no DT_PRIVATE_SUB_BOUQUET_LIST in DT_PRIVATE_DATA_SPECIFIER, move to end_of_descriptor */
                bits_processed = prv_desc.end_of_descriptor;
            }
        }
        bits_processed = desc.end_of_descriptor;
    }
  }

  return(status);
}


/****************************************************************************
 *
 *  Function Name : ProcessBATNITLinkageDescriptor
 *  Description   : This function parses the linkage descriptor, if one is present,
 *                  in the supplied BAT&NIT section and then and returns the contained service
 *                  along with any private data present.
 *
 *  Arguments In  : section - BATT section
 *                  linkage_type - linkage type to look for
 *                  private_data_buffer - buffer to receive any private data
 *                  private_data_len - length of buffer
 *
 *  Modifies      : linkage_service - service specified in linkage descriptor
 *                  private_data_buffer - updated with any private data found
 *                  private_data_len - updated with actual number of bytes found
 *
 *  Returns       : OK if linkage descriptor was found else ERROR
 *
 ******************************************************************************/

STATUS ProcessBATNITLinkageDescriptor(UBYTE        *section,
                                   UBYTE        linkage_type,
                                   UBYTE        *private_data_buffer,
                                   USHORT       *private_data_len,
                                   SERVICE_REF  *linkage_service)

{
    STATUS status = ERROR;
    USHORT bits_processed = 0;
    DESCRIPTOR_HEAD desc;
    BAT_NIT_HEADER b_n_head;
    USHORT bytes_found = 0;


    /* skip header */
    ExtractBatNitHeader(section, &bits_processed, &b_n_head);

    /* now look for a linkage descriptor in the 1st descriptor loop */
    while (bits_processed < b_n_head.end_of_network_info)
    {
        ExtractDescriptorHeader(section, &bits_processed, &desc);
        if(desc.tag == (UBYTE)DT_LINKAGE)
        {
            linkage_service->transport_stream_id = RetrieveShortFromSection(section, &bits_processed);
            linkage_service->original_network_id = RetrieveShortFromSection(section, &bits_processed);
            linkage_service->service_id = RetrieveShortFromSection(section, &bits_processed);

            /* is it the correct linkage type ? */
            if (RetrieveByteFromSection(section, &bits_processed) == linkage_type)
            {
                /* look for private data? */
                if (private_data_buffer != NULL)
                {
                    /* loop until we either reach the end of the descriptor or
                     * we have read the specified number of bytes.
                     */
                    while (bits_processed < desc.end_of_descriptor &&
                           bytes_found < *private_data_len)
                    {
                        private_data_buffer[bytes_found] = RetrieveByteFromSection(section, &bits_processed);
                        bytes_found++;
                    }

                    /* update with actual bytes found */
                    *private_data_len = bytes_found;
                }

                status = OK;
                break;
            } /* end if correct linkage type */

        }  /* end if linkage descriptor */

        bits_processed = desc.end_of_descriptor;

    } /* end while not end of 1st descriptor loop */

    return (status);

}

/*******************************************************************************
 *
 *  Function Name : ProcessValidServiceRef
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ProcessValidServiceRef(UBYTE *section, SERVICE_REF *service_reference)
{
    STATUS status = ERR_NO_TRANSPORT_STREAM;
    USHORT bits_processed = 0;
    DESCRIPTOR_HEAD desc;
    DESCRIPTOR_HEAD prv_desc;
    BAT_NIT_HEADER b_n_head;
    TRANSPORT_HEADER ts_head;
    USHORT service_id;
    USHORT sub_bouquet_id = 0;
    ExtractBatNitHeader(section, &bits_processed, &b_n_head);
    bits_processed = b_n_head.end_of_network_info;
    bits_processed += (4 + 12);
    while ((bits_processed < b_n_head.end_of_section) && (status != OK))
    {
        ExtractTransportStreamHeader(section, &bits_processed, &ts_head);

        if ((ts_head.transport_stream_id == service_reference->transport_stream_id)
            && ( ts_head.original_network_id == service_reference->original_network_id))
        {
            status = ERR_NO_DESCRIPTOR;
            while ((bits_processed < ts_head.end_of_ts_descriptor) && (status != OK))
            {
                ExtractDescriptorHeader(section, &bits_processed, &desc);
                if ((desc.tag == (UBYTE)DT_SERVICE_LIST) && (desc.length > 0))
                {
                    status = ERR_NOT_AVAILABLE;
                    while ((bits_processed < desc.end_of_descriptor) && (status != OK))
                    {
                        service_id = RetrieveShortFromSection(section, &bits_processed);
                        if (service_id == service_reference->service_id)
                        {
                            RetrieveByteFromSection(section, &bits_processed);
                            status = OK;
                            break;
                        }
                        else
                        {
                            bits_processed += BITS_SERVICE_TYPE;
                        }
                    }
                }
                else if(desc.tag == DT_PRIVATE_DATA_SPECIFIER)
                {
                    status = ERR_NOT_AVAILABLE;
                    /* We no need to process this descriptor, whereas we need to look for next project specific descriptors */
                    /* DT_PRIVATE_DATA_SPECIFIER states that next descriptors will be start of private descriptors */
                    bits_processed = desc.end_of_descriptor;
                    while((bits_processed < ts_head.end_of_ts_descriptor) && (status == ERR_NOT_AVAILABLE))
                    {
                        ExtractDescriptorHeader(section, &bits_processed, &prv_desc);
                        /* Check for Sub Bouquet List in Private Data Specifier */
                        if (prv_desc.tag == (UBYTE)DT_PRIVATE_SUB_BOUQUET_LIST)
                        {
                            sub_bouquet_id = RetrieveShortFromSection(section, &bits_processed);
                            CORE_DBG((CORE_SEVERITY_NONE,
                                                INS_FILE_LINE,
                                                "ProcessValidServiceRef",
                                                "si sub_bouquet_id = 0x%x, app sub bouquet id 0x%x", sub_bouquet_id,core_config_params.sub_bouquet_id));

                            if ((DEFAULT_SUB_BOUQUET_ID == sub_bouquet_id) || (sub_bouquet_id == core_config_params.sub_bouquet_id))
                            {
                                while((bits_processed < prv_desc.end_of_descriptor) && (status != OK))
                                {
                                    service_id = RetrieveShortFromSection(section, &bits_processed);
                                    bits_processed += (BITS_SERVICE_TYPE + BITS_SERVICE_KEY + BITS_LOGICAL_CH_NO + BITS_ORDER_NUMBER + BITS_RESERVED_4);
                                    if (service_id == service_reference->service_id)
                                    {
                                        status = OK;
                                    }
                                }
                            }
                        }
                        /* if there is no DT_PRIVATE_SUB_BOUQUET_LIST in DT_PRIVATE_DATA_SPECIFIER, move to end_of_descriptor */
                        bits_processed = prv_desc.end_of_descriptor;
                    }
                }
                /* if there is no DT_PRIVATE_SUB_BOUQUET_LIST in DT_PRIVATE_DATA_SPECIFIER, move to end_of_descriptor */
                bits_processed = desc.end_of_descriptor;
            }
        }
        else
        {
            bits_processed = ts_head.end_of_ts_descriptor;
        }
    }
    return (status);
}

/**************************************************************************************************************************
 *
 *  Function Name : ProcessSsuLinkageDescriptor
 *  Description   : The first byte of the descriptor is given as input.
                    This function checks if the the desc is of the correct
                    LINKAGE_TYPE and if it matches the OUI and Hardware details
 *
 *  Parameters    : (IN)    section -               pointer to section where the descriptor begins
                    (IN/OUT)bits_processed -        number of bits processed in the section
                    (IN)    oui -                   Organization Unique Identifier to be matched
                    (IN)    stb_bca -               Hardware details of STB to be matched
                    (OUT)   linkage_service -       the TS details found in the descriptor
                    (OUT)   zero_selector_link -    Will be TRUE is there were no
                                                    Hardware details in the descriptor after matchng the LINKAGE_TYPE and OUI
 *  Changes       : bits_processed, linkage_service, zero_selector_link
 *  Returns       : OK if descriptor found, else ERR_NO_DESCRIPTOR
 *
 ***************************************************************************************************************************/
STATUS ProcessSsuLinkageDescriptor (UBYTE *section, USHORT *bits_processed, ULONG oui, RX_TYPE stb_bca,
                                    SERVICE_REF  *linkage_service, BOOLEAN* zero_selector_link, RX_STB_INFO* ssu_stb_info)
{
    STATUS status = ERROR;
    DESCRIPTOR_HEAD desc;
    UBYTE ird_list_index = 0;
    UBYTE selector_length = 0;
    /*
     This will be the descriptor structure after the LINKAGE_TYPE.
     System_software_update_link_structure
     {
        OUI_data_length;            (variable [0x04 or 0x10])
        for (I=0; I < N; I++)
        {
          OUI;                      (0x000DF9)
          selector_length;          (variable [0x00 or 0x0C])
          for (j=0; j < N; j++)
          {
            selector_byte;          (optional NDS_software_update_target_data)
          }
        }
        for (I=0; I < N; I++)
        {
          private_data_byte;        (Empty)
        }
    }

    ***********************************************************************

    This will be the Syntax for NDS_software_update_target_data()

    NDS_software_update_target_data
    {
        manufacturer_id     8 bit/uimsbf    0xFF targets all STB vendors
        model_type          8 bit/uimsbf    0xFF targets all hw models
        hardware_type       8 bit/uimsbf    0xFF targets all hw types
        auxilliary_version  8 bit/uimsbf    0-xFF targets all aux versions
        ird_core_version    8 bit/uimsbf    0xFF targets all Core versions
        new_sw_version      16 bit/uimsbf   version of new image
        download_type       8 bit/uimsbf
        user_acceptance     8 bit/uimsbf
        switch_condition    8 bit/uimsbf
        priority            8 bit/uimsbf
        checksum            32 bit/uimsbf   CRC32 checksum of structure
    }

    */

    ExtractDescriptorHeader(section, bits_processed, &desc);

    if(desc.tag == (UBYTE)DT_LINKAGE)
    {
        linkage_service->transport_stream_id = RetrieveShortFromSection(section, bits_processed);
        linkage_service->original_network_id = RetrieveShortFromSection(section, bits_processed);
        linkage_service->service_id = RetrieveShortFromSection(section, bits_processed);

        /* Look for SSU linkage type */
        if (RetrieveByteFromSection(section, bits_processed) == LT_SYSTEM_SOFTWARE_UPDATE)
        {
            /* First byte is OUI_data_len */
            if (RetrieveByteFromSection(section, bits_processed) > 0)
            {
                /* Extract 3 bytes OUI value and compare with the configured one */
                if (RetrieveThreeBytesFromSection (section, bits_processed)== oui)
                {
                    /* If we have got any zero selector length linkage descriptor, preserve the linkage service reference to use as second priority for update.
                      * If multiple descriptors present of this sort, then the first one is considered
                      */
                    selector_length = RetrieveByteFromSection(section, bits_processed);
                    if (selector_length == 0)
                    {
                        if (*zero_selector_link == FALSE)
                        {
                            *zero_selector_link = TRUE;
                            status = OK;
                        }
                    }
                    else
                    {
                        ird_list_index = 0;
                        while (ird_list_index < selector_length)
                        {
                            ssu_stb_info->manufacturer_id = RetrieveByteFromSection(section, bits_processed);
                            ssu_stb_info->model_id = RetrieveByteFromSection(section, bits_processed);
                            ssu_stb_info->hardware_id = RetrieveByteFromSection(section, bits_processed);

                            if(((stb_bca.manufacturer_id == ssu_stb_info->manufacturer_id) || (DEFAULT_MANUFACTURER_ID == ssu_stb_info->manufacturer_id))&&
                                ((stb_bca.model_id == ssu_stb_info->model_id) || (DEFAULT_MODEL_ID == ssu_stb_info->model_id))&&
                                ((stb_bca.hardware_id == ssu_stb_info->hardware_id) || (DEFAULT_HARDWARE_ID == ssu_stb_info->hardware_id))
                               )
                            {
                                ssu_stb_info->auxiliary_type = RetrieveByteFromSection(section, bits_processed);
                                ssu_stb_info->ird_core_version = RetrieveByteFromSection(section, bits_processed);
                                ssu_stb_info->software_version = RetrieveShortFromSection(section, bits_processed);
                                ssu_stb_info->download_type = RetrieveByteFromSection(section, bits_processed);
                                ssu_stb_info->user_acceptance = RetrieveByteFromSection(section, bits_processed);
                                ssu_stb_info->switch_on_completion = RetrieveByteFromSection(section, bits_processed);
                                ssu_stb_info->priority = RetrieveByteFromSection(section, bits_processed);
                                ssu_stb_info->checksum = RetrieveByteFromSection(section, bits_processed);

                                *zero_selector_link = FALSE;
                                status = OK;
                                break;
                            }
#ifdef ENHANCED_BOOTLOADER
                            /*
                             * comparing model_id_bl2 from STB Build Configuration Area(bca)
                             * with model_id transmitted in stream for loader upgrade.
                             */
                            else if(((stb_bca.manufacturer_id == ssu_stb_info->manufacturer_id) || (DEFAULT_MANUFACTURER_ID == ssu_stb_info->manufacturer_id))&&
                                    ((stb_bca.model_id_bl2 == ssu_stb_info->model_id) || (DEFAULT_MODEL_ID == ssu_stb_info->model_id))&&
                                    ((stb_bca.hardware_id == ssu_stb_info->hardware_id) || (DEFAULT_HARDWARE_ID == ssu_stb_info->hardware_id))
                                   )
                            {
                                ssu_stb_info->auxiliary_type = RetrieveByteFromSection(section, bits_processed);
                                ssu_stb_info->ird_core_version = RetrieveByteFromSection(section, bits_processed);
                                ssu_stb_info->software_version = RetrieveShortFromSection(section, bits_processed);
                                ssu_stb_info->download_type = RetrieveByteFromSection(section, bits_processed);
                                ssu_stb_info->user_acceptance = RetrieveByteFromSection(section, bits_processed);
                                ssu_stb_info->switch_on_completion = RetrieveByteFromSection(section, bits_processed);
                                ssu_stb_info->priority = RetrieveByteFromSection(section, bits_processed);
                                ssu_stb_info->checksum = RetrieveByteFromSection(section, bits_processed);

                                *zero_selector_link = FALSE;
                                status = OK;
                                break;
                            }
#endif /*ENHANCED_BOOTLOADER*/
                            else
                            {
                                status = ERR_NO_DESCRIPTOR;
                            }

                            ird_list_index = ird_list_index + STB_IDENTITY_DATA_LENGTH;
                        }
                    }
                }
            }
            else
            {
                status = ERR_NO_DESCRIPTOR;
            }
        } /* end if correct linkage type */
        else
        {
            status = ERR_NO_DESCRIPTOR;

        }

    }  /* end if linkage descriptor */
    else
    {
        status = ERR_NO_DESCRIPTOR;
    }
    *bits_processed = desc.end_of_descriptor;
    if(ERR_NO_DESCRIPTOR == status)
    {
        linkage_service->transport_stream_id = 0;
        linkage_service->original_network_id = 0;
        linkage_service->service_id = 0;
    }
    BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessSsuLinkageDescriptor", "returns  0x%X", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : SSU_UpdateDownloadTuningTable
 *  Description   : Updates the download tuning table by finding
                    New SSU Transport streams from the SSU BAT. It also
                    searches for the corresponding Delivery Parameters for the TSes
 *
 *  Parameters    : IN/OUT dld_tuning_table - Tuning Table that needs to be updated
                    IN tuning_table_size - number of entries in the dld_tuning_table
 *  Changes       : dld_tuning_table
 *  Returns       : OK - If atleast one entry was found
                    ERROR - If no entries are found
 *
 ******************************************************************************/
STATUS SSU_UpdateDownloadTuningTable(DLD_TUNING_TABLE_ENTRY* dld_tuning_table, USHORT tuning_table_size)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    STATUS status = ERROR;
    STATUS ret_status = ERROR;
    ULONG oui;
    RX_TYPE stb_bca = {0};
    USHORT i = 0, j = 0;
    SERVICE_REF linkage_service;
    SERVICE_REF zero_selector_service;
    USHORT bits_processed = 0;
    BAT_NIT_HEADER b_n_head;
    DELIVERY_DESC delivery;
    BOOLEAN zero_selector_link = FALSE;
    BOOLEAN zero_selector_found = FALSE;
    XCONNECTION xconn;
    RX_STB_INFO ssu_stb_info;
#ifdef SSU_BAT_DOWNLOAD_TRIGGERING
    DLD_PL_INSTRUCT_DLD dld_pld;
    BL2_FLASH_HEADER_STATUS bl2_flash_header_status = BL2_FLASH_HEADER_NOT_PRESENT;
    SOFTWARE_VERSION software_version = {0};
    BOOLEAN software_version_found = FALSE;
#endif /*SSU_BAT_DOWNLOAD_TRIGGERING*/

    (void)memset(&ssu_stb_info, 0, sizeof(ssu_stb_info));
    status = InitTableAccess(&access, &section, BAT, SSU_BAT_ID , XCONNECTION_INVALID);
    if(status == OK)
    {
        BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SSU_UpdateDownloadTuningTable", "SSU_BAT ST available"));
        oui = GetOuiForSsuProvider ();
        GetIrdType(&stb_bca);
        BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SSU_UpdateDownloadTuningTable", "IRD Type: 0x%X 0x%X 0x%X", stb_bca.manufacturer_id, stb_bca.model_id, stb_bca.hardware_id));
        do
        {
            USHORT k = 0, l=0;
            (void)ExtractBatNitHeader(section, &bits_processed, &b_n_head);
            l = b_n_head.end_of_section/8;
            BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SSU_UpdateDownloadTuningTable", "BAT Section Dump"));
            for(k =0; k< l; k++)
            {
                BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SSU_UpdateDownloadTuningTable", "0x%X", section[k]));
            }
            while((bits_processed <= b_n_head.end_of_network_info) && (i <= tuning_table_size))
            {
                status = ProcessSsuLinkageDescriptor(section, &bits_processed, oui, stb_bca, &linkage_service, &zero_selector_link, &ssu_stb_info);
                if(status == OK)
                {
                    for(j = 0;j < tuning_table_size; j++)
                    {
                        /*compare all the entries for duplication.*/
                        if(dld_tuning_table[j].used == TRUE)
                        {
                            if((dld_tuning_table[j].linkage_service.transport_stream_id == linkage_service.transport_stream_id) &&
                                (dld_tuning_table[j].linkage_service.original_network_id == linkage_service.original_network_id) &&
                                (dld_tuning_table[j].linkage_service.service_id == linkage_service.service_id))
                            {
                                status = DUPLICATE;
                                ret_status = OK;    /*return status must be OK if atleast one descriptor found*/
                                break;
                            }
                        }
                        else
                        {
                            /*Move the index i to unused slot*/
                            i = j;
                            status = OK;
                            break;
                        }
                    }
                    if((DUPLICATE != status)&& (TRUE == zero_selector_link) && (TRUE != zero_selector_found))
                    {
                        zero_selector_service.transport_stream_id = linkage_service.transport_stream_id;
                        zero_selector_service.original_network_id = linkage_service.original_network_id;
                        zero_selector_service.service_id = linkage_service.service_id;
                        zero_selector_found = TRUE;
                        status = ERROR;     /*To prevent from searching the delivery descriptor, status is made ERROR.
                                              Zero Selector must be used only if a LINKAGE desc matching the STB Type did not match*/
                    }
                }
                if(i >= tuning_table_size)
                {
                    break;
                }
                if(status == OK)
                {
                    xconn = GetCommonXconnectionNumber();
                    status = XCGetDeliveryDesc(xconn, &delivery);
                    status = GetDeliveryDescriptor(&linkage_service, &delivery);
                    if(status == OK)
                    {
                        dld_tuning_table[i].used = TRUE;
                        (void)memcpy(&dld_tuning_table[i].linkage_service, &linkage_service, sizeof(SERVICE_REF));
                        (void)memcpy(&dld_tuning_table[i].delivery, &delivery, sizeof(DELIVERY_DESC));
                        i++;
                        ret_status = OK;    /*return status must be OK if atleast one descriptor found*/

                    }
                }
            }
            status = LocateNextSection(&access, &section);
        }
        while(status == OK);
        (void)CloseTable(&access);
        /*Add the Zero_Selector_Link to the end of the table*/
        if((zero_selector_found == TRUE) && (i <= tuning_table_size))
        {
            delivery.tag = (UBYTE)DT_CABLE_DELIVERY_SYSTEM;
            status = GetDeliveryDescriptor(&zero_selector_service, &delivery);
            if(status == OK)
            {
                dld_tuning_table[i].used = TRUE;
                (void)memcpy(&dld_tuning_table[i].linkage_service, &zero_selector_service, sizeof(SERVICE_REF));
                (void)memcpy(&dld_tuning_table[i].delivery, &delivery, sizeof(DELIVERY_DESC));
                ret_status = OK;

            }
        }
#ifdef SSU_BAT_DOWNLOAD_TRIGGERING
        if(ssu_stb_info.software_version)
        {
            /*Passing a valid pointer here to know the bl2 flash header validity. This is required to satisfy
              MRSR 3-1 requirement in HDI-DSN-172. */
            software_version_found = GetSoftwareVersionNumber(&software_version,&bl2_flash_header_status);
            if(software_version_found == TRUE)
            {
                /* comparision done for main receiver software update */
                if((((USHORT)(ssu_stb_info.software_version)) != software_version.main_software_version) &&
                    ((stb_bca.model_id == ssu_stb_info.model_id) || (DEFAULT_MODEL_ID == ssu_stb_info.model_id)))
                {
                    /* the following fields are all used for posting download event*/
                    dld_pld.info.receiver_id.manufacturer_id = ssu_stb_info.manufacturer_id;
                    dld_pld.info.receiver_id.model_id = ssu_stb_info.model_id;
                    dld_pld.info.receiver_id.hardware_id = ssu_stb_info.hardware_id;
                    dld_pld.info.receiver_id.driver_version = ssu_stb_info.auxiliary_type;
                    dld_pld.info.receiver_id.ird_core_version = ssu_stb_info.ird_core_version;


                    dld_pld.info.new_ird_core_version = ssu_stb_info.software_version;
                    dld_pld.info.download_type = ssu_stb_info.download_type;
                    dld_pld.info.user_acceptance = ssu_stb_info.user_acceptance;
                    dld_pld.info.switch_on_completion = ssu_stb_info.switch_on_completion;
                    dld_pld.info.high_priority = ssu_stb_info.priority;

                   /* posting event to download task */
                   OSQPostPayload(DLD_EV_QUEUE, DLD_EV_INSTRUCT_DLD, &dld_pld, sizeof(DLD_PL_INSTRUCT_DLD));
                }
#ifdef ENHANCED_BOOTLOADER
                /* comparision done for second loader software update */
                /*According to MRSR 3-1 requirement in HDI-DSN-172, even if the BL2 flash header is invalid, the BL2 download
                  should proceed.*/
                if(((((USHORT)(ssu_stb_info.software_version)) != software_version.bl2_software_version)||
                    (bl2_flash_header_status == BL2_FLASH_HEADER_PRESENT_INVALID))&&
                    ((stb_bca.model_id_bl2 == ssu_stb_info.model_id) || (DEFAULT_MODEL_ID == ssu_stb_info.model_id)))
                {
                    /* the following fields are all used for posting download event*/
                    dld_pld.info.receiver_id.manufacturer_id = ssu_stb_info.manufacturer_id;
                    dld_pld.info.receiver_id.model_id = ssu_stb_info.model_id;
                    dld_pld.info.receiver_id.hardware_id = ssu_stb_info.hardware_id;
                    dld_pld.info.receiver_id.driver_version = ssu_stb_info.auxiliary_type;
                    dld_pld.info.receiver_id.ird_core_version = ssu_stb_info.ird_core_version;


                    dld_pld.info.new_ird_core_version = ssu_stb_info.software_version;
                    dld_pld.info.download_type = ssu_stb_info.download_type;
                    dld_pld.info.user_acceptance = ssu_stb_info.user_acceptance;
                    dld_pld.info.switch_on_completion = ssu_stb_info.switch_on_completion;
                    dld_pld.info.high_priority = ssu_stb_info.priority;

                    /* posting event to download task */
                    OSQPostPayload(DLD_EV_QUEUE, DLD_EV_INSTRUCT_DLD, &dld_pld, sizeof(DLD_PL_INSTRUCT_DLD));
                }
#endif /*ENHANCED_BOOTLOADER*/
            }
        }
#endif /* NEVER */
    }
    BAT_SSU_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SSU_UpdateDownloadTuningTable",  "returns: 0x%X ", ret_status));
    return ret_status;
}


 /*******************************************************************************
  *
  *  Function Name : ProcessBATNITLinkageDescriptorEx
  *  Description   : Gets linkage descriptors from descriptor loop of NIT/BAT
  *
  *  Parameters    : Input : section
  *                  Input : linkage_type
  *                  Input : start_index
  *                  I/O   : linkage_index
  *                  Input : max_num_of_linkage_desc
  *                  I/O   : num_linkage_desc_info
  *                  Output: linkage_desc_info
  *
  *  Changes       : none
  *  Returns       : STATUS
  *
  ******************************************************************************/

STATUS ProcessBATNITLinkageDescriptorEx(UBYTE *section,
                                           UBYTE linkage_type,
                                           USHORT start_index,
                                           USHORT *linkage_index,
                                           USHORT max_num_of_linkage_desc,
                                           USHORT *num_linkage_desc_info,
                                           LINKAGE_DESC_INFO **linkage_desc_info)

{
    DESCRIPTOR_HEAD desc = {0};
    BAT_NIT_HEADER b_n_head = {0};
    STATUS status = ERROR;
    USHORT bits_processed = 0;
    USHORT bytes_found = 0;

    /* skip header */
    ExtractBatNitHeader(section, &bits_processed, &b_n_head);

    /* now look for a linkage descriptor in the 1st descriptor loop */
    while (bits_processed < b_n_head.end_of_network_info)
    {
        ExtractDescriptorHeader(section, &bits_processed, &desc);

        if((UBYTE)DT_LINKAGE == desc.tag)
        {
            if((*linkage_desc_info != NULL) && (*num_linkage_desc_info < max_num_of_linkage_desc))
            {
                (*linkage_desc_info)->linkage_service.transport_stream_id = RetrieveShortFromSection(section, &bits_processed);
                (*linkage_desc_info)->linkage_service.original_network_id = RetrieveShortFromSection(section, &bits_processed);
                (*linkage_desc_info)->linkage_service.service_id = RetrieveShortFromSection(section, &bits_processed);

                /* is it the correct linkage type ? */
                if (RetrieveByteFromSection(section, &bits_processed) == linkage_type)
                {
                    if((*linkage_index) >= start_index)
                    {
                        /* look for private data? */
                        if ((*linkage_desc_info)->private_data_buffer != NULL)
                        {
                             bytes_found = 0;

                            /* loop until we either reach the end of the descriptor or
                             * we have read the specified number of bytes.
                             */
                            while (bits_processed < desc.end_of_descriptor &&
                                   bytes_found < (*linkage_desc_info)->private_data_len)
                            {
                                (*linkage_desc_info)->private_data_buffer[bytes_found] = RetrieveByteFromSection(section, &bits_processed);
                                bytes_found++;
                            }

                            /* update with actual bytes found */
                            (*linkage_desc_info)->private_data_len = bytes_found;
                        }
                        status = OK;

                        (*linkage_desc_info)++;
                        (*num_linkage_desc_info)++;
                    }
                    (*linkage_index)++;
                } /* end if correct linkage type */
            }
            else
            {
                bits_processed += 3*BITS_IN_SHORT; /* skipping the next linkage service ref bits to find the next linkage type */

                if (RetrieveByteFromSection(section, &bits_processed) == linkage_type)
                {
                    status = STATUS_MORE_DATA_AVAILABLE;
                    break;
                }
                else
                {
                     /* we should not brk till we have searched all the descriptors for the linkage type*/

                     bits_processed = desc.end_of_descriptor;
                }
            }
        }  /* end if linkage descriptor */

        bits_processed = desc.end_of_descriptor;

    } /* end while not end of 1st descriptor loop */

    return (status);
}

#ifdef ENABLE_SARFT_SUPPORT
/*******************************************************************************
 *
 *  Function Name : UpdateTSRefAndServicesFromNIT
 *  Description   : Insert TS Ref and Service ID from NIT-A into "Network_TS", "TSHash" and "ServiceHash" SQLite table
 *  Parameters    : UBYTE *section
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS UpdateTSRefAndServicesFromNIT(UBYTE *section)
{
    STATUS status = NOT_OK;
    USHORT bits_processed = 0;
    DESCRIPTOR_HEAD desc;
    BAT_NIT_HEADER b_n_head;
    TRANSPORT_HEADER ts_head;
    USHORT service_id = 0;
    USHORT transport_loop_length = 0;
    UBYTE key[20] = {0};
    ULONG Servhash_key = 0;
    ULONG network_ts_hashkey = 0;
    ULONG frequency = 0, symbol_rate = 0;
    UBYTE modulation = 0;

    ExtractBatNitHeader(section, &bits_processed, &b_n_head);
    bits_processed = b_n_head.end_of_network_info;
    bits_processed += BITS_RESERVED_4;
    transport_loop_length = RetrieveThreeNibblesFromSection(section, &bits_processed);
    transport_loop_length = ((transport_loop_length * BITS_IN_BYTE) + bits_processed);

    while(bits_processed < b_n_head.end_of_section)
    {
        frequency = modulation = symbol_rate = 0x00;
        ExtractTransportStreamHeader(section, &bits_processed, &ts_head);

        sprintf((char *)key, "%u,%u,%u", b_n_head.subtable_id, ts_head.original_network_id, ts_head.transport_stream_id);
        network_ts_hashkey = GenerateHashKey(key, strlen((char *)key));


        while(bits_processed < ts_head.end_of_ts_descriptor)
        {
            ExtractDescriptorHeader(section, &bits_processed, &desc);
            if(desc.tag == (UBYTE)DT_SERVICE_LIST)
            {
                status = OK;
                while(bits_processed < desc.end_of_descriptor)
                {
                    service_id = RetrieveShortFromSection(section, &bits_processed);
                    sprintf((char *)key, "%u,%u,%u", service_id, ts_head.transport_stream_id, ts_head.original_network_id);
                    Servhash_key = GenerateHashKey(key, strlen((char *)key));

                    /* Insert ServiceHashKey, Network_TS_HashKey and ServiceID into "Network_TS_Service" Table */
                    (void)UpdateNetworkTSServiceTable(service_id, network_ts_hashkey, Servhash_key);
                    bits_processed += BITS_SERVICE_TYPE;
                }
            }

            if ( desc.tag == (UBYTE)DT_CABLE_DELIVERY_SYSTEM )
            {
                frequency = RetrieveLongFromSection(section,&bits_processed);
                bits_processed += 16;   /* skip reserved & FEC outer */
                modulation = RetrieveByteFromSection(section,&bits_processed);
                symbol_rate = RetrieveLongBitsFromSection(section,&bits_processed,28);
            }

            bits_processed = desc.end_of_descriptor;
        }

        bits_processed = ts_head.end_of_ts_descriptor;

        /* Insert Network_TS_HashKey, Network_ID, OriginalNetworkID, TransportStreamID into "Network_TS" Table */
        (void)UpdateNetworkTSTable(b_n_head.subtable_id,
                                   ts_head.transport_stream_id,
                                   ts_head.original_network_id,
                                   network_ts_hashkey, frequency, modulation, symbol_rate);
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ExtractDescriptorForNameAndLength
 *  Description   : Extract Network/Bouquet name and length from given section
 *
 *  Parameters    : UBYTE *section, USHORT *bits_processed, UBYTE *name,
 *                  UBYTE max_size, DESCRIPTOR_HEAD *desc
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ExtractDescriptorForNameAndLength(UBYTE *section, USHORT *bits_processed, UBYTE *name, UBYTE *max_size, DESCRIPTOR_HEAD *desc)
{
    CopyDvbStringToBuffer(name,
                          &section[bits_processed[0] >> BITS_TO_BYTES],
                          desc->length,
                          *max_size);

    *max_size = ((desc->length < *max_size) ? desc->length : *max_size);
    return (OK);
}

/*******************************************************************************
 *
 *  Function Name : ExtractBatNitNameAndLength
 *  Description   : Extracts BAT/NIT name and its length
 *  Parameters    : UBYTE *section, UBYTE *name, UBYTE *size, TABLE_TYPE bat_nit
 *  Changes       : none
 *  Returns       : STATUS
 *
  ******************************************************************************/
STATUS ExtractBatNitNameAndLength(UBYTE *section, UBYTE *name, UBYTE *size, TABLE_TYPE bat_nit)
{
    STATUS status = ERR_NOT_AVAILABLE;
    DESCRIPTOR_HEAD desc;
    BAT_NIT_HEADER b_n_head;
    USHORT bits_processed = 0;

    name[0] = STRING_TERMINATOR;

    ExtractBatNitHeader(section, &bits_processed, &b_n_head);
    while(( bits_processed < b_n_head.end_of_network_info) && (status != OK))
    {
        ExtractDescriptorHeader(section, &bits_processed, &desc);
        if (((desc.tag == (UBYTE)DT_NETWORK_NAME) && (bat_nit == NIT)) || ((desc.tag == (UBYTE)DT_BOUQUET_NAME) && (bat_nit == BAT)))
        {
            status = ExtractDescriptorForNameAndLength(section, &bits_processed, name, size, &desc);

            NIT_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractBatNitNameAndLength", "Name(%s) Length(%d)",
                    name,
                    *size));
        }
        bits_processed = desc.end_of_descriptor;
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : UpdateNetworkSQLTable
 *  Description   : Insert NIT-A data into "Network", "Network_TS" and "Network_TS_Service" SQLite table
 *  Parameters    : USHORT network_id
 *  Changes       : none
 *  Returns       : STATUS
 *
  ******************************************************************************/
STATUS UpdateNetworkSQLTable(USHORT network_id)
{
    STATUS status = NOT_OK;
    DB_ACCESS_CONTROL access;
    UBYTE *section = NULL;
    UBYTE table_id = 0;
    UBYTE network_name[MAX_NETWORK_NAME_LENGTH];
    UBYTE network_name_len = MAX_NETWORK_NAME_LENGTH;

    NIT_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateNetworkSQLTable", "Updating Network SQL table. NetworkID(%u)",
            network_id));

    /* Delete old Network data, if any */
    (void)DeleteNetworkTable(network_id);

    status = InitTableAccess(&access, &section, NIT, network_id, XCONNECTION_INVALID);
    if (status == OK)
    {
            table_id = GetTableIdOfSubTable(access.sub_table);
            status = LocateFirstSection( &access, &section );

        if ((table_id == NIT_ACTUAL_TABLE_ID) && (status == OK))
            {
            ExtractBatNitNameAndLength(section, network_name, &network_name_len, NIT);

            /* Insert Network ID & Network Name into "Network" Table */
            (void)UpdateNetworkTable(network_id, network_name, network_name_len);

                while(status == OK)
                {
                    (void)UpdateTSRefAndServicesFromNIT(section);
                    status = LocateNextSection(&access, &section);
                }
            }

        if (status == DB_SECTION_UNAVAILABLE)
        {
            status = OK;
        }
        CloseTable(&access);
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateNetworkSQLTable", "InitTableAccess Failed for NIT..."));
    }
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : UpdateServicesFromBAT
 *  Description   : Insert TS Ref and Service list information from BAT into "Bouquet_TS_Service" SQLite table
 *  Parameters    : UBYTE *section
 *  Changes       : none
 *  Returns       : STATUS
 *
  ******************************************************************************/
STATUS UpdateServicesFromBAT(UBYTE *section)
{
    STATUS status = ERR_NOT_AVAILABLE;
    USHORT bits_processed = 0;
    DESCRIPTOR_HEAD desc;
    BAT_NIT_HEADER b_n_head;
    TRANSPORT_HEADER ts_head;
    USHORT service_id = 0;
    USHORT logical_channel_number = 0;
    USHORT channel_number         = 0;
    USHORT transport_loop_length = 0;
    ULONG Servhash_key = 0;
    UBYTE key[20] = {0};
    USHORT general_order = 0, order_by_type = 0;

    ExtractBatNitHeader(section, &bits_processed, &b_n_head);
    bits_processed = b_n_head.end_of_network_info;
    bits_processed += BITS_RESERVED_4;
    transport_loop_length = RetrieveThreeNibblesFromSection(section, &bits_processed);
    transport_loop_length = ((transport_loop_length * BITS_IN_BYTE) + bits_processed);

    while(bits_processed < b_n_head.end_of_section)
    {
        ExtractTransportStreamHeader(section, &bits_processed, &ts_head);

        while(bits_processed < ts_head.end_of_ts_descriptor)
        {
            ExtractDescriptorHeader(section, &bits_processed, &desc);
            if(desc.tag == (UBYTE)DT_SERVICE_LIST)
            {
                status = OK;
                while(bits_processed < desc.end_of_descriptor)
                {
                    service_id = RetrieveShortFromSection(section, &bits_processed);

                    sprintf((char *)key, "%u,%u,%u", service_id, ts_head.transport_stream_id, ts_head.original_network_id);
                    Servhash_key = GenerateHashKey(key, strlen((char *)key));
                    /* Insert the Bouquet id, TSID, ONID and ServiceID into "Bouquet_TS_Service" Table */
                    (void)UpdateBouquetTSServiceTable(b_n_head.subtable_id, Servhash_key,
                                                        service_id,
                                                        ts_head.transport_stream_id,
                                                        ts_head.original_network_id);

                    bits_processed += BITS_SERVICE_TYPE;
                }
            }
            else if(desc.tag == (UBYTE)DT_LOGICAL_CHANNEL)
            {
                status = OK;
                while((bits_processed < desc.end_of_descriptor))
                {
                    service_id = RetrieveShortFromSection(section, &bits_processed);
                    channel_number  = RetrieveShortFromSection(section, &bits_processed);
                    logical_channel_number = (channel_number & LOGICAL_CH_NUMBER_LENGTH_IN_BITS);
#ifdef ENABLE_ROSA_SI_SUPPORT
                    if(channel_number & LOGICAL_CHANNEL_NUMBER_1K_MASK)
                    {
                        logical_channel_number+=LOGICAL_CHANNEL_NUMBER_OFFSET;
                    }
#endif
                    sprintf((char *)key, "%u,%u,%u", service_id, ts_head.transport_stream_id, ts_head.original_network_id);
                    Servhash_key = GenerateHashKey(key, strlen((char *)key));
                    /* Insert the LCN into "Bouquet_TS_Service" Table */
                    (void)UpdateLCNInBouquetTSService(b_n_head.subtable_id,Servhash_key,
                                                        logical_channel_number);
                }
            }
            else if(desc.tag == (UBYTE)DT_SERVICE_ORDER_LIST )
            {
                status = OK;
                while((bits_processed < desc.end_of_descriptor))
                {
                    service_id = RetrieveShortFromSection(section, &bits_processed);
                    general_order = RetrieveThreeNibblesFromSection(section, &bits_processed);
                    order_by_type = RetrieveThreeNibblesFromSection(section, &bits_processed);
                    sprintf((char *)key, "%u,%u,%u", service_id, ts_head.transport_stream_id, ts_head.original_network_id);
                    Servhash_key = GenerateHashKey(key, strlen((char *)key));
                    (void)UpdateServiceOrderInBouquetTSService( b_n_head.subtable_id,Servhash_key,
                                                                general_order,order_by_type);
                }
            }
            bits_processed = desc.end_of_descriptor;
        }
        bits_processed = ts_head.end_of_ts_descriptor;
    }
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : UpdateBouquetSQLTable
 *  Description   : Insert BAT data into "Bouquet" and "Bouquet_TS_Service" SQLite table
 *  Parameters    : USHORT bouquet_id
 *  Changes       : none
 *  Returns       : STATUS
 *
  ******************************************************************************/
STATUS UpdateBouquetSQLTable(USHORT bouquet_id)
{
    STATUS status = NOT_OK;
    UBYTE *section;
    DB_ACCESS_CONTROL access;
    UBYTE bouquet_name[MAX_NETWORK_NAME_LENGTH];
    UBYTE bouquet_name_len = MAX_NETWORK_NAME_LENGTH;

    BAT_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateBouquetSQLTable", "Updating Bouquet SQL table. BouquetID(%u)",
            bouquet_id));

    /* Delete Bouquet Table data, if any */
    (void)DeleteBouquetTable(bouquet_id);

    status = InitTableAccess(&access, &section, BAT, bouquet_id, XCONNECTION_INVALID);
    if(status == OK)
    {
        ExtractBatNitNameAndLength(section, bouquet_name, &bouquet_name_len, BAT);

        /* Insert Bouquet ID & Bouquet Name into "Bouquet" Table */
        (void)UpdateBouquetTable(bouquet_id, bouquet_name, bouquet_name_len);

        do
        {
            (void) UpdateServicesFromBAT(section);
            status = LocateNextSection(&access, &section);
        } while (status == OK);

        if(status == DB_SECTION_UNAVAILABLE)
        {
            status = OK;
        }

        CloseTable(&access);
    }
    else
    {
        BAT_DB_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UpdateBouquetSQLTable", "InitTableAccess Failed... BouqID(%u)",
                bouquet_id));
    }
    return(status);
}
#endif /* ENABLE_SARFT_SUPPORT */

#ifdef FUSION_PVR_PLAYBACK_SUPPORT
/*******************************************************************************
 *
 *  Function Name : BatGetServiceRefByServiceKey
 *  Description   : Return the service reference for the given service key
 *                : from from SKY_sub_bouquet_descriptor (0xB1)
 *
 *
 *  Parameters    : section - Area to put the table
 *                : service_key - service key of the service for which service ref
 *                : is needed
 *                : service_ref - returned once service found
 *  Changes       :
 *  Returns       : ERR_NO_DESCRIPTOR or OK
 *
 ******************************************************************************/
STATUS BatGetServiceRefByServiceKey(UBYTE *section, USHORT service_key, SERVICE_REF *service_ref)
{
    STATUS status = ERR_NO_DESCRIPTOR;
    USHORT bits_processed = 0;
    DESCRIPTOR_HEAD desc;
    DESCRIPTOR_HEAD prv_desc;
    BAT_NIT_HEADER b_n_head;
    TRANSPORT_HEADER ts_head;
    USHORT sub_bouquet_id = 0;
    USHORT service_id = 0;
    USHORT local_service_key = 0;

    ExtractBatNitHeader(section, &bits_processed, &b_n_head);
    bits_processed = b_n_head.end_of_network_info;
    bits_processed += (BITS_RESERVED_4 + BITS_RESERVED_4 + BITS_RESERVED_8);

    while((bits_processed < b_n_head.end_of_section) && (status != OK))
    {
        ExtractTransportStreamHeader(section, &bits_processed, &ts_head);

        while((bits_processed < ts_head.end_of_ts_descriptor) && (status != OK))
        {
            ExtractDescriptorHeader(section, &bits_processed, &desc);

            if(desc.tag == DT_PRIVATE_DATA_SPECIFIER)
            {
                status = ERR_NOT_AVAILABLE;
                /* We no need to process this descriptor, whereas we need to look for next project specific descriptors */
                /* DT_PRIVATE_DATA_SPECIFIER states that next descriptors will be start of private descriptors */
                bits_processed = desc.end_of_descriptor;
                while((bits_processed < ts_head.end_of_ts_descriptor) && (status == ERR_NOT_AVAILABLE))
                {
                    ExtractDescriptorHeader(section, &bits_processed, &prv_desc);
                    /* Check for Sub Bouquet List in Private Data Specifier */
                    if ( prv_desc.tag == (UBYTE)DT_PRIVATE_SUB_BOUQUET_LIST )
                    {
                        sub_bouquet_id = RetrieveShortFromSection(section, &bits_processed);
                        CORE_DBG((CORE_SEVERITY_NONE,
                                            INS_FILE_LINE,
                                            "BatGetServiceRefByServiceKey",
                                            "si sub_bouquet_id = 0x%x, app sub bouquet id 0x%x", sub_bouquet_id,core_config_params.sub_bouquet_id));

                        if ((DEFAULT_SUB_BOUQUET_ID == sub_bouquet_id) || (sub_bouquet_id == core_config_params.sub_bouquet_id))
                        {
                            while((bits_processed < prv_desc.end_of_descriptor) && (status != OK))
                            {
                                service_id = RetrieveShortFromSection(section, &bits_processed);
                                bits_processed += BITS_SERVICE_TYPE;
                                local_service_key = RetrieveShortFromSection(section, &bits_processed);
                                if(local_service_key == service_key)
                                {
                                    status = OK;
                                    break;
                                }
                                bits_processed += (BITS_LOGICAL_CH_NO + BITS_ORDER_NUMBER + BITS_RESERVED_4);
                            }
                        }
                    }
                    /* if there is no DT_PRIVATE_SUB_BOUQUET_LIST in DT_PRIVATE_DATA_SPECIFIER, move to end_of_descriptor */
                    bits_processed = prv_desc.end_of_descriptor;
                }
            }
            /* if there is no DT_PRIVATE_DATA_SPECIFIER, move to end_of_descriptor */
            bits_processed = desc.end_of_descriptor;
        }
        bits_processed = ts_head.end_of_ts_descriptor;
    }

    if(status == OK)
    {
        service_ref->transport_stream_id = ts_head.transport_stream_id;
        service_ref->original_network_id = ts_head.original_network_id;
        service_ref->service_id =  service_id;

        CORE_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "BatGetServiceRefByServiceKey",
                    "service_key:%d, service_ref:(ONID:%d,TSID:%d,SID:%d)",
                    service_key,
                    service_ref->original_network_id,
                    service_ref->transport_stream_id,
                    service_ref->service_id));
    }

    return(status);
}
#endif /* FUSION_PVR_PLAYBACK_SUPPORT */


