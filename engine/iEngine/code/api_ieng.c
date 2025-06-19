/*****************************************************************************
*  Copyright (c) 1997-2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  iEngine
*  Task/Module Name    :  iEngine Specific API
*  File Name           :  IENG_API.C
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
*  TODO:
*		once the "complete" event is handled this code should track the qualifier of
*		the active sample, perfom looping if required, and ONLY allow STOP to work if
*		the qualifier matches or is zero!
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.17  $$Author:   sreenathr  $$Date:   Sep 19 2006 13:29:10  $
*
******************************************************************************/

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>

#include "ieng_cfg.h"

#include "type.h"
#include "iengine.h"
#include "hditype.h"
#include "hdiaudio.h"
#include "ucos.h"
#include "coretask.h"
#include "apitype.h"
#include "apievent.h"
#include "api_ieng.h"
#include "api_cmm.h"

#if API>=40
#include "xtvtypes.h"
#include "apitype.h"
#include "database.h"
#include "apicagen.h"
#endif

#include "device.h"
#include "apisvm.h"

#if API>=40
#include "apihdtv.h"
#endif


#include "api_util.h"
#include "apigui.h"
#include "api_dvci.h"

#ifdef RETURN_PATH_SUPPORTED
static BOOLEAN f_isPSTNconnecting = FALSE;
#endif /* RETURN_PATH_SUPPORTED */

#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define IENG_DBG(params)  IENG_API_DBG(params)
#else
    #define IENG_DBG(params)
#endif

/* Utility functions used by APIResolveUrl() */
static void StringToLower(UBYTE *szString);
static STATUS SplitURL(const UBYTE *szFullUrl, URL_SCHEME_TYPE *schemeType, UBYTE **szScheme, UBYTE **szHostname, UBYTE **szPort, UBYTE **szPathname, UBYTE **szSearch, UBYTE **szHash);
static void ResolveFilename(UBYTE *szRelativeFile, UBYTE *szAbsoluteBaseFile, UBYTE *szResolvedFile);

/* Offline Communication utility functions */
static STATUS LockDataTag(MEMORY_TAG tag,UBYTE** data);
static STATUS UnlockDataTag(MEMORY_TAG tag);
static STATUS GenerateMsgID(USHORT* msg_id);
static STATUS CleanUpMsgList(ULONG message_size);
static STATUS GetDataTag(UBYTE* data,ULONG msg_size,MEMORY_TAG* Tag_name);
static STATUS GetOfflineMsgHeaderTag(OFFLINE_MSG_HEADER* message_header,MEMORY_TAG* Tag_header,ULONG* total_header_size);
static STATUS DestroyOfflineMsgHeader(MEMORY_TAG* Tag_header);
static STATUS GetOfflineMsgPayloadTag(UBYTE* payload,ULONG msg_size,MEMORY_TAG* Tag_payload);
static MsgNode* GetNewMessageNode(MEMORY_TAG Tag_header,MEMORY_TAG Tag_payload);
static STATUS AddMessagetoList(MsgNode* new_node,ULONG total_message_size);
static STATUS SearchOnPriority(USHORT msg_priority,USHORT* msg_ids,USHORT* num_msgs);
static STATUS SearchOnReceiverID(APP_ID_TYPE receiver_id,USHORT* msg_ids,USHORT* num_msgs);
static STATUS SearchOnSenderID(APP_ID_TYPE sender_id,USHORT* msg_ids,USHORT* num_msgs);
static STATUS ReturnAllMessageIDs(USHORT* msg_ids,USHORT* num_msgs);
static STATUS DeletePayload(USHORT msg_id);
static STATUS RemovePrioritySpecificMsgs(USHORT msg_priority,ULONG message_size_req,USHORT* space_available);
/* Offline Communication utility functions */

/* ***************************************************************************

  Types and Defines

**************************************************************************** */

/* Size in bytes of the transient cookie file */

#define	MAX_COOKIE_FILE_SIZE		(2*1024)
#define MAX_UNICODE_COOKIE_FILE_SIZE (4*1024)

#define MAX_HREF 300

#define SINGLE_DECODER_ID 0

/* Align to 4 byte offset */

#define ALIGN(a)		( ( a + 3 ) & 0x0FFFFFFFC )

/* Get size of element, but as a ULONG not a size_t */


#define	SIZEOF(a)		( (ULONG)sizeof(a) )
/* Offline communication specific defines */
#define SPACE_AVAILABLE		1
#define NO_SPACE_AVAILABLE		0


static MSGLIST *messagelist = NULL;

/* Offline communication specific defines */

typedef struct _tag_scheme_lookup
{
    URL_SCHEME_TYPE scheme_type;
    UBYTE *scheme_string;
} SCHEME_LOOKUP;

typedef struct tagCookieEntry
{
	URL_SCHEME_TYPE		scheme;
	USHORT				tagLen;
	USHORT				valLen;
	/* data follows, that data is then "padded" to 4 byte boundary */
} CookieEntry;

/* ***************************************************************************

  Globals and Prototypes

**************************************************************************** */

static SCHEME_LOOKUP f_SchemeLookupTable[NUM_KNOWN_URL_SCHEMES] =
{
    {URL_SCHEME_FILE,   (UBYTE *)"file:"},
    {URL_SCHEME_DSMCC,  (UBYTE *)"dsmcc:"},
    {URL_SCHEME_HTTP,   (UBYTE *)"http:"},
    {URL_SCHEME_HTTPS,  (UBYTE *)"https:"},
	{URL_SCHEME_FRAGMENT,(UBYTE *)"#"},
	{URL_SCHEME_TV,		(UBYTE *)"tv:"},
#ifndef DIRECTV
	{URL_SCHEME_DVB,	(UBYTE *)"dvb:"},
#endif /*DIRECTV*/
	{URL_SCHEME_MAILTO,	(UBYTE *)"mailto:"}
#ifdef DIRECTV
   ,{URL_SCHEME_EID,    (UBYTE *)"eid:"},
    {URL_SCHEME_BFDP,   (UBYTE *)"bfdp:"},
    {URL_SCHEME_UDPSTREAM,(UBYTE *)"udpstream:"}
#endif /*DIRECTV*/
};

/**
 * The cookie file.
 */
static
UBYTE		cookieFile[	MAX_COOKIE_FILE_SIZE ];

static
UBYTE       unicodeCookieFile[ MAX_UNICODE_COOKIE_FILE_SIZE ];

/**
 * Offset to first free byte in the cookieFile buffer.
 */
static
ULONG cookieFreeSpacePointer = 0;
static
ULONG unicodeCookieFreeSpacePointer = 0;

#ifdef RETURN_PATH_SUPPORTED
/**
 * PSTN Return path connection status.
 */
static
BOOLEAN		pstnReturnPathConnectionStatus	=	FALSE;
#endif /* RETURN_PATH_SUPPORTED */

/* ***************************************************************************

  Warning Reports

**************************************************************************** */

#ifdef REPORT_WARNINGS

#ifdef _WINDOWS
/* if _DEBUG is defined, then the application can output debug strings to the output window
   with the OutputDebugString function.
   NB: The function is explicitly imported as including the windows header file causes problems
*/
#define OutputDebugString(x) OutputDebugStringA(x)
extern void __stdcall OutputDebugStringA(const char *lpOutputString);

/* The Windows simulator also provides an error output window (used for warning as well here) */
extern void PrintErrorLine(const char*);
#endif /* _WINDOWS */

extern void InteractiveSendRs232Info(UBYTE *debug_str);

void iEngine_ReportWarning(char *fmt, ...)
{
    static char buffer[2048];
    va_list args;

    va_start(args, fmt);

    sprintf(buffer, "HTML Engine: ");

    vsprintf((char *)(buffer+strlen(buffer)), fmt, args);

#ifdef _WINDOWS
    OutputDebugString(buffer);
    PrintErrorLine(buffer);
#else
    InteractiveSendRs232Info((UBYTE *)buffer);
#endif

    va_end(args);

}
#endif /* REPORT_WARNINGS */

/* ***************************************************************************

  Audio Clips

**************************************************************************** */

static STATUS SoundClipConvertHDItoAPIStatus(HDI_STATUS hdi_state)
{
    STATUS rc = ERROR;

    IENG_ENTRY_DBG(("SoundClipConvertHDItoAPIStatus"));

    switch (hdi_state)
    {
        case OK:
			rc = OK;
			break;
        case FEATURE_NOT_SUPPORTED:
			rc = ILLEGAL_FEATURE;
			break;
		case AUDIO_TYPE_NOT_SUPPORTED:
			rc = ILLEGAL_FEATURE;
			break;
		default:
			rc = ERROR;
			break;
    }
    IENG_DBG(("SoundClipConvertHDItoAPIStatus -> status = %d", rc));

    IENG_EXIT_DBG(("SoundClipConvertHDItoAPIStatus"));

    return rc;
}

/*
below defined APIs have been made obsolete. From now on, this
will not be used by any of iengine functions. Newly exposed Core API
APIStopAudioData from apisienq.h needs to be used.
*/
STATUS APIStopAudioClip( ULONG qualifier )
{
    STATUS rc = ERROR;
    HDI_STATUS hdistat;

    IENG_ENTRY_DBG(("APIStopAudioClip"));

#if HDI>=40
	hdistat = HDIStopSoundFileXt(SINGLE_DECODER_ID);
#else
	hdistat = HDIStopSoundFile();
#endif

    rc = SoundClipConvertHDItoAPIStatus(hdistat);
    IENG_DBG(("APIStopAudioClip -> hdistat = %ld, status = %d", hdistat, rc));
    IENG_EXIT_DBG(("APIStopAudioClip"));
    return ( rc );
}

/*
below defined API have been made obsolete. From now on, this
will not be used by any of iengine functions. Newly exposed Core API
APIPlayAudioData from apisienq.h needs to be used.
*/
STATUS APIPlayAudioClipEx( AUDIO_CLIP_TYPE type, UBYTE *data, ULONG size, BOOLEAN bLoop, ULONG qualifier )
{
	/* Currently ignoring bLoop */
    STATUS rc = ERROR;
    HDI_STATUS hdistat;
    AUDIO_TYPE hditype;

    IENG_ENTRY_DBG(("APIPlayAudioClipEx"));

    IENG_DBG(("APIPlayAudioClipEx -> type = %d", type));

    switch(type)
    {
    case AUDIO_CLIP_TYPE_INVALID:
        hditype = (AUDIO_TYPE)-1;
        break;
    case AUDIO_CLIP_TYPE_MPEG1_PES:
        hditype = MPEG1_PES;
        break;
    case AUDIO_CLIP_TYPE_MPEG2_PES:
        hditype = MPEG2_PES;
        break;
#if (defined(HDI) && (HDI>=42))
    case AUDIO_CLIP_TYPE_LPCM_PES:
        hditype = LPCM_PES;
        break;
    case AUDIO_CLIP_TYPE_PCM_RAW_48KHZ_STEREO_16BIT_SIMSBF:
        hditype = PCM_RAW_48KHZ_STEREO_16BIT_SIMSBF;
        break;
#endif
    default:
        /* AUDIO_CLIP_TYPE and AUDIO_TYPE currently have identical values.
           Assume this will continue for any future types (though adding
           explicit support here would be preferable to relying on the
           default). */
        hditype = (AUDIO_TYPE)type;
        break;
    }

    IENG_DBG(("APIPlayAudioClipEx -> hditype = %d", hditype));

	if (data == NULL)
	{
        IENG_ERROR_DBG(("APIPlayAudioClipEx -> Input data is NULL !"));
        IENG_EXIT_DBG(("APIPlayAudioClipEx"));
		return rc;
	}
#if HDI>=40
	hdistat = HDIPlaySoundFileXt( SINGLE_DECODER_ID, hditype, data, size, qualifier );
#else
	hdistat = HDIPlaySoundFile( hditype, data, size, qualifier );
#endif
    rc = SoundClipConvertHDItoAPIStatus(hdistat);

    IENG_DBG(("APIPlayAudioClipEx -> hdistat = %ld, status = %d", hdistat, rc));
    IENG_EXIT_DBG(("APIPlayAudioClipEx"));

    return ( rc );
}

STATUS APIPlayAudioClip( UBYTE *data, ULONG size, ULONG playCount, ULONG *qualifier )
{
	/* Currently ignoring playCount */
	AUDIO_DATA_FORMAT type = AUDIO_DATA_FORMAT_INVALID;
	STATUS status = OK;

    IENG_ENTRY_DBG(("APIPlayAudioClip"));

	if ( (size < 4) || (data == NULL) )
	{
		return ERROR;
	}

	if ( ( data[3] & 0x060 ) == 0x020 )
	{
		type = AUDIO_DATA_FORMAT_MPEG1_PES;
	}

	if ( ( data[3] & 0x060 ) == 0x040 )
	{
		type = AUDIO_DATA_FORMAT_MPEG2_PES;
	}

#if !defined(IENGINE_AUDIO_APIS)
	status = APIPlayAudioData(type, data, size, playCount, qualifier);
#else
	status = APIPlayAudioClipEx(type, data, size, playCount, (ULONG)qualifier);
#endif

    IENG_DBG(("APIPlayAudioClip -> type = %d, size = %ld, playcount = %ld, status = %d", type, size, playCount, status));
    IENG_EXIT_DBG(("APIPlayAudioClip"));
	return status;
}

/* ***************************************************************************

  URL Decode Tools

**************************************************************************** */

/**
 * Given a URL, decode the scheme identifier.
 *
 * @param szURL	Full URL string to parse
 *
 * @return URL_SCHEME_xxx value
 *
 */

STATUS APIGetURLSchemeType( UBYTE *szURL, URL_SCHEME_TYPE *scheme )
{
	UBYTE count;
	UBYTE s_lower_case_url[MAX_URL_SCHEME_LENGTH + 1];
	STATUS rc = OK;

    IENG_ENTRY_DBG(("APIGetURLSchemeType"));

	if ( (szURL == NULL) || (scheme == NULL) )
	{
        IENG_ERROR_DBG(("APIGetURLSchemeType -> Either szURL is NULL or scheme is NULL"));
		rc = ILLEGAL_PARAMETER;
	} else {
		*scheme = URL_SCHEME_UNKNOWN;	/* Default */

		if( szURL != (UBYTE *)NULL )
		{
			/* Get a lower case string with combination of strlen & tolower routines */
			for( count = 0; count < MAX_URL_SCHEME_LENGTH; count++ )
			{
				s_lower_case_url[count] = (UBYTE)tolower(szURL[count]);

				if( (szURL[count] == '\0') || (szURL[count] == (UBYTE)':') )
				{
        			count++;   /* CQ 165168 - moved count++ 3 lines higher */
					break;	  /* reached end of useful string */
				}
			}
			s_lower_case_url[count] = '\0';

			/* scan array of known types for match */
			for (count=0; count<NUM_KNOWN_URL_SCHEMES; count++)
			{
				if (!strncmp((char *)s_lower_case_url, (char *)f_SchemeLookupTable[count].scheme_string, strlen((char *)f_SchemeLookupTable[count].scheme_string)))
				{
					/* found it! */
					*scheme = f_SchemeLookupTable[count].scheme_type;
					break; /* out of the for loop */
				}
			}
		}
	}

    IENG_DBG(("APIGetURLSchemeType -> status = %d", rc));
    IENG_EXIT_DBG(("APIGetURLSchemeType"));

	return rc;
}


/**
 * Primitive Parser for URL strings.
 *
 * @param	url					Original source URL string.
 * @param	url_scheme_type		Pointer to storage for scheme_type. NULL to ignore.
 * @param	scheme				Pointer to storage string for scheme, NULL to ignore.
 * @param	scheme_len			Pointer to storage for length of scheme string. NULL to ignore.
 * @param	hostname			Pointer to storage string for hostname, NULL to ignore.
 * @param	hostname_len		Pointer to storage for length of hostname string. NULL to ignore.
 * @param	port				Pointer to storage string for port, NULL to ignore.
 * @param	port_len			Pointer to storage for length of port string. NULL to ignore.
 * @param	path				Pointer to storage string for path, NULL to ignore.
 * @param	path_len			Pointer to storage for length of path string. NULL to ignore.
 * @param	search				Pointer to storage string for search, NULL to ignore.
 * @param	search_len			Pointer to storage for length of search string. NULL to ignore.
 * @param	hash				Pointer to storage string for hash, NULL to ignore.
 * @param	hash_len			Pointer to storage for length of hash string. NULL to ignore.
 *
 * @return An application status code.
 *
 */
STATUS APIDecodeURL( UBYTE *url,
					 URL_SCHEME_TYPE *url_scheme_type, UBYTE *scheme, ULONG *scheme_len,
					 UBYTE *hostname, ULONG *hostname_len,
					 UBYTE *port, ULONG *port_len,
					 UBYTE *path, ULONG *path_len,
					 UBYTE *search, ULONG *search_len,
					 UBYTE *hash, ULONG *hash_len )
{
	STATUS	returncode = OK;
	UBYTE	*source = url;
	UBYTE	*ptr  = NULL;
	UBYTE	*ptr2 = NULL;
	ULONG	token_len;
	URL_SCHEME_TYPE ust = URL_SCHEME_UNKNOWN;

    IENG_ENTRY_DBG(("APIDecodeURL"));
    IENG_DBG(("APIDecodeURL->url address = 0x%x", url));
	/* Step#1: Parse URL Scheme Type */

	ptr = (UBYTE*)strchr( (char*)source, ':' );
	if ( ptr != NULL )
	{
		/* Parse scheme */

		ptr++;

		token_len = (ULONG)(ptr-source);

		if ( scheme_len )
		{
			*scheme_len = token_len;
		}

		if ( scheme )
		{
			strncpy( (char *)scheme, (char *)source, (int)token_len );
			scheme[token_len]='\0';
		}

		/* Get scheme type id */

		APIGetURLSchemeType( (UBYTE*)source, &ust );

		/* store scheme type id if requested */

		if ( url_scheme_type )
		{
			*url_scheme_type = ust;
		}

		source = ptr;
	} else {

		/* No scheme */

		if ( scheme_len )
		{
			*scheme_len = 0;
		}

		if ( scheme )
		{
			*scheme = '\0';
		}

	}

	/* Step #2: Parse Hostname */

	if ( hostname_len )			/* set defaults */
	{
		*hostname_len = 0;
	}

	if ( hostname )
	{
		*hostname = '\0';
	}

	if ( port_len )
	{
		*port_len = 0;
	}

	if ( port )
	{
		*port = '\0';
	}

	if ( ust == URL_SCHEME_FILE )
	{
		if ( source[0] == '/' && source[1] == '/' && source[2] == '/' )
		{
			source+=2;	/* skip two slashes */

			ptr = (UBYTE*)strchr((char*)source, ':' );
			if ( ptr != NULL )
			{
				ptr++;
				token_len = (ULONG)(ptr-source);

				if ( hostname_len )
				{
					*hostname_len = token_len;
				}

				if ( hostname )
				{
					strncpy( (char *)hostname, (char *)source, (int)token_len );
					hostname[token_len]='\0';
				}

				source = ptr;
			}
		}
	} else {
		if ( source[0] == '/' && source[1] == '/' )
		{
			source+=2; /* Skip two slashes */
			ptr  = (UBYTE*)strchr((char*)source, ':' );
			ptr2 = (UBYTE*)strchr((char*)source, '/' );

			if ( ( ptr > ptr2 ) || ( ptr == NULL ) )
			{
				ptr = ptr2;
				ptr2 = NULL;
			}

			/* Okay (source to ptr) is the hostname, (ptr to ptr2) is the port. */

			if ( ptr )
			{
				token_len = (ULONG)(ptr-source);

				if ( hostname_len )
				{
					*hostname_len = token_len;
				}

				if ( hostname )
				{
					strncpy( (char *)hostname, (char *)source, (int)token_len );
					hostname[ token_len ] = '\0';
				}

				source = ptr;

				if ( ptr2 )
				{
					token_len = (ULONG)(ptr2-source);

					if ( port_len )
					{
						*port_len = token_len;
					}

					if ( port )
					{
						strncpy( (char*)port, (char *)source, (int)token_len );
						port[token_len]='\0';
					}

					source = ptr2;
				}
			}
		}
	}

	/* Step #3: Parse Path */

	ptr  = (UBYTE*)strchr((char*)source, '?' );
	if ( ptr == NULL )
	{
		ptr  = (UBYTE*)strchr((char*)source, '#' );
		if ( ptr == NULL )
		{
			ptr = source + strlen( (char *)source );
		}
	}

	if ( ptr != NULL )
	{
		token_len = (ULONG)(ptr-source);

		if ( path_len )
		{
			*path_len = token_len;
		}

		if ( path )
		{
			strncpy( (char *)path, (char *)source, (int)token_len );
			path[token_len]='\0';
		}

		source = ptr;
	}

	/* Step #4: Hash */

	if ( source[0] == '#' )
	{
		token_len = strlen( (char *)source );

		if ( hash_len )
		{
			*hash_len = token_len;
		}

		if ( hash )
		{
			strcpy( (char*)hash, (char *)source );
		}

	}

	/* Step #5: Search */

	if ( source[0] == '?' )
	{
		token_len = strlen( (char *)source );

		if ( search_len )
		{
			*search_len = token_len;
		}

		if ( search )
		{
			strcpy( (char*)search, (char *)source );
		}
	}

	/* Complete */
    IENG_EXIT_DBG(("APIDecodeURL"));

	return returncode;
}

/*****************************************************************************
*
* Function Name : StringToLower
* Description   : Changes all characters in a given text string to lower case
*
* Arguments     : IN: szString - Pointer to string. This must never be set to
*                                NULL.
* Modifies      :
* Returns       :
*
*****************************************************************************/
static void StringToLower(UBYTE *szString)
{
    IENG_ENTRY_DBG(("StringToLower"));
	while (*szString)
	{
	    *szString = (UBYTE)tolower(*szString);
	    szString++;
	}
    IENG_EXIT_DBG(("StringToLower"));
}

/*****************************************************************************
*
* Function Name : ResolveFilename
* Description   : Resolves a given relative file path against an absolute base
*                 file path.
*
* Arguments     : IN:  szRelativeFile     - Pointer to the relative file path
*                                           string.
*                 IN:  szAbsoluteBaseFile - Pointer to the absolute base file
*                                           path string.
*                 OUT: szResolvedFile     - Pointer to buffer to store the
*                                           resolved file path. This is deemed
*                                           to have enough space for a maximum
*                                           URL.
* Modifies      :
* Returns       :
*
*****************************************************************************/
static void ResolveFilename(UBYTE *szRelativeFile, UBYTE *szAbsoluteBaseFile,
                            UBYTE *szResolvedFile)
{
    IENG_ENTRY_DBG(("ResolveFilename"));

    if ((szAbsoluteBaseFile != NULL) && (szRelativeFile != NULL))
    {
        if ((*szAbsoluteBaseFile != '\0') && (*szRelativeFile != '\0'))
        {
            /* Find last '/' in the absolute directory */
            UBYTE *ptr = &szAbsoluteBaseFile[strlen((char *)szAbsoluteBaseFile) - 1]; /* Point to the last character */

            while ((*ptr != '/') && (*ptr != '\\') && (ptr > szAbsoluteBaseFile))
            {
                ptr--;
            }

            strncpy((char *)szResolvedFile, (char *)szAbsoluteBaseFile, (size_t)(ptr - szAbsoluteBaseFile));
            szResolvedFile[ptr - szAbsoluteBaseFile] = '\0';

            /* Resolve '../' in path */
            while ((szRelativeFile[0] == '.') && (szRelativeFile[1] == '.') &&
                   ((szRelativeFile[2]=='/') || (szRelativeFile[2]=='\\')) &&
                   (*szResolvedFile != '\0'))
            {
                /* Go back a directory in the resolved filename */
                ptr = &szResolvedFile[strlen((char *)szResolvedFile) - 1]; /* point to the last character */

                while ((*ptr != '/') && (*ptr != '\\') && (ptr > szResolvedFile))
                {
                    ptr--;
                }
                *ptr = '\0';
                szRelativeFile += 3; /* skip over the "../" in the filename */
            }
            /* ignore './' in path */
            if ((szRelativeFile[0] == '.') &&
                ((szRelativeFile[1] == '/') || (szRelativeFile[1]=='\\')) &&
                (*szResolvedFile != '\0'))
            {
                szRelativeFile += 2; /* skip over the "./" in the filename */
            }
            strcat((char *)szResolvedFile, "/");
            strcat((char *)szResolvedFile, (char *)szRelativeFile);
        }
    }

    IENG_EXIT_DBG(("ResolveFilename"));
}

/*****************************************************************************
*
* Function Name : SplitURL
* Description   : Splits a given URL into its component parts. The URL must
*                 have the following  format:
*
*                 scheme:[//hostname[:port]]/pathname[[#hash] | [?search]]
*
*                 Memory will be allocated for all output strings. This memory
*                 must be freed by the caller.
*
*                 NOTE: THE LOGIC FOR THIS INTERFACE HAS BEEN COPIED FROM
*                 SplitURL() in W:\BROWSER\CODE\CONTOBJ.C
*
* Arguments     : All output arguments can be set to NULL if the corresponding
*                 information is not required.
*
*                 IN:  szFullUrl  - Pointer to the URL to split
*                 OUT: schemeType - Pointer to location for storing the scheme
*                                   type
*                 OUT: szScheme   - Pointer to location for storing a pointer
*                                   to the scheme string.
*                 OUT: szHostname - Pointer to location for storing a pointer
*                                   to the hostname string.
*                 OUT: szPort     - Pointer to location for storing a pointer
*                                   to the port string.
*                 OUT: szPathname - Pointer to location for storing a pointer
*                                   to the pathname string.
*                 OUT: szSearch   - Pointer to location for storing a pointer
*                                   to the search string.
*                 OUT: szHash     - Pointer to location for storing a pointer
*                                   to the hash string.
* Modifies      :
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
static STATUS SplitURL(const UBYTE *szFullUrl, URL_SCHEME_TYPE *schemeType,
                       UBYTE **szScheme, UBYTE **szHostname, UBYTE **szPort,
                       UBYTE **szPathname, UBYTE **szSearch, UBYTE **szHash)
{
    STATUS rc;

    ULONG schemeLen   = 0;
    ULONG hostnameLen = 0;
    ULONG portLen     = 0;
    ULONG pathLen     = 0;
    ULONG searchLen   = 0;
    ULONG hashLen     = 0;

    UBYTE *scheme   = NULL;
    UBYTE *hostname = NULL;
    UBYTE *port     = NULL;
    UBYTE *path     = NULL;
    UBYTE *search   = NULL;
    UBYTE *hash     = NULL;

    IENG_ENTRY_DBG(("SplitURL"));

    /* Parse pass one, get lengths of elements */
    rc = APIDecodeURL((UBYTE *)szFullUrl,
                      NULL,
                      NULL, &schemeLen,
                      NULL, &hostnameLen,
                      NULL, &portLen,
                      NULL, &pathLen,
                      NULL, &searchLen,
                      NULL, &hashLen);

    IENG_DBG(("SplitURL -> APIDecodeURL status = %d", rc));
    if (rc == OK)
    {
        /* Allocate storage required to store elements */

        if (szScheme != NULL)
        {
            if (schemeLen != 0)
            {
                scheme = IENG_MALLOC((size_t)(schemeLen + 1));
                *szScheme = scheme;
                if (scheme == NULL)
                {
                    rc = ERROR;
                }
            }
            else
            {
                *szScheme = NULL;
            }
        }

        if (szHostname && (rc == OK))
        {
            if (hostnameLen != 0)
            {
                hostname = IENG_MALLOC((size_t)(hostnameLen + 1));
                *szHostname = hostname;
                if (hostname == NULL)
                {
                    rc = ERROR;
                }
            }
            else
            {
                *szHostname = NULL;
            }
        }

        if (szPort && (rc == OK))
        {
            if (portLen != 0)
            {
                port = IENG_MALLOC((size_t)(portLen + 1));
                *szPort = port;
                if (port == NULL)
                {
                    rc = ERROR;
                }
            }
            else
            {
                *szPort = NULL;
            }
        }

        if (szPathname && (rc == OK))
        {
            if (pathLen != 0)
            {
                path = IENG_MALLOC((size_t)(pathLen + 1));
                *szPathname = path;
                if (path == NULL)
                {
                    rc = ERROR;
                }
            }
            else
            {
                *szPathname = NULL;
            }
        }

        if (szSearch && (rc == OK))
        {
            if (searchLen != 0)
            {
                search = IENG_MALLOC((size_t)(searchLen + 1));
                *szSearch = search;
                if (search == NULL)
                {
                    rc = ERROR;
                }
            }
            else
            {
                *szSearch = NULL;
            }
        }

        if (szHash && (rc == OK))
        {
            if (hashLen != 0)
            {
                hash = IENG_MALLOC((size_t)(hashLen + 1));
                *szHash = hash;
                if (hash == NULL)
                {
                    rc = ERROR;
                }
            }
            else
            {
                *szHash = NULL;
            }
        }

        /* Second pass on the parsing, read elements to memory store */

        if (rc == OK)
        {
            rc = APIDecodeURL((UBYTE*)szFullUrl,
                              schemeType,
                              scheme,   NULL,
                              hostname, NULL,
                              port,     NULL,
                              path,     NULL,
                              search,   NULL,
                              hash,     NULL);
        }

       IENG_DBG(("SplitURL -> APIDecodeURL status = %d",rc));

        /* On failure, free up anything that was allocated here... */
        if (rc != OK)
        {
            if (scheme != NULL)
            {
                IENG_FREE(scheme);
            }
            if (hostname != NULL)
            {
                IENG_FREE(hostname);
            }
            if (port != NULL)
            {
                IENG_FREE(port);
            }
            if (path != NULL)
            {
                IENG_FREE(path);
            }
            if (search != NULL)
            {
                IENG_FREE(search);
            }
            if (hash != NULL)
            {
                IENG_FREE(hash);
            }

            /* ... and clear any pointers to it, so there's no confusion
               about what the caller will need to free. */
            if (szScheme != NULL)
            {
                *szScheme = NULL;
            }
            if (szHostname != NULL)
            {
                *szHostname = NULL;
            }
            if (szPort != NULL)
            {
                *szPort = NULL;
            }
            if (szPathname != NULL)
            {
                *szPathname = NULL;
            }
            if (szSearch != NULL)
            {
                *szSearch = NULL;
            }
            if (szHash != NULL)
            {
                *szHash = NULL;
            }

            /* Just in case someone tries to look at this without checking
               for an error first */
            if (schemeType != NULL)
            {
                *schemeType = URL_SCHEME_UNKNOWN;
            }
        }
    }

    IENG_EXIT_DBG(("SplitURL"));

    return rc;
}

/*****************************************************************************
*
* Function Name : APIResolveURL
* Description   : Resolves a given URL relative to a base URL
*
* Arguments     : IN:  szUrl         - URL to resolve
*                 IN:  szBaseUrl     - Base URL
*                 OUT: szResolvedUrl - Pointer to a buffer for storing the
*                                      resolved URL. This must be large enough
*                                      to store MAX_URL_LEN number of
*                                      characters.
* Modifies      :
* Returns       : OK always
*
*****************************************************************************/
STATUS APIResolveURL(const UBYTE *szUrl, const UBYTE *szBaseUrl, UBYTE *szResolvedUrl)
{
    IENG_ENTRY_DBG(("APIResolveURL"));

    /* We must have a buffer to place the resolved URL */
    if (szResolvedUrl != NULL)
    {
        /* If no URL has been provided */
        if ((szUrl == NULL) || (*szUrl == '\0'))
        {
            /* Resolve the URL to # to prevent the HTML Engine from making
               an invalid content object request */
            szResolvedUrl[0] = '#';
            szResolvedUrl[1] = '\0';
        }
        /* Otherwise determine the scheme type of the URL */
        else
        {
            URL_SCHEME_TYPE schemeType;

            APIGetURLSchemeType((UBYTE *)szUrl, &schemeType);

            /* For TV, DVB or # URLS; or if no base URL has been provided */
            if ((schemeType == URL_SCHEME_TV) ||
#ifndef DIRECTV
                (schemeType == URL_SCHEME_DVB) ||
#endif /* DIRECTV */
                (schemeType == URL_SCHEME_FRAGMENT) ||
                (szBaseUrl == NULL) ||
                (*szBaseUrl == '\0'))
            {
                /* Set the resolved URL to be the URL provided */
                strcpy((char *)szResolvedUrl, (char *)szUrl);
            }
            /* Otherwise resolve the URL */
            else
            {
                UBYTE *szScheme1   = NULL;
                UBYTE *szHostname1 = NULL;
                UBYTE *szPort1     = NULL;
                UBYTE *szPathname1 = NULL;
                UBYTE *szScheme2   = NULL;
                UBYTE *szHostname2 = NULL;
                UBYTE *szPort2     = NULL;
                UBYTE *szPathname2 = NULL;
                UBYTE *szSearch2   = NULL;
                UBYTE *szHash2     = NULL;

                SplitURL(szBaseUrl, NULL, &szScheme1, &szHostname1, &szPort1, &szPathname1, NULL, NULL);
                SplitURL(szUrl, NULL, &szScheme2, &szHostname2, &szPort2, &szPathname2, &szSearch2, &szHash2);

                if (szScheme1 != NULL)
                {
                    StringToLower(szScheme1);
                }
                if (szScheme2 != NULL)
                {
                    StringToLower(szScheme2);
                }
                if (szHostname1 != NULL)
                {
                    StringToLower(szHostname1);
                }
                if (szHostname2 != NULL)
                {
                    StringToLower(szHostname2);
                }
#ifndef ALLOW_CASE_SENSITIVE_PATHNAMES
                if (szPathname1 != NULL)
                {
                    StringToLower(szPathname1);
                }
                if (szPathname2 != NULL)
                {
                    StringToLower(szPathname2);
                }
#endif
                /* CQ7791 WG : If the URL provided includes a scheme then it must be an absolute
                   address so dont modify it */
                if (szScheme2 != NULL)
                {
                    /* Use as is */
                    strcpy((char *)szResolvedUrl, (char *)szUrl);
                }
                /* Otherwise we need to resolve against the scheme and path for the base URL */
                else
                {
                    /* Handle the scheme */
                    strcpy((char *)szResolvedUrl, (szScheme1 != NULL) ? (char *)szScheme1 : "file:");

                    if ((szHostname2 != NULL) || (szHostname1 != NULL))
                    {
                        strcat((char *)szResolvedUrl, "//");
                    }

                    /* ...the host name */
                    if (szHostname2 != NULL)
                    {
                        strcat((char *)szResolvedUrl, (char *)szHostname2);
                    }
                    else if (szHostname1 != NULL)
                    {
                        strcat((char *)szResolvedUrl, (char *)szHostname1);
                    }

                    /* ...the port */
                    if (szPort2 != NULL)
                    {
                        strcat((char *)szResolvedUrl, (char *)szPort2);
                    }
                    else if (szPort1 != NULL)
                    {
                        strcat((char *)szResolvedUrl, (char *)szPort1);
                    }

                    /* ...the pathname */
                    if ((szPathname2 != NULL) && (*szPathname2=='/'))
                    {
                        strcat((char *)szResolvedUrl, (char *)szPathname2);
                    }
                    else if ((szPathname2 == NULL) && (szPathname1 != NULL))
                    {
                        strcat((char *)szResolvedUrl, (char *)szPathname1);
                    }
                    else
                    {
                        /* path in URL is relative (e.g. has ".." in it ) - resolve the directory */
                        UBYTE resolvedPath[MAX_URL_LENGTH + 1] = {'\0'};
                        ResolveFilename(szPathname2, szPathname1, resolvedPath);
                        strcat((char *)szResolvedUrl, (char *)resolvedPath);
                    }

                    /* ...the search/hash portion */
                    strcat((char *)szResolvedUrl, ((szSearch2 != NULL) ? (char *)szSearch2 : ((szHash2 != NULL) ? (char *)szHash2 : "")));
                }

                if (szScheme1 != NULL)
                {
                    IENG_FREE(szScheme1);
                    szScheme1 = NULL;
                }
                if (szHostname1 != NULL)
                {
                    IENG_FREE(szHostname1);
                    szHostname1 = NULL;
                }
                if (szPort1 != NULL)
                {
                    IENG_FREE(szPort1);
                    szPort1 = NULL;
                }
                if (szPathname1 != NULL)
                {
                    IENG_FREE(szPathname1);
                    szPathname1 = NULL;
                }
                if (szScheme2 != NULL)
                {
                    IENG_FREE(szScheme2);
                    szScheme2 = NULL;
                }
                if (szHostname2 != NULL)
                {
                    IENG_FREE(szHostname2);
                    szHostname2 = NULL;
                }
                if (szPort2 != NULL)
                {
                    IENG_FREE(szPort2);
                    szPort2 = NULL;
                }
                if (szPathname2 != NULL)
                {
                    IENG_FREE(szPathname2);
                    szPathname2 = NULL;
                }
                if (szSearch2 != NULL)
                {
                    IENG_FREE(szSearch2);
                    szSearch2 = NULL;
                }
                if (szHash2 != NULL)
                {
                    IENG_FREE(szHash2);
                    szHash2 = NULL;
                }
            }
        }
    }

    IENG_EXIT_DBG(("APIResolveURL"));
    return OK;
}


/* ***************************************************************************

  Cookies

  Description		   :  Currently only supports transient local cookies
						  with no attributes.

	The transient cookie file is a static block of ram.

	Each entry in the file encodes the URL-SCHEME, the Attribute Name and
	the Attribute Value.

	The file itself is automatically compacted/defragmented, and each time
	a cookie is written, any prior copy is removed, and the new cookie placed
	at the end of the file.

	This means that the "last" cookie, in the file at any given time, is the
	most recently used. Cookies which are not written on a regular basis will
	filter towards the start of the file.

	When adding a cookie, and there is not enough space in the file, the left-most
	(or FIRST) cookie is discarded, repeating until there is space. This implements
	a simple "least-recently-used" discard ability.

	Each entry consists of a header, followed immediately by the text fields for
	tag and value as non-zero terminated strings. (The length is dictated by the
	header. The entry is then padded to a multiple of 4 bytes.

**************************************************************************** */

/**
 * Initialise (empty and reset) the transient cookie file.
 */
static
void initialiseCookieFile( void )
{
	cookieFreeSpacePointer = 0;
    unicodeCookieFreeSpacePointer = 0;
}

/**
 * Walk the entries in the cookie file, and calculate the number of bytes
 * required to return a string of all cookies matching the given scheme.
 *
 * @param	scheme		URL Scheme to search against.
 *
 * @param	isSchemeTypeIgnored		To indicate if the schemetype has to be
 *                                  considered for comparison
 *
 * @return	Number of bytes required to generate a zero terminated string
 *			of all matching cookies in the form:
 *
 *					TAG=VALUE;TAG2=VALUE2;TAG3=VALUE3; etc.
 */
static
ULONG getSizeOfAllCookiesFor( URL_SCHEME_TYPE scheme, BOOLEAN isSchemeTypeIgnored, BOOLEAN unicode )
{
    ULONG rc = 1; /* initially 1 for the '\0' */

    ULONG ptr = 0;
    ULONG CookiePtr = cookieFreeSpacePointer;

    if(unicode == TRUE)
    {
    	rc = 2; /* initial value is 2 for the '\0' to unicode */
        CookiePtr = unicodeCookieFreeSpacePointer;
    }

    IENG_ENTRY_DBG(("getSizeOfAllCookiesFor"));

    while ( ptr < CookiePtr )
    {
        CookieEntry *cookie = NULL;
        ULONG size = 0;
        if(unicode == FALSE)
        {
            cookie = (CookieEntry *)&cookieFile[ptr];
        }
        else
        {
            cookie = (CookieEntry *)&unicodeCookieFile[ptr];
        }
        size = ALIGN( ( (ULONG)cookie->tagLen + (ULONG)cookie->valLen + SIZEOF(CookieEntry) ) );

        /* If the request is from an Java application, we can ignore the scheme type for comparison*/
        if( ( ( isSchemeTypeIgnored == FALSE ) && ( cookie->scheme == scheme ) ) ||
            ( isSchemeTypeIgnored == TRUE ) )
        {
            if(unicode == FALSE)
            {
                rc+=( (ULONG)cookie->tagLen + (ULONG)cookie->valLen + 3 );/* the '3' is the '=' and the '; '  */
            }
            else
            {
                rc+=( (ULONG)cookie->tagLen + (ULONG)cookie->valLen + 6 );/* the '6' is the '=' and the '; '  for unicode*/
            }
        }

        ptr+=size;
    }

    IENG_EXIT_DBG(("getSizeOfAllCookiesFor"));

    return rc;
}

/**
 * Generate a zero terminated string in the form TAG=VALUE;TAG2=VALUE2;TAG3=VALUE3;
 * for all cookies which match the given scheme.
 *
 * @param	scheme		URL Scheme to search against.
 *
 * @param	isSchemeTypeIgnored		To indicate if the schemetype has to be
 *                                  considered for comparison
 *
 * @param	buffer		The output buffer. The buffer is known to of been allocated
 *						and of sufficient size as returned by getSizeOfAllCookiesFor().
 */
static
void readCookiesFor( URL_SCHEME_TYPE scheme, UBYTE *buffer, BOOLEAN isSchemeTypeIgnored, BOOLEAN unicode )
{
    ULONG ptr = 0;
    ULONG CookiePtr = 0;

    IENG_ENTRY_DBG(("readCookiesFor"));

    if(unicode == FALSE)
    {
        CookiePtr = cookieFreeSpacePointer;
    }
    else
    {
        CookiePtr = unicodeCookieFreeSpacePointer;
    }

    while ( ptr < CookiePtr )
    {
        CookieEntry *cookie = NULL;
        ULONG size = 0;
        UBYTE *p = NULL;
        if(unicode == FALSE)
        {
            cookie = (CookieEntry *)&cookieFile[ptr];
            p = &cookieFile[ ptr + SIZEOF(CookieEntry) ];
        }
        else
        {
            cookie = (CookieEntry *)&unicodeCookieFile[ptr];
            p = &unicodeCookieFile[ ptr + SIZEOF(CookieEntry) ];
        }

        size = ALIGN( ((ULONG)cookie->tagLen + (ULONG)cookie->valLen + SIZEOF(CookieEntry) ) );

        /* If the request is from an Java application, we can ignore the scheme type for comparison*/
        if ( ( ( isSchemeTypeIgnored == FALSE ) && ( cookie->scheme == scheme ) ) ||
             ( isSchemeTypeIgnored == TRUE )
            )
        {
            memcpy( buffer, p, cookie->tagLen );
            buffer+=cookie->tagLen;
            p+=cookie->tagLen;
            if(unicode == TRUE)
            {
                *buffer++ = '\0';/*code page for '='*/
            }
            *buffer++ = '=';
            memcpy( buffer, p, cookie->valLen );
            buffer+=cookie->valLen;
            if(unicode == TRUE)
            {
                *buffer++ = '\0';/*code page for ';'*/
            }
            *buffer++ = ';';
            if(unicode == TRUE)
            {
                *buffer++ = '\0';/*code page for ' '*/
            }
            *buffer++ = ' ';
        }
        ptr+=size;
    }
    *buffer = '\0';
    if(unicode == TRUE)
    {
        buffer++;
        *buffer = '\0';/*extra null termination for unicode*/
    }
    IENG_EXIT_DBG(("readCookiesFor"));
}

/**
 * Remove a cookie (if present) from the file. The cookie file is kept unfragmented
 * when a cookie is removed.
 *
 * @param	tag				Pointer to string data (non-zero terminated) for the
 *							cookie name.
 *
 * @param	tagLen			Number of characters in above string.
 *
 * @param	urlSchemeType	URL scheme for cookie to delete.
 *
 */
static
URL_SCHEME_TYPE killCookie( UBYTE *tag, USHORT tagLen, URL_SCHEME_TYPE urlSchemeType, BOOLEAN unicode, BOOLEAN ignoreSchemaType )
{
    ULONG ptr = 0;
    ULONG cookiePtr = 0;
    URL_SCHEME_TYPE oldSchemaType = URL_SCHEME_UNKNOWN;

    if(unicode == FALSE)
    {
        cookiePtr = cookieFreeSpacePointer;
    }
    else
    {
        cookiePtr = unicodeCookieFreeSpacePointer;
    }

    IENG_ENTRY_DBG(("killCookie"));

    while ( ptr < cookiePtr )
    {
        CookieEntry *cookie = NULL;
        UBYTE *pTag = NULL;
        ULONG size = 0;
        BOOLEAN found = FALSE;
        if(unicode == FALSE)
        {
            cookie = (CookieEntry *)&cookieFile[ptr];
            pTag = &cookieFile[ ptr + SIZEOF(CookieEntry) ];
        }
        else
        {
            cookie = (CookieEntry *)&unicodeCookieFile[ptr];
            pTag = &unicodeCookieFile[ ptr + SIZEOF(CookieEntry) ];
        }
        size = ALIGN( ((ULONG)cookie->tagLen + (ULONG)cookie->valLen + SIZEOF(CookieEntry)) );


        if ( (ignoreSchemaType) || (cookie->scheme == urlSchemeType) )
        {
            if ( cookie->tagLen == tagLen )
            {
                if ( memcmp( pTag, tag, tagLen ) == 0 )
                {
                    oldSchemaType = cookie->scheme;
                    found = TRUE;
                }
            }
        }

        if ( found == TRUE )
        {
            if(unicode == FALSE)
            {
                memmove( &cookieFile[ptr], &cookieFile[ptr+size], MAX_COOKIE_FILE_SIZE - (int)( ptr+size ) ); /*CQ 625751*/
                cookieFreeSpacePointer-=size;
            }
            else
            {
                memmove( &unicodeCookieFile[ptr], &unicodeCookieFile[ptr+size], MAX_UNICODE_COOKIE_FILE_SIZE - (int)( ptr+size ) ); /*CQ 625751*/
                unicodeCookieFreeSpacePointer-=size;
            }
            cookiePtr -= size;
            if ( !ignoreSchemaType )/*There could be more than one cookie with same tag name - donot break yet*/
            {
                break;	/* get out! Cookie is dead! */
            }
        }

        ptr+=size;
    }

    return oldSchemaType;

    IENG_EXIT_DBG(("killCookie"));
}

/**
 * This routine removes the "first" or least-recently-written cookie.
 *
 */
static
void killFirstCookie( unicode )
{
    IENG_ENTRY_DBG(("killFirstCookie"));
    if(unicode == FALSE)
    {
        if ( cookieFreeSpacePointer > 0 )
        {
            CookieEntry *cookie = (CookieEntry *)cookieFile;
            ULONG size = ALIGN( ((ULONG)cookie->tagLen + (ULONG)cookie->valLen + SIZEOF(CookieEntry) ) );
            memmove( cookieFile, &cookieFile[size], (int)(MAX_COOKIE_FILE_SIZE - size) );/*CQ 625751*/
            cookieFreeSpacePointer-=size;
        }
    }
    else
    {
        if ( unicodeCookieFreeSpacePointer > 0 )
        {
            CookieEntry *cookie = (CookieEntry *)unicodeCookieFile;
            ULONG size = ALIGN( ((ULONG)cookie->tagLen + (ULONG)cookie->valLen + SIZEOF(CookieEntry) ) );
            memmove( unicodeCookieFile, &unicodeCookieFile[size], (int)(MAX_UNICODE_COOKIE_FILE_SIZE - size) );/*CQ 625751*/
            cookieFreeSpacePointer-=size;
        }
    }

    IENG_EXIT_DBG(("killFirstCookie"));
}

/**
 * Try and make "size" bytes of free space in the cookie file by removing the "oldest"
 * entries.
 *
 * @param	size		Number of bytes of space needed from the cookie file.
 *
 * @return	OK if enough space has been found, otherwise ERROR.
 */
static
STATUS makeSpaceInCookieFile( ULONG size, BOOLEAN unicode )
{
    STATUS rc = ERROR;

    IENG_ENTRY_DBG(("makeSpaceInCookieFile"));

    if(unicode == FALSE)
    {
        while ( (cookieFreeSpacePointer != 0) && ( ( MAX_COOKIE_FILE_SIZE-cookieFreeSpacePointer) < size ) )
        {
            killFirstCookie(unicode);
        }
    }
    else
    {
        while ( (unicodeCookieFreeSpacePointer != 0) && ( ( MAX_UNICODE_COOKIE_FILE_SIZE-unicodeCookieFreeSpacePointer) < size ) )
        {
            killFirstCookie(unicode);
        }
    }

    if(unicode == FALSE)
    {
        if ( ( MAX_COOKIE_FILE_SIZE - cookieFreeSpacePointer ) >= size )
        {
            rc = OK;
        }
    }
    else
    {
        if ( ( MAX_UNICODE_COOKIE_FILE_SIZE - unicodeCookieFreeSpacePointer ) >= size )
        {
            rc = OK;
        }
    }

    IENG_DBG(("makeSpaceInCookieFile -> status = %d", rc));
    IENG_EXIT_DBG(("makeSpaceInCookieFile"));

    return rc;
}

/**
 * Add a new cookie entry to the end of the cookie file.
 *
 * The caller of this routine will of ensured that enough space exists by a successfull call
 * to makeSpaceInCookieFile().
 *
 * @param	tag				Pointer to string data (non-zero terminated) for the
 *							cookie name.
 *
 * @param	tagLen			Number of characters in above string.
 *
 * @param	val				Optional pointer to string data (non-zero terminated) for the
 *							cookie value.
 *
 * @param	valLen			Number of characters in above string.
 *
 * @param	urlSchemeType	URL scheme for cookie to delete.
 *
 * @return	OK
 *
 */
static
STATUS addCookie( UBYTE *tag, USHORT tagLen, UBYTE *val, USHORT valLen, URL_SCHEME_TYPE urlSchemeType, BOOLEAN unicode )
{
    UBYTE	*dest = NULL;
    CookieEntry *cookie = NULL;

    if(unicode == FALSE)
    {
        cookie = (CookieEntry *)&cookieFile[cookieFreeSpacePointer];
        dest = &cookieFile[cookieFreeSpacePointer + SIZEOF(CookieEntry)];
    }
    else
    {
        cookie = (CookieEntry *)&unicodeCookieFile[unicodeCookieFreeSpacePointer];
        dest = &unicodeCookieFile[unicodeCookieFreeSpacePointer + SIZEOF(CookieEntry)];
    }

    IENG_ENTRY_DBG(("addCookie"));

    cookie->scheme = urlSchemeType;
    cookie->tagLen = tagLen;
    cookie->valLen = valLen;

    memcpy( dest, tag, tagLen );
    dest+=tagLen;
    memcpy( dest, val, valLen );
    dest+=tagLen;

    if(unicode == FALSE)
    {
        cookieFreeSpacePointer+=ALIGN( (SIZEOF(CookieEntry)+tagLen+valLen) );
    }
    else
    {
        unicodeCookieFreeSpacePointer+=ALIGN( (SIZEOF(CookieEntry)+tagLen+valLen) );
    }

    IENG_EXIT_DBG(("addCookie"));

    return OK;
}

/**
 * Add a new cookie entry as most-recently accessed.
 *
 * If the cookie would not fit in an entirely empty cookie file, the call fails.
 * Otherwise, it will remove any existing copy of the cookie, make enough space
 * to store the new version (removing older cookies as required), then write
 * the new cookie in place.
 *
 * @param	tag				Pointer to string data (non-zero terminated) for the
 *							cookie name.
 *
 * @param	tagLen			Number of characters in above string.
 *
 * @param	val				Optional pointer to string data (non-zero terminated) for the
 *							cookie value.
 *
 * @param	valLen			Number of characters in above string.
 *
 * @param	urlSchemeType	URL scheme for cookie to delete.
 *
 * @return	OK on success, or ERROR. Attempting to write a single cookie which would be
 *			larger than the entire cookie file, will return ERROR without modifying or
 *			removing any existing cookies.
 *
 */
static
STATUS addTransientCookie( UBYTE *tag, USHORT tagLen, UBYTE *val, USHORT valLen, URL_SCHEME_TYPE urlSchemeType, BOOLEAN unicode, BOOLEAN ignoreSchemaType )
{
    STATUS rc = ERROR;
    ULONG max_size = 0;
    URL_SCHEME_TYPE schemaType = URL_SCHEME_UNKNOWN;


    IENG_ENTRY_DBG(("addTransientCookie"));
    if(unicode == FALSE)
    {
        max_size = MAX_COOKIE_FILE_SIZE;
    }
    else
    {
        max_size = MAX_UNICODE_COOKIE_FILE_SIZE;
    }

    if ( (SIZEOF(CookieEntry) + tagLen + valLen) <= max_size )
    {
        schemaType = killCookie( tag, tagLen, urlSchemeType, unicode, ignoreSchemaType );
        if( (ignoreSchemaType == TRUE) && (schemaType != URL_SCHEME_UNKNOWN) )
        {
            urlSchemeType = schemaType;
        }

        rc = makeSpaceInCookieFile( ALIGN(((ULONG)tagLen + (ULONG)valLen + SIZEOF(CookieEntry))), unicode );
        if ( rc == OK)
        {
            rc = addCookie( tag, tagLen, val, valLen, urlSchemeType, unicode );
        }
    }

    IENG_EXIT_DBG(("addTransientCookie"));

    return rc;
}

/* ***************************************************************************

  T H E   C O O K I E   A P I

*************************************************************************** */

/**
 * Initialise the cookie API and clear the transient cookie file.
 */
void APIInitCookies(void)
{
    initialiseCookieFile();
}

/**
 * Reset the transient cookie file to "empty".
 */
void APIClearCookies(void)
{
    initialiseCookieFile();
}

/**
 * Create/Modify a cookie.
 *
 * @param	szURL		URL to bind cookie to. Local cookies are only referenced
 *						by their scheme-type rather than full URL.
 *
 * @param	szValue		Cookie to write in the form TAG=VALUE.
 *						The value text should not contain a semi-colon, character.
 *
 * @param	lifespan	Cookie lifespan indicator. Currently only transient cookies
 *						are supported ( COOKIE_LIFESPAN_TRANSIENT ).
 *
 * @return	OK/ERROR.
 */
STATUS APISetCookie(UBYTE *szURL, UBYTE *szValue, COOKIE_LIFESPAN_TYPE lifespan, BOOLEAN unicode, BOOLEAN ignoreSchemaType )
{
    STATUS rc = ERROR;

    IENG_ENTRY_DBG(("APISetCookie"));

    if ( szURL != NULL )
    {
        if ( szValue != NULL )
        {
            if ( lifespan == COOKIE_LIFESPAN_TRANSIENT )
            {
                URL_SCHEME_TYPE schemeType;

                rc = APIDecodeURL(	szURL, &schemeType,
                                    NULL, NULL, /* don't need scheme text */
                                    NULL, NULL, /* don't need hostname */
                                    NULL, NULL, /* don't need port */
                                    NULL, NULL, /* don't need path */
                                    NULL, NULL, /* don't need search */
                                    NULL, NULL ); /* don't need hash */

                IENG_DBG(("APISetCookie -> APIDecodeURL status = %d", rc));

                if ( rc == OK)
                {
                    IENG_DBG(("APISetCookie -> schemeType = %d", schemeType));

                    switch(schemeType)
                    {
                    case URL_SCHEME_FILE:
                    case URL_SCHEME_DSMCC:
                    case URL_SCHEME_HTTP:
                    case URL_SCHEME_HTTPS:
                        break;
                    case URL_SCHEME_FRAGMENT:
                    case URL_SCHEME_TV:
                    case URL_SCHEME_MAILTO:
#ifndef DIRECTV
                    case URL_SCHEME_DVB:
#else /*DIRECTV*/
                    case URL_SCHEME_EID:

                    case URL_SCHEME_BFDP:        /* unsupported; treat */
                    case URL_SCHEME_UDPSTREAM:   /* as unknown         */
#endif /*DIRECTV*/
                    case URL_SCHEME_UNKNOWN:
                    default:
                        rc = ERROR;
                        break;
                    }

                    if ( rc == OK )
                    {
                        UBYTE	*tag = NULL;
                        UBYTE	*val = NULL;
                        USHORT tagLen = 0;
                        USHORT valLen = 0;

                        if(unicode == FALSE) /*skipping leading spaces not required in case of unicode*/
                        /* skip leading space */
                        {
                            while ( ( szValue[0] == ' ' ) || ( szValue[0] == '\t' ) )
                            {
                                szValue++;
                            }
                        }

                        /* parse TAG (anything up to '=' ';' '\0' or whitespace) */
                        tag = szValue;
                        tagLen = 0;

                        if(unicode == TRUE)
                        {

                            while(!((szValue[0] == '\0') && (( szValue[1] == ';' ) ||
                                        ( szValue[1] == '=' ) ||
                                        ( szValue[1] == '\0' ) ||
                                        ( szValue[1] == '\t' ) ||
                                        ( szValue[1] == '\r' ) ||
                                        ( szValue[1] == '\n' ))
                                        ))
                            {
                                szValue++;
                                szValue++;
                                tagLen++;
                                tagLen++;
                            }
                            szValue++;
                        }
                        else
                        {
                            while ( ( szValue[0] != '=' ) &&
                                ( szValue[0] != ';' ) &&
                                ( szValue[0] != '\0' ) &&
                                ( szValue[0] != '\t' ) &&
                                ( szValue[0] != '\r' ) &&
                                ( szValue[0] != '\n' ) )
                            {
                                szValue++;
                                tagLen++;
                            }
                        }

                        /* Skip leading space */
                        while ( ( szValue[0] == ' ' ) || ( szValue[0] == '\t' ) )
                        {
                            szValue++;
                            if(unicode == TRUE)
                            {
                                szValue++;
                            }
                        }

                        /* Parse value ( if any ) */
                        val = szValue;
                        valLen = 0;


                        if ( szValue[0] == '=' )
                        {
                            szValue++;
                            if(unicode == TRUE)
                            {
                                szValue++;
                            }

                            /* Skip leading space */
                            while ( ( szValue[0] == ' ' ) || ( szValue[0] == '\t' ) )
                            {
                                szValue++;
                                if(unicode == TRUE)
                                {
                                    szValue++;
                                }
                            }
                            if(unicode == FALSE)
                            {
                                val = szValue;
                            }
                            else
                            {
                                szValue--;/*explain this logic*/
                                val = szValue;
                                szValue++;
                            }
                            valLen = 0;

                            /* tag is anything up to end of string or ';' */
							if(unicode == TRUE)
							{
								szValue--;
								while(!((szValue[0] == '\0') &&	(( szValue[1] == ';' ) ||
															( szValue[1] == '\0' ))
														))
								{
									szValue++;
									szValue++;
									valLen++;
									valLen++;
								}

							}
							else
							{
								while ( ( szValue[0] != '\0' ) && ( szValue[0] != ';' ) )
								{
									szValue++;
									valLen++;
								}
							}
						}

						if ( valLen == 0 )
						{
							val = NULL;
						}

						/* Parsing complete */

						if ( tagLen > 0 )		/* If we have a cookie */
						{
                            IENG_DBG(("APISetCookie -> calling addTransientCookie with tag = 0x%x, tagLen = %d", tag, tagLen));
							rc = addTransientCookie( tag, tagLen, val, valLen, schemeType, unicode, ignoreSchemaType );
						}
					}
				}
			}
		}
	}

    IENG_DBG(("APISetCookie -> status = %d", rc));
    IENG_EXIT_DBG(("APISetCookie"));

	return rc;
}

/**
 * Allocate and return a zero terminated string which lists all the cookies stored for the
 * given URL.
 *
 * @param	szURL		URL to read cookies for. Currently only the scheme is relevant.
 *
 * @param	szValue		Pointer to UBYTE* return result which will hold a zero-terminated
 *						cookie list in the form:
 *
 *						TAG=VALUE;TAG2=VALUE2;TAG3=VALUE3; etc.
 * @param	schemeTypeIgnored		Used to indicate if the schemtype is to be
 *                                  ignored while reading the cookie
 *
 *
 * @return	OK/ERROR
 */
STATUS APIGetAllCookies(UBYTE *szURL, UBYTE **szValue, BOOLEAN isSchemeTypeIgnored, BOOLEAN unicode)
{
	STATUS rc = ERROR;

    IENG_ENTRY_DBG(("APIGetAllCookies"));

	if ( (szURL != NULL) && (szValue!=NULL) )
	{
		URL_SCHEME_TYPE schemeType;

		rc = APIDecodeURL(	szURL, &schemeType,
							NULL, NULL,						/* don't need scheme text */
							NULL, NULL,						/* don't need hostname */
							NULL, NULL,						/* don't need port */
							NULL, NULL,						/* don't need path */
							NULL, NULL,						/* don't need search */
							NULL, NULL );					/* don't need hash */
        IENG_DBG(("APIGetAllCookies -> URL = 0x%x, schemeType = %d", szURL, schemeType));

		if ( rc == OK)
		{
			switch(schemeType)
			{
			case URL_SCHEME_FILE:
			case URL_SCHEME_DSMCC:
			case URL_SCHEME_HTTP:
			case URL_SCHEME_HTTPS:
				break;
			case URL_SCHEME_FRAGMENT:
			case URL_SCHEME_TV:
			case URL_SCHEME_MAILTO:
#ifndef DIRECTV
			case URL_SCHEME_DVB:
#else /*DIRECTV*/
            case URL_SCHEME_EID:

            case URL_SCHEME_BFDP:        /* unsupported; treat */
            case URL_SCHEME_UDPSTREAM:   /* as unknown         */
#endif /*DIRECTV*/
			case URL_SCHEME_UNKNOWN:
			default:
				rc = ERROR;
				break;
			}


			if ( rc == OK )
			{
				ULONG size = getSizeOfAllCookiesFor( schemeType, isSchemeTypeIgnored , unicode);
				IENG_DBG(("APIGetAllCookies -> called getSizeOfAllCookiesFor - schemeType = %d, isSchemeTypeIgnored = %s", schemeType, (isSchemeTypeIgnored ? "TRUE" : "FALSE")));
				*szValue = IENG_MALLOC( (size_t)size );
				if ( *szValue != NULL )
				{
                    IENG_DBG(("APIGetAllCookies -> calling readCookiesFor - schemeType = %d, isSchemeTypeIgnored = %s", schemeType, (isSchemeTypeIgnored ? "TRUE" : "FALSE")));
					readCookiesFor( schemeType, *szValue, isSchemeTypeIgnored, unicode  );
				} else {
					rc = ERROR;
				}
			}
		}
	}

    IENG_DBG(("APIGetAllCookies -> status = %d", rc));
    IENG_EXIT_DBG(("APIGetAllCookies"));

	return rc;
}

/**
 * Release any string returned above the API.
 *
 * @param	cookie_allocated_string		String pointer as returned by APIGetAllCookies().
 *
 */
void APIReleaseCookieString( UBYTE *cookie_allocated_string )
{
    IENG_ENTRY_DBG(("APIReleaseCookieString"));

	if ( cookie_allocated_string != NULL )
	{
        IENG_ENTRY_DBG(("APIReleaseCookieString -> Freeing the cookie string"));
		IENG_FREE( cookie_allocated_string );
	}

    IENG_EXIT_DBG(("APIReleaseCookieString"));
}

/**
 * Constructs the user agent param to be configured by Engine to the CORE.
 *
 * @param   engine_type enum value to decide which engine has called it.
 *
 * @param   dest        address of user agent buffer.
 * @param   version_str corresponding engine version.
 * @param   product Product Name.
 * @param   comments Comments to be added in future for any Engine.
 *
 * @returns OK/ERROR
 */
STATUS APICreateUserAgentString( UBYTE *dest, const UBYTE *product, const UBYTE *version_str, UBYTE **comments, USHORT number_of_comments )
{
    STATUS rc = ERROR;
    USHORT i = 0;

    IENG_ENTRY_DBG(("APICreateUserAgentString"));

    IENG_DBG(("APICreateUserAgentString -> dest = 0x%x, Number of comments = %d", dest, number_of_comments));

    if(dest != NULL)
    {
        rc = APISprintf(0, dest, product);
        if(rc == OK)
        {
            if(version_str != NULL)
            {
                rc = APIStrCat (dest, (const UBYTE*)"/");
                if(rc == OK)
                {
                    rc = APIStrCat (dest, version_str);
                }
            }
            if(rc == OK)
            {
                if(number_of_comments > 0)
                {
                    rc = APIStrCat(dest, (const UBYTE*)" (");
                    while(i < number_of_comments)
                    {
                        if(rc == OK)
                        {
                            rc = APIStrCat(dest, (const UBYTE*)comments[i]);
                            if((rc == OK) && (i < number_of_comments -1))
                            {
                                rc = APIStrCat(dest, (const UBYTE*)" ;");
                            }
                        }
                        i++;
                    }
                    rc = APIStrCat(dest, (const UBYTE*)")");
                }
            }
        }

    }

    IENG_EXIT_DBG(("APICreateUserAgentString"));

    return rc;
}

#ifdef RETURN_PATH_SUPPORTED
/**
 * Sets the PSTN return path status.
 *
 * @param   PSTNConnectionStatus boolean value indicating return path connection status.
 *
 * @returns void
 */
void APISetPSTNConnectionStatus(BOOLEAN PSTNConnectionStatus)
{
	pstnReturnPathConnectionStatus = PSTNConnectionStatus;
}

/**
 * Gets the PSTN return path status.
 *
 * @param   void.
 *
 * @returns boolean value indicating pstn return path connection status.
 */
BOOLEAN APIGetPSTNConnectionStatus( void )
{
	return pstnReturnPathConnectionStatus;
}


/**
 * Gets the PSTN Request status.
 *
 * @param   void.
 *
 * @returns boolean value indicating pstn return path request status.
 */


BOOLEAN APIGetPSTNRequestStatus( void )
{
	return f_isPSTNconnecting;
}

/**
 * Sets the PSTN return path request status.
 *
 * @param   boolean value indicating return path request status.
 *
 * @returns void
 */

void APISetPSTNRequestStatus( BOOLEAN status )
{
	f_isPSTNconnecting = status;
}
#endif /* RETURN_PATH_SUPPORTED */

/*************************************Offline Msg API START********************************/

/* Initialize the mesage list */
static STATUS APIInitializeMessageList( void )
{
   STATUS rc = ERR_MSG_LIST_INITIALIZATION_FAILURE;
   USHORT i  = 0;
   IENG_ENTRY_DBG(("InitializeMessageList"));

    if(messagelist == NULL)
    {
        messagelist = (MSGLIST*)APIMalloc(sizeof(MSGLIST));
        if(messagelist != NULL)
        {
            memset (messagelist, 0, sizeof(MSGLIST));
            for(i=0; i<MAX_NUMBER_OFFLINE_MESSAGES; i++)
            {
                messagelist->id_avail[i] = TRUE;
            }
            rc = OK;
        }
        else
        {
            rc = ERR_MEMORY_ALLOCATION_FAILURE;
            IENG_DBG(("InitializeMessageList -> Memory allocation failed for message list!!! Trying to allocate [%d] bytes", sizeof(MSGLIST)));
        }
    }
    else
    {
       rc = OK;
       IENG_DBG(("InitializeMessageList -> Message list already initialized!!!!!"));
    }

   IENG_EXIT_DBG(("InitializeMessageList"));
   return rc;
}


static STATUS LockDataTag(MEMORY_TAG tag,UBYTE** data)
{
    STATUS rc = ERR_MEMORY_OPERATION_FAILURE;
    IENG_ENTRY_DBG(("LockDataTag"));

    rc = APIMemoryLock(tag,  (void**)data);
    if (rc != OK)
    {
        APIMemoryRelease(tag);
        IENG_ERROR_DBG(("LockDataTag->couldnt lock tag"));
    }

   IENG_EXIT_DBG(("LockDataTag"));
   return rc;

}

static STATUS UnlockDataTag(MEMORY_TAG tag)
{
   STATUS rc = ERR_MEMORY_OPERATION_FAILURE;
   IENG_ENTRY_DBG(("UnlockDataTag"));

    rc = APIMemoryUnlock(tag);
    if (rc != OK)
    {
        APIMemoryRelease(tag);
        IENG_ERROR_DBG(("UnlockDataTag->couldnt unlock tag"));
    }

   IENG_EXIT_DBG(("UnlockDataTag"));
   return rc;
}

/* To return a unique messageID for the newly created message. */
static STATUS GenerateMsgID(USHORT* msg_id)
{
    USHORT i = 0;
    STATUS rc = ERR_LIST_FULL;
    IENG_ENTRY_DBG(("GenerateMsgID"));

    for(i=0;i<MAX_NUMBER_OFFLINE_MESSAGES;i++)
    {
        if(messagelist->id_avail[i] == TRUE)
        {
            *msg_id = i;
            messagelist->id_avail[i] = FALSE;
            rc = OK;
            break;
        }
    }

    IENG_EXIT_DBG(("GenerateMsgID"));
    return rc;
}

/*****************************************************************************
*
* Function Name : APIDeleteOfflineMessage
* Description   : Deletes the offline Message
* Arguments     : IN:  msg_id     - the message_id of offline message
* Modifies      :
* Returns       : OK if successful or appropriate ERROR code
*****************************************************************************/
STATUS APIDeleteOfflineMessage(USHORT msg_id)
{
    STATUS rc = ERR_INVALID_MSG_ID;
    OFFLINE_MESSAGE_HEADER* header = NULL;
    MsgNode* temp_node = messagelist->head;
    MsgNode* temp_node_previous = NULL;
    MsgNode* deletable_node = NULL;
    IENG_ENTRY_DBG(("APIDeleteOfflineMessage"));

    if(temp_node != NULL)
    {
        if(msg_id < MAX_NUMBER_OFFLINE_MESSAGES)
        {
            while(temp_node != NULL)
            {
                if((temp_node->offline_message).msg_id == msg_id)
                {
                    if(temp_node_previous != NULL)	/* if node to be deleted is not first node */
                    {
                        /* checking if node to be deleted is last node */
                        if(temp_node->next == NULL)
                        {
                            temp_node_previous->next = NULL;
                            messagelist->tail = temp_node_previous;
                        }
                        else
                        {
                            temp_node_previous->next = temp_node->next;
                        }
                    }
                    else    /* if node to be deleted is  first node */
                    {
                        /* checking if there is only a single node in list */
                        if(temp_node->next == NULL)
                        {
                            messagelist->head = NULL;
                            messagelist->tail    = NULL;
                        }
                        else
                        {
                            messagelist->head = temp_node->next;
                        }
                    }
                    deletable_node = temp_node;
                    deletable_node->next = NULL;
                    if (APIMemoryLock((deletable_node->offline_message).header_Tag, (void**)&header)==OK)
                    {
                        if(header->sender_app_name_Tag != NULL)
                            APIMemoryRelease(&(header->sender_app_name_Tag));
                        if(header->receiver_app_name_Tag != NULL)
                            APIMemoryRelease(&(header->receiver_app_name_Tag));
                        if(header->msg_name_Tag != NULL)
                            APIMemoryRelease(&(header->msg_name_Tag));
                        if(header->sender_data_Tag != NULL)
                            APIMemoryRelease(&(header->sender_data_Tag));

                        rc = APIMemoryUnlock((deletable_node->offline_message).header_Tag);
 			   if(rc != OK)
                        {
	                       rc = ERR_MEMORY_OPERATION_FAILURE;
	                       IENG_ERROR_DBG(("APIDeleteOfflineMessage -> couldnt unlock header"));
	                       break;
                        }

                    }
                    else
                    {
                        rc = ERR_MEMORY_OPERATION_FAILURE;
                        IENG_ERROR_DBG(("APIDeleteOfflineMessage -> couldnt lock header"));
			   break;
                    }
                    APIMemoryRelease(&((deletable_node->offline_message).header_Tag));
                    APIMemoryRelease(&((deletable_node->offline_message).payload_Tag));
                    messagelist->listsize--;
                    messagelist->id_avail[msg_id] = TRUE;
                    messagelist->total_consumed_size -= deletable_node->offline_message.total_msg_size;
                    APIFree(deletable_node);
                    rc = OK;
                    break;
                }
                temp_node_previous = temp_node;
                temp_node = temp_node->next;
            }
        }
        else
        {
            IENG_ERROR_DBG(("APIDeleteOfflineMessage -> invalid msg_id[%d] passed.", msg_id));
        }
    }
   else
   {
      rc = ERR_MSG_LIST_EMPTY;
      IENG_DBG(("APIDeleteOfflineMessage -> Message List is empty"));
   }

   IENG_EXIT_DBG(("APIDeleteOfflineMessage"));
   return rc;
}

/* To delete the messages of a specific priority in case the message list is full. */
static STATUS RemovePrioritySpecificMsgs(USHORT msg_priority,ULONG message_size_req,USHORT* space_available)
{
    STATUS rc = OK;
    OFFLINE_MESSAGE_HEADER* msg_header = NULL;
    MsgNode* temp_node = messagelist->head;

    MsgNode* next_node = NULL;
    IENG_ENTRY_DBG(("RemovePrioritySpecificMsgs"));

    if(messagelist->head)
    {
        while(temp_node != NULL)
        {
            if(APIMemoryLock((temp_node->offline_message).header_Tag, (void**)&msg_header) == OK)
            {
                if((msg_header->msg_priority == msg_priority) && (msg_header->receiver_id != APP_ID_EPG))
                {
                    next_node = temp_node->next;
                    if(OK != APIMemoryUnlock((temp_node->offline_message).header_Tag))
                    {
                        IENG_ERROR_DBG(("RemovePrioritySpecificMsgs -> Failed to unlock header !"));
                        rc = ERR_MEMORY_OPERATION_FAILURE;
                        break;
                    }
                    rc = APIDeleteOfflineMessage((temp_node->offline_message).msg_id);
                    if(rc != OK)
                    {
                        break;
                    }

                    if(messagelist->total_consumed_size + message_size_req <= MAX_OFFLINE_MSG_MEMORY_SIZE )
                    {
                        *space_available = SPACE_AVAILABLE;
                    }

                    if(*space_available == SPACE_AVAILABLE)
                    {
                        break;
                    }
                    else
                    {
                        temp_node = next_node;
                        continue;
                    }

                }
                else  if(OK != APIMemoryUnlock((temp_node->offline_message).header_Tag))
                {
                    IENG_ERROR_DBG(("RemovePrioritySpecificMsgs -> Failed to unlock header !"));
                    rc = ERR_MEMORY_OPERATION_FAILURE;
                    break;
                }
                else
                {
                    IENG_DBG(("RemovePrioritySpecificMsgs -> This message can't be deleted msg_priority[%d], receiver_id[%d]!", msg_header->msg_priority, msg_header->receiver_id));
                }

            }
            else
            {
                rc = ERR_MEMORY_OPERATION_FAILURE;
                IENG_ERROR_DBG(("RemovePrioritySpecificMsgs -> Failed to LOCK header !"));
                break;
            }
            temp_node = temp_node->next;
        }
    }
    else
    {
        rc = ERR_MSG_LIST_EMPTY;
        IENG_ERROR_DBG(("RemovePrioritySpecificMsgs -> List header is NULL!"));
    }


    IENG_EXIT_DBG(("RemovePrioritySpecificMsgs"));
    return rc;
}

/* To clean up the message list in case the message list is full. */
static STATUS CleanUpMsgList(ULONG total_message_size)
{
    STATUS rc = OK;
    USHORT space_available = NO_SPACE_AVAILABLE;

    IENG_ENTRY_DBG(("CleanUpMsgList"));

    if((OK == RemovePrioritySpecificMsgs(MSG_PRIORITY_LOW,total_message_size,&space_available))&&(space_available == SPACE_AVAILABLE))
        rc = OK;
    else if ((OK == RemovePrioritySpecificMsgs(MSG_PRIORITY_MEDIUM,total_message_size,&space_available))&&(space_available == SPACE_AVAILABLE))
        rc = OK;
    else
        rc = ERR_NO_MEMORY;

    IENG_EXIT_DBG(("CleanUpMsgList"));
    return rc;
}

static STATUS GetDataTag(UBYTE* data,ULONG msg_size,MEMORY_TAG* Tag_name)
{
    STATUS rc = ERR_INVALID_ARGUMENTS;
    MEMORY_TAG name_tag;
    IENG_ENTRY_DBG(("GetDataTag"));

    if(data != NULL)
    {
        if(APIMemoryRequest(&name_tag, NO_DISCARD,(size_t)(msg_size + 1)) == OK)
        {
            UBYTE* offline_name =NULL;
            if (APIMemoryLock(name_tag, (void**)&offline_name)==OK)
            {
                memcpy(offline_name, data, (size_t)msg_size);
                offline_name[msg_size] = '\0';
                *Tag_name = name_tag;
                rc = OK;
                if(OK != APIMemoryUnlock(name_tag))
                {
                    IENG_ERROR_DBG(("GetDataTag -> Failed to unlock header !"));
                    APIMemoryRelease(&name_tag);
                    rc = ERR_MEMORY_OPERATION_FAILURE;
                }
            }
            else
            {
                rc = ERR_MEMORY_OPERATION_FAILURE;
                APIMemoryRelease(&name_tag);
                IENG_ERROR_DBG(("GetDataTag -> Failed to lock header !"));
            }
        }
        else
        {
            rc = ERR_MEMORY_ALLOCATION_FAILURE;
            IENG_ERROR_DBG(("GetDataTag ->failed to allocate memory !"));
        }
    }
    else
    {
        IENG_ERROR_DBG(("GetDataTag ->NULL header passed !"));
    }

    IENG_EXIT_DBG(("GetDataTag"));
    return rc;
}

static STATUS GetOfflineMsgHeaderTag(OFFLINE_MSG_HEADER* message_header,MEMORY_TAG* Tag_header,ULONG* total_header_size)
{
    STATUS rc = ERR_INVALID_ARGUMENTS;
    STATUS rc1 = OK,rc2 = OK,rc3 = OK,rc4 = OK;
    MEMORY_TAG tag_header_temp = NULL;
    OFFLINE_MESSAGE_HEADER* msg_header =NULL;
    IENG_ENTRY_DBG(("GetOfflineMsgHeaderTag"));

    if(message_header != NULL)
    {
        if (APIMemoryRequest(&tag_header_temp, NO_DISCARD, sizeof(OFFLINE_MESSAGE_HEADER)) == OK)
        {
            if (APIMemoryLock(tag_header_temp, (void**)&msg_header) == OK)
            {
                msg_header->msg_priority = message_header->msg_priority;
                msg_header->sender_id = message_header->sender_id;
                msg_header->receiver_id = message_header->receiver_id;
                msg_header->msg_size = message_header->msg_size;
                msg_header->sender_data_size = message_header->sender_data_size;
                msg_header->sender_app_name_Tag = NULL;
                msg_header->receiver_app_name_Tag = NULL;
                msg_header->msg_name_Tag = NULL;
                msg_header->sender_data_Tag = NULL;
                *total_header_size = (ULONG)sizeof(OFFLINE_MESSAGE_HEADER);
                rc = OK;
                if(strlen((const char*)message_header->sender_app_name) > 0)
                {
                    rc1 = GetDataTag(message_header->sender_app_name, (ULONG)strlen((const char*)message_header->sender_app_name),&(msg_header->sender_app_name_Tag));
		      if(rc1 == OK)
		      {
                       *total_header_size += (ULONG)strlen((const char*)message_header->sender_app_name) + 1;
		      }
                }
                if(strlen((const char*)message_header->receiver_app_name) > 0)
                {
                    rc2 = GetDataTag(message_header->receiver_app_name, (ULONG)strlen((const char*)message_header->receiver_app_name),&(msg_header->receiver_app_name_Tag));
		      if(rc2 == OK)
		      {
                       *total_header_size += (ULONG)strlen((const char*)message_header->receiver_app_name) + 1;
		      }
                }
                if(strlen((const char*)message_header->msg_name) > 0)
                {
                    rc3 = GetDataTag(message_header->msg_name, (ULONG)strlen((const char*)message_header->msg_name),&(msg_header->msg_name_Tag));
		      if(rc3 == OK)
		      {
                       *total_header_size += (ULONG)strlen((const char*)message_header->msg_name) + 1;
		      }
                }
                if(message_header->sender_data_size > 0)
                {
                    rc4 = GetDataTag(message_header->sender_data, message_header->sender_data_size, &(msg_header->sender_data_Tag));
		      if(rc4 == OK)
		      {
                       *total_header_size += (ULONG)strlen((const char*)message_header->sender_data) + 1;
		      }
                }
                *Tag_header = tag_header_temp;
                if((rc1 != OK)||(rc2 != OK)||(rc3 != OK)||(rc4 != OK))
                {
                    IENG_ERROR_DBG(("GetOfflineMsgHeaderTag -> Failed to allocate DATA tags !"));
                    if(rc1 != OK)
                        rc = rc1;
                    else if(rc2 != OK)
                        rc = rc2;
                    else if(rc3 != OK)
                        rc = rc3;
                    else if(rc4 != OK)
                        rc = rc4;
                }
                if(OK != APIMemoryUnlock(tag_header_temp))
                {
                    IENG_ERROR_DBG(("GetOfflineMsgHeaderTag -> Failed to unlock header !"));
                    if(msg_header->sender_app_name_Tag != NULL)
                        APIMemoryRelease(&(msg_header->sender_app_name_Tag));
                    if(msg_header->sender_app_name_Tag != NULL)
                        APIMemoryRelease(&(msg_header->receiver_app_name_Tag));
                    if(msg_header->sender_app_name_Tag != NULL)
                        APIMemoryRelease(&(msg_header->msg_name_Tag));
                    if(msg_header->sender_data_Tag!= NULL)
                        APIMemoryRelease(&(msg_header->sender_data_Tag));

                    APIMemoryRelease(&tag_header_temp);
                    if(rc == OK)
                    {
                        rc = ERR_MEMORY_OPERATION_FAILURE;
                    }
                }
            }
            else
            {
                rc = ERR_MEMORY_OPERATION_FAILURE;
                APIMemoryRelease(&tag_header_temp);
                IENG_ERROR_DBG(("GetOfflineMsgHeaderTag -> Failed to lock header !"));
            }

        }
        else
        {
            rc = ERR_MEMORY_ALLOCATION_FAILURE;
            IENG_ERROR_DBG(("GetOfflineMsgHeaderTag ->failed to allocate memory !"));
        }
    }
    else
    {
        IENG_ERROR_DBG(("GetOfflineMsgHeaderTag ->NULL header passed !"));
    }

    IENG_EXIT_DBG(("GetOfflineMsgHeaderTag"));
    return rc;
}

static STATUS DestroyOfflineMsgHeader(MEMORY_TAG* Tag_header)
{
    STATUS rc = OK;
    OFFLINE_MESSAGE_HEADER *msg_header =NULL;
    IENG_ENTRY_DBG(("DestroyOfflineMsgHeader"));

    if (APIMemoryLock(*Tag_header, (void**)&msg_header)==OK)
    {

        if(msg_header->sender_app_name_Tag != NULL)
            APIMemoryRelease(&(msg_header->sender_app_name_Tag));
        if(msg_header->receiver_app_name_Tag != NULL)
            APIMemoryRelease(&(msg_header->receiver_app_name_Tag));
        if(msg_header->msg_name_Tag != NULL)
            APIMemoryRelease(&(msg_header->msg_name_Tag));
        if(msg_header->sender_data_Tag!= NULL)
            APIMemoryRelease(&(msg_header->sender_data_Tag));
        APIMemoryUnlock(*Tag_header);
        APIMemoryRelease(Tag_header);
    }
    else
    {
	 rc = ERR_MEMORY_OPERATION_FAILURE;
        APIMemoryRelease(Tag_header);
        IENG_ERROR_DBG(("DestroyOfflineMsgHeader -> Failed to lock header !"));
    }

   IENG_EXIT_DBG(("DestroyOfflineMsgHeader"));
   return rc;
}

static STATUS GetOfflineMsgPayloadTag(UBYTE* payload,ULONG msg_size,MEMORY_TAG* Tag_payload)
{
    STATUS rc = ERR_INVALID_ARGUMENTS;
    MEMORY_TAG payload_Tag;
    IENG_ENTRY_DBG(("GetOfflineMsgPayloadTag"));

    if(payload != NULL)
    {
        if (APIMemoryRequest(&payload_Tag, NO_DISCARD,(size_t)(msg_size+1))==OK)
        {
            UBYTE* msg_payload =NULL;
            if (APIMemoryLock(payload_Tag, (void**)&msg_payload)==OK)
            {
                memcpy( msg_payload, payload, (size_t)msg_size );
                msg_payload[msg_size] = '\0';/*Not required - but to be on safer side*/
                *Tag_payload = payload_Tag;
                rc = OK;
                if(OK != APIMemoryUnlock(payload_Tag))
                {
                    IENG_ERROR_DBG(("GetOfflineMsgPayloadTag -> Failed to unlock header !"));
                    APIMemoryRelease(&payload_Tag);
                    rc = ERR_MEMORY_OPERATION_FAILURE;
                }
            }
            else
            {
                APIMemoryRelease(&payload_Tag);
                rc = ERR_MEMORY_OPERATION_FAILURE;
                IENG_ERROR_DBG(("GetOfflineMsgPayloadTag -> Failed to lock header !"));
            }

        }
        else
        {
            rc = ERR_MEMORY_ALLOCATION_FAILURE;
            IENG_ERROR_DBG(("GetOfflineMsgPayloadTag ->failed to allocate memory !"));
        }
    }
    else
    {
        IENG_ERROR_DBG(("GetOfflineMsgPayloadTag ->NULL header passed !"));
    }

    IENG_EXIT_DBG(("GetOfflineMsgPayloadTag"));
    return rc;
}

static MsgNode* GetNewMessageNode(MEMORY_TAG Tag_header,MEMORY_TAG Tag_payload)
{
	MsgNode* new_node = NULL;
       IENG_ENTRY_DBG(("GetNewMessageNode"));
	new_node = (MsgNode*)APIMalloc(sizeof(MsgNode));
	memset (new_node, 0, sizeof(MsgNode));
	new_node->offline_message.header_Tag = Tag_header;
	new_node->offline_message.payload_Tag = Tag_payload;
       IENG_EXIT_DBG(("GetNewMessageNode"));
	return new_node;
}

static STATUS AddMessagetoList(MsgNode* new_node,ULONG total_message_size)
{
    STATUS rc = OK;
    USHORT msg_id = 0;
    IENG_ENTRY_DBG(("AddMessagetoList"));

    rc = GenerateMsgID(&msg_id);
    if(OK == rc)
    {
        (new_node->offline_message).msg_id = msg_id;
        (new_node->offline_message).total_msg_size = total_message_size;
        (messagelist->listsize)++;
        new_node->next = NULL;
        if((messagelist->head) == NULL)
        {
            messagelist->head = new_node;
            messagelist->tail    = new_node;
        }
        else
        {
            messagelist->tail->next = new_node;
            messagelist->tail = new_node;
        }
	 messagelist->total_consumed_size += total_message_size;
    }
    else
    {
        APIFree(new_node);
        IENG_ERROR_DBG(("AddMessagetoList -> MSG ID could not be assigned"));
    }

    IENG_EXIT_DBG(("AddMessagetoList"));
    return rc;
}

/*****************************************************************************
*
* Function Name : APISendOfflineMessage
* Description   : Stores the offline Message in CMM heap and creates offline message object
*
* Arguments     : IN:  msg_header     - the message header
*			  : IN:  payload	      - the message payload
* Modifies      :
* Returns       : OK if successful or appropriate ERROR code
*
*****************************************************************************/
STATUS APISendOfflineMessage(OFFLINE_MSG_HEADER* msg_header,UBYTE* payload)
{
    STATUS rc = ERR_INVALID_ARGUMENTS;
    STATUS rc1 = OK,rc2 = OK;
    MEMORY_TAG Tag_header = NULL, Tag_payload = NULL;
    ULONG total_message_size = 0;
    ULONG total_header_size = 0;
    MsgNode* new_msg_node = NULL;
    IENG_ENTRY_DBG(("APISendOfflineMessage"));

    rc = APIInitializeMessageList();
    if(rc != OK)
    {
        IENG_DBG(("Error in initializing message list"));
    }

    if( (rc == OK) && (payload != NULL) && (msg_header != NULL) )
    {
        rc1 = GetOfflineMsgHeaderTag(msg_header,&Tag_header,&total_header_size);
        rc2 = GetOfflineMsgPayloadTag(payload,msg_header->msg_size,&Tag_payload);
        if( (rc1 == OK) && (rc2 == OK))
        {
            total_message_size = total_header_size + msg_header->msg_size + 1;	/* +1 for NULL termination */
            if(( messagelist->listsize >= MAX_NUMBER_OFFLINE_MESSAGES)||((messagelist->total_consumed_size + total_message_size) > MAX_OFFLINE_MSG_MEMORY_SIZE ))
            {
                rc = CleanUpMsgList(total_message_size);
            }
            if(rc == OK)
            {
		  new_msg_node = GetNewMessageNode(Tag_header,Tag_payload);
		  if(new_msg_node != NULL)
		  {
                     rc = AddMessagetoList(new_msg_node,total_message_size);
                     if(rc != OK)
                     {
                         DestroyOfflineMsgHeader(&Tag_header);
                         APIMemoryRelease(&Tag_payload);
                     }
		  }
		  else
		  {
			rc = ERR_MEMORY_ALLOCATION_FAILURE;
                     DestroyOfflineMsgHeader(&Tag_header);
                     APIMemoryRelease(&Tag_payload);
		  }
            }
            else
            {
				DestroyOfflineMsgHeader(&Tag_header);
				APIMemoryRelease(&Tag_payload);
				IENG_ERROR_DBG(("APISendOfflineMessage -> LIST could not be freed"));
            }
        }
        else
        {
            if(rc1 == OK)
            {
                DestroyOfflineMsgHeader(&Tag_header);
                IENG_ERROR_DBG(("APISendOfflineMessage -> Payload Tag could not be obtained, error code[%d]", rc2));
                rc = rc2;
            }
            else if(rc2 == OK)
            {
                APIMemoryRelease(&Tag_payload);
                IENG_ERROR_DBG(("APISendOfflineMessage -> Header Tag could not be obtained, error code [%d]", rc1));
                rc = rc1;
            }
            else
            {
                IENG_ERROR_DBG(("APISendOfflineMessage -> Tags could not be obtained, error code [%d][%d]", rc1, rc2));
                rc = rc1;
            }
        }
    }
    else
    {
        IENG_ERROR_DBG(("APISendOfflineMessage -> Sending Message failed!!!! status[%d]", rc));
    }

    IENG_EXIT_DBG(("APISendOfflineMessage"));
    return rc;
}

/*****************************************************************************
*
* Function Name : APIReadOfflineMessagesWithNames
* Description   : Searches for offline messages on the basis of a search filter
*
* Arguments     : IN:  search_filter     - the search filter
*			  : IN:  name	      	      - the filter value
*			  : OUT: msg_ids	      - array of message ids
*			  : OUT: num_msgs      - number of messages
* Modifies      :
* Returns       : OK if successful or appropriate ERROR code
*
*****************************************************************************/
STATUS APIReadOfflineMessagesWithNames(OFFLINE_MSG_SEARCH_FILTER search_filter, UBYTE*  name,USHORT* msg_ids,USHORT* num_msgs)
{
    STATUS rc = OK;
    USHORT i = 0;
    USHORT no_of_messages = 0;
    OFFLINE_MESSAGE_HEADER *msg_header =NULL;
    UBYTE* offline_temp_name;
    MsgNode* temp_node = NULL;
    MEMORY_TAG message_tag = NULL;
    IENG_ENTRY_DBG(("APISearchMsgsSentToReceiverITVApp"));

    rc = APIInitializeMessageList();

    if(rc != OK)
    {
        IENG_DBG(("Error in initializing message list"));
    }
    else
    {
         temp_node = messagelist->head;
         for(i =0;i<MAX_NUMBER_OFFLINE_MESSAGES;i++)
         {
             /*initializing the msg_ids array */
             msg_ids[i] = MAX_NUMBER_OFFLINE_MESSAGES;
         }

         if((temp_node != NULL) && ((search_filter == RECEIVER_APP_NAME)||(search_filter == SENDER_APP_NAME)||(search_filter == MESSAGE_NAME)))
         {
             while(temp_node != NULL)
             {
                 if (APIMemoryLock((temp_node->offline_message).header_Tag, (void**)&msg_header)==OK)
                 {
                     switch(search_filter)
                     {
                     case RECEIVER_APP_NAME:
                         message_tag = msg_header->receiver_app_name_Tag;
                         break;
                     case SENDER_APP_NAME:
                         message_tag = msg_header->sender_app_name_Tag;
                         break;
                     case MESSAGE_NAME :
                         message_tag = msg_header->msg_name_Tag;
                         break;
                     default:
                       IENG_ERROR_DBG(("APISearchMsgsSentToReceiverITVApp -> invalid arguments passed !"));
                       rc = ERR_INVALID_ARGUMENTS;
                       break;

                     }

                    if(rc == ERR_INVALID_ARGUMENTS)
                    {
                        break;
                    }

                 if(message_tag)
                 {

			rc = LockDataTag(message_tag,&offline_temp_name);
                     if(rc == OK)
                     {
                         if((strcmp((const char*)offline_temp_name,(const char*)name) == 0))
                         {
                             msg_ids[no_of_messages] = (temp_node->offline_message).msg_id;
                             no_of_messages++;
                             rc = OK;
                         }

                         rc = UnlockDataTag(message_tag);

                     }
                     else
                     {
                         IENG_ERROR_DBG(("APISearchMsgsSentToReceiverITVApp -> Failed to lock name tag !"));
                         break;
                         rc= ERR_MEMORY_OPERATION_FAILURE;
                     }
                 }

                     if(OK != APIMemoryUnlock((temp_node->offline_message).header_Tag))
                     {
                         IENG_ERROR_DBG(("APISearchMsgsSentToReceiverITVApp -> Failed to unlock header !"));
                         rc= ERR_MEMORY_OPERATION_FAILURE;
                         break;
                     }

                 }
                 else
                 {
                     IENG_ERROR_DBG(("APISearchMsgsSentToReceiverITVApp -> Failed to lock header !"));
                     rc= ERR_MEMORY_OPERATION_FAILURE;
                     break;
                 }
                 temp_node = temp_node->next;

                if(rc != OK)
                {
                    break;
                }
             }
         }
        else
        {
            if(messagelist->head == NULL)
            {
                rc = ERR_MSG_LIST_EMPTY;
                IENG_ERROR_DBG(("APISearchMsgsSentToReceiverITVApp -> message list is empty!"));
            }
            else
            {
                rc = ERR_INVALID_ARGUMENTS;
                IENG_ERROR_DBG(("APISearchMsgsSentToReceiverITVApp -> invalid search filter passed!"));
            }
        }

         *num_msgs = no_of_messages;
         if((no_of_messages == 0)&&(rc == OK))
         {
             IENG_DBG(("APISearchMsgsSentToReceiverITVApp -> Message on criteria does not exist"));
             rc = ERR_MSG_NOT_FOUND;
         }
    }
    IENG_EXIT_DBG(("APISearchMsgsSentToReceiverITVApp"));
    return rc;
}

/* To filter the messages on the basis of priority. */
static STATUS SearchOnPriority(USHORT msg_priority,USHORT* msg_ids,USHORT* num_msgs)
{
    STATUS rc = OK;
    USHORT i = 0;
    USHORT no_of_messages = 0;
    OFFLINE_MESSAGE_HEADER *msg_header =NULL;
    MsgNode* temp_node = messagelist->head;
    IENG_ENTRY_DBG(("SearchOnPriority"));

    for(i =0;i<MAX_NUMBER_OFFLINE_MESSAGES;i++)
    {
        /*initializing the msg_ids array */
        msg_ids[i] = MAX_NUMBER_OFFLINE_MESSAGES;
    }
    if(temp_node != NULL)
    {
        while(temp_node != NULL)
        {
            if (APIMemoryLock((temp_node->offline_message).header_Tag, (void**)&msg_header)==OK)
            {
                if((msg_header->msg_priority == msg_priority))
                {
                    msg_ids[no_of_messages] = (temp_node->offline_message).msg_id;
                    no_of_messages++;
                }

                if(OK != APIMemoryUnlock((temp_node->offline_message).header_Tag))
                {
                    IENG_ERROR_DBG(("SearchOnPriority -> Failed to unlock header !"));
                    rc= ERR_MEMORY_OPERATION_FAILURE;
                    break;
                }

            }
            else
            {
                IENG_ERROR_DBG(("SearchOnPriority -> Failed to lock header !"));
                rc= ERR_MEMORY_OPERATION_FAILURE;
                break;
            }
            temp_node = temp_node->next;
        }
    }
    else
    {
        IENG_ERROR_DBG(("SearchOnPriority -> NULL header passed!"));
	 rc = ERR_MSG_LIST_EMPTY;
    }
    *num_msgs = no_of_messages;
    if((no_of_messages == 0)&&(rc == OK))
    {
        IENG_DBG(("SearchOnPriority -> Message on given priority does not exist"));
	 rc = ERR_MSG_NOT_FOUND;
    }

    IENG_EXIT_DBG(("SearchOnPriority"));
    return rc;
}

/* To filter the messages on the basis of receiver's id. */
static STATUS SearchOnReceiverID(APP_ID_TYPE receiver_id,USHORT* msg_ids,USHORT* num_msgs)
{
    STATUS rc = OK;
    USHORT i = 0;
    USHORT no_of_messages = 0;
    OFFLINE_MESSAGE_HEADER *msg_header =NULL;
    MsgNode* temp_node = messagelist->head;
    IENG_ENTRY_DBG(("SearchOnReceiverID"));

    for(i =0;i<MAX_NUMBER_OFFLINE_MESSAGES;i++)
    {
        /*initializing the msg_ids array */
        msg_ids[i] = MAX_NUMBER_OFFLINE_MESSAGES;
    }
    if(temp_node != NULL)
    {
        while(temp_node != NULL)
        {

            if (APIMemoryLock((temp_node->offline_message).header_Tag, (void**)&msg_header)==OK)
            {
                if(msg_header->receiver_id == receiver_id)
                {
                    msg_ids[no_of_messages] = (temp_node->offline_message).msg_id;
                    no_of_messages++;
                }
                if(OK != APIMemoryUnlock((temp_node->offline_message).header_Tag))
                {
                    IENG_ERROR_DBG(("SearchOnReceiverID -> Failed to unlock header !"));
                    rc= ERR_MEMORY_OPERATION_FAILURE;
                }
            }
            else
            {
                IENG_ERROR_DBG(("SearchOnReceiverID -> Failed to lock header !"));
                rc = ERR_MEMORY_OPERATION_FAILURE;
            }
            temp_node = temp_node->next;
        }
    }
    else
    {
	 rc = ERR_MSG_LIST_EMPTY;
        IENG_ERROR_DBG(("SearchOnReceiverID -> NULL header passed!"));
    }
    *num_msgs = no_of_messages;
    if((no_of_messages == 0)&&(rc == OK))
    {
        rc = ERR_MSG_NOT_FOUND;
        IENG_DBG(("SearchOnReceiverID -> Message on given priority does not exist"));
    }

    IENG_EXIT_DBG(("SearchOnReceiverID"));
    return rc;
}

/* To filter the messages on the basis of sender's id. */
static STATUS SearchOnSenderID(APP_ID_TYPE sender_id,USHORT* msg_ids,USHORT* num_msgs)
{
    STATUS rc = OK;
    USHORT i = 0;
    USHORT no_of_messages = 0;
    OFFLINE_MESSAGE_HEADER *msg_header =NULL;
    MsgNode* temp_node = messagelist->head;
    IENG_ENTRY_DBG(("SearchOnSenderID"));

    for(i =0;i<MAX_NUMBER_OFFLINE_MESSAGES;i++)
    {
        /*initializing the msg_ids array */
        msg_ids[i] = MAX_NUMBER_OFFLINE_MESSAGES;
    }
    if(temp_node != NULL)
    {
        while(temp_node != NULL)
        {
            if (APIMemoryLock((temp_node->offline_message).header_Tag, (void**)&msg_header)==OK)
            {
                if((msg_header->sender_id == sender_id))
                {
                    msg_ids[no_of_messages] = (temp_node->offline_message).msg_id;
                    no_of_messages++;
                }
                if(OK != APIMemoryUnlock((temp_node->offline_message).header_Tag))
                {
                    IENG_ERROR_DBG(("SearchOnSenderID -> Failed to unlock header !"));
                    rc = ERR_MEMORY_OPERATION_FAILURE;
                }
            }
            else
            {
                IENG_ERROR_DBG(("SearchOnSenderID -> Failed to lock header !"));
                rc = ERR_MEMORY_OPERATION_FAILURE;
            }
            temp_node = temp_node->next;
        }
    }
    else
    {
	 rc = ERR_MSG_LIST_EMPTY;
        IENG_ERROR_DBG(("SearchOnSenderID -> NULL header passed!"));
    }
    *num_msgs = no_of_messages;
    if((no_of_messages == 0)&&(rc == OK))
    {
	 rc = ERR_MSG_NOT_FOUND;
        IENG_DBG(("SearchOnSenderID -> Message on given priority does not exist"));
    }

    IENG_EXIT_DBG(("SearchOnSenderID"));
    return rc;
}

/* To read all the messages. */
static STATUS ReturnAllMessageIDs(USHORT* msg_ids,USHORT* num_msgs)
{
    STATUS rc = OK;
    USHORT i = 0;
    USHORT no_of_messages = 0;
    OFFLINE_MESSAGE_HEADER *msg_header =NULL;
    MsgNode* temp_node = messagelist->head;
    IENG_ENTRY_DBG(("ReturnAllMessageIDs"));

    for(i =0;i<MAX_NUMBER_OFFLINE_MESSAGES;i++)
    {
        /*initializing the msg_ids array */
        msg_ids[i] = MAX_NUMBER_OFFLINE_MESSAGES;
    }
    if(temp_node != NULL)
    {
        while(temp_node != NULL)
        {
            if (APIMemoryLock((temp_node->offline_message).header_Tag, (void**)&msg_header)==OK)
            {
                msg_ids[no_of_messages] = (temp_node->offline_message).msg_id;
                no_of_messages++;
                if(OK != APIMemoryUnlock((temp_node->offline_message).header_Tag))
                {
                    IENG_ERROR_DBG(("ReturnAllMessageIDs -> Failed to unlock header !"));
                    rc = ERR_MEMORY_OPERATION_FAILURE;
                }
            }
            else
            {
                IENG_ERROR_DBG(("ReturnAllMessageIDs -> Failed to lock header !"));
                rc = ERR_MEMORY_OPERATION_FAILURE;
            }
            temp_node = temp_node->next;
        }
    }
    else
    {
	 rc = ERR_MSG_LIST_EMPTY;
        IENG_ERROR_DBG(("ReturnAllMessageIDs -> NULL header passed!"));
    }
    *num_msgs = no_of_messages;
    if((no_of_messages == 0)&&(rc == OK))
    {
	 rc = ERR_MSG_NOT_FOUND;
        IENG_DBG(("ReturnAllMessageIDs -> Message on given priority does not exist"));
    }

    IENG_EXIT_DBG(("ReturnAllMessageIDs"));
    return rc;
}

/*****************************************************************************
*
* Function Name : APIReadOfflineMessages
* Description   : Searches for offline messages on the basis of a search filter
*
* Arguments     : IN:  search_filter     - the search filter
*			  : IN:  filter_value	      	      - the filter value
*			  : OUT: msg_ids	      - array of message ids
*			  : OUT: num_msgs      - number of messages
* Modifies      :
* Returns       : OK if successful or appropriate ERROR code
*
*****************************************************************************/
STATUS APIReadOfflineMessages(OFFLINE_MSG_SEARCH_FILTER search_filter, USHORT filter_value , USHORT* msg_ids, USHORT* num_msgs)
{
    STATUS rc = ERROR;
    IENG_ENTRY_DBG(("APIReadOfflineMessages"));

    rc = APIInitializeMessageList();
    if(rc != OK)
    {
	 rc = ERR_MSG_LIST_INITIALIZATION_FAILURE;
        IENG_DBG(("Error in initializing message list"));
    }
    else
    {
       switch(search_filter)
       {
          case MSG_PRIORITY:
              if((filter_value >= MSG_PRIORITY_LOW)&&(filter_value <= MSG_PRIORITY_HIGH))
              {
                  rc = SearchOnPriority(filter_value,msg_ids,num_msgs);
              }
              else
                  rc = ERR_INVALID_ARGUMENTS;
              break;
          case SENDER_ID:
              if((filter_value >= APP_ID_INVALID)&&(filter_value <= APP_ID_ALL))
              {
                  rc = SearchOnSenderID(filter_value,msg_ids,num_msgs);
              }
              else
                  rc = ERR_INVALID_ARGUMENTS;
              break;
          case RECEIVER_ID:
              if((filter_value >= APP_ID_INVALID)&&(filter_value <= APP_ID_ALL))
              {
                  rc = SearchOnReceiverID(filter_value,msg_ids,num_msgs);
              }
              else
                  rc = ERR_INVALID_ARGUMENTS;
              break;

          case ALL_MSGS:
              rc = ReturnAllMessageIDs(msg_ids,num_msgs);
		break;
          default:
       	    rc = ERR_INVALID_ARGUMENTS;
                  IENG_DBG(("Invalid Search Filter"));
              break;
          }
    }
    IENG_EXIT_DBG(("APIReadOfflineMessages"));
    return rc;
}

/*****************************************************************************
*
* Function Name : APIGetClientAdditionalHeaderData
* Description   : Returns the client's additional header data
*
* Arguments     : IN:  msg_id     	      		 - message id
*			  : OUT: sender_data_size	 - size of the client additional  data
*
* Modifies      :
* Returns       : OK if successful or appropriate ERROR code
*
*****************************************************************************/
STATUS APIGetClientAdditionalHeaderData(USHORT msg_id, ULONG* sender_data_size)
{
    STATUS rc = OK;
    OFFLINE_MESSAGE_HEADER* msg_header;
    BOOLEAN found = FALSE;
    MsgNode* temp_node = messagelist->head;
    IENG_ENTRY_DBG(("APIGetClientAdditionalHeaderData"));

    if(temp_node != NULL)
    {
        while(temp_node != NULL)
        {
            if((temp_node->offline_message).msg_id == msg_id)
            {
                    if (APIMemoryLock((temp_node->offline_message).header_Tag, (void**)&msg_header)==OK)
                    {
                        *sender_data_size = msg_header->sender_data_size;
                        found = TRUE;
                        if(OK != APIMemoryUnlock((temp_node->offline_message).header_Tag))
                        {
				rc = ERR_MEMORY_OPERATION_FAILURE;
                            IENG_ERROR_DBG(("APIGetClientAdditionalHeaderData -> Failed to unlock header !"));
				break;
                        }

                    }
                    else
                    {
			   rc = ERR_MEMORY_OPERATION_FAILURE;
                        IENG_ERROR_DBG(("APIGetClientAdditionalHeaderData -> Failed to lock header !"));
                        APIMemoryRelease(&((temp_node->offline_message).header_Tag));
                }
                break;
            }
            temp_node = temp_node->next;
        }

        if((!found)&&(rc == OK))
        {
	     rc = ERR_INVALID_MSG_ID;
            IENG_ERROR_DBG(("APIGetClientAdditionalHeaderData -> INVALID MESSAGE ID PASSED"));
        }
    }
    else
    {
	 rc = ERR_MSG_LIST_EMPTY;
        IENG_ERROR_DBG(("APIGetClientAdditionalHeaderData -> LIST Header is NULL"));
    }

    IENG_EXIT_DBG(("APIGetClientAdditionalHeaderData"));
    return rc;
}

/*****************************************************************************
*
* Function Name : APIReadOfflineMessage
* Description   : Returns the sender's data size of the message
*
* Arguments     : IN:  msg_id     	      		 - message id
*			  : OUT: payload	 		 - the message payload
*			  : OUT: message_header	 - the offline message header
* Modifies      :
* Returns       : OK if successful or appropriate ERROR code
*
*****************************************************************************/
STATUS APIReadOfflineMessage(USHORT msg_id, UBYTE* payload, OFFLINE_MSG_HEADER* message_header)
{
    STATUS rc = OK;
    UBYTE *msg_payload =NULL;

    UBYTE* sender_appname=NULL;
    UBYTE* receiver_appname=NULL;
    UBYTE* message_name=NULL;

    OFFLINE_MESSAGE_HEADER* msg_header;
    BOOLEAN found = FALSE;
    MsgNode* temp_node = messagelist->head;
    ULONG msg_size = 0;
    IENG_ENTRY_DBG(("APIReadOfflineMessage"));

    if(temp_node != NULL)
    {
        while(temp_node != NULL)
        {
            if((temp_node->offline_message).msg_id == msg_id)
            {
                if (APIMemoryLock((temp_node->offline_message).payload_Tag, (void**)&msg_payload)==OK)
                {
                    if (APIMemoryLock((temp_node->offline_message).header_Tag, (void**)&msg_header)==OK)
                    {
                        msg_size = msg_header->msg_size;
                        if(msg_size > 0)
                        {
                            memcpy(payload, msg_payload, (size_t)msg_size);
                        }

                        message_header->msg_priority = msg_header->msg_priority;
                        message_header->sender_id = msg_header->sender_id;
                        message_header->receiver_id = msg_header->receiver_id;
                        message_header->msg_size = msg_header->msg_size;
                        message_header->sender_data_size = msg_header->sender_data_size;

                        if(msg_header->sender_app_name_Tag)
                        {
                            rc = LockDataTag(msg_header->sender_app_name_Tag,&sender_appname);
                            if(rc == OK)
                            {
                                memcpy(message_header->sender_app_name,sender_appname,MAX_NAME_STR_LEN);
                                rc = UnlockDataTag(msg_header->sender_app_name_Tag);
				    if(rc != OK)
				    {
				       IENG_ERROR_DBG(("APIReadOfflineMessage -> Failed to unlock sender_app_name tag !"));
				       APIMemoryUnlock((temp_node->offline_message).header_Tag);
                                   APIMemoryUnlock((temp_node->offline_message).payload_Tag);
				       break;
				    }
                            }
				else
				{
				    IENG_ERROR_DBG(("APIReadOfflineMessage -> Failed to lock sender_app_name tag !"));
				    APIMemoryUnlock((temp_node->offline_message).header_Tag);
                                APIMemoryUnlock((temp_node->offline_message).payload_Tag);
				    break;
				}
                        }

                        if(msg_header->receiver_app_name_Tag)
                        {
                            rc = LockDataTag(msg_header->receiver_app_name_Tag,&receiver_appname);
                            if(rc == OK)
                            {
                                memcpy(message_header->receiver_app_name,receiver_appname,MAX_NAME_STR_LEN);
                                rc = UnlockDataTag(msg_header->receiver_app_name_Tag);
				    if(rc != OK)
				    {
				       IENG_ERROR_DBG(("APIReadOfflineMessage -> Failed to unlock receiver_app_name tag !"));
				       APIMemoryUnlock((temp_node->offline_message).header_Tag);
                                   APIMemoryUnlock((temp_node->offline_message).payload_Tag);
				       break;
				    }
                            }
				else
				{
				    IENG_ERROR_DBG(("APIReadOfflineMessage -> Failed to lock receiver_app_name tag !"));
				    APIMemoryUnlock((temp_node->offline_message).header_Tag);
                                APIMemoryUnlock((temp_node->offline_message).payload_Tag);
				    break;
				}
                        }

                        if(msg_header->msg_name_Tag)
                        {
                            rc = LockDataTag(msg_header->msg_name_Tag,&message_name);
                            if(rc == OK)
                            {
                                memcpy(message_header->msg_name, message_name,MAX_NAME_STR_LEN);
                                rc = UnlockDataTag(msg_header->msg_name_Tag);
				    if(rc != OK)
				    {
				       IENG_ERROR_DBG(("APIReadOfflineMessage -> Failed to unlock message_name tag !"));
				       APIMemoryUnlock((temp_node->offline_message).header_Tag);
                                   APIMemoryUnlock((temp_node->offline_message).payload_Tag);
				       break;
				    }
                            }
				else
				{
				    IENG_ERROR_DBG(("APIReadOfflineMessage -> Failed to lock message_name tag !"));
				    APIMemoryUnlock((temp_node->offline_message).header_Tag);
                                APIMemoryUnlock((temp_node->offline_message).payload_Tag);
				    break;
				}
                        }

                        if(msg_header->sender_data_Tag)
                        {
                            rc = LockDataTag(msg_header->sender_data_Tag,&message_name);
                            if(rc == OK)
                            {
                                memcpy(message_header->sender_data, message_name, (size_t)msg_header->sender_data_size);
                                rc = UnlockDataTag(msg_header->sender_data_Tag);
				     if(rc != OK)
				    {
				       IENG_ERROR_DBG(("APIReadOfflineMessage -> Failed to unlock sender_data tag !"));
				       APIMemoryUnlock((temp_node->offline_message).header_Tag);
                                   APIMemoryUnlock((temp_node->offline_message).payload_Tag);
				       break;
				    }
                            }
				else
				{
				    IENG_ERROR_DBG(("APIReadOfflineMessage -> Failed to lock sender_data tag !"));
				    APIMemoryUnlock((temp_node->offline_message).header_Tag);
                                APIMemoryUnlock((temp_node->offline_message).payload_Tag);
				    break;
				}
                        }

                        found = TRUE;

                        if(OK != APIMemoryUnlock((temp_node->offline_message).header_Tag))
                        {
				rc = ERR_MEMORY_OPERATION_FAILURE;
                            IENG_ERROR_DBG(("APIReadOfflineMessage -> Failed to unlock header !"));
				APIMemoryUnlock((temp_node->offline_message).payload_Tag);
				break;
                        }

                        if(OK == APIMemoryUnlock((temp_node->offline_message).payload_Tag))
                        {
                            rc = OK;
                        }
                        else
                        {
				rc = ERR_MEMORY_OPERATION_FAILURE;
                            IENG_ERROR_DBG(("APIReadOfflineMessage -> Failed to unlock payload !"));
                            APIMemoryRelease(&((temp_node->offline_message).payload_Tag));
				break;
                        }
                    }
                    else
                    {
			  rc = ERR_MEMORY_OPERATION_FAILURE;
                    	  IENG_ERROR_DBG(("APIReadOfflineMessage -> Failed to lock header !"));
                       APIMemoryRelease(&((temp_node->offline_message).header_Tag));
			  APIMemoryRelease(&((temp_node->offline_message).payload_Tag));
			  break;
                    }
                }
                else
                {
		      rc = ERR_MEMORY_OPERATION_FAILURE;
                    IENG_ERROR_DBG(("APIReadOfflineMessage -> Failed to lock payload !"));
		      APIMemoryRelease(&((temp_node->offline_message).header_Tag));
                    APIMemoryRelease(&((temp_node->offline_message).payload_Tag));
		      break;
                }
                break;
            }
            temp_node = temp_node->next;
        }

        if((!found)&&(rc == OK))
        {
	     rc = ERR_INVALID_MSG_ID;
            IENG_ERROR_DBG(("APIReadOfflineMessage -> INVALID MESSAGE ID PASSED"));
        }
    }
    else
    {
	 rc = ERR_MSG_LIST_EMPTY;
        IENG_ERROR_DBG(("APIReadOfflineMessage -> LIST Header is NULL"));
    }

    IENG_EXIT_DBG(("APIReadOfflineMessage"));
    return rc;
}

/* To delete the existing payload of a message. */
static STATUS DeletePayload(USHORT msg_id)
{
    STATUS rc = ERROR;
    MsgNode* temp_node = messagelist->head;
    IENG_ENTRY_DBG(("DeletePayload"));

    if(temp_node != NULL)
    {
        if(msg_id!= MAX_NUMBER_OFFLINE_MESSAGES)
        {
            while(temp_node != NULL)
            {
                if((temp_node->offline_message).msg_id == msg_id)
                {
                    APIMemoryRelease(&((temp_node->offline_message).payload_Tag));
                    (temp_node->offline_message).payload_Tag = NULL;
                    rc = OK;
                    break;
                }
                temp_node = temp_node->next;
            }
        }
        else
        {
	     rc = ERR_INVALID_MSG_ID;
            IENG_ERROR_DBG(("DeletePayload -> invalid msg_id passed"));
        }
    }
    else
    {
	 rc = ERR_MSG_LIST_EMPTY;
        IENG_ERROR_DBG(("DeletePayload -> List head is NULL"));
    }

    IENG_EXIT_DBG(("DeletePayload"));
    return rc;

}

/*****************************************************************************
*
* Function Name : APIResetPayload
* Description   : Returns the message id
*
* Arguments     : IN:  msg_id     	      		 - message id
*			  : IN:  payload	 		 - the message payload
*			  : IN:  payload_size	 - the size of the payload
* Modifies      :
* Returns       : OK if successful or appropriate ERROR code
*
*****************************************************************************/
STATUS APIResetPayload(USHORT msg_id,UBYTE * payload, ULONG payload_size)
{
    STATUS rc = ERROR;
    MEMORY_TAG Tag_payload;
    MsgNode* temp_node = messagelist->head;
    OFFLINE_MESSAGE_HEADER* header;

    IENG_ENTRY_DBG(("APIResetPayload"));
    rc = DeletePayload(msg_id);
    if(rc == OK)
    {
	 rc = GetOfflineMsgPayloadTag(payload, payload_size, &Tag_payload);
        if(rc == OK)
        {
            if(temp_node != NULL)
            {
                if(msg_id!= MAX_NUMBER_OFFLINE_MESSAGES)
                {
                    while(temp_node != NULL)
                    {
                        if((temp_node->offline_message).msg_id == msg_id)
                        {
                            (temp_node->offline_message).payload_Tag = Tag_payload;
                            rc = OK;
                            if (APIMemoryLock((temp_node->offline_message).header_Tag, (void**)&header)==OK)
                            {
                                messagelist->total_consumed_size -= header->msg_size;
                                header->msg_size = payload_size;
                                messagelist->total_consumed_size += header->msg_size;
                                if(OK != APIMemoryUnlock((temp_node->offline_message).header_Tag))
                                {
                                    rc = ERR_MEMORY_OPERATION_FAILURE;
                                    IENG_ERROR_DBG(("APIResetPayload -> couldnt unlock header"));
                                }
                            }
                            else
                            {
                                rc = ERR_MEMORY_OPERATION_FAILURE;
                                IENG_ERROR_DBG(("APIResetPayload -> couldnt lock header"));
                            }
                            break;
                        }
                        temp_node = temp_node->next;
                    }
                }
                else
                {
		      rc = ERR_INVALID_MSG_ID;
                    IENG_ERROR_DBG(("APIResetPayload -> invalid msg_id passed"));
                }
            }
            else
            {
		  rc = ERR_MSG_LIST_EMPTY;
                IENG_ERROR_DBG(("APIResetPayload -> List head is NULL"));
            }
        }
        else
        {
            IENG_ERROR_DBG(("APIResetPayload -> failed to get the tag "));
        }

    }
    else
    {
	 IENG_ERROR_DBG(("APIResetPayload -> failed to delete the payload "));
    }

    IENG_EXIT_DBG(("APIResetPayload"));
    return rc;
}

/*****************************************************************************
*
* Function Name : APIResetHeader
* Description   : Returns the message id
*
* Arguments     : IN:  msg_id     	      		 - message id
*			  : IN:  header	 		 	 - the message header
* Modifies      :
* Returns       : OK if successful or appropriate ERROR code
*
*****************************************************************************/
STATUS APIResetHeader(USHORT msg_id,OFFLINE_MSG_HEADER* msg_header)
{
    STATUS rc = OK;
    MEMORY_TAG Tag_header;
    MsgNode* temp_node = messagelist->head;
    ULONG header_size = 0;
    ULONG new_header_size = 0;
    OFFLINE_MESSAGE_HEADER* header;
    IENG_ENTRY_DBG(("APIResetHeader"));


    if(temp_node != NULL)
    {
        if(msg_id!= MAX_NUMBER_OFFLINE_MESSAGES)
        {
            while(temp_node != NULL)
            {
                if((temp_node->offline_message).msg_id == msg_id)
                {
                    if (APIMemoryLock((temp_node->offline_message).header_Tag, (void**)&header)==OK)
                    {
				msg_header->msg_size = header->msg_size; /* to ensure that the header has the payload size if a new header object is created */
				header_size = (temp_node->offline_message).total_msg_size - (header->msg_size + 1);
				(temp_node->offline_message).total_msg_size -= header_size;
	                     messagelist->total_consumed_size -= header_size;
			       rc = DestroyOfflineMsgHeader(&((temp_node->offline_message).header_Tag));
				if(rc == OK)
				{
					rc = GetOfflineMsgHeaderTag(msg_header,&Tag_header,&new_header_size);
					if(rc == OK)
					{
		                     	messagelist->total_consumed_size += new_header_size;
						(temp_node->offline_message).total_msg_size += new_header_size;
						(temp_node->offline_message).header_Tag = Tag_header;
					}
					else
					{
						IENG_ERROR_DBG(("APIResetHeader -> failed to get msg header tag"));
						break;
					}

				}
				else
				{
					IENG_ERROR_DBG(("APIResetHeader -> failed to destroy header"));
					APIMemoryUnlock((temp_node->offline_message).header_Tag);
					break;
				}
                    }
                    else
                    {
                       	rc = ERR_MEMORY_OPERATION_FAILURE;
                        	IENG_ERROR_DBG(("APIResetHeader -> couldnt lock header"));
                    }
                    break;
                }
                temp_node = temp_node->next;
            }
        }
        else
        {
            rc = ERR_INVALID_MSG_ID;
            IENG_ERROR_DBG(("APIResetHeader -> invalid msg_id passed"));
        }
    }
    else
    {
        rc = ERR_MSG_LIST_EMPTY;
        IENG_ERROR_DBG(("APIResetHeader -> List head is NULL"));
    }

    IENG_EXIT_DBG(("APIResetHeader"));
    return rc;
}

/*****************************************************************************
*
* Function Name : APIGetMsgPayloadSize
* Description   : Returns the payload size of the message
*
* Arguments     : IN:  msg_id     	      - message id
*			  : OUT: msg_size	      - message size
*
* Modifies      :
* Returns       : OK if successful or appropriate ERROR code
*
*****************************************************************************/
STATUS APIGetMsgPayloadSize(USHORT msg_id,ULONG* msg_size)
{
    STATUS rc = ERROR;
    UBYTE *msg_payload =NULL;
    OFFLINE_MESSAGE_HEADER* msg_header;
    BOOLEAN found = FALSE;
    MsgNode* temp_node = messagelist->head;
    IENG_ENTRY_DBG(("APIGetMsgPayloadSize"));

    if(temp_node != NULL)
    {
        while(temp_node != NULL)
        {
            if((temp_node->offline_message).msg_id == msg_id)
            {
                if (APIMemoryLock((temp_node->offline_message).payload_Tag, (void**)&msg_payload)==OK)
                {
                    if (APIMemoryLock((temp_node->offline_message).header_Tag, (void**)&msg_header)==OK)
                    {
                        *msg_size = msg_header->msg_size;
                        found = TRUE;
                        if(OK != APIMemoryUnlock((temp_node->offline_message).header_Tag))
                        {
				rc = ERR_MEMORY_OPERATION_FAILURE;
                            IENG_ERROR_DBG(("APIGetMsgPayloadSize -> Failed to unlock header !"));
                            APIMemoryRelease(&((temp_node->offline_message).header_Tag));
				APIMemoryUnlock((temp_node->offline_message).payload_Tag);
				break;
                        }

                        if(OK == APIMemoryUnlock((temp_node->offline_message).payload_Tag))
                        {
                            rc = OK;
                        }
                        else
                        {
				rc = ERR_MEMORY_OPERATION_FAILURE;
                            IENG_ERROR_DBG(("APIGetMsgPayloadSize -> Failed to unlock payload !"));
				break;
                        }
                    }
                    else
                    {
			   rc = ERR_MEMORY_OPERATION_FAILURE;
			   APIMemoryUnlock((temp_node->offline_message).payload_Tag);
                        IENG_ERROR_DBG(("APIGetMsgPayloadSize -> Failed to lock header !"));
			   break;
                    }
                }
                else
                {
		      rc = ERR_MEMORY_OPERATION_FAILURE;
                    IENG_ERROR_DBG(("APIGetMsgPayloadSize -> Failed to lock payload !"));
		      break;
                }
                break;
            }
            temp_node = (MsgNode *)temp_node->next;
        }

        if(!found)
        {
            IENG_ERROR_DBG(("APIGetMsgPayloadSize -> INVALID MESSAGE ID PASSED"));
        }
    }
    else
    {
	 rc = ERR_MSG_LIST_EMPTY;
        IENG_ERROR_DBG(("APIGetMsgPayloadSize -> LIST Header is NULL"));
    }

    IENG_EXIT_DBG(("APIGetMsgPayloadSize"));
    return rc;
}


/*************************************Offline communication API END********************************/





/* ***************************************************************************

  E N D   O F   S O U R C E

**************************************************************************** */
