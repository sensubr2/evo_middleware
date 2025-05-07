/*****************************************************************************
*  Copyright (c) 2003  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    NDS Core
*  Task/Module Name    :    DVB SI handling
*  File Name           :    deas.c
*  Author              :    Ian Parsons
*  Originated          :    02-02-03
*
*  Description         :    Handles the digital emergency alert messages according to
*                           :    ANSI J-STD-042-2002 (Emergency Alert Message for Cable)
*
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.0  $$Author:   blands  $$Date:   Sep 20 2004 17:04:28  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>
#include <stdlib.h>

/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"

/* Intermodule includes */
#include "ucos.h"
#include "database.h"
#include "svmevent.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "enqutils.h"    
#include "xt_t048.h"
#include "sienq.h"
#include "si_nq.h"
#include "cmi_cmm.h"
#include "coretask.h"
#include "apidea.h"
#include "dea.h"

/*
 * Three '#define's are in the code, all currently disabled:
 
#define SUPPORT_EAT
    Enable this to allow the Emergency Alert Termination event to undo the force tune.
    This behaviour is not currently a requirement according to Rob May's document, 
    but is in the original SCTE spec.

#define SUPPORT_EVENT_ID
    Event_id monitoring is optional according to RM document. May become req'd.
    
#define SUPPORT_PSIP
    Large parts of the EAN section are ignored currently as the Core does not support
    PSIP and the <major>,<minor> channel format. However, the code has to be aware
    of them, so enable this to get PSIP channel no's (e.g. for EAN in SkyLife).

*/
#define WARNING_PROTOCOL_NOT_SUPPORTED 0xDE02
#define DEA_PROTOCOL_SUPPORTED          0
#define DEA_TIMEOUT             3
#define DEA_TABLE_ID            0xD8
#define DEA_TABLE_ID_EXTENSION  0x0000
#define DEA_RESERVED_TWO_BITS   3
#define DEA_SECTION_NUMBER      0
#define DEA_ZERO                0
#define DEA_INDICATOR           1
#ifdef SUPPORT_SONY_PRIVATE_DESCRIPTOR
#define SONY_PRIVATE_ID_DESCRIPTOR 0xC3
#define CONVERT_FROM_SECONDS 50
#endif /* SUPPORT_SONY_PRIVATE_DESCRIPTOR - we no longer support Sony descriptors */
#define NDS_PRIVATE_ID_DESCRIPTOR 0xE8
#define INVALID_SEQUENCE    0xFF
/* Sizes of assorted fields in DEA section */
#define BYTES_PER_FIPS_CODE (6)
#define BYTES_IN_PSIP_EXCEPTION (5)
#define BYTES_IN_DEA_OOB_DETAILS (8)
#define BYTES_IN_EVENT_ID (2)
#define BYTES_IN_ORIG_CODE (3)
#define BITS_IN_COUNTY_CODE (10)
#define BITS_IN_SUBDIVISION (4)
#define BITS_IN_SERVICE_REF (48)
#define MAXIMUM_PRIORITY (15)

#ifdef SUPPORT_SONY_PRIVATE_DESCRIPTOR 
typedef struct
{
    SERVICE_REF service_ref;
} SVM_PL_SELECT_SERVICE;
#endif /* SUPPORT_SONY_PRIVATE_DESCRIPTOR */

typedef struct
{
    ULONG county_code;
    USHORT state_code;
    UBYTE county_subdivision;
} DEA_LOCATION;


static MEMORY_TAG f_dea_location_tag = NULL;
static UBYTE    f_alert_priority;
static UBYTE    f_sequence_number = INVALID_SEQUENCE;
static UBYTE    f_alert_message_time_remaining;
static ULONG    f_event_start_time;
static USHORT   f_event_duration;
static USHORT   f_alert_text_length;
static USHORT   f_start_of_alert_text;
static USHORT   f_start_of_exception_bits;
static ULONG    f_dea_tag = 1;
/* Number of FipsCodes in the descriptor */
static USHORT f_FipsCodes = 0;
/* Service references for the 'details' and 'audio' in the NDS descriptor */
static SERVICE_REF f_NDS_details = {0,0,0}, f_NDS_audio = {0,0,0};
/* Number of excepted services in the NDS list */
static UBYTE f_exception_count;

#ifdef SUPPORT_PSIP
/* These variables only have meaning in a PSIP system. */
static USHORT f_details_OOB_source_ID;
static USHORT f_details_major_channel_number;
static USHORT f_details_minor_channel_number;
static USHORT f_audio_OOB_source_ID;
#endif	/* SUPPORT_PSIP */

static STATUS CableEmergencyAlert(UBYTE *section);
static STATUS DeaCableEmergencyAlertHeader(UBYTE *section, USHORT *bits_processed);
static STATUS DeaProcessEasEventCode(UBYTE *section, USHORT *bits_processed);
static STATUS DeaProcessNatureOfActivation(UBYTE *section, USHORT *bits_processed);
static STATUS DeaProcessNdsIdDescriptor(UBYTE *section, USHORT *bits_processed);
static STATUS DeaEventTiming(UBYTE *section, USHORT *bits_processed);
static STATUS DeaOobSource(UBYTE *section, USHORT *bits_processed);
static STATUS DeaFillExceptionTable(UBYTE *section, USHORT *bits_processed);
static STATUS DeaCheckDescriptor(UBYTE *section, USHORT *bits_processed);
static STATUS DeaCheckLocationTable(UBYTE *section, USHORT *bits_processed);


/****************************************************************************
 *
 *  Function Name : DEAGetDeaDetails
 *  Description   : Returns miscellaneous info about the current DEA section 
 *                  back to the app.
 *                  NB Called in App context. Failure to lock table provides 
 *                  syncronisation mechanism.
 *
 *  Input Params  : tag - identifies specific DEA message
 *  Output Params : details - structure containing various DEA stuff
 *                  alert_text - A buffer to copy the alert_text to.
 *
 *  Changes       : Nothing
 *  Returns       : STATUS
 *    
 ******************************************************************************/
STATUS DEAGetDeaDetails(ULONG tag, DEA_DETAILS *details, UBYTE *alert_text)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    STATUS status;
    TID_EXTENSIONS tid_extensions;
      
    if(details != NULL) 
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;

        status = OpenTable(&access, DEA, DEA_TIMEOUT, XCONNECTION_INVALID);  /* DEA is a global table */
        if (OK == status)
        {
            status = LocateSubTable(&access, &tid_extensions);    
            if (OK == status)
            {
                status = LocateFirstSection(&access, &section);
                if (OK == status)
                {
                    /*
                     * If the tag value passed down is the same as f_dea_tag, then this is the 
                     * same section as the one for which we have the cached info. So use that instead.
                     */
                     if (tag == f_dea_tag)   
                     {
                         /* number of SECONDS since 00:00:00 UTC, 6th Jan 1980 */
                         details->event_start_time = f_event_start_time;      
                         /* number of MINUTES that the event will last */
                         details->event_duration = f_event_duration;         
                         /* 0..120 seconds */
                         details->alert_message_time_remaining = f_alert_message_time_remaining;    
                         /* 'details' field of NDS descriptor */
                         memcpy(&(details->NDS_details_service_ref), &f_NDS_details, sizeof(f_NDS_details));
                         /* 'audio' field of NDS descriptor */
                         memcpy(&(details->NDS_audio_service_ref), &f_NDS_audio, sizeof(f_NDS_audio));
                         /* Number of exception_service_ref in NDS descriptor */
                         details->NDS_exception_count = f_exception_count;          

                         if(f_alert_text_length > 0)
                         {
                            if(alert_text != NULL)
                            {
                                memcpy(alert_text, &section[(f_start_of_alert_text >> BITS_TO_BYTES)], f_alert_text_length);
                            }
                            else
                            {
                                status = ILLEGAL_PARAMETER;
                            }
                         }
                     }
                     else
                     {
                         /*
                          * This is a new section, so tell the application to wait for the new event.
                          */
                          status = INVALID_TAG;
                     }
                }
             }
            CloseTable(&access);
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return status;
}

/****************************************************************************
 *
 *  Function Name : DEAGetExceptionService
 *  Description   : Gets each of the excepted services for the application.
 *                  NB Called in App context. Failure to lock table provides 
 *                  syncronisation mechanism.
 *
 *  Input Params  : tag - identifies this particular request
 *                  index - return the 'indexth' exception - the first  
 *                          exception is 0. 
 *  Output Params : ref - the required service_ref
 *
 *  Changes       : Nothing
 *  Returns       : STATUS
 *    
 ******************************************************************************/
STATUS DEAGetExceptionServiceRef(ULONG tag, UBYTE index, SERVICE_REF *ref)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    STATUS status = NOT_OK;
    TID_EXTENSIONS tid_extensions;
    USHORT exception_bits_offset;
    
    if ((index < f_exception_count) && (ref != NULL))
    {
        tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;
        status = OpenTable(&access, DEA, DEA_TIMEOUT, XCONNECTION_INVALID);	/* DEA is a global table */
        if (OK == status)
        {
            status = LocateSubTable(&access, &tid_extensions);    
            if (OK == status)
            {
                status = LocateFirstSection(&access, &section);
                if (OK == status)
                {
                    /*
                     * If the tag value passed down is the same as f_dea_tag, then this is the 
                     * same section as the one for which we have the cached info. So use that instead.
                     */
                     if (tag == f_dea_tag) 
                     {
                         /* Work out the offset to the requested exception in the section */                                                                                                  
                         exception_bits_offset = f_start_of_exception_bits + ( index * BITS_IN_SERVICE_REF);
                         ref->original_network_id = RetrieveShortFromSection(section, &exception_bits_offset);
                         ref->transport_stream_id = RetrieveShortFromSection(section, &exception_bits_offset);
                         ref->service_id = RetrieveShortFromSection(section, &exception_bits_offset);
                     }
                     else
                     {
                         /*
                          * This is a new section, so tell the application to wait for the new event.
                          */
                          status = INVALID_TAG;
                     }
                }
            }
            CloseTable(&access);
        }
    }
    return status;
}


/****************************************************************************
 *
 *  Function Name : DEA_NewSection
 *  Description   : Finds and opens the new DEA section.
 *
 *  Input Params  : None
 *  Output Params : None
 *
 *  Changes       : 
 *  Returns       : STATUS
 *    
 ******************************************************************************/
void DEA_NewSection(void)
{
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    STATUS status;
    TID_EXTENSIONS tid_extensions;

    tid_extensions.sub_table_id_mask = EXTENSIONS_NONE;

    status = OpenTable(&access, DEA, DEA_TIMEOUT, XCONNECTION_INVALID);  /* DEA is a global table */
    if (OK == status)
    {
        status = LocateSubTable(&access, &tid_extensions);    
        if (OK == status)
        {
            status = LocateFirstSection(&access, &section);
            if (OK == status)
            {
                status = CableEmergencyAlert(section);
            }
         }
        CloseTable(&access);
    }
}


/****************************************************************************
 *
 *  Function Name : CableEmergencyAlert
 *  Description   : Parses the main body of the DEA section.
 *
 *  Input Params  : Pointer to the recently arrived section
 *  Output Params : None
 *
 *  Changes       : 
 *  Returns       : STATUS
 *    
 ******************************************************************************/
static STATUS CableEmergencyAlert(UBYTE *section)
{
    USHORT bits_processed = 0;
    STATUS status;

    status = DeaCableEmergencyAlertHeader(section, &bits_processed);
    if (OK == status)
    {
        status = DeaProcessEasEventCode(section, &bits_processed);
        status = DeaProcessNatureOfActivation(section, &bits_processed);
        status = DeaEventTiming(section, &bits_processed);

        f_alert_priority = RetrieveByteBitsFromSection(section, &bits_processed, 4);
        /*
         * Alert level processing now decided by the application.
         * (we still discard test messages).
         */
        if(0 != f_alert_priority)
        {
            status = DeaOobSource(section, &bits_processed);
            f_alert_text_length = RetrieveShortFromSection(section, &bits_processed);
            /* We need to keep a reference to where the alert text is in the section. */
            /* This is ok to do as we have the table locked when we read the   */
            /* alert text later so this reference is still valid */
            f_start_of_alert_text = bits_processed; 
            bits_processed += (USHORT)(f_alert_text_length * 8);
            /*
             * Does the list of location codes in the alert include our location code(s)
             * as set by STB localisation? OR if it is the maximum priority - process unconditionally. 
             * Note: DeaCheckLocationTable is the first argument so that bits_processed 
             * is correctly incremented.
             */
            if ((OK == DeaCheckLocationTable(section, &bits_processed)) ||
                (f_alert_priority == MAXIMUM_PRIORITY))
            {
                /*
                 * This DEA message applies to our location.
                  *
                  * Since the list of exception services is in <major,minor> format,
                  * we must ignore it for the moment.
                  * A similar table using service_ref is present in the NDS private desc.
                 */
                DeaFillExceptionTable(section, &bits_processed);
                status = DeaCheckDescriptor(section, &bits_processed);
            }
        }
    }
    return(OK);    
}



/****************************************************************************
 *
 *  Function Name : DeaCableEmergencyAlertHeader
 *  Description   : Parses the Dea section header.
 *
 *  Input Params  : section - the DEA section
 *                  bits_processed - the number of bits of the section processed so far.
 *
 *  Output Params : bits_processed - updated to reflect the header bits parsed.
 *
 *  Changes       : 
 *  Returns       : STATUS
 *    
 ******************************************************************************/
static STATUS DeaCableEmergencyAlertHeader(UBYTE *section, USHORT *bits_processed)
{
    STATUS status = ERROR;
    UBYTE new_sequence_number;
    
    if(DEA_TABLE_ID == RetrieveByteFromSection(section, bits_processed))
    {
        if(DEA_INDICATOR == RetrieveByteBitsFromSection(section, bits_processed, 1))
        {
            if(DEA_ZERO == RetrieveByteBitsFromSection(section, bits_processed, 1))
            {
                if(DEA_RESERVED_TWO_BITS == RetrieveByteBitsFromSection(section, bits_processed, 2))
                {
                    /* Skip section length */
                    bits_processed[0] += BITS_IN_THREE_NIBBLES;
                    
                    if(DEA_TABLE_ID_EXTENSION == RetrieveShortFromSection(section, bits_processed))
                    {
                        if(DEA_RESERVED_TWO_BITS == RetrieveByteBitsFromSection(section, bits_processed, 2))
                        {
                            new_sequence_number = RetrieveByteBitsFromSection(section, bits_processed,5);

                            if (new_sequence_number != f_sequence_number)
                            {
                                f_sequence_number = new_sequence_number;
                                if(DEA_INDICATOR == RetrieveByteBitsFromSection(section, bits_processed,1))
                                {
                                    if(DEA_SECTION_NUMBER == RetrieveByteFromSection(section, bits_processed))
                                    {
                                        if(DEA_SECTION_NUMBER == RetrieveByteFromSection(section, bits_processed))
                                        {
                                            if(DEA_PROTOCOL_SUPPORTED == RetrieveByteFromSection(section, bits_processed))
                                            {
                                                status = OK;
                                            }
                                            else
                                            {
                                                status = WARNING_PROTOCOL_NOT_SUPPORTED;
                                            }
                                        }
                                    }
                                }
                            }
                        }	
                    }
                }
            }
        }
    }

    return(status);
}



/****************************************************************************
 *
 *  Function Name : DeaProcessEasEventCode
 *  Description   : read in the 3 char EAS_originator code (EAN, PEP, WXR, CIV or EAS) and the
 *                  variable length EAS_event_code (national codes or local codes).
 *                  For the moment discard them, but they may be needed in the future.
 *
 *  Input Params  : section - pointer to the dea section data
 *                  bits_processed - count of bits of the section processed
 *  Output Params : bits_processed
 *
 *  Changes       : f_EAS_terminate_event - set if the event code is 'EAT', reset otherwise
 *  Returns       : STATUS
 *    
 ******************************************************************************/
#ifdef SUPPORT_EAT
/* Support for the Emergency Alert Termination message not currently needed. */
#define TERM_CODE_LEN 3
#define TERM_CODE_STRING	"EAT"
BOOLEAN f_EAS_terminate_event = FALSE;
#endif


static STATUS DeaProcessEasEventCode(UBYTE *section, USHORT *bits_processed)
{
#ifdef SUPPORT_EAT
    UBYTE EAS_term_code[TERM_CODE_LEN];
    UBYTE EAS_event_code;
    int i;
#endif
    UBYTE EAS_event_code_length;

#ifdef SUPPORT_EVENT_ID
    USHORT EAS_Event_ID;
    ULONG EAS_originator_code;
    EAS_Event_ID = RetrieveShortFromSection(section, bits_processed);
    EAS_originator_code = RetrieveThreeBytesFromSection(section, bits_processed);
#else
    bits_processed[0] += ( BITS_IN_BYTE * (BYTES_IN_EVENT_ID+BYTES_IN_ORIG_CODE) );
#endif

    EAS_event_code_length = RetrieveByteFromSection(section, bits_processed);
#ifdef SUPPORT_EAT
    for(i = 0; i < EAS_event_code_length; i++) 
    {
        EAS_event_code = RetrieveByteFromSection(section, bits_processed);
        if ( i < TERM_CODE_LEN)
        {
            EAS_term_code[i] = EAS_event_code;
        }
    }
    if (strncmp(EAS_term_code, TERM_CODE_STRING, TERM_CODE_LEN) == 0)
    {
        /*
         * This event is the national emergency termination code.
         */
        f_EAS_terminate_event = TRUE;
    }
    else
    {
        f_EAS_terminate_event = FALSE;
    }
#else
    bits_processed[0] += ( BITS_IN_BYTE * EAS_event_code_length );
#endif

    return(OK);
}


/****************************************************************************
 *
 *  Function Name : DeaProcessNatureOfActivation
 *  Description   : Extracts (and ignores the 'Nature of activation' field.
 *
 *  Input Params  : section - pointer to the DEA section
 *                  bits_processed - number of bits already processed in this section.
 *
 *  Output Params : bits_processed is updated
 *
 *  Changes       : 
 *  Returns       : STATUS
 *    
 ******************************************************************************/
static STATUS DeaProcessNatureOfActivation(UBYTE *section, USHORT *bits_processed)
{
    UBYTE nature_of_activation_text_length;

    nature_of_activation_text_length = RetrieveByteFromSection(section, bits_processed);
    bits_processed[0] += (nature_of_activation_text_length * BITS_IN_BYTE);

    return(OK);
}

/****************************************************************************
 *
 *  Function Name : DeaEventTiming
 *  Description   : Extracts (and ignores the 'Event timing' field
 *
 *  Input Params  : section - pointer to the DEA section
 *                  bits_processed - number of bits already processed in this section.
 *
 *  Output Params : bits_processed is updated
 *
 *  Changes       : 
 *  Returns       : STATUS
 *    
 ******************************************************************************/
static STATUS DeaEventTiming(UBYTE *section, USHORT *bits_processed)
{

    f_alert_message_time_remaining = RetrieveByteFromSection(section, bits_processed);
    f_event_start_time = RetrieveLongFromSection(section, bits_processed);
    f_event_duration = RetrieveShortFromSection(section, bits_processed);
    bits_processed[0] += (BITS_RESERVED_4 + BITS_RESERVED_4 + BITS_RESERVED_4);

    return(OK);
}


/****************************************************************************
 *
 *  Function Name : DeaOobSource
 *  Description   : Extracts (and ignores) the DEA out of band source field
 *
 *  Input Params  : section - pointer to the DEA section
 *                  bits_processed - number of bits already processed in this section.
 *
 *  Output Params : bits_processed is updated
 *
 *  Changes       : 
 *  Returns       : STATUS
 *    
 ******************************************************************************/
static STATUS DeaOobSource(UBYTE *section, USHORT *bits_processed)
{
#ifdef SUPPORT_PSIP
    f_details_OOB_source_ID = RetrieveShortFromSection(section, bits_processed); 
    bits_processed[0] += BITS_RESERVED_6;
    f_details_major_channel_number = RetrieveShortBitsFromSection(section, bits_processed,10); 
    bits_processed[0] += BITS_RESERVED_6;
    f_details_minor_channel_number = RetrieveShortBitsFromSection(section, bits_processed,10); 
    f_audio_OOB_source_ID = RetrieveShortFromSection(section, bits_processed); 
#else
    bits_processed[0] +=(  BITS_IN_BYTE * BYTES_IN_DEA_OOB_DETAILS);
#endif	/* SUPPORT_PSIP */
    return(OK);
}

/****************************************************************************
 *
 *  Function Name : DeaCheckLocationCode
 *  Description   : Check the supplied location code against the list carried in the DHCP response.
 *
 *  Input Params  : state_code             
 *                  county_subdivision   
 *                  county_code            where in NA are we?
 *
 *  Output Params : None
 *
 *  Changes       : Nothing
 *  Returns       : OK if a match, NOT_OK otherwise
 *    
 ******************************************************************************/
static STATUS DeaCheckLocationCode(USHORT state_code, UBYTE county_subdivision, ULONG county_code)
{
    USHORT i;
    DEA_LOCATION *p_dea_location;
    STATUS match_status = NOT_OK;
    /*
     * No FIPS code has been set, so match any location code.
     */
    if (0 == f_FipsCodes)
    {
        match_status = OK;
    }
    else
    {
        /*
         * Need to lock the list of DEA locations set by the DHCP reply.
         */
        if (CMIMemoryLock(f_dea_location_tag, (void**)&p_dea_location) == OK)
        {
            /*
             * Locked the list of DEA locations, so check each location against the
             * one from the DEA section.
             * If the DEA section includes a large number of locations (say > 100)
             * We may need to use an improved algorithm here.
             */
            for (i=0 ; (i<f_FipsCodes) && (match_status != OK) ; i++, p_dea_location++)
            {
                /*
                 * A state_code of zero matches all states (i.e. national alert).
                 */
                if (p_dea_location->state_code == 0)
                {
                    match_status = OK;
                }
                else
                {
                    if (p_dea_location->state_code == state_code)
                    {
                        /*
                         * A county_code of zero matches all counties (i.e. state alert).
                         */
                        if (p_dea_location->county_code == 0)
                        {
                            match_status = OK;
                        }
                        else
                        {
                            if (p_dea_location->county_code == county_code)
                            {
                                /*
                                 * A county_subdivision of zero means a county wide alert.
                                 */
                                  if ((p_dea_location->county_subdivision == 0)  || 
                                      (p_dea_location->county_subdivision == county_subdivision))
                                  {
                                      match_status = OK;
                                  }
                            }
                        }
                    }
                }
            }
            CMIMemoryUnlock(f_dea_location_tag);
        }
        else
        {
            /*
             * Could not lock the CMI memory - better assume that we have a match...
             * According to the CMM docs, the error must be MEMORY_DISCARDED, so
             * release it....
             */
            CMIMemoryRelease(&f_dea_location_tag);
            f_dea_location_tag = 0;
            f_FipsCodes = 0;
            match_status = OK;
        }
    }
    return match_status;
}

/****************************************************************************
 *
 *  Function Name : DeaCheckLocationTable
 *  Description   : Extracts (and tests) the list of locations in the section.
 *
 *  Input Params  : section - pointer to the DEA section
 *                  bits_processed - number of bits already processed in this section.
 *
 *  Output Params : bits_processed is updated
 *
 *  Changes       : 
 *  Returns       : STATUS
 *    
 ******************************************************************************/
static STATUS DeaCheckLocationTable(UBYTE *section, USHORT *bits_processed)
{
    USHORT state_code;
    UBYTE county_subdivision;
    USHORT location_code_count;
    ULONG county_code;
    STATUS return_status = NOT_OK;
    UBYTE i;

    location_code_count = RetrieveByteFromSection(section, bits_processed);
    
    for (i = 0; i < location_code_count; i++) 
    {
        state_code = (USHORT)RetrieveByteFromSection(section, bits_processed);
        county_subdivision = RetrieveByteBitsFromSection(section, bits_processed, BITS_IN_SUBDIVISION);
        bits_processed[0] += BITS_RESERVED_2;
        county_code = (ULONG)RetrieveShortBitsFromSection(section, bits_processed, BITS_IN_COUNTY_CODE);
        /*
         * When the DHCP response supports setting the STB state/county/sub-county 
         * location, code here checks to see if any of these locations match where we are.
         */
        if (OK == DeaCheckLocationCode(state_code, county_subdivision, county_code))
        {
            return_status = OK;
        }
    }
    return(return_status);
}

/****************************************************************************
 *
 *  Function Name : DeaSetFipsCode
 *  Description   : The Fips location code (as specified in FIPS 6-4) is set 
 *                  by the DHCP parsing
 *
 *  Input Params  : Length - number of bytes in the Fips code (no of codes * 6)
 *                  FipsCode - sequence of 6-byte FIps codes
 *
 *  Output Params : None
 *
 *  Changes       : f_FipsCodes
 *  Returns       : STATUS OK or NOT_OK (couldn't get enough memory)
 *    

 ******************************************************************************/
STATUS DeaSetFipsCode(USHORT Length, UBYTE *FipsCode)
{
    DEA_LOCATION *p_Dea_location;
    DEA_PL_FIPS_CODES FipsCodes;
    STATUS status = NOT_OK;

    /*
     * DEA Fips code will be set in the context of the IP task (it processes the DHCP response).
     * Therefore, there is a very small chance that receiving a DEA message at the same
     * time as renewing a DHCP lease changes the Fips codes.
     *
     * To avoid this, process the new Fips codes in the context of the DBMANAGER task.
     * Here, just get some memory and post the TAG to the DBMANAGER task.
     */
    if (OK == CMIMemoryRequest(&FipsCodes.request_tag, NO_DISCARD, Length))
    {
        if (OK == CMIMemoryLock(FipsCodes.request_tag, (void**)&p_Dea_location))
        {
            /*
             * Got the memory for the new set of location codes, so copy
             * them across.
             */
            memcpy((void*)p_Dea_location, (void*)FipsCode, Length);
            FipsCodes.length = Length;
            CMIMemoryUnlock(FipsCodes.request_tag);
            /* Do we really need this ? 
            OSTimeDly(5);   */
            status = OSQEasyPost((void*)&FipsCodes, sizeof(DEA_PL_FIPS_CODES), DBM_EV_QUEUE, 0xFF, 0xFF, DBM_EV_DEA_FIPS_CODES);
        }
        else
        {
            /*
             * Release the memory if 'lock' failed.
             */
            CMIMemoryRelease(&FipsCodes.request_tag);
        }
    }
        
    return status;
}

/****************************************************************************
 *
 *  Function Name : ProcessDeaFipsCodes
 *  Description   : Process the Fips code in the context of the DBMANAGER task. 
 *                  These are the FIPS code supplied to the STB by the 
 *                  localisation process.
 *                       
 *  Input Params  : pl_FipsCodes - a pointer to the codes, and their length (in bytes)
 *  Output Params : None
 *
 *  Changes       : f_FipsCodes
 *  Returns       : STATUS OK or NOT_OK (couldn't get enough memory)
 *    
 ******************************************************************************/
STATUS ProcessDeaFipsCodes(DEA_PL_FIPS_CODES *pl_FipsCodes)
{
    DEA_LOCATION *p_Dea_location;
    USHORT FipsCodes_num;
    STATUS status = NOT_OK;
    UBYTE *pFipsCode;
    USHORT i;
    UBYTE ascii_num[4];
    

    FipsCodes_num = pl_FipsCodes->length/BYTES_PER_FIPS_CODE;
    /*
     * DEA Fips code will be set in the context of the IP task (it processes the DHCP response).
     * Therefore, there is a very small chance that we receive a DEA message at the same
     * time a renewed DHCP lease changes the Fips codes.
     *
     * To avoid this, process the new Fips codes in the context of the DBMANAGER task.
     *
     * Just in case this is a new location list, get rid of the old one.
     */
    if (NULL != f_dea_location_tag)
    {
        CMIMemoryRelease(&f_dea_location_tag);
        f_dea_location_tag = NULL;
        f_FipsCodes = 0;
    }

    /*
     * Note: a new DHCP reply, with a zero length FIPS code field will cause the STB to
     * get rid of any previous FIPS codes. I believe this to be the correct behaviour.
     */
    if (0 != FipsCodes_num)
    {
        if (CMIMemoryRequest(&f_dea_location_tag, NO_DISCARD, FipsCodes_num*sizeof(DEA_LOCATION)) == OK)
        {
            if (CMIMemoryLock(f_dea_location_tag, (void**)&p_Dea_location) == OK)
            {
                /*
                 * Got the memory for the new set of location codes, so copy
                 * them across.
                 */
                if (CMIMemoryLock(pl_FipsCodes->request_tag, (void**)&pFipsCode) == OK)
                {
                    for (i=0 ; i<FipsCodes_num ; i++, p_Dea_location++)
                    {
                        /* extract 2 digit ASCII state code and convert to null terminated string */
                        memcpy(ascii_num, pFipsCode, 2);
                        pFipsCode += 2;
                        ascii_num[2] = 0;
                        p_Dea_location->state_code = (USHORT)strtoul((char*)ascii_num, NULL, 10);

                        /* extract 3 digit ASCII county code and convert to null terminated string */
                        memcpy(ascii_num, pFipsCode, 3);
                        pFipsCode += 3;
                        ascii_num[3] = 0;
                        p_Dea_location->county_code = (ULONG)strtoul((char*)ascii_num, NULL, 10);

                        /* extract 1 digit ASCII county subdivision code and convert to null terminated string */
                        ascii_num[0] = *pFipsCode;
                        pFipsCode++;
                        ascii_num[1] = 0;
                        p_Dea_location->county_subdivision = (ULONG)strtoul((char*)ascii_num, NULL, 10);
                    }
                    CMIMemoryUnlock(f_dea_location_tag);
                    CMIMemoryRelease(&pl_FipsCodes->request_tag);
                    f_FipsCodes = FipsCodes_num;
                    status = OK;
                }
                else
                {
                    /*
                     * Failed to lock the payload tag, so release everything.
                     */
                    CMIMemoryRelease(&pl_FipsCodes->request_tag);
                    CMIMemoryRelease(&f_dea_location_tag);
                    f_dea_location_tag = NULL;
                }
            }
            else
            {
                /*
                 * Hmmm, got the memory, but failed to lock it??
                 * Better release the memory then & give up.
                 */
                CMIMemoryRelease(&f_dea_location_tag);
                CMIMemoryRelease(&pl_FipsCodes->request_tag);
                f_dea_location_tag = NULL;
            }
        }
        else
        {
            /*
             * No memory. So do nothing.
             */
        }
    }
    else
    {
        status = OK;
    }
    return status;
}

/****************************************************************************
 *
 *  Function Name : DeaFillExceptionTable
 *  Description   : Parse the list of excepted services in the section body.
 *                  NOTE: these are discarded as we only use the NDS descriptor
 *
 *  Input Params  : section - the DEA section
 *                  bits_processed - how far through the section we've got
 *
 *  Output Params : bits_processed is updated
 *
 *  Changes       : 
 *  Returns       : OK
 *    
 ******************************************************************************/
static STATUS DeaFillExceptionTable(UBYTE *section, USHORT *bits_processed)
{
    UBYTE exception_count;
#ifdef SUPPORT_PSIP
    UBYTE in_band_reference;
    USHORT reserved;
    USHORT exception_reserved;
    USHORT exception_OOB_source_ID;
    int i;
#endif	/* SUPPORT_PSIP */

    exception_count = RetrieveByteFromSection(section, bits_processed);

#ifdef SUPPORT_PSIP
    for(i = 0; i < exception_count; i++) 
    {
        in_band_reference = RetrieveByteBitsFromSection(section, bits_processed, 1);
        bits_processed[0] += BITS_RESERVED_7;
        reserved = RetrieveShortFromSection(section, bits_processed);
	
        if(in_band_reference == 0) 
        {
            exception_reserved = 0;
        }
        else
        {
            exception_reserved = reserved;
        }

        exception_OOB_source_ID = RetrieveShortFromSection(section, bits_processed);
    }
#else
    bits_processed[0] += exception_count * BITS_IN_BYTE * BYTES_IN_PSIP_EXCEPTION;
#endif	/* SUPPORT_PSIP */

    return(OK);
}

/****************************************************************************
 *
 *  Function Name : DeaProcessNdsIdDescriptor
 *  Description   : Process the NDS descriptor in the DEA section, mainly checking to see if
 *                  the currently selected service is in the exception list. If not, then force tune.
 *
 *  Input Params  : section - the DEA section
 *                  bits_processed - number of bits processed so far
 *                  descriptor_length - number of bytes in the descriptor
 *
 *  Output Params : bits_processed is updated
 *
 *  Changes       : 
 *  Returns       : STATUS - OK if forced tune, FALSE otherwise
 *    
 ******************************************************************************/
static STATUS DeaProcessNdsIdDescriptor(UBYTE *section, USHORT *bits_processed)
{
    STATUS status = OK;
    PL_NEW_DEA_SECTION payload;

    /* Skip the company_ID */     
    bits_processed[0] += BITS_IN_THREE_BYTES;
    f_NDS_details.original_network_id = RetrieveShortFromSection(section, bits_processed);
    f_NDS_details.transport_stream_id = RetrieveShortFromSection(section, bits_processed); 
    f_NDS_details.service_id = RetrieveShortFromSection(section, bits_processed);
    f_NDS_audio.original_network_id = RetrieveShortFromSection(section, bits_processed);
    f_NDS_audio.transport_stream_id = RetrieveShortFromSection(section, bits_processed); 
    f_NDS_audio.service_id = RetrieveShortFromSection(section, bits_processed);
    
    f_exception_count = RetrieveByteFromSection(section, bits_processed);
    /*
       * We no longer check the service exception list - the app does that.
     */
    f_start_of_exception_bits = *bits_processed;
    bits_processed[0] += (f_exception_count * BITS_IN_SERVICE_REF);

    /*
     * We have finished parsing the DEA section.
     * Now decide what to do.
     */
#ifdef SUPPORT_EAT
    if (0 != f_EAS_terminate_event)
    {
        /*
         * The DEA event is actually 'EAT' (national emergency alert termination),
         * so if we are currently forced_tune, abandon it (even if an excepted service).
         */

        /* Post a (as yet undefined) event up to the app */
        
        f_EAS_terminate_event = 0;
    }
    else
#endif
    {
        /*
         * Need to post the event to the application here.
         * New DEA section, so new tag. Don't use 0.
         * Hopefully, wrapping at 4000 million won't be a problem....
         */
        if (++f_dea_tag == 0)
        {
            f_dea_tag++;
        }
        payload.dea_tag = f_dea_tag;
        payload.alert_priority = f_alert_priority;
        payload.alert_text_len = f_alert_text_length;
        OSQPostPayload(APP_EV_QUEUE, EV_NEW_DEA_SECTION, &payload, sizeof(payload));
    }
    return(status);
}



/****************************************************************************
 *
 *  Function Name : DeaCheckDescriptor
 *  Description   : Parses the descriptor loop of the DEA section, looking 
 *                  for NDS descriptors, ignoring all the others.
 *
 *  Input Params  : section - pointer to the DEA section
 *                  bits_processed - tells how many bits of the section 
 *                  processed so far.
 *  Output Params : None
 *
 *  Changes       : 
 *  Returns       : OK
 *    
 ******************************************************************************/
static STATUS DeaCheckDescriptor(UBYTE *section, USHORT *bits_processed)
{
    USHORT descriptors_length;
    UBYTE descriptor_tag;
    UBYTE descriptor_length;
    USHORT end_of_descriptors;


    bits_processed[0] += BITS_RESERVED_6;
    descriptors_length = RetrieveShortBitsFromSection(section, bits_processed, 10);
    end_of_descriptors = (USHORT)(bits_processed[0] + (descriptors_length * BITS_IN_BYTE));

    while (bits_processed[0] < end_of_descriptors)
    {
        descriptor_tag = RetrieveByteFromSection(section, bits_processed);
        descriptor_length = RetrieveByteFromSection(section, bits_processed);
        switch(descriptor_tag)
        {
#ifdef SUPPORT_SONY_PRIVATE_DESCRIPTOR
            /*
             * Sony descriptor no longer supported.
             */
            case SONY_PRIVATE_ID_DESCRIPTOR:
            DeaProcessSonyIdDescriptor(section, bits_processed, descriptor_length);
            break;
#endif /* SUPPORT_SONY_PRIVATE_DESCRIPTOR */
            case NDS_PRIVATE_ID_DESCRIPTOR:
                DeaProcessNdsIdDescriptor(section, bits_processed);
            break;

            default:
                bits_processed[0] += (USHORT)(descriptor_length * BITS_IN_BYTE);
            break;
        }

    }

    return(OK);
}

/****************************************************************************
 *
 *  Function Name : DeaProcessSonyIdDescriptor
 *  Description   : 
 *
 *  Input Params  : 
 *  Output Params : 
 *
 *  Changes       : 
 *  Returns       : STATUS
 *    
 ******************************************************************************/
#ifdef SUPPORT_SONY_PRIVATE_DESCRIPTOR
/*
 * Support for sony descriptor must be removed from NDS Core.
 */
static STATUS DeaProcessSonyIdDescriptor(UBYTE *section, USHORT *bits_processed, USHORT descriptor_length)
{
    STATUS status = OK;
    SERVICE_REF service = {0,0,0};
    SVM_PL_SELECT_SERVICE payload;
    UBYTE exception_count;
    ULONG company_id;
    int i;

    USHORT details_original_network_id;
    USHORT details_service_id;
    USHORT audio_original_network_id;
    USHORT audio_service_id;
    USHORT exception_original_network_id;
    USHORT exception_service_id;

    company_id  = RetrieveThreeBytesFromSection(section, bits_processed);
    details_original_network_id = RetrieveShortFromSection(section, bits_processed);
    details_service_id = RetrieveShortFromSection(section, bits_processed);
    audio_original_network_id = RetrieveShortFromSection(section, bits_processed);
    audio_service_id = RetrieveShortFromSection(section, bits_processed);
    exception_count = RetrieveByteFromSection(section, bits_processed);

    for(i=0; i < exception_count; i++)
    {
        exception_original_network_id = RetrieveShortFromSection(section, bits_processed);
        exception_service_id = RetrieveShortFromSection(section, bits_processed);
    }

    /* finished processing descriptor, if exception tune to exception */
    /* look up tsid */
    service.original_network_id = details_original_network_id;
    service.service_id = details_service_id;

    status = GetTsidFromSdt(&service);
	
    if(status == OK)
    {
        /*then tune */
        payload.service_ref = service;
        if(f_forced_tuned == 1)
        {
            /* remove forced tune */
            status = OSQEasyPost(NULL, 0, SVM_EV_QUEUE, 0xFF, 0xFF, SVM_EV_SELECT_RTRN_FORCED_SERVICE);         
            f_forced_tuned = 0;
            OSTimeDly(2); /* give it some time to happen */

        }
        /* Post Force tune message */
        status = OSQEasyPost(&payload, sizeof(SVM_PL_SELECT_SERVICE), SVM_EV_QUEUE, 0xFF, 0xFF, SVM_EV_SELECT_FORCED_SERVICE);

        /* If time remaining for alert, set timer, otherwise no reset time*/
        if(f_alert_message_time_remaining != 0)
        {
            SetTimer((ULONG)f_alert_message_time_remaining * CONVERT_FROM_SECONDS);
        }

        f_forced_tuned = 1;
    }

    return(status);
}
#endif /* SUPPORT_SONY_PRIVATE_DESCRIPTOR */


