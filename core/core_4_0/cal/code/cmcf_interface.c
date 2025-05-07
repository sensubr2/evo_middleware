/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : CAL
*  File Name        :
*  Author           : Rohit Ballurgi
*  Originated       : 28/6/2011
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apirtc.h"

/* Intermodule includes */
#include "coredbg.h"
#include "systemstring.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"

#include "rtc.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"


/* Intramodule includes */
#include "cal_cmdc_common_pb.h"
#include "cal.h"

/**
 * #define values
 */
#define TEMP_BUFFER_LEN     10

/**
 * Static function prototypes
*/
static SYSTEMSTRING_Encoding GetPreferedEncodingType(SYSTEMSTRING_Handle handle, ULONG *byte_len, UBYTE *buffer, ULONG *buffer_len);
static UBYTE ConvertAsciiToHex(UBYTE *ascii);


/******************************************************************************
 *
 *  Function Name : Cal_SystemStringGetInteger
 *  Description   : Gets an integer from system string handle
 *
 *  Params        : [IN] SYSTEMSTRING_Handle handle
 *  Changes       : none
 *  Returns       : ULONG ret_integer
 *
 ******************************************************************************/
ULONG Cal_SystemStringGetInteger(SYSTEMSTRING_Handle handle)
{
    UBYTE buffer[10];
    ULONG actual_length = 0;
    ULONG ret_integer = 0;

    if(NULL != handle)
    {
        if(OK == Cal_SystemStringGetBytes(handle, (UBYTE*)&buffer[0], sizeof(buffer), &actual_length))
        {
            ret_integer = (ULONG)atol((const BYTE*)buffer);
        }
    }

    return ret_integer;
}

/****************************************************************************
*
*  Function Name : GetSystemStringByteLength
*  Description   : Gets byte length of system string
*  Parameters    : [In] SYSTEMSTRING_Handle handle
*  Returns       : ULONG byte length
*
*****************************************************************************/
ULONG GetSystemStringByteLength(SYSTEMSTRING_Handle handle)
{
    ULONG byte_length = 0;

    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_GetByteLength(handle, SYSTEMSTRING_ENCODING_UTF8, (uint32_t*)&byte_length))
    {
        byte_length = 0;
    }

    return byte_length;
}

/******************************************************************************
 *
 *  Function Name : Cal_SystemStringGetBytes
 *  Description   : Gets string from system string handle
 *
 *  Params        : [IN]  SYSTEMSTRING_Handle handle
 *                : [IN]  USHORT buffer_len
 *                : [OUT] UBYTE *buffer
 *                : [OUT] USHORT *actual_len
 *  Changes       : none
 *  Returns       : STATUS OK       success
 *                         NOT_OK   failure
 *
 ******************************************************************************/
STATUS Cal_SystemStringGetBytes(SYSTEMSTRING_Handle handle,
                                 UBYTE *buffer,
                                 ULONG buffer_len,
                                 ULONG *actual_len)
{
    STATUS ret_status = NOT_OK;
    ULONG byte_len = 0;


    if(NULL != handle)
    {
        if(SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetByteLength(handle, SYSTEMSTRING_ENCODING_UTF8, (uint32_t*)&byte_len))
        {
            if(byte_len >= buffer_len)
            {
                byte_len = (buffer_len - 1);
            }

            if(SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetBytes(handle,
                                                           SYSTEMSTRING_ENCODING_UTF8,
                                                           byte_len,
                                                           (uint32_t*)actual_len,
                                                           buffer))
            {
                *(buffer + byte_len) = '\0';

                ret_status = OK;
            }
        }
    }

    if(OK != ret_status)
    {
        CAL_MSG((CORE_SEVERITY_WARNING,
                 INS_FILE_LINE,
                 "Cal_SystemStringGetBytes",
                 "ERROR: string retrieval failure"));
    }

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : Cal_UTF_SystemStringGetBytes
 *  Description   : Gets string from system string handle
 *
 *  Params        : [IN]  SYSTEMSTRING_Handle handle
 *                : [IN]  USHORT buffer_len
 *                : [OUT] UBYTE *buffer
 *                : [OUT] USHORT *actual_len
 *  Changes       : none
 *  Returns       : STATUS OK       success
 *                         NOT_OK   failure
 *
 ******************************************************************************/
STATUS Cal_UTF_SystemStringGetBytes(SYSTEMSTRING_Handle handle,
                                 UBYTE *buffer,
                                 ULONG buffer_len,
                                 ULONG *actual_len)
{
    STATUS ret_status = NOT_OK;
    ULONG byte_len = 0;

    if(NULL != handle)
    {
        if(SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetByteLength(handle, SYSTEMSTRING_ENCODING_UTF8, (uint32_t*)&byte_len))
        {
            /*UTF8 encoding needs to start with 0x15*/
            buffer[0] = 0x15;

            buffer_len--;

            if(byte_len >= buffer_len)
            {
                byte_len = (buffer_len - 1);
            }

            if(SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetBytes(handle,
                                                           SYSTEMSTRING_ENCODING_UTF8,
                                                           byte_len,
                                                           (uint32_t*)actual_len,
                                                           buffer+1))
            {
                *(buffer+1 + byte_len) = '\0';
                 (*actual_len)+=1; /*one byte for denoting that its utf8 character*/
                ret_status = OK;
            }
        }
    }

    if(OK != ret_status)
    {
        CAL_MSG((CORE_SEVERITY_WARNING,
                 INS_FILE_LINE,
                 "Cal_UTF_SystemStringGetBytes",
                 "ERROR: string retrieval failure"));
    }

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : Cal_UTF_SystemStringGetBytes
 *  Description   : checks the number of bytes in each encoding type and takes the 
 *                  encoding type whose number of bytes is less 
 *
 *  Params        : [IN]  SYSTEMSTRING_Handle handle
 *                : [IN]  USHORT buffer_len
 *                : [OUT] UBYTE *buffer
 *                : [OUT] USHORT *actual_len
 *  Changes       : none
 *  Returns       : STATUS OK       success
 *                         NOT_OK   failure
 *
 ******************************************************************************/
/*ULive01908164*/
STATUS Cal_SystemStringGetBytesPrefEncoding(SYSTEMSTRING_Handle handle,
                                 UBYTE *buffer,
                                 ULONG buffer_len,
                                 ULONG *actual_len)
{
    STATUS ret_status = NOT_OK;
    ULONG byte_len = 0;
    SYSTEMSTRING_Encoding encoding = SYSTEMSTRING_ENCODING_UNDEF;

    if (NULL != handle)
    {
        encoding = GetPreferedEncodingType(handle, &byte_len, buffer, &buffer_len);

        if (encoding != SYSTEMSTRING_ENCODING_UNDEF)
        {

            CAL_MSG((CORE_SEVERITY_CRITICAL, 
            INS_FILE_LINE, 
            "Cal_SystemStringGetBytesPrefEncoding", 
            "Encoding Type is %d", encoding));

            if (encoding == SYSTEMSTRING_ENCODING_UTF8)
            {
                /*1 is for the NULL character which need to be appended*/
                if ((byte_len+1) > buffer_len)
                {
                    byte_len = (buffer_len - 1);
                }
            }
            else if (encoding == SYSTEMSTRING_ENCODING_UTF16)
            {
                /*2 is for 2 NULL characters which need to be appended */
                if ((byte_len+2) > buffer_len)
                {
                    byte_len = (buffer_len - 2);
                }
            }

            if ( SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetBytes(handle,encoding, byte_len,(uint32_t*)actual_len, buffer+1))
            {
                buffer[byte_len + 1]= '\0';                     
                (*actual_len) += 1;/*1 for denoting the encoding type*/
                ret_status = OK;
            }           
        }
    }

    if(OK != ret_status)
    {
        CAL_MSG((CORE_SEVERITY_WARNING,
                    INS_FILE_LINE,
                    "Cal_SystemStringGetBytesPrefEncoding",
                    "ERROR: string retrieval failure"));
    }

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : GetPreferedEncodingType
 *  Description   : Gets the preferred encoding type based on the length of the bytes
 *
 *  Params        : [IN]  SYSTEMLOCATOR_Handle dvbTriplet
 *                : [OUT] SERVICE_REF *service_ref
 *  Changes       : none
 *  Returns       : SYSTEM_STATUS
 *
 ******************************************************************************/
static SYSTEMSTRING_Encoding GetPreferedEncodingType(SYSTEMSTRING_Handle handle, ULONG *byte_len, UBYTE *buffer, ULONG *buffer_len)
{
    SYSTEMSTRING_Encoding encoding = SYSTEMSTRING_ENCODING_UNDEF;
    uint32_t byte_len_utf8 = 0;
    uint32_t byte_len_unicode = 0;
    SYSTEM_STATUS utf_8_status = SYSTEMSTRING_STATUS_FAILED;
    SYSTEM_STATUS unicode_status = SYSTEMSTRING_STATUS_FAILED;

    utf_8_status = SYSTEMSTRING_GetByteLength(handle, SYSTEMSTRING_ENCODING_UTF8, &byte_len_utf8);

    unicode_status = SYSTEMSTRING_GetByteLength(handle, SYSTEMSTRING_ENCODING_UTF16, &byte_len_unicode);

    CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetPreferedEncodingType", "utf_8_status [%x] Length [%d]", utf_8_status, byte_len_utf8));

    CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetPreferedEncodingType", "utf16_status [%x] Length [%d]", unicode_status, byte_len_unicode));

    if (( SYSTEMSTRING_STATUS_OK == utf_8_status ) && (SYSTEMSTRING_STATUS_OK == unicode_status))
    {
        if (byte_len_utf8 > byte_len_unicode)
        {
            encoding = SYSTEMSTRING_ENCODING_UTF16;
            *byte_len = byte_len_unicode;
            buffer[0] = UNICODE_PREFIX;
            (*buffer_len)--;
        }
        else
        {
            encoding = SYSTEMSTRING_ENCODING_UTF8;
            *byte_len = byte_len_utf8;
            buffer[0] = UTF8_PREFIX;
            (*buffer_len)--;
        }
    }

    return encoding;

}

/******************************************************************************
 *
 *  Function Name : Cal_SystemLocatorGetDvbTriplet
 *  Description   : Gets dvb triplet from system locator
 *
 *  Params        : [IN]  SYSTEMLOCATOR_Handle dvbTriplet
 *                : [OUT] SERVICE_REF *service_ref
 *  Changes       : none
 *  Returns       : SYSTEM_STATUS
 *
 ******************************************************************************/
SYSTEM_STATUS Cal_SystemLocatorGetDvbTriplet(SYSTEMLOCATOR_Handle dvbTriplet,
                                           SERVICE_REF *service_ref)
{
    SYSTEM_STATUS ret_status = SYSTEMLOCATOR_STATUS_OK;
    ULONG value = 0;

    /* Get the Service Id */
    ret_status = SYSTEMLOCATOR_GetIntegerProperty(dvbTriplet,
                                                  SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                                                  (uint32_t*)&value);
    service_ref->service_id = (USHORT)value;

    /* Get the TS Id */
    ret_status = SYSTEMLOCATOR_GetIntegerProperty(dvbTriplet,
                                                  SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                                                  (uint32_t*)&value);
    service_ref->transport_stream_id = (USHORT)value;

    /* Get the Original NW Id */
    ret_status = SYSTEMLOCATOR_GetIntegerProperty(dvbTriplet,
                                                  SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                                                  (uint32_t*)&value);
    service_ref->original_network_id = (USHORT)value;

    if(SYSTEMLOCATOR_STATUS_OK != ret_status)
    {
        CAL_MSG((CORE_SEVERITY_CRITICAL,
                 INS_FILE_LINE,
                 "RetrieveServiceList",
                 "Cal_SystemLocatorGetDvbTriplet FAILED ret_status %u", ret_status));
    }

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : Cal_CreateSystemLocatorDvbEventRef
 *  Description   : Gets system locator handle from dvb event reference
 *
 *  Params        : [IN]  const DVB_EVENT_REF *event_ref
 *                : [OUT] SYSTEMLOCATOR_Handle *handle
 *  Changes       : none
 *  Returns       : SYSTEM_STATUS
 *  Comments      : Functionality incomplete
 *
 ******************************************************************************/
SYSTEM_STATUS Cal_CreateSystemLocatorDvbEventRef(SYSTEMLOCATOR_Handle *handle,
                                                 const DVB_EVENT_REF *event_ref)
{
    SYSTEM_STATUS ret_status = SYSTEMLOCATOR_STATUS_OK;
    UBYTE string[50];
    UBYTE offset = 0;

    handle = handle;

    offset = (UBYTE)snprintf((char*)string, sizeof(string), "dvb://%x.%x.%x.%x",
                                              event_ref->original_network_id,
                                              event_ref->transport_stream_id,
                                                event_ref->service_id,
                                              event_ref->event_id);

    string[offset] = '\0';

    return ret_status;

//    return CreateSystemLocatorFromString(string, handle);
}


/******************************************************************************
 *
 *  Function Name : Cal_CreateSystemStringInteger
 *  Description   : Gets system string handle from an integer
 *
 *  Params        : [IN]  ULONG value
 *                : [IN]  ISO639 *lang
 *                : [OUT] SYSTEMSTRING_Handle *handle
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_CreateSystemStringInteger(ULONG value,
                                   const ISO639 *lang,
                                   SYSTEMSTRING_Handle *handle)
{
    UBYTE buffer[10];
    UBYTE offset = 0;

    offset = (UBYTE)snprintf((char*)buffer, sizeof(buffer), "%u", (unsigned int)value);
    buffer[offset] = '\0';

    Cal_CreateSystemString(buffer, (UBYTE)strlen((const BYTE*)buffer), lang, handle);
}


/****************************************************************************
*
*  Function Name : Cal_SystemLocatorDelete
*  Description   : Deletes system locator
*  Parameters    : SYSTEMLOCATOR_Handle handle
*  Returns       : none
*
*****************************************************************************/
void Cal_SystemLocatorDelete(SYSTEMLOCATOR_Handle handle)
{
    if((SYSTEMLOCATOR_NULL_HANDLE != handle)&&
       (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Delete(handle)))
    {
        CAL_MSG((CORE_SEVERITY_WARNING,
                 INS_FILE_LINE,
                 "Cal_SystemLocatorDelete",
                 "SYSTEMLOCATOR_Delete failed"));
    }
}


/******************************************************************************
 *
 *  Function Name : Cal_CreateSystemString
 *  Description   : Creates system string handle from string
 *
 *  Params        : [IN] UBYTE *string
 *                : [IN] UBYTE string_len
 *                : [IN] ISO639 *language
 *                : [OUT] SYSTEMSTRING_Handle *handle
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_CreateSystemString(const UBYTE *string,
                            UBYTE string_len,
                            const ISO639 *language,
                            SYSTEMSTRING_Handle *handle)
{
    SYSTEMLANG_ISO639 def_lang = 0;

    def_lang = (SYSTEMLANG_ISO639)SYSTEMLANG_TO_NUMBER(language->lang[0],
                                                       language->lang[1],
                                                       language->lang[2]);

    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create(string,
                                                   string_len,
                                                   SYSTEMSTRING_ENCODING_UTF8,
                                                   def_lang,
                                                   (bool)1,
                                                   handle))
    {
        CAL_MSG((CORE_SEVERITY_WARNING,
                 INS_FILE_LINE,
                 "Cal_CreateSystemString",
                 "SYSTEMSTRING_Create failed"));
    }

    return;
}


/******************************************************************************
 *
 *  Function Name : Cal_CreateSystemStringLong
 *  Description   : Cretes system string handle for long strings
 *
 *  Params        : [IN] UBYTE *string
 *                : [IN] ULONG string_len
 *                : [IN] ISO639 *language
 *                : [OUT] SYSTEMSTRING_Handle *handle
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_CreateSystemStringLong(const UBYTE *string,
                                ULONG string_len,
                                const ISO639 *language,
                                SYSTEMSTRING_Handle *handle)
{
    SYSTEMLANG_ISO639 def_lang = 0;

    def_lang = (SYSTEMLANG_ISO639)SYSTEMLANG_TO_NUMBER(language->lang[0],
                                                       language->lang[1],
                                                       language->lang[2]);

    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_CreateLong(string,
                                                         (USHORT)string_len,
                                                         SYSTEMSTRING_ENCODING_UTF8,
                                                         def_lang,
                                                         (bool)1,
                                                         handle))
    {
        CAL_MSG((CORE_SEVERITY_WARNING,
                 INS_FILE_LINE,
                 "Cal_CreateSystemStringLong",
                 "SYSTEMSTRING_CreateLong failed"));
    }

    return;
}


/******************************************************************************
 *
 *  Function Name : Cal_SystemStringDestroy
 *  Description   : Destroys system string
 *
 *  Params        : [IN] SYSTEMSTRING_Handle handle
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_SystemStringDestroy(SYSTEMSTRING_Handle handle)
{
    if((SYSTEMSTRING_NULL_HANDLE != handle)&&
       (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Destroy(handle)))
    {
        CAL_MSG((CORE_SEVERITY_WARNING,
                 INS_FILE_LINE,
                 "Cal_SystemStringDestroy",
                 "SYSTEMSTRING_Destroy failed"));
    }

    return;
}


/******************************************************************************
 *
 *  Function Name : Cal_SystemLocatorGetEventId
 *  Description   : Gets event id from system locator handle
 *
 *  Params        : [IN] SYSTEMLOCATOR_Handle handle
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
USHORT Cal_SystemLocatorGetEventId(SYSTEMLOCATOR_Handle handle)
{
    ULONG event_id = 0;

    if(0 != handle)
    {
        if(SYSTEMLOCATOR_GetIntegerProperty(handle, SYSTEMLOCATOR_PROPID_I_EVENT_ID, (uint32_t*)&event_id) != SYSTEMLOCATOR_STATUS_OK)
        {
            CAL_MSG((CORE_SEVERITY_CAUTION,
                     INS_FILE_LINE,
                     "Cal_SystemLocatorGetEventId",
                     "SYSTEMLOCATOR_GetIntegerProperty failed"));
        }
    }

    return (USHORT)event_id;
}


/*******************************************************************************
 *
 *  Function Name : Cal_SystemStringGetEventGenre
 *  Description   : Gets event genre from system string handle
 *                  String encoded in systemstring is of the format 'a~b'
 *                  where a is genre encoded in hexadecimal
 *                  b is sub-genre encoded in hexadecimal
 *
 *  Params        : [IN] SYSTEMSTRING_Handle handle
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
UBYTE Cal_SystemStringGetEventGenre(SYSTEMSTRING_Handle handle)
{
    UBYTE buffer[10];
    ULONG actual_length = 0;
    UBYTE ret_integer = 0;
    ULONG genre = 0;
    ULONG sub_genre = 0;

    if(NULL != handle)
    {
        if(OK == Cal_SystemStringGetBytes(handle, (UBYTE*)&buffer[0], sizeof(buffer), &actual_length))
        {
            if(sscanf((char *)buffer, "%X~%X", &genre, &sub_genre) != 2)
            {
                ret_integer = 0;
                CAL_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                     "Cal_SystemStringGetEventGenre",
                     "Error while retrieving genre"));
            }
            else
            {
                    /*ULive01751226 */
                    ret_integer = (UBYTE)((genre & 0x0000000F) * 16 + (sub_genre & 0x0000000F));
            }
        }
    }

    return ret_integer;
}

/****************************************************************************
*
*  Function Name :  Cal_SystemLocatorGetDvbQuadraplet
*  Description   :  Extracts dvb event ref from system locator
*  Parameters    :  [In]  SYSTEMLOCATOR_Handle dvbQuadraplet,
*                   [Out] DVB_EVENT_REF *ev_ref)
*  Returns       :  SYSTEM_STATUS
*
*****************************************************************************/
SYSTEM_STATUS Cal_SystemLocatorGetDvbQuadraplet(SYSTEMLOCATOR_Handle dvbQuadraplet,
                                                DVB_EVENT_REF *ev_ref)
{
    SYSTEM_STATUS ret_status = SYSTEMLOCATOR_STATUS_OK;
    ULONG value = 0;

    ret_status |= SYSTEMLOCATOR_GetIntegerProperty(dvbQuadraplet,
                               SYSTEMLOCATOR_PROPID_I_EVENT_ID,
                               (uint32_t*)&value);
    ev_ref->event_id = (USHORT)value;


    ret_status |= SYSTEMLOCATOR_GetIntegerProperty(dvbQuadraplet,
                                       SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                                       (uint32_t*)&value);
    ev_ref->service_id = (USHORT)value;


    ret_status |= SYSTEMLOCATOR_GetIntegerProperty(dvbQuadraplet,
                                       SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                                       (uint32_t*)&value);
    ev_ref->transport_stream_id = (USHORT)value;


    ret_status |= SYSTEMLOCATOR_GetIntegerProperty(dvbQuadraplet,
                                       SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                                       (uint32_t*)&value);
    ev_ref->original_network_id = (USHORT)value;

    if(SYSTEMLOCATOR_STATUS_OK != ret_status)
    {
        CAL_MSG((CORE_SEVERITY_CRITICAL,
            INS_FILE_LINE,
            "Cal_SystemLocatorGetDvbQuadraplet",
            "FAILED ret_status %u", ret_status));
    }

    return ret_status;
}


/****************************************************************************
*
*  Function Name :  GetSystemLangISO639
*  Description   :  Get system lang iso639
*  Parameters    :  [Out] SYSTEMLANG_ISO639 *system_lang
*  Returns       :  none
*
*****************************************************************************/
void Cal_GetSystemLangISO639(SYSTEMLANG_ISO639 *system_lang)
{
    ISO639 language;

    GetPreferredLanguage(&language);

    *system_lang = (SYSTEMLANG_ISO639)SYSTEMLANG_TO_NUMBER(language.lang[0],
                                                           language.lang[1],
                                                           language.lang[2]);
}

/******************************************************************************
 *
 *  Function Name : Cal_SystemLocatorDestroy
 *  Description   : Destroys system locator
 *
 *  Params        : [IN] SYSTEMLOCATOR_Handle handle
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_SystemLocatorDestroy(SYSTEMLOCATOR_Handle handle)
{
    if((SYSTEMLOCATOR_NULL_HANDLE != handle)&&
       (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Delete(handle)))
    {
        CAL_MSG((CORE_SEVERITY_WARNING,
                 INS_FILE_LINE,
                 "Cal_SystemLocatorDestroy",
                 "SYSTEMSTRING_Destroy failed"));
    }
}

/* ULive01465880 */
/******************************************************************************
 *
 *  Function Name : Cal_CreateGenericSystemLocator
 *  Description   : Creates the systemlocator of type SYSTEMLOCATOR_TYPE_GENERIC_ID
 *                  using SYSTEMLOCATOR_PROTOCOL_GENERIC_ID protocol, and sets
 *                  the necessary properties of the locator
 *
 *  Params        : [IN] UBYTE *string
 *                : [OUT] SYSTEMLOCATOR_Handle *handle
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
void Cal_CreateGenericSystemLocator(const UBYTE *string,
                                    SYSTEMLOCATOR_Handle *handle)
{
    SYSTEM_STATUS sysloc_status = SYSTEMLOCATOR_STATUS_FAILED;

    sysloc_status = SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_GENERIC_ID,
                                              SYSTEMLOCATOR_TYPE_GENERIC_ID,
                                              handle);

    if(SYSTEMLOCATOR_STATUS_OK == sysloc_status)
    {
        sysloc_status = SYSTEMLOCATOR_SetStringProperty(*handle,
                                                        SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                        string);

        if(SYSTEMLOCATOR_STATUS_OK != sysloc_status)
        {
            Cal_SystemLocatorDestroy(*handle);
            *handle = SYSTEMLOCATOR_ILLEGAL_HANDLE;

            CAL_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                     "Cal_CreateGenericSystemLocator",
                     "SYSTEMLOCATOR_SetStringProperty failed"));
        }
    }
    else
    {
        CAL_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                 "Cal_CreateGenericSystemLocator",
                 "SYSTEMLOCATOR_CreateEmpty failed"));
    }

    return;
}


/****************************************************************************
*
*  Function Name : Cal_SystemStringGetIntegerInHex
*  Description   : Gets ushort in hex from systemstring
*  Parameters    : [in] handle
*  Returns       : ushort value   in hex
*
*****************************************************************************/
UBYTE Cal_SystemStringToHex(SYSTEMSTRING_Handle handle)
{
    ULONG actual_length = 0;
    UBYTE buffer[3] = {0};
    UBYTE value = 0;
	UBYTE higher_nibble = 0;
	UBYTE lower_nibble = 0;

    if(OK == Cal_SystemStringGetBytes(handle, buffer, sizeof(buffer), &actual_length))
    {
		if(2 == actual_length)
		{
			higher_nibble = ConvertAsciiToHex(&buffer[0]);
			lower_nibble = ConvertAsciiToHex(&buffer[1]);

			value = (UBYTE)((higher_nibble << 4) | lower_nibble);
		}
    }

    return value;
}

/*********************************************************************************************
 *
 *  Function Name : ConvertAsciiToHex
 *  Description   : Converts a given ascii character to its Hex equivalent
 *
 *  Parameters    : IN: UBYTE *ascii
 *  Returns       : UBYTE hex
 *
 *********************************************************************************************/
static UBYTE ConvertAsciiToHex(UBYTE *ascii)
{
	UBYTE hex = 0;

	if(('0' <= ascii[0]) && ('9' >= ascii[0]))
	{
		hex = (ascii[0] - '0');
	}
	else if(('a' <= ascii[0]) && ('f' >= ascii[0]))
	{
		hex = (ascii[0] - 'a') + 10;
	}
	else if(('A' <= ascii[0]) && ('F' >= ascii[0]))
	{
		hex = (ascii[0] - 'A') + 10;
	}

	return hex;
}


