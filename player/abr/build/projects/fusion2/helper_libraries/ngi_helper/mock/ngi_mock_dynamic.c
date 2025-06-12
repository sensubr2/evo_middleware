#include <poll.h>
#include <time.h>
#include <errno.h>
#include <pthread.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "singleLinkList.h"
#include "ngi_mock_dynamic.h"
//#include "ngi_common.h"
#include "extractOverview.h"
#include "mocks_priv.h"

#define MAX_PACK_SIZE_FIFO 10
#define UPDATE_VALUE_FIFO "/fifo/ngi_update_value_fifo"
#define MAX_RETRIES 10

#define FUNC_RESULT_SUCCESS 0
#define FUNC_RESULT_FAILURE -1

typedef struct
{
  long timeDelay;
  NGIDevice device;
  MockNGIValuesSetId eMockNGIValuesSetId;
  void *value;
  uint32_t valuesSetSize;
} dynamicValueList_t;

long get_timeDelay (void);
int calc_least_delay (void);

/*This linked list is used to store all nodes for the modified  values . Each Api
will query this head to check if any particular value has beed updated*/
singleLinkedList *gUpdate_Value_HEAD = NULL;

/*This linked list is used to store all nodes for the modified  values which
have a timer  waiting to be expired . */
static singleLinkedList *gUpdate_Value_Timer_HEAD = NULL;

static pthread_t Mock_Update_Value_Thread_Id = 0;
static pthread_mutex_t mutUpdate_Value;

static int fifo_wr = 0;

void *mock_ngi_update_value_listener_thread (void *arg);
long
get_timeDelay (void)
{
  struct timespec tp;
  int ret;

  memset (&tp, 0, sizeof (struct timespec));
#ifdef __linux__
  ret = clock_gettime (CLOCK_MONOTONIC, &tp);
#else
  ret = clock_gettime (CLOCK_REALTIME, &tp);
#endif
  if (ret < 0)
    {
      NGI_MOCKS_ERROR (("clock_gettime failed. errno= %d\n", errno));
      return FUNC_RESULT_FAILURE;
    }
  else
    {
      NGI_MOCKS_INFO (("timeDelay = %ld\n", (long) tp.tv_sec));
      return (long) tp.tv_sec;
    }
}

int
create_update_value_listener_thread (const int priority)
{
  pthread_attr_t thread_attrib;
  struct sched_param thread_sched_param;
  struct timespec req;
  int res = 0;
  int thread_created = 0;

  NGI_MOCKS_ENTER ();
   /*Create the mutex*/
    res=pthread_mutex_init(&mutUpdate_Value,NULL);
    if(res != 0)
    {
      NGI_MOCKS_ERROR(("Could not create dynamic Events mutex. errno = %d",res));
      return -1;
    }   

  /* initialize new pthred attrib */
  res = pthread_attr_init (&thread_attrib);
  if (res != 0)
    {
      NGI_MOCKS_ERROR (("Could not set pthread_addr_init. errno = %d", res));
      return -1;
    }

  /* set pthread priority */
  res = pthread_attr_getschedparam (&thread_attrib, &thread_sched_param);
  if (res != 0)
    {
      NGI_MOCKS_ERROR (("Could not get sched param. errno = %d", res));
      pthread_attr_destroy (&thread_attrib);
      return -1;
    }

  /* set sched policy */
  res = pthread_attr_setschedpolicy (&thread_attrib, SCHED_RR);
  if (res != 0)
    {
      NGI_MOCKS_ERROR (("Could not setschedpolicy. errno = %d ", res));
      pthread_attr_destroy (&thread_attrib);
      return -1;
    }

  thread_sched_param.sched_priority = priority;
  res = pthread_attr_setschedparam (&thread_attrib, &thread_sched_param);
  if (res != 0)
    {
      NGI_MOCKS_ERROR (("Could not setschedparam. errno = %d ", res));
      pthread_attr_destroy (&thread_attrib);
      return -1;
    }

  res = pthread_attr_setinheritsched (&thread_attrib, PTHREAD_EXPLICIT_SCHED);
  if (res != 0)
    {
      NGI_MOCKS_ERROR (("Could not setinheritsched. errno = %d", res));
      pthread_attr_destroy (&thread_attrib);
      return -1;
    }

  /* create listener thread */
  res =
    pthread_create (&Mock_Update_Value_Thread_Id, &thread_attrib,
		    mock_ngi_update_value_listener_thread, &thread_created);
  if (res != 0)
    {
      NGI_MOCKS_ERROR (("\nCould not create Update value listener thread. errno = %d", res));
      pthread_attr_destroy (&thread_attrib);
      NGI_MOCKS_EXIT (res);
      return -1;
    }

  /* wait till the thread is created */
  res = 0;
  memset (&req, 0, sizeof (req));

  /* wait for max 50 millisecondss in steps of 5 milliseconds */
  req.tv_sec = 0;
  req.tv_nsec = (long) ((5 % 1000) * 1000000);	/* 1 millisecond = 1000000 nanoseconds */
  while (!thread_created)

    {
      nanosleep (&req, NULL);
      res++;

      /* cannot wait for long time */
      if (res > MAX_RETRIES)	/* max wait for 50 msecs */

	{
	  NGI_MOCKS_ERROR (("\nProblems in thread creation Encountered"));
	  pthread_attr_destroy (&thread_attrib);
	  return -1;
	}
    }

  if (thread_created)
    NGI_MOCKS_INFO (("\n Update Value Thread Created Successfully."));

  /*destroy the pthred attribute */
  pthread_attr_destroy (&thread_attrib);
  NGI_MOCKS_EXIT (FUNC_RESULT_SUCCESS);
  return FUNC_RESULT_SUCCESS;
}

int
exit_update_value_listner_thread (void)
{
  char buf[MAX_PACK_SIZE_FIFO];
  int res = 0;

  if (fifo_wr > 0)
    {
      buf[0] = EXIT_THREAD;
      NGI_MOCKS_INFO (("Writing Exit message on the Update Value Fifo"));
      res = write (fifo_wr, buf, 1);
      if (res == -1)
	{
	  NGI_MOCKS_ERROR (("Could not write Exit Message to Update Value Fifo.ret value:%d Errno:%d", res, errno));
	}
      else
	{
	  res = close (fifo_wr);
	  if (res == -1)
	    {
	      NGI_MOCKS_ERROR (("Could not close Update Value Fifo"));
	    }
	  if (Mock_Update_Value_Thread_Id > 0)
	    {
	      NGI_MOCKS_INFO (("Waiting For Update Value thread to exit"));
	      res = pthread_join (Mock_Update_Value_Thread_Id, NULL);
	      if (res == -1)
		{
		  NGI_MOCKS_ERROR (("pthread join failed for Update Value Thread"));
		}
	    }
	  else
	    {
	      NGI_MOCKS_ERROR (("Cannot Wait for Update Value Thread to exit"));
	    }
	}
    }
  else
    {
      NGI_MOCKS_ERROR ((" Could not open fifo:%s ", UPDATE_VALUE_FIFO));
    }

  Mock_Update_Value_Thread_Id = -1;
  fifo_wr = -1;

}

int
calc_least_delay (void)
{
  long least_delay = -1;
  singleLinkedList *Element = gUpdate_Value_Timer_HEAD;

  if (Element)
    least_delay = (((dynamicValueList_t *) Element->data)->timeDelay);

  while (Element)
    {
      if (least_delay > (((dynamicValueList_t *) Element->data)->timeDelay))

	{
	  least_delay = (((dynamicValueList_t *) Element->data)->timeDelay);
	}
      Element = Element->next;
    }

  if (least_delay != -1)
    {
      if (least_delay < get_timeDelay ())
	least_delay = 0;
      else
	least_delay = least_delay - get_timeDelay ();
    }

  return least_delay;
}

void *
mock_ngi_update_value_listener_thread (void *arg)
{
  struct pollfd fds[1];
  int ret = 0, fifo_fd = 0;
  long poll_timeout = 0;
  char buff[MAX_PACK_SIZE_FIFO];
  dynamicValueList_t *ptr_dynamicValueList = NULL, *ptr_dynamicValueList2 =
    NULL;
  singleLinkedList *Element = NULL;
  char counter = 0;
  long timeDelay = 0;
  (*(int *) arg) = (int) 1;	/* notify the creator of this thread, that it has been created */

  /* Make fifo
   */
  while ((mkfifo (UPDATE_VALUE_FIFO, S_IRWXU) == -1) && (errno == EEXIST)
	 && (ret < MAX_RETRIES))

    {
      unlink (UPDATE_VALUE_FIFO);
      ret++;
    }
  if (ret == MAX_RETRIES)

    {
      NGI_MOCKS_ERROR (("\nCould not Create fifo:%s", UPDATE_VALUE_FIFO));
      pthread_exit (NULL);
    }
  else
    {
      NGI_MOCKS_INFO (("FIFO:%s created", UPDATE_VALUE_FIFO));
    }
  /* Open the read file descriptor */
  fifo_fd =
    open (UPDATE_VALUE_FIFO, (unsigned) O_RDONLY | (unsigned) O_NONBLOCK);
  if (fifo_fd == -1)

    {
      NGI_MOCKS_ERROR ((" Could not open fifo:%s for reading ",
			UPDATE_VALUE_FIFO));
      pthread_exit (NULL);
    }
  ret = fcntl (fifo_fd, F_SETFL, O_RDONLY);

  /* remove the o_nonblock flag */
  if (ret < 0)

    {
      NGI_MOCKS_ERROR ((" Could not set fcntl "));
      pthread_exit (NULL);
    }

  /* Open the write file descriptor */
  fifo_wr =
    open (UPDATE_VALUE_FIFO, (unsigned) O_WRONLY | (unsigned) O_NONBLOCK);
  if (fifo_wr == -1)
    {
      NGI_MOCKS_ERROR ((" Could not open fifo:%s for writing ",
			UPDATE_VALUE_FIFO));
      pthread_exit (NULL);
    }

  /*Unlinking the fifo. Fifo will be deleted when the last fd is closed
     ret = unlink(UPDATE_VALUE_FIFO);
     if(ret < 0)
     {
     NGI_MOCKS_ERROR("Could not unlink fifo");
     pthread_exit(NULL);
     } */
  memset (fds, 0, sizeof (fds));
  fds[0].fd = fifo_fd;
  fds[0].events = POLLIN;

  /* the next while block is an endless loop.
     It is used for:  
     1. recieving and handle messages to update value
     2. Updating linked list global structures to change updated values
   */

  /*For the first poll wait, till a event is received */
  poll_timeout = -1;
  counter = 0;
  while (1)

    {

      poll_timeout = poll_timeout * 1000;
      counter = 0;
      ret = poll (fds, 1, (int) poll_timeout);

      /*A timeout occured. Need to update global structures */
      if (ret == 0)

	{

	  NGI_MOCKS_INFO (("\n Update Value Thread:Timeout occured on Fifo"));

	  timeDelay = get_timeDelay ();

	  Element = gUpdate_Value_Timer_HEAD;
	  while (Element)

	    {
	      counter++;
	      if (timeDelay >=
		  (((dynamicValueList_t *) Element->data)->timeDelay))

		{
		  NGI_MOCKS_INFO (("\n present Uptime:%ld", timeDelay));
		  NGI_MOCKS_INFO (("\n Update Value Thread:Uptime:%ld",(long) (((dynamicValueList_t *) (Element->data))->timeDelay)));
		  NGI_MOCKS_INFO (("\n Update Value Thread:Mock Id:%d", (((dynamicValueList_t *) (Element->data))->eMockNGIValuesSetId)));

		  pthread_mutex_lock (&mutUpdate_Value);
		  ptr_dynamicValueList = (dynamicValueList_t *) Element->data;

		  /*   We are checking the list to see if there is already an entry for the same service and type for the specific device. 
		     If so, update the value,   else add the entry to the list. This will be used in the API when called by the client */
		  get_element_from_list_by_value2 (ptr_dynamicValueList->
						   eMockNGIValuesSetId,
						   gUpdate_Value_HEAD,
						   dynamicValueList_t,
						   ptr_dynamicValueList2,
						   eMockNGIValuesSetId,
						   ptr_dynamicValueList->
						   device.handle,
						   device.handle);

		  if (!ptr_dynamicValueList2)

		    {
		      NGI_MOCKS_INFO (("\n Update Value Thread: Adding new element to the list for Mock Id:%d", (((dynamicValueList_t *) (Element->data))->eMockNGIValuesSetId)));
		      add_element_to_list (ptr_dynamicValueList,
					   gUpdate_Value_HEAD, ret);

		      if (ret == -1)
			{
			  pthread_mutex_unlock (&mutUpdate_Value);
			  pthread_exit (NULL);
			}
		    }
		  else
		    {
		      NGI_MOCKS_INFO (("\n Update Value Thread: Updating Element to the list for Mock Id:%d", (((dynamicValueList_t *) (Element->data))->eMockNGIValuesSetId)));
		      ptr_dynamicValueList2->timeDelay =
			ptr_dynamicValueList->timeDelay;
		      memcpy (ptr_dynamicValueList2->value,
			      ptr_dynamicValueList->value,
			      ptr_dynamicValueList->valuesSetSize);
		    }

		  Element = Element->next;
		  /* Remove the node from the Timer List for which the timer has expireddf */
		  NGI_MOCKS_INFO (("\nRemoving Element from gUpdate_Value_Timer_HEAD counter:%d", counter));
		  remove_element_from_list_by_index (counter,
						     gUpdate_Value_Timer_HEAD);
		  counter--;
		  pthread_mutex_unlock (&mutUpdate_Value);

		}
	      else
		{
		  Element = Element->next;
		}
	    }
	  /*Calculate timeout again */
	  if (!gUpdate_Value_Timer_HEAD)
	    NGI_MOCKS_INFO (("\nNo Elements in gUpdate_Value_Timer_HEAD"));
	  poll_timeout = calc_least_delay ();
	  NGI_MOCKS_INFO (("\n Poll Timeout:%ld", poll_timeout));
	}
      /*Data received on fifo. Receive and Process data */
      else if (ret > 0)

	{
	  read (fifo_fd, buff, 10);
	  NGI_MOCKS_INFO (("\n Update Value Thread:Data received on Update Value Fifo"));

	  if (*buff == READ_DATA)
	    {
	      NGI_MOCKS_INFO (("\nUpdate Value Thread:Read Data Message Received"));
	      NGI_MOCKS_INFO (("\n present Uptime:%ld", get_timeDelay ()));
	      NGI_MOCKS_INFO (("\n Update Value Thread:Uptime:%ld",
		  	(long) (((dynamicValueList_t*) (gUpdate_Value_Timer_HEAD->data))->timeDelay)));
	      NGI_MOCKS_INFO (("\n Update Value Thread:Mock Id:%d",
		  	(((dynamicValueList_t*) (gUpdate_Value_Timer_HEAD->data))->eMockNGIValuesSetId)));

	      poll_timeout = calc_least_delay ();
	      NGI_MOCKS_INFO (("\n Poll Timeout:%ld", poll_timeout));
	    }
	  else if (*buff == EXIT_THREAD)

	    {
	      NGI_MOCKS_INFO (("\nUpdate Value Thread:exit Thread Message Received"));

	      pthread_exit (NULL);
	    }
	}

      else if (ret == -1)

	{
	  NGI_MOCKS_ERROR (("poll:Error"));
	  break;
	}
    }
  ret = 0;
  pthread_exit (NULL);
}

/* Ask the NGI mock to modify a value or a set of values.
 *  dev: the device concerned by the values modifications.
 *  service: the service concerned by the values modification.
 *  version: the service version.
 *  valuesSetId: one of MockNGIValuesSetId enum value, to identify the structure given in valuesSet.
 *  valuesSet: the structure of values to modify. This structure is identified using the valuesSetId.
 *             The structure must correspond to the definition in the service and service version in the case of 
 *             a NGI structure, or to a mock structure.
 *  valuesSetSize: the size of the provided valuesSet.
 *  delay: time to wait before modifying the values.
 */
NGI_STATUS
mock_ngi_modify_values (const NGIDevice * dev,
			NGIService service,
			NGIServiceVersion version,
			MockNGIValuesSetId valuesSetId, const void *valuesSet,
			uint32_t valuesSetSize, NGITime delay)
{

  /*Validate the values */
  NGI_STATUS status = NGI_STATUS_FAILURE;
  ngi_get_overview_request_t ngi_request;
  ngi_get_overview_response_t ngi_response;
  uint32_t counter, numElements;
  int res;
  char buf[10];
  dynamicValueList_t *ptr_dynamicValueList = NULL;

  NGI_MOCKS_ENTER ();

  if (valuesSet == NULL)
    {
      NGI_MOCKS_ERROR (("valuesSet is NULL. Please provide proper input."));
      return NGI_STATUS_FAILURE;
    }
  if (fifo_wr <= 0)
    {
      NGI_MOCKS_ERROR (("Invalue value for fifo:%s", UPDATE_VALUE_FIFO));
      return FUNC_RESULT_FAILURE;
    }
  memset ((void *) &ngi_request, 0, sizeof (ngi_request));
  ngi_request.ngi_get_device_services_request.dev.handle = dev->handle;
  status =
    get_overview_config ("ngi_get_device_services", &ngi_request,
			 &ngi_response);
  if (status == NGI_STATUS_OK)
    {
      numElements = ngi_response.ngi_get_device_services_response.numServices;
      for (counter = 0; counter < numElements; counter++)
	{
	  if (service ==
	      ngi_response.ngi_get_device_services_response.service[counter])
	    {

	      /*Check if version is supported */
	      memset ((void *) &ngi_request, 0, sizeof (ngi_request));
	      ngi_request.ngi_get_service_version_request.service = service;
	      status =
		get_overview_config ("ngi_get_service_version", &ngi_request,
				     &ngi_response);
	      if (status == NGI_STATUS_OK)
		{
		  if (version ==
		      ngi_response.ngi_get_service_version_response.version)
		    {

		      /*The service on the device and version is supported. Need to send the
		         request to value listener thread */
		      pthread_mutex_lock (&mutUpdate_Value);

		      ptr_dynamicValueList =
			(dynamicValueList_t *)
			malloc (sizeof (dynamicValueList_t));
		      if (ptr_dynamicValueList == NULL)
			{
			  NGI_MOCKS_ERROR (("\n Could not allocate memory for ptr_dynamicValueList"));
			  return FUNC_RESULT_FAILURE;
			}
		      ptr_dynamicValueList->eMockNGIValuesSetId = valuesSetId;
		      ptr_dynamicValueList->timeDelay =
			get_timeDelay () + delay;
		      ptr_dynamicValueList->value = malloc (valuesSetSize);
		      if (!ptr_dynamicValueList->value)
			{
			  NGI_MOCKS_ERROR (("\n Could not allocate memory for ptr_dynamicValueList->value"));
			  return FUNC_RESULT_FAILURE;

			}
		      memcpy (ptr_dynamicValueList->value, valuesSet,
			      valuesSetSize);
		      ptr_dynamicValueList->valuesSetSize = valuesSetSize;
		      ptr_dynamicValueList->device = *dev;
		      add_element_to_list (ptr_dynamicValueList,
					   gUpdate_Value_Timer_HEAD, res);
		      pthread_mutex_unlock (&mutUpdate_Value);
		      NGI_MOCKS_INFO (("\nModify Value:Value updated in linked list:%ld", (ptr_dynamicValueList->timeDelay)));

		      if (res == -1)
			{
			  NGI_MOCKS_ERROR (("\n Could not add element to list"));
			  return FUNC_RESULT_FAILURE;
			}
		      buf[0] = READ_DATA;
		      write (fifo_wr, buf, 1);
		    }
		}
	    }
	}
    }
  NGI_MOCKS_EXIT (status);
  return status;
}

char ISMacEqual(NGIWifiMacAddress Mac1,NGIWifiMacAddress Mac2)
{
	int counter,equal=1;;
	for(counter=0;counter<6;counter++)
	{
		if(Mac1[counter] != Mac2[counter])
		{
			equal = 0;
			break;
		}
	}
	if(equal == 1)
	{
		NGI_MOCKS_INFO(("Mac address are equal"));
		return 1;
	}
	else
	{
		NGI_MOCKS_INFO(("Mac address are not equal"));
		return 0;
	}

}

#define get_element_from_list_by_valueWiFiInfo(value1,Head,type,Element,member1,value2,member2,MacAddress) \
{    																\
	singleLinkedList *listElement=Head;	Element = NULL; 			\
	while(listElement) 												\
	{ 																\
		if((((type*)(listElement->data))->member1 == value1) && (((type*)(listElement->data))->member2 == value2) && \
			 ISMacEqual(((MockNGIValuesSet_Wifi_Info*)(((type*)(listElement->data))->value))->BSSID,MacAddress))  \
			{Element = (type*)(listElement->data);break;} \
		listElement = listElement->next; \
	} \
}


NGI_STATUS
mock_ngi_get_dynamic_value (MockNGIValuesSetId NGIValuesSetId, void *request,
			    void *value)
{
  dynamicValueList_t *ptr_dynamicValueList = NULL;
  NGI_STATUS status = NGI_STATUS_FAILURE;

  NGI_MOCKS_ENTER ();

  if (request == NULL || value == NULL)
    {
      NGI_MOCKS_ERROR (("Invalid input"));
    }

  switch (NGIValuesSetId)
    {
    case MOCK_NGI_VALUES_DEVICEINFO_INFO:
    case MOCK_NGI_VALUES_DEVICEINFO_UPTIME:
    case MOCK_NGI_VALUES_DEVICEINFO_USE_STATUS:
      get_element_from_list_by_value (NGIValuesSetId, gUpdate_Value_HEAD,
				      dynamicValueList_t,
				      ptr_dynamicValueList,
				      eMockNGIValuesSetId);
      break;
    case MOCK_NGI_VALUES_CABLELINK_CAPABILITIES:
    case MOCK_NGI_VALUES_CABLELINK_INFO:
    case MOCK_NGI_VALUES_WANIPCONNECTION_CAPABILITIES:
    case MOCK_NGI_VALUES_WANIPCONNECTION_CONFIG:
    case MOCK_NGI_VALUES_WANIPCONNECTION_STATUS_INFO:
    case MOCK_NGI_VALUES_LANHOST_CAPABILITIES:
    case MOCK_NGI_VALUES_LANHOST_HNCLIENT_SET_CONFIG:        
    case MOCK_NGI_VALUES_LANHOST_DHCP_ALG_INFO:
    case MOCK_NGI_VALUES_LANHOST_DHCP_ALG_SEARCH_STATUS:
    case MOCK_NGI_VALUES_WIFI_CAPABILITIES: /* NGIWifiCapabilities */ 
    case MOCK_NGI_VALUES_WIFI_CREDENTIAL: /* NGIWifiCredentials */ 
    case MOCK_NGI_VALUES_WIFI_SCAN_RESULT: /*MockNGIValuesSet_Wifi_ScanResult*/
    case MOCK_NGI_VALUES_WIFI_CONNECTION_STATUS: /* MockNGIValuesSet_Wifi_ConnectionInfo */ /*Should be removed -  not dynamic - partly*/
    case MOCK_NGI_VALUES_WIFI_AP_ASSOCIATED_DEVICES: /* MockNGIValuesSet_Wifi_AP_AssociatedDevices */ 
    case MOCK_NGI_VALUES_WIFI_AP_DENIED_LIST:/* MockNGIValuesSet_Wifi_AP_DeniedList */ 
        if(NGIValuesSetId == MOCK_NGI_VALUES_LANHOST_HNCLIENT_SET_CONFIG)
        {
            NGI_MOCKS_ERROR (("MOCK_NGI_VALUES_LANHOST_HNCLIENT_SET_CONFIG is not supported.\n"));   
            NGI_MOCKS_EXIT (status);
            return status;            
        }
        
      get_element_from_list_by_value2 (NGIValuesSetId, gUpdate_Value_HEAD,dynamicValueList_t, ptr_dynamicValueList,
	  								eMockNGIValuesSetId,((NGIDevice *) request)->handle,device.handle);
      break;
      case  MOCK_NGI_VALUES_WIFI_INFO: /* MockNGIValuesSet_Wifi_Info */ 
 	/* Entry to be picked up on basis of device and mac address*/
	 	get_element_from_list_by_valueWiFiInfo (NGIValuesSetId, gUpdate_Value_HEAD, dynamicValueList_t,
	 			ptr_dynamicValueList, eMockNGIValuesSetId, ((NGIDevice *) request)->handle, 
	 			device.handle,((MockNGIValuesSet_Wifi_Info*)value)->BSSID);
	break;

    default:
      status = NGI_STATUS_FAILURE;

    }
  if (ptr_dynamicValueList)

    {
      memcpy (value, ptr_dynamicValueList->value,ptr_dynamicValueList->valuesSetSize);
      status = NGI_STATUS_OK;
    }
  NGI_MOCKS_EXIT (status);
  return status;
}

void
destroy_update_value_lists (void)
{
  destroy_list (gUpdate_Value_HEAD);
  destroy_list (gUpdate_Value_Timer_HEAD);
   pthread_mutex_destroy(&mutUpdate_Value);

}
