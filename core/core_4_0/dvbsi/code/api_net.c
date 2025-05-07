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
*  Task/Module Name    : DVBSI: NET/BAT Enquiry
*  File Name           : api_net.c
*  Author              : Chris Power
*  Originated          : 27/6/01
*
*  Description         : API functions to request parameters from NIT/BAT
*                        and other functions to process these tables.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.15  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:08:12  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"

/* HDI includes */
#include "device.h"
#include "hdidemux.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "locator.h"

/* Intermodule includes */
#include "enqutils.h"
#include "dvb.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "database.h"
#include "si_nq.h"
#include "coredbg.h"
#include "xconn.h"
#include "null_cons_desc.h"
#include "service_common.h"

#define SERVICE_DELIVERY_TYPE_HYBRID_IP_SAT (SERVICE_DELIVERY_TYPE_SAT | SERVICE_DELIVERY_TYPE_IP)

static STATUS ExtractMultilingualNameDescriptor(UBYTE *section, USHORT *bits_processed, UBYTE *name, UBYTE max_size, DESCRIPTOR_HEAD *desc);
static STATUS ExtractNameDescriptor(UBYTE * section, USHORT *bits_processed, UBYTE *name, UBYTE max_size, DESCRIPTOR_HEAD *desc);
static STATUS BatNitName(UBYTE *section, UBYTE *name, UBYTE max_size, TABLE_TYPE bat_nit);

extern STATUS GetDeliverySystemDescriptorTag(TRANSPORT_REF *transport_ref, UBYTE *delivery_tag);
extern UBYTE ConvertCoreDelTagToApiDelTag(UBYTE core_tag);
extern UBYTE ConvertApiDelTagToCoreTag(UBYTE api_tag);
extern PRODUCER_DEV_TYPE ConvertAPIFETypeToCoreFEType (FRONTEND_TYPE fe_type);
extern UBYTE GetDeliveryDescTagFromProdType(ULONG prod_type);
extern FRONTEND_TYPE ConvertCoreDelTagToAPIFEType(UBYTE core_tag);
extern STATUS UpdateDeliveryDescMaskFromList(UBYTE *desc_tag_list,UBYTE desc_taglist_len, UBYTE *delivery_tag_mask);
extern DEVICE_NO XCGetNumberOfIPFrontends(void);
extern DEVICE_NO XCGetNumberOfNwfFrontends(void);

/*******************************************************************************
 *
 *  Function Name : APIGetNetworkId
 *  Description   : To retrieve the network id from NIT section
 *
 *  Parameters    : ULONG *NetwkId
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIGetNetworkId(ULONG *NetwkId)
{
    STATUS status = NOT_OK;
    UBYTE *section = NULL;
    DB_ACCESS_CONTROL access;
    USHORT bits_processed = 0;
    TID_EXTENSIONS tid_extensions = { 0, 0, 0, EXTENSIONS_NONE };

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetNetworkId", "Called by task %03lu", CORE_GET_TASK_ID));

    /* NIT is a common table, xconnection not given */
    status = InitTableAccess(&access, &section, NIT, UNUSED_EXTENSION, XCONNECTION_INVALID);

    if (status == OK && NetwkId != NULL)
    {      
        while ( status == OK )
        { /* ulive00755279 */
            if ( GetTableIdOfSubTable(access.sub_table) == NIT_ACTUAL_TABLE_ID )
            {
                bits_processed += BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND + BITS_RESERVED_3 + BITS_SECTION_LENGTH;
                *NetwkId = RetrieveShortFromSection(section, &bits_processed);
                break;
            }

            status = LocateNextSubTable( &access, &tid_extensions );
        }
        
        CloseTable(&access);
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetNetworkId", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APINetworkName
 *  Description   : Get network name from NIT
 *
 *  Parameters    : UBYTE *name, UBYTE max_size
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APINetworkName(UBYTE *name, UBYTE max_size)
{
    STATUS status = NOT_OK;
    UBYTE *section;
    DB_ACCESS_CONTROL access;
    TID_EXTENSIONS tid_extensions = {0};

    name[0] = STRING_TERMINATOR;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APINetworkName", "Called by task %03lu", CORE_GET_TASK_ID));

    /* NIT is a common table, xconnection not given */
    status = OpenTable(&access, NIT, NIT_TIMEOUT, XCONNECTION_INVALID);
    if(status == OK)

    {
      do
      {
          if(LocateFirstSection(&access, &section) == OK)
          {

              do
              {
                  status = BatNitName(section, name, max_size, NIT);
                  if (status == OK)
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

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APINetworkName", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : APIGetDeliveryDescriptor
 *  Description   : Get delivery descriptor for given transport_ref
 *
 *  Parameters    : const SERVICE_REF *transport_ref, DELIVERY_DESC *delivery
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIGetDeliveryDescriptor(const SERVICE_REF *transport_ref, DELIVERY_DESC *delivery)
{
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDeliveryDescriptor", "Called by task %03lu", CORE_GET_TASK_ID));

    status = GetDeliveryDescriptor((SERVICE_REF *)transport_ref, delivery);

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDeliveryDescriptor", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIGetDeliveryDescriptorTagByTransportRef
 *  Description   : Get delivery descriptor tag for given transport_ref
 *
 *  Parameters    : IN : const TRANSPORT_REF *transport_ref
 *                         OUT : UBYTE *desc_tag
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIGetDeliveryDescriptorTagByTransportRef(const TRANSPORT_REF *transport_ref, UBYTE *desc_tag)
{
    STATUS status = NOT_OK;
    UBYTE delivery_tag;
    
    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDeliveryDescriptorTagByTransportRef", "Called by task %03lu", CORE_GET_TASK_ID));

    status = GetDeliverySystemDescriptorTag((TRANSPORT_REF *)transport_ref, &delivery_tag);

    if (status == OK)
    {
        *desc_tag = ConvertCoreDelTagToApiDelTag(delivery_tag); 
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDeliveryDescriptorTagByTransportRef", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
/*******************************************************************************
 *
 *  Function Name : APIGetAssociatedDeliveryType
 *  Description   : Get delivery type associated with a service reference.
 * This function will be used only for HYBRID services. 
 * For ex, for a hybrid service having SAT and IP instances, when a signal loss is notified to APP, 
 * APP checks for the delivery type mask, if the service happens to be a hybrid service, then it 
 * queries for the delivery type of the current xconnection that is which instance of the hybrid
 * service, based on which NCNA or SCNA pop-up will be shown.
 *
 *  Parameters    : IN : const SERVICE_REF *service_ref
 *                         IN : UBYTE desc_tag_mask
 *                         OUT : UBYTE *del_type
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIGetAssociatedDeliveryType(const SERVICE_REF *service_ref, 
    UBYTE desc_tag_mask, UBYTE *del_type)
{
    STATUS status = NOT_OK;
    PRODUCER_DEV_TYPE front_end_type = PDT_UNSPECIFIED;
    FRONTEND_TYPE primary_front_end;
    UBYTE desc_tag = 0;
    UBYTE desc_tag_len = 1;

    if(HYBRID_SERVICE == desc_tag_mask)
    {
        status = XCGetXconnFrontEndTypeByServiceRef(service_ref,
                    (USHORT *)&front_end_type);
        
        if(OK != status)
        {
            /* If there is no xconn active then the primary front end type in the null consumer 
                          desc will be considered */
            primary_front_end= GetRegisteredNULLConsDescPrimaryFrontEnd();            
            front_end_type = ConvertAPIFETypeToCoreFEType(primary_front_end);
        }

        if(PDT_UNSPECIFIED != front_end_type)
        {
            desc_tag = GetDeliveryDescTagFromProdType(front_end_type);
            status = UpdateDeliveryDescMaskFromList(&desc_tag, desc_tag_len,
                        del_type);
        }
        else
        {
            XCONN_LEVEL3_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetAssociatedDeliveryType", 
                "Not able to get frontend/delivery type"));
            status = NOT_OK;
        }
    }
    else if(SERVICE_DELIVERY_TYPE_NONE != desc_tag_mask)
    {
        XCONN_LEVEL3_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetAssociatedDeliveryType", 
            "desc_tag_mask (0x%x) given is not SAT-IP hybrid one", desc_tag_mask));

        *del_type = desc_tag_mask;
        status = OK;
    }
    else
    {
        XCONN_LEVEL3_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetAssociatedDeliveryType", 
            "desc_tag_mask is not valid"));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIGetDeliveryDescriptorTagsByServiceRef
 *  Description   : Get delivery descriptor tag list for given service_ref
 *
 *  Parameters    : IN : const SERVICE_REF *service_ref
 *                         OUT : UBYTE *desc_tags
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIGetDeliveryDescriptorTagsByServiceRef(const SERVICE_REF *service_ref, UBYTE *desc_tags)
{
    STATUS status = NOT_OK;
    UBYTE desc_tag_list[MAX_DELIVERY_DESC_PER_TS] = {0};
    UBYTE desc_taglist_len = MAX_DELIVERY_DESC_PER_TS;        

    /* For a hybrid service, there will multiple delivery descriptors present. Retrieving the same 
            here by passing the service_ref.*/
    status = GetDeliveryDescriptorTagsByServiceRef(service_ref, desc_tag_list,
                &desc_taglist_len);
    
    if(OK == status)
    {
        status = UpdateDeliveryDescMaskFromList(desc_tag_list, desc_taglist_len,
                    desc_tags);        
        if (status != OK)
        {
             XCONN_LEVEL3_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDeliveryDescriptorTagsByServiceRef", "UpdateDeliveryDescMaskFromList is failed"));
        }
    }
    else
    {
         XCONN_LEVEL3_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDeliveryDescriptorTagsByServiceRef", "GetDeliveryDescriptorTagsByServiceRef is failed"));
    }
    return status;
}
#endif /* ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY */

/*******************************************************************************
 *
 *  Function Name : APIBouquetName
 *  Description   : Get bouquet name for given bouquet_id
 *
 *  Parameters    : USHORT bouquet_id, UBYTE *name, UBYTE max_size
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIBouquetName(USHORT bouquet_id, UBYTE *name, UBYTE max_size)
{
    STATUS status;
    UBYTE *section;
    DB_ACCESS_CONTROL access;

    name[0] = STRING_TERMINATOR;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIBouquetName", "Called by task %03lu", CORE_GET_TASK_ID));

    /* BAT is a common table, xconnection not given */
    status = InitTableAccess(&access, &section, BAT, bouquet_id, XCONNECTION_INVALID);

    if (status == OK)
    {
        do
        {
            status = BatNitName(section, name, max_size, BAT);
            if (status == OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIBouquetName", "Bouqname(%s)",name));
                break;
            }
            status = LocateNextSection(&access, &section);
        } while (status == OK);
        CloseTable(&access);
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIBouquetName", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : BatNitName
 *  Description   : Extract bouquet or nit name from given section of NIT/BAT
 *
 *  Parameters    : UBYTE *section, UBYTE *name, UBYTE max_size, TABLE_TYPE bat_nit
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS BatNitName(UBYTE *section, UBYTE *name, UBYTE max_size, TABLE_TYPE bat_nit)
{
    STATUS status = ERR_NOT_AVAILABLE;
    USHORT bits_processed = 0;
    DESCRIPTOR_HEAD desc;
    BAT_NIT_HEADER b_n_head;

    ExtractBatNitHeader(section, &bits_processed, &b_n_head);
    while(( bits_processed < b_n_head.end_of_network_info) && (status != OK))
    {
        ExtractDescriptorHeader(section, &bits_processed, &desc);
        if (((desc.tag == (UBYTE)DT_NETWORK_NAME) && (bat_nit == NIT)) || ((desc.tag == (UBYTE)DT_BOUQUET_NAME) && (bat_nit == BAT)))
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "BatNitName", "Bouq_name_desc available"));
            status = ExtractNameDescriptor(section, &bits_processed, name, max_size, &desc);
        }
        else
        {
            if (((desc.tag == (UBYTE)DT_MULTILINGUAL_NETWORK_NAME) && (bat_nit == NIT))
                || ((desc.tag == (UBYTE)DT_MULTILINGUAL_BOUQUET_NAME) && (bat_nit == BAT)))
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "BatNitName", "Multilingual Bouq_name_desc available"));
                status = ExtractMultilingualNameDescriptor(section, &bits_processed, name, max_size ,&desc);
                if (status == OK)
                {
                    break;
                }
            }
        }
        bits_processed = desc.end_of_descriptor;;
    }
    if (status == WARN_DEFAULT_NAME)
    {
        status = OK;
    }
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : ExtractMultilingualNameDescriptor
 *  Description   : Extract multilingual name descriptor from given section
 *
 *  Parameters    : UBYTE *section, USHORT *bits_processed, UBYTE *name,
 *                  UBYTE max_size, DESCRIPTOR_HEAD *desc
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ExtractMultilingualNameDescriptor(UBYTE *section, USHORT *bits_processed, UBYTE *name, UBYTE max_size, DESCRIPTOR_HEAD *desc)
{
    STATUS status = ERR_NOT_AVAILABLE;
    UBYTE name_length;

    while (bits_processed[0] < desc->end_of_descriptor)
    {
        if (TextLanguageMatch(RetrieveThreeBytesFromSection(section, bits_processed)) > ENQ_NO_MATCH)
        {
            name_length = RetrieveByteFromSection(section, bits_processed);
            CopyDvbStringToBuffer(  name,
                                    &section[bits_processed[0] >> BITS_TO_BYTES],
                                    name_length,
                                    max_size);
            status = OK;
            break;
        }
        else
        {
            name_length = RetrieveByteFromSection(section, bits_processed);
            bits_processed[0] += (USHORT)(name_length * BITS_IN_BYTE);
        }
    }
    bits_processed[0] = desc->end_of_descriptor;
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : ExtractNameDescriptor
 *  Description   : Extract name descriptor from given section
 *
 *  Parameters    : UBYTE *section, USHORT *bits_processed, UBYTE *name,
 *                  UBYTE max_size, DESCRIPTOR_HEAD *desc
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ExtractNameDescriptor(UBYTE *section, USHORT *bits_processed, UBYTE *name, UBYTE max_size, DESCRIPTOR_HEAD *desc)
{
    CopyDvbStringToBuffer(  name,
                            &section[bits_processed[0] >> BITS_TO_BYTES],
                            desc->length,
                            max_size);

    return (WARN_DEFAULT_NAME);
}

/*******************************************************************************
 *
 *  Function Name : APIGetDeliveryDescriptors
 *  Description   : API to extract all the delivery descriptors available in the given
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
 *  Returns       : OK                 : Successful call.
 *                  PARAMETER_ERROR    : Incorrect parameters
 *                  DATA_NOT_AVAILABLE : Correct parameters but no descriptors
 *                                       available.
 ******************************************************************************/
STATUS APIGetDeliveryDescriptors(USHORT network_id,
                                 DELIVERY_DESC *delivery_desc,
                                 UBYTE *num_of_delivery_desc)
{
    STATUS status = DATA_NOT_AVAILABLE;
    UBYTE i = 0;
    UBYTE num_of_desc_requested = 0;
    UBYTE temp_del_tag = SATELLITE_DELIVERY_TAG;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDeliveryDescriptors", "Called by task %03lu", CORE_GET_TASK_ID));

    if ((delivery_desc != NULL) && (num_of_delivery_desc != NULL))
    {
        num_of_desc_requested = *num_of_delivery_desc;

        /* The below for loop is to convert the tag value from the
        * API interface value to the actual DVB standard value */
        for ( i = 0; i < num_of_desc_requested; i++)
        {
            temp_del_tag = ConvertApiDelTagToCoreTag(delivery_desc[i].tag);
            delivery_desc[i].tag = temp_del_tag;
        }

        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetAllDeliveryDescriptors","Extrating delivery desc params. NID(%d) NoOfDelivDesc(%d)",
                 network_id, *num_of_delivery_desc));
        status = GetAllDeliveryDescriptors(network_id, delivery_desc, num_of_delivery_desc);

        /* The below for loop is to convert back the tag value
         * from DVB standard value to API interface value */
        if(OK == status)
        {
            for(i = 0; i < num_of_desc_requested; i++)
            {
                temp_del_tag = ConvertCoreDelTagToApiDelTag(delivery_desc[i].tag);
                delivery_desc[i].tag = temp_del_tag;
            }
        }
        else
        {
            *num_of_delivery_desc = 0x00;
        }
    }
    else
    {
        status = PARAMETER_ERROR;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDeliveryDescriptors", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : APIGetNumberOfDeliveryDescriptors
 *  Description   : API to extract the number of delivery descriptors available in the given
 *                  NIT sub table.
 *  Parameters    :
 *                  IN:
 *                     USHORT network_id           : gives the network id for which
 *                                                   delivery descriptors are
 *                                                   requested.
 *                  IN:
 *                     UBYTE delivery_desc          : API delivery tag referred from apisvm.h
 *
 *                  IN/OUT:
 *                     ULONG *num_of_delivery_desc  : On return
 *                                                   it contains the actual number of
 *                                                   descriptors copied.
 *  Changes       : num_of_delivery_desc
 *  Returns       : OK                 : Successful call.
 *                  PARAMETER_ERROR    : Incorrect parameters
 *                  DATA_NOT_AVAILABLE : Correct parameters but no descriptors
 *                                       available.
 ******************************************************************************/
STATUS APIGetNumberOfDeliveryDescriptors(USHORT network_id,
                                                 UBYTE delivery_tag,
                                                 ULONG *num_of_delivery_desc)
{
    STATUS status = DATA_NOT_AVAILABLE;

    UBYTE temp_del_tag = SATELLITE_DELIVERY_TAG;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetNumberOfDeliveryDescriptors", "Called by task %03lu", CORE_GET_TASK_ID));

    if (num_of_delivery_desc != NULL)
    {
       *num_of_delivery_desc = 0;

        temp_del_tag = ConvertApiDelTagToCoreTag(delivery_tag);
        delivery_tag = temp_del_tag;

        status = GetNumberOfDeliveryDescriptors(network_id, delivery_tag, num_of_delivery_desc);

        if (status != OK)
        {
            *num_of_delivery_desc = 0x00;
        }
    }
    else
    {
        status = PARAMETER_ERROR;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetNumberOfDeliveryDescriptors", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : APIGetTranspondersList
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
 *                                  size should be same as the num_of_transponders
 *                                  parameter. 
 *
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APIGetTranspondersList(USHORT network_id, UBYTE *num_of_transponder_ids, USHORT *transponder_ids)

{
    STATUS status;

    API_DVBSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetTranspondersList", "Called by task %03lu", CORE_GET_TASK_ID));

    if ((NULL != num_of_transponder_ids) && (NULL != transponder_ids))
    {
        status = GetAllTranspoders(network_id, num_of_transponder_ids, transponder_ids);
    }
    else
    {
        status = PARAMETER_ERROR;
    }

    API_DVBSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetTranspondersList", "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, status));

    return(status);
}

