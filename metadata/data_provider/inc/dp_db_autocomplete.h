/*****************************************************************************
*  Copyright (c) 2009  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Evolution Metadata Program
*  Task/Module Name    : Data provider
*  File Name           : dp_db_autocomplete.h
*  Author              : Dilip Kumar
*  Creation Date       :
*
*  Description         : Common data types, prototypes, enums, structs for
*                        Autocomplete DB.
*
******************************************************************************/
#ifndef _DP_DB_AUTOCOMPLETE_H_
#define _DP_DB_AUTOCOMPLETE_H_

/* Search DB constants */
#define DP_DB_AUTOCOMPLETE_DB_NAME                     "autocomplete"
#define DP_DB_AUTOCOMPLETE_RESULTS_TABLE               "suggestions"
#define DP_DB_NEXT_CHAR_TABLE                          "nextchar"

/* Common Table Field Names */
#define DP_DB_AUTOCOMPLETE_FIELD_ROW_INDX                  "rowIndx"
#define DP_DB_AUTOCOMPLETE_FIELD_RESULT_STRING             "resultString"
#define DP_DB_AUTOCOMPLETE_FIELD_CONTENT_TYPE              "contentType"
#define DP_DB_AUTOCOMPLETE_FIELD_NUM_INSTANCES             "numInstances"
#define DP_DB_AUTOCOMPLETE_FIELD_STRING_FIELD              "stringField"
#define DP_DB_AUTOCOMPLETE_FIELD_RESULT_ATTRIBUTES         "resultAttributes"

#define DP_DB_NEXT_CHAR_FIELD_ROW_INDX                     "rowIndx"
#define DP_DB_NEXT_CHAR_FIELD_NEXT_CHAR                    "nextChar"

/* Enum to list insert binds for various fields in Autocomplete table */
typedef enum DP_DB_AUTOCOMPLETE_INSERT_BIND_
{
    DP_DB_AUTOCOMPLETE_INSERT_BIND_ROW_INDX              = 1,
    DP_DB_AUTOCOMPLETE_INSERT_BIND_RESULT_STRING,
    DP_DB_AUTOCOMPLETE_INSERT_BIND_CONTENT_TYPE,
    DP_DB_AUTOCOMPLETE_INSERT_BIND_NUM_INSTANCES,
    DP_DB_AUTOCOMPLETE_INSERT_BIND_STRING_FIELD,
    DP_DB_AUTOCOMPLETE_INSERT_BIND_RESULT_ATTRIBUTES,
    DP_DB_AUTOCOMPLETE_INSERT_BIND_LAST
} DP_DB_AUTOCOMPLETE_INSERT_BIND;

typedef enum DP_DB_AUTOCOMPLETE_RETRIEVAL_BIND_
{
    DP_DB_AUTOCOMPLETE_RETRIEVAL_BIND_MAX_RESULTS = 1,
    DP_DB_AUTOCOMPLETE_RETRIEVAL_BIND_LAST
}DP_DB_AUTOCOMPLETE_RETRIEVAL_BIND;

/* Enum to list insert binds for various fields in Next Char table */
typedef enum DP_DB_NEXT_CHAR_INSERT_BIND_
{
    DP_DB_NEXT_CHAR_INSERT_BIND_ROW_INDX              = 1,
    DP_DB_NEXT_CHAR_INSERT_BIND_NEXT_CHAR,
    DP_DB_NEXT_CHAR_INSERT_BIND_LAST
} DP_DB_NEXT_CHAR_INSERT_BIND;

typedef enum DP_DB_NEXT_CHAR_RETRIEVAL_BIND_
{
    DP_DB_NEXT_CHAR_RETRIEVAL_BIND_MAX_RESULTS = 1,
    DP_DB_NEXT_CHAR_RETRIEVAL_BIND_LAST
}DP_DB_NEXT_CHAR_RETRIEVAL_BIND;

#define DP_DB_AUTOCOMPLETE_STMT_CREATE_TABLE \
            "CREATE TABLE IF NOT EXISTS "DP_DB_AUTOCOMPLETE_RESULTS_TABLE" (" \
            DP_DB_AUTOCOMPLETE_FIELD_ROW_INDX" INTEGER PRIMARY KEY," \
            DP_DB_AUTOCOMPLETE_FIELD_RESULT_STRING" TEXT," \
            DP_DB_AUTOCOMPLETE_FIELD_CONTENT_TYPE" INTEGER,"\
            DP_DB_AUTOCOMPLETE_FIELD_NUM_INSTANCES" INTEGER," \
            DP_DB_AUTOCOMPLETE_FIELD_STRING_FIELD" INTEGER," \
            DP_DB_AUTOCOMPLETE_FIELD_RESULT_ATTRIBUTES" INTEGER" \
            ");"

#define DP_DB_AUTOCOMPLETE_SQL_STMT_INSERT \
            "INSERT INTO "DP_DB_AUTOCOMPLETE_RESULTS_TABLE" (" \
            DP_DB_AUTOCOMPLETE_FIELD_ROW_INDX"," \
            DP_DB_AUTOCOMPLETE_FIELD_RESULT_STRING"," \
            DP_DB_AUTOCOMPLETE_FIELD_CONTENT_TYPE"," \
            DP_DB_AUTOCOMPLETE_FIELD_NUM_INSTANCES"," \
            DP_DB_AUTOCOMPLETE_FIELD_STRING_FIELD"," \
            DP_DB_AUTOCOMPLETE_FIELD_RESULT_ATTRIBUTES \
            ") VALUES (" \
            "?,?,?,?,?,?" \
            ");"

#define DP_DB_NEXT_CHAR_STMT_CREATE_TABLE \
            "CREATE TABLE IF NOT EXISTS "DP_DB_NEXT_CHAR_TABLE" (" \
            DP_DB_NEXT_CHAR_FIELD_ROW_INDX" INTEGER PRIMARY KEY," \
            DP_DB_NEXT_CHAR_FIELD_NEXT_CHAR" TEXT"\
            ");"

#define DP_DB_NEXT_CHAR_SQL_STMT_INSERT \
            "INSERT INTO "DP_DB_NEXT_CHAR_TABLE" (" \
            DP_DB_NEXT_CHAR_FIELD_ROW_INDX"," \
            DP_DB_NEXT_CHAR_FIELD_NEXT_CHAR \
            ") VALUES (" \
            "?,?" \
            ");"

#define DP_DB_AUTOSEARCH_WHERE_CLAUSE \
    "WHERE (("DP_DB_AUTOCOMPLETE_FIELD_ROW_INDX">=?1) AND ("DP_DB_AUTOCOMPLETE_FIELD_ROW_INDX"<=?2))"

#define DP_DB_AUTOCOMPLETE_SELECT_FIELDS \
    "SELECT "DP_DB_AUTOCOMPLETE_FIELD_ROW_INDX","DP_DB_AUTOCOMPLETE_FIELD_RESULT_STRING","DP_DB_AUTOCOMPLETE_FIELD_CONTENT_TYPE \
    ","DP_DB_AUTOCOMPLETE_FIELD_NUM_INSTANCES","DP_DB_AUTOCOMPLETE_FIELD_STRING_FIELD","DP_DB_AUTOCOMPLETE_FIELD_RESULT_ATTRIBUTES\
    " FROM "DP_DB_AUTOCOMPLETE_RESULTS_TABLE" "

#define DP_DB_AUTOCOMPLETE_RETRIEVAL_QUERY \
    DP_DB_AUTOCOMPLETE_SELECT_FIELDS \
    " ORDER BY "DP_DB_AUTOCOMPLETE_FIELD_ROW_INDX" ASC LIMIT ?1"

#define DP_DB_AUTOCOMPLETE_NEXT_CHAR_RETRIEVAL_QUERY \
    "SELECT "DP_DB_NEXT_CHAR_FIELD_ROW_INDX","DP_DB_NEXT_CHAR_FIELD_NEXT_CHAR \
    " FROM "DP_DB_NEXT_CHAR_TABLE" ORDER BY "DP_DB_NEXT_CHAR_FIELD_ROW_INDX" ASC LIMIT ?1"

#define DP_DB_AUTOCOMPLETE_DELETE_ALL_SUGGESTIONS \
    "DELETE FROM "DP_DB_AUTOCOMPLETE_RESULTS_TABLE" "DP_DB_AUTOSEARCH_WHERE_CLAUSE" ;"

#define DP_DB_AUTOCOMPLETE_DELETE_ALL_NEXTCHARS \
    "DELETE FROM "DP_DB_NEXT_CHAR_TABLE" ;"

#endif /* _DP_DB_AUTOCOMPLETE_H_ */

