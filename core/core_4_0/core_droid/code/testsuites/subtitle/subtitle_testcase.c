/****************************Copyright (c) 2010  : NDS******************** 
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name        	: NDS Core Droid
*  Task/Module Name	    : Subtitle
*  File Name			: subtitle_testcase.c
*  Author        		: Daniel Rex P
*  Originated           : 14/07/2010
*
*  Description          : Subtitle test cases
*
*************************************************************************/

/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apievent.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "apigui.h"
#include "apisienq.h" 

/* Intermodule includes */
#include "coredbg.h"
#include "core_cfg.h"

/* Intramodule includes */
#include "suite_subtitle.h"

/* Static variables */
static ULONG f_testcase_id = 0;

/* Function declaration */
void DROID_CORE_SubtitleCallback(ULONG event, void *payload);

/*lint -e628*/
/*******************************************************************************
*
*  Function Name :  DROID_CORE_SubtitleCallback
*
*  Description   :  Callback function to get the events from CORE.  
*                  
*
*  Parameters    :  [IN] ULONG event, events from core. 
*                   [IN] void *payload, pointer to payload containing 
*                                       graphic obj type
*
*  Changes       :  None.
*
*  Returns       :  None.
*
*******************************************************************************/
void DROID_CORE_SubtitleCallback(ULONG event, void *payload)
{   
    DROID_EVENT event_droid;
    PL_GRAPHIC_OBJECT_DISPLAY *graphic_object_display 
                                        = (PL_GRAPHIC_OBJECT_DISPLAY *)payload;
    
    if(event == EV_GRAPHIC_OBJECT_DISPLAY)
    {
        event_droid.testcase_id = f_testcase_id;
        
        /* Check for the graphic object type */
        if( (graphic_object_display->go_type == SUBTITLE) || 
            (graphic_object_display->go_type == SUBTITLE_CANVAS))
        {
            event_droid.status = OK;
            APISendSelfEvent(EV_DROID_TEST_RESULT, 
                             &event_droid, 
                             sizeof(event_droid));
        }
        else
        {
            event_droid.status = NOT_OK;
            APISendSelfEvent(EV_DROID_TEST_RESULT, 
                             &event_droid, 
                             sizeof(event_droid));
        }
        
        Droid_SetTestCallback(NULL);
    }
}


/*lint -e717*/
/*******************************************************************************
*
*  Function Name :  Subtitle_TestCase_1
*
*  Description   :  To test enabling of subtitle in service with no subtitle 
*                   data.  
*                   [PRE CONDITION]: Service without subtitle data should be tuned.
*                   [POST CONDITION]: NONE.
*
*  Parameters    :  [IN] ULONG testcase_id, gives test case id.
*
*  Changes       :  None.
*
*  Returns       :  status - OK / NOT_OK.
*
******************************************************************************/
STATUS Subtitle_TestCase_1(ULONG testcase_id)
{
    XCONNECTION xconn_tuner;
    STATUS      status = OK;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Subtitle_TestCase_1", 
                "TestCase_ID : %d", testcase_id));
    do
    {
        /* Enabling DV3 config params */        
        status = APISetCoreConfigParam(ENABLE_INTERACTIVE_APPS_SUBTITLES,(void *)TRUE);
        if (OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_1", 
                        "APISetCoreConfigParam : ENABLE_INTERACTIVE_APPS_SUBTITLES - Failed, Status : %d", status));
            status = NOT_OK;
            
            break;
        }

        /* Enabling DV3 config params */
        status = APISetCoreConfigParam(INTERACTIVE_APP_RUNNING,(void *)TRUE);
        if (OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_1", 
                        "APISetCoreConfigParam : INTERACTIVE_APP_RUNNING - Failed, Status : %d", status));
            status = NOT_OK;
            
            break;
        }

        /* To get the XCONNECTION */
        status = APIGetXConnectionByType(&xconn_tuner, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_1", 
                        "APIGetXConnectionByType - Failed, Status : %d", status));
            status = NOT_OK;
            
            break;
        }

        /* To disable the subtitles */
        status = APIDisplaySubtitles(FALSE, xconn_tuner);
        if (OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_1", 
                        "APIDisplaySubtitles : Disable - Failed, Status : %d", status));
            status = NOT_OK;
            
            break;
        }

        /* To enable the subttiles */
        status = APIDisplaySubtitles(TRUE, xconn_tuner);
        if (OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Subtitle_TestCase_1", 
                        "APIDisplaySubtitles : Enable - Failed, Status : %d", status));
            status = OK;
            
            break;
        }
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Subtitle_TestCase_1", 
                "Status : %d", status));

    return(status);
}


/*******************************************************************************
*
*  Function Name :  Subtitle_TestCase_2
*
*  Description   :  To test enabling of subtitle in service with subtitle 
*                   data.
*                   [PRE CONDITION]: Service with subtitle data should be tuned.
*                   [POST CONDITION]: NONE. 
*
*  Parameters    :  [IN] ULONG testcase_id, gives test case id.
*
*  Changes       :  None.
*
*  Returns       :  status - OK / NOT_OK / 10000.
*
******************************************************************************/
STATUS Subtitle_TestCase_2(ULONG testcase_id)
{
    XCONNECTION xconn_tuner;
    STATUS      status = OK;
        
    f_testcase_id = testcase_id;

    /* Callback register */
    Droid_SetTestCallback(DROID_CORE_SubtitleCallback);

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Subtitle_TestCase_2", 
                "TestCase_ID : %d", testcase_id));
    do
    {
        /* Enabling DV3 config params */        
        status = APISetCoreConfigParam(ENABLE_INTERACTIVE_APPS_SUBTITLES,(void *)TRUE);
        if (OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_2", 
                        "APISetCoreConfigParam : ENABLE_INTERACTIVE_APPS_SUBTITLES - Failed, Status : %d", status));
            status = NOT_OK;
            break;
        }

        /* Enabling DV3 config params */
        status = APISetCoreConfigParam(INTERACTIVE_APP_RUNNING,(void *)TRUE);
        if (OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_2", 
                        "APISetCoreConfigParam : INTERACTIVE_APP_RUNNING - Failed, Status : %d", status));
            status = NOT_OK;
            break;
        }

        /* To get the XCONNECTION */
        status = APIGetXConnectionByType(&xconn_tuner, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_2", 
                        "APIGetXConnectionByType - Failed, Status : %d", status));
            status = NOT_OK;
            break;
        }

        /* To disable the subtitles */
        status = APIDisplaySubtitles(FALSE, xconn_tuner);
        if (OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_2", 
                        "APIDisplaySubtitles : Disable - Failed, Status : %d", status));
            status = NOT_OK;
            break;
        }

        /* To enable the subttiles */
        status = APIDisplaySubtitles(TRUE, xconn_tuner);
        if (OK !=   status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_2", 
                        "APIDisplaySubtitles : Enable - Failed, Status : %d", status));
            status = NOT_OK;
            break;
        }
    }while(0);

    if(status == OK)
    {
        status = 60000; /* wait time (mSecs) for the droid framework to get the result */
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Subtitle_TestCase_2", 
                        "Status : %d", status));
    
    return(status);
}


/*******************************************************************************
*
*  Function Name :  Subtitle_TestCase_3
*
*  Description   :  Testing the functionality of APINumSubtitleLangs and
*                   APISubtitleLang in service with subtitle data.
*                   [PRE CONDITION]: Service with subtitle data should be tuned.
*                   [POST CONDITION]: NONE.
*
*  Parameters    :  [IN] ULONG testcase_id, gives test case id.
*
*  Changes       :  None.
*
*  Returns       :  status - OK / NOT_OK.
*
******************************************************************************/
STATUS Subtitle_TestCase_3(ULONG testcase_id)
{
    XCONNECTION xconn_tuner;
    STATUS      status = OK;
    SERVICE_REF service_reference;
    SERVICE_STATUS service;
    USHORT language_count = 0;
    ISO639 language = {{0}};
    
            
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Subtitle_TestCase_3", 
                "TestCase_ID : %d", testcase_id));

    do
    {
        /* To get the XCONNECTION details */
        status = APIGetXConnectionByType(&xconn_tuner, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_3", 
                        "APIGetXConnectionByType - Failed, Status : %d", status));
            status = NOT_OK;            
            break;
        }

        /* To get the SERVICE_REF and SERVICE_STATUS details */
        status = APICurrentServiceStatus(&service_reference, &service, xconn_tuner);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_3", 
                        "APICurrentServiceStatus - Failed, Status : %d", status));
            status = NOT_OK;
            break;
        }

        /* To get the number of subtitle languages in a particular service */
        status = APINumSubtitleLangs(&service_reference, &language_count, xconn_tuner);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_3", 
                        "APINumSubtitleLangs - Failed, Status : %d", status));
            status = NOT_OK;
            break;
        }

        if(language_count > 0)
        {
            /* To get the language code of a paticular language */
            status = APISubtitleLang(&service_reference, 0, &language, xconn_tuner);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_3", 
                            "APISubtitleLang - Failed, Status : %d", status));
                status = NOT_OK;
                break;
            }
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Subtitle_TestCase_3", 
                        "APISubtitleLang - Language code[%c%c%c]", 
                        language.lang[0], language.lang[1], language.lang[2]));
        }
        else
        {
            status = NOT_OK;
        }
        
    }while(0);
       
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Subtitle_TestCase_3", 
                        "Status : %d", status));
    
    return(status);
}

/*******************************************************************************
*
*  Function Name :  Subtitle_TestCase_4
*
*  Description   :  Testing the functionality of APINumSubtitleLangs
*                   in service without subtitle data.
*                   [PRE CONDITION]: Service without subtitle data should be tuned.
*                   [POST CONDITION]: NONE.
*
*  Parameters    :  [IN] ULONG testcase_id, gives test case id.
*
*  Changes       :  None.
*
*  Returns       :  status - OK / NOT_OK.
*
******************************************************************************/
STATUS Subtitle_TestCase_4(ULONG testcase_id)
{
    XCONNECTION xconn_tuner;
    STATUS      status = OK;
    SERVICE_REF service_reference;
    SERVICE_STATUS service;
    USHORT language_count = 0;   
    
            
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Subtitle_TestCase_4", 
                "TestCase_ID : %d", testcase_id));

    do
    {
        /* To get the XCONNECTION details */
        status = APIGetXConnectionByType(&xconn_tuner, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_4", 
                        "APIGetXConnectionByType - Failed, Status : %d", status));
            status = NOT_OK;
            
            break;
        }
        
        /* To get the SERVICE_REF and SERVICE_STATUS details */
        status = APICurrentServiceStatus(&service_reference, &service, xconn_tuner);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_4", 
                        "APICurrentServiceStatus - Failed, Status : %d", status));
            status = NOT_OK;
            break;
        }

        /* To get the number of subtitle languages in a particular service */
        status = APINumSubtitleLangs(&service_reference, &language_count, xconn_tuner);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_4", 
                        "APINumSubtitleLangs - Failed, Status : %d", status));
            status = NOT_OK;
            break;
        }

        if(language_count > 0)
        {
            status = NOT_OK;
        }
        
    }while(0);
       
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Subtitle_TestCase_4", 
                        "Status : %d", status));
    
    return(status);
}


/*******************************************************************************
*
*  Function Name :  Subtitle_TestCase_5
*
*  Description   :  Testing the functionality of 
*                   APIEnquireCurrentSubtitleLanguage in service with subtitle
*                   data.
*                   [PRE CONDITION]: Service with subtitle data should be tuned.
*                   [POST CONDITION]: NONE.
*                   
*  Parameters    :  [IN] ULONG testcase_id, gives test case id.
*
*  Changes       :  None.
*
*  Returns       :  status - OK / NOT_OK.
*
******************************************************************************/
STATUS Subtitle_TestCase_5(ULONG testcase_id)
{
    XCONNECTION xconn_tuner;
    STATUS      status = OK;
    ISO639      lang_code;
    LANG_PREF   lang_preference;
        
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Subtitle_TestCase_5", 
                 "TestCase_ID : %d", testcase_id));

    do
    {
        /* Gets the XCONNECTION details */
        status = APIGetXConnectionByType(&xconn_tuner, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_5", 
                "APIGetXConnectionByType - Failed, Status : %d", status));
            status = NOT_OK;
            break;
        }

        /* Gets the Language preference level and language code for the XCONNECTION */
        status = APIEnquireCurrentSubtitleLanguage(&lang_preference, &lang_code, xconn_tuner);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_5", 
                        "APIEnquireCurrentSubtitleLanguage - Failed, Status : %d", status));
            status = NOT_OK;
            break;
        }
            
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Subtitle_TestCase_5", 
                        "APIEnquireCurrentSubtitleLanguage - Language code[%c%c%c]", 
                        lang_code.lang[0], lang_code.lang[1], lang_code.lang[2]));
                            
    }while(0);
       
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Subtitle_TestCase_5", 
                        "Status : %d", status));
    
    return(status);
}   

/*******************************************************************************
*
*  Function Name :  Subtitle_TestCase_6
*
*  Description   :  Testing the functionality of 
*                   APIEnquireCurrentSubtitleLanguage in service with no subtitle
*                   data.
*                   [PRE CONDITION]: Service without subtitle data should be tuned.
*                   [POST CONDITION]: NONE.
*                   
*
*  Parameters    :  [IN] ULONG testcase_id, gives test case id.
*
*  Changes       :  None.
*
*  Returns       :  status - OK / NOT_OK.
*
******************************************************************************/
STATUS Subtitle_TestCase_6(ULONG testcase_id)
{
    XCONNECTION xconn_tuner;
    STATUS      status = NOT_OK;
    ISO639      lang_code;
    LANG_PREF   lang_preference;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Subtitle_TestCase_6", 
                "TestCase_ID : %d", testcase_id));

    do
    {
        /* Gets the XCONNECTION details */
        status = APIGetXConnectionByType(&xconn_tuner, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_6", 
                        "APIGetXConnectionByType - Failed, Status : %d", status));
            status = NOT_OK;
            break;
        }

        /* Gets the Language preference level and language code for the XCONNECTION */
        status = APIEnquireCurrentSubtitleLanguage(&lang_preference, &lang_code, xconn_tuner);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Subtitle_TestCase_6", 
                        "APIEnquireCurrentSubtitleLanguage: expected output=-1 and actual output=%d", status));
            status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_6", 
                        "APIEnquireCurrentSubtitleLanguage: expected output=-1 and actual output=%d", status));
             status = NOT_OK;
        }

    }while(0);
       
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Subtitle_TestCase_6", 
                        "Status : %d", status));
    
    return(status);
}   

/*******************************************************************************
*
*  Function Name :  Subtitle_TestCase_7
*
*  Description   :  Testing the functionality of APISetSubtitlePreferenceLanguage
*                   in service with subtitle data.
*                   [PRE CONDITION]: Service with subtitle data should be tuned.
*                   [POST CONDITION]: NONE.
*                   
*
*  Parameters    :  [IN] ULONG testcase_id, gives test case id.
*
*  Changes       :  None.
*
*  Returns       :  status - OK / NOT_OK.
*
******************************************************************************/
STATUS Subtitle_TestCase_7(ULONG testcase_id)
{
    XCONNECTION xconn_tuner;
    STATUS      status = OK;
    SERVICE_REF service_reference;
    SERVICE_STATUS service;
    USHORT language_count = 0;
    ISO639 language, lang_code;
    
            
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Subtitle_TestCase_7", 
                "TestCase_ID : %d", testcase_id));

    do
    {
        /* To get the XCONNECTION details */
        status = APIGetXConnectionByType(&xconn_tuner, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_7", 
                        "APIGetXConnectionByType - Failed, Status : %d", status));
            status = NOT_OK;
            
            break;
        }

        /* To get the SERVICE_REF and SERVICE_STATUS details */
        status = APICurrentServiceStatus(&service_reference, &service, xconn_tuner);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_7", 
                        "APICurrentServiceStatus - Failed, Status : %d", status));
            status = NOT_OK;
            break;
        }

        /* To get the number of subtitle languages in a particular service */
        status = APINumSubtitleLangs(&service_reference, &language_count, xconn_tuner);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_7", 
                        "APINumSubtitleLangs - Failed, Status : %d", status));
            status = NOT_OK;
            break;
        }

        if(language_count > 0)
        {
            /* To get the language code of a paticular language */
            status = APISubtitleLang(&service_reference, 0, &language, xconn_tuner);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_7", 
                            "APISubtitleLang - Failed, Status : %d", status));
                status = NOT_OK;
                break;
            }
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Subtitle_TestCase_7", 
                            "Language code from APISubtitleLang: [%c%c%c]", 
                            language.lang[0], language.lang[1], language.lang[2]));
            
            
            /* Sets the given language to the given preference level */
            status = APISetSubtitlePreferenceLanguage(PREF1_LANG, &language);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_7", 
                           "APISetSubtitlePreferenceLanguage - Failed, Status : %d", status));
                status = NOT_OK;
                break;
            }
    
            /* Gets the language code corresponding to the Preference level */
            status = APIEnquireSubtitlePreferenceLanguage(PREF1_LANG, &lang_code);
            if(OK != status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_7", 
                           "APIEnquireSubtitlePreferenceLanguage - Failed, Status : %d", status));
                status = NOT_OK;
                break;
            }
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Subtitle_TestCase_7", 
                            "Language code from APIEnquireSubtitlePreferenceLanguage: [%c%c%c]", 
                            lang_code.lang[0], lang_code.lang[1], lang_code.lang[2]));

            /* Comparing the language code Set and the Language code obatined for
               a particular preference level*/
            if((language.lang[0] == lang_code.lang[0])&&
               (language.lang[1] == lang_code.lang[1])&&
               (language.lang[2] == lang_code.lang[2]))
            {
                status = OK;
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Subtitle_TestCase_7", 
                           "Matching language code, Status : %d", status));
            
            }
            else
            {
                status = NOT_OK;
                DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_7", 
                            "Language code doesn't match, Status : %d", status));
            }
        }    
        else
        {
           status = NOT_OK;
        }

    }while(0);
       
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Subtitle_TestCase_7", 
                        "Status : %d", status));
    
    return(status);
}

/*******************************************************************************
*
*  Function Name :  Subtitle_TestCase_8
*
*  Description   :  To test enabling of subtitle in service with subtitle 
*                   data where it is already enabled.  
*                   [PRE CONDITION]: Service with subtitle data should be tuned.
*                   [POST CONDITION]: NONE.
*
*  Parameters    :  [IN] ULONG testcase_id, gives test case id.
*
*  Changes       :  None.
*
*  Returns       :  status - OK / NOT_OK.
*
******************************************************************************/
STATUS Subtitle_TestCase_8(ULONG testcase_id)
{
    XCONNECTION xconn_tuner;
    STATUS      status = OK;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Subtitle_TestCase_8", 
                "TestCase_ID : %d", testcase_id));
    do
    {
        /* Enabling DV3 config params */        
        status = APISetCoreConfigParam(ENABLE_INTERACTIVE_APPS_SUBTITLES,(void *)TRUE);
        if (OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_8", 
                        "APISetCoreConfigParam : ENABLE_INTERACTIVE_APPS_SUBTITLES - Failed, Status : %d", status));
            status = NOT_OK;
            
            break;
        }

        /* Enabling DV3 config params */
        status = APISetCoreConfigParam(INTERACTIVE_APP_RUNNING,(void *)TRUE);
        if (OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_8", 
                        "APISetCoreConfigParam : INTERACTIVE_APP_RUNNING - Failed, Status : %d", status));
            status = NOT_OK;
            
            break;
        }

        /* To get the XCONNECTION */
        status = APIGetXConnectionByType(&xconn_tuner, XCONNTYPE_LIVE_VIEWING);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_8", 
                        "APIGetXConnectionByType - Failed, Status : %d", status));
            status = NOT_OK;
            
            break;
        }

        /* Adding delay of 3 seconds(100 ticks = 1 sec) for resolving timing  
         * issues (Brief description of the problem: Sometimes the XCONNECTION 
         * STATE was in PENDING, due to which the condition check in  
         * ActionActivateSubtitles and ActionDeactivateSubtitles was failing, now 
         * delay is added so that the XCONNECTION STATE will be in RUNNING)*/ 
        OSTimeDly(300);

        /* To disable the subtitles */
        status = APIDisplaySubtitles(FALSE, xconn_tuner);
        if (OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_8", 
                        "APIDisplaySubtitles : Disable - Failed, Status : %d", status));
            status = NOT_OK;
            
            break;
        }

        /* Adding delay of 3 seconds(100 ticks = 1 sec) for resolving timing  
         * issues (Brief description of the problem: Sometimes the XCONNECTION 
         * STATE was in PENDING, due to which the condition check in  
         * ActionActivateSubtitles and ActionDeactivateSubtitles was failing, now 
         * delay is added so that the XCONNECTION STATE will be in RUNNING)*/ 
        OSTimeDly(300);

        /* To enable the subttiles */
        status = APIDisplaySubtitles(TRUE, xconn_tuner);
        if (OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "Subtitle_TestCase_8", 
                        "APIDisplaySubtitles : Enable - Failed, Status : %d", status));
            status = NOT_OK;
            
            break;
        }

        status = APIDisplaySubtitles(TRUE, xconn_tuner);
        if (OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Subtitle_TestCase_8", 
                        "APIDisplaySubtitles : Enable - Failed, Status : %d", status));
            status = OK;
			
			break;
        }
        else
        {
            status = NOT_OK;
        }
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "Subtitle_TestCase_8", 
                "Status : %d", status));

    return(status);
}  










