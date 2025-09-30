#ifndef _DB_STATIC_STRING_CACHE_H_
#define _DB_STATIC_STRING_CACHE_H_

#ifndef NELEMENTS
#define NELEMENTS(array)   ((sizeof(array)/sizeof(array[0])))
#endif

#define STATIC_STR_DB_FILE_NAME    "static-strings.db"

#define EVENT_LONG_SYNOPSIS          "Event Long Synopsis"
#define ACTOR                        "Actor"
#define DIRECTOR                     "Director"
#define WRITER                       "Writer"

/*!
 *  \brief Enum to get the content of a field based on the column index in Directory DB
 */
typedef enum _DB_STATIC_STR_NAME_TYPE_
{
    STATIC_STR_UNKNOWN_TYPE = 0,
    STATIC_STR_EVE_LONG_SYN_TYPE,
    STATIC_STR_ACT_TYPE,
    STATIC_STR_DIR_TYPE,
    STATIC_STR_WRT_TYPE
}DB_STATIC_STR_NAME_TYPE;


/******************************************************************************
 *  Function Name : DB_STATIC_STR_ParseDBAndCacheInfo
 *****************************************************************************/
 /*!
 *  \brief            Parse Static Strings Db and cache the contents
 *
 *  \param[in]        static_str_db_path - Static Strings DB path.
 *  \param[in]        max_len -            Static Strings path max length
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully
 *                    DP_API_STATUS_XXX - For respective error / warning
 *
 *****************************************************************************/
SYSTEM_STATUS DB_STATIC_STR_ParseDBAndCacheInfo(
                                               const char *static_str_db_path,
                                               USHORT max_len);

/******************************************************************************
 *  Function Name : DB_STATIC_STR_GetCachedDBStringInfo
 *****************************************************************************/
 /*!
 *  \brief            Get the static string name type based on string type name
 *
 *  \param[in]        in_string_type - Static String type to be searched in
 *                                     the Static Strings DB cache list.
 *  \param[in]        max_str_len    - Maximum string length of the
 *                                     out static string name.
 *  \param[out]       out_string_name_type - static string name type of the
.*                                       requested static string type
 *                                      (Eg:- Event Long Synposis, Actor, etc.)
 *  \param[out]       out_static_string_name - static string name of the
.*                                       requested static string type
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DB_STATIC_STR_GetCachedDBStringInfo(
                                   uint32_t in_string_type, USHORT max_str_len,
                                   DB_STATIC_STR_NAME_TYPE *out_string_name_type,
                                   UBYTE *out_static_string_name);
#endif
