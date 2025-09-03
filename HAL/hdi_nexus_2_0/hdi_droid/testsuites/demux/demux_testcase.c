/****************************Copyright (c) 2010  : NDS********************
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name      :   DROID
*  Task/Module Name  :   Demux
*  File Name         :   demux_TestCase.c
*  Author            :   abhisgu6
*  Originated        :   18/05/2017
*  Description       :   Frontend TestCases
*
**************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <malloc.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "hditype.h"
#include "hdievent.h"
#include "hdifront.h"
#include "hdisectn.h"

/* Intermodule includes */
#include "coredbg.h"

/* Intramodule includes */
#include "testsuite.h"
#include "suite_demux.h"
#define shim_memory_alloc(_X_)  shim_memory_alloc_dbg(_X_, __LINE__, __FUNCTION__)
#define shim_memory_free(_X_)   shim_memory_free_dbg(_X_, __LINE__, __FUNCTION__)

/* MACRO DECLARATIONS */
#define DEVICE_NO                     0

extern OS_EVENT            *droid_demux_section_sem;

void DEMUX_Section_Acquired_Callback(DROID_CallbackParams *ptrCallback);

/******************************************************************************
*
*  Function Name    : DEMUX_Section_Acquired_Callback
*
*  Description      : This is callback function
*
*  Parameters       : [IN] DROID_CallbackParams *ptrCallback.
*
*  Changes          : None.
*
*  Returns          : None.
*
******************************************************************************/
void DEMUX_Section_Acquired_Callback(DROID_CallbackParams *ptrCallback)
{
    ptrCallback->ret_value     =     OK;

    ptrCallback->param        =     (HDI_PL_SECTION_ACQUIRED_XT*)ptrCallback->param;

    OSSemPost(ptrCallback->droid_sem);
}

/*******************************************************************************
*
*  Function Name   : Demux_TestCase_1
*
*  Description     : verify demux data with valid data
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives Frontend test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Demux_TestCase_1(ULONG testcase_id)
{
    STATUS                         status                      = NOT_OK;
    SUB_TABLE_PARAMS            sub_table_filter_params;
    ACQUISITION_PARAMS            acquisition_filter_params;
    USHORT                      event_qualifier;
    TAG                         request_tag;
    TAG                         acquisition_tag;
    UBYTE                         err;
    DROID_CallbackHandle        sectioncallback;
    HDI_PL_SECTION_ACQUIRED_XT  section_payload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Demux_TestCase_1",
    "Entry, testcase_id:[%u]\n", testcase_id));

    sectioncallback             = Droid_Register_Function(HDI_EV_SECTION_ACQUIRED_XT, DEMUX_Section_Acquired_Callback);

    sectioncallback->param      = shim_memory_alloc(sizeof(HDI_PL_SECTION_ACQUIRED_XT));

     sectioncallback->droid_sem = droid_demux_section_sem;

    sub_table_filter_params.table_id                 =     0x00;
    sub_table_filter_params.table_id_extension_1     =     1;
    sub_table_filter_params.table_id_extension_2     =     2;
    sub_table_filter_params.table_id_extension_3     =     3;
    sub_table_filter_params.sub_table_id_mask         =     EXTENSIONS_NONE;
    acquisition_filter_params.pid                     =     0;
    acquisition_filter_params.first_section_number     =     0;
    acquisition_filter_params.last_section_number     =     0;
    acquisition_filter_params.version_number         =     0;
    acquisition_filter_params.acquisition_mask         =     ACQUIRE_SUB_TABLE;
    event_qualifier                                 =     1;
    request_tag                                     =     (TAG)0x10000001;

    status = HDIRequestSectionAcquisitionXt(DEVICE_NO, &sub_table_filter_params, &acquisition_filter_params, event_qualifier, request_tag, &acquisition_tag);

    OSSemPend(droid_demux_section_sem, 0, &err);

    if(sectioncallback->ret_value == OK)
    {
        memcpy(&section_payload, sectioncallback->param, sizeof(HDI_PL_SECTION_ACQUIRED_XT));

        status = HDICancelSectionAcquisitionXt(DEVICE_NO, acquisition_tag);

        if ((section_payload.request_tag == request_tag) && (section_payload.event_qualifier == event_qualifier))
        {
            if(status == OK)
            {
                /* PASS case */
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Demux_TestCase_1","HDIRequestSectionAcquisitionXt , DEVICE_NO=[%u], status=[%u]\n",
                DEVICE_NO, status));
            }
            else
            {
                /* FAIL case */
                status = NOT_OK;
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Demux_TestCase_1","HDIRequestSectionAcquisitionXt , DEVICE_NO=[%u],  status=[%u]\n",
                DEVICE_NO,  status));
            }
        }

    }

    COREFreeSectionBuffer(section_payload.section_buffer_id);

    shim_memory_free(sectioncallback->param);

    status = Droid_Unregister_Function(HDI_EV_SECTION_ACQUIRED_XT, DEMUX_Section_Acquired_Callback);

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Demux_TestCase_2
*
*  Description     : verify demux data with invalid data
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives Frontend test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Demux_TestCase_2(ULONG testcase_id)
{
    STATUS                         status                      = NOT_OK;
    SUB_TABLE_PARAMS            sub_table_filter_params;
    ACQUISITION_PARAMS            acquisition_filter_params;
    USHORT                      event_qualifier;
    TAG                         request_tag;
    TAG                         acquisition_tag;
    UBYTE                         err;
    DROID_CallbackHandle        fail_sectioncallback;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Demux_TestCase_2",
    "Entry, testcase_id:[%u]\n", testcase_id));

    fail_sectioncallback                = Droid_Register_Function(HDI_EV_SECTION_ACQUIRED_XT, DEMUX_Section_Acquired_Callback);
     fail_sectioncallback->param        = shim_memory_alloc(sizeof(HDI_PL_SECTION_ACQUIRED_XT));
     fail_sectioncallback->droid_sem    = droid_demux_section_sem;

    sub_table_filter_params.table_id                 =     0xFE;
    sub_table_filter_params.table_id_extension_1     =     1;
    sub_table_filter_params.table_id_extension_2     =     2;
    sub_table_filter_params.table_id_extension_3     =     3;
    sub_table_filter_params.sub_table_id_mask         =     EXTENSIONS_NONE;
    acquisition_filter_params.pid                     =     0x21;
    acquisition_filter_params.first_section_number     =     0;
    acquisition_filter_params.last_section_number     =     0;
    acquisition_filter_params.version_number         =     0;
    acquisition_filter_params.acquisition_mask         =     ACQUIRE_SUB_TABLE;
    event_qualifier                                 =     1;
    request_tag                                     =     (TAG)0x10000001;

    status = HDIRequestSectionAcquisitionXt(DEVICE_NO, &sub_table_filter_params, &acquisition_filter_params, event_qualifier, request_tag, &acquisition_tag);

    OSSemPend(droid_demux_section_sem, 0, &err);

    if(fail_sectioncallback->ret_value == OK)
    {
        status = HDICancelSectionAcquisitionXt(DEVICE_NO, acquisition_tag);

        if(status == OK)
        {
            /* PASS case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Demux_TestCase_2","HDIRequestSectionAcquisitionXt , DEVICE_NO=[%u], status=[%u]\n",
            DEVICE_NO, status));
        }
        else
        {
            /* FAIL case */
            status = NOT_OK;
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Demux_TestCase_2","HDIRequestSectionAcquisitionXt , DEVICE_NO=[%u],  status=[%u]\n",
            DEVICE_NO,  status));
        }
    }

    shim_memory_free(fail_sectioncallback->param);

    status = Droid_Unregister_Function(HDI_EV_SECTION_ACQUIRED_XT, DEMUX_Section_Acquired_Callback);

    return(status);
}


