/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :DVB-T2
*  Task/Module Name    :DVBT2 MOCK Implementation
*  File Name           :dvbt2_mock.c
*  Author              :Ramesh Arsam
*  Originated          :29/04/2011
*
*  Description         :This file will have all the API's with mock
*                       implementation.
*
******************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#include "hdievent.h"
#include "hdifront.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "apirtc.h"

/* Intermodule includes */
#include "coretask.h"
#include "ca_core.h"
#include "database.h"
#include "rtc.h"
#include "coredbg.h"

/* Intramodule includes */
#include "dvb.h"
#include "dvbt2_mock.h"
#include "dvbt2_nit.h"
#include "dvbt2_sdta.h"

typedef struct section
{
    struct section *next;
    USHORT size;
    USHORT reserved;    /* for alignment */
    const struct section_class *class;
} SECTION;

#define DVBT2_STACKSIZE     (4*1024)
#define DVBT2_TASK_PRIORITY (155)
#define NUM_OF_SEARCH_TABLE_ENTRIES     (5)

OS_EVENT *f_t2_sem_mock;
BOOLEAN g_start_dvbt2_scan = FALSE;
static HDI_PL_SECTION_ACQUIRED_XT f_payload_nit;
static HDI_PL_SECTION_ACQUIRED_XT f_payload_sdta;
static BOOLEAN f_t2_mock_task_initialised = FALSE;
static ULONG    f_t2_si_table_flag = 0;
static PLP_INFO f_cunit_plp_info;
static DIGITAL_TUNE_TPS f_t2_mock_tps_info;
static ULONG dvbt2_stack[DVBT2_STACKSIZE/4];
DELIVERY_DESC search_table[NUM_OF_SEARCH_TABLE_ENTRIES];

void SHIM_FrontEndLocked(DIGITAL_TUNE_REQUEST *request_p);
void SHIM_FrontEndNotLocked(DIGITAL_TUNE_REQUEST *request_p);
STATUS DVBT2Mock_ProcessNITSection(void);
STATUS DVBT2Mock_ProcessSDTASection(void);
STATUS DVBT2Mock_CreateTask(void);
void DVBT2Mock_Task(void *pdata);
void SetNetworkConfigDVBT2(void);
void SetNetworkTableDVBT2(void);

void Setdvbt2Scan(void)
{
    g_start_dvbt2_scan = TRUE;
}

BOOLEAN Getdvbt2Scan(void)
{
    return g_start_dvbt2_scan;
}

void ReSetdvbt2Scan(void)
{
    g_start_dvbt2_scan = FALSE;
}

void StartScanDVBT2(void)
{
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "StartScanDVBT2", "StartScanDVBT2"));
    SetNetworkConfigDVBT2();
    SetNetworkTableDVBT2();
}

void SetNetworkConfigDVBT2(void)
{
    STATUS status = OK;
    NETWORK_SEARCH_CONFIG config = {0};

    config.tag = HOME_TS_PARAMS_TAG;
    config.type.home_ts_params.home_ts_search_table = NIT;
    config.type.home_ts_params.bat_nit_id = CLIENT_GetBroadcasterNetworkId();
    config.type.home_ts_params.linkage_type=INVALID_LINKAGE_TYPE;
    status = APISetNetworkSearchConfiguration(&config);

    memset(&config, 0, sizeof(NETWORK_SEARCH_CONFIG));

    config.tag = STEP_SCAN_TABLES_TAG;
    config.type.step_scan_tables = (STEP_SCAN_SELECT_TABLE_SDTA | STEP_SCAN_SELECT_TABLE_NIT);
    status |= APISetNetworkSearchConfiguration(&config);

        /* Set Config scan type */
    memset(&config, 0, sizeof(NETWORK_SEARCH_CONFIG));
    config.tag = STEP_SCAN_TYPE_TAG;
    config.type.config_scan_type = CONFIG_SCAN_TYPE_DVB_T2;
    status = APISetNetworkSearchConfiguration(&config);

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetNetworkConfigDVBT2", "status=%d", status));
}

void SetNetworkTableDVBT2(void)
{
    STATUS status = ERROR;
    USHORT index = 0;

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetNetworkTableDVBT2", "Entry"));

    for(index = 0 ; index < NUM_OF_SEARCH_TABLE_ENTRIES ; index++)
    {
        search_table[index].tag = T2_TERRESTRIAL_DELIVERY_TAG;
        search_table[index].network.t2_terrestrial.frequency = (0x3D39D3C + index);
        search_table[index].network.t2_terrestrial.bandwidth = DVB_BANDWIDTH_8MHZ;
        search_table[index].network.t2_terrestrial.plp_id = 0x8000;
        search_table[index].network.t2_terrestrial.siso_miso = 0;
        search_table[index].network.t2_terrestrial.guard_interval = 0;
        search_table[index].network.t2_terrestrial.transmission_mode = 0;
        search_table[index].network.t2_terrestrial.other_frequency_flag = 0;
    }
    status = APISetNetworkSearchTable (NUM_OF_SEARCH_TABLE_ENTRIES,&search_table);

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetNetworkTableDVBT2", "status=%d", status));
}

void StartMFNScanDVBT2(void)
{
    USHORT network_id = 0xa02f;
    ULONG num_of_delivery_desc = 0;;
    STATUS status = NOT_OK;
    DELIVERY_DESC *delivery_desc = NULL;
    USHORT index = 0;

    SetNetworkConfigDVBT2();

    status = APIGetNumberOfDeliveryDescriptors(network_id,T2_TERRESTRIAL_DELIVERY_TAG, &num_of_delivery_desc);
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "StartMFNScanDVBT2",
        "APIGetNumberOfDeliveryDescriptors num_of_delivery_desc=%d", num_of_delivery_desc));

    if(status == OK)
    {
        delivery_desc = malloc((sizeof(DELIVERY_DESC))* num_of_delivery_desc);

        if(delivery_desc != NULL)
        {
            for(index=0; index < num_of_delivery_desc ; index++)
            {
                delivery_desc[index].tag = T2_TERRESTRIAL_DELIVERY_TAG;
            }

            status = APIGetDeliveryDescriptors(network_id, delivery_desc, &num_of_delivery_desc);
            SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "StartMFNScanDVBT2",
                "APIGetDeliveryDescriptors status=%d", status));

            for(index=0; index < num_of_delivery_desc ; index++)
            {
                PrintDeliveryDescriptor(&delivery_desc[index]);
            }

            if(status == OK)
            {
                APISetNetworkSearchTable(num_of_delivery_desc, delivery_desc);
            }
            free(delivery_desc);
        }
    }
}

void GetT2AlternateFrequencies(void)
{
    SERVICE_REF transport_ref;
    DELIVERY_DESC delivery;
    USHORT num_of_freq = 0;
    ULONG freq_list[40] = {0};
    STATUS status = NOT_OK;
    USHORT index = 0;

    transport_ref.transport_stream_id = 0x01;
    transport_ref.original_network_id = 0xa02f;

    delivery.tag = DT_T2_TERRESTRIAL_DELIVERY_SYSTEM;
    delivery.network.t2_terrestrial.frequency = 0x3969440;
    delivery.network.t2_terrestrial.bandwidth = 0;
    delivery.network.t2_terrestrial.plp_id = 0x1;
    delivery.network.t2_terrestrial.siso_miso = 2;
    delivery.network.t2_terrestrial.guard_interval = 0x04;
    delivery.network.t2_terrestrial.transmission_mode = 2;
    delivery.network.t2_terrestrial.other_frequency_flag = 1;

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetT2AlternateFrequencies","IN", status));
    PrintDeliveryDescriptor(&delivery);
    status = GetFreqListForCurrentDelivery(&transport_ref, &delivery, &num_of_freq, freq_list);
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetT2AlternateFrequencies","status=%d num_of_freq=%d", status, num_of_freq));

    for(index = 0 ; index < num_of_freq ; index++)
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetT2AlternateFrequencies","freq_list[%d]=0x%x",index, freq_list[index]));
    }

}

HDI_STATUS DVBT2Mock_HDIRequestDigitalLockXt(DEVICE_NO device_no, DIGITAL_TUNE_REQUEST *request_p)
{
    HDI_STATUS status = OK;
    UBYTE err;

    if(request_p != NULL)
    {
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DVBT2Mock_HDIRequestDigitalLockXt", "Tune Requested"));

        if((request_p->digital_type.dvb_t2_request->frequency == 0x38a5f40) &&
           (request_p->digital_type.dvb_t2_request->bandwidth == BANDWIDTH_8MHZ))
        {
            SHIM_FrontEndLocked(request_p);
        }
        else
        {
            SHIM_FrontEndNotLocked(request_p);
        }
    }
    return status;
}


void SHIM_FrontEndLocked(DIGITAL_TUNE_REQUEST *request_p)
{
    HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT f_locked_payload;

    f_locked_payload.xconnection = GetCommonXconnectionNumber();
    f_locked_payload.tag = request_p->digital_type.dvb_t2_request->tune_request;

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SHIM_FrontEndLocked", "payload.tag=%d HDI_EV_DIGITAL_TUNE_FRONT_END_LOCKED_XT", f_locked_payload.tag));
    OSQPostToCore(HDI_EV_DIGITAL_TUNE_FRONT_END_LOCKED_XT, &f_locked_payload,
          (USHORT)sizeof(HDI_PL_DIGITAL_TUNE_FRONT_END_LOCKED_XT));
}

void SHIM_FrontEndNotLocked(DIGITAL_TUNE_REQUEST *request_p)
{
    HDI_PL_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT f_notlocked_payload;

    f_notlocked_payload.xconnection = GetCommonXconnectionNumber();
    f_notlocked_payload.tag = request_p->digital_type.dvb_t2_request->tune_request;

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SHIM_FrontEndNotLocked", "payload.tag=%d HDI_EV_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT", f_notlocked_payload.tag));
    OSQPostToCore(HDI_EV_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT, &f_notlocked_payload,
          (USHORT)sizeof(HDI_PL_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT));
}

HDI_STATUS DVBT2Mock_HDIGetDigitalTunePlpListXt(DIGITAL_TUNE_MODE mode,
                                        DEVICE_NO device_no,
                                        DIGITAL_LOCK_STATUS * digital_status_p,
                                        PLP_INFO * plp_info_p)
{
    HDI_STATUS status = NOT_OK;
    if(mode == DVB_T2_TERRESTRIAL)
    {
        *digital_status_p = DIGITAL_FRONT_END_LOCKED;

        f_cunit_plp_info.num_plp = 1;
        f_cunit_plp_info.num_common_plp = 0;
        f_cunit_plp_info.plp_ids[0] = 0x1;

        memcpy(plp_info_p, &f_cunit_plp_info, sizeof(PLP_INFO));
        status = OK;
    }

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DVBT2Mock_HDIGetDigitalTunePlpListXt", "status=%d", status));
    return status;
}

HDI_STATUS DVBT2Mock_HDIGetDigitalTuneTpsXt(DIGITAL_TUNE_MODE mode,
                                         DEVICE_NO device_no,
                                         DIGITAL_TUNE_TPS *tps_info_p)
{
    HDI_STATUS status = NOT_OK;
    if(mode == DVB_T2_TERRESTRIAL)
    {
        f_t2_mock_tps_info.mode = DVB_T2_TERRESTRIAL;

        f_t2_mock_tps_info.tps.dvbt2.io_mode = SISO;
        f_t2_mock_tps_info.tps.dvbt2.guard = 4;
        f_t2_mock_tps_info.tps.dvbt2.carrier_mode = TWO_K_OFDM;
        f_t2_mock_tps_info.tps.dvbt2.papr_mode = PAPR_AUTO;
        f_t2_mock_tps_info.tps.dvbt2.pilot =   PILOT_AUTO;
        f_t2_mock_tps_info.tps.dvbt2.ext_carrier = CARRIER_MODE_NORMAL;
        f_t2_mock_tps_info.tps.dvbt2.cell_id = 0;
        f_t2_mock_tps_info.tps.dvbt2.const_rotation = CONSTELLATION_AUTO;
        f_t2_mock_tps_info.tps.dvbt2.plp_type = TUNER_TPS_DVBT2_PLP_TYPE_AUTO;
        f_t2_mock_tps_info.tps.dvbt2.plp_id = 1;

        memcpy(tps_info_p, &f_t2_mock_tps_info, sizeof(DIGITAL_TUNE_TPS));
        status = OK;
    }
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DVBT2Mock_HDIGetDigitalTuneTpsXt", "status=%d", status));
    return status;
}

HDI_STATUS DVBT2Mock_HDIRequestSectionAcquisitionXt(DEVICE_NO          device_no,
                                        SUB_TABLE_PARAMS   *sub_table_filter_params_p,
                                        ACQUISITION_PARAMS *acquisition_filter_params_p,
                                        USHORT             event_qualifier,
                                        TAG                request_tag,
                                        TAG                *acquisition_tag_p)
{
    STATUS status = NOT_OK;

    device_no = device_no;
    acquisition_filter_params_p = acquisition_filter_params_p;
    acquisition_tag_p = acquisition_tag_p;

    if(acquisition_filter_params_p->pid == 0x10) /*NIT pid*/
    {
        f_payload_nit.request_tag = request_tag;
        f_payload_nit.event_qualifier = event_qualifier;

        DVBT2_SET_STATUS(f_t2_si_table_flag, DVBT2_MOCK_NIT);
        status = OSSemPost(f_t2_sem_mock);
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DVBT2Mock_HDIRequestSectionAcquisitionXt", "NIT request status=%d", status));
    }

    if(acquisition_filter_params_p->pid == 0x11) /*SDT pid*/
    {
        f_payload_sdta.request_tag = request_tag;
        f_payload_sdta.event_qualifier = event_qualifier;

        DVBT2_SET_STATUS(f_t2_si_table_flag, DVBT2_MOCK_SDTA);
        status = OSSemPost(f_t2_sem_mock);
        SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DVBT2Mock_HDIRequestSectionAcquisitionXt", "SDTA request status=%d", status));
    }

    return status;
}

STATUS DVBT2Mock_ProcessNITSection(void)
{
    SECTION *section_tag = NULL;
    STATUS status = NOT_OK;
    UBYTE *section_data_pointer = NULL;

    /*copy section1 of NIT*/
    if(COREGetSectionBuffer(sizeof(nit_section1), &section_data_pointer, &section_tag) == OK)
    {
        memcpy(section_data_pointer, (const void *)nit_section1, sizeof(nit_section1));
        status = OK;
    }

    f_payload_nit.section_buffer_id = section_tag;
    f_payload_nit.xconnection = GetCommonXconnectionNumber();

    status = OSQPostToCore(HDI_EV_SECTION_ACQUIRED_XT,
                        (void *)&f_payload_nit,
                        sizeof(f_payload_nit));

    /*copy section2s of NIT*/
    if(COREGetSectionBuffer(sizeof(nit_section2), &section_data_pointer, &section_tag) == OK)
    {
        memcpy(section_data_pointer, (const void *)nit_section2, sizeof(nit_section2));
        status = OK;
    }

    f_payload_nit.section_buffer_id = section_tag;

    status = OSQPostToCore(HDI_EV_SECTION_ACQUIRED_XT,
                        (void *)&f_payload_nit,
                        sizeof(f_payload_nit));

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DVBT2Mock_ProcessNITSection", "status=%d", status));
    return status;
}

STATUS DVBT2Mock_ProcessSDTASection(void)
{
    SECTION *section_tag = NULL;
    STATUS status = NOT_OK;
    UBYTE *section_data_pointer = NULL;

    /*copy section1 of SDTA*/
    if(COREGetSectionBuffer(sizeof(sdta_section1), &section_data_pointer, &section_tag) == OK)
    {
        memcpy(section_data_pointer, (const void *)sdta_section1, sizeof(sdta_section1));
        status = OK;
    }

    f_payload_sdta.section_buffer_id = section_tag;
    f_payload_sdta.xconnection = GetCommonXconnectionNumber();

    status = OSQPostToCore(HDI_EV_SECTION_ACQUIRED_XT,
                        (void *)&f_payload_sdta,
                        sizeof(f_payload_sdta));

    /*copy section2 of SDTA*/
    if(COREGetSectionBuffer(sizeof(sdta_section2), &section_data_pointer, &section_tag) == OK)
    {
        memcpy(section_data_pointer, (const void *)sdta_section2, sizeof(sdta_section2));
        status = OK;
    }

    f_payload_sdta.section_buffer_id = section_tag;

    status = OSQPostToCore(HDI_EV_SECTION_ACQUIRED_XT,
                        (void *)&f_payload_sdta,
                        sizeof(f_payload_sdta));

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DVBT2Mock_ProcessSDTASection", "status=%d", status));
    return status;
}

void DVBT2Mock_Init(void)
{
    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DVBT2Mock_Init", ""));

    if(f_t2_mock_task_initialised == FALSE)
    {
        DVBT2Mock_CreateTask();
        f_t2_mock_task_initialised = TRUE;
    }
}

STATUS DVBT2Mock_CreateTask(void)
{
    OS_STATUS os_status;
    STATUS status = NOT_OK;

	f_t2_sem_mock = OSSemCreate(0);

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DVBT2Mock_CreateTask", ""));

    os_status = OSAddTask(DVBT2Mock_Task, DVBT2_TASK_PRIORITY, dvbt2_stack, DVBT2_STACKSIZE);
//  if(os_status == OS_NO_ERROR)

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DVBT2Mock_CreateTask", "os_status=%d", os_status));
    return status;
}

void DVBT2Mock_Task(void *pdata)
{
    UBYTE err;
    ULONG task_event = 0;

    SCAN_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DVBT2Mock_Task", ""));

    for(;;)
    {

	    OSSemPend(f_t2_sem_mock,  0, err);
    	if(DVBT2_STATUS_SET(f_t2_si_table_flag, DVBT2_MOCK_NIT))
        {
    		DVBT2_RESET_STATUS(f_t2_si_table_flag, DVBT2_MOCK_NIT);
    		DVBT2Mock_ProcessNITSection();
    	}

        if(DVBT2_STATUS_SET(f_t2_si_table_flag, DVBT2_MOCK_SDTA))
        {
            DVBT2_RESET_STATUS(f_t2_si_table_flag, DVBT2_MOCK_SDTA);
            DVBT2Mock_ProcessSDTASection();
        }

    }
}

