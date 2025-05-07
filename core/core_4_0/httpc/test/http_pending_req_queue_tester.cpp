#include "CppUTest/TestHarness.h"


extern "C"
{
#include "type.h"
#include "apitype.h"
#include <string.h>
#include "api_cmm.h"
#include "cmi_cmm.h"
#include "mem_obj.h"
#include "http_resp_export.h"
#include "httpresponseprocessor_int.h"

	void CreateHttpRequestSem(void);
	STATUS DispatchNextHttpRequest(BOOLEAN decrement, BOOLEAN security_used);
	void InitHttpPendingList (void);
	extern PENDING_REQ_ENTRY *f_pendlist_head[NUM_HTTP_QUEUES];
}

#define TRUE (1)
 
#define FALSE (0)

extern PENDING_REQ_ENTRY *f_pendlist_head[NUM_HTTP_QUEUES];
void CreateHttpRequest (HTTP_REQUEST *p_http_req);
void CreateHttpPendingRequestQueue(HTTP_REQUEST *p_NewReq, MEMORY_TAG NewReq_tag);

void CreateHttpRequest (HTTP_REQUEST *p_http_req)
{
	static int i = 3;
    p_http_req->client_id = NULL;
    p_http_req->incData_size = 0;
    p_http_req->incData_tag = NULL;
    p_http_req->last_modified = 0;
    p_http_req->object_tag = 0x10;
    p_http_req->relativeuUli_tag = NULL;
    p_http_req->req_type =  HTTP_EV_HTTP_GET;
    p_http_req->security_scheme = (BOOLEAN) FALSE;
    p_http_req->xtra_params.client_provides_memory = (BOOLEAN) TRUE;
    p_http_req->xtra_params.enable_sgw_processing =  (BOOLEAN)TRUE;
    p_http_req->xtra_params.header_type_bitmask  = (HTTP_HEADER_TYPE) 4;
    p_http_req->xtra_params.http_error_resp_required =  (BOOLEAN)TRUE;    
	p_http_req->xtra_params.http_acq_priority = i--;
    
}

void CreateHttpPendingRequestQueue(HTTP_REQUEST *p_NewReq, MEMORY_TAG NewReq_tag)
{
	PENDING_REQ_ENTRY *p_Entry;
	PENDING_REQ_ENTRY **p_pointer;
	PENDING_REQ_ENTRY *p_current;

	p_Entry =  (PENDING_REQ_ENTRY*)malloc (sizeof(PENDING_REQ_ENTRY));
	if (p_Entry != NULL) {
	p_Entry->req_tag = NewReq_tag;
	p_Entry->p_req = p_NewReq;
	p_Entry->next = NULL;

	p_pointer = &f_pendlist_head[1];

	/* move through the link to find the end */
	for (p_current = *p_pointer;
		p_current != NULL;
		p_pointer = &p_current->next, p_current = *p_pointer)
	{
		
		*p_pointer = p_Entry;
		p_Entry->next = p_current;
		break;
	}
	*p_pointer = p_Entry;
	}
}

TEST_GROUP (DispatchNextHttpRequestShould)
{
	HTTP_REQUEST *http_request;
	MEMORY_TAG tag;
	int i;

	void init()
	{
		CreateHttpRequestSem ();
		

		for (i=0; i<3; i++)
		{
			CMIMemoryRequest (&tag, 0, sizeof(HTTP_REQUEST));
			http_request = (HTTP_REQUEST*)tag;
			memset (http_request, 0, sizeof(HTTP_REQUEST));

			CreateHttpRequest (http_request);		
			QueueHttpRequest (http_request, tag);
		}
		
	}
	
	void dispatch()
	{
		DispatchNextHttpRequest ((BOOLEAN)TRUE, (BOOLEAN)FALSE);
	}

};

TEST (DispatchNextHttpRequestShould, dispatchnextrequestfrompendingqueue)
{
	init();

	
	dispatch();

}