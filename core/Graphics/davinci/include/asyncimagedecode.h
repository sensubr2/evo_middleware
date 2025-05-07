/* *****************************************************************************
*  Copyright (c) 2010  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  Task/Module Name    :  Graphics
*  File Name           :  asyncimagedecode.h
*  Description         :  Asynchronous image decoder header containing public 
*                         interfaces for image  decoding on canvas.
*  Author              :  Ruchi Gupta
*  Originated          :  
*
********************************************************************************
*
*  Last Modification
*-------------------------------------------------------------------------------
*  $Revision:   $$Author:     $$Date:     $
*
*******************************************************************************/
#ifndef ASYNCIMAGEDECODE_H_INCLUDED
#define ASYNCIMAGEDECODE_H_INCLUDED

/* Macro defining the Reference base for GFX events */
#define GFX_OFFSET                   0x54000000UL

/* Macro defining the async image decoding event */
#define ASYNC_IMAGE_DECODE_EVENT    (GFX_OFFSET + 700)

#ifndef DAVINCI_MAX_NO_OF_IMAGE_DECODE_REQUEST
/* Macro defining the max no of request that can be handle at a time
 * Please note that do not increase this value above 10 , before doing so
 * discuss with Architects as messge posting is done on the app task , if we
 * keep on increasing the value App queue will eventually get filled with the
 * callback notifications which may hold other imp notifications.
 */
#define DAVINCI_MAX_NO_OF_IMAGE_DECODE_REQUEST 17

#endif

typedef enum
{
    /* Macro defining the type of image decode request as raw */
    RAW_IMAGE_DECODE_REQUEST = 0,

    /* Macro defining the type of image decode request as resourced */     
    RESOURCE_IMAGE_DECODE_REQUEST = 1
}IMAGE_DECODE_REQUEST;


/*Below Enum will define the states of the decode request*/
typedef enum 
{
    /* To indicate that request is  not serviced yet */
    IMAGE_DECODE_REQUEST_AWAITING_SERVICE       = 1,
    /* decoding in progress */
    IMAGE_DECODE_REQUEST_DECODING_IN_PROGRESS   = 2,
    /* decoding done */
    IMAGE_DECODE_REQUEST_DECODED                = 3,
    /* decoding done but notification is yet to go */
    IMAGE_DECODE_REQUEST_NOTIFICATION_SCHEDULED = 4,
    /* notified application */
    IMAGE_DECODE_REQUEST_NOTIFIED               = 5,
    /* request has been cancelled by the user */
    IMAGE_DECODE_REQUEST_CANCELLED              = 6
}AsyncImageDecodeRequestState;


typedef struct
{
    int32_t  width;           /* Width of the canvas */
    int32_t  height;          /* Height of the canvas */
    uint8_t* data;            /* Image data */
    int32_t  length;          /* Image length */
}AsyncRawImageDecode;


typedef struct
{
    int32_t  width;              /* Width of the canvas */
    int32_t  height;             /* Height of the canvas */
    uint8_t* data;               /* Image data */
    int32_t  length;             /* Image length */
    uint32_t cachePriority;      /* Priority  for each canvas  consider while 
                                    disposal */
    uint32_t cachePartitionID;   /* The partition ID of cache from which memory 
                                    is consumed */
	DavincicacheImageType imageType;
	uint32_t  cacheID;		/* Unique ID representing an entry in the cache
								table corresponding to	the resource */
	uint8_t*	URL;		/* Unique URL representing an entry in the cache
								table corresponding to	the resource */
}AsyncResourceImageDecode;

typedef struct
{
    uint32_t type;      /* Indicate the  type stored in the union  
                         * For raw it should be RAW_IMAGE_DECODE_REQUEST
                         * Resource it should RESOURCE_IMAGE_DECODE_REQUEST */
                        /* enum representing state of the request */

    int32_t priority;   /* Priority for decoding the image */
    void *userID;       /* Image Tag provided by EPG which is used to 
                           identify the images */
   OS_EVENT *event_queue; /* post "EV_DRAW_IMAGE_ON_CANVAS_STATUS" event to this queue after decoding completes */						   	
    union
    {
        AsyncRawImageDecode       rawImageData;
        AsyncResourceImageDecode  resourceImageData;
    }ImageData;
}AsyncImageRequestData;

typedef struct
{
    AsyncImageDecodeRequestState  decodeState;
                        /* enum representing state of the request */
    AsyncImageRequestData requestData;
}AsyncImageRequest;

/*! \brief  holds payload of the status message(async image decode status) */
typedef struct pl_decode_image_status
{
    STATUS status;
    UBYTE  event_qualifier;
    DavinciCanvas *pCanvas;
    ULONG requestID;
    void *userID;
} PL_DECODE_IMAGE_STATUS;


/******************************************************************************
 *
 *  Function Name :asyncImageDecoder_createList()
 *  Description   :Routine will create a list which contains preallocated memory 
 *                 pointer and avilabaility status.
 *
 *  Parameters    :none
 *
 *  Changes       :
 *  Returns       :none
 *    
 ******************************************************************************/
void asyncImageDecoder_createList(void);

/******************************************************************************
 *
 *  Function Name :asyncImageDecoder_decode
 *  Description   :Routine will post message to gfx task to decode Image 
 *                 asynchronously on the canvas
 *
 *  Parameters    :imageRequestData - Pointer containing the data
 *                :requestID        - unique requestID 
 *
 *  Changes       :
 *  Returns       :OK    - successful
 *                 ERROR - failure
 *    
 ******************************************************************************/
int32_t asyncImageDecoder_decode(AsyncImageRequestData* imageRequestData,
                                uint32_t *requestID);


/*******************************************************************************
 *
 *  Function Name : asyncImageDecoder_decodeHandler
 *  Description   : This routine is called from GFXtask for asynchronous image 
 *                  decoding when ASYNC_IMAGE_DECODE_EVENT is received.Always it
 *                  works on the haed of the list. If the state of the 
 *                  corresponding request id is Cancelled , node will be deleted
 *                  and mesagge will not be posted.Otherwise the request will 
 *                  be decoded and the message will be posted to the application 
 *
 *  Parameters    : none
 *                        
 *  Changes       :
 *  Returns       : none
 *    
 ******************************************************************************/
void asyncImageDecoder_decodeHandler(void);


/*******************************************************************************
 *
 *  Function Name : asyncImageDecoder_cancel
 *  Description   : This function will cancel the request for image decoding 
 *
 *  Parameters    : requestID -Unique identifier for  the image decode request 
 *
 *  Changes       :
 *  Returns       : TRUE: if cancel is success
 *                : FALSE if
 *    
 ******************************************************************************/
BOOLEAN asyncImageDecoder_cancel(uint32_t requestID);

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
void asyncImageDecoder_createLock(void);

int32_t decodeImageUsingGfxTask(AsyncImageRequestData* imageRequestData, uint32_t *requestID);
    

#endif /* ASYNCIMAGEDECODE_H_INCLUDED */

