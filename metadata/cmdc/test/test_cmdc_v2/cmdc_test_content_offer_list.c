#include "test_cmdc_v2.h"

#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"

#include "test_cmdc_v2.h"

#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"

#define MAXPROP 30

extern CMDC_API_Object_Handle         g_response_handle;

static uint32_t prop_ids[MAXPROP] = {
                                        CMDC_API_PROPERTY_OFFER_I_ID,
                                        CMDC_API_PROPERTY_OFFER_SYSTIME_START_DATETIME,
                                        CMDC_API_PROPERTY_OFFER_SYSTIME_EXPIRY_DATETIME,
                                        CMDC_API_PROPERTY_OFFER_I_PLANNER_RETENTION_DAYS,
                                        CMDC_API_PROPERTY_OFFER_S_DESCRIPTION,
                                        CMDC_API_PROPERTY_OFFER_S_OFFER_PAYLOAD,
                                        CMDC_API_PROPERTY_OFFER_I_OFFER_PAYLOAD_SIZE,
                                        CMDC_API_PROPERTY_OFFER_S_LOCATOR,
                                        CMDC_API_PROPERTY_OFFER_SYSTIME_LASTBUY_DATETIME,

                                        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_I64_PRICE ,
                                        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_OPPV    ,
                                        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION,
                                        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_DRM_FREE,
                                        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL,
                                        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_IPPV,
                                        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_ISU,
                                        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_HAS_FECM,
                                        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_BUNDLE,
                                        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_SYSTIME_RENTAL_DURATION,
                                        CMDC_API_PROPERTY_OFFER_S_NAME,
                                        CMDC_API_PROPERTY_OFFER_I_PRIORITY,
                                        CMDC_API_PROPERTY_MEDIA_S_URI,
                                        CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
                                        CMDC_API_PROPERTY_MEDIA_S_MIME_TYPE,
                                        CMDC_API_PROPERTY_MEDIA_B_ADULT,

                                        CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_S_COOKIE,

                                        CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_S_OFFER_ID,

                                        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_S_UID,
                                        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_I_MESSAGE_REFERENCE,
                                        CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_S_CURRENCY
                                    };


static CMDC_API_Filter_Info_t *filterInfo = NULL;
static CMDC_API_Sort_Info_t   *sortInfo = NULL;
static CMDC_API_Client_Handle client_handle;

static void Verify_Offer_response_1(void);
static void verify_Offer_priority(void);
static void Test_ContentOfferList_Request(void);
static void test_offer_Request_for_purchaseOptions(void);

static void Test_ContentOfferList_Request(void)
{

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;

    CMDC_API_Request_Config_Params_t      config_params;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content/3323/offers?currency=10&caSystemId=120&lang=eng&clientId=987&locator=sampleLocator&skipIndex=0&count=2&filter=entitled~true&sort=%2balpha";
    uint32_t                              dif, uiIndex;
    SYSTEMLANG_ISO639                     default_lang;

    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_ContentOfferList_Request"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

/*Generation of testURL*/
    urlgenerate(url_str,test_url);

/*creating request handle*/
    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));


/*Creation of Property collection handle*/
    status = CMDC_API_Create_PropertyCollection(client_handle, (uint32_t)MAXPROP, prop_ids, &prop_coll_handle);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

/*
 *Creating Collection of filter for the Offer List
 *Initialize filter parameters
 */

    filterInfo = CMDC_MALLOC(10 * sizeof(CMDC_API_Filter_Info_t));
/*Setting the filterInfo*/
    filterInfo[0].filter_param_id   = CMDC_API_FILTER_S_CURRENCY;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.str_handle  = malloc(sizeof(SYSTEMSTRING_Handle));
    if(SYSTEMSTRING_CreateLong((uint8_t *)"10", 2U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[0].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_CA_SYSTEM_ID;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = 120;

    filterInfo[2].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filterInfo[2].num_of_values = 1;
    filterInfo[2].value.sysloc_handle = CMDC_MALLOC(sizeof(SYSTEMLOCATOR_Handle));
    *(filterInfo[2].value.sysloc_handle) = 0;
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[2].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[2].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"3323") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    filterInfo[3].filter_param_id = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[3].num_of_values = 1;
    filterInfo[3].value.syslang_handle = CMDC_MALLOC(sizeof(SYSTEMLANG_ISO639));
    (SYSTEMLANG_MapIso639((uint8_t *)"eng", (filterInfo[3].value.syslang_handle)) == CMDC_API_STATUS_OK)?\
                                                 CMDC_TEST_PRINT(("SYSTEMLANG_MapIso639 PASSED")):\
                                                 CMDC_TEST_PRINT(("SYSTEMLANG_MapIso639 FAILED"));

    filterInfo[4].filter_param_id = CMDC_API_FILTER_S_CLIENT_ID;
    filterInfo[4].num_of_values = 1;
    filterInfo[4].value.str_handle = CMDC_MALLOC(sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"987", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang,
                                     true, &(filterInfo[4].value.str_handle[0]));

    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[5].filter_param_id = CMDC_API_FILTER_B_IS_PURCHASABLE;
    filterInfo[5].num_of_values = 1;
    filterInfo[5].value.bool_value = CMDC_MALLOC(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[5].value.bool_value) = CMDC_API_BOOLEAN_FALSE;

    filterInfo[6].filter_param_id = CMDC_API_FILTER_S_LOCATOR;
    filterInfo[6].num_of_values = 1;
    filterInfo[6].value.str_handle = CMDC_MALLOC(sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"sampleLocator", 13U, SYSTEMSTRING_ENCODING_UTF8, default_lang,
                                     true, &(filterInfo[6].value.str_handle[0]));

    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[7].filter_param_id = CMDC_API_FILTER_I_SKIP_INDEX;
    filterInfo[7].num_of_values = 1;
    filterInfo[7].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[7].value.int_value) = 0;

    filterInfo[8].filter_param_id = CMDC_API_FILTER_I_COUNT;
    filterInfo[8].num_of_values = 1;
    filterInfo[8].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[8].value.int_value) = 2;

    filterInfo[9].filter_param_id = CMDC_API_FILTER_B_FILTER_IS_ENTITLED;
    filterInfo[9].num_of_values = 1;
    filterInfo[9].value.bool_value = CMDC_MALLOC(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[9].value.bool_value) = CMDC_API_BOOLEAN_TRUE;

    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

/*Set Filter Parameter*/
    status = CMDC_API_Set_FilterParams(request_handle, 10, filterInfo);


    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

/*Initialize sort parameters*/
    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

/*Setting SortInfo*/
    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

/*Set sort parameters*/
    status = CMDC_API_Set_SortParams(request_handle, 1, sortInfo);

    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

/*Initialize configuration parameters*/
    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_OFFER_LIST;

/*Configure request*/
    status = CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);

     if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

/*Perform request*/
    status=CMDC_API_Perform_Request(request_handle);

    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

/*Genterate RequestURL for testing purpose*/
    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);

    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)url_str);

    CU_ASSERT_EQUAL(0, dif);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

/*Free Request Url*/
    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

/*Wait for response*/
    status = TEST_WaitForResponse(CMDC_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

/*Open test result file and obtain handle*/
    if(g_response_handle != CMDC_API_INVALID_HANDLE)
    {
        Verify_Offer_response_1();
//verify_Offer_priority();
    }

    SYSTEMSTRING_Destroy(filterInfo[0].value.str_handle[0]);
    SYSTEMLOCATOR_Delete(filterInfo[2].value.sysloc_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[4].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[6].value.str_handle[0]);
    for(uiIndex = 0U; uiIndex < 10U; uiIndex++)
    {
        free(filterInfo[uiIndex].value.str_handle);
    }
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

}


static void verify_Offer_priority(void)
{

    SYSTEM_STATUS                         lStatus = CMDC_API_STATUS_FAILED;

    CMDC_API_Object_Handle                offer_handle   = 0U;
    CMDC_API_Object_Handle                cmdc_purchase_options   = 0U;
    CMDC_API_Object_Handle                cmdc_purchaseOpt   = 0U;
    CMDC_API_Object_Handle                monetary_handle   = 0U;
    CMDC_API_Object_Handle                promotionType_handle   = 0U;
    SYSTEMSTRING_Handle                   act_prop_value = 0;
    uint32_t messageRef = 0;
    uint32_t promotion = 0;
    uint32_t num_act_objs= 0;
    uint32_t num_elmts = 1;
    uint32_t discountPercentage = 0;
    uint64_t number64 = 0;
    uint64_t finalPrice = 0;

    CMDC_TEST_DECLARE_FUNC(("verify_Offer_priority"));

    do
    {

        lStatus = CMDC_API_Get_PropertyCount(g_response_handle,
                                            (uint32_t)CMDC_API_PROPERTY_OFFER_OBJECT,
                                            &num_act_objs);
        CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
        CMDC_TEST_ERROR(("[A]Expected Number of CMDC_API_PROPERTY_OFFER_OBJECT %d ", num_act_objs));
        if(CMDC_API_STATUS_OK != lStatus)
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_PropertyCount Failed"));
            break;
        }
        CU_ASSERT_EQUAL(num_act_objs, 1);

/*...........Get property object OFFER HANDLE...............*/
        if((lStatus = CMDC_API_Get_PropertyObject(g_response_handle,
                                                  (uint32_t)CMDC_API_PROPERTY_OFFER_OBJECT,
                                                  0,
                                                  &num_act_objs,
                                                  &offer_handle)) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_PropertyObject Failed"));

        }
        CMDC_TEST_ERROR(("[A] Expected handle of CMDC_API_PROPERTY_OFFER_OBJECT %p ", offer_handle));
        num_act_objs = 0;
        lStatus = CMDC_API_Get_PropertyCount(offer_handle,
                                            (uint32_t)CMDC_API_PROPERTY_OFFER_OBJECT_PURCHASE_OPTIONS,
                                            &num_act_objs);
        CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
        CMDC_TEST_ERROR(("[A]Expected Number of CMDC_API_PROPERTY_OFFER_OBJECT_PURCHASE_OPTIONS in OFFER: %d ", num_act_objs));
        num_act_objs = 0;
        if(CMDC_API_STATUS_OK != lStatus)
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_PropertyCount Failed"));
        }
        if(1 != num_act_objs)
        {
            CMDC_TEST_ERROR(("Expected Num Of Objs and Actual Num Of Objs are not equal"));
        }

        num_act_objs = 1U;
/*...........Get property object PURCHASE OPTIONS...............*/
        if((lStatus = CMDC_API_Get_PropertyObject(offer_handle,
                                                  (uint32_t)CMDC_API_PROPERTY_OFFER_OBJECT_PURCHASE_OPTIONS,
                                                  0,
                                                  &num_act_objs,
                                                  &cmdc_purchase_options)) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_PropertyObject Failed"));

        }
        CMDC_TEST_ERROR(("[A]Expected handle of CMDC_API_PROPERTY_OFFER_OBJECT_PURCHASE_OPTIONS in OFFER: %p ", cmdc_purchase_options));

        if((lStatus = CMDC_API_Get_PropertyCount(cmdc_purchase_options,
                                                  (uint32_t)CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_OBJECT_PURCHASE_OPTION,//CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_OBJECT_PURCHASE_INFO,
                                                  &num_act_objs)) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_PropertyObject Failed"));

        }
        CMDC_TEST_ERROR(("[A]Expected Number of CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_OBJECT_PURCHASE_OPTION %d ", num_act_objs));

        num_elmts = 1;

        lStatus = CMDC_API_Create_PropertyString(cmdc_purchase_options,
                                                 CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_S_COOKIE,
                                                 0,
                                                 &num_elmts,
                                                 &act_prop_value);
        CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
        if(CMDC_API_STATUS_OK != lStatus)
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_PropertyString Failed"));
        }

        SYSTEMSTRING_Destroy(act_prop_value);

        num_elmts = 1;

        lStatus = CMDC_API_Create_PropertyString(cmdc_purchase_options,
                                             CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_S_OFFER_ID,
                                             0,
                                             &num_elmts,
                                             &act_prop_value);
        CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
        if(CMDC_API_STATUS_OK != lStatus)
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_PropertyString Failed"));
        }

        SYSTEMSTRING_Destroy(act_prop_value);

/*...........Get property object PURCHASE INFO...............*/
        if((lStatus = CMDC_API_Get_PropertyObject(cmdc_purchase_options,
                                                  (uint32_t)CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT,
                                                  0,
                                                  &num_act_objs,
                                                  &cmdc_purchaseOpt)) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_PropertyObject Failed"));

        }
        CMDC_TEST_ERROR(("[A]Expected Number of CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_OBJECT_PURCHASE_OPTION %d ", num_act_objs));

        num_elmts = 1;

        lStatus = CMDC_API_Get_PropertyInt(cmdc_purchaseOpt,
                                             CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_I_MESSAGE_REFERENCE,
                                             0,
                                             &num_elmts,
                                             &messageRef);
        CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
        if(CMDC_API_STATUS_OK != lStatus)
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_PropertyString Failed"));
        }
        CMDC_TEST_ERROR(("[A]Expected Number value of CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_I_MESSAGE_REFERENCE %d|%d ", num_elmts,messageRef));


/*............Get property object MONETARY..............*/
         if((lStatus = CMDC_API_Get_PropertyObject(cmdc_purchaseOpt,
                                                  (uint32_t)CMDC_HEP_API_PROPERTY_MONETARY_OBJECT,
                                                  0,
                                                  &num_act_objs,
                                                  &monetary_handle)) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_PropertyObject Failed"));

        }
        CMDC_TEST_ERROR(("[A] Expected handle of CMDC_HEP_API_PROPERTY_MONETARY_OBJECT %p ", monetary_handle));

        lStatus = CMDC_API_Get_PropertyInt(monetary_handle,
                                             CMDC_HEP_API_PROPERTY_MONETARY_I_PROMOTION,
                                             0,
                                             &num_elmts,
                                             &promotion);
        CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
        if(CMDC_API_STATUS_OK != lStatus)
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_PropertyString Failed"));
        }
        CMDC_TEST_ERROR(("[A]Expected Number value of CMDC_HEP_API_PROPERTY_MONETARY_I_PROMOTION %d ", promotion));
/*............Get property object PROMOTION(promotionType)............*/
         if((lStatus = CMDC_API_Get_PropertyObject(cmdc_purchaseOpt,
                                                  (uint32_t)CMDC_HEP_API_PROPERTY_PROMOTION_OBJECT,
                                                  0,
                                                  &num_act_objs,
                                                  &promotionType_handle)) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_PropertyObject Failed"));

        }
        CMDC_TEST_ERROR(("[A] Expected handle of CMDC_HEP_API_PROPERTY_PROMOTION_OBJECT %d ", num_act_objs));

        lStatus = CMDC_API_Get_PropertyInt(promotionType_handle,
                                           CMDC_HEP_API_PROPERTY_PROMOTION_I_DISCOUNT_PERCENTAGE,
                                           0,
                                           &num_elmts,
                                           &discountPercentage);
        CMDC_TEST_ERROR(("[A] %d CMDC_HEP_API_PROPERTY_PROMOTION_I_DISCOUNT_PERCENTAGE : %d",num_elmts,discountPercentage));
        CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
        lStatus = CMDC_API_Get_PropertyInt64(promotionType_handle,
                                           CMDC_HEP_API_PROPERTY_PROMOTION_I64_DISCOUNT_AMOUNT,
                                           0,
                                           &num_elmts,
                                           &number64);
        CMDC_TEST_ERROR(("[A] %d CMDC_HEP_API_PROPERTY_PROMOTION_I64_DISCOUNT_AMOUNT : [%d]",num_elmts,number64));
        CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
        lStatus = CMDC_API_Get_PropertyInt64(promotionType_handle,
                                           CMDC_HEP_API_PROPERTY_PROMOTION_I64_FINAL_PRICE,
                                           0,
                                           &num_elmts,
                                           &finalPrice);
        CMDC_TEST_ERROR(("[A] %d CMDC_HEP_API_PROPERTY_PROMOTION_I64_DISCOUNT_AMOUNT : [%d]",num_elmts,finalPrice));
        CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

        if(CMDC_API_STATUS_OK != lStatus)
        {
            CMDC_TEST_ERROR(("CMDC_API_Get_Property Failed"));
        }
        CMDC_TEST_ERROR(("[A]Expected Number value of CMDC_HEP_API_PROPERTY_MONETARY_I_PROMOTION %d ", promotion));

    }while(0);

        CMDC_TEST_FUNC_EXIT("verify_Offer_priority");

}

static void Verify_Offer_response_1(void)
{
    /*Test response*/
    SYSTEM_STATUS                         status;
    TEST_CMDC_RESULT_HANDLE               result_handle;
    uint32_t                              offer_count = 0;
    CMDC_API_Object_Handle                offer_handles[10];
    uint32_t                              offer_indx;
    uint32_t                              drm_indx = 0;
    uint32_t                              drm_count = 0;
    CMDC_API_Object_Handle                drm_handle;
    uint32_t                              media_indx = 0;
    uint32_t                              media_count = 0;
    CMDC_API_Object_Handle                media_handle;
    uint32_t                              purchaseOptions_indx = 0;
    uint32_t                              purchaseOptions_count = 0;
    CMDC_API_Object_Handle                purchaseOptions_handle;

    uint32_t                              purchaseOption_indx = 0;
    uint32_t                              purchaseOption_count = 0;
    CMDC_API_Object_Handle                purchaseOption_handle;
    CMDC_TEST_DECLARE_FUNC("Verify_Offer_response_1");

/*Open test result file and obtain handle*/
    status = TEST_CMDC_OpenTestResults((uint8_t *)"test_Content_Offer_1.cfg",&result_handle);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(status == TEST_CMDC_STATUS_OK)
    {
/*Verification of number of object and object handle.*/
        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                            g_response_handle,
                                            TEST_CMDC_OBJECT_TYPE_OFFER_LIST,
                                            CMDC_API_PROPERTY_OFFER_OBJECT,
                                            0,
                                            &offer_count,
                                            offer_handles);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
        for(offer_indx = 0; offer_indx < offer_count; offer_indx++)
        {
/*Verification of number of response sub object with in objects*/
            status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                offer_handles[offer_indx],
                                                CMDC_API_PROPERTY_OFFER_OBJECT,
                                                MAXPROP,
                                                prop_ids,
                                                offer_indx);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);


/*ndsDRMattribute Object handle and count of object in response*/
            status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                offer_handles[offer_indx],
                                                CMDC_API_PROPERTY_OFFER_OBJECT,
                                                CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_OBJECT,
                                                offer_indx,
                                                &drm_count,
                                                &drm_handle);


            for(drm_indx = 0; drm_indx < drm_count; drm_indx++)
            {


                status |= TEST_CMDC_VerifyResponseObject(result_handle,
                                                        drm_handle,
                                                        CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_OBJECT,
                                                        MAXPROP,
                                                        prop_ids,
                                                        (offer_indx + drm_indx));
                CMDC_TEST_ERROR(("[A]drm_index[%d]| count [%d]",drm_indx,drm_count));
            }
           CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

/*media Object handle and count of object in response*/
            status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                offer_handles[offer_indx],
                                                CMDC_API_PROPERTY_OFFER_OBJECT,
                                                CMDC_API_PROPERTY_MEDIA_OBJECT,
                                                offer_indx,
                                                &media_count,
                                                &media_handle);
/*Number of object recived in response, check for the properties*/
            for(media_indx = 0; media_indx < media_count; media_indx++)
            {
                status |= TEST_CMDC_VerifyResponseObject(result_handle,
                                                        media_handle,
                                                        CMDC_API_PROPERTY_MEDIA_OBJECT,
                                                        MAXPROP,
                                                        prop_ids,
                                                        (offer_indx + media_indx));
                CMDC_TEST_ERROR(("[A]media_indx[%d] | count [%d]",media_indx, media_count));
            }
           CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

/*purchaseOptions Object handle and count of object in response.
  purchaseOptions,purchaseInfo and purchaseOption need to get verfied for only
  first offer.
  */
            if(0 == offer_indx)/*As 1st offer has purchaseOptions object and property.*/
            {
                status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                    offer_handles[offer_indx],
                                                    CMDC_API_PROPERTY_OFFER_OBJECT,
                                                    CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_OBJECT,
                                                    offer_indx,
                                                    &purchaseOptions_count,
                                                    &purchaseOptions_handle);

                for(purchaseOptions_indx = 0; purchaseOptions_indx < purchaseOptions_count; purchaseOptions_indx++)
                {
                   status |= TEST_CMDC_VerifyResponseObject(result_handle,
                                                           purchaseOptions_handle,
                                                           CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_OBJECT,
                                                           MAXPROP,
                                                           prop_ids,
                                                           purchaseOptions_indx);
                    CMDC_TEST_ERROR(("[A]purchaseOptions_indx[%d]| count [%d] | offer_index [%d]",purchaseOptions_indx, purchaseOptions_count, offer_indx));
                }
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

/*purchase Option Object handle and count of object in response*/
               status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                   purchaseOptions_handle,
                                                    CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_OBJECT,
                                                    CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT,
                                                    0,
                                                    &purchaseOption_count,
                                                    &purchaseOption_handle);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                for(purchaseOption_indx = 0; purchaseOption_indx < purchaseOption_count; purchaseOption_indx++)
                {
                   status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                           purchaseOption_handle,
                                                           CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT,
                                                           MAXPROP,
                                                           prop_ids,
                                                           purchaseOption_indx);
                    CMDC_TEST_ERROR(("[A]purchaseOption_indx[%d]| count [%d]",purchaseOption_indx,purchaseOption_count));
                }
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
            }
        }

    }
    else
    {
        CMDC_TEST_DEBUG(("TEST_CMDC_OpenTestResults : Failed"));
    }

/*Close test results*/
    status = TEST_CMDC_CloseTestResults(result_handle);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_offer_Request_for_purchaseOptions()
{
    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;

    CMDC_API_Request_Config_Params_t      config_params;

    uint8_t                               *cmdc_url;
    uint8_t                               test_url[] = "/cmdc/content/3323/offers?currency=10&caSystemId=120&lang=eng&clientId=987&locator=sampleLocator&skipIndex=0&sort=%2balpha";
    uint32_t                              dif, uiIndex;
    SYSTEMLANG_ISO639                     default_lang;
    static uint32_t prop_ids_1[10] = {
                                            CMDC_API_PROPERTY_OFFER_I_ID,

                                            CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_S_COOKIE,

                                            CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_S_OFFER_ID,

                                            CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_S_UID,
                                            CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_I_MESSAGE_REFERENCE,
                                            CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_S_CURRENCY,
                                            CMDC_HEP_API_PROPERTY_MONETARY_I_PROMOTION,
                                            CMDC_HEP_API_PROPERTY_PROMOTION_I_DISCOUNT_PERCENTAGE,
                                            CMDC_HEP_API_PROPERTY_PROMOTION_I64_DISCOUNT_AMOUNT,
                                            CMDC_HEP_API_PROPERTY_PROMOTION_I64_FINAL_PRICE

                                        };
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_offer_Request_for_purchaseOptions"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

/*Generation of testURL*/
    urlgenerate(url_str,test_url);

/*creating request handle*/
    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);


    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));


/*Creation of Property collection handle*/
    status = CMDC_API_Create_PropertyCollection(client_handle, (uint32_t)7, prop_ids_1, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

/*
 *Creating Collection of filter for the Offer List
 *Initialize filter parameters
 */

    filterInfo = CMDC_MALLOC(8 * sizeof(CMDC_API_Filter_Info_t));
    filterInfo[0].filter_param_id   = CMDC_API_FILTER_S_CURRENCY;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.str_handle  = malloc(sizeof(SYSTEMSTRING_Handle));
    if(SYSTEMSTRING_CreateLong((uint8_t *)"10", 2U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[0].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[1].filter_param_id = CMDC_API_FILTER_I_CA_SYSTEM_ID;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[1].value.int_value) = 120;

    filterInfo[2].filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    filterInfo[2].num_of_values = 1;
    filterInfo[2].value.sysloc_handle = CMDC_MALLOC(sizeof(SYSTEMLOCATOR_Handle));
    *(filterInfo[2].value.sysloc_handle) = 0;
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &(filterInfo[2].value.sysloc_handle[0])) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterInfo[2].value.sysloc_handle[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"3323") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_PRINT(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        /*MISRA*/
    }

    filterInfo[3].filter_param_id = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[3].num_of_values = 1;
    filterInfo[3].value.syslang_handle = CMDC_MALLOC(sizeof(SYSTEMLANG_ISO639));
    (SYSTEMLANG_MapIso639((uint8_t *)"eng", (filterInfo[3].value.syslang_handle)) == CMDC_API_STATUS_OK)?\
                                                 CMDC_TEST_PRINT(("SYSTEMLANG_MapIso639 PASSED")):\
                                                 CMDC_TEST_PRINT(("SYSTEMLANG_MapIso639 FAILED"));

    filterInfo[4].filter_param_id = CMDC_API_FILTER_S_CLIENT_ID;
    filterInfo[4].num_of_values = 1;
    filterInfo[4].value.str_handle = CMDC_MALLOC(sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"987", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang,
                                     true, &(filterInfo[4].value.str_handle[0]));

    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[5].filter_param_id = CMDC_API_FILTER_B_IS_PURCHASABLE;
    filterInfo[5].num_of_values = 1;
    filterInfo[5].value.bool_value = CMDC_MALLOC(sizeof(CMDC_API_Boolean_Type_t));
    *(filterInfo[5].value.bool_value) = CMDC_API_BOOLEAN_FALSE;

    filterInfo[6].filter_param_id = CMDC_API_FILTER_S_LOCATOR;
    filterInfo[6].num_of_values = 1;
    filterInfo[6].value.str_handle = CMDC_MALLOC(sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"sampleLocator", 13U, SYSTEMSTRING_ENCODING_UTF8, default_lang,
                                     true, &(filterInfo[6].value.str_handle[0]));

    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterInfo[7].filter_param_id = CMDC_API_FILTER_I_SKIP_INDEX;
    filterInfo[7].num_of_values = 1;
    filterInfo[7].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[7].value.int_value) = 0;



    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

/*Set Filter Parameter*/
    status = CMDC_API_Set_FilterParams(request_handle, 8, filterInfo);

    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
/*Assert function apart from DEBUG CHECK*/
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

/*Initialize sort parameters*/
    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

/*Setting SortInfo*/
    sortInfo[0].sort_criteria = CMDC_API_PB_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

/*Set sort parameters*/
    status = CMDC_API_Set_SortParams(request_handle, 1, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

/*Initialize configuration parameters*/
    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_OFFER_LIST;

/*Configure request*/
    status = CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);

    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

/*Perform request*/
    status=CMDC_API_Perform_Request(request_handle);

    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

/*Genterate RequestURL for testing purpose*/
    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);

    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)url_str);

    CU_ASSERT_EQUAL(0, dif);
    if(status == CMDC_API_STATUS_OK)
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success | %s", cmdc_url));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed %s | %s", cmdc_url,url_str));

/*Free Request Url*/
    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
/*Wait for response*/
    status = TEST_WaitForResponse(CMDC_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

/*Open test result file and obtain handle*/
    if(g_response_handle != CMDC_API_INVALID_HANDLE)
    {
        verify_Offer_priority();
    }

    SYSTEMSTRING_Destroy(filterInfo[0].value.str_handle[0]);
    SYSTEMLOCATOR_Delete(filterInfo[2].value.sysloc_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[4].value.str_handle[0]);
    SYSTEMSTRING_Destroy(filterInfo[6].value.str_handle[0]);
    for(uiIndex = 0U; uiIndex < 8U; uiIndex++)
    {
        free(filterInfo[uiIndex].value.str_handle);
    }
    free(filterInfo);
    free(sortInfo);
    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);
}
static const char *gTestCaseNames[] =
{
    "CONTENT OFFER LIST REQUEST",
    "CONTENT OFFER LIST REQUEST For PurchaseOptions"
};

static const CU_TestFunc gTestsArr[] =
{
    Test_ContentOfferList_Request,
    test_offer_Request_for_purchaseOptions
};

CU_ErrorCode test_v2_cmdc_add_test_suite_ContentOfferList(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_ContentOfferList"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT (0);
    return CUE_SUCCESS;
}


