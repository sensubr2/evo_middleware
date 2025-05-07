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
*  Task/Module Name    : DVBSI: PMT-recorded (as metadata) processing functions
*  File Name           : pmt_r_nq.c
*  Author              : Chris Power
*  Originated          : 24/8/01
*
*  Description         : This file contains the PMT record functionality
*                      : manipulation functions. These functionas are not
*                      : appropriate to sit in the pmt_nq.c file as they are
*                      : designed soely for use by the service monitor, and are
*                      : used a copy of the pmt, to generate a partial pmt to
*                      : be recorded.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.16  $$Author:   rameshbabup  $$Date:   Jul 19 2007 15:00:46  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "device.h"
#include "xtvtypes.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"

/* Intermodule includes */
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "si_nq.h"
#include "enqutils.h"
#include "dvb.h"
#include "hdidemux.h"
#include "svmdvbsi.h"



#define PID_MASK            (0x1FFF)
#define GET_MSB             (0x0008)

#define HEADER_SECTION_LENGTH_OFFSET    (1)

#define VERSION_NO_BITS (5)


#ifdef _DEBUG
/* static test pmt's */
const UBYTE test_pmt_one[] = {0x02, 0xB0, 0x4D, 0x03, 0xE9, 0xEB, 0x00, 0x00, 0xFF, 0xFE,
                              0xF0, 0x0F, 0x0B, 0x02, 0x4A, 0x1F, 0x0C, 0x04, 0x80, 0xB4,
                              0x81, 0x68, 0x0E, 0x03, 0xC0, 0x02, 0xB7, 0x02, 0xE2, 0x00,
                              0xF0, 0x16, 0x02, 0x03, 0x1A, 0x48, 0x5F, 0x06, 0x01, 0x04,
                              0x09, 0x04, 0x09, 0x01, 0xE5, 0x00, 0x52, 0x01, 0x00, 0x0E,
                              0x03, 0xC0, 0x0F, 0x14, 0x04, 0xE2, 0x80, 0xF0, 0x11, 0x03,
                              0x01, 0x6F, 0x0A, 0x04, 0x70, 0x6F, 0x72, 0x00, 0x52, 0x01,
                              0x80, 0x0E, 0x03, 0xC0, 0x02, 0xB7, 0x41, 0x07, 0x5B, 0x5B};

const UBYTE test_pmt_two[] = {0x02, 0xB0, 0x99, 0x03, 0xEA, 0xD5, 0x00, 0x00, 0xFF, 0xFE,
                              0xF0, 0x0F, 0x0B, 0x02, 0x4A, 0x1F, 0x0C, 0x04, 0x80, 0xB4,
                              0x81, 0x68, 0x0E, 0x03, 0xC0, 0x04, 0xC9, 0x02, 0xE2, 0x01,
                              0xF0, 0x10, 0x02, 0x03, 0x22, 0x48, 0x5F, 0x06, 0x01, 0x04,
                              0x52, 0x01, 0x01, 0x0E, 0x03, 0xC0, 0x19, 0x0E, 0x04, 0xE2,
                              0x80, 0xF0, 0x11, 0x03, 0x01, 0x6F, 0x0A, 0x04, 0x70, 0x6F,
                              0x72, 0x00, 0x52, 0x01, 0x80, 0x0E, 0x03, 0xC0, 0x02, 0xB7,
                              0x04, 0xE2, 0x84, 0xF0, 0x17, 0x03, 0x01, 0x6F, 0x09, 0x04,
                              0x09, 0x01, 0xE5, 0x00, 0x0A, 0x04, 0x65, 0x6E, 0x67, 0x00,
                              0x52, 0x01, 0x84, 0x0E, 0x03, 0xC0, 0x02, 0xB7, 0xF1, 0xE3,
                              0x11, 0xF0, 0x05, 0x0E, 0x03, 0xC0, 0x00, 0x15, 0x06, 0xE4,
                              0x00, 0xF0, 0x27, 0x59, 0x20, 0x65, 0x6E, 0x67, 0x10, 0x00,
                              0x01, 0x00, 0x00, 0x66, 0x72, 0x65, 0x10, 0x00, 0x03, 0x00,
                              0x00, 0x69, 0x6E, 0x64, 0x10, 0x00, 0x02, 0x00, 0x00, 0x73,
                              0x70, 0x61, 0x10, 0x00, 0x04, 0x00, 0x00, 0x0E, 0x03, 0xC0,
                              0x01, 0xFE, 0xAD, 0x44, 0xF9, 0xFD};
#endif /* _DEBUG */

static BOOLEAN SearchForCode(UBYTE *p_test_code, XDATA* p_test_array);



/*******************************************************************************
 *
 *  Function Name : CopyPmtDataBeforeDescriptors
 *  Description   : This function will copy a PMT section from section
 *                : memory to a buffer
 *
 *  Parameters    : UBYTE *p_buffer             OUT
 *                : UBYTE *section              IN
 *                : USHORT *bytes_processed     IN/OUT
 *  Changes       : p_buffer
 *  Returns       : STATUS
 *
 ******************************************************************************/
void CopyPmtDataBeforeDescriptors(UBYTE *p_buffer,
                                  UBYTE *section,
                                  USHORT *p_bytes_processed,
                                  USHORT *outer_loop_length)
{
    USHORT bits_processed = 0;


    /* get to the program_info_length field of the PMT header */
    bits_processed = BITS_TABLE_ID +
                     BITS_SECTION_SYNTAX_IND +
                     BITS_RESERVED_1 +
                     BITS_RESERVED_2 +
                     BITS_SECTION_LENGTH +
                     BITS_PROGRAM_NUMBER +
                     BITS_RESERVED_2 +
                     BITS_VERSION_NUMBER +
                     BITS_CURRENT_NEXT +
                     BITS_SECTION_NUMBER +
                     BITS_LAST_SECTION_NUM +
                     BITS_RESERVED_3 +
                     BITS_PCR_PID +
                     BITS_RESERVED_4;

    /* extract the program_info_length */
    outer_loop_length[0] = RetrieveThreeNibblesFromSection(section, &bits_processed);

    /* convert the bits processed thus far to bytes */
    p_bytes_processed[0] = bits_processed >> BITS_TO_BYTES;

    /* add the loop length */
    p_bytes_processed[0] += outer_loop_length[0];

    /* copy the section header and first
       dsescriptor loop to the p_buffer */
    memcpy((void *)p_buffer,
           (const void*)section,
           p_bytes_processed[0]);
}


/*******************************************************************************
 *
 *  Function Name : ExtractEsLoopHeader
 *  Description   : This function will extract an ES loop header.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void ExtractEsLoopHeader(UBYTE *p_buffer, ES_LOOP_HEADER *es_info_header, USHORT *p_bits_processed)
{
    /* extract the loop header information */
    es_info_header->stream_type = RetrieveByteFromSection(p_buffer, p_bits_processed);
    es_info_header->elementary_pid = RetrieveShortFromSection(p_buffer, p_bits_processed);
    es_info_header->elementary_pid &= PID_MASK;

    p_bits_processed[0] += BITS_RESERVED_4;

    es_info_header->es_info_length = RetrieveThreeNibblesFromSection(p_buffer, p_bits_processed);

    es_info_header->size_of_es_loop = (USHORT)(BITS_STREAM_TYPE +
                                      BITS_RESERVED_3 +
                                      BITS_PID +
                                      BITS_RESERVED_4 +
                                      BITS_ES_INFO_LENGTH +
                                      (es_info_header->es_info_length * BITS_IN_BYTE));

    /* set the end of loop to the end of the loop from
       the begining of the buffer (p_buffer) in bits */
    es_info_header->end_of_es_loop = (USHORT)(p_bits_processed[0] +
                                     (es_info_header->es_info_length * BITS_IN_BYTE));
}


/*******************************************************************************
 *
 *  Function Name : ExtractPmtSectionSize
 *  Description   : This function will extract the complete size of a PMT section
 *
 *  Parameters    : UBYTE *p_section
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT ExtractPmtSectionSize(UBYTE *p_section)
{
    USHORT bits_processed;
    USHORT pmt_section_size;

    /* table is open, get the section length */
    bits_processed = BITS_TABLE_ID +
                     BITS_SECTION_SYNTAX_IND +
                     BITS_RESERVED_1 +
                     BITS_RESERVED_2;

    /* retrieve the three nibbles of the section length */
    pmt_section_size = RetrieveThreeNibblesFromSection(p_section, &bits_processed);

    /* add the front of the header not included
       in the section length field */
    pmt_section_size += bits_processed >> BITS_TO_BYTES;

    return(pmt_section_size);
}


/*******************************************************************************
 *
 *  Function Name : FindLangMatchToRecord
 *  Description   : This function will look at the next descriptor and signal
 *                : if it is present on either of the favourites lists.
 *
 *  Parameters    : UBYTE *p_full_pmt
 *                : USHORT full_pmt_bits_processed
 *                : USHORT *desc_size_in_bytes
 *                : XDATA *p_fav_langs
 *                : UBYTE es_type
 *
 *  Changes       : desc_size_in_bytes
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
STATUS FindLangMatchToRecord(UBYTE *p_full_pmt,
                               USHORT full_pmt_bits_processed,
                               USHORT *desc_size_in_bytes,
                               XDATA *p_fav_langs,
                               BOOLEAN *found)
 {
    DESCRIPTOR_HEAD desc;
    USHORT local_bits_processed = full_pmt_bits_processed;
    USHORT i;
    STATUS status = ERROR;
    *found = FALSE;

    ExtractDescriptorHeader(p_full_pmt,
                            &local_bits_processed,
                            &desc);

    *desc_size_in_bytes = desc.length +
                          ((BITS_DESCRIPTOR_TAG +
                            BITS_DESCRIPTOR_LENGTH) >> BITS_TO_BYTES);

    if(desc.tag == (UBYTE)DT_SUBTITLES)
    {
        for(i = 0; i < desc.length; i += ISO639_LANG_DATA_LEN +
                                         ((BITS_IN_BYTE +
                                         BITS_IN_SHORT +
                                         BITS_IN_SHORT) >> BITS_TO_BYTES))
        {
            local_bits_processed += (USHORT)(i * BITS_IN_BYTE);

            if(SearchForCode(&p_full_pmt[local_bits_processed >> BITS_TO_BYTES],
                             p_fav_langs) == TRUE)
            {
                *found = TRUE;
            }
        }
        status = OK;
    }
    else if(desc.tag == (UBYTE)DT_ISO_639_LANGUAGE)
    {
        for(i = 0; i < desc.length; i += ISO639_LANG_DATA_LEN +
                                         (BITS_IN_BYTE >> BITS_TO_BYTES))
        {
            local_bits_processed += (USHORT)(i * BITS_IN_BYTE);

            if(SearchForCode(&p_full_pmt[local_bits_processed >> BITS_TO_BYTES],
                             p_fav_langs) == TRUE)
            {
                *found = TRUE;
            }
        }
        status = OK;
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : SearchForCode
 *  Description   : This function will run throught a string
 *                : ISO639_LANG_DATA_LEN bytes at a time (3) and search for
 *                : a ISO639 language code
 *
 *  Parameters    : UBYTE *p_test_code          IN
 *                : XCDATA* p_test_array        IN
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN SearchForCode(UBYTE *p_test_code, XDATA* p_test_array)
{
    USHORT i;

    if((p_test_array->length > 0) &&
       (p_test_array->data != NULL) &&
       ((p_test_array->length % ISO639_LANG_DATA_LEN) == 0))
    {
        /* serach the string stepping ISO639_LANG_DATA_LEN bytes at a time */
        for(i = 0; i < p_test_array->length; i += ISO639_LANG_DATA_LEN)
        {
            if(memcmp(&p_test_array->data[i],
                      &p_test_code[0],
                      ISO639_LANG_DATA_LEN) == OK)
            {
                return(TRUE);
            }
        }
    }
    return(FALSE);
}


/*******************************************************************************
 *
 *  Function Name : LockPmtSection
 *  Description   : This function will lock the current PMT section
 *                : and return a pointer to it
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : UBYTE * pointer to locked a pmt section
 *
 ******************************************************************************/
STATUS LockPmtSection(XCONNECTION xconnection, UBYTE ** p_pmt, DB_ACCESS_CONTROL *p_pmt_access_control, USHORT service_id)
{
    *p_pmt = NULL; /* PMT pointer initalisation */

    return(InitTableAccess(p_pmt_access_control, p_pmt, PMT, service_id, xconnection));
}


/*******************************************************************************
 *
 *  Function Name : UnlockPmtSection
 *  Description   : This function will unlock a previously locked PMT section
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void UnlockPmtSection(DB_ACCESS_CONTROL *pmt_access_control)
{
    CloseTable(pmt_access_control);
}


/*******************************************************************************
 *
 *  Function Name : CorrectNewSectionLength
 *  Description   : This function will correct the length field in the PMT header
 *
 *  Parameters    : UBYTE *section
 *                : USHORT new_length
 *  Changes       : section
 *  Returns       : void
 *
 ******************************************************************************/
void CorrectNewSectionLength(UBYTE *section, USHORT new_total_length)
{

    USHORT new_length = new_total_length -
                        ((BITS_TABLE_ID +
                        BITS_RESERVED_4 +
                        BITS_SECTION_LENGTH) >> BITS_TO_BYTES);

    section[HEADER_SECTION_LENGTH_OFFSET] &= 0xF0;
    section[HEADER_SECTION_LENGTH_OFFSET + 1] &= 0x00;

    section[HEADER_SECTION_LENGTH_OFFSET] |= (((UBYTE)(new_length >> GET_MSB)) & 0x0F);
    section[HEADER_SECTION_LENGTH_OFFSET + 1] |= (UBYTE)(new_length & 0x00FF);
}


/*******************************************************************************
 *
 *  Function Name : CorrectEsLoopHeader
 *  Description   : This function will correct the length field in the ES
 *                : loop header
 *
 *  Parameters    : UBYTE *p_section
 *                : USHORT offset_to_loop
 *                : USHORT new_length
 *  Changes       : p_section
 *  Returns       : void
 *
 ******************************************************************************/
void CorrectEsLoopHeader(UBYTE *p_section,
                         USHORT offset_to_loop,
                         USHORT new_length)
{
    USHORT offset_to_length = (USHORT)(offset_to_loop +
                              ((BITS_STREAM_TYPE +
                              BITS_RESERVED_3 +
                              BITS_PID) >> BITS_TO_BYTES));

    /* clear the es loop length fields */
    p_section[offset_to_length] &= 0xF0;
    p_section[offset_to_length + 1] &= 0x00;

    p_section[offset_to_length] |= (((UBYTE)(new_length >> GET_MSB)) & 0x0F);
    p_section[offset_to_length + 1] |= (UBYTE)(new_length & 0x00FF);
}


/*******************************************************************************
 *
 *  Function Name : ExtractRecordingPcrPid
 *  Description   : Extract the PCR PID fromt the given PMT section
 *
 *  Parameters    : UBYTE *p_section
 *                :
 *  Changes       : none
 *  Returns       : PCR PID
 *
 ******************************************************************************/
USHORT ExtractRecordingPcrPid(UBYTE *p_section)
{
    USHORT bits_processed = 0;
    PMT_HEADER pmt_head;

    ExtractPmtHeader(p_section, &bits_processed, &pmt_head);

    return(pmt_head.pcr_pid);
}

/*******************************************************************************
 *
 *  Function Name : ExtractPmtVersion
 *  Description   : This function will extract the version no of a PMT section
 *
 *  Parameters    : UBYTE *p_section
 *  Changes       :
 *  Returns       : UBYTE
 *
 ******************************************************************************/
UBYTE ExtractPmtVersion(UBYTE *section)
{
	USHORT bits_processed = 0;
	UBYTE    bits_wanted = VERSION_NO_BITS;
	UBYTE    version_no = INVALID_PMT_VERSION;


    	/* get to the version_number field of the PMT header */
    	bits_processed =  BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND +BITS_RESERVED_1+
    	                          BITS_RESERVED_2 + BITS_SECTION_LENGTH +
                                 BITS_PROGRAM_NUMBER + BITS_RESERVED_2;

	version_no = RetrieveByteBitsFromSection(section, &bits_processed, bits_wanted);
	return version_no;
}
