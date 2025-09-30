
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


#include "cmdc_test.h"

/* Defines */

/*global*/

extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;
extern  CMDC_API_Request_Handle           g_request_handle;
extern  sem_t sync_semaphore;

static cmdc_request_struct *Head_cmdc_request = NULL;

SYSTEM_STATUS create_cmdc_request_struct(cmdc_request_struct **pptr_cmdc_request);
void singleResponseListenerCb(CMDC_API_Request_Handle	request_handle,
										   CMDC_API_UserTag 		 user_tag,
										   SYSTEM_STATUS			 status,
										   CMDC_API_Response_t		 *response);

void MultipleResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response);


void test_single_cmdc_request_response_classHier(void);	
void test_two_cmdc_request_response_classHier(void);
void test_multi_cmdc_request_response_classHier(void);

void  test_single_cmdc_request_response_classHier_cunit()
{
	test_single_cmdc_request_response_classHier();
}

void  test_two_cmdc_request_response_classHier_cunit(void)
{
	 test_two_cmdc_request_response_classHier();   
}

void  test_multi_cmdc_request_response_classHier_cunit(void)
{
		test_multi_cmdc_request_response_classHier();
}


 SYSTEM_STATUS create_cmdc_request_struct(cmdc_request_struct **pptr_cmdc_request)
 {
	 cmdc_request_struct *ptr_cmdc_request = NULL;
 
	 CMDC_TEST_DECLARE_FUNC(("create_cmdc_request_struct"));
 
	 *pptr_cmdc_request = malloc(sizeof(cmdc_request_struct));
 
	 if(*pptr_cmdc_request == NULL)
	 {
		 CMDC_TEST_DEBUG(("Memory allocation failed"));
		 return CMDC_API_STATUS_FAILED;
	 }
	 (*pptr_cmdc_request)->request_handle =0;
	 (*pptr_cmdc_request)->next = NULL;
	 
	  if(Head_cmdc_request == NULL)
		 {
			 Head_cmdc_request = *pptr_cmdc_request;
		 }		 
	  else
		 {
			 ptr_cmdc_request = Head_cmdc_request;
 
			 while(ptr_cmdc_request->next != NULL)
				 ptr_cmdc_request = ptr_cmdc_request->next;
			 
			 ptr_cmdc_request->next = *pptr_cmdc_request;
			 
		 }
 
		 return CMDC_API_STATUS_OK;
 
		   CMDC_TEST_FUNC_EXIT (0);
 
  }
 

 void singleResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response)
{
	
	CMDC_TEST_DECLARE_FUNC(("singleResponseListenerCb"));

	if(g_request_handle == request_handle)
		{
			     CMDC_TEST_DEBUG(("Response Obtained for the request handle:%d",request_handle));
		}
	else
		{
			return;
		}
	
	switch(status)
		{

		 case  CMDC_API_STATUS_OK :      //              If response reteieval is successful
		 	     CMDC_TEST_DEBUG(("Response successfully  retrieved"));
			    //PrintClassificationHierarchyResponse(response);	 
		 break;
		case CMDC_API_STATUS_PARTIAL: //                If retrieval is partial, CMDC server returns a top level error with partial response
		 	     CMDC_TEST_DEBUG(("Response partially retrieved"));
		break;
		case  CMDC_API_STATUS_TIMEOUT:     //           If HTTP response times out
		 	     CMDC_TEST_DEBUG(("HTTP Response timeout occured"));
		break;
		case CMDC_API_STATUS_FAILED : //                If response retrieval fails
			     CMDC_TEST_DEBUG(("Response retrieval failed"));
		break;
		case CMDC_API_STATUS_INVALID_PARAMETER:   //   If response retrieval fails due to bad requests
			   CMDC_TEST_DEBUG(("Response retrieval failed due to bad requests"));
		break;
		}

    
     //sem_post(&sync_semaphore);

}


void MultipleResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response)
{
	cmdc_request_struct *ptr_cmdc_request = NULL, *ptr_cmdc_request_backup=NULL;
	//int status=0;

	CMDC_TEST_DECLARE_FUNC(("MultipleResponseListner Callback"));


	ptr_cmdc_request = Head_cmdc_request;

	if(ptr_cmdc_request == NULL)
		return;

	if(ptr_cmdc_request->next == NULL)
	{
		free(ptr_cmdc_request);
		Head_cmdc_request = NULL;
	}
	else
	{
		while(ptr_cmdc_request->next != NULL)
		{
			if(ptr_cmdc_request->request_handle == request_handle)
			{
				status =1;
				if(ptr_cmdc_request == Head_cmdc_request)
				{
					Head_cmdc_request = ptr_cmdc_request->next;
				}
				else
				{
					ptr_cmdc_request_backup->next = ptr_cmdc_request->next;
				}
				free(ptr_cmdc_request);
				break;
			}
				ptr_cmdc_request_backup = ptr_cmdc_request;
				ptr_cmdc_request = ptr_cmdc_request->next;
			}

			if(status == 0)
			{
				CMDC_TEST_DEBUG(("Inappropriate request handle"));
				return;
			}
	}
	
	switch(status)
		{

		 case  CMDC_API_STATUS_OK :      //              If response reteieval is successful
		 	   CMDC_TEST_DEBUG(("Response successfully  retrieved"));
			   PrintClassificationHierarchyResponse(response);	 
		 break;
		case CMDC_API_STATUS_PARTIAL: //                If retrieval is partial, CMDC server returns a top level error with partial response
		 	     CMDC_TEST_DEBUG(("Response partially retrieved"));
		break;
		case  CMDC_API_STATUS_TIMEOUT:     //           If HTTP response times out
		 	     CMDC_TEST_DEBUG(("HTTP Response timeout occured"));
		break;
		case CMDC_API_STATUS_FAILED : //                If response retrieval fails
			     CMDC_TEST_DEBUG(("Response retrieval failed"));
		break;
		case CMDC_API_STATUS_INVALID_PARAMETER:   //   If response retrieval fails due to bad requests
			   CMDC_TEST_DEBUG(("Response retrieval failed due to bad requests"));
		break;
		}

    if(Head_cmdc_request == NULL)
	     sem_post(&sync_semaphore);

      CMDC_TEST_FUNC_EXIT (0);


}


void	test_single_cmdc_request_response_classHier(void)
 {

	SYSTEM_STATUS  status;
	CMDC_ClientRegister_Handle clientHandle;
	uint8_t component_name[] = "TestApp";
	//CMDC_API_RetrievalListenerCb singleResponseListenerCb;
	CMDC_API_Classification_Request_t request;
	
	CMDC_TEST_DECLARE_FUNC(("test_single_cmdc_request_response_classHier"));

	status = CMDC_API_Init();
	CU_ASSERT_EQUAL (status, CMDC_API_STATUS_OK);
	CMDC_TEST_DEBUG(("CMDC_API_Init success"));
	 
     status = cmdc_server_set(0);

      status =  CMDC_RegisterClientComponent(component_name, &clientHandle, CMDC_CLIENTREGISTERED_HANDLE_USING_SINGLE_CONTEXT);
      CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
      CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));	

	request.requestType = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY;
	request.request_tag.classificationHierarchy.expanded = 1;
	request.request_tag.classificationHierarchy.adult = CMDC_API_BOOLEAN_FALSE;

       status =  CMDC_API_Classification_Request(&g_request_handle,  clientHandle,  singleResponseListenerCb,&request,0);
	CMDC_TEST_DEBUG(("Request sent for request handle:%d",g_request_handle));	  
      CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
      CMDC_TEST_DEBUG(("CMDC_API_Classification_Request success"));	

      /* Initalizing semaphore to 0 value
	  */
	  sleep(30);
#if 0
      sem_status = sem_init(&sync_semaphore,0,0);

      if(sem_status == -1)
    	{
		CMDC_TEST_DEBUG(("Semaphore Initialization failed"));
    	}
	else
	{

  		timeout.tv_sec = 5;
		timeout.tv_nsec = 0;

      		sem_status = sem_timedwait(&sync_semaphore,&timeout);	  

	     	if(sem_status == -1)
     		{
			CMDC_TEST_DEBUG(("Semaphore Timed wait failed"));

     		}
		sem_destroy(&sync_semaphore);
	}
#endif
      status =  CMDC_UnRegisterClientComponent(clientHandle);
      CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
      CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));		  	

     status = CMDC_API_Terminate();
     CU_ASSERT_EQUAL (status,CMDC_API_STATUS_OK);
     CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

     CMDC_TEST_FUNC_EXIT (0);

 }


void  test_two_cmdc_request_response_classHier(void)
    {

	SYSTEM_STATUS  status;
	CMDC_ClientRegister_Handle clientHandle;
	uint8_t component_name[] = "TestApp";
	cmdc_request_struct *ptr_cmdc_request = NULL;
	CMDC_API_Request_Handle           request_handle=0;
	CMDC_API_Classification_Request_t request;
        int sem_status;
	struct timespec timeout;
		
	CMDC_TEST_DECLARE_FUNC(("test_cmdc_reg_unreg"));

	status = CMDC_API_Init();
	CU_ASSERT_EQUAL (status, CMDC_API_STATUS_OK);
	CMDC_TEST_DEBUG(("CMDC_API_Init success"));
	 
      status =  CMDC_RegisterClientComponent(component_name, &clientHandle, CMDC_CLIENTREGISTERED_HANDLE_USING_MULTIPLE_CONTEXT );
      CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
      CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));	

	/*Send first request*/
	if(create_cmdc_request_struct(&ptr_cmdc_request) == CMDC_API_STATUS_FAILED)
	{
		return;
	}

	request.requestType = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY;
	request.request_tag.classificationHierarchy.expanded = 1;
	request.request_tag.classificationHierarchy.adult = CMDC_API_BOOLEAN_FALSE;

      status =  CMDC_API_Classification_Request(&request_handle,  clientHandle,  MultipleResponseListenerCb,&request,0);
 	CMDC_TEST_DEBUG(("Request sent for request handle:%d",request_handle));	  
      CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
      CMDC_TEST_DEBUG(("CMDC_API_Classification_Request success"));	

	ptr_cmdc_request->request_handle = request_handle;

	/*Send second request*/
	if(create_cmdc_request_struct(&ptr_cmdc_request) == CMDC_API_STATUS_FAILED)
	{
		return;
	}

	request.requestType = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY;
	request.request_tag.classificationHierarchy.expanded = 4;
	request.request_tag.classificationHierarchy.adult = CMDC_API_BOOLEAN_TRUE;

      status =  CMDC_API_Classification_Request(&request_handle,  clientHandle,  MultipleResponseListenerCb,&request,0);
	CMDC_TEST_DEBUG(("Request sent for request handle:%d",request_handle));	  
      CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
      CMDC_TEST_DEBUG(("CMDC_API_Classification_Request success"));	

	ptr_cmdc_request->request_handle = request_handle;


      /* Initalizing semaphore to 0 value
	  */
      sem_status = sem_init(&sync_semaphore,0,0);

      if(sem_status == -1)
    	{
		CMDC_TEST_DEBUG(("Semaphore Initialization failed"));
    	}
	else
	{

  		timeout.tv_sec = 5;
		timeout.tv_nsec = 0;

      		sem_status = sem_timedwait(&sync_semaphore,&timeout);	  

	     	if(sem_status == -1)
     		{
			CMDC_TEST_DEBUG(("Semaphore Timed wait failed"));

     		}
		sem_destroy(&sync_semaphore);
	}

      status =  CMDC_UnRegisterClientComponent(clientHandle);
      CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
      CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));		  	

     status = CMDC_API_Terminate();
     CU_ASSERT_EQUAL (status,CMDC_API_STATUS_OK);
     CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

     CMDC_TEST_FUNC_EXIT (0);
 

    }

void  test_multi_cmdc_request_response_classHier(void)
    {
    	SYSTEM_STATUS  status;
	CMDC_ClientRegister_Handle clientHandle;
	uint8_t component_name[] = "TestApp";
	cmdc_request_struct *ptr_cmdc_request = NULL;
	CMDC_API_Request_Handle           request_handle=0;
	CMDC_API_Classification_Request_t request;
        int sem_status;
	struct timespec timeout;

	CMDC_TEST_DECLARE_FUNC(("test_multi_cmdc_request_response_classHier"));
	status = CMDC_API_Init();
	CU_ASSERT_EQUAL (status, CMDC_API_STATUS_OK);
	CMDC_TEST_DEBUG(("CMDC_API_Init success"));
	 
      status =  CMDC_RegisterClientComponent(component_name, &clientHandle, CMDC_CLIENTREGISTERED_HANDLE_USING_MULTIPLE_CONTEXT );
      CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
      CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));	

 	/*Send first request*/
	if(create_cmdc_request_struct(&ptr_cmdc_request) == CMDC_API_STATUS_FAILED)
	{
		return;
	}

	request.requestType = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY;
	request.request_tag.classificationHierarchy.expanded = 1;
	request.request_tag.classificationHierarchy.adult = CMDC_API_BOOLEAN_FALSE;

      status =  CMDC_API_Classification_Request(&request_handle,  clientHandle,  MultipleResponseListenerCb,&request,0);
 	CMDC_TEST_DEBUG(("Request sent for request handle:%d",request_handle));	  
      CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
      CMDC_TEST_DEBUG(("CMDC_API_Classification_Request success"));	

	ptr_cmdc_request->request_handle = request_handle;

	/*Send second request*/
	if(create_cmdc_request_struct(&ptr_cmdc_request) == CMDC_API_STATUS_FAILED)
	{
		return;
	}

	request.requestType = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY;
	request.request_tag.classificationHierarchy.expanded = 4;
	request.request_tag.classificationHierarchy.adult = CMDC_API_BOOLEAN_FALSE;

      status =  CMDC_API_Classification_Request(&request_handle,  clientHandle,  MultipleResponseListenerCb,&request,0);
	CMDC_TEST_DEBUG(("Request sent for request handle:%d",request_handle));	  
      CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
      CMDC_TEST_DEBUG(("CMDC_API_Classification_Request success"));	

	ptr_cmdc_request->request_handle = request_handle;

	/*Send third request*/
	if(create_cmdc_request_struct(&ptr_cmdc_request) == CMDC_API_STATUS_FAILED )
	{
		return;
	}

	request.requestType = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY;
	request.request_tag.classificationHierarchy.expanded = 7;
	request.request_tag.classificationHierarchy.adult = CMDC_API_BOOLEAN_TRUE;

      status =  CMDC_API_Classification_Request(&request_handle,  clientHandle,  MultipleResponseListenerCb,&request,0);
	CMDC_TEST_DEBUG(("Request sent for request handle:%d",request_handle));	  
      CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
      CMDC_TEST_DEBUG(("CMDC_API_Classification_Request success"));	
	  
	ptr_cmdc_request->request_handle = request_handle;

	/*Send fourth request*/
	if(create_cmdc_request_struct(&ptr_cmdc_request) == CMDC_API_STATUS_FAILED)
	{
		return;
	}

	request.requestType = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY;
	request.request_tag.classificationHierarchy.expanded = 8;
	request.request_tag.classificationHierarchy.adult = CMDC_API_BOOLEAN_FALSE;

      status =  CMDC_API_Classification_Request(&request_handle,  clientHandle,  MultipleResponseListenerCb,&request,0);
	CMDC_TEST_DEBUG(("Request sent for request handle:%d",request_handle));	  
      CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
      CMDC_TEST_DEBUG(("CMDC_API_Classification_Request success"));	

	ptr_cmdc_request->request_handle = request_handle;

      /* Initalizing semaphore to 0 value
	  */
      sem_status = sem_init(&sync_semaphore,0,0);

      if(sem_status == -1)
    	{
		CMDC_TEST_DEBUG(("Semaphore Initialization failed"));
    	}
	else
	{

  		timeout.tv_sec = 5;
		timeout.tv_nsec = 0;

      		sem_status = sem_timedwait(&sync_semaphore,&timeout);	  

	     	if(sem_status == -1)
     		{
			CMDC_TEST_DEBUG(("Semaphore Timed wait failed"));

     		}
		sem_destroy(&sync_semaphore);
	}


      status =  CMDC_UnRegisterClientComponent(clientHandle);
      CU_ASSERT_EQUAL(status,CMDC_API_STATUS_OK);
      CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));		  	

     status = CMDC_API_Terminate();
     CU_ASSERT_EQUAL (status,CMDC_API_STATUS_OK);
     CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

     CMDC_TEST_FUNC_EXIT (0);


}	

