/*
 Copyright (c) NDS Limited 2010

 P R O P R I E T A R Y & C O N F I D E N T I A L

 The copyright of this code and related documentation together with
 any other associated intellectual property rights are vested in
 NDS Limited and may not be used except in accordance with the terms
 of the licence that you have entered into with NDS Limited.
 Use of this material without an express licence from NDS Limited
 shall be an infringement of copyright and any other intellectual
 property rights that may be incorporated with this material.
 */

#include "fifo_helper.h"

/********************************************************************************
 * process_fifo
 *
 * Description:
 *       Processes an UPNP Event fifo looking for a specific EventType
 *
 * Parameters:
 *   fifo -- The fifo to process
 *   ReqEventType -- The type of Event we are looking for
 *   RetEvent -- OUT -- An Event structure to return the Event data, set to NULL if data is not needed
 *   timeOut -- Max time to wait for the event, when fifo was processed until empty
 *
 * Returns :
 *   UPNP_TEST_STATUS_OK    : Requested Event was found
 * 	 UPNP_TEST_STATUS_ERROR : Processing timeouted
 ********************************************************************************/
uint32_t process_fifo(Upnp_FIFO *fifo, Upnp_EventType ReqEventType, INOUT void *RetEvent, INOUT void *Cookie, int timeOut)
{
	int processing = 1;
	int checking_period = 2U;
	int time_slept = 0;
    uint32_t rc = UPNP_TEST_STATUS_OK;
	Upnp_FIFO_Event * tmp = NULL;
	DOMString temp;
	DOMString temp2;

	UPNP_TESTS_LOG_FN_ENTRY("process_fifo");

	SYSTEMUTIL_THR_MutexLock( &(fifo->FIFOMutex));
	while (processing == 1)
	{
		if (fifo->fifo_head == NULL)
		{
			fifo->fifo_tail = NULL;

		    (void)SYSTEMUTIL_THR_MutexUnlock( &(fifo->FIFOMutex));
		    if (time_slept > timeOut)
			{
				UPNP_TESTS_LOG_ERROR(("Fifo processing timeouted"));
				return UPNP_TEST_STATUS_ERROR;
			}
			UPNP_TESTS_LOG_INFO(("Requested Event Type not found in Queue, waiting !"));
			sleep(checking_period);
			time_slept += checking_period;
		    (void)SYSTEMUTIL_THR_MutexLock( &(fifo->FIFOMutex));
		}
		else
		{
			if (fifo->fifo_head->EventType == ReqEventType)
			{
				UPNP_TESTS_LOG_INFO(("processing successfull"));
				processing = 0;
				/*Copy Event data in provided pointer*/
				if (RetEvent != NULL)
				{
					switch (ReqEventType)
					{
						case UPNP_EVENT_SUBSCRIPTION_REQUEST:
						{
							memcpy(RetEvent, fifo->fifo_head->Event, sizeof(struct Upnp_Subscription_Request));

							((struct Upnp_Subscription_Request *)RetEvent)->ServiceId = (char *)upnp_tests_malloc( strlen(((struct Upnp_Subscription_Request*)fifo->fifo_head->Event)->ServiceId)+1U);
							strncpy(((struct Upnp_Subscription_Request *)RetEvent)->ServiceId,((struct Upnp_Subscription_Request*)fifo->fifo_head->Event)->ServiceId, strlen(((struct Upnp_Subscription_Request*)fifo->fifo_head->Event)->ServiceId)+1U);

							((struct Upnp_Subscription_Request *)RetEvent)->UDN = (char *)upnp_tests_malloc( strlen(((struct Upnp_Subscription_Request*)fifo->fifo_head->Event)->UDN)+1U);
							strncpy(((struct Upnp_Subscription_Request *)RetEvent)->UDN,((struct Upnp_Subscription_Request*)fifo->fifo_head->Event)->UDN, strlen(((struct Upnp_Subscription_Request*)fifo->fifo_head->Event)->UDN)+1U);
							break;
						}
						case UPNP_EVENT_RECEIVED:
						{
							memcpy(RetEvent, fifo->fifo_head->Event, sizeof(struct Upnp_Event));

							if (((struct Upnp_Event*)fifo->fifo_head->Event)->ChangedVariables != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
							{
								temp = SYSTEMUTIL_XML_DocumenttoString(((struct Upnp_Event*)fifo->fifo_head->Event)->ChangedVariables, g_UPNP_test_context);
								SYSTEMUTIL_XML_ParseBuffer( (const uint8_t *)temp, &((struct Upnp_Event*)RetEvent)->ChangedVariables, g_UPNP_test_context );
								SYSTEMUTIL_XML_FreeDOMString (temp, g_UPNP_test_context);
							}
							break;
						}
						case UPNP_CONTROL_ACTION_REQUEST:
						{
							memcpy(RetEvent, fifo->fifo_head->Event, sizeof(struct Upnp_Action_Request));
							if (((struct Upnp_Action_Request*)fifo->fifo_head->Event)->ActionRequest != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
							{
								temp = SYSTEMUTIL_XML_DocumenttoString(((struct Upnp_Action_Request*)fifo->fifo_head->Event)->ActionRequest, g_UPNP_test_context);
								SYSTEMUTIL_XML_ParseBuffer( (const uint8_t *)temp, &((struct Upnp_Action_Request*)RetEvent)->ActionRequest, g_UPNP_test_context );
								SYSTEMUTIL_XML_FreeDOMString (temp, g_UPNP_test_context);
							}

							if (((struct Upnp_Action_Request*)fifo->fifo_head->Event)->ActionResult != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
							{
								temp2 = SYSTEMUTIL_XML_DocumenttoString(((struct Upnp_Action_Request*)fifo->fifo_head->Event)->ActionResult, g_UPNP_test_context);
								SYSTEMUTIL_XML_ParseBuffer( (const uint8_t *)temp2, &((struct Upnp_Action_Request*)RetEvent)->ActionResult, g_UPNP_test_context );
								SYSTEMUTIL_XML_FreeDOMString (temp2, g_UPNP_test_context);

							}

							break;
						}
						case UPNP_EVENT_RENEWAL_COMPLETE:
						{
							memcpy(RetEvent, fifo->fifo_head->Event, sizeof(struct Upnp_Event_Subscribe));
							break;
						}
						case UPNP_CONTROL_GET_VAR_REQUEST:
						{
							(void)memcpy(RetEvent, fifo->fifo_head->Event, sizeof(struct Upnp_State_Var_Request));
							((struct Upnp_State_Var_Request *)RetEvent)->CurrentVal = (uint8_t *)upnp_tests_malloc( strlen((const char *)(((struct Upnp_State_Var_Request*)fifo->fifo_head->Event)->CurrentVal))+1U);
							(void)strncpy((char *)((struct Upnp_State_Var_Request *)RetEvent)->CurrentVal,(char *)((struct Upnp_State_Var_Request*)fifo->fifo_head->Event)->CurrentVal, strlen((const char *)(((struct Upnp_State_Var_Request*)fifo->fifo_head->Event)->CurrentVal))+1U);

							break;
						}
						case UPNP_CONTROL_GET_VAR_COMPLETE:
						{
							(void)memcpy(RetEvent, fifo->fifo_head->Event, sizeof(struct Upnp_State_Var_Complete));

							((struct Upnp_State_Var_Complete *)RetEvent)->CurrentVal = (uint8_t *)upnp_tests_malloc( strlen((const char *)(((struct Upnp_State_Var_Complete*)fifo->fifo_head->Event)->CurrentVal))+1U);
							(void)strncpy((char *)((struct Upnp_State_Var_Complete *)RetEvent)->CurrentVal,(char *)((struct Upnp_State_Var_Complete*)fifo->fifo_head->Event)->CurrentVal, strlen((const char *)(((struct Upnp_State_Var_Complete*)fifo->fifo_head->Event)->CurrentVal))+1U);

							break;
						}
						case UPNP_EVENT_UNSUBSCRIBE_COMPLETE:
						{
							(void)memcpy(RetEvent, fifo->fifo_head->Event, sizeof(struct Upnp_Event_Subscribe));
							break;
						}
						default:
						{
							memset(RetEvent, 0, sizeof(RetEvent));
							break;
						}
					}
				}
			}

			tmp = fifo->fifo_head;
			fifo->fifo_head = fifo->fifo_head->Upnp_FIFO_Event_Next;
			emptyEventData(tmp->EventType, tmp->Event);
			upnp_tests_free(tmp);
			tmp = NULL;
			if (fifo->fifo_head == NULL)
				fifo->fifo_tail = NULL;
		}

	}
    (void)SYSTEMUTIL_THR_MutexUnlock( &(fifo->FIFOMutex));

	UPNP_TESTS_LOG_FN_EXIT(rc);
	return rc;
}

void emptyEventData(Upnp_EventType EventType, void * Event)
{
	DIAG_DECLARE_FUNCTION("emptyEventData");

	switch(EventType)
	{
		case UPNP_EVENT_SUBSCRIPTION_REQUEST:
		{
			upnp_tests_free(((struct Upnp_Subscription_Request*)Event)->ServiceId);
			upnp_tests_free(((struct Upnp_Subscription_Request*)Event)->UDN);
			upnp_tests_free(Event);
			break;
		}
		case UPNP_EVENT_RECEIVED:
		{
			if (((struct Upnp_Event*)Event)->ChangedVariables != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
				SYSTEMUTIL_XML_Document_free (((struct Upnp_Event*)Event)->ChangedVariables);
			upnp_tests_free(Event);
			break;
		}
		case UPNP_CONTROL_ACTION_REQUEST:
		{
			if (((struct Upnp_Action_Request*)Event)->ActionRequest != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
				SYSTEMUTIL_XML_Document_free(((struct Upnp_Action_Request*)Event)->ActionRequest);
			if (((struct Upnp_Action_Request*)Event)->ActionResult != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
				SYSTEMUTIL_XML_Document_free(((struct Upnp_Action_Request*)Event)->ActionResult);
			if (((struct Upnp_Action_Request*)Event)->SoapHeader != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
				SYSTEMUTIL_XML_Document_free(((struct Upnp_Action_Request*)Event)->SoapHeader);

			upnp_tests_free(Event);
			break;
		}
		case UPNP_CONTROL_GET_VAR_REQUEST:
		{
			upnp_tests_free(((struct Upnp_State_Var_Request *)Event)->CurrentVal);
			upnp_tests_free(Event);
			break;
		}
		case UPNP_CONTROL_GET_VAR_COMPLETE:
		{
			upnp_tests_free(((struct Upnp_State_Var_Complete*)Event)->CurrentVal);
			upnp_tests_free(Event);
			break;
		}
		default:
		{
			upnp_tests_free(Event);
			break;
		}
	}
}

/********************************************************************************
 * fillEventData
 *
 * Description:
 *       Fills a fifo node's event data according to its event Type
 *
 * Parameters:
 *   fifoNode -- The fifo node to fill the data
 *   EventType -- The type of Event we are filling the event data for
 *   Event -- The data to insert in the node
 *
 ********************************************************************************/
void fillEventData(Upnp_FIFO_Event * fifoNode, Upnp_EventType EventType, const void *Event)
{
	DOMString temp;
	DOMString temp2;

	DIAG_DECLARE_FUNCTION("fillEventData");

	switch (EventType)
	{
		case UPNP_EVENT_SUBSCRIPTION_REQUEST:
		{
			fifoNode->Event = (struct Upnp_Subscription_Request *)upnp_tests_malloc( sizeof (struct Upnp_Subscription_Request));
			memset(fifoNode->Event, 0, sizeof(struct Upnp_Subscription_Request));

			((struct Upnp_Subscription_Request *)fifoNode->Event)->ServiceId = (char *)upnp_tests_malloc( strlen(((struct Upnp_Subscription_Request*)Event)->ServiceId)+1U);
			strncpy(((struct Upnp_Subscription_Request *)fifoNode->Event)->ServiceId,((struct Upnp_Subscription_Request*)Event)->ServiceId, strlen(((struct Upnp_Subscription_Request*)Event)->ServiceId)+1U);

			strncpy(((struct Upnp_Subscription_Request *)fifoNode->Event)->Sid,((struct Upnp_Subscription_Request*)Event)->Sid, strlen(((struct Upnp_Subscription_Request*)Event)->Sid)+1U);

			((struct Upnp_Subscription_Request *)fifoNode->Event)->UDN = (char *)upnp_tests_malloc( strlen(((struct Upnp_Subscription_Request*)Event)->UDN)+1U);
			strncpy(((struct Upnp_Subscription_Request *)fifoNode->Event)->UDN,((struct Upnp_Subscription_Request*)Event)->UDN, strlen(((struct Upnp_Subscription_Request*)Event)->UDN)+1U);

			break;
		}
		case UPNP_EVENT_RECEIVED:
		{
			fifoNode->Event = (struct Upnp_Event *)upnp_tests_malloc( sizeof (struct Upnp_Event));
			memset(fifoNode->Event, 0, sizeof(struct Upnp_Event));

			((struct Upnp_Event *)fifoNode->Event)->EventKey = ((struct Upnp_Event *)Event)->EventKey;

			strncpy(((struct Upnp_Event *)fifoNode->Event)->Sid,((struct Upnp_Event *)Event)->Sid, strlen(((struct Upnp_Event *)Event)->Sid)+1U);

			if (((struct Upnp_Event *)Event)->ChangedVariables != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
			{
				temp = SYSTEMUTIL_XML_DocumenttoString(((struct Upnp_Event *)Event)->ChangedVariables, g_UPNP_test_context);
				SYSTEMUTIL_XML_ParseBuffer( (const uint8_t *)temp, &((struct Upnp_Event *)fifoNode->Event)->ChangedVariables, g_UPNP_test_context );
				SYSTEMUTIL_XML_FreeDOMString (temp, g_UPNP_test_context);
			}
			break;
		}
		case UPNP_CONTROL_ACTION_REQUEST:
		{
			fifoNode->Event = (struct Upnp_Action_Request *)upnp_tests_malloc( sizeof (struct Upnp_Action_Request));
			memset(fifoNode->Event, 0, sizeof(struct Upnp_Action_Request));

			((struct Upnp_Action_Request *)fifoNode->Event)->ErrCode = ((struct Upnp_Action_Request *)Event)->ErrCode;
			((struct Upnp_Action_Request *)fifoNode->Event)->Socket = ((struct Upnp_Action_Request *)Event)->Socket;
			strncpy(((struct Upnp_Action_Request *)fifoNode->Event)->ErrStr,((struct Upnp_Action_Request *)Event)->ErrStr, strlen(((struct Upnp_Action_Request *)Event)->ErrStr)+1U);
			strncpy(((struct Upnp_Action_Request *)fifoNode->Event)->ActionName,((struct Upnp_Action_Request *)Event)->ActionName, strlen(((struct Upnp_Action_Request *)Event)->ActionName)+1U);
			strncpy(((struct Upnp_Action_Request *)fifoNode->Event)->DevUDN,((struct Upnp_Action_Request *)Event)->DevUDN, strlen(((struct Upnp_Action_Request *)Event)->DevUDN)+1U);
			strncpy(((struct Upnp_Action_Request *)fifoNode->Event)->ServiceID,((struct Upnp_Action_Request *)Event)->ServiceID, strlen(((struct Upnp_Action_Request *)Event)->ServiceID)+1U);

			if (((struct Upnp_Action_Request *)Event)->ActionRequest != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
			{
				temp = SYSTEMUTIL_XML_DocumenttoString(((struct Upnp_Action_Request *)Event)->ActionRequest, g_UPNP_test_context);
				SYSTEMUTIL_XML_ParseBuffer( (const uint8_t *)temp, &((struct Upnp_Action_Request *)fifoNode->Event)->ActionRequest, g_UPNP_test_context );
				SYSTEMUTIL_XML_FreeDOMString (temp, g_UPNP_test_context);
			}

			if (((struct Upnp_Action_Request *)Event)->ActionResult != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
			{
				temp2 = SYSTEMUTIL_XML_DocumenttoString(((struct Upnp_Action_Request *)Event)->ActionResult, g_UPNP_test_context);
				SYSTEMUTIL_XML_ParseBuffer( (const uint8_t *)temp2, &((struct Upnp_Action_Request *)fifoNode->Event)->ActionResult, g_UPNP_test_context );
				SYSTEMUTIL_XML_FreeDOMString (temp2, g_UPNP_test_context);
			}

			memcpy( &((struct Upnp_Action_Request *)fifoNode->Event)->CtrlPtIPAddr,&((struct Upnp_Action_Request *)Event)->CtrlPtIPAddr,sizeof(struct sockaddr_storage));
			break;
		}
		case UPNP_EVENT_RENEWAL_COMPLETE:
		case UPNP_EVENT_UNSUBSCRIBE_COMPLETE:
		{
			fifoNode->Event = (struct Upnp_Event_Subscribe *)upnp_tests_malloc( sizeof (struct Upnp_Event_Subscribe));
			memset(fifoNode->Event, 0, sizeof(struct Upnp_Event_Subscribe));

			((struct Upnp_Event_Subscribe *)fifoNode->Event)->ErrCode = ((struct Upnp_Event_Subscribe*)Event)->ErrCode;
			((struct Upnp_Event_Subscribe *)fifoNode->Event)->TimeOut = ((struct Upnp_Event_Subscribe*)Event)->TimeOut;
			strncpy(((struct Upnp_Event_Subscribe *)fifoNode->Event)->PublisherUrl,((struct Upnp_Event_Subscribe*)Event)->PublisherUrl, strlen(((struct Upnp_Event_Subscribe*)Event)->PublisherUrl)+1U);
			strncpy(((struct Upnp_Event_Subscribe *)fifoNode->Event)->Sid,((struct Upnp_Event_Subscribe*)Event)->Sid, strlen(((struct Upnp_Event_Subscribe*)Event)->Sid)+1U);

			break;
		}
		case UPNP_CONTROL_GET_VAR_REQUEST:
		{
			fifoNode->Event = (struct Upnp_State_Var_Request *)upnp_tests_malloc(sizeof(struct Upnp_State_Var_Request));
			memset(fifoNode->Event, 0, sizeof(struct Upnp_State_Var_Request));

			if( (((struct Upnp_State_Var_Request*)Event)->CurrentVal) != NULL )
			{
				((struct Upnp_State_Var_Request *)fifoNode->Event)->CurrentVal = (uint8_t *)upnp_tests_malloc( strlen((const char *)(((struct Upnp_State_Var_Request*)Event)->CurrentVal))+1U);
				(void)strncpy((char *)((struct Upnp_State_Var_Request *)fifoNode->Event)->CurrentVal,(char *)((struct Upnp_State_Var_Request*)Event)->CurrentVal, strlen((const char *)(((struct Upnp_State_Var_Request*)Event)->CurrentVal))+1U);
			}

			((struct Upnp_State_Var_Request *)fifoNode->Event)->ErrCode = ((struct Upnp_State_Var_Request*)Event)->ErrCode;
			((struct Upnp_State_Var_Request *)fifoNode->Event)->Socket = ((struct Upnp_State_Var_Request*)Event)->Socket;

			(void)strncpy(((struct Upnp_State_Var_Request *)fifoNode->Event)->DevUDN,((struct Upnp_State_Var_Request *)Event)->DevUDN, strlen(((struct Upnp_State_Var_Request *)Event)->DevUDN)+1U);
			(void)strncpy(((struct Upnp_State_Var_Request *)fifoNode->Event)->ErrStr,((struct Upnp_State_Var_Request *)Event)->ErrStr, strlen(((struct Upnp_State_Var_Request *)Event)->ErrStr)+1U);
			(void)strncpy(((struct Upnp_State_Var_Request *)fifoNode->Event)->ServiceID,((struct Upnp_State_Var_Request *)Event)->ServiceID, strlen(((struct Upnp_State_Var_Request *)Event)->ServiceID)+1U);
			(void)strncpy(((struct Upnp_State_Var_Request *)fifoNode->Event)->StateVarName,((struct Upnp_State_Var_Request *)Event)->StateVarName, strlen(((struct Upnp_State_Var_Request *)Event)->StateVarName)+1U);

			(void)memcpy( &((struct Upnp_State_Var_Request *)fifoNode->Event)->CtrlPtIPAddr,&((struct Upnp_State_Var_Request *)Event)->CtrlPtIPAddr,sizeof(struct sockaddr_storage));

			break;
		}
		case UPNP_CONTROL_GET_VAR_COMPLETE:
		{
			fifoNode->Event = (struct Upnp_State_Var_Complete *)upnp_tests_malloc(sizeof(struct Upnp_State_Var_Complete));
			memset(fifoNode->Event, 0, sizeof(struct Upnp_State_Var_Complete));

			((struct Upnp_State_Var_Complete *)fifoNode->Event)->ErrCode = ((struct Upnp_State_Var_Complete*)Event)->ErrCode;

			(void)strncpy(((struct Upnp_State_Var_Complete *)fifoNode->Event)->CtrlUrl,((struct Upnp_State_Var_Complete *)Event)->CtrlUrl, strlen(((struct Upnp_State_Var_Complete *)Event)->CtrlUrl)+1U);
			(void)strncpy(((struct Upnp_State_Var_Complete *)fifoNode->Event)->StateVarName,((struct Upnp_State_Var_Complete *)Event)->StateVarName, strlen(((struct Upnp_State_Var_Complete *)Event)->StateVarName)+1U);

			((struct Upnp_State_Var_Complete *)fifoNode->Event)->CurrentVal = (uint8_t *)upnp_tests_malloc( strlen((const char *)(((struct Upnp_State_Var_Complete*)Event)->CurrentVal))+1U);
			(void)strncpy((char *)((struct Upnp_State_Var_Complete *)fifoNode->Event)->CurrentVal,(char *)((struct Upnp_State_Var_Complete*)Event)->CurrentVal, strlen((const char *)(((struct Upnp_State_Var_Complete*)Event)->CurrentVal))+1U);

			break;
		}
		default:
		{
			fifoNode->Event = (void *)upnp_tests_malloc( sizeof (Event));
			memset(fifoNode->Event,0, sizeof(fifoNode->Event));
			break;
		}
	}

}

/********************************************************************************
 * enqueue_UPNP_Event
 *
 * Description:
 *       Adds an UPnP event to a fifo
 *
 * Parameters:
 *   fifo -- The fifo in which the event is being added
 *   EventType -- The type of the incoming event
 *   Event -- The data associated to the event
 *
 ********************************************************************************/
uint32_t enqueue_UPNP_Event(Upnp_FIFO *fifo, Upnp_EventType EventType, const void *Event, const void *Cookie)
{

    uint32_t rc = UPNP_TEST_STATUS_OK;
    DIAG_DECLARE_FUNCTION("enqueue_UPNP_Event");

    rc = SYSTEMUTIL_THR_MutexLock( &(fifo->FIFOMutex));
    if (rc != SYSTEMUTIL_STATUS_OK)
    	UPNP_TESTS_LOG_ERROR(("Unable to lock fifo mutex : %d", rc));

    /*Append Event to fifo*/
	if (fifo->fifo_tail == NULL)
	{
		fifo->fifo_head = (Upnp_FIFO_Event *)upnp_tests_malloc( sizeof (Upnp_FIFO_Event) );
		memset( fifo->fifo_head,0,sizeof(Upnp_FIFO_Event));

		fifo->fifo_head->EventType = EventType;

		fillEventData(fifo->fifo_head, EventType, Event);

		fifo->fifo_head->Upnp_FIFO_Event_Next = NULL;

		fifo->fifo_tail = fifo->fifo_head;

	}
	else
	{
		fifo->fifo_tail->Upnp_FIFO_Event_Next = (Upnp_FIFO_Event *)upnp_tests_malloc( sizeof (Upnp_FIFO_Event) );
		memset( fifo->fifo_tail->Upnp_FIFO_Event_Next,0,sizeof(Upnp_FIFO_Event));
		fifo->fifo_tail->Upnp_FIFO_Event_Next->EventType = EventType;

		fillEventData(fifo->fifo_tail->Upnp_FIFO_Event_Next, EventType, Event);

		fifo->fifo_tail->Upnp_FIFO_Event_Next->Upnp_FIFO_Event_Next = NULL;

		fifo->fifo_tail = fifo->fifo_tail->Upnp_FIFO_Event_Next;
	}

	rc = SYSTEMUTIL_THR_MutexUnlock( &(fifo->FIFOMutex));
    if (rc != SYSTEMUTIL_STATUS_OK)
    	UPNP_TESTS_LOG_ERROR(("Unable to unlock fifo mutex : %d", rc));

	return UPNP_TEST_STATUS_OK;
}

/********************************************************************************
 * free_UPNP_fifo
 *
 * Description:
 *       Frees a fifo structure
 *
 * Parameters:
 *   fifo -- The fifo to free
 *
 ********************************************************************************/
void free_UPNP_fifo(Upnp_FIFO *fifo)
{
	Upnp_FIFO_Event * tmp = NULL;

    UPNP_TESTS_LOG_FN_ENTRY("free_UPNP_fifo");

	SYSTEMUTIL_THR_MutexLock( &(fifo->FIFOMutex));
	while (fifo->fifo_head)
	{
		tmp = fifo->fifo_head;
		fifo->fifo_head = fifo->fifo_head->Upnp_FIFO_Event_Next;
		emptyEventData(tmp->EventType, tmp->Event);
		upnp_tests_free(tmp);
		tmp = NULL;
	}
	SYSTEMUTIL_THR_MutexUnlock( &(fifo->FIFOMutex));
	SYSTEMUTIL_THR_MutexDestroy( &(fifo->FIFOMutex));
	upnp_tests_free(fifo);

	UPNP_TESTS_LOG_FN_EXIT(UPNP_TEST_STATUS_OK);
}
