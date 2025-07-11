
/******************************************************************************
*           Copyright (c) Synamedia Limited 2019                                                       *
*                                                                             *
*           P R O P R I E T A R Y & C O N F I D E N T I A L                   *
*******************************************************************************
* The copyright of this code and related documentation together with          * 
*  any other associated intellectual property rights are vested in            * 
*  Synamedia Limited and may not be used except in accordance with the terms  * 
*  of the licence that you have entered into with Synamedia Limited.          * 
*  Use of this material without an express license from Synamedia Limited     *
*  shall be an infringement of copyright and any other intellectual           *
*  property rights that may be incorporated with this material.               *
*
*******************************************************************************
*
*  Product Name         : AppEngine
*  Task/Module Name     :
*  File Name            : caservicemapping.c
*  Author               : Satish
*  Originated           : 29/01/2019
*
*  Description          : Fetches the association of linear service to its mapping
*                         ca_service id's for authorization.
*
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 */

/* Common Includes */
#include<stdio.h> 
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>
#include "type.h"
#include <nds/xstd.h>
#include <errno.h>
#include <string.h>
#include "device.h"



#include "xtv1_037.h"
#include "x37_common.h"
#include "sam.h"

/* API includes */
#include "apitype.h"
#include "api_ffs.h"
#include <sys/stat.h>
#include <stdbool.h>
#include "apimhc.h"
#include "apicaci.h"
#include "appevent.h"
#include "apicagen.h"
#include "apiofs.h"

#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "apiprov.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "apirtc.h"
#include "api_cmm.h"

#include "systemconfig.h"
#include "xtvtypes.h"
#include "locator.h"
#include "system_common.h"
#include "systemtime.h"
#include "systemstring.h"
#include "dbengine_api.h"
#include "systemutil_thread.h"
#include "systemalarm.h"
#include "systemlocator.h"
#include "diag_log.h"
#include "xz_util.h"

/* APPEngine includes */
#include "caservicemapping.h"
#include "mhcclient.h"
#include "appbase.h"


/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "dvbsim.h"

/* For Logger */
#include "appenglog.h"

#ifdef FEATURE_ONEWAY_RECOMMENDATIONS
#include "recommendations.h"
#endif
#ifdef FEATURE_CHANNEL_SEGMENTATION
#include "channelsegmentation.h"
#include "csacquisition.h"
#include "csprofile.h"
#endif /*FEATURE_CHANNEL_SEGMENTATION*/

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_CA_SERVICE_DBG(params)
#else
   #define EPGE_DBG(params) 
#endif

#define CA_COMPRESSED_SERVICE_DB_PREFIX                             "sicamapping_v"
#define CA_SERVICE_DB_FILE_SYSTEM_IDENTIFIER        "unix://"
#define CA_SERVICE_TABLES_DB_NAME                   "sicamapping.db"
#define MAX_CA_SERVICES                             (4096) /* amount of bits */
#define ARRAY_SIZE(x)                               (x/8+(!!(x%8)))
#define MAX_SERVICE_PER_SLOT                         256
#define SERVICE_BITMAP_BLOCK_RECORD_HEADER_SIZE      20
#define MAX_SERVICE_BITMAP_BLOCK_RECORD_DATA         256
#define MAX_CA_SERVICE_STMT_HANDLE_LIST              2
#define MAX_CA_SERVICE_IDS_PER_SERVICE               64
#define MAX_COLUMNS_PER_TABLE                        4
#define NULL_CA_SERIVCE_ID                           0xFFFF
#define CEMS_NIT_LINKAGE                              (0xB2)
#define CA_SERVICE_MAPPER_BOOTUP_DOWNLOAD_TIMEOUT    (30)
#define CA_SERVICE_MAPPER_BITMAP_UPDATE_TIMEOUT    (5)

typedef struct
{
    uint32_t type;
       /*!< Type of value held in @a value */
    union
    {
        uint32_t integer;
           /*!< Integer value for binding */
        const char *string;
           /*!< String value for binding */
    } value;
    uint32_t length;
        /*!< length bind values - used only for string and blob types */
} CASERVICE_BIND;

static CA_SERVICE_MAPPER_STATUS f_ca_mapper_status = CA_SERVICE_MAPPER_STATUS_INVALID;

static char *f_get_caservice_ids_queries[] = {
    "select count (*) from service_info where SI_SERVICE_ID = :A;",
    "select CA_SERVICE_ID from service_info where SI_SERVICE_ID = :A;"
};

static DBENGINE_API_DbContext   *f_ca_service_sql_db_context = NULL;
static DBENGINE_API_Stmt        *f_ca_service_prep_stmt_handle_list[MAX_CA_SERVICE_STMT_HANDLE_LIST];
static BOOLEAN                   f_is_service_bitmap_prepared = FALSE;
static UBYTE                    f_ca_bitmap_block_version = 0;
static UBYTE                    f_cems_nit_linkage = 0;
static const UBYTE *f_ca_service_mapping_diagnostics_info_start = (UBYTE *)"*********** CEMS DIAGNOSTICS INFO START ***********\n";
static const UBYTE *f_ca_service_mapping_diagnostics_info_end = (UBYTE *)"*********** CEMS DIAGNOSTICS INFO END ***********\n";

TIMEUTIL_TIMER f_ca_service_bootup_wait_timer;/*Client based timeout for CA service db download*/
TIMEUTIL_TIMER f_ca_service_bitmap_update_timer = {0};

/* initialize empty array with the right size */
char f_ca_service_bitmap[ARRAY_SIZE(MAX_CA_SERVICES)] = { 0 };

/* Contains the file acquasition information of service mapping DB */
static CA_SERVICE_MAPPING_INFO f_ca_service_mapping_info = {0};
static CaServiceMapperStatusHandler NotifyCaServiceMapperStatusHandler = NULL;
static BOOLEAN f_decompress_db_available = FALSE;
static BOOLEAN  f_card_data_read_in_progress = FALSE;
static ULONG f_card_data_read_time = 0;

extern STATUS CLIENT_GetCaServiceMappingMHCAppInfo(_out_ void *app_info);
extern USHORT   SEDBM_GetSENVRAMRecoveryData(USHORT *recover_items, UBYTE *recover_count);
/** Static Functions Declarations **/
static char GetCAServiceFromBitmap(USHORT index);
#if (defined _DEBUG  || defined WIN32)
static const char* PrintDBErrorMsg(DBENGINE_API_DbContext *db_handle);
#endif
static STATUS CaserviceOpenDBView(void);
static STATUS GetCAServiceValuesFromChannel(LOCATOR *srv_locator,
                                            ULONG *ca_service_id_array,
                                            USHORT *count_ca_service_ids);
static STATUS CaserviceOpenDB(DBENGINE_API_DbContext ** sqlite_db_context);
static STATUS CaserviceCloseDB(void);
static STATUS CaservicePrepEventStmt(DBENGINE_API_DbContext *sqlite_db_context,
                                     DBENGINE_API_Stmt *prep_stmt_handle_list[]);

static STATUS CaserviceFinaliseEventStmt(DBENGINE_API_DbContext * sqlite_db_context,
                                         DBENGINE_API_Stmt *prep_stmt_handle_list[],
                                         uint32_t num_of_prep_stmts);

static STATUS StartCaServiceDataAcquisition(void);
static STATUS MHCClientEventHandler(ULONG  event, void *payload);
static STATUS HandleAcquisitionInit(ULONG  event, void *payload);
static STATUS HandleVersionChanged(ULONG event, void *payload);
static STATUS HandleMHCModuleAcquire(ULONG event, void *payload);
static STATUS AcquireCaServiceData(void);
static STATUS GetPersistedDBFile( UBYTE * db_name);
static STATUS DecompressDBFile(UBYTE *source, UBYTE *dest);
static STATUS DeleteDBFile(UBYTE *file_name,STORAGE_FILE_SYSTEM_TYPE storage_type);
static STATUS CopyDBFile(UBYTE * src_db_name, UBYTE * dst_db_name,STORAGE_FILE_SYSTEM_TYPE src_storage_type, STORAGE_FILE_SYSTEM_TYPE dst_storage_type);
static STATUS CreateStoragePath(UBYTE *file_name,STORAGE_FILE_SYSTEM_TYPE storage_type);
static STATUS CaServiceBootupWaitTimedOut(_in_ TIMEUTIL_TIMER *timer);
static void SetCaServiceBootupWaitTimer(_in_ ULONG delay);
static STATUS CaServiceBitmapUpdateTimedOut(_in_ TIMEUTIL_TIMER *timer);
static void SetCaServiceBitmapUpdateTimer(_in_ ULONG delay);
static void NotifyCaServiceMapperStatus(CA_SERVICE_MAPPER_STATUS status);
static STATUS CreateDBFromCompressedFile( UBYTE* file_name, STORAGE_FILE_SYSTEM_TYPE source_file_type);
static STATUS CreatePersistedFileName(UBYTE * string, UBYTE * persist_filename);
static STATUS GetVersionString(UBYTE * string, UBYTE *ver_string, ULONG *ver_no,BOOLEAN data_type);
static STATUS getServieBitmapSlotData(UBYTE start_index, UBYTE end_index, USHORT data_length, UBYTE *ca_service_bitmap);
static STATUS GetCAServiceIDSCountForChannel(LOCATOR *srv_locator, USHORT *count_ca_service_ids);

/**** Function Definitions ****/
void ENGAPICaServiceMappingRegisterCaServiceMapperStatusHandler(CaServiceMapperStatusHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPICaServiceMappingRegisterServiceSubscriptionMonitorHandler"));
    EPGE_DBG(("ENGAPICaServiceMappingRegisterServiceSubscriptionMonitorHandler: Input - handler address = 0x%x", handler));
    NotifyCaServiceMapperStatusHandler = handler;
    EPGE_EXIT_DBG(("ENGAPICaServiceMappingRegisterServiceSubscriptionMonitorHandler"));
}

CA_SERVICE_MAPPER_STATUS ENGAPICaServiceMappingGetCaServiceMapperStatus()
{
    return f_ca_mapper_status;
}

STATUS ENGAPICaServiceMappingGetServiceCAStatus(_in_ LOCATOR *service_locator,
                                            _out_ SERVICE_SUBSCRIPTION_STATUS *srv_status)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPICaServiceMappingGetServiceCAStatus"));
    status = CASERVICEMAPPING_GetServiceCAStatus(service_locator, srv_status);
    EPGE_EXIT_DBG(("ENGAPICaServiceMappingGetServiceCAStatus"));

    return status;
}

STATUS CASERVICEMAPPING_Init(void)
{   
    STATUS status = ERROR;
    UBYTE persisted_db[CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH] = {0};

    EPGE_DBG(("CASERVICEMAPPING_Init: is called "));

    if(ERROR == CLIENT_GetCEMSNITLinkage(&f_cems_nit_linkage))
    {
        f_cems_nit_linkage = CEMS_NIT_LINKAGE;
    }
    status = GetPersistedDBFile(persisted_db);
    if(status == OK)
    {
            status = CreateDBFromCompressedFile(persisted_db,STORAGE_FILE_SYSTEM_FFS);
    }
  
    status = StartCaServiceDataAcquisition();
    SetCaServiceBootupWaitTimer(CA_SERVICE_MAPPER_BOOTUP_DOWNLOAD_TIMEOUT);
    EPGE_DBG(("CASERVICEMAPPING_Init ... Done status = [%d] persisted_file_name is %s ",status,persisted_db));
    return status;
}

void CASERVICEMAPPING_HandleAllSDTAquistion(void)
{
    EPGE_DBG(("CASERVICEMAPPING_HandleAllSDTAquistion f_is_service_bitmap_prepared is %d",f_is_service_bitmap_prepared));

    if (f_is_service_bitmap_prepared == FALSE)
     {
       CASERVICEMAPPING_PrepareCAServiceBitmap();
     }

}

void CASERVICEMAPPING_HandleNewNIT(void)
{
    STATUS       status                                         = OK;
    UBYTE         buffer[CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH] = {0};
    USHORT      length                                         = CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH;
    LOCATOR     serv_locator                                   = {0};
    ULONG        nit_linkage_version = 0,persisted_file_version = 0;
    BOOLEAN     notify_epg = FALSE;
    UBYTE          temp_db_name[CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH] ={0};
    UBYTE persisted_db[CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH] = {0};

    status = ENGAPIDvbSimGetLinkageService(TABLE_TYPE_NIT,f_cems_nit_linkage,buffer,&length,&serv_locator);

    if(status == OK)
    {
        nit_linkage_version = APPBASE_ConvertStringToInt(buffer,0,length,16);
        EPGE_DBG(("CASERVICEMAPPING_HandleNewNIT nit_linkage_version is %d",nit_linkage_version));

        if (nit_linkage_version != 0)
        {
            if(f_ca_mapper_status == CA_SERVICE_MAPPER_STATUS_INVALID)
            {
                APIGetOSTime(&f_ca_service_mapping_info.bootup_download_time);
                status = GetPersistedDBFile(persisted_db);
                EPGE_DBG(("CASERVICEMAPPING_HandleNewNIT GetPersistedDBFile persisted_file_name is %s status is %d",persisted_db,status));

                if(status == OK)
                {
                    EPGE_DBG(("CASERVICEMAPPING_HandleNewNIT GetVersionString TRUE"));

                    status = GetVersionString((UBYTE *)persisted_db,(UBYTE *)&temp_db_name, (ULONG*)&persisted_file_version,TRUE);
                    EPGE_DBG(("persisted_file_version is %d",persisted_file_version));

                    if(nit_linkage_version == persisted_file_version)
                    {
                        notify_epg = TRUE;
                    }
                }
            }
        }
        else
        {
            CaserviceCloseDB();

            /* NIT linkage version is 0 , so need to delete DB file from memory and nofify epg */
            /* Delete compressed file from FFS */                
            status = GetPersistedDBFile(persisted_db);
            if(status == OK)
            {
                DeleteDBFile(persisted_db,STORAGE_FILE_SYSTEM_FFS);
            }
            /* Delete uncompressed file from RAM */
            DeleteDBFile((UBYTE*)CA_SERVICE_TABLES_DB_NAME,STORAGE_FILE_SYSTEM_RAM);

        if(f_ca_service_mapping_info.current_module.module_handle !=0)
           {
                DeleteDBFile(f_ca_service_mapping_info.current_module.module_name,STORAGE_FILE_SYSTEM_RAM);
                memset(&f_ca_service_mapping_info.current_module, 0, sizeof(CA_SERVICE_MAPPING_MODULE)); 
           }
            f_decompress_db_available = FALSE;
            notify_epg = TRUE;
        }
    }

    if(notify_epg == TRUE)
    {
        NotifyCaServiceMapperStatus(CA_SERVICE_MAPPER_STATUS_SUCCESS);
    }
}

LONG CASERVICEMAPPING_GetServiceCAStatusMask(_in_ LOCATOR *service_locator)
{
    STATUS                      status        = OK;
    SERVICE_SUBSCRIPTION_STATUS srv_status = SERVICE_SUBSCRIPTION_STATUS_UNKNOWN;
    SERVICE_SUBSCRIPTION_FLAG   srv_sbr_mask  = SERVICE_SUBSCRIPTION_FLAG_NOT_AVAILALBLE;

    EPGE_ENTRY_DBG(("CASERVICEMAPPING_GetServiceCAStatusMask"));

    status = CASERVICEMAPPING_GetServiceCAStatus(service_locator, &srv_status);
    if (status == OK)
    {
        if (srv_status == SERVICE_SUBSCRIPTION_STATUS_FREE)
        {
            srv_status = SERVICE_SUBSCRIPTION_STATUS_AUTHORIZED;
        }
        srv_sbr_mask = 1 << srv_status;
    }

    EPGE_EXIT_DBG(("CASERVICEMAPPING_GetServiceCAStatusMask"));

    return srv_sbr_mask;
}

BOOLEAN CASERVICEMAPPING_IsCAServiceIdAutorized(_in_ USHORT ca_service_id)
{
    STATUS status = OK;
    BOOLEAN authorized = FALSE;

    EPGE_ENTRY_DBG(("CASERVICEMAPPING_IsCAServiceIdAutorized"));

    if (f_is_service_bitmap_prepared == FALSE)
    {
        status = CASERVICEMAPPING_PrepareCAServiceBitmap();
    }

    if (OK == status)
    {
        if (GetCAServiceFromBitmap(ca_service_id) == 1)
        {
            authorized = TRUE;
        }
    }
    EPGE_DBG(("CASERVICEMAPPING_IsCAServiceIdAutorized authorized = [%d], ca_service_id = [%d]\n",
        authorized, ca_service_id));

    EPGE_EXIT_DBG(("CASERVICEMAPPING_IsCAServiceIdAutorized"));

    return authorized;
}

STATUS CASERVICEMAPPING_GetServiceCAStatus(_in_ LOCATOR *service_locator,
                                           _out_ SERVICE_SUBSCRIPTION_STATUS *srv_status)
{
    STATUS        status                = OK;
    USHORT        loop_indx             = 0;
    USHORT        count_ca_service_ids  = 0;
    ULONG         *ca_service_ids = NULL;
    ULONG         ca_service_ids_count_size = 0U;
    EPGE_ENTRY_DBG(("CASERVICEMAPPING_GetServiceCAStatus"));

    if (service_locator == NULL || srv_status == NULL)
        return ERROR;

    EPGE_DBG(("CASERVICEMAPPING_GetServiceCAStatus(): loc_type = %ld service_id =[%d]",
                service_locator->loc_type,
                service_locator->loc.srv_ref.service_id));
    do
    {
        if (f_is_service_bitmap_prepared == FALSE)
        {
            if(OK != (status = CASERVICEMAPPING_PrepareCAServiceBitmap()))
            {
                EPGE_FATAL_DBG(("CASERVICEMAPPING_PrepareCAServiceBitmap Failed"));
                break;
            }
        }

        if (OK != (status = CaserviceOpenDBView()))
        {
            EPGE_FATAL_DBG(("CaserviceOpenDBView Failed"));
            break;
        }

        if (OK!= GetCAServiceIDSCountForChannel(service_locator,&count_ca_service_ids))
        {
            EPGE_DBG(("GetCAServiceIDSCountForChannel Failed to get count for ca_service_ids"));
            count_ca_service_ids = MAX_CA_SERVICE_IDS_PER_SERVICE;
        }
        EPGE_DBG(("count_ca_service_ids is %d", count_ca_service_ids));

        ca_service_ids_count_size = count_ca_service_ids * sizeof(ULONG);
        ca_service_ids = (ULONG *)APIMalloc((size_t) ca_service_ids_count_size);
        if (ca_service_ids == NULL)
        {
            EPGE_DBG(("APIMalloc Failed for ca_service_ids"));
            status = ERROR;
        }
        else
        {
            memset(ca_service_ids, 0, (size_t)ca_service_ids_count_size);
            status = GetCAServiceValuesFromChannel(service_locator, ca_service_ids, &count_ca_service_ids);
            EPGE_DBG(("After calling GetCAServiceValuesFromChannel count_ca_service_ids=%d", count_ca_service_ids));
            if (status == OK)
            {
                if(count_ca_service_ids > 0)
                {
                    /* CASE: An free preview service is not associated with any valid CA Service ID,
                                so 'null' ca serivce id is associated to it */
                    if ((count_ca_service_ids == 1) && (ca_service_ids[0] == NULL_CA_SERIVCE_ID))
                    {
                        *srv_status = SERVICE_SUBSCRIPTION_STATUS_FREE;
                    }
                    else
                    {
                        /*Service is in DB with one or more CA service id's*/
                        for (loop_indx = 0; loop_indx < count_ca_service_ids ; loop_indx++)
                        {
                            if ( (ca_service_ids[loop_indx] != NULL_CA_SERIVCE_ID) &&
                                 (GetCAServiceFromBitmap(ca_service_ids[loop_indx]) == 1) )
                            {
                                *srv_status = SERVICE_SUBSCRIPTION_STATUS_AUTHORIZED;
                                break;
                            }
                        }
                        if (loop_indx >= count_ca_service_ids)
                        {
                            *srv_status = SERVICE_SUBSCRIPTION_STATUS_UNAUTHORIZED;
                            break;
                        }
                    }
                }
                else
                {
                    /* Error in fetching the CA service status */
                    *srv_status = SERVICE_SUBSCRIPTION_STATUS_UNKNOWN;
                    break;
                }
            }
            else
            {
                /* Error in fetching the CA service status */
                *srv_status = SERVICE_SUBSCRIPTION_STATUS_UNKNOWN;
                break;
            }
        }
    }while(FALSE);

    if (ca_service_ids != NULL)
    {
        APIFree(ca_service_ids);
        ca_service_ids = NULL;
    }
    EPGE_EXIT_DBG(("CASERVICEMAPPING_GetServiceCAStatus  *srv_status is %d \n", *srv_status));
    return status;
}

STATUS CASERVICEMAPPING_HandleUpdate(void)
{
    STATUS     status  = ERROR;
    ULONG      ticks    = 0;

    EPGE_ENTRY_DBG(("CASERVICEMAPPING_HandleUpdate"));

    EPGE_DBG(("CASERVICEMAPPING_HandleUpdate(): called f_is_service_bitmap_prepared %d",
        f_is_service_bitmap_prepared));

    if(f_is_service_bitmap_prepared == TRUE)
    {
        APIGetOSTime(&ticks);

        if((f_card_data_read_in_progress == FALSE) &&
            (ticks - f_ca_service_mapping_info.last_bitmap_update_time) > 
           (CA_SERVICE_MAPPER_BITMAP_UPDATE_TIMEOUT * 100))
        {
           status = CASERVICEMAPPING_PrepareCAServiceBitmap();
        }
        else
        {
            EPGE_DBG(("CASERVICEMAPPING_HandleUpdate(): handle after timeout f_card_data_read_in_progress=%d",
                f_card_data_read_in_progress));
            APIGetOSTime(&f_ca_service_mapping_info.last_bitmap_update_time);
            SetCaServiceBitmapUpdateTimer(CA_SERVICE_MAPPER_BITMAP_UPDATE_TIMEOUT);
        }
    }
    EPGE_EXIT_DBG(("CASERVICEMAPPING_HandleUpdate"));
    return status;
}

void CASERVICEMAPPING_HandleBitMapBlockVersionChange(UBYTE version_number)
{
    EPGE_ENTRY_DBG(("CASERVICEMAPPING_HandleBitMapBlockVersionChange"));
    EPGE_DBG(("CASERVICEMAPPING_HandleBitMapBlockVersionChange(): version_number = %d f_ca_bitmap_block_version =%d",
                version_number, f_ca_bitmap_block_version));

    if(version_number > f_ca_bitmap_block_version)
    {
        CASERVICEMAPPING_HandleUpdate();
        f_ca_bitmap_block_version = version_number;
    }

    EPGE_EXIT_DBG(("CASERVICEMAPPING_HandleBitMapBlockVersionChange"));
    return;
}


STATUS CASERVICEMAPPING_PrepareCAServiceBitmap(void)
{
    GCA_STATUS           ca_status                       = GCA_NOT_AVAILABLE;
    ULONG                    ca_service_id                 = 4096;
    USHORT                  length                             = 0;
    ULONG                    result                              = 0;
    STATUS                  status                              = OK;
    ULONG                   payload                            = 0;
    static USHORT        slot_id                              = 0;
    static USHORT        max_slots                         = 0;
    static USHORT        data_length                      = 0;
    static UBYTE           ca_service_bitmap[ARRAY_SIZE(MAX_CA_SERVICES)] = {0};
    ULONG start=0,end =0;
    UBYTE card_status = 0;

    EPGE_ENTRY_DBG(("CASERVICEMAPPING_PrepareCAServiceBitmap"));
    ENGAPIVideoguardGetCardStatus(&card_status);

    if(card_status == CA_CARD_READY)
    {
        EPGE_DBG(("CASERVICEMAPPING_PrepareCAServiceBitmap(): called f_card_data_read_in_progress %d",
            f_card_data_read_in_progress));

        if(f_card_data_read_in_progress == FALSE)
        {
            slot_id = 0;
            max_slots = 0;
            memset(ca_service_bitmap,0,sizeof(ca_service_bitmap));

            /*API to get the bit map information*/
            ca_status = APIGetServiceBitmapRecords(&max_slots,&length);
            EPGE_DBG(("CASERVICEMAPPING_PrepareCAServiceBitmap(): read status %d",
                ca_status));

            /*length of the SERVICE_BITMAP_BLOCK_RECORD excluding header*/
            data_length = length-SERVICE_BITMAP_BLOCK_RECORD_HEADER_SIZE;

            if (max_slots == 0)
            {
                max_slots = ca_service_id / (ULONG)MAX_SERVICE_PER_SLOT;
            }
        }

        if(f_is_service_bitmap_prepared == FALSE)
        {
            APIGetOSTime(&start);
            getServieBitmapSlotData(slot_id,max_slots,data_length,ca_service_bitmap);
            APIGetOSTime(&end);
            f_card_data_read_time =end - start;
        }
        else
        {
            getServieBitmapSlotData(slot_id,slot_id,data_length,ca_service_bitmap);
            slot_id++;

            if(slot_id < max_slots)
            {
                f_card_data_read_in_progress = TRUE;
                APISendSelfEvent(AP_EV_MISC_SUBSCRIPTION_SLOT_READ_EVENT, (void *)&payload, sizeof(payload));
            }
            else
            {
                f_card_data_read_in_progress = FALSE;
            }
        }

        if(f_card_data_read_in_progress == FALSE)
        {
            APIGetOSTime(&f_ca_service_mapping_info.last_bitmap_update_time);
            result =memcmp(ca_service_bitmap,f_ca_service_bitmap,sizeof(ca_service_bitmap));
            EPGE_DBG(("PrepareCAServiceBitmap before strcmp result is %d",result));

             if(result != 0)
             {
                  /*copy bit map data to f_ca_service_bitmap array*/
                  memcpy(f_ca_service_bitmap, ca_service_bitmap, sizeof(ca_service_bitmap));
                  EPGE_DBG(("notify epg f_is_service_bitmap_prepared is %d",f_is_service_bitmap_prepared));
                  /*Notify to EPG  only after first time creation of service bit map  if there are any changes*/
                  if(f_is_service_bitmap_prepared == TRUE)
                  {
                        NotifyCaServiceMapperStatus(CA_SERVICE_MAPPER_STATUS_SUCCESS);
                  }
             }
             f_is_service_bitmap_prepared = TRUE;
        }
    }
    else
    {
        f_card_data_read_in_progress = FALSE;
    }
    status = (ca_status == GCA_OK) ? OK : NOT_OK;
 
    EPGE_EXIT_DBG(("CASERVICEMAPPING_PrepareCAServiceBitmap"));
    return status;
}

static STATUS getServieBitmapSlotData(UBYTE start_index, UBYTE end_index, USHORT data_length, UBYTE *ca_service_bitmap)
{
    UBYTE       *base_id_desc       = NULL;
    ULONG       base_service_id     = 0;
    GCA_STATUS  ca_status           = GCA_NOT_AVAILABLE;
    ULONG       output_size         = 0;
    STATUS      status              = OK;
    UBYTE       service_bitmap_slot_data[MAX_SERVICE_BITMAP_BLOCK_RECORD_DATA] = {0};
    ULONG       ca_service_id       = 65535;

    do
    {
         /*API to read card data*/
         if ((ca_status = APICaGetAccountSlotDataByTag(CA_ACCOUNT_SLOT_SERVICE_BITMAP_BLOCK,
                        (TAG)start_index,service_bitmap_slot_data, &output_size)) == GCA_OK)
        {
            base_id_desc = (UBYTE *)service_bitmap_slot_data;

            base_service_id = ((base_id_desc[2] << 24)|(base_id_desc[3] << 16)
                         |(base_id_desc[4] << 8)|(base_id_desc[5]));

            EPGE_DBG(("PrepareCAServiceBitmap for index [%d] -> base_service_id=%d & sizeOfSlotData = %d \n",
                start_index, base_service_id, strlen((const char *)service_bitmap_slot_data)));

            /*copy bit map data to f_ca_service_bitmap array*/
            memcpy(ca_service_bitmap + (base_service_id/8), base_id_desc + SERVICE_BITMAP_BLOCK_RECORD_HEADER_SIZE, data_length);

            /*checking if ca_service_id is within the range of (base_service_id ,base_service_id+256 )*/
            if ((ca_service_id >= base_service_id)&&
                     (ca_service_id < (base_service_id + MAX_SERVICE_PER_SLOT)))
            {
                break;
            }

        }
        start_index++;
    }
    while (start_index < end_index);

    return status;
}

STATUS CASERVICEMAPPING_CopyCompressFileToFFS(void)
{
      STATUS                          status              = OK;
      UBYTE persisted_db[CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH] = {0};

     if(f_ca_service_mapping_info.current_module.module_handle !=0)
     {
         /* Delete current compressed file from FFS */   

         EPGE_DBG(("CASERVICEMAPPING_CopyCompressFileToFFS copy  db file into FFS"));
             status = CreatePersistedFileName(f_ca_service_mapping_info.current_module.module_name,persisted_db);
        if(status == OK)
        {
                status = CopyDBFile(f_ca_service_mapping_info.current_module.module_name,persisted_db,STORAGE_FILE_SYSTEM_RAM,STORAGE_FILE_SYSTEM_FFS);
            if(status == OK)
            {
                   /* Delete new compressed file from RAM */                
                      EPGE_DBG(("CASERVICEMAPPING_CopyCompressFileToFFS delete compressed file from RAM"));
                  DeleteDBFile(f_ca_service_mapping_info.current_module.module_name,STORAGE_FILE_SYSTEM_RAM);
                  memset(&f_ca_service_mapping_info.current_module, 0, sizeof(CA_SERVICE_MAPPING_MODULE)); 
            }
        }

     }

    EPGE_DBG(("CASERVICEMAPPING_CopyCompressFileToFFS  status is %d",status));
    return status;

}
STATUS  CASERVICEMAPPING_GetDiagnosticInfo(UBYTE *diaginfo_buffer, USHORT buffer_size)
{

    STATUS                          status              = OK;
    UBYTE                           buffer[CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH] = {0};
    USHORT                          length = CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH;
    LOCATOR                         serv_locator = {0};
    ULONG                           version = 0;
    UBYTE                           persisted_db[CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH] = {0};
    USHORT                          recover_items=0,recover_count=0;
    ULONG                           bootup_ticks = 0;
    USHORT                          pass_percentage = 0;

    APIGetOSTime(&bootup_ticks);

    snprintf( (char*)diaginfo_buffer, buffer_size,(char*)f_ca_service_mapping_diagnostics_info_start);

    status = ENGAPIDvbSimGetLinkageService(TABLE_TYPE_NIT,f_cems_nit_linkage,buffer,&length,&serv_locator);

    EPGE_DBG(("CASERVICEMAPPING_GetDiagnosticInfo buffer is %s length is %d status is %d",buffer,length,status));

    if(status == OK)
    {
        version = APPBASE_ConvertStringToInt(buffer,0,length,16);
        EPGE_DBG(("CASERVICEMAPPING_GetDiagnosticInfo  version is 0x%X",version));
        snprintf((char*)(diaginfo_buffer+strlen((char*)diaginfo_buffer)),buffer_size,"CEMS Linkage Version: 0x%X\n",version);
    }
    else
    {
        snprintf((char*)(diaginfo_buffer+strlen((char*)diaginfo_buffer)),buffer_size,"CEMS Linkage Version: NA\n");
    }
    status = GetPersistedDBFile(persisted_db);
    if(status == OK)
    {
        snprintf((char*)(diaginfo_buffer+strlen((char*)diaginfo_buffer)),buffer_size,"CEMS Filename: %s\n",persisted_db);
    }
    else if(f_ca_service_mapping_info.current_module.module_handle !=0)
    {
        snprintf((char*)(diaginfo_buffer+strlen((char*)diaginfo_buffer)),buffer_size,"CEMS Filename (RAM): %s\n",f_ca_service_mapping_info.current_module.module_name);
    }
    else
    {
        snprintf((char*)(diaginfo_buffer+strlen((char*)diaginfo_buffer)),buffer_size,"CEMS Filename: NA\n");
    }
    snprintf((char*)(diaginfo_buffer+strlen((char*)diaginfo_buffer)),buffer_size,"%ld-%ld-%lu\n",(f_ca_service_mapping_info.bootup_download_time*10),(f_card_data_read_time*10),bootup_ticks/(100*60));
    OWRPARSER_GetDiagnosticsData(diaginfo_buffer,buffer_size);
    SEDBM_GetSENVRAMRecoveryData(&recover_items, &recover_count);
    snprintf((char*)(diaginfo_buffer+strlen((char*)diaginfo_buffer)),buffer_size,"\n%d-%d\n",recover_items,recover_count);
	/* Display the poster download details only for projects who have defined CLIENT_GET_MIN_POSTER_DOWNLOAD_PERCENTAGE_OWR */
    if (CLIENT_GetMinPosterDownloadPercentageForOWR(&pass_percentage) == OK)
    {
            OWR_GetDiagnosticInfo(diaginfo_buffer,buffer_size);
        #ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
            VIDEOGUARD_UpdateDiagnosticInfo(diaginfo_buffer,buffer_size);
        #endif
    }
    snprintf( (char*)(diaginfo_buffer+strlen((char*)diaginfo_buffer)), buffer_size,(char*)f_ca_service_mapping_diagnostics_info_end);
    status = OK;
    EPGE_DBG(("CASERVICEMAPPING_GetDiagnosticInfo diaginfo_buffer is %s",diaginfo_buffer));
    return status;
 
}

/**** static Function Definitions ****/
static char GetCAServiceFromBitmap(USHORT index)
{
    return 1 & (f_ca_service_bitmap[index / 8] >> (index % 8));
}

#if (defined _DEBUG  || defined WIN32)
static const char* PrintDBErrorMsg(DBENGINE_API_DbContext *db_handle)
{
    char *errmsg;

    (void)DBENGINE_API_Errmsg(db_handle, &errmsg);

    return errmsg;
}
#endif

static STATUS CaserviceOpenDBView(void)
{
    STATUS return_status = ERROR;

    EPGE_DBG(("CaserviceOpenDBView f_decompress_db_available is %d", f_decompress_db_available));
    if (f_ca_service_sql_db_context != NULL)
        return OK;

    if (f_decompress_db_available == TRUE)
    {
        return_status = CaserviceOpenDB(&f_ca_service_sql_db_context);
    }

    if (OK == return_status)
    {
        return_status = CaservicePrepEventStmt(f_ca_service_sql_db_context,
            f_ca_service_prep_stmt_handle_list);
    }

    if (OK != return_status)
    {
        EPGE_DBG(("CaserviceOpenDBView -> Create CaserviceOpenDBView Failed"));
        f_ca_service_sql_db_context = NULL;
    }

    EPGE_EXIT_DBG(("CaserviceOpenDBView"));
    return (return_status);
}


static STATUS GetCAServiceValuesFromChannel(LOCATOR *srv_locator,
                                            ULONG *ca_service_id_array,
                                            USHORT *count_ca_service_ids)
{
    SYSTEM_STATUS           db_status       = DBENGINE_API_STATUS_ERROR;
    STATUS                                 status                             = ERROR;
    DBENGINE_API_Stmt*      pStmt           = NULL;
    USHORT                  caservice_index = 0;
    uint32_t                nCol            = 0U;
    BOOLEAN                 flag            = TRUE;
    int32_t                 loop_indx       = 0U;
    int32_t                 izVals[MAX_COLUMNS_PER_TABLE] = {0};
    DBENGINE_API_ColType    col_type        = 0;

    EPGE_ENTRY_DBG(("GetCAServiceValuesFromChannel"));

    pStmt = f_ca_service_prep_stmt_handle_list[CA_SERVICE_PREP_STMT_INDEX_GET_CA_SERVICE_IDS_VALUES];

    db_status = DBENGINE_API_BindInt(pStmt, 1, (USHORT)srv_locator->loc.srv_ref.service_id);

    /* Bind the service Id to the stmt */
    if (DBENGINE_API_STATUS_OK ==  db_status)
    {
        status = OK;
    }
    else
    {
        EPGE_DBG(("Binding integer %u at index %d failed. "
                   "status: 0x%08X\n err_msg:%s",
                   srv_locator->loc.srv_ref.service_id,
                   0,
                   db_status,
                   PrintDBErrorMsg(f_ca_service_sql_db_context)));
        status = ERROR;
    }

    if (OK == status)
    {
        (void)DBENGINE_API_CountColumns(pStmt, &nCol);
        while (flag)
        {
            /* Case: Check if the input array out-of-bounds */
            if(caservice_index >= *count_ca_service_ids)
            {
                db_status = DBENGINE_API_STATUS_DONE;
            }
            else 
            {
                db_status = DBENGINE_API_Step(pStmt);
            }

            if (db_status == DBENGINE_API_STATUS_ROW)
            {
                EPGE_DBG(("Step DBENGINE_API_STATUS_ROW "));
                (void)DBENGINE_API_ColumnType(pStmt, loop_indx, &col_type);
                EPGE_DBG(("Step DBENGINE_API_STATUS_ROW col_type is %d",col_type));

                switch (col_type)
                {
                    case DBENGINE_API_ColTypeInteger:
                    {
                        (void)DBENGINE_API_ColumnInt(pStmt, loop_indx, &izVals[loop_indx]);
                        EPGE_DBG(("Step DBENGINE_API_STATUS_ROW VALUE IS %d ", izVals[loop_indx]));
                        
                        *(ca_service_id_array + caservice_index) = (uint32_t)izVals[loop_indx];
                        caservice_index++;                            
                    }
                    break;
                    
                    case DBENGINE_API_ColTypeNull:
                    {
                        /* An service is not associated with any valid CA Service ID,
                        so 'null' is associated to it */
                        *(ca_service_id_array + caservice_index) = NULL_CA_SERIVCE_ID;
                        caservice_index++; 
                    }

                    default :
                    break;
                }

            }
            else if (db_status == DBENGINE_API_STATUS_DONE)
            {
                DBENGINE_API_Reset(pStmt); /*reset don't finalise*/
                status = OK;
                *count_ca_service_ids = caservice_index;
                EPGE_DBG(("Step DBENGINE_API_STATUS_DONE status2=%d", status));
                break;
            }
            else
            {
                EPGE_DBG(("Step failed 0x%08X", db_status));
                status = ERROR;
                (void)DBENGINE_API_Reset(pStmt); /*reset don't finalise -
                                                  retain the status & return*/
                break;
            }
        }

    }

    EPGE_EXIT_DBG(("GetCAServiceValuesFromChannel"));
    return status;
}


static STATUS GetCAServiceIDSCountForChannel(LOCATOR *srv_locator,
                                            USHORT *count_ca_service_ids)
{
    SYSTEM_STATUS           db_status       = DBENGINE_API_STATUS_ERROR;
    STATUS                                 status                             = ERROR;
    DBENGINE_API_Stmt*      pStmt           = NULL;
    uint32_t                nCol            = 0U;
    BOOLEAN                 flag            = TRUE;
    int32_t                 loop_indx       = 0U;
    int32_t                 izVals[MAX_COLUMNS_PER_TABLE] = {0};
    DBENGINE_API_ColType    col_type        = 0;

    EPGE_ENTRY_DBG(("GetCAServiceIDSCountForChannel"));

    pStmt = f_ca_service_prep_stmt_handle_list[CA_SERVICE_PREP_STMT_INDEX_GET_CA_SERVICE_IDS_COUNT];
    /* Bind the service Id to the stmt */
    db_status = DBENGINE_API_BindInt(pStmt, 1, (USHORT)srv_locator->loc.srv_ref.service_id);
    if (DBENGINE_API_STATUS_OK ==  db_status)
    {
        while (flag)
        {
            db_status = DBENGINE_API_Step(pStmt);

            if (db_status == DBENGINE_API_STATUS_ROW)
            {
                EPGE_DBG(("Step DBENGINE_API_STATUS_ROW "));
                (void)DBENGINE_API_ColumnType(pStmt, loop_indx, &col_type);
                EPGE_DBG(("Step DBENGINE_API_STATUS_ROW col_type is %d",col_type));

                switch (col_type)
                {
                    case DBENGINE_API_ColTypeInteger:
                    {
                        (void)DBENGINE_API_ColumnInt(pStmt, loop_indx, &izVals[loop_indx]);
                        EPGE_DBG(("Step DBENGINE_API_STATUS_ROW VALUE IS %d ", izVals[loop_indx]));

                        *count_ca_service_ids = (USHORT)izVals[loop_indx];
                    }
                    break;
                    default :
                        EPGE_DBG(("Unknown col_type "));
                    break;
                }

            }
            else if (db_status == DBENGINE_API_STATUS_DONE)
            {
                DBENGINE_API_Reset(pStmt); /*reset don't finalise*/
                status = OK;
                EPGE_DBG(("Step DBENGINE_API_STATUS_DONE status2=%d", status));
                break;
            }
            else
            {
                EPGE_DBG(("Step failed 0x%08X", db_status));
                (void)DBENGINE_API_Reset(pStmt); /*reset don't finalise -
                                                  retain the status & return*/
                break;
            }
        }
    }

    EPGE_EXIT_DBG(("GetCAServiceIDSCountForChannel status: %d",status));
    return status;
}


static STATUS CaserviceOpenDB(DBENGINE_API_DbContext ** sqlite_db_context)
{
    STATUS                                             return_status = OK;
    SYSTEM_STATUS                                db_status;
    UBYTE                                               db_file_name[CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH] = {0};
    BOOLEAN                                           flag = FALSE;

    EPGE_ENTRY_DBG(("CaserviceOpenDB"));

    /* Prepare the database file name */
#ifdef FEATURE_TMPFS_SUPPORT 
    sprintf ((char *)db_file_name, "%s%s%s", CA_SERVICE_DB_FILE_SYSTEM_IDENTIFIER,
        APPENG_MHC_DEFAULT_TMPFS_PATH, CA_SERVICE_TABLES_DB_NAME);
#else
 sprintf ((char *)db_file_name, "%s%s%s", APPENG_MHC_BFS_SCHEMA,
        APPENG_MHC_BFS_PARTITION, CA_SERVICE_TABLES_DB_NAME);
#endif

    EPGE_DBG(("Open DB  for filename: %s ",db_file_name));
    do
    {
        if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Open (
                                                            (const char*)db_file_name,
                                                            sqlite_db_context)))
        {
            EPGE_DBG(("Open DB failed for filename: %s, dbstatus :0x%X ,errormsg: 0x%X",
                            db_file_name, db_status,
                            PrintDBErrorMsg(*sqlite_db_context)));
            return_status = ERROR;
            break;
        }
        if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                                                            *sqlite_db_context,
                                                            (char*)"PRAGMA journal_mode=OFF;",
                                                            NULL,
                                                            NULL,
                                                            NULL)))
        {
            EPGE_DBG(("DBENGINE_API_Exec PRAGMA failed with db error: 0x%X"
                                "error message: %s", db_status,
                                PrintDBErrorMsg(*sqlite_db_context)));
            return_status = ERROR;
            break;
        }
        if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                                                            *sqlite_db_context,
                                                            (char*)"PRAGMA cache_size=100;",
                                                            NULL,
                                                            NULL,
                                                            NULL)))
        {
            EPGE_DBG(("PRAGMA cache_size set failed with db error: 0x%X"
                                "error message: %s", db_status,
                                PrintDBErrorMsg(*sqlite_db_context)));
            return_status = ERROR;
            break;
        }
        if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                                                            *sqlite_db_context,
                                                            (char*)"PRAGMA synchronous=OFF;",
                                                            NULL,
                                                            NULL,
                                                            NULL)))
        {
            EPGE_DBG(("PRAGMA synchronous=NORMAL set failed with db error: 0x%X"
                                "error message: %s", db_status,
                                PrintDBErrorMsg(*sqlite_db_context)));
            return_status = ERROR;
            break;
        }

        if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                                                            *sqlite_db_context,
                                                            "CREATE INDEX IDX_SI_SERVICE_ID ON service_info(SI_SERVICE_ID);",
                                                            NULL,
                                                            NULL,
                                                            NULL)))
        {
            EPGE_DBG(("CREATE INDEX IDX_SI_SERVICE_ID ON service_info(SI_SERVICE_ID) set failed with db error: 0x%X"
                            "error message: %s", db_status,
                            PrintDBErrorMsg(*sqlite_db_context)));
            return_status = ERROR;
            break;
        }

    } while(flag);

    EPGE_EXIT_DBG(("CaserviceOpenDB"));
    return (return_status);
}

static STATUS CaserviceCloseDB()
{
    STATUS                              return_status   = OK;
    SYSTEM_STATUS                 db_status         = DBENGINE_API_STATUS_ERROR;

    EPGE_ENTRY_DBG(("CaserviceCloseDB"));
    EPGE_DBG(("CaserviceCloseDB f_ca_service_sql_db_context=0x%x",f_ca_service_sql_db_context));

    if (f_ca_service_sql_db_context != NULL)
    {
        CaserviceFinaliseEventStmt(f_ca_service_sql_db_context, f_ca_service_prep_stmt_handle_list, MAX_CA_SERVICE_STMT_HANDLE_LIST);
        db_status = DBENGINE_API_Close(f_ca_service_sql_db_context);
        if (DBENGINE_API_STATUS_OK != db_status)
        {
            EPGE_DBG(("DBENGINE_API_Close() failed with error: 0x%X "
                            "for db handle: 0x%X",
                            db_status,
                                f_ca_service_sql_db_context));
            return_status = ERROR;
        }
        f_ca_service_sql_db_context = NULL;
    }
    EPGE_DBG(("CaserviceCloseDB return_status=%d",return_status));

    EPGE_EXIT_DBG(("CaserviceCloseDB"));
    return (return_status);
}

static STATUS CaservicePrepEventStmt(DBENGINE_API_DbContext *sqlite_db_context,
                                     DBENGINE_API_Stmt *prep_stmt_handle_list[])
{
    SYSTEM_STATUS                   db_status         = DBENGINE_API_STATUS_ERROR;
    STATUS                                return_status   = ERROR;
    BOOLEAN                              flag                  = FALSE;
    USHORT stmt_index = 0;

    EPGE_ENTRY_DBG(("CaservicePrepEventStmt"));
    do
    {
        for(;stmt_index < MAX_CA_SERVICE_STMT_HANDLE_LIST;stmt_index++)
        {
            db_status = DBENGINE_API_Prepare(
                            sqlite_db_context,
                            (char*)f_get_caservice_ids_queries[stmt_index],
                            -1,
                            &(prep_stmt_handle_list[stmt_index]),
                            NULL);

                if (DBENGINE_API_STATUS_OK != db_status)
                {
                    EPGE_DBG(("CaservicePrepEventStmt: prepare failed: [%d] err_msg:%s",
                                db_status,
                                PrintDBErrorMsg(sqlite_db_context)));
                    db_status = ERROR;
                    break;
                }
        }
        EPGE_DBG(("CaservicePrepEventStmt: prepare sucess: [%u]",(prep_stmt_handle_list[1])));

        return_status = OK;
    } while(flag);

    EPGE_EXIT_DBG(("CaservicePrepEventStmt"));
    return return_status;
}


static STATUS CaserviceFinaliseEventStmt(DBENGINE_API_DbContext * sqlite_db_context,
                                         DBENGINE_API_Stmt *prep_stmt_handle_list[],
                                         uint32_t num_of_prep_stmts)
{
    STATUS                           return_status = OK;
    SYSTEM_STATUS             db_status;
    uint32_t                          u32loop;

    EPGE_ENTRY_DBG(("CaserviceFinaliseEventStmt"));

    /* Finilase all prepare statements */
    for (u32loop = 0U; u32loop < num_of_prep_stmts; u32loop++)
    {
        if (NULL != prep_stmt_handle_list[u32loop])
        {
            db_status = DBENGINE_API_Finalize(prep_stmt_handle_list[u32loop]);

            if (DBENGINE_API_STATUS_OK != db_status)
            {
                EPGE_DBG(("DBENGINE_API_Finalize() failed for prep hndl: "
                                "0x%X index %d with error: 0x%X error message: %s",
                               prep_stmt_handle_list[u32loop],
                               u32loop,
                               db_status,
                               PrintDBErrorMsg(sqlite_db_context)));
                return_status = ERROR;
                break;
            }
        }
    }

    EPGE_EXIT_DBG(("CaserviceFinaliseEventStmt"));
    return return_status;
}

static void SetCaServiceBootupWaitTimer(_in_ ULONG delay)
{
    EPGE_ENTRY_DBG(("SetCaServiceBootupWaitTimer"));

    EPGE_DBG(("SetCaServiceBootupWaitTimer: call TIMEUTIL_SetTimer with delay %lu", delay));
    f_ca_service_bootup_wait_timer.delay = delay;
    f_ca_service_bootup_wait_timer.timer_proc =  CaServiceBootupWaitTimedOut;
    TIMEUTIL_SetTimer(&f_ca_service_bootup_wait_timer);

   EPGE_EXIT_DBG(("SetCaServiceBootupWaitTimer"));
 
}

static STATUS CaServiceBootupWaitTimedOut(_in_ TIMEUTIL_TIMER *timer)
{
    EPGE_DBG(("CaServiceBootupWaitTimedOut"));

    TIMEUTIL_ClearTimer(&f_ca_service_bootup_wait_timer);
    NotifyCaServiceMapperStatus(CA_SERVICE_MAPPER_STATUS_FAILURE);
    return OK;
}

static void SetCaServiceBitmapUpdateTimer(_in_ ULONG delay)
{
    EPGE_ENTRY_DBG(("SetCaServiceBitmapUpdateTimer"));

    EPGE_DBG(("SetCaServiceBitmapUpdateTimer: call TIMEUTIL_SetTimer with delay %lu", delay));
    TIMEUTIL_ClearTimer(&f_ca_service_bitmap_update_timer);
    f_ca_service_bitmap_update_timer.delay = delay;
    f_ca_service_bitmap_update_timer.timer_proc =  CaServiceBitmapUpdateTimedOut;
    TIMEUTIL_SetTimer(&f_ca_service_bitmap_update_timer);

   EPGE_EXIT_DBG(("SetCaServiceBitmapUpdateTimer"));
 
}

static STATUS CaServiceBitmapUpdateTimedOut(_in_ TIMEUTIL_TIMER *timer)
{
    EPGE_DBG(("CaServiceBitmapUpdateTimedOut"));

    TIMEUTIL_ClearTimer(&f_ca_service_bitmap_update_timer);
    if(f_card_data_read_in_progress == FALSE)
    {
        CASERVICEMAPPING_PrepareCAServiceBitmap();
    }
    return OK;
}

static STATUS StartCaServiceDataAcquisition(void)
{
    STATUS              status      = ERROR;    
    APPENG_MHC_APP_INFO mhc_info    = {0};

    status = CLIENT_GetCaServiceMappingMHCAppInfo(&mhc_info);

    if (status == OK)
    {
        mhc_info.listener = (APPENG_MHC_CLIENT_LISTENER)MHCClientEventHandler;
        status = MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CASERVICEMAP,&mhc_info);
        
        if (status == OK)
        {
            status = MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CASERVICEMAP);
        }
    }

    return status;
}

static void NotifyCaServiceMapperStatus(CA_SERVICE_MAPPER_STATUS status)
{
    ULONG ticks =0;
    
    if(f_ca_mapper_status == CA_SERVICE_MAPPER_STATUS_INVALID )
    {
      if( f_ca_service_mapping_info.bootup_download_time != 0)
      {
        APIGetOSTime(&ticks);
        f_ca_service_mapping_info.bootup_download_time = ticks - f_ca_service_mapping_info.bootup_download_time;
      }
      
    }
    
    if(f_ca_mapper_status != CA_SERVICE_MAPPER_STATUS_INVALID && status == CA_SERVICE_MAPPER_STATUS_SUCCESS)
    {
       status = CA_SERVICE_MAPPER_STATUS_UPDATE;
#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
        SDBM_API_UpdateSkipChannelsBySubscriptionStatus(SDBM_SKIP_CH_UPDATE_REASON_SUBSCRIPTION_DATA_CHANGE);
#endif
#ifdef FEATURE_ONEWAY_RECOMMENDATIONS
        EPGE_DBG(("NotifyCaServiceMapperStatus :: OWR_UPDATE_TYPE_SUBSCRIPTION_INFO"));
        OWR_HandleUpdate(OWR_UPDATE_TYPE_SUBSCRIPTION_INFO);
#endif
#ifdef FEATURE_CHANNEL_SEGMENTATION
    EPGE_DBG(("NotifyCaServiceMapperStatus :: CS_PROFILE_ATTRIBUTE_CASERVICE_ID"));
    CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_CASERVICE_ID);
#endif /*FEATURE_CHANNEL_SEGMENTATION*/
    }

    f_ca_mapper_status = status;

    TIMEUTIL_ClearTimer(&f_ca_service_bootup_wait_timer);
    EPGE_DBG(("NotifyCaServiceMapperStatus f_ca_mapper_status=%d status is %d",
        f_ca_mapper_status, status));

    if(NotifyCaServiceMapperStatusHandler != NULL)
    {
        NotifyCaServiceMapperStatusHandler(f_ca_mapper_status);

    }

}

static STATUS MHCClientEventHandler( _in_ ULONG  event, 
                                     _in_ void *payload)
{
    STATUS status = ERROR;

     EPGE_DBG(("MHCClientEventHandler called with event=%ld", event));
     switch(event) 
     {
         case AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED:
             status = HandleAcquisitionInit(event,payload);
             break;

         case AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED:
             status = HandleVersionChanged(event,payload);
             break;
    
         case AP_EV_MHC_CLIENT_MODULE_ACQUIRE:
             status = HandleMHCModuleAcquire(event,payload);
             break;      
     }
     
     return status;
}

static STATUS CreateDBFromCompressedFile( UBYTE* file_name, STORAGE_FILE_SYSTEM_TYPE source_file_type)
{
    STATUS                                             status = OK;
    STORAGE_FILE_SYSTEM_TYPE             dest_file_type =STORAGE_FILE_SYSTEM_RAM;
  
    EPGE_DBG(("CreateDBFromCompressedFile: source_file_type is %d",source_file_type));

    if(source_file_type != STORAGE_FILE_SYSTEM_RAM)
    {
        EPGE_DBG(("CreateDBFromCompressedFile: db_name is %s copying into tmpfs ",file_name)); 
        status = CopyDBFile(file_name,file_name,source_file_type,dest_file_type);
    }

    if(status == OK)
   {
       EPGE_DBG(("CreateDBFromCompressedFile: decompressing db into tmpfs/bfs"));
       status = DecompressDBFile(file_name,(UBYTE *)CA_SERVICE_TABLES_DB_NAME);
       if(status == OK)
       {
          f_decompress_db_available = TRUE;
       }
       if(source_file_type != STORAGE_FILE_SYSTEM_RAM)
       {
           DeleteDBFile(file_name,STORAGE_FILE_SYSTEM_RAM);  
       }

    }
    EPGE_DBG(("CreateDBFromCompressedFile: status is %d f_decompress_db_available is %d",status,f_decompress_db_available));
    return status;
}

static STATUS CopyDBFile(UBYTE * src_db_name, UBYTE * dst_db_name,STORAGE_FILE_SYSTEM_TYPE src_storage_type, STORAGE_FILE_SYSTEM_TYPE dst_storage_type)
{
     STATUS                                       status = ERROR;
     UBYTE                                         src_file_name[CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH] = {0};
     UBYTE                                         dst_file_name[CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH] = {0};
     ULONG                                        ca_objtag = 0;
     ULONG                                        file_size = 0;
     UBYTE                                        *file_data = NULL;
     FILE                                           * fp;

     status = CreateStoragePath(src_file_name, src_storage_type);
  
     if(status == OK)
     {
          strcat((char *)src_file_name, (char *)src_db_name);
          EPGE_DBG(("CopyDBFile  src path %s db_name is %s status is %d",src_file_name,src_db_name,status));
          status = APPBASE_OFSOpen(src_file_name,&ca_objtag,&file_size,(UBYTE*)"r");
          if (OK == status)
          {
              file_data = APIMalloc(file_size);
              if (file_data != NULL)
              {
                 status |= APPBASE_OFSRead(ca_objtag, file_data, &file_size);
                 EPGE_DBG(("CopyDBFile src : read",status));
              }
              else
              {
                 EPGE_DBG(("CopyDBFile src : Malloc Failed size[%u]",file_size));
                 status = ERROR;
              }
     
              status |= APPBASE_OFSClose(ca_objtag);
              EPGE_DBG(("CopyDBFile :src file  Closed status[%d] file_size is %d",status,file_size));
              if(status == OK && file_data != NULL)
              {  
                   if(dst_storage_type == STORAGE_FILE_SYSTEM_RAM)
                   {
                         strcpy((char*)dst_file_name,(char *)APPENG_MHC_DEFAULT_TMPFS_PATH);
                         strcat((char *)dst_file_name, (char *)dst_db_name);
                         EPGE_DBG(("CopyDBFile  dst ram path %s db_name is %s",dst_file_name,dst_db_name));                 
                          
                         fp = fopen((const char *)dst_file_name, "wb");
                         if(fp !=NULL)
                         {
                             if(fwrite(file_data, 1, file_size, fp) != file_size)
                             {
                             EPGE_DBG(("ERROR - Failed to write %i bytes to file", file_size));
                             }
                             else
                             {
                              EPGE_DBG(("successfully written %i bytes to file dst_file_name is %s", file_size,dst_file_name));
                             }
                         }
                         fclose(fp);
                         fp = NULL;                 
                         
                   }
                   else if(dst_storage_type == STORAGE_FILE_SYSTEM_FFS)
                  {
                        status = CreateStoragePath(dst_file_name, dst_storage_type);
                       
                        if(status == OK)
                       {
                           strcat((char *)dst_file_name, (char *)dst_db_name);
                           EPGE_DBG(("CopyDBFile  dst ffs path %s db_name is %s",dst_file_name,dst_db_name));                 
          
                           status   = APPBASE_OFSOpen(dst_file_name, &ca_objtag, &file_size, (UBYTE*)"w");
                           status |= APPBASE_OFSWrite(ca_objtag, file_data, file_size);
                           status |= APPBASE_OFSClose(ca_objtag);
                           EPGE_DBG(("CopyDBFile : dst Closed status[%d]",status));
                                    
                        }
                   }
                  else
                  {
                       EPGE_DBG(("CopyDBFile : invalid dst  strogae type[%d]",dst_storage_type));
                  }
                  APIFree((void *)file_data);
                  file_data = NULL;
                 }
          }
     }
     else
     {
          EPGE_DBG(("CopyDBFile : unknown src storage type [%d]",src_storage_type));
     }
    return status;
}

static STATUS GetPersistedDBFile( UBYTE * db_name)
{
    STATUS                  status = ERROR;
    FFS_ACTIVE_FILES_INFO   activeFilesInfo = {0,NULL};
    ULONG                   activeFilesNumber = 0,file_index = 0;
    UBYTE                   *currentFileName = NULL;

    EPGE_DBG(("GetPersistedDBFile "));

    status = APIFFS_GetNoOfActiveFileNames(NULL, &activeFilesNumber);
    if (status == OK && activeFilesNumber > 0)
    {
        /*got number of active files, now get the active files.*/
        activeFilesInfo.p_active_file_names = APIMalloc(activeFilesNumber * sizeof(FFS_ACTIVE_FILE_NAMES));
        if (activeFilesInfo.p_active_file_names == NULL)
        {
            status = ERROR;
            EPGE_DBG(("GetPersistedDBFile activeFilesInfo.p_active_file_names address APIMalloc failed."));
        }
        else
        {
            memset(activeFilesInfo.p_active_file_names, 0, activeFilesNumber * sizeof(FFS_ACTIVE_FILE_NAMES));
            activeFilesInfo.no_of_active_files = activeFilesNumber;
            status = APIFFS_GetAllActiveFileNames(NULL, &activeFilesInfo);
            if (status == OK)
            {                                    
                for (file_index=0; file_index < activeFilesInfo.no_of_active_files; file_index++)
                {
                    /*make a unique set of appstore directories*/
                    currentFileName = (UBYTE*)&(activeFilesInfo.p_active_file_names[file_index].file_name);
                    if (currentFileName == NULL)
                    {
                        EPGE_DBG(("GetPersistedDBFile got a NULL string from CORE at index [%d], skipping to next index",file_index));
                        continue;
                    }
                    if (strstr((const char*)currentFileName,CA_COMPRESSED_SERVICE_DB_PREFIX) != NULL)
                    {
                        strcpy((char*)db_name,(char*)currentFileName);
                        status = OK;
                        EPGE_DBG(("GetPersistedDBFile  db  name  %s  ",db_name));
                        break;
                    }
                }
                if (file_index >=activeFilesInfo.no_of_active_files)
                {
                    status = ERROR;
                    EPGE_DBG(("no persisted DB file present in FFS "));
                }
            }
            /*free names array here.*/
            APIFree(activeFilesInfo.p_active_file_names);
            activeFilesInfo.p_active_file_names = NULL;
        }
    }
    else
    {
        status = ERROR;
        EPGE_DBG(("no persisted DB file present in FFS "));
    }

    EPGE_DBG(("GetPersistedDBFile status is %d",status));
    return status; 
}

static STATUS HandleAcquisitionInit(ULONG  event, void *payload)
{   
    STATUS                                       status = ERROR;
    APPENG_MHC_SESSION_PAYLOAD *session_payload = (APPENG_MHC_SESSION_PAYLOAD*)payload;
    USHORT                                  total_module_info_count = 0;
    APPENG_MHC_MODULE_INFO     mhc_module_info = {0};
    ULONG                                   download_file_ver=0,persisted_file_version=0;
    UBYTE                                   dummy[CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH] ={0};
    UBYTE persisted_db[CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH] = {0};
    
    EPGE_DBG(("HandleAcquisitionInit, event = [0x%x]",event));

    if ((session_payload != NULL) && (session_payload->request_status == TRUE))
    {
        EPGE_DBG(("HandleAcquisitionInit : request_status [%d] client_id = [0x%x]",
                                session_payload->request_status,session_payload->client_id));
         /* Get the module info all the modules */
           status = MHCCLIENT_GetModuleInfo(APPENG_MHC_CLIENT_CASERVICEMAP, 0, 1,
                               &total_module_info_count, &mhc_module_info);
           if (status == OK)
           {
                       /* 
                 1.  Get version from the MHC file name
                 2. Get version from Persisted file name
                 3. acquire if different
                 */
                  status = GetVersionString((UBYTE *)&mhc_module_info.module_name,(UBYTE*)&dummy,(ULONG*)&download_file_ver, TRUE);
                    status = GetPersistedDBFile(persisted_db);
                    if(status == OK)
                    {
                      status = GetVersionString((UBYTE *)&persisted_db,(UBYTE*)&dummy, (ULONG*)&persisted_file_version,TRUE);
                    } 
                  EPGE_DBG(("AcquireCaServiceData download_file_ver =%d  persisted_file_version is %d status is %d\t",download_file_ver,persisted_file_version,status));

                   if (persisted_file_version != download_file_ver)
                   {
                        status = AcquireCaServiceData();  
                        EPGE_DBG(("HandleAcquisitionInit AcquireCaServiceData status is %d ",status));
                   }
                   else  if((f_ca_mapper_status == CA_SERVICE_MAPPER_STATUS_INVALID))
                   {
                          NotifyCaServiceMapperStatus(CA_SERVICE_MAPPER_STATUS_SUCCESS);
                   }
                         
          }
        
        
    }
    else
    {
         NotifyCaServiceMapperStatus(CA_SERVICE_MAPPER_STATUS_FAILURE);
         status = OK;
    }

    EPGE_DBG(("HandleAcquisitionInit, status = [%d]",status));
    EPGE_EXIT_DBG(("HandleAcquisitionInit"));

    return status;
}

static STATUS HandleVersionChanged(ULONG event, void *payload)
{
    STATUS status = ERROR;
    
    EPGE_ENTRY_DBG(("HandleVersionChanged"));

    status = AcquireCaServiceData();

    EPGE_EXIT_DBG(("HandleVersionChanged"));
    return status;
}
static STATUS CreateStoragePath(UBYTE *file_name,STORAGE_FILE_SYSTEM_TYPE storage_type)
{
    STATUS status = ERROR; 

   if (storage_type == STORAGE_FILE_SYSTEM_FFS)
    {
        strcpy((char*)file_name,(char*)CA_FFS_SCHEMA);
        status = OK;
    }
    else if (storage_type ==STORAGE_FILE_SYSTEM_RAM)
    {
#ifndef FEATURE_TMPFS_SUPPORT 
       strcpy((char*)file_name,(char *)APPENG_MHC_BFS_SCHEMA);
       strcat((char*)file_name,(char *)APPENG_MHC_BFS_PARTITION); 
#else
       strcpy((char*)file_name,(char *)APPENG_MHC_TMPFS_SCHEMA);
       strcat((char*)file_name,(char *)APPENG_MHC_DEFAULT_TMPFS_PATH);
#endif /* FEATURE_TMPFS_SUPPORT */
        status = OK; 
    }
    EPGE_DBG(("CreateStoragePath file_name is %s storage_type is %d status is %d",file_name,storage_type,status));
    return status;
}
static STATUS DeleteDBFile(UBYTE *file_name,STORAGE_FILE_SYSTEM_TYPE storage_type)
{
    STATUS status = ERROR; 
    UBYTE db_file[CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH] = {0};
    EPGE_DBG(("DeleteDBFile file_name is %s file_type is %d ",file_name,storage_type));

    status= CreateStoragePath(db_file,storage_type);
    if(status == OK)
   {
      strcat((char*)db_file,(char*)file_name);
      status = APPBASE_OFSDelete(db_file);
   }

   EPGE_DBG(("DeleteDBFile db_file is %s status is %d ",db_file,status));
   return status;
}

static STATUS DecompressDBFile(UBYTE *source, UBYTE *dest)
{
    STATUS status = ERROR; 
    SYSTEM_STATUS         decomp_status;

    UBYTE compressed_db[CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH] = {0};
    UBYTE uncompressed_db[CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH] = {0};

    EPGE_DBG(("DecompressDBFile ssource is %s dest is %s ",source,dest));

#ifndef FEATURE_TMPFS_SUPPORT
    strcpy((char*)compressed_db,(char *)APPENG_MHC_BFS_PARTITION); 
    strcpy((char*)uncompressed_db,(char *)APPENG_MHC_BFS_PARTITION); 
#else
    strcpy((char*)compressed_db,(char *)APPENG_MHC_DEFAULT_TMPFS_PATH);
    strcpy((char*)uncompressed_db,(char *)APPENG_MHC_DEFAULT_TMPFS_PATH); 
#endif /* FEATURE_TMPFS_SUPPORT */

    strcat((char *)compressed_db, (char *)source);
    strcat((char *)uncompressed_db, (char *)dest);
    EPGE_DBG(("DecompressDBFile compressed_db is %s uncompressed_db is %s ",compressed_db,uncompressed_db));

    if ((source != NULL) && (dest != NULL))
    {
        decomp_status = XZ_API_UncompressFile((uint8_t *)compressed_db,(uint8_t *)uncompressed_db);
        if(decomp_status == XZ_STATUS_OK)
        {
           status = OK;
           EPGE_DBG(("DecompressDBFile status is %d decomp_status 0x%X",status,decomp_status));
        }
    }

    EPGE_DBG(("DecompressDBFile status is %d",status));
    return status;
}

static STATUS HandleMHCModuleAcquire(ULONG event, void *payload)
{
    STATUS                                      status = ERROR;
    APPENG_MHC_MODULE_PAYLOAD *module_payload = (APPENG_MHC_MODULE_PAYLOAD*)payload;
    UBYTE persisted_db[CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH] = {0};
    NDS_TIME ncurrent_time = {0};

    EPGE_DBG(("HandleMHCModuleAcquire"));

    if (module_payload != NULL)
    {
        if (module_payload->handle == f_ca_service_mapping_info.current_module.module_handle)
        {
            if (module_payload->request_status == TRUE && module_payload->data != NULL)
            {
                 CaserviceCloseDB();

                  /* Delete current uncompressed file from RAM */
                  EPGE_DBG(("**********HandleMHCModuleAcquire  Delete current uncompressed file from RAM************"));
                  DeleteDBFile((UBYTE*)CA_SERVICE_TABLES_DB_NAME,STORAGE_FILE_SYSTEM_RAM);
                  f_decompress_db_available = FALSE;
                  EPGE_DBG(("HandleMHCModuleAcquire:decompressing new db into ram file_name is %s",
                     f_ca_service_mapping_info.current_module.module_name));
                   status = CreateDBFromCompressedFile(f_ca_service_mapping_info.current_module.module_name,STORAGE_FILE_SYSTEM_RAM);
                 status = GetPersistedDBFile(persisted_db);
                 if(status == OK)
                 {
                     EPGE_DBG(("**********HandleMHCModuleAcquire  Delete current compressed file from FFS************"));
                     DeleteDBFile(persisted_db,STORAGE_FILE_SYSTEM_FFS);
                     memset(persisted_db,0,CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH);
                 }
                /* Copy new compressed file to FFS */      
#ifndef ENGINE_ENABLE_PERSIST_FILE_IN_AV              
                  if(f_ca_mapper_status == CA_SERVICE_MAPPER_STATUS_INVALID)
#endif
                 {
                     CASERVICEMAPPING_CopyCompressFileToFFS();
                 }
                   MHCCLIENT_DeleteModule(APPENG_MHC_CLIENT_CASERVICEMAP,module_payload->handle);
                   NotifyCaServiceMapperStatus(CA_SERVICE_MAPPER_STATUS_SUCCESS);
            }        
            else
            {
                NotifyCaServiceMapperStatus(CA_SERVICE_MAPPER_STATUS_FAILURE);
                EPGE_DBG(("HandleMHCModuleAcquire Module Acquisition Failed for module name: %s",
                                f_ca_service_mapping_info.current_module.module_name));
                /* Re-try the CA service data acquasition */
                AcquireCaServiceData();
            }

        }

    }

    EPGE_EXIT_DBG(("HandleMHCModuleAcquire"));
    return status;
}

static STATUS CreatePersistedFileName(UBYTE * string, UBYTE * persist_filename)
{
     STATUS                                 status = ERROR;
     UBYTE                                   version[CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH] ={0};
     ULONG                                  dummy;

     status = GetVersionString(string,(UBYTE *)&version,(ULONG*)&dummy, FALSE);
     if(status == OK)
     {
         EPGE_DBG(("CreatePersistedFileName version is %s",version));
         strcpy((char*)persist_filename,(char*)CA_COMPRESSED_SERVICE_DB_PREFIX);
         strcat ((char*)persist_filename,(char*)version);
         EPGE_DBG(("persist_filename is %s",persist_filename));
     }

     EPGE_DBG(("CreatePersistedFileName status =%d \t",status));
     return status;
}

static STATUS GetVersionString(UBYTE * string, UBYTE *ver_string, ULONG *ver_no,BOOLEAN data_type)
{
    STATUS                                     status                          = ERROR;
    UBYTE                                       version_pattern[]        = "_v";  
    UBYTE                                       pattern[]                     = ".";  
    UBYTE                                       *start                          = NULL;
    UBYTE                                        string_len                  = 0, len=0, pat_len =0;
    UBYTE                                         *end                          = NULL;
    UBYTE                                        version_string[CA_SERVICE_MAPPING_MAX_FILENAME_LENGTH] = {0};

   EPGE_DBG(("GetVersionString input string is %s data_type is %d ",string,data_type));
   start = (UBYTE*)strstr((const char *)string, (const char *)version_pattern); 
  
     while(start !=NULL)
    { 
          EPGE_DBG(("String found string is %s",start)); 
          string_len = strlen((const char *)string);
          pat_len =  strlen((const char *)version_pattern);
          len = strlen((const char *)start);
          end = malloc(len);
          memcpy(end,(start+pat_len),(len-pat_len));
          end[len-pat_len] = '\0';  
          start=start+pat_len;
          start = (UBYTE*)strstr((const char *)start, (const char *)version_pattern); 
      
     }

    if(end!= NULL)
    {
          if(data_type == TRUE)
         {
               start = (UBYTE*)strstr((const char *)end, (const char *)pattern);
               len = strlen((const char *)end);    
               string_len = strlen((const char *)start);
               memcpy(version_string, end, len - string_len);       
               len = strlen((const char*)version_string); 
               *ver_no = APPBASE_ConvertStringToInt(version_string,0,len,10);
               EPGE_DBG(("GetVersion version is %d",*ver_no));
               status = OK;
          }
         else
         {   
             len = strlen((const char*)end); 
             memcpy(ver_string, end, len);       
             ver_string[len] = '\0';  
             EPGE_DBG(("GetVersionString ver_string is %s",ver_string));
             status = OK;                    
         }

         free(end);
         end = NULL;
             
   }

  EPGE_DBG(("GetVersionString status =%d \t",status));
  return status;
}

static STATUS AcquireCaServiceData(void)
{
    STATUS                                   status = ERROR;
    USHORT                                  total_module_info_count = 0;
    APPENG_MHC_MODULE_INFO     mhc_module_info = {0};

    EPGE_ENTRY_DBG(("AcquireCaServiceData"));

    /* Get the module info all the modules */
    status = MHCCLIENT_GetModuleInfo(APPENG_MHC_CLIENT_CASERVICEMAP, 0, 1,
                        &total_module_info_count, &mhc_module_info);
    if (status == OK)
    {
          EPGE_DBG(("AcquireCaServiceData module_name =%s\t",mhc_module_info.module_name));
         
          strcpy((char*)f_ca_service_mapping_info.current_module.module_name,(char*)mhc_module_info.module_name);
          EPGE_DBG(("AcquireCaServiceData module_name =%s\tsize=%d\tversion=%d",
            mhc_module_info.module_name,mhc_module_info.size,mhc_module_info.version));
          status = MHCCLIENT_AcquireModule(APPENG_MHC_CLIENT_CASERVICEMAP,
                                               f_ca_service_mapping_info.current_module.module_name,
                                               &f_ca_service_mapping_info.current_module.module_handle);
          
   }
 
  
    EPGE_EXIT_DBG(("AcquireCaServiceData status is %d",status));
    return status;
}


