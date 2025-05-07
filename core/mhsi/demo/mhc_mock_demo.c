
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "type.h"

#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/
/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemconfig.h"
#include "systemstring.h"

/* API Includes  */
#include "dbengine_api.h"


/* API includes */
#include "apitype.h"
#include "apirtc.h"
#include "apimhc.h"

#ifndef IBSI_NUM_MOCK_DAYS
#define IBSI_NUM_MOCK_DAYS 4
#endif 

static ULONG getCurrentTime();
static void UpdateDirectoryDBTimeFromBroadcast();
static void UpdateRMDDirectoryDBTimeFromTDT();

#ifdef ENABLE_LP64_SUPPORT
void GetFreeSlot(int *slot_indx);

void FillData(int slot_indx, MHC_API_HANDLE module_handle, char* mod_name);

void FreeSlot(int slot_indx);

void CopyExtraFiles(void);

void Demo_Module_Callback(ULONG timer_id, TAG user_data);

void Demo_Callback(ULONG timer_id, TAG user_data);

int UpdateTimerCallback(void *startTime,
                        int argc,
                        char** argv,
                        char** azColName);
#endif


static ULONG timer_id;
MHC_API_CLIENT_INFO demo_client_info;
MHC_API_SESSION_INFO demo_session_info;
MHC_API_HANDLE demo_client_handle;
MHC_API_HANDLE demo_session_handle;

#ifndef ENABLE_IBSI_RMD
#define IBSI_MAX_FILE_NAME_LENGTH               128U
#define IBSI_MAX_FILE_PATH_LENGTH               64U

typedef uint32_t DBC_CLIENT_HANDLE;

typedef enum _DBC_SOURCE_DB_
{
    DBC_SOURCE_DB_UNDEF       = 0,
    DBC_SOURCE_DB_SERVICE     = 1,
    DBC_SOURCE_DB_EVENT       = 2,
    DBC_SOURCE_DB_PVR         = 3,
    DBC_SOURCE_DB_LAST        = 4
} DBC_SOURCE_DB;

/* notification payload */
typedef struct _DBC_NOTIFY_PL_
{
    ULONG           size_of_payload;        /* size of void* */
    ULONG           event_id;               /* event id */
    DBC_SOURCE_DB   source_db;              /* Module Name */
    void            *pl;                    /* Payload :
                                             *  DBP_NOTIFY_PL - Planner
                                             */
} DBC_NOTIFY_PL;

typedef struct _DBC_IBSI_INFO
{
    char file_name[IBSI_MAX_FILE_NAME_LENGTH];       /* ibsi db file name*/
    char path[IBSI_MAX_FILE_PATH_LENGTH];           /* file storage path*/
    USHORT dir_db_type;
} DBC_IBSI_INFO;

extern void IBSIDBStatusListenerCB(DBC_CLIENT_HANDLE handle, ULONG event, void *payload);

static char rmd_files[512][64]={0};

int initDBMockStructure()
{
  int i=0, j=0;
  sprintf(rmd_files[j], "rmd_enc_directory.db");
  for (i=0;i<IBSI_NUM_MOCK_DAYS;i++,j++)
  {
      sprintf(rmd_files[j+1], "eng-rich_meta_data-strings-segment%d.db", i);
  }
  
  for (i=0;i<IBSI_NUM_MOCK_DAYS;i++,j++)
  {
      sprintf(rmd_files[j], "rich_meta_data-segment%d.db", i);
  }
  
  for (i=0;i<IBSI_NUM_MOCK_DAYS;i++,j++)
  {
      sprintf(rmd_files[j], "enc-segment%d.db", i);
  }
  sprintf(rmd_files[j], "group.db");
  sprintf(rmd_files[++j], "eng-group-strings.db"); 
  return 0;
}

void NotifyNewDbForRMD()
{
    char input_file[128];
    char output_file[128];
    int indx = 0;

    initDBMockStructure();
    for (indx=0; (indx<((IBSI_NUM_MOCK_DAYS*3)+3) && rmd_files[indx]);indx++)
    {
        sprintf(input_file,"%s%s","/NDS/ibsi/",rmd_files[indx]);
        if ( indx == 0)
        {
            FILE *file;
            sprintf(input_file,"%s%s", "/mnt/flash/",rmd_files[indx]);
            if (file = fopen(input_file, "r"))
            {
                fclose(file);
            }
            else
            {
                sprintf(input_file,"%s%s","/NDS/ibsi/",rmd_files[indx]);
            }
        }
        sprintf(output_file,"%s%s","/tmp/mhsi/dcmp/",rmd_files[indx]);
        MHSI_CC_FM_CopyFile(3, input_file, output_file, 0);
        printf("copied file %s at indx %d\n",rmd_files[indx],indx );
        if ( indx == 0) /* This indicates rmd_enc_directory.db, do not change the order in the array */
        {
            UpdateRMDDirectoryDBTimeFromTDT();
        }
        IBSI_NotifyDBStatusUpdate(rmd_files[indx], 0x00, 0x01);
    }
}
#endif

/* Sync call - no more to do */
MHC_API_STATUS MHC_API_SESSION_AssignConnection_Demo (
                      MHC_API_HANDLE            session_handle,
                      MHC_API_MEDIA_CONNECTION  media_connection )
{
    printf("mhc_mock_demo.c:: [F:%s L:%d] \n",__FUNCTION__,__LINE__);
    return MHC_API_STATUS_OK;
}

typedef struct _DEMO_MODULE_DATA_
{
    int used;
    char mod_name[50];
    MHC_API_HANDLE module_handle;
} DEMO_MODULE_DATA;

static DEMO_MODULE_DATA module_data[512];
static int is_session_suspended = 0;

void GetFreeSlot(int *slot_indx)
{
    int i =0;
    for( i=0;i<512;i++) {
        if (module_data[i].used == 0) {
            module_data[i].used = 1;
            *slot_indx = i;
            break;
        }
    }
}

void FillData(int slot_indx, MHC_API_HANDLE module_handle, char* mod_name)
{
    module_data[slot_indx].module_handle = module_handle;
    strcpy(module_data[slot_indx].mod_name,mod_name);
}

void FreeSlot(int slot_indx)
{
    module_data[slot_indx].mod_name[0] = '\0';
    module_data[slot_indx].module_handle = 0;
    module_data[slot_indx].used = 0;
}

void Demo_Module_Callback(ULONG timer_id, TAG user_data)
{
    int slot_indx = user_data;
    char input_file[128];
    char output_file[128];
    MHC_API_MODULE_DATA payload;

    printf("mhc_mock_demo.c:: [F:%s L:%d] %d\n",__FUNCTION__,__LINE__, slot_indx);

    if ( !is_session_suspended)
    {
        if (strcmp(module_data[slot_indx].mod_name,"directory.db")==0)
        {
            FILE *file;
            sprintf(input_file,"%s%s", "/mnt/flash/",module_data[slot_indx].mod_name);
            if (file = fopen(input_file, "r"))
            {
                fclose(file);
            }
            else
            {
                sprintf(input_file,"%s%s","/NDS/ibsi/",module_data[slot_indx].mod_name);
            }

            sprintf(output_file,"%s%s","/tmp/mhsi/","directory_0.db");
#ifndef ENABLE_IBSI_RMD
            NotifyNewDbForRMD();
#endif
        }
        else
        {
            sprintf(input_file,"%s%s","/NDS/ibsi/",module_data[slot_indx].mod_name);
            sprintf(output_file,"%s%s","/tmp/mhsi/",module_data[slot_indx].mod_name);
        }

        payload.version = 1;

        printf("mhc_mock_demo.c:: [F:%s L:%d] %s %s\n",__FUNCTION__,__LINE__, input_file,output_file);
        MHSI_CC_FM_CopyFile(3, input_file, output_file, 0);
        if (strcmp(module_data[slot_indx].mod_name,"directory.db")==0)
        {
            UpdateDirectoryDBTimeFromBroadcast();
        }
        demo_client_info.listener(0,MHC_API_HANDLE_TYPE_MODULE ,module_data[slot_indx].module_handle,
        MHC_API_EVENT_MODULE_OPENED, (MHC_API_TAG)&payload);
        FreeSlot(slot_indx);
    }
    else
    {
        printf("mhc_mock_demo.c:: [F:%s L:%d] %d\n",__FUNCTION__,__LINE__, slot_indx);
		
        APISetTimerCallback(1000, slot_indx,
                            Demo_Module_Callback, &timer_id);
#endif
    }
}

/* Async call - prepare the response */
MHC_API_STATUS MHC_API_ACNM_OpenModuleByName_Demo (
                    MHC_API_HANDLE                  session_handle,
                    MHC_API_HANDLE *                module_handle,
                    uint8_t *                       module_name,
                    MHC_API_MODULE_STORAGE_TYPE     storage_type,
                    MHC_API_TAG                     storage_data )
{
    int slot_indx = 512;
    static MHC_API_HANDLE return_handle = 0;
    GetFreeSlot(&slot_indx);
    ULONG timer_value = 0;
    if (slot_indx < 512)
    {
        *module_handle = ++return_handle;
        FillData(slot_indx, *module_handle, module_name);
        printf("mhc_mock_demo.c:: [F:%s L:%d] %s handle:%d slot:%d\n",__FUNCTION__,__LINE__, module_name,*module_handle, slot_indx);

        if (strcmp(module_data[slot_indx].mod_name,"directory.db")!=0)
        {
            timer_value = 1000;
            APISetTimerCallback(timer_value, slot_indx,
                            Demo_Module_Callback, &timer_id);
        }
        else
        {
            timer_value = 1000;
            APISetTimerCallback(timer_value, slot_indx,
                            Demo_Module_Callback, &timer_id);
        }
    }

    return MHC_API_STATUS_OK;
}

/* Async call - but nothing more to do */
MHC_API_STATUS MHC_API_MODULE_MonitorModuleEx_Demo (
                      MHC_API_HANDLE            module_handle,
                      MHC_API_MODULE_MONITOR    monitor_type,
                      uint8_t *                 update_file_path  )
{
    printf("mhc_mock_demo.c:: [F:%s L:%d] \n",__FUNCTION__,__LINE__);
    return MHC_API_STATUS_OK;
}

/* Sync call - no more to do */
MHC_API_STATUS MHC_API_Init_Demo ( MHC_API_TAG data, char* file_caller, int file_line_no )
{
    printf("mhc_mock_demo.c:: [F:%s L:%d] Caller:%s %d \n",__FUNCTION__,__LINE__, file_caller, file_line_no);
    return MHC_API_STATUS_OK;
}


void Demo_Callback(ULONG timer_id, TAG user_data)
{
    printf("mhc_mock_demo.c:: [F:%s L:%d] \n",__FUNCTION__,__LINE__);
    demo_client_info.listener(0,MHC_API_HANDLE_TYPE_SESSION,demo_session_handle,
    user_data, MHC_API_STATUS_OK);

    if ( user_data == MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS)
    {
        is_session_suspended = 0;
    }
}

/* Sync call - no more to do */
MHC_API_STATUS MHC_API_CLIENT_CreateClient_Demo (
                      MHC_API_CLIENT_INFO * client_info,
                      MHC_API_HANDLE *      client_handle )
{
    static MHC_API_HANDLE return_handle = 0;
    printf("mhc_mock_demo.c:: [F:%s L:%d] \n",__FUNCTION__,__LINE__);
    memcpy(&demo_client_info,client_info,sizeof(MHC_API_CLIENT_INFO));
    *client_handle = ++return_handle;
    return MHC_API_STATUS_OK;
}


/* Sync call - no more to do */
MHC_API_STATUS MHC_API_CLIENT_DestroyClient_Demo (
                      MHC_API_HANDLE client_handle )
{
    printf("mhc_mock_demo.c:: [F:%s L:%d] \n",__FUNCTION__,__LINE__);
    return MHC_API_STATUS_OK;
}

/* Sync call - no more to do */
MHC_API_STATUS MHC_API_SESSION_CreateSession_Demo (
                      MHC_API_HANDLE            client_handle,
                      MHC_API_HANDLE *          session_handle,
                      MHC_API_SESSION_INFO *    session_info )
{
    static MHC_API_HANDLE return_handle = 0;

    printf("mhc_mock_demo.c:: [F:%s L:%d] \n",__FUNCTION__,__LINE__);
    *session_handle = ++return_handle;
    memcpy(&demo_session_info,session_info,sizeof(MHC_API_SESSION_INFO));

    APISetTimerCallback(100, MHC_API_EVENT_SESSION_AC_ACQUIRED,
                            Demo_Callback, &timer_id);

    return MHC_API_STATUS_OK;
}

/* async call -  But do we need to implement this? */
MHC_API_STATUS MHC_API_SESSION_DestroySession_Demo (
                      MHC_API_HANDLE session_handle )
{
    printf("mhc_mock_demo.c:: [F:%s L:%d] \n",__FUNCTION__,__LINE__);
    return MHC_API_STATUS_OK;
}

/* Async call - prepare the response */
MHC_API_STATUS MHC_API_SESSION_SuspendSession_Demo (
                      MHC_API_HANDLE session_handle )
{
    printf("mhc_mock_demo.c:: [F:%s L:%d] \n",__FUNCTION__,__LINE__);

    APISetTimerCallback(200, MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS,
                            Demo_Callback, &timer_id);
    is_session_suspended = 1;
    return MHC_API_STATUS_OK;
}

/* Async call - prepare the response */
MHC_API_STATUS MHC_API_SESSION_ResumeSession_Demo (
                      MHC_API_HANDLE session_handle )
{
    printf("mhc_mock_demo.c:: [F:%s L:%d] \n",__FUNCTION__,__LINE__);
        APISetTimerCallback(200, MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS,
                            Demo_Callback, &timer_id);
    return MHC_API_STATUS_OK;
}

demo_module_del_callback(ULONG timer_id, TAG user_data)
{
    printf("mhc_mock_demo.c:: [F:%s L:%d] \n",__FUNCTION__,__LINE__);
    demo_client_info.listener(0,MHC_API_HANDLE_TYPE_MODULE,user_data,
    MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS, MHC_API_STATUS_OK);
}

/* Async call - prepare the response */
MHC_API_STATUS MHC_API_MODULE_DeleteModule_Demo (
                      MHC_API_HANDLE     module_handle )
{
    printf("mhc_mock_demo.c:: [F:%s L:%d] \n",__FUNCTION__,__LINE__);
    APISetTimerCallback(200, module_handle ,
                            demo_module_del_callback, &timer_id);

    return MHC_API_STATUS_OK;
}

int UpdateTimerCallback(void *startTime,
                        int argc,
                        char** argv,
                        char** azColName)
{
    char *endptr = NULL;

    if (argv[0])
    {
        *((ULONG *)startTime) = strtoul(argv[0], &endptr, 0);
    }
    return 0;
}

static void UpdateDirectoryDBTimeFromBroadcast()
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;
    DBENGINE_API_DbContext* db_handle;
    char buf[256] = {0};
    ULONG db_start_time = 0;
    ULONG time = getCurrentTime();
    int i = 0;
    bool is_flash_copy_required = false;

    status = DBENGINE_API_Open("/tmp/mhsi/directory_0.db",&db_handle);

    if(status == DBENGINE_API_STATUS_OK)
    {
        sprintf(buf, "select d_start_date_time from Directory where d_filename='events-segment0.db'");
        status = DBENGINE_API_Exec(db_handle, buf,UpdateTimerCallback,&db_start_time,NULL);
        printf("mhc_mock_demo.c:: [F:%s L:%d] and db_start_time = %lu \n",__FUNCTION__,__LINE__, db_start_time);

        /* Currently mock event segments generated for IBSI_NUM_MOCK_DAYS days,
         * so updating the directory DB start time after IBSI_NUM_MOCK_DAYS days from previous update */
        if (db_start_time < (time - (IBSI_NUM_MOCK_DAYS * (24 * 60 * 60))))
        {
            is_flash_copy_required = true;
            for (i=0; i<IBSI_NUM_MOCK_DAYS; i++)
            {
                sprintf(buf, "update Directory set d_start_date_time=%d where d_start_date_time>0 and d_filename like '%%%d.db'", time+((i-1)*24*60*60), i);
                status = DBENGINE_API_Exec(db_handle, buf,NULL,NULL,NULL);
                printf("mhc_mock_demo.c:: [F:%s L:%d] and status = %d \n",__FUNCTION__,__LINE__, status);
                sprintf(buf, "update Directory set d_end_date_time=%d where d_end_date_time>0 and d_filename like '%%%d.db'", time+((i)*24*60*60)-1, i);
                status = DBENGINE_API_Exec(db_handle, buf,NULL,NULL,NULL);
                printf("mhc_mock_demo.c:: [F:%s L:%d] and status = %d \n",__FUNCTION__,__LINE__, status);
            }
        }

        status = DBENGINE_API_Close(db_handle);
        if (is_flash_copy_required)
        {
            MHSI_CC_FM_DeleteFile(3, "/mnt/flash/directory.db");
            MHSI_CC_FM_CopyFile(3,"/tmp/mhsi/directory_0.db","/mnt/flash/directory.db",0);
        }
    }
}


static void UpdateRMDDirectoryDBTimeFromTDT()
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_ERROR;
    DBENGINE_API_DbContext* db_handle;
    char buf[256] = {0};
    ULONG db_start_time = 0;
    ULONG time = getCurrentTime();
    int i = 0;
    bool is_flash_copy_required = false;

    status = DBENGINE_API_Open("/tmp/mhsi/dcmp/rmd_enc_directory.db",&db_handle);

    if(status == DBENGINE_API_STATUS_OK)
    {
        sprintf(buf, "select d_start_date_time from Directory where d_filename='rich_meta_data-segment0.db'");
        status = DBENGINE_API_Exec(db_handle, buf,UpdateTimerCallback,&db_start_time,NULL);
        printf("mhc_mock_demo.c:: [F:%s L:%d] and db_start_time = %lu \n",__FUNCTION__,__LINE__, db_start_time);

        /* Currently mock event segments generated for IBSI_NUM_MOCK_DAYS days,
         * so updating the directory DB start time after IBSI_NUM_MOCK_DAYS days from previous update */
        if (db_start_time < (time - (IBSI_NUM_MOCK_DAYS * (24 * 60 * 60))))
        {
            is_flash_copy_required = true;
            for (i=0; i<IBSI_NUM_MOCK_DAYS; i++)
            {
                sprintf(buf, "update Directory set d_start_date_time=%d where d_start_date_time>0 and d_filename like '%%%d.db'", time+((i-1)*24*60*60), i);
                status = DBENGINE_API_Exec(db_handle, buf,NULL,NULL,NULL);
                printf("mhc_mock_demo.c:: [F:%s L:%d] and status = %d \n",__FUNCTION__,__LINE__, status);
                sprintf(buf, "update Directory set d_end_date_time=%d where d_end_date_time>0 and d_filename like '%%%d.db'", time+((i)*24*60*60)-1, i);
                status = DBENGINE_API_Exec(db_handle, buf,NULL,NULL,NULL);
                printf("mhc_mock_demo.c:: [F:%s L:%d] and status = %d \n",__FUNCTION__,__LINE__, status);
            }
        }

        status = DBENGINE_API_Close(db_handle);
        if (is_flash_copy_required)
        {
            MHSI_CC_FM_DeleteFile(3, "/mnt/flash/rmd_enc_directory.db");
            MHSI_CC_FM_CopyFile(3,"/tmp/mhsi/dcmp/rmd_enc_directory.db","/mnt/flash/rmd_enc_directory.db",0);
        }
    }
}


static ULONG getCurrentTime()
{
    NDS_TIME db_time;
    ULONG ansi_time;

    APIGetUtcNdsCurrentTime(&db_time);
    /* As current mock event segment dbs are 24-hrs format,
     * directory db updated with start time(00:00:00) of the current day and setting 'mutc' to '0'*/
    db_time.mutc = 0;
    APINdsTimeToAnsiTimeType(&db_time, &ansi_time);
    printf("mhc_mock_demo.c:: [F:%s L:%d] and ansi_time = %d \n",__FUNCTION__,__LINE__, ansi_time);

    return ansi_time;
}
