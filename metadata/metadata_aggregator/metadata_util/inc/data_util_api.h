/*
   Copyright (c) NDS Limited - Now part of Cisco: 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

/*
Author :- Natarajanb
*/

#ifndef DATA_UTIL__H__
#define DATA_UTIL__H__

#include "systemstring.h"

typedef unsigned int  DATA_UTIL_UINT32;
typedef int  DATA_UTIL_INT32;
typedef signed char DATA_UTIL_BYTE;
typedef signed short  DATA_UTIL_SHORT;
typedef unsigned char DATA_UTIL_UBYTE;
typedef unsigned short DATA_UTIL_USHORT;

typedef signed long DATA_UTIL_LONG;
typedef unsigned long DATA_UTIL_ULONG;


 /*! \brief boolean types */
typedef enum DATA_UTIL_bool
{
    DATA_UTIL_FALSE,
    DATA_UTIL_TRUE
} DATA_UTIL_BOOL;

typedef enum data_util_object_type
{
    DATA_UTIL_OBJECT_TYPE_UNDEF = 0,
    DATA_UTIL_OBJECT_TYPE_AUDIO = 1,
    DATA_UTIL_OBJECT_TYPE_VIDEO = 2,
    DATA_UTIL_OBJECT_TYPE_INVALID = 0XFF
}DATA_UTIL_OBJECT_TYPE;

typedef enum data_util_status
{
    DATA_UTIL_STATUS_OK = 0,
    DATA_UTIL_STATUS_INVALID_PARAMS = 1,
    DATA_UTIL_STATUS_ERROR = 2,
}DATA_UTIL_STATUS;

struct data_util_response;

typedef struct data_util_string
{
    DATA_UTIL_ULONG length_of_string;
    DATA_UTIL_UBYTE *ptr_to_string;
}DATA_UTIL_STRING;


typedef enum string_type
{
    STRING_TYPE_DATA_UTIL,
    STRING_TYPE_SYSTEM_STRING
}STRING_TYPE;

typedef SYSTEMSTRING_Handle DATA_STRING_HANDLE;

typedef enum data_property_id
{
    DATA_UTIL_PROPERTY_UNDEFINED                = 0,
    DATA_UTIL_PROPERTY_LOCATOR_EVENT            = 1,
    DATA_UTIL_PROPERTY_LOGICAL_CHANNEL          = 2,
    DATA_UTIL_PROPERTY_CHANNEL_NAME             = 3,
    DATA_UTIL_PROPERTY_EVENT_NAME               = 4,
    DATA_UTIL_PROPERTY_EXT_EVENT_DESCR          = 5,
    DATA_UTIL_PROPERTY_GENRE                    = 6,
    DATA_UTIL_PROPERTY_SUBGENRE                 = 7,
    DATA_UTIL_PROPERTY_RATING                   = 8,
    DATA_UTIL_PROPERTY_SERIES_ID                = 9,
    DATA_UTIL_PROPERTY_START_TIME               =10,
    DATA_UTIL_PROPERTY_END_TIME                 =11,
    DATA_UTIL_PROPERTY_DURATION                 =12,
    DATA_UTIL_PROPERTY_PROP_FLAGS               =13,
    DATA_UTIL_PROPERTY_IPPV                     =14,
    DATA_UTIL_PROPERTY_OPPV                     =15,
    DATA_UTIL_PROPERTY_VIEWED                   =16,
    DATA_UTIL_PROPERTY_FULLY_VIEWED             =17,
    DATA_UTIL_PROPERTY_KEEP                     =18,
    DATA_UTIL_PROPERTY_BOOKING_TIME             =19,
    DATA_UTIL_PROPERTY_DISK_QUOTA_ID            =20,
    DATA_UTIL_PROPERTY_LOCK_STATUS              =21,
    DATA_UTIL_PROPERTY_START_TIME_EXTENSION     =22,
    DATA_UTIL_PROPERTY_RECORDED_START_TIME      =23,
    DATA_UTIL_PROPERTY_DURATION_REAL            =24,
    DATA_UTIL_PROPERTY_PROGRAM_SIZE_KB          =25,
    DATA_UTIL_PROPERTY_RECORD_STATE             =26,
    DATA_UTIL_PROPERTY_LAST_POSITION            =27,
    DATA_UTIL_PROPERTY_SERVICE_TYPE             =28,
    DATA_UTIL_PROPERTY_IS_PLAYING               =29,
    DATA_UTIL_PROPERTY_FOLDER_NAME              =30,
    DATA_UTIL_PROPERTY_SIGNUP_ID                =31,
    DATA_UTIL_PROPERTY_BOOKING_TYPE             =32,
    DATA_UTIL_PROPERTY_BASE_BOOKING_TYPE        =33,
    DATA_UTIL_PROPERTY_BOOKING_SOURCE           =34,
    DATA_UTIL_PROPERTY_RECORD_STATUS            =35,
    DATA_UTIL_PROPERTY_PDL_DOWNLOAD_STATUS      =36,
    DATA_UTIL_PROPERTY_REMINDER_STATUS          =37,
    DATA_UTIL_PROPERTY_CONTENT_STATUS           =38,
    DATA_UTIL_PROPERTY_PDL_CONTENT_TYPE         =39,
    DATA_UTIL_PROPERTY_IS_COLLAPSED             =40,
    DATA_UTIL_PROPERTY_EXT_EVENT_INFO           =41,
    DATA_UTIL_PROPERTY_SERIES_NAME              =42,
    DATA_UTIL_PROPERTY_MED                      =43,
    DATA_UTIL_PROPERTY_IPVOD_EXP_DATE           =44,
    DATA_UTIL_PROPERTY_FECM_ID                  =45,
    DATA_UTIL_PROPERTY_PURCHASE_PACKET          =46,
    DATA_UTIL_PROPERTY_PURCHASE_PACKET_VALID    =47,
    DATA_UTIL_PROPERTY_DISK_ESTIMATED_SIZE      =48,
    DATA_UTIL_PROPERTY_EPG_PRIVATE_DATA         =49,
    DATA_UTIL_PROPERTY_OPPV_CODE                =50,
    DATA_UTIL_PROPERTY_ASSET_ID                 =51,
    DATA_UTIL_PROPERTY_CONTENT_SRC_URL          =52,
    DATA_UTIL_PROPERTY_GROUP_PROGRAM_ID         =53,
    DATA_UTIL_PROPERTY_OBJECT_ID                =54,
    DATA_UTIL_PROPERTY_PARENT_ID                =55,
    DATA_UTIL_PROPERTY_TITLE                    =56,
    DATA_UTIL_PROPERTY_UDN                      =57,
    DATA_UTIL_PROPERTY_RES                      =58,
    DATA_UTIL_PROPERTY_RES_BITRATE              =59,
    DATA_UTIL_PROPERTY_RES_PROTOCOL_INFO        =60,
    DATA_UTIL_PROPERTY_ALBUM_ART_URI            =61,
    DATA_UTIL_PROPERTY_ACTOR                    =62,
    DATA_UTIL_PROPERTY_DIRECTOR                 =63,
    DATA_UTIL_PROPERTY_FRIENDLY_NAME            =64,
    DATA_UTIL_PROPERTY_VALID_ENTRY              =65,
    DATA_UTIL_PROPERTY_LAST                     =66 /*Add any property above this */

}DATA_PROPERTY_ID;

/** @brief Callback to get object type at the particular index
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @param [in] index - Object index starting from zero.
 *  @param [out] object_type - Object type of the object
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */

typedef DATA_UTIL_STATUS (*GET_OBJECT_TYPE)(struct data_util_response * self,
                                            DATA_UTIL_ULONG index,
                                            DATA_UTIL_OBJECT_TYPE *object_type);

/** @brief Callback to notify the retreival of the object at the index starts
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @param [in] index_to_retrieve - Object index starting from zero.
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */

typedef DATA_UTIL_STATUS (*START_OBJECT_RETRIEVAL)(struct data_util_response * self,
                                                   DATA_UTIL_ULONG index_to_retrieve);

/** @brief Callback to notify the retreival of the object at the index has ended
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @param [in] index - Object index starting from zero.
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */

typedef DATA_UTIL_STATUS (*FINISH_OBJECT_RETRIEVAL)(struct data_util_response * self,
                                                    DATA_UTIL_ULONG index);

/** @brief Callback to retreive the number of instances of the property available
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @param [in] index_to_retrieve - Object index starting from zero.
 *  @param [in] property_id - Property id of the property
 *  @param [out] number_of_instance - No. of instances of the property
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */

typedef DATA_UTIL_STATUS (*GET_PROPERTY_NUM_INSTANCE)(struct data_util_response * self,
                                                  DATA_UTIL_ULONG index_to_retrieve,
                                                  DATA_PROPERTY_ID property_id,
                                                  DATA_UTIL_ULONG * number_of_instance);

/** @brief Callback to retreive a property which is of type Byte
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @param [in] index_to_retrieve - Object index starting from zero.
 *  @param [in] instance_to_retrieve - Property instance to be retreived
 *  @param [in] property_id - Property id of the property
 *  @param [out] byte_data - Property value to be returned
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */

typedef DATA_UTIL_STATUS (*GET_PROPERTY_BYTE)(struct data_util_response * self,
                                              DATA_UTIL_ULONG index_to_retrieve,
                                              DATA_UTIL_ULONG instance_to_retrieve,
                                              DATA_PROPERTY_ID property_id,
                                              DATA_UTIL_UBYTE * byte_data);

/** @brief Callback to retreive a property which is of type SHORT
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @param [in] index_to_retrieve - Object index starting from zero.
 *  @param [in] instance_to_retrieve - Property instance to be retreived
 *  @param [in] property_id - Property id of the property
 *  @param [out] short_data - Property value to be returned
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */

typedef DATA_UTIL_STATUS (*GET_PROPERTY_SHORT)(struct data_util_response * self,
                                                  DATA_UTIL_ULONG index_to_retrieve,
                                                  DATA_UTIL_ULONG instance_to_retrieve,
                                                  DATA_PROPERTY_ID property_id,
                                                  DATA_UTIL_USHORT * short_data);

/** @brief Callback to retreive a property which is of type LONG
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @param [in] index_to_retrieve - Object index starting from zero.
 *  @param [in] instance_to_retrieve - Property instance to be retreived
 *  @param [in] property_id - Property id of the property
 *  @param [out] long_data - Property value to be returned
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */

typedef DATA_UTIL_STATUS (*GET_PROPERTY_LONG)(struct data_util_response * self,
                                                  DATA_UTIL_ULONG index_to_retrieve,
                                                  DATA_UTIL_ULONG instance_to_retrieve,
                                                  DATA_PROPERTY_ID property_id,
                                                  DATA_UTIL_ULONG * long_data);

/** @brief Callback to retreive a property which is of type BOOL
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @param [in] index_to_retrieve - Object index starting from zero.
 *  @param [in] instance_to_retrieve - Property instance to be retreived
 *  @param [in] property_id - Property id of the property
 *  @param [out] bool_data - Property value to be returned
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */

typedef DATA_UTIL_STATUS (*GET_PROPERTY_BOOL)(struct data_util_response * self,
                                              DATA_UTIL_ULONG index_to_retrieve,
                                              DATA_UTIL_ULONG instance_to_retrieve,
                                              DATA_PROPERTY_ID property_id,
                                              DATA_UTIL_BOOL *bool_data);

/** @brief Callback to retreive a property which is of type BOOL
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @param [in] index_to_retrieve - Object index starting from zero.
 *  @param [in] instance_to_retrieve - Property instance to be retreived
 *  @param [in] property_id - Property id of the property
 *  @param [out] string_data - System String handle for the property returned
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */

typedef  DATA_UTIL_STATUS (*GET_PROPERTY_STRING)(struct data_util_response * self,
                                                  DATA_UTIL_ULONG index_to_retrieve,
                                                  DATA_UTIL_ULONG instance_to_retrieve,
                                                  DATA_PROPERTY_ID property_id,
                                                  DATA_STRING_HANDLE * string_data);

/** @brief Callback to notify that retreival of all the objects is complete
 *  @param [in] self - Data util instance passed in MA_DB_Write() API.
 *  @retval #DATA_UTIL_STATUS_OK
 *  @retval #DATA_UTIL_STATUS_INVALID_PARAMS
 *  @retval #DATA_UTIL_STATUS_ERROR
 *
 */
typedef DATA_UTIL_STATUS (*DATA_RETRIEVAL_COMPLETE)(struct data_util_response * self);

typedef struct data_util_response
{
    GET_OBJECT_TYPE get_obj_type;

    START_OBJECT_RETRIEVAL start_retrieval_at_index;
    FINISH_OBJECT_RETRIEVAL finish_data_retrieval;

    GET_PROPERTY_NUM_INSTANCE get_number_of_instance_of_property;
    GET_PROPERTY_BYTE get_property_byte;
    GET_PROPERTY_SHORT get_property_short;
    GET_PROPERTY_LONG get_property_long;
    GET_PROPERTY_STRING get_property_string;
    GET_PROPERTY_BOOL get_property_bool;

    DATA_RETRIEVAL_COMPLETE data_retrieval_complete;
}DATA_UTIL_RESPONSE;


#endif

