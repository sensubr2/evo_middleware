/*******************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  Project Name        :  Graphics
*  Task/Module Name    :  Async Image Decoding on canvas
*  File Name           :  asyncimagedecode.c
*  Author              :  RuchiG
*  Originated          :
*
********************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -----------------------------------------------------------------------------
*  
*
*******************************************************************************/

#include <string.h>
#include "type.h"
#include "davinciapi.h"
#include "davinci2d.h"
#include "davinciconfig.h"
#include "ucos.h"
#include "coretask.h"
#include "api_ieng.h"
#include "asyncimagedecode.h" /* asynchronuous image decoding on canvas */
#include "davinci_genericlist.h"
#include "davincirequest.h"
#include "cdi_imagedecoderTask.h"


extern OS_EVENT *GFX_EV_QUEUE;
extern STATUS GFXSendMessage(ULONG msg_event, void *payload, USHORT payload_size, 
                             OS_EVENT *queue);



/* Pointer containing head of the list*/
static DavinciRequestNode *f_requestListHead = NULL;

/* global array containing the requests */
static DavinciRequestList f_noOfRequest[DAVINCI_MAX_NO_OF_IMAGE_DECODE_REQUEST];

/* Semaphore to prevent updating the state of the imagedecode request 
 * simultaneously from app task and gfx taskprotect simultaneous 
 */
static OS_EVENT* f_asyncImageDecodeLock = NULL;

static void asyncImageDecoder_lock(void);
static void asyncImageDecoder_unLock(void);



/******************************************************************************
 *
 *  Function Name :asyncImageDecoder_decode()
 *  Description   :Routine will post message to gfx task to decode Image 
 *                 asynchronously on the canvas
 *
 *  Parameters    :imageRequestData - Pointer containing the decode request data
 *                :requestID        - unique requestID 
 *
 *  Changes       :
 *  Returns       :OK    - successful
 *                :ERROR - failure
 *    
 ******************************************************************************/
int32_t asyncImageDecoder_decode(AsyncImageRequestData* imageRequestData,
                                uint32_t *requestID)
{
    int32_t status = ERR_DAVINCI_OK;   
	DBG((CVR_API, MOD_IMG, "asyncImageDecoder_decode enter"));
#ifdef GRAPHICS_SMP_AFFINITY_MODEL
	if(isImagedecoderReentrant(imageRequestData))
	{
		status = platform_queueImageDecoderTask(imageRequestData,requestID);
	}
	else
#endif
	{
		status = decodeImageUsingGfxTask(imageRequestData,requestID);
	}
    DBG((CVR_API, MOD_IMG, "asyncImageDecoder_decode exit"));
    return status;
}

int32_t decodeImageUsingGfxTask(AsyncImageRequestData* imageRequestData, uint32_t *requestID)
{
	int32_t status = ERR_DAVINCI_OK;  

	DavinciRequestNode *pRequestNode = NULL;
	uint32_t tempRequestID = 0;
	AsyncImageRequest request = {0};
	AsyncImageRequest tempRequest = {0}; /* used only for  compiler initialistion*/
	static BOOLEAN listFlag = TRUE; /* Flag to check whether the request is coming 
							for the first time if first time create the list */

	DBG((CVR_API, MOD_IMG, "decodeImageUsingGfxTask enter \n"));

	if(listFlag == TRUE)
	{
		status = davinciRequest_createList(sizeof(AsyncImageRequest),
										 f_noOfRequest,
										 DAVINCI_MAX_NO_OF_IMAGE_DECODE_REQUEST, 
										 DAVINCI_ASYNCIMAGEDECODING_LIST);
		if(status != ERR_DAVINCI_OK)
		{
			DBG((CVR_ERR, MOD_IMG, "asyncImageDecoder_decode::davinciRequest_createList failed "));
			return status;
		}	 
		
		listFlag = FALSE;
	}	  

	pRequestNode = genericlist_createNode(DAVINCI_ASYNCIMAGEDECODING_LIST);
	if(NULL == pRequestNode)
	{	DBG((CVR_ERR, MOD_IMG, "asyncImageDecoder_decode::genericlist_createNode failed "));	
		return ERR_DAVINCI_FAILED;
	}

	tempRequestID = davinciRequest_getUniqueID();	 
	*requestID = tempRequestID;

	/* Initialisation with default values */
	*((AsyncImageRequest *)pRequestNode->data) = tempRequest;

	/* Copying data into the linked list node */
	request.requestData = *imageRequestData;
	request.decodeState = IMAGE_DECODE_REQUEST_AWAITING_SERVICE;

	memcpy(pRequestNode->data, &request, sizeof(AsyncImageRequest));

	/* update the requestid */
	pRequestNode->requestID = tempRequestID;
		  
	/* Append the Node in the linked List also.*/
	genericlist_append(&f_requestListHead, pRequestNode);	 
		
	/* Posting message to gfx task */
	status = GFXSendMessage(ASYNC_IMAGE_DECODE_EVENT, NULL, 0, GFX_EV_QUEUE);
	if(status != ERR_DAVINCI_OK)
	{
		DBG((CVR_ERR, MOD_IMG, "GFXSendMessage:: status-%d ", status));
	}
	DBG((CVR_API, MOD_IMG, "decodeImageUsingGfxTask exit \n"));
	return status;
}

/*******************************************************************************
 *
 *  Function Name : asyncImageDecoder_decodeHandler()
 *  Description   : This routine is called from GFXtask for asynchronous image 
 *                  decoding when ASYNC_IMAGE_DECODE_EVENT is received.It grabs
 *                  the state lock .Always it  works on the head of the list. 
 *                  the request will be decoded.Once decoding is completed node 
 *                  will be deleted message will be posted to the application .
 *                  And will release the semaphore.
 *
 *  Parameters    : none
 *                        
 *  Changes       : head of the list and also state of the request is updated 
 *  Returns       : void
 *    
 ******************************************************************************/
void asyncImageDecoder_decodeHandler(void)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    OS_STATUS osStatus = 0;
    PL_DECODE_IMAGE_STATUS decodeStatus ;
    DavinciCanvas *decodedCanvas = NULL;
    AsyncImageRequest *pTempData = NULL;

    DBG((CVR_API, MOD_IMG, "asyncImageDecoder_decodeHandler \n"));

    /* updating the failed status to be send in case of decoding failed*/
    decodeStatus.status = ERR_DAVINCI_FAILED;
    decodeStatus.requestID = 0;
    decodeStatus.pCanvas = NULL;

  
    /* provide the lock so that app task will not be able to update the state */
    asyncImageDecoder_lock();
    
    if(f_requestListHead == NULL)
    {
        asyncImageDecoder_unLock();        
        return;
    }

    genericlist_lock();
    pTempData = (AsyncImageRequest*)f_requestListHead->data;    
    pTempData->decodeState = IMAGE_DECODE_REQUEST_DECODING_IN_PROGRESS;
    genericlist_unlock();

    /* Update the requestID in the payload to be send  to App */
    decodeStatus.requestID = f_requestListHead->requestID;
    
    if(pTempData->requestData.type == RAW_IMAGE_DECODE_REQUEST)
    {
        rc = daVinci2D_CreateCanvasFromImageDataEx((uint8_t *)"DYNAMIC_MEMORY",
                           pTempData->requestData.ImageData.rawImageData.data,
                           pTempData->requestData.ImageData.rawImageData.length,
                           pTempData->requestData.ImageData.rawImageData.width,
                           pTempData->requestData.ImageData.rawImageData.height,
                           &decodedCanvas);
    }
    /* if the request comes for the resource id */
    else if(pTempData->requestData.type == RESOURCE_IMAGE_DECODE_REQUEST)
    {
        DavinciCacheImageData cacheImageData = {0};
		uint8_t canvasType[] = "DYNAMIC_MEMORY";
		
		cacheImageData.driverName = canvasType;
		cacheImageData.imageData = pTempData->requestData.ImageData.resourceImageData.data;
		cacheImageData.imageDataLen = pTempData->requestData.ImageData.resourceImageData.length;
		cacheImageData.cachePartitionID = pTempData->requestData.ImageData.resourceImageData.cachePartitionID;
		cacheImageData.imageType = pTempData->requestData.ImageData.resourceImageData.imageType;
		if(cacheImageData.imageType == DAVINCI_CACHE_IMAGE_TYPE_ID )
		{
			cacheImageData.cacheID = pTempData->requestData.ImageData.resourceImageData.cacheID;
		}
		else if(cacheImageData.imageType == DAVINCI_CACHE_IMAGE_TYPE_STRING)
		{
			cacheImageData.imageName = pTempData->requestData.ImageData.resourceImageData.URL;
		}
		else
		{
			DBG((CVR_ERR, MOD_CHE, "asyncImageDecoder_decodeHandler::invalid imageType %d (cacheID/URL)!!!\n", cacheImageData.imageType));		
			asyncImageDecoder_unLock(); 	   
			return;
		}
		cacheImageData.cachePriority = pTempData->requestData.ImageData.resourceImageData.cachePriority;
		cacheImageData.returnResult = &decodedCanvas;

		DBG((CVR_API, MOD_CHE, "cacheImageData.driverName = %s\n",cacheImageData.driverName));
		DBG((CVR_API, MOD_CHE, "cacheImageData.imageData = %d \n",cacheImageData.imageData));
		DBG((CVR_API, MOD_CHE, "cacheImageData.imageDataLen = %d\n",cacheImageData.imageDataLen));
		DBG((CVR_API, MOD_CHE, "cacheImageData.cachePartitionID = %d\n",cacheImageData.cachePartitionID));
		if(cacheImageData.imageType == DAVINCI_CACHE_IMAGE_TYPE_STRING )
		{
			DBG((CVR_API, MOD_CHE, "cacheImageData.URL = %s\n", cacheImageData.imageName));
		}
		else
		{
			DBG((CVR_API, MOD_CHE, "cacheImageData.cacheID = %d\n", cacheImageData.cacheID));
		}
		DBG((CVR_API, MOD_CHE, "cacheImageData.cachePriority = %d\n",cacheImageData.cachePriority));
		DBG((CVR_API, MOD_CHE, "cacheImageData.imageType = %d\n",cacheImageData.imageType));
		
		rc = daVinci2D_CreateCachedCanvasFromImageData(&cacheImageData);
    }    

    /* If decoding is sucess update the status */ 
    if(rc == ERR_DAVINCI_OK)
    {      
        decodeStatus.status = ERR_DAVINCI_OK;
        decodeStatus.pCanvas = decodedCanvas;
        genericlist_lock();
        pTempData->decodeState = IMAGE_DECODE_REQUEST_DECODED;
        genericlist_unlock();
        DBG((CVR_MJR, MOD_IMG, "asyncImageDecoder_decodeHandler::DECODING success \n"));
    
    }
    else
    {
        DBG((CVR_ERR, MOD_IMG, "asyncImageDecoder_decodeHandler::DECODING Failed \n"));
    }
	
	/* Decoding is done so update the state and delete the node */
	genericlist_lock();
    pTempData->decodeState = IMAGE_DECODE_REQUEST_NOTIFICATION_SCHEDULED;
    genericlist_unlock();
    genericlist_delete(&f_requestListHead, f_requestListHead,
                       DAVINCI_ASYNCIMAGEDECODING_LIST);

    /*Sending image event to the application*/
    DBG((CVR_API, MOD_IMG, " posting to app queue for requestID = %d \n", decodeStatus.requestID));
    if ((osStatus = OSQPostPayload(pTempData->requestData.event_queue, 
                                  EV_DRAW_IMAGE_ON_CANVAS_STATUS,
                                  &decodeStatus, 
                                  sizeof(decodeStatus))) != OS_NO_ERR)
    {
        DBG((CVR_ERR, MOD_IMG, "asyncImageDecoder_decodeHandler::posting Failed \n"));            
    }
    else
    {
       DBG((CVR_API, MOD_IMG, "asyncImageDecoder_decodeHandler::posting to app queue success \n"));
    }
    
    /* Release the lock */
    asyncImageDecoder_unLock();    
    
    
    DBG((CVR_API, MOD_IMG, "asyncImageDecoder_decodeHandler \n"));  
}

/*******************************************************************************
 *
 *  Function Name : asyncImageDecoder_cancel()
 *  Description   : This function will cancel the request for image decoding 
 *
 *  Parameters    : requestID - Unique identifier for  the image decode request 
 *
 *  Changes       : linked list and state is also updated.
 *  Returns       : TRUE: if cancel is success
 *                : FALSE if there is  any failure
 *    
 ******************************************************************************/
BOOLEAN  asyncImageDecoder_cancel(uint32_t requestID)
{
    BOOLEAN status = FALSE;
#ifndef GRAPHICS_SMP_AFFINITY_MODEL
    DavinciRequestNode *pCancelRequest = NULL;
    AsyncImageRequest  *pTempData     = NULL;

    DBG((CVR_API, MOD_IMG, "asyncImageDecoder_cancel \n"));

    /* Get the node address corresponding to the requestID */
    pCancelRequest = davinciRequest_getNodeAddressForID(requestID, 
                                              DAVINCI_ASYNCIMAGEDECODING_LIST);
    if (NULL == pCancelRequest)
    {
        DBG((CVR_ERR, MOD_IMG, "asyncImageDecodeCancel::Request ID not found \n"));
        status = TRUE;
    }

    else
    {
        genericlist_lock();
        pTempData = (AsyncImageRequest*)pCancelRequest->data;
        genericlist_unlock();
        
        if(pTempData->decodeState == IMAGE_DECODE_REQUEST_NOTIFICATION_SCHEDULED)
        {
            DBG((CVR_MJR, MOD_IMG, "asyncImageDecodeCancel:: notification is already scheduled \n"));
            status = TRUE;
        }

        else if(pTempData->decodeState == IMAGE_DECODE_REQUEST_CANCELLED)
        {
            DBG((CVR_MJR, MOD_IMG, "asyncImageDecodeCancel::Request is already cancelled \n"));
            status = FALSE;
        }     
        
        else if(pTempData->decodeState == IMAGE_DECODE_REQUEST_AWAITING_SERVICE)
        {
            genericlist_lock();
            pTempData->decodeState = IMAGE_DECODE_REQUEST_CANCELLED;
            genericlist_unlock();
            DBG((CVR_MJR, MOD_IMG, "asyncImageDecodeCancel:: deleting the node dor requestid = %d \n",requestID));
            genericlist_delete(&f_requestListHead, pCancelRequest, 
                               DAVINCI_ASYNCIMAGEDECODING_LIST);
            status = TRUE;
        }
        

        else if((pTempData->decodeState == IMAGE_DECODE_REQUEST_DECODING_IN_PROGRESS)
                || ((pTempData->decodeState == IMAGE_DECODE_REQUEST_DECODED)))
        {
            DBG((CVR_MJR, MOD_IMG, "asyncImageDecodeCancel:: marking te node as cancelled \n"));
            /* provide the lock so that gfx task will not be able to 
             * update the state 
             */
            asyncImageDecoder_lock();
            /* Mark the node as cancelled  */
            pTempData->decodeState = IMAGE_DECODE_REQUEST_CANCELLED;
            asyncImageDecoder_unLock();
            status = TRUE;
        }      
    }
#endif
    DBG((CVR_API, MOD_IMG, "asyncImageDecoder_cancel \n"));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : asyncImageDecoder_createLock()
 *  Description   : Initialises the semaphore which will prevent updating the 
 *                  state of the imagedecode request simultaneously from app 
 *                  task and gfx task
 *  Parameters    : None
 *  Returns       : nothing
 *
 ******************************************************************************/
void asyncImageDecoder_createLock(void)
{
    DBG((CVR_API, MOD_IMG, "asyncImageDecoder_createLock \n"));
        
    if(f_asyncImageDecodeLock == NULL)
    {
        f_asyncImageDecodeLock = OSSemCreate(1);
    }

   DBG((CVR_API, MOD_IMG, "asyncImageDecoder_createLock \n"));
}

/*******************************************************************************
 *
 *  Function Name : asyncImageDecoder_lock()
 *  Description   : This function will pend on the semaphore.
 *
 *  Parameters    : none
 *
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
static void asyncImageDecoder_lock(void)
{
    int32_t err = ERR_DAVINCI_FAILED;
    
    DBG((CVR_API, MOD_IMG, "asyncImageDecoder_lock \n"));
        
    OSSemPend(f_asyncImageDecodeLock, 0, (uint8_t *)&err);

    DBG((CVR_API, MOD_IMG, "asyncImageDecoder_lock \n"));
}

/*******************************************************************************
 *
 *  Function Name : asyncImageDecoder_unLock()
 *  Description   : This function post the semaphore
 *
 *  Parameters    : none
 *
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
static void asyncImageDecoder_unLock(void)
{
    DBG((CVR_API, MOD_IMG, "asyncImageDecoder_unLock \n"));    
    OSSemPost(f_asyncImageDecodeLock);
    DBG((CVR_API, MOD_IMG, "asyncImageDecoder_unLock \n"));
}


#if 0
static void asyncImageDecoder_dumpListData(DavinciRequestNode** pHead);

/*******************************************************************************
 *
 *  Function Name : asyncImageDecoder_dumpListData()
 *  Description   : This function will dump the linked list data
 *
 *
 *  Parameters    : pHead      -  Pointer containing the head of the list.
 *
 *  Changes       :
 *  Returns       : none 
 *
 ******************************************************************************/

static void asyncImageDecoder_dumpListData(DavinciRequestNode** pHead)
{
    DavinciRequestNode *pTempRequest = NULL;
    AsyncImageRequest *temp = NULL;
    
    DBG((CVR_API, MOD_IMG, "dumpListData"));        

    /* Assign the address of  List head to temporary pointer. */
    pTempRequest = *pHead;

    /* Condition to check the list empty or not.*/
    if (*pHead != NULL)
    {
        while (pTempRequest != NULL)
        {
            temp = (AsyncImageRequest *)pTempRequest->data;
            DBG((CVR_FRQ, MOD_IMG," RequestId %d: State %d: Type %d ", 
                    pTempRequest->requestID, temp->decodeState,
                    temp->requestData.type));
            DBG((CVR_FRQ, MOD_IMG," Width %d Height %d len = %d \n\n",
                temp->requestData.ImageData.rawImageData.height,
                temp->requestData.ImageData.rawImageData.width,
                temp->requestData.ImageData.rawImageData.length));
            pTempRequest = pTempRequest->next;
        }
    }
    
    DBG((CVR_API, MOD_IMG, "dumpListData \n"));
}
#endif
