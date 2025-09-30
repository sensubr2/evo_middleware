/*Include the following header to support the HTTP_MutexGet and HTTP_MutexSet. */
#include <http_int.h>

/* Internal definitions for HTTP Return Path */


/* Enum defining the state of a request */
typedef enum HTTP_RP_RequestState_t
{
  REQUEST_STATE_PENDING   = 1,
  REQUEST_STATE_ACTIVE    = 2,
  REQUEST_STATE_COMPLETED = 3,
  REQUEST_STATE_CANCELLED = 4
} HTTP_RP_RequestState_t;


/* Structure containing request handle and related information */
typedef struct HTTP_RP_requestInfo {
  HTTP_API_Handle_t            *handle;           /* Session handle */
  HTTP_API_RP_NotificationCB_t  httpRpCallback;   /* Callback function for asynchronous events */
  void                         *httpTag;          /* User data for callback */
  SYSTEMUTIL_DLIST_List_t       dataList;         /* List of received data chunks */
  SYSTEMUTIL_DLIST_List_t       headerList;       /* List of received headers */
  uint8_t                      *caField;          /* Security field received */
  uint8_t                      *postField;        /* Address of (clear) data to post, replaced by address to encrypted 
                                                     data during transfer, to be restored after transfer */
  HTTP_RP_RequestState_t        state;            /* State of the request */
  uint8_t                       encryptionFlags;  /* Encryption flags for request and response */
  uint8_t                       noCustomHeaders;  /* If there were no custom headers, there is a special action to do 
                                                     after removing security headers added before the transfer */
  uint8_t                       addedHeadersNb;   /* Number of security headers added */

} HTTP_RP_RequestInfo_t ;



/* Structure to store received data */
typedef struct HTTP_RP_data {
  char   *data;
  size_t  size;
} HTTP_RP_data_t ;

/* Structure to store received headers */
typedef HTTP_RP_data_t HTTP_RP_header_t;



/* One generic callback when data / header arrive, these values are used to handle
   the minor differences in the processing */
#define HTTP_RP_CB_TYPE_HEADER  0
#define HTTP_RP_CB_TYPE_DATA    1




/* Destroy all nodes of data or header list after freeing nodes' data,
   but do not destroy the list */
SYSTEM_STATUS HTTP_RP_DataListEmpty(SYSTEMUTIL_DLIST_List_t list);

/* Destroy all nodes of data or header list after freeing nodes' data,
   then destroy the list */
SYSTEM_STATUS HTTP_RP_DataListDestroy(SYSTEMUTIL_DLIST_List_t);

/* Process header list before destruction to free nodes' data */
void HTTP_RP_ProcessDataListToDestroyIt(SYSTEMUTIL_DLIST_List_t,
                                        SYSTEMUTIL_DLIST_ListNode_t,
                                        void *);

/* Function to execute on each node of a list of received data chunks to get their total size */
void HTTP_RP_ProcessListToGetDataLen (SYSTEMUTIL_DLIST_List_t,
                                      SYSTEMUTIL_DLIST_ListNode_t,
                                      void *);

/* Function to execute on each node of the list of received data chunks to reassemble them in a buffer */
void HTTP_RP_ProcessListToGetData (SYSTEMUTIL_DLIST_List_t,
                                   SYSTEMUTIL_DLIST_ListNode_t,
                                   void *);

/* Find a matching received header */
int32_t HTTP_RP_ProcessListToFindHeader (const void *, const void *);

/* Return pointer to struct containing header sent by AUS */
HTTP_RP_data_t *HTTP_RP_FindHeader(SYSTEMUTIL_DLIST_List_t, char * );


/* Get request info from request Handle */
SYSTEM_STATUS HTTP_RP_RequestInfoGet(HTTP_API_Handle_t *, HTTP_RP_RequestInfo_t **);

/* Associate request info to request Handle */
SYSTEM_STATUS HTTP_RP_RequestInfoSet(HTTP_API_Handle_t *, HTTP_RP_RequestInfo_t *);

/* Clean up a request info */
void HTTP_RP_RequestInfoCleanUp(HTTP_RP_RequestInfo_t  *);


/* Check if the request is a POST */
SYSTEM_STATUS HTTP_RP_RequestIsPost(HTTP_API_Handle_t *, uint32_t *);

/* Get pointer to data to post */
SYSTEM_STATUS HTTP_RP_PostfieldGet(HTTP_API_Handle_t *, char **);

/* Figure out how much data there is to post */
SYSTEM_STATUS HTTP_RP_PostSizeGet(HTTP_API_Handle_t *, size_t *);

/* Get Back Channel object associate to session handle */
SYSTEM_STATUS HTTP_RP_VgcObjectGet(HTTP_API_Handle_t *, VGC_RP_HANDLE *);

/* Associate Back Channel object with session handle */
SYSTEM_STATUS HTTP_RP_VgcObjectSet(HTTP_API_Handle_t *, VGC_RP_HANDLE);

/* Removes last node from non empty custom headers list and returns 0
   Returns -1 if list is empty */
int HTTP_RP_HeaderListRemoveLast(HTTP_API_Slist_t *);

/* Encrypt / sign sent data */
SYSTEM_STATUS HTTP_RP_EncryptOrSignData(HTTP_RP_RequestInfo_t *, uint32_t);

/* Decode / check received data */
SYSTEM_STATUS HTTP_RP_DecodeOrCheckData(HTTP_RP_RequestInfo_t *);

/* Add security headers */
SYSTEM_STATUS HTTP_RP_SecurityHeadersAdd(HTTP_RP_RequestInfo_t *);

/* CB to read CA headers coming from OLS */
size_t HTTP_RP_PerformWriteCbCaHeader(char *, size_t, size_t, void *);

/* Generic CB to read headers and data coming from OLS */
size_t HTTP_RP_PerformWriteCbGeneric(uint8_t , char *, size_t, size_t , void *);

/* CB to read data coming from OLS */
size_t HTTP_RP_PerformWriteCbHeader(char *, size_t, size_t, void *);

/* CB to read headers coming from OLS */
size_t HTTP_RP_PerformWriteCbData(char *, size_t, size_t, void *);

/* SYSTEMUTIL_DLIST_FindDataMatch_func_t for Request Info Handle */
int32_t HTTP_RP_RequestHldMatch (const void *data, const void *key);

/* SYSTEMUTIL_DLIST_FindDataMatch_func_t for Request Handle */
int32_t HTTP_RP_HldMatch (const void *data, const void *key);
