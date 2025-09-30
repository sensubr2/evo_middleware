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
*  Project Name        :CASM
*  Task/Module Name    :CASM
*  File Name           :purchase_test.c
*  Author              :Vasundhara Kamat
*  Originated          :22/10/2013
*
*  Description         :This file contains purchase related functions
*                       and registering for Cunit.
*
******************************************************************************/

/* ANSI includes */

#include <stdio.h>
#include <string.h>
#include "type.h"

/* HDI includes */
#include "type.h"
#include "hditype.h"
#include "hdivideo.h"
#include "hdiscart.h"
#include "hdievent.h"

/* API includes */

#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"


/* Intermodule includes*/
#include "ucos.h"
#include "netutils.h"
#include "coredbg.h"
#include "_n3t008.h"
#include "n3t009.h"



#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#include "sac_support.h"
#include "vg_drm.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */
#include "ca_core.h"
#ifdef ENABLE_HEP_SUPPORT
#include "systemstring.h"
#include "cmdc_hep_api.h"
#include "hepc_session.h"
#include "hepc_common.h"
#endif /* ENABLE_HEP_SUPPORT */
#include "casm_ev.h"

/* C-Unit Includes */
#include "Basic.h"
#include "Automated.h"
#include "Console.h"
#include "CUCurses.h"
#include "CUError.h"
#include "CUnit.h"
#include "TestDB.h"
#include "TestRun.h"

#ifdef ENABLE_HEP_SUPPORT
static int Cunit_capurchase_init_suite( void );
static int Cunit_capurchase_clean_suite( void );

static void CUT_CaPurchase_CheckAuthorization_Test1(void);
static void CUT_CaPurchase_CheckAuthorization_Test2(void);
static void CUT_CaPurchase_CheckAuthorization_Test3(void);
static void CUT_CaPurchase_CheckAuthorization_Test4(void);
static void CUT_CaPurchase_CheckAuthorization_Test4(void);
static void CUT_CaPurchase_CheckAuthorization_Test5(void);
static void CUT_CaPurchase_CheckAuthorization_Test6(void);
static void CUT_CaPurchase_CheckAuthorization_Test7(void);
static void CUT_CaPurchase_CheckAuthorization_Test8(void);
static void CUT_CaPurchase_CheckAuthorization_Test9(void);
static void CUT_CaPurchase_CheckAuthorization_Test10(void);
static void CUT_CaPurchase_CheckAuthorization_Test11(void);
static void CUT_CaPurchase_CheckAuthorization_Test12(void);
static void CUT_CaPurchase_CheckAuthorization_Test13(void);

static void CUT_CaPurchase_GetAuthorizationStatus_Test1(void);
static void CUT_CaPurchase_GetAuthorizationStatus_Test2(void);
static void CUT_CaPurchase_GetAuthorizationStatus_Test3(void);
static void CUT_CaPurchase_GetAuthorizationStatus_Test4(void);

static void CUT_CaPurchase_DestroyAuthorizationStatus_Test1(void);

static void CUT_CaPurchase_DoPurchase_Test1(void);
static void CUT_CaPurchase_DoPurchase_Test2(void);
static void CUT_CaPurchase_DoPurchase_Test3(void);
static void CUT_CaPurchase_DoPurchase_Test4(void);
static void CUT_CaPurchase_DoPurchase_Test5(void);
static void CUT_CaPurchase_DoPurchase_Test6(void);
static void CUT_CaPurchase_DoPurchase_Test7(void);
static void CUT_CaPurchase_DoPurchase_Test8(void);
static void CUT_CaPurchase_DoPurchase_Test9(void);
static void CUT_CaPurchase_DoPurchase_Test10(void);
static void CUT_CaPurchase_DoPurchase_Test11(void);
static void CUT_CaPurchase_DoPurchase_Test12(void);
static void CUT_CaPurchase_DoPurchase_Test13(void);



void CUNIT_Test_CaPurchase(void);
void Cunit_Testsuite_Check_Authorization(void);
void Cunit_Testsuite_Get_Authorization_Status(void);
void Cunit_Testsuite_Destroy_Authorization_Status(void);
void CUNIT_Test_CaPurchase(void);

GCA_STATUS auth_resp_cb(CASM_REQUEST_TAG request_tag, CASM_USER_TAG user_tag, CASM_CHECK_AUTHORIZATION_RESPONSE *response);
GCA_STATUS purc_resp_cb(CASM_REQUEST_TAG request_tag,CASM_USER_TAG user_tag,CASM_PURCHASE_RESPONSE *response);



/****************************************************************************
 *
 *  Function Name : Cunit_capurchase_init_suite
 *  Description   : Initialization function for test suite registration.
 *  Arguments In  : None.
 *  Modifies      : None.
 *  Returns       : Zero.
 *
  ******************************************************************************/

static int Cunit_capurchase_init_suite( void )
{
    return ( 0 );
}

/****************************************************************************
 *
 *  Function Name : Cunit_capurchase_clean_suite
 *  Description   : Cleanup function for test suite registration.
 *  Arguments In  : None.
 *  Modifies      : None.
 *  Returns       : Zero.
 *
  ******************************************************************************/

static int Cunit_capurchase_clean_suite( void )
{
    return ( 0 );
}

/****************************************************************************
 *  Function Name : auth_resp_cb
 *  Description   :
 *  Arguments In  : response.
 *  Modifies      :
 *  Returns       : GCA_STATUS.
 ******************************************************************************/
GCA_STATUS auth_resp_cb(CASM_REQUEST_TAG request_tag, CASM_USER_TAG user_tag, CASM_CHECK_AUTHORIZATION_RESPONSE *response)
{
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "auth_resp_cb", "Entry"));

    switch(response->param_type)
    {
        case CASM_CHECK_AUTHORIZATION_RES_PARAM_TYPE_HEP:
             CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "auth_resp_cb", 
             "status: %d request_tag: %d num_of_results %d",
                                                        response->data.hep.status,
                                                        request_tag,
                                                        response->data.hep.num_of_results));
             break;
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "auth_resp_cb", "Exit"));
}


/****************************************************************************
 *  Function Name : purc_resp_cb
 *  Description   :
 *  Arguments In  : response.
 *  Modifies      :
 *  Returns       : GCA_STATUS.
 ******************************************************************************/
GCA_STATUS purc_resp_cb(CASM_REQUEST_TAG request_tag,CASM_USER_TAG user_tag,CASM_PURCHASE_RESPONSE *response)
{
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "purc_resp_cb", "Entry"));

    switch(response->param_type)
    {
        case CASM_PURCHASE_RESPONSE_PARAM_TYPE_CARD:
             break;

        case CASM_PURCHASE_RESPONSE_PARAM_TYPE_CA_HEP:
             break;

        case CASM_PURCHASE_RESPONSE_PARAM_TYPE_HEP:
             CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "purc_resp_cb", 
             "offer id: %x error code: %x rental_period: %x request_tag: %d, purchase_ID %s",
                                                        response->data.hep.offer_id,
                                                        response->data.hep.error_code,
                                                        response->data.hep.rental_period,
                                                        response->data.hep.request_tag,
                                                        response->data.hep.purchase_id.ptr));
             break;
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "purc_resp_cb", "Exit"));
}

/****************************************************************************
 *  Function Name : CUT_CaPurchase_CheckAuthorization_Test1
 *  Description   : Tests the positive scenario
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_CheckAuthorization_Test1(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    PURCHASE_OFFER_ID id[5] = {1,2,3,4,5};
    CASM_PURCHASE_AUTHORIZE_CHECK_PARAM param[2] = {0};
    CASM_AUTHORIZATION_CHECK_REQUEST data = {0};
    
    param[0].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_DEVICE_INFO;
    param[0].data.device_info = 0x01;

    param[1].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_OFFERID_LIST;
    param[1].data.oid_list.num_of_offer_id = 0x05;
    param[1].data.oid_list.offer_id = &id[0];

    data.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
    data.number_of_params = 2;
    data.param = &param[0];

    status = APICasmCheckAuthorization(&data, auth_resp_cb, &tag);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_CheckAuthorization_Test1", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_OK);

    status = APICasmDestoryAuthorizationStatus(tag);
}


/****************************************************************************
 *  Function Name : CUT_CaPurchase_CheckAuthorization_Test2
 *  Description   : Tests the negative scenario- request tag NULL
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_CheckAuthorization_Test2(void)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    PURCHASE_OFFER_ID id[5] = {1,2,3,4,5};
    CASM_PURCHASE_AUTHORIZE_CHECK_PARAM param[2] = {0};
    CASM_AUTHORIZATION_CHECK_REQUEST data = {0};
    
    param[0].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_DEVICE_INFO;
    param[0].data.device_info = 0x01;

    param[1].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_OFFERID_LIST;
    param[1].data.oid_list.num_of_offer_id = 0x05;
    param[1].data.oid_list.offer_id = &id[0];

    data.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
    data.number_of_params = 2;
    data.param = &param[0];

    status = APICasmCheckAuthorization(&data, auth_resp_cb, NULL);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_CheckAuthorization_Test2", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_INVALID_PARAMETERS);
}


/****************************************************************************
 *  Function Name : CUT_CaPurchase_CheckAuthorization_Test3
 *  Description   : Tests the negative scenario- data NULL
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_CheckAuthorization_Test3(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;

    status = APICasmCheckAuthorization(NULL, auth_resp_cb, &tag);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_CheckAuthorization_Test3", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_INVALID_PARAMETERS);
}


/****************************************************************************
 *  Function Name : CUT_CaPurchase_CheckAuthorization_Test4
 *  Description   : Tests the negative scenario- callback NULL
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_CheckAuthorization_Test4(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    PURCHASE_OFFER_ID id[5] = {1,2,3,4,5};
    CASM_PURCHASE_AUTHORIZE_CHECK_PARAM param[2] = {0};
    CASM_AUTHORIZATION_CHECK_REQUEST data = {0};
    
    param[0].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_DEVICE_INFO;
    param[0].data.device_info = 0x01;

    param[1].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_OFFERID_LIST;
    param[1].data.oid_list.num_of_offer_id = 0x05;
    param[1].data.oid_list.offer_id = &id[0];

    data.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
    data.number_of_params = 2;
    data.param = &param[0];
    status = APICasmCheckAuthorization(&data, NULL, &tag);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_CheckAuthorization_Test4", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_INVALID_PARAMETERS);
}


/****************************************************************************
 *  Function Name : CUT_CaPurchase_CheckAuthorization_Test5
 *  Description   : Tests the negative scenario- num of offer ID exceeds max limit
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_CheckAuthorization_Test5(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    PURCHASE_OFFER_ID id[50] = {0};
    CASM_PURCHASE_AUTHORIZE_CHECK_PARAM param[2] = {0};
    CASM_AUTHORIZATION_CHECK_REQUEST data = {0};
    
    param[0].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_DEVICE_INFO;
    param[0].data.device_info = 0x01;

    param[1].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_OFFERID_LIST;
    param[1].data.oid_list.num_of_offer_id = 50;
    param[1].data.oid_list.offer_id = &id[0];

    data.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
    data.number_of_params = 2;
    data.param = &param[0];

    status = APICasmCheckAuthorization(&data, auth_resp_cb, &tag);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_CheckAuthorization_Test5", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_INVALID_PARAMETERS);
}


/****************************************************************************
 *  Function Name : CUT_CaPurchase_CheckAuthorization_Test6
 *  Description   : Tests the negative scenario- offer ID's array NULL
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_CheckAuthorization_Test6(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    CASM_PURCHASE_AUTHORIZE_CHECK_PARAM param[2] = {0};
    CASM_AUTHORIZATION_CHECK_REQUEST data = {0};
    
    param[0].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_DEVICE_INFO;
    param[0].data.device_info = 0x01;

    param[1].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_OFFERID_LIST;

    data.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
    data.number_of_params = 2;
    data.param = &param[0];

    status = APICasmCheckAuthorization(&data, auth_resp_cb, &tag);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_CheckAuthorization_Test6", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_INVALID_PARAMETERS);
}


/****************************************************************************
 *  Function Name : CUT_CaPurchase_CheckAuthorization_Test7
 *  Description   : Tests the negative scenario- no offer id list param
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_CheckAuthorization_Test7(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    CASM_PURCHASE_AUTHORIZE_CHECK_PARAM param[1] = {0};
    CASM_AUTHORIZATION_CHECK_REQUEST data = {0};
    
    param[0].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_DEVICE_INFO;
    param[0].data.device_info = 0x01;

    data.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
    data.number_of_params = 1;
    data.param = &param[0];

    status = APICasmCheckAuthorization(&data, auth_resp_cb, &tag);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_CheckAuthorization_Test7", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_INVALID_PARAMETERS);
}



/****************************************************************************
 *  Function Name : CUT_CaPurchase_CheckAuthorization_Test8
 *  Description   : Tests the negative scenario- no device info param
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_CheckAuthorization_Test8(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    PURCHASE_OFFER_ID id[5] = {1,2,3,4,5};
    CASM_PURCHASE_AUTHORIZE_CHECK_PARAM param[1] = {0};
    CASM_AUTHORIZATION_CHECK_REQUEST data = {0};

    param[0].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_OFFERID_LIST;
    param[0].data.oid_list.num_of_offer_id = 0x05;
    param[0].data.oid_list.offer_id = &id[0];

    data.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
    data.number_of_params = 1;
    data.param = &param[0];

    status = APICasmCheckAuthorization(&data, auth_resp_cb, &tag);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_CheckAuthorization_Test8", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_INVALID_PARAMETERS);
}


/****************************************************************************
 *  Function Name : CUT_CaPurchase_CheckAuthorization_Test9
 *  Description   : Tests the negative scenario- invalid purchase type tag
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_CheckAuthorization_Test9(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    PURCHASE_OFFER_ID id[5] = {1,2,3,4,5};
    CASM_PURCHASE_AUTHORIZE_CHECK_PARAM param[2] = {0};
    CASM_AUTHORIZATION_CHECK_REQUEST data = {0};
    
    param[0].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_DEVICE_INFO;
    param[0].data.device_info = 0x01;

    param[1].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_OFFERID_LIST;
    param[1].data.oid_list.num_of_offer_id = 0x05;
    param[1].data.oid_list.offer_id = &id[0];

    data.purchase_type = CASM_PURCHASE_TYPE_SMART_CARD;
    data.number_of_params = 2;
    data.param = &param[0];

    status = APICasmCheckAuthorization(&data, auth_resp_cb, &tag);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_CheckAuthorization_Test9", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_NOT_SUPPORTED);
}



/****************************************************************************
 *  Function Name : CUT_CaPurchase_CheckAuthorization_Test10
 *  Description   : Tests the negative scenario- multiple sessions
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_CheckAuthorization_Test10(void)
{
    CASM_REQUEST_TAG tag[CA_HEPC_MAX_NUM_REQUESTS+1] = {0};
    GCA_STATUS status = GCA_ACTION_FAILED;
    PURCHASE_OFFER_ID id[5] = {1,2,3,4,5};
    CASM_PURCHASE_AUTHORIZE_CHECK_PARAM param[2] = {0};
    CASM_AUTHORIZATION_CHECK_REQUEST data = {0};
    USHORT i=0;
    
    param[0].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_DEVICE_INFO;
    param[0].data.device_info = 0x01;

    param[1].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_OFFERID_LIST;
    param[1].data.oid_list.num_of_offer_id = 0x05;
    param[1].data.oid_list.offer_id = &id[0];

    data.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
    data.number_of_params = 2;
    data.param = &param[0];

    for(i=0; i<=CA_HEPC_MAX_NUM_REQUESTS; i++)
    {
        status = APICasmCheckAuthorization(&data, auth_resp_cb, &tag[i]);
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_CheckAuthorization_Test10", " check status=0X%x",status));
    }
    for(i=0; i < CA_HEPC_MAX_NUM_REQUESTS; i++)
    {
        status = APICasmDestoryAuthorizationStatus(tag[i]);
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_CheckAuthorization_Test10", "destroy status=0X%x",status));
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_CheckAuthorization_Test10", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_OK);
}

/****************************************************************************
 *  Function Name : CUT_CaPurchase_CheckAuthorization_Test11
 *  Description   : Tests the positive scenario- auth callback
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_CheckAuthorization_Test11(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    PURCHASE_OFFER_ID id[5] = {1,2,3,4,5};
    CASM_PURCHASE_AUTHORIZE_CHECK_PARAM param[2] = {0};
    CASM_AUTHORIZATION_CHECK_REQUEST data = {0};
    CMDC_HEP_API_NotifyResponse_t response = {0x100, 0x200, 0x00, 0x00, CMDC_HEP_API_STATUS_OK, NULL};

    param[0].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_DEVICE_INFO;
    param[0].data.device_info = 0x01;

    param[1].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_OFFERID_LIST;
    param[1].data.oid_list.num_of_offer_id = 0x05;
    param[1].data.oid_list.offer_id = &id[0];

    data.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
    data.number_of_params = 2;
    data.param = &param[0];

    status = APICasmCheckAuthorization(&data, auth_resp_cb, &tag);

    response.user_tag = tag;
    OSTimeDly(500);
    CAHepcAuthorizationResponseCb(&response);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_CheckAuthorization_Test11", "status=0X%x",status));

    status = APICasmDestoryAuthorizationStatus(tag);
}


/****************************************************************************
 *  Function Name : CUT_CaPurchase_CheckAuthorization_Test12
 *  Description   : Tests the negative scenario- auth callback tag mismatch
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_CheckAuthorization_Test12(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    PURCHASE_OFFER_ID id[5] = {1,2,3,4,5};
    CASM_PURCHASE_AUTHORIZE_CHECK_PARAM param[2] = {0};
    CASM_AUTHORIZATION_CHECK_REQUEST data = {0};
    CMDC_HEP_API_NotifyResponse_t response = {0x100, 0x200, 0x00, 0x00, CMDC_HEP_API_STATUS_OK, NULL};

    param[0].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_DEVICE_INFO;
    param[0].data.device_info = 0x01;

    param[1].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_OFFERID_LIST;
    param[1].data.oid_list.num_of_offer_id = 0x05;
    param[1].data.oid_list.offer_id = &id[0];

    data.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
    data.number_of_params = 2;
    data.param = &param[0];

    status = APICasmCheckAuthorization(&data, auth_resp_cb, &tag);

    OSTimeDly(500);
    CAHepcAuthorizationResponseCb(&response);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_CheckAuthorization_Test12", "status=0X%x",status));

    status = APICasmDestoryAuthorizationStatus(tag);
}


/****************************************************************************
 *  Function Name : CUT_CaPurchase_CheckAuthorization_Test13
 *  Description   : Tests the negative scenario- auth callback error in response
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_CheckAuthorization_Test13(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    PURCHASE_OFFER_ID id[5] = {1,2,3,4,5};
    CASM_PURCHASE_AUTHORIZE_CHECK_PARAM param[2] = {0};
    CASM_AUTHORIZATION_CHECK_REQUEST data = {0};
    CMDC_HEP_API_NotifyResponse_t response = {0x100, 0x200, 0x00, 0x00, CMDC_HEP_API_STATUS_FAILED, NULL};

    param[0].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_DEVICE_INFO;
    param[0].data.device_info = 0x01;

    param[1].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_OFFERID_LIST;
    param[1].data.oid_list.num_of_offer_id = 0x05;
    param[1].data.oid_list.offer_id = &id[0];

    data.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
    data.number_of_params = 2;
    data.param = &param[0];

    status = APICasmCheckAuthorization(&data, auth_resp_cb, &tag);

    response.user_tag = tag;
    OSTimeDly(500);
    CAHepcAuthorizationResponseCb(&response);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_CheckAuthorization_Test13", "status=0X%x",status));

}

/****************************************************************************
 *  Function Name : CUT_CaPurchase_CheckAuthorization_Test1
 *  Description   : Test the positive scenario
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_GetAuthorizationStatus_Test1(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    PURCHASE_OFFER_ID id[5] = {1,2,3,4,5};
    CASM_PURCHASE_AUTHORIZE_CHECK_PARAM param[2] = {0};
    CASM_AUTHORIZATION_CHECK_REQUEST data = {0};
    CASM_GET_AUTHORIZATION_STATUS auth_status = {0};
    CASM_PURCHASE_AUTHORIZE_STATUS_PARAM auth_param[3] = {0};
    OFFER_ID_LIST *req_list = NULL;
    USHORT i=0;
    
    param[0].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_DEVICE_INFO;
    param[0].data.device_info = 0x01;

    param[1].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_OFFERID_LIST;
    param[1].data.oid_list.num_of_offer_id = 0x05;
    param[1].data.oid_list.offer_id = &id[0];

    data.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
    data.number_of_params = 2;
    data.param = &param[0];

    status = APICasmCheckAuthorization(&data, auth_resp_cb, &tag);

    auth_status.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
    auth_status.param = &auth_param[0];
    auth_status.number_of_params = 3;
    
    status = APICasmGetAuthorizationStatus(tag, CASM_OFFERID_LIST_REQUEST_TYPE_ALL, req_list, &auth_status);
    switch(auth_status.purchase_type)
    {
        case CASM_PURCHASE_TYPE_HEP_PURCHASE:
            for(i=0; i<(auth_status.number_of_params); i++,auth_status.param++)
            {
                CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_GetAuthorizationStatus_Test1", 
                "paramtype:%d status %d exp_date %d offer_id %d assetid %d", 
                auth_status.param->param_type,
                auth_status.param->data.hep.status,
                auth_status.param->data.hep.expiration_date,
                auth_status.param->data.hep.offer_id,
                auth_status.param->data.hep.asset_id));
            }
            break;
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_GetAuthorizationStatus_Test1", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_OK);
    APICasmDestoryAuthorizationStatus(tag);
}


/****************************************************************************
 *  Function Name : CUT_CaPurchase_CheckAuthorization_Test2
 *  Description   : Test the negative scenario- null auth status
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_GetAuthorizationStatus_Test2(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    OFFER_ID_LIST *req_list = NULL;

    status = APICasmGetAuthorizationStatus(tag, CASM_OFFERID_LIST_REQUEST_TYPE_ALL, req_list, NULL);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_GetAuthorizationStatus_Test2", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_INVALID_PARAMETERS);
}


/****************************************************************************
 *  Function Name : CUT_CaPurchase_CheckAuthorization_Test3
 *  Description   : Test the negative scenario- invalid request tag
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_GetAuthorizationStatus_Test3(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    CASM_GET_AUTHORIZATION_STATUS auth_status = {0};
    OFFER_ID_LIST *req_list = NULL;

    auth_status.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;

    status = APICasmGetAuthorizationStatus(0, CASM_OFFERID_LIST_REQUEST_TYPE_ALL, req_list, &auth_status);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_GetAuthorizationStatus_Test3", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_INVALID_PARAMETERS);
}


/****************************************************************************
 *  Function Name : CUT_CaPurchase_CheckAuthorization_Test4
 *  Description   : Test the negative scenario- invalid purchase type tag
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_GetAuthorizationStatus_Test4(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    CASM_GET_AUTHORIZATION_STATUS auth_status = {0};
    OFFER_ID_LIST *req_list = NULL;

    auth_status.purchase_type = CASM_PURCHASE_TYPE_SMART_CARD;

    status = APICasmGetAuthorizationStatus(tag, CASM_OFFERID_LIST_REQUEST_TYPE_ALL, req_list, &auth_status);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_GetAuthorizationStatus_Test4", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_NOT_SUPPORTED);
}


/****************************************************************************
 *  Function Name : CUT_CaPurchase_DestroyAuthorizationStatus_Test1
 *  Description   : Test the positive scenario
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_DestroyAuthorizationStatus_Test1(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    PURCHASE_OFFER_ID id[5] = {1,2,3,4,5};
    CASM_PURCHASE_AUTHORIZE_CHECK_PARAM param[2] = {0};
    CASM_AUTHORIZATION_CHECK_REQUEST data = {0};
    
    param[0].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_DEVICE_INFO;
    param[0].data.device_info = 0x01;

    param[1].param_type = AUTHORIZATION_REQUEST_PARAM_TYPE_OFFERID_LIST;
    param[1].data.oid_list.num_of_offer_id = 0x05;
    param[1].data.oid_list.offer_id = &id[0];

    data.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
    data.number_of_params = 2;
    data.param = &param[0];

    status = APICasmCheckAuthorization(&data, auth_resp_cb, &tag);
    status = APICasmDestoryAuthorizationStatus(tag);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_DestroyAuthorizationStatus_Test1", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_OK);

}


/****************************************************************************
 *  Function Name : CUT_CaPurchase_DoPurchase_Test1
 *  Description   : Test the positive scenario -  test hep purchase type with household id
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_DoPurchase_Test1(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    CASM_PURCHASE_REQ_BUY req_info = {0};
    CASM_PURCHASE_REQUEST_PARAM req_param[2];

    req_param[0].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_HOUSE_HOLD_ID;
    req_param[0].data.household.ptr = "1234";
    req_param[0].data.household.length = 4;

    req_param[1].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_OFFER_ID;
    req_param[1].data.offer_id = 12;
    
    req_info.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
    req_info.number_of_params = 2;
    req_info.param = &req_param[0];

    status = APICasmDoPurchase(&req_info, purc_resp_cb, &tag);
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_DoPurchase_Test1", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_OK);
}



/****************************************************************************
 *  Function Name : CUT_CaPurchase_DoPurchase_Test2
 *  Description   : Test the positive scenario -  test hep purchase type with device id
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_DoPurchase_Test2(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    CASM_PURCHASE_REQ_BUY req_info = {0};
    CASM_PURCHASE_REQUEST_PARAM req_param[2];

    req_param[0].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_DEVICE_INFO;
    req_param[0].data.device_info = 123456;
    
    req_param[1].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_OFFER_ID;
    req_param[1].data.offer_id = 123;
    
    req_info.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
    req_info.number_of_params = 2;
    req_info.param = &req_param[0];

    status = APICasmDoPurchase(&req_info, purc_resp_cb, &tag);
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_DoPurchase_Test2", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_OK);
}



/****************************************************************************
 *  Function Name : CUT_CaPurchase_DoPurchase_Test3
 *  Description   : Test the negative scenario -  test ca hep purchase type 
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_DoPurchase_Test3(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    CASM_PURCHASE_REQ_BUY req_info = {0};
    CASM_PURCHASE_REQUEST_PARAM req_param[3];
    HEADEND_PURCHASE_INFO info = {0};
    

    req_param[0].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_CA_HE_PUR_INFO;

    req_param[1].param_type = CASM_PURCHASE_OPTION_PARAM_TYPE_DVB_EVENT_REF;

    req_param[2].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_CA_OPTION_TAG;
        
    req_info.purchase_type = CASM_PURCHASE_TYPE_CA_HEP_PURCHASE;
    req_info.number_of_params = 3;
    req_info.param = &req_param[0];

    status = APICasmDoPurchase(&req_info, purc_resp_cb, &tag);
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_DoPurchase_Test3", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_UNSPECIFIED);
}



/****************************************************************************
 *  Function Name : CUT_CaPurchase_DoPurchase_Test4
 *  Description   : Test the negative scenario -  test smart card purchase type 
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_DoPurchase_Test4(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    CASM_PURCHASE_REQ_BUY req_info = {0};
    CASM_PURCHASE_REQUEST_PARAM req_param[3];
    HEADEND_PURCHASE_INFO info = {0};   

    req_param[0].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_CA_SC_PUR_INFO;

    req_param[1].param_type = CASM_PURCHASE_OPTION_PARAM_TYPE_DVB_EVENT_REF;

    req_param[2].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_CA_OPTION_TAG;
        
    req_info.purchase_type = CASM_PURCHASE_TYPE_SMART_CARD;
    req_info.number_of_params = 3;
    req_info.param = &req_param[0];

    status = APICasmDoPurchase(&req_info, purc_resp_cb, &tag);
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_DoPurchase_Test4", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_UNSPECIFIED);
}



/****************************************************************************
 *  Function Name : CUT_CaPurchase_DoPurchase_Test5
 *  Description   : Test the negative  scenario -  req info null
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_DoPurchase_Test5(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;

    status = APICasmDoPurchase(NULL, purc_resp_cb, &tag);
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_DoPurchase_Test5", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_INVALID_PARAMETERS);
}



/****************************************************************************
 *  Function Name : CUT_CaPurchase_DoPurchase_Test6
 *  Description   : Test the negative  scenario -  callback null
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_DoPurchase_Test6(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    CASM_PURCHASE_REQ_BUY req_info = {0};
    CASM_PURCHASE_REQUEST_PARAM req_param[2];

    req_param[0].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_HOUSE_HOLD_ID;
    req_param[0].data.household.ptr = "1234";
    req_param[0].data.household.length = 4;

    req_param[1].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_OFFER_ID;
    req_param[1].data.offer_id = 12;
    
    req_info.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
    req_info.number_of_params = 2;
    req_info.param = &req_param[0];

    status = APICasmDoPurchase(&req_info, NULL, &tag);
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_DoPurchase_Test6", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_INVALID_PARAMETERS);
}



/****************************************************************************
 *  Function Name : CUT_CaPurchase_DoPurchase_Test7
 *  Description   : Test the negative  scenario -  tag null
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_DoPurchase_Test7(void)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    CASM_PURCHASE_REQ_BUY req_info = {0};
    CASM_PURCHASE_REQUEST_PARAM req_param[2];

    req_param[0].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_HOUSE_HOLD_ID;
    req_param[0].data.household.ptr = "1234";
    req_param[0].data.household.length = 4;

    req_param[1].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_OFFER_ID;
    req_param[1].data.offer_id = 12;
    
    req_info.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
    req_info.number_of_params = 2;
    req_info.param = &req_param[0];

    status = APICasmDoPurchase(&req_info, purc_resp_cb, NULL);
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_DoPurchase_Test7", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_INVALID_PARAMETERS);
}


/****************************************************************************
 *  Function Name : CUT_CaPurchase_DoPurchase_Test8
 *  Description   : Test the negative  scenario - ca purchase info null
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_DoPurchase_Test8(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    CASM_PURCHASE_REQ_BUY req_info = {0};
    CASM_PURCHASE_REQUEST_PARAM req_param[1];
    HEADEND_PURCHASE_INFO info = {0};

    req_param[0].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_CA_HE_PUR_INFO;
    req_info.purchase_type = CASM_PURCHASE_TYPE_CA_HEP_PURCHASE;
    req_info.number_of_params = 1;
    req_info.param = &req_param[0];

    status = APICasmDoPurchase(&req_info, purc_resp_cb, &tag);
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_DoPurchase_Test8", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_UNSPECIFIED);
}



/****************************************************************************
 *  Function Name : CUT_CaPurchase_DoPurchase_Test9
 *  Description   : Test the negative  scenario - sc purchase info null
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_DoPurchase_Test9(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    CASM_PURCHASE_REQ_BUY req_info = {0};
    CASM_PURCHASE_REQUEST_PARAM req_param[1];
    HEADEND_PURCHASE_INFO info = {0};
    

    req_param[0].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_CA_SC_PUR_INFO;
        
    req_info.purchase_type = CASM_PURCHASE_TYPE_SMART_CARD;
    req_info.number_of_params = 1;
    req_info.param = &req_param[0];

    status = APICasmDoPurchase(&req_info, purc_resp_cb, &tag);
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_DoPurchase_Test9", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_UNSPECIFIED);
}


/****************************************************************************
 *  Function Name : CUT_CaPurchase_DoPurchase_Test10
 *  Description   : Test the negative  scenario - hep purchase both device id and householed id
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_DoPurchase_Test10(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    CASM_PURCHASE_REQ_BUY req_info = {0};
    CASM_PURCHASE_REQUEST_PARAM req_param[3];

    req_param[0].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_HOUSE_HOLD_ID;
    req_param[0].data.household.ptr = "1234";
    req_param[0].data.household.length = 4;

    req_param[1].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_OFFER_ID;
    req_param[1].data.offer_id = 12;

    req_param[2].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_DEVICE_INFO;
    req_param[2].data.device_info = 1;

    req_info.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
    req_info.number_of_params = 3;
    req_info.param = &req_param[0];

    status = APICasmDoPurchase(&req_info, purc_resp_cb, &tag);
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_DoPurchase_Test10", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_INVALID_PARAMETERS);
}


/****************************************************************************
 *  Function Name : CUT_CaPurchase_DoPurchase_Test11
 *  Description   : Test the positive scenario - purchase callback flow
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_DoPurchase_Test11(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    CASM_PURCHASE_REQ_BUY req_info = {0};
    CASM_PURCHASE_REQUEST_PARAM req_param[2];
    CMDC_HEP_API_NotifyResponse_t response = {0x100, 0x200, 0x00, 0x00, CMDC_HEP_API_STATUS_OK, NULL};

    req_param[0].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_HOUSE_HOLD_ID;
    req_param[0].data.household.ptr = "1234";
    req_param[0].data.household.length = 4;

    req_param[1].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_OFFER_ID;
    req_param[1].data.offer_id = 12;
    
    req_info.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
    req_info.number_of_params = 2;
    req_info.param = &req_param[0];

    status = APICasmDoPurchase(&req_info, purc_resp_cb, &tag);
    response.user_tag = tag;
    OSTimeDly(500);
    CAHepcPurchaseResponseCb(&response);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_DoPurchase_Test11", "status=0X%x",status));
}



/****************************************************************************
 *  Function Name : CUT_CaPurchase_DoPurchase_Test12
 *  Description   : Test the positive scenario - purchase callback response tag error
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_DoPurchase_Test12(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    CASM_PURCHASE_REQ_BUY req_info = {0};
    CASM_PURCHASE_REQUEST_PARAM req_param[2];
    CMDC_HEP_API_NotifyResponse_t response = {0x100, 0x200, 0x00, 0x00, CMDC_HEP_API_STATUS_OK, NULL};

    req_param[0].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_HOUSE_HOLD_ID;
    req_param[0].data.household.ptr = "1234";
    req_param[0].data.household.length = 4;

    req_param[1].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_OFFER_ID;
    req_param[1].data.offer_id = 12;
    
    req_info.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
    req_info.number_of_params = 2;
    req_info.param = &req_param[0];

    status = APICasmDoPurchase(&req_info, purc_resp_cb, &tag);

    OSTimeDly(500);
    CAHepcPurchaseResponseCb(&response);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_DoPurchase_Test12", "status=0X%x",status));

}



/****************************************************************************
 *  Function Name : CUT_CaPurchase_DoPurchase_Test13
 *  Description   : Test the negative scenario - purchase callback error in response
 *  Arguments In  : None.
 *  Modifies      :
 *  Returns       : None.
 ******************************************************************************/
static void CUT_CaPurchase_DoPurchase_Test13(void)
{
    CASM_REQUEST_TAG tag = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    CASM_PURCHASE_REQ_BUY req_info = {0};
    CASM_PURCHASE_REQUEST_PARAM req_param[2];
    CMDC_HEP_API_NotifyResponse_t response = {0x100, 0x200, 0x00, 0x00, CMDC_HEP_API_STATUS_FAILED, NULL};

    req_param[0].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_HOUSE_HOLD_ID;
    req_param[0].data.household.ptr = "1234";
    req_param[0].data.household.length = 4;

    req_param[1].param_type = CASM_PURCHASE_REQ_PARAM_TYPE_OFFER_ID;
    req_param[1].data.offer_id = 12;
    
    req_info.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
    req_info.number_of_params = 2;
    req_info.param = &req_param[0];

    status = APICasmDoPurchase(&req_info, purc_resp_cb, &tag);
    response.user_tag = tag;
    OSTimeDly(500);
    CAHepcPurchaseResponseCb(&response);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUT_CaPurchase_DoPurchase_Test13", "status=0X%x",status));
    CU_ASSERT_EQUAL(status, GCA_OK);
}


/****************************************************************************
 *
 *  Function Name : Cunit_Testsuite_Check_Authorization
 *  Description   : To Validate check authorization request API during purchase.
 *  Arguments In  : None.
 *  Modifies      : Add a particular suite to C-unit framework DB.
 *  Returns       : None.
 *
 ******************************************************************************/
void Cunit_Testsuite_Check_Authorization(void)
{
    CU_pSuite   suite_handle = NULL;
    CU_pTest    pT_Run = NULL;
    CU_ErrorCode error = CUE_SUCCESS;

    suite_handle = CU_add_suite( "CUT_CaPurchase_CheckAuthorization", Cunit_capurchase_init_suite, Cunit_capurchase_clean_suite );
    if (NULL == suite_handle)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Check_Authorization", "Test CUT_CaPurchase_CheckAuthorization started"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_CheckAuthorization_Test1", CUT_CaPurchase_CheckAuthorization_Test1);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Check_Authorization", "Test1:CUT_CaPurchase_CheckAuthorization_Test1"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_CheckAuthorization_Test2", CUT_CaPurchase_CheckAuthorization_Test2);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Check_Authorization", "Test2:CUT_CaPurchase_CheckAuthorization_Test2"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_CheckAuthorization_Test3", CUT_CaPurchase_CheckAuthorization_Test3);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Check_Authorization", "Test3:CUT_CaPurchase_CheckAuthorization_Test3"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_CheckAuthorization_Test4", CUT_CaPurchase_CheckAuthorization_Test4);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Check_Authorization", "Test4:CUT_CaPurchase_CheckAuthorization_Test4"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_CheckAuthorization_Test5", CUT_CaPurchase_CheckAuthorization_Test5);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Check_Authorization", "Test5:CUT_CaPurchase_CheckAuthorization_Test5"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_CheckAuthorization_Test6", CUT_CaPurchase_CheckAuthorization_Test6);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Check_Authorization", "Test6:CUT_CaPurchase_CheckAuthorization_Test6"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_CheckAuthorization_Test7", CUT_CaPurchase_CheckAuthorization_Test7);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Check_Authorization", "Test7:CUT_CaPurchase_CheckAuthorization_Test7"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_CheckAuthorization_Test8", CUT_CaPurchase_CheckAuthorization_Test8);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Check_Authorization", "Test8:CUT_CaPurchase_CheckAuthorization_Test8"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_CheckAuthorization_Test9", CUT_CaPurchase_CheckAuthorization_Test9);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Check_Authorization", "Test9:CUT_CaPurchase_CheckAuthorization_Test9"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_CheckAuthorization_Test10", CUT_CaPurchase_CheckAuthorization_Test10);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Check_Authorization", "Test10:CUT_CaPurchase_CheckAuthorization_Test10"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_CheckAuthorization_Test11", CUT_CaPurchase_CheckAuthorization_Test11);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Check_Authorization", "Test11:CUT_CaPurchase_CheckAuthorization_Test11"));
    }

     pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_CheckAuthorization_Test12", CUT_CaPurchase_CheckAuthorization_Test12);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Check_Authorization", "Test12:CUT_CaPurchase_CheckAuthorization_Test12"));
    }

     pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_CheckAuthorization_Test13", CUT_CaPurchase_CheckAuthorization_Test13);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Check_Authorization", "Test13:CUT_CaPurchase_CheckAuthorization_Test13"));
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Check_Authorization", "Test Suite:CUT_CaPurchase_CheckAuthorization Completed suite_handle[0x%X]", suite_handle));
}



/****************************************************************************
 *
 *  Function Name : Cunit_Testsuite_Get_Authorization_Status
 *  Description   : To Validate get authorization status API during purchase.
 *  Arguments In  : None.
 *  Modifies      : Add a particular suite to C-unit framework DB.
 *  Returns       : None.
 *
 ******************************************************************************/
void Cunit_Testsuite_Get_Authorization_Status(void)
{
    CU_pSuite   suite_handle = NULL;
    CU_pTest    pT_Run = NULL;
    CU_ErrorCode error = CUE_SUCCESS;

    suite_handle = CU_add_suite( "CUT_CaPurchase_GetAuthorizationStatus", Cunit_capurchase_init_suite, Cunit_capurchase_clean_suite );
    if (NULL == suite_handle)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Get_Authorization_Status", "Test CUT_CaPurchase_GetAuthorizationStatus started"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_GetAuthorizationStatus_Test1", CUT_CaPurchase_GetAuthorizationStatus_Test1);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Get_Authorization_Status", "Test1:CUT_CaPurchase_GetAuthorizationStatus_Test1"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_GetAuthorizationStatus_Test2", CUT_CaPurchase_GetAuthorizationStatus_Test2);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Get_Authorization_Status", "Test2:CUT_CaPurchase_GetAuthorizationStatus_Test2"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_GetAuthorizationStatus_Test3", CUT_CaPurchase_GetAuthorizationStatus_Test3);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Get_Authorization_Status", "Test3:CUT_CaPurchase_GetAuthorizationStatus_Test3"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_GetAuthorizationStatus_Test4", CUT_CaPurchase_GetAuthorizationStatus_Test4);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Get_Authorization_Status", "Test4:CUT_CaPurchase_GetAuthorizationStatus_Test4"));
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Get_Authorization_Status", "Test Suite:CUT_CaPurchase_GetAuthorizationStatus Completed suite_handle[0x%X]", suite_handle));
}



/****************************************************************************
 *
 *  Function Name : Cunit_Testsuite_Destroy_Authorization_Status
 *  Description   : To Validate destroy authorization API during purchase.
 *  Arguments In  : None.
 *  Modifies      : Add a particular suite to C-unit framework DB.
 *  Returns       : None.
 *
 ******************************************************************************/
void Cunit_Testsuite_Destroy_Authorization_Status(void)
{
    CU_pSuite   suite_handle = NULL;
    CU_pTest    pT_Run = NULL;
    CU_ErrorCode error = CUE_SUCCESS;

    suite_handle = CU_add_suite( "CUT_CaPurchase_DestroyAuthorizationStatus", Cunit_capurchase_init_suite, Cunit_capurchase_clean_suite );
    if (NULL == suite_handle)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Destroy_Authorization_Status", "Test CUT_CaPurchase_DestroyAuthorizationStatus started"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_DestroyAuthorizationStatus_Test1", CUT_CaPurchase_DestroyAuthorizationStatus_Test1);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Destroy_Authorization_Status", "Test1:CUT_CaPurchase_DestroyAuthorizationStatus_Test1"));
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_Destroy_Authorization_Status", "Test Suite:CUT_CaPurchase_DestroyAuthorizationStatus Completed suite_handle[0x%X]", suite_handle));
}



/****************************************************************************
 *
 *  Function Name : Cunit_Testsuite_DoPurchase
 *  Description   : To Validate purchase API during purchase.
 *  Arguments In  : None.
 *  Modifies      : Add a particular suite to C-unit framework DB.
 *  Returns       : None.
 *
 ******************************************************************************/
void Cunit_Testsuite_DoPurchase(void)
{
    
    CU_pSuite   suite_handle = NULL;
    CU_pTest    pT_Run = NULL;
    CU_ErrorCode error = CUE_SUCCESS;

    suite_handle = CU_add_suite( "CUT_CaPurchase_DoPurchase", Cunit_capurchase_init_suite, Cunit_capurchase_clean_suite );
    if(NULL == suite_handle)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_DoPurchase", "Test CUT_CaPurchase_DoPurchase started"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_DoPurchase_Test1", CUT_CaPurchase_DoPurchase_Test1);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_DoPurchase", "Test1:CUT_CaPurchase_DoPurchase_Test1"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_DoPurchase_Test2", CUT_CaPurchase_DoPurchase_Test2);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_DoPurchase", "Test2:CUT_CaPurchase_DoPurchase_Test2"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_DoPurchase_Test3", CUT_CaPurchase_DoPurchase_Test3);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_DoPurchase", "Test3:CUT_CaPurchase_DoPurchase_Test3"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_DoPurchase_Test4", CUT_CaPurchase_DoPurchase_Test4);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_DoPurchase", "Test4:CUT_CaPurchase_DoPurchase_Test4"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_DoPurchase_Test5", CUT_CaPurchase_DoPurchase_Test5);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_DoPurchase", "Test5:CUT_CaPurchase_DoPurchase_Test5"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_DoPurchase_Test6", CUT_CaPurchase_DoPurchase_Test6);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_DoPurchase", "Test6:CUT_CaPurchase_DoPurchase_Test6"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_DoPurchase_Test7", CUT_CaPurchase_DoPurchase_Test7);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_DoPurchase", "Test7:CUT_CaPurchase_DoPurchase_Test7"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_DoPurchase_Test8", CUT_CaPurchase_DoPurchase_Test8);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_DoPurchase", "Test8:CUT_CaPurchase_DoPurchase_Test8"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_DoPurchase_Test9", CUT_CaPurchase_DoPurchase_Test9);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_DoPurchase", "Test9:CUT_CaPurchase_DoPurchase_Test9"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_DoPurchase_Test10", CUT_CaPurchase_DoPurchase_Test10);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_DoPurchase", "Test10:CUT_CaPurchase_DoPurchase_Test10"));
    }

     pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_DoPurchase_Test11", CUT_CaPurchase_DoPurchase_Test11);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_DoPurchase", "Test11:CUT_CaPurchase_DoPurchase_Test11"));
    }

    pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_DoPurchase_Test12", CUT_CaPurchase_DoPurchase_Test12);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_DoPurchase", "Test12:CUT_CaPurchase_DoPurchase_Test12"));
    }

      pT_Run  = CU_add_test(suite_handle, "CUT_CaPurchase_DoPurchase_Test13", CUT_CaPurchase_DoPurchase_Test13);
    if(pT_Run == NULL)
    {
        error = CU_get_error();
        CU_cleanup_registry();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_DoPurchase", "Test13:CUT_CaPurchase_DoPurchase_Test13"));
    }
    
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cunit_Testsuite_DoPurchase", "Test Suite:CUT_CaPurchase_DoPurchase Completed suite_handle[0x%X]", suite_handle));
}

/****************************************************************************
 *
 *  Function Name : CUNIT_Test_CaPurchase
 *  Description   : To Initialize C-unit and configure run mode & output type.
 *
 *  Arguments In  : None.
 *
 *  Modifies      : None.
 *
 *  Returns       : None.
 *
 ******************************************************************************/

void CUNIT_Test_CaPurchase(void)
{
    CU_ErrorCode error = CUE_SUCCESS;
#if 1
    /*for console mode*/
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUNIT_Test_CaPurchase", "CUNIT Test case started>>>>>>>>>>>>>>>>>>"));
    if (CUE_SUCCESS != CU_initialize_registry() )
    {
        error = CU_get_error();
    }
    Cunit_Testsuite_Check_Authorization();
    Cunit_Testsuite_Get_Authorization_Status();
    Cunit_Testsuite_Destroy_Authorization_Status();
    Cunit_Testsuite_DoPurchase();

#ifdef CUNIT_USE_BASIC
    CU_basic_run_tests();
    error = CU_get_error();
#else
    CU_set_output_filename("/NDS/bin/capurchase");
    CU_automated_run_tests();
    error = CU_list_tests_to_file();
    CU_cleanup_registry();

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CUNIT_Test_CaPurchase", "CUNIT Test case Stopped<<<<<<<<<<<<<<<<<<"));

#endif 
#else
    /*for basic mode*/
    CU_initialize_registry();
    CU_basic_set_mode( CU_BRM_VERBOSE );
    Cunit_Testsuite_Level1_scan();
    Cunit_Testsuite_Level2_scan();
    CU_basic_run_tests();
#endif /* #if 1 */
}

#endif /*CORE_DVBT2_SUPPORT*/

