#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

typedef  void* SYSTEMSTRING_Handle;
typedef USHORT  SYSTEMLANG_ISO639;
typedef USHORT  SYSTEMCOUNTRY_ISO3166;
typedef ULONG   SYSTEMTIME_TIMEDATE;

#define PREFS_NVRAM_FILE_HEADER_CRC_SIZE                 (4U)
#define PREFS_NVRAM_FILE_HEADER_VERSION_SIZE             (4U)
#define PREFS_NVRAM_FILE_HEADER_NUMBER_OF_TERMINALS_SIZE (4U)
#define PREFS_NVRAM_FILE_HEADER_SOFT_ID_SIZE             (4U)

#define PREFS_NVRAM_CRC_OFFSET                  (0U)

#define PREFS_NVRAM_VERSION_OFFSET              (PREFS_NVRAM_CRC_OFFSET +    \
                                                PREFS_NVRAM_FILE_HEADER_CRC_SIZE)

#define PREFS_NVRAM_NUMBER_OF_TERMINALS_OFFSET (PREFS_NVRAM_VERSION_OFFSET + \
                                                PREFS_NVRAM_FILE_HEADER_VERSION_SIZE)

#define PREFS_NVRAM_VALUES_OFFSET              (PREFS_NVRAM_NUMBER_OF_TERMINALS_OFFSET + \
                                                PREFS_NVRAM_FILE_HEADER_NUMBER_OF_TERMINALS_SIZE)

#define PREFS_NVRAM_FILE_HEADER_SIZE            PREFS_NVRAM_FILE_HEADER_CRC_SIZE +     \
                                                PREFS_NVRAM_FILE_HEADER_VERSION_SIZE + \
                                                PREFS_NVRAM_FILE_HEADER_NUMBER_OF_TERMINALS_SIZE )

typedef enum PREFS_API_DataTypeTag
{
    PREFS_API_DATA_TYPE_UNDEF =0,   /*!< @brief Undefined value. */
    PREFS_API_DATA_TYPE_UINT32,     /*!< @brief ULONG type. */
    PREFS_API_DATA_TYPE_LANG,       /*!< @brief SYSTEMLANG_ISO639 type. */
    PREFS_API_DATA_TYPE_STRING,     /*!< @brief SYSTEMSTRING_Handle type. */
    PREFS_API_DATA_TYPE_COUNTRY,  /*!< @brief  SYSTEMCOUNTRY_ISO3166 type. */
    PREFS_API_DATA_TYPE_SYSTEMTIME, /*!< @brief  SYSTEMTIME_TIMEDATE type. */
    PREFS_API_DATA_TYPE_LAST_VALUE  /*!< @brief Last value (for bounds checking). */
} PREFS_DATA_TYPE;

typedef enum
{
    PREFS_MODULE_CA = 0,
    PREFS_MODULE_RECORD,
    PREFS_MODULE_UI,
    PREFS_MODULE_ANYTIME,
    PREFS_MODULE_FAVLISTSNAME,
    PREFS_MODULE_CRC,
    PREFS_MODULE_VERSION,
    PREFS_MODULE_NUMBER_OF_PORTS,
    PREFS_MODULE_LANG,
    PREFS_MODULE_MODEM,
    PREFS_MODULE_TERMINAL,
    PREFS_MODULE_ACCOUNT,
    PREFS_MODULE_FAVS,
    PREFS_MODULE_FAVSLIST,
    PREFS_MODULE_FAVSGLOBAL,
    PREFS_MODULE_LOCKED,
    PREFS_MODULE_SESSION,
    PREFS_MODULE_SERVICE_LIST,
    PREFS_MODULE_NETWORK_SERVICES,
    PREFS_MODULE_CA_VAS_LIST,
    PREFS_MODULE_MAX
} PREFS_MODULE_ID;

typedef union
{
    ULONG               uint32_value;
    SYSTEMSTRING_Handle string_value;
    SYSTEMLANG_ISO639   lang_value;
    SYSTEMCOUNTRY_ISO3166   country_value;
    SYSTEMTIME_TIMEDATE time_value;
} PREFS_CACHE_ELEMENT;

typedef struct
{
    PREFS_DATA_TYPE         type;
    PREFS_MODULE_ID         module_id;
    USHORT                  property_id;
    PREFS_CACHE_ELEMENT     cache_value;
} PREFS_NVRAM_PROPERTY;

/*****************************************************************************/
/* Interface specific types                                                  */
/*****************************************************************************/

/**
 @brief CA object property identifiers
*/
typedef enum prefs_api_ca_propid
{
    PREFS_API_CA_PROPID_UNDEF                           =0U,
    /**<  Undefined value. */
    PREFS_API_CA_PROPID_UINT32_PIN_ON_PRE_WATERSHED_PLAYBACK                    =1U,
    /**<  Enumeration denoting whether a PIN is required to access playback
        of content with parental rating over a certain level before 9pm
        @see PREFS_API_CA_PinOnPreWatershedPlayback_Type */
    PREFS_API_CA_PROPID_UINT32_ONLINE_PIN                   =2U,
    /**<  Enumeration denoting whether to request a PIN before going online
        @see PREFS_API_CA_OnlinePin_Type */
    PREFS_API_CA_PROPID_UINT32_KEEP_PIN_NEEDED                  =4U,
    /**<  Enumeration denoting whether PIN confirmation is needed for item
     * mark with Keep flag @see PREFS_API_CA_KeepPinNeeded_Type */
    PREFS_API_CA_PROPID_UINT32_USER_RATING                                      =5U,
    /**<  Integer denoting clear stream rating if the smart card is removed*/
    PREFS_API_CA_PROPID_UINT32_PIN_TIME_4H_CALLBACK                             =6U,
    /**<  Enumeration denoting when the EPG should initiate the 4h PIN change callback */
    PREFS_API_CA_PROPID_UINT32_PIN_CALLBACK_HANDLE                              =7U,
    /**<  Enumeration denoting the handle for the 4h PIN change callback */
    PREFS_API_CA_PROPID_UINT32_PIN_ATTEMPT                                      =8U,
    /**<  Enumeration denoting the number of failed PIN entry attempts */
    PREFS_API_CA_PROPID_UINT32_PIN_NEED_CALLBACK                                =9U,
    /**<  Enumeration denoting whether the EPG needs to callback after a PIN change */
    PREFS_API_CA_PROPID_UINT32_PIN_RESTRICTIONS                                 =10U,
    /**<  Enumeration denoting wether PIN restrictions are enabled or not */
    PREFS_API_CA_PROPID_UINT32_PIN_CODE                                         =11U,
    /**<  Integer value of the PIN code. Null if not initialized. */
    PREFS_API_CA_PROPID_UINT32_STARTUP_PIN                                      =12U,
    /**<  Enumeration denoting whether to request a PIN at startup (PREFS_API_CA_Pin_Type). */ 
    PREFS_API_CA_PROPID_UINT32_PURCHASE_PIN                                     =13U,
    /**<  Enumeration denoting whether to request a PIN to purchase (PREFS_API_CA_Pin_Type). */
    PREFS_API_CA_PROPID_UINT32_USER_SETTINGS_PIN                                =14U,
    /**<  Enumeration denoting whether to request a PIN to acces to the user settings home page PREFS_API_CA_Pin_Type). */  
    PREFS_API_CA_PROPID_UINT32_STB_PIN_CODE                                     =15U,
    /**<  Integer denoting STB PIN Code  */
    PREFS_API_CA_PROPID_UINT32_ADULT_RATING                                     =16U,
    /**<  Integer denoting adult rating */
    PREFS_API_CA_PROPID_UINT32_PIN_FAILURE_COUNT                                =17U,
    /**<  Integer denoting number of failure to enter PIN code */
    PREFS_API_CA_PROPID_UINT32_HIDE_ADULT_TEXT                                  =18U,
    /**<  Enumeration denoting whether to hide or not adult titles until the PIN code associated with the adult right is entered @see PREFS_API_CA_HideAdultText_Type */
    PREFS_API_CA_PROPID_UINT32_ON_DEMAND_BUYING_PIN                             =19U,
    /**<  Enumeration denoting whether to use PIN or not to make a VOD purchase @see PREFS_API_CA_OnDemandBuyingPin_Type */
    PREFS_API_CA_PROPID_UINT32_BUYING_PIN                                       =20U,
    /**<  Integer value of the PIN code that controls purchases */
    PREFS_API_CA_PROPID_UINT32_MASTER_PIN                                       =21U,
    /**<  Integer denoting master pin code */
    PREFS_API_CA_PROPID_UINT32_VIEWING_PIN                                      =22U,
    /**<  Integer denoting viewing pin code */
    PREFS_API_CA_PROPID_UINT32_ADULT_PIN                                        =23U,
    /**<  Integer denoting adult pin code */     
    PREFS_API_CA_PROPID_UINT32_SETTINGS_PIN                                      =24U,
    /**<  Enumeration denoting settings pin code activation (PREFS_API_CA_Pin_Type) */
    PREFS_API_CA_PROPID_UINT32_SUBSCRIPTION_BUYING_PIN                           =25U,
    /**<  Enumeration denoting subscription buying pin code activation (PREFS_API_CA_Pin_Type) */
    PREFS_API_CA_PROPID_UINT32_FACTORY_RESET_PIN                               =26U,
    /**<  Enumeration denoting subscription buying pin code activation (PREFS_API_CA_Pin_Type). Use generic user profile APIs for GET/SET */
    PREFS_API_CA_PROPID_SYSTEMSTRING_MASTER_PIN_INSTANCE                           =27U,
    /**<  String denoting master pin instance. Use generic user profile APIs for GET/SET */
    PREFS_API_CA_PROPID_SYSTEMSTRING_VIEWING_PIN_INSTANCE                           =28U,
    /**<  String denoting viewing pin instance. Use generic user profile APIs for GET/SET */
    PREFS_API_CA_PROPID_SYSTEMSTRING_BUYING_PIN_INSTANCE                           =29U,
    /**<  String denoting buying pin instance. Use generic user profile APIs for GET/SET */
    PREFS_API_CA_PROPID_SYSTEMSTRING_ADULT_PIN_INSTANCE                           =30U,
    /**<  String denoting adult pin instance */
    PREFS_API_CA_PROPID_UINT32_ENABLED_SERVICES                                 =31U,
    /**<  Integer denoting name of the enabled services like, PPV, TVOD, SVOD, Linear Subscription */ 
    PREFS_API_CA_PROPID_UINT32_BLOCK_ADULT_CONTENT                                    =32U,
    /**<  Enumeration denoting whether to block adult content or not @see PREFS_API_CA_BlockAdultContent_Type */  
    PREFS_API_CA_PROPID_UINT32_OFFERID_LIST                                    =33U,
    /**<  Enumeration denoting value of offer id list */  
    PREFS_API_CA_PROPID_UINT32_PARENTAL_RATING_PIN                                 =34U,
    /**<  Enumeration denoting whether to request a PIN to view a content which exceeds parental control limit(PREFS_API_CA_Pin_Type). */
    PREFS_API_CA_PROPID_UINT32_LOCKED_SERVICE_PIN                                    =35U,
    /**<  Enumeration denoting whether to request a PIN to view a content which is from Locked service(PREFS_API_CA_Pin_Type). */
    PREFS_API_CA_PROPID_UINT32_DRMA_ACTIVATED                                   =36U,
    /**< Integer denoting if DRM Agent has been previously activated (2) or not (1) (PREFS_API_CA_DRMA_ACTIVATED_Type)*/
    PREFS_API_CA_PROPID_LAST_VALUE                                              =37U
    /**<  Last Value */
} PREFS_API_CA_PropId;


typedef enum prefs_api_lang_propid
{
    PREFS_API_LANG_PROPID_UNDEF                                 =0U,
    /**<  Undefined value. */
    PREFS_API_LANG_PROPID_ISO639_AUDIO                          =1U,
    /**<  Preferred language for the audio output */
    PREFS_API_LANG_PROPID_ISO639_SUBTITLE                       =2U,
    /**<  Preferred language for the subtitles */
    PREFS_API_LANG_PROPID_ISO639_SI                             =3U,
    /**<  Preferred language for the service information data */
    PREFS_API_LANG_PROPID_ISO639_UI                             =4U,
    /**<  Preferred language for the user interface */
    PREFS_API_LANG_PROPID_ISO639_SUBTITLE_SECONDARY             =5U,
    /**<  Preferred language for the secondary subtitles */
    PREFS_API_LANG_PROPID_ISO3166_COUNTRY                       =6U,
    /**<  Preferred countrycode */
    PREFS_API_LANG_PROPID_ISO639_SIDELOAD_AUDIO_LANGUAGE        =7U,
    /**<  Preferred language for the sideload audio language */
    PREFS_API_LANG_PROPID_ISO639_SIDELOAD_SUBTITLE_LANGUAGE     =8U,
    /**<  Preferred language for the sideload subtitle language.*/
    PREFS_API_LANG_PROPID_LAST_VALUE                            =9U
    /**<  Last Value */
} PREFS_API_Lang_PropId;


/*****************************************************************************/
/* Interface specific types                                                  */
/*****************************************************************************/

/**
 @brief Terminal object property identifiers
*/
typedef enum prefs_api_terminal_propid
{
    PREFS_API_TERMINAL_PROPID_UNDEF                                         =0U,
    /**<  Undefined value. */

    PREFS_API_TERMINAL_PROPID_UINT32_PICTURE_FORMAT                         =1U,
    /**<  Bitmask denoting the Picture Format mode @see PREFS_API_TERMINAL_PictureFormat */

    PREFS_API_TERMINAL_PROPID_UINT32_SECOND_LOCATION_PICTURE_FORMAT         =2U,
    /**<  Bitmask denoting the Picture Format mode for the second location @see PREFS_API_TERMINAL_PictureFormat */

    PREFS_API_TERMINAL_PROPID_UINT32_SCART_CONTROL                          =3U,
    /**<  Bitmask denoting the TV Scart Control mode @see PREFS_API_TERMINAL_VALUE_VIDEO_SCART_CONTROL */

    PREFS_API_TERMINAL_PROPID_UINT32_VIDEO_OUTPUT                           =4U,
    /**<  Bitmask denoting the TV Video Output Connector mode @see PREFS_API_TERMINAL_VALUE_VIDEO_OUTPUT */

    PREFS_API_TERMINAL_PROPID_UINT32_CONTRAST                               =5U,
    /**<  Bitmask denoting the Video Contrast mode @see PREFS_API_TERMINAL_VALUE_CONTRAST */

    PREFS_API_TERMINAL_PROPID_UINT32_AUDIO_OUTPUT                           =6U,
    /**<  Bitmask denoting the Audio Output type @see PREFS_API_TERMINAL_VALUE_AUDIO_OUTPUT */

    PREFS_API_TERMINAL_PROPID_UINT32_AUDIO_GAIN_LEVEL                       =7U,
    /**<  The audio output gain in the integer level scale ranging between 0 (silence) and 100 (highest gain
     * value that produces useful results). */

    PREFS_API_TERMINAL_PROPID_UINT32_OPTICAL_OUTPUT                         =8U,
    /**<  Bitmask denoting the Optical Output type @see PREFS_API_TERMINAL_VALUE_OPTICAL_OUTPUT */

    PREFS_API_TERMINAL_PROPID_UINT32_HD_RESOLUTION                          =9U,
    /**<  Bitmask denoting the High Definition Resolution type @see PREFS_API_TERMINAL_VideoResolution */

    PREFS_API_TERMINAL_PROPID_UINT32_OPTICAL_AUDIO_OUTPUT_DELAY             =10U,
        /**<  Integer denoting the Optical Audio Output Delay value. This must be between the min and max values returned
           by PREFS_API_TERMINAL_GetOpticalAudioOutputDelayBounds */

    PREFS_API_TERMINAL_PROPID_UINT32_RF_CHANNEL_NUMBER                      =11U,
    /**<  Integer denoting the RF Channel Number value. This must be between PREFS_API_TERMINAL_VALUE_RF_CHANNEL_NUMBER_MIN and
          PREFS_API_TERMINAL_VALUE_RF_CHANNEL_NUMBER_MAX @see PREFS_API_TERMINAL_VALUE_RF_CHANNEL_NUMBER */

    PREFS_API_TERMINAL_PROPID_UINT32_RF_OUTLET_POWER_SUPPLY                 =12U,
    /**<  Bitmask denoting the RF outlet power supply mode @see PREFS_API_TERMINAL_VALUE_RF_OUTLET_POWER_SUPPLY */

    PREFS_API_TERMINAL_PROPID_UINT32_AUTO_STANDBY                           =13U,
    /**<  Bitmask denoting the Auto Standby, @see PREFS_API_TERMINAL_VALUE_AUTO_STANDBY */

    PREFS_API_TERMINAL_PROPID_UINT32_HD_PICTURE_FORMAT                      =14U,
    /**<  Bitmask denoting the picture format preference for HD output @see PREFS_API_TERMINAL_PictureFormat */

    PREFS_API_TERMINAL_PROPID_UINT32_AUDIO_FORMAT                           =15U,
    /**<  Preferred Audio Format */

    PREFS_API_TERMINAL_PROPID_UINT32_VCR_SCART_CONTROL                      =16U,
    /**<  Bitmask denoting the VCR Scart Control mode @see PREFS_API_TERMINAL_VALUE_VIDEO_SCART_CONTROL */

    PREFS_API_TERMINAL_PROPID_UINT32_VCR_VIDEO_OUTPUT                       =17U,
    /**<  Bitmask denoting the VCR Video Output Connector mode @see PREFS_API_TERMINAL_VALUE_VIDEO_OUTPUT */

    PREFS_API_TERMINAL_PROPID_UINT32_EXT_SCART_CONTROL                      =18U,
    /**<  Bitmask denoting the TV Extended Scart Control mode @see PREFS_API_TERMINAL_VALUE_VIDEO_EXT_SCART_CONTROL */

    PREFS_API_TERMINAL_PROPID_UINT32_STARTUP_TERMINAL_MODE_ON_POWER_ON      =19U,
    /**<  Value denoting the startup terminal mode on power on @see PREFS_API_TERMINAL_VALUE_STARTUP_TERMINAL_MODE */

    PREFS_API_TERMINAL_PROPID_UINT32_STARTUP_TERMINAL_MODE_ON_KEY_PRESS     =20U,
    /**<  Value denoting the startup terminal mode on key press @see PREFS_API_TERMINAL_VALUE_STARTUP_TERMINAL_MODE */

    PREFS_API_TERMINAL_PROPID_UINT32_STARTUP_TERMINAL_MODE_ON_WAKEUP_ALARM  =21U,
    /**<  Value denoting the startup terminal mode on wakeup alarm @see PREFS_API_TERMINAL_VALUE_STARTUP_TERMINAL_MODE */

    PREFS_API_TERMINAL_PROPID_UINT32_HDMI_AUDIO_FORMAT_OUTPUT               =22U,
    /**<  The audio format output setting on HDMI */

    PREFS_API_TERMINAL_PROPID_UINT32_POWER_SAVE_MODE                        =23U,
    /**<  Enumaration denoting the power save mode, @see PREFS_API_TERMINAL_VALUE_POWER_SAVE */

    PREFS_API_TERMINAL_PROPID_UINT32_POWER_SAVE_START_PERIOD1_HOURS         =24U,
    /**<  Start time for the passive standby window -> period 1, hours */

    PREFS_API_TERMINAL_PROPID_UINT32_POWER_SAVE_START_PERIOD1_MINUTES       =25U,
    /**<  Start time for the passive standby window -> period 1, minutes */

    PREFS_API_TERMINAL_PROPID_UINT32_POWER_SAVE_END_PERIOD1_HOURS           =26U,
    /**<  End time for the passive standby window -> period 1, hours */

    PREFS_API_TERMINAL_PROPID_UINT32_POWER_SAVE_END_PERIOD1_MINUTES         =27U,
    /**<  End time for the passive standby window -> period 1, minutes */

    PREFS_API_TERMINAL_PROPID_UINT32_PREFERED_OUTPUT_TYPE                   =28U,
    /**<  Enumaration denoting the prefered output type, @see PREFS_API_TERMINAL_OutputType */

    PREFS_API_TERMINAL_PROPID_UINT32_HD_PICTURE_ASPECT_RATIO                =29U,
    /**<  Bitmask denoting the picture aspect ratio preference for HD output @see PREFS_API_TERMINAL_AspectRatio */

    PREFS_API_TERMINAL_PROPID_UINT32_SD_PICTURE_ASPECT_RATIO                =30U,
    /**<  Bitmask denoting the picture aspect ratio preference for SD output @see PREFS_API_TERMINAL_AspectRatio */

    PREFS_API_TERMINAL_PROPID_UINT32_3D_MODE                                =31U,
    /**<  3D mode @see PREFS_API_TERMINAL_3DMode */

    PREFS_API_TERMINAL_PROPID_UINT32_DEFAULT_STANDBY                        =32U,
    /**<  Enumaration denoting the default stand-by value, @see PREFS_API_TERMINAL_Value_Default_Standby */

    PREFS_API_TERMINAL_PROPID_UINT32_AUTOMATIC_STANDBY_MODE                 =33U,
    /**<  Enumaration denoting the automatic stand-by value, @see PREFS_API_TERMINAL_Value_Automatic_Standby_Mode */

    PREFS_API_TERMINAL_PROPID_UINT32_INACTIVITY_PERIOD                      =34U,
    /**<  Integer denoting the inactivity period time in minutes */

    PREFS_API_TERMINAL_PROPID_UINT32_SD_AUDIO_OUTPUTS_STATE                 =35U,
    /**<  Enumaration to enable or mute SD audio outputs, @see PREFS_API_TERMINAL_AudioOutputsState */

    PREFS_API_TERMINAL_PROPID_UINT32_HD_AUDIO_OUTPUTS_STATE                 =36U,
    /**<  Enumaration to enable or mute HD audio outputs, @see PREFS_API_TERMINAL_AudioOutputsState */

    PREFS_API_TERMINAL_PROPID_UINT32_SPDIF_AUDIO_OUTPUTS_STATE              =37U,
    /**<  Enumaration to enable or mute SPDIF audio outputs, @see PREFS_API_TERMINAL_AudioOutputsState */

    PREFS_API_TERMINAL_PROPID_UINT32_SCART_SWITCHING_MODE                   =38U,
    /**<  Enumeration denoting the TV Scart Slow Switching mode @see PREFS_API_TERMINAL_Value_Video_Scart_Switching_Mode */

    PREFS_API_TERMINAL_PROPID_UINT32_HDMI_AUDIO_OUTPUT_DELAY                =39U,
    /**<  Integer denoting the HDMI Audio Output Delay value. This must be between the min and max values returned
          by PREFS_API_TERMINAL_GetHdmiAudioOutputDelayBounds */

    PREFS_API_TERMINAL_PROPID_UINT32_PICTURE_TRANSFORM_TO_4_3               =40U,
    /**<  Enumeration denoting Aspect ratio transformation applied to video for 4:3 TV devices @see PREFS_API_TERMINAL_PictureFormat */

    PREFS_API_TERMINAL_PROPID_UINT32_PICTURE_TRANSFORM_TO_16_9              =41U,
    /**<  Enumeration denoting Aspect ratio transformation applied to video for 16:9 TV devices @see PREFS_API_TERMINAL_PictureFormat */

    PREFS_API_TERMINAL_PROPID_UINT32_FP_MAIN_DISPLAY_LUMINOSITY             =42U,
    /**<  Integer denoting the main display luminosity value. This must be between the min and max values returned
          by PREFS_API_GetPropUint32Range() function */

    PREFS_API_TERMINAL_PROPID_UINT32_STARTUP_TERMINAL_MODE_ON_CLIENT_RESET  =43U,
    /**<  Value denoting the startup terminal mode on key press @see PREFS_API_TERMINAL_VALUE_STARTUP_TERMINAL_MODE */

    PREFS_API_TERMINAL_PROPID_SYSTEMSTRING_FRIENDLY_NAME                    =44U,
    /**<  Systemstring representing the friendly name of the CPE. */

    PREFS_API_TERMINAL_PROPID_UINT32_ANALOGUE_HD_RESOLUTION                 =45U,
    /**<  Enumeration representing the HD resolution of the analogue HD video output. @see PREFS_API_TERMINAL_AnalogueHDResolution_Type */

    PREFS_API_TERMINAL_PROPID_UINT32_UGW_AUTOMATIC_STANDBY_MODE             =46U,
    /**<  Enumeration representing the automatic standby mode of the gateway. @see PREFS_API_TERMINAL_UgwAutomaticStandbyMode_Type */

    PREFS_API_TERMINAL_PROPID_UINT32_UGW_DEFAULT_STANDBY                    =47U,
    /**<  Enumeration representing the standby mode of the gateway. @see PREFS_API_TERMINAL_UgwGatewayDefaultStandby_Type */

    PREFS_API_TERMINAL_PROPID_UINT32_FP_CLOCK_FORMAT                        =48U,
    /**<  Enumeration denoting the front panel clock display format @see PREFS_API_TERMINAL_Fp_Clock_Format */

    PREFS_API_TERMINAL_PROPID_UINT32_HD_COLOR_MODE                          =49U,
    /**<  Enumeration denoting the HD color mode @see PREFS_API_TERMINAL_HdColorMode */

    PREFS_API_TERMINAL_PROPID_UINT32_REBOOT_REASON                          =50U,
    /**<  Enumeration denoting the reboot reason @see PREFS_API_TERMINAL_ReebootReason */

    PREFS_API_TERMINAL_PROPID_UINT32_DATE_FORMAT                           = 51U,
    /**<  Enumeration denoting the date format @see PREFS_API_TERMINAL_Date_Format  */

    PREFS_API_TERMINAL_PROPID_UINT32_UPM_SYNC                               =52U,
    /**<  Enumeration denoting wether UPN synchronization is allowed or not */

    PREFS_API_TERMINAL_PROPID_UINT32_HOME_TS_FREQUENCY                      =53U,
    /**<  Integer denoting the home TS frequency */

    PREFS_API_TERMINAL_PROPID_UINT32_HOME_TS_MODULATION                     =54U,
    /**<  Enumeration denoting the home TS modulation @see PREFS_API_TERMINAL_HomeTsModulation */

    PREFS_API_TERMINAL_PROPID_UINT32_HOME_TS_SYMBOL_RATE                    =55U,
    /**<  Integer denoting the home TS symbol rate */

    PREFS_API_TERMINAL_PROPID_UINT32_ASPECT_RATION_CTRL                     =56U,
    /**<  Enumeration denoting the aspect ratio control @see PREFS_API_TERMINAL_Aspect_Ratio_Ctrl */

    PREFS_API_TERMINAL_PROPID_UINT32_HD_COMPONENT                           =57U,
    /**<  Enumeration denoting the enable/disable HD component output. @see PREFS_API_TERMINAL_HDComponentOutput_Mode */

    PREFS_API_TERMINAL_PROPID_UINT32_HDMI_CEC_ENABLED                       =58U,
    /**<  Enumeration denoting if HDMI_CEC functionality is enabled @see PREFS_API_TERMINAL_HdmiCec */

    PREFS_API_TERMINAL_PROPID_UINT32_HDMI_CEC_ONE_TOUCH                     =59U,
    /**<  v denoting if One Touch Play functionality is enabled or Primary Location @see PREFS_API_TERMINAL_HdmiCec */

    PREFS_API_TERMINAL_PROPID_UINT32_HDMI_CEC_SECOND_LOCATION               =60U,
    /**<  Enumeration denoting if One Touch Play functionality is enabled on Secondary Location @see PREFS_API_TERMINAL_HdmiCec */

    PREFS_API_TERMINAL_PROPID_UINT32_ANALOG_HD_RESOLUTION_CONTROL           =61U,
    /**<  Enumeration controlling which value should be used to set the Analog HD Resolution  @see PREFS_API_TERMINAL_VideoResolutionControl */

    PREFS_API_TERMINAL_PROPID_UINT32_DIGITAL_HD_RESOLUTION_CONTROL          =62U,
    /**<  Enumeration controlling which value should be used to set the Digital HD Resolution @see PREFS_API_TERMINAL_VideoResolutionControl */

    PREFS_API_TERMINAL_PROPID_UINT32_HDMI_PORT_SESSION_ID                   =63U,
    /**<  Enumeration controlling which value should be used to set the HDMI port session ID  @see PREFS_API_TERMINAL_HdmiPortSessionId */

    PREFS_API_TERMINAL_PROPID_UINT32_HDMI_COLOR_DEPTH                       =64U,
    /**<  Enumeration denoting the HDMI Color Depth @see PREFS_API_TERMINAL_HdmiColorDepth */

    PREFS_API_TERMINAL_PROPID_LAST_VALUE                                    =65U
    /**< Last Value */
} PREFS_API_TERMINAL_PropId;

/*****************************************************************************/
/* Interface specific types                                                  */
/*****************************************************************************/

/**
 @brief Record object property identifiers
*/
typedef enum prefs_api_record_propid
{
    PREFS_API_RECORD_PROPID_UNDEF                                     =0U,
    /**<  Undefined value. */
    PREFS_API_RECORD_PROPID_UINT32_START_GUARD_TIME           =1U,
    /**<  Integer representing the guard time (in seconds) at the beginning of a recording. */
    PREFS_API_RECORD_PROPID_UINT32_END_GUARD_TIME             =2U,
    /**<  Integer representing the guard time (in seconds) at the end of a recording. */
    PREFS_API_RECORD_PROPID_UINT32_AUTO_START_GUARD_TIME    =3U,
    /**<  Enumeration denoting whether the guard time start is in automatic mode.
        @see PREFS_API_Record_AutoStartGuardTime_Type */
    PREFS_API_RECORD_PROPID_UINT32_AUTO_END_GUARD_TIME    =4U,
    /**<  Enumeration denoting whether the guard time end is in automatic mode.
        @see PREFS_API_Record_AutoEndGuardTime_Type */
    PREFS_API_RECORD_PROPID_UINT32_DELETION_MODES               =5U,
    /**<  Enumeration denoting the policy on deleting previously recorded content when the disk is full.
        @see PREFS_API_Record_DeletionModes_Type */
    PREFS_API_RECORD_PROPID_UINT32_REVIEW                           =6U,
    /**<  Integer representing the review buffer length in seconds. */
    PREFS_API_RECORD_PROPID_UINT32_REMINDER_TIME                =7U,
    /**<  Integer (beetwen 1 to 600) representing the time (in seconds) before an event to display the user reminder. */
    PREFS_API_RECORD_PROPID_UINT32_CONFLICT_TIME                =8U,
    /**<  Integer representing the time (in seconds) prior to a conflict to display a conflict warning. */
    PREFS_API_RECORD_PROPID_UINT32_WARN_PERCENT                 =9U,
    /**<  Integer representing the percentage disk usage at which warnings are displayed if the disk management property is set to warning mode. */
    PREFS_API_RECORD_PROPID_UINT32_SKIP_FORWARD_TIME            =10U,
    /**<  Integer denoting the PVR review buffer forwad skip time in milli-seconds.
        @see PREFS_API_Record_SkipTime */
    PREFS_API_RECORD_PROPID_UINT32_SKIP_BACKWARD_TIME           =11U,
    /**<  Integer denoting the PVR review buffer backward skip time in milli-seconds.
        @see PREFS_API_Record_SkipTime */ 
    PREFS_API_RECORD_PROPID_UINT32_SKIP_FORWARD_MODE              =12U,
    /**<  Enumeration denoting the PVR review buffer forward skip mode.
        @see PREFS_API_Record_SkipMode */   
    PREFS_API_RECORD_PROPID_UINT32_SKIP_BACKWARD_MODE           =13U,
    /**<  Enumeration denoting the PVR review buffer backward skip mode.
        @see PREFS_API_Record_SkipMode */
    PREFS_API_RECORD_PROPID_UINT32_ARR_AUTHORIZATION_FLAG       =14U,
    /**<  Enumeration allowing to enable or disable ARR functionality (Automatic Recommended Recordings) for the profile. */
    PREFS_API_RECORD_PROPID_UINT32_NUMBER_OF_DAILY_ARR          =15U,
    /**<  Integer representing the number of daily automatic recordings for the profile. */
    PREFS_API_RECORD_PROPID_UINT32_MASTER_PERSONALIZATION_FLAG  =16U,
    /**<  Enumeration allowing to enable or disable some user profile functionnalities (promotions, recommendations, ARRs, ...) */
    PREFS_API_RECORD_PROPID_UINT32_SINGLE_CHANNEL_SERIES_BOOKING_FLAG = 17U,
    /**<  Enumeration allowing to activate or deactivate the Single Channel Series Booking functionality. @see PREFS_API_Record_SingleChannelSeriesBookingFlag_Type */
    PREFS_API_RECORD_PROPID_UINT32_EXTEND_LIVE_RECORDING_FLAG = 18U,
    /**<  Enumeration denoting whether to extend or not end time of live recording @see PREFS_API_Record_ExtendLiveRecordingFlag_Type */
    PREFS_API_RECORD_PROPID_UINT32_MAX_LATE_RECORDING_START = 19U,
    /**<  Integer representing the maximum allowable late recording start */
    PREFS_API_RECORD_PROPID_UINT32_MAX_DAILY_RECORDINGS_PER_SAVED_SEARCH = 20U,
    /**<  Integer representing the maximum number of daily automatic recordings per saved search */
    PREFS_API_RECORD_PROPID_UINT32_NEW_EPISODE_SERIES_BOOKING_FLAG = 21U,
    /**<  Enumeration denoting whether to book only new or also repeated episodes of a series @see PREFS_API_Record_NewEpisodeSeriesBookingFlag_Type */
    PREFS_API_RECORD_PROPID_UINT32_ARR_LOW_WATERMARK = 22U,
    /**<  Integer denoting the disk space reserved for ARR (Automatic Recommended Recordings). This must be between PREFS_API_RECORD_VALUE_ARR_LOW_WATERMARK_MIN and
          PREFS_API_RECORD_VALUE_ARR_LOW_WATERMARK_MAX */
    PREFS_API_RECORD_PROPID_UINT32_AMS_ENABLED = 23U,
    /**<  Systemtime representing last failure recording time */
    PREFS_API_RECORD_PROPID_SYSTEMTIME_LAST_RECORDING_FAILURE_TIME = 24U,
    /**<  Enumeration denoting transmission of AMS info is enabled/disabled. PREFS_API_Record_AmsEnabled_Type */
    PREFS_API_RECORD_PROPID_UINT32_MAX_SR_RESTRICTION_MODE = 25U,
    /**<  Enumeration denoting the MAX SR ("maximum simultaneous recordings") restriction mode */
    PREFS_API_RECORD_PROPID_LAST_VALUE                    =26U
    /**<  Last value. */
} PREFS_API_Record_PropId;


/*****************************************************************************/
/* Interface specific types                                                  */
/*****************************************************************************/

/**
 @brief UI object property identifiers
*/
typedef enum prefs_api_ui_propid
{
    PREFS_API_UI_PROPID_UNDEF                       =0U,
    /**<  Undefined value. */
    PREFS_API_UI_PROPID_UINT32_TIME_OUT                     =1U,
    /**<  Integer representing the number of seconds that the EPG banner persists on the screen */
    PREFS_API_UI_PROPID_UINT32_TRIGGER_TIME_OUT             =2U,
    /**<  Enumeration denoting whether an interactive trigger invite icon presists on screen @see PREFS_API_UI_TriggerTimeOut_Type  */
    PREFS_API_UI_PROPID_UINT32_MESSAGE_ALERT                =3U,
    /**<  Enumeration denoting whether to display broadcast notification alerts onscreen @see PREFS_API_UI_MessageAlert_Type  */
    PREFS_API_UI_PROPID_UINT32_BACK_MUSIC               =4U,
    /**<  Enumeration denoting whether background music is required when viewing EPG menus (unless in 2SR) @see PREFS_API_UI_BackMusic_Type  */
    PREFS_API_UI_PROPID_UINT32_BEEP                 =5U,
    /**<  Enumeration denoting whether audio beep notification, on EPG errors etc., is required @see PREFS_API_UI_Beep_Type  */
    PREFS_API_UI_PROPID_UINT32_SUBTITLE                 =6U,
    /**<  Enumeration denoting whether subtitles are enabled @see PREFS_API_UI_Sutitle_Type  */
    PREFS_API_UI_PROPID_UINT32_NARRATIVE                    =7U,
    /**<  Enumeration denoting whether audio description is enabled @see PREFS_API_UI_Narrative_Type  */
    PREFS_API_UI_PROPID_UINT32_HIGHLIGHTED_PROG             =8U,
    /**<  32-bit field denoting whether to highlight on the EPG programmes which have subtitles, audio description and/or true HD @see PREFS_API_UI_HighlightedProg_Type */
    PREFS_API_UI_PROPID_UINT32_BEEP_IF_NARRATIVE            =9U,
    /**<  Enumeration denoting whether to play an audio beep to alert if there is an audio description available in the current stream @see PREFS_API_UI_BeepIfNarrative_Type  */
    PREFS_API_UI_PROPID_UINT32_REMOVE_ADULT_CHAN            =10U,
    /**<  Enumeration denoting whether to hide the adult channels from GUIDE @see PREFS_API_UI_RemoveAdultChan_Type  */
    PREFS_API_UI_PROPID_UINT32_FRONT_PANEL              =11U,
    /**<  Enumeration denoting the front panel "spinny" LED mode @see PREFS_API_UI_FrontPanel_Type  */
    PREFS_API_UI_PROPID_UINT32_KEY_REPEAT               =12U,
    /**<  Enumeration denoting the key auto-repeat mode @see PREFS_API_UI_KeyRepeat_Type  */
    PREFS_API_UI_PROPID_UINT32_KEY_REPEAT_INITIAL_DELAY             =13U,
    /**<  Integer representing the key auto-repeat initial delay (in ms). */
    PREFS_API_UI_PROPID_UINT32_KEY_REPEAT_DELAY             =14U,
    /**<  Integer representing the key auto-repeat repetition delay (in ms). */
    PREFS_API_UI_PROPID_UINT32_MINI_TV                  =15U,
    /**<  Enumeration denoting whether mini tv is enabled @see PREFS_API_UI_MiniTv_Type  */
    PREFS_API_UI_PROPID_UINT32_SUBTITLE_TYPE                        =16U,
    /**<  Enumeration representing the subtitles type, standard or hard of hearing @see PREFS_API_UI_SutitleType_Type  */ 
    PREFS_API_UI_PROPID_UINT32_AGE_RATING                           =17U,
    /**<  Integer representing the age rating ? 255 means no rating.WARNING:DEPRECATED, PREFS_API_CA_PROPID_UINT32_USER_RATING should be used instead.*/
    PREFS_API_UI_PROPID_UINT32_EMAIL_NOTIFICATION_FLAG          =18U,
    /**<  Enumeration representing the email notification flag @see PREFS_API_UI_EmailNotificationFlag_Type */    
    PREFS_API_UI_PROPID_UINT32_CALLER_ID_NOTIFICATION_FLAG          =19U,
    /**<  Enumeration representing the caller ID notification flag  @see PREFS_API_UI_CallerIDNotificationFlag_Type */
    PREFS_API_UI_PROPID_UINT32_VOICE_MAIL_NOTIFICATION_FLAG         =20U,
    /**<  Enumeration representing the voice mail notification flag  @see PREFS_API_UI_VoiceMailNotificationFlag_Type */
    PREFS_API_UI_PROPID_UINT32_REMINDER_NOTIFICATION_FLAG       =21U,
    /**<  Enumeration representing the reminder notification flag @see PREFS_API_UI_ReminderNotificationFlag_Type */
    PREFS_API_UI_PROPID_UINT32_CHANNEL_BAR_TIMEOUT                  =22U,
    /**<  Integer representing the channel bar timeout (in ms) */    
    PREFS_API_UI_PROPID_SYSTEMSTRING_APPEARANCE             =23U,
    /**<  Systemstring representing the user interface appearance */    
    PREFS_API_UI_PROPID_UINT32_CONFLICT_NOTIFICATION_FLAG       =24U,
    /**<  Enumeration representing the conflict notification flag @see PREFS_API_UI_ConflictNotificationFlag_Type */    
    PREFS_API_UI_PROPID_UINT32_ORIGINAL_AUDIO_LANGUAGE_FLAG     =25U,
    /**<  Enumeration representing the original audio language preference flag */    
    PREFS_API_UI_PROPID_UINT32_TIME_OUT_RADIO                       = 26U,
    /**<  Integer representing the banner timeout on radio channels in ms */
    PREFS_API_UI_PROPID_UINT32_VIDEO_FOR_RADIO                      = 27U,
    /**<  Enumeration denoting whether to display video on radio channels @see PREFS_API_UI_VideoForRadio_Type */
    PREFS_API_UI_PROPID_UINT32_SCREENSAVER_TIMEOUT                  = 28U,
    /**< Integer representing the screensaver timeout in seconds */
    PREFS_API_UI_PROPID_UINT32_LEGAL_DISCLAIMER_ACKNOWLEDGE         = 29U,
    /**< DEPRECATED - Integer representing the legal disclaimer acknowledge (ON/OFF) @see PREFS_API_UI_LegalDisclaimerAcknowledge_Type */
    PREFS_API_UI_PROPID_UINT32_TRANSPARENCY_LEVEL                   = 30U,
    /**< Integer representing the transparency level in percentage */ 
    PREFS_API_UI_PROPID_UINT32_IMAGE_SLIDESHOW_TIMEOUT              = 31U,
    /**<  Integer representing the image slideshow timeout (in ms) */      
    PREFS_API_UI_PROPID_UINT32_CHANNEL_LINEUP_FILTER                = 32U,
    /**< Enumeration representing the filtering of the channels in the channel lineup and in the grid @see PREFS_API_UI_ChannelLineupFilter_Type */
    PREFS_API_UI_PROPID_UINT32_FIRST_INSTALLATION_UI_STEPS          = 33U,
    /**<  Integer denoting first installation steps */
    PREFS_API_UI_PROPID_UINT32_SERVICE_SCAN_REQUIRED              = 34U,
    /**<  Integer representing the whether the service scan required @ PREFS_API_UI_ServiceScanRequired_Type*/
    PREFS_API_UI_PROPID_UINT32_EPG_LAYOUT                           = 35U,
    /**<  Integer representing the Guide UI mode */
    PREFS_API_UI_PROPID_SYSTEMSTRING_ASSETS_VIEW_STORE              = 36U,
    /**<  Systemstring Specify how to display the assets on the Store screen*/
    PREFS_API_UI_PROPID_SYSTEMSTRING_ASSETS_VIEW_LIBRARY            = 37U,
    /**<  Systemstring Specify how to display the assets on the Library screen*/
    PREFS_API_UI_PROPID_UINT32_HDCP_WARNINGS                        = 38U,
    /**<  Enumeration denoting the HDCP warnings @see PREFS_API_UI_Hdcp_Warnings */
    PREFS_API_UI_PROPID_UINT32_VIDEO_OUTPUT_COMBO                   = 39U,
    /**<  Enumeration denoting the video output combination @see PREFS_API_UI_Video_Output_Combo*/
    PREFS_API_UI_PROPID_UINT32_DELETION_CONFIRMATION                = 40U,
    /**<  Enumeration representing delete confirmation options @see PREFS_API_UI_Delete_Confirmation */
    PREFS_API_UI_PROPID_UINT32_EPG_PERMANENT_LOCK                   = 41U,
    /**<  Enumeration denoting whether EPG permanent lock is enabled @see PREFS_API_UI_EpgPermanentLock_Type */
    PREFS_API_UI_PROPID_UINT32_EPG_TEMPORARY_ACCESS                 = 42U,
    /**<  Enumeration denoting whether EPG temporary access is enabled @see PREFS_API_UI_EpgTemporaryAccess_Type */
    PREFS_API_UI_PROPID_UINT32_SERVICE_SCAN_OSD_REQUIRED            = 43U,
    /**<  Enumeration representing service scan osd required @see PREFS_API_UI_ServiceScanOsdRequired_Type*/
    PREFS_API_UI_PROPID_UINT32_STANDBY_STATUS                       = 44U,
    /**<  Enumeration used to preserve the current Standby mode state @see PREFS_API_UI_StandbyStatus_Type*/
    PREFS_API_UI_PROPID_UINT32_RESTART_INVITE_WHEN_UNCONNECTED      = 45U,
    /**<  Whether or not to invite to "Restart" feature even when unconnected @see PREFS_API_UI_RestartInviteWhenUnconnected_Type */
    PREFS_API_UI_PROPID_UINT32_IP_MODE                              = 46U,
    /**<  Enumeration denoting the IP MODE @see PREFS_API_UI_IPMode_Type */
    PREFS_API_UI_PROPID_SIDELOAD_AUDIO_TYPE                         = 47U,
    /**<  Enumeration denoting the SIDELOAD_AUDIO_TYPE @see prefs_api_ui_narrative_type  */
    PREFS_API_UI_PROPID_SIDELOAD_SUBTITLE_TYPE                      = 48U,
    /**<  Enumeration denoting the SIDELOAD_SUBTITLE_TYPE @see prefs_api_ui_subtitle_type_type */

    PREFS_API_UI_PROPID_LAST_VALUE                                  = 49U
    /**< Last Value */
} PREFS_API_UI_PropId;


#define PREFS_API_ACCOUNT_MAX_NAME_LENGTH       46U 

/**
 @brief Account object property identifiers
*/
typedef enum prefs_api_account_propid
{
    PREFS_API_ACCOUNT_PROPID_UNDEF                  =0U,
    /**<  Undefined value. */
    PREFS_API_ACCOUNT_PROPID_SYSTEMSTRING_NAME                          =1U,
    /**<  Systemstring representing the name of the account */
    PREFS_API_ACCOUNT_PROPID_UINT32_PPIN_PROTECTED          =2U,
    /**<  Enumeration indicating if the account is profile pin protected @PREFS_API_ACCOUNT_ppin_protected_type */
    PREFS_API_ACCOUNT_PROPID_SYSTEMSTRING_PPIN                  =3U,
    /**<  Systemstring representing the profile pin  */
    PREFS_API_ACCOUNT_PROPID_UINT32_GENDER              =4U,
    /**<  Enumeration indicating the gender of the account @see PREFS_API_ACCOUNT_gender_value */
    PREFS_API_ACCOUNT_PROPID_SYSTEMSTRING_EMAIL                         =5U,
    /**<  Systemstring indicating the user's email @ */
    PREFS_API_ACCOUNT_PROPID_SYSTEMSTRING_VISUAL_ELEMENT        =6U,
    /**<  Systemstring indicating the link to an icon or an image*/    
    PREFS_API_ACCOUNT_PROPID_UINT32_LOGIN_CHANNEL                   =7U,
    /**<  Integer representing the login channel policy @see PREFS_API_ACCOUNT_login_channel */
    PREFS_API_ACCOUNT_PROPID_UINT32_RECOMMENDATION_FLAG                 =8U,
    /**<  Enumeration indicating whether or not recommendations are suggested to the profile @PREFS_API_ACCOUNT_recommendation_flag_type */
    PREFS_API_ACCOUNT_PROPID_UINT32_PROMOTION_FLAG                      =9U,
    /**<  Enumeration indicating whether or not promotions are suggested to the profile @PREFS_API_ACCOUNT_promotion_flag_type */    
    PREFS_API_ACCOUNT_PROPID_SYSTEMSTRING_LAST_VIEWED_CHANNEL           =10U,
    /**<  Systemstring representing the last viewed channel */
    PREFS_API_ACCOUNT_PROPID_SYSTEMSTRING_USER_LOGIN_CHANNEL    =11U,
    /**<  Systemstring representing the user defined login channel. */
    PREFS_API_ACCOUNT_PROPID_UINT32_TARGETED_MESSAGES_NOTIFICATION_FLAG                 =12U,
    /**<  Enumeration indicating whether or not targeted messages notification is suggested to the profile @PREFS_API_ACCOUNT_targeted_messages_notification_flag_type */    
    PREFS_API_ACCOUNT_PROPID_UINT32_WIDGET_NOTIFICATION_FLAG                 =13U,
    /**<  Enumeration indicating whether or not widget notification is suggested to the profile @PREFS_API_ACCOUNT_widget_notification_flag_type */           
    PREFS_API_ACCOUNT_PROPID_UINT32_MEDIA_CENTER_CATALOGUE  =14U,
    /**<  Enumeration indicating whether the Media Center Catalogue is enabled or not @PREFS_API_ACCOUNT_media_center_catalogue_type. */
    PREFS_API_ACCOUNT_PROPID_UINT32_MEDIA_CENTER_CATALOGUE_REFRESH  =15U,
    /**<  Integer representing the Media Center Catalogue refresh rate setting in hours. */
    PREFS_API_ACCOUNT_PROPID_UINT32_NUM_IPC_IN_HH                      = 16U,   
    /**<  Integer representing the number of IPclient in the household. */    
    PREFS_API_ACCOUNT_PROPID_SYSTEMSTRING_DEFAULT_START_CHANNEL                      = 17U,
    /**<  Integer representing the default start channel for the household. */
    PREFS_API_ACCOUNT_PROPID_UINT32_RATINGS                            = 18U,
    /**<  Enumeration representing the rating optioin @see PREFS_API_ACCOUNT_Rating*/
    PREFS_API_ACCOUNT_PROPID_UINT32_PANORAMA_SETTINGS                      = 19U,   
    /**<  Integer used to enable/disable panorama settings: possible value @PREFS_API_ACCOUNT_panorama_settings_type. */    
    PREFS_API_ACCOUNT_PROPID_LAST_VALUE                                 =20U
    /**< Last Value */
} PREFS_API_ACCOUNT_PropId;



/*****************************************************************************/
/* Interface specific types                                                  */
/*****************************************************************************/

/** @brief Minimum size of buffer into which the function SYSTEMTIME_DebugString() writes the date and time as a string. */
#define SYSTEMTIME_MIN_STRING_BUFFER_SIZE       (20)

/** @brief Minimum size of buffer into which the function SYSTEMTIME_Serialize() writes the date/time value. */
#define SYSTEMTIME_MIN_SERIALIZE_BUFFER_SIZE    (4)

typedef enum
{
    SPM_LNB_PROPID_UNDEF                         =0U,
    SPM_LNB_PROPID_LNB_TYPE                      =1U,
    SPM_LNB_PROPID_LOW_BAND_LO_FREQ_MHZ          =2U,
    SPM_LNB_PROPID_HI_BAND_LO_FREQ_MHZ           =3U,
    SPM_LNB_PROPID_LNB_POWER_SUPPLY              =4U,
    SPM_LNB_PROPID_22KHZ_COMMAND                 =5U,
    SPM_LNB_PROPID_DUAL_THROAT_ORBIATL_POSITION  =6U,
    SPM_LNB_PROPID_DUAL_THROAT_W_E_FLAG          =7U,
    SPM_LNB_PROPID_1ST_WB_LNB_POLARISATION       =8U,
    SPM_LNB_PROPID_SMATV_LNBID                   =9U,
    SPM_LNB_PROPID_LAST                          =10U,
} SPM_LNB_PROP;

typedef enum {
    SPM_DEFAULT_TRANSPONDER_PROPID_UNDEF        = 0U,
    SPM_DEFAULT_TRANSPONDER_PROPID_FREQ         = 1U,
    SPM_DEFAULT_TRANSPONDER_PROPID_FEC          = 2U,
    SPM_DEFAULT_TRANSPONDER_PROPID_SYMBOL_RATE  = 3U,
    SPM_DEFAULT_TRANSPONDER_PROPID_POLARISATION = 4U,
    SPM_DEFAULT_TRANSPONDER_PROPID_MODULATION   = 5U,
    SPM_DEFAULT_TRANSPONDER_PROPID_ROLLOFF      = 6U,
    SPM_DEFAULT_TRANSPONDER_PROPID_MODE         = 7U,
    SPM_DEFAULT_TRANSPONDER_PROPID_OP           = 8U,
    SPM_DEFAULT_TRANSPONDER_PROPID_W_E_FLAG     = 9U,
    SPM_DEFAULT_TRANSPONDER_PROPID_LAST         = 10U,
} SPM_DEFAULT_TRANSPONDER_PropId;

typedef enum
{
   /* 0 */ DIGITAL_AUDIO_DEVICE_IEC958,
   /* 1 */ DIGITAL_AUDIO_DEVICE_HDMI
}DIGITAL_AUDIO_DEVICE;

typedef struct NVRAM_MIG
{
    NVRAM_HEADER_INFO nvram_header_info;
    NVRAM_GENERAL_SETTINGS  nvram_general_setting;
    NVRAM_AUDIO_CONTROL nvram_audio_control;
    NVRAM_DOLBY_DIGITAL_SETTINGS    nvram_digital_dolby_control[EPGE_NV_MAX_DOLBY_DIGITAL_SETTINGS];
    NVRAM_HD_SETTINGS   nvram_hd_setting;
    NVRAM_ENTRY_POINT nvram_entry_point[EPGE_NV_MAX_ENTRY_POINTS];
    NVRAM_SYSTEM_SETTINGS nvram_system_setting;
    NVRAM_XTV_GENERAL_SETTINGS nvram_xtv_general_setting;
    NVRAM_AUTO_STANDBY_SETTINGS nvram_auto_standby_setting;
    NVRAM_PIN_CONTROL nvram_pin_control;
    NVRAM_SECONDARY_PIN_CONTROL nvram_secondary_pin_control[EPGE_NV_MAX_SECONDARY_PIN_CONTROL];
    NVRAM_GENERAL_SETTINGS_EX nvram_general_settingEx;
    NVRAM_INSTALLATION_MODE nvram_installation_mode;
    LNB_CONFIG_EX nvram_lnb_config_ex;
    NVRAM_LNB_CONFIG nvram_lnb_config[EPGE_NV_MAX_NETWORK_INFO];
    NVRAM_NETWORK_CONFIG nvram_network_config[EPGE_NV_MAX_NETWORK_INFO];
    NVRAM_NETWORK_INFO nvram_network_info[EPGE_NV_MAX_NETWORK_INFO];
}NVRAM_MIGRATION;

/* Tuner FEC definitions in Fusion */
#define TUNER_FEC_1_4     (0x00000001U)
#define TUNER_FEC_1_3     (0x00000002U)
#define TUNER_FEC_2_5     (0x00000004U)
#define TUNER_FEC_5_11    (0x00000008U)
#define TUNER_FEC_1_2     (0x00000010U)
#define TUNER_FEC_3_5     (0x00000020U)
#define TUNER_FEC_2_3     (0x00000040U)
#define TUNER_FEC_3_4     (0x00000080U)
#define TUNER_FEC_4_5     (0x00000100U)
#define TUNER_FEC_5_6     (0x00000200U)
#define TUNER_FEC_6_7     (0x00000400U)
#define TUNER_FEC_7_8     (0x00000800U)
#define TUNER_FEC_8_9     (0x00001000U)
#define TUNER_FEC_9_10    (0x00002000U)
#define TUNER_FEC_AUTO    (0x80000000U)

#define RESOLUTION_MASK                         0xF0
#define REFRESH_RATE_MASK                       0x0F

typedef  enum _DisplayFormatType
{

    DISPLAY_FORMAT_PASS_THROUGH = 20,
    DISPLAY_FORMAT_LETTER_BOX = 21,
    DISPLAY_FORMAT_PILLAR_BOX = 22,
    DISPLAY_FORMAT_FIT_TO_SCREEN = 23,
    DISPLAY_FORMAT_CENTER_CUT_12_5_PERCENT = 24,
    DISPLAY_FORMAT_CENTER_CUT_6_25_PERCENT = 25,
    DISPLAY_FORMAT_CENTER_CUT_3_125_PERCENT = 26,
    DISPLAY_FORMAT_CENTER_CUT_14_9_AND_BLACK_BARS = 27
}DisplayFormatType;

/**
 @brief picture format values
*/
typedef enum prefs_api_terminal_pictureformat
{
    PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_4_3     = 0x01U,
    /**< The picture format is set to 4:3 mode */
    PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_4_3L    = 0x02U,
    /**< The picture format is set to 4:3 letterbox mode */
    PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_16_9    = 0x04U,
    /**< The picture format is set to 16:9 mode */
    PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_4_3PS   = 0x08U,
    /**< The picture format is set to 4:3 pan & scan mode */
    PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_4_3NC   = 0x20U,
    /**< The picture format is set to 4:3 no conversion mode */
    PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_16_9Z   = 0x40U,
    /**< The picture format is set to 16:9 Zoom mode */
    PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_14_9Z   = 0x80U,
    /**< The picture format is set to 14:9 Zoom mode */
    PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_16_9PBX = 0x100U,
    /**< The picture format is set to 16:9 Pillarbox mode */
} PREFS_API_TERMINAL_PictureFormat;

#define PREFS_API_TERMINAL_VALUE_AUDIO_OUTPUT_STEREO          0x02U

/**
 @brief output type identifiers
*/
typedef enum prefs_api_terminal_outputtype
{
    PREFS_API_TERMINAL_OUTPUT_TYPE_UNDEF      = 0U,
    /**< Undefined value. */
    PREFS_API_TERMINAL_OUTPUT_TYPE_SD         = 1U,
    /**< SD output type. */
    PREFS_API_TERMINAL_OUTPUT_TYPE_HD         = 2U,
    /**< HD output type. */
    PREFS_API_TERMINAL_OUTPUT_TYPE_AUTO       = 3U,
    /**< Automatic output type. */
    PREFS_API_TERMINAL_OUTPUT_TYPE_ALL        = 4U,
    /**< All output type. */
    PREFS_API_TERMINAL_OUTPUT_TYPE_COMPONENT  = 5U,
    /**< Component output type. */
    PREFS_API_TERMINAL_OUTPUT_TYPE_LAST_VALUE = 6U
    /**< Last Value */
} PREFS_API_TERMINAL_OutputType;

/*****************************************************************************/
/*HDMI audio output format*/
/*****************************************************************************/

/** @brief The audio format output on HDMI is set to PCM. */
#define PREFS_API_TERMINAL_VALUE_HDMI_AUDIO_FORMAT_OUTPUT_PCM       0x01U
/** @brief The audio format output on HDMI is set to Dolby Digital. */
#define PREFS_API_TERMINAL_VALUE_HDMI_AUDIO_FORMAT_OUTPUT_DOLBYD    0x02U
/** @brief The audio format output on HDMI is set Automatically. */
#define PREFS_API_TERMINAL_VALUE_HDMI_AUDIO_FORMAT_OUTPUT_AUTOMATIC 0x03U
/** @brief The audio format output on HDMI is set to Dolby Digital Plus. */
#define PREFS_API_TERMINAL_VALUE_HDMI_AUDIO_FORMAT_OUTPUT_DOLBYD_PLUS   0x04U


#define SPM_API_LNB_VALUE_LNB_TYPE_STANDARD      0x01U /** @brief The LNB type is standard */
#define SPM_API_LNB_VALUE_LNB_TYPE_SCR_BAND      0x02U /** @brief The LNB type is SCR */
#define SPM_API_LNB_VALUE_LNB_TYPE_LOOPTHROUGH   0x03U /** @brief The LNB is shared amongst all front ends, but is standard */
#define SPM_API_LNB_VALUE_LNB_TYPE_SATCR         0x04U /** @brief The LNB type is SatCR */
#define SPM_API_LNB_VALUE_LNB_TYPE_SMATV         0x05U /** @brief The LNB type is SMATV */
#define SPM_API_LNB_VALUE_LNB_TYPE_WIDEBAND      0x06U /** @brief The LNB type is wideband */
#define SPM_API_LNB_VALUE_LNB_TYPE_DUAL_THROAT   0x07U /** @brief The LNB type is dual throat. This mean that there is more then one Satellite in the system */
#define SPM_API_LNB_VALUE_LNB_TYPE_DSCR          0x08U /** @brief The LNB type is Digital SCR */

/**
 @brief video resolution values
*/
typedef enum prefs_api_terminal_videoresolution
{
    PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_AUTOMATIC            = 0x0001U,
    /** @brief The video output resolution is automatically selected based upon the resolution of the program material received. */
    PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_576I                 = 0x0002U,
    /** @brief The video output resolution is set to 576 line interlaced scan.  */
    PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_576P                 = 0x0004U,
    /** @brief The video output resolution is set to 576 line progressive scan.  */
    PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_720I                 = 0x0008U,
    /** @brief The video output resolution is set to 720 line interlaced scan. */
    PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_720P                 = 0x0010U,
    /** @brief The video output resolution is set to 720 line progressive scan. */
    PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_1080I                = 0x0020U,
    /** @brief The video output resolution is set to 1080 line interlaced scan. */
    PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_1080P                = 0x0040U,
    /** @brief The video output resolution is set to 1080 line progressive scan. */
    PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_EEDID_PREFERRED      = 0x0080U,
    /** @brief The video resolution reported as preferred in EEDID information by the device connected to the HDMI outlet is applied. */
    PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_480P                 = 0x0100U,
    /** @brief The video output resolution is set to 480 line progressive scan.  */
    PREFS_API_TERMINAL_VALUE_HD_RESOLUTION_2160P                = 0x0200U
    /** @brief The video output resolution is set to 2160 line progressive scan.  */

} PREFS_API_TERMINAL_VideoResolution;

/**
 @brief automatic stand-by values
*/
typedef enum prefs_api_terminal_value_automatic_standby_mode
{
    PREFS_API_TERMINAL_AUTOMATIC_STANDBY_UNDEF              = 0x00U,
    /* Undefined value. */
    PREFS_API_TERMINAL_AUTOMATIC_STANDBY_DISABLED           = 0x01U,
    /** @brief standby disabled */
    PREFS_API_TERMINAL_AUTOMATIC_STANDBY_ALWAYS_ENABLED     = 0x02U,
    /** @brief standby always enabled. */
    PREFS_API_TERMINAL_AUTOMATIC_STANDBY_TIME_BASED         = 0x03U,
    /** @brief time based automatic standby state. */
    PREFS_API_TERMINAL_AUTOMATIC_STANDBY_LAST_VALUE         = 0x04U
    /* Last Value */
} PREFS_API_TERMINAL_Value_Automatic_Standby_Mode;

