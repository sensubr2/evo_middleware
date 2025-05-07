
#ifndef CONTENT_LIST_HEADER
#define CONTENT_LIST_HEADER

#include "mem_obj.h"
#include "memcfg.h"


/********************************   Macros   *********************************/
#define MAX_CONTENT_LIST_HANDLERS    (2)    
#define MAX_NUM_ASYNC_CL_REQUESTS    (1)

#define C_LIST_REQ_MAX_IDENTIFIER_VALUE (32767)

#ifdef DONT_HAVE_INLINE
#define IN_LINE_FUNC static
#else
#define IN_LINE_FUNC inline
#endif

#define MAX_CONTENT_LIST_SERVICES    (EPGE_DVBSIM_MAX_NUM_SERVICES)

#define MAX_CONTENT_LIST_TITLE_LENGTH (60)

/********************************   Function pointers   *****************************/
typedef void (*ContentListHandleCb)(UBYTE next_handle_indx, ULONG session_id);




/********************************   Structures   *****************************/


typedef struct content_list_request
{
    ULONG max_contents;
    ULONG num_of_contents_copied;
    USHORT flags;
    UBYTE filter_content;
    NDS_TIME start_date_time;
    NDS_TIME end_date_time;
    SERVICE_REF loc_service_ref;
    SERVICE_REF service_list[MAX_CONTENT_LIST_SERVICES];
    ULONG num_of_services;
    UBYTE loc_title[255];
}CONTENT_LIST_REQUEST;

typedef struct content_list_response
{
    MEMORY_OBJECT resp_block;
    ULONG num_of_contents;
}CONTENT_LIST_RESPONSE;


typedef struct async_cl_session
{
    BOOLEAN in_use; /* Identifies if session is used */
    CONTENT_LIST_REQUEST request;
    GENRE_SCH_GRID_LIST_EX *p_grid_list; 
    USHORT session_id; /* Uniquely identifies each session */
    ContentListCb app_callback;
    CONTENT_LIST_RESPONSE cl_response[MAX_CONTENT_LIST_HANDLERS];
}ASYNC_CL_SESSION;


typedef struct dbm_pl_content_list_request
{
    USHORT asyc_cl_session_id;          /* Async content list session id */
    UBYTE next_handle_indx;             /* index of next handler, in g_content_list_handler */
    ContentListHandleCb callback;       /* Callback is the mediator which collects and aggregates
                                           the content list responses obtained from the different content list handlers */
}DBM_PL_CONTENT_LIST_REQUEST;


typedef enum
{
    ASCENDING,
    DESCENDING
}SORT_ORDER;

typedef enum
{
    SORT_BY_AZ,
    SORT_BY_TIME,
    SORT_BY_NONE
}SORT_TYPE;

typedef struct content_response
{
    SERVICE_REF service_ref;
    UBYTE content_name[MAX_CONTENT_LIST_TITLE_LENGTH];
    ULONG content_start_time;
    ULONG content_duration;
    USHORT content_start_day;
    USHORT content_id;
    UBYTE content_genre;
    UBYTE content;
    UBYTE content_rating;
}CONTENT_RESPONSE;

typedef struct 
{
    CONTENT_RESPONSE *resp1;
    ULONG num_of_contents_resp1;
    CONTENT_RESPONSE *resp2;
    ULONG num_of_contents_resp2;
}INTER_CONTENT_LIST_RESP;

/********************************   Function declarations   *****************************/

/******************************************************************************
 *
 *  Function Name : GetAsyncClSessionById
 *  Description   : Returns the content list session maching session id passed
 *                  as the input paramter
 *
 *  Params        : [IN]  session_id
 *  Returns       : ASYNC_CL_SESSION *
 *
 ******************************************************************************/
ASYNC_CL_SESSION * GetAsyncClSessionById(USHORT session_id);

/******************************************************************************
 *
 *  Function Name : Cal_ContentListRequest
 *  Description   : 
 *
 *  Params        :
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_ContentListRequest(USHORT session_id,
                            UBYTE next_handle_indx,
                            ContentListHandleCb callback);

/******************************************************************************
 *
 *  Function Name : GetSortOrder
 *  Description   : It will get the sort order to be applied for content listing
 *
 *  Params        :
 *  Returns       : none
 *
 ******************************************************************************/
SORT_ORDER GetSortOrder(USHORT flags);


/******************************************************************************
 *
 *  Function Name : ExtractAndProcessDvbContentList
 *  Description   : 
 *
 *  Params        :
 *  Returns       : none
 *
 ******************************************************************************/
void ExtractAndProcessDvbContentList(USHORT asyc_cl_session_id,
                                     UBYTE next_handle_indx,
                                     ContentListHandleCb callback);

/******************************************************************************
 *
 *  Function Name : ContentListMemoryLock
 *  Description   : Locks content list memory
 *
 *  Params        : [IN]  MEMORY_TAG response_tag
 *                  [OUT] void **ptr
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ContentListMemoryLock(MEMORY_TAG response_tag, void **ptr);

/******************************************************************************
 *
 *  Function Name : ContentListMemoryRelease
 *  Description   : Release content list memory
 *
 *  Params        : [IN]  MEMORY_TAG response_tag
 *  Returns       : none
 *
 ******************************************************************************/
void ContentListMemoryRelease(MEMORY_OBJECT *mem_block);

/******************************************************************************
 *
 *  Function Name : ContentListMemoryRequest
 *  Description   : 
 *
 *  Params        :
 *  Returns       : none
 *
 ******************************************************************************/
STATUS ContentListMemoryRequest(ULONG num_of_contents, MEMORY_OBJECT *mem_block);

/******************************************************************************
 *
 *  Function Name : CreateAsyncClSemaphore
 *  Description   : 
 *
 *  Params        : none
 *  Returns       : none
 *
 ******************************************************************************/
void CreateAsyncClSemaphore(void);

/******************************************************************************
 *
 *  Function Name : ValidateCListService
 *  Description   : Validates content list service
 *
 *  Params        : [In] const SERVICE_REF *service_ref,
 *                  [In] USHORT clist_session_id
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN ValidateCListService(const SERVICE_REF *service_ref, USHORT clist_session_id);


/******************************************************************************
 *
 *  Function Name : UpdateClSessionWithClResponse
 *  Description   : 
 *
 *  Params        : none
 *  Returns       : none
 *
 ******************************************************************************/
STATUS UpdateClSessionWithClResponse(USHORT session_id,MEMORY_OBJECT *resp_block,ULONG num_of_contents);

/******************************************************************************
 *
 *  Function Name : IncludeCurrentContent
 *  Description   : Whether to include current event or not
 *
 *  Params        : [In] USHORT flags
 *  Returns       : UBYTE present_following
 *
 ******************************************************************************/
UBYTE IncludeCurrentContent(USHORT flags);

/******************************************************************************
 *
 *  Function Name : MaskFilterContentLowerNibble
 *  Description   : Masks lower nibble of filter content if
 *                  OOB_EI_GL_FILTER_BY_CONTENT_NIBBLE_2 bit is set
 *
 *  Params        : [In] USHORT flags, UBYTE filter_content
 *  Returns       : UBYTE filter_content
 *
 ******************************************************************************/
UBYTE MaskFilterContentLowerNibble(USHORT flags, UBYTE filter_content);

/******************************************************************************
 *
 *  Function Name : ExtractClReqParamsFromClSession
 *  Description   : Releases the content list session
 *
 *  Params        : [IN] USHORT session_id
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ExtractClReqParamsFromClSession(CONTENT_LIST_REQUEST *req, 
                                       USHORT cl_session_id);

/******************************************************************************
 *
 *  Function Name : InitialiseContentListHandlers
 *  Description   : Initialises the handler list to NULL
 *
 *  Params        : none
 *  Returns       : none
 *
 ******************************************************************************/
void InitialiseContentListHandlers(void);


/******************************************************************************
 *
 *  Function Name : Dvb_ContentListRequest
 *  Description   : Content list request to dbman
 *
 *  Params        : [In] USHORT session_id,
 *                  [In] UBYTE next_handle_indx,
 *                  [In] ContentListHandleCb Cb
 *  Returns       : none
 *
 ******************************************************************************/
void Dvb_ContentListRequest(USHORT session_id,
                            UBYTE next_handle_indx,
                            ContentListHandleCb Cb);

/****************************************************************************
*
*  Function Name :  OIG_ContentListRequest   
*  Description   : Content list handler, which will get the content list from
*                  OIG
*  Parameters    : [In] USHORT cl_session_id, 
*                  [In] UBYTE next_handle_indx, 
*                  [In] ContentListHandleCb callback
*  Returns       : none
*    
*****************************************************************************/
void OIG_ContentListRequest(USHORT cl_session_id, 
                            UBYTE next_handle_indx, 
                            ContentListHandleCb callback);

#endif /* CONTENT_LIST_HEADER */

