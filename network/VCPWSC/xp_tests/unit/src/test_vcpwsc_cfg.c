/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"

/* General includes */
#include "type.h"

/* CiscoSafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include <safe_lib.h>
#endif /* ENABLE_SAFEC_LIB_SUPPORT */
#include "vcpwsc_api.h"
#include "vcpwsc_cfg.h"

/* Novaprova framework headers */
#include <np.h>
#include "np_mock_framework.h"
#include "mock_vcpwsc_config.h"
#define VCPWSC_DBG(params)

static int set_up(void)
{
    int status = -1;

    /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
       {
            /* Assiciate runtime mocks */
            np_mock_by_name("SYSTEMCONFIG_Init", &NPM_SYSTEMCONFIG_Init);
            np_mock_by_name("SYSTEMCONFIG_Term", &NPM_SYSTEMCONFIG_Term);
            np_mock_by_name("SYSTEMCONFIG_OpenFile", &NPM_SYSTEMCONFIG_OpenFile);
            np_mock_by_name("SYSTEMCONFIG_CloseFile", &NPM_SYSTEMCONFIG_CloseFile);
            status = 0;
       }
       else
       {
            NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
            status = -2;
       }

       return (status);
}
static int tear_down(void)
{
    int status = -1;

    /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
       {
            /* Unmock the function runtime */
            np_unmock_by_name("SYSTEMCONFIG_Init");
            np_unmock_by_name("SYSTEMCONFIG_Term");
            np_unmock_by_name("SYSTEMCONFIG_OpenFile");
            np_unmock_by_name("SYSTEMCONFIG_CloseFile");
            status = 0;
       }
       else
       {
            NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
            status = -2;
       }
       return (status);
}

static void test_VCPWSC_ConfigInit_CheckforvalidConfigInit(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_NOT_OK;
    uint32_t SYSTEMCONFIG_OpenFile_value =0x10401000;
    /* Setup mock behaviour */
    status = SYSTEMCONFIG_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "SYSTEMCONFIG_Init",
                                       &status,
                                       sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = SYSTEMCONFIG_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "SYSTEMCONFIG_OpenFile",
                                       &status,
                                       sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = SYSTEMCONFIG_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "SYSTEMCONFIG_CloseFile",
                                       &status,
                                       sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = VCPWSC_ConfigInit();
    NP_ASSERT_EQUAL(status, SYSTEMCONFIG_STATUS_OK);
}

static void test_VCPWSC_ConfigInit_CheckforInvalidCONFIGInit(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    uint32_t VCPWSC_ConfigInit_NOT_OK =0x30000U;

    /* Setup mock behaviour */
    status = SYSTEMCONFIG_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways(
                                      "SYSTEMCONFIG_Init",
                                       &status,
                                       sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = VCPWSC_ConfigInit();
    NP_ASSERT_EQUAL(status, SYSTEMCONFIG_STATUS_NOT_OK);
}

static void test_VCPWSC_ConfigTerm_CheckforValidCONFIGTerm(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    status = SYSTEMCONFIG_STATUS_OK;
    npf_status = NPF_API_returnAlways("SYSTEMCONFIG_Term",
                                      &status,
                                      sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = VCPWSC_ConfigTerm();
    NP_ASSERT_EQUAL(status, SYSTEMCONFIG_STATUS_OK);
}

static void test_VCPWSC_ConfigTerm_CheckforInvalidConfigTerm(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_NOT_OK;
    npf_status = NPF_API_returnAlways("SYSTEMCONFIG_Term",
                                      &status,
                                      sizeof(SYSTEM_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = VCPWSC_ConfigTerm();
    NP_ASSERT_EQUAL(status, SYSTEMCONFIG_STATUS_NOT_OK);
}

