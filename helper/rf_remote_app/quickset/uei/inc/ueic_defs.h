/**
 * @file        ueic_defs.h
 * @brief       Common definitions for the QuickSet library.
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


#ifndef _UEIC_DEFS_H
#define _UEIC_DEFS_H

#include "ueic_status.h"

/* typedef    void  *  	QS_IR_list_t;    ;<deprecated rev 2.4.8> */ 

/**
 * @typedef QS_name_t
 * @brief A const string type. 
 */
typedef const char *        QS_name_t  ;
typedef       char *        QS_str_t   ;

/**
 * @typedef QS_index_t
 * @brief A signed integer type. 
 */
typedef signed int          QS_index_t ;
typedef signed int          QS_size_t  ;

#if HAVE_STDINT_H == 1

#include <stdint.h>
typedef uint32_t           QS_u32      ;
typedef uint16_t           QS_u16      ;
typedef uint8_t            QS_u8       ;

typedef int32_t            QS_s32      ;
typedef int16_t            QS_s16      ;
typedef int8_t             QS_s8       ;

#else

#ifdef USE_8_BYTE_LONG
typedef unsigned int        QS_u32     ;
/* __intptr_t_defined from stdint.h */
#ifndef __intptr_t_defined
typedef int                intptr_t    ; 
#define __intptr_t_defined
#endif
#else
typedef unsigned long       QS_u32     ;
/* __intptr_t_defined from stdint.h */
#ifndef __intptr_t_defined
typedef long                intptr_t   ;
#define __intptr_t_defined
#endif
#endif
typedef unsigned short      QS_u16     ;
typedef unsigned char       QS_u8      ;

/* typedef long long    		QS_s64     ;<deprecated rev 2.4.8> */
typedef long         		QS_s32     ;
typedef short        		QS_s16     ;
typedef char         		QS_s8      ;

#endif 

#define QS_Null 0

#define NUM_ELEMENTS(a) (sizeof(a) / sizeof(a[0]))


#ifndef kNull
   #define kNull 0
#endif
#ifndef NULL
   #define NULL 0
#endif

#ifndef HIGH
   #define HIGH 1
#endif

#ifndef LOW
   #define LOW 0
#endif

#ifdef ___needs_int_type_
typedef unsigned int		QS_uint;
typedef signed int			QS_sint;
#endif

/* This really belongs in limits.h but we don't have such a thing and there's not much to it. */

#define S24_MAX	8388607
#define S24_MIN	(-S24_MAX - 1)
#define U24_MAX (S24_MAX * 2 + 1)

/**
 * @typedef QS_status_t
 * @brief Provides values that define success or failure.
 */
typedef enum{
    QS_fail = -1, /**< Failure. */
    QS_ok = 0      /**< Success. */
} QS_status_t;

/**
 * @typedef QS_bool_t
 * @brief Provides definition of Boolean values.
 */
typedef enum{
    QS_true = (1==1), /**< Boolean TRUE */
    QS_false = (1!=1) /**< Boolean FALSE */
} QS_bool_t;

typedef enum{

    QS_st_invalid = -1,
    QS_st_init = 0,
    QS_st_has_type = 1,
    QS_st_has_brand = 2,
    QS_st_has_model = 3,
    QS_st_has_codeset = 4

} QS_state_t;


/**
 * @brief      Collection of fuzzy logic flags.
 * <a name="SC_ueic_fuzzyFlags_t"></a>
 *
 * This collection of fuzzy flag bits can store fuzzy flags using bit-wise-or.
 * For example, the following code stores the FUZZY_2ND_SORT_ASC and 
 * FUZZY_CASE_SENSITIVE flags in a single fuzzy_flags_t 
 * variable. 
 * @code
 *     fuzzy_flags_t flags = 0;
 *     flags = FUZZY_2ND_SORT_ASC | FUZZY_CASE_SENSITIVE;
 * @endcode
 */

typedef enum ueic_fuzzyFlags_t
{
/**
 * @brief      Used if no flags are needed.
 *
 * This flag can be passed in to represent no flag options. If other
 * flags are passed in with this flag, those other flags take
 * priority over this flag.
 */
    FUZZY_CLEAR = 0x0000,

/**
 * @brief      Flags fuzzy logic to standardize ambiguous characters.
 *
 * If present, ambiguous characters (for example, l and 1) are taken as the same
 * character when compared.
 */
    FUZZY_STANDARDIZE_AMBIGUOUS_CHARS = 0x0001,

/**
 * @brief      Sort models of the same fuzzy value in ascending alphanumeric
 *             order
 *
 * If present, all returned models with the same fuzzy value are sorted
 * in ascending alphanumeric order. This flag and the FUZZY_2ND_SORT_DESC
 * flag are mutually exclusive. If both flags are passed to a function, the
 * function should return a #ueic_mutual_exclusivity_error. If neither a FUZZY_2ND_SORT_ASC or
 * FUZZY_2ND_SORT_DESC flag is present, returned models with the same fuzzy
 * value will not be sorted.
 */
    FUZZY_2ND_SORT_ASC = 0x0020,

/**
 * @brief      Sort models of the same fuzzy value in descending alphanumeric
 *             order.
 *
 * If present, all returned models with the same fuzzy value will be sorted
 * in descending alphanumeric order. This flag and the FUZZY_2ND_SORT_ASC
 * flag are mutually exclusive. If both flags are passed to a function, the
 * function should return a #ueic_mutual_exclusivity_error. If neither a FUZZY_2ND_SORT_ASC or
 * FUZZY_2ND_SORT_DESC flag is present, returned models with the same fuzzy
 * value will not be sorted.
 */
    FUZZY_2ND_SORT_DESC = 0x0040,

/**
 * @brief      Fuzzy string comparisons are case sensitive.
 * 
 * If present, all fuzzy string comparison will be case sensitive.  If
 * this flag is not present, then fuzzy string comparison will NOT be case
 * sensitive.
 */
    FUZZY_CASE_SENSITIVE	= 0x0080,

/**
 * @brief      Non Critical Characters will be removed from the string before
 *              matching the string.
 *
 * If present, Non Critical characters (such as '.','-', etc) are taken as removable
 * character from the String.
 */
    FUZZY_NONCRITICAL_CHARS = 0x0100,

/**
 * @brief      Marching at leading position scores higher.
 *
 * If present, strings with matching leading characters scores
 *              higher than others.
 */
    FUZZY_FAVOR_LEADING_CHAR    = 0x0200,

/**
 * @brief      Default value of fuzzy properties 
 *  
 * If fuzzy property is not set, by default model strings with 
 * matching leading characters score higher and all returned 
 * models with the same fuzzy value will be sorted in ascending 
 * alphanumeric order. 
 */
   FUZZY_DEFAULT = FUZZY_FAVOR_LEADING_CHAR | FUZZY_2ND_SORT_ASC

} ueic_fuzzyFlags_t;

/**
 * @brief       Defines modes encountered in a remote control
 *              unit.
 */
typedef enum remote_mode_e
{
	unlocked = 0,
	cable_mode = 1,
	tv_mode = 2,
	dvd_mode = 4,
	aud_mode = 5,
	aux_mode = 6,
	sat_mode = 7,
	aux2_mode = 8,
	aux3_mode = 9,
	INVALID_mode = 10
}remote_mode_t;

/* Optimized Setup Maps */

/**
 * @typedef QS_osm_key_t
 * @brief       Defines the key codes.
 * See file ueic_defs.h for a complete listing of codes.
 */
typedef enum
{
    kKey_INVALID                 = -1, /**< Invalid key. */

    kKey_POWER                   =  1,
    kKey_POWER_ON                =  2,
    kKey_POWER_OFF               =  3,
    kKey_CHANNEL_UP              =  4,
    kKey_CHANNEL_DOWN            =  5,
    kKey_VOLUME_UP               =  6,
    kKey_VOLUME_DOWN             =  7,
    kKey_MUTE                    =  8,
    kKey_DIGIT_1                 =  9,
    kKey_DIGIT_2                 =  10,
    kKey_DIGIT_3                 =  11,
    kKey_DIGIT_4                 =  12,
    kKey_DIGIT_5                 =  13,
    kKey_DIGIT_6                 =  14,
    kKey_DIGIT_7                 =  15,
    kKey_DIGIT_8                 =  16,
    kKey_DIGIT_9                 =  17,
    kKey_DIGIT_0                 =  18,
    kKey_CHANNEL_ENTER           =  19,
    kKey__100                    =  20,
    kKey_LAST_CHANNEL            =  21,
    kKey_INPUT                   =  22,
    kKey_EXTERNAL                =  23,
    kKey_PLAY                    =  24,
    kKey_STOP                    =  25,
    kKey_PAUSE                   =  26,
    kKey_REWIND                  =  27,
    kKey_FAST_FORWARD            =  28,
    kKey_RECORD                  =  29,
    kKey_SKIP_FWD                =  30,
    kKey_SKIP_REVERSE            =  31,
    kKey_LIVE                    =  32,
    kKey_SOURCE_MENU             =  33,
    kKey_DEVICE_MENU             =  34,
    kKey_GUIDE                   =  35,
    kKey_EXIT                    =  36,
    kKey_BACK                    =  37,
    kKey_CURSOR_UP               =  38,
    kKey_CURSOR_DOWN             =  39,
    kKey_CURSOR_LEFT             =  40,
    kKey_CURSOR_RIGHT            =  41,
    kKey_MENU_SELECT             =  42,
    kKey_PAGE_UP                 =  43,
    kKey_PAGE_DOWN               =  44,
    kKey_FAVORITE                =  45,
    kKey_DISPLAY                 =  46,
    kKey_FORMAT                  =  47,
    kKey_SAP                     =  48,     
    kKey_SURROUND                =  49,     
    kKey_SLOW                    =  50,      
    kKey_DELIMITER               =  51,      
    kKey_RANDOM                  =  52,      
    kKey_PIP_ON                  =  53,      
    kKey_PIP_OFF                 =  54,      
    kKey_PIP_FREEZE              =  55,      
    kKey_PIP_SWAP                =  56,      
    kKey_PIP_MOVE                =  57,      
    kKey_PIP_INPUT               =  58,      
    kKey_PIP_CHANNEL_UP          =  59,      
    kKey_PIP_CHANNEL_DOWN        =  60,      
    kKey_PIP_MULTI               =  61,   
    kKey_INPUT_1                 =  62,
    kKey_INPUT_2                 =  63,
    kKey_INPUT_3                 =  64,
    kKey_INPUT_4                 =  65,
    kKey_INPUT_5                 =  66,
    kKey_INPUT_6                 =  67,
    kKey_INPUT_7                 =  68,
    kKey_INPUT_8                 =  69,
    kKey_INPUT_9                 =  70,
    kKey_INPUT_10                =  71,
    kKey_List                    =  72,
    kKey_HDMI1                   =  73,
    kKey_HDMI2                   =  74,
    kKey_HDMI3                   =  75,
    kKey_HDMI4                   =  76,
    kKey_RED                     =  77,
    kKey_GREEN                   =  78, 
    kKey_YELLOW                  =  79, 
    kKey_BLUE                    =  80, 
    kKey_HDMI5                   =  81,
    kKey_A                       =  82,
    kKey_B                       =  83,
    kKey_C                       =  84,
    kKey_D                       =  85,
    kKey_WEB_INTERNET            =  86,
    kKey_WIDGETS_APPS            =  87,
    kKey_LINK                    =  88,
    kKey_3D_VIDEO                =  89,
    kKey_PICTURE_MODE            =  90,
    kKey_SOUND_MODE              =  91,
    kKey_CLEAR_CANCEL            =  92,
    kKey_STANDBY                 =  93,
    kKey_SLEEP                   =  94,
    kKey_OPEN_CLOSE_EJECT        =  95,
    kKey_PVR_MENU                =  96,
    kKey_POPUP_MENU              =  97,
    kKey_TITLE_MENU              =  98,
    kKey_QUICK_SKIP              =  99,
    kKey_INSTANT_REPLAY          =  100,
    kKey_DAY__                   =  101,
    kKey_DAY_                    =  102,
    kKey_SUBTITLE                =  103,
    kKey_RECORD_SPEED            =  104,
    kKey_RECORDINGS              =  105,
    kKey_TEXT_ON                 =  106,
    kKey_TEXT_OFF                =  107,
    kKey_TEXT_HOLD               =  108,
    kKey_TEXT_MIX                =  109, 
    kKey_TEXT_EXPAND             =  110, 
    kKey_TIME                    =  111, 
    kKey_TEXT_UPDATE             =  112, 
    kKey_TEXT_I_MARK             =  113, 
    kKey_TEXT_REVEAL             =  114, 
    kKey_WHITE                   =  115, 
    kKey_PURPLE                  =  116, 
    kKey_TV_DTV                  =  117, 
    kKey_DTV                     =  118, 
    kKey_ATV                     =  119, 
    kKey_DASH                    =  120, 
    kKey_HOME                    =  121, 
    kKey_INTERACTIVE             =  122, 
    kKey_SERVICES                =  123, 
    kKey_BLU_RAY                 =  124, 
    kKey_PC                      =  125, 
    kKey_COMPONENT_1             =  126, 
    kKey_COMPONENT_2             =  127, 
    kKey_COMPONENT_3             =  128, 
    kKey_DVI_1                   =  129, 
    kKey_DVI_2                   =  130, 
    kKey_GAME                    =  131, 
    kKey_AUX_2                   =  132, 
    kKey_AUX_3                   =  133, 
    kKey_Netflix                 =  134, 
    kKey_Vudu                    =  135, 
    kKey_HELP                    =  136,
    kKey_RECORD_STOP             =  137,
    kKey_OPTION                  =  138,
    kKey_TOOLS                   =  139,
    kKey_SKYPE                   =  140,
    kKey_PANDORA                 =  141,
    kKey_YOUTUBE                 =  142,
    kKey_AUDIODESCRIPTION        =  143,
    kKey_SCREENSIZE              =  144,
    kKey_BLACKSCREEN             =  145,
    kKey_KEYSTONE                =  146,
    kKey_KEYSTONEUP              =  147,
    kKey_KEYSTONEDOWN            =  148,
    kKey_ZOOM                    =  149,
    kKey_ZOOMIN                  =  150,
    kKey_ZOOMOUT                 =  151,
    kKey_FOCUS                   =  152,
    kKey_FOCUSUP                 =  153,
    kKey_FOCUSDOWN               =  154,
    kKey_PICTUREFREEZE           =  155,
    kKey_AUTOADJUST              =  156,
    kKey_PLAY_PAUSE              =  157,
    kKey_RESERVED15              =  158,
    kKey_RESERVED16              =  159,
    kKey_RESERVED17              =  160,
    kKey_AMAZON                  =  161,
    kKey_IPOD                    =  162,
    kKey_ROKU                    =  163,
    kKey_YAHOO                   =  164,
    kKey_HULU                    =  165,
    kKey_SPOTIFY                 =  166,
    kKey_RESERVED24              =  167,
    kKey_RESERVED25              =  168,
    kKey_RESERVED26              =  169,
    kKey_RESERVED27              =  170,
    kKey_RESERVED28              =  171,
    kKey_RESERVED29              =  172,
    kKey_RESERVED30              =  173,
    kKey_RESERVED31              =  174,
    kKey_RESERVED32              =  175,
    kKey_SD                      =  176, /* Pick for Japan Market Codesets ONLY  176 TO 244 */
    kKey_DIGIT_11                =  177, 
    kKey_DIGIT_12                =  178, 
    kKey_DATA                    =  179, 
    kKey_ANALOG_TERREST          =  180, 
    kKey_DIGITAL_TERREST         =  181, 
    kKey_BROADCAST_SAT           =  182, 
    kKey_COM_SAT                 =  183, 
    kKey_TUNER_SELECT            =  184, 
    kKey_Analog_1                =  185, 
    kKey_Analog_2                =  186, 
    kKey_Analog_3                =  187, 
    kKey_Analog_4                =  188, 
    kKey_Analog_5                =  189, 
    kKey_Analog_6                =  190, 
    kKey_Analog_7                =  191, 
    kKey_Analog_8                =  192, 
    kKey_Analog_9                =  193, 
    kKey_Analog_10               =  194, 
    kKey_Analog_11               =  195, 
    kKey_Analog_12               =  196, 
    kKey_Digital_1               =  197, 
    kKey_Digital_2               =  198, 
    kKey_Digital_3               =  199, 
    kKey_Digital_4               =  200, 
    kKey_Digital_5               =  201, 
    kKey_Digital_6               =  202, 
    kKey_Digital_7               =  203, 
    kKey_Digital_8               =  204, 
    kKey_Digital_9               =  205, 
    kKey_Digital_10              =  206, 
    kKey_Digital_11              =  207, 
    kKey_Digital_12              =  208, 
    kKey_Broadcast_Sat_1         =  209, 
    kKey_Broadcast_Sat_2         =  210, 
    kKey_Broadcast_Sat_3         =  211, 
    kKey_Broadcast_Sat_4         =  212, 
    kKey_Broadcast_Sat_5         =  213, 
    kKey_Broadcast_Sat_6         =  214, 
    kKey_Broadcast_Sat_7         =  215, 
    kKey_Broadcast_Sat_8         =  216, 
    kKey_Broadcast_Sat_9         =  217, 
    kKey_Broadcast_Sat_10        =  218, 
    kKey_Broadcast_Sat_11        =  219, 
    kKey_Broadcast_Sat_12        =  220, 
    kKey_Comm_Sat_1              =  221, 
    kKey_Comm_Sat_2              =  222, 
    kKey_Comm_Sat_3              =  223, 
    kKey_Comm_Sat_4              =  224, 
    kKey_Comm_Sat_5              =  225, 
    kKey_Comm_Sat_6              =  226, 
    kKey_Comm_Sat_7              =  227, 
    kKey_Comm_Sat_8              =  228, 
    kKey_Comm_Sat_9              =  229, 
    kKey_Comm_Sat_10             =  230, 
    kKey_Comm_Sat_11             =  231, 
    kKey_Comm_Sat_12             =  232, 
    kKey_Program_Info            =  233, 
    kKey_Program_Nav             =  234, 
    kKey_View_Rec_Schedules      =  235, 
    kKey_Delete                  =  236, 
    kKey_Rotate_Right            =  237, 
    kKey_Rotate_Left             =  238, 
    kKey_Rotate_Center           =  239,
    kKey_Skype                   =  240,
    kKey_Time_Slip               =  241,
    kKey_Radio_TV                =  242,
    kKey_Counter_Program         =  243,
    kKey_Chapter_Mark            =  244
} QS_osm_key_t;

/**
 * @typedef QS_osm_user_response_t
 * @brief Defines flags that may be used in testing.
 */
typedef enum {
    UNKNOWN = -1,      /**< Unknown result. */
    WORKED = 0,        /**< Worked. */
    DID_NOT_WORK = 1   /**< Did not work. */
} QS_osm_user_response_t;

typedef enum
{    
    kResult_GET_NEXT = 1, /**< There are more keys to test. Continue testing */
    kResult_SUCCESS = 2,  /**< No more keys to test. Successful */
    kResult_FAILED = 3,   /**< Failed to get codeset from search. Restart whole process. */
    kResult_ERROR = -1    /**< This attempt caused an error. */
    
} QS_osm_test_result_response_t;

#ifndef _QS_PRELUDE
    #include <stdlib.h>
    #include <string.h>
    #include <stdio.h>
#else
    #include _QS_PRELUDE
#endif

#ifdef _GNU_EXT
    #include <stdlib.h>
    #include <string.h>
    #include <stdio.h>
#endif

#ifndef QS_LITTLE_ENDIAN_BYTE_ORDER
    #define QS_LITTLE_ENDIAN_BYTE_ORDER 1234
#endif
#ifndef QS_BIG_ENDIAN_BYTE_ORDER
    #define QS_BIG_ENDIAN_BYTE_ORDER 4321
#endif

#ifndef BYTE_ORDER
    #define BYTE_ORDER 1234
#endif

#if (BYTE_ORDER != QS_LITTLE_ENDIAN_BYTE_ORDER) && (BYTE_ORDER != QS_BIG_ENDIAN_BYTE_ORDER)
    #error The host system is an unsupported byte ordering!
#endif

/**
 * @typedef QS_log_type_t
 * @brief                   This type indicates the method of 
 *                          logging debug messages. It should be
 *                          used when accessing logging APIs.
 */
typedef enum {
    QSLOGTYPE_NONE = 0,   /**< Used when there is no output defined. */
    QSLOGTYPE_STDOUT = 1,    /**< Send the output to stdout. */
    QSLOGTYPE_FILE = 2,     /**< Send the output to a file.  */
    QSLOGTYPE_BUFFER = 3,   /**< Deprecated: Store the output in a buffer. */
    QSLOGTYPE_ANDROID = 4,  /**< Send the output to Android.  */
    QSLOGTYPE_WINDOWS = 5,   /**< Send the output to Windows output. */
    QSLOGTYPE_TIZEN = 6     /**< Send the output to Tizen.  */
} QS_log_type_t;

/**
 * @typedef QS_region_code_type_t
 * @brief      The region code type.
 *
 *    QS_region_code_type_zipcode   The U.S. zipcode type.
 * 
 */
typedef enum {
    QS_region_code_type_zipcode = 1
} QS_region_code_type_t;

/**
 * @typedef QS_query_mode_t
 * @brief                   This query mode data indicates the
 *                          current enabled local database query methods.
 */
typedef enum {

    QS_query_invalid = -1,  /**< QuickSet did not start properly. */
    QS_query_normal = 0,    /**< All supported query methods are enabled. */
    QS_query_no_model = 1       /**< Querying model data is disabled. */
} QS_query_mode_t;


/**
 * @typedef                 QS_query_mode_reset_t
 * @brief                   This flag instructs how to set
 *                          the blaster download threshold.
 */
typedef enum {

    QS_query_reset_normal = 0,  /**< Reset the counter, and set the threshold to normal (100). */
    QS_query_reset_test = 1        /**< Reset the counter, and set the threshold to test level (5).  */

} QS_query_mode_reset_t;

/**
 * @brief        <a name="REF_QS_data_flag_t"></a>This flag defines how the data obtained from 
 *               the online database is to be treated.
 *
 *               <b>QS_append</b>      flag discards the data common to local database
 *                              and appends the rest to the internal data cache. \n
 *               <b>QS_replace</b>     flag replaces the existing data list with the new
 *                              data from online database. \n
 *               <b>QS_exclude_old</b> flag discards the data common to local database
 *                              and replaces the internal cache with data only
 *                              available in the online database. \n
 */
typedef enum {

    QS_append = 0,  /**< Discards the data common to local database and appends 
	                     the rest to the internal data cache. */
    QS_replace = 1,     /**< Replaces the existing data list with the new data from online database. */
    QS_exclude_old = 2     /**< Discards the data common to local database and replaces 
	                        the internal cache with data only available in the online database. */

}QS_data_flag_t;

#ifdef _IR_LEARNER_
/*For IR learner*/
typedef struct QS_irb_waveform_s{
        int numToggleIndex;
        int dutyCycle;
        int carrierFrequency;

        int  numCharTimes;
        int *characteristicTime;

        int  numMakeTimes;
        int *makeTimes;

        int  numRepeatTimes;
        int *repeatTimes;

        int  numBreakTimes;
        int *breakTimes;
}QS_irb_waveform_t;
#endif

typedef ueic_status_t UEI_result_t;

/**
 * @typedef QS_session_mode_t
 * @brief Defines flags used to specify which database to search.
 */
typedef enum {
    QS_session_mode_invalid = 0,  /**< Invalid state. */
    QS_session_mode_local = 1,    /**< Local DB transactions only. */
    QS_session_mode_online = 2,   /**< Online DB transactions only. */
    QS_session_mode_auto = 3,      /**< Try local, then online transactions. */
    QS_session_mode_auto_online = 4      /**< Try online, then local transactions. */
} QS_session_mode_t;

typedef QS_u32 UEI_session_t;

typedef int     (*UEI_send_host_log_func_t )(QS_u32 severity, const char* msg);           

/* for custom platform http callback */
typedef ueic_status_t  (*UEI_http_post_callback_t)(const char* in_buf, size_t in_buf_sz, 
                                            const char *url, const char * content_type,
                                            const char * ca_cert,  
                                            const char * proxy  ,
                                            int   use_signal     ,
                                            long  online_timeout_ms ,
                                            long  online_connecttimeout_ms,
                                            char **out_buf, 
                                            size_t *out_buf_sz );


/* ---------------------------- */
/* device types                 */

/* Device Activity Type (DAT) */
typedef enum {
    UEI_DAT_vid_render  = 0x00,
    UEI_DAT_aud_render  = 0x01,
    UEI_DAT_ota         = 0x02,
    UEI_DAT_music       = 0x03,
    UEI_DAT_stb         = 0x04,
    UEI_DAT_ott         = 0x05,
    UEI_DAT_movie       = 0x06,
    UEI_DAT_home        = 0x07,
    UEI_DAT_game        = 0x08,
    UEI_DAT_switch      = 0x09,
    UEI_DAT_generic     = 0x00FE,
    UEI_DAT_unknown     = 0x00FF,
    UEI_DAT_invalid     = 0xFFFF
} UEI_device_activity_t;

#define kstr_UEI_DAT_vid_render "TV"     
#define kstr_UEI_DAT_aud_render "Audio"  
#define kstr_UEI_DAT_ota        "OTA"    
#define kstr_UEI_DAT_music      "Music"         
#define kstr_UEI_DAT_stb        "STB"             
#define kstr_UEI_DAT_ott        "OTT"    
#define kstr_UEI_DAT_movie      "Movie"  
#define kstr_UEI_DAT_home       "Home"   
#define kstr_UEI_DAT_game       "Game"   
#define kstr_UEI_DAT_switch     "Switch"   
#define kstr_UEI_DAT_invalid    "invalid"
#define kstr_UEI_DAT_unknown    "Unknown"



typedef enum {
    Ulog_level_verbose  = 50,
    Ulog_level_info     = 70,
    Ulog_level_warning  = 80,
    Ulog_level_error    = 90
}UEI_log_level_t; 

typedef enum {
    UEI_DEFAULT_LOOKUP  = 0,
    UEI_REGION_LOOKUP   = 1,
    UEI_ZIPCODE_LOOKUP  = 2,
    UEI_PROVINCE_LOOKUP = 3,
    UEI_CITY_LOOKUP     = 4,
    UEI_LOOKUP_MAX      = 5
}UEI_locale_lookup_t;

#define UEI_NO_DATA_INDEX -1

/*
******************************************************************************** 
* Geofencing 
********************************************************************************
*/
typedef enum {
    GEOFENCE_NAME_EXACT_MATCH   = 1,
    GEOFENCE_NAME_STARTS_WITH   = 2,
    GEOFENCE_NAME_CONTAINS      = 3,
    GEOFENCE_NAME_INGNORE       = -1
} UEI_geofence_name_match_t;

typedef struct UEI_get_geofencing_names_result_s
{
    QS_u32 count;
    QS_u32 *locIds;
    QS_u32 *typeIds;
    char **names;
    char **localNames;
    QS_u32 *numProviders;
} UEI_get_geofencing_names_result_t;

/*-------------------------------------------------*/
/*              AirCon                             */
/*-------------------------------------------------*/

/* AirCon key ID */
typedef enum
{
    UEI_AC_Key_Invalid                          = -1   ,
    UEI_AC_Key_Mode                             = 1   ,
    UEI_AC_Key_TemperatureUp                    = 2   ,
    UEI_AC_Key_TemperatureDown                  = 3   ,
    UEI_AC_Key_Power                            = 4   ,
    UEI_AC_Key_FanSpeed                         = 5   ,
    UEI_AC_Key_Swing                            = 6   ,
    UEI_AC_Key_SwingLeft_Right                  = 7   ,
    UEI_AC_Key_TimerOn                          = 8   ,
    UEI_AC_Key_TimerOff                         = 9   ,
    UEI_AC_Key_Cancel                           = 10  ,
    UEI_AC_Key_Clock                            = 11  ,
    UEI_AC_Key_Set                              = 12  ,
    UEI_AC_Key_Sleep                            = 13  ,
    UEI_AC_Key_F_C                              = 14  ,
    UEI_AC_Key_AuxiliaryHeat                    = 15  ,
    UEI_AC_Key_Clean                            = 16  ,
    UEI_AC_Key_Efficient                        = 17  ,
    UEI_AC_Key_Health_Energy                    = 18  ,
    UEI_AC_Key_Humidifier                       = 19  ,
    UEI_AC_Key_LEDDisplay                       = 20  ,
    UEI_AC_Key_Light                            = 21  ,
    UEI_AC_Key_Lock                             = 22  ,
    UEI_AC_Key_PowerSaving                      = 23  ,
    UEI_AC_Key_Turbo                            = 24  ,
    UEI_AC_Key_Ventilate                        = 25  ,
    UEI_AC_Key_Smart                            = 26  ,
    UEI_AC_Key_Ionizer                          = 27  ,
    UEI_AC_Key_26C                              = 28  ,
    UEI_AC_Key_Plasma                           = 29  ,
    UEI_AC_Key_SwingUp_Down                     = 30  ,
    UEI_AC_Key_FullyAutomatic                   = 31  ,
    UEI_AC_Key_PreciseTemperature               = 32  ,
    UEI_AC_Key_CurrentFlow                      = 33  ,
    UEI_AC_Key_Supplement                       = 34  ,
    UEI_AC_Key_HumidityUp                       = 35  ,
    UEI_AC_Key_HumidityDown                     = 36  ,
    UEI_AC_Key_BodySensation                    = 37  ,
    UEI_AC_Key_ConvenientDry                    = 38  ,
    UEI_AC_Key_MonitorMode                      = 39  ,
    UEI_AC_Key_AreaSetting                      = 40  ,
    UEI_AC_Key_DustRemoval                      = 41  ,
    UEI_AC_Key_MoldProof                        = 42  ,
    UEI_AC_Key_SpecialSafeguard                 = 43  ,
    UEI_AC_Key_SelectionMode                    = 44  ,
    UEI_AC_Key_TrialRun                         = 45  ,
    UEI_AC_Key_DriedInsideMachine               = 46  ,
    UEI_AC_Key_Guide                            = 47  ,
    UEI_AC_Key_ThrottleAngle                    = 48  ,
    UEI_AC_Key_Mins                             = 49  ,
    UEI_AC_Key_Hours                            = 50  ,
    UEI_AC_Key_Battery                          = 51  ,
    UEI_AC_Key_Dehumidification                 = 52  ,
    UEI_AC_Key_OdorRemoval                      = 53  ,
    UEI_AC_Key_Check                            = 54  ,
    UEI_AC_Key_Menu                             = 55  ,
    UEI_AC_Key_Cooling                          = 56  ,
    UEI_AC_Key_CrowdMode                        = 57  ,
    UEI_AC_Key_RenewalWind                      = 58  ,
    UEI_AC_Key_FunctionalConversation           = 59  ,
    UEI_AC_Key_IMode                            = 60  ,
    UEI_AC_Key_Dash                             = 61  ,
    UEI_AC_Key_Sensor                           = 62  ,
    UEI_AC_Key_Mute                             = 63  ,
    UEI_AC_Key_Switch                           = 64  ,
    UEI_AC_Key_5typesofMode                     = 65  ,
    UEI_AC_Key_Repositioning                    = 66  ,
    UEI_AC_Key_TemperatureMeasuringDirection    = 67  ,
    UEI_AC_Key_GroundTemperature                = 68  ,
    UEI_AC_Key_QC                               = 69  ,
    UEI_AC_Key_UserButton                       = 70  ,
    UEI_AC_Key_2ndRoomTemperature               = 71  ,
    UEI_AC_Key_Follow_Avoid                     = 72  ,
    UEI_AC_Key_Investigate                      = 73  ,
    UEI_AC_Key_ABCode                           = 74  ,
    UEI_AC_Key_HealthyAirflow                   = 75  ,
    UEI_AC_Key_SwingUpDownLeftOutlet            = 76  ,
    UEI_AC_Key_SwingUpDownRightOutlet           = 77  ,
    UEI_AC_Key_Evenly                           = 78  ,
    UEI_AC_Key_Absence                          = 79  ,
    UEI_AC_Key_EasyTimerOff                     = 80  ,
    UEI_AC_Key_EasyTimerOn                      = 81  ,
    UEI_AC_Key_Mist                             = 82  ,
    UEI_AC_Key_Purify                           = 83  ,
    UEI_AC_Key_ElectricCurrentFlow              = 84  ,
    UEI_AC_Key_Comfort                          = 85  ,
    UEI_AC_Key_NaturalAir                       = 86  ,
    UEI_AC_Key_LightSensor                      = 87  ,
    UEI_AC_Key_Oxygen                           = 88  ,
    UEI_AC_Key_Cyclic                           = 89  ,
    UEI_AC_Key_Humidity_TempDisplay             = 90  ,
    UEI_AC_Key_PowerMode                        = 91  ,
    UEI_AC_Key_SystemReset                      = 92  ,
    UEI_AC_Key_Wi_Fi                            = 93  ,
    UEI_AC_Key_CleanEveryDay                    = 94  ,
    UEI_AC_Key_FanSpeedUp                       = 95  ,
    UEI_AC_Key_FanSpeedDown                     = 96  ,
    UEI_AC_Key_TwinAirFlow                      = 97  ,
    UEI_AC_Key_AirSupplyAndExhaust              = 98  ,
    UEI_AC_Key_FungusProtection                 = 99  ,
    UEI_AC_Key_ConstantExhaust                  = 100 ,
    UEI_AC_Key_AddWater                         = 101 ,
    UEI_AC_Key_AutoCool                         = 102 ,
    UEI_AC_Key_AngleLeft                        = 103 ,
    UEI_AC_Key_AngleRight                       = 104 ,
    UEI_AC_Key_Jog_OffDown                      = 105 ,
    UEI_AC_Key_Jog_OffUp                        = 106 ,
    UEI_AC_Key_SpeedDown                        = 107 ,
    UEI_AC_Key_SpeedUp                          = 108 ,
    UEI_AC_Key_FanSpeedHigh                     = 109 ,
    UEI_AC_Key_FanSpeedLow                      = 110 ,
    UEI_AC_Key_TimeDown                         = 111 ,
    UEI_AC_Key_TimeUp                           = 112 ,
    UEI_AC_Key_FanSpeedMid                      = 113 ,
    UEI_AC_Key_AC                               = 114 ,
    UEI_AC_Key_NTimer_Cancel                    = 115 ,
    UEI_AC_Key_NormalHeat                       = 116 ,
    UEI_AC_Key_NormalHour_Low                   = 117 ,
    UEI_AC_Key_NormalMin_High                   = 118 ,
    UEI_AC_Key_NormalPilot                      = 119 ,
    UEI_AC_Key_PTHeat                           = 120 ,
    UEI_AC_Key_PTHour_Low                       = 121 ,
    UEI_AC_Key_PTMin_High                       = 122 ,
    UEI_AC_Key_PTPilot                          = 123 ,
    UEI_AC_Key_PTTmr_Cancl                      = 124 ,
    UEI_AC_Key_TTHeat                           = 125 ,
    UEI_AC_Key_TTHour_Low                       = 126 ,
    UEI_AC_Key_TTMin_High                       = 127 ,
    UEI_AC_Key_TTPilot                          = 128 ,
    UEI_AC_Key_TTTmr_Cancl                      = 129 ,
    UEI_AC_Key_SwingUpDown_ex                   = 130 ,
    UEI_AC_Key_Sterilization                    = 131 ,
    UEI_AC_Key_Direct                           = 132 ,
    UEI_AC_Key_PreventCondensation              = 133 ,
    UEI_AC_Key_FilterCleaning                   = 134 ,
    UEI_AC_Key_Moderate                         = 135 ,
    UEI_AC_Key_ExternalNoise                    = 136 ,
    UEI_AC_Key_Resend                           = 137 ,
    UEI_AC_Key_Shortcut                         = 138 ,
    UEI_AC_Key_Mildew                           = 139 ,
    UEI_AC_Key_Cinema                           = 140 ,
    UEI_AC_Key_SwingOff                         = 141 ,
    UEI_AC_Key_Hold                             = 142 ,
    UEI_AC_Key_Repeat                           = 143 ,
    UEI_AC_Key_Loudness                         = 144 ,
    UEI_AC_Key_SoundSensitivity                 = 145 ,
    UEI_AC_Key_Home                             = 146 ,
    UEI_AC_Key_Motionde                         = 147 ,
    UEI_AC_Key_Removingkeytone                  = 148 ,
    UEI_AC_Key_Zone                             = 149 ,
    UEI_AC_Key_OtherRoom                        = 150 ,
    UEI_AC_Key_OneTouch                         = 151 ,
    UEI_AC_Key_FanMode                          = 152 ,
    UEI_AC_Key_SpeedCoolandHeat                 = 153 ,
    UEI_AC_Key_DualModeSwap                     = 154 ,
    UEI_AC_Key_StrongWind                       = 155 ,
    UEI_AC_Key_StrongWarmWind                   = 156 ,
    UEI_AC_Key_RightLeftSwing                   = 157 ,
    UEI_AC_Key_ExtraOption                      = 158 ,
    UEI_AC_Key_SpeedOperation                   = 159 ,
    UEI_AC_Key_Soft                             = 160 ,
    UEI_AC_Key_ADR_Address                      = 161 ,
    UEI_AC_Key_Bottom_floor                     = 162 ,
    UEI_AC_Key_DynamicInstrument                = 163 ,
    UEI_AC_Key_Alarm                            = 164 ,
    UEI_AC_Key_SelfClean                        = 165 ,
    UEI_AC_Key_VerticalStep                     = 166 ,
    UEI_AC_Key_HorizontalStep                   = 167 

}UEI_AirCon_Key_ID_t;                     

typedef enum
{
	QS_AC_STATETYPE_INVALID                 = -1,
	QS_AC_STATETYPE_NONE                    = 0,
	QS_AC_STATETYPE_MODE                    = 1,
	QS_AC_STATETYPE_TEMPERATURE_CELSIUS     = 2,
	QS_AC_STATETYPE_TEMPERATURE_FAHRENHEIT  = 3,
	QS_AC_STATETYPE_TIME                    = 4,
	QS_AC_STATETYPE_RANGE                   = 5,
	QS_AC_STATETYPE_BOOLEAN                 = 6,
	QS_AC_STATETYPE_SINGLE                  = 7
}QS_statedata_type_t;

typedef enum
{
	QS_AC_STATEVALUE_NONE              = 0,
	QS_AC_STATEVALUE_OTHER             = 1,
	QS_AC_STATEVALUE_CLEAN             = 2,
	QS_AC_STATEVALUE_FILTER            = 3,
	QS_AC_STATEVALUE_POWER             = 4,
	QS_AC_STATEVALUE_SLEEP             = 5,
	QS_AC_STATEVALUE_SPEED             = 6,
	QS_AC_STATEVALUE_SWING             = 7,
	QS_AC_STATEVALUE_TEMPERATURE        = 8,
	QS_AC_STATEVALUE_TIMER             = 9,
	QS_AC_STATEVALUE_SELECT            = 10,
	QS_AC_STATEVALUE_MODE              = 11,
	QS_AC_STATEVALUE_SWINGDIRECTION    = 12,
	QS_AC_STATEVALUE_SWING_HOR         = 13,
	QS_AC_STATEVALUE_SWING_VER         = 14,
	QS_AC_STATEVALUE_TEMP_HEAT         = 15,
	QS_AC_STATEVALUE_TURBO             = 16,
	QS_AC_STATEVALUE_TEMP_LEVEL        = 17,
	QS_AC_STATEVALUE_PLASMA            = 18,
	QS_AC_STATEVALUE_AIRFLOW           = 19
}QS_statetype_value_t;





typedef enum
{
    UEI_learn_format_pad_none = 0,
    UEI_learn_format_pad_8    = 1
}UEI_learn_format_pad_t;

typedef enum UEI_signature_type_e
{
    UEI_sig_type_invalid = 0,
    UEI_sig_type_edid = 1,
    UEI_sig_type_infoframe,
    UEI_sig_type_cec,
    UEI_sig_type_ip,
    UEI_sig_type_max
}UEI_signature_type_t;

/*Config file I/O activity*/
typedef enum UEI_config_rdwr_direction_e
{
    UEI_config_read = 0,
    UEI_config_write = 1
}UEI_config_rdwr_direction_t;

typedef UEI_result_t  (*UEI_config_rdwr_callback_t) (QS_name_t file_path, UEI_config_rdwr_direction_t direction, 
            QS_u8 *inp_buf, QS_size_t inp_size, QS_u8 **out_buf, QS_size_t *out_size);


#ifndef UEI_API
#if __GNUC__ >= 4
#define UEI_API   __attribute__ ((visibility ("default")))
#elif defined(_WINDOWS) || defined(_WIN32)
#define UEI_API   __declspec(dllexport)
#else
#define UEI_API
#endif
#endif

#ifndef LIBQSINT_API
#define LIBQSINT_API UEI_API
#endif

#ifndef LIBQS_API
#define LIBQS_API UEI_API
#endif

#endif /* _UEIC_DEFS_H */
