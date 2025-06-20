/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Application Manager
*  Task/Module Name    :
*  File Name           :  appmgrutil.c
*  Author              :  Satish Ambati
*  Originated          :
*
*  Description         :  Generic interface between the NDS iPG/iADK applications
*                         and interactive application engines. Note the terms:
*                         'Application' : Content that is to be executed on the STB (e.g. Java)
*                         'Engine' : The software that executes the application (e.g. JVM)
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.45  $$Author:   amits  $$Date:   Feb 06 2007 16:26:10  $
*
******************************************************************************/

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "api_ieng.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>
#include "applog.h"
#include "api_dvci.h"
#include "appmgr_mutex.h"

#if (defined _DEBUG  || defined WIN32)
    #define APPMGR_DBG(params)  APPMGR_UTIL_DBG(params)
#else
    #define APPMGR_DBG(params)
#endif

#ifdef  FEATURE_OVERLAY_APP
APPMGR_APPLICATION_HANDLE APPUTIL_GenerateApplicationHandle(_in_ BOOLEAN is_default_app);
APPMGR_APPLICATION_MESSAGE_ID APPUTIL_GenerateApplicationMessageId(void);
#endif /* FEATURE_OVERLAY_APP */


/* Application ID descriptor tag. Used to build the app ID for iVG interfaces. */
#define APP_ID_DESCRIPTOR_TAG (0x09)

/** @brief Call by Application Engine to determine the content type from URL
*/
STATUS APPMGRDetermineContentType (_in_ UBYTE *url,_in_ UBYTE *data,_out_ APPMGR_CONTENT_TYPE *contentType)
{
    STATUS  status = OK;
    char    *lc_url;  /* lower case version of passed URL */
    size_t  url_len;
    APPMGR_REGISTERED_ENGINE enginelist[MAX_REGISTERED_ENGINES] = {{0,},{0,},{0,},{0,}};

    APPMGR_ENTRY_DBG((" APPMGRDetermineContentType "));

    if ((url != NULL) && (contentType != NULL))
    {
        /* Default to HTML content type as the browser can handle so many
           different URL's */
        /* For Netflix as well, the content type is HTML */
        *contentType = CLIENT_GetDefaultInteractiveAppContentType();
#ifndef FEATURE_MULTI_PROC_SYSTEM
        /*CQ 1497197:User automatically exits to FSV on launching game from menu*/
        if((USHORT)1 == APPMGRGetRegisteredEngines(enginelist) && APPMGR_CONTENT_TYPE_JAVA == enginelist[0].contentType)
        {
            APPMGR_DBG(("APPMGRDetermineContentType -> only one engine is registered and it is of type %d, re-setting default content type to this.",APPMGR_CONTENT_TYPE_JAVA));
            *contentType = APPMGR_CONTENT_TYPE_JAVA;
        }
#endif
        url_len = strlen((char *)url);
        lc_url = APIMalloc(url_len);
        if (lc_url != NULL)
        {
            size_t i;
            for (i=0; i < url_len; i++)
            {
                lc_url[i] = (char)tolower((char)url[i]);
            }
            
            /* look for well known file extensions to start with */
            if ((url_len >= 4) &&
                (strncmp(lc_url + url_len - 4, ".fdr", 4) == 0))
            {
                *contentType = APPMGR_CONTENT_TYPE_JAVA;
                APPMGR_DBG(("APPMGRDetermineContentType -> url = %s, contentType = %d ", url, *contentType));
            }
            else if ((url_len >= 6) &&
                     (strncmp(lc_url + url_len - 6, ".class", 6) == 0))
            {
                *contentType = APPMGR_CONTENT_TYPE_JAVA;
                APPMGR_DBG(("APPMGRDetermineContentType -> url = %s, contentType = %d ", url, *contentType));
            }
           else if ((url_len >= 4) &&
                  (strncmp(lc_url + url_len - 4, ".swf", 4) == 0)) 
            {
                *contentType = APPMGR_CONTENT_TYPE_FLASH;
                APPMGR_DBG(("APPMGRDetermineContentType -> url = %s, contentType = %d ", url, *contentType));
            }
        	/*Looks for ".apk" in URL, Android apps comes with .apk extention*/	                 
    	    else if ((url_len >= 4) &&
    			    (strncmp(lc_url + url_len -4, ".apk", 4) == 0))
    	    {
    		    *contentType = APPMGR_CONTENT_TYPE_APK;
    		    APPMGR_DBG(("APPMGRDetermineContentType -> url = %s, contentType = %d ", url, *contentType));
    	    }
            else if ((url_len >= 4) &&
                (strncmp(lc_url + url_len -4, ".qml", 4) == 0))
            {
                *contentType = APPMGR_CONTENT_TYPE_QML;
                APPMGR_DBG(("APPMGRDetermineContentType -> url = %s, contentType = %d ", url, *contentType));
            }
            else if (data != NULL)
            {
                /* take a look in the file (if possible) for well known magic numbers */
                if (data[0] == 0x1a &&
                    data[1] == 0x4c &&
                    data[2] == 0xd0 &&
                    data[3] == 0x0d)
                {
                    /* HP magic number for Freezedry files */
                    *contentType = APPMGR_CONTENT_TYPE_JAVA;
                    APPMGR_DBG(("APPMGRDetermineContentType -> data = 0x%x, contentType = %d ", data, *contentType));
                }
                else if (data[0] == 0x0d &&
                         data[1] == 0xd0 &&
                         data[2] == 0x4c &&
                         data[3] == 0x1a)
                {
                    /* HP magic number for Freezedry files */
                    *contentType = APPMGR_CONTENT_TYPE_JAVA;
                    APPMGR_DBG(("APPMGRDetermineContentType -> data = 0x%x, contentType = %d ", data, *contentType));
                }
                else if (data[0] == 0xca &&
                         data[1] == 0xfe &&
                         data[2] == 0xba &&
                         data[3] == 0xbe)
                {
                    /* SUN magic number for Java class files */
                    *contentType = APPMGR_CONTENT_TYPE_JAVA;
                    APPMGR_DBG(("APPMGRDetermineContentType -> data = 0x%x, contentType = %d ", data, *contentType));
                }
            }
            APIFree(lc_url);
        }
        else
        {
            /* failed malloc */
            *contentType = APPMGR_CONTENT_TYPE_UNKNOWN;
            APPMGR_ERROR_DBG(("APPMGRDetermineContentType -> contentType = %d , status = ERROR", *contentType));
            status = ERROR;
        }
    }
    else
    {
        APPMGR_ERROR_DBG(("APPMGRDetermineContentType -> (url != NULL) && (contentType != NULL) condition FAILED"));
        status = ERROR;
    }

    APPMGR_DBG(("APPMGRDetermineContentType -> status = %d ", status));
    APPMGR_EXIT_DBG((" APPMGRDetermineContentType "));

    return status;
}

/** @brief Call by Application Engine to determine the interactive URL type
*/
STATUS APPMGRDetermineInteractiveAppURL(_in_ UBYTE *urlstring,_in_ USHORT len,_out_ BOOLEAN *isIAppURL)
{
    BOOLEAN iTVURL  = FALSE;
    int     i       = 0;

    APPMGR_ENTRY_DBG((" APPMGRDetermineInteractiveAppURL "));

    if ((urlstring != NULL) && (isIAppURL != NULL))
    {
        for(i = (len - 1); i > 0; i--)
        {
            if(urlstring[i] == '.')
            {
                break;
            }
        }

        if(i > 0)
        {
            int extMatch = 0;
            int j = 0;
            int k = 0;
            char extensions[][3] = {{'f', 'd', 'r'}, {'h', 't', 'm'}};

            for(j = 0; j < 3; i++, j++)
            {
                char c = tolower((char) urlstring[i + 1]);
                if(extMatch == 0 && c == extensions[0][j])
                {
                    k = 0;
                    extMatch++;
                }
                else if(extMatch == 0 && c == extensions[1][j])
                {
                    k = 1;
                    extMatch++;
                }
                else if(c == extensions[k][j])
                {
                    extMatch++;
                }
            }/* end for loop */

            if(extMatch == 3)
            {
                iTVURL = TRUE;
            }
        }/* End if(i > 0)*/

        *isIAppURL = iTVURL;
    }

   APPMGR_DBG(("APPMGRDetermineInteractiveAppURL -> urlstring = %s, len = %d, iTVURL = %d ", urlstring, len, iTVURL ));
   APPMGR_EXIT_DBG((" APPMGRDetermineInteractiveAppURL "));

   return OK;
}

/** @brief Gets the Application ID Descriptor for a given interactive application. 
*/
STATUS APPMGRGetAppId(UBYTE appId[APP_ID_DESCRIPTOR_LEN], UBYTE *url)
{
    STATUS          rc = OK;
    UBYTE           i;
    STATUS          status;
    URL_SCHEME_TYPE scheme;
    LOCK_APPMGR_MUTEX;
    
    if (appId != NULL)
    {
        /* Set the descriptor tag */
        appId[0] = APP_ID_DESCRIPTOR_TAG;

        /* Set the number of bytes that follow this byte */
        appId[1] = APP_ID_DESCRIPTOR_LEN - 2;

        /* Attempt to get the URL scheme type */
        status = APIGetURLSchemeType(url, &scheme);
        APPMGR_DBG(("APPMGRGetAppId -> scheme = %d ", scheme));

       /* If we failed to get a scheme type (because the URL was NULL)
           or if the scheme type is either DSMMC or FILE then set the
           Application ID and Provider ID to 0xFFFFFFFF */

       /* CQ:123178
        * HTTP and HTTPS scheme is added for SkyLife as SkyLife uses IP based
        * Applications. More secure way will be provided in iVG phase 7
        * and application signing.
        */
        if ((status != OK) ||
            (scheme == URL_SCHEME_DSMCC) || (scheme == URL_SCHEME_FILE) ||
            (scheme == URL_SCHEME_HTTP)  || (scheme == URL_SCHEME_HTTPS)
           )
        {
            for (i = 2; i < APP_ID_DESCRIPTOR_LEN; i++)
            {
                appId[i] = 0xFF;
            }
        }
        /* For all other cases set the Application ID and Provider ID
           to 0x00000000 */
        else
        {
            for (i = 2; i < APP_ID_DESCRIPTOR_LEN; i++)
            {
                appId[i] = 0x00;
            }
        }

        APPMGR_DBG(("APPMGRGetAppId -> rc = %d, appId[1] = 0x%x, appId[2] = 0x%x, appId[3] = 0x%x ,appId[4] = 0x%x, appId[5] = 0x%x, appId[6] = 0x%x, appId[7] = 0x%x ,appId[8] = 0x%x, appId[9] = 0x%x, appId[10] = 0x%x ",
                        rc,appId[1], appId[2], appId[3], appId[4],
                        appId[5], appId[6], appId[7], appId[8],
                        appId[9], appId[10]));
    }
    else
    {
        rc = ERROR;
    }

    UNLOCK_APPMGR_MUTEX;
    return rc;
}

/** @brief A version of strdup that uses the APIMalloc routine
*/
UBYTE *APPMGRStrDup (UBYTE *src)
{
    UBYTE *ret = NULL;

    if (src != NULL)
    {
        ret = APIMalloc(strlen((char *)src)+1);
        if (ret != NULL)
        {
            strcpy ((char *)ret,(char *)src);
        }
    }
    
    return ret;
}

/** @brief Called when the IPG is active and an ATVEF trigger is
*          received.  Determinies whether a handling application needs
*          to be started with the URL associated with the trigger.  If so,
*          the URL and any expiry date that applies to the trigger
*          will be passed back to the IPG. Called by the IPG
*/
STATUS APPMGRSplitATVEFStartupURL(void *payload, UBYTE *urlBuffer,
                                  USHORT urlBufferSize, NDS_TIME *expiry)
{
    return FEATURE_NOT_SUPPORTED;
}

/** @brief Called by Application Engine (VM, Browser)
*          to get current input resolution.
*/
STATUS APPMGR_GetInputResolution(USHORT* resolution)
{
    return APIDavinci_GetInputResolution(resolution);
}

/** @brief Called by Application Engine (VM, Browser)
*          to get current osd height.
*/
STATUS APPMGR_GetCurrentOSDHeight(USHORT *height)
{
    *height = APIDavinci_GetCurrentOSDHeight();
    return OK;
}

/** @brief Called by Application Engine (VM, Browser)
*          to get current osd width.
*/
STATUS APPMGR_GetCurrentOSDWidth(USHORT *width)
{
    *width = APIDavinci_GetCurrentOSDWidth();
    return OK;
}

#ifdef  FEATURE_OVERLAY_APP
/** @brief Generates the unique application handle
*/
APPMGR_APPLICATION_HANDLE APPUTIL_GenerateApplicationHandle(_in_ BOOLEAN is_default_app)
{
    static ULONG app_handle_gen = 0;    /* The application handle generator */
    APPMGR_APPLICATION_HANDLE application_handle = 0;

    if(is_default_app == TRUE)
    {
        application_handle = APPMGR_DEFAULT_EPG_APPLICATION_HANDLE;
    }
    else
    {
        application_handle = ++app_handle_gen;
    }

    return application_handle;
}

/** @brief Generates the unique application message identifier
*/
APPMGR_APPLICATION_MESSAGE_ID APPUTIL_GenerateApplicationMessageId(void)
{
    static ULONG app_message_gen = APPMGR_ILLEGAL_MESSAGE_ID;   /* The application message id generator */
    
    app_message_gen++;

    return (app_message_gen);
}
#endif  /*FEATURE_OVERLAY_APP*/

#ifdef FEATURE_CMAF   
/**@brief Checks if the URL is of type *.json
*/
BOOLEAN APPMGR_IsJSONFileFormat(_in_ UBYTE* url)
{
	BOOLEAN ret =FALSE;
	char extn[5] = {0}; 
	USHORT i = 0;
	USHORT url_len = 0;
	char *token =NULL;
	
	APPMGR_ENTRY_DBG((" APPMGR_IsJSONFileFormat"));

	/*grab last 4 characters of the url,convert to lowercase and compare*/
	if(NULL !=url)
	{
		APPMGR_DBG(("APPMGR_IsJSONFileFormat: TEST URL = %s\n",url));
		(void)APIStrLen(url,&url_len);
		token = (char *)url + url_len - 5;

		for (i=0; i < 4; i++)
        {
            extn[i] = (char)tolower((char)token[i]);
        }
		extn[i] = '\0';
		if(strncmp(extn, "json", 4) == 0)
        {
            ret = TRUE;
        }
	}
	else
	{
		APPMGR_ERROR_DBG(("NULL URL param"));
	}
	
    APPMGR_DBG(("APPMGR_IsJSONFileFormat -> return = %d ", ret));
    APPMGR_EXIT_DBG((" APPMGR_IsJSONFileFormat "));
	return ret;
}
#endif

