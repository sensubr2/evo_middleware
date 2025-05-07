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
*  File Name           :  cdi_imagedecoderTask.c
*  Author              :  Sindhura
*  Originated          :
*
********************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -----------------------------------------------------------------------------
*  
*
*******************************************************************************/
#include "type.h"
#include "davinciapi.h"
#include "davinci2d.h"
#include "davinciconfig.h"
#include "ucos.h"
#include "coretask.h"
#include "api_ieng.h"
#include "asyncimagedecode.h"
#include "worker_thread_api.h"
#include "cdi_imagedecoderTask.h"

static void decodeImageUsingThread(void *params, int32_t paramsSize, int32_t requestID);
BOOLEAN isImagedecoderReentrant(AsyncImageRequestData* imageRequestData)
{
    BOOLEAN isSupported = FALSE;
    uint8_t *imageData = NULL;
    int32_t imageDataLen = 0;
    DavinciImageInfo imageInfo ={0};
    int32_t status = ERR_DAVINCI_OK;

    DBG((CVR_API, MOD_IMG,"Enter"));
    if(imageRequestData->type == RAW_IMAGE_DECODE_REQUEST)
    {
        imageData=imageRequestData->ImageData.rawImageData.data;      
        imageDataLen=imageRequestData->ImageData.rawImageData.length;
    }
    else if(imageRequestData->type == RESOURCE_IMAGE_DECODE_REQUEST)
    {
        imageData=imageRequestData->ImageData.resourceImageData.data;      
        imageDataLen=imageRequestData->ImageData.resourceImageData.length;
    }

    status = daVinci2D_GetImageInfo(imageData, imageDataLen, &imageInfo);
    if (status == ERR_DAVINCI_OK)
    {
        DBG((CVR_MJR, MOD_IMG,"Image Type = %d ",imageInfo.imageType));
        if(imageInfo.imageType == IMAGE_TYPE_PNG || imageInfo.imageType == IMAGE_TYPE_JPEG)
        {
            isSupported = TRUE;
        }
    }
    
    DBG((CVR_API, MOD_IMG,"Exit : isSupported = %d", isSupported));
    return isSupported;
} 

int32_t platform_queueImageDecoderTask(AsyncImageRequestData* imageRequestData,uint32_t *requestID)
{
    int32_t status = ERR_DAVINCI_OK;
    JOB_DESCRIPTION jd = {0};

    DBG((CVR_API, MOD_IMG,"Enter"));
    
    jd.job_type = JOB_TYPE_DECODE_IMAGE;
    jd.priority = imageRequestData->priority; /* Read it from app */
    jd.function = decodeImageUsingThread;
    
    jd.params = imageRequestData;
    jd.paramsSize = sizeof(*imageRequestData);

    *requestID =  WorkerThread_JobEnqueue(&jd);

    DBG((CVR_API, MOD_IMG,"Exit : Status = %d", status));
    return status;
}

static void decodeImageUsingThread(void *params, int32_t paramsSize, int32_t requestID) 
{
    int32_t rc = ERR_DAVINCI_FAILED;
    OS_STATUS osStatus = 0;
    PL_DECODE_IMAGE_STATUS decodeStatus = {0};
    DavinciCanvas *decodedCanvas = NULL;
    AsyncImageRequestData *imageDataParams = NULL;

    DBG((CVR_API, MOD_IMG, "Enter"));

    if(params == NULL)
    {
        DBG((CVR_ERR, MOD_IMG, "ERROR : Parameters are NULL"));
        return;
    }
    imageDataParams = (AsyncImageRequestData *)params;

    /* updating the failed status to be send in case of decoding failed*/
    decodeStatus.status = ERR_DAVINCI_FAILED;
    decodeStatus.requestID = requestID;
    decodeStatus.userID = imageDataParams->userID;

    /*Trying to move the threads created for image decode to CPU_0 */
    if(imageDataParams->type == RAW_IMAGE_DECODE_REQUEST)
    {
        rc = daVinci2D_CreateCanvasFromImageDataEx((uint8_t *)"DYNAMIC_MEMORY",
                      imageDataParams->ImageData.rawImageData.data,
                      imageDataParams->ImageData.rawImageData.length,
                      imageDataParams->ImageData.rawImageData.width,
                      imageDataParams->ImageData.rawImageData.height,
                      &decodedCanvas);
    }
    /* if the request comes for the resource id */
    else if(imageDataParams->type == RESOURCE_IMAGE_DECODE_REQUEST)
    {
        DavinciCacheImageData cacheImageData = {0};
        uint8_t canvasType[]= "DYNAMIC_MEMORY";
     
        cacheImageData.driverName = canvasType;
        cacheImageData.imageData = imageDataParams->ImageData.resourceImageData.data;
        cacheImageData.imageDataLen = imageDataParams->ImageData.resourceImageData.length;
        cacheImageData.cachePartitionID = imageDataParams->ImageData.resourceImageData.cachePartitionID;
        cacheImageData.imageType = imageDataParams->ImageData.resourceImageData.imageType;
		if(cacheImageData.imageType == DAVINCI_CACHE_IMAGE_TYPE_ID )
		{
			cacheImageData.cacheID = imageDataParams->ImageData.resourceImageData.cacheID;
		}
		else if(cacheImageData.imageType == DAVINCI_CACHE_IMAGE_TYPE_STRING)
		{
			cacheImageData.imageName = imageDataParams->ImageData.resourceImageData.URL;
		}
		else
		{
			DBG((CVR_ERR, MOD_CHE, "asyncImageDecoder_decodeHandler::invalid imageType %d (cacheID/URL)!!!\n", cacheImageData.imageType));		
			return;
		}
        cacheImageData.cachePriority = imageDataParams->ImageData.resourceImageData.cachePriority;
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
        DBG((CVR_FRQ, MOD_IMG, "DECODING success : Status = %d",decodeStatus.status));
    }
    else
    {
        DBG((CVR_ERR, MOD_IMG, "DECODING Failed"));
    }

    /*Sending image event to the application*/
    DBG((CVR_MJR, MOD_IMG, "Posting to App Queue for requestID = %d", decodeStatus.requestID));
    if ((osStatus = OSQPostPayload(imageDataParams->event_queue, 
                             EV_DRAW_IMAGE_ON_CANVAS_STATUS,
                             &decodeStatus, 
                             sizeof(decodeStatus))) != OS_NO_ERR)
    {
        DBG((CVR_ERR, MOD_IMG, "Posting to App Queue Failed"));             
    }
    else
    {
        DBG((CVR_FRQ, MOD_IMG, "Posting to App Queue Success"));
    }

    DBG((CVR_API, MOD_IMG, "Exit"));
    return;
}     


