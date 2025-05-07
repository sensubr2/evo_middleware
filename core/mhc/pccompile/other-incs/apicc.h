/*****************************************************************************
*  Copyright (c) 1995 - 2004  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in NDS Limited 
*  and may not be used except in accordance with the terms of the licence that you 
*  have entered into with NDS Limited. 
*  Use of this material without an express licence from NDS Limited shall be an  
*  infringement of copyright and any other intellectual property rights that may
*  be incorporated with this material.
******************************************************************************
*
*  Project Name        :  MediaHighway Core
*  Task/Module Name    :  API Closed Captions
*  File Name           :  apicc.h
*  Author              :  Galen Joseph
*  Originated          :  09/05/2005
*
*  Description         :  Types and API functions used for configuration 
*                      :  and control of closed captions.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.13  $$Author:   parsonsn  $$Date:   Aug 03 2007 15:09:00  $
******************************************************************************/

#ifndef API_CC_H_INCLUDED
#define API_CC_H_INCLUDED


typedef enum apicc_pen_size
{
    APICC_PEN_SIZE_SMALL,
    APICC_PEN_SIZE_STANDARD,
    APICC_PEN_SIZE_LARGE,
    APICC_PEN_SIZE_AUTO = 0xff
} APICC_PEN_SIZE;

typedef enum apicc_font
{
    APICC_FONT_0,
    APICC_FONT_1,
    APICC_FONT_2,
    APICC_FONT_3,
    APICC_FONT_4,
    APICC_FONT_5,
    APICC_FONT_6,
    APICC_FONT_7,
    APICC_FONT_AUTO = 0xFF
} APICC_FONT;

typedef enum apicc_colour
{
    APICC_COLOUR_WHITE,
    APICC_COLOUR_BLACK,
    APICC_COLOUR_RED,
    APICC_COLOUR_GREEN,
    APICC_COLOUR_BLUE,
    APICC_COLOUR_YELLOW,
    APICC_COLOUR_MAGENTA,
    APICC_COLOUR_CYAN,
    APICC_COLOUR_AUTO = 0xFF
} APICC_COLOUR;

typedef enum apicc_opacity
{
    APICC_OPACITY_SOLID,
    APICC_OPACITY_FLASHING,
    APICC_OPACITY_TRANSLUCENT,
    APICC_OPACITY_TRANSPARENT,
    APICC_OPACITY_AUTO = 0xFF
} APICC_OPACITY;

typedef enum apicc_border_style
{
    APICC_BORDER_NONE,
    APICC_BORDER_RAISED,
    APICC_BORDER_DEPRESSED,
    APICC_BORDER_UNIFORM,
    APICC_BORDER_DROP_SHADOW_LEFT,
    APICC_BORDER_DROP_SHADOW_RIGHT,
    APICC_BORDER_AUTO = 0xFF
} APICC_BORDER_STYLE;

typedef struct apicc_config_param
{
    APICC_PEN_SIZE ePenSize;
    APICC_FONT eCurrentFont;
    APICC_COLOUR eBackgroundColour;
    APICC_COLOUR eForegroundColour;
    APICC_COLOUR eWindowColour;
    APICC_OPACITY eBackgroundOpacity;
    APICC_OPACITY eForegroundOpacity;
    APICC_OPACITY eWindowOpacity;
    APICC_BORDER_STYLE eBorderStyle;
} APICC_CONFIG_PARAMS;


/**
 CC_SELECT_BY_SERVICE    Use the chosen service id and service type until 
                         service change when it will revert to default.
 CC_SELECT_BY_LANGUAGE   Select the service by language preferences
 CC_SELECT_BY_ID_ONLY    Select by ID with default to 708. 
                         Use 608 if 708 not present and 608 is present.
 CC_SELECT_BY_DTVLA_LANG Select service on basis of DTV-LA language
*/
typedef enum
{
    CC_SELECT_BY_SERVICE, 
    CC_SELECT_BY_LANGUAGE,
    CC_SELECT_BY_DTVLA_LANG,
    CC_SELECT_BY_ID_ONLY
} CC_SERVICE_SELECTION;

/**
 CC_SERVICE_708	        Defines service type conforming with EIA-708-B
 CC_SERVICE_608	        Defines service type conforming with EIA-608-B
 CC_SERVICE_608LA	    Defines service type conforming with DTV-LA
 CC_SERVICE_DISABLED	Do not select closed captions
*/
typedef enum  
{
    CC_SERVICE_608 =0, 
    CC_SERVICE_708,
    CC_SERVICE_608LA,
    CC_SERVICE_DISABLED
} CC_SERVICE_TYPE;

typedef enum  
{
    CC_LANG_PREF1 =0, 
    CC_LANG_PREF2,
    CC_LANG_PREF3,
    CC_LANG_PREF4,
    CC_LANG_PREF5,  
    CC_LANG_PREF6
} CC_LANGUAGE_PREF;

/** 
Screen aspect format descriptor
 CC_ASPECT_UNKNOWN	Screen format unknown
 CC_ASPECT_4_3	Standard screen format (4:3)
 CC_ASPECT_16_9	Wide screen format (16:9)
*/

typedef enum 
{
    CC_ASPECT_4_3,
    CC_ASPECT_16_9,
    CC_ASPECT_UNKNOWN 
} CC_ASPECT_RATIO;


/**
 CC_EASY_READ_OFF	Normal text 
 CC_EASY_READ_ON	Text for less able readers
 CC_EASY_READ_UNKNOWN	Setting unknown
*/
typedef enum 
{
    CC_EASY_READ_OFF, 
    CC_EASY_READ_ON,
    CC_EASY_READ_UNKNOWN
} CC_EASY_READ;


/**
 CC_SET_SERVICE_CURRENT set the current service until the next service change
 CC_SET_SERVICE_DEFAULT set the default service (selected on service change)
*/
typedef enum
{
    CC_SET_SERVICE_CURRENT,  
    CC_SET_SERVICE_DEFAULT  
} CC_SET_SERVICE_DEF;

/**
This enumerated type is used to indicate the type of CC service IDs detected in the stream
 SVM_CC_SERVICE_NONE	No closed caption services detected
 SVM_CC_SERVICE_708	    A service of type CC_SERVICE_708 detected
 SVM_CC_SERVICE_608	    A service of type CC_SERVICE_608 detected
 SVM_CC_SERVICE_608LA	A service of type DTVLA-608 detected
 SVM_CC_SERVICE_BOTH	A service of type CC_SERVICE_608 detected and 
                        service of type CC_SERVICE_708 detected.
*/
typedef enum svm_pl_cc_services_type
{
    SVM_CC_SERVICE_NONE,
    SVM_CC_SERVICE_708,
    SVM_CC_SERVICE_608,
    SVM_CC_SERVICE_608LA,
    /* type BOTH ONLY used for non-LA projects where 608 and 708 may be present (but no 608LA) */
    SVM_CC_SERVICE_BOTH
} SVM_PL_CC_SERVICE_TYPE;

/**
  This enum defines each DTV-LA style language (null, Spanish, English, original, Portuguese)
*/
typedef enum svm_pl_cc_l10_services_lang
{
    SVM_CC_L10_SERVICE_NUL = 0x00,
    SVM_CC_L10_SERVICE_SPA = 0x01,
    SVM_CC_L10_SERVICE_ENG = 0x02,
    SVM_CC_L10_SERVICE_ORI = 0x04,
    SVM_CC_L10_SERVICE_POR = 0x08
} SVM_PL_CC_L10_SERVICES_LANG;

/**
This struct defines the payload of services found 
for the event SVM_EV_CC_SERVICES_FOUND
*/
typedef struct svm_pl_cc_services_found
{
    SVM_PL_CC_SERVICE_TYPE    services;

    SVM_PL_CC_L10_SERVICES_LANG langs;

} SVM_PL_CC_SERVICES_FOUND;

/**
The structure describes the service. 
 language	    ISO 639 language descriptors
 service_ID	The CC service ID
 service_type	The CC service type
 easy_read	    Describes whether the caption content is tailored to meet 
                the needs of beginning readers
 aspect_ratio	Describes the screen format.   When set to CC_ASPECT_4_3 
                defines 4:3 format or, optionally, centred within a 16:9 format.
                When set to CC_ASPECT_16_9 defines 16:9 format
*/
typedef struct cc_service
{
    ISO639           language; 
    UBYTE            service_ID;       
    BOOLEAN          display_enabled;
    CC_SERVICE_TYPE  service_type;
    CC_EASY_READ     easy_read;
    CC_ASPECT_RATIO  aspect_ratio;
} CC_SERVICE;

/**
The structure  describes the service descriptor. 
 language	ISO 639 language descriptors
 service_ID	The CC service ID
 service_type	The CC service type: 0x00 = line-21 (608) captions. 0x01 = ATSC (708) captions
 easy_read	Describes whether the caption content is tailored to meet the needs of beginning readers 0 off , 1 = on
 aspect_ratio	Describes the screen format.   When set to CC_ASPECT_4_3 defines 4:3 format or, optionally, centred within a 16:9 format
  When set to CC_ASPECT_16_9 defines 16:9 format
*/
typedef struct cc_service_desc 
 {
    ISO639          language;
    UBYTE           service_ID;       
    CC_SERVICE_TYPE service_type;
    CC_EASY_READ    easy_read;
    CC_ASPECT_RATIO aspect_ratio;
 } CC_SERVICE_DESC;

typedef struct cc_font_cfg
{
    CORE_FONT *font;
    UBYTE cc_font_num;
    UBYTE size_mode;
    UBYTE point_size;
} CC_FONT_CFG;

/**
describes language preferences and easy read preferences
*/
typedef struct {
    ISO639 language;
    CC_EASY_READ easy_read_set;
} CC_LANG_PREF;

/** the maximum service descriptors */
#define CC_SERVS_MAX        16

/** maximum 708 service IDs when mode is CC_SELECT_BY_ID_ONLY */
#define CC_SERV_MAX_708     6

/** maximum 608 CC_IDs when mode is CC_SELECT_BY_ID_ONLY */
#define CC_SERV_MAX_608     4

/** default 708 service ID */
#define CC_SERVICE_DEFAULT_708 1
/** default 608 service ID */
#define CC_SERVICE_DEFAULT_608 1

/* maximum closed caption languages the core can handle */
#define CC_LANGS_MAX_NR 5u
/*
        DTV defaults values, DTV-LA will override these
*/
#ifdef DTVLA_API
/* default service type (CC_SERVICE_TYPE) */
#define CC_SERVICE_TYPE_DEFAULT CC_SERVICE_608LA

/* maximum number of language preferences */
#define CC_MAX_LAN_PREFS    2

/* default ISO639 language */
#define CC_LANGUAGE_DEFAULT "spa"

#else
/* default service type (CC_SERVICE_TYPE) */
#define CC_SERVICE_TYPE_DEFAULT CC_SERVICE_708

/* maximum number of language preferences */
#define CC_MAX_LAN_PREFS    6

/* default ISO639 language */
#define CC_LANGUAGE_DEFAULT "eng"

#endif


typedef struct
{
    CC_LANGUAGE_PREF pref_level;
    ISO639 language;
    CC_EASY_READ easy_read_set;    
} SVM_PL_CC_LANGUAGE_PREFS;



typedef struct 
{
    UBYTE service_ID;    
    CC_SERVICE_TYPE service_type;
    CC_SET_SERVICE_DEF set_mode;
} SVM_PL_SELECT_CAPTION_SERVICE;



typedef struct
{
    CC_SERVICE_DESC sinfo;
    USHORT index;
    USHORT max_descs;
} SVM_PL_CC_SERVICE_DESCRIPTORS;


typedef struct
{
    SVM_PL_CC_SERVICES_FOUND services;
    UBYTE service_ID;       /* For CC=708, service id. For CC=608, line 21 field number */
} SVM_PL_SERVICES_FOUND;

/**
This struct defines the payload of services changed 
for the event EV_CC_LANGUAGE_CHANGE
*/
typedef struct pl_cc_language_change
{
    USHORT num_langs;
    ISO639 languages[CC_LANGS_MAX_NR];
} PL_CC_LANGUAGE_CHANGE;


/**********************************************************************
    Function declarations
 **********************************************************************/


/***************************************************************************
 Function Name  : APICCaptionSelectionMode
 Description    : sets the closed caption selection mode
 Pre            : 
 Post           : 
 Parameters:    : selection_mode - type of selection mode
 Global Effects : 
 Returns:       : OK
 ***************************************************************************/
STATUS APICCaptionSelectionMode(CC_SERVICE_SELECTION  selection_mode);


/***************************************************************************
 Function Name  : APICCaptionDisplayEnable
 Description    : Show or hide the Closed captions
 Pre            : 
 Post           : 
 Parameters:    : bDisplayOn - show or hide the CC
                  xconnection -  the x-connection handle
 Global Effects : 
 Returns:       : OK
 ***************************************************************************/
STATUS APICCaptionDisplayEnable(BOOLEAN bDisplayOn, XCONNECTION xconnection);

#if 0
/***************************************************************************
 Function Name  : APICCaptionGetDisplayEnable
 Description    : Get Closed Captions display state
 Pre            : 
 Post           : 
 Parameters:    : xconnection -  the x-connection handle
 Global Effects : 
 Returns:       : TRUE if display on, FALSE otherwise
 ***************************************************************************/
BOOLEAN APICCaptionGetDisplayEnable(XCONNECTION xconnection);
#endif
/***************************************************************************
 Function Name  : APICCaptionSelectService
 Description    : Select the caption service ID to filter and decode
 Pre            : 
 Post           : 
 Parameters:    : service_ID - CC SID
                  service_type -  CC service type
 Global Effects : 
 Returns:       : OK
 ***************************************************************************/
STATUS APICCaptionSelectService(UBYTE service_ID, CC_SERVICE_TYPE service_type);


/***************************************************************************
 Function Name  : APICCaptionSelectDefaults
 Description    : Select the default caption service ID and type
 Pre            : 
 Post           : 
 Parameters:    : service_ID - CC SID
                  service_type -  CC service type
 Global Effects : 
 Returns:       : OK
 ***************************************************************************/
STATUS APICCaptionSelectDefaults(UBYTE service_ID, CC_SERVICE_TYPE service_type);

#if 0
/***************************************************************************
 Function Name  : APICCaptionLangPreference
 Description    : sets the Closed caption language preferences
 Pre            : 
 Post           : 
 Parameters:    : pref_level - the preference level
                  language -  the language
                  easy_read_set - easy read on/off
 Global Effects : 
 Returns:       : OK
 ***************************************************************************/
STATUS APICCaptionLangPreference(CC_LANGUAGE_PREF pref_level,  ISO639 language,  CC_EASY_READ easy_read_set);


/***************************************************************************
 Function Name  : APICCaptionEnquirePrefLang
 Description    : gets the current subtitle language preferences for a preference level
 Pre            : 
 Post           : 
 Parameters:    : pref_level - the preference level
                  language -  struct allocated by caller to take result
                  easy_read_set - variable allocated by caller to take result (easy read on/off)
 Global Effects : 
 Returns:       : OK
 ***************************************************************************/
STATUS APICCaptionEnquirePrefLang(CC_LANGUAGE_PREF pref_level,  ISO639 * language,  CC_EASY_READ * easy_read_set);


/***************************************************************************
 Function Name  : APICCaptionNumServices
 Description    : retrieves the number of subtitle services that the 
                  Service Monitor is currently in the stream
 Pre            : 
 Post           : 
 Parameters:    : num_services - variable allocated by caller to take result
 Global Effects : 
 Returns:       : OK
 ***************************************************************************/
STATUS APICCaptionNumServices(USHORT * num_services);


/***************************************************************************
 Function Name  : APICCaptionEnquireServiceDesc
 Description    : Retrieves the caption service descriptor for index 
                  service_desc struct allocated by caller to take result
 Pre            : 
 Post           : 
 Parameters:    : index - zero based index to CC service descriptor
                  service_desc - struct allocated by caller to take result
 Global Effects : 
 Returns:       : OK
 ***************************************************************************/
 STATUS APICCaptionEnquireServiceDesc(USHORT index, CC_SERVICE_DESC * service_desc);


/***************************************************************************
 Function Name  : APICCaptionEnquireCurrentService
 Description    : Retrieves the current closed caption service.
 Pre            : 
 Post           : 
 Parameters:    : service - struct allocated by caller to take result
 Global Effects : 
 Returns:       : OK
 ***************************************************************************/
STATUS APICCaptionEnquireCurrentService(CC_SERVICE * service);


/***************************************************************************
 Function Name  : APICCaptionGetConfigParams
 Description    : Gets current overrides from closed caption rendering. 
 Pre            : 
 Post           : 
 Parameters:    : params - Closed Caption override params
 Global Effects : 
 Returns:       : OK
 ***************************************************************************/
STATUS APICCaptionGetConfigParams(APICC_CONFIG_PARAMS * params);


/***************************************************************************
 Function Name  : APICCaptionSetConfigParam
 Description    : Sets overrides for closed caption rendering. 
 Pre            : 
 Post           : 
 Parameters:    : params - Closed Caption override params
 Global Effects : 
 Returns:       : OK
 ***************************************************************************/
STATUS APICCaptionSetConfigParam(APICC_CONFIG_PARAMS * params);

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
extern STATUS APICCaptionSetFont(CORE_FONT *default_font);

#if 0
/****************************************************************************
 *
 *  Function Name : APICCaptionSetForegroundAreaTag
 *  Description   : Sets the foreground surface area tags
 *                  that the closed captioning engine should drawn upon.
 *                  The foreground and background must be of the same size
 *                  and shape.  They must be at least the size of the 
 *                  safe title area with a margin of safety.  
 *                  registered for use with the CORE GUI font engine.  
 *
 *                  See the SAFE_X, SAFE_Y, SAFE_... and CC_TEXT_X_MARGIN
 *                  constants for more infomation on safe title area bounds.
 *                  
 *  Arguments In  : x               The left screen offset for the surfaces.
 *                  y               The top screen offset for the surfaces.
 *                  width           The width of the surfaces.
 *                  height          The heightof the surfaces.
 *                  foreground_tag  The area tag for the foreground surface.
 *                   
 *  Modifies      : 
 *
 *  Returns       : OK      Success
 *                  ERROR   Parameter error.
 *    
 ******************************************************************************/
extern STATUS APICCaptionSetForegroundAreaTag(USHORT x, USHORT y, 
                                 USHORT width, USHORT height, 
                                 TAG foreground_tag);


/****************************************************************************
 *
 *  Function Name : APICCaptionSetBackgroundAreaTag
 *  Description   : Sets the background surface area tag
 *                  that the closed captioning engine should drawn into.
 *                  The foreground and background must be of the same size
 *                  and shape.  They must be at least the size of the 
 *                  safe title area with a margin of safety.  
 *                  registered for use with the CORE GUI font engine.  
 *
 *                  The background_tag is optional.  If not called, then
 *                  CC shall allocate its own background buffer for
 *                  compositing bitmaps before display.
 *
 *                  See the SAFE_X, SAFE_Y, SAFE_... and CC_TEXT_X_MARGIN
 *                  constants for more infomation on safe title area bounds.
 *                  
 *  Arguments In  : background_tag  The area tag for the background surface.
 *                   
 *  Modifies      : 
 *
 *  Returns       : OK      Success
 *                  ERROR   Parameter error.
 *    
 ******************************************************************************/
extern STATUS APICCaptionSetBackgroundAreaTag(TAG background_tag);
 




#define SVM_CC_LANGS_MAX_NR CC_LANGS_MAX_NR

/***************************************************************************
 *  Function Name  : APICCaptionGetCurrentLangs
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
extern STATUS APICCaptionGetCurrentLangs(USHORT* num_langs, ISO639 languages[SVM_CC_LANGS_MAX_NR]);


#endif
#endif


