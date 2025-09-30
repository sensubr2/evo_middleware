/*
*    Copyright (c) NDS Limited 2010
*
*   P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*   The copyright of this code and related documentation together with
*    any other associated intellectual property rights are vested in
*    NDS Limited and may not be used except in accordance with the terms
*   of the licence that you have entered into with NDS Limited.
*    Use of this material without an express licence from NDS Limited
*    shall be an infringement of copyright and any other intellectual
*    property rights that may be incorporated with this material.
*/

/*Bharath*/

#include "cmdc_test.h"

/* Defines */

SYSTEMSTRING_Handle 		   profileId;	   
SYSTEMLOCATOR_Handle		   parentGroupId;  
SYSTEMLANG_ISO639			   lang;		   
CMDC_API_Boolean_Type_t 	   setRegionId;    
CMDC_API_Boolean_Type_t 	   detailed;	   
CMDC_API_Boolean_Type_t 	   product; 	   
SYSTEMSTRING_Handle 		   locator; 	   
CMDC_API_Direction_t		   direction;	   
uint8_t 					   skipIndex;	   
uint8_t 					   count;		   


/* Enum	 */
typedef enum
{
	CMDC_TEST_PROFILE_ID	 	 		 = 1,
	CMDC_TEST_PARENT_GRP_ID_LIST     	 = 1 << 1,
	CMDC_TEST_LANG						 = 1 << 2,
	CMDC_TEST_REGION_ID					 = 1 << 3,
	CMDC_TEST_DETAIL					 = 1 << 4,
	CMDC_TEST_PRODUCT					 = 1 << 5,		
	CMDC_TEST_LOCATOR					 = 1 << 6,
	CMDC_TEST_DIRECTION					 = 1 << 7,
	CMDC_TEST_SKIP						 = 1 << 8,
	CMDC_TEST_COUNT						 = 1 << 9

}CMDC_TEST_OPTIONS_CONTENT_GRP;

/* Struct */


/*global*/

extern 	DIAG_LOG_uiSegmentId_t	 g_cmdc_diag_test_id;
extern  CMDC_API_Request_Handle  g_request_handle;
extern  						 sem_t sync_semaphore;


/* Defines */

void Cmdc_Test_Get_ContentGroupMem_InputParams (CMDC_TEST_OPTIONS_CONTENT_GRP enType , CMDC_API_Content_Group_Member_Request_t **ppstRecContentContent);
void Cmdc_Test_ContentGroupMem_Terminate (CMDC_TEST_OPTIONS_CONTENT_GRP enType , CMDC_API_Content_Group_Member_Request_t *pstRecContentContent);

void ContentGroupMemResponseListenerCb(CMDC_API_Request_Handle	request_handle,
												CMDC_API_UserTag		  user_tag,
												SYSTEM_STATUS			  status,
												CMDC_API_Response_t 	  *response);
void test_ContentGroupMem_No_Server_Set (void);
void test_ContentGroupMem_No_Client_Registration(void);
void test_ContentGroupMem_With_Null (void);
void test_ContentGroupMem_Success (CMDC_API_Content_Group_Member_Request_t *pstRecContentContent);


void  test_ContentGroupMem_No_Server_Set_cunit(void)
{
	test_ContentGroupMem_No_Server_Set ();
}


void  test_ContentGroupMem_No_Client_Registration_cunit(void)
{
	test_ContentGroupMem_No_Client_Registration();
}

void  test_ContentGroupMem_With_Null_cunit(void)
{
	test_ContentGroupMem_With_Null ();
}

void test_ContentGroupMem_Success_cunit (void)
{
	test_ContentGroupMem_Success_All ();
}
	
void ContentGroupMemResponseListenerCb(CMDC_API_Request_Handle	request_handle,
												CMDC_API_UserTag		  user_tag,
												SYSTEM_STATUS			  status,
												CMDC_API_Response_t 	  *response)
{
	CMDC_TEST_DECLARE_FUNC(("ContentGroupMemResponseListenerCb"));

	switch (status)
	{
		case CMDC_API_STATUS_OK:
			CMDC_TEST_DEBUG(("Response successfully retrieved"));
			/*have to print the response given*/
			break;

		case CMDC_API_STATUS_PARTIAL:
			CMDC_TEST_DEBUG(("Response partially retrieved"));
			break;

		case  CMDC_API_STATUS_TIMEOUT:
			CMDC_TEST_DEBUG(("Response timedout"));
			break;

		case CMDC_API_STATUS_FAILED:
			CMDC_TEST_DEBUG(("Response retrieval failed"));
			break;

		case CMDC_API_STATUS_INVALID_PARAMETER:
			CMDC_TEST_DEBUG(("Response retrieval failed due to bad requests"));
			break;
	}


	test_cmdc_sem_unlock();
	CMDC_TEST_FUNC_EXIT(0);
}


void test_ContentGroupMem_No_Server_Set (void)
{

    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;
    CMDC_API_Content_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_ContentGroupMem_No_Server_Set"));


    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    test_cmdc_sem_init();

	request.requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER;
	
    status = CMDC_API_Content_Request(&g_request_handle, clientHandle, ContentGroupMemResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d",g_request_handle));
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Product_Request success"));

    test_cmdc_sem_lock();

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    test_cmdc_sem_destroy();

    CMDC_TEST_FUNC_EXIT (0);

}

	
void test_ContentGroupMem_No_Client_Registration(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;
    CMDC_API_Content_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_ContentGroupMem_No_Client_Registration"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = cmdc_server_set(0);

    test_cmdc_sem_init();

	request.requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_PRODUCT_LIST;

    status = CMDC_API_Content_Request(&g_request_handle, clientHandle, ContentGroupMemResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d",g_request_handle));
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Product_Request success"));

    test_cmdc_sem_lock();

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    test_cmdc_sem_destroy();

    CMDC_TEST_FUNC_EXIT (0);

}

void test_ContentGroupMem_With_Null (void)
{

    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;
    uint8_t component_name[] = "TestApp";
    CMDC_API_Content_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_ContentGroupMem_With_Null"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = cmdc_server_set(0);

    status = CMDC_RegisterClientComponent(component_name, &clientHandle, CMDC_CLIENTREGISTERED_HANDLE_USING_SINGLE_CONTEXT);
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    test_cmdc_sem_init();

	request.requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_PRODUCT_LIST;

    status = CMDC_API_Content_Request(&g_request_handle, (CMDC_ClientRegister_Handle)NULL, ContentGroupMemResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d",g_request_handle));
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Product_Request success"));

    test_cmdc_sem_lock();

    status =  CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    test_cmdc_sem_destroy();

    CMDC_TEST_FUNC_EXIT (0);

}


void test_ContentGroupMem_Success (CMDC_API_Content_Group_Member_Request_t *pstRecContentContent)
{

    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;
    uint8_t component_name[] = "TestApp";
    CMDC_API_Content_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_ContentGroupMem_Success"));

    status = cmdc_server_set(0);

	test_SetLocalizationInformation (3,4,20,101);
		

    status = CMDC_RegisterClientComponent(component_name, &clientHandle, CMDC_CLIENTREGISTERED_HANDLE_USING_SINGLE_CONTEXT);
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    test_cmdc_sem_init();

	request.requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER;

	
	memcpy (&request.request_tag.contentGroup , pstRecContentContent , 
				sizeof (CMDC_API_Content_Group_Member_Request_t));

    status = CMDC_API_Content_Request(&g_request_handle, clientHandle, ContentGroupMemResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d",g_request_handle));
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Product_Request success"));

    test_cmdc_sem_lock();

    status =  CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (status,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    test_cmdc_sem_destroy();

    CMDC_TEST_FUNC_EXIT (0);

}



void test_ContentGroupMem_Success_All (void)
{
	CMDC_API_Content_Group_Member_Request_t *pstRecContentContent;
    CMDC_TEST_DECLARE_FUNC(("test_ContentGroupMem_Success_All"));
	
	Cmdc_Test_Get_ContentGroupMem_InputParams(CMDC_TEST_PROFILE_ID | CMDC_TEST_PARENT_GRP_ID_LIST |
				CMDC_TEST_LANG	 	 | CMDC_TEST_REGION_ID |
				CMDC_TEST_DETAIL 	 | CMDC_TEST_PRODUCT |
				CMDC_TEST_LOCATOR	 | CMDC_TEST_DIRECTION |
				CMDC_TEST_SKIP		 | CMDC_TEST_COUNT ,&pstRecContentContent);

	test_ContentGroupMem_Success (pstRecContentContent);

	Cmdc_Test_ContentGroupMem_Terminate (CMDC_TEST_PROFILE_ID | CMDC_TEST_PARENT_GRP_ID_LIST |
				CMDC_TEST_LANG	 	 | CMDC_TEST_REGION_ID |
				CMDC_TEST_DETAIL 	 | CMDC_TEST_PRODUCT |
				CMDC_TEST_LOCATOR	 | CMDC_TEST_DIRECTION |
				CMDC_TEST_SKIP		 | CMDC_TEST_COUNT,
				pstRecContentContent);

    CMDC_TEST_FUNC_EXIT (0);	
	
}


void Cmdc_Test_Get_ContentGroupMem_InputParams (CMDC_TEST_OPTIONS_CONTENT_GRP enType , CMDC_API_Content_Group_Member_Request_t **ppstRecContentContent)
{
	SYSTEM_STATUS  			status;
	SYSTEMLANG_ISO639		lang;
	uint8_t  			 	contentIdStr  [ 2 ] [ 5 ] = {"cat","tap" };

	CMDC_API_Content_Group_Member_Request_t *pstRecContentContent;

    CMDC_TEST_DECLARE_FUNC(("Cmdc_Test_Get_Recommendation_InputParams"));

	pstRecContentContent = (CMDC_API_Content_Group_Member_Request_t *) malloc (sizeof(CMDC_API_Content_Group_Member_Request_t));

	if (!pstRecContentContent)
	{
		printf ("Malloc failed "); 
	}

	memset (pstRecContentContent , 0x00 , sizeof(CMDC_API_Content_Product_List_Request_t));	
	
	status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));
	
	if (SYSTEMLANG_MapIso639((const uint8_t *) "eng", &lang) != SYSTEMLANG_STATUS_OK)
	{
		CMDC_TEST_DEBUG(("SYSTEMLANG_MapIso639 failed"));
	}

	
	if (enType & CMDC_TEST_PROFILE_ID)
	{
	
        Set_ClientIdInfo("9876", "1234");
		
		/*Profile ID*/
	    if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create((const uint8_t *)"1234", 5U, SYSTEMSTRING_ENCODING_DVB,lang, true, &pstRecContentContent->profileId))
	    {
	        CMDC_TEST_DEBUG(("SYSTEMSTRING_Create failed"));
	    }
	}


	if (enType & CMDC_TEST_LANG)
	{
		/*Lang*/	
		if (SYSTEMLANG_MapIso639((const uint8_t *)"eng", &pstRecContentContent->lang) != SYSTEMLANG_STATUS_OK)
		{
			CMDC_TEST_DEBUG(("SYSTEMLANG_MapIso639 failed"));
		}
	}

	if (enType & CMDC_TEST_PARENT_GRP_ID_LIST)
	{	
		/*parentGroupId*/
		if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty (SYSTEMLOCATOR_PROTOCOL_TVA , SYSTEMLOCATOR_TYPE_VOD_ASSET, &pstRecContentContent->parentGroupId))
		{
			CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty Failed"));
		}
		else
		{
			if (SYSTEMLOCATOR_SetStringProperty(pstRecContentContent->parentGroupId, SYSTEMLOCATOR_PROPID_S_CRID_URI, contentIdStr [ 0 ]) != SYSTEMLOCATOR_STATUS_OK)
			{
				CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
			}						
		}
		
	}

	
	if (enType & CMDC_TEST_LOCATOR)
	{	
		/*locator*/
		if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create((const uint8_t *)"Bhar~123", 9U, SYSTEMSTRING_ENCODING_DVB, (SYSTEMLANG_ISO639)pstRecContentContent->lang, true, &pstRecContentContent->locator))
		{
			CMDC_TEST_DEBUG(("SYSTEMSTRING_Create failed"));
		}
			
	}

	if (enType & CMDC_TEST_DIRECTION)
	{	
		pstRecContentContent->direction =  CMDC_API_DIRECTION_FORWARD;
	}

	if (enType & CMDC_TEST_REGION_ID	)
	{
		/*setRegionId*/	
		pstRecContentContent->setRegionId = 1;
	}


	if (enType & CMDC_TEST_DETAIL)
	{
		/*Detailed*/	
		pstRecContentContent->detailed = 1;
	}
	
	if (enType & CMDC_TEST_PRODUCT)
	{
		/*Product*/ 
		pstRecContentContent->product = 1;
	}

	if (enType & CMDC_TEST_SKIP)
	{
		/*skipIndex*/	
		pstRecContentContent->skipIndex = 1;
	}
	
	if (enType & CMDC_TEST_COUNT)
	{
		/*Count*/	
		pstRecContentContent->count = 1;
	}

	*ppstRecContentContent = pstRecContentContent;

	CMDC_TEST_FUNC_EXIT (0);

}

void Cmdc_Test_ContentGroupMem_Terminate (CMDC_TEST_OPTIONS_CONTENT_GRP enType , CMDC_API_Content_Group_Member_Request_t *pstRecContentContent)
{
    CMDC_TEST_DECLARE_FUNC(("Cmdc_Test_Get_Recommendation_InputParams"));

	if (enType & CMDC_TEST_PROFILE_ID)
	{
		/*Profile ID*/
	    if (SYSTEMSTRING_STATUS_OK !=  SYSTEMSTRING_Destroy(pstRecContentContent->profileId))
	    {
	        CMDC_TEST_DEBUG(("SYSTEMSTRING_Destroy failed"));
	    }

	}


	if (enType & CMDC_TEST_LANG)
	{
		/*Lang*/	
		pstRecContentContent->lang = 0;
	}

	if (enType & CMDC_TEST_PARENT_GRP_ID_LIST)
	{	
		/*parentGroupId*/
		
		if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Delete (pstRecContentContent->parentGroupId))
		{
			CMDC_TEST_ERROR(("SYSTEMLOCATOR_Delete Failed"));
		}
		
	}


	if (enType & CMDC_TEST_LOCATOR)
	{	
		/*locator*/
	    if (SYSTEMSTRING_STATUS_OK !=  SYSTEMSTRING_Destroy(pstRecContentContent->locator))
	    {
	        CMDC_TEST_DEBUG(("SYSTEMSTRING_Destroy failed"));
	    }
			
	}

	if (enType & CMDC_TEST_DIRECTION)
	{	
		pstRecContentContent->direction =  CMDC_API_DIRECTION_UNDEF;
	}

	if (enType & CMDC_TEST_REGION_ID	)
	{
		/*setRegionId*/ 
		pstRecContentContent->setRegionId = 0;
	}


	if (enType & CMDC_TEST_DETAIL)
	{
		/*Detailed*/	
		pstRecContentContent->detailed = 0;
	}

	if (enType & CMDC_TEST_PRODUCT)
	{
		/*Product*/ 
		pstRecContentContent->product = 0;
	}

	if (enType & CMDC_TEST_SKIP)
	{
		/*skipIndex*/	
		pstRecContentContent->skipIndex = 0;
	}

	if (enType & CMDC_TEST_COUNT)
	{
		/*Count*/	
		pstRecContentContent->count = 0;
	}

CMDC_TEST_FUNC_EXIT (0);

}

