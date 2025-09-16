#ifndef FUSION_MIGRATION_H
#define FUSION_MIGRATION_H

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xtvtypes.h"	/* common XTV types */

#define PCAT_BOOKING_JOBS_TABLE      "BOOKING_JOBS"
#define PCAT_BOOKING_INFO_TABLE      "BOOKING_INFO"
#define PCAT_AV_CONTENT_TABLE        "AV_CONTENT"
#define PCAT_ITEM_TABLE              "ITEM"
#define PCAT_PURCHASE_PACKETS_TABLE  "PURCHASE_PACKETS"
#define PCAT_ENTITLEMENT_TABLE       "ENTITLEMENT"

#define PCAT_BOOKING_JOBS_TABLE_ALIAS       "A"
#define PCAT_BOOKING_INFO_TABLE_ALIAS       "B"
#define PCAT_AV_CONTENT_TABLE_ALIAS         "C"
#define PCAT_ITEM_TABLE_ALIAS               "D"
#define PCAT_PURCHASE_PACKETS_TABLE_ALIAS   "E"
#define PCAT_ENTITLEMENT_TABLE_ALIAS        "F"

#define FUSION_VLSC_START_DELIMITER         '['
#define FUSION_VLSC_END_DELIMITER           ']'

#define MAX_TABLES_IN_JOIN          10
#define MAX_TABLES_KEY              10
#define PCAT_SQL_QUERY_SIZE_512     512

#ifdef ENABLE_FUSION_MIGRATION_MIL
#define FUSION_MIGRATION_MIL(a)    printf("[%lu] FUSION_MIGRATION %s %ld ",OSTimeGet(),__func__,__LINE__); printf a; printf("\n");
#else
#define FUSION_MIGRATION_MIL(a)
#endif

typedef enum XUTIL_FUSION_PCAT_TABLE_TYPE_
{
    FUSION_PCAT_TABLE_INVALID,
    FUSION_PCAT_TABLE_BOOKING_JOBS,
    FUSION_PCAT_TABLE_BOOKING_INFO,
    FUSION_PCAT_TABLE_AV_CONTENT,
    FUSION_PCAT_TABLE_ITEM,
    FUSION_PCAT_TABLE_PURCHASE_PACKETS,
    FUSION_PCAT_TABLE_ENTITLEMENT,
    FUSION_PCAT_TABLE_MAX
}XUTIL_FUSION_PCAT_TABLE_TYPE;

typedef enum XUTIL_XTV_DATATYPE_
{
    XTV_DATATYPE_INVALID,
    XTV_DATATYPE_NUMBER,
    XTV_DATATYPE_SHORT,
    XTV_DATATYPE_BOOL,
    XTV_DATATYPE_CHAR,
    XTV_DATATYPE_STRING,
    XTV_DATATYPE_DATA,
    XTV_DATATYPE_XI64,
    XTV_DATATYPE_MAX
}XUTIL_XTV_DATATYPE;

typedef enum XUTIL_PCAT_FITLER_TYPE_
{
    XUTIL_PCAT_FITLER_TYPE_TO_BE_RECORDED,      /* To filter all future events booked for recording */
    XUTIL_PCAT_FITLER_TYPE_RECORDED,            /* To filter all recorded and recording events */
    XUTIL_PCAT_FITLER_TYPE_PDL,
    XUTIL_PCAT_FITLER_TYPE_TBR,
    XUTIL_PCAT_FITLER_TYPE_XPUSH,
    XUTIL_PCAT_FITLER_TYPE_XPUSH_TO_BE_DELETED,
    XUTIL_PCAT_FITLER_TYPE_MAX
}XUTIL_PCAT_FITLER_TYPE;

typedef enum XUTIL_PCAT_IMPORT_PROP_
{
    XUTIL_PCAT_IMPORT_PROP_INVALID,
    XUTIL_PCAT_IMPORT_PROP_ADD_ITEM,
    XUTIL_PCAT_IMPORT_PROP_ADD_PDL_ITEM,
    XUTIL_PCAT_IMPORT_PROP_GENERAL,
    XUTIL_PCAT_IMPORT_PROP_RECORDED_ITEM,
    XUTIL_PCAT_IMPORT_PROP_PDL_XPUSH,
    XUTIL_PCAT_IMPORT_PROP_TBR_ADD_ITEM,
    XUTIL_PCAT_IMPORT_PROP_MAX
}XUTIL_PCAT_IMPORT_PROP;

typedef struct XUTIL_PLANNER_DB_IMPORT_PROP_
{
    char                          *pcat_db_column_name;
    XUTIL_FUSION_PCAT_TABLE_TYPE    pcat_db_table_type;
    XUTIL_XTV_DATATYPE              xtv_datatype;
    XCATALOG_PROP                   xtv_property_index;
}XUTIL_PLANNER_DB_IMPORT_PROP;

typedef struct XUTIL_PCAT_CONTENT_REQUEST_PROP_
{
    XULONG *prog_id;
    XULONG num_props;
    XUTIL_PCAT_FITLER_TYPE type;
    XBOOL *is_new_prog;
}XUTIL_PCAT_CONTENT_REQUEST_PROP;

typedef struct XUTIL_PCAT_FILTER_DATA_
{
    XUTIL_PCAT_IMPORT_PROP       import_prop[XUTIL_PCAT_IMPORT_PROP_MAX];
    XUTIL_FUSION_PCAT_TABLE_TYPE tables_in_filter[MAX_TABLES_IN_JOIN];
    char*                        tables_key[MAX_TABLES_KEY];
}XUTIL_PCAT_FILTER_DATA;

PUBFUNC XSTATUS Fusion_Migration_Init(void);

PUBFUNC XSTATUS XUTIL_HandleFusionPlannerDBMigration(void);

PUBFUNC XSTATUS XUTIL_HandleFusionSignupDBMigration(void);

PUBFUNC void XUTIL_CheckIfPlannerMigrationIsDone(XBOOL *pIsJopaMigrationDone);

PUBFUNC XSTATUS XUTIL_ConvertXSIToDVBSIByProgHandle(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);

PUBFUNC int ImportPcatDataAddCatalogItemCB(XUTIL_PCAT_CONTENT_REQUEST_PROP *request_prop, int argc, char **argv,
                    char **azColName);

PUBFUNC int ImportPcatDataCB(XUTIL_PCAT_CONTENT_REQUEST_PROP *request_prop, int argc, char **argv,
                    char **azColName);

PUBFUNC int GetContentCountCB(XULONG *num_of_elements,
                         int argc,
                         char** argv,
                         char** azColName);

PUBFUNC int GetSingleValueCB(XULONG *value,
                         int argc,
                         char** argv,
                         char** azColName);

PUBFUNC int PragmaIntegrityCheckCB(XBOOL *result,
                      int argc,
                      char** argv,
                      char** azColName);

PUBFUNC XSTATUS XUTIL_ConvertXSIToDVBSIForFutureFusionBookings(void);

#ifdef __cplusplus
}
#endif

#endif  /* FUSION_MIGRATION_H */

