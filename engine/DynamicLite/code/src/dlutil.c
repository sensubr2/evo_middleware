/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Dynamic Lite                                        *
*  Task/Module Name    :  Parser                                              *
*  File Name           :  dlutil.c                                            *
*  Author              :  Pranay J                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. ClearCase for Modification History)               *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author: pranayj         $$Date:                       *
*                                                                             *
******************************************************************************/
#include <string.h>
#include "type.h"

/* Dynamic Lite Includes */
#include "dltypes.h"
#include "dlutil.h"
#include "dllog.h"
#include "dlevent.h"
#include "dynamiclite.h"

/* Xtv Include */
#include "xtv1_037.h"
#include "device.h"

/* Core Include */
#include "apirtc.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apiinit.h"
#include "api_ffs.h"
#include "appevent.h"
#include "apievent.h"
#include "apitype.h"
#include "apiusrio.h"
#include "apigui.h"
#include "apiofs.h"
#include "apitype.h"
#include "apievent.h"
#include "apigui.h"
#include "apisvm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "content_util.h"

/* Engine Include */
#include "appbase.h"
#include "memcfg.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "stream.h"
#include "parental.h"
#include "videoguard.h"

/* NVRAM includes*/
#include "locator.h"
#include "nvcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "transportstream.h"

#if (defined _DEBUG || defined WIN32)
    #define DL_DBG(params)  DL_DLUTIL_DBG(params)
#else
    #define DL_DBG(params)
#endif

#ifdef DL_CMM_MEMORY_SIZE /*CMM partition size is added for EPGAds */
static UBYTE dl_cmm_partition[DL_CMM_MEMORY_SIZE];
static PARTITION_TAG dl_cmm_partition_tag = NULL;
#endif

extern XSTATUS XTVSIM_GetHDDState (ULONG *current_status);
extern XSTATUS ENGAPIXtvEimGetXTVEventSchedulerEventLocator(_in_ LOCATOR *event_locator, _out_ LOCATOR *scheduler_locator);
extern XSTATUS ENGAPIXtvEimGetXTVEventSchedulerEventInfo(_in_ LOCATOR *event_locator, _out_ SCHEDULE_EVENT *evt_info);
extern XCONNECTION XCGetDecXconnection(void);
extern STATUS APIGetXconnByType (XCONNECTION *xconnection,  XCONNTYPE xconn_type);
extern STATUS APIDavinci_GetInputResolution(USHORT* resolution);
extern XSTATUS ENGAPIXtvEimGetXTVEventServiceInfo(_in_ LOCATOR *event_locator, _out_ DVB_SERVICE_INFO *service_info);
extern STATUS APIGetCommonXconnId(XCONNECTION *xconn);
#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
extern STATUS ENGAPIDiagnosticsGetFrontEndSourceType(_in_ SOURCE_CONNECTION_TYPE source_connection_type ,_out_ ULONG *front_end_source);
#endif

static ULONG ConvertBCDtoDecimal(ULONG BCD_value);

void DLUTIL_Init (void)
{
#ifdef DL_CMM_MEMORY_SIZE

    if(APIPartitionRequest(&dl_cmm_partition_tag, DL_CMM_MEMORY_SIZE, (void *)dl_cmm_partition) != OK)
    {
        DL_ERROR_DBG(("DLUTIL_Init : Dynamiclite CMM RequestPartition failed for size 0x%x", DL_CMM_MEMORY_SIZE));
    }
#else
        DL_DBG(("DLUTIL_Init : using the same CMM memory "));
#endif

}

void DLUTIL_GetUnsignedIntFromByteArray(_in_ UBYTE *data, _out_ ULONG *value)
{
    uint32_t tmp32 = 0;
    DLUTIL_MemCpy(value, data, sizeof(uint32_t));
    tmp32 = *value;

#ifndef CPU_BIG_ENDIAN
#ifdef ENABLE_LP64_SUPPORT
    ((UBYTE *)value)[7] = 0;
    ((UBYTE *)value)[6] = 0;
    ((UBYTE *)value)[5] = 0;
    ((UBYTE *)value)[4] = 0;
#endif
    ((UBYTE *)value)[3] = ((UBYTE *)&tmp32)[0];
    ((UBYTE *)value)[2] = ((UBYTE *)&tmp32)[1];
    ((UBYTE *)value)[1] = ((UBYTE *)&tmp32)[2];
    ((UBYTE *)value)[0] = ((UBYTE *)&tmp32)[3];
#endif
}

void DLUTIL_PutCampaignLengthToByteArray(_out_ UBYTE *data, _in_ ULONG value)
{
    /* Length of the campaign is 4 bytes */
    data[0] = (UBYTE)((value >> 24) & 0xFF);
    data[1] = (UBYTE)((value >> 16) & 0xFF);
    data[2] = (UBYTE)((value >> 8) & 0xFF);
    data[3] = (UBYTE)((value) & 0xFF);
}

void DLUTIL_GetShortFromByteArray(_in_ UBYTE *data, _out_ USHORT *value)
{
    USHORT tmp16;
    DLUTIL_MemCpy(value,data,sizeof(USHORT));
    tmp16 = *value;
#ifndef CPU_BIG_ENDIAN
    ((UBYTE *)value)[1] = ((UBYTE *)&tmp16)[0];
    ((UBYTE *)value)[0] = ((UBYTE *)&tmp16)[1];
#endif
}

DL_STATUS DLUTIL_Malloc(ULONG size, void **ptr)
{
    DL_STATUS status = DL_ERROR;

    if((size > 0) && (ptr != NULL))
    {
#ifdef DL_CMM_MEMORY_SIZE
        *ptr = APIPseudoMallocInPartition(dl_cmm_partition_tag,size);
#else
        *ptr = APIPseudoMalloc(size);
#endif

        if(*ptr != NULL)
        {
            DLUTIL_MemSet(*ptr,0x0,size);
            status = DL_OK;
        }
        else
        {
            status = DL_ERROR;
            DL_ERROR_DBG(("DLUTIL_Malloc : Allocation failure size[0x%x]", size));
        }
    }
    else
    {
        DL_ERROR_DBG(("DLUTIL_Malloc : Invalid Argurment size[0x%x]", size));
    }

    return status;
}

DL_STATUS DLUTIL_Realloc(void **new_ptr, void *old_ptr, ULONG new_size)
{
    DL_STATUS status = DL_ERROR;

    if((new_size > 0) && (new_ptr != NULL))
    {
#ifdef DL_CMM_MEMORY_SIZE
        *new_ptr = APIPseudoReallocInPartition(dl_cmm_partition_tag, old_ptr, new_size);
#else
        *new_ptr = APIPseudoRealloc(old_ptr, new_size);
#endif

        if(*new_ptr != NULL)
        {
            status = DL_OK;
        }
        else
        {
            DL_ERROR_DBG(("DLUTIL_Realloc : Allocation failure"));
        }
    }
    else
    {
        DL_ERROR_DBG(("DLUTIL_Realloc : Invalid Argurment size[0x%x]", new_size));
    }

    return status;
}

DL_STATUS DLUTIL_Free(void **ptr)
{
    if((ptr != NULL) && (*ptr != NULL))
    {
#ifdef DL_CMM_MEMORY_SIZE
    APIPseudoFreeInPartition(dl_cmm_partition_tag, *ptr);
#else
    APIPseudoFree(*ptr);
#endif

    *ptr = NULL;
}

    return DL_OK;
}

DL_STATUS DLUTIL_MemSet(void *ptr, ULONG value, ULONG size)
{
    DL_STATUS  status  = DL_ERROR;

    if(ptr != NULL)
    {
        memset(ptr,value,size);
        status = DL_OK;
    }

    return status;
}

DL_STATUS DLUTIL_MemCpy(void *dest, const void *src, ULONG length)
{
    DL_STATUS  status  = DL_ERROR;

    if((dest != NULL) && (src != NULL))
    {
        memcpy(dest,src,length);
        status = DL_OK;
    }

    return status;
}

BOOLEAN DLUTIL_HasDisk(void)
{
    DL_STATUS  status  = DL_ERROR;
    ULONG current_hdd_status = 0;
    BOOLEAN hasDisk = FALSE;

    status = XTVSIM_GetHDDState(&current_hdd_status);

    if ((status == DL_OK) && (current_hdd_status != DL_DEVICEINFO_DISK_STATE_FAILED))
    {
        hasDisk = TRUE;
    }

    return hasDisk;
}

DL_STATUS DLUTIL_GetDiskSizeInGB(USHORT *disk_size)
{
    DL_STATUS  status  = DL_ERROR;
    ULONG user_size = 0;
    ULONG network_size = 0;

    if(disk_size != NULL)
    {
        status = XQUOTA_GetMaxSizeInKB(XQUOTA_ID_USER, &user_size);
        status |= XQUOTA_GetMaxSizeInKB(XQUOTA_ID_NETWORK, &network_size);

        if (status == DL_OK)
        {
            *disk_size = (USHORT)((user_size + network_size)/(1024*1024));
        }
    }

    return status;
}

DL_STATUS DLUTIL_AddSecondsToNdsTime(_in_out_ NDS_TIME *nds_time, _in_ LONG seconds)
{
    DL_STATUS  status  = DL_ERROR;

    if(nds_time != NULL)
    {
       status = APIAddSecondsToNdsTime(nds_time, seconds);
    }
    return status;
}

DL_STATUS DLUTIL_GetCurrentTime(_in_out_ NDS_TIME *nds_time)
{
    DL_STATUS  status  = DL_ERROR;

    if(nds_time != NULL)
    {
       status =  APIGetUtcNdsCurrentTime(nds_time);
    }
    return status;
}

LONG DLUTIL_TimeDiff(_in_ NDS_TIME* time1, _in_ NDS_TIME* time2)
{
    DL_STATUS status = ERROR;
    LONG difference = 0;
    ULONG time_ansi_1 = 0;
    ULONG time_ansi_2 = 0;

    status = APINdsTimeToAnsiTimeType(time1, &time_ansi_1);
    DL_DBG(("DLUTIL_TimeDiff [APINdsTimeToAnsiTimeType status = %d] ",status));

    status = APINdsTimeToAnsiTimeType(time2, &time_ansi_2);
    DL_DBG(("DLUTIL_TimeDiff[APINdsTimeToAnsiTimeType status = %d]",status));

    /*  calculation of difference done in two steps to force conversion from */
    /*  unsigned to signed */

    difference = (LONG)time_ansi_1 - (LONG)time_ansi_2;

    DL_DBG(("DLUTIL_TimeDiff[difference= %d] ",difference));

    return difference;
}

DL_STATUS DLUTIL_GetCurrentDecoderLocator(DL_LOCATOR *locator)
{
    DL_STATUS  status  = DL_ERROR;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    ULONG xconnection;
    DVB_SERVICE_INFO    serv_info           = {0};
    LOCATOR             decoder_locator   = {0};

    if(locator != NULL)
    {
        status =   ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection,&stream_type);
        if(status == OK)
        {
            if(stream_type != STREAM_TYPE_PLAYBACK)
            {
               status = ENGAPIStreamStateGetServiceLocator(xconnection,&decoder_locator);
                if(status == OK)
                {
                    locator->loc_type = LOCATOR_TYPE_DVB_SERVICE;
                    DLUTIL_MemCpy(&locator->loc.srv_ref,&decoder_locator.loc.srv_ref,sizeof(DL_SERVICE_REF));
                }
            }
            else
            {
                status = ENGAPIStreamStateGetCurrentDecoderLocator(&decoder_locator);
                if (status == OK)
                {
                    status = ENGAPIXtvEimGetXTVEventServiceInfo(&decoder_locator, &serv_info);
                    if(status == OK)
                    {
                        locator->loc_type = LOCATOR_TYPE_DVB_SERVICE;
                        DLUTIL_MemCpy(&locator->loc.srv_ref,&serv_info.serv_ref,sizeof(DL_SERVICE_REF));
                    }
                }
            }
        }
    }
    return status;
}

DL_STATUS DLUTIL_GetCurrentEventLocator(_out_ DL_LOCATOR *evt_loc)
{
    DL_STATUS  status  = DL_ERROR;
    LOCATOR     curr_loc   = {0};
    LOCATOR     sch_loc   = {0};

    if(evt_loc != NULL)
    {
        /* Get the Service Ref */
        if(OK == ENGAPIStreamStateGetCurrentDecoderLocator(&curr_loc))
        {
            if(curr_loc.loc_type == LOCATOR_TYPE_XTV_EVENT)
            {
                status = ENGAPIXtvEimGetXTVEventSchedulerEventLocator(&curr_loc, &sch_loc);
            }
            else
            {
                sch_loc = curr_loc;
                status = ENGAPIDvbEimGetCurrentEventInfo(&sch_loc);
            }

            if(status == OK)
            {
                evt_loc->loc_type = LOCATOR_TYPE_DVB_EVENT;
                DLUTIL_MemCpy(&evt_loc->loc.evt_ref,&sch_loc.loc.evt_ref,sizeof(DL_EVENT_REF));
            }

        }
    }
    return status;
}

DL_STATUS DLUTIL_GetEventGenre(_in_ DL_LOCATOR *locator, _out_ UBYTE *genre)
{
    DL_STATUS status = DL_ERROR;
    SCHEDULE_EVENT evt_info = {{0}};
    LOCATOR     curr_loc   = {0};
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;

    if((genre != NULL) && (locator != NULL))
    {
        /* Get the Service Ref */
        ENGAPIStreamStateGetCurrentDecoderInfo(NULL,&stream_type);
        if(stream_type != STREAM_TYPE_PLAYBACK)
        {
            if(OK == APISchGetEventInfoByEventId((DVB_EVENT_REF *)&locator->loc.evt_ref, &evt_info.evt_grid_item, 0))
            {
                *genre = evt_info.evt_grid_item.event_genre;
                status = DL_OK;
            }
        }
        else
        {
            if(OK == ENGAPIStreamStateGetCurrentDecoderLocator((LOCATOR*)&curr_loc))
            {
                if(OK == ENGAPIXtvEimGetXTVEventSchedulerEventInfo(&curr_loc, &evt_info))
                {
                    *genre = evt_info.evt_grid_item.event_genre;
                    status = DL_OK;
                }
            }
        }
    }
    return status;
}

DL_STATUS DLUTIL_GetServiceGenre(_in_ DL_LOCATOR *locator, _out_ UBYTE *genre_count, _out_ UBYTE *genre_list)
{
    EPG_INFO_FROM_SDT genre_epg_info_from_sdt = {0};
    DL_STATUS status = DL_ERROR;
    SERVICE_REF srv_ref = {0};

    if((genre_count != NULL) && (genre_list != NULL) && (locator != NULL))
    {
        srv_ref.service_id = locator->loc.srv_ref.service_id;
        srv_ref.original_network_id = locator->loc.srv_ref.original_network_id;
        srv_ref.transport_stream_id = locator->loc.srv_ref.transport_stream_id;

        if(OK == APIGetSDTEpgInformation(srv_ref, &genre_epg_info_from_sdt))
        {
            *genre_count = genre_epg_info_from_sdt.num_of_genres;
            DLUTIL_MemCpy(genre_list, &genre_epg_info_from_sdt.service_genre_bytes, BYTES_SERVICE_GENRE_LEN);
            status = DL_OK;
        }
    }
    return status;
}

DL_STATUS DLUTIL_GetCurrentDecoderXconn(_out_ ULONG *xconnection)
{
    DL_STATUS status = DL_ERROR;
    ULONG front_end_type = INVALID_FRONTEND;

    if (xconnection != NULL)
    {
#ifndef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
        ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type);
#else
        /* Fetching the FE type dynamically from CORE for the HYBRID enabled boxes
           using the diagnostics API. */
        ENGAPIDiagnosticsGetFrontEndSourceType(SOURCE_CONNECTION_TYPE_SI, &front_end_type);
#endif
        
        if (IP_FRONTEND == front_end_type)
        {
            /* ULive02389215: Current implementation in Dynamic lite is that if 
               the frontend type is IP, NULL Consumer XCONN is requested from 
               CORE for fetching the Ads resources. There are chances that NULL 
               XCONN is not present based on the frontend being used like in case 
               of IP FRONTEND or MEMORY FRONTEND. Hence it is better to fetch the 
               COMMON XCONN if the frontend selected is IP. */
            status = APIGetCommonXconnId(xconnection);
        }
        else
        {
            status = APIGetXconnByType(xconnection,XCONNTYPE_LIVE_VIEWING);
            if(status != OK)
            {
                status = APIGetXconnByType(xconnection,XCONNTYPE_LIVE_PAUSE_RECORD);
                if(status != OK)
                {
                    status = APIGetXconnByType(xconnection,XCONNTYPE_SCHEDULED_RECORD);
                    if(status != OK)
                    {
                        status = APIGetXconnByType(xconnection,XCONNTYPE_NULL_CONSUMER);
                    }
                }
            }
        }
        
        if(status  != DL_OK)
        {
            DL_ERROR_DBG(("DLUTIL_GetCurrentDecoderXconn : Not able to get current decoder Xconn"));
        }
        else
        {
            DL_DBG(("DLUTIL_GetCurrentDecoderXconn : current decoder Xconn[%ld]", *xconnection));
        }
    }
    else
    {
        DL_ERROR_DBG(("DLUTIL_GetCurrentDecoderXconn : Invalid Params"));
    }

    return status;
}

DL_STATUS DLUTIL_GetBouquetID(USHORT *bouquet_id)
{
    DL_STATUS  status  = DL_ERROR;

    if(bouquet_id != NULL)
    {
           status = ENGAPIVideoguardGetBouquetID(bouquet_id);
    }
    return status;
}

DL_STATUS DLUTIL_GetZipCode(UBYTE *zip_code)
{
    DL_STATUS  status  = DL_ERROR;

    if(zip_code != NULL)
    {
        status = ENGAPIVideoguardGetZipCode(zip_code);
    }
    return status;

}

DL_STATUS DLUTIL_GetRegionBits(USHORT start_pos,UBYTE length, UBYTE* region_data,UBYTE *data)
{
    DL_STATUS status = DL_ERROR;
    UBYTE *region_data_block = NULL;
    UBYTE region_byte_index = 0;
    UBYTE region_bit_index = 0;
    UBYTE in_byte = 0,in_byte_index = 0;
    UBYTE out_byte = 0,out_byte_index = 0,out_data_index =0;


    if((length > 0) && (region_data != NULL) && (data != NULL))
    {
        if (start_pos < 256)
        {
            region_data_block = region_data + 0;
        }
        else if (start_pos < 512)
        {
            region_data_block = region_data + 32;
            start_pos = start_pos - 256;
        }
        else if (start_pos < 768)
        {
            region_data_block = region_data + 64;
            start_pos = start_pos - 512;
        }
        else if (start_pos < 1024)
        {
            region_data_block = region_data + 96;
            start_pos = start_pos - 768;
        }

        if(start_pos + length < 256)
        {
            status = DL_OK;
            region_byte_index = (start_pos/8);
            in_byte_index = (UBYTE)(start_pos%8);

            for(region_bit_index = 0; region_bit_index < length; region_bit_index++)
            {
                in_byte = region_data_block[region_byte_index];

                if(in_byte_index >= out_byte_index)
                {
                    out_byte |= ((in_byte & (1 << in_byte_index)) >> (in_byte_index - out_byte_index));
                }
                else
                {
                    out_byte |= ((in_byte & (1 << in_byte_index)) << (out_byte_index - in_byte_index));
                }

                in_byte_index++;

                out_byte_index++;

                if(in_byte_index == 8)
                {
                    in_byte_index = 0;
                    in_byte = 0;
                    region_byte_index++;
                }

                if(out_byte_index == 8)
                {
                    out_byte_index = 0;
                    data[out_data_index]= out_byte;
                    out_data_index++;
                    out_byte = 0;
                }
            }
            if(out_byte_index != 0)
            {
                data[out_data_index]= out_byte;
            }
        }
    }
    return status;
}

OPERATING_MODES DLUTIL_GetSTBOperatingMode(void)
{
    OPERATING_MODES mode = NORMAL_MODE;

    APIGetSTBOperatingMode(&mode);

    return mode;
}

void DLUTIL_NotifyApplication(ULONG event, void* payload)
{
    ULONG ad_aquisition_status = 0;
    USHORT zone_id = DL_INVALID_ZONE_ID;

    switch(event)
    {
        case DL_EV_AD_ACQUISITION_EVENT:
            ad_aquisition_status = (ULONG)payload;
            APISendSelfEvent(AP_EV_MISC_DL_AD_ACQUISITION_EVENT,(void*)&ad_aquisition_status,sizeof(ULONG));
            break;

        case DL_EV_AUTO_AD_EVENT:
            zone_id = *((USHORT*)payload);
            APISendSelfEvent(AP_EV_MISC_DL_AD_EVENT, (void*)&zone_id, sizeof(USHORT));
            break;
    }
}

BOOLEAN DLUtil_CompareLanguage(_in_ ISO639 language1, _in_ ISO639 language2)
{
    ULONG  counter = 0;
    BOOLEAN is_same = TRUE;

    DL_ENTRY_DBG(("DLUtil_CompareLanguage()"));
    DL_DBG(("DLUtil_CompareLanguage :: "));

    for (counter = 0; counter < sizeof(ISO639); counter++)
    {
        if (language1.lang[counter] != language2.lang[counter])
        {
            is_same = FALSE;
            break;
        }
    }

    DL_DBG(("DLUtil_CompareLanguage :: comparison result = %d",is_same));
    DL_EXIT_DBG(("DLUtil_CompareLanguage()"));
    return is_same;
}

void DLUTIL_ConvertBCDTimetoMUTC(_in_out_ ULONG *date)
{
    UBYTE sec,min,hrs;
    sec = ConvertBCDtoDecimal((*date&0x0000FF00)>>8);
    min = ConvertBCDtoDecimal((*date&0x00FF0000)>>16);
    hrs = ConvertBCDtoDecimal((*date&0xFF000000)>>24);
    *date = hrs*3600+min*60+sec;
}

DL_STATUS DLUTIL_StartTimer(_in_ ULONG delay, _out_ ULONG *timer_id, DL_TIMER_CALLBACK timer_callback, _in_ TAG user_data)
{
    DL_STATUS status = DL_ERROR;

    if((delay >= 0) && (timer_id != NULL) && (timer_callback != NULL))
    {
        if(TIMERUTIL_StartTimer(timer_id,
                (delay * NUMBER_OF_MILLISECONDS_PER_SEC),(TIMER_CALLBACK)timer_callback,user_data) == OK)
        {
            status = DL_OK;
        }
    }
    return status;
}

DL_STATUS DL_StopTimer(_in_ ULONG timer_id)
{
    DL_STATUS  status  = DL_ERROR;

    if(timer_id != DL_INVALID_TIMER_ID)
    {
        if(TIMERUTIL_StopTimer(timer_id) == OK)
        {
            status = DL_OK;
        }
    }
    return status;
}


static ULONG ConvertBCDtoDecimal(ULONG BCD_value)
{
    ULONG accumulator = 0;
    ULONG pow_10 = 1;    /* first power of ten */

    while (BCD_value > 0)
    {
        accumulator += (BCD_value & 0xF) * pow_10;
        BCD_value >>= 4; /* next nibble */
        pow_10 *= 10;    /* next power of ten */
    }
    /* return calculated result */
    return(accumulator);
}

void DLUTIL_GetEPGResolutionType(_out_ ULONG *resolution_type)
{
    USHORT resolution = 0;

    *resolution_type = DL_SD_RESOLUTION;

    if (OK == APIDavinci_GetInputResolution(&resolution))
    {
        if (resolution > DL_RESOLUTION_720X576P)
        {
            *resolution_type = DL_HD_RESOLUTION;
        }
    }
    else
    {
        DL_ERROR_DBG(("DLUTIL_GetEPGResolutionType : APIDavinci_GetInputResolution Failed"));
    }
    DL_DBG(("DLUTIL_GetEPGResolutionType : DLUTIL_GetEPGResolutionType Resolution[%d] Resolution_Type[%d]",
        resolution, *resolution_type));
}

void DLUTIL_GetCurrentLanguage(_out_ ISO639* lang)
{
    NVRAM_GENERAL_SETTINGS general_settings = {0};

    if (lang != NULL)
    {
        if (OK == STORAGE_API_GetGeneralSettings(&general_settings))
        {
            memcpy((void*)lang, (const void*)&general_settings.box_language, sizeof(ISO639));
            DL_DBG(("DLUTIL_GetCurrentLanguage : STORAGE_API_GetGeneralSettings lang[%c%c%c]",
                                lang->lang[0], lang->lang[1], lang->lang[2]));
        }
        else
        {
            DL_ERROR_DBG(("DLUTIL_GetEPGResolutionType : STORAGE_API_GetGeneralSettings Failed"));
        }
    }
}

void DLUTIL_SetAcquisitionNvramFlag(_in_ BOOLEAN flag)
{
    DL_STATUS status = DL_ERROR;
    STORAGE_EPG_ADS_CONFIG  epg_ads_config = {0};

    DL_ENTRY_DBG(("DLUTIL_SetAcquisitionNvramFlag"));

    status = STORAGE_API_GetEpgAdsConfig(&epg_ads_config);
    if ((status == OK) && (flag != epg_ads_config.acquisition_req))
    {
       DL_DBG(("DLUTIL_SetAcquisitionNvramFlag, flag = [%d]\n",flag));
       epg_ads_config.acquisition_req= flag;
       status = STORAGE_API_PutEpgAdsConfig(&epg_ads_config);
    }

     DL_DBG(("DLUTIL_SetAcquisitionNvramFlag, status = [%d]\n",status));
    DL_EXIT_DBG(("DLUTIL_SetAcquisitionNvramFlag"));
}

BOOLEAN DLUTIL_GetAcquisitionNvramFlag()
{
    DL_STATUS status = DL_ERROR;
    STORAGE_EPG_ADS_CONFIG epg_ads_config = {0};
    BOOLEAN flag = FALSE;

    DL_ENTRY_DBG(("DLUTIL_GetAcquisitionNvramFlag"));

    status = STORAGE_API_GetEpgAdsConfig(&epg_ads_config);
    if (status == OK)
    {
        flag = epg_ads_config.acquisition_req;
       DL_DBG(("DLUTIL_GetAcquisitionNvramFlag, flag = [%d]\n",flag));
    }

    DL_DBG(("DLUTIL_GetAcquisitionNvramFlag, status = [%d]\n",status));
    DL_EXIT_DBG(("DLUTIL_GetAcquisitionNvramFlag"));

    return flag;
}

USHORT DLUTIL_GetRemainingEntitlementExpirationDays(void)
{
    SUBSCRIPTION_EXPIRATION_INFO expiry_info = {0};
    STATUS status = OK;
    USHORT remaining_days = 0;

    status = ENGAPIVideoguardGetSubscriptionExpiryInfo(&expiry_info);

    if (status == OK)
    {
        remaining_days = expiry_info.days_remaining;
    }

    return remaining_days;
}

DL_ACQUISITION_MEDIUM DLUTIL_GetAdDataSource(void)
{
    DL_ACQUISITION_MEDIUM medium = CLIENT_GetAdDataSource();
    DL_DBG(("DLUTIL_GetAdDataSource, medium = [%d]\n",medium));
    return medium;
}

ULONG DLUTIL_GetSubscriberId(void)
{
    return ENGAPIVideoguardGetSubscriberId();
}

UBYTE DLUTIL_GetEPGUILook(void)
{
	UBYTE ui_look = CLIENT_GetEPGUILook();
	
    DL_DBG(("DLUTIL_GetEpgType, ui_look = [%d]\n",ui_look));
	return ui_look;	
}

