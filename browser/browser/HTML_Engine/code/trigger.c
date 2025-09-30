/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  OFS trigger event handler
*  File Name           :  trigger.c
*  Author              :  Steve Taylor
*  Originated          :  Steve Taylor
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.49  $$Author:   gibsonw  $$Date:   Oct 26 2004 16:27:06  $
*
******************************************************************************/

#include <string.h>
#include <stdlib.h>

#include "brow_cfg.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apiofs.h"
#include "api_cmm.h"
#include "apirtc.h"
#include "api_ieng.h"
#include "apigui.h"
#include "apievent.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

#include "jsapi.h"

#include "brow_lib.h"

#include "frame.h"
#include "browser.h"
#include "events.h"
#include "trigger.h"
#include "page.h"
#include "htmltag.h"
#include "contobj.h"
#include "javascr.h"
#include "eventhdl.h"
#include "bg_image.h"
#include "appams.h"

#ifdef ATVEF_TRIGGERS_SUPPORTED
/* Determines whether an NDS_TIME structure has been set.
   NOTE: The Browser will assume that an NDS_TIME structure
   with all members set to zero does NOT have a valid time set */
#define IS_TIME_SET(nds_time) (((nds_time)->mutc != 0) || ((nds_time)->mjd != 0))

/* Minimum length of an ATVEF expiry date string */
#define MIN_ATVEF_EXPIRY_DATE_LENGTH (8)

/* Minimum length of an ATVEF expiry time string */
#define MIN_ATVEF_EXPIRY_TIME_LENGTH (4)

static void ProcessATVEFTriggerInfo(FRAME *frame, UBYTE *szUrl, UBYTE *szName, UBYTE *szScript, NDS_TIME *expiry);
static BOOLEAN MatchATVEFTriggerURL(UBYTE *szUrlA, UBYTE *szUrlB);
static STATUS ATVEFTriggerExpiryToNDSTime(UBYTE *inTime, ULONG length, NDS_TIME *outTime);
static BOOLEAN HasTimeExpired(NDS_TIME *inTime);
static STATUS Trigger_HandleATVEF(void *payload);
#endif /* ATVEF_TRIGGERS_SUPPORTED */

static STATUS Trigger_HandleStartURL(void *payload);


/*****************************************************************************
*
* Function Name : Trigger_HandleEvent
* Description   : Handles trigger events for the Browser.  The following
*                 events are supported:
*
*                    EV_OFS_START_URL_TRIGGER - Start page URL trigger
*                    EV_OFS_ATVEF_TRIGGER     - ATVEF trigger
*
* Parameters    : event   - Type of event
*                 payload - Payload associated with event
* Changes       :
* Returns       : STATUS - OK if successfull, ERROR otherwise
*
*****************************************************************************/
STATUS Trigger_HandleEvent(ULONG event, void *payload)
{
    STATUS status = ERROR;

    switch(event)
    {
        case EV_OFS_START_URL_TRIGGER:
            status = Trigger_HandleStartURL(payload);
            break;

#ifdef ATVEF_TRIGGERS_SUPPORTED
        case EV_OFS_ATVEF_TRIGGER:
            status = Trigger_HandleATVEF(payload);
            break;
#endif /* ATVEF_TRIGGERS_SUPPORTED */

        default:
            break;
    }

    return status;
}

/*****************************************************************************
*
* Function Name : Trigger_HandleStartURL
* Description   : Handles the payload for a start page URL trigger
*
* Parameters    : payload - Pointer to the payload
* Changes       :
* Returns       : STATUS - OK if successfull, ERROR otherwise
*
*****************************************************************************/
STATUS Trigger_HandleStartURL(void *payload)
{
    STATUS status = ERROR;
    APPMGR_SHOW_DATA appmgr_show_data;
	#ifdef FEATURE_APPLICATION_SIGNING
    BOOLEAN hashfile_required = FALSE;
	#endif /*FEATURE_APPLICATION_SIGNING*/

    UBYTE *szURL = NULL;
    BOOLEAN bLoadStartTriggerApp = FALSE;
    BOOLEAN appTransitionLoggingEnabled = FALSE;
    PL_OFS_START_URL_TRIGGER *pl_trigger = (PL_OFS_START_URL_TRIGGER *)payload;

    /* CQ21979 WG : If we have surfed to another service within interactive
       that uses the same DSMCC carousel ID as the previous service then we
       need to invalidate any I-frame background. This is to avoid problems
       rendering an I-frame background for an interactive application on the
       new service that shares the same name as an I-frame background
       rendered for an application on the previous service. */
    BgImage_InvalidateLastBgImage(TRUE);

    if (pl_trigger && pl_trigger->payload_len)
    {
        szURL = APIPseudoMalloc(pl_trigger->payload_len);
        if(szURL != NULL)
        {
			#ifdef MHDK_STBS
				status = APPMGRGetiAppURL(pl_trigger->tag, szURL, pl_trigger->payload_len);
			#else
				status =  APIOfsReadStartUrlTriggerPayload(pl_trigger->tag, szURL, pl_trigger->payload_len);
			#endif
			APIOfsReadStartUrlTriggerPayload(pl_trigger->tag, szURL, pl_trigger->payload_len);

            /* start-page event can be handled by Javascript and stopped here */
            if (FireJavascriptEvent(EV_BROWSER_ONTRIGGER, szURL) != OK)
            {
                APPMGR_CONTENT_TYPE contentType;
                status = APPMGRDetermineContentType (szURL, NULL, &contentType);
                if ((status == OK) && (contentType == APPMGR_CONTENT_TYPE_HTML))
                {
                    /* JamesW (NDS) : CQ8908 : If we are already in the browser and we get a
                       start page trigger that is not handled by JS, but is HTML then restart
                       the browser. */
                    /* Since we are starting a new app trigger, clear any pending
                       requests etc. but don't notify JavaScript event handlers */
                    AbortPage(TRUE);

                    /* Flag that we are attempting to load the start trigger app */
                    bLoadStartTriggerApp = TRUE;
					APPAMS_IsTransitionLoggingEnabled(&appTransitionLoggingEnabled);
					if(appTransitionLoggingEnabled)
					{
						/* Signal that a new start trigger has been received */
						APPAMS_SignalStartTrigger(bLoadStartTriggerApp);
					}

#ifdef FEATURE_APPLICATION_SIGNING
                    status  = APPMGRGetHashfileConfiguration(&hashfile_required);
                    if(hashfile_required == TRUE  )
                    {
						APPMGRSetApplicationSigningAction(ACTION_LAUNCH_HTML_FILE);
						APIInitAppVerification(szURL);
					}
					else
					{
                    	GoToNewPage(szURL, NULL, (UBYTE *)"_top", FALSE); /* don't add forced navigation URL to history */
					}
#else
					GoToNewPage(szURL, NULL, (UBYTE *)"_top", FALSE); /* don't add forced navigation URL to history */
#endif /*FEATURE_APPLICATION_SIGNING*/
                    /* Show hourglass within safe area if required */
                    Browser_ShowHourGlass(TRUE);
                }
                else
                {
                    /* JamesW (NDS) : CQ8908 : OK, the trigger URL does not refer to HTML content
                       and JS has not handled it, so now call APPMGR to launch the new interactive
                       engine to handle this URL. In this process, the browser will be killed. */
                    APPMGRClearApplicationStack();
                    appmgr_show_data.url 			= szURL;
                    appmgr_show_data.engineType 	= APPMGR_ENGINE_TYPE_LEGACY;
                    appmgr_show_data.appType 		= APPMGR_CONTENT_TYPE_UNKNOWN;
                    appmgr_show_data.appName 	= NULL;
 #ifdef FEATURE_APPLICATION_SIGNING
					status  = APPMGRGetHashfileConfiguration(&hashfile_required);
					if(status == OK && hashfile_required == TRUE  )
					{
						APPMGRSetApplicationSigningAction(ACTION_SHOW_APPLICATION);
						APIInitAppVerification(szURL);
					}
					else
					{
                    				APPMGRShowApplication (appmgr_show_data);
					}
#else
					APPMGRShowApplication (appmgr_show_data);
#endif /*FEATURE_APPLICATION_SIGNING*/
                }
            }

            status = OK;

            APIPseudoFree(szURL);
        }
    }

    return status;
}

#ifdef ATVEF_TRIGGERS_SUPPORTED
/*****************************************************************************
*
* Function Name : Trigger_HandleATVEF
* Description   : Handles the payload for an ATVEF trigger when the Browser
*                 is showing
*
* Parameters    : payload - Pointer to the payload
* Changes       :
* Returns       : STATUS - OK if successfull, ERROR otherwise
*
*****************************************************************************/
static STATUS Trigger_HandleATVEF(void *payload)
{
    STATUS status = ERROR;
    PL_OFS_ATVEF_TRIGGER *trigger = (PL_OFS_ATVEF_TRIGGER *)payload;

    FRAME *receiverFrame = NULL;
    UBYTE *szTriggerText = NULL;
    UBYTE *szUrl = NULL;
    UBYTE *szName = NULL;
    UBYTE *szScript = NULL;
    NDS_TIME expiry = {0, 0};

    /* Must have some trigger content */
    if (trigger && trigger->payload_len)
    {
        /* Get the frame containing the current JS ATVEF Receiver object */
        receiverFrame = GetJSReceiverObjFrame();

        /* We must have a receiver object defined */
        if (receiverFrame)
        {
            szTriggerText = BROWSER_malloc(trigger->payload_len);

            if (szTriggerText)
            {
                /* Read trigger text */
                if (APIOfsReadAtvefTriggerPayload(trigger->tag, szTriggerText, trigger->payload_len) == OK)
                {
                    /* Parse the trigger text */
                    if (ParseATVEFTrigger(szTriggerText, &szUrl, &szName,
                        &szScript, &expiry) == OK)
                    {
                        /* Process the trigger data */
                        ProcessATVEFTriggerInfo(receiverFrame, szUrl, szName,
                            szScript, &expiry);

                        /* Free memory allocated for trigger attributes */
                        if (szUrl)
                        {
                            BROWSER_free(szUrl);
                            szUrl = NULL;
                        }
                        if (szName)
                        {
                            BROWSER_free(szName);
                            szName = NULL;
                        }
                        if (szScript)
                        {
                            BROWSER_free(szScript);
                            szScript = NULL;
                        }
                    }
                }

                BROWSER_free(szTriggerText);
                szTriggerText = NULL;
            }
            /* Out of memory */
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"Trigger_HandleATVEF: szTriggerText");
            }
        }
    }

    return status;
}

/*****************************************************************************
*
* Function Name : ProcessATVEFTriggerInfo
* Description   : Processes information extracted from an ATVEF trigger.
*                 Generally this will either force navigation to a new URL
*                 or execute a script within the frame containing the JS
*                 receiver object.
*
* Parameters    : frame    - Reference to the frame containing the JS receiver
*                            object
*                 szUrl    - Trigger URL
*                 szName   - Trigger Name
*                 szScript - Trigger Script to execute
*                 expiry   - Expiry date associated with trigger
* Changes       :
* Returns       :
*
*****************************************************************************/
static void ProcessATVEFTriggerInfo(FRAME *frame, UBYTE *szUrl, UBYTE *szName,
                                    UBYTE *szScript, NDS_TIME *expiry)
{
    FRAME *topFrame = NULL;
    jsval jsReturnVal;

    /* Get the top level frame */
    topFrame = GetTopFrame();

    /* We need a JS receiver object to process the trigger and a
       top level frame to determine the URL of the current page */
    if (frame && topFrame)
    {
        /* Only process this trigger if the receiver object is enabled */
        if (IsJSReceiverEnabled())
        {
            /* Check the trigger has not expired */
            if (!expiry ||
                (expiry && !(IS_TIME_SET(expiry) && HasTimeExpired(expiry))))
            {
                /* All triggers must include a URL */
                if (szUrl && *szUrl)
                {
                    /* Trigger URL matches that of the top level frame */
                    if (MatchATVEFTriggerURL(szUrl, topFrame->szSrc))
                    {
                        /* If there is a script to execute */
                        if (szScript && *szScript)
                        {
                            ExecuteJavaScriptSource(frame, frame->szSrc, frame->jsobjWindow,
                                szScript, &jsReturnVal);
                        }
                    }
                    /* OK, the URLs do not match but does the trigger
                       have a name */
                    else if (szName && *szName)
                    {
                        /* Navigate to the URL provided saving it in the
                           history */
                        GoToNewPage(szUrl, NULL, (UBYTE *)"_top", TRUE);

                        /* Show hourglass within safe area if required */
                        Browser_ShowHourGlass(TRUE);
                    }
                }
            }
        }
    }
}

/*****************************************************************************
*
* Function Name : ParseATVEFTrigger
* Description   : Parses the text associated with an ATVEF trigger
*
* Parameters    : szTriggerText - Trigger text to parse
*                 expiry        - Pointer to NDS_TIME strucutre to store any
*                                 expiry date
*
*                 Remaining parameters are all pointers to string pointers
*                 for returning any textual information associated with the
*                 trigger:
*
*                    szUrl     - URL
*                    szName    - Name
*                    szScript  - Script to be executed
*
*                 Setting any of these parameters to NULL will prevent the
*                 relevant information being extracted.
*
* Changes       :
* Returns       : STATUS - OK on success, ERROR otherwise
*
*****************************************************************************/
STATUS ParseATVEFTrigger(const UBYTE *szTriggerText, UBYTE **szUrl, UBYTE **szName,
                         UBYTE **szScript, NDS_TIME *expiry)
{
    STATUS status = ERROR;

    /* Pointers for extracing data from trigger text */
    UBYTE *tmpPtr = NULL;
    UBYTE *startPtr = NULL;
    UBYTE *endPtr = NULL;
    UBYTE *szAttrName = NULL;

    /* Flags whether we have an expiry date */
    BOOLEAN bHaveExpiry = FALSE;

    /* Initialise all parameters that will be used to
       pass back attribute values to the caller */
    if (szUrl)
    {
        *szUrl = NULL;
    }
    if (szName)
    {
        *szName = NULL;
    }
    if (szScript)
    {
        *szScript = NULL;
    }

    /* Must be able to store an expiry date and the trigger text must begin
       with a < character for the URL */
    if (expiry && (szTriggerText != NULL) && (*szTriggerText == '<'))
    {
        startPtr = (UBYTE *)szTriggerText + 1;
        tmpPtr = (UBYTE *)strchr((char *)startPtr, '>');

        /* We have a trigger URL to extract */
        if (tmpPtr != NULL && tmpPtr > startPtr)
        {
            /* The minimum requirement of an ATVEF trigger is a URL */
            status = OK;

            /*  If we need to extract a URL */
            if (szUrl)
            {
                /* Allocate memory to store URL */
                *szUrl = BROWSER_malloc((size_t)(tmpPtr - startPtr + 1));

                if (*szUrl)
                {
                    /* Copy URL */
                    memcpy((void *)*szUrl, (void *)startPtr, (size_t)(tmpPtr - startPtr));
                    *(*szUrl + (tmpPtr - startPtr)) = '\0';
                }
            }

            /* Start parsing remaining trigger text after closing
               angle bracket */
            startPtr = tmpPtr + 1;

            /* While there is text to parse */
            while(*startPtr != '\0')
            {
                startPtr = (UBYTE *)strchr((char *)startPtr, '[');

                if (!startPtr)
                {
                    break;
                }

                /* Move start pointer past opening square brace */
                ++startPtr;

                endPtr = (UBYTE *)strchr((char *)startPtr, ']');

                if (!endPtr)
                {
                    break;
                }

                /* Move end pointer back before the closing square brace */
                --endPtr;

                tmpPtr = (UBYTE *)strchr((char *)startPtr, ':');

                /* Must be an attribute name and value i.e. [somename:somevalue] */
                if (tmpPtr && startPtr < tmpPtr && tmpPtr < endPtr)
                {
                    /* Allocate memory for the attribute name */
                    szAttrName = BROWSER_malloc((size_t)(tmpPtr - startPtr + 1));

                    if (szAttrName)
                    {
                        /* Copy the attribute name */
                        memcpy((void *)szAttrName, (void *)startPtr, (size_t)(tmpPtr - startPtr));
                        *(szAttrName + (tmpPtr - startPtr)) = '\0';

                        /* Convert the name to upper case */
                        StringToUpper(szAttrName);

                        /* [name:xxx] or [n:xxx] */
                        if (!strcmp((char *)szAttrName, "NAME") ||
                            !strcmp((char *)szAttrName, "N"))
                        {
                            /* Check that we can pass this attribute back and
                               we don't already have it */
                            if (szName && !*szName)
                            {
                                *szName = URLDecodeString(tmpPtr + 1, (ULONG)(endPtr - tmpPtr));
                            }
                        }
                        /* [script:xxx] or [s:xxx] */
                        else if (!strcmp((char *)szAttrName, "SCRIPT") ||
                                 !strcmp((char *)szAttrName, "S"))
                        {
                            /* Check that we can pass this attribute back and
                               we don't already have it */
                            if (szScript && !*szScript)
                            {
                                *szScript = URLDecodeString(tmpPtr + 1, (ULONG)(endPtr - tmpPtr));
                            }
                        }
                        /* [expires:xxx] or [e:xxx] */
                        else if (!strcmp((char *)szAttrName, "EXPIRES") ||
                                 !strcmp((char *)szAttrName, "E"))
                        {
                            /* Check we don't already have this */
                            if (!bHaveExpiry)
                            {
                                if (ATVEFTriggerExpiryToNDSTime(tmpPtr + 1, (ULONG)(endPtr - tmpPtr),
                                    expiry) == OK)
                                {
                                    bHaveExpiry = TRUE;
                                }
                            }
                        }

                        /* Free attribute name */
                        BROWSER_free(szAttrName);
                        szAttrName = NULL;
                    }
                }
                /* Otherwise could be an optional checksum... so ignore.
                   NOTE: The optional checksum should appear at the end
                   of the trigger text however we'll be nice and
                   continue parsing if one is found before the end :) */

                /* Move past any text just parsed */
                startPtr = endPtr + 1;
            } /* While */
        }
    }

    return status;
}

/*****************************************************************************
*
* Function Name : MatchATVEFTriggerURL
* Description   : Determines whether two URLs are identical within the context
*                 of ATVEF trigger URLs i.e. any characters after and
*                 including parameter (?) or fragment (#) identifiers will be
*                 ignored.
*
* Parameters    : szUrlA - First URL
*                 szUrlB - Second URL
* Changes       :
* Returns       : BOOLEAN - TRUE if the URLs are identical; FALSE otherwise
*
*****************************************************************************/
static BOOLEAN MatchATVEFTriggerURL(UBYTE *szUrlA, UBYTE *szUrlB)
{
    BOOLEAN bMatch = FALSE;
    USHORT length1 = 0;
    USHORT length2 = 0;
    UBYTE *ptr = NULL;

    /* Must have two URLs to match */
    if (szUrlA && szUrlB)
    {
        /* Determine how many characters in the first URL
           to use for a match */
        for (ptr = szUrlA; *ptr != '\0'; ++length1, ++ptr)
        {
            if ((*ptr == '?') || (*ptr == '#'))
            {
                break;
            }
        }

        /* Determine how many characters in the second URL
           to use for a match */
        for (ptr = szUrlB; *ptr != '\0'; ++length2, ++ptr)
        {
            if ((*ptr == '?') || (*ptr == '#'))
            {
                break;
            }
        }

        /* If the valid portions of the URLs match */
        if ((length1 == length2) && (length1 != 0) &&
            !strncmp((char *)szUrlA, (char *)szUrlB, (size_t)length1))
        {
            /* Set the match flag */
            bMatch = TRUE;
        }
    }

    return bMatch;
}

/*****************************************************************************
*
* Function Name : ATVEFTriggerExpiryToNDSTime
* Description   : Converts an ATVEF trigger expiry string to an NDS_TIME
*                 structure.  The following formats are supported:
*
*                    1. yyyymmddThhmmss
*                    2. yyyymmddThhmm
*                    3. yyyymmdd
*
* Parameters    : outTime - Pointer to an NDS_TIME structure to store the
*                           the converted time
*                 inTime  - Pointer to the start of an ATVEF trigger expiry
*                           string
*                 length  - Length of expiry string to convert
* Changes       :
* Returns       : STATUS - OK if successfull, ERROR otherwise
*
*****************************************************************************/
static STATUS ATVEFTriggerExpiryToNDSTime(UBYTE *inTime, ULONG length, NDS_TIME *outTime)
{
    STATUS status = ERROR;
    UBYTE *strPtr = inTime;
    USHORT i = 0;

    /* Buffer for string conversions */
    UBYTE buffer[8];

    /* For extracting expiry date */
    UBYTE month = 0, day = 0, hours = 0, minutes = 0, seconds = 0;
    USHORT year = 0;

    /* Need an input string to parse that meets the minimum length
       (i.e. 8, yyyymmdd) and a structure to store the converted date */
    if (inTime && length >= MIN_ATVEF_EXPIRY_DATE_LENGTH && outTime)
    {
        strPtr = inTime;

        /* Extract the year, yyyy */
        for (i = 0; i < 4; i++)
        {
            buffer[i] = *(strPtr++);
        }
        buffer[i] = '\0';
        year = (USHORT)atoi((char *)buffer);

        /* Extract the month, mm */
        for (i = 0; i < 2; i++)
        {
            buffer[i] = *(strPtr++);
        }
        buffer[i] = '\0';
        month = (UBYTE)atoi((char *)buffer);

        /* Extract the day, dd */
        for (i = 0; i < 2; i++)
        {
            buffer[i] = *(strPtr++);
        }
        buffer[i] = '\0';
        day = (UBYTE)atoi((char *)buffer);

        /* Must have at least 4 characters after any T seperator i.e. Thhmm */
        if (((strPtr + MIN_ATVEF_EXPIRY_TIME_LENGTH) < (inTime + length)) && (*(strPtr++) == 'T'))
        {
            /* Extract the hours, hh */
            for (i = 0; i < 2; i++)
            {
                buffer[i] = *(strPtr++);
            }
            buffer[i] = '\0';
            hours = (UBYTE)atoi((char *)buffer);

            /* Extract the minutes, mm */
            for (i = 0; i < 2; i++)
            {
                buffer[i] = *(strPtr++);
            }
            buffer[i] = '\0';
            minutes = (UBYTE)atoi((char *)buffer);

            /* Check for seconds to convert */
            if ((strPtr + 2) <= (inTime + length))
            {
                /* Extract seconds, ss */
                for (i = 0; i < 2; i++)
                {
                    buffer[i] = *(strPtr++);
                }
                buffer[i] = '\0';
                seconds = (UBYTE)atoi((char *)buffer);
            }
        }

        /* Calculate and set the total number of seconds */
        outTime->mutc = (ULONG)((hours * 60 * 60) + (minutes * 60) + seconds);

        /* Calculate and set the Modified Julian Date */
        /* Standard formula from document EN 300 468 V 1.3.1 1998 */
        year -= 1900;
        i = (month == 1 || month == 2) ? 1 : 0;
        outTime->mjd = (USHORT)(14956 + day + ((year - i) * 365.25) + ((month + 1 + (i * 12)) * 30.6001));

        status = OK;
    }

    return status;
}

/*****************************************************************************
*
* Function Name : HasTimeExpired
* Description   : Determines whether a given UTC time has expired.
*
* Parameters    : expiry - Pointer to an NDS_TIME structure that holds the
*                          time to evaluate
* Changes       :
* Returns       : BOOLEAN - TRUE if expired, FALSE otherwise
*
*                 NOTE: This routine will return FALSE if the current time
*                       cannot be determined
*
*****************************************************************************/
static BOOLEAN HasTimeExpired(NDS_TIME *inTime)
{
    BOOLEAN bExpired = FALSE;
    NDS_TIME *curTime = NULL;

    if (inTime)
    {
        curTime = APIPseudoMalloc(sizeof(NDS_TIME));

        if (curTime)
        {
            if (APIGetUtcNdsCurrentTime(curTime) == OK)
            {
                if (curTime->mjd > inTime->mjd ||
                    ((curTime->mjd == inTime->mjd) && (curTime->mutc > inTime->mutc)))
                {
                    bExpired = TRUE;
                }
            }
            APIPseudoFree(curTime);
            curTime = NULL;
        }
    }

    return bExpired;
}
#endif /* ATVEF_TRIGGERS_SUPPORTED */
