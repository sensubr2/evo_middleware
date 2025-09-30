/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: This component is an implementation for campaign 
	data base so it will be called in shourt CDB (insted of ATM_MPL_CAT) 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* Added DISABLE_PDM_DEPENDENCIES define to resolve the PDM dependencies  */
#define DISABLE_PDM_DEPENDENCIES

#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>

#include "nds/xstd.h"
#include "atm_debug.h"
#include "string.h"

/* project include files */
#include "cdb_common.h" 
#include "cdb_utils.h"
#include "atmlib_mpl_cat.h"
#include "dbengine_api.h"
#include "cdb_sspec.h"
#include "cdb_view.h"
#include "cdb_value_list.h"
#include "cdb_select.h"
#include "tbl_camp.h"
#include "tbl_ads.h"
#include "tbl_cai.h"
#include "tbl_instances.h"
#include "tbl_db_ver.h"
#include "tbl_crd.h"
#include "systemconfig.h"
#ifndef DISABLE_PDM_DEPENDENCIES
#include "pdm_fs.h"
#else
#include "atmlib_mpl_disk_man.h"
#endif
#include "semaphore.h"



/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

#define DEFAULT_DB_FILE_NAME						"campaign.db"
#define DEFAULT_PARTITION_NAME						"DATA"
#define DEFAULT_MAX_NUM_CACHE_PAGES					30U
#define DEFAULT_CACHE_PAGE_SIZE						1024U
#define DEFAULT_MAX_DELAY_TIME_EVALUATION_PROCESS	200U
#define DEFAULT_MAX_DELAY_TIME_MANIFEST_PROCESS		2000U
#define DEFAULT_ENABLE_CAMPAIGN_DB_URI_FILENAME		1U
#define DEFAULT_CAMPAIGN_DB_STORAGE_TYPE            	2U

#define DATABASE_VERSION					6U

#define CDB_CONFIG_FILE_SECTION_NAME							"ATM_MPL_CAT_DB_FILE_CONFIGURATION"
#define CDB_CONFIG_FILE_FILE_NAME_KEY							"DB_FILE_NAME"
#define CDB_CONFIG_FILE_PARTITION_NAME_KEY						"PARTITION_NAME"
#define CDB_CONFIG_FILE_MAX_NUM_CACHE_PAGES_KEY					"MAX_NUM_CACHE_PAGES"
#define CDB_CONFIG_FILE_CACHE_PAGE_SIZE_KEY						"CACHE_PAGE_SIZE"
#define CDB_CONFIG_FILE_MAX_DELAY_TIME_EVALUATION_PROCESS_KEY	"MAX_DELAY_TIME_EVALUATION_PROCESS"
#define CDB_CONFIG_FILE_MAX_DELAY_TIME_MANIFEST_PROCESS_KEY		"MAX_DELAY_TIME_MANIFEST_PROCESS"
#define CDB_CONFIG_FILE_ENABLE_CAMPAIGN_DB_URI_FILENAME         "ENABLE_CAMPAIGN_DB_URI_FILENAME"
#define CDB_CONFIG_FILE_CAMPAIGN_DB_STORAGE_TYPE                            "CAMPAIGN_DB_STORAGE_TYPE"

#define CDB_8_3_QUERY                                           "?8_3_names=1"
#define CDB_FILE_IDENTIFIER                                     "file:"

#define CDB_MAX_PARTITION_NAME_LENGTH		64U
#define CDB_MAX_LOCATION_NAME_LENGTH		64U
#define CDB_MAX_DB_FILE_NAME_LENGTH			13U
#define	CDB_MAX_DB_FULL_FILE_NAME_LENGTH	77U
#define CDB_MAX_DB_QUERY_LENGTH             20U
#define CDB_MAX_CDB_FILE_IDENTIFIER_LENGTH  20U
#define NUMBER_OF_CONNECTIONS				E_ATMLIB_MPL_CAT_CLIENT_ID_LAST



typedef struct _CDB_DB_CONNECTION
{
	DBENGINE_API_DbContext	*db;				/**< DB engine - Database Connection  */
	uint32_t				num_pages;			/**< The max number of cache pages */
	uint32_t				max_delay_time_ms;	/**< The amount of milliseconds to sleep when DB lock */
} CDB_DB_CONNECTION;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
extern sem_t g_DbengineSem;
bool g_IsDbengineSemInit = false;


/*****************************************************************************\
  \Variables
\*****************************************************************************/
extern bool  AllowDiskRequest;

static bool	IsAtmMplCatInit = false;
static bool	IsDbFileOpend = false;
static char	DbFileName[CDB_MAX_DB_FULL_FILE_NAME_LENGTH];
static uint32_t MaxNumCachePages = 0U;
static uint32_t CachePageSize = 0U;
static uint32_t MaxDelayEvaluationProcess = 0U;
static uint32_t MaxDelayManifestProcess = 0U;
static uint32_t enableCampaignDBUriFileName = 0U;
static uint32_t campaignDBStorageType = 0U;

static CDB_DB_CONNECTION DbConnection[NUMBER_OF_CONNECTIONS] = {
	/*db , num_pages, delay_time */
	{NULL, DEFAULT_MAX_NUM_CACHE_PAGES, DEFAULT_MAX_DELAY_TIME_MANIFEST_PROCESS} };	/* E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER / E_ATMLIB_MPL_CAT_CLIENT_ID_REPORT / E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static SYSTEM_STATUS CreateTables(ATMLIB_MPL_CAT_CLIENT_ID client_id);
static void InitDbFileName(void);
static void ReadCdbParamsFromConfigFile(char	*file_name,
										char	*partition_name);
static SYSTEM_STATUS ChangeCacheSize(DBENGINE_API_DbContext *db,
									 uint32_t				num_pages,
									 uint32_t				cach_page_size);
static SYSTEM_STATUS CloseDbConnections(void);
static SYSTEM_STATUS CopyDbFileInNewPath(bool isAdsmartPartition);
static SYSTEM_STATUS CopyFile(const char *src, const char *dst);
static void ReadCdbAdsmartPartitionParamsFromConfigFile(char *file_name,
                                                    char *partition_name, bool isAdsmartPartitionName);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_Init(void)
{	/* TBD */
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_Init)
	SYSTEM_STATUS status;
	int ret_val = -1;

	ATM_LOG_LOW_REPORT_0("Start");
	ATM_XERR_CHECK_RAISE_P(IsAtmMplCatInit, false, status, ATMLIB_MPL_CAT_STATUS_ERROR);

	if (g_IsDbengineSemInit == false)
	{
		ret_val = sem_init(&g_DbengineSem, 1, 1);
		ATM_LOG_LOW_REPORT_1("g_DbengineSem init: %d",ret_val);
		g_IsDbengineSemInit = true;
	}

	status = DBENGINE_API_Init();
	ATM_XERR_AB_P(status, DBENGINE_API_STATUS_OK );

	InitDbFileName();
	
	/*init the db connections*/
	DbConnection[E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER].num_pages = MaxNumCachePages;
	DbConnection[E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER].max_delay_time_ms = MaxDelayManifestProcess;
	DbConnection[E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE].num_pages = MaxNumCachePages;
	DbConnection[E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE].max_delay_time_ms = MaxDelayEvaluationProcess;	
	
	/* Init API sections */
	status = CDB_VLIST_Init();	ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);	
	status = CDB_VIEW_Init();	ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);	
	status = CDB_SSPEC_Init();	ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);	
	status = CDB_SELECT_Init();	ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	IsAtmMplCatInit = true;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_Term(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_Term)
	SYSTEM_STATUS status;

	ATM_LOG_LOW_REPORT_0("Start");
	ATM_XERR_CHECK_RAISE_P(IsAtmMplCatInit, true, status, ATMLIB_MPL_CAT_STATUS_ERROR);

	/* Close DB connections */
	status = CloseDbConnections();
	ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	/* Term API sections */
	status = CDB_VLIST_Term();	ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);	
	status = CDB_VIEW_Term();	ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);	
	status = CDB_SSPEC_Term();	ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);	
	status = CDB_SELECT_Term();	ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);	

	IsDbFileOpend = false;
	IsAtmMplCatInit = false;

	status = DBENGINE_API_Terminate();
	ATM_XERR_AB_P(status, DBENGINE_API_STATUS_OK );
	status = ATMLIB_MPL_CAT_STATUS_OK;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_OpenDbFile(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_OpenDbFile)
	SYSTEM_STATUS status;

	ATM_LOG_LOW_REPORT_0("Start");
	status = CreateTables(E_ATMLIB_MPL_CAT_CLIENT_ID_INIT);
	ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	IsDbFileOpend = true;

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_ReOpenDbFile(bool isAdsmartPartition, bool *isDiskRequestRequired)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_ReOpenDbFile)
    SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
    SYSTEM_STATUS disk_status = ATMLIB_MPL_DISK_MAN_STATUS_OK;
    DBENGINE_API_DbContext *db;

    ATM_LOG_LOW_REPORT_0("Start");

    /* make sure disk request is active or not */
    *isDiskRequestRequired = !isAdsmartPartition;
    /* Hold semaphore of database engine to reopen db file in new location. */
    (void) sem_wait(&g_DbengineSem);

    if(isAdsmartPartition)
    {
        disk_status = ATMLIB_MPL_DISK_MAN_DiskRequest(true);
        ATM_XERR_CHECK_RAISE_P(disk_status, ATMLIB_MPL_DISK_MAN_STATUS_OK ,status, ATMLIB_MPL_CAT_STATUS_ERROR);
    }

    /* Close all database connections */
    status = CloseDbConnections();
    if(isAdsmartPartition)
    {
        disk_status = ATMLIB_MPL_DISK_MAN_DiskRequest(false);
        ATM_XERR_CHECK_RAISE_P(disk_status, ATMLIB_MPL_DISK_MAN_STATUS_OK ,status, ATMLIB_MPL_CAT_STATUS_ERROR);
    }

    if(status == ATMLIB_MPL_CAT_STATUS_OK)
    {
        IsDbFileOpend = false;
        /* Copy database into new location and save new location path in existing DbFileName */
        status = CopyDbFileInNewPath(isAdsmartPartition);
        if(status == ATMLIB_MPL_CAT_STATUS_OK)
        {
            ATM_LOG_LOW_REPORT_1("DB is copied in new location, status = %d", status);
        }
        else
        {
            ATM_LOG_WARNING_1("Warning!. No change in path, DB file remain same, status = 0x%x", status);
            /* revert back to original request */
            *isDiskRequestRequired = !(*isDiskRequestRequired);
        }

        ATM_LOG_LOW_REPORT_1("Open DB file, path=%s", DbFileName);
        if(*isDiskRequestRequired)
        {
            disk_status = ATMLIB_MPL_DISK_MAN_DiskRequest(true);
            ATM_XERR_CHECK_RAISE_P(disk_status, ATMLIB_MPL_DISK_MAN_STATUS_OK ,status, ATMLIB_MPL_CAT_STATUS_ERROR);
        }

        /*Open database file */
        status = CDB_GetDb(E_ATMLIB_MPL_CAT_CLIENT_ID_INIT, &db);
        if(status == ATMLIB_MPL_CAT_STATUS_OK)
        {
            ATM_LOG_LOW_REPORT_1("DB is opened successfully in new path, status=0x%x", status);
        }
        else
        {
            ATM_LOG_WARNING_1("Warning! Error found while opening db file in new path, status = 0x%x", status);
        }
        if(*isDiskRequestRequired)
        {
            disk_status = ATMLIB_MPL_DISK_MAN_DiskRequest(false);
            ATM_XERR_CHECK_RAISE_P(disk_status, ATMLIB_MPL_DISK_MAN_STATUS_OK ,status, ATMLIB_MPL_CAT_STATUS_ERROR);
        }

        IsDbFileOpend = true;
    }
    else
    {
        ATM_LOG_WARNING_1("Warning! Unable to close the DB connections, status = 0x%x", status);
        /* revert back to original request */
        *isDiskRequestRequired = !(*isDiskRequestRequired);
    }
	ATM_EXIT_POINT
    /* Release semaphore of database engine. */
    (void) sem_post(&g_DbengineSem);

    return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_CloseDbFile(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_CloseDbFile)
	SYSTEM_STATUS status;
	SYSTEM_STATUS disk_status;

	ATM_LOG_LOW_REPORT_0("Start");
    if(AllowDiskRequest)
    {
        disk_status = ATMLIB_MPL_DISK_MAN_DiskRequest(true);
        ATM_XERR_CHECK_RAISE_P(disk_status, ATMLIB_MPL_DISK_MAN_STATUS_OK ,status, ATMLIB_MPL_CAT_STATUS_ERROR);
    }
	status = CloseDbConnections();
	ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	if (g_IsDbengineSemInit == true)
	{
		ATM_LOG_LOW_REPORT_0("g_DbengineSem destroy");
		(void)sem_destroy(&g_DbengineSem);
		g_IsDbengineSemInit = false;
	}

	IsDbFileOpend = false;

	ATM_EXIT_POINT
    if(AllowDiskRequest)
    {
        disk_status = ATMLIB_MPL_DISK_MAN_DiskRequest(false);
        ATM_XDEBUG_CHECK_P(disk_status, ATMLIB_MPL_DISK_MAN_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(disk_status)) ? status : ATMLIB_MPL_CAT_STATUS_ERROR;
    }
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_DeleteDbFile(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_DeleteDbFile)
	SYSTEM_STATUS	status = ATMLIB_MPL_CAT_STATUS_OK;
	SYSTEM_STATUS	disk_status = ATMLIB_MPL_DISK_MAN_STATUS_OK;
	int				res;

	ATM_XERR_CHECK_RAISE_P(IsDbFileOpend, false, status, ATMLIB_MPL_CAT_STATUS_ERROR);
	ATM_LOG_LOW_REPORT_0("Start");
    if(AllowDiskRequest)
    {
        disk_status = ATMLIB_MPL_DISK_MAN_DiskRequest(true);
        ATM_XERR_CHECK_RAISE_P(disk_status, ATMLIB_MPL_DISK_MAN_STATUS_OK ,status, ATMLIB_MPL_CAT_STATUS_ERROR);
    }

	res = unlink(DbFileName);
	ATM_LOG_LOW_REPORT_2("Deleting:[%s], returned res=%d", DbFileName, res);

	if ( (errno != ENOENT) && (res!=0) )
	{	/* if file does not exist not an error */
		ATM_LOG_ERROR_2("Unable to unlink file=%s errno=[%d]", DbFileName, errno/*, strerror(errno)*/);
		status = ATMLIB_MPL_CAT_STATUS_ERROR;
	}

	ATM_EXIT_POINT
    if(AllowDiskRequest)
    {
        disk_status = ATMLIB_MPL_DISK_MAN_DiskRequest(false);
        ATM_XDEBUG_CHECK_P(disk_status, ATMLIB_MPL_DISK_MAN_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(disk_status)) ? status : ATMLIB_MPL_CAT_STATUS_ERROR;
    }
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_DeleteRamDbFile(void)
{

    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_DeleteDbFile)
    SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
#ifndef DISABLE_PDM_DEPENDENCIES
    SYSTEM_STATUS pdm_status = PDM_FS_STATUS_OK;
#endif
    char    partition[CDB_MAX_PARTITION_NAME_LENGTH];
    char    mount_point[CDB_MAX_LOCATION_NAME_LENGTH];
    char    file_name[CDB_MAX_DB_FILE_NAME_LENGTH];
    char    ram_dbfilename[CDB_MAX_DB_FULL_FILE_NAME_LENGTH];
    uint32_t length;
    int res;

    ATM_LOG_LOW_REPORT_0("Start deleting ram database file");
    ram_dbfilename[0]='\0';
    ReadCdbAdsmartPartitionParamsFromConfigFile(file_name, partition, true);

#ifndef DISABLE_PDM_DEPENDENCIES
    pdm_status = PDM_FS_GetMountPoint((uint8_t*)partition, (uint8_t*)mount_point, CDB_MAX_LOCATION_NAME_LENGTH);
    ATM_XERR_GO_P(pdm_status, PDM_FS_STATUS_OK);
#else
    status = ATMLIB_MPL_DISK_MAN_FS_GetMountPoint((uint8_t*)partition, (uint8_t*)mount_point, CDB_MAX_LOCATION_NAME_LENGTH);
    ATM_XERR_GO_P(status, ATMLIB_MPL_DISK_MAN_STATUS_OK);
#endif

    strncpy(ram_dbfilename, mount_point, CDB_MAX_LOCATION_NAME_LENGTH);
    /* Make sure there is '/' at the end of mount-point */
    length = (uint32_t)strlen(ram_dbfilename);

    if((file_name[length-1U] != '/') && (file_name[length-1U] != '\\'))
    {
        strcat(ram_dbfilename, "/");
    }

    /* Make sure there is no '/' at start of DbFileName */
    if( (file_name[0] == '/') || (file_name[0] == '\\') )
    {
        strncat(ram_dbfilename, file_name + 1, CDB_MAX_DB_FILE_NAME_LENGTH-1);
    }
    else
    {
        strncat(ram_dbfilename, file_name, CDB_MAX_DB_FILE_NAME_LENGTH);
    }

    ATM_EXIT_POINT
    if (ram_dbfilename[0] == '\0')
    {
        strncpy(ram_dbfilename, DEFAULT_DB_FILE_NAME, CDB_MAX_DB_FILE_NAME_LENGTH);
    }

    if(!(strcmp(ram_dbfilename, DbFileName)==0)){
        res = unlink(ram_dbfilename);
        if ( (errno != ENOENT) && (res!=0) )
        {
            /* if file does not exist not an error */
            ATM_LOG_ERROR_2("Unable to unlink file=%s errno=[%d]", ram_dbfilename, errno);
        }
        else
        {
            ATM_LOG_LOW_REPORT_2("Deleting:[%s], returned res=%d", ram_dbfilename, res);
        }
        status = ATMLIB_MPL_CAT_STATUS_OK;
    }
    else
    {
        ATM_LOG_WARNING_2("File paths are same, ram_dbfilename[%s] == DbFileName[%s]", ram_dbfilename, DbFileName);
        status = ATMLIB_MPL_CAT_STATUS_ERROR;
    }

    return(status);

}

/*****************************************************************************/
/***********************		Public functions	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
bool CDB_IsInitialized(void)
{
	return(IsAtmMplCatInit);
}

/*===========================================================================*/
SYSTEM_STATUS CDB_GetDb(ATMLIB_MPL_CAT_CLIENT_ID	client_id,
						DBENGINE_API_DbContext		**db)
{
	ATM_DEBUG_DEFINE_FUNC(CDB_GetDb)
	CDB_DB_CONNECTION	*this = NULL;
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
	SYSTEM_STATUS status_temp;

	*db = NULL;
	ATM_XERR_CHECK_RAISE(client_id < E_ATMLIB_MPL_CAT_CLIENT_ID_LAST, status, ATMLIB_MPL_CAT_STATUS_INVALID_PARAMS);
	this = &DbConnection[client_id];

	if (this->db == NULL)
	{
		status = DBENGINE_API_Open(DbFileName, &this->db);
		ATM_XERR_CHECK_RAISE_P(status, DBENGINE_API_STATUS_OK, status, ATMLIB_MPL_CAT_STATUS_ERROR);

		status = DBENGINE_API_SetBusyTimeout(this->db, this->max_delay_time_ms);
		ATM_XERR_CHECK_RAISE_P(status, DBENGINE_API_STATUS_OK, status, ATMLIB_MPL_CAT_STATUS_ERROR);

		status = DBENGINE_API_EnableBusyHandler(this->db);
		ATM_XERR_CHECK_RAISE_P(status, DBENGINE_API_STATUS_OK, status, ATMLIB_MPL_CAT_STATUS_ERROR);
			
		status = ChangeCacheSize(this->db, this->num_pages, CachePageSize);
		ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	}

	*db  = this->db;

	ATM_EXIT_POINT

	if (this != NULL)
	{
		if ( (status != ATMLIB_MPL_CAT_STATUS_OK) && (this->db == NULL) )
		{	/* If the connection did not open properly - close it */
			status_temp = DBENGINE_API_Close(this->db);
			ATM_XDEBUG_CHECK_P(status_temp, DBENGINE_API_STATUS_OK);
			ATM_ASSERT(status_temp == DBENGINE_API_STATUS_OK);
			this->db = NULL;
		}
	}
	return (status);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief   
    @return  None
*/
static SYSTEM_STATUS CreateTables(ATMLIB_MPL_CAT_CLIENT_ID client_id)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(CreateTables)
	SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
	uint32_t	  db_version;
    bool          transaction_started = false;


    /* begin transaction of creating tables */
    status = ATMLIB_MPL_CAT_BeginTransaction(client_id);ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    transaction_started = true;

	status = TBL_DB_VER_CreateTable(client_id);		ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = TBL_DB_VER_GetDbVersion(client_id, &db_version);     ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = TBL_CAMP_CreateTable(client_id,db_version);		ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = TBL_ADS_CreateTable(client_id,db_version);		ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = TBL_CAI_CreateTable(client_id);		ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = TBL_INSTANCES_CreateTable(client_id);	ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    status = TBL_CRD_CreateTable(client_id);	    ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	db_version = DATABASE_VERSION;
	status =  TBL_DB_VER_SetDbVersion(client_id, DATABASE_VERSION);		
	ATM_XERR_AB_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    ATM_LOG_LOW_REPORT_1("Database opend, version is: %d", db_version);

    ATM_EXIT_POINT

    if (SYSTEM_STATUS_IS_OK(status)) {
        status = ATMLIB_MPL_CAT_Commit(client_id);
        ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
    }
    else if (transaction_started) {
        status = ATMLIB_MPL_CAT_RollBack(client_id);
        ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));
    }
    else
    {
        status = status;  /* MISRA Compliant. */
    }

	return status;
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @return  None
*/
static void InitDbFileName(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(InitDbFileName)
	SYSTEM_STATUS	status;
	char			partition[CDB_MAX_PARTITION_NAME_LENGTH];
	char			mount_point[CDB_MAX_LOCATION_NAME_LENGTH];
	char			file_name[CDB_MAX_DB_FILE_NAME_LENGTH];
	uint32_t		length;

    ATM_LOG_FN_ENTRY();
	DbFileName[0] = '\0';
	ReadCdbParamsFromConfigFile(file_name, partition);

#ifndef DISABLE_PDM_DEPENDENCIES
    status = PDM_FS_GetMountPoint((uint8_t*)partition, (uint8_t*)mount_point, CDB_MAX_LOCATION_NAME_LENGTH);
    ATM_XERR_GO_P(status, PDM_FS_STATUS_OK);
#else
    status = ATMLIB_MPL_DISK_MAN_FS_GetMountPoint((uint8_t*)partition, (uint8_t*)mount_point, CDB_MAX_LOCATION_NAME_LENGTH);
    ATM_XERR_GO_P(status, ATMLIB_MPL_DISK_MAN_STATUS_OK);
#endif

	strncpy(DbFileName, mount_point, CDB_MAX_LOCATION_NAME_LENGTH);
	/* Make sure there is '/' at the end of mount-point */
	length = (uint32_t)strlen(DbFileName);

	if((DbFileName[length-1U] != '/') && (DbFileName[length-1U] != '\\'))
	{
		strcat(DbFileName, "/");
	}
	if(enableCampaignDBUriFileName)
	{
		strncat(DbFileName, CDB_FILE_IDENTIFIER, CDB_MAX_CDB_FILE_IDENTIFIER_LENGTH);
	}
	/* Make sure there is no '/' at start of DbFileName */
	if( (file_name[0] == '/') || (file_name[0] == '\\') )
	{
		strncat(DbFileName, file_name+1, CDB_MAX_DB_FILE_NAME_LENGTH-1);
	}
	else
	{
		strncat(DbFileName, file_name, CDB_MAX_DB_FILE_NAME_LENGTH);
	}

	if(enableCampaignDBUriFileName)
	{
		strncat(DbFileName, CDB_8_3_QUERY, CDB_MAX_DB_QUERY_LENGTH);
	}

	ATM_EXIT_POINT
	if (DbFileName[0] == '\0')
	{
		strncpy(DbFileName, DEFAULT_DB_FILE_NAME, CDB_MAX_DB_FILE_NAME_LENGTH);
	}

	ATM_LOG_LOW_REPORT_1("DB file name is: %s", DbFileName);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[out] file_name 
    @param[out] partition_name 
    @return  None
*/
static void ReadCdbParamsFromConfigFile(char	*file_name,
										char	*partition_name)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(ReadCdbParamsFromConfigFile)
	SYSTEM_STATUS		status;
	SYSTEMCONFIG_HANDLE	file_handle = SYSTEMCONFIG_HANDLE_INVALID;
	uint32_t			len;

    ATM_LOG_FN_ENTRY();
	/* Open config file */
	status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
	if (SYSTEM_STATUS_IS_OK(status))
	{
		/* Get file name */
		len = CDB_MAX_DB_FILE_NAME_LENGTH;
		status = SYSTEMCONFIG_GetStringValue(file_handle, CDB_CONFIG_FILE_SECTION_NAME, CDB_CONFIG_FILE_FILE_NAME_KEY, 
											 &len, file_name);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ATM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default", CDB_CONFIG_FILE_SECTION_NAME, CDB_CONFIG_FILE_FILE_NAME_KEY, status);
			strncpy(file_name, DEFAULT_DB_FILE_NAME, CDB_MAX_DB_FILE_NAME_LENGTH);
		}

		/* Get partition name */
		len = CDB_MAX_PARTITION_NAME_LENGTH;
		status = SYSTEMCONFIG_GetStringValue(file_handle, CDB_CONFIG_FILE_SECTION_NAME, CDB_CONFIG_FILE_PARTITION_NAME_KEY, 
											 &len, partition_name);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ATM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default", CDB_CONFIG_FILE_SECTION_NAME, CDB_CONFIG_FILE_PARTITION_NAME_KEY, status);
			strncpy(partition_name, DEFAULT_PARTITION_NAME, CDB_MAX_PARTITION_NAME_LENGTH);
		}
		/*read max num cache pages*/
		status = SYSTEMCONFIG_GetIntegerValue(file_handle,
											  CDB_CONFIG_FILE_SECTION_NAME, 
											  CDB_CONFIG_FILE_MAX_NUM_CACHE_PAGES_KEY,
											  &MaxNumCachePages);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ATM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default", CDB_CONFIG_FILE_SECTION_NAME, CDB_CONFIG_FILE_MAX_NUM_CACHE_PAGES_KEY, status);
			MaxNumCachePages = DEFAULT_MAX_NUM_CACHE_PAGES;
		}		
		/*read cache page size*/
		status = SYSTEMCONFIG_GetIntegerValue(file_handle,
											  CDB_CONFIG_FILE_SECTION_NAME, 
											  CDB_CONFIG_FILE_CACHE_PAGE_SIZE_KEY,
											  &CachePageSize);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ATM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default", CDB_CONFIG_FILE_SECTION_NAME, CDB_CONFIG_FILE_CACHE_PAGE_SIZE_KEY, status);
			CachePageSize = DEFAULT_CACHE_PAGE_SIZE;
		}		
		/*read max delay for evaluation process*/
		status = SYSTEMCONFIG_GetIntegerValue(file_handle,
											  CDB_CONFIG_FILE_SECTION_NAME, 
											  CDB_CONFIG_FILE_MAX_DELAY_TIME_EVALUATION_PROCESS_KEY,
											  &MaxDelayEvaluationProcess);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ATM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default", CDB_CONFIG_FILE_SECTION_NAME, CDB_CONFIG_FILE_MAX_DELAY_TIME_EVALUATION_PROCESS_KEY, status);
			MaxDelayEvaluationProcess = DEFAULT_MAX_DELAY_TIME_EVALUATION_PROCESS;
		}	
		/*read max delay for manifest process*/
		status = SYSTEMCONFIG_GetIntegerValue(file_handle,
											  CDB_CONFIG_FILE_SECTION_NAME, 
											  CDB_CONFIG_FILE_MAX_DELAY_TIME_MANIFEST_PROCESS_KEY,
											  &MaxDelayManifestProcess);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ATM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default", CDB_CONFIG_FILE_SECTION_NAME, CDB_CONFIG_FILE_MAX_DELAY_TIME_MANIFEST_PROCESS_KEY, status);
			MaxDelayManifestProcess = DEFAULT_MAX_DELAY_TIME_MANIFEST_PROCESS;
		}			

		/*read campaign db filename flag */
		status = SYSTEMCONFIG_GetIntegerValue(file_handle,
											  CDB_CONFIG_FILE_SECTION_NAME,
											  CDB_CONFIG_FILE_ENABLE_CAMPAIGN_DB_URI_FILENAME,
											  &enableCampaignDBUriFileName);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ATM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default", CDB_CONFIG_FILE_SECTION_NAME, CDB_CONFIG_FILE_ENABLE_CAMPAIGN_DB_URI_FILENAME, status);
			enableCampaignDBUriFileName = DEFAULT_ENABLE_CAMPAIGN_DB_URI_FILENAME;
		}

		/*read campaign db storage type */
		status = SYSTEMCONFIG_GetIntegerValue(file_handle,
											  CDB_CONFIG_FILE_SECTION_NAME,
											  CDB_CONFIG_FILE_CAMPAIGN_DB_STORAGE_TYPE,
											  &campaignDBStorageType);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ATM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default", CDB_CONFIG_FILE_SECTION_NAME, CDB_CONFIG_FILE_CAMPAIGN_DB_STORAGE_TYPE, status);
			campaignDBStorageType = DEFAULT_CAMPAIGN_DB_STORAGE_TYPE;
		}

		/* Close config file */
		status = SYSTEMCONFIG_CloseFile(file_handle);
		ATM_XDEBUG_CHECK_P(status, SYSTEMCONFIG_STATUS_OK);
	}
	else
	{	/* set the Default values */
		ATM_LOG_WARNING_2("Unable to open atm config file: %s, 0x%x. Using Default", ATMLIB_CONFIG_FILE_NAME, status);
		strncpy(file_name, DEFAULT_DB_FILE_NAME, CDB_MAX_DB_FILE_NAME_LENGTH);
		strncpy(partition_name, DEFAULT_PARTITION_NAME, CDB_MAX_PARTITION_NAME_LENGTH);
	}
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[in] db 
    @param[in] cache_size 
    @return  
*/
static SYSTEM_STATUS ChangeCacheSize(DBENGINE_API_DbContext *db,
									 uint32_t				num_pages,
									 uint32_t				cach_page_size)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(ChangeCacheSize)
	char stmt[64];
	char *errmsg = NULL;
	SYSTEM_STATUS  status = ATMLIB_MPL_CAT_STATUS_OK;

	ATM_XERR_GO(db != NULL);
	sprintf(stmt, "PRAGMA page_size = %d", cach_page_size); /* set page size*/
	status = DBENGINE_API_Exec(db, stmt, NULL, NULL, &errmsg);
	CDB_UTILS_CHECK_ERROR(status, errmsg, stmt) /*lint !e534 DBENGINE_API_Free always returns true*/
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	sprintf(stmt, "PRAGMA cache_size = %d", num_pages);
	status = DBENGINE_API_Exec(db, stmt, NULL, NULL, &errmsg); 
	CDB_UTILS_CHECK_ERROR(status, errmsg, stmt) /*lint !e534 DBENGINE_API_Free always returns true*/

	ATM_EXIT_POINT
	return (CDB_UTILS_ConvertStatus(status));
}
/*---------------------------------------------------------------------------*/
/** @brief Closes DB connections
     @return  
*/
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS CloseDbConnections(void)
{
	ATM_DEBUG_DEFINE_FUNC(CloseDbConnections)
	SYSTEM_STATUS status;
	uint8_t			  i;
	
	for (i=0U; i<NUMBER_OF_CONNECTIONS ;i++)
	{
		if (DbConnection[i].db != NULL)
		{
			status = DBENGINE_API_Close(DbConnection[i].db);
			ATM_XERR_CHECK_RAISE_P(status, DBENGINE_API_STATUS_OK, status, ATMLIB_MPL_CAT_STATUS_ERROR);
			DbConnection[i].db = NULL;
		}
	}

	status = ATMLIB_MPL_CAT_STATUS_OK;
	ATM_EXIT_POINT
	return status;
}

static SYSTEM_STATUS CopyDbFileInNewPath(bool isAdsmartPartition)
{

    ATM_DEBUG_DEFINE_FUNC(CopyDbFileInNewPath)
    SYSTEM_STATUS status = ATMLIB_MPL_CAT_STATUS_OK;
#ifndef DISABLE_PDM_DEPENDENCIES
    SYSTEM_STATUS pdm_status = PDM_FS_STATUS_OK;
#endif
    char    partition[CDB_MAX_PARTITION_NAME_LENGTH];
    char    mount_point[CDB_MAX_LOCATION_NAME_LENGTH];
    char    file_name[CDB_MAX_DB_FILE_NAME_LENGTH];
    uint32_t    length;
    char previousDbFileName[CDB_MAX_DB_FULL_FILE_NAME_LENGTH];

    ATM_LOG_LOW_REPORT_0("Start Update DB File in Destination Path");

    /* Copy exisitng database file name with path */
    strncpy(previousDbFileName, DbFileName, CDB_MAX_DB_FULL_FILE_NAME_LENGTH);
    ATM_LOG_LOW_REPORT_1("Previous DB File Name is: %s", previousDbFileName);

    /* Read cdb file name and partition name from config file*/
    ReadCdbAdsmartPartitionParamsFromConfigFile(file_name, partition, isAdsmartPartition);
    DbFileName[0] = '\0';

#ifndef DISABLE_PDM_DEPENDENCIES
    pdm_status = PDM_FS_GetMountPoint((uint8_t*)partition, (uint8_t*)mount_point, CDB_MAX_LOCATION_NAME_LENGTH);
    ATM_LOG_LOW_REPORT_1("DB mount point is: %s", mount_point);
    ATM_XERR_GO_P(pdm_status, PDM_FS_STATUS_OK);
#else
    status = ATMLIB_MPL_DISK_MAN_FS_GetMountPoint((uint8_t*)partition, (uint8_t*)mount_point, CDB_MAX_LOCATION_NAME_LENGTH);
    ATM_XERR_GO_P(status, ATMLIB_MPL_DISK_MAN_STATUS_OK);
    ATM_LOG_LOW_REPORT_1("DB mount point is: %s", mount_point);
#endif

    strncpy(DbFileName, mount_point, CDB_MAX_LOCATION_NAME_LENGTH);
    /* Make sure there is '/' at the end of mount-point */
    length = (uint32_t)strlen(DbFileName);

    if((DbFileName[length-1U] != '/') && (DbFileName[length-1U] != '\\'))
    {
        strcat(DbFileName, "/");
    }

    /* Make sure there is no '/' at start of DbFileName */
    if( (file_name[0] == '/') || (file_name[0] == '\\') )
    {
        strncat(DbFileName, file_name+1, CDB_MAX_DB_FILE_NAME_LENGTH-1);
    }
    else
    {
        strncat(DbFileName, file_name, CDB_MAX_DB_FILE_NAME_LENGTH);
    }

    ATM_EXIT_POINT
    if (DbFileName[0] == '\0')
    {
        strncpy(DbFileName, DEFAULT_DB_FILE_NAME, CDB_MAX_DB_FILE_NAME_LENGTH);
    }

    ATM_LOG_LOW_REPORT_1("New DB path with file name is: %s", DbFileName);
    if(strcmp(previousDbFileName, DbFileName) == 0)
    {
        ATM_LOG_LOW_REPORT_2("No change in path, source[%s] == destination[%s]", previousDbFileName, DbFileName);
        status = ATMLIB_MPL_CAT_STATUS_ERROR;
    }
    else
    {
        /* Copy database file from source to destination path */
        status = CopyFile(previousDbFileName, DbFileName);
        if(status == ATMLIB_MPL_CAT_STATUS_OK)
        {
            ATM_LOG_LOW_REPORT_2("DB file copy done from source[%s] to destination[%s]", previousDbFileName, DbFileName);
        }
        else
        {
            ATM_LOG_LOW_REPORT_2("Error while copying DB file from source[%s] to destination[%s]", previousDbFileName, DbFileName);
            strncpy(DbFileName, previousDbFileName, CDB_MAX_DB_FULL_FILE_NAME_LENGTH);
            ATM_LOG_LOW_REPORT_1("Reverted back to existing DB file path: %s", DbFileName);
        }
    }

    return status;
}

static SYSTEM_STATUS CopyFile(const char *src, const char *dst)
{
    ATM_DEBUG_DEFINE_FUNC(CopyFile)
    SYSTEM_STATUS l_status = ATMLIB_MPL_CAT_STATUS_OK;
    int src_fd, dst_fd, rd, wd, cp = 0;
    char buf[8192];
    const mode_t PERMISSION = (mode_t )(S_IRUSR + S_IWUSR);

    do
    {
        if(src == NULL || dst == NULL)
        {
            ATM_LOG_LOW_REPORT_0("Null Param");
            l_status = ATMLIB_MPL_CAT_STATUS_ERROR;
            break;
        }

        src_fd = open(src, O_RDONLY, PERMISSION);

        if (src_fd == -1)
        {
            ATM_LOG_LOW_REPORT_1("Failed to open file %s", src);
            l_status = ATMLIB_MPL_CAT_STATUS_ERROR;
            break;
        }

        dst_fd = open(dst, (O_CREAT | O_WRONLY | O_TRUNC), PERMISSION);

        if (dst_fd == -1)
        {
            ATM_LOG_LOW_REPORT_1("Failed to open file %s", dst);
            l_status = ATMLIB_MPL_CAT_STATUS_ERROR;
            (void)close(src_fd);
            break;
        }

        do
        {
            rd = (int)(read(src_fd, buf, sizeof(buf)));
            ATM_LOG_LOW_REPORT_2("rd = %d errno = %d", rd, errno);
            if (rd > 0)
            {
                wd = (int)(write(dst_fd, buf, rd));
                ATM_LOG_LOW_REPORT_2("wd = %d errno = %d", wd, errno);
                if (wd != rd)
                {
                    ATM_LOG_LOW_REPORT_1("Failed to write file %s", dst);
                    l_status = ATMLIB_MPL_CAT_STATUS_ERROR;
                    break;
                }

                cp++;
            }
        }while(rd > 0);

        (void)close(dst_fd);
        (void)close(src_fd);

    }while(false);

    if(cp == 0)
    {
        ATM_LOG_LOW_REPORT_0("Zero bytes copied!");
        l_status = ATMLIB_MPL_CAT_STATUS_ERROR;
    }

    return l_status;
}

static void ReadCdbAdsmartPartitionParamsFromConfigFile(char *file_name,
                                                    char *partition_name, bool isAdsmartPartitionName)
{
    ATM_DEBUG_DEFINE_FUNC(ReadCdbAdsmartPartitionParamsFromConfigFile)
    SYSTEM_STATUS status;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t len;

    ATM_LOG_FN_ENTRY();
    /* Open config file */
    status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* Get file name */
        len = CDB_MAX_DB_FILE_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue(file_handle, CDB_CONFIG_FILE_SECTION_NAME, CDB_CONFIG_FILE_FILE_NAME_KEY, &len, file_name);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            ATM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default", CDB_CONFIG_FILE_SECTION_NAME, CDB_CONFIG_FILE_FILE_NAME_KEY, status);
            strncpy(file_name, DEFAULT_DB_FILE_NAME, CDB_MAX_DB_FILE_NAME_LENGTH);
        }

        /* Get partition name, isAdsmartPartitionName = true, for ram partition, false for default partition*/
        len = CDB_MAX_PARTITION_NAME_LENGTH;
        if(isAdsmartPartitionName)
        {
            status = SYSTEMCONFIG_GetStringValue(file_handle, CAMPMAN_CONFIG_FILE_SECTION_NAME, "ADSMART_PARTITION_NAME", &len, partition_name);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                ATM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default", CAMPMAN_CONFIG_FILE_SECTION_NAME, "ADSMART_PARTITION_NAME", status);
                strncpy(partition_name, DEFAULT_PARTITION_NAME, CDB_MAX_PARTITION_NAME_LENGTH);
            }
        }
        else
        {
            status = SYSTEMCONFIG_GetStringValue(file_handle, CDB_CONFIG_FILE_SECTION_NAME, CDB_CONFIG_FILE_PARTITION_NAME_KEY, &len, partition_name);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                ATM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default", CDB_CONFIG_FILE_SECTION_NAME, CDB_CONFIG_FILE_PARTITION_NAME_KEY, status);
                strncpy(partition_name, DEFAULT_PARTITION_NAME, CDB_MAX_PARTITION_NAME_LENGTH);
            }
        }

        /* Close config file */
        status = SYSTEMCONFIG_CloseFile(file_handle);
        ATM_XDEBUG_CHECK_P(status, SYSTEMCONFIG_STATUS_OK);
    }
    else
    {
        /* set the Default values */
        ATM_LOG_WARNING_2("Unable to open atm config file: %s, 0x%x. Using Default", ATMLIB_CONFIG_FILE_NAME, status);
        strncpy(file_name, DEFAULT_DB_FILE_NAME, CDB_MAX_DB_FILE_NAME_LENGTH);
        strncpy(partition_name, DEFAULT_PARTITION_NAME, CDB_MAX_PARTITION_NAME_LENGTH);
    }
}

