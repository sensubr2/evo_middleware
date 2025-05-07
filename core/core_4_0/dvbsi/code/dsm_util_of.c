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
*  Project Name        :    XTV Core
*  Task/Module Name    :    DVBSI: DSMCC
*  File Name           :    dsm_util.c
*  Author              :    N Howroyd (based on work by K.Cheung)
*  Originated          :
*
*  Description         :  This file contains SI enquiry utility functions used by
*                         DSMCC to process sections.
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:   1.15  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:08:12  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apisienq.h"

/* Intermodule includes */
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "si_nq.h"
#include "enqutils.h"
#include "cmi_cmm.h"
#include "dsm_pu_of.h"
#include "dsm_nq_of.h"
#include "dsm_util_of.h"
#include "dsm_err.h"

/*******************************************************************************
 *
 *  Function Name : InitDsmccAccess
 *  Description   : Locate specified object in section memory
 *
 *  Parameters    :
 *  input         : es_pid
 *                  dsmcc_msg_type
 *                  identity
 *                  timeout
 *
 *  output        : access
 *                  section
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS InitDsmccAccess(DB_ACCESS_CONTROL *access,
                       UBYTE **section,
                       USHORT es_pid,
                       UBYTE dsmcc_msg_type,
                       USHORT identity,
                       USHORT timeout)
{
    TID_EXTENSIONS tid_extensions;
    STATUS status;

    tid_extensions.table_id_extension_1 = identity;
    tid_extensions.sub_table_id_mask = EXTENSIONS_1;

    /* DSMCC acquired only in one xconnection, DBM know the number */
    status = OpenTable(access, DSMCC, timeout, XCONNECTION_INVALID);

    if (status == OK)
    {
        status = LocateDsmccSubTable(access, &tid_extensions, es_pid, dsmcc_msg_type);
        if (status == OK)
        {
            status = LocateFirstSection(access, section);

            if(status != OK)
            {
                DSMError(DSM_RECOVERABLE_ERROR|SIENQ_LOCATE_FIRST_SECTION_FAILURE);
            }
        }
        else
        {
            DSMError(DSM_RECOVERABLE_ERROR|SIENQ_LOCATE_DSM_SUB_TABLE_FAILURE);
        }
        if (status != OK)
        {
          CloseTable(access);
        }
    }
    else
    {
        DSMError(DSM_RECOVERABLE_ERROR|SIENQ_OPEN_DSM_TABLE_FAILURE);
    }

    return (status);
}


/****************************************************************************
 *
 *  Function Name : ProcessSectionHeader
 *  Description   :
 *
 *  Input Params  : p_data
 *
 *  Output Params : p_bits_processed
 *                  p_dsm_sec_hdr
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void ProcessSectionHeader(UBYTE *p_data,
                          ULONG *p_bits_processed,
                          DSMCC_SEC_HDR *p_dsm_sec_hdr)
{
    ULONG section_length;
    ULONG local_bits_processed = 0; /*Start of section*/
    UBYTE version;

    local_bits_processed += BITS_TABLE_ID
                         +  BITS_SECTION_SYNTAX_IND
                         +  BITS_PRIVATE_INDICATOR
                         +  BITS_RESERVED_2;

    section_length = ULRetrieveShortBitsFromSection(p_data,
                                                    &local_bits_processed,
                                                    DSMCC_SECTION_LENGTH_FIELD_WIDTH);

    p_dsm_sec_hdr->section_end = (USHORT)(local_bits_processed + (section_length*BITS_IN_BYTE));

    local_bits_processed += BITS_DSMCC_IDENTITY;

    /*This bytes contains ; reserved(2), version(5) and current_next(1) fields*/
    version = ULRetrieveByteFromSection(p_data, &local_bits_processed);
    p_dsm_sec_hdr->version = (version & SECTION_VERSION_MASK) >> BITS_CURRENT_NEXT;

    p_dsm_sec_hdr->section_num = ULRetrieveByteFromSection (p_data, &local_bits_processed);
    p_dsm_sec_hdr->last_section_num = ULRetrieveByteFromSection (p_data, &local_bits_processed);

    *p_bits_processed = local_bits_processed;
}


/****************************************************************************
 *
 *  Function Name : SkipDsmccMsgHeader
 *  Description   :
 *
 *  Input Params  : p_data
 *                  P_bits_processed
 *
 *  Output Params : P_bits_processed
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void SkipDsmccMsgHeader (UBYTE *p_data,
                         ULONG *p_bits_processed)
{
    ULONG  adaption_length;
    ULONG  local_bits_processed;

    /* processing Dsmcc Message Header */
    local_bits_processed = *p_bits_processed;

    local_bits_processed += DSMCC_PROTOCOL_DESCRIMINATOR
                         + DSMCC_DSMCC_TYPE
                         + DSMCC_MESSAGE_ID
                         + DSMCC_TRANSACTION_ID
                         + DSMCC_RESERVED_8;

    adaption_length = ULRetrieveByteFromSection (p_data, &local_bits_processed);
    local_bits_processed += BITS_MSG_LENGTH;
    local_bits_processed += (ULONG)(adaption_length*BITS_IN_BYTE);

    *p_bits_processed = local_bits_processed;
}


/****************************************************************************
 *
 *  Function Name : SkipDsmccDldDataHeader
 *  Description   :
 *
 *  Input Params  : p_data
 *                  p_bits_processed
 *
 *  Output Params : p_bits_processed
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void SkipDsmccDldDataHeader(UBYTE *p_data,
                            ULONG *p_bits_processed)
{
    ULONG  adaption_length;
    ULONG  local_bits_processed;

    /* processing Dsmcc Download data Header */
    local_bits_processed = *p_bits_processed;

    local_bits_processed += DSMCC_PROTOCOL_DESCRIMINATOR
                         + DSMCC_DSMCC_TYPE
                         + DSMCC_MESSAGE_ID
                         + DSMCC_DOWNLOAD_ID
                         + DSMCC_RESERVED_8;

    adaption_length = ULRetrieveByteFromSection (p_data, &local_bits_processed);
    local_bits_processed += BITS_MSG_LENGTH;
    local_bits_processed += (ULONG)(adaption_length*BITS_IN_BYTE);

    *p_bits_processed = local_bits_processed;
}


/****************************************************************************
 *
 *  Function Name : ExtractIopIorForKind
 *  Description   : Extract Connbinder and ObjectLocation params for
 *                  a desired object type from the IOR descriptor
 *
 *  Input Params  : p_data,
 *                  p_bits_processed
 *                  p_target_obj_type
 *
 *
 *  Output Params : p_obj_ior
 *
 *  Changes       :
 *  Returns       : NOT_OK,
 *                  OK
 *
 ******************************************************************************/
STATUS ExtractIopIorForKind(UBYTE *p_data,
                            ULONG *p_bits_processed,
                            IOP_IOR *p_obj_ior,
                            UBYTE *p_target_obj_type)
{
    ULONG   profile_id_tag = 0;
    ULONG   component_id_tag = 0;
    ULONG   profile_data_length = 0;
    ULONG   type_id_length = 0;
    USHORT  assoc_tag = 0;
    USHORT  tap_use = 0;
    USHORT  selector_type = 0;
    ULONG   component_data_start = 0;
    UBYTE   *p_type_char_start = NULL;
    UBYTE   *p_key_char_start = NULL;
    UBYTE   component_data_length = 0;
    UBYTE   object_key_length = 0;
    ULONG   number_of_taps = 0;
    ULONG   tap_count = 0;
    ULONG   local_bits_processed = 0;
    ULONG   bits_to_start_biop_msg = 0;
    ULONG   carousel_id = 0;
    USHORT  module_id = 0;
    BOOLEAN object_location_found = FALSE;
    STATUS  status = NOT_OK;

    local_bits_processed = *p_bits_processed;

    type_id_length = ULRetrieveLongFromSection(p_data, &local_bits_processed);
    p_type_char_start = p_data + (local_bits_processed>>BITS_TO_BYTES);

    /* Check for matching object type (aliases of 3 chars) */
    if(memcmp(p_target_obj_type, p_type_char_start, OBJECT_KIND_LENGTH) == 0)
    {
        local_bits_processed +=  (ULONG)(type_id_length * BITS_IN_BYTE);    /* skip typeId */

        /* DVB guildline: no alignment stuffing bytes for DVB system */
        local_bits_processed += BITS_NUM_TAGGED_PROFILES;

        /* DVB guildline: process the first tagged profile */
        profile_id_tag = ULRetrieveLongFromSection(p_data, &local_bits_processed);
        profile_data_length = ULRetrieveLongFromSection(p_data, &local_bits_processed);
        bits_to_start_biop_msg = local_bits_processed;

        /* Check for correct 'id' field*/
        if( profile_id_tag == TAG_BIOP )
        {
            local_bits_processed += BITS_PROFILE_DATA_BYTE_ORDER
                                 +  BITS_NUM_TAGGED_COMPONENTS;

            /****************** extract BIOP::ObjectLocation ****************/

            component_id_tag = ULRetrieveLongFromSection(p_data, &local_bits_processed);
            component_data_length = ULRetrieveByteFromSection(p_data, &local_bits_processed);
            component_data_start = local_bits_processed;

            /*If correct tag for object location desc*/
            if (component_id_tag == TAG_OBJECTLOCATION)
            {
                object_location_found = TRUE;

                /*Extract carousel ID*/
                carousel_id = ULRetrieveLongFromSection(p_data, &local_bits_processed);

                /*Extract module_id*/
                module_id = ULRetrieveShortFromSection(p_data, &local_bits_processed);

                local_bits_processed += BITS_VERSION_MAJOR
                                     +  BITS_VERSION_MINOR;

                /*Extract object key data*/
                object_key_length = ULRetrieveByteFromSection(p_data, &local_bits_processed);
                p_key_char_start = p_data + (local_bits_processed>>BITS_TO_BYTES);

                if(object_key_length > MAX_OBJECT_KEY_LENGTH)
                {
                    object_key_length = MAX_OBJECT_KEY_LENGTH;               
                }
            
                /*Set object ref fields*/
                p_obj_ior->object_location.module_id = module_id;
                p_obj_ior->object_location.carousel_id = carousel_id;
                p_obj_ior->object_location.object_key_length = object_key_length;
                memcpy(p_obj_ior->object_location.object_key, p_key_char_start, object_key_length);
            }
            else /*Component ID tag not equal to TAG_OBJECTLOCATION*/
            {
                DSMError(DSM_RECOVERABLE_ERROR|SIENQ_COMPONENT_ID_NOT_OBJECT_LOCATION);
            }

            /* adjust pointer to end of ObjectLocation */
            local_bits_processed = component_data_start + (component_data_length * BITS_IN_BYTE);

            /****************** extract DSM::ConnBinder *********************/

            component_id_tag = ULRetrieveLongFromSection(p_data, &local_bits_processed);
            component_data_length = ULRetrieveByteFromSection(p_data, &local_bits_processed);
            component_data_start = local_bits_processed;

            /*If correct tag for connbinder */
            if (component_id_tag == TAG_CONNBINDER)
            {
                number_of_taps = ULRetrieveByteFromSection(p_data, &local_bits_processed);

                /* Search for tap with correct 'use' field*/
                for (tap_count=0; tap_count < number_of_taps; tap_count++ )
                {
                    local_bits_processed += BITS_TAP_ID;

                    tap_use = ULRetrieveShortFromSection(p_data, &local_bits_processed);
                    assoc_tag = ULRetrieveShortFromSection(p_data, &local_bits_processed);
                    local_bits_processed += BITS_SELECTOR_LENGTH;

                    /*If correct use field for BIOP delivery tap*/
                    if (tap_use == BIOP_DEL_PARA_USE )
                    {
                        selector_type = ULRetrieveShortFromSection(p_data, &local_bits_processed);

                        /*If selector correct*/
                        if (selector_type == MESSAGE)
                        {
                            /*If object location descriptor also found OK*/
                            if(object_location_found == TRUE)
                            {
                                status = OK;
                            }

                            p_obj_ior->conn_binder.assoc_tag = assoc_tag;
                            p_obj_ior->conn_binder.trans_id = ULRetrieveLongFromSection(p_data, &local_bits_processed);
                            p_obj_ior->conn_binder.timeout = ULRetrieveLongFromSection(p_data, &local_bits_processed);

                            break;
                        }
                        else /*Selector Type not equal to MESSAGE*/
                        {
                            DSMError(DSM_RECOVERABLE_ERROR|SIENQ_SELECTOR_NOT_MESSAGE);
                        }

                    }
                    else /*Delivery Tap Use not equal to BIOP_DEL_PARA_USE*/
                    {
                        DSMError(DSM_RECOVERABLE_ERROR|SIENQ_TAP_USE_NOT_BIOP_DEL_PARA);
                    }
                }
            }
            else /*Component ID tag not equal to TAG_CONNBINDER*/
            {
                DSMError(DSM_RECOVERABLE_ERROR|SIENQ_COMPONENT_ID_NOT_TAG_CONNBINDER);
            }

            /* adjust pointer to end of component data for ConnBinder */
            local_bits_processed = component_data_start + (component_data_length * BITS_IN_BYTE);
        }
        else /*Profile ID tag not equal to TAG_BIOP*/
        {
            DSMError(DSM_RECOVERABLE_ERROR|SIENQ_PROFILE_ID_NOT_TAG_BIOP);
        }

        local_bits_processed = (ULONG)((ULONG)(profile_data_length * BITS_IN_BYTE) + bits_to_start_biop_msg);
    }
    else /*Object Type mismatch*/
    {
        DSMError(DSM_RECOVERABLE_ERROR|SIENQ_MISMATCHED_OBJECT_TYPE);
    }

    *p_bits_processed = local_bits_processed;

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : SkipToBlockDataByte
 *  Description   : Skip data to Block Data Byte
 *
 *  Parameters    :
 *  input         : section
 *                  p_bits_processed
 *
 *  output        : p_bits_processed
 *                  p_dsm_sec_hdr
 *
 *  Changes       :
 *  Returns       :
 *
 ********************************************************************************/
void SkipToBlockDataByte(UBYTE *section,
                         ULONG *p_bits_processed,
                         DSMCC_SEC_HDR *p_dsm_sec_hdr,
                         USHORT *p_block_number)
{
    ProcessSectionHeader(section,
                         p_bits_processed,
                         p_dsm_sec_hdr);

    SkipDsmccDldDataHeader(section,
                           p_bits_processed);

    *p_bits_processed += BITS_MODULE_ID
                      +  BITS_MODULE_VERSION
                      +  BITS_RESERVED_8;
    
    *p_block_number = ULRetrieveShortFromSection(section, p_bits_processed);
}


/****************************************************************************
 *
 *  Function Name : SkipIopIor
 *  Description   :
 *
 *  Input Params  : p_data,
 *                  p_bits_processed
 *
 *
 *  Output Params : p_bits_processed
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void SkipIopIor(UBYTE *p_data,
                ULONG *p_bits_processed)
{
    ULONG type_id_length;
    ULONG profile_data_length;
    ULONG local_bits_processed;

    local_bits_processed = *p_bits_processed;

    type_id_length = ULRetrieveLongFromSection(p_data, &local_bits_processed);
    local_bits_processed +=  (ULONG)(type_id_length * BITS_IN_BYTE);
    local_bits_processed += BITS_NUM_TAGGED_PROFILES;
    local_bits_processed += BITS_PROFILE_ID_TAG;
    profile_data_length = ULRetrieveLongFromSection(p_data, &local_bits_processed);
    local_bits_processed += (ULONG)(profile_data_length * BITS_IN_BYTE);

    *p_bits_processed = local_bits_processed;
}


/*******************************************************************************
 *
 *  Function Name : ULRetrieveByteFromSection
 *  Description   : Retrieves a Byte from an array of bytes
 *
 *  Parameters    : UBYTE *inbytes Pointer to the start of the array of bytes
 *                  USHORT *bits_processed Pointer to the number of bits processed from array
 *  Changes       : USHORT *bits_processed Pointer to the number of bits processed from array
 *  Returns       : UBYTE The UBYTE required
 *
 ******************************************************************************/
UBYTE ULRetrieveByteFromSection(UBYTE *inbytes, ULONG *bits_processed)
{
    UBYTE outval;

    outval = inbytes[(bits_processed[0] >> BITS_TO_BYTES)];
    bits_processed[0] += BITS_IN_BYTE;

    return (outval);
}


/*******************************************************************************
 *
 *  Function Name : ULRetrieveShortFromSection
 *  Description   : Retrieves Short from an array of bytes
 *
 *  Parameters    : UBYTE *inbytes Pointer to the start of the array of bytes
 *                  USHORT *bits_processed Pointer to the number of bits processed from array
 *  Changes       : USHORT *bits_processed Pointer to the number of bits processed from array
 *  Returns       : USHORT The Short required
 *
 ******************************************************************************/
USHORT ULRetrieveShortFromSection(UBYTE *inbytes, ULONG *bits_processed)
{
    USHORT outval;

    outval = (USHORT)((inbytes[(bits_processed[0] >> BITS_TO_BYTES)] * BYTE_OFFSET)
          + inbytes[(bits_processed[0] >> BITS_TO_BYTES) + 1]);
    bits_processed[0] += BITS_IN_SHORT;

    return (outval);
}


/*******************************************************************************
 *
 *  Function Name : ULRetrieveLongFromSection
 *  Description   : Retrieves a Long from an array of bytes
 *
 *  Parameters    : UBYTE *inbytes Pointer to the start of the array of bytes
 *                  USHORT *bits_processed Pointer to the number of bits processed from array
 *  Changes       : USHORT *bits_processed Pointer to the number of bits processed from array
 *  Returns       : USHORT The Long required
 *
 ******************************************************************************/
ULONG ULRetrieveLongFromSection(UBYTE *inbytes, ULONG *bits_processed)
{
    ULONG outval = 0;

#ifdef ENABLE_LP64_SUPPORT
      /*typecasting with ULONG means taking 64 bit result value which was causing corruption in first 4 bytes on 64 bit platforms.*/
      outval = (uint32_t)((inbytes[(bits_processed[0] >> BITS_TO_BYTES)] * LONG_OFFSET)
              + (inbytes[(bits_processed[0] >> BITS_TO_BYTES) + 1] * SHORT_OFFSET)
              + (inbytes[(bits_processed[0] >> BITS_TO_BYTES) + 2] * BYTE_OFFSET)
              + (inbytes[(bits_processed[0] >> BITS_TO_BYTES) + 3]));
#else
      outval = (ULONG)((inbytes[(bits_processed[0] >> BITS_TO_BYTES)] * LONG_OFFSET)
              + (inbytes[(bits_processed[0] >> BITS_TO_BYTES) + 1] * SHORT_OFFSET)
              + (inbytes[(bits_processed[0] >> BITS_TO_BYTES) + 2] * BYTE_OFFSET)
              + (inbytes[(bits_processed[0] >> BITS_TO_BYTES) + 3]));
#endif

    bits_processed[0] += BITS_IN_LONG;

    return (outval);
}


/*******************************************************************************
 *
 *  Function Name : ULRetrieveShortBitsFromSection
 *  Description   : Retrieves a part of a long from an array of bytes
 *
 *  Parameters    : UBYTE *inbytes Pointer to the start of the array of bytes
 *                  USHORT *bits_processed Pointer to the number of bits processed from array
 *                  UBYTE  Number of bits to be returned
 *  Changes       : USHORT *bits_processed Pointer to the number of bits processed from array
 *  Returns       : USHORT The bits in the short required
 *
 ******************************************************************************/
USHORT ULRetrieveShortBitsFromSection(UBYTE *inbytes, ULONG *bits_processed, UBYTE bits_wanted)
{
    USHORT bit_shift = 0, bits = 0;
    USHORT bits_used = 0 ;
    USHORT outval = 0;
    ULONG  byte_offset=0;
    UBYTE mask1= 0 ,mask2 = 0;
    USHORT tot_bits;

    byte_offset = (bits_processed[0] >> 3);
    bits_used   = (bits_processed[0] & 7);

    if ((bits_wanted == 16) && (bits_used == 0))
    {
        outval = (inbytes[byte_offset] * 256)+ inbytes[byte_offset + 1];
    }
    else
    {
        if ((bits_used + bits_wanted) > 16)
        {
            /*printf("\nNot done yet 3 bytes %x  %x %x ",inbytes[0], byte_offset, bits_used); */
            outval = 0;
        }
        else
        {
            tot_bits = bits_used + bits_wanted;
            bit_shift = 16 - tot_bits;

            /* set up upper byte mask */
            for (bits = bits_used; bits < 8; bits++)
            {
                mask1 |= BIT_VALUES[bits];
            }

            /* set up lower byte mask           */
            for (bits = 8; bits < tot_bits; bits++)
            {
                mask2 |= BIT_VALUES[bits - 8];
            }
            outval = ((inbytes[byte_offset] & mask1) * 256) + (inbytes[byte_offset + 1] & mask2);
            outval = (outval >> bit_shift);
        }
    }

    bits_processed[0] += bits_wanted ;

    return (outval);
}


/****************************************************************************
 *  Function Name : ExtractDbdDescriptor
 *  Description   : Extract Data Broadcast Descriptor
 *
 *  Input Params  : obj_name
 *                  p_obj_name_len
 *                  max_name_len
 *                  es_pid
 *
 *  Output Params :
 *
 *  Changes       :
 *  Returns       : OK,
 *                  DSM_FAILED_TO_ACCESS_DATA,
 *
 ******************************************************************************/
STATUS ExtractDbdDescriptor(UBYTE *section,
                            ULONG *p_bits_processed,
                            UBYTE *obj_name,
                            UBYTE *p_obj_name_len,
                            ULONG *p_dsi_trans_id,
                            UBYTE max_name_len)
{
    STATUS status = DSM_FAILED_TO_ACCESS_DATA;
    ULONG local_bits_processed;
    USHORT user_info_len;
    UBYTE taps_count;
    UBYTE serv_context_len;
    UBYTE descriptor_tag;
    USHORT i;

    local_bits_processed = *p_bits_processed;

    taps_count = ULRetrieveByteFromSection(section, &local_bits_processed);

    local_bits_processed += taps_count * BITS_IN_BYTE;
    serv_context_len = ULRetrieveByteFromSection( section, &local_bits_processed);

    local_bits_processed += serv_context_len * BITS_IN_BYTE;
    user_info_len = ULRetrieveShortFromSection(section, &local_bits_processed);

    if(user_info_len != 0)
    {
        descriptor_tag = ULRetrieveByteFromSection( section, &local_bits_processed);

        if (descriptor_tag == DATA_BROADCAST_DESC_TAG_VALUE)
        {
            local_bits_processed += BITS_DESCRIPTOR_LENGTH
                                 + BITS_DATA_BROADCAST_ID
                                 + BITS_DBD_COMPONENT_TAG;

            //selector_len = ULRetrieveByteFromSection( section, &local_bits_processed);
            local_bits_processed += BITS_SELECTOR_LENGTH;

            local_bits_processed += BITS_CAROUSEL_TYPE_ID
                                 + BITS_RESERVED_6;

            *p_dsi_trans_id = ULRetrieveLongFromSection( section, &local_bits_processed);

            local_bits_processed += BITS_TIMEOUT_DSI
                                 + BITS_TIMEOUT_DII
                                 + BITS_RESERVED_2
                                 + BITS_LEAK_RATE
                                 + BITS_ISO639LANG;

            *p_obj_name_len = ULRetrieveByteFromSection( section, &local_bits_processed);

            if(max_name_len >= *p_obj_name_len)
            {
                status = OK;

                /*Store URL*/
                for (i=0; i < *p_obj_name_len; i++)
                {
                    *obj_name = ULRetrieveByteFromSection( section, &local_bits_processed);
                    obj_name++;
                }
            }
        }
    }
    *p_bits_processed = local_bits_processed;

    return(status);
}


/****************************************************************************
 *
 *  Function Name : ExtractIopIor
 *  Description   : Extract Connbinder and ObjectLocation params for
 *                  a desired object type from the IOR descriptor
 *
 *  Input Params  : p_data,
 *                  p_bits_processed
 *                  p_target_obj_type
 *
 *
 *  Output Params : p_obj_ior
 *
 *  Changes       :
 *  Returns       : NOT_OK,
 *                  OK
 *
 ******************************************************************************/
STATUS ExtractIopIor(UBYTE *p_data,
                     ULONG *p_bits_processed,
                     IOP_IOR *p_obj_ior)
{
    ULONG   profile_id_tag = 0;
    ULONG   component_id_tag = 0;
    ULONG   profile_data_length = 0;
    ULONG   type_id_length = 0;
    USHORT  assoc_tag = 0;
    USHORT  tap_use = 0;
    USHORT  selector_type = 0;
    ULONG  component_data_start = 0;
    UBYTE   *p_key_char_start = NULL;
    UBYTE   component_data_length = 0;
    UBYTE   object_key_length = 0;
    ULONG  number_of_taps = 0;
    ULONG  tap_count = 0;
    ULONG  local_bits_processed = 0;
    ULONG  bits_to_start_biop_msg = 0;
    ULONG carousel_id = 0;
    USHORT  module_id = 0;
    BOOLEAN object_location_found = FALSE;
    STATUS  status = NOT_OK;

    local_bits_processed = *p_bits_processed;

    type_id_length = ULRetrieveLongFromSection(p_data, &local_bits_processed);
    
    local_bits_processed +=  (ULONG)(type_id_length * BITS_IN_BYTE);    /* skip typeId */

    /* DVB guildline: no alignment stuffing bytes for DVB system */
    local_bits_processed += BITS_NUM_TAGGED_PROFILES;

    /* DVB guildline: process the first tagged profile */
    profile_id_tag = ULRetrieveLongFromSection(p_data, &local_bits_processed);
    profile_data_length = ULRetrieveLongFromSection(p_data, &local_bits_processed);
    bits_to_start_biop_msg = local_bits_processed;
    
    /* Check for correct 'id' field*/
    if(profile_id_tag == TAG_BIOP) 
    {
        local_bits_processed += BITS_PROFILE_DATA_BYTE_ORDER
                             +  BITS_NUM_TAGGED_COMPONENTS;
 
        /****************** extract BIOP::ObjectLocation ****************/

        component_id_tag = ULRetrieveLongFromSection(p_data, &local_bits_processed);
        component_data_length = ULRetrieveByteFromSection(p_data, &local_bits_processed);
        component_data_start = local_bits_processed;

        /*If correct tag for object location desc*/
        if (component_id_tag == TAG_OBJECTLOCATION)
        {
            object_location_found = TRUE;

            /*Extract carousel ID*/
            carousel_id = ULRetrieveLongFromSection(p_data, &local_bits_processed);

            /*Extract module_id*/
            module_id = ULRetrieveShortFromSection(p_data, &local_bits_processed);

            local_bits_processed += BITS_VERSION_MAJOR
                                 +  BITS_VERSION_MINOR;

            /*Extract object key data*/
            object_key_length = ULRetrieveByteFromSection(p_data, &local_bits_processed);
            p_key_char_start = p_data + (local_bits_processed>>BITS_TO_BYTES);

            if(object_key_length > MAX_OBJECT_KEY_LENGTH)
            {
                object_key_length = MAX_OBJECT_KEY_LENGTH;               
            }
            
            /*Set object ref fields*/
            p_obj_ior->object_location.module_id = module_id;
            p_obj_ior->object_location.carousel_id = carousel_id;
            p_obj_ior->object_location.object_key_length = object_key_length;
            memcpy(p_obj_ior->object_location.object_key, p_key_char_start, object_key_length);
        }
        else /*Component ID tag not equal to TAG_OBJECTLOCATION*/
        {
            DSMError(DSM_RECOVERABLE_ERROR|SIENQ_COMPONENT_ID_NOT_OBJECT_LOCATION);
        }

        /* adjust pointer to end of ObjectLocation */
        local_bits_processed = component_data_start + (component_data_length * BITS_IN_BYTE);

        /****************** extract DSM::ConnBinder *********************/

        component_id_tag = ULRetrieveLongFromSection(p_data, &local_bits_processed);
        component_data_length = ULRetrieveByteFromSection(p_data, &local_bits_processed);
        component_data_start = local_bits_processed;

        /*If correct tag for connbinder */
        if (component_id_tag == TAG_CONNBINDER)
        {
            number_of_taps = ULRetrieveByteFromSection(p_data, &local_bits_processed);

            /* Search for tap with correct 'use' field*/
            for(tap_count=0; tap_count < number_of_taps; tap_count++ )
            {
                local_bits_processed += BITS_TAP_ID;

                tap_use = ULRetrieveShortFromSection(p_data, &local_bits_processed);
                assoc_tag = ULRetrieveShortFromSection(p_data, &local_bits_processed);
                local_bits_processed += BITS_SELECTOR_LENGTH;

                /*If correct use field for BIOP delivery tap*/
                if(tap_use == BIOP_DEL_PARA_USE )
                {
                    selector_type = ULRetrieveShortFromSection(p_data, &local_bits_processed);

                    /*If selector correct*/
                    if(selector_type == MESSAGE)
                    {
                        /*If object location descriptor also found OK*/
                        if(object_location_found == TRUE)
                        {
                            status = OK;
                        }

                        p_obj_ior->conn_binder.assoc_tag = assoc_tag;
                        p_obj_ior->conn_binder.trans_id = ULRetrieveLongFromSection(p_data, &local_bits_processed);
                        p_obj_ior->conn_binder.timeout = ULRetrieveLongFromSection(p_data, &local_bits_processed);

                        break;
                    }
                    else /*Selector Type not equal to MESSAGE*/
                    {
                        DSMError(DSM_RECOVERABLE_ERROR|SIENQ_SELECTOR_NOT_MESSAGE);
                    }

                }
                else /*Delivery Tap Use not equal to BIOP_DEL_PARA_USE*/
                {
                    DSMError(DSM_RECOVERABLE_ERROR|SIENQ_TAP_USE_NOT_BIOP_DEL_PARA);
                }
            }
        }
        else /*Component ID tag not equal to TAG_CONNBINDER*/
        {
            DSMError(DSM_RECOVERABLE_ERROR|SIENQ_COMPONENT_ID_NOT_TAG_CONNBINDER);
        }

        /* adjust pointer to end of component data for ConnBinder */
        local_bits_processed = component_data_start + (component_data_length * BITS_IN_BYTE);
    }
    else /*Profile ID tag not equal to TAG_BIOP*/
    {
        DSMError(DSM_RECOVERABLE_ERROR|SIENQ_PROFILE_ID_NOT_TAG_BIOP);
    }

    local_bits_processed = (ULONG)((profile_data_length * BITS_IN_BYTE) + bits_to_start_biop_msg);

    *p_bits_processed = local_bits_processed;

    return(status);
}


