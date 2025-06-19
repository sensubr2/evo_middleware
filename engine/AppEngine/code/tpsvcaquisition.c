/******************************************************************************
*           Copyright (c) 2013       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  EPG Engine Storage module                           *
*  File Name           :  tpsvcacquisition.c                                  *
*  Author              :  Roshini Hegde                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Deals with Downloading file from DSMCC & parsing the*
*                         file                                                *
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#ifdef FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION

#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "type.h"
#include "device.h"

#include "xtv1_037.h"


#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apiinit.h"
#include "api_eve.h"
#include "apiofs.h"
#include "apidld.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apimodem.h"
#include "locator.h"
#include "apicontext.h"

/*Nvram Headers*/
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appevent.h"
#include "appbase.h"
#include "dvbsim.h"
#include "transportstream.h"
#include "istorage.h"
#include "favourites.h"
#include "blocked.h"
#include "onsim.h"
#include "networksearch.h"
#include "autofav.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"
#include "storage.h"
#include "tpsvcaquisition.h"
#include "biss.h"
#include "onstore.h"
#include "streamstate.h"
#include "sdbmadapter.h"
#include "sdbm.h"


/*For Logger*/
#include "appenglog.h"

/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_TPSVCACQ_DBG(params)
#else
    #define EPGE_DBG(params)
#endif


#define VERSION_FILE        "FileVersion.txt"
#define SERVICE_LIST_FILE   "ChannelList.csv"

#define FILE_SCHEMA_VERSION             "SchVer"
#define FILE_VERSION                    "FileVer"

#define MAX_FILE_OBJECT_URL_LEN (31)
#define INVALID_FILE_VERSION (0)
#define MAX_DSMCC_SVC_LIST_LINE_LENGTH (255)
#define FILE_VERSION_DELIMITER    ':'
#define SERVICE_LIST_CSV_DELIMITER ','
#define SCHEMA_VERSION_SUPPORTED "1"
#define MAX_SVC_LIST_TUNING_PARAMS_FEC_PARAMS   (13)
#define MAX_SVC_LIST_TUNING_PARAMS_HEADER_PARAMS   (9)
#define MAX_SVC_LIST_SERVICE_DATA_HEADER_PARAMS   (9)
#define OTHER_NETWORK_TSID_SAFE_BUFFER_SIZE        (50)

#define MOVE_TO_NEXT_DATA(data,str,offset)                 \
        memset((void*)str,0,MAX_DSMCC_SVC_LIST_LINE_LENGTH);   \
        data += offset+1;

typedef struct _FILE_ACQ_INFO
{
    OBJ_TAG version_file_tag;
    OBJ_TAG servlist_file_tag;
    UBYTE is_version_file_acq;
    UBYTE is_servlist_acq;
    BOOLEAN is_servlist_acqstn_in_progress;
    UBYTE servicelist_url[MAX_FILE_OBJECT_URL_LEN];
    TIMEUTIL_TIMER dsmcc_servlist_acq_timer;
}FILE_ACQ_INFO;

typedef struct _VERSION_FILE_INFO
{
    ULONG schema_version;
    ULONG file_version;
}VERSION_FILE_INFO;

typedef enum _STRING_DATA_TYPE
{
    MODULATION,
    FEC_INNER,
    SAT_EAST_WEST_POSITION,
    SAT_ROLL_OF_FACTOR,
    SAT_POLARIZATION,
    SERV_TYPE,
    FREE_CA_MODE,
    MOD_SYSTEM
} STRING_DATA_TYPE;

static FILE_ACQ_INFO f_file_info = {0};
static USHORT f_last_generated_tsid = OTHER_NETWORKS_DEFAULT_TSID;

extern void OFSFunction_Callback(ULONG event, void *payload, UBYTE payload_size);

static ULONG ConvertStringToInt(UBYTE *aData);

/*Data Parsing & population Functions*/
static STATUS ParseFileVersion(_in_ UBYTE *line_data, _out_ ULONG *file_version);
static STATUS ParseSchemaVersion(_in_ UBYTE *line_data, _out_ ULONG *file_version);
static STATUS ParseVersionFile(_in_ UBYTE *data, _in_ ULONG data_size, _out_ VERSION_FILE_INFO *version_info);
static STATUS ParseServiceListTuningParams(_in_ UBYTE *data, _in_ ULONG data_size, _in_ UBYTE* line_data, _in_out_ ULONG *bytes_read,_in_out_ SCAN_INFO *scan_info);
static STATUS ParseServiceListServiceData(_in_ UBYTE *data, _in_ ULONG data_size, _in_ UBYTE* line_data, _in_out_ ULONG *bytes_read,
        _in_out_ SCAN_INFO *scan_info, _in_out_ NVRAM_BISS_CONFIG *nvram_biss_config);
static STATUS ParseServiceListFile(_in_ UBYTE* data, _in_ ULONG data_size, _in_out_ NVRAM_BISS_CONFIG *nvram_biss_config);
static STATUS ParseServListFileAndCommit(_in_ UBYTE *data, _in_ ULONG size, _in_ VERSION_FILE_INFO *version_info);
static STATUS PopulateTuningParams(_in_ UBYTE *line_data, _in_out_ SCAN_INFO *scan_info);
static void PopulateServiceData(_in_ UBYTE *line_data, _in_out_ SCAN_INFO *scan_info, _in_out_ NVRAM_BISS_CONFIG *nvram_biss_config);
static USHORT GenerateTSID(_in_ DELIVERY_DESC *desc);

/*Persisting Functions */
static STATUS PersistBissConfig(_in_out_ NVRAM_BISS_CONFIG *nvram_biss_config, _in_ UBYTE *biss_word, _in_ SCAN_INFO *scan_info, _in_ USHORT ch_count);
static void CopyBissDataToNVRAM(_in_out_ NVRAM_BISS_CONFIG *nvram_biss_config, _in_ SERVICE_REF *serv_ref, _in_ UBYTE *biss_word);
static void PersistVersionInfoInFFS(_in_ VERSION_FILE_INFO *version_info);

/*Util Functions*/
static USHORT GetStringIntValue(_in_ UBYTE *data, _in_ STRING_DATA_TYPE type);
static BOOLEAN CheckIfServiceDataStarted(_in_ UBYTE *data);
static STATUS ValidateSvcListHeaderWithSchema(_in_ UBYTE *data, _in_ char **schema_params,
                _in_ UBYTE max_params);
static BOOLEAN IsFileVersionSame(_in_ UBYTE file_version);

/* Service list notification function*/
static void CheckForServListInFFSAndNotifyApp(void);

/*Timer related functions*/
static void StartServListAcqstnTimer(void);
static void StopServListAcqstnTimer(void);
static void DSMCCServListAcqProc(void);
static void HandleTPSvcAcqLiveTransition(void);

/*OFS handler Function*/
static STATUS ProcessObjectAcquiredEvent(_in_ void *payload);
static STATUS ProcessObjectNotAcquiredEvent(_in_ void *payload);
static STATUS OpenObjectFile(_in_ UBYTE *startup_url ,_in_ void *filename,_out_ OBJ_TAG *tag, _out_ UBYTE *file_url);

#ifdef TPSVC_ENABLE_PARSED_DBG
/*Debug Function*/
static void PrintServiceListFileDump(SCAN_INFO *scan_info);
#endif

/****************** APIs Exposed to Other Componenet START **********************/
STATUS ENGAPITPSvcAcqSetParams(_in_ BOOLEAN enable,_in_ DELIVERY_DESC *delivery_desc)
{
    DELIVERY_INFO_PARAM deliv_info_param = {0};
    DELIVERY_INFO delivery_info = {0};
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPITPSvcAcqSetParams"));
    EPGE_DBG(("ENGAPITPSvcAcqSetParams: Enable status is %d", enable));

    if(FALSE == enable)
    {
        f_file_info.is_servlist_acqstn_in_progress = FALSE;
        StopServListAcqstnTimer();
        status = OK;
    }
    else if(delivery_desc != NULL)
    {
        memcpy((void*)&(delivery_info.delivery_desc), (void *)delivery_desc, sizeof(DELIVERY_DESC));
        delivery_info.ts_id = DEFAULT_NIT_OTHER_TS_ID;
        delivery_info.network_id = CLIENT_NIT_OTHER_NETWORK_ID;
        deliv_info_param.delivery_info = &delivery_info;
        deliv_info_param.delivery_info_count = 1;
        /*Register For Nit Others*/
        ENGAPIOnSimRegisterOtherNetworkNIT(&deliv_info_param);

        /*Start the timer for ServiceList Acquisition & enable the flag*/
        StartServListAcqstnTimer();
        f_file_info.is_servlist_acqstn_in_progress = TRUE;
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPITPSvcAcqSetParams : Delivery Descriptor passed is NULL"));
    }

    EPGE_DBG(("ENGAPITPSvcAcqSetParams returns status %d ",status));
    EPGE_EXIT_DBG(("ENGAPITPSvcAcqSetParams"));

    return status;
}

STATUS ENGAPITPSvcAcqHandleSvcListDldTrigger(_in_ UBYTE *startup_url)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPITpSvcAcqHandleSvcListDldTrigger"));

    status = OpenObjectFile(startup_url,(void*)VERSION_FILE,&f_file_info.version_file_tag,NULL);
    if(status == OK)
    {
        memset(f_file_info.servicelist_url,0,MAX_FILE_OBJECT_URL_LEN);
        /*Cache the servicelist file URL*/
        status = OpenObjectFile(startup_url,(void*)SERVICE_LIST_FILE,&f_file_info.servlist_file_tag,f_file_info.servicelist_url);
    }

    EPGE_EXIT_DBG(("ENGAPITpSvcAcqHandleSvcListDldTrigger"));
    return status;
}

BOOLEAN TPSVCACQ_IsAcqInProgress(void)
{
    EPGE_DBG(("TPSVCACQ_IsAcqInProgress Returns %d", f_file_info.is_servlist_acqstn_in_progress));
    return f_file_info.is_servlist_acqstn_in_progress;
}

STATUS
    TPSVCACQ_OFSHandler(_in_ ULONG event, _in_ void *payload)
{
    STATUS status  = OK;

    EPGE_DBG(("TPSVCACQ_OFSHandler: Event to be handled is 0x%x", event));

    switch (event)
    {
     case EV_OFS_OBJECT_ACQUIRED:
         ProcessObjectAcquiredEvent(payload);
         break;

     case EV_OFS_OBJECT_NOT_ACQUIRED:
         ProcessObjectNotAcquiredEvent(payload);
         break;

    default:
        break;
    }

    EPGE_DBG(("TPSCVACQ_OFSHandler Status %d",status));
    return status;
}

void TPSVCACQ_HandleStreamTransition(_in_ STREAM_TYPE stream_type)
{
    EPGE_DBG(("TPSVCACQ_HandleStreamTransition: Stream Type Requested is %d", stream_type));

    switch(stream_type)
    {
    case STREAM_TYPE_LIVE:
        HandleTPSvcAcqLiveTransition();
        break;

    case STREAM_TYPE_REVIEWBUFFER:
    case STREAM_TYPE_PLAYBACK:                /*fall through loop*/
    case STREAM_TYPE_REVIEWBUFFER_PLAYBACK :  /*fall through loop*/
    case STREAM_TYPE_HTTP_PLAYBACK:           /*fall through loop*/
        StopServListAcqstnTimer();
        break;

    default:
        break;
    }
}

/*************** Static Functions **********************/
static STATUS ParseVersionFile(_in_ UBYTE *data, _in_ ULONG data_size, _in_out_ VERSION_FILE_INFO *version_info)
{
    STATUS status = ERROR;
    UBYTE line_data[MAX_DSMCC_SVC_LIST_LINE_LENGTH] = {0};
    ULONG bytes_read = 0;

    APPBASE_ReadLineFromRawData(data+bytes_read, MAX_DSMCC_SVC_LIST_LINE_LENGTH, data_size, &bytes_read, line_data);

    status = ParseSchemaVersion(line_data, &version_info->schema_version);

    if (OK == status)
    {
        APPBASE_ReadLineFromRawData(data+bytes_read, MAX_DSMCC_SVC_LIST_LINE_LENGTH, data_size, &bytes_read, line_data);
        status = ParseFileVersion(line_data, &version_info->file_version);
        if ((OK == status) && (version_info->file_version != INVALID_FILE_VERSION))
        {
            if (TRUE == IsFileVersionSame(version_info->file_version))
            {
                /*Reset the acq flag so that none of the "EV_OBJ_ACQUIRED" notifications get processed*/
                f_file_info.is_servlist_acq = FALSE;

                /*Cancel the acquisition of Service List file*/
                APIOfsObjectClose(f_file_info.servlist_file_tag);

                /*Since versions are same, notify APP with the service list update and clear the timer*/
                CheckForServListInFFSAndNotifyApp();
                StopServListAcqstnTimer();
            }
        }
    }
    APIOfsObjectClose(f_file_info.version_file_tag);

    EPGE_DBG(("ParseVersionFile: Schema Version is %d, File Version is %d",version_info->schema_version,version_info->file_version));
    return status;

}

static STATUS ParseSchemaVersion(_in_ UBYTE *line_data,_out_ ULONG *schema_version)
{
    STATUS status = ERROR;
    UBYTE dest[MAX_DSMCC_SVC_LIST_LINE_LENGTH] = {0};
    ULONG str_offset = 0;

    APPBASE_GetNextString(line_data, dest, FILE_VERSION_DELIMITER, &str_offset);

    if (!strncmp((const char*)dest, FILE_SCHEMA_VERSION, strlen(FILE_SCHEMA_VERSION)))
    {
        /*Read the Schema Version*/
        MOVE_TO_NEXT_DATA(line_data,dest,str_offset);

        APPBASE_GetNextString(line_data,(UBYTE*)dest, FILE_VERSION_DELIMITER, &str_offset);

        /*As of now we will support only Schema Version 1 */
        if (!strncmp((const char*)dest,SCHEMA_VERSION_SUPPORTED, strlen (SCHEMA_VERSION_SUPPORTED)))
        {
            *schema_version = ConvertStringToInt((UBYTE*)dest);
            status = OK;
        }
    }
    EPGE_DBG(("ParseSchemaVersion returns status %d",status));
    return status;
}

static STATUS ParseFileVersion(_in_ UBYTE *line_data, _out_ ULONG *file_version)
{
    STATUS status = ERROR;
    ULONG str_offset = 0;
    UBYTE dest[MAX_DSMCC_SVC_LIST_LINE_LENGTH] = {0};

    APPBASE_GetNextString(line_data, dest, FILE_VERSION_DELIMITER, &str_offset);

    if (!strncmp((const char*)dest, FILE_VERSION, strlen(FILE_VERSION)))
    {
        /*Read the File version*/
        line_data += str_offset+1;
        *file_version = ConvertStringToInt((UBYTE*)line_data);
        status = OK;
    }

    EPGE_DBG(("ParseFileVersion returns status %d",status));
    return status;
}


static BOOLEAN IsFileVersionSame(_in_ UBYTE file_version)
{
    BOOLEAN is_same = FALSE;
    ULONG file_id = 0;
    FFS_ERROR ffs_status = FFS_ERR_FILE_NOT_FOUND;
    VERSION_FILE_INFO version_file_info = {0};
    ULONG file_size = sizeof(VERSION_FILE_INFO);

    ffs_status = ENGAPIStorageGetFile((UBYTE*)VERSION_FILE, O_RDONLY,0,
        FALSE,&file_id);

    if (FFS_ERR_OK == ffs_status)
    {
        ffs_status = ENGAPIStorageReadFile(file_id,0,(UBYTE*)&version_file_info,&file_size);

        if ((FFS_ERR_OK == ffs_status) && (version_file_info.file_version == file_version))
        {
            is_same = TRUE;
        }
        ENGAPIStorageCloseFile(file_id);
     }

    EPGE_DBG(("IsFileVersionSame returns %d ", is_same));
    return is_same;
}

static void PersistVersionInfoInFFS(_in_ VERSION_FILE_INFO *version_info)
{
    ULONG file_id = 0;
    FFS_ERROR ffs_status = FFS_ERR_FILE_NOT_FOUND;

    ffs_status = ENGAPIStorageGetFile((UBYTE*)VERSION_FILE,O_RDONLY, 0, FALSE, &file_id);

    if (ffs_status == FFS_ERR_OK)
    {
        /*Close the file and get the file in Write Mode*/
        ENGAPIStorageCloseFile(file_id);
        ENGAPIStorageGetFile((UBYTE*)VERSION_FILE,O_WRONLY, 0, FALSE, &file_id);
    }
    else if (ffs_status == FFS_ERR_FILE_NOT_FOUND)
    {
         ffs_status = ENGAPIStorageGetFile((UBYTE*)VERSION_FILE, O_WRONLY, sizeof(VERSION_FILE_INFO), TRUE, &file_id);
    }

    if (ffs_status == FFS_ERR_OK)
    {
        ffs_status = ENGAPIStorageWriteFile(file_id,0,(UBYTE*)version_info, sizeof(VERSION_FILE_INFO));
    }
    EPGE_DBG(("PersistVersionInfoInFFS: Status %d",ffs_status));
}

static USHORT GetStringIntValue(_in_ UBYTE *data, _in_ STRING_DATA_TYPE type)
{
    USHORT value = 0;
    USHORT fec_inner_value = DVB_FEC_INNER_UNDEFINED;
    UBYTE roll_off_factor = 0;

    char *fec_string [MAX_SVC_LIST_TUNING_PARAMS_FEC_PARAMS] = {
                                                                "1/2",
                                                                "2/3",
                                                                "3/4",
                                                                "5/6",
                                                                "7/8",
                                                                "1/3",
                                                                "1/4",
                                                                "2/4",
                                                                "2/5",
                                                                "3/5",
                                                                "4/5",
                                                                "8/9",
                                                                "9/10"
                                                                };

    switch(type)
    {
        case MODULATION:
        {
            if(*data == 'Q' || *data == 'q')
            {
                value = QPSK;
            }
            else if (*data ==  '8')
            {
                value = MOD_8PSK;
            }
        }
        break;

        case FEC_INNER:
        {
            while(fec_inner_value!= MAX_SVC_LIST_TUNING_PARAMS_FEC_PARAMS)
            {
                if(!strcmp((const char*)data,(const char*)fec_string[fec_inner_value++]))
                {
                    value = fec_inner_value;
                    break;
                }
            }
        }
        break;

        case SAT_EAST_WEST_POSITION:
        {
            if (*data == 'E' || *data == 'e')
            {
                value = SAT_EAST_POSITION;
            }
            else if (*data == 'W' || *data == 'w')
            {
                value = SAT_WEST_POSITION;
            }
        }
        break;

        case SAT_ROLL_OF_FACTOR:
        {
            roll_off_factor = ConvertStringToInt(data);
            if (roll_off_factor == 35)
            {
                value = DVB_ROLL_OFF_0_35;
            }
            else if (roll_off_factor == 25)
            {
                value = DVB_ROLL_OFF_0_25;
            }
            else if (roll_off_factor == 20)
            {
                value = DVB_ROLL_OFF_0_20;
            }
        }
        break;

        case SAT_POLARIZATION:
        {
            if (*data == 'V' || *data == 'v')
            {
                value = DVB_POLARISATION_V;
            }
            else if (*data == 'H' || *data == 'h')
            {
                value = DVB_POLARISATION_H;
            }
        }
        break;

        case SERV_TYPE:
        {
            if (*data == 'T' || *data == 't')
            {
                value = SRVC_TYPE_DIGITAL_TV;
            }
            else if (*data == 'R' || *data == 'r')
            {
                value = SRVC_TYPE_DIGITAL_RADIO;
            }
        }
        break;

        case FREE_CA_MODE:
        {
            if (*data == 'F' || *data == 'f')
            {
                value = CA_TYPE_FTA;
            }
            else if (*data == 'B' || *data == 'b')
            {
                value = CA_TYPE_SCRAMBLED;
            }
        }
        break;

        case MOD_SYSTEM:
        {
            if (*data == '1')
            {
                value = DVB_SYSTEM_DVB_S;
            }
            else if (*data == '2')
            {
                value = DVB_SYSTEM_DVB_S2;
            }
        }
        break;

        default:
            break;
    }

    return value;
}


static ULONG ConvertStringToInt(_in_ UBYTE *aData)
{
    ULONG num = 0;
    UBYTE character = 0;

    for ( ;*aData != '\0'; )
    {
        character = *aData;
        if (!((character >= '0' && character <= '9') || character == '-' ))
        {
            aData++;
            continue;
        }
        if (character == '-')
        {
            aData++;
        }
        break;
    }

    if (*aData != '\0')
    {
        while ((*aData >= '0') && (*aData <= '9'))
        {
            num *= 10;
            num = (ULONG)(num + *aData - '0');
            aData++;
        }
    }

    EPGE_DBG(("ConvertStringToInt Returns Integer %ld", num));
    return (ULONG)(character == '-' ? -num: num);
}

static void CheckForServListInFFSAndNotifyApp(void)
{
    if (ONSIM_GetNumberOfStoredServices() == 0)
    {
        EPGE_DBG(("CheckForServListInFFSAndNotifyApp: Notifying TIMEOUT"));
        DVBSIM_NotifyServiceListUpdateOnONSUpdate(STATUS_TIME_OUT);
    }
    else
    {
        /* Register NIT-O with Core */
        ENGAPIOnSimChangeNetworkDomain(PRESENT_NETWORK_DOMAIN_FTA);
        EPGE_DBG(("CheckForServListInFFSAndNotifyApp: Notifying STATUS SUCCESS"));
        DVBSIM_NotifyServiceListUpdateOnONSUpdate(STATUS_SUCCESS);
    }

    /*Close the Object Files in OFS & Reset all the flags*/
    APIOfsObjectClose(f_file_info.version_file_tag);
    APIOfsObjectClose(f_file_info.servlist_file_tag);
    TPSVCACQ_InitGlobals();
}

static BOOLEAN CheckIfServiceDataStarted (_in_ UBYTE *data)
{
    BOOLEAN found = FALSE;
    UBYTE temp_str [MAX_DSMCC_SVC_LIST_LINE_LENGTH] = { 0 };
    ULONG offset = 0;

    if (OK == APPBASE_GetNextString(data, temp_str, SERVICE_LIST_CSV_DELIMITER, &offset))
    {
        if (!strncmp ((const char*)temp_str, "FREQ", strlen((const char*)temp_str)))
        {
            found = TRUE;
        }
    }

    EPGE_DBG(("CheckIfServiceDataStarted: Returns %d", found));
    return found;
}

static STATUS PopulateTuningParams(_in_ UBYTE *line_data, _out_ SCAN_INFO *scan_info)
{
    ULONG offset = 0;
    ULONG signal_freq = 0;
    ULONG lo1 = 0;
    ULONG lo2 = 0;
    int decimal = 0;
    int integer = 0;
    USHORT orbital_postn = 0;
    USHORT result = 0;
    USHORT mod_system = 0;
    USHORT scan_index = scan_info->desc_count;
    STATUS status = NOT_OK;
    SCAN_DELIVERY_LIST *scan_desc = NULL;
    NVRAM_NETWORK_INFO nv_network_info = {0};
    NVRAM_NETWORK_CONFIG nv_network_config = {0};
    NVRAM_LNB_CONFIG nv_lnb_config = {0};
    UBYTE *temp_line_data = line_data;
    UBYTE west_east_flag = 0;
    UBYTE nw_info_count = 0;
    UBYTE roll_off = 0;
    UBYTE temp_str[MAX_DSMCC_SVC_LIST_LINE_LENGTH] = {0};

    do
    {
        /* TUNING_PARAM_FREQUENCY */
        if (OK == APPBASE_GetNextString(temp_line_data, temp_str, SERVICE_LIST_CSV_DELIMITER, &offset))
        {
            /*We get Frequency in XX MHz in carousel but it is expected to be in the form of XXX KHz /10.
                Hence multiply it by 100 */
            signal_freq = ConvertStringToInt((UBYTE*)temp_str);
            scan_info->desc_list[scan_index].desc_info.desc.network.satellite.frequency
                = APPBASE_ConvertDecimalToBCD( signal_freq * 100);
        }
        else
        {
            /* Invalid parameter */
            break;
        }

        /* TUNING_PARAM_MODULATION */
        MOVE_TO_NEXT_DATA(temp_line_data,temp_str,offset);
        if (OK == APPBASE_GetNextString(temp_line_data, temp_str, SERVICE_LIST_CSV_DELIMITER, &offset))
        {
            scan_info->desc_list[scan_index].desc_info.desc.network.satellite.modulation
                = GetStringIntValue((UBYTE*)temp_str, MODULATION);
        }
        else
        {
            /* Default behavior is to keep QPSK */
            scan_info->desc_list[scan_index].desc_info.desc.network.satellite.modulation = QPSK;
        }

        /* TUNING_PARAM_FEC */
        MOVE_TO_NEXT_DATA(temp_line_data,temp_str,offset);
        if (OK == APPBASE_GetNextString(temp_line_data, temp_str, SERVICE_LIST_CSV_DELIMITER, &offset))
        {
            scan_info->desc_list[scan_index].desc_info.desc.network.satellite.FEC_inner
                = GetStringIntValue((UBYTE*)temp_str, FEC_INNER);
        }
        else
        {
            /* Invalid parameter */
            break;
        }

        /* TUNING_PARAM_EAST_WEST_FLAG */
        MOVE_TO_NEXT_DATA(temp_line_data,temp_str,offset);
        if (OK == APPBASE_GetNextString(temp_line_data, temp_str, SERVICE_LIST_CSV_DELIMITER, &offset))
        {
            scan_info->desc_list[scan_index].desc_info.desc.network.satellite.west_east_flag
                = GetStringIntValue((UBYTE*)temp_str, SAT_EAST_WEST_POSITION);
        }
        else
        {
            /* Default behavior is to keep SAT_EAST_POSITION */
            scan_info->desc_list[scan_index].desc_info.desc.network.satellite.west_east_flag
                = SAT_EAST_POSITION;
        }

        /* TUNING_PARAM_ORBITAL_POSITION */
        MOVE_TO_NEXT_DATA(temp_line_data,temp_str,offset);
        if (OK == APPBASE_GetNextString(temp_line_data, temp_str, SERVICE_LIST_CSV_DELIMITER, &offset))
        {
            /*Orbital Position will be in the form of XX.X which should be converted to BCD*/
                sscanf((char*)temp_str,"%d.%1d",&integer,&decimal);
            result = (integer * 10) + decimal;
            scan_info->desc_list[scan_index].desc_info.desc.network.satellite.orbital_position = APPBASE_ConvertDecimalToBCD(result);
        }
        else
        {
            /* Invalid parameter */
            break;
        }


        /* TUNING_PARAM_POLARIZATION */
        MOVE_TO_NEXT_DATA(temp_line_data,temp_str,offset);
        if (OK == APPBASE_GetNextString(temp_line_data, temp_str, SERVICE_LIST_CSV_DELIMITER, &offset))
        {
            scan_info->desc_list[scan_index].desc_info.desc.network.satellite.polarisation
                = GetStringIntValue((UBYTE*)temp_str, SAT_POLARIZATION);
        }
        else
        {
            /* Invalid parameter */
            break;
        }

        /* TUNING_PARAM_ROLL_OF_FACTOR */
        MOVE_TO_NEXT_DATA(temp_line_data,temp_str,offset);
        if (OK == APPBASE_GetNextString(temp_line_data, temp_str, SERVICE_LIST_CSV_DELIMITER, &offset))
        {
            roll_off = GetStringIntValue((UBYTE*)temp_str,SAT_ROLL_OF_FACTOR);
            scan_info->desc_list[scan_index].desc_info.desc.network.satellite.modulation &= 0x7;
            scan_info->desc_list[scan_index].desc_info.desc.network.satellite.modulation |= ((roll_off & 0x3) << 3);
        }
        else
        {
            /* Invalid parameter */
            break;
        }

        /* TUNING_PARAM_SYMBOL_RATE */
        MOVE_TO_NEXT_DATA(temp_line_data,temp_str,offset);
        if (OK == APPBASE_GetNextString(temp_line_data, temp_str, SERVICE_LIST_CSV_DELIMITER, &offset))
        {
            /*Symbol Rate will be XXXX. We are multiplying it by 10 to get it in the form
                of Symbol rate per 10msec */
            scan_info->desc_list[scan_index].desc_info.desc.network.satellite.symbol_rate
                = APPBASE_ConvertDecimalToBCD((ConvertStringToInt((UBYTE*)temp_str) * 10));
        }
        else
        {
            /* Invalid parameter */
            break;
        }

        /* TUNING_PARAM_MODULATION_SYSTEM */
        MOVE_TO_NEXT_DATA(temp_line_data,temp_str,offset);
        if (OK == APPBASE_GetNextString(temp_line_data, temp_str, SERVICE_LIST_CSV_DELIMITER, &offset))
        {
            mod_system = GetStringIntValue((UBYTE*)temp_str, MOD_SYSTEM);
        }
        else
        {
            /* Default behavior is to keep DVB-S */
            mod_system = DVB_SYSTEM_DVB_S;
        }

        scan_info->desc_list[scan_index].desc_info.desc.network.satellite.modulation &= 0x1B;
        scan_info->desc_list[scan_index].desc_info.desc.network.satellite.modulation |= ((mod_system & 0x1) << 2);

        scan_desc = &scan_info->desc_list[scan_index];


        orbital_postn = scan_desc->desc_info.desc.network.satellite.orbital_position;
        west_east_flag = scan_desc->desc_info.desc.network.satellite.west_east_flag;

        for (nw_info_count = 0; nw_info_count < EPGE_NV_MAX_NETWORK_INFO; nw_info_count++)
        {
            STORAGE_API_GetNetworkInfo(&nv_network_info, nw_info_count);
            STORAGE_API_GetNetworkConfig(&nv_network_config, nv_network_info.index);

            if ((orbital_postn == nv_network_config.tuning_data.network.satellite.orbital_position)
                    && (west_east_flag == nv_network_config.tuning_data.network.satellite.west_east_flag))
            {
                STORAGE_API_GetLNBConfig(&nv_lnb_config, nv_network_info.index);
              /*Frequencies are of the form XX MHz and COre is expecting the freq in KHz*/
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
                    lo1 = nv_lnb_config.lo1 * 1000;
                    lo2 = nv_lnb_config.lo2 * 1000;
#else
                    lo1 = nv_lnb_config.lnb.lo1 * 1000;
                    lo2 = nv_lnb_config.lnb.lo2 * 1000;
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */
                /*Check which LNB is used to tune to the signal frequency & extract the network id of the corresponding index*/
                if ((APICheckForValidIF(lo1,(signal_freq * 1000)) == OK)
                    || ((lo1 != lo2) && (APICheckForValidIF(lo2,(signal_freq * 1000)) == OK)))
                {
                    scan_desc->desc_info.satellite_id = nv_network_info.network_id;
                    scan_info->desc_count = ++scan_index;
                    break;
                }
            }
        }
        status = OK;
    }while (FALSE);

    return status;
}

/*Generate TS ID only for the first time for all the descriptors, otherwise generate TSID only
    for the newly added descriptors */
static USHORT GenerateTSID(_in_ DELIVERY_DESC *desc)
{
    DELIVERY_DESC   delivery_desc       = {0};
    STATUS          status              = ERROR;
    USHORT          ts_id               = 0;
    USHORT          network_id          = 0;
    USHORT          generated_ts_id     = 0;
    BOOLEAN         is_ts_found         = FALSE;
    USHORT          last_stored_tsid    = 0;

    status = SDBM_API_ONSDeliveryIteratorInit((SDBM_CLIENT_HANDLE*)SDBMAdapter_GetHandle(),
        DELIVERY_TYPE_SATELLITE);
    if (status == OK)
    {
        while ((status = SDBM_API_ONSDeliveryIteratorNext((SDBM_CLIENT_HANDLE*)SDBMAdapter_GetHandle(),
                &ts_id, &network_id, &delivery_desc)) == OK)
        {
            /*Last Stored TS ID will be updated until last_generated_tsid is not updated*/
            if ((f_last_generated_tsid == OTHER_NETWORKS_DEFAULT_TSID) && (ts_id > last_stored_tsid))
            {
                last_stored_tsid = ts_id;
            }

            if (desc != NULL)
            {
                TRANSPORTSTREAM_CompareSATDeliveryDescriptor(&delivery_desc,
                     &desc[0], &is_ts_found);
                if (is_ts_found == TRUE)
                {
                    /* Transport stream already present, reuse the existing tsid */
                    generated_ts_id = ts_id;
                    break;
                }
            }
        }
    }

    if ((is_ts_found == FALSE) && (desc != NULL))
    {
        if (f_last_generated_tsid < last_stored_tsid)
        {
            f_last_generated_tsid = last_stored_tsid;
        }
        generated_ts_id = ++f_last_generated_tsid;
    }
    return (desc == NULL)? last_stored_tsid : generated_ts_id;
}

static void PopulateServiceData(_in_ UBYTE *line_data, _in_out_ SCAN_INFO *scan_info, _in_out_ NVRAM_BISS_CONFIG *nvram_biss_config)
{
    UBYTE temp_str[MAX_DSMCC_SVC_LIST_LINE_LENGTH] = { 0 };
    UBYTE *temp_line_data = line_data;
    ULONG offset = 0;
    USHORT desc_index = 0;
    ULONG frequency = 0;
    UBYTE svc_name[BYTES_DVB_CHANNEL_NAME_LEN] = {0};
    UBYTE free_ca = CA_TYPE_FTA;
    UBYTE biss_key[EPGE_NV_MAX_BISS_WORD_LENGTH * 2] = { 0 };
    UBYTE temp_biss_word[3] = {0};
    UBYTE biss_word[EPGE_NV_MAX_BISS_WORD_LENGTH] = {0};
    UBYTE biss_count = 0;
    USHORT ch_count = scan_info->ch_count;
    ULONG char_set = 0;

    do
    {
        /* SERVICE_LIST_FREQUENCY */
        if (OK == APPBASE_GetNextString(temp_line_data, temp_str, SERVICE_LIST_CSV_DELIMITER, &offset))
        {
            frequency = APPBASE_ConvertDecimalToBCD((ConvertStringToInt((UBYTE*)temp_str) * 100));
            while (desc_index < scan_info->desc_count)
            {
                if (scan_info->desc_list[desc_index].desc_info.desc.network.satellite.frequency == frequency)
                {
                    scan_info->ch_list[ch_count].desc_index = desc_index;
                    scan_info->desc_list[desc_index].usage_count ++ ;
                    break;
                }
                desc_index++;
            }

            if (desc_index >= scan_info->desc_count)
            {
                /*If there is no tuning info corresponding to the service info, ignore the service info*/
                break;
            }
        }
        else
        {
            /* Invalid parameter */
            break;
        }

        /* Service ID */
        MOVE_TO_NEXT_DATA(temp_line_data,temp_str,offset);
        if (OK == APPBASE_GetNextString(temp_line_data, temp_str, SERVICE_LIST_CSV_DELIMITER, &offset))
        {
            scan_info->ch_list[ch_count].dvb_info.service_ref.service_id = ConvertStringToInt((UBYTE*)temp_str);
            if (scan_info->ch_list[ch_count].dvb_info.service_ref.service_id == 0)
            {
                break;
            }
        }
        else
        {
            /* Invalid parameter */
            break;
        }

        /* SERVICE_LIST_LCN */
        MOVE_TO_NEXT_DATA(temp_line_data,temp_str,offset);
        if (OK == APPBASE_GetNextString(temp_line_data, temp_str, SERVICE_LIST_CSV_DELIMITER, &offset))
        {
            scan_info->ch_list[ch_count].pseudo_channel_no = ConvertStringToInt((UBYTE*)temp_str);
        }
        else
        {
            /* Invalid parameter */
            break;
        }

        /* When we encounter a service corresponding to a transponder,generate TS ID for the same. When we enocunter
            some more services for the same transponder (usage count will be > 1), can reuse the TS ID already generated */
        if (scan_info->desc_list[desc_index].usage_count == 1)
        {
            scan_info->desc_list[desc_index].desc_info.srv_ref.transport_stream_id =
                GenerateTSID(&scan_info->desc_list[desc_index].desc_info.desc);
        }

        /*Populate the TS ID & Nw ID*/
        scan_info->ch_list[ch_count].dvb_info.service_ref.transport_stream_id =
                scan_info->desc_list[desc_index].desc_info.srv_ref.transport_stream_id;

        scan_info->ch_list[ch_count].dvb_info.service_ref.original_network_id =
                scan_info->desc_list[desc_index].desc_info.srv_ref.original_network_id = CLIENT_NIT_OTHER_NETWORK_ID;

        /* SERVICE_LIST_SERVICE_TYPE */
        MOVE_TO_NEXT_DATA(temp_line_data,temp_str,offset);
        if (OK == APPBASE_GetNextString(temp_line_data, temp_str, SERVICE_LIST_CSV_DELIMITER, &offset))
        {
            scan_info->ch_list[ch_count].dvb_info.service_type = GetStringIntValue((UBYTE*)temp_str, SERV_TYPE);
        }
        else
        {
            /* Default behavior is to keep TV */
            scan_info->ch_list[ch_count].dvb_info.service_type = SRVC_TYPE_DIGITAL_TV;
        }

        /* SERVICE_LIST_CHARSET */
        MOVE_TO_NEXT_DATA(temp_line_data,temp_str,offset);
        if (OK == APPBASE_GetNextString(temp_line_data, temp_str, SERVICE_LIST_CSV_DELIMITER, &offset))
        {
            char_set = ConvertStringToInt((UBYTE*)temp_str);
            svc_name[0] = char_set;
        }
        else
        {
            char_set = 0;
        }

        /* SERVICE_LIST_SERVICE_NAME */
        MOVE_TO_NEXT_DATA(temp_line_data,temp_str,offset);
        if (OK == APPBASE_GetNextString(temp_line_data, temp_str, SERVICE_LIST_CSV_DELIMITER, &offset))
        {
            if (char_set != 0)
            {
                memcpy(&svc_name[1], temp_str, BYTES_DVB_CHANNEL_NAME_LEN-1);
                svc_name[BYTES_DVB_CHANNEL_NAME_LEN - 1] = '\0';
                memcpy(scan_info->ch_list[ch_count].dvb_info.short_name, svc_name, BYTES_DVB_CHANNEL_NAME_LEN);
            }
            else
            {
                memcpy(scan_info->ch_list[ch_count].dvb_info.short_name, temp_str, BYTES_DVB_CHANNEL_NAME_LEN);
            }
        }
        else
        {
            /* Default behavior is to ignore service name */
        }

        /* SERVICE_LIST_FREE_CA_MODE */
        MOVE_TO_NEXT_DATA(temp_line_data,temp_str,offset);
        if (OK == APPBASE_GetNextString(temp_line_data, temp_str, SERVICE_LIST_CSV_DELIMITER, &offset))
        {
            free_ca = GetStringIntValue((UBYTE*)temp_str, FREE_CA_MODE);
        }
        else
        {
            /* Default behavior is to keep CA_TYPE_FTA */
            free_ca = CA_TYPE_FTA;
        }
        scan_info->ch_list[ch_count].dvb_info.free_ca_mode = free_ca;

        /* SERVICE_LIST_BISS_KEY */
        MOVE_TO_NEXT_DATA(temp_line_data,temp_str,offset);
        if (OK == APPBASE_GetNextString(temp_line_data, temp_str, SERVICE_LIST_CSV_DELIMITER, &offset))
        {
            if(free_ca == CA_TYPE_SCRAMBLED)
            {
                strcpy((char*)biss_key, (const char*)temp_str);
                APPBASE_RemoveCharFromString(biss_key, ' ');
                if (0 != (strlen((const char*)biss_key) % 2))
                {
                    memmove(&biss_key[1], &biss_key[0], ((EPGE_NV_MAX_BISS_WORD_LENGTH * 2) - 1));
                    biss_key[0] = '0';
                }

                for (biss_count = 0; biss_count < EPGE_NV_MAX_BISS_WORD_LENGTH; biss_count++)
                {
                    /* Convert the hex byte array to decimel integer */
                    memcpy((UBYTE*)temp_biss_word,(UBYTE*)&biss_key[biss_count * 2], 2);
                    biss_word[biss_count] = APPBASE_ParseHex((UBYTE*)temp_biss_word);
                }

                PersistBissConfig(nvram_biss_config,(UBYTE*)biss_word, scan_info, scan_info->ch_count);
            }
        }
        else
        {
            /* Default behavior is to ignore BISS key */
        }

        /* SERVICE_LIST_EPG_BITS */
        /* SERVICE_LIST_RES */

        scan_info->ch_count = ++ch_count;
    } while (FALSE);
}

STATUS ParseServiceListTuningParams(_in_ UBYTE *data,_in_ ULONG data_size,_in_ UBYTE* line_data,
        _in_out_ ULONG *bytes_read,_in_out_ SCAN_INFO *scan_info)
{
    STATUS status = OK;
    USHORT last_stored_ts_id = 0;
    ULONG temp_bytes_read = *bytes_read;
    BOOLEAN is_serv_list_started = FALSE;
    /* Below is the Tuning param format for Schema Version 1 */
    char *tuning_params_identity [MAX_SVC_LIST_TUNING_PARAMS_HEADER_PARAMS]
                                                                            = {
                                                                                "FREQ",
                                                                                "MOD",
                                                                                "FEC",
                                                                                "EW",
                                                                                "ORB",
                                                                                "POL",
                                                                                "ROF",
                                                                                "SYMRT",
                                                                                "MODSYS"
                                                                                       };


        /* Validate tuning params header */
        APPBASE_ReadLineFromRawData((temp_bytes_read + data), MAX_DSMCC_SVC_LIST_LINE_LENGTH, data_size, &temp_bytes_read, line_data);
        *bytes_read = temp_bytes_read;
        status = ValidateSvcListHeaderWithSchema(line_data,(char**)tuning_params_identity, MAX_SVC_LIST_TUNING_PARAMS_HEADER_PARAMS);
        if (OK == status)
        {
            last_stored_ts_id = GenerateTSID(NULL);

            if (last_stored_ts_id >= OTHER_NETWORKS_MAX_TSID - OTHER_NETWORK_TSID_SAFE_BUFFER_SIZE)
            {
                ENGAPIOnSimResetOtherNetworkServices();
            }
            else if (last_stored_ts_id != 0)
            {
                f_last_generated_tsid = last_stored_ts_id;
            }

            while ((OK == status) || (!is_serv_list_started))
            {
                APPBASE_ReadLineFromRawData((temp_bytes_read + data), MAX_DSMCC_SVC_LIST_LINE_LENGTH, data_size, &temp_bytes_read, line_data);
                is_serv_list_started = CheckIfServiceDataStarted(line_data);
                if (TRUE == is_serv_list_started)
                {
                    /* Service list began, so don't increase bytes_read */
                    status = OK;
                    break;
                }

                *bytes_read = temp_bytes_read;
                status = PopulateTuningParams(line_data, scan_info);
            }
        }
    return status;
}

static STATUS ParseServiceListServiceData(_in_ UBYTE *data, _in_ ULONG data_size, _in_ UBYTE* line_data,
    _in_out_ ULONG *bytes_read,_in_out_ SCAN_INFO *scan_info, _in_out_ NVRAM_BISS_CONFIG *nvram_biss_config)
{
    STATUS status = OK;
    char *service_list_info_identity [MAX_SVC_LIST_SERVICE_DATA_HEADER_PARAMS]
                                                                                = {
                                                                                     "FREQ",
                                                                                     "ID",
                                                                                     "LCN",
                                                                                     "TYP",
                                                                                     "CHRSET",
                                                                                     "NAME",
                                                                                     "FREE",
                                                                                     "BISS",
                                                                                     "EPG",
                                                                                            };


        /* Validate tuning params header */
        APPBASE_ReadLineFromRawData((*bytes_read + data), MAX_DSMCC_SVC_LIST_LINE_LENGTH, data_size, bytes_read, line_data);
        status = ValidateSvcListHeaderWithSchema(line_data,(char**)service_list_info_identity, MAX_SVC_LIST_SERVICE_DATA_HEADER_PARAMS);
        if (OK == status)
        {
            while (*bytes_read != data_size)
            {
                APPBASE_ReadLineFromRawData((*bytes_read + data), MAX_DSMCC_SVC_LIST_LINE_LENGTH, data_size, bytes_read, line_data);
                PopulateServiceData(line_data, scan_info, nvram_biss_config);
            }
        }
    return status;
}

static STATUS PersistBissConfig(_in_out_ NVRAM_BISS_CONFIG *nvram_biss_config,_in_ UBYTE *biss_word,
        _in_ SCAN_INFO *scan_info,_in_ USHORT ch_count)
{
    STATUS status = ERROR;
    USHORT biss_count = 0;
    USHORT nvram_index = 0;
    SERVICE_REF serv_ref = {0};

    serv_ref.service_id = scan_info->ch_list[ch_count].dvb_info.service_ref.service_id;
    serv_ref.original_network_id = scan_info->ch_list[ch_count].dvb_info.service_ref.original_network_id;
    serv_ref.transport_stream_id = scan_info->ch_list[ch_count].dvb_info.service_ref.transport_stream_id;

    for(biss_count = 0; biss_count < BISS_MAX_BROADCASTER_ENTRIES; biss_count++)
    {
        if (BISS_CompareBissServiceRef(&nvram_biss_config[biss_count],
            &serv_ref) == TRUE)
        {
             /*If the service triplet is stored in nvram already, override the biss key for the same*/
            CopyBissDataToNVRAM(&nvram_biss_config[biss_count],&serv_ref, biss_word);
            break;
        }
    }

    /* If the biss entry is not found in NVRAM, then update the NVRAM with
            the new biss key & serv triplet*/
    if (biss_count == BISS_MAX_BROADCASTER_ENTRIES)
    {
        status = BISS_FindFreeNVRAMSlot(nvram_biss_config, &nvram_index, 0, BISS_MAX_BROADCASTER_ENTRIES);
        if (OK == status)
        {
            CopyBissDataToNVRAM(&nvram_biss_config[nvram_index],&serv_ref,biss_word);
        }
    }
    EPGE_DBG(("PersistBissConfig returns status %d", status));
    return status;
}

static void CopyBissDataToNVRAM(_in_out_ NVRAM_BISS_CONFIG *nvram_biss_config, _in_ SERVICE_REF *serv_ref,_in_ UBYTE *biss_word)
{

    nvram_biss_config->service_id = serv_ref->service_id;
    nvram_biss_config->transport_stream_id = serv_ref->transport_stream_id;
    nvram_biss_config->original_network_id = serv_ref->original_network_id;
    nvram_biss_config->biss_key_type = BISS_KEY_TYPE_BROADCASTED;
    memmove(nvram_biss_config->biss_word, biss_word, EPGE_NV_MAX_BISS_WORD_LENGTH);
}


static STATUS ParseServiceListFile(_in_ UBYTE* data, _in_ ULONG data_size, _in_out_ NVRAM_BISS_CONFIG *nvram_biss_config)
{
    STATUS status = OK;
    UBYTE line_data[MAX_DSMCC_SVC_LIST_LINE_LENGTH] = { 0 };
    ULONG bytes_read = 0;
    SCAN_INFO *scan_info  = NULL;

    /* Skip first line of Channel_List.csv as it contains same data as file_version.txt */
    APPBASE_ReadLineFromRawData(data+bytes_read, MAX_DSMCC_SVC_LIST_LINE_LENGTH, data_size, &bytes_read, line_data);

    scan_info = ONSIM_GetScannedServiceContainer();
    memset(scan_info, 0, sizeof(SCAN_INFO));

    /* Populate tuning parameters */
    status = ParseServiceListTuningParams(data, data_size, line_data,&bytes_read,scan_info);
    if (status == OK)
    {
        /* Populate service data */
        status = ParseServiceListServiceData(data, data_size, line_data, &bytes_read, scan_info, nvram_biss_config);
    }

#ifdef TPSVC_ENABLE_PARSED_DBG
    PrintServiceListFileDump(scan_info);
#endif

    EPGE_DBG(("ParseServiceListFile returns status %d ",status));
    return status;
}

static STATUS ParseServListFileAndCommit(_in_ UBYTE *data,_in_ ULONG size, _in_ VERSION_FILE_INFO *version_info)
{
    STATUS status = ERROR;
    NVRAM_BISS_CONFIG nvram_biss_config[EPGE_NV_MAX_BISS_WORDS] = {{0}};
    SCAN_INFO *scan_info = NULL;

    STORAGE_GetBissConfigList((NVRAM_BISS_CONFIG*)nvram_biss_config);

    status = ParseServiceListFile(data, size,(NVRAM_BISS_CONFIG*)nvram_biss_config);
    if (OK == status)
    {
        status = ONSIM_CommitSearchedList(COMMIT_OPER_REMOVE_DUPLICATE | COMMIT_OPER_MARK_DELETED);
        scan_info = ONSIM_GetScannedServiceContainer();
        memset(scan_info, 0, sizeof(SCAN_INFO));

        if (OK == status)
        {
            status = STORAGE_PutBissConfigList(nvram_biss_config);
            if (OK == status)
            {
                PersistVersionInfoInFFS(version_info);
            }

            /*Reset the flag after all operations*/
            f_file_info.is_servlist_acqstn_in_progress = FALSE;
        }
    }

    /*If Parsing the serv list file OR if Commiting the serv list to FFS was not succesful,
         Check in FFS for service list and notify*/
    if (OK != status)
    {
        CheckForServListInFFSAndNotifyApp();
    }

    EPGE_DBG(("ParseServListFileAndCommit returns status %d ",status));
    return status;
}


static STATUS ValidateSvcListHeaderWithSchema(_in_ UBYTE *data, _in_ char **schema_params, _in_ UBYTE max_params)
{
    STATUS status = OK;
    UBYTE  indx = 0;
    ULONG offset = 0;
    UBYTE dest[MAX_DSMCC_SVC_LIST_LINE_LENGTH] = {0};
    UBYTE temp_data[MAX_DSMCC_SVC_LIST_LINE_LENGTH] = {0};

    memcpy(temp_data,data,MAX_DSMCC_SVC_LIST_LINE_LENGTH);

    while(indx < max_params)
    {
        if ((OK != APPBASE_GetNextString(data, dest, SERVICE_LIST_CSV_DELIMITER, &offset)) ||
             (strncmp((const char*)dest, (const char*)schema_params[indx], strlen((const char*)schema_params[indx]))))
        {
            status = NOT_OK;
            break;
        }
        MOVE_TO_NEXT_DATA(data, dest, offset);
        indx++;
    }

    EPGE_DBG(("ValidateSvcListHeaderWithSchema returns status %d ",status));
    return status;
}

static void HandleTPSvcAcqLiveTransition(void)
{
    if (TRUE != f_file_info.is_servlist_acqstn_in_progress)
    {
        TPSVCACQ_InitGlobals();
        StopServListAcqstnTimer();
        EPGE_DBG(("Cancel the Acquisition of Service List"));
    }
    else
    {
        EPGE_DBG(("Tune to The service and Acquire the Service List"));
    }
}

void TPSVCACQ_InitGlobals(void)
{
    f_file_info.version_file_tag = INVALID_TAG;
    f_file_info.servlist_file_tag = INVALID_TAG;
    f_file_info.is_version_file_acq = FALSE;
    f_file_info.is_servlist_acq = FALSE;
    f_file_info.is_servlist_acqstn_in_progress = FALSE;
    memset((void*)f_file_info.servicelist_url,0,MAX_FILE_OBJECT_URL_LEN);
    memset((void*)&f_file_info.dsmcc_servlist_acq_timer,0,sizeof(TIMEUTIL_TIMER));
}

static STATUS ProcessObjectAcquiredEvent(_in_ void *payload)
{
    STATUS status = ERROR;
    static VERSION_FILE_INFO version_info = {0};
    PL_OFS_OBJECT_ACQUIRED *acq_pl = (PL_OFS_OBJECT_ACQUIRED *)payload;
    if(acq_pl != NULL)
    {
        if (acq_pl->object_tag == f_file_info.version_file_tag)
        {
           f_file_info.is_version_file_acq = TRUE;

           status = ParseVersionFile(acq_pl->obj_ptr,acq_pl->object_size, &version_info);

            /*If Service List was acquired before Version FIle, Parse the service list now*/
           if ((status == OK) && (f_file_info.is_servlist_acq == TRUE))
           {
               StopServListAcqstnTimer();
               /*Get the Service List data from OFS Cache again to parse the data now*/
               status = APIOfsObjectOpenEx(f_file_info.servicelist_url,(UBYTE*)"r",0,f_file_info.servlist_file_tag,OFSFunction_Callback);
           }
           else if (OK != status)
           {
               StopServListAcqstnTimer();
               CheckForServListInFFSAndNotifyApp();
           }
        }
        else if (acq_pl->object_tag == f_file_info.servlist_file_tag)
        {
           f_file_info.is_servlist_acq = TRUE;

            /*Do not parse the service list file until you acquire Version FIle*/
           if (f_file_info.is_version_file_acq == TRUE)
           {
               StopServListAcqstnTimer();
               status = ParseServListFileAndCommit(acq_pl->obj_ptr, acq_pl->object_size, &version_info);
           }
           else
           {
               EPGE_DBG(("Not parsing the service list, Wait for Version File "));
           }
        }
    }
    else
    {
        EPGE_DBG(("Payload is NULL"));
    }

    EPGE_DBG(("ProcessObjectAcquiredEvent returns status %d", status));
    return status;
}

static STATUS ProcessObjectNotAcquiredEvent(_in_ void *payload)
{
    PL_OFS_OBJECT_NOT_ACQUIRED *pl = (PL_OFS_OBJECT_NOT_ACQUIRED *)payload;

    STATUS status = OK;

    if(pl != NULL)
    {
        /***
        1.If file version acqstn is failed then the service list cannot be stored
        2.If service list is failed then there is no changes to be stored with respect to the version file
        So in both the case the tag can be cleared and it cannot be required.
        */

        if(pl->object_tag == f_file_info.version_file_tag || pl->object_tag == f_file_info.servlist_file_tag )
        {
            /* If version file is not acquired, then cancel the request for service list acquistion */
            APIOfsObjectClose(f_file_info.servlist_file_tag);
            APIOfsObjectClose(f_file_info.version_file_tag);

            StopServListAcqstnTimer();

            TPSVCACQ_InitGlobals();

            /*check if there is a file in FFS and notify about the service list update*/
            CheckForServListInFFSAndNotifyApp();
        }
        else
        {
            status = ERROR;
        }
    }

    EPGE_DBG(("ProcessObjectNotAcquiredEvent returns status %d", status));
    return status;
}

static STATUS OpenObjectFile(_in_ UBYTE *startup_url ,_in_ void *filename,_out_ OBJ_TAG *tag, _out_ UBYTE *file_url)
{

    UBYTE obj_url[MAX_FILE_OBJECT_URL_LEN] = {0};
    STATUS status = ERROR;

    /*Forming the object file url from the received url */
    strncpy((char*)obj_url,(const char*)startup_url,
            (MAX_DSMCC_SCHEME_LEN + MAX_CAROUSEL_ID_LEN + 1));
    obj_url[(MAX_DSMCC_SCHEME_LEN + MAX_CAROUSEL_ID_LEN + 1)] = '\0';

     /*Prepare the URL further to Open the File*/
    strcat((char*)obj_url, (const char*)filename);

    status = APIOfsObjectOpen(obj_url ,(UBYTE*)"r",0,tag);

    if(file_url != NULL)
    {
        strncpy((char*)file_url,(const char*)obj_url,MAX_FILE_OBJECT_URL_LEN);
    }

    EPGE_DBG(("OpenObjectFile: Returns status %d", status));
    return status;
}

/**** Service list Timer Function START *******/
static void StartServListAcqstnTimer(void)
{
    UBYTE delay = 0;

    EPGE_DBG(("StartServListAcqstnTimer"));

    delay = CLIENT_GetServListAcqstnTimeout();
    if (delay > 0)
    {
        f_file_info.dsmcc_servlist_acq_timer.delay = delay; /* In SECONDS*/
        f_file_info.dsmcc_servlist_acq_timer.timer_proc = (TIMEUTIL_TIMER_PROC)DSMCCServListAcqProc;
        TIMEUTIL_SetTimer(&f_file_info.dsmcc_servlist_acq_timer);
    }
}

static void StopServListAcqstnTimer(void)
{

    EPGE_DBG(("StopServListAcqstnTimer"));

    if (TIMEUTIL_IsTimerRunning(&f_file_info.dsmcc_servlist_acq_timer))
    {
        TIMEUTIL_ClearTimer(&f_file_info.dsmcc_servlist_acq_timer);
    }
}

/*On timer expiry*/
static void DSMCCServListAcqProc(void)
{
    EPGE_DBG(("Timer Expired: Notify App"));
    CheckForServListInFFSAndNotifyApp();
}

/**** Service list Timer Function END*******/

#ifdef TPSVC_ENABLE_PARSED_DBG
static void PrintServiceListFileDump(SCAN_INFO *scan_info)
{
#ifdef _DEBUG
    USHORT index = 0;

    PARSED_DBG(("PrintServiceListFileDump"));

    PARSED_DBG(("PrintServiceListFileDump: Num of Deliv Desc %d, Num of Services %d", scan_info->desc_count, scan_info->ch_count));
    for (index = 0; index < scan_info->desc_count; ++index)
    {
        PARSED_DBG(("Freq %ld mod 0x%x fec %ld w_e %d Orb Posi 0x%x polar %d sym_rate 0x%x",
            scan_info->desc_list[index].desc_info.desc.network.satellite.frequency,
            scan_info->desc_list[index].desc_info.desc.network.satellite.modulation,
            scan_info->desc_list[index].desc_info.desc.network.satellite.FEC_inner,
            scan_info->desc_list[index].desc_info.desc.network.satellite.west_east_flag,
            scan_info->desc_list[index].desc_info.desc.network.satellite.orbital_position,
            scan_info->desc_list[index].desc_info.desc.network.satellite.polarisation,
            scan_info->desc_list[index].desc_info.desc.network.satellite.symbol_rate));
    }

    PARSED_DBG(("*************************************************************************************"));

    for (index = 0; index < scan_info->ch_count; ++index)
    {
        PARSED_DBG(("Serv_id %ld LCN %ld serv_type %ld serv_name %s",
                scan_info->ch_list[index].dvb_info.service_ref.service_id,
                scan_info->ch_list[index].pseudo_channel_no,
                scan_info->ch_list[index].dvb_info.service_type,
                scan_info->ch_list[index].dvb_info.short_name));
    }

#endif /*_DEBUG*/
}
#endif /*TPSVC_ENABLE_PARSED_DBG*/

#endif

