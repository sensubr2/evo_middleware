/*****************************************************************************
*  Copyright (c) 2017  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : MOCA Task
*  File Name         : test_moca_cfg.c
*  Author            : Karthik Puttegowda
*  Originated        :
*
*  Description       :NP test cases for moca_cfg.c 
*
*
******************************************************************************/

/*system Includes */
#include "type.h"
#include "string.h"
#include <fcntl.h>
#include <sys/stat.h>
#include "errno.h"
#include <unistd.h>

/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"

/*CDI Include */
#include "xmoca.h"

/*ucos headers*/
#include "ucos.h"

/* Intermodule includes */
#include "moca_api.h"
#include "moca_common.h"
#include "moca_cfg.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

#include <np.h>
#include "np_mock_framework.h"
#include "mock_moca_cfg.h"

/*******************************************************************************
 *  Function Name : test_MOCA_ReadConfigValues
 *  Description   : negative test cases for MOCA_ReadConfigValues
 ******************************************************************************/

static void test_MOCA_ReadConfigValues(void)
{
    MOCA_STATUS status;
    status=MOCA_ReadConfigValues();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_FILE_OPEN_FAILED);
}

/*******************************************************************************
 *  Function Name : test_MOCA_CopyEPGConfig2MOCAConfig_null_value
 *  Description   : NULL value test cases for MOCA_CopyEPGConfig2MOCAConfig
 ******************************************************************************/

static void test_MOCA_CopyEPGConfig2MOCAConfig_null_value(void)
{
    NPF_STATUS  npf_status = NPF_STATUS_OK;
    MOCA_CONFIG_PARAMS *moca_config=NULL;
    npf_status =MOCA_CopyEPGConfig2MOCAConfig(moca_config);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_NOT_OK);

}

/*******************************************************************************
 *  Function Name : test_MOCA_ValidateConfigParams_null_value
 *  Description   :NULL value test cases for MOCA_ValidateConfigParams
 ******************************************************************************/

static void test_MOCA_ValidateConfigParams_null_value(void)
{

    NPF_STATUS  npf_status = NPF_STATUS_OK;
    
    MOCA_CONFIG_PARAMS *moca_config=NULL;
    npf_status =MOCA_ValidateConfigParams(moca_config);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_INVALID_PARAMS);

}

/*******************************************************************************
 *  Function Name : test_MOCA_GetMocaDefaultConfig_null_value
 *  Description   : NULL value test cases for MOCA_GetMocaDefaultConfig
 ******************************************************************************/

static void test_MOCA_GetMocaDefaultConfig_null_value(void)
{
    NPF_STATUS  npf_status = NPF_STATUS_OK;
    MOCA_CONFIG_PARAMS *moca_default_config=NULL;
    npf_status =MOCA_GetMocaDefaultConfig(moca_default_config);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_NOT_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_ValidateConfigParams_positive
 *  Description   : positive test cases for MOCA_ValidateConfigParams
 ******************************************************************************/

static void test_MOCA_ValidateConfigParams_positive(void)
{
    BOOLEAN return_value=0;
    NPF_STATUS  npf_status = NPF_STATUS_OK;

    np_mock_by_name("MOCA_IsValidChannelFrequency", &NPM_MOCA_IsValidChannelFrequency);
    return_value=TRUE;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_IsValidChannelFrequency",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
// testing band E and its frequency
    MOCA_CONFIG_PARAMS moca_config;
    moca_config.lof=XMOCA_CHANNEL_FREQUENCY_575MHZ;
    moca_config.password_length=12;
    moca_config.bridge_status = TRUE;

    npf_status=MOCA_ValidateConfigParams(&moca_config);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_OK);
    NP_ASSERT_EQUAL(moca_config.lof,XMOCA_CHANNEL_FREQUENCY_575MHZ);
    NP_ASSERT_EQUAL(moca_config.bridge_status,TRUE);
    NP_ASSERT_EQUAL(moca_config.password_length,12);

//testing band F and its frequency

    moca_config.lof=XMOCA_CHANNEL_FREQUENCY_875MHZ;
    moca_config.password_length=17;
    moca_config.bridge_status = TRUE;

    npf_status=MOCA_ValidateConfigParams(&moca_config);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_OK);

    np_unmock_by_name("MOCA_IsValidChannelFrequency");
}

/*******************************************************************************
 *  Function Name : test_MOCA_ValidateConfigParams_negative
 *  Description   : negative test cases for MOCA_ValidateConfigParams
 ******************************************************************************/

static void test_MOCA_ValidateConfigParams_negative(void)
{
    NPF_STATUS  npf_status = NPF_STATUS_OK;
    BOOLEAN return_value=0;

    np_mock_by_name("MOCA_IsValidChannelFrequency", &NPM_MOCA_IsValidChannelFrequency);
    return_value=TRUE;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_IsValidChannelFrequency",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    MOCA_CONFIG_PARAMS moca_config;
    moca_config.lof=XMOCA_CHANNEL_FREQUENCY_675MHZ;
    moca_config.password_length=1;
    moca_config.bridge_status = TRUE;

    npf_status=MOCA_ValidateConfigParams(&moca_config);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_NOT_OK);

    moca_config.lof=XMOCA_CHANNEL_FREQUENCY_575MHZ;
    moca_config.password_length=11;
    moca_config.bridge_status = TRUE;

    npf_status=MOCA_ValidateConfigParams(&moca_config);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_NOT_OK);

    moca_config.lof=XMOCA_CHANNEL_FREQUENCY_575MHZ;
    moca_config.password_length=19;
    moca_config.bridge_status = TRUE;

    npf_status=MOCA_ValidateConfigParams(&moca_config);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_NOT_OK);

    moca_config.lof=XMOCA_CHANNEL_FREQUENCY_575MHZ;
    moca_config.password_length=13;
    moca_config.bridge_status = 2;

    npf_status=MOCA_ValidateConfigParams(&moca_config);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_NOT_OK);

    moca_config.lof=XMOCA_CHANNEL_FREQUENCY_825MHZ;
    moca_config.password_length=10;
    moca_config.bridge_status = 2;

    npf_status=MOCA_ValidateConfigParams(&moca_config);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_NOT_OK);
    np_unmock_by_name("MOCA_IsValidChannelFrequency");

//testing band F and its frequency

    np_mock_by_name("MOCA_IsValidChannelFrequency", &NPM_MOCA_IsValidChannelFrequency);
    return_value=FALSE;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_IsValidChannelFrequency",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    moca_config.lof=XMOCA_CHANNEL_FREQUENCY_775MHZ;
    moca_config.password_length=13;
    moca_config.bridge_status = 2;
    
    npf_status=MOCA_ValidateConfigParams(&moca_config);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_NOT_OK);
    np_unmock_by_name("MOCA_IsValidChannelFrequency");

}

/*******************************************************************************
 *  Function Name : test_MOCA_CopyEPGConfig2MOCAConfig_positive
 *  Description   : positive test cases for MOCA_CopyEPGConfig2MOCAConfig
 ******************************************************************************/

static void test_MOCA_CopyEPGConfig2MOCAConfig_positive(void)
{
    NPF_STATUS  npf_status = NPF_STATUS_OK;
    MOCA_CONFIG_PARAMS moca_config;
    BOOLEAN return_value=0;

    np_mock_by_name("MOCA_IsValidChannelFrequency", &NPM_MOCA_IsValidChannelFrequency);
    return_value=TRUE;
    npf_status = NPF_API_returnAlways(
                                      "MOCA_IsValidChannelFrequency",
                                      &return_value,
                                      sizeof(MOCA_STATUS));

    moca_config.lof=XMOCA_CHANNEL_FREQUENCY_550MHZ;
    moca_config.password_length=12;
    moca_config.bridge_status = TRUE;

    npf_status=MOCA_CopyEPGConfig2MOCAConfig(&moca_config);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_OK);

    moca_config.lof=XMOCA_CHANNEL_FREQUENCY_850MHZ;
    moca_config.password_length=12;
    moca_config.bridge_status = TRUE;

    npf_status=MOCA_CopyEPGConfig2MOCAConfig(&moca_config);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_OK);
    np_unmock_by_name("MOCA_IsValidChannelFrequency");

}

/*******************************************************************************
 *  Function Name : test_MOCA_GetMocaConfig_positive
 *  Description   : positive test cases for MOCA_GetMocaConfig
 ******************************************************************************/

static void test_MOCA_GetMocaConfig_positive(void)
{
    NPF_STATUS  npf_status = NPF_STATUS_OK;
    MOCA_CONFIGURATION moca_config;
    npf_status=MOCA_GetMocaConfig(&moca_config);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_OK);

}

/*******************************************************************************
 *  Function Name : test_MOCA_GetMocaDefaultConfig_positive
 *  Description   : positive test cases for MOCA_GetMocaDefaultConfig
 ******************************************************************************/

static void test_MOCA_GetMocaDefaultConfig_positive(void)
{

    NPF_STATUS  npf_status = NPF_STATUS_OK;
    MOCA_CONFIG_PARAMS moca_default_config;

    npf_status=MOCA_GetMocaDefaultConfig(&moca_default_config);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : test_MOCA_SetMocaConfig_positive
 *  Description   :positive test cases for MOCA_SetMocaConfig
 ******************************************************************************/

static void test_MOCA_SetMocaConfig_positive(void)
{
    MOCA_CONFIGURATION moca_config;
    NPF_STATUS  npf_status = NPF_STATUS_OK;
    npf_status=MOCA_SetMocaConfig(&moca_config);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_OK);
    
}

/*******************************************************************************
 *  Function Name : test_MOCA_GetMocaThreadParams_positive
 *  Description   : positive test cases for MOCA_GetMocaThreadParams
 ******************************************************************************/

static void test_MOCA_GetMocaThreadParams_positive(void)
{
    MOCA_THREAD_PARAMS moca_thread_params;
    NPF_STATUS  npf_status = NPF_STATUS_OK;
    npf_status=MOCA_GetMocaThreadParams(&moca_thread_params);
    NP_ASSERT_EQUAL(npf_status,MOCA_STATUS_OK);

}

/*******************************************************************************
 *  Function Name : test_MOCA_ReadConfigValues_positive
 *  Description   : positive test cases for MOCA_ReadConfigValues
 ******************************************************************************/

static void test_MOCA_ReadConfigValues_Positive(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    MOCA_STATUS status;
    SYSTEM_STATUS  return_value;
    np_mock_by_name("SYSTEMCONFIG_OpenFile", &NPM_SYSTEMCONFIG_OpenFile);

    return_value=SYSTEMCONFIG_STATUS_OK;
    npf_status = NPF_API_returnAlways(
                                      "SYSTEMCONFIG_OpenFile",
                                      &return_value,
                                      sizeof(MOCA_STATUS));
    status=MOCA_ReadConfigValues();
    NP_ASSERT_EQUAL(status,MOCA_STATUS_FILE_CLOSE_FAILED);

}

