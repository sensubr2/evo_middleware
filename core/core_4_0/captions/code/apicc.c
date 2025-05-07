/****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*                        
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  Captions
*  File Name           :  apicc.c
*  Author              :  Galen Joseph NDSUK
*  Originated          :  18 May 2005
*
*  Description         :  Exposes public API closed caption functions
*
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.17  $$Author:   parsonsn  $$Date:   Apr 11 2007 14:54:54  $
*
****************************************************************************/

/* General includes */
#include <stdarg.h>
#include "type.h"
#include "xt_t048.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h" 
#include "hdifront.h" 
#include "device.h"

/* API includes */
#include "apitype.h" 
#include "apisvm.h"
#include "apihdtv.h"
#include "apigui.h"
#include "apicc.h"

/* Intermodule includes*/
#include "coretask.h"
#include "database.h"
#include "mhcmwif.h"
#include "ca_core.h"
#include "dbmevent.h"
#include "svmevent.h"
/*#include "xtvtypes.h"*/
#include "svmccaps.h"
#include "notifctl.h"
#include "ccdebug.h"
#include "coredbg.h"

/* Intramodule includes*/
#include "cctypes.h"
#include "gfxwrap.h"
#include "ccstate.h"
#include "ccfont.h"




/**********************************************************************
    Core functions for Closed captions
 **********************************************************************/

/* *********************************************************************
    Public API functions for Closed captions
 **********************************************************************/

/***************************************************************************
 Function Name  : APICCaptionSelectionMode
 Description    : Defines the mode by which the caption service is selected
 Pre            : 
 Post           : 
 Parameters:    : selection_mode - type of CC_SERVICE_SELECTION
 Global Effects : 
 Returns:       : OK - no errors
                  ERROR -  error posting event
                  ILLEGAL_PARAMETER - out of bounds parameter
 ***************************************************************************/
STATUS APICCaptionSelectionMode(CC_SERVICE_SELECTION  selection_mode)
{
    STATUS status = OK;
    CC_SERVICE_SELECTION  s_mode = selection_mode;

    CoreDebug("APICCaptionSelectionMode(): selection_mode %d", selection_mode);

    switch(s_mode)
    {
        case CC_SELECT_BY_SERVICE:
        case CC_SELECT_BY_LANGUAGE:
        case CC_SELECT_BY_ID_ONLY:
        case CC_SELECT_BY_DTVLA_LANG:

            if(OSQEasyPost((void*)&s_mode, sizeof(CC_SERVICE_SELECTION), SVM_EV_QUEUE, 
                    OSGetTaskID(), SVM_TASK, SVM_EV_CC_SELECTION_MODE) != OS_NO_ERR)
            {
                status = ERROR;
            }
            else
            {
            }
            break;
        default:
            status = ILLEGAL_PARAMETER;
            break;
    }
    return status;    
}

#if 0
/***************************************************************************
 Function Name  : APICCaptionLangPreference
 Description    : Sets the Closed Caption language preferences within Service Monitor
 Pre            : 
 Post           : 
 Parameters:    : pref_level - CC_LANGUAGE_PREF
                  language - ISO639 language string
                  easy_read_set - CC_EASY_READ
 Global Effects : 
 Returns:       : OK - no errors
                  ERROR -  error posting event
 ***************************************************************************/
STATUS APICCaptionLangPreference(CC_LANGUAGE_PREF pref_level, ISO639 language, CC_EASY_READ easy_read_set)
{
    STATUS status = OK;
    SVM_PL_CC_LANGUAGE_PREFS  lpref;

    CoreDebug("APICCaptionLangPreference(): pref_level %d, language %c%c%c, easy_read_set %d",
            pref_level, language.lang[0], language.lang[1], language.lang[2], easy_read_set);

    switch (pref_level)
    {
        case CC_LANG_PREF1:
        case CC_LANG_PREF2:
        case CC_LANG_PREF3:
        case CC_LANG_PREF4:
        case CC_LANG_PREF5:  
        case CC_LANG_PREF6:
            break;
        default:
            status = ILLEGAL_PARAMETER;
            break;
    }
    
    switch (easy_read_set)
    {
        case CC_EASY_READ_OFF:
        case CC_EASY_READ_ON:
        case CC_EASY_READ_UNKNOWN:
            break;
        default:
            status = ILLEGAL_PARAMETER;
            break;
    }

    /* do not test language option */
    
    if(status == OK)
    {
        lpref.pref_level = pref_level;
        lpref.language = language;
        lpref.easy_read_set = easy_read_set;
        CoreDebug("APICCaptionLangPreference: Notifying SVM_EV_CC_LANGUAGE_PREFS to SVM_Q");
        if(OSQEasyPost((void*)&lpref, sizeof(SVM_PL_CC_LANGUAGE_PREFS), SVM_EV_QUEUE, 
                OSGetTaskID(), SVM_TASK, SVM_EV_CC_LANGUAGE_PREFS) != OS_NO_ERR)
        {
            status = ERROR;
        }
    }
    return status;    
}


 /***************************************************************************
 Function Name  : APICCaptionEnquirePrefLang
 Description    : Gets the Closed Caption language preferences within Service Monitor
 Pre            : 
 Post           : 
 Parameters:    : pref_level - CC_LANGUAGE_PREF
                  language - ISO639 language string
                  easy_read_set - CC_EASY_READ
 Global Effects : 
 Returns:       : OK - no errors
                  ILLEGAL_PARAMETER - null output parameters or out of bounds parameter
 ***************************************************************************/
STATUS APICCaptionEnquirePrefLang(CC_LANGUAGE_PREF pref_level,  ISO639 * language,  CC_EASY_READ * easy_read_set)
{
    STATUS status = OK;

    CoreDebug("APICCaptionEnquirePrefLang(): pref_level %d", pref_level);

    switch (pref_level)
    {
        case CC_LANG_PREF1:
        case CC_LANG_PREF2:
        case CC_LANG_PREF3:
        case CC_LANG_PREF4:
        case CC_LANG_PREF5:  
        case CC_LANG_PREF6:
            break;
        default:
            status = ILLEGAL_PARAMETER;
            break;
    }
    
    if(status == OK)
    {
        status = smccEnquirePrefLang(pref_level,  language,  easy_read_set);
    }    
    return status;
}

#endif
 /***************************************************************************
 Function Name  : APICCaptionSelectService
 Description    : Select the caption service ID to filter and decode
 Pre            : 
 Post           : 
 Parameters:    : service_ID - service ID
                  service_type - type of service (CC_SERVICE_TYPE)
 Global Effects : 
 Returns:       : OK - no errors
                  ERROR -  error posting event
 ***************************************************************************/
STATUS APICCaptionSelectService(UBYTE service_ID, CC_SERVICE_TYPE service_type)
{
    STATUS status = OK;
    SVM_PL_SELECT_CAPTION_SERVICE payload;

    CoreDebug("APICCaptionSelectService(): service_ID %d, service_type %d", service_ID, service_type);
    switch(service_type)
    {
        case CC_SERVICE_608:
        case CC_SERVICE_708:
        case CC_SERVICE_608LA:
        case CC_SERVICE_DISABLED:        
            break;
        default:
            status = ILLEGAL_PARAMETER;
            break;
    }

    if(status == OK)
    {
        payload.service_ID = service_ID;
        payload.service_type = service_type;
        payload.set_mode = CC_SET_SERVICE_CURRENT;
        CoreDebug("APICCaptionSelectService: Notifying SVM_EV_CC_SET_SERVICE to SVM_Q");
        if(OSQEasyPost((void*)&payload, sizeof(SVM_PL_SELECT_CAPTION_SERVICE), SVM_EV_QUEUE, 
                OSGetTaskID(), SVM_TASK, SVM_EV_CC_SET_SERVICE) != OS_NO_ERR)
        {
            status = ERROR;
        }
    }
    return status;
}


 /***************************************************************************
 Function Name  : APICCaptionSelectDefaults
 Description    : Select the default caption service ID to filter and decode (608 or 708)
 Pre            : 
 Post           : 
 Parameters:    : service_ID - service ID
                  service_type - type of service (CC_SERVICE_TYPE)
 Global Effects : 
 Returns:       : OK - no errors
                  ERROR -  error posting event
 ***************************************************************************/
STATUS APICCaptionSelectDefaults(UBYTE service_ID, CC_SERVICE_TYPE service_type)
{
    STATUS status = OK;
    SVM_PL_SELECT_CAPTION_SERVICE payload;

    CoreDebug("APICCaptionSelectDefaults(): service_ID %d, service_type %d", service_ID, service_type);

    switch(service_type)
    {
        case CC_SERVICE_608:
        case CC_SERVICE_708:
        case CC_SERVICE_608LA:
        case CC_SERVICE_DISABLED:        
            break;
        default:
            status = ILLEGAL_PARAMETER;
            break;
    }

    if(status == OK)
    {
        payload.service_ID = service_ID;
        payload.service_type = service_type;
        payload.set_mode = CC_SET_SERVICE_DEFAULT;

        CoreDebug("APICCaptionSelectDefaults: Notifying SVM_EV_CC_SET_SERVICE to SVM_Q");

        if(OSQEasyPost((void*)&payload, sizeof(SVM_PL_SELECT_CAPTION_SERVICE), SVM_EV_QUEUE, 
                OSGetTaskID(), SVM_TASK, SVM_EV_CC_SET_SERVICE) != OS_NO_ERR)
        {
            status = ERROR;
        }
    }
    return status;    
    
}
#if 0
 /***************************************************************************
 Function Name  : APICCaptionNumServices
 Description    : Returns number of closed caption services present
 Pre            : 
 Post           : 
 Parameters:    : num_services  - number of closed caption services present
 Global Effects : 
 Returns:       : OK - no errors
                  ILLEGAL_PARAMETER - Null input parameter
 ***************************************************************************/
STATUS APICCaptionNumServices(USHORT * num_services)
{
    CoreDebug("APICCaptionNumServices(): num_services 0x%08x", num_services);

    return smccNumServices(num_services);
}


 /***************************************************************************
 Function Name  : APICCaptionEnquireServiceDesc
 Description    : Returns the closed caption service descriptor for index
 Pre            : 
 Post           : 
 Parameters:    : index  (< service_count returned in APICCaptionNumServices)
                  service_desc (CC_SERVICE_DESC *)
 Global Effects : 
 Returns:       : OK - no errors
                  ILLEGAL_PARAMETER - null output parameters or out of bounds parameter
 ***************************************************************************/
 STATUS APICCaptionEnquireServiceDesc(USHORT index, CC_SERVICE_DESC * service_desc)
{
    STATUS status = ILLEGAL_PARAMETER;
    
    CoreDebug("APICCaptionEnquireServiceDesc(): index %d, service_desc 0x%08x", index, service_desc);

    if((service_desc != NULL) && (index < CC_SERVS_MAX_EV))
    {
        status = smccEnquireServiceDesc(index, service_desc);
    }
    return status;    
}


/***************************************************************************
 Function Name  : APICCaptionEnquireCurrentService
 Description    : Returns the current closed caption service
 Pre            : 
 Post           : 
 Parameters:    : service_desc (CC_SERVICE_DESC *)
 Global Effects : 
 Returns:       : OK - no errors
                  ILLEGAL_PARAMETER - null input pointer as argument
 ***************************************************************************/
 STATUS APICCaptionEnquireCurrentService(CC_SERVICE * service)
{
    STATUS status = ILLEGAL_PARAMETER;

    CoreDebug("APICCaptionEnquireCurrentService(): service 0x%08x", service);

    if(service != NULL)
    {
        status = smccEnquireCurrentService(service);
    }
    return status;    
}


/***************************************************************************
 Function Name  : APICCaptionGetConfigParams
 Description    : Gets current overrides from closed caption rendering.
 Pre            : 
 Post           : 
 Parameters:    : params Closed Caption override params
 Global Effects : 
 Returns:       : OK - no errors
                  ERROR -  error in posting
 ***************************************************************************/
STATUS APICCaptionGetConfigParams(APICC_CONFIG_PARAMS * params)
{
    STATUS status = ILLEGAL_PARAMETER;
    
    CoreDebug("APICCaptionGetConfigParams(): params 0x%08x", params);

    if(params != NULL)
    {
        (void) CCS_ClientGraphics_GetDisplayAttributes(params);
        status = OK;
    }

    return status;
}

/*********************************************************************
 * Function: APICCaptionSetConfigParam
 * (formerly APISetClosedCaptionConfigParam() )
 * Description: Set overrides for closed caption rendering
 *
 * Returns:
 *		OK
 *		ERROR
 *
 * Parameters:
 *		APICC_CONFIG_PARAMS      IN : Closed Caption override params
 *********************************************************************/
STATUS APICCaptionSetConfigParam(APICC_CONFIG_PARAMS * params)
{
    STATUS status = ILLEGAL_PARAMETER;

    CoreDebug("APICCaptionSetConfigParam(): params 0x%08x", params);

    if(params != NULL)
    {
        (void) CCS_ClientGraphics_SetDisplayAttributes(params);
        status = OK;
    }

    return status;
}
#endif

/***************************************************************************
 Function Name  : APICCaptionDisplayEnable
 Description    : Called to enable or disable the display of captions.
 Pre            : 
 Post           : 
 Parameters:    : bDisplayOn  if bDisplayOn == TRUE, show Captions, else hide captions
                  xconnection (not currently used)
 Global Effects : 
 Returns:       : OK - no errors
 ***************************************************************************/
STATUS APICCaptionDisplayEnable(BOOLEAN bDisplayOn, XCONNECTION xconnection)
{
    CoreDebug("APICCaptionDisplayEnable(): bDisplayOn %d, xconnection %d", bDisplayOn, xconnection);

    return smccDisplayEnable(bDisplayOn, xconnection);
}

#if 0
/***************************************************************************
 Function Name  : APICCaptionGetDisplayEnable
 Description    : Get the state (enable or disable) the display of closed captions.
 Pre            : 
 Post           : 
 Parameters:    : xconnection (not currently used)
 Global Effects : 
 Returns:       : the state of the CC display 
 ***************************************************************************/
BOOLEAN APICCaptionGetDisplayEnable(XCONNECTION xconnection)
{
    CoreDebug("APICCaptionGetDisplayEnable(): xconnection %d", xconnection);

    return smccEnquireDisplayEnable(xconnection);
}

#endif

/****************************************************************************
 *
 *  Function Name : APICCaptionSetFonts
 *  Description   : Sets the fonts that closed captions must use for display.
 *                  The CORE_FONTS passes in this structure are automatically
 *                  registered for use with the CORE GUI font engine.
 *                  
 *  Arguments In  : default_font        The default font style 
 *                   
 *  Modifies      : Internal list of CC font mappings.
 *
 *  Returns       : OK      Fonts accepted.
 *                  ERROR   One or more fonts were not accepted or missing.
 *    
 ******************************************************************************/
 STATUS APICCaptionSetFont(CORE_FONT *default_font)
{
    STATUS status = ILLEGAL_PARAMETER;
    CC_FONT_CFG cc_def_font = {0};
    
    if (default_font != NULL)
    {
        cc_def_font.font = default_font;
        cc_def_font.cc_font_num = 1;
        cc_def_font.size_mode = 0;
        cc_def_font.point_size = default_font->font_ptr.bm_font->lines;
   
        CCSetFont(&cc_def_font);
        status = OK;
    }

    return status;
}

#if 0

/***************************************************************************
 *  Function Name  : APICCaptionEnquireCurrentService
 *  Description       : Retrieves the current closed caption languages found in the stream.
 *                     
 *  Pre                 : 
 *  Post               : 
 *  Parameters:     : [out] - num_langs - number of languages found in stream 
 *                                 (0 <= num_langs < SVM_CC_L10_LANGS_MAX_NR)
 *                        [out] - languages - array giving languages found in stream
 *                            (array allocated by caller)
 *  Modifies         : 
 *  Returns         : OK       Good return
 *                      ILLEGAL_PARAMETER - Null input parameter
 * 
 ***************************************************************************/
STATUS APICCaptionGetCurrentLangs(USHORT* num_langs, ISO639 languages[SVM_CC_LANGS_MAX_NR])
{
#ifdef CAPTIONS_DTVLA_USED
    return smccGetCurrentLangs(num_langs, languages) ;    
#else
    return ERROR;
#endif
}
#endif


