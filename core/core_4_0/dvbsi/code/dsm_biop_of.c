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
*  Project Name        :    XTV Core
*  Task/Module Name    :    DVBSI: DSMCC
*  File Name           :    dsm_biop.c
*  Author              :    N Howroyd (based on work by K.Cheung)
*  Originated          :
*
*  Description         :    This file contains SI enquiry utility functions used by
*                           DSMCC to process BIOPS held in section memory.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.13  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:08:12  $
*
******************************************************************************/
/* ANSI includes */
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "database.h"
#include "enqutils.h"
#include "cmi_cmm.h"
#include "dsm_pu_of.h"
#include "dsm_nq_of.h"
#include "dsm_err.h"
#include "coredbg.h"

/* Intramodule includes */
#include "dsm_biop_of.h"
#include "dsm_util_of.h"

/*Buffer used for processing BIOP headers split between 2 sections*/
static XSECT_INFO  f_x_section_info;/*Phase 1 only*/

static STATUS GetObjectKind(UBYTE *p_object_kind_char, UBYTE *p_object_kind);

/****************************************************************************
 *
 *  Function Name : ProcessBiopMsgHeader
 *  Description   : Check BIOP header integrity and get BIOP message length
 *
 *  Input Params  : p_data
 *  Output Params : p_bits_processed
 *                  p_biop_msg_length
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ProcessBiopMsgHeader(UBYTE *p_data,
                            ULONG *p_bits_processed,
                            ULONG *p_biop_msg_length)
{
    ULONG magic;
    ULONG local_bits_processed;
    STATUS status = DATA_CORRUPTED;

    local_bits_processed = *p_bits_processed;
    magic = ULRetrieveLongFromSection(p_data, &local_bits_processed);

    if (magic == BIOP_MAGIC_VALUE)
    {
        local_bits_processed += BITS_BIOP_VERSION_MAJOR
                             + BITS_BIOP_VERSION_MINOR
                             + BITS_BYTE_ORDER
                             + BITS_MESSAGE_TYPE;

        /*Get message length in bytes*/
        *p_biop_msg_length = ULRetrieveLongFromSection(p_data, &local_bits_processed);

        status = OK;
    }
    else
    {
        DSMError(DSM_RECOVERABLE_ERROR|SIENQ_INVALID_BIOP_HEADER);
    }

    *p_bits_processed = local_bits_processed;

    return( status );
}


/****************************************************************************
 *
 *  Function Name : ExtractBiopInfo
 *  Description   : Process the BIOP sub header and attempt to match object key
 *
 *  Input Params  : p_data
 *                  p_bits_processed
 *                  p_target_obj_ref
 *
 *
 *  Output Params : p_target_obj_ref
 *
 *  Changes       :
 *  Returns       : OK,
 *                  DSM_OBJ_NOT_MATCHED
 *
 ******************************************************************************/
STATUS ExtractBiopInfo(UBYTE *p_data,
                       ULONG *p_bits_processed,
                       DSMCC_OBJECT_REF *p_target_obj_ref)

{
    STATUS status = OBJ_NOT_MATCHED;
    ULONG obj_kind_length;
    USHORT obj_info_length;
    UBYTE obj_key_length;
    UBYTE *p_key_char_start;
    UBYTE service_context_length;
    ULONG local_bits_processed;
    UBYTE *p_kind_char_start;

    local_bits_processed = *p_bits_processed;

    /*Extract descriptor information*/

    obj_key_length = ULRetrieveByteFromSection(p_data, &local_bits_processed);
    p_key_char_start = p_data + (local_bits_processed >> BITS_TO_BYTES);
    local_bits_processed += (obj_key_length * BITS_IN_BYTE);

    obj_kind_length = ULRetrieveLongFromSection(p_data, &local_bits_processed);
    p_kind_char_start = p_data + (local_bits_processed >> BITS_TO_BYTES);
    local_bits_processed += (ULONG)(obj_kind_length * BITS_IN_BYTE);

    obj_info_length = ULRetrieveShortFromSection(p_data, &local_bits_processed);
    local_bits_processed += (ULONG)(obj_info_length * BITS_IN_BYTE);

    service_context_length = ULRetrieveByteFromSection(p_data, &local_bits_processed);
    local_bits_processed += (service_context_length * BITS_IN_BYTE);
    
    if(p_target_obj_ref->ior.object_location.object_key_length == 0)
    {
        status = OK;
    }  
    /*Verify key length match and then key string match*/
    else if((obj_key_length == p_target_obj_ref->ior.object_location.object_key_length) && 
            (obj_key_length <= MAX_OBJECT_KEY_LENGTH) &&
            (memcmp(p_key_char_start, p_target_obj_ref->ior.object_location.object_key, obj_key_length) == 0))
    {
        status = OK;
    }

    if(status == OK)
    {
        /*Determine kind of object*/
        status = GetObjectKind(p_kind_char_start, &(p_target_obj_ref->obj_data.object_kind));
    }

    *p_bits_processed = local_bits_processed;

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : SkipToNextBiopMsg
 *  Description   : Move the pointer to point at the next biop message, updates
 *                  'p_dsm_sec_hdr' and 'bits_processed' accordingly.
 *
 *  Parameters    :
 *  input         : access,
 *                  p_section,
 *                  p_bits_processed,
 *                  biop_msg_length
 *                  p_dsm_sec_hdr,
 *                  bits_biop_msg_start
 *                  p_block_number
 *
 *  output        : p_dsm_sec_hdr,
 *                  p_bits_processed,
 *
 *  Changes       : p_bits_processed
 *                  p_section
 *                  p_dsm_sec_hdr
 *                  p_block_number
 *                  
 *  Returns       : OK,
 *                  ERROR
 *
 ******************************************************************************/

STATUS SkipToNextBiopMsg(DB_ACCESS_CONTROL *access,
                         UBYTE **p_section,
                         ULONG *p_bits_processed,
                         DSMCC_SEC_HDR *p_dsm_sec_hdr,
                         ULONG biop_msg_length,
                         ULONG bits_biop_msg_start,
                         USHORT *p_block_number)
{
    STATUS status = ERROR;
    BOOLEAN next_msg_found = FALSE;
    ULONG current_sec_data_size;
    ULONG biop_data_in_section;
    ULONG local_bits_processed;
    ULONG  biop_msg_end_marker;
    ULONG remaining_biop_length;
    USHORT next_block_num;

    local_bits_processed = *p_bits_processed;

    remaining_biop_length =  biop_msg_length + (BITS_BIOP_MSG_HDR>>BITS_TO_BYTES);  /* make copy of remaining data length */

    biop_msg_end_marker = (ULONG)(bits_biop_msg_start >> BITS_TO_BYTES) + remaining_biop_length;
    current_sec_data_size = (ULONG)(p_dsm_sec_hdr->section_end - BITS_CRC32) >> BITS_TO_BYTES;

    /* Check if biop message is within current section */
    if ( biop_msg_end_marker <= current_sec_data_size )
    {
        /**** Next BIOP does start in this section ****/

        local_bits_processed = (ULONG)(biop_msg_end_marker * BITS_IN_BYTE);
        status = OK;
    }
    else
    {
        /**** Next BIOP does not start in this section ****/

        /* Calculate the size of BIOP data in current section */
        biop_data_in_section = (ULONG)( p_dsm_sec_hdr->section_end
                                        - bits_biop_msg_start
                                        - BITS_CRC32    ) >> BITS_TO_BYTES;

        remaining_biop_length -= biop_data_in_section;

        /* Loop until end of biop message is reached, or error found */
        while (next_msg_found == FALSE )
        {
            status = ERROR;
            next_block_num = (*p_block_number) + 1;

            if(LocateDsmccSection(access, next_block_num, p_section)== OK )
            {
                /*New section*/
                status = OK;
                local_bits_processed = 0;

                /* Move pointer to start of block data byte */
                SkipToBlockDataByte(*p_section,
                                    &local_bits_processed,
                                    p_dsm_sec_hdr,
                                    p_block_number);    /* header is now updated */

                /* Calculate data size of current section  */
                current_sec_data_size = (ULONG)(p_dsm_sec_hdr->section_end
                                                - local_bits_processed
                                                - BITS_CRC32) >> BITS_TO_BYTES;

                /*  Check if remaining_biop_length is within current section */
                if(current_sec_data_size > remaining_biop_length)
                {
                    next_msg_found = TRUE;
                    local_bits_processed += (ULONG)(remaining_biop_length * BITS_IN_BYTE);
                }
                else
                {
                    remaining_biop_length -= current_sec_data_size;
                }
            }
            else /*Error : Section could not be located*/
            {
                DSMError(DSM_RECOVERABLE_ERROR|SIENQ_SECTION_LOCATION_FAILURE);
                break;
            }
        }
    }

    *p_bits_processed = local_bits_processed;

    return(status);
}


#ifndef CORE_DSMCC_OPEN_FILTER
/****************************************************************************
 *
 *  Function Name : ReadSectionData
 *  Description   : Reads specified object from section memory
 *
 *  Input Params  : p_access
 *                  p_section
 *                  p_target_obj_ref
 *                  buffer
 *                  buffer_size
 *
 *  Output Params : buffer
 *  Changes       :
 *  Returns       : OK,
 *                  DSM_FAILED_TO_ACCESS_DATA
 *
 ******************************************************************************/
STATUS ReadSectionData(DB_ACCESS_CONTROL *p_access,
                       UBYTE **p_section,
                       DSMCC_OBJECT_REF *p_target_obj_ref,
                       UBYTE *buffer,
                       ULONG buffer_size)
{
    ULONG bytes_copied = 0;
    USHORT obj_read_block_section;
    ULONG object_size;
    STATUS status;
    DSMCC_SEC_HDR dsm_sec_hdr = { 0 };

    object_size = p_target_obj_ref->obj_data.object_size;

    if((buffer != NULL) && (buffer_size >= object_size))
    {
        /*Start with first section*/
        obj_read_block_section = p_target_obj_ref->obj_data.data_start_block_num;

        /*Locate first section*/
        status = LocateDsmccSection(p_access, obj_read_block_section, p_section);

        if(status == OK)
        {
            status = ExtractFirstObjData(*p_section,
                                         p_target_obj_ref,
                                         &bytes_copied,
                                         buffer,
                                         &dsm_sec_hdr);
        }
        else /*Error : Failed to locate next section*/
        {
            DSMError(DSM_RECOVERABLE_ERROR|SIENQ_SECTION_LOCATION_FAILURE);
        }

        /*Until all data copied to buffer*/
        while (status == DATA_INCOMPLETE )
        {
            /*locate next section and copy object data to buffer*/

            obj_read_block_section++;
            status = LocateDsmccSection(p_access, obj_read_block_section, p_section);

            if(status == OK)
            {
                status = ExtractRemainingObjData(*p_section,
                                                 &bytes_copied,
                                                 (buffer + bytes_copied),
                                                 object_size,
                                                 &dsm_sec_hdr);
            }
            else /*Error : Failed to locate next section*/
            {
                DSMError(DSM_RECOVERABLE_ERROR|SIENQ_SECTION_LOCATION_FAILURE);
                break;
            }
        }
    }
    else /*Error: Invalid buffer*/
    {
        DSMError(DSM_RECOVERABLE_ERROR|SIENQ_BUFFER_ERROR);
        status = DSM_BUFFER_ERROR;
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : ExtractFirstObjData
 *  Description   : ULRetrieves first object data from a section which has
 *                  the objects BIOP hdr resident. i.e. Used for the first read
 *                  of an object
 *
 *  Parameters    :
 *  input         : p_data
 *                  p_target
 *
 *  output          p_bytes_read
 *                  data_buffer
 *  Changes       :
 *  Returns       : OK
 *                  DATA_INCOMPLETE
 *
 ******************************************************************************/
STATUS ExtractFirstObjData(UBYTE *p_data,
                           DSMCC_OBJECT_REF *p_target,
                           ULONG *p_bytes_read,
                           UBYTE *data_buffer,
                           DSMCC_SEC_HDR *p_dsm_sec_hdr)
{
    ULONG bits_processed;
    ULONG available_data_size;
    ULONG unread_data_size;
    STATUS status = OK;

    ProcessSectionHeader(p_data,
                         &bits_processed,
                         p_dsm_sec_hdr);

    /*Amount of data space left in this section*/
    available_data_size = (ULONG)(p_dsm_sec_hdr->section_end - BITS_CRC32)>> BITS_TO_BYTES;
    available_data_size -= p_target->obj_data.data_location;

    /*Unread bytes so far same as size of object*/
    unread_data_size = p_target->obj_data.object_size;

    /*If object contained solely within this section*/
    if(available_data_size >= unread_data_size)
    {
        *p_bytes_read = unread_data_size;
    }
    else /* object data is spread across two or more sections */
    {
        *p_bytes_read = available_data_size;
        status = DATA_INCOMPLETE;
    }

    memcpy(data_buffer,
           &p_data[p_target->obj_data.data_location],
           *p_bytes_read);

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : ExtractRemainingObjData
 *  Description   : ULRetrieves remaining object data from a section which is not
 *                  the section with the objects BIOP hdr resident.
 *
 *  Parameters    :
 *  input         : p_data
 *                  data_buffer
 *                  object_size
 *
 *  output        : p_bytes_read
 *                  data_buffer
 *  Changes       :
 *  Returns       : OK,
 *                  DATA_INCOMPLETE
 *
 ******************************************************************************/
STATUS ExtractRemainingObjData(UBYTE *p_data,
                               ULONG *p_bytes_read,
                               UBYTE *data_buffer,
                               ULONG object_size,
                               DSMCC_SEC_HDR *p_dsm_sec_hdr)
{
    ULONG unread_data_size;
    ULONG bytes_to_copy;
    ULONG available_data_size=0;
    ULONG bits_processed=0;
    ULONG section_offset;
    STATUS status = OK;
    USHORT block_number;

    SkipToBlockDataByte(p_data,
                        &bits_processed,
                        p_dsm_sec_hdr,
                        &block_number);

    /*Amount of data space left in this section*/
    available_data_size = (ULONG)(p_dsm_sec_hdr->section_end
                                    - bits_processed
                                    - BITS_CRC32  ) >> BITS_TO_BYTES;

    /*Unread bytes so far*/
    unread_data_size = object_size - *p_bytes_read;

    /*If object not completely contained within this section*/
    if (unread_data_size > available_data_size)
    {
        bytes_to_copy = available_data_size;
        status = DATA_INCOMPLETE;
    }
    else
    {
        bytes_to_copy = unread_data_size;
    }

    section_offset = (bits_processed >> BITS_TO_BYTES);

    memcpy(data_buffer,
           &p_data[section_offset],
           bytes_to_copy);

    *p_bytes_read += bytes_to_copy;

    return(status);
}
#endif /* !CORE_DSMCC_OPEN_FILTER */


/*******************************************************************************
 *
 *  Function Name : LocateObjectInModule
 *  Description   : Search each section of data until a matching object is found or
 *                  all sections are exhausted.
 *                  When a BIOP message is split, the current section and the next
 *                  section will be copied to a contiguous buffer for processing.
 *
 *  Parameters    :
 *  input         : access
 *                  p_section
 *                  p_bits_processed
 *                  p_dsm_sec_hdr
 *                  p_target_obj_ref
 *
 *  output :        p_dsm_sec_hdr
 *                  p_bits_processed
 *                  p_target_obj_ref
 *
 *  Changes       :
 *  Returns       : OK
 *                  ERROR
 *
 ******************************************************************************/
STATUS LocateObjectInModule(DB_ACCESS_CONTROL *access,
                            UBYTE **p_section,
                            ULONG *p_bits_processed,
                            DSMCC_SEC_HDR *p_dsm_sec_hdr,
                            DSMCC_OBJECT_REF *p_target_obj_ref)
{
    STATUS status = ERROR;
    BOOLEAN stop_searching = FALSE;
    ULONG biop_msg_length;
    ULONG bits_to_section_end;
    ULONG bits_to_biop_msg_start = 0;
    ULONG local_bits_processed = 0;
    USHORT block_number;

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"LocateObjectInModule", "Entered with mod id: %lu",
                 p_target_obj_ref->ior.object_location.module_id));
    
    /*Process first Download Data Block header of first section*/
    SkipToBlockDataByte(*p_section,
                        &local_bits_processed,
                        p_dsm_sec_hdr,
                        &block_number);

    if(*p_bits_processed != 0)
    {
        local_bits_processed = *p_bits_processed;
    }

    while(stop_searching == FALSE)
    {
        status = ERROR;

        /*Mark this, the beginning of the BIOP message*/
        bits_to_biop_msg_start = local_bits_processed;

        /*Calculate number of data bits to end of section*/
        bits_to_section_end = (ULONG)(p_dsm_sec_hdr->section_end - local_bits_processed - BITS_CRC32);

        DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"LocateObjectInModule", "bits_to_section_end: %lu",
                 bits_to_section_end));

        if(bits_to_section_end == 0)
        {
            break;
        }
        
        /*If BIOP header is split between two sections*/
        if (bits_to_section_end < BITS_BIOP_MSG_HDR)
        {
            status = ProcessIncompleteBiopHeader(access,
                                                 p_section,
                                                 p_dsm_sec_hdr,
                                                 p_target_obj_ref,
                                                 bits_to_section_end,
                                                 bits_to_biop_msg_start,
                                                 &block_number,
                                                 &biop_msg_length,
                                                 &f_x_section_info);


        }
        else
        {
            status = ProcessCompleteBiopHeader(access,
                                               p_section,
                                               p_dsm_sec_hdr,
                                               p_target_obj_ref,
                                               &local_bits_processed,
                                               bits_to_section_end,
                                               bits_to_biop_msg_start,
                                               &block_number,
                                               &biop_msg_length,
                                               &f_x_section_info);
        }

        /*If this isnt the object we are looking for*/
        if (status == OBJ_NOT_MATCHED)
        {
            /*Skip to the next BIOP msg if it exists*/
            status = SkipToNextBiopMsg(access,
                                       p_section,
                                       &local_bits_processed,
                                       p_dsm_sec_hdr,
                                       biop_msg_length,
                                       bits_to_biop_msg_start,
                                       &block_number);

            if(status != OK)
            {
                stop_searching = TRUE;
            }

        }
        else /* Object found OK or some other status returned*/
        {
            /*Stop searching and pass up this status*/
            stop_searching = TRUE;
        }
    }

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"LocateObjectInModule", "Exit with status: %lu for mod id: %lu",
                 status, p_target_obj_ref->ior.object_location.module_id));

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : ProcessBiopMsgSubHeader
 *  Description   : Extract info on object with matching object key which is
 *                  required for subsequently reading the object from section memory
 *                  NOTE: Function expects contiguous BIOP.
 *
 *  Parameters    :
 *  input         : p_data
 *                  p_bits_processed
 *                  current_section_num
 *
 *  output        : p_bits_processed
 *                  obj_ref
 *  Changes       :
 *  Returns       : OK
 *                  ERROR
 *
 ******************************************************************************/
STATUS ProcessBiopMsgSubHeader( UBYTE *p_data,
                                ULONG *p_bits_processed,
                                USHORT current_block_num,
                                DSMCC_OBJECT_REF *p_target_obj_ref)
{
    ULONG bits_processed_marker;
    ULONG biop_msg_body_length;
    ULONG local_bits_processed;
    STATUS status;

    local_bits_processed = *p_bits_processed;

    /*Determine if this BIOP has the object key we are looking for*/
    status = ExtractBiopInfo(p_data,
                             &local_bits_processed,
                             p_target_obj_ref );

    /*Extract BIOP body msg len*/
    biop_msg_body_length = ULRetrieveLongFromSection(p_data, &local_bits_processed);

    /*Keep a marker to position just after 'biop_msg_body_len' field*/
    bits_processed_marker = local_bits_processed;

    /*If this has the matching object key*/
    if(status == OK)
    {
        /*Set 'obj_data' location structure of the object reference (required by ReadSectionData() )*/
        switch(p_target_obj_ref->obj_data.object_kind)
        {
            case (FIL_OBJECT_KIND):
            {
                /*In this case the object is the object_data only (after 'content_length' field)*/
                p_target_obj_ref->obj_data.object_size = ULRetrieveLongFromSection(p_data, &local_bits_processed);
                break;
            }

            case (SRG_OBJECT_KIND):
            case (DIR_OBJECT_KIND):
            {
                /*In this case the object is the whole BIOP body (after 'biop_msg_body_length' field)*/
                p_target_obj_ref->obj_data.object_size = biop_msg_body_length;
                break;
            }

            default:
            {
                /*Do not recognise/ handle this object type*/
                DSMError(DSM_RECOVERABLE_ERROR|SIENQ_UNHANDLED_OBJECT_TYPE);
                status = ERROR;
                break;
            }
        }

        p_target_obj_ref->obj_data.data_location = (USHORT)(local_bits_processed >> BITS_TO_BYTES);
        p_target_obj_ref->obj_data.data_start_block_num = current_block_num;
    
        DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessBiopMsgSubHeader", "data_location: %lu, data_start_block_num: %lu",
                 p_target_obj_ref->obj_data.data_location, p_target_obj_ref->obj_data.data_start_block_num));

    }/*else this is not the BIOP we are looking for*/

    /*Skip to the end of the BIOP msg*/

    /* below change for CQ 797040- STB fails to update the box with the latest application, If individual file size in the app is more than 100k  ...*/

    /* In ProcessCompleteBiopHeader & ProcessIncompleteBiopHeader, p_xsinfo->occupied_buffsize (which cannot be more than 2 section size  
    as it is calculated only for header/sub-header split into 2 sections) is compared against bits processed.
    Bits processed here should not include the biop_msg_body_length as biop_msg_body_length may fall beyond 2 sections.
    Earlier bits processed was including biop_msg_body_length and hence the check ((buffer_bits_processed >> BITS_TO_BYTES) > p_xsinfo->occupied_buffsize)
    in ProcessCompleteBiopHeader/ProcessIncompleteBiopHeader was failing for images of size more than 100k and download was failing, refer cq 797040 */

    local_bits_processed = bits_processed_marker;

    *p_bits_processed = local_bits_processed;

    return(status);
}


/****************************************************************************
 *
 *  Function Name : ProcessMatchedIorInDir
 *  Description   : Process IOR and determine if this is IOR of the named
 *                  object we are looking for
 *
 *  Input Params  : p_data
 *                  p_bits_processed
 *                  target_obj_name
 *                  target_name_length
 *
 *  Output Params : p_obj_ior
 *
 *  Changes       :
 *  Returns       : OK,
 *                  DSM_OBJECT_NOT_FOUND
 *
 ******************************************************************************/
STATUS ProcessMatchedIorInDir(UBYTE *p_data,
                              ULONG *p_bits_processed,
                              UBYTE *target_obj_name,
                              UBYTE  target_name_length,
                              IOP_IOR *p_obj_ior)
{
    USHORT obj_info_length;
    ULONG local_bits_processed;
    UBYTE id_length;
    UBYTE obj_kind_length;
    UBYTE *p_id_char_start;
    STATUS found_status = DSM_OBJECT_NOT_FOUND;

    local_bits_processed = *p_bits_processed;

    local_bits_processed += BITS_NAME_COMPONENT_COUNT;
    id_length = ULRetrieveByteFromSection(p_data, &local_bits_processed);
    p_id_char_start = &(p_data[local_bits_processed >> BITS_TO_BYTES]);

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessMatchedIorInDir", "entered with p_data: 0x%X, *p_bits_processed: %lu, target_obj_name: [%s], target_name_length: %lu, p_obj_ior: 0x%X",
                 p_data,*p_bits_processed,target_obj_name,target_name_length,p_obj_ior));

    if(id_length != 0)
    {
        DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessMatchedIorInDir", "dii_obj_name: [%s]",
                     p_id_char_start));
    }

    /* Compare target name with name in dir binding*/
    if((id_length != 0) &&
       ((id_length-1) == target_name_length) && /*id_length will come with null terminator*/
       (memcmp(target_obj_name, p_id_char_start, target_name_length) == 0))
    {
        /* Found matching object name*/
        found_status = OK;
    }

    /*Skip to IOP:IOR descriptor, even if matching object not found*/
    local_bits_processed += (id_length * BITS_IN_BYTE);
    obj_kind_length = ULRetrieveByteFromSection(p_data, &local_bits_processed);
    local_bits_processed += (obj_kind_length * BITS_IN_BYTE);
    local_bits_processed += BITS_BINDING_TYPE;

    /*If the name matched then this is the IOP:IOR we need to process*/
    if (found_status == OK)
    {
        /* Extract IOR of the name matched object */
        found_status = ExtractIopIor(p_data, &local_bits_processed, p_obj_ior);
    }
    else
    {
        /* Skip IOR for unmatched object */
        SkipIopIor( p_data, &local_bits_processed);
    }

    obj_info_length = ULRetrieveShortFromSection(p_data, &local_bits_processed);
    local_bits_processed += (ULONG)(obj_info_length * BITS_IN_BYTE);

    *p_bits_processed = local_bits_processed;

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessMatchedIorInDir", "exit with  found_status: 0x%X for p_data: 0x%X, *p_bits_processed: %lu, target_obj_name: [0x%X], target_name_length: %lu, p_obj_ior: 0x%X",
                found_status, p_data,*p_bits_processed,target_obj_name,target_name_length,p_obj_ior));

    return (found_status);
}


/****************************************************************************
 *
 *  Function Name : GetNoOfNamedObjects
 *  Description   : Gets the no of objects in the specified path, if path is NULL,
 *                  it returns the total no of objects in SRG
 *  Parameters    : p_data - input : srg buffer pointer
 *                  p_bits_processed  i/o : total bits processed 
 *                  no_of_objects  i/o : no of objects requested & gets updated 
 *                                       with no of objects returned              
 *                  object_request   input : request structure
 *  Changes       :
 *  Returns       :  STATUS      OK if finds an object
 *                               DSM_OBJECT_NOT_FOUND if fails to find an object
 *                                  
 ******************************************************************************/

STATUS GetNoOfNamedObjects(UBYTE *p_data,
                           ULONG *p_bits_processed,
                           USHORT *no_of_objects,
                           OBJECT_REQUEST *object_request,
                           UBYTE file_list_from_srg)
{
    USHORT obj_info_length;
    ULONG local_bits_processed;
    UBYTE id_length;
    UBYTE obj_kind_length;
    UBYTE *p_id_char_start;
    STATUS found_status = DSM_OBJECT_NOT_FOUND;
    UBYTE path_length;
  
    local_bits_processed = *p_bits_processed;
  
    local_bits_processed += BITS_NAME_COMPONENT_COUNT;
    id_length = ULRetrieveByteFromSection(p_data, &local_bits_processed);
    p_id_char_start = &(p_data[local_bits_processed >> BITS_TO_BYTES]);
  
    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetNoOfNamedObjects", "entered with p_data: 0x%X, *p_bits_processed: %lu id_length %d",
                      p_data,*p_bits_processed,id_length));

    if(id_length != 0)
    {
        DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetNoOfNamedObjects", "dii_obj_name: [%s]",
                     p_id_char_start));
    }
    
    /* Compare target name with name in dir binding*/
    if((file_list_from_srg == (UBYTE)TRUE) &&
       (object_request->obj_path != NULL) && 
       ((path_length = (UBYTE)strlen((char *)object_request->obj_path))!= 0))
    {
        if (memcmp(object_request->obj_path, p_id_char_start, path_length) == 0) 
        {
           found_status = OK;
           (*no_of_objects)++;
        }
    }
    else
    {
        found_status = OK;
        (*no_of_objects)++;
    }

    /*Skip to IOP:IOR descriptor */
    local_bits_processed += (id_length * BITS_IN_BYTE);
    obj_kind_length = ULRetrieveByteFromSection(p_data, &local_bits_processed);
    local_bits_processed += (obj_kind_length * BITS_IN_BYTE);
    local_bits_processed += BITS_BINDING_TYPE;
  
      /* Skip IOR for the object */
    SkipIopIor( p_data, &local_bits_processed);
  
    obj_info_length = ULRetrieveShortFromSection(p_data, &local_bits_processed);
  
    local_bits_processed += (ULONG)(obj_info_length * BITS_IN_BYTE);
  
    *p_bits_processed = local_bits_processed;
  
    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetNoOfNamedObjects", "exit with  found_status: 0x%X ",found_status));
  
    return (found_status);
}


/****************************************************************************
 *
 *  Function Name : GetObjectNameAndKindList
 *  Description   : Gets the list of object names in the specified path, if 
 *                  path is NULL, it returns the total no of objects in SRG
 *                  
 *  Parameters    : p_data - input : srg buffer pointer
 *                  p_bits_processed  i/o : total bits processed 
 *                  no_of_objects  i/o : no of objects requested & gets updated 
 *                                       with no of objects returned              
 *                  object_request   input : request structure
 *                  current_index  i/o : index of object found
 *                  max_no_of_objects   input : no of objects requested
 *                  obj_name    output : name of the object found
 *
 *  Changes       :
 *  Returns       :  STATUS      OK  if finds an object
 *                               DSM_OBJECT_NOT_FOUND if fails to find an object
 *                               DSM_INSUFFICIENT_MEMORY - if buffer is not available
 *
 ******************************************************************************/
STATUS GetObjectNameAndKindList(UBYTE *p_data,
                         ULONG *p_bits_processed,
                         USHORT *no_of_objects,
                         OBJECT_REQUEST *object_request,                           
                         UBYTE *current_index,
                         USHORT max_no_of_objects,
                         UBYTE *p_obj_name,
                                UBYTE *p_obj_kind,
                                UBYTE file_list_from_srg)
{
    USHORT obj_info_length;
    ULONG local_bits_processed;
    UBYTE id_length;
    UBYTE obj_kind_length;
    UBYTE *p_id_char_start;
    STATUS found_status = DSM_OBJECT_NOT_FOUND;
    UBYTE path_length;
    UBYTE *p_kind_char_start;

    local_bits_processed = *p_bits_processed;

    local_bits_processed += BITS_NAME_COMPONENT_COUNT;
    id_length = ULRetrieveByteFromSection(p_data, &local_bits_processed);
    p_id_char_start = &(p_data[local_bits_processed >> BITS_TO_BYTES]);

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetObjectNameAndKindList", "entered with p_data: 0x%X, *p_bits_processed: %lu] index %d",
                 p_data,*p_bits_processed,object_request->obj_index));

    do
    {
        /* Compare target name with name in dir binding*/
        if((file_list_from_srg == (UBYTE)TRUE) &&
           (object_request->obj_path != NULL) && 
           ((path_length = (UBYTE)strlen((char *)object_request->obj_path))!= 0))
        {
            if((id_length != 0) && (!(memcmp(object_request->obj_path, p_id_char_start, path_length) == 0)))
            {
                break;
            }
        }
        
        if(*no_of_objects < max_no_of_objects)
        {
            /* Found matching object name */
            if(object_request->obj_index > *current_index)
            {
                (*current_index)++;
            }
            else
            {
                /* check if id length is less than the MAX LENGTH SIZE, then only copy */
                if((id_length != 0) &&
                   (id_length <= (UBYTE)(MAX_OBJ_NAME_LENGTH - MAX_SRG_TAG_LENGTH)))
                {
                    memcpy(p_obj_name, p_id_char_start, id_length);
                    found_status = OK;
                    (*no_of_objects)++;
                }
            }
        }
        else
        {
            found_status = DSM_INSUFFICIENT_MEMORY;
        }
    }while(FALSE);

    /*Skip to IOP:IOR descriptor */
    local_bits_processed += (id_length * BITS_IN_BYTE);
    obj_kind_length = ULRetrieveByteFromSection(p_data, &local_bits_processed);
    p_kind_char_start = p_data + (local_bits_processed >> BITS_TO_BYTES);

    if(obj_kind_length != 0)
    {
        found_status = GetObjectKind(p_kind_char_start, p_obj_kind);
    }
    else
    {
        found_status = NOT_OK;
    }

    local_bits_processed += (obj_kind_length * BITS_IN_BYTE);
    local_bits_processed += BITS_BINDING_TYPE;

    /* Skip IOR for the object */
    SkipIopIor( p_data, &local_bits_processed);

    obj_info_length = ULRetrieveShortFromSection(p_data, &local_bits_processed);
    local_bits_processed += (ULONG)(obj_info_length * BITS_IN_BYTE);

    *p_bits_processed = local_bits_processed;

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetObjectNameAndKindList", "exit with  found_status: 0x%X ",found_status));

    return (found_status);
}


/****************************************************************************
 *
 *  Function Name : CopyTwoSplitBiopSecsToBuffer
 *  Description   : Copy the remains of the BIOP msg resident in the present
 *                  section plus the next full section's BIOP contents to a
 *                  contiguous buffer.
 *                  Therfor this may copy more than just BIOP header/ sub header!!
 *
 *  Input Params  : access
 *                  p_section
 *                  p_dsm_sec_hdr
 *                  bits_to_biop_msg_start
 *
 *
 *  Output Params : p_xsinfo
 *
 *  Changes       :
 *  Returns       : OK,
 *                  ERROR
 *
 *  The following diagram may help in understanding what happens
 *  Copying the BIOP header of split OBJ 2 to a buffer:
 *
 *        SECTION 1                         SECTION 2
 *  -----------------------------------   ----------------------------------
 *  |S|D|B|         |B|             |C|   |S|D|            |B|           |C|
 *  |H|H|H|   OBJ 1 |H|   OBJ 2     |R|   |H|H|  OBJ 2     |H|   OBJ 3   |R|
 *  |D|D|D|   DATA  |D|   DATA      |C|   |D|D|  DATA      |D|   DATA    |C|
 *  |R|R|R|         |R|                   |R|R|  Contd..   |R|
 *  -----------------------------------   ----------------------------------
 *                  ^                 ^       ^                            ^
 *                  |                     |       |                            |
 *                  |                 |       --bytes_to_biop_cntd_in_second_sec
 *                  |                 |                                    |
 *                  |                 |--section_end(1)                    |
 *                  |                                      section_end(2)---
 *                  |-- bits_to_biop_msg_start
 *
 *
 *                    |             |         |            |
 *                    |             |         |            |
 *                    ---------------         --------------
 *                        ^                          ^
 *                        |                          |
 *              bytes_to_section_end            bytes_to_copy
 *          (bytes_of_biop_in-first_sec)
 *
 *
 *  SHDR = Section HeaDeR.
 *  DHDR = Downloaddatablock HeaDeR.
 *  BHDR = Biop HeaDeR.
 *
 ******************************************************************************/
STATUS CopyTwoSplitBiopSecsToBuffer(DB_ACCESS_CONTROL *access,
                                    UBYTE **p_section,
                                    DSMCC_SEC_HDR *p_dsm_sec_hdr,
                                    ULONG bits_to_biop_msg_start,
                                    USHORT block_number,
                                    XSECT_INFO *p_xsinfo)
{
    STATUS status = ERROR;
    USHORT bytes_to_section_end;
    USHORT bytes_to_copy;
    ULONG bits_processed;
    DSMCC_SEC_HDR next_dsm_sec_hdr;
    USHORT next_block_num;
    UBYTE *p_next_section;
    UBYTE *p_buff;

    /****************Copy rest of this section to buffer*********************/

    bytes_to_section_end = (USHORT)(p_dsm_sec_hdr->section_end
                                    -   bits_to_biop_msg_start
                                    -   BITS_CRC32  ) >> BITS_TO_BYTES;

    p_xsinfo->bytes_of_biop_in_first_sec = bytes_to_section_end;
    p_xsinfo->occupied_buffsize = bytes_to_section_end;

    memcpy( p_xsinfo->buff,
            *p_section + (bits_to_biop_msg_start>> BITS_TO_BYTES),
            bytes_to_section_end );

    /******************Copy whole of next section's data to buffer****************/

    next_block_num = block_number + 1;

    /* locate next section */
    if(LocateDsmccSection(access, next_block_num, &p_next_section) == OK)
    {
        status = OK;
        bits_processed = 0;

        SkipToBlockDataByte(p_next_section,
                            &bits_processed,
                            &next_dsm_sec_hdr,
                            &block_number);
                            
        /* Copy newly opened section's unprocessed section data without crc into buffer */
        bytes_to_copy = (USHORT)(next_dsm_sec_hdr.section_end - bits_processed - BITS_CRC32) >> BITS_TO_BYTES;
        p_xsinfo->bytes_to_biop_cntd_in_second_sec = (USHORT)(bits_processed >> BITS_TO_BYTES);
        p_buff = p_xsinfo->buff + p_xsinfo->occupied_buffsize;

        memcpy( p_buff,
                p_next_section + (bits_processed >> BITS_TO_BYTES),
                bytes_to_copy);

        p_xsinfo->occupied_buffsize += bytes_to_copy;
    }
    else /*Error : Failed to locate next section*/
    {
        DSMError(DSM_RECOVERABLE_ERROR|SIENQ_SECTION_LOCATION_FAILURE);
    }

    return (status);
}


/****************************************************************************
 *
 *  Function Name : AdjustObjDataLocationForSplitBiop
 *  Description   : Used in conjuction with CopyTwoSplitBiopSecsToBuffer(), determines
 *                  whether the desired object's data starts in the present section
 *                  or the next section and also exactly where in the section the
 *                  data starts. This object data location info is required
 *                  for subsequently reading the object out of section memory
 *
 *  Input Params  : p_x_section_info
 *                  bits_biop_msg_start   bits from sec start to BIOP desc
 *                  bits_to_section_end   bits from start of BIOP hdr to CRC
 *
 *  Output Params : p_target_obj_ref
 *
 *  Changes       :
 *  Returns       : OK,
 *                  ERROR
 *
 ******************************************************************************/
void AdjustObjDataLocationForSplitBiop(DSMCC_OBJECT_REF *p_target_obj_ref,
                                       XSECT_INFO *p_x_section_info,
                                       ULONG bits_biop_msg_start,
                                       ULONG bits_to_section_end)
{
    USHORT bytes_processed_in_buffer;

    /*The value for 'p_target_obj_ref.obj_ref.data_location' returned from
    AdjustObjDataLocationForSplitBiop() is relative to the buffer start (or BIOP start)
    and not the section start.Conversion therefor now required.*/

    bytes_processed_in_buffer = p_target_obj_ref->obj_data.data_location;

    /*If the object's data starts in the first section*/
    if( bytes_processed_in_buffer < (bits_to_section_end>>BITS_TO_BYTES))
    {
        p_target_obj_ref->obj_data.data_location = bytes_processed_in_buffer
                                                 + (USHORT)(bits_biop_msg_start>>BITS_TO_BYTES);
    }
    else /*The object's data starts in the next section*/
    {
        p_target_obj_ref->obj_data.data_location = bytes_processed_in_buffer
                                                 - p_x_section_info->bytes_of_biop_in_first_sec
                                                 + p_x_section_info->bytes_to_biop_cntd_in_second_sec;

        p_target_obj_ref->obj_data.data_start_block_num++;
    }

}

/****************************************************************************
 *
 *  Function Name : ProcessIncompleteBiopHeader
 *  Description   : Process a BIOP with header split between two sections.
 *
 *  Input Params  : access
 *                  p_section
 *                  bits_to_section_end   bits from start of BIOP hdr to CRC
 *                  p_dsm_sec_hdr
 *                  p_target_obj_ref
 *                  bits_biop_msg_start   bits from sec start to BIOP desc
 *
 *  Output Params : p_xsinfo
 *                  biop_msg_length       bytes from end of biop hdr to end of BIOP
 *
 *  Changes       :
 *  Returns       : OK,
 *                  DATA_INCOMPLETE,
 *                  ERROR
 *
 ******************************************************************************/
STATUS ProcessIncompleteBiopHeader(DB_ACCESS_CONTROL *access,
                                   UBYTE **p_section,
                                   DSMCC_SEC_HDR *p_dsm_sec_hdr,
                                   DSMCC_OBJECT_REF *p_target_obj_ref,
                                   ULONG bits_to_section_end,
                                   ULONG bits_biop_msg_start,
                                   USHORT *p_block_number,
                                   ULONG *p_biop_msg_length,
                                   XSECT_INFO *p_xsinfo)
{
    STATUS status = ERROR;
    ULONG buffer_bits_processed = 0;
    USHORT block_number = *p_block_number;

    /*Copy beginning of split BIOP into contiguous buffer*/
    if(CopyTwoSplitBiopSecsToBuffer(access,
                                    p_section,
                                    p_dsm_sec_hdr,
                                    bits_biop_msg_start,
                                    block_number,
                                    p_xsinfo) == OK)
    {
        
        /*Process BIOP msg header in buffer*/
        if(ProcessBiopMsgHeader(p_xsinfo->buff,
                                &buffer_bits_processed,
                                p_biop_msg_length) == OK)
        {
            
            /*Process BIOP msg sub header in contiguous buffer*/
            status = ProcessBiopMsgSubHeader(p_xsinfo->buff,
                                             &buffer_bits_processed,
                                             block_number,
                                             p_target_obj_ref);

            /*If number of buffer bytes processed has exceeded BIOP bytes in buffer*/
            if((buffer_bits_processed >> BITS_TO_BYTES) > p_xsinfo->occupied_buffsize)
            {
                status = DATA_INCOMPLETE;
            }

            /*If this is the BIOP we are looking for*/
            if(status  == OK)
            {
                /*The object_ref's 'obj_data' location (required by ReadSectionData() ) has been calculated by
                  ProcessBiopMsgHeader() for the contiguous case, this needs to be adjusted as the BIOP
                  is NOT contiguous in section memory in this case*/
                AdjustObjDataLocationForSplitBiop(p_target_obj_ref,
                                                  p_xsinfo,
                                                  bits_biop_msg_start,
                                                  bits_to_section_end);
            }
        }
    }

    *p_block_number = block_number;

    return (status);
}


/****************************************************************************
 *
 *  Function Name : ProcessCompleteBiopHeader
 *  Description   : Process a BIOP which has a header not split between two
 *                  sections. The BIOP sub msg header may still be split between
 *                  two sections though and require special processing!!
 *
 *  Input Params  : access
 *                  p_section
 *                  bits_to_section_end   bits from start of BIOP hdr to CRC
 *                  p_dsm_sec_hdr
 *                  p_target_obj_ref
 *                  bits_biop_msg_start   bits from sec start to BIOP desc
 *
 * Output Params :  p_xsinfo
 *                  biop_msg_length       bytes from end of biop hdr to end of BIOP
 *
 *  Changes       :
 *  Returns       : OK,
 *                  DATA_INCOMPLETE,
 *                  ERROR
 *
 ******************************************************************************/
STATUS ProcessCompleteBiopHeader(DB_ACCESS_CONTROL *access,
                                 UBYTE **p_section,
                                 DSMCC_SEC_HDR *p_dsm_sec_hdr,
                                 DSMCC_OBJECT_REF *p_target_obj_ref,
                                 ULONG *p_bits_processed,
                                 ULONG bits_to_section_end,
                                 ULONG bits_biop_msg_start,
                                 USHORT *p_block_number,
                                 ULONG *p_biop_msg_length,
                                 XSECT_INFO *p_xsinfo)
{
    STATUS status = ERROR;
    ULONG buffer_bits_processed = 0;
    ULONG local_bits_processed;
    USHORT block_number = *p_block_number;

    local_bits_processed = *p_bits_processed;

    if(ProcessBiopMsgHeader(*p_section,
                            &local_bits_processed,
                            p_biop_msg_length) == OK)
    {
        /*If rest of BIOP message stradled across 2 or more sections*/
        if((bits_to_section_end - BITS_BIOP_MSG_HDR) < (*p_biop_msg_length * BITS_IN_BYTE))
        {
            /************Incomplete BIOP body****************/

            /*Therefor the variable length BIOP msg subheader could possibly be split*/

            /*Copy beginning of split BIOP into contiguous buffer*/
            if(CopyTwoSplitBiopSecsToBuffer(access,
                                            p_section,
                                            p_dsm_sec_hdr,
                                            bits_biop_msg_start,
                                            block_number,
                                            p_xsinfo ) == OK)
            {
                /*Skip to BIOP msg sub header*/
                buffer_bits_processed += BITS_BIOP_MSG_HDR;

                /*Process BIOP msg sub header stored in the contiguous buffer*/
                status = ProcessBiopMsgSubHeader( p_xsinfo->buff,
                                                  &buffer_bits_processed,
                                                  block_number,
                                                  p_target_obj_ref);

                /*If number of buffer bytes processed has exceeded BIOP bytes in buffer*/
                if((buffer_bits_processed >> BITS_TO_BYTES) > p_xsinfo->occupied_buffsize)
                {
                    status = DATA_INCOMPLETE;
                }

                /*If this is the BIOP we are looking for*/
                if(status == OK)
                {
                    /*The object_ref's 'obj_data' location (required by ReadSectionData() ) has been calculated by
                    ProcessBiopMsgHeader() for the contiguous case, this needs to be adjusted as the BIOP
                    is NOT contiguous in section memory in this case*/
                    AdjustObjDataLocationForSplitBiop(p_target_obj_ref,
                                                      p_xsinfo,
                                                      bits_biop_msg_start,
                                                      bits_to_section_end);
                }
            }
        }
        else
        {
            /************Complete BIOP Body****************/

            /*Process BIOP msg sub header stored in section memory*/
            status = ProcessBiopMsgSubHeader(*p_section,
                                             &local_bits_processed,
                                             block_number,
                                             p_target_obj_ref);

        }
    }

    *p_bits_processed = local_bits_processed;

    *p_block_number = block_number;

    return (status);
}


/****************************************************************************
 *  Function Name : GetObjectKind
 *  Description   : Get the object kind numerical value from kind string
 *
 *  Input Params  : p_object_kind_cha
 *
 * Output Params :  p_object_kind
 *
 *  Changes       :
 *  Returns       : OK,
 *                  NOT_OK,
 ******************************************************************************/
static STATUS GetObjectKind(UBYTE *p_object_kind_char, UBYTE *p_object_kind)
{
    STATUS status = OK;
    UBYTE count = 0;
    
    for(count = 0; count < OBJECT_KIND_LENGTH; ++count)
    {
        p_object_kind_char[count] = tolower(p_object_kind_char[count]);
    }

    /*Determine kind of object*/
    if(memcmp(p_object_kind_char, FIL_STRING, OBJECT_KIND_LENGTH) == 0)
    {
        *p_object_kind = FIL_OBJECT_KIND;
    }
    else if(memcmp(p_object_kind_char, SRG_STRING, OBJECT_KIND_LENGTH) == 0)
    {
        *p_object_kind = SRG_OBJECT_KIND;
    }
    else if(memcmp(p_object_kind_char, DIR_STRING, OBJECT_KIND_LENGTH) == 0)
    {
        *p_object_kind = DIR_OBJECT_KIND;
    }
    else if(memcmp(p_object_kind_char, STE_STRING, OBJECT_KIND_LENGTH) == 0)
    {
        *p_object_kind = STE_OBJECT_KIND;
    }
    else /*do not recognise this object kind*/
    {
        status = NOT_OK;
        *p_object_kind = UNHANDLED_OBJECT_KIND;
    }

    return status;
}


#ifdef CORE_DSMCC_OPEN_FILTER
/****************************************************************************
 *
 *  Function Name : SkipSectionData
 *  Description   : Skip the specified object
 *
 *  Input Params  : p_access
 *                  p_section
 *                  p_target_obj_ref
 *                  p_dsm_parse_mod_info
 *
 * Output Params :  p_section
 *                  p_target_obj_ref
 *                  p_dsm_parse_mod_info
 *
 *  Changes       :
 *  Returns       : OK,
 *                  DATA_INCOMPLETE,
 *                  ERROR
 *
 ******************************************************************************/
STATUS SkipSectionData( DB_ACCESS_CONTROL *p_access,
                        UBYTE **p_section,
                        DSMCC_OBJECT_REF *p_target_obj_ref,
                        DSM_PARSE_MOD_INFO *p_dsm_parse_mod_info)
{
    ULONG bytes_skipped = 0;
    ULONG object_size;
    STATUS status;
    DSMCC_SEC_HDR dsm_sec_hdr = { 0 };

    object_size = p_target_obj_ref->obj_data.object_size;

    /*Start with first section*/
    p_dsm_parse_mod_info ->block_number = p_target_obj_ref->obj_data.data_start_block_num;

    /*Locate first section*/
    status = LocateDsmccSection(p_access, p_dsm_parse_mod_info ->block_number, p_section);

    if(status == OK)
    {
        status = SkipFirstObjData(*p_section,
                                   p_target_obj_ref,
                                   &bytes_skipped,
                                   &dsm_sec_hdr,
                                   p_dsm_parse_mod_info);
    }
    else /*Error : Failed to locate next section*/
    {
        DSMError(DSM_RECOVERABLE_ERROR|SIENQ_SECTION_LOCATION_FAILURE);
    }

    /*Until all data copied to buffer*/
    while (status == DATA_INCOMPLETE )
    {
        /*locate next section and copy object data to buffer*/

        p_dsm_parse_mod_info ->block_number++;
        status = LocateDsmccSection(p_access, p_dsm_parse_mod_info ->block_number, p_section);

        if(status == OK)
        {
            status = SkipRemainingObjData(*p_section,
                                             &bytes_skipped,
                                             object_size,
                                             &dsm_sec_hdr,
                                             p_dsm_parse_mod_info);
        }
        else /*Error : Failed to locate next section*/
        {
            DSMError(DSM_RECOVERABLE_ERROR|SIENQ_SECTION_LOCATION_FAILURE);
            break;
        }
    }

    return(status);
}


/****************************************************************************
 *
 *  Function Name : ReadSectionData
 *  Description   : Reads specified object from section memory
 *
 *  Input Params  : p_access
 *                  p_section
 *                  p_target_obj_ref
 *                  nq_timeout
 *                  buffer_size
 *
 *  Output Params : buffer
 *  Changes       :
 *  Returns       : OK,
 *                  DSM_FAILED_TO_ACCESS_DATA
 *
 *
 ******************************************************************************/
STATUS ReadSectionData( DB_ACCESS_CONTROL *p_access,
                        UBYTE **p_section,
                        DSMCC_OBJECT_REF *p_target_obj_ref,
                        DSM_PARSE_MOD_INFO *p_dsm_parse_mod_info,
                        UBYTE *buffer,
                        ULONG buffer_size)
{
    ULONG bytes_copied = 0;
    ULONG object_size;
    STATUS status;
    DSMCC_SEC_HDR dsm_sec_hdr = { 0 };

    object_size = p_target_obj_ref->obj_data.object_size;

    if((buffer != NULL) && (buffer_size >= object_size))
    {
        /*Start with first section*/
        p_dsm_parse_mod_info ->block_number = p_target_obj_ref->obj_data.data_start_block_num;

        /*Locate first section*/
        status = LocateDsmccSection(p_access, p_dsm_parse_mod_info ->block_number, p_section);

        if(status == OK)
        {
            status = ExtractFirstObjData(*p_section,
                                         p_target_obj_ref,
                                         &bytes_copied,
                                         buffer,
                                         &dsm_sec_hdr,
                                         p_dsm_parse_mod_info);
        }
        else /*Error : Failed to locate next section*/
        {
            DSMError(DSM_RECOVERABLE_ERROR|SIENQ_SECTION_LOCATION_FAILURE);
        }


        /*Until all data copied to buffer*/
        while (status == DATA_INCOMPLETE )
        {
            /*locate next section and copy object data to buffer*/

            p_dsm_parse_mod_info ->block_number++;
            status = LocateDsmccSection(p_access, p_dsm_parse_mod_info ->block_number, p_section);

            if(status == OK)
            {
                status = ExtractRemainingObjData(*p_section,
                                                 &bytes_copied,
                                                 (buffer + bytes_copied),
                                                 object_size,
                                                 &dsm_sec_hdr,
                                                 p_dsm_parse_mod_info);
            }
            else /*Error : Failed to locate next section*/
            {
                DSMError(DSM_RECOVERABLE_ERROR|SIENQ_SECTION_LOCATION_FAILURE);
                break;
            }
        }
    }
    else /*Error: Invalid buffer*/
    {
        DSMError(DSM_RECOVERABLE_ERROR|SIENQ_BUFFER_ERROR);
        status = DSM_BUFFER_ERROR;
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : ExtractFirstObjData
 *  Description   : ULRetrieves first object data from a section which has
 *                  the objects BIOP hdr resident. i.e. Used for the first read
 *                  of an object
 *
 *  Parameters    :
 *  input         : p_data
 *                  p_target
 *
 *  output          p_bytes_read
 *                  data_buffer
 *  Changes       :
 *  Returns       : OK
 *                  DATA_INCOMPLETE
 *
 ******************************************************************************/
STATUS ExtractFirstObjData(UBYTE *p_data,
                           DSMCC_OBJECT_REF *p_target,
                           ULONG *p_bytes_read,
                           UBYTE *data_buffer,
                           DSMCC_SEC_HDR *p_dsm_sec_hdr,
                           DSM_PARSE_MOD_INFO *p_dsm_parse_mod_info)
{
    ULONG bits_processed;
    ULONG available_data_size;
    ULONG unread_data_size;
    STATUS status = OK;

    ProcessSectionHeader(p_data,
                         &bits_processed,
                         p_dsm_sec_hdr);

    /*Amount of data space left in this section*/
    available_data_size = (ULONG)(p_dsm_sec_hdr->section_end - BITS_CRC32)>> BITS_TO_BYTES;

    available_data_size -= p_target->obj_data.data_location;

    /*Unread bytes so far same as size of object*/
    unread_data_size = p_target->obj_data.object_size;


    /*If object contained solely within this section*/
    if(available_data_size >= unread_data_size)
    {
        *p_bytes_read = unread_data_size;
    }
    else /* object data is spread across two or more sections */
    {
        *p_bytes_read = available_data_size;
        status = DATA_INCOMPLETE;
    }

    memcpy(data_buffer,
           &p_data[p_target->obj_data.data_location],
           *p_bytes_read);

    p_dsm_parse_mod_info->bits_processed = ((p_target->obj_data.data_location + (*p_bytes_read)) * BITS_IN_BYTE);

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : SkipFirstObjData
 *  Description   : Skip the first object data from a section which has
 *                  the objects BIOP hdr resident. 
 *  Parameters    :
 *  input         : p_data
 *                  p_target
 *                  p_bytes_skip
 *                  p_dsm_sec_hdr
 *                  p_dsm_parse_mod_info
 *
 *  output          p_bytes_skip
 *                  p_dsm_parse_mod_info
 *  Changes       :
 *  Returns       : OK
 *                  DATA_INCOMPLETE
 *
 ******************************************************************************/
STATUS SkipFirstObjData(UBYTE *p_data,
                        DSMCC_OBJECT_REF *p_target,
                        ULONG *p_bytes_skip,
                        DSMCC_SEC_HDR *p_dsm_sec_hdr,
                        DSM_PARSE_MOD_INFO *p_dsm_parse_mod_info)
{
    ULONG bits_processed;
    ULONG available_data_size;
    ULONG unskip_data_size;
    STATUS status = OK;

    ProcessSectionHeader(p_data,
                         &bits_processed,
                         p_dsm_sec_hdr);

    /*Amount of data space left in this section*/
    available_data_size = (ULONG)(p_dsm_sec_hdr->section_end - BITS_CRC32)>> BITS_TO_BYTES;

    available_data_size -= p_target->obj_data.data_location;

    /*Unread bytes so far same as size of object*/
    unskip_data_size = p_target->obj_data.object_size;

    /*If object contained solely within this section*/
    if(available_data_size >= unskip_data_size)
    {
        *p_bytes_skip = unskip_data_size;
    }
    else /* object data is spread across two or more sections */
    {
        *p_bytes_skip = available_data_size;
        status = DATA_INCOMPLETE;
    }

    p_dsm_parse_mod_info->bits_processed = ((p_target->obj_data.data_location + (*p_bytes_skip)) * BITS_IN_BYTE);

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : ExtractRemainingObjData
 *  Description   : ULRetrieves remaining object data from a section which is not
 *                  the section with the objects BIOP hdr resident.
 *
 *  Parameters    :
 *  input         : p_data
 *                  data_buffer
 *                  object_size
 *
 *  output        : p_bytes_read
 *                  data_buffer
 *  Changes       :
 *  Returns       : OK,
 *                  DATA_INCOMPLETE
 *
 ******************************************************************************/
STATUS ExtractRemainingObjData( UBYTE *p_data,
                                ULONG *p_bytes_read,
                                UBYTE *data_buffer,
                                ULONG object_size,
                                DSMCC_SEC_HDR *p_dsm_sec_hdr,
                                DSM_PARSE_MOD_INFO *p_dsm_parse_mod_info)
{
    ULONG unread_data_size;
    ULONG bytes_to_copy;
    ULONG available_data_size=0;
    ULONG bits_processed=0;
    ULONG section_offset;
    STATUS status = OK;
    USHORT block_number;

    SkipToBlockDataByte(p_data,
                        &bits_processed,
                        p_dsm_sec_hdr,
                        &block_number);

    /*Amount of data space left in this section*/
    available_data_size = (ULONG)(p_dsm_sec_hdr->section_end
                                    - bits_processed
                                    - BITS_CRC32  ) >> BITS_TO_BYTES;

    /*Unread bytes so far*/
    unread_data_size = object_size - *p_bytes_read;

    /*If object not completely contained within this section*/
    if (unread_data_size > available_data_size)
    {
        bytes_to_copy = available_data_size;
        status = DATA_INCOMPLETE;
    }
    else
    {
        bytes_to_copy = unread_data_size;
    }

    section_offset = (bits_processed >> BITS_TO_BYTES);

    memcpy(data_buffer,
           &p_data[section_offset],
           bytes_to_copy);

    *p_bytes_read += bytes_to_copy;

    
    p_dsm_parse_mod_info->bits_processed = bits_processed + (bytes_to_copy * BITS_IN_BYTE);

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : SkipRemainingObjData
 *  Description   : ULRetrieves remaining object data from a section which is not
 *                  the section with the objects BIOP hdr resident.
 *
 *  Parameters    :
 *  input         : p_data
 *                  data_buffer
 *                  object_size
 *
 *  output        : p_bytes_read
 *                  data_buffer
 *  Changes       :
 *  Returns       : OK,
 *                  DATA_INCOMPLETE
 *
 ******************************************************************************/
STATUS SkipRemainingObjData(UBYTE *p_data,
                            ULONG *p_bytes_skipped,
                            ULONG object_size,
                            DSMCC_SEC_HDR *p_dsm_sec_hdr,
                            DSM_PARSE_MOD_INFO *p_dsm_parse_mod_info)
{
    ULONG unread_data_size;
    ULONG bytes_to_skip;
    ULONG available_data_size=0;
    ULONG bits_processed=0;
    STATUS status = OK;
    USHORT block_number;

    SkipToBlockDataByte(p_data,
                        &bits_processed,
                        p_dsm_sec_hdr,
                        &block_number);

    /*Amount of data space left in this section*/
    available_data_size = (ULONG)(p_dsm_sec_hdr->section_end
                                    - bits_processed
                                    - BITS_CRC32  ) >> BITS_TO_BYTES;

    /*Unread bytes so far*/
    unread_data_size = object_size - *p_bytes_skipped;

    /*If object not completely contained within this section*/
    if (unread_data_size > available_data_size)
    {
        bytes_to_skip = available_data_size;
        status = DATA_INCOMPLETE;
    }
    else
    {
        bytes_to_skip = unread_data_size;
    }

    *p_bytes_skipped += bytes_to_skip;
    
    p_dsm_parse_mod_info->bits_processed = bits_processed + (bytes_to_skip * BITS_IN_BYTE);

    return(status);
}


/****************************************************************************
 *
 *  Function Name : ProcessMatchedIorInDir
 *  Description   : Process IOR and determine if this is IOR of the named
 *                  object we are looking for
 *
 *  Input Params  : p_data
 *                  p_bits_processed
 *                  target_obj_name
 *                  target_name_length
 *
 *  Output Params : p_obj_ior
 *
 *  Changes       :
 *  Returns       : OK,
 *                  DSM_OBJECT_NOT_FOUND
 *
 ******************************************************************************/
STATUS ProcessIorInDir(UBYTE *p_data,
                       ULONG *p_bits_processed,
                       IOP_IOR *p_obj_ior)
{
    USHORT obj_info_length;
    ULONG local_bits_processed;
    UBYTE id_length;
    UBYTE obj_kind_length;
    UBYTE *p_id_char_start;
    STATUS found_status = DSM_OBJECT_NOT_FOUND;

    local_bits_processed = *p_bits_processed;

    local_bits_processed += BITS_NAME_COMPONENT_COUNT;
    id_length = ULRetrieveByteFromSection(p_data, &local_bits_processed);
    
    p_id_char_start = &(p_data[local_bits_processed >> BITS_TO_BYTES]);         
    local_bits_processed += (id_length * BITS_IN_BYTE);
    obj_kind_length = ULRetrieveByteFromSection(p_data, &local_bits_processed);

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessIorInDir", "entered with p_data: 0x%X, *p_bits_processed: %lu, p_obj_ior: 0x%X",
                 p_data,*p_bits_processed,p_obj_ior));

    if(id_length != 0)
    {
        DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessIorInDir", "dii_obj_name: [%s]",
                     p_id_char_start));
    }
    
    local_bits_processed += (obj_kind_length * BITS_IN_BYTE);
    local_bits_processed += BITS_BINDING_TYPE;

    /* Extract IOR of the name matched object */
    found_status = ExtractIopIor(p_data, &local_bits_processed, p_obj_ior);

    obj_info_length = ULRetrieveShortFromSection(p_data, &local_bits_processed);
    local_bits_processed += (ULONG)(obj_info_length * BITS_IN_BYTE);

    *p_bits_processed = local_bits_processed;

    DSMCC_TRACE((CORE_SEVERITY_NONE, INS_FILE_LINE,"ProcessIorInDir", "exit with  found_status: 0x%X for p_data: 0x%X, *p_bits_processed: %lu, p_obj_ior: 0x%X",
                 found_status, p_data,*p_bits_processed,p_obj_ior));

    return (found_status);
}
#endif /* CORE_DSMCC_OPEN_FILTER */



