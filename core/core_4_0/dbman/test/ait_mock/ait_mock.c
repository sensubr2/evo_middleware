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
*  Project Name        :AIT CUNIT
*  Task/Module Name    :AIT MOCK API Implementation
*  File Name           :ait_mock.c
*  Author              :Tuttu Sunny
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
#include "api_ait.h"
#include "apirtc.h"

/* Intermodule includes */
#include "coretask.h"
#include "ca_core.h"
#include "database.h"
#include "rtc.h"
#include "coredbg.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "dvb.h"

/* AIT Mock includes */
#include "ait_mock.h"
#include "ait_mock_data.h"
#include "ait_test_internal.h"

/* GLOBAL VARIABLE DECLERATIONS */
USHORT  g_table_ctrl_flags = 0x0; /* PMT and AIT Table acquisition and delivery control flags */
USHORT  g_ait_mock_events = 0x0; /* AIT MOCK Events Flags */

OS_EVENT *AIT_TEST_EV_QUEUE;

/* Semaphores */
OS_EVENT *g_ait_start_cunit_sem; /* Semaphore which triggers the cunit to run */
OS_EVENT *g_ait_mock_cunit_sem; /* Signalling semaphore on the events received in the Mock Application */

/* Macro Declarations */
#define AIT_TEST_QUEUE_SIZE     (20)
#define AIT_TEST_STACK_SIZE     (2048)
#define AIT_PRIORITY            (224)

/* STATIC VARIABLE DECLERATIONS */
static SUB_TABLE_PARAMS f_pmt_mock_st_fil_params;
static ACQUISITION_PARAMS f_pmt_mock_acq_filt_params;
static HDI_PL_SECTION_ACQUIRED_XT f_payload_pmt;
static BOOLEAN f_got_pmt_payload = FALSE;
static BOOLEAN f_ait_mock_appmanager_initialized = FALSE;      /* used for init of ait Mock AppManager */
static void *ait_test_queue[AIT_TEST_QUEUE_SIZE];
static ULONG ait_test_stack[AIT_TEST_STACK_SIZE / 4];

/* STATIC FUNCTION DECLERATIONS */
static void AIT_Mock_AppManager_Task(void *pdata);
static STATUS AIT_Mock_AppManager_Task_Create(void);
static void AitMock_UpdateVersionNumber(UBYTE *section_data, USHORT section_data_len, BOOLEAN update_ait_ver_also);
static STATUS CreateAITSection(SECTION **section, UBYTE *section_data, USHORT section_data_len);

/* GLOBAL FUNCTION IMPLEMENTATIONS */
/*******************************************************************************
 *
 *  Function Name : AITMock_HDIRequestMockAITSectionAcquisitionXt
 *  Description   : This function Mocks the HDIRequestSectionAcquisitionXt function
 *                  for AIT table acquisition and posts the AIT section to DBMAN.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
HDI_STATUS AITMock_HDIRequestMockAITSectionAcquisitionXt(DEVICE_NO device_no,
                                          SUB_TABLE_PARAMS *sub_table_filter_params_p,
                                          ACQUISITION_PARAMS *acquisition_filter_params_p,
                                          USHORT event_qualifier,
                                          TAG request_tag,
                                          TAG *acquisition_tag_p,
                                          XCONNECTION xconnection)
{
    STATUS status = NOT_OK;

    device_no = device_no; /* pclint 715 */
    acquisition_filter_params_p = acquisition_filter_params_p; /* pclint 715 */
    acquisition_tag_p = acquisition_tag_p; /* pclint 715 */
    if(!AIT_STATUS_SET(g_table_ctrl_flags, GROUND_AIT))
    {

        if(AIT_STATUS_SET(g_table_ctrl_flags, MUL_SEC_AIT))
        {
            status = AITMock_SendNewVersionAIT(event_qualifier,
                                                request_tag,
                                                xconnection,
                                                AIT_MULTIPLE_SECTION);
        }
        else if(AIT_STATUS_SET(g_table_ctrl_flags, NO_APP_DESC_AIT))
        {
            status = AITMock_SendNewVersionAIT(event_qualifier,
                                                request_tag,
                                                xconnection,
                                                AIT_NO_APP_DESC_SECTION);
        }
        else if(AIT_STATUS_SET(g_table_ctrl_flags, NO_APP_NAME_DESC_AIT))
        {
            status = AITMock_SendNewVersionAIT(event_qualifier,
                                                request_tag,
                                                xconnection,
                                                AIT_NO_APP_NAME_DESC_SECTION);
        }
        else if(AIT_STATUS_SET(g_table_ctrl_flags, NO_TP_DESC_AIT))
        {
            status = AITMock_SendNewVersionAIT(event_qualifier,
                                                request_tag,
                                                xconnection,
                                                AIT_NO_TP_DESC_SECTION);
        }
        else
        {
            if(sub_table_filter_params_p->table_id_extension_1 == (USHORT)DVB_BROADCAST_APPLICATION)
            {
                status = AITMock_SendNewVersionAIT(event_qualifier,
                                                    request_tag,
                                                    xconnection,
                                                    AIT_SINGLE_SECTION);
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                          INS_FILE_LINE,
                          "AITMock_HDIRequestMockAITSectionAcquisitionXt",
                          "AIT APPLICATION_TYPE is 0x%x TABLE WILL NOT BE OBTAINED",
                          sub_table_filter_params_p->table_id_extension_1));
            }
        }
    }
    else
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                  INS_FILE_LINE,
                  "AITMock_HDIRequestMockAITSectionAcquisitionXt",
                  "AIT GROUNDED, TABLE WILL NOT OBTAINED"));
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : AITMock_SendNewVersionAIT
 *  Description   : AIT Mock api which posts the AIT section to DBMAN.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS AITMock_SendNewVersionAIT(USHORT event_qualifier,
                                            TAG request_tag,
                                            XCONNECTION xconnection,
                                            UBYTE ait_type)
{
    STATUS status = NOT_OK;
    SECTION *mock_section_data;
    HDI_PL_SECTION_ACQUIRED_XT payload;


    payload.event_qualifier = event_qualifier;
    payload.request_tag = request_tag;
    payload.xconnection = xconnection;
    switch(ait_type)
    {
        case AIT_SINGLE_SECTION:
            AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        "AITMock_SendNewVersionAIT",
                        "AIT_SINGLE_SECTION Section Creation.."));
            AitMock_UpdateVersionNumber(ait_sec, sizeof(ait_sec), FALSE);
            if((status = CreateAITSection(&mock_section_data, ait_sec, sizeof(ait_sec))) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "CreateAITSection",
                            "Section Creation failed with %u",
                            status));
                return(status);
            }
            payload.section_buffer_id = mock_section_data;
            AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        "AITMock_HDIRequestMockAITSectionAcquisitionXt",
                        "Posting message HDI_EV_SECTION_ACQUIRED_XT to DBM_EV_QUEUE "));
            status = OSQPostToCore(HDI_EV_SECTION_ACQUIRED_XT,
                                    (void *)&payload,
                                    sizeof(payload));
            if(status != OS_NO_ERR)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            "OSQPost",
                            "Posting Mock Section failed with %u",
                            status));
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            "OSQPost",
                            "Posting Section Success"));
                status = OK;
            }
            break;
    case AIT_MULTIPLE_SECTION:
            AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        "AITMock_SendNewVersionAIT",
                        "AIT_MULTIPLE_SECTION 1 Section Creation.."));
            AitMock_UpdateVersionNumber(ait_sec_1, sizeof(ait_sec_1), FALSE);
            if((status = CreateAITSection(&mock_section_data, ait_sec_1, sizeof(ait_sec_1))) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "CreateAITSection",
                            "AIT_MULTIPLE_SECTION 1 Section Creation failed with %u",
                            status));
                return(status);
            }
            payload.section_buffer_id = mock_section_data;
            AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        "AITMock_HDIRequestMockAITSectionAcquisitionXt",
                        "Posting message HDI_EV_SECTION_ACQUIRED_XT to DBM_EV_QUEUE "));
            status = OSQPostToCore(HDI_EV_SECTION_ACQUIRED_XT,
                                    (void *)&payload,
                                    sizeof(payload));
            if(status != OS_NO_ERR)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            "OSQPost",
                            "Posting Mock Section 1 failed with %u",
                            status));
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            "OSQPost",
                            "Posting Section 1 Success"));
                status = OK;
            }
            AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        "AITMock_SendNewVersionAIT",
                        "AIT_MULTIPLE_SECTION 2 Section Creation.."));
            AitMock_UpdateVersionNumber(ait_sec_2, sizeof(ait_sec_2), FALSE);
            if((status = CreateAITSection(&mock_section_data, ait_sec_2, sizeof(ait_sec_2))) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "CreateAITSection",
                            "Section Creation 2 failed with %u",
                            status));
                return(status);
            }
            payload.section_buffer_id = mock_section_data;
            AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        "AITMock_HDIRequestMockAITSectionAcquisitionXt",
                        "Posting message HDI_EV_SECTION_ACQUIRED_XT to DBM_EV_QUEUE "));
            status = OSQPostToCore(HDI_EV_SECTION_ACQUIRED_XT,
                                    (void *)&payload,
                                    sizeof(payload));
            if(status != OS_NO_ERR)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            "OSQPost",
                            "Posting Mock Section 2 failed with %u",
                            status));
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            "OSQPost",
                            "Posting Section 2 Success"));
                status = OK;
            }
            AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        "AITMock_SendNewVersionAIT",
                        "AIT_MULTIPLE_SECTION 3 Section Creation.."));
            AitMock_UpdateVersionNumber(ait_sec_3, sizeof(ait_sec_3), FALSE);
            if((status = CreateAITSection(&mock_section_data, ait_sec_3, sizeof(ait_sec_3))) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "CreateAITSection",
                            "AIT_MULTIPLE_SECTION 3 Section Creation failed with %u",
                            status));
                return(status);
            }
            payload.section_buffer_id = mock_section_data;
            AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        "AITMock_HDIRequestMockAITSectionAcquisitionXt",
                        "Posting message HDI_EV_SECTION_ACQUIRED_XT to DBM_EV_QUEUE "));
            status = OSQPostToCore(HDI_EV_SECTION_ACQUIRED_XT,
                                    (void *)&payload,
                                    sizeof(payload));
            if(status != OS_NO_ERR)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            "OSQPost",
                            "Posting Mock Section 3 failed with %u",
                            status));
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            "OSQPost",
                            "Posting Section 3 Success"));
                status = OK;
            }
            break;
    case AIT_NO_APP_DESC_SECTION:
            AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        "AITMock_SendNewVersionAIT",
                        "AIT_NO_APP_DESC_SECTION Section Creation.."));
            AitMock_UpdateVersionNumber(ait_sec_no_app_desc, sizeof(ait_sec_no_app_desc), FALSE);
            if((status = CreateAITSection(&mock_section_data, ait_sec_no_app_desc, sizeof(ait_sec_no_app_desc))) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "CreateAITSection",
                            "Section Creation failed with %u",
                            status));
                return(status);
            }
            payload.section_buffer_id = mock_section_data;
            AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        "AITMock_HDIRequestMockAITSectionAcquisitionXt",
                        "Posting message HDI_EV_SECTION_ACQUIRED_XT to DBM_EV_QUEUE "));
            status = OSQPostToCore(HDI_EV_SECTION_ACQUIRED_XT,
                                    (void *)&payload,
                                    sizeof(payload));
            if(status != OS_NO_ERR)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            "OSQPost",
                            "Posting Mock Section failed with %u",
                            status));
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            "OSQPost",
                            "Posting Section Success"));
                status = OK;
            }
            break;
    case AIT_NO_APP_NAME_DESC_SECTION:
            AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        "AITMock_SendNewVersionAIT",
                        "AIT_NO_APP_NAME_DESC_SECTION Section Creation.."));
            AitMock_UpdateVersionNumber(ait_sec_no_app_name_desc, sizeof(ait_sec_no_app_name_desc), FALSE);
            if((status = CreateAITSection(&mock_section_data, ait_sec_no_app_name_desc, sizeof(ait_sec_no_app_name_desc))) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "CreateAITSection",
                            "Section Creation failed with %u",
                            status));
                return(status);
            }
            payload.section_buffer_id = mock_section_data;
            AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        "AITMock_HDIRequestMockAITSectionAcquisitionXt",
                        "Posting message HDI_EV_SECTION_ACQUIRED_XT to DBM_EV_QUEUE "));
            status = OSQPostToCore(HDI_EV_SECTION_ACQUIRED_XT,
                                    (void *)&payload,
                                    sizeof(payload));
            if(status != OS_NO_ERR)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            "OSQPost",
                            "Posting Mock Section failed with %u",
                            status));
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            "OSQPost",
                            "Posting Section Success"));
                status = OK;
            }
            break;
    case AIT_NO_TP_DESC_SECTION:
            AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        "AITMock_SendNewVersionAIT",
                        "AIT_NO_TP_DESC_SECTION Section Creation.."));
            AitMock_UpdateVersionNumber(ait_sec_no_tp_desc, sizeof(ait_sec_no_tp_desc), FALSE);
            if((status = CreateAITSection(&mock_section_data, ait_sec_no_tp_desc, sizeof(ait_sec_no_tp_desc))) != OK)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "CreateAITSection",
                            "Section Creation failed with %u",
                            status));
                return(status);
            }
            payload.section_buffer_id = mock_section_data;
            AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        "AITMock_HDIRequestMockAITSectionAcquisitionXt",
                        "Posting message HDI_EV_SECTION_ACQUIRED_XT to DBM_EV_QUEUE "));
            status = OSQPostToCore(HDI_EV_SECTION_ACQUIRED_XT,
                                    (void *)&payload,
                                    sizeof(payload));
            if(status != OS_NO_ERR)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            "OSQPost",
                            "Posting Mock Section failed with %u",
                            status));
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            "OSQPost",
                            "Posting Section Success"));
                status = OK;
            }
        break;
    default:
        break;
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : AITMock_HDIRequestSectionAcquisitionXt
 *  Description   : Mock api for HDIRequestSectionAcquisitionXt.
 *                  Once AIT CUNIT is enabled, all the calls will be routed through
 *                  this Mock API.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
HDI_STATUS AITMock_HDIRequestSectionAcquisitionXt(DEVICE_NO device_no,
                                          SUB_TABLE_PARAMS *sub_table_filter_params_p,
                                          ACQUISITION_PARAMS *acquisition_filter_params_p,
                                          USHORT event_qualifier,
                                          TAG request_tag,
                                          TAG *acquisition_tag_p,
                                          XCONNECTION xconnection)
{
    HDI_STATUS hdi_status;

    switch(sub_table_filter_params_p->table_id)
    {
        case TID_AIT:
            hdi_status = AITMock_HDIRequestMockAITSectionAcquisitionXt(device_no,
                                                        sub_table_filter_params_p,
                                                        acquisition_filter_params_p,
                                                        event_qualifier,
                                                        request_tag,
                                                        acquisition_tag_p,
                                                        xconnection);
            break;
        case TID_PMT:
            hdi_status = AITMock_HDIRequestMockPMTSectionAcquisitionXt(device_no,
                                                        sub_table_filter_params_p,
                                                        acquisition_filter_params_p,
                                                        event_qualifier,
                                                        request_tag,
                                                        acquisition_tag_p,
                                                        xconnection);
            break;
        default:
            hdi_status = HDIRequestSectionAcquisitionXt(device_no,
                                        sub_table_filter_params_p,
                                        acquisition_filter_params_p,
                                        event_qualifier,
                                        request_tag,
                                        acquisition_tag_p);
            break;
    }
    return(hdi_status);
}

/*******************************************************************************
 *
 *  Function Name : AITMock_HDIRequestMockPMTSectionAcquisitionXt
 *  Description   : Mock API for posting Mock PMT section to DBMAN.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
HDI_STATUS AITMock_HDIRequestMockPMTSectionAcquisitionXt(DEVICE_NO device_no,
                                          SUB_TABLE_PARAMS *sub_table_filter_params_p,
                                          ACQUISITION_PARAMS *acquisition_filter_params_p,
                                          USHORT event_qualifier,
                                          TAG request_tag,
                                          TAG *acquisition_tag_p,
                                          XCONNECTION xconnection)
{
    HDI_STATUS hdi_status = OK;
    static UBYTE once = 0;

    f_pmt_mock_st_fil_params.table_id = sub_table_filter_params_p->table_id;
    f_pmt_mock_st_fil_params.sub_table_id_mask = sub_table_filter_params_p->sub_table_id_mask;
    f_pmt_mock_st_fil_params.table_id_extension_1 = sub_table_filter_params_p->table_id_extension_1;
    f_pmt_mock_st_fil_params.table_id_extension_2 = sub_table_filter_params_p->table_id_extension_2;
    f_pmt_mock_st_fil_params.table_id_extension_3 = sub_table_filter_params_p->table_id_extension_3;

    f_pmt_mock_acq_filt_params.pid = acquisition_filter_params_p->pid;
    f_pmt_mock_acq_filt_params.acquisition_mask = acquisition_filter_params_p->acquisition_mask;
    f_pmt_mock_acq_filt_params.first_section_number = acquisition_filter_params_p->first_section_number;
    f_pmt_mock_acq_filt_params.last_section_number = acquisition_filter_params_p->last_section_number;
    f_pmt_mock_acq_filt_params.version_number = acquisition_filter_params_p->version_number;

    f_payload_pmt.event_qualifier = event_qualifier;
    f_payload_pmt.request_tag = request_tag;
    f_payload_pmt.xconnection = xconnection;
    f_got_pmt_payload = TRUE;

    if(!AIT_STATUS_SET(g_table_ctrl_flags, GROUND_PMT))
    {
        if ((hdi_status = HDIRequestSectionAcquisitionXt(device_no,
                                                            sub_table_filter_params_p,
                                                            acquisition_filter_params_p,
                                                            event_qualifier,
                                                            request_tag,
                                                            acquisition_tag_p)) != OK)
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AITMock_HDIRequestMockPMTSectionAcquisitionXt",
                        "T-err: T%d S=%d",
                        TID_PMT,
                        hdi_status));
        }
        else if(!once)
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        "AITMock_HDIRequestMockPMTSectionAcquisitionXt",
                        "HDIRequestSectionAcquisitionXt Success... Posting Semaphore g_ait_start_cunit_sem"));
            OSSemPost(g_ait_start_cunit_sem);
            once++;
        }
    }
    else
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                INS_FILE_LINE,
                "AITMock_HDIRequestMockPMTSectionAcquisitionXt",
                "PMT GROUNDED"));
        /* If you want to redirect the filter collection do it now */
        if(AIT_STATUS_SET(g_table_ctrl_flags, REDIRECT_PMT))
        {
            sub_table_filter_params_p->table_id_extension_1 = 0;
            if ((hdi_status = HDIRequestSectionAcquisitionXt(device_no,
                                sub_table_filter_params_p,
                                acquisition_filter_params_p,
                                event_qualifier,
                                request_tag,
                                acquisition_tag_p)) != OK)
            {
                 AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "AITMock_HDIRequestMockPMTSectionAcquisitionXt",
                            "Service_id set to 0 T-err: T%d S=%d",
                            TID_PMT,
                            hdi_status));
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                          INS_FILE_LINE,
                          "AITMock_HDIRequestMockPMTSectionAcquisitionXt",
                          "Service_id set to 0 Success..."));
            }
        }
    }
    return(hdi_status);
}

/*******************************************************************************
 *
 *  Function Name : AITMock_SendNewVersionPMT
 *  Description   : Posts the Mock PMT Sections to the DBMAN.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS AITMock_SendNewVersionPMT(UBYTE pmt_type)
{
    STATUS status = NOT_OK;
    SECTION *mock_section_data = NULL;

    if(f_got_pmt_payload)
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
        INS_FILE_LINE,
        "AITMock_SendNewVersionPMT",
        "Section Creation.."));

        switch(pmt_type)
        {
            case PMT_WITH_AIT_INFO:
                AitMock_UpdateVersionNumber(ait_pmt_sec, sizeof(ait_pmt_sec), TRUE);
                if((status = CreateAITSection(&mock_section_data, ait_pmt_sec, sizeof(ait_pmt_sec))) != OK)
                {
                    AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                                INS_FILE_LINE,
                                "CreateAITSection",
                                "Section Creation failed with %u",
                                status));
                    return(status);
                }
                break;
            case PMT_WITHOUT_AIT_INFO:
                AitMock_UpdateVersionNumber(pmt_sec, sizeof(pmt_sec), FALSE);
                if((status = CreateAITSection(&mock_section_data, pmt_sec, sizeof(pmt_sec))) != OK)
                {
                    AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                                INS_FILE_LINE,
                                "CreateAITSection",
                                "Section Creation failed with %u",
                                status));
                    return(status);
                }
                break;
            case PMT_WITH_AIT_INFO_VER_CHANGE:
                AitMock_UpdateVersionNumber(ait_pmt_sec, sizeof(ait_pmt_sec), TRUE);
                if((status = CreateAITSection(&mock_section_data, ait_pmt_sec, sizeof(ait_pmt_sec))) != OK)
                {
                    AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                                INS_FILE_LINE,
                                "CreateAITSection",
                                "Section Creation failed with %u",
                                status));
                    return(status);
                }
                break;
            case PMT_WITH_AIT_INFO_PID_CHANGE:
                ait_pmt_sec[sizeof(ait_pmt_sec) - 21] = 0x22;
                AitMock_UpdateVersionNumber(ait_pmt_sec, sizeof(ait_pmt_sec), FALSE);
                if((status = CreateAITSection(&mock_section_data, ait_pmt_sec, sizeof(ait_pmt_sec))) != OK)
                {
                    AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                                INS_FILE_LINE,
                                "CreateAITSection",
                                "Section Creation failed with %u",
                                status));
                    return(status);
                }
                break;
            case PMT_WITH_AIT_INFO_NO_VER_CHANGE:
                AitMock_UpdateVersionNumber(ait_pmt_sec, sizeof(ait_pmt_sec), FALSE);
                if((status = CreateAITSection(&mock_section_data, ait_pmt_sec, sizeof(ait_pmt_sec))) != OK)
                {
                    AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                                INS_FILE_LINE,
                                "CreateAITSection",
                                "Section Creation failed with %u",
                                status));
                    return(status);
                }
                break;
            default:
                break;
        }
        f_payload_pmt.section_buffer_id = mock_section_data;
        AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                    INS_FILE_LINE,
                    "AITMock_SendNewVersionPMT",
                    "Posting message HDI_EV_SECTION_ACQUIRED_XT to DBM_EV_QUEUE \n"));

        status = OSQPostToCore(HDI_EV_SECTION_ACQUIRED_XT,
                                (void *)&f_payload_pmt,
                                sizeof(f_payload_pmt));
        if(status != OS_NO_ERR)
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        "OSQPost",
                        "Posting Mock Section failed with %u",
                        status));
        }
        else
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        "AITMock_SendNewVersionPMT",
                        "Posting Mock Section Success"));
            status = OK;
        }
    }
    else
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_WARNING,
            INS_FILE_LINE,
            "AITMock_SendNewVersionPMT",
            "Posting Mock Section failed, since f_got_pmt_payload not set"));
    }
    return(status);
}

/*****************************************************************************
 * Function Name :  AIT_Mock_AppManagerInit
 *
 * Description   :  Initialize AIT Mock Task
 *
 * Return        :  none
 *
 * Param         :  none
 *
 *****************************************************************************/
void AIT_Mock_AppManagerInit(void)
{
    STATUS       status = NOT_OK;

    AIT_CUNIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AIT_Mock_AppManagerInit",
        "AIT_Mock_AppManager_Task_Create()"));
    if(f_ait_mock_appmanager_initialized == FALSE)
    {
        /* create AIT_Mock_AppManager task */
        status = AIT_Mock_AppManager_Task_Create();
    }
    if(OK == status)
    {
        f_ait_mock_appmanager_initialized = TRUE;
    }
}

/*****************************************************************************
 * Function Name :  AIT_Mock_AppManager_Task_Create
 *
 * Description   :  create Mock AppManager task.
 *
 * Return        :  OK - success
 *
 * Param         :  none
 *
 *****************************************************************************/
static STATUS AIT_Mock_AppManager_Task_Create(void)
{
    STATUS       status = NOT_OK;
    OS_STATUS os_status;

    AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "AIT_Mock_AppManager_Task_Create",
                "OSQCreate()"));

    AIT_TEST_EV_QUEUE = OSQCreate(ait_test_queue, AIT_TEST_QUEUE_SIZE);

    g_ait_mock_cunit_sem = OSSemCreate(0);
    g_ait_start_cunit_sem = OSSemCreate(0);

    if((os_status = OSAddTask(AIT_Mock_AppManager_Task, AIT_PRIORITY,
                 ait_test_stack, AIT_TEST_STACK_SIZE)) == OS_NO_ERR)
    {
        /* Success */
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_Mock_AppManager_Task_Create",
                    "OSAddTask() success"));
        status = OK;
    }
    else {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
        INS_FILE_LINE,
        "AIT_Mock_AppManager_Task_Create",
        "OSAddTask() failed with %d",
        os_status));
    }
    return (status);
}

/*****************************************************************************
 * Function Name :  AIT_Mock_AppManager_Task
 *
 * Description   :  Mocks the Application Manager Task.
 *
 * Return        :  none
 *
 * Param         :  *payload - payload
 *
 *****************************************************************************/
static void AIT_Mock_AppManager_Task(void *pdata)
{
    UBYTE                   err;
    ULONG                   task_event;
    OSMsg                   *msg;
    void                    *payload;
    PL_AIT_STATUS *ait_status_pl;
    PL_AIT_ACQUISITION_ERROR *ait_err_pl;
    PL_NEW_AIT_SUB_TABLE *new_ait_pl;

    pdata = pdata; /* pc lint 715 */

    AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "AIT_Mock_AppManager_Task",
                "success"));

    if(AIT_STATUS_SET(g_ait_mock_events, AIT_ST_PRESENT_EV))
    {
        AIT_RESET_ALL(g_ait_mock_events);
    }

    for(;;)
    {

        msg = OSQPend(AIT_TEST_EV_QUEUE, 0, &err);
        task_event = msg->msg_ev;
        payload = msg->msg_pl;

        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_Mock_AppManager_Task",
                    "After OSQPend()"));

        switch (task_event)
        {
            case EV_AIT_STATUS:
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "AIT_Mock_AppManager_Task",
                            "!!! EV_AIT_STATUS  Received !!!"));

                 ait_status_pl = (PL_AIT_STATUS *)payload;

                 AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                             INS_FILE_LINE,
                             "AIT_Mock_AppManager_Task",
                             "Application Type = 0x%x , SUB_TABLE Status = %d",
                             ait_status_pl->application_type,
                             ait_status_pl->status));

                if(ait_status_pl->status == AIT_SUB_TABLE_NOT_PRESENT)
                {
                    AIT_SET_STATUS(g_ait_mock_events, AIT_ST_NOT_PRESENT_EV);

                    /* Only for AIT_SUB_TABLE_NOT_PRESENT post the semaphore */
                    AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "AIT_Mock_AppManager_Task",
                                "SEM POST g_ait_mock_cunit_sem"));

                    OSSemPost(g_ait_mock_cunit_sem);
                }
                else if(ait_status_pl->status == AIT_SUB_TABLE_PRESENT)
                {
                    AIT_SET_STATUS(g_ait_mock_events, AIT_ST_PRESENT_EV);
                }
                else if(ait_status_pl->status == AIT_SUB_TABLE_UPDATING)
                {
                    AIT_SET_STATUS(g_ait_mock_events, AIT_ST_UPDATING_EV);
                }
                break;
            case EV_AIT_ACQUISITION_ERROR:
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "AIT_Mock_AppManager_Task",
                            "!!! EV_AIT_ACQUISITION_ERROR  Received !!!"));

                ait_err_pl = (PL_AIT_ACQUISITION_ERROR *)payload;

                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "AIT_Mock_AppManager_Task",
                            "Acquisition Error = %d , Application Type = 0x%x, Version No  = %d",
                            ait_err_pl->ait_table_error,
                            ait_err_pl->application_type,
                            ait_err_pl->ait_version_number));

                if(ait_err_pl->ait_table_error == AIT_SUB_TABLE_TIMED_OUT)
                {
                    AIT_SET_STATUS(g_ait_mock_events, AIT_TIMEOUT_EV);

                }
                else if(ait_err_pl->ait_table_error == AIT_PMT_TIMED_OUT)
                {
                    AIT_SET_STATUS(g_ait_mock_events, AIT_PMT_TIMEOUT_EV);
                }

                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "AIT_Mock_AppManager_Task",
                            "SEM POST g_ait_mock_cunit_sem"));

                OSSemPost(g_ait_mock_cunit_sem);

                break;
            case EV_NEW_AIT_SUB_TABLE:
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "AIT_Mock_AppManager_Task",
                            "!!! EV_NEW_AIT_SUB_TABLE  Received !!!"));

                new_ait_pl = (PL_NEW_AIT_SUB_TABLE *)payload;

                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "AIT_Mock_AppManager_Task",
                            "Application Type = 0x%x, Version No  = %d",
                            new_ait_pl->application_type,
                            new_ait_pl->ait_version_number));

                AIT_SET_STATUS(g_ait_mock_events, AIT_ST_NEW_EV);

                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "AIT_Mock_AppManager_Task",
                            "SEM POST g_ait_mock_cunit_sem"));

                OSSemPost(g_ait_mock_cunit_sem);

                break;
            default:
                break;
        }

        OSFreeMsgBuffer(msg);

    }

}

/*******************************************************************************
 *
 *  Function Name : AitMock_UpdateVersionNumber
 *  Description   : This function will updates the version number of the
 *                : PMT / AIT table sections, dynamically .
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void AitMock_UpdateVersionNumber(UBYTE *section_data, USHORT section_data_len, BOOLEAN update_ait_ver_also)
{
    UBYTE   version = 0x0;

    if(TID_PMT == section_data[0])
    {
        version = ((0x3e & section_data[5]) >> 1);
        if(version < 31)
        {
            version++;
        }
        else
        {
            version = 0;
        }
        version = (UBYTE)(version << 1);
        ait_pmt_sec[5] = (UBYTE)(0xC0 | version | 0x01);
        pmt_sec[5] = (UBYTE)(0xC0 | version | 0x01);
        if(update_ait_ver_also)
        {
           /* Update AIT version byte also */
            version = (0x1f & section_data[section_data_len - 5]);
            if(version < 31)
            {
                version++;
            }
            else
            {
                version = 0;
            }
            section_data[section_data_len - 5] =  (0xe0 | version);
        }
    }
    else if(TID_AIT == section_data[0])
    {
        version = ((0x1f & ait_pmt_sec[sizeof(ait_pmt_sec) - 5]) << 1);
        section_data[5] = (UBYTE)(0xC0 | version | 0x01);
    }
}
/*******************************************************************************
 *
 *  Function Name : CreateAITSection
 *  Description   : This function will create a new section object for addition
 *                : to the section list of a sub-table.
 *
 *  Parameters    : SECTION **section   - SECTION object to be created
 *                : UBYTE *section_data - data to write to new section object
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CreateAITSection(SECTION **section, UBYTE *section_data, USHORT section_data_len)
{
    UBYTE *section_data_pointer;
    STATUS status = NOT_OK;
    USHORT section_length;
    ULONG crc = 0x0;
    static UBYTE once = 0;

    section_length = ((section_data[1] & 0x0F) * 256) +
                     section_data[2];
    section_length += LEN_SEC_START;

    if(TID_PMT == section_data[0])
    {
        /* Modify the PMT section */
        /* Modify Service_id */
        section_data[3] = (UBYTE)((f_pmt_mock_st_fil_params.table_id_extension_1 & 0xFF00) >> 8);
        section_data[4] = (UBYTE)(f_pmt_mock_st_fil_params.table_id_extension_1 & 0x00FF);
        if(!once)
        {
            f_pmt_mock_acq_filt_params.version_number++;
            if(f_pmt_mock_acq_filt_params.version_number > 31)
            {
                f_pmt_mock_acq_filt_params.version_number = 0;
            }
            f_pmt_mock_acq_filt_params.version_number = (UBYTE)(f_pmt_mock_acq_filt_params.version_number << 1);

            /* Update version in both  the PMT sections */
            pmt_sec[5] = (UBYTE)(0xC0 | f_pmt_mock_acq_filt_params.version_number | 0x01);
            ait_pmt_sec[5] = (UBYTE)(0xC0 | f_pmt_mock_acq_filt_params.version_number | 0x01);
            section_data[6] = 0;
            section_data[7] = 0;
            once++;
        }
    }

    AitMock_CalculateCrc(section_data, (section_data_len - 4) , &crc);
    section_data[section_data_len - 4] = (UBYTE)((crc & 0xFF000000) >> 24);
    section_data[section_data_len - 3] = (UBYTE)((crc & 0x00FF0000) >> 16);
    section_data[section_data_len - 2] = (UBYTE)((crc & 0x0000FF00) >> 8);
    section_data[section_data_len - 1] = (UBYTE)(crc & 0x000000FF);

    if(GetSupplementarySectionBuffer(section_length, &section_data_pointer, (void**)section) == OK)
    {
        memcpy(section_data_pointer, section_data, section_length);
        status = OK;
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : CreateSection
 *  Description   : This function will create a new section object for addition
 *                : to the section list of a sub-table.
 *
 *  Parameters    : SECTION **section   - SECTION object to be created
 *                : UBYTE *section_data - data to write to new section object
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
void AitMock_CalculateCrc(UBYTE *addr, ULONG length, ULONG *crc)
{
#define CAL_MCRC(rem, dat) (rem) = ((rem) << 4) ^ mmask_CRC[(((rem) >> 28) ^ ((dat) >> 4)) & 0x0f],\
                           (rem) = ((rem) << 4) ^ mmask_CRC[(((rem) >> 28) ^ ((dat))) & 0x0f]
  static const ULONG mmask_CRC[] =
  {
    0x00000000UL,
    0x04c11db7UL,
    0x09823b6eUL,
    0x0d4326d9UL,
    0x130476dcUL,
    0x17c56b6bUL,
    0x1a864db2UL,
    0x1e475005UL,
    0x2608edb8UL,
    0x22c9f00fUL,
    0x2f8ad6d6UL,
    0x2b4bcb61UL,
    0x350c9b64UL,
    0x31cd86d3UL,
    0x3c8ea00aUL,
    0x384fbdbdUL,
  };

  ULONG offset;

  *crc = 0xffffffffUL;
  for (offset = 0; offset < length; offset++)
  {
    CAL_MCRC (*crc, addr[offset]);
  }
}

