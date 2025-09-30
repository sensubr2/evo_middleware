#ifndef _DBO_PVR_DB_H_
#define _DBO_PVR_DB_H_

#define DBO_PVR_DB_QUERY_SIZE               1024

#define DBO_PVR_DB_MAX_COLUMNS              50

#define DBO_PVR_DB_REMOVE_SEPERATOR_LENGTH  2U


#define DBO_PVR_DB_DATA_TYPE_INTEGER        "INTEGER"

#define DBO_PVR_DB_DATA_TYPE_TEXT           "TEXT"

#define DBO_PVR_DB_DATA_TYPE_BOOLEAN        "BOOLEAN"


/* DVR table Fields */

#define DBO_PVR_DB_DVR_SEARCH_TABLE         "dvr_search"

#define DBO_PVR_DB_INSERT_QUERY_START(query_string, table) \
                sprintf(query_string, "INSERT INTO %s VALUES ", table)

#define DBO_PVR_DB_INSERT_QUERY_ADD(query_string, cnt) \
                { \
                    int indx_l; \
                    for(indx_l = 0; indx_l< cnt; indx_l++)\
                    {\
                        sprintf(query_string + strlen(query_string), ":%d, ", indx_l);\
                    }\
                }

/* Create Table Macros */
#define DBO_PVR_DB_CREATE_QUERY_START(query_string, table) \
                sprintf(query_string, "CREATE TABLE %s ", table)

#define DBO_PVR_DB_START_ADD(query_string) \
                sprintf(query_string + strlen(query_string), "( ")

#define DBO_PVR_DB_ADD_COLUMN(query_string, column_name, data_type) \
                sprintf(query_string + strlen(query_string), "%s %s, ", column_name, data_type)

#define DBO_PVR_DB_END_ADD(query_string) \
                sprintf(query_string + (strlen(query_string) - DBO_PVR_DB_REMOVE_SEPERATOR_LENGTH), " );")

#define DBO_PVR_DB_MNT_FILE_PATH                "/mnt/ram/"
#define DBO_PVR_DB_FILE_NAME_EXTN               "db"
#define DBO_PVR_DB_FS_IDENTIFIER                "unix"


typedef enum _DBO_PVR_PROPERTY_ID_
{
    DP_DB_DVR_FIELD_UNDEF           = 0,
    DP_DB_DVR_FIELD_TITLE_BIND,
    DP_DB_DVR_FIELD_URL_BIND,
    DP_DB_DVR_FIELD_EPG_INFO_BITS_BIND,
    DP_DB_DVR_FIELD_CHANNEL_NAME_BIND,
    DP_DB_DVR_FIELD_GENRE_BIND,
    DP_DB_DVR_FIELD_REC_TIME_BIND,
    DP_DB_DVR_FIELD_DURATION_BIND,
    DP_DB_DVR_FIELD_SCH_START_TIME_BIND,
    DP_DB_DVR_FIELD_PAR_RATING_BIND,
    DP_DB_DVR_FIELD_SCH_DURATION_BIND,
    DP_DB_DVR_FIELD_CONTENT_BITS_BIND,
    DP_DB_DVR_FIELD_EXPIRATION_DATE_TIME_BIND,
    DP_DB_DVR_FIELD_LOCATOR_BIND,
    DP_DB_DVR_FIELD_STAR_RATING_BIND,
    DP_DB_DVR_FIELD_YEAR_OF_REL_BIND,
    DP_DB_DVR_FIELD_IS_SERIES_BIND,
    DP_DB_DVR_FIELD_SERIES_ID_BIND,
    DP_DB_DVR_FIELD_CHANNEL_NO_BIND,
    DP_DB_DVR_FIELD_RESOLUTION_TYPE_BIND,
    DP_DB_DVR_FIELD_SERVICE_TYPE_BIND,
    DP_DB_DVR_FIELD_PRICE_BIND,
    DP_DB_DVR_FIELD_RESULT_ATTRIB_BIND,
    DP_DB_DVR_FIELD_LAST
} DBO_PVR_PROPERTY_ID;

typedef enum _DBO_PVR_DB_BIND_TYPE_
{
    DBO_PVR_DB_BIND_TYPE_UNDEF,
    DBO_PVR_DB_BIND_TYPE_NULL,
    DBO_PVR_DB_BIND_TYPE_INTEGER,
    DBO_PVR_DB_BIND_TYPE_STRING,
    DBO_PVR_DB_BIND_TYPE_BLOB,
    DBO_PVR_DB_BIND_TYPE_LAST
}DBO_PVR_DB_BIND_TYPE;

typedef struct _DBO_PVR_DB_BIND_
{
    DBO_PVR_DB_BIND_TYPE    type;
    DBO_DB_BIND_VALUE       bind_value;

       /*!< Type of value held in @a value */
    union
    {
        uint32_t        integer;
           /*!< Integer value for binding */
        const char *    string;
           /*!< String value for binding */
        const uint8_t * blob;
           /*!< Blob (binary) value for binding */
    } value;
    uint32_t length;
        /*!< length bind values - used only for string and blob types */
}DBO_PVR_DB_BIND;

typedef SYSTEM_STATUS (*DBO_PVR_DB_StepCallback)(void *arg,
                                             int column_cnt,
                                             int *int_val,
                                             char **text_val,
                                             int *results);

SYSTEM_STATUS DBO_PVR_DB_OpenDB(
                DP_DBContext ** db_context,
                UBYTE *         db_name);

SYSTEM_STATUS DBO_PVR_DB_BindValues(
                DP_DBContext*   db_handle,
                DP_PrepStmt*    stmt,
                int             num_binds,
                DBO_PVR_DB_BIND *   binds);

SYSTEM_STATUS DBO_PVR_DB_ExecPrepStmt(
                void *              arg,
                DBO_PVR_DB_StepCallback calback,
                DP_PrepStmt *       stmt,
                int *               results);

#endif  /* _DBO_PVR_DB_H_ */

