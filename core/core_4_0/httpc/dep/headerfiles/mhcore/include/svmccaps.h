/************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svmccaps.h
*  Author              :  Galen Joseph
*  Originated          :  17/04/2005
*
*  Description         : Declare Closed Caption event handler functions
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.8  $$Author:   powerd  $$Date:   Sep 19 2006 17:34:02  $
*
******************************************************************************/

#ifndef _SVMCCAPS_HEADER
#define _SVMCCAPS_HEADER


/* type that contains SCID/PID and for A3 the ECM PID as well */
typedef struct
{
    USHORT es_pid;
#ifdef A3_TUNING
    USHORT ecm_pid;
#endif
} ES_PID;

typedef struct es_components
{
      ULONG stream_type;       /*(Video, Audio, Data, Aux)*/
      USHORT es_scid;
#ifdef A3_TUNING      
      USHORT ecm_pid;
#endif

} ES_COMPONENT;

/*******************************************************************************

typedef struct ClosedCaptionData 
Used to hold CC state data
selection_mode                       how to select a service 
selected_service                     currently selected service
user_default_service_708             default service id for 708
user_default_service_608             default service id for 608
caption_mode                         EIA standard (608 or 708) 
cc_servinfo[CC_SERVS_MAX]            data on available services
cc_lang_prefs[CC_MAX_LAN_PREFS]      user preferred languages
    
 ******************************************************************************/
typedef struct ClosedCaptionData 
{
    CC_SERVICE_SELECTION    selection_mode;
    CC_SERVICE              selected_service;
    UBYTE                   user_default_service_708;
    UBYTE                   user_default_service_608;
/* CQ 91469 - type dependent service ids */
    UBYTE                   user_selected_service_708;
    UBYTE                   user_selected_service_608;
    CC_SERVICE_TYPE         caption_mode;
    CC_LANG_PREF            cc_lang_prefs[ CC_MAX_LAN_PREFS ];
} CLOSED_CAPTIONS_DATA;

STATUS ActionSMCCSetService(void *p_payload);
STATUS ActionSMCCPresent(void *payload);
STATUS ActionSMCCNotPresent(void *payload);
STATUS ActionSMCCError(void *payload);
STATUS ActionSMCCCaptionMode(void *payload);
STATUS ActionSMCCSelectionMode(void *payload);
STATUS ActionSMCCPreferenceLanguage(void *payload);
STATUS ActionSMCCServicesFound(void *p_payload);
STATUS ActionSMCCResetSelectedService(void *p_payload);

STATUS smccSVMCC_Initialise(CC_SERVICE_SELECTION  s_mode);
STATUS smccEnquirePrefLang(CC_LANGUAGE_PREF pref_level,  ISO639 * language,  CC_EASY_READ * easy_read_set);
STATUS smccNumServices(USHORT * num_services);
STATUS smccEnquireServiceDesc(USHORT indx, CC_SERVICE_DESC * service_desc);
STATUS smccEnquireCurrentService(CC_SERVICE * service);
STATUS smccDisplayEnable(BOOLEAN bDisplayOn,XCONNECTION xconnection);
#if 0
STATUS smccGetCurrentLangs(USHORT* num_langs, ISO639 languages[SVM_CC_LANGS_MAX_NR]);
#endif
BOOLEAN smccEnquireDisplayEnable(XCONNECTION xconnection);
BOOLEAN smccIs708Displayed(XCONNECTION xconnection);
BOOLEAN smccIsVBIAllowed(XCONNECTION xconnection, BOOLEAN enable);

#ifdef HDTV
STATUS smccSetAspectRatio(ASPECT_RATIOS tAspectRatio, DISPLAY_MODE tDisplayFormat);
#endif

#endif


