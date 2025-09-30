/**
 * @file        uei_types.h
 * @brief       Provides definitions of the common data types.
 * 
 */

/*
 * Copyright 2015 Universal Electronics Inc. All Rights
 * Reserved.
 *
 * NOTICE:  You are permitted to use this file only in
 * accordance with the terms of the Universal Electronic Inc.
 * license agreement under which it was obtained.
 * Redistribution, publication, or distribution in any form is
 * not permitted without a separate license.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER(S) "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND
 * FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT
 * SHALL THE COPYRIGHT OWNER(S) BE LIABLE FOR ANY DIRECT,
 * INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
 * OF SUCH DAMAGE.
 */
#ifndef __uei_types_h__
#define __uei_types_h__

#include "ueic_defs.h"
#include "ueic_status.h"

#ifndef UEI_LITTLE_ENDIAN_BYTE_ORDER
    #define UEI_LITTLE_ENDIAN_BYTE_ORDER 1234
#endif
#ifndef UEI_BIG_ENDIAN_BYTE_ORDER
    #define UEI_BIG_ENDIAN_BYTE_ORDER 4321
#endif


#if (BYTE_ORDER != UEI_LITTLE_ENDIAN_BYTE_ORDER) && (BYTE_ORDER != UEI_BIG_ENDIAN_BYTE_ORDER)
#error The host system is an unsupported byte ordering!
#endif


#ifdef __cplusplus
extern "C"{
#endif

#ifndef LIBQSP_API
#define LIBQSP_API   UEI_API
#endif

/* common base types */

typedef QS_name_t       UEI_name_t  ;
typedef QS_str_t        UEI_str_t   ;
typedef QS_index_t      UEI_index_t ;
typedef QS_size_t       UEI_size_t  ;
typedef QS_bool_t       UEI_bool_t  ;
#define UEI_true        QS_true 
#define UEI_false       QS_false


typedef QS_u32          UEI_u32;
typedef QS_u16          UEI_u16;
typedef QS_u8           UEI_u8 ;
typedef QS_s32          UEI_s32;
typedef QS_s16          UEI_s16;
typedef QS_s8           UEI_s8 ;

typedef UEI_u32         UEI_time_t  ; /* in milli-seconds */

enum{ UEI_device_idx_invalid = -1 };

typedef UEI_s16       UEI_device_idx_t;

/**
 * @typedef QSP_session_mode_t
 * @brief Defines flags used to specify which database to search.
 */
#define QSP_session_mode_invalid        QS_session_mode_invalid  /**< Invalid state. */
#define QSP_session_mode_local          QS_session_mode_local    /**< Local DB transactions only. */
#define QSP_session_mode_online         QS_session_mode_online   /**< Online DB transactions only. */
#define QSP_session_mode_auto           QS_session_mode_auto     /**< Try local, then online transactions. */
#define QSP_session_mode_auto_online    QS_session_mode_auto_online     /**< Try online, then local transactions. */
typedef QS_session_mode_t           QSP_session_mode_t;

/**
 * @typedef UEI_query_mode_t
 * @brief                   This query mode data indicates the
 *                          current enabled local database query methods.
 */
typedef enum {

    UEI_query_invalid = -1,  /**< QuickSet did not start properly. */
    UEI_query_normal = 0,    /**< All supported query methods are enabled. */
    UEI_query_no_model = 1       /**< Querying model data is disabled. */
} UEI_query_mode_t;

/**
 * @typedef                 UEI_query_mode_reset_t
 * @brief                   This flag instructs how to set
 *                          the blaster download threshold.
 */
typedef enum {

    UEI_query_reset_normal = 0,  /**< Reset the counter, and set the threshold to normal (100). */
    UEI_query_reset_test = 1        /**< Reset the counter, and set the threshold to test level (5).  */

} UEI_query_mode_reset_t;

/**
 * @brief        <a name="REF_UEI_data_flag_t"></a>This flag defines how the data obtained from 
 *               the online database is to be treated.
 *
 *               <b>UEI_append</b>      flag discards the data common to local database
 *                              and appends the rest to the internal data cache. \n
 *               <b>UEI_replace</b>     flag replaces the existing data list with the new
 *                              data from online database. \n
 *               <b>UEI_exclude_old</b> flag discards the data common to local database
 *                              and replaces the internal cache with data only
 *                              available in the online database. \n
 */
typedef enum {

    UEI_append = 0,  /**< Discards the data common to local database and appends 
	                     the rest to the internal data cache. */
    UEI_replace = 1,     /**< Replaces the existing data list with the new data from online database. */
    UEI_exclude_old = 2     /**< Discards the data common to local database and replaces 
	                        the internal cache with data only available in the online database. */

} UEI_data_flag_t;

/**
 * @typedef UEI_region_code_type_t
 * @brief      The region code type.
 *
 *    UEI_region_code_type_zipcode   The U.S. zipcode type.
 * 
 */
typedef enum {
    UEI_region_code_type_zipcode = 1
} UEI_region_code_type_t;

typedef QS_osm_key_t UEI_osm_key_t;
typedef QS_osm_user_response_t UEI_osm_user_response_t;
typedef QS_osm_test_result_response_t UEI_osm_test_result_response_t;

/* ----------------------------  */
/* control types                 */


/* UEI QS Blatser spec */
typedef enum Blaster_key_e
{
    BKey_INVALID                 =  0 ,
    BKey_POWER                   =  1 ,
    BKey_POWER_ON                =  2 ,
    BKey_POWER_OFF               =  3 ,
    BKey_CHANNEL_UP              =  4 ,
    BKey_CHANNEL_DOWN            =  5 ,
    BKey_VOLUME_UP               =  6 ,
    BKey_VOLUME_DOWN             =  7 ,
    BKey_MUTE                    =  8 ,
    BKey_DIGIT_1                 =  9 ,
    BKey_DIGIT_2                 =  10,
    BKey_DIGIT_3                 =  11,
    BKey_DIGIT_4                 =  12,
    BKey_DIGIT_5                 =  13,
    BKey_DIGIT_6                 =  14,
    BKey_DIGIT_7                 =  15,
    BKey_DIGIT_8                 =  16,
    BKey_DIGIT_9                 =  17,
    BKey_DIGIT_0                 =  18,
    BKey_CHANNEL_ENTER           =  19,
    BKey__100                    =  20,
    BKey_LAST_CHANNEL            =  21,
    BKey_INPUT                   =  22,
    BKey_EXTERNAL                =  23,
    BKey_PLAY                    =  24,
    BKey_STOP                    =  25,
    BKey_PAUSE                   =  26,
    BKey_REWIND                  =  27,
    BKey_FAST_FORWARD            =  28,
    BKey_RECORD                  =  29,
    BKey_SKIP_FWD                =  30,
    BKey_SKIP_REVERSE            =  31,
    BKey_LIVE                    =  32,
    BKey_SOURCE_MENU             =  33,
    BKey_DEVICE_MENU             =  34,
    BKey_GUIDE                   =  35,
    BKey_EXIT                    =  36,
    BKey_BACK                    =  37,
    BKey_CURSOR_UP               =  38,
    BKey_CURSOR_DOWN             =  39,
    BKey_CURSOR_LEFT             =  40,
    BKey_CURSOR_RIGHT            =  41,
    BKey_MENU_SELECT             =  42,
    BKey_PAGE_UP                 =  43,
    BKey_PAGE_DOWN               =  44,
    BKey_FAVORITE                =  45,
    BKey_DISPLAY                 =  46,
    BKey_FORMAT                  =  47,
    BKey_SAP                     =  48,     
    BKey_SURROUND                =  49,     
    BKey_SLOW                    =  50,      
    BKey_DELIMITER               =  51,      
    BKey_RANDOM                  =  52,      
    BKey_PIP_ON                  =  53,      
    BKey_PIP_OFF                 =  54,      
    BKey_PIP_FREEZE              =  55,      
    BKey_PIP_SWAP                =  56,      
    BKey_PIP_MOVE                =  57,      
    BKey_PIP_INPUT               =  58,      
    BKey_PIP_CHANNEL_UP          =  59,      
    BKey_PIP_CHANNEL_DOWN        =  60,      
    BKey_PIP_MULTI               =  61,   
    BKey_INPUT_1                 =  62,
    BKey_INPUT_2                 =  63,
    BKey_INPUT_3                 =  64,
    BKey_INPUT_4                 =  65,
    BKey_INPUT_5                 =  66,
    BKey_INPUT_6                 =  67,
    BKey_INPUT_7                 =  68,
    BKey_INPUT_8                 =  69,
    BKey_INPUT_9                 =  70,
    BKey_INPUT_10                =  71,
    BKey_List                    =  72,
    BKey_HDMI1                   =  73,
    BKey_HDMI2                   =  74,
    BKey_HDMI3                   =  75,
    BKey_HDMI4                   =  76,
    BKey_RED                     =  77,
    BKey_GREEN                   =  78, 
    BKey_YELLOW                  =  79, 
    BKey_BLUE                    =  80, 
    BKey_HDMI5                   =  81,
    BKey_A                       =  82,
    BKey_B                       =  83,
    BKey_C                       =  84,
    BKey_D                       =  85,
    BKey_WEB_INTERNET            =  86,
    BKey_WIDGETS_APPS            =  87,
    BKey_LINK                    =  88,
    BKey_3D_VIDEO                =  89,
    BKey_PICTURE_MODE            =  90,
    BKey_SOUND_MODE              =  91,
    BKey_CLEAR_CANCEL            =  92,
    BKey_STANDBY                 =  93,
    BKey_SLEEP                   =  94,
    BKey_OPEN_CLOSE_EJECT        =  95,
    BKey_PVR_MENU                =  96,
    BKey_POPUP_MENU              =  97,
    BKey_TITLE_MENU              =  98,
    BKey_QUICK_SKIP              =  99,
    BKey_INSTANT_REPLAY          =  100,
    BKey_DAY__                   =  101,
    BKey_DAY_                    =  102,
    BKey_SUBTITLE                =  103,
    BKey_RECORD_SPEED            =  104,
    BKey_RECORDINGS              =  105,
    BKey_TEXT_ON                 =  106,
    BKey_TEXT_OFF                =  107,
    BKey_TEXT_HOLD               =  108,
    BKey_TEXT_MIX                =  109, 
    BKey_TEXT_EXPAND             =  110, 
    BKey_TIME                    =  111, 
    BKey_TEXT_UPDATE             =  112, 
    BKey_TEXT_I_MARK             =  113, 
    BKey_TEXT_REVEAL             =  114, 
    BKey_WHITE                   =  115, 
    BKey_PURPLE                  =  116, 
    BKey_TV_DTV                  =  117, 
    BKey_DTV                     =  118, 
    BKey_ATV                     =  119, 
    BKey_DASH                    =  120, 
    BKey_HOME                    =  121, 
    BKey_INTERACTIVE             =  122, 
    BKey_SERVICES                =  123, 
    BKey_BLU_RAY                 =  124, 
    BKey_PC                      =  125, 
    BKey_COMPONENT_1             =  126, 
    BKey_COMPONENT_2             =  127, 
    BKey_COMPONENT_3             =  128, 
    BKey_DVI_1                   =  129, 
    BKey_DVI_2                   =  130, 
    BKey_GAME                    =  131, 
    BKey_AUX_2                   =  132, 
    BKey_AUX_3                   =  133, 
    BKey_Netflix                 =  134, 
    BKey_Vudu                    =  135, 
    BKey_HELP                    =  136,
    BKey_RECORD_STOP             =  137,
    BKey_OPTION                  =  138,
    BKey_TOOLS                   =  139,
    BKey_SKYPE                   =  140,
    BKey_PANDORA                 =  141,
    BKey_YOUTUBE                 =  142,
    BKey_AUDIODESCRIPTION        =  143,
    BKey_SCREENSIZE              =  144,
    BKey_BLACKSCREEN             =  145,
    BKey_KEYSTONE                =  146,
    BKey_KEYSTONEUP              =  147,
    BKey_KEYSTONEDOWN            =  148,
    BKey_ZOOM                    =  149,
    BKey_ZOOMIN                  =  150,
    BKey_ZOOMOUT                 =  151,
    BKey_FOCUS                   =  152,
    BKey_FOCUSUP                 =  153,
    BKey_FOCUSDOWN               =  154,
    BKey_PICTUREFREEZE           =  155,
    BKey_AUTOADJUST              =  156,
    BKey_PLAY_PAUSE              =  157,
    BKey_RESERVED15              =  158,
    BKey_RESERVED16              =  159,
    BKey_RESERVED17              =  160,
    BKey_AMAZON                  =  161,
    BKey_IPOD                    =  162,
    BKey_ROKU                    =  163,
    BKey_YAHOO                   =  164,
    BKey_HULU                    =  165,
    BKey_SPOTIFY                 =  166,
    BKey_RESERVED24              =  167,
    BKey_RESERVED25              =  168,
    BKey_RESERVED26              =  169,
    BKey_RESERVED27              =  170,
    BKey_RESERVED28              =  171,
    BKey_RESERVED29              =  172,
    BKey_RESERVED30              =  173,
    BKey_RESERVED31              =  174,
    BKey_RESERVED32              =  175,
    BKey_SD                      =  176, /* Pick for Japan Market Codesets ONLY  176 TO 244 */
    BKey_DIGIT_11                =  177, 
    BKey_DIGIT_12                =  178, 
    BKey_DATA                    =  179, 
    BKey_ANALOG_TERREST          =  180, 
    BKey_DIGITAL_TERREST         =  181, 
    BKey_BROADCAST_SAT           =  182, 
    BKey_COM_SAT                 =  183, 
    BKey_TUNER_SELECT            =  184, 
    BKey_Analog_1                =  185, 
    BKey_Analog_2                =  186, 
    BKey_Analog_3                =  187, 
    BKey_Analog_4                =  188, 
    BKey_Analog_5                =  189, 
    BKey_Analog_6                =  190, 
    BKey_Analog_7                =  191, 
    BKey_Analog_8                =  192, 
    BKey_Analog_9                =  193, 
    BKey_Analog_10               =  194, 
    BKey_Analog_11               =  195, 
    BKey_Analog_12               =  196, 
    BKey_Digital_1               =  197, 
    BKey_Digital_2               =  198, 
    BKey_Digital_3               =  199, 
    BKey_Digital_4               =  200, 
    BKey_Digital_5               =  201, 
    BKey_Digital_6               =  202, 
    BKey_Digital_7               =  203, 
    BKey_Digital_8               =  204, 
    BKey_Digital_9               =  205, 
    BKey_Digital_10              =  206, 
    BKey_Digital_11              =  207, 
    BKey_Digital_12              =  208, 
    BKey_Broadcast_Sat_1         =  209, 
    BKey_Broadcast_Sat_2         =  210, 
    BKey_Broadcast_Sat_3         =  211, 
    BKey_Broadcast_Sat_4         =  212, 
    BKey_Broadcast_Sat_5         =  213, 
    BKey_Broadcast_Sat_6         =  214, 
    BKey_Broadcast_Sat_7         =  215, 
    BKey_Broadcast_Sat_8         =  216, 
    BKey_Broadcast_Sat_9         =  217, 
    BKey_Broadcast_Sat_10        =  218, 
    BKey_Broadcast_Sat_11        =  219, 
    BKey_Broadcast_Sat_12        =  220, 
    BKey_Comm_Sat_1              =  221, 
    BKey_Comm_Sat_2              =  222, 
    BKey_Comm_Sat_3              =  223, 
    BKey_Comm_Sat_4              =  224, 
    BKey_Comm_Sat_5              =  225, 
    BKey_Comm_Sat_6              =  226, 
    BKey_Comm_Sat_7              =  227, 
    BKey_Comm_Sat_8              =  228, 
    BKey_Comm_Sat_9              =  229, 
    BKey_Comm_Sat_10             =  230, 
    BKey_Comm_Sat_11             =  231, 
    BKey_Comm_Sat_12             =  232, 
    BKey_Program_Info            =  233, 
    BKey_Program_Nav             =  234, 
    BKey_View_Rec_Schedules      =  235, 
    BKey_Delete                  =  236, 
    BKey_Rotate_Right            =  237, 
    BKey_Rotate_Left             =  238, 
    BKey_Rotate_Center           =  239,
    BKey_Skype                   =  240,
    BKey_Time_Slip               =  241,
    BKey_Radio_TV                =  242,
    BKey_Counter_Program         =  243,
    BKey_Chapter_Mark            =  244,
    BKey_MAX                     =  255,

    BKey_Audio_TV                = 0x10f1,
    BKey_Audio_Amp               = 0x10f2,
    UKey_active_source           = 0x1082,                                            
    UKey_set_audio_mode          = 0x1072,

    /* discrete inputs */
    UKey_component_1             = 0x2009, 
    UKey_component_2             = 0x200A, 
    UKey_component_3             = 0x200B,
    UKey_component_4             = 0x200C,
    UKey_DVI                     = 0x200F,
    UKey_DVR_PVR                 = 0x2011,

    UKey_discrete_hdmi1          = 0x2015, /* hdmi 1 */
    UKey_discrete_hdmi2          = 0x2016, /* hdmi 2 */
    UKey_discrete_hdmi3          = 0x2017, /* hdmi 3 */
    UKey_discrete_hdmi4          = 0x2018, /* hdmi 4 */
    UKey_discrete_hdmi5          = 0x2019, /* hdmi 5 */

    UKey_PC                      = 0x201A,
    UKey_Photo                   = 0x201C,
    UKey_USB                     = 0x2025,
    UKey_Video                   = 0x2026,
	UKey_discrete_input1         = 0x2027, /* input 1 */
	UKey_discrete_input2         = 0x2028, /* input 2 */
	UKey_discrete_input3         = 0x2029, /* input 3 */
	UKey_discrete_input4         = 0x202a, /* input 4 */
	UKey_discrete_input5         = 0x202b, /* input 5 */
	UKey_discrete_input6         = 0x202c, /* input 6 */
	UKey_discrete_input7         = 0x202d, /* input 7 */
	UKey_discrete_input8         = 0x202e, /* input 8 */
	UKey_discrete_input9         = 0x202f, /* input 9 */
	UKey_discrete_input10        = 0x2030, /* input 10 */

    UKey_Bluray                  = 0x203C,
    UKey_Cable                   = 0x203D,
    UKey_CD                      = 0x203E,
    UKey_CD_R                    = 0x203F,
    UKey_Game                    = 0x2043,

    UKey_discrete_hdmi6          = 0x2046, /* hdmi 6 */
    UKey_discrete_hdmi7          = 0x2047,  /* hdmi 7 */

    UKey_Minidisc                = 0x2049, 
    UKey_Phono                   = 0x204C,
    UKey_SAT                     = 0x204D,
    UKey_Tape                    = 0x2053,

    UKey_unknown                 = 0x20ff  /* place holder */
}UEI_func_id_t;                           
                                            
#define UKey_input_max (UKey_Tape)
#define UKey_input_min (UKey_component_1)
         
                  
/* types of control methods used in CtrlPlus */                                       
typedef enum {                                                                        
    UEI_trust_rule     = 0,                                                                 
    UEI_trust_extended = 1,
    UEI_trust_learned  = 2
} UEI_trust_t; 
                                                                                      
                                                                                      
/* types of control methods used in CtrlPlus */                                       
typedef enum {                                                                        
    UEI_ctrl_auto = 0,
    UEI_ctrl_cec = 1,                                                                 
    UEI_ctrl_ir  = 2,                                                                 
    UEI_ctrl_ip  = 3                                                                  
} UEI_preferred_ctrl_t;                                                               

typedef enum UEI_blast_mode_e                                                  
{                                                                              
    UEI_blast_mode_continue = 0x00,                                            
    UEI_blast_mode_macro    = 0x80,                                            
    UEI_blast_mode_single   = 0xC0,                                            
    UEI_blast_mode_stop     = 0xF0, 
    UEI_blast_mode_invalid  = 0xFF                                             
}UEI_blast_mode_t;                                                             
                                                                               
typedef enum UEI_user_key_flag_e{
    UEI_key_flag_down  = 0x00  , 
    UEI_key_flag_rpt   = 0x01  , 
    UEI_key_flag_up    = 0x02    
}UEI_user_key_flag_t;

/* geofence type */
typedef enum UEI_online_locale_info_type_e
{
    UEI_online_locale_info_country_index        = 0x00,
    UEI_online_locale_info_province_index       = 0x01,
    UEI_online_locale_info_city_index           = 0x02,
    UEI_online_locale_info_zipcode_value        = 0x03,
    UEI_online_locale_info_geofence_id          = 0x04
} UEI_online_locale_info_type_t;

/* ============================================== */                                                                                                                           
/* from ControlPlus to host, call back or events  */                                       
typedef int     (*UEI_send_host_data_func_t )(const char * xml, int xml_sz);               
                                                                                           
typedef void *    UEI_sys_config_vt;                                                       
                                                                                           
                                                                                           
typedef enum {                                                                             
    UEI_set_audio_mode_tv  = 0,                                                            
    UEI_set_audio_mode_avr = 1                                                             
}UEI_set_audio_mode_t;                                                                     

typedef struct blaster_map_entry_s{
    char *input;
    char *output;
}blaster_map_entry_t;

typedef struct blaster_map_row_s{
    UEI_device_idx_t  dev_id;
    int n_entries;
    blaster_map_entry_t **blaster_entries_arr;
}blaster_map_row_t;

typedef struct blaster_s{
    char *name;
    char *prod_id;
}uei_blaster_t;

typedef struct interface_s{
    char *name;
    char *protocol;
    char *rm_type_id_str;
    char *default_blaster;
}uei_remote_interface_t;

typedef struct uei_blaster_map_s{

    int                         n_interfaces;
    uei_remote_interface_t **   interfaces;
    int                         n_blasters;
    uei_blaster_t **            blasters; 

    int                         n_blaster_map_rows;
    blaster_map_row_t **        blaster_map_rows_arr;
}uei_blaster_map_t;



typedef enum UEI_dev_missing_attr_e
{
    UEI_dev_missing_rule             = 0x00010000,   /* rule */
    UEI_dev_missing_discrete_ir      = 0x00080000, 
    UEI_dev_missing_phy              = 0x00000080,   /* physical address */       
    UEI_dev_missing_activity_types   = 0x00020000    /* activity types */

}UEI_dev_missing_attr_t;


/* for learn data*/

typedef enum UEI_learn_state_e
{
    UEI_ir_learn_none,  /* no learn process */
    UEI_ir_learn_idle,
    UEI_ir_learn_failed,
    UEI_ir_learn_busy,  
    UEI_ir_learn_ready
}UEI_learn_state_t;

typedef int (*UEI_learn_callback_ft)( UEI_device_idx_t          dev_id,
                                      UEI_func_id_t             func_id,
                                      UEI_result_t              status ,
                                      UEI_learn_state_t         learn_result );

typedef enum UEI_dev_add_method_e
{
    UEI_dev_add_by_auto = 0, /* no learn process */
    UEI_dev_add_by_user = 1,
    UEI_dev_add_by_online      = 0x02,
    UEI_dev_add_by_unprocessed = 0x04,
    UEI_dev_add_by_no_spd      = 0x08,
    UEI_dev_add_by_predictive  = 0x10,
    UEI_dev_add_method_ignore  = 0xFF /* do not update */
}UEI_dev_add_method_t;

typedef enum UEI_dev_ctrl_types_e
{
    CTRL_CEC_BIT      =0x01,
    CTRL_IP_BIT       =0x02,
    CTRL_IR_BIT       =0x04,
    CTRL_BITS_IGNORE  =0x40 /* do not update */
}UEI_dev_ctrl_types_t;

/* for lookup meta data */
typedef enum raw_data_type_s
{
    UEI_data_invalid = 0,
    UEI_data_predictive,
    UEI_data_auto_lookup,
    UEI_data_type_max
}UEI_data_info_type_t;

/* for rule type  */
typedef enum UEI_rule_type_s
{
    UEI_rule_type_device = 0x3F,
    UEI_rule_type_brand  = 0x7F,
    UEI_rule_type_model  = 0xBF
}UEI_rule_type_t;

/* config data type */
typedef enum config_data_type_s
{
    UEI_config_data_invalid = 0,
    UEI_config_data_integer, /* bool or int */
    UEI_config_data_string,
    UEI_config_data_type_max
}UEI_config_data_type_t;

UEI_result_t 
get_configuration_item_value(const char* item_name, void* pValue,  UEI_config_data_type_t data_type); 
/* retrieve item value from config (.conf )file assume pValue is valid and data size big enough */


#define kstr_UEI_event_config_changed       "config changed"
#define kstr_UEI_event_activity_switched    "activity switched"
#define kstr_UEI_event_control_changed      "control changed"
#define kstr_UEI_OSM_discrete_cs            "disc_cs"
#define kstr_UEI_Unknown                    "Unknown"
#define kstr_UEI_Unknown_cs                 "T9999"

#define kstr_UEI_attr_model                 "model"
#define kstr_UEI_attr_discrete_cs           kstr_UEI_OSM_discrete_cs

#ifdef __cplusplus
}
#endif

#endif
