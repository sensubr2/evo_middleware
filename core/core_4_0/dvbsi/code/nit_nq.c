/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Core
*  Task/Module Name    : DVBSI: NIT-API
*  File Name           : NIT_NQ.c
*  Author              : Chris Power
*  Originated          : 27/6/01
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.28  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:15:10  $
*
******************************************************************************/
/* ANSI includes */
#include<stdio.h>
#include<string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apixdbg.h"

/*Inter module includes */
#include "enqutils.h"
#include "dvb.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "coreid.h"
#include "coredbg.h"
#include "ca_core.h"
#include "coresock.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "coretask.h"
#include "dldcore.h"
#include "sysutils.h"
#include "dldcore.h"
#include "svmdvbsi.h"


/* Intramodule includes */
#include "si_nq.h"

#define SI_MAX_REGION_BIT (16)
#define STB_IDENTITY_DATA_LENGTH (3)
#define UNKNOWN_NETWORK_ID  (0xFFFF)

#define BITS_IN_START_TIME          (40)
#define BYTES_IN_START_TIME         (5)
typedef struct serial_number
{
   ULONG lsb;
   ULONG msb;
}SERIAL_NUMBER;

/* Common structure for linkage type 91 and 92 exclusively used by OCN project */

typedef struct ocn_linkage_params
{
    USHORT manufacturer_id;
    USHORT hw_model;
    USHORT hw_version;
    USHORT sw_model;
    USHORT sw_version;
}OCN_LINKAGE_PARAMS;

#define DT_DMV_SAT_DELIVERY_SYSTEM_LENGTH ((UBYTE)(0x0B))
#define DT_DMV_S2_SAT_DELIVERY_SYSTEM_LENGTH DT_DMV_SAT_DELIVERY_SYSTEM_LENGTH

static USHORT f_local_region_bit = 0;

static STATUS NetworkTableEnquiry(TABLE_ACCESS table_use);
static STATUS ProcessGetDeliveryDescriptorTag(TRANSPORT_REF  *transport_ref, UBYTE *section, UBYTE *desc_tag_list, UBYTE *desc_taglist_len);
static STATUS ExtractDeliverySystemDescriptor(UBYTE * section,
                                              USHORT *bits_processed,
                                              DELIVERY_DESC *delivery,
                                              DESCRIPTOR_HEAD *desc,
                                              BOOLEAN use_service_id,
                                              USHORT service_id,
                                              ULONG *num_of_deliveries,
                                              BOOLEAN parse_alternate_frequencies,
                                              USHORT network_id,
                                              UBYTE max_num_of_delivery_desc);

static STATUS ExtractIPSrvcDelInfoFromPrivateIPDelSystemDesc(UBYTE * section,
                                                                                          USHORT *bits_processed,
                                                                                          IP_DELIVERY  *ipDeliveryDesc,
                                                                                          BOOLEAN isSourceAddressIncluded);

static STATUS ProcessMatchDeliveryDescriptor(DELIVERY_DESC *delivery, UBYTE *section, SERVICE_REF *transport_ref);


STATUS GetNITLinkageDescriptor(USHORT       network_id,
                               UBYTE        linkage_type,
                               UBYTE*       private_data_buffer,
                               USHORT*      private_data_len,
                               SERVICE_REF* linkage_service);

static STATUS MatchDeliverySystemType(UBYTE * section,
                                          USHORT *bits_processed,
                                          UBYTE delivery_type,
                                          USHORT network_id,
                                          ULONG *num_of_delivery_desc,
                                          DESCRIPTOR_HEAD *desc);

static STATUS UpdateFreqListDescriptor(UBYTE * section,
                                          USHORT *bits_processed,
                                          TRANSPORT_HEADER *ts_header,
                                          DELIVERY_DESC *delivery,
                                          UBYTE actual_del_desc,
                                          UBYTE *desc_counter,
                                          UBYTE max_num_of_delivery_desc,
                                          UBYTE *num_of_delivery_desc);

static STATUS ProcessGetFreqListDescriptor(SERVICE_REF *transport_ref,
                                               UBYTE *section,
                                               DELIVERY_DESC *delivery,
                                               USHORT *num_of_freq,
                                               ULONG *freq_list);

#ifndef ENABLE_ISDBTb_SUPPORT
static STATUS ExtractFreqListDescriptor(UBYTE * section,
                                           USHORT *bits_processed,
                                           DELIVERY_DESC *delivery,
                                           DESCRIPTOR_HEAD *desc,
                                           USHORT *num_of_freq,
                                           ULONG *freq_list);
#endif /* !ENABLE_ISDBTb_SUPPORT */

static void GetAdditionalFrequencyDescriptorCount(USHORT *bits_processed,
                                                  const USHORT end_of_descriptor,
                                                  UBYTE * section,
                                                  const DVB_DELIVERY_CODING_TYPE coding_type,
                                                  ULONG *num_of_delivery_desc);
#ifdef CORE_FUTURE_USE
static USHORT NitGetLocalRegionBit(void);
#endif /* CORE_FUTURE_USE */


/* The following function process the linkage type descriptor 0x91 which is Forced download
   specific o OCN */

static STATUS ProcessLinkagetype_OCN_ForcedDownload(UBYTE *section, USHORT *bits_processed,
                                     DESCRIPTOR_HEAD *desc, RX_TYPE stb_bca);

/* The following function process the linkage type descriptor 0x92 which is can be either
   Forced download or user acceptance specific to OCN*/


static STATUS ProcessLinkagetype_OCN_UserOptionDownload(UBYTE *section, USHORT *bits_processed,
                                    DESCRIPTOR_HEAD *desc, RX_TYPE stb_bca);


static STATUS ExtractT2DeliverySystemDescriptor(UBYTE * section,
                                                                USHORT *bits_processed,
                                                                DELIVERY_DESC *delivery,
                                                                DESCRIPTOR_HEAD *desc,
                                                                ULONG *num_of_deliveries,
                                                                BOOLEAN parse_alternate_frequencies,
                                                                USHORT network_id,
                                                                UBYTE max_num_of_delivery_desc);

#ifdef ENABLE_ISDBTb_SUPPORT
static STATUS ExtractIsdbtbDeliverySystemDescriptor(UBYTE * section,
                                                                USHORT *bits_processed,
                                                                DELIVERY_DESC *delivery,
                                                                DESCRIPTOR_HEAD *desc,
                                                                ULONG *num_of_deliveries,
                                                                BOOLEAN parse_alternate_frequencies,
                                                                UBYTE max_num_of_delivery_desc);

static STATUS ExtractIsdbtbFreqList(UBYTE * section,
                                    USHORT *bits_processed,
                                    DELIVERY_DESC *delivery,
                                    DESCRIPTOR_HEAD *desc,
                                    USHORT *num_of_freq,
                                    ULONG *freq_list);
#endif /* ENABLE_ISDBTb_SUPPORT */

#ifndef ENABLE_ISDBTb_SUPPORT
static STATUS ExtractT2FreqList(UBYTE * section,
                                           USHORT *bits_processed,
                                           DELIVERY_DESC *delivery,
                                           DESCRIPTOR_HEAD *desc,
                                           USHORT *num_of_freq,
                                           ULONG *freq_list);
#endif /* !ENABLE_ISDBTb_SUPPORT */

#ifdef CORE_DVBT2_SUPPORT
static STATUS ExtractT2TuningParams(UBYTE * section,
                                                    USHORT *bits_processed,
                                                    DELIVERY_DESC *delivery,
                                                    DELIVERY_DESC *temp_delivery,
                                                    DESCRIPTOR_HEAD *desc,
                                                    ULONG *num_of_deliveries,
                                                    BOOLEAN parse_alternate_frequencies,
                                                    UBYTE max_num_of_delivery_desc);

static void ExtractT2TransmissionParams(DELIVERY_DESC * delivery,
                                                                        UBYTE * section,
                                                                        USHORT *bits_processed);

static STATUS FindMatchingT2LongDeliveryDescriptor(UBYTE *section,
                                                    DELIVERY_DESC *delivery,
                                                    USHORT t2_system_id,
                                                    USHORT plp_id,
                                                    ULONG *num_of_delivery_desc,
                                                    BOOLEAN parse_alternate_frequencies,
                                                    UBYTE max_num_of_delivery_desc);

static STATUS CopyMatchingT2SystemDescriptor(UBYTE * section,
                                                        USHORT *bits_processed,
                                                        DELIVERY_DESC *delivery,
                                                        DESCRIPTOR_HEAD *desc,
                                                        USHORT t2_system_id,
                                                        USHORT plp_id,
                                                        ULONG *num_of_deliveries,
                                                        BOOLEAN parse_alternate_frequencies,
                                                        UBYTE max_num_of_delivery_desc);

#ifndef ENABLE_ISDBTb_SUPPORT
static STATUS ExtractT2Frequency(UBYTE * section,
                                USHORT *bits_processed,
                                USHORT *num_of_freq,
                                ULONG *freq_list);
#endif /* !ENABLE_ISDBTb_SUPPORT */

static void ExtractT2TranposerFrequencyList(UBYTE * section,
                                            USHORT *bits_processed);

static STATUS HandleT2ShortDeliveryDesc( DELIVERY_DESC *delivery,
                                                    USHORT network_id,
                                                    USHORT t2_system_id,
                                                    USHORT plp_id,
                                                    ULONG *num_of_delivery_desc,
                                                    BOOLEAN parse_alternate_frequencies,
                                                    UBYTE max_num_of_delivery_desc);

#endif /*CORE_DVBT2_SUPPORT*/

#ifdef ENABLE_ONDB_SUPPORT
extern STATUS ONDB_GetDeliveryDesc(TRANSPORT_REF *ts_ref,DELIVERY_DESC *delivery_desc);
extern STATUS ONDB_GetDeliveryDescTag(TRANSPORT_REF *ts_ref,UBYTE *delivery_desc_tag);
#endif

static void ExtractAllTranspoderValues(UBYTE *section_data, USHORT *transponder_ids, UBYTE max_num_of_transponders_ids, UBYTE *num_of_transponder_ids);

/*******************************************************************************
 *
 *  Function Name : GetDeliveryDescriptor
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS GetDeliveryDescriptor(SERVICE_REF *transport_ref, DELIVERY_DESC *delivery)
{
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    UBYTE table_id;
    DELIVERY_DESC temp_desc = {0};
    BOOLEAN is_desc_found = FALSE;
#ifdef ENABLE_ONDB_SUPPORT
    TRANSPORT_REF ts_ref = {0};
#endif

    tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;
    if(OpenTable(&access, (TABLE_TYPE)NIT, NIT_TIMEOUT,XCONNECTION_INVALID) == OK)
    {
        if (LocateSubTable(&access, &tid_extensions) == OK)
        {
            do
            {
                table_id = GetTableIdOfSubTable(access.sub_table);
                if (LocateFirstSection(&access, &section)==OK)
                {
                    do
                    {
                        status = ProcessGetDeliveryDescriptor(transport_ref, section, delivery);
                    }while((status != OK) && (status != NO_DELIVERY_DESC_FOR_REGION) &&
                           (LocateNextSection(&access, &section) == OK));

                    /*CQ887062*/
                    /* we have found the delivery descriptor for terrestrial system*/
                    /*Look if alternate descriptor is available*/
#ifndef ENABLE_ISDBTb_SUPPORT
                    if((OK == status) && ((delivery->tag == (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM) ||
                                          (delivery->tag == (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM)))
#else
                    if((OK == status) && (delivery->tag == (UBYTE)DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM))
#endif /* !ENABLE_ISDBTb_SUPPORT */
                    {
                        /* Copy the delivery descriptor temporarily to variable */
                        is_desc_found = TRUE;
                        temp_desc = *delivery;

                        if(table_id == TID_NIT_OTHER)
                        {
                            /* Break from the while loop; we have found the desired descriptor in NIT others*/
                            break;
                        }
                        /* otherwise start looking for NIT others section */
                        status = NOT_OK;
                    }

                }
            }while((status != OK) && (status != NO_DELIVERY_DESC_FOR_REGION) &&
                           (LocateNextSubTable(&access, &tid_extensions) == OK));

        }
        CloseTable(&access);
    }

    /*CQ887062*/
    if((status != OK) && (is_desc_found == TRUE))
    {
        status = OK;
        /*Consider the descriptor found in NIT Actual*/
        /*Structure can be safely assigned*/
        *delivery = temp_desc;
    }

#ifdef ENABLE_ONDB_SUPPORT
    /*If the desc is not found in NIT, check in the ONDB for the specfied TSREF*/
    if(is_desc_found == FALSE)
    {
        ts_ref.original_network_id = transport_ref->original_network_id;
        ts_ref.transport_stream_id = transport_ref->transport_stream_id;

        status = ONDB_GetDeliveryDesc(&ts_ref,delivery);
    }
#endif

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetDeliveryDescriptorTagsByServiceRef
 *  Description   :  This function gets the delivery desc tag list from the NIT corresponding to the input
 *                   service_ref
 *
 *  Parameters    : IN  : const SERVICE_REF *service_ref
 *                  OUT : UBYTE *desc_tag_list - Holds all descriptor tags
 *                  OUT : UBYTE *desc_taglist_len - length of the descriptors tag list
 *  Changes       : desc_tag
 *  Returns       : OK      : Success.
 *                  NOT_OK  : Otherwise.
 *
 ******************************************************************************/
STATUS GetDeliveryDescriptorTagsByServiceRef(const SERVICE_REF *service_ref, UBYTE *desc_tag_list, UBYTE *desc_taglist_len)
{
    TRANSPORT_REF  transport_ref = {0};
    UBYTE all_desc_tag_list[MAX_DELIVERY_DESC_PER_TS] = {0};
    UBYTE all_desc_taglist_len = MAX_DELIVERY_DESC_PER_TS;
    STATUS status = NOT_OK;
    UBYTE loop_var = 0;
    DELIVERY_DESC delivery = {0};

    transport_ref.transport_stream_id = service_ref->transport_stream_id;
    transport_ref.original_network_id = service_ref->original_network_id;
    transport_ref.valid = TRUE;

    status = GetDeliveryDescriptorTag(&transport_ref, all_desc_tag_list,
                &all_desc_taglist_len);

    if(OK == status)
    {
        *desc_taglist_len = 0;
        for(loop_var = 0 ; loop_var < all_desc_taglist_len; loop_var++)
        {
            delivery.tag = all_desc_tag_list[loop_var];

            status = GetDeliveryDescriptor((SERVICE_REF *)service_ref, &delivery);

            if(OK == status)
            {
                /* Add the desc tag to the list only when valid delivery descriptor information
                                is available for the corresponding tag*/
                desc_tag_list[(*desc_taglist_len)++] = delivery.tag;
            }
        }

        if(0 != *desc_taglist_len)
        {
            status = OK;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetDeliveryDescriptorTag
 *  Description   :  This function gets the delivery desc tag list from the NIT corresponding to the input
 *                   transport reference
 *
 *  Parameters    : IN  : TRANSPORT_REF  *transport_ref
 *                  OUT : UBYTE *desc_tag_list - Holds all descriptor tags
 *                  OUT : UBYTE *desc_length - length of the descriptors list
 *  Changes       : desc_tag
 *  Returns       : OK      : Success.
 *                  NOT_OK  : Otherwise.
 *
 ******************************************************************************/
STATUS GetDeliveryDescriptorTag(TRANSPORT_REF  *transport_ref, UBYTE *desc_tag_list, UBYTE *desc_taglist_len)
{
    TID_EXTENSIONS tid_extensions;
    STATUS status = NOT_OK;
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    UBYTE max_desc;

    max_desc = *desc_taglist_len;
    *desc_taglist_len = 0;

    tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;
    if(OpenTable(&access, (TABLE_TYPE)NIT, NIT_TIMEOUT,XCONNECTION_INVALID) == OK)
    {
        if (LocateSubTable(&access, &tid_extensions) == OK)
        {
            do
            {
                if (LocateFirstSection(&access, &section)==OK)
                {
                    do
                    {
                        status = ProcessGetDeliveryDescriptorTag(transport_ref, section, desc_tag_list, desc_taglist_len);

                    }while((status != OK) && (*desc_taglist_len < max_desc) && (LocateNextSection(&access, &section) == OK));
                }
            }while((status != OK)&& (*desc_taglist_len < max_desc) && (LocateNextSubTable(&access, &tid_extensions) == OK));

        }
        CloseTable(&access);
    }

    if (status!= OK)
    {
/*If the TS ref is not found in NIT, search in ONDB in case the TSREF is part of other network*/
#ifdef ENABLE_ONDB_SUPPORT
        status = ONDB_GetDeliveryDescTag(transport_ref,desc_tag_list);
        if(status == OK)
        {
            /*If succesful the above function will return a single delivery desc tag as for
              third party services, only single delivery descriptor is stored*/
            *desc_taglist_len = 1;
        }
#else
        status = NOT_OK ;
#endif
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessGetDeliveryDescriptorTag
 *  Description   : This function gets the delivery desc tag list from the NIT corresponding to the input
 *                  transport reference.
 *
 *  Parameters    : IN      : TRANSPORT_REF  *transport_ref
 *                  IN      : UBYTE *section
 *                  OUT     : UBYTE *desc_tag_list
 *                  OUT     : UBYTE *desc_length
 *
 *  Changes       : UBYTE *desc_tag
 *  Returns       : status OK if desc found. NOT_OK otherwise
 *
 ******************************************************************************/
static STATUS ProcessGetDeliveryDescriptorTag(TRANSPORT_REF  *transport_ref, UBYTE *section, UBYTE *desc_tag_list, UBYTE *desc_taglist_len)
{
    STATUS status = NOT_AVAILABLE;
    USHORT bits_processed = 0;
    USHORT transport_loop_length;
    DESCRIPTOR_HEAD desc;
    TRANSPORT_HEADER ts_head;
    BAT_NIT_HEADER b_n_head;
    UBYTE desc_tag_extn = (UBYTE)DT_FORBIDDEN;


    ExtractBatNitHeader(section, &bits_processed, &b_n_head);
    bits_processed = b_n_head.end_of_network_info;
    bits_processed += BITS_RESERVED_4;
    transport_loop_length = RetrieveThreeNibblesFromSection(section, &bits_processed);
    transport_loop_length = (USHORT)((transport_loop_length * BITS_IN_BYTE) + bits_processed);

    while((bits_processed < transport_loop_length))
    {

        ExtractTransportStreamHeader(section, &bits_processed, &ts_head);

        if((ts_head.transport_stream_id == transport_ref->transport_stream_id) &&
           (ts_head.original_network_id == transport_ref->original_network_id))
        {

            while(bits_processed < ts_head.end_of_ts_descriptor)
            {
                ExtractDescriptorHeader(section, &bits_processed, &desc);

                if (*desc_taglist_len < MAX_DELIVERY_DESC_PER_TS)
                {
                    /*CQ01484989*/
                    if(desc.tag == (UBYTE)DT_EXTENSION_DESCRIPTOR)
                    {
                        /* descriptor tag extension */
                        desc_tag_extn = RetrieveByteFromSection(section, &bits_processed);
                        if(desc_tag_extn == (UBYTE)DT_T2_DELIVERY_EXTENDED_TAG)
                        {
                            desc_tag_list[*desc_taglist_len] = DT_T2_TERRESTRIAL_DELIVERY_SYSTEM;
                            (*desc_taglist_len)++;
                            status = OK;
                        }
                    }
                    else
                    {
                        desc_tag_list[*desc_taglist_len] = desc.tag;
                        (*desc_taglist_len)++;
                        status = OK;
                    }

                }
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
 *  Function Name : GetFreqListForCurrentDelivery
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS GetFreqListForCurrentDelivery(SERVICE_REF *transport_ref,
                                           DELIVERY_DESC *delivery,
                                           USHORT *num_of_freq,
                                           ULONG *freq_list)
{
  TID_EXTENSIONS tid_extensions;
  STATUS status = NOT_OK;
  DB_ACCESS_CONTROL access;
  UBYTE *section;
  USHORT table_id = 0;


  tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;
  if(OpenTable(&access, (TABLE_TYPE)NIT, NIT_TIMEOUT,XCONNECTION_INVALID) == OK)
  {
    if (LocateSubTable(&access, &tid_extensions) == OK)
    {
        do
        {
            if (LocateFirstSection(&access, &section)==OK)
            {
                do
                {
                        table_id = 0;

                        if(section != NULL)
                        {
                            table_id = (*((UBYTE *)(section + 0)));
                        }
                        if(table_id == TID_NIT_OTHER)
                        {
                            status = ProcessGetFreqListDescriptor(transport_ref, section, delivery, num_of_freq, freq_list);
                        }

                    }while((status != OK) && (status != NO_DELIVERY_DESC_FOR_REGION) &&
                       (LocateNextSection(&access, &section) == OK));
            }
        }while((status != OK) /*&& (status != NO_DELIVERY_DESC_FOR_REGION)*/ &&
               (LocateNextSubTable(&access, &tid_extensions) == OK));
    }
    CloseTable(&access);
  }


  return(status);
}

/*******************************************************************************
 *
 *  Function Name : APICommenceNetworkEnquiry
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APICommenceNetworkEnquiry(void)
{
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APICommenceNetworkEnquiry", "Called by task %03lu", CORE_GET_TASK_ID));

    status = NetworkTableEnquiry(COMMENCE);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APICommenceNetworkEnquiry", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIFinishNetworkEnquiry
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APIFinishNetworkEnquiry(void)
{
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIFinishNetworkEnquiry", "Called by task %03lu", CORE_GET_TASK_ID));

    status = NetworkTableEnquiry(FINISH);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIFinishNetworkEnquiry", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APINumNetworkServices
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APINumNetworkServices(UBYTE service_type, USHORT *service_count)
{
  STATUS status;
  UBYTE *section;
  USHORT network_id;
  DB_ACCESS_CONTROL access;

  service_count[0] = 0;

  API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APINumNetworkServices", "Called by task %03lu", CORE_GET_TASK_ID));

  network_id = ExtractNetworkIdFromNitTable( );
  /* NIT is a global table, given xconnection is not used */
  status = InitTableAccess(&access,
                           &section,
                           NIT,
                           network_id,
                           XCONNECTION_INVALID);

  if(status == OK)
  {
    do
    {
      (void) BatNitCountNumServices(section, service_type, service_count);
      status = LocateNextSection(&access, &section);
    }while(status == OK);

    if(status == DB_SECTION_UNAVAILABLE)
    {
      status = OK;
    }
    CloseTable(&access);
  }

  API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APINumNetworkServices", "Called by task :%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

  return(status);
}

/*******************************************************************************
 *
 *  Function Name : APINetworkServiceRef
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APINetworkServiceRef(UBYTE service_type, USHORT service_number, SERVICE_REF *service_ref)
{
  STATUS status;
  UBYTE *section;
  USHORT network_id;
  DB_ACCESS_CONTROL access;
  USHORT service_count = 0;

  API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APINetworkServiceRef", "Called by task %03lu", CORE_GET_TASK_ID));

  network_id = ExtractNetworkIdFromNitTable( );
  /* NIT is a common table, given xconnection is not used */
  status = InitTableAccess(&access,
                           &section,
                           NIT,
                           network_id,
                           XCONNECTION_INVALID);

  if(status == OK)
  {
    do
    {
      status = BatNitServiceRef(section,
                                service_number,
                                service_type,
                                service_ref,
                                &service_count);

      if(status == OK)
      {
        break;
      }
      status = LocateNextSection(&access, &section);
    }while(status == OK);

    CloseTable(&access);
  }

  API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APINetworkServiceRef", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

  return(status);
}

/*******************************************************************************
 *
 *  Function Name : APINetworkServiceType
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS APINetworkServiceType(const SERVICE_REF *service_ref, UBYTE *service_type)
{
  STATUS status = NOT_OK;
  UBYTE *section;
  DB_ACCESS_CONTROL access;
  TID_EXTENSIONS tid_extensions = {0};

  API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APINetworkServiceType", "Called by task %03lu", CORE_GET_TASK_ID));

  /* NIT is a common table, given xconnection is not used */
  status = OpenTable(&access, NIT, NIT_TIMEOUT, XCONNECTION_INVALID);
  if(status == OK)
  {
      do
      {
          if(LocateFirstSection(&access, &section) == OK)
          {

              do
              {
                  status = BatNitServiceType(section, (SERVICE_REF *)service_ref, service_type);
                  if(status == OK)
                  {
                    break;
                  }

              }
              while(LocateNextSection(&access, &section) == OK);
          }
      }
      while((status != OK) && (LocateNextSubTable(&access, &tid_extensions) == OK));

      CloseTable(&access);
  }

  API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APINetworkServiceType", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

  return(status);
}

/****************************************************************************
 *
 *  Function Name : APIGetNITLinkageDescriptor
 *  Description   : This is a wrapper for GetNITLinkageDescriptor()
 *                  This function looks up the specified linkage type in the
 *                  NIT and then parses the linkage descriptor, if one is
 *                  present, and returns the contained service.
 *
 *  Arguments In  : network_id - network_id to look up in the NIT
 *                  linkage_type - linkage type to look for
 *                  private_data_buffer - buffer to receive any private data
 *                                        or NULL to ignore any private data
 *                  private_data_len - length of buffer
 *
 *  Modifies      : linkage_service - service specified in linkage descriptor
 *                  private_data_buffer - updated with any private data found
 *                  private_data_len - updated with actual number of bytes found
 *
 *  Returns       : OK if linkage descriptor was found else ERROR
 *
 ******************************************************************************/
STATUS APIGetNITLinkageDescriptor(USHORT       network_id,
                                  UBYTE        linkage_type,
                                  UBYTE*       private_data_buffer,
                                  USHORT*      private_data_len,
                                  SERVICE_REF* linkage_service)
{

    return  GetNITLinkageDescriptor(network_id,
                                    linkage_type,
                                    private_data_buffer,
                                    private_data_len,
                                    linkage_service);


}


/****************************************************************************
 *
 *  Function Name : GetNITLinkageDescriptor
 *  Description   : This function looks up the specified linkage type in the
 *                  NIT and then parses the linkage descriptor, if one is
 *                  present, and returns the contained service.
 *
 *  Arguments In  : network_id - network_id to look up in the NIT
 *                  linkage_type - linkage type to look for
 *                  private_data_buffer - buffer to receive any private data
 *                                        or NULL to ignore any private data
 *                  private_data_len - length of buffer
 *
 *  Modifies      : linkage_service - service specified in linkage descriptor
 *                  private_data_buffer - updated with any private data found
 *                  private_data_len - updated with actual number of bytes found
 *
 *  Returns       : OK if linkage descriptor was found else ERROR
 *
 ******************************************************************************/


STATUS GetNITLinkageDescriptor(USHORT       network_id,
                               UBYTE        linkage_type,
                               UBYTE*       private_data_buffer,
                               USHORT*      private_data_len,
                               SERVICE_REF* linkage_service)
{
    TID_EXTENSIONS tid_extensions = {0, 0, 0, EXTENSIONS_NONE};
    STATUS status = ERROR;
    UBYTE *section;
    DB_ACCESS_CONTROL access;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetNITLinkageDescriptor", "Called by task %03lu", CORE_GET_TASK_ID));
    if ((linkage_service != NULL) &&
        ((private_data_buffer == NULL) || (private_data_buffer != NULL && private_data_len != NULL)))
    {
        /* locate NIT sub-table based on network id */
        if(InitTableAccess(&access, &section, NIT, network_id, GetCommonXconnectionNumber()) == OK)
        {
            do
            {
                if (LocateFirstSection(&access, &section)==OK)
                {
                    do
                    {
                        status = ProcessBATNITLinkageDescriptor(section, linkage_type, private_data_buffer, private_data_len, linkage_service);
                    }while((status != OK) &&
                       (LocateNextSection(&access, &section) == OK));
                }
            }while((status != OK) &&
               (LocateNextSubTable(&access, &tid_extensions) == OK));

            CloseTable(&access);
        }

        if (status != OK)
        {
            status = ERROR;
        }
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetNITLinkageDescriptor", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : NetworkTableEnquiry
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS NetworkTableEnquiry(TABLE_ACCESS table_use)
{
  static DB_ACCESS_CONTROL access;
  STATUS status;

  if(table_use == COMMENCE)
  {
    status = OpenTable(&access, NIT, NIT_TIMEOUT, XCONNECTION_INVALID);
  }
  else
  {
    status = CloseTable(&access);
  }
  return(status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessGetDeliveryDescriptor
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ProcessGetDeliveryDescriptor(SERVICE_REF *transport_ref, UBYTE *section, DELIVERY_DESC *delivery)
{
  STATUS status = NOT_AVAILABLE;
  USHORT bits_processed = 0;
  USHORT transport_loop_length;
  DESCRIPTOR_HEAD desc;
  TRANSPORT_HEADER ts_head;
  BAT_NIT_HEADER b_n_head;
  ULONG num_of_delivery_desc=0;

  ExtractBatNitHeader(section, &bits_processed, &b_n_head);
  bits_processed = b_n_head.end_of_network_info;
  bits_processed += BITS_RESERVED_4;
  transport_loop_length = RetrieveThreeNibblesFromSection(section, &bits_processed);
  transport_loop_length = (USHORT)((transport_loop_length * BITS_IN_BYTE) + bits_processed);
  while((bits_processed < transport_loop_length) && (status != OK))
  {
    ExtractTransportStreamHeader(section, &bits_processed, &ts_head);

    if((ts_head.transport_stream_id == transport_ref->transport_stream_id) &&
       (ts_head.original_network_id == transport_ref->original_network_id))
    {
      while(bits_processed < ts_head.end_of_ts_descriptor)
      {
        ExtractDescriptorHeader(section, &bits_processed, &desc);
        status = ExtractDeliverySystemDescriptor(section, &bits_processed, delivery, &desc, TRUE,
                                                transport_ref->service_id, &num_of_delivery_desc, FALSE, UNKNOWN_NETWORK_ID, 0);

        if(status == OK)
        {
          if(delivery->tag != DT_ANALOGUE_CABLE_DELIVERY_SYSTEM)
          {
            break;
          }
          else
          {
            if(delivery->network.analogue_cable.service_id ==  transport_ref->service_id)
            {
              break;
            }
            else
            {
              status = NOT_AVAILABLE;
            }
          }
        }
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
 *  Function Name : ProcessGetFreqListDescriptor
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ProcessGetFreqListDescriptor(SERVICE_REF *transport_ref,
                                               UBYTE *section,
                                               DELIVERY_DESC *delivery,
                                               USHORT *num_of_freq,
                                               ULONG *freq_list)
{
  STATUS status = NOT_AVAILABLE;
  USHORT bits_processed = 0;
  USHORT transport_loop_length;
  DESCRIPTOR_HEAD desc;
  TRANSPORT_HEADER ts_head;
  BAT_NIT_HEADER b_n_head;

  ExtractBatNitHeader(section, &bits_processed, &b_n_head);
  bits_processed = b_n_head.end_of_network_info;
  bits_processed += BITS_RESERVED_4;
  transport_loop_length = RetrieveThreeNibblesFromSection(section, &bits_processed);
  transport_loop_length = (USHORT)((transport_loop_length * BITS_IN_BYTE) + bits_processed);

  while((bits_processed < transport_loop_length) && (status != OK))
  {
    ExtractTransportStreamHeader(section, &bits_processed, &ts_head);

    if((ts_head.transport_stream_id == transport_ref->transport_stream_id) &&
       (ts_head.original_network_id == transport_ref->original_network_id))
    {
      while(bits_processed < ts_head.end_of_ts_descriptor)
      {

        ExtractDescriptorHeader(section, &bits_processed, &desc);
#ifndef ENABLE_ISDBTb_SUPPORT
        if(delivery->tag == (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM)
        {
            status = ExtractT2FreqList(section, &bits_processed, delivery, &desc, num_of_freq, freq_list);
        }
        else
        {
            status = ExtractFreqListDescriptor(section, &bits_processed, delivery, &desc, num_of_freq, freq_list);
        }
#else
        if(delivery->tag == (UBYTE)DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM)
        {
            status = ExtractIsdbtbFreqList(section, &bits_processed, delivery, &desc, num_of_freq, freq_list);
        }
#endif /*! ENABLE_ISDBTb_SUPPORT */

        if(OK == status)
        {
          break;
        }
        /* else continue to search for this FLD */
        bits_processed = desc.end_of_descriptor;
      }

      /* Freq List Desc is found, so break from here. */
      break;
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
 *  Function Name : ExtractDeliverySystemDescriptor
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ExtractDeliverySystemDescriptor(UBYTE * section,
                                              USHORT *bits_processed,
                                              DELIVERY_DESC *delivery,
                                              DESCRIPTOR_HEAD *desc,
                                              BOOLEAN use_service_id,
                                              USHORT service_id,
                                              ULONG *num_of_delivery_desc,
                                              BOOLEAN parse_alternate_frequencies,
                                              USHORT network_id,
                                              UBYTE max_num_of_delivery_desc)
{
  STATUS status = NOT_AVAILABLE;
  UBYTE bit_info = 0;
  IP_DELIVERY  *currentIPDeliveryDesc = NULL;
  BOOLEAN isSourceAddressIncluded;
  UBYTE NoOfServices, ServiceCount =0;
  USHORT dvbserviceId;
  UBYTE skip_bits = 0;

  switch(delivery->tag)
  {
    case DT_SAT_DELIVERY_SYSTEM:
      if(f_local_region_bit == 0)
      {
        if((desc->tag == (UBYTE)DT_SAT_DELIVERY_SYSTEM) ||
           ((desc->tag == DT_DMV_SAT_DELIVERY_SYSTEM) &&
           (desc->length == 0x0B))||
           ((desc->tag == DT_DMV_S2_SAT_DELIVERY_SYSTEM) &&
           (desc->length == 0x0B)))
        {
          delivery->network.satellite.frequency = RetrieveLongFromSection(section, bits_processed);
          delivery->network.satellite.orbital_position = RetrieveShortFromSection(section, bits_processed);
          delivery->network.satellite.west_east_flag = RetrieveByteBitsFromSection(section, bits_processed,1);
          delivery->network.satellite.polarisation = RetrieveByteBitsFromSection(section, bits_processed,2);
          delivery->network.satellite.modulation = RetrieveByteBitsFromSection(section, bits_processed,5);
          delivery->network.satellite.symbol_rate = RetrieveLongBitsFromSection(section, bits_processed,28);
          delivery->network.satellite.FEC_inner = ConvertDVBFecInnerToCoreFecInner(RetrieveByteBitsFromSection(section, bits_processed,4));
          status = OK;
        }
      }
      else
      {
        if((desc->tag == DT_DMV_SAT_DELIVERY_SYSTEM) &&
           (desc->length == 0x0D))
        {
          USHORT desc_subtag_bits;

          desc_subtag_bits = (bits_processed[0] + (0x0b * 8));
          if((f_local_region_bit & RetrieveShortFromSection(section, &desc_subtag_bits)) != 0)
          {
            delivery->network.satellite.frequency = RetrieveLongFromSection(section, bits_processed);
            delivery->network.satellite.orbital_position = RetrieveShortFromSection(section, bits_processed);
            delivery->network.satellite.west_east_flag = RetrieveByteBitsFromSection(section, bits_processed,1);
            delivery->network.satellite.polarisation = RetrieveByteBitsFromSection(section, bits_processed,2);
            delivery->network.satellite.modulation = RetrieveByteBitsFromSection(section, bits_processed,5);
            delivery->network.satellite.symbol_rate = RetrieveLongBitsFromSection(section, bits_processed,28);
            delivery->network.satellite.FEC_inner = ConvertDVBFecInnerToCoreFecInner(RetrieveByteBitsFromSection(section, bits_processed,4));
            status = OK;
          }
          else
          {
              status = NO_DELIVERY_DESC_FOR_REGION;
          }
        }
        else if((desc->tag == DT_DMV_S2_SAT_DELIVERY_SYSTEM) &&
           (desc->length == 0x0D))
        {
          USHORT desc_subtag_bits;

          desc_subtag_bits = (bits_processed[0] + (0x0b * 8));
          if((f_local_region_bit & RetrieveShortFromSection(section, &desc_subtag_bits)) != 0)
          {
            delivery->network.satellite.frequency = RetrieveLongFromSection(section, bits_processed);
            delivery->network.satellite.orbital_position = RetrieveShortFromSection(section, bits_processed);
            delivery->network.satellite.west_east_flag = RetrieveByteBitsFromSection(section, bits_processed,1);
            delivery->network.satellite.polarisation = RetrieveByteBitsFromSection(section, bits_processed,2);
            delivery->network.satellite.modulation = RetrieveByteBitsFromSection(section, bits_processed,5);
            /*NDS Pilot factor is not supported from STB and Driver side, hence we will ignore this for the time being */
            /*DVB modulation system type which was used by the NDS is ignored here */
            delivery->network.satellite.modulation |= 0x04;
            delivery->network.satellite.symbol_rate = RetrieveLongBitsFromSection(section, bits_processed,28);
            delivery->network.satellite.FEC_inner = ConvertDVBFecInnerToCoreFecInner(RetrieveByteBitsFromSection(section, bits_processed,4));
            status = OK;
          }
          else
          {
              status = NO_DELIVERY_DESC_FOR_REGION;
          }
        }
        else if ((status == NOT_AVAILABLE) &&
                 ((desc->tag == DT_DMV_S2_SAT_DELIVERY_SYSTEM) || (desc->tag == DT_DMV_SAT_DELIVERY_SYSTEM) ||
                  (desc->tag == (UBYTE)DT_SAT_DELIVERY_SYSTEM)))
        {
          /* No delivery descriptor found for none of the region id. The execution can enter here for cases when
           * Region id set in Core is non-zero & NIT has delivery desc for region id 0 (ie, default del desc)
           */
           status = NO_DELIVERY_DESC_FOR_REGION;
        }
      }
      break;
    case DT_CABLE_DELIVERY_SYSTEM:
      if(f_local_region_bit == 0)
      {
        if((desc->tag == (UBYTE)DT_CABLE_DELIVERY_SYSTEM)
#ifdef CORE_SEARCH_DVB_AND_PRIVATE_DESCRIPTOR
        ||(desc->tag == DT_PRIVATE_CABLE_DELIVERY_SYSTEM)
#endif
          )
        {
          delivery->network.cable.frequency = RetrieveLongFromSection(section, bits_processed);
          bits_processed[0] += 12;
          delivery->network.cable.FEC_outer = RetrieveByteBitsFromSection(section, bits_processed,4);
          delivery->network.cable.modulation = RetrieveByteFromSection(section, bits_processed);
          delivery->network.cable.symbol_rate = RetrieveLongBitsFromSection(section, bits_processed,28);
          delivery->network.cable.FEC_inner = ConvertDVBFecInnerToCoreFecInner(RetrieveByteBitsFromSection(section, bits_processed,4));

          SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ExtractDeliverySystemDescriptor","fre=0x%x %d, Sym_rate:%x %d, QAM: %d, FEC_I:%d FEC_O:%d",
                                                                          delivery->network.cable.frequency,
                                                                          delivery->network.cable.frequency,
                                                                          delivery->network.cable.symbol_rate,
                                                                          delivery->network.cable.symbol_rate,
                                                                          delivery->network.cable.modulation,
                                                                          delivery->network.cable.FEC_inner,
                                                                          delivery->network.cable.FEC_outer));

          status = OK;
        }
      }
      else
      {
        if(desc->tag == DT_PRIVATE_CABLE_DELIVERY_SYSTEM)
        {
          USHORT desc_subtag_bits;

          desc_subtag_bits = (bits_processed[0] + (0x0b * 8));
          if((f_local_region_bit & RetrieveShortFromSection(section, &desc_subtag_bits)) != 0)
          {
            delivery->network.cable.frequency = RetrieveLongFromSection(section, bits_processed);
            bits_processed[0] += 12;
            delivery->network.cable.FEC_outer = RetrieveByteBitsFromSection(section, bits_processed,4);
            delivery->network.cable.modulation = RetrieveByteFromSection(section, bits_processed);
            delivery->network.cable.symbol_rate = RetrieveLongBitsFromSection(section, bits_processed,28);
            delivery->network.cable.FEC_inner = ConvertDVBFecInnerToCoreFecInner(RetrieveByteBitsFromSection(section, bits_processed,4));
            status = OK;
          }
          else
          {
              status = NO_DELIVERY_DESC_FOR_REGION;
          }
        }
      }
      break;

#ifdef ENABLE_ISDBTb_SUPPORT
    case DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM:
      status = ExtractIsdbtbDeliverySystemDescriptor(section, bits_processed, delivery, desc, num_of_delivery_desc, parse_alternate_frequencies, max_num_of_delivery_desc);
     break;
#else
    case DT_TERRESTRIAL_DELIVERY_SYSTEM:
      if(desc->tag == (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM)
      {
        delivery->network.terrestrial.frequency         = RetrieveLongFromSection(section, bits_processed);
        delivery->network.terrestrial.bandwidth         = RetrieveByteBitsFromSection(section, bits_processed,3);
        bits_processed[0] += 5; /* reserved */
        delivery->network.terrestrial.constellation     = RetrieveByteBitsFromSection(section, bits_processed,2);
        delivery->network.terrestrial.hierarchy_info    = RetrieveByteBitsFromSection(section, bits_processed,3);
        delivery->network.terrestrial.code_rate_hi      = RetrieveByteBitsFromSection(section, bits_processed,3);
        delivery->network.terrestrial.code_rate_lo      = RetrieveByteBitsFromSection(section, bits_processed,3);
        delivery->network.terrestrial.guard_interval    = RetrieveByteBitsFromSection(section, bits_processed,2);
        delivery->network.terrestrial.transmission_mode = RetrieveByteBitsFromSection(section, bits_processed,2);
        delivery->network.terrestrial.other_frequency_flag = RetrieveByteBitsFromSection(section, bits_processed,1);
        bits_processed[0] += 32; /* reserved */
        status = OK;
      }
      break;

    /*CQ771834: Changes in core for ATSC terrestrial (CJH)*/
    case DT_ATSC_TERRESTRIAL_DELIVERY_SYSTEM:
      if(desc->tag == (UBYTE)DT_ATSC_TERRESTRIAL_DELIVERY_SYSTEM)
      {
          delivery->network.atsc_terrestrial_delivery.frequency = RetrieveLongFromSection(section, bits_processed);
          delivery->network.atsc_terrestrial_delivery.modulation = RetrieveByteFromSection(section, bits_processed);
          status = OK;
      }
      break;

    case DT_T2_TERRESTRIAL_DELIVERY_SYSTEM:
      status = ExtractT2DeliverySystemDescriptor(section, bits_processed, delivery, desc, num_of_delivery_desc , parse_alternate_frequencies, network_id, max_num_of_delivery_desc);
    break;
#endif /* ENABLE_ISDBTb_SUPPORT */

    case DT_ANALOGUE_CABLE_DELIVERY_SYSTEM:
      if(desc->tag == DT_ANALOGUE_CABLE_DELIVERY_SYSTEM)
      {
        USHORT channel_number;

        delivery->network.analogue_cable.channel_number = 0;
        delivery->network.analogue_cable.service_id = RetrieveShortFromSection(section, bits_processed);

        if(f_local_region_bit == 0)
        {
          channel_number = RetrieveShortFromSection(section, bits_processed);
          delivery->network.analogue_cable.channel_number = channel_number;
          status = OK;
          break;
        }
        else
        {
          while(bits_processed[0] < desc->end_of_descriptor)
          {
            channel_number = RetrieveShortFromSection(section, bits_processed);
            if((f_local_region_bit & RetrieveShortFromSection(section, bits_processed)) != 0)
            {
              delivery->network.analogue_cable.channel_number = channel_number;
                  status = OK;
              break;
            }
          }
        }
      }
      break;
    case DT_IP_DELIVERY_SYSTEM:
    case DT_PRIVATE_IP_DELIVERY_SYSTEM:
      if(desc->tag == (UBYTE)DT_IP_DELIVERY_SYSTEM)
      {
        /* In Case of IP there is only one descriptor, where there is no private descriptor.
              this results in no seperate check for region_id 0 */
        if(f_local_region_bit == RetrieveShortFromSection(section, bits_processed))
        {
          currentIPDeliveryDesc = &delivery->network.ip;

          /*  The IP-Descriptor type is IP-address which needs to be set */
          currentIPDeliveryDesc->address_type = ADDRESS_TYPE_IP_ADDRESS;

          bits_processed[0] += 3; /* these 3 bits are reserved for future use */
          bit_info = RetrieveByteBitsFromSection(section, bits_processed, 3);
          if(!bit_info) /* if it is 0 then it is AV stream type. */
          {
            currentIPDeliveryDesc->stream_type = IP_STREAM_TYPE_AV;
          }
          else if(bit_info == 1)/* If it is set to one then it is ECM stream type. */
          {
            currentIPDeliveryDesc->stream_type = IP_STREAM_TYPE_ECM;
          }
          else /* Not Defined */
          {
              currentIPDeliveryDesc->stream_type = IP_STREAM_TYPE_RESERVED; /* not used */
          }
          /* Get the Address type that is IPv4 or IPv6 */
          bit_info = RetrieveByteBitsFromSection(section, bits_processed,1);
          if(!bit_info) /* If it is zero then it is IPv4 address format. */
          {
            /* Since destination address is going to be there protocol will be set in destination address.*/
            currentIPDeliveryDesc->address.ip_address.type = IPV4_ADDRESS_TYPE;
          }
          else /* It is an IPv6 address information. */
          {
            currentIPDeliveryDesc->address.ip_address.type = IPV6_ADDRESS_TYPE;
          }
          /* Check for the source address information */
          bit_info = RetrieveByteBitsFromSection(section, bits_processed, 1);

          /* Since it has source address we need to copy the source address information. */
          if(bit_info)
          {
            if(currentIPDeliveryDesc->address.ip_address.type == IPV4_ADDRESS_TYPE)
            {
                bits_processed[0] += BITS_IN_LONG; /* IPV4_ADDRESS size */
            }
            else
            {
                bits_processed[0] += 16 * BITS_IN_BYTE; /* IPV6_ADDRESS size */
            }
          }
          if(currentIPDeliveryDesc->address.ip_address.type == IPV4_ADDRESS_TYPE)
          {
            /* Convert address from network to presentation format. */
            currentIPDeliveryDesc->address.ip_address.address.IPv4_Address = ntohl(RetrieveLongFromSection(section, bits_processed));
          }
          else
          {
            /* Need  to handle IPv6 information. */
          }
          /* Copy The Destination port information into IPv6 address structure. */

          currentIPDeliveryDesc->port = RetrieveShortFromSection(section, bits_processed);

          status = OK;
        }
      }
      else if(desc->tag == (UBYTE)DT_PRIVATE_IP_DELIVERY_SYSTEM)
      {
            /* skip reading region bit. Region bit from NIT is not used in case of private ip delivery system.*/
            bits_processed[0] += BITS_IN_SHORT;

            bit_info = RetrieveByteBitsFromSection(section, bits_processed, 1);

            isSourceAddressIncluded = (BOOLEAN)RetrieveByteBitsFromSection(section, bits_processed, 1);

            NoOfServices = RetrieveByteBitsFromSection(section, bits_processed, 6);

            if(TRUE == use_service_id)
            {
                currentIPDeliveryDesc = &delivery->network.ip;

                currentIPDeliveryDesc->address_type = ADDRESS_TYPE_IP_ADDRESS;

                if(!bit_info) /* If it is zero then it is IPv4 address format. */
                {
                  currentIPDeliveryDesc->address.ip_address.type = IPV4_ADDRESS_TYPE;
                }
                else /* It is an IPv6 address information. */
                {
                  currentIPDeliveryDesc->address.ip_address.type = IPV6_ADDRESS_TYPE;
                }

                /* Calculated bits to be skipped once for each Unmatched Service Id. Not in while loop - for every time. */
                skip_bits = 8; /* skip the reserved & stream type */

                if( isSourceAddressIncluded )
                {
                    if(currentIPDeliveryDesc->address.ip_address.type)
                    {
                        skip_bits += (16 * BITS_IN_BYTE); /* skip ipv6 source addr 128 bits */
                    }
                    else
                    {
                        skip_bits += (BITS_IN_LONG); /* skip ipv4 source addr 32 bits */
                    }
                }

                /* Skip the Destination Address also as service id dint match */
                if(currentIPDeliveryDesc->address.ip_address.type)
                {
                    skip_bits += (16 * BITS_IN_BYTE); /* skip ipv6 Dest addr 128 bits */
                }
                else
                {
                    skip_bits += (BITS_IN_LONG); /* skip ipv4 Dest addr 32 bits */
                }
                /* Skip the port number, reserved and service bitrate i.e., (16 + 4 + 20) = 40 bits */
                skip_bits += 40;

                while(ServiceCount < NoOfServices)
                {
                    dvbserviceId = (USHORT)RetrieveShortFromSection(section, bits_processed);

                    /* ServiceID matches, extract the IP information */
                    if(dvbserviceId == service_id)
                    {
                        status = ExtractIPSrvcDelInfoFromPrivateIPDelSystemDesc(section, bits_processed, currentIPDeliveryDesc, isSourceAddressIncluded);
                        break; /* service information are identifed and stored on the delivery descriptor,  break the while */
                    }
                    else
                    {
                        bits_processed[0] += skip_bits;
                    }
                    ServiceCount++;
                }
            }
            else
            {
                /* copy service id info */
                for(ServiceCount = 0; (ServiceCount < NoOfServices); ServiceCount++)
                {
                    if( (*num_of_delivery_desc) < max_num_of_delivery_desc)
                    {
                        dvbserviceId = (USHORT)RetrieveShortFromSection(section, bits_processed);

                        currentIPDeliveryDesc = &delivery->network.ip;

                        currentIPDeliveryDesc->address_type = ADDRESS_TYPE_IP_ADDRESS;

                        if(!bit_info) /* If it is zero then it is IPv4 address format. */
                        {
                            currentIPDeliveryDesc->address.ip_address.type = IPV4_ADDRESS_TYPE;
                        }
                        else /* It is an IPv6 address information. */
                        {
                            currentIPDeliveryDesc->address.ip_address.type = IPV6_ADDRESS_TYPE;
                        }
                        status = ExtractIPSrvcDelInfoFromPrivateIPDelSystemDesc(section, bits_processed, currentIPDeliveryDesc, isSourceAddressIncluded);
                        (*num_of_delivery_desc)++;
                        delivery++;
                    }
                }
            }
      }
      break;
    /* if none of the above then definately
       an error for this version */
    default:
      status = ERROR;
      break;
  }

/* make sure point to end of descriptor */
  bits_processed[0] = desc->end_of_descriptor;
  return(status);
}

static STATUS ExtractIPSrvcDelInfoFromPrivateIPDelSystemDesc(UBYTE * section,
                                                                                          USHORT *bits_processed,
                                                                                          IP_DELIVERY  *ipDeliveryDesc,
                                                                                          BOOLEAN isSourceAddressIncluded)
{
    STATUS status = NOT_AVAILABLE;
    UBYTE bit_info = 0;

    bits_processed[0] += 5; /* these 5 bits are reserved */

    bit_info = RetrieveByteBitsFromSection(section, bits_processed, 3);

    if(!bit_info) /* if it is 0, it is AV stream type. */
    {
        ipDeliveryDesc->stream_type = IP_STREAM_TYPE_AV;
    }
    else if (bit_info == 1)/* If it is set to 1, it is ECM stream type. */
    {
        ipDeliveryDesc->stream_type = IP_STREAM_TYPE_ECM;
    }
    else
    {
        ipDeliveryDesc->stream_type = IP_STREAM_TYPE_RESERVED; /* not used */
    }

    if( isSourceAddressIncluded )
    {
        /* Based on the address type copy the IP-address information. */
        if(ipDeliveryDesc->address.ip_address.type) /* IPv6 */
        {
            bits_processed[0] += 16 * BITS_IN_BYTE; /* IPV6_ADDRESS size */
        }
        else /* IPv4 */
        {
            bits_processed[0] += BITS_IN_LONG; /* IPV4_ADDRESS size */
        }
    }

    /* Read the Destination Address */
    if(ipDeliveryDesc->address.ip_address.type)
    {
     /* IPV6 not handled */
    }
    else
    {
        ipDeliveryDesc->address.ip_address.address.IPv4_Address = ntohl(RetrieveLongFromSection(section, bits_processed));
        status = OK;
    }
    ipDeliveryDesc->port = RetrieveShortFromSection(section, bits_processed);

    bits_processed[0] += 4; /* skip the reserved bits */

    bits_processed[0] += 20; /* skip the service_bitrate bits */

  return(status);
}

/*******************************************************************************
 *
 *  Function Name : MatchDeliverySystemType
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS MatchDeliverySystemType(UBYTE * section, USHORT *bits_processed, UBYTE delivery_type,
                                USHORT network_id, ULONG *num_of_delivery_desc, DESCRIPTOR_HEAD *desc)
{
  STATUS status = NOT_AVAILABLE;
  DELIVERY_DESC delivery = {0};

  switch(delivery_type)
  {
    case DT_SAT_DELIVERY_SYSTEM:
      if(f_local_region_bit == 0)
      {
        if((desc->tag == (UBYTE)DT_SAT_DELIVERY_SYSTEM) ||
           ((desc->tag == (UBYTE)DT_DMV_SAT_DELIVERY_SYSTEM) &&
           (desc->length == DT_DMV_SAT_DELIVERY_SYSTEM_LENGTH))||
           ((desc->tag == (UBYTE)DT_DMV_S2_SAT_DELIVERY_SYSTEM) &&
           (desc->length == DT_DMV_S2_SAT_DELIVERY_SYSTEM_LENGTH)))
        {
          (*num_of_delivery_desc) ++;
          status = OK;
        }
      }
      else
      {
        if((desc->tag == (UBYTE)DT_DMV_SAT_DELIVERY_SYSTEM) &&
           (desc->length == 0x0D))
        {
          USHORT desc_subtag_bits;

          desc_subtag_bits = (bits_processed[0] + (0x0b * 8));
          if((f_local_region_bit & RetrieveShortFromSection(section, &desc_subtag_bits)) != 0)
          {
            (*num_of_delivery_desc) ++;
            status = OK;
          }
          else
          {
              status = NO_DELIVERY_DESC_FOR_REGION;
          }
        }
        else if((desc->tag == (UBYTE)DT_DMV_S2_SAT_DELIVERY_SYSTEM) &&
           (desc->length == 0x0D))
        {
          USHORT desc_subtag_bits;

          desc_subtag_bits = (bits_processed[0] + (0x0b * 8));
          if((f_local_region_bit & RetrieveShortFromSection(section, &desc_subtag_bits)) != 0)
          {
            (*num_of_delivery_desc) ++;
            status = OK;
          }
          else
          {
              status = NO_DELIVERY_DESC_FOR_REGION;
          }
        }

        if ((status == NOT_AVAILABLE) &&
                 ((desc->tag == (UBYTE)DT_DMV_S2_SAT_DELIVERY_SYSTEM)||
                  (desc->tag ==(UBYTE)DT_DMV_SAT_DELIVERY_SYSTEM) ||
                  (desc->tag == (UBYTE)DT_SAT_DELIVERY_SYSTEM)))
        {
          /* No delivery descriptor found for none of the region id. The execution can enter here for cases when
           * Region id set in Core is non-zero & NIT has delivery desc for region id 0 (ie, default del desc)
           */
           status = NO_DELIVERY_DESC_FOR_REGION;
        }

        if((UBYTE)DT_FREQUENCY_LIST == desc->tag)
        {
            GetAdditionalFrequencyDescriptorCount(bits_processed,
                                               desc->end_of_descriptor,
                                               section,
                                               CODING_TYPE_SATELLITE,
                                               num_of_delivery_desc);

          status = OK;
        }
      }
      break;

    case DT_CABLE_DELIVERY_SYSTEM:
      if(f_local_region_bit == 0)
      {
	  /*CQ-ULive01470433*/
        if((desc->tag == (UBYTE)DT_CABLE_DELIVERY_SYSTEM)
#ifdef CORE_SEARCH_DVB_AND_PRIVATE_DESCRIPTOR
        ||(desc->tag == DT_PRIVATE_CABLE_DELIVERY_SYSTEM)
#endif
        )
        {
          (*num_of_delivery_desc) ++;
          status = OK;
        }
      }
      else if(desc->tag == (UBYTE)DT_PRIVATE_CABLE_DELIVERY_SYSTEM)
      {

          USHORT desc_subtag_bits;

          desc_subtag_bits = (bits_processed[0] + (0x0b * 8));
          if((f_local_region_bit & RetrieveShortFromSection(section, &desc_subtag_bits)) != 0)
          {
            (*num_of_delivery_desc) ++;
            status = OK;
          }
          else
          {
              status = NO_DELIVERY_DESC_FOR_REGION;
          }
      }

      if((UBYTE)DT_FREQUENCY_LIST == desc->tag)
        {
         GetAdditionalFrequencyDescriptorCount(bits_processed,
                                               desc->end_of_descriptor,
                                               section,
                                               CODING_TYPE_CABLE,
                                               num_of_delivery_desc);

        status = OK;
      }
      break;

    case DT_TERRESTRIAL_DELIVERY_SYSTEM:
      if(desc->tag == (UBYTE)DT_TERRESTRIAL_DELIVERY_SYSTEM)
      {
        (*num_of_delivery_desc) ++;
        status = OK;
      }

      if((UBYTE)DT_FREQUENCY_LIST == desc->tag)
        {
         GetAdditionalFrequencyDescriptorCount(bits_processed,
                                      desc->end_of_descriptor,
                                      section,
                                      CODING_TYPE_TERRESTRIAL,
                                      num_of_delivery_desc);
        status = OK;
      }

      break;

    case DT_ANALOGUE_CABLE_DELIVERY_SYSTEM:
      if(desc->tag == (UBYTE)DT_ANALOGUE_CABLE_DELIVERY_SYSTEM)
      {
        USHORT service_id;
        USHORT channel_number;

        service_id = RetrieveShortFromSection(section, bits_processed);

        service_id = service_id; /*Used for future use*/
        if(f_local_region_bit == 0)
        {
          (*num_of_delivery_desc) ++;
          status = OK;
          break;
        }
        else
        {
          while(bits_processed[0] < desc->end_of_descriptor)
          {
            channel_number = RetrieveShortFromSection(section, bits_processed);
            channel_number = channel_number; /*Reserved for future use*/
            if((f_local_region_bit & RetrieveShortFromSection(section, bits_processed)) != 0)
            {
              (*num_of_delivery_desc) ++;
              status = OK;
              break;
            }
          }
        }
      }
      break;
    case DT_IP_DELIVERY_SYSTEM:
    case DT_PRIVATE_IP_DELIVERY_SYSTEM:
      if(desc->tag == (UBYTE)DT_IP_DELIVERY_SYSTEM)
      {
        /* In Case of IP there is only one descriptor, where there is no private descriptor.
          this results in no seperate check for region_id 0 */
        if(f_local_region_bit == RetrieveShortFromSection(section, bits_processed))
        {
          (*num_of_delivery_desc) ++;
          status = OK;
        }
      }    
     else if(desc->tag == (UBYTE)DT_PRIVATE_IP_DELIVERY_SYSTEM)
     {
        bits_processed[0] += BITS_IN_SHORT+2;
        *num_of_delivery_desc += RetrieveByteBitsFromSection(section, bits_processed, 6);       
         status = OK;
     }
      break;
    case DT_T2_TERRESTRIAL_DELIVERY_SYSTEM:
      if(desc->tag == (UBYTE)DT_EXTENSION_DESCRIPTOR)
      {
            delivery.tag = delivery_type;
            status = ExtractT2DeliverySystemDescriptor(section, bits_processed, &delivery, desc, num_of_delivery_desc, FALSE, network_id, 0);
      }
      break;

#ifdef ENABLE_ISDBTb_SUPPORT
    case DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM:
      delivery.tag = delivery_type;
      status = ExtractIsdbtbDeliverySystemDescriptor(section, bits_processed, &delivery, desc, num_of_delivery_desc, FALSE, 0);
      break;
#endif /*ENABLE_ISDBTb_SUPPORT*/

    /* if non of the above then definately
       an error for this version */
    default:
      status = ERROR;
      break;
  }

/* make sure point to end of descriptor */
  bits_processed[0] = desc->end_of_descriptor;
  return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetAdditionalFrequencyDescriptorCount
 *  Description   :
 *
 *  Parameters    : section :- Pointer to start of additional frequency
                        descriptor
                    coding_type :- DVB coding type caller is interested in
                    bits_processed :- Number of bits already processed in entire
                    section
                    num_of_delivery_desc :- out parameter to indicate, number of
                    FLD in section
 *  Changes       :
 *  Returns       : OK
 *                  NOT_OK
 *
 ******************************************************************************/
static void GetAdditionalFrequencyDescriptorCount(USHORT *bits_processed,
                                           const USHORT end_of_descriptor,
                                           UBYTE * section,
                                           const DVB_DELIVERY_CODING_TYPE coding_type,
                                           ULONG *num_of_delivery_desc)
{
    ULONG frequency = 0;
    DVB_DELIVERY_CODING_TYPE coding_type_in_section;
    UBYTE reserved_bits;

    /* CQ887616: To take care of empty descriptor*/
    if(*bits_processed < end_of_descriptor)
    {
        reserved_bits = RetrieveByteBitsFromSection(section, bits_processed, 6);
        coding_type_in_section = (DVB_DELIVERY_CODING_TYPE) RetrieveByteBitsFromSection(section, bits_processed, 2);
        reserved_bits = reserved_bits;

        if(coding_type == coding_type_in_section)
        {
            while( *bits_processed < end_of_descriptor)
            {
                /* parse the section and find the no of freq */
                frequency = RetrieveLongFromSection(section, bits_processed);
                frequency = frequency; /* Just to keep stupid compiler mouth shut*/
                (*num_of_delivery_desc) ++;
            }
        }
    }
    *bits_processed = end_of_descriptor;
}

/*******************************************************************************
 *
 *  Function Name : UpdateFreqListDescriptor
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS UpdateFreqListDescriptor(UBYTE * section,
                                          USHORT *bits_processed,
                                          TRANSPORT_HEADER *ts_header,
                                          DELIVERY_DESC *delivery,
                                          UBYTE actual_delivery_index,
                                          UBYTE *desc_counter,
                                          UBYTE max_num_of_delivery_desc,
                                          UBYTE *num_of_delivery_desc)
{
    STATUS status = DATA_NOT_AVAILABLE;
    DESCRIPTOR_HEAD desc_header = {0};
    ULONG frequency = 0;
    DVB_DELIVERY_CODING_TYPE coding_type;
    UBYTE reserved_bits;
    BOOLEAN max_num_of_desc_found;
    DELIVERY_DESC *delivery_info = NULL;

    max_num_of_desc_found = FALSE;

    while ( *bits_processed < ts_header->end_of_ts_descriptor)
    {
        /* loop to read all the descriptors in each transport stream */
        ExtractDescriptorHeader(section,bits_processed,&desc_header);

        /* Status is set to OK, if atleast one Freq List Descriptor is found. */
        if((UBYTE)DT_FREQUENCY_LIST == desc_header.tag)
        {
            status = OK;
            reserved_bits = RetrieveByteBitsFromSection(section, bits_processed, 6);
            coding_type = (DVB_DELIVERY_CODING_TYPE) RetrieveByteBitsFromSection(section, bits_processed, 2);

            reserved_bits = reserved_bits; /*Reserved for future use,
                                           just to keep compilers mouth shut*/

             while( *bits_processed < desc_header.end_of_descriptor)
             {
                  /* Parse the section and find the coding type & freq */
                  frequency = RetrieveLongFromSection(section, bits_processed);

                  /*
                   1. Match for the requested delivery type.
                   2. Copy the actual delivery and overwrite "current" frequency onto it.
                   */
                  delivery_info = &delivery[(*desc_counter)]; /* Just for readability & skipping warnings */

                  switch(delivery_info->tag)
                  {
                     case DT_SAT_DELIVERY_SYSTEM:
                        if(CODING_TYPE_SATELLITE == coding_type)
                        {
                           delivery_info = &delivery[(*desc_counter)];
                           (*desc_counter)++;
                           (*num_of_delivery_desc)++;
                           memcpy(delivery_info, &delivery[actual_delivery_index], sizeof(DELIVERY_DESC));
                           delivery_info->network.satellite.frequency = frequency;
                        }
                        break;

                     case DT_CABLE_DELIVERY_SYSTEM:
                        if(CODING_TYPE_CABLE == coding_type)
                        {
                           delivery_info = &delivery[(*desc_counter)];
                           (*desc_counter)++;
                           (*num_of_delivery_desc)++;
                           memcpy(delivery_info, &delivery[actual_delivery_index], sizeof(DELIVERY_DESC));
                           delivery_info->network.cable.frequency = frequency;
                        }
                        break;

                     case DT_TERRESTRIAL_DELIVERY_SYSTEM:
                        if(CODING_TYPE_TERRESTRIAL == coding_type)
                        {
                           delivery_info = &delivery[(*desc_counter)];
                           (*desc_counter)++;
                           (*num_of_delivery_desc)++;
                           memcpy(delivery_info, &delivery[actual_delivery_index], sizeof(DELIVERY_DESC));
                           delivery_info->network.terrestrial.frequency = frequency;
                        }
                        break;

                     /* Freq List is not supported for other / private descriptors in DVB. */
                     default:
                        break;
                  }

                  /* If max is reached, break. */
                  if ( (*num_of_delivery_desc) == max_num_of_delivery_desc)
                  {
                      max_num_of_desc_found = TRUE;
                      break;
                  }

             }
        }

        /* If max is reached, break. */
        if (max_num_of_desc_found == TRUE)
        {
            break;
        }

        *bits_processed = desc_header.end_of_descriptor;
    }   /* end of all the descriptors for this ts_id */

    return status;
}
#ifndef ENABLE_ISDBTb_SUPPORT
/*******************************************************************************
 *
 *  Function Name : ExtractFreqListDescriptor
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS ExtractFreqListDescriptor(UBYTE * section,
                                           USHORT *bits_processed,
                                           DELIVERY_DESC *delivery,
                                           DESCRIPTOR_HEAD *desc,
                                           USHORT *num_of_freq,
                                           ULONG *freq_list)
{
  STATUS status = NOT_AVAILABLE;
  ULONG frequency = 0;
  DVB_DELIVERY_CODING_TYPE coding_type;
  UBYTE reserved_bits;
  USHORT freq_index = 0;

  *num_of_freq = 0;

  if(desc->tag == (UBYTE)DT_FREQUENCY_LIST)
  {
      status = OK;
       /* Parse the section and find the coding type & freq */
       reserved_bits = RetrieveByteBitsFromSection(section, bits_processed, 6);

      reserved_bits = reserved_bits; /*reserved for future use just to keep compilers mouth shut*/
       coding_type = (DVB_DELIVERY_CODING_TYPE) RetrieveByteBitsFromSection(section, bits_processed, 2);
      while( *bits_processed < desc->end_of_descriptor)
      {
           frequency = RetrieveLongFromSection(section, bits_processed);

           /*
            1. Match for the requested delivery type.
            2. Copy the frequency.
            */

           switch(delivery->tag)
           {
              case DT_SAT_DELIVERY_SYSTEM:
                 if(CODING_TYPE_SATELLITE == coding_type)
                 {
                    freq_list[freq_index] = frequency;
                    freq_index ++;
                 }
                 break;

              case DT_CABLE_DELIVERY_SYSTEM:
                 if(CODING_TYPE_CABLE == coding_type)
                 {
                    freq_list[freq_index] = frequency;
                    freq_index ++;
                 }
                 break;

              case DT_TERRESTRIAL_DELIVERY_SYSTEM:
                 if(CODING_TYPE_TERRESTRIAL == coding_type)
                 {
                    freq_list[freq_index] = frequency;
                    freq_index ++;
                 }
                 break;

              /* Freq List is not supported for other / private descriptors in DVB. */
              default:
                 break;
           }

      }

      *num_of_freq = freq_index;
   }

  return status;
}
#endif /*! ENABLE_ISDBTb_SUPPORT */
/*******************************************************************************
 *
 *  Function Name : DVBSI_RegisterRegion
 *  Description   : Registers the region that the STB is in. Can be called by
 *                  the EPG (via APIRegisterRegion) or by the localisation process
 *
 *  Parameters    : USHORT region - region id 0-15
 *  Changes       : Nothing
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/

STATUS DVBSI_RegisterRegion(USHORT region)
{
    STATUS status = ERROR;

#ifdef NORTH_AMERICAN_CABLE
    DBM_PL_SET_REGION_ID pld;

    /* For NAC we want to set bit 0 if we're in region 0. This will ensure
     * that we look for a private cable delivery descriptor when parsing the
     * NIT.
     */

    if(region < SI_MAX_REGION_BIT)

#else

    if((region > 0) && (region < SI_MAX_REGION_BIT))

#endif
    {
        f_local_region_bit = (1 << region);

#ifdef NORTH_AMERICAN_CABLE
        /* inform Dbman that region id has been set so that we can start filtering
         * the OOB cfg sections.
         */
        pld.region_id = region;

        OSQEasyPost(&pld, sizeof(DBM_PL_SET_REGION_ID), DBM_EV_QUEUE, OSGetTaskID(), DBM_TASK, DBM_EV_SET_REGION_ID);
#endif

        status = OK;
    }
    else if (region == 0)
    {
        f_local_region_bit = 0;
        status = OK;
    }
    else
    {
        f_local_region_bit = 0;
    }
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : APIRegisterRegion
 *  Description   : Registers the region that the STB is in
 *
 *  Parameters    : USHORT region - region id 0-15
 *  Changes       : Nothing
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/

STATUS APIRegisterRegion(USHORT region)
{
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIRegisterRegion", "Called by task :%03lu", CORE_GET_TASK_ID));

    status = DVBSI_RegisterRegion(region);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIRegisterRegion", "Called by task :%03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}




#ifdef CORE_FUTURE_USE
/*******************************************************************************
 *
 *  Function Name : NitGetLocalRegionId
 *  Description   : Returns the local region number
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
static USHORT NitGetLocalRegionBit(void)
{
    USHORT region;

    OSEnterCritical();
    region = f_local_region_bit;
    OSExitCritical();

    return(region);
}
#endif /* CORE_FUTURE_USE */

/*******************************************************************************
 *
 *  Function Name : GetRegionID
 *  Description   : Returns the region ID set by application
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT GetRegionID(void)
{
    USHORT region_id;
    region_id = GetBitPositionInUshort(f_local_region_bit);
    return(region_id);
}

/*******************************************************************************
 *
 *  Function Name : MatchDeliveryDescriptor
 *  Description   : This function will open the NIT table and attempt to find
 *                : the transport stream id for a specific delivery descriptor.
 *
 *  Parameters    : DELIVERY_DESC *delivery     - delivery descriptor to match
 *                : SERVICE_REF *transport_ref  - service reference for delivery
 *
 *  Changes       : transport_ref
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN MatchDeliveryDescriptor(DELIVERY_DESC *delivery, SERVICE_REF *transport_ref)
{
    TID_EXTENSIONS tid_extensions;
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    BOOLEAN found_in_home = FALSE;
    BOOLEAN delivery_desc_found = FALSE;

    if(InitTableAccess(&access, &section, NIT, UNUSED_EXTENSION, GetCommonXconnectionNumber()) == OK)
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;
        do
        {
            if(LocateFirstSection(&access, &section) == OK)
            {
                do
                {
                    if(ProcessMatchDeliveryDescriptor(delivery, section, transport_ref) == OK)
                    {
                        /* Delivery descriptor found. But HOME TS (in NIT ACTUAL) is preffered. */
                        delivery_desc_found = TRUE;

                        if(section[0] == NIT_ACTUAL_TABLE_ID )
                        {
                            found_in_home = TRUE;
                        }
                    }
                }
                while((found_in_home == FALSE) &&
                      (LocateNextSection(&access, &section) == OK));
            }
        }
        while((found_in_home == FALSE) &&
               (LocateNextSubTable(&access, &tid_extensions) == OK));

        CloseTable(&access);
    }

    return(delivery_desc_found);
}

/*******************************************************************************
 *
 *  Function Name : ProcessMatchDeliveryDescriptor
 *  Description   : This function will examine a NIT and match the delivery
 *                : descriptor to a transport stream id
 *
 *  Parameters    : DELIVERY_DESC *delivery
 *                : UBYTE *section
 *                : SERVICE_REF *transport_ref
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ProcessMatchDeliveryDescriptor(DELIVERY_DESC *delivery, UBYTE *section, SERVICE_REF *transport_ref)
{
    STATUS status = NOT_AVAILABLE;
    USHORT bits_processed = 0;
    USHORT transport_loop_length;
    DESCRIPTOR_HEAD desc;
    TRANSPORT_HEADER ts_head;
    BAT_NIT_HEADER b_n_head;
    DELIVERY_DESC temp_delivery;
    UBYTE no_of_valid_lnbs;
    ULONG num_of_delivery_desc=0;

    ExtractBatNitHeader(section, &bits_processed, &b_n_head);

    bits_processed = b_n_head.end_of_network_info;
    bits_processed += BITS_RESERVED_4;
    transport_loop_length = RetrieveThreeNibblesFromSection(section, &bits_processed);
    transport_loop_length = ((transport_loop_length * BITS_IN_BYTE) + bits_processed);

    while((bits_processed < transport_loop_length) && (status != OK))
    {
        ExtractTransportStreamHeader(section, &bits_processed, &ts_head);

        temp_delivery.tag = delivery->tag;

        while((bits_processed < ts_head.end_of_ts_descriptor) && (status != OK))
        {
            ExtractDescriptorHeader(section, &bits_processed, &desc);

            if(ExtractDeliverySystemDescriptor(section, &bits_processed, &temp_delivery, &desc, FALSE, 0, &num_of_delivery_desc, FALSE, UNKNOWN_NETWORK_ID, 0) == OK)
            {
                switch(delivery->tag)
                {
                    case DT_SAT_DELIVERY_SYSTEM:

                    /*Comparing other parameters of delivery descriptor apart from FEC.
                    FEC- Not comparing FEC coz changing only FEC there cannot be more than one transponder*/

                    if(temp_delivery.network.satellite.frequency ==  delivery->network.satellite.frequency &&
                       temp_delivery.network.satellite.symbol_rate  ==  delivery->network.satellite.symbol_rate &&
                       temp_delivery.network.satellite.modulation ==  delivery->network.satellite.modulation&&
                       temp_delivery.network.satellite.polarisation ==  delivery->network.satellite.polarisation)
                    {


                        /* Orbital position and West-East flag - In few projects, if there is only one satellite, application doesnt care for
                        oribtal position value. So comparing only when more than one LNB is present*/
                        status = GetNumOfValidLNBs(&no_of_valid_lnbs);

                        if(no_of_valid_lnbs > 1 && status == OK)
                        {
                            if( temp_delivery.network.satellite.orbital_position ==   delivery->network.satellite.orbital_position &&
                                temp_delivery.network.satellite.west_east_flag  ==  delivery->network.satellite.west_east_flag)
                            {
                                status = OK;
                            }
                            else
                            {
                                status = NOT_OK;
                            }
                        }
                        else
                        {
                            status = OK;
                        }
                    }
                    break;

                    case DT_CABLE_DELIVERY_SYSTEM:
                        /* For cable boxes, FEC_inner & FEC_Outer are not essential parameters.
                         * While coming out of stand-by, Live NIT values and values sent along Manual-
                         * tune don't match when checked for FEC Inner & Outer.
                         */
                        if((temp_delivery.network.cable.frequency == delivery->network.cable.frequency) &&
                            (temp_delivery.network.cable.symbol_rate == delivery->network.cable.symbol_rate) &&
                            (temp_delivery.network.cable.modulation == delivery->network.cable.modulation) )
                        {
                            status = OK;
                        }
                        break;

                    case DT_TERRESTRIAL_DELIVERY_SYSTEM:
                        if(memcmp(&temp_delivery.network.terrestrial,
                                  &delivery->network.terrestrial,
                                  sizeof(TERRESTRIAL_DELIVERY)) == 0)
                        {
                            status = OK;
                        }
                        break;

                    case DT_ANALOGUE_CABLE_DELIVERY_SYSTEM:
                        if(memcmp(&temp_delivery.network.analogue_cable,
                                  &delivery->network.analogue_cable,
                                  sizeof(ANALOGUE_CABLE_DELIVERY)) == 0)
                        {
                            status = OK;
                        }
                        break;

                    case DT_T2_TERRESTRIAL_DELIVERY_SYSTEM:
                         if(memcmp(&temp_delivery.network.t2_terrestrial,
                                  &delivery->network.t2_terrestrial,
                                  sizeof(T2_TERRESTRIAL_DELIVERY)) == 0)
                         {
                             status = OK;
                         }
                        break;

#ifdef ENABLE_ISDBTb_SUPPORT
                    case DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM:
                        if(memcmp(&temp_delivery.network.isdb_tb_delivery,
                                  &delivery->network.isdb_tb_delivery,
                                  sizeof(ISDB_TERRESTRIAL_BRAZIL_DELIVERY)) == 0)
                        {
                            status = OK;
                        }
                        break;
#endif /*ENABLE_ISDBTb_SUPPORT*/

                    default:
                        break;
                }

                if(status == OK)
                {
                    transport_ref->transport_stream_id = ts_head.transport_stream_id;
                    transport_ref->original_network_id = ts_head.original_network_id;
                }
            }
            bits_processed = desc.end_of_descriptor;
        }

        bits_processed = ts_head.end_of_ts_descriptor;
    }

    return (status);
}

/****************************************************************************
 *
 *  Function Name   : NitProcessSsuLinkageDescriptor
 *  Description        : This function parses the linkage descriptor, if SSU linkage is present,
 *                             in the supplied NIT section then returns the contained.
 *
 *
 *  Arguments In    : section - NIT section
 *                            oui - Organisation Unique Identifier
 *                            stb_bca - STB identity from Build Configuration Area
 *
 *  Modifies            : linkage_service - service specified in linkage descriptor
 *
 *  Returns             : OK if linkage descriptor was found else ERROR
 *
 ******************************************************************************/

STATUS NitProcessSsuLinkageDescriptor (UBYTE *section, ULONG oui, RX_TYPE stb_bca,
                                    SERVICE_REF *linkage_service, USHORT *section_bits_processed)
{
    STATUS status = ERROR;
    USHORT bits_processed = 0;
    DESCRIPTOR_HEAD desc;
    BAT_NIT_HEADER b_n_head;
    UBYTE ird_list_loop_length;
    UBYTE ird_list_index = 0;
    UBYTE manufacturer_id = 0;
    UBYTE model_id = 0;
    UBYTE hardware_id = 0;
    SERVICE_REF zero_selector_service = {0};
    BOOLEAN zero_selector_link = FALSE;
    BOOLEAN bca_match_found = FALSE;
    UBYTE linkage_type = 0;

    /* skip header */
    ExtractBatNitHeader(section, &bits_processed, &b_n_head);
    if(*section_bits_processed == 0)
    {
        *section_bits_processed = bits_processed;
    }
    else
    {
        bits_processed = *section_bits_processed;
    }

    /* now look for a SSU linkage descriptor in the 1st descriptor loop */
    while (bits_processed < b_n_head.end_of_network_info)
    {
        ExtractDescriptorHeader(section, &bits_processed, &desc);

        if(desc.tag == (UBYTE)DT_LINKAGE)
        {
            linkage_service->transport_stream_id = RetrieveShortFromSection(section, &bits_processed);
            linkage_service->original_network_id = RetrieveShortFromSection(section, &bits_processed);
            linkage_service->service_id = RetrieveShortFromSection(section, &bits_processed);

            linkage_type = RetrieveByteFromSection(section, &bits_processed);

            /* Look for SSU linkage type */
            if (linkage_type == LT_SYSTEM_SOFTWARE_UPDATE)
            {
                    /* First byte is OUI_data_len */
                    if (RetrieveByteFromSection(section, &bits_processed) > 0)
                    {
                        /* Extract 3 bytes OUI value and compare with the configured one */
                        if (RetrieveThreeBytesFromSection (section, &bits_processed)== oui)
                        {
                            /* If we have got any zero selector length linkage descriptor, preserve the linkage service reference to use as second priority for update.
                              * If multiple descriptors present of this sort, then the first one is considered
                              */
                              /* reading ird_list_loop_length for BCA values */
                            if ((ird_list_loop_length = RetrieveByteFromSection(section, &bits_processed)) == 0)
                            {
                                if (zero_selector_link == FALSE)
                                {
                                    zero_selector_link = TRUE;
                                    zero_selector_service.transport_stream_id = linkage_service->transport_stream_id;
                                    zero_selector_service.original_network_id = linkage_service->original_network_id;
                                    zero_selector_service.service_id = linkage_service->service_id;
                                }
                            }
                            else
                            {
                                ird_list_index = 0;
                                while (ird_list_index < ird_list_loop_length)
                                {
                                    manufacturer_id = RetrieveByteFromSection(section, &bits_processed);
                                    model_id = RetrieveByteFromSection(section, &bits_processed);
                                    hardware_id = RetrieveByteFromSection(section, &bits_processed);

                                    if (((stb_bca.manufacturer_id == manufacturer_id) || (DEFAULT_MANUFACTURER_ID == manufacturer_id)) &&
                                        ((stb_bca.model_id == model_id) || (DEFAULT_MODEL_ID == model_id)) &&
                                        ((stb_bca.hardware_id == hardware_id) || (DEFAULT_HARDWARE_ID == hardware_id))
                                       )
                                    {
                                        bca_match_found = TRUE;
                                        status = OK;
                                        break;
                                    }

#ifdef ENHANCED_BOOTLOADER
                                    /*
                                     * comparing model_id_bl2 from STB Build Configuration Area(bca)
                                     * with model_id transmitted in stream for loader upgrade.
                                     */
                                    if (((stb_bca.manufacturer_id == manufacturer_id) || (DEFAULT_MANUFACTURER_ID == manufacturer_id)) &&
                                        ((stb_bca.model_id_bl2 == model_id) || (DEFAULT_MODEL_ID == model_id)) &&
                                        ((stb_bca.hardware_id == hardware_id) || (DEFAULT_HARDWARE_ID == hardware_id))
                                       )
                                    {
                                        bca_match_found = TRUE;
                                        status = OK;
                                        break;
                                    }
#endif /*ENHANCED_BOOTLOADER*/

                                    ird_list_index = ird_list_index + STB_IDENTITY_DATA_LENGTH;
                                }

                                if (bca_match_found == TRUE)
                                {
                                    break;
                                }

                            }
                        }
                    }

            } /* end if correct linkage type */
            else if(linkage_type == LT_LINKAGE_TYPE_91)  /* EMMless Download*/
            {
                status = ProcessLinkagetype_OCN_ForcedDownload(section, &bits_processed, &desc, stb_bca);
            }
            else if(linkage_type == LT_LINKAGE_TYPE_92)  /* EMMless Download */
            {
                status = ProcessLinkagetype_OCN_UserOptionDownload(section, &bits_processed, &desc, stb_bca);
            }
        }  /* end if linkage descriptor */

        bits_processed = desc.end_of_descriptor;

    } /* end while not end of 1st descriptor loop */

    /* There is no linkage which matches the STB's BCA so use Zero selector length descriptor if any */
    if ((bca_match_found == FALSE) && (zero_selector_link == TRUE))
    {
        linkage_service->transport_stream_id = zero_selector_service.transport_stream_id;
        linkage_service->original_network_id = zero_selector_service.original_network_id;
        linkage_service->service_id = zero_selector_service.service_id;
        status = OK;
    }

    *section_bits_processed = bits_processed;

    return (status);
}

/**************************************************************************************
*
*  Function Name : ExtractAllDeliveryDescriptors
*  Description   : Extracts all the delivery descriptors available in the given
*                  NIT section.
*  Parameters    :
*                  IN:
*                  UBYTE *section_data            : pointer to the actual section
*                    UBYTE max_num_of_delivery_desc : max number of descriptors
*                                                     requested by Application.
*                  OUT:
*                  DELIVERY_DESC *delivery_desc   : a pointer to the structure
*                                                   buffer to which the delviery
*                                                   descriptors are copied.
*                  IN/OUT:
*                    UBYTE *num_of_delivery_desc    : This contains the number of
*                                                   descriptors requested. On return
*                                                   it contains the actual number of
*                                                   descriptors copied.
*  Changes       : *num_of_delivery_desc
*                  *delivery_desc
**************************************************************************************/
static void ExtractAllDeliveryDescriptors(UBYTE *section_data, USHORT network_id, DELIVERY_DESC *delivery_desc,
                                          UBYTE max_num_of_delivery_desc,
                                          UBYTE *num_of_delivery_desc)
{
    STATUS loc_status = DATA_NOT_AVAILABLE;
    USHORT bytes_parsed, batnit_bits_processed;
    USHORT ts_loop_length;
    BOOLEAN max_num_of_desc_found;
    BAT_NIT_HEADER b_n_head;
    TRANSPORT_HEADER ts_head;
    DESCRIPTOR_HEAD desc_header;
    UBYTE actual_delivery_desc_index = 0;
    UBYTE desc_counter;
    UBYTE *batnit_section_data;
    ULONG num_of_frequencies_in_desc = 0;


    bytes_parsed = 0;
    desc_counter = *num_of_delivery_desc;
    max_num_of_desc_found = FALSE;
    num_of_frequencies_in_desc = (ULONG)*num_of_delivery_desc;


    ExtractBatNitHeader(section_data, &bytes_parsed, &b_n_head);
    bytes_parsed = b_n_head.end_of_network_info;
    bytes_parsed += BITS_RESERVED_4;
    ts_loop_length = RetrieveThreeNibblesFromSection(section_data, &bytes_parsed);
    ts_loop_length = (USHORT)((ts_loop_length * BITS_IN_BYTE) + bytes_parsed);

    while ((bytes_parsed < ts_loop_length) && (max_num_of_desc_found == FALSE))
    {
        /* Loop to read all the transport streams in this section. */
        ExtractTransportStreamHeader(section_data, &bytes_parsed, &ts_head);

        /* Backup the TS header to search for Freq list further. */
        batnit_section_data = section_data;
        batnit_bits_processed = bytes_parsed;

        while (bytes_parsed < ts_head.end_of_ts_descriptor)
        {
            /* loop to read all the descriptors in each transport stream */
            ExtractDescriptorHeader(section_data,&bytes_parsed,&desc_header);

            /* num_of_delivery_desc, parse_alternate_frequencies, network_id, max_num_of_delivery_desc parameters passed to
            below function are used only for DVBT2, since alternate frequencies are part of main DVBT2 delivery descriptor*/
            loc_status = ExtractDeliverySystemDescriptor(section_data, &bytes_parsed,
                                            &delivery_desc[desc_counter],
                                            &desc_header, FALSE, 0, &num_of_frequencies_in_desc,
                                            TRUE, network_id, max_num_of_delivery_desc);

            if(loc_status == OK)
            {
                if((delivery_desc->tag == (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM) ||
                  (delivery_desc->tag == (UBYTE)DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM) ||
                  (DT_PRIVATE_IP_DELIVERY_SYSTEM == desc_header.tag))
                {
                    desc_counter = (UBYTE)num_of_frequencies_in_desc;
                    (*num_of_delivery_desc) = (UBYTE)num_of_frequencies_in_desc;
                    if ( (*num_of_delivery_desc) >= max_num_of_delivery_desc)
                    {
                        max_num_of_desc_found = TRUE;
                        break;
                    }
                }
                else
                {
                    actual_delivery_desc_index = desc_counter;
                    desc_counter++;
                    (*num_of_delivery_desc) += 1;
                }

                if ( (*num_of_delivery_desc) == max_num_of_delivery_desc)
                {
                    max_num_of_desc_found = TRUE;
                    break;
                }
                if((delivery_desc->tag != (UBYTE)DT_T2_TERRESTRIAL_DELIVERY_SYSTEM) &&
                   (delivery_desc->tag != (UBYTE)DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM))
                {
                    /* CQ887616 */
                    loc_status = UpdateFreqListDescriptor(batnit_section_data,
                                                        &batnit_bits_processed,
                                                        &ts_head,
                                                        delivery_desc,
                                                        actual_delivery_desc_index,
                                                        &desc_counter,
                                                        max_num_of_delivery_desc,
                                                        num_of_delivery_desc);
                }

                if (loc_status == OK)
                {
                    if ( (*num_of_delivery_desc) == max_num_of_delivery_desc)
                    {
                        max_num_of_desc_found = TRUE;
                        break;
                    }
                }
            }

            bytes_parsed = desc_header.end_of_descriptor;
        }   /* end of all the descriptors for this ts_id */

        if (max_num_of_desc_found == TRUE)
        {
            break;
        }
    }  /* end of all ts_ids in this section */

}

/**************************************************************************************
 *
 *  Function Name : ExtractNumberOfDeliveryDescriptors
 *  Description   : Extracts the number delivery descriptors available in the given
 *                  NIT section.
 *                  IN:
 *                     USHORT network_id           : gives the network id for which
 *                                                   delivery descriptors are
 *                                                   requested.
 *                  IN:
 *                     UBYTE delivery_tag          : gives the delivery tag for which
 *                                                   delivery descriptors are
 *                                                   requested.
 *                  OUT:
 *                     ULONG *num_of_delivery_desc  : This contains the number of
 *                                                   descriptors requested.
 *  Changes       : *num_of_delivery_desc
 *                  *delivery_desc
**************************************************************************************/
static void ExtractNumberOfDeliveryDescriptors(UBYTE *section_data, UBYTE delivery_tag,
                        USHORT network_id, ULONG *num_of_delivery_desc)
{
    USHORT bytes_parsed;
    USHORT ts_loop_length;
    BOOLEAN max_num_of_desc_found;
    BAT_NIT_HEADER b_n_head;
    TRANSPORT_HEADER ts_head;
    DESCRIPTOR_HEAD desc_header;

    bytes_parsed = 0;
    max_num_of_desc_found = FALSE;

    ExtractBatNitHeader(section_data, &bytes_parsed, &b_n_head);
    bytes_parsed = b_n_head.end_of_network_info;
    bytes_parsed += BITS_RESERVED_4;
    ts_loop_length = RetrieveThreeNibblesFromSection(section_data, &bytes_parsed);
    ts_loop_length = (USHORT)((ts_loop_length * BITS_IN_BYTE) + bytes_parsed);

    while ((bytes_parsed < ts_loop_length) && (max_num_of_desc_found == FALSE))
    { /* Loop to read all the transport streams in this section. */
        ExtractTransportStreamHeader(section_data, &bytes_parsed, &ts_head);

        while (bytes_parsed < ts_head.end_of_ts_descriptor)
        {
            /* loop to read all the descriptors in each transport stream */
            ExtractDescriptorHeader(section_data,&bytes_parsed,&desc_header);

            /* 1) Check for DT_FREQ_LIST and 2) check for same TS and netwrk_id of DT_TERRES 3) populate list */
            MatchDeliverySystemType(section_data, &bytes_parsed,
                                            delivery_tag,
                                            network_id,
                                            num_of_delivery_desc,
                                            &desc_header);
            bytes_parsed = desc_header.end_of_descriptor;
        }   /* end of all the descriptors for this ts_id */
    }  /* end of all ts_ids in this section */
}

/*******************************************************************************
 *
 *  Function Name : GetAllDeliveryDescriptors
 *  Description   : Extracts all the delivery descriptors available in the given
 *                  NIT sub table.
 *  Parameters    :
 *                  IN:
 *                     USHORT network_id           : gives the network id for which
 *                                                   delivery descriptors are
 *                                                   requested.
 *                  OUT:
 *                     DELIVERY_DESC *delivery_desc: a pointer to the array of structures
 *                                                   buffer to which the delviery
 *                                                   descriptors are copied. The array
 *                                                   size should be same as the
 *                                                   num_of_delivery_desc
 *                                                   parameter.
 *                  IN/OUT:
 *                     UBYTE num_of_delivery_desc  : This contains the number of
 *                                                   descriptors requested. On return
 *                                                   it contains the actual number of
 *                                                   descriptors copied.This is the size
 *                                                   of the array of structures.
 *  Changes       : num_of_delivery_desc
 *  Returns       : OK                     : Successful call.
 *                  PARAMETER_ERROR        : Incorrect parameters
 *                  DATA_NOT_AVAILABLE     : Correct parameters but no descriptors
 *                                           available.
 *                  DB_TABLE_INVALID       : if the table params are invalid
 *                  DB_SUBTABLE_UNAVAILABLE: if the sub table with given params
 *                                           are not available.
 ******************************************************************************/
STATUS GetAllDeliveryDescriptors(USHORT network_id, DELIVERY_DESC *delivery_desc,
                              UBYTE *num_of_delivery_desc)
{
    STATUS status = DATA_NOT_AVAILABLE;
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    UBYTE *section_data = NULL;
    BOOLEAN required_sub_table_found;
    UBYTE max_num_of_delivery_desc;
    USHORT bits_processed; /* dummy variable to satisfy RetrieveShortFromSection() */

    if ( (delivery_desc != NULL) && (num_of_delivery_desc != NULL) && (*num_of_delivery_desc > 0))
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;
        /* we have to read 4th byte to read network id from the section data.
         * hence bits_processed has to set to indicate 3 bytes are read
         * which is equal to 24 bits */

        required_sub_table_found = FALSE;
        max_num_of_delivery_desc = *num_of_delivery_desc;
        *num_of_delivery_desc = 0x00;

        if (OpenTable(&access, NIT, NIT_TIMEOUT, XCONNECTION_INVALID) == OK)
        {
            if (LocateSubTable(&access, &tid_extensions) == OK)
            {
                do
                {  /* Loop through all sub tables */
                    if (LocateFirstSection(&access, &section_data) == OK)
                    {

                        /* we have to read 4th byte to read network id from the section data.
                         * hence bits_processed has to set to indicate 3 bytes are read
                         * which is equal to 24 bits */

                        bits_processed = 24;

                       if (RetrieveShortFromSection(section_data, &bits_processed) == network_id)
                       {
                           required_sub_table_found = TRUE;
                           do
                           {   /* Loop through all sections in this sub table */
                                ExtractAllDeliveryDescriptors(section_data,
                                                             network_id,
                                                             delivery_desc,
                                                             max_num_of_delivery_desc,
                                                             num_of_delivery_desc);
                           }while ((LocateNextSection(&access,&section_data) == OK) &&
                                   ( max_num_of_delivery_desc > *num_of_delivery_desc));
                       }
                    }
                } while((required_sub_table_found == FALSE) &&
                        (LocateNextSubTable(&access, &tid_extensions) == OK));
            }
            CloseTable(&access);
            if ((required_sub_table_found == TRUE) && (*num_of_delivery_desc > 0))
            {
                 status = OK;
            }
        }
    }
    else
    {
        status = PARAMETER_ERROR;
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : GetNumberOfDeliveryDescriptors
 *  Description   : Extracts all the delivery descriptors available in the given
 *                  NIT sub table.
 *  Parameters    :
 *                  IN:
 *                     USHORT network_id           : gives the network id for which
 *                                                   delivery descriptors are
 *                                                   requested.
 *                  IN:
 *                     UBYTE delivery_tag          : gives the delivery tag for which
 *                                                   delivery descriptors are
 *                                                   requested.
 *                  OUT:
 *                     ULONG *num_of_delivery_desc  : This contains the number of
 *                                                   descriptors requested.
 *  Changes       : num_of_delivery_desc
 *  Returns       : OK                     : Successful call.
 *                  PARAMETER_ERROR        : Incorrect parameters
 *                  DATA_NOT_AVAILABLE     : Correct parameters but no descriptors
 *                                           available.
 *                  DB_TABLE_INVALID       : if the table params are invalid
 *                  DB_SUBTABLE_UNAVAILABLE: if the sub table with given params
 *                                           are not available.
 ******************************************************************************/
STATUS GetNumberOfDeliveryDescriptors(USHORT network_id,
                                            UBYTE delivery_tag,
                                            ULONG *num_of_delivery_desc)

{
    STATUS status = DATA_NOT_AVAILABLE;
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    UBYTE *section_data = NULL;
    BOOLEAN required_sub_table_found;
    USHORT bits_processed; /* dummy variable to satisfy RetrieveShortFromSection() */

    tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;
    bits_processed = 24;
    /* we have to read 4th byte to read network id from the section data.
    * hence bits_processed has to set to indicate 3 bytes are read
    * which is equal to 24 bits */

    required_sub_table_found = FALSE;
    *num_of_delivery_desc = 0;

    if (OpenTable(&access, NIT, NIT_TIMEOUT, XCONNECTION_INVALID) == OK)
    {
      if (LocateSubTable(&access, &tid_extensions) == OK)
      {
          do
          {  /* Loop through all sub tables */
              if (LocateFirstSection(&access, &section_data) == OK)
              {

                /* we have to read 4th byte to read network id from the section data.
                 * hence bits_processed has to set to indicate 3 bytes are read
                 * which is equal to 24 bits */

                bits_processed = 24;

                 if (RetrieveShortFromSection(section_data, &bits_processed) == network_id)
                 {
                     required_sub_table_found = TRUE;
                     do
                     {  /* Loop through all sections in this sub table */
                        ExtractNumberOfDeliveryDescriptors(section_data,
                                          delivery_tag, network_id, num_of_delivery_desc);
                     }while (LocateNextSection(&access,&section_data) == OK);
                 }
              }
          } while((required_sub_table_found == FALSE) &&
                  (LocateNextSubTable(&access, &tid_extensions) == OK));
      }
      CloseTable(&access);
      if (required_sub_table_found == TRUE)
      {
           status = OK;
      }
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : GetAllTranspoders
 *  Description   : Get transpoders list for given original network id
 *
 *  Parameters    : IN:
 *                      USHORT network_id 
 *                                : Pass the network id for which 
 *                                  TP list is requested.
 *                  IN_OUT:
 *                      UBYTE *num_of_transponder_ids 
 *                                : Max number of TPs requested. On return
 *                                  it contains the actual number of TPs copied.
 *                  OUT:
 *                      USHORT *transponder_ids
 *                                : a pointer to the array buffer to which the
 *                                  transpoders values are copied. The array
 *                                  size should be same as the num_of_transponder_ids
 *                                  parameter. 
 *
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS GetAllTranspoders(USHORT network_id, UBYTE *num_of_transponder_ids, USHORT *transponder_ids)
{
    STATUS status = DATA_NOT_AVAILABLE;
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions;
    UBYTE *section_data = NULL;
    BOOLEAN required_sub_table_found = FALSE;
    USHORT bits_processed = 0;
    UBYTE max_num_of_transponders_ids;
    
    if ( (num_of_transponder_ids != NULL) && (transponder_ids != NULL))
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;
        /* we have to read 4th byte to read network id from the section data.
         * hence bits_processed has to set to indicate 3 bytes are read
         * which is equal to 24 bits */

        required_sub_table_found = FALSE;
        max_num_of_transponders_ids = *num_of_transponder_ids;
        *num_of_transponder_ids = 0x00;

        if (OpenTable(&access, NIT, NIT_TIMEOUT, XCONNECTION_INVALID) == OK)
        {
            if (LocateSubTable(&access, &tid_extensions) == OK)
            {
                do
                {  /* Loop through all sub tables */
                    if (LocateFirstSection(&access, &section_data) == OK)
                    {
                        /* we have to read 4th byte to read network id from the section data.
                         * hence bits_processed has to set to indicate 3 bytes are read
                         * which is equal to 24 bits */

                       bits_processed = 24;
                       if (RetrieveShortFromSection(section_data, &bits_processed) == network_id)
                       {
                           required_sub_table_found = TRUE;
                           do
                           {   /* Loop through all sections in this sub table */
                                bits_processed = 24;

                                if (RetrieveShortFromSection(section_data, &bits_processed) == network_id)
                                {
                                    ExtractAllTranspoderValues(section_data, transponder_ids, max_num_of_transponders_ids, num_of_transponder_ids);
                                }
                           }while ((LocateNextSection(&access,&section_data) == OK)  &&
                                    ( max_num_of_transponders_ids > *num_of_transponder_ids));
                       }
                    }
                }while((required_sub_table_found == FALSE) &&
                        (LocateNextSubTable(&access, &tid_extensions) == OK));
            }
            CloseTable(&access);
            if ((required_sub_table_found == TRUE) && (*num_of_transponder_ids > 0))
            {
                 status = OK;
            }
        }
    }
    else
    {
        status = PARAMETER_ERROR;
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ExtractAllTranspoderValues
 *  Description   : Get all TS from NIT table.
 *  Parameters    : IN:
 *                      UBYTE *section_data 
 *                                  NIT section data
 *                      USHORT *max_num_of_transponders_ids 
 *                                : Max number of TPs requested.
 *                  OUT:
 *                      USHORT *transponder_ids
 *                                : a pointer to the array buffer to which the
 *                                  transpoders values are copied. The array
 *                                  size should be same as the num_of_transponders
 *                                  parameter. 
 *                      USHORT *num_of_transponder_ids 
 *                                  : it contains the actual number of TPs copied.
 *  Changes       : None
 *  Returns       : BOOLEAN
 ******************************************************************************/
static void ExtractAllTranspoderValues(UBYTE *section_data, USHORT *transponder_ids, UBYTE max_num_of_transponders_ids, UBYTE *num_of_transponder_ids)
{
    USHORT bytes_parsed = 0;
    BAT_NIT_HEADER b_n_head;
    TRANSPORT_HEADER ts_head;
    USHORT ts_loop_length = 0;
    static USHORT enter_cnt = 0;

    ExtractBatNitHeader(section_data, &bytes_parsed, &b_n_head);
    bytes_parsed = b_n_head.end_of_network_info;
    bytes_parsed += BITS_RESERVED_4;
    ts_loop_length = RetrieveThreeNibblesFromSection(section_data, &bytes_parsed);
    ts_loop_length = (USHORT)((ts_loop_length * BITS_IN_BYTE) + bytes_parsed);

    while (bytes_parsed < ts_loop_length)
    {
        /* Loop to read all the transport streams in this section. */
        ExtractTransportStreamHeader(section_data, &bytes_parsed, &ts_head);
        transponder_ids[*num_of_transponder_ids] = ts_head.transport_stream_id;
        (*num_of_transponder_ids)++;
        bytes_parsed = ts_head.end_of_ts_descriptor;

        /* break if requested number of transpoders are copied */
        if ((*num_of_transponder_ids) == max_num_of_transponders_ids)
        {
            break;
        }
    }  /* end of all ts_ids in this section */
}

/*******************************************************************************
 *
 *  Function Name : IsNITActualAvailable
 *  Description   : Checks if NIT Actual is acquired by opening the NIT table.
 *  Parameters    :
 *                  IN:None
 *                  OUT:None
 *                  IN/OUT:None
 *  Changes       : None
 *  Returns       : BOOLEAN
 ******************************************************************************/
BOOLEAN IsNITActualAvailable(void)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section = NULL;
    BOOLEAN ret_stat = FALSE;
    STATUS status = NOT_OK;
    TID_EXTENSIONS tid_extensions = { 0, 0, 0, EXTENSIONS_NONE };

    status = InitTableAccess(&access, &section, NIT, UNUSED_EXTENSION, GetCommonXconnectionNumber());

    if ( status  == OK)
    {
        while ( status == OK )
        {
            if ( GetTableIdOfSubTable(access.sub_table) == NIT_ACTUAL_TABLE_ID )
            {
                ret_stat = TRUE;
                break;
            }

            status = LocateNextSubTable(&access, &tid_extensions );
        }

        CloseTable(&access);
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IsNITActualAvailable", "returns: %d", ret_stat));

    return ret_stat;
}

/*******************************************************************************
 *
 *  Function Name : ProcessLinkagetype_OCN_ForcedDownload
 *  Description   : Processess the LINKAGE_TYPE_91 descriptor acquired from NIT.
 *                   linkage type 91 is the linkage type descriptor with a value 0x91
 *                    exclusively used by OCN
 *  Parameters    : UBYTE *section          IN
 *                : USHORT *bits_processed  IN/OUT
 *                : DESCRIPTOR_HEAD *desc   IN
 *                : RX_TYPE stb_bca         IN
 *                : Changes       : bits_processed
 *  Returns       : STATUS        :  ERROR / OK
 ******************************************************************************/

static STATUS ProcessLinkagetype_OCN_ForcedDownload(UBYTE *section, USHORT *bits_processed,
                                                     DESCRIPTOR_HEAD *desc, RX_TYPE stb_bca)
{

    /**********************************************************************
        * Down load linkage descriptor format
        * Syntax                                   No of bits   Identifier
        *
        * descriptor_tag                                8        Uimsbf
        * descriptor_length                             8        Uimsbf
        * transport_stream_id                           16       Uimsbf
        * original_network_id                           16       Uimsbf
        * service_id                                    16       Uimsbf
        * linkage_type                                  8        Uimsbf
        * if(linkage_type == 0x91) {
        * manufacturer_id                               16       Uimsbf
        * hw_model                                      16       Uimsbf
        * hw_version                                    16       Uimsbf
        * sw_model                                      16       Uimsbf
        * sw_version                                    16       Uimsbf
        * private_id                                    32       Uimsbf
        * start_time                                    40       Uimsbf
        *  }
        * NOTE: No need to use private_id and start_time
       *********************************************************************/


    STATUS status = ERROR;
    OCN_LINKAGE_PARAMS linkage_params = {0};
    UBYTE  bytes_parsed = 0;
    SOFTWARE_VERSION software_version = {0};
    DLD_PL_INSTRUCT_DLD payload =
    {
       {
            {0, 0, 0, 0, 0},
             0, 0, 0, 0, 0
       }
    };


    /* bytes parsed includes transport stream id(2 bytes), network id(2 bytes), service id(2 bytes)
       and the linkage type(1 byte) parsed */

    bytes_parsed += 7;
    while (bytes_parsed < desc->length)
    {
        linkage_params.manufacturer_id = RetrieveShortFromSection(section, bits_processed);
        linkage_params.hw_model        = RetrieveShortFromSection(section, bits_processed);
        linkage_params.hw_version      = RetrieveShortFromSection(section, bits_processed);
        linkage_params.sw_model        = RetrieveShortFromSection(section, bits_processed);
        linkage_params.sw_version      = RetrieveShortFromSection(section, bits_processed);

        bits_processed[0]  += BITS_IN_LONG;                   /* Skip Private_id */
        bits_processed[0]  += BITS_IN_START_TIME;            /* Skip Start Time */

        /* The bytes parsed includes the  manufacturer id (2 bytes), hw_model
           (2 bytes), hw_version (2 bytes), sw_model(2 bytes), sw_version(2 bytes), start time( 5 bytes)
           and private ID (4 bytes) */

        bytes_parsed += 19;

        if ((stb_bca.manufacturer_id == (UBYTE)linkage_params.manufacturer_id) &&
              (stb_bca.model_id == (UBYTE)linkage_params.hw_model) &&
                (stb_bca.hardware_id == (UBYTE)linkage_params.hw_version)
            )
        {

           if(linkage_params.sw_version != 0)
            {
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
                if(GetSoftwareVersionNumber(&software_version,NULL,NULL) == TRUE)
#else
                if(GetSoftwareVersionNumber(&software_version,NULL) == TRUE)
#endif
                {
                    if(linkage_params.sw_version != software_version.main_software_version)
                    {

                        payload.info.user_acceptance      = (UBYTE)IMMEDIATE_COMMENCEMENT;  /* force download*/
                        payload.info.new_ird_core_version = linkage_params.sw_version;
                        payload.info.switch_on_completion = (UBYTE)SWITCH_ON_COMPLETION_TRUE;
                        payload.info.download_type        = RESIDENT_APPLICATION_SOFTWARE_DOWNLOAD;
                        OSQPostPayload(DLD_EV_QUEUE, DLD_EV_INSTRUCT_DLD, &payload, sizeof(payload));
                        status = OK;
                        break;
                    }
                }
             }  /* sw_version != 0 */
        }
    }
 return status;

 }
 /*******************************************************************************
  *
  *  Function Name : ProcessLinkagetype_OCN_UserOptionDownload
  *  Description   : Processess the LINKAGE_TYPE_92 descriptor acquired from NIT.
  *                   linkage type 92 is the linkage type descriptor with a value 0x92
  *                    exclusively used by OCN
  *  Parameters    : UBYTE *section            IN
  *                : USHORT *bits_processed    IN/OUT
  *                : DESCRIPTOR_HEAD *desc     IN
  *                : RX_TYPE stb_bca           IN
  *                : Changes       : bits_processed
  *  Returns       : STATUS          ERROR / OK
  ******************************************************************************/

static STATUS ProcessLinkagetype_OCN_UserOptionDownload(UBYTE *section, USHORT *bits_processed,
                                                          DESCRIPTOR_HEAD *desc, RX_TYPE stb_bca)
{

    /**********************************************************************
        * Down load linkage descriptor format
        * Syntax                                   No of bits   Identifier
        *
        * descriptor_tag                                8        Uimsbf
        * descriptor_length                             8        Uimsbf
        * transport_stream_id                           16       Uimsbf
        * original_network_id                           16       Uimsbf
        * service_id                                    16       Uimsbf
        * linkage_type                                  8        Uimsbf
        * if(linkage_type == 0x92) {
        * manufacturer_id                               16       Uimsbf
        * hw_model                                      16       Uimsbf
        * hw_version                                    16       Uimsbf
        * sw_model                                      16       Uimsbf
        * sw_version                                    16       Uimsbf
        * private_id                                    32       Uimsbf
        * down_load_mode_flag                           8        Uimsbf
        * down_load_group_count                         8        Uimsbf
        * for(j=0; j<down_load_group_count; j++){
        *   serial_number_start                         64       bslbf
        *   serial_number_end                           64       bslbf
        *  }
        * start_time                                    40       Uimsbf
        * }
        *
        * NOTE: No need to use private_id and start_time
       *********************************************************************/

    STATUS status = ERROR;
    OCN_LINKAGE_PARAMS linkage_params = {0};
    SERIAL_NUMBER start_serial_no = {0x00, 0x00};
    SERIAL_NUMBER end_serial_no   = {0x00, 0x00};
    ULONG  serial_number = 0;
    BYTE  count = 0;
    UBYTE download_mode_flag = 0;
    UBYTE download_group_count = 0;
    BOOLEAN bca_match_found = FALSE;
    UBYTE  bytes_parsed = 0;
    SOFTWARE_VERSION software_version = {0};
    DLD_PL_INSTRUCT_DLD payload =
    {
       {
            {0, 0, 0, 0, 0},
             0, 0, 0, 0, 0
       }
    };


    /* bytes parsed includes transport stream id(2 bytes), network id(2 bytes), service id(2 bytes)
       and the linkage type(1 byte) parsed */
    bytes_parsed += 7;
    while (bytes_parsed < desc->length)
    {
        linkage_params.manufacturer_id = RetrieveShortFromSection(section, bits_processed);
        linkage_params.hw_model        = RetrieveShortFromSection(section, bits_processed);
        linkage_params.hw_version      = RetrieveShortFromSection(section, bits_processed);
        linkage_params.sw_model        = RetrieveShortFromSection(section, bits_processed);
        linkage_params.sw_version      = RetrieveShortFromSection(section, bits_processed);

        bits_processed[0]  += BITS_IN_LONG;  /* Skip Private_id*/
        download_mode_flag   = RetrieveByteFromSection(section, bits_processed);
        download_group_count = RetrieveByteFromSection(section, bits_processed);

        payload.info.user_acceptance = 0xFF;
        payload.info.new_ird_core_version = linkage_params.sw_version;
        payload.info.switch_on_completion = (UBYTE)SWITCH_ON_COMPLETION_TRUE;   /* switch on completion*/
        payload.info.download_type        = RESIDENT_APPLICATION_SOFTWARE_DOWNLOAD;

        GetIrdCaNumber(&serial_number);

        /* The bytes parsed includes the  manufacturer id (2 bytes), hw_model
           (2 bytes), hw_version (2 bytes), sw_model(2 bytes), sw_version(2 bytes), download_mode_flag(1 byte),
           download_group_count (1 byte) and  private ID (4 bytes) */

        bytes_parsed += 16;

        if ((stb_bca.manufacturer_id == (UBYTE)linkage_params.manufacturer_id) &&
              (stb_bca.model_id == (UBYTE)linkage_params.hw_model) &&
              (stb_bca.hardware_id == (UBYTE)linkage_params.hw_version)
            )
        {

             for ( count = 0; count < download_group_count; count++)
             {
                  start_serial_no.msb = RetrieveLongFromSection(section, bits_processed);
                  start_serial_no.lsb = RetrieveLongFromSection(section, bits_processed);
                  end_serial_no.msb   = RetrieveLongFromSection(section, bits_processed);
                  end_serial_no.lsb   = RetrieveLongFromSection(section, bits_processed);

                  /* The bytes parsed includes the start serial number (8 bytes) and end serial nuber(8 bytes) */

                  bytes_parsed += 16;

                  if(linkage_params.sw_version != 0)
                  {
#ifdef ENABLE_BSLCOMM_DEVICE_SUPPORT
                       if(GetSoftwareVersionNumber(&software_version,NULL,NULL) == TRUE)
#else
                       if(GetSoftwareVersionNumber(&software_version,NULL) == TRUE)
#endif
                       {
                            if( linkage_params.sw_version != software_version.main_software_version)
                            {
                                /* Serial number used by NDS is 32 bits where as for OCN it is 64 bits
                                   hence comparision is for 32 bits */
                                if ( serial_number >= start_serial_no.lsb && serial_number <= end_serial_no.lsb)
                                {
                                     if(download_mode_flag == 0)
                                     {
                                          payload.info.user_acceptance      = (UBYTE)GET_USER_PERMISSION;         /* In normal mode */
                                     }
                                     else if(download_mode_flag == 1)
                                     {
                                          payload.info.user_acceptance      = (UBYTE)IMMEDIATE_COMMENCEMENT;     /* In forced mode*/
                                     }
                                     if ( payload.info.user_acceptance != 0xFF)
                                     {
                                           OSQPostPayload(DLD_EV_QUEUE, DLD_EV_INSTRUCT_DLD, &payload, sizeof(payload));
                                           bca_match_found = TRUE;
                                           status = OK;
                                           break;
                                     }
                                } /* serial number */
                            }
                       }
                  }  /* software version !=0 */
              }
          }
          else
          {    /* Need to skip  start serial = 64 bits end serial no = 64 bits for download_group_count times*/
               bits_processed[0] += ((BITS_IN_LONG + BITS_IN_LONG + BITS_IN_LONG + BITS_IN_LONG) * download_group_count);
               /* bytes parsed includes start serial no (8 bytes) and end serial no (8 bytes need to skip
                  download_group_count times)*/
               bytes_parsed += (UBYTE)( 16 * download_group_count);
          }
          bytes_parsed  += BYTES_IN_START_TIME;   /* Skip Start Time*/
          if (bca_match_found == TRUE)
          {
             break;
          }
     }
    return status;
 }

#ifdef CORE_DVBT2_SUPPORT
/*******************************************************************************
*
*  Function Name : ExtractT2TransmissionParams
*  Description   : extracts DVB-T2 transmissions parameters
*
*  Parameters    : delivery, section, bits_processed
*  Changes       : bits_processed
*  Returns       : none
*
******************************************************************************/
static STATUS ExtractT2TuningParams(UBYTE * section, USHORT *bits_processed, DELIVERY_DESC *delivery,
                                     DELIVERY_DESC *temp_delivery, DESCRIPTOR_HEAD *desc, ULONG *num_of_delivery_desc,
                                     BOOLEAN parse_alternate_frequencies , UBYTE max_num_of_delivery_desc)
{
    STATUS status = NOT_AVAILABLE;
    BOOLEAN tfs_flag = FALSE;
    UBYTE frequency_loop_length = 0;
    UBYTE frequencies_in_current_desc = 0;

    ExtractT2TransmissionParams(temp_delivery, section, bits_processed);
    tfs_flag = (BOOLEAN)RetrieveByteBitsFromSection(section, bits_processed,1);
    while(bits_processed[0] < desc->end_of_descriptor)
    {
        /*Extract cell id */
        (void)RetrieveShortFromSection(section, bits_processed);
        if(tfs_flag == TRUE)
        {
            frequency_loop_length = RetrieveByteFromSection(section, bits_processed);
            while(frequency_loop_length >= MIN_FREQUENCY_LOOP_LENGTH)
            {
                /* TBD: handle tfs frequencies!!!*/
                temp_delivery->network.t2_terrestrial.frequency      = RetrieveLongFromSection(section, bits_processed);
                if((parse_alternate_frequencies == TRUE) && ((*num_of_delivery_desc) <  max_num_of_delivery_desc))
                {
                    memcpy(&delivery[frequencies_in_current_desc], temp_delivery, sizeof(DELIVERY_DESC));
                }
                else if((parse_alternate_frequencies == FALSE) && (frequencies_in_current_desc == 0))
                {
                    memcpy(delivery, temp_delivery, sizeof(DELIVERY_DESC));
                }
                (*num_of_delivery_desc)++;
                frequencies_in_current_desc++;
                frequency_loop_length -= MIN_FREQUENCY_LOOP_LENGTH;
                status = OK;
            }
        }
        else
        {
            /* Extract single frequency*/
            temp_delivery->network.t2_terrestrial.frequency      = RetrieveLongFromSection(section, bits_processed);
            if((parse_alternate_frequencies == TRUE) && ((*num_of_delivery_desc) <  max_num_of_delivery_desc))
            {
                memcpy(&delivery[frequencies_in_current_desc], temp_delivery, sizeof(DELIVERY_DESC));
            }
            else if((parse_alternate_frequencies == FALSE) && (frequencies_in_current_desc == 0))
            {
                memcpy(delivery, temp_delivery, sizeof(DELIVERY_DESC));
            }
            else
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ExtractT2TuningParams", "Nothing to Copy"));
            }

            (*num_of_delivery_desc)++;
            frequencies_in_current_desc++;
            status = OK;
            XCONN_LEVEL1_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ExtractT2TuningParams", "*num_of_deliveries=%d freq=0x%x",
                                                                                *num_of_delivery_desc, temp_delivery->network.t2_terrestrial.frequency));
        }
        ExtractT2TranposerFrequencyList(section, bits_processed);
    }
    return status;
}

/*******************************************************************************
*
*  Function Name : ExtractT2TransmissionParams
*  Description   : extracts DVB-T2 transmissions parameters
*
*  Parameters    : delivery, section, bits_processed
*  Changes       : bits_processed
*  Returns       : none
*
******************************************************************************/
static STATUS ExtractT2DeliverySystemDescriptor(UBYTE * section, USHORT *bits_processed, DELIVERY_DESC *delivery,
                                                DESCRIPTOR_HEAD *desc, ULONG *num_of_delivery_desc,
                                                BOOLEAN parse_alternate_frequencies, USHORT network_id,
                                                UBYTE max_num_of_delivery_desc)
{
    STATUS status = NOT_AVAILABLE;
    UBYTE desc_tag_extn = (UBYTE)DT_FORBIDDEN;
    USHORT t2_system_id = DVBT2_SYSTEM_ID_INVALID;
    DELIVERY_DESC temp_delivery = {0};

    temp_delivery.tag = delivery->tag;

    if(desc->tag == (UBYTE)DT_EXTENSION_DESCRIPTOR)
    {
        /* descriptor tag extension */
        desc_tag_extn = RetrieveByteFromSection(section, bits_processed);
        if(desc_tag_extn == (UBYTE)DT_T2_DELIVERY_EXTENDED_TAG)
        {
            temp_delivery.network.t2_terrestrial.plp_id = RetrieveByteFromSection(section, bits_processed);
            t2_system_id = RetrieveShortFromSection(section, bits_processed);

            if(desc->length > DVB_T2_SHORT_DELIVERY_DESC_LENGTH)
            {
                status = ExtractT2TuningParams(section, bits_processed, delivery, &temp_delivery, desc,
                                                                    num_of_delivery_desc, parse_alternate_frequencies, max_num_of_delivery_desc);
            }
            else if(desc->length == DVB_T2_SHORT_DELIVERY_DESC_LENGTH)
            {
                /* search in all the sections */
                status = HandleT2ShortDeliveryDesc(delivery, network_id, t2_system_id, temp_delivery.network.t2_terrestrial.plp_id,
                                                                            num_of_delivery_desc, parse_alternate_frequencies, max_num_of_delivery_desc);
            }
            else
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ExtractNumberOfDeliveryDescriptors", "Serious problem!!!"));
            }
        }
    }

    return status;
}

/*******************************************************************************
*  Function Name : HandleT2ShortDeliveryDesc
*  Description   : Extracts all the delivery descriptors available in the given
*                  NIT sub table.
*  Parameters    :
*  Changes       : num_of_delivery_desc
*  Returns       : OK                     : Successful call.
******************************************************************************/
static STATUS HandleT2ShortDeliveryDesc( DELIVERY_DESC *delivery,
                                                    USHORT network_id,
                                                    USHORT t2_system_id,
                                                    USHORT plp_id,
                                                    ULONG *num_of_delivery_desc,
                                                    BOOLEAN parse_alternate_frequencies,
                                                    UBYTE max_num_of_delivery_desc)

{
    STATUS status = DATA_NOT_AVAILABLE;
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions = {0};
    UBYTE *section_data = NULL;
    BOOLEAN required_sub_table_found = FALSE;
    USHORT bits_processed = 0; /* dummy variable to satisfy RetrieveShortFromSection() */

    tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;
    bits_processed = 24;
    /* we have to read 4th byte to read network id from the section data.
    * hence bits_processed has to set to indicate 3 bytes are read
    * which is equal to 24 bits */

    required_sub_table_found = FALSE;

    if (OpenTable(&access, NIT, NIT_TIMEOUT, XCONNECTION_INVALID) == OK)
    {
        if (LocateSubTable(&access, &tid_extensions) == OK)
        {
            do
            {  /* Loop through all sub tables */
                if (LocateFirstSection(&access, &section_data) == OK)
                {
                    /* we have to read 4th byte to read network id from the section data.
                    * hence bits_processed has to set to indicate 3 bytes are read
                    * which is equal to 24 bits */
                    bits_processed = 24;

                    if ((network_id == UNKNOWN_NETWORK_ID ) ||
                    (RetrieveShortFromSection(section_data, &bits_processed) == network_id))
                    {
                        required_sub_table_found = TRUE;
                        do
                        {  /* Loop through all sections in this sub table */
                            status = FindMatchingT2LongDeliveryDescriptor(section_data, delivery, t2_system_id, plp_id,
                                                                num_of_delivery_desc, parse_alternate_frequencies, max_num_of_delivery_desc);
                        }while ((LocateNextSection(&access,&section_data) == OK) && (status != OK)); /* Stop parsing if long T2 desc is found*/
                    }
                }
            } while((required_sub_table_found == FALSE) &&
            (LocateNextSubTable(&access, &tid_extensions) == OK));
        }
        CloseTable(&access);
        if (required_sub_table_found == TRUE)
        {
            status = OK;
        }
    }
    return (status);
}


/*******************************************************************************
*
*  Function Name : FindMatchingT2LongDeliveryDescriptor
*  Description   : process the NIT to get T2 long deliver desc from short descriptor
*
*  Parameters    : transport_ref, section, delivery, t2_system_id
*  Changes       : delivery
*  Returns       : STATUS
*
******************************************************************************/
static STATUS FindMatchingT2LongDeliveryDescriptor(UBYTE *section,
                                                    DELIVERY_DESC *delivery,
                                                    USHORT t2_system_id,
                                                    USHORT plp_id,
                                                    ULONG *num_of_delivery_desc,
                                                    BOOLEAN parse_alternate_frequencies,
                                                    UBYTE max_num_of_delivery_desc)

{
    STATUS status = NOT_AVAILABLE;
    USHORT bits_processed = 0;
    USHORT transport_loop_length = 0;
    DESCRIPTOR_HEAD desc = {0};
    TRANSPORT_HEADER ts_head = {0};
    BAT_NIT_HEADER b_n_head = {0};

    ExtractBatNitHeader(section, &bits_processed, &b_n_head);
    bits_processed = b_n_head.end_of_network_info;
    bits_processed += BITS_RESERVED_4;
    transport_loop_length = RetrieveThreeNibblesFromSection(section, &bits_processed);
    transport_loop_length = (USHORT)((transport_loop_length * BITS_IN_BYTE) + bits_processed);

    while((bits_processed < transport_loop_length) && (status != OK))
    {
        ExtractTransportStreamHeader(section, &bits_processed, &ts_head);
        while(bits_processed < ts_head.end_of_ts_descriptor)
        {
            ExtractDescriptorHeader(section, &bits_processed, &desc);
            status = CopyMatchingT2SystemDescriptor(section, &bits_processed, delivery, &desc, t2_system_id, plp_id,
                                                num_of_delivery_desc, parse_alternate_frequencies, max_num_of_delivery_desc);
            if(status == OK)
            {
                break;
            }
            bits_processed = desc.end_of_descriptor;
        }

        if(status == OK)
        {
            break;
        }
    }
    return(status);
}

/*******************************************************************************
*
*  Function Name : CopyMatchingT2SystemDescriptor
*  Description   : extracts dvb-t2 long delivery descriptor
*
*  Parameters    : section, bits_processed, delivery, desc, t2_system_id
*  Changes       : delivery
*  Returns       : STATUS
*
******************************************************************************/
static STATUS CopyMatchingT2SystemDescriptor(UBYTE * section,
                                                        USHORT *bits_processed,
                                                        DELIVERY_DESC *delivery,
                                                        DESCRIPTOR_HEAD *desc,
                                                        USHORT t2_system_id,
                                                        USHORT plp_id,
                                                        ULONG *num_of_delivery_desc,
                                                        BOOLEAN parse_alternate_frequencies,
                                                        UBYTE max_num_of_delivery_desc )

{
    STATUS status = NOT_AVAILABLE;
    UBYTE desc_tag_extn = (UBYTE)DT_FORBIDDEN;
    USHORT t2System_id = DVBT2_SYSTEM_ID_INVALID;
    DELIVERY_DESC temp_delivery = {0};

    temp_delivery.tag = delivery->tag;

    if(desc->tag == (UBYTE)DT_EXTENSION_DESCRIPTOR)
    {
        /* descriptor tag extension */
        desc_tag_extn = RetrieveByteFromSection(section, bits_processed);
        if(desc_tag_extn == (UBYTE)DT_T2_DELIVERY_EXTENDED_TAG)
        {
            /*Do not overwrite the plp_id, Use plp_id which was present in the delivery desc */
            (void)RetrieveByteFromSection(section, bits_processed);
            temp_delivery.network.t2_terrestrial.plp_id = plp_id;

            /* T2_system_id */
            t2System_id = RetrieveShortFromSection(section, bits_processed);
            if((t2System_id == t2_system_id) && (desc->length > DVB_T2_SHORT_DELIVERY_DESC_LENGTH))
            {
                status = ExtractT2TuningParams(section, bits_processed, delivery, &temp_delivery, desc,
                                    num_of_delivery_desc, parse_alternate_frequencies, max_num_of_delivery_desc);
            }
        }
    }
    return status;
}

/*******************************************************************************
*
*  Function Name : ExtractT2TransmissionParams
*  Description   : extracts DVB-T2 transmissions parameters
*
*  Parameters    : delivery, section, bits_processed
*  Changes       : bits_processed
*  Returns       : none
*
******************************************************************************/
static void ExtractT2TransmissionParams(DELIVERY_DESC * delivery, UBYTE * section, USHORT *bits_processed )
{
    delivery->network.t2_terrestrial.siso_miso             = RetrieveByteBitsFromSection(section, bits_processed,2);
    delivery->network.t2_terrestrial.bandwidth             = RetrieveByteBitsFromSection(section, bits_processed,4);
    bits_processed[0] += 2; /* reserved */
    delivery->network.t2_terrestrial.guard_interval        = RetrieveByteBitsFromSection(section, bits_processed,3);
    delivery->network.t2_terrestrial.transmission_mode     = RetrieveByteBitsFromSection(section, bits_processed,3);
    delivery->network.t2_terrestrial.other_frequency_flag  = RetrieveByteBitsFromSection(section, bits_processed,1);
}

/*******************************************************************************
*
*  Function Name : ExtractT2TranposerFrequencyList
*  Description   : extracts DVB-T2 transposer frequencies
*
*  Parameters    : section, bits_processed
*  Changes       : bits_processed
*  Returns       : none
*
******************************************************************************/
static void ExtractT2TranposerFrequencyList(UBYTE * section, USHORT *bits_processed)
{
    UBYTE sub_cell_info_loop_length = 0;
    UBYTE cell_id_extn = 0;
    ULONG transposer_frequency = 0;

    sub_cell_info_loop_length = RetrieveByteFromSection(section, bits_processed);
    while(sub_cell_info_loop_length >= MIN_TRANSPOSER_FREQ_LOOP_LENGTH)
    {
        cell_id_extn                = RetrieveByteFromSection(section, bits_processed);
        transposer_frequency    = RetrieveLongFromSection(section, bits_processed);
        sub_cell_info_loop_length -= MIN_TRANSPOSER_FREQ_LOOP_LENGTH;
    }

    /*To avoid PC Lint warnings*/
    cell_id_extn = cell_id_extn;
    transposer_frequency = transposer_frequency;
}

#ifndef ENABLE_ISDBTb_SUPPORT
/*******************************************************************************
*
*  Function Name : ExtractT2Frequency
*  Description   : extracts DVB-T2 centre frequency list
*
*  Parameters    : temp_delivery, delivery, section, bits_processed, num_of_freq, freq_list
*  Changes       : bits_processed, num_of_freq, freq_list
*  Returns       : STATUS
*
******************************************************************************/
static STATUS ExtractT2Frequency( UBYTE * section,
                                    USHORT *bits_processed,
                                    USHORT *num_of_freq,
                                    ULONG *freq_list)
{
    STATUS status = OK;

    freq_list[(*num_of_freq)] = RetrieveLongFromSection(section, bits_processed);;
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractT2Frequency",
                            "frequency=0x%x", freq_list[(*num_of_freq)]));

    (*num_of_freq)++;
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractT2Frequency",
                                        "(*num_of_freq)=%d",(*num_of_freq)));

    return status;
}

/*******************************************************************************
*
*  Function Name : ExtractT2FreqList
*  Description   : Extracts the DVB-T2 alternate frequency list
*
*  Parameters    : section, bits_processed, delivery, desc, num_of_freq, freq_list
*  Changes       : num_of_freq, freq_list
*  Returns       : STATUS
*
******************************************************************************/
static STATUS ExtractT2FreqList(UBYTE * section,
                                    USHORT *bits_processed,
                                    DELIVERY_DESC *delivery,
                                    DESCRIPTOR_HEAD *desc,
                                    USHORT *num_of_freq,
                                    ULONG *freq_list)
{
    STATUS status = NOT_AVAILABLE;
    UBYTE desc_tag_extn = (UBYTE)DT_FORBIDDEN;
    BOOLEAN tfs_flag = FALSE;
    DELIVERY_DESC temp_delivery = {0};
    UBYTE frequency_loop_length = 0;

    temp_delivery.tag = delivery->tag;
    /* descriptor tag extension */
    if(desc->tag == (UBYTE)DT_EXTENSION_DESCRIPTOR)
    {
        desc_tag_extn = RetrieveByteFromSection(section, bits_processed);
        if(desc_tag_extn == (UBYTE)DT_T2_DELIVERY_EXTENDED_TAG)
        {
            temp_delivery.network.t2_terrestrial.plp_id = RetrieveByteFromSection(section, bits_processed);
            /*Extract t2_system_id*/
            (void)RetrieveShortFromSection(section, bits_processed);
            if(desc->length > DVB_T2_SHORT_DELIVERY_DESC_LENGTH)
            {
                ExtractT2TransmissionParams(&temp_delivery, section, bits_processed);
                tfs_flag = (BOOLEAN)RetrieveByteBitsFromSection(section, bits_processed,1);
                while(bits_processed[0] < desc->end_of_descriptor)
                {
                    /*Initialise the frequiency*/
                    temp_delivery.network.t2_terrestrial.frequency = 0;

                    /*Extract cell id*/
                    (void)RetrieveShortFromSection(section, bits_processed);
                    if(tfs_flag == TRUE)
                    {
                        /*As of now TFS flag is always FALSE*/
                        frequency_loop_length = RetrieveByteFromSection(section, bits_processed);

                        /*extract first frequency from the frequency list*/
                        while(frequency_loop_length >= MIN_FREQUENCY_LOOP_LENGTH)
                        {
                            status = ExtractT2Frequency(section, bits_processed, num_of_freq, freq_list);
                            frequency_loop_length -= MIN_FREQUENCY_LOOP_LENGTH;
                        }
                    }
                    else
                    {
                        status = ExtractT2Frequency(section, bits_processed, num_of_freq, freq_list);
                    }
                    ExtractT2TranposerFrequencyList(section, bits_processed);
                }
            }
        }
    }
    return status;
}
#endif /*! ENABLE_ISDBTb_SUPPORT */

#else
static STATUS ExtractT2DeliverySystemDescriptor(UBYTE * section, USHORT *bits_processed, DELIVERY_DESC *delivery,
                                                                                DESCRIPTOR_HEAD *desc, ULONG *num_of_deliveries,
                                                                                BOOLEAN parse_alternate_frequencies, USHORT network_id,
                                                                                UBYTE max_num_of_delivery_desc)
{
    return NOT_OK;
}
#ifndef ENABLE_ISDBTb_SUPPORT
static STATUS ExtractT2FreqList(UBYTE * section,
                                           USHORT *bits_processed,
                                           DELIVERY_DESC *delivery,
                                           DESCRIPTOR_HEAD *desc,
                                           USHORT *num_of_freq,
                                           ULONG *freq_list)
{
    return NOT_OK;
}
#endif /*! ENABLE_ISDBTb_SUPPORT */
#endif /*CORE_DVBT2_SUPPORT*/

#ifdef ENABLE_ISDBTb_SUPPORT
/*******************************************************************************
*
*  Function Name : ExtractIsdbtbDeliverySystemDescriptor
*  Description   : extracts Isdbtb transmissions parameters
*
*  Parameters    : delivery, section, bits_processed
*  Changes       : bits_processed
*  Returns       : none
*
******************************************************************************/
static STATUS ExtractIsdbtbDeliverySystemDescriptor(UBYTE * section, USHORT *bits_processed, DELIVERY_DESC *delivery,
                                                DESCRIPTOR_HEAD *desc, ULONG *num_of_delivery_desc,
                                                BOOLEAN parse_alternate_frequencies,
                                                UBYTE max_num_of_delivery_desc)
{
    STATUS status = NOT_AVAILABLE;
    DELIVERY_DESC temp_delivery = {0};
    UBYTE frequencies_in_current_desc = 0;

    if(desc->tag == (UBYTE)DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM)
    {
        temp_delivery.tag = delivery->tag;
        temp_delivery.network.isdb_tb_delivery.area_code = RetrieveThreeNibblesFromSection(section, bits_processed);
        temp_delivery.network.isdb_tb_delivery.guard_interval= RetrieveByteBitsFromSection(section, bits_processed,2);
        temp_delivery.network.isdb_tb_delivery.transmission_mode = RetrieveByteBitsFromSection(section, bits_processed,2);
        while(bits_processed[0] < desc->end_of_descriptor)
        {
            /* Extract single frequency*/
            /* The Central frequency in MHZ is converted in terms of 10Hz and positive offset of 1/7 MHz (142.857 kHz) is multiplied */
            temp_delivery.network.isdb_tb_delivery.frequency = ((RetrieveShortFromSection(section, bits_processed)*100000)/7);
            if((parse_alternate_frequencies == TRUE) && ((*num_of_delivery_desc) <  max_num_of_delivery_desc))
            {
                memcpy(&delivery[frequencies_in_current_desc], &temp_delivery, sizeof(DELIVERY_DESC));
            }
            else if((parse_alternate_frequencies == FALSE) && (frequencies_in_current_desc == 0))
            {
                memcpy(delivery, &temp_delivery, sizeof(DELIVERY_DESC));
            }
            else
            {
                XCONN_LEVEL1_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ExtractIsdbtbTuningParams", "Nothing to Copy"));
            }

            (*num_of_delivery_desc)++;
            frequencies_in_current_desc++;
            status = OK;
            XCONN_LEVEL1_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ExtractIsdbtbTuningParams", "freq=0x%x",
                                                                                         temp_delivery.network.isdb_tb_delivery.frequency));
        }
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ExtractNumberOfDeliveryDescriptors", "*num_of_delivery_desc=%d status=%d ",
                                                                                                    *num_of_delivery_desc,  status));
    return status;
}

/*******************************************************************************
*
*  Function Name : ExtractIsdbtbFreqList
*  Description   : Extracts the Isdbtb alternate frequency list
*
*  Parameters    : section, bits_processed, delivery, desc, num_of_freq, freq_list
*  Changes       : num_of_freq, freq_list
*  Returns       : STATUS
*
******************************************************************************/
static STATUS ExtractIsdbtbFreqList(UBYTE * section,
                                    USHORT *bits_processed,
                                    DELIVERY_DESC *delivery,
                                    DESCRIPTOR_HEAD *desc,
                                    USHORT *num_of_freq,
                                    ULONG *freq_list)
{
    STATUS status = NOT_AVAILABLE;

    if(desc->tag == (UBYTE)DT_ISDBTb_TERRESTRIAL_DELIVERY_SYSTEM)
    {
        RetrieveThreeNibblesFromSection(section, bits_processed);
        RetrieveByteBitsFromSection(section, bits_processed,2);
        RetrieveByteBitsFromSection(section, bits_processed,2);
        while(bits_processed[0] < desc->end_of_descriptor)
        {
            /*Initialise the frequiency*/
            /* The Central frequency in MHZ is converted in terms of 10Hz and positive offset of 1/7 MHz (142.857 kHz) is multiplied */
            freq_list[(*num_of_freq)] = ((RetrieveShortFromSection(section, bits_processed)*100000)/7);
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractISDBTbFrequency",
                                     "frequency=0x%x", freq_list[(*num_of_freq)]));
            (*num_of_freq)++;
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractISDBTbFrequency",
                                    "(*num_of_freq)=%d", (*num_of_freq)));
            status = OK;
        }
    }
    return status;
}

#endif /*ENABLE_ISDBTb_SUPPORT*/

