/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core
*  Task/Module Name    :    qrcode
*  File Name           :    apiqrcode.c
*  Author              :
*  Originated          :    11/01/2018
*
*  Description         :    This file contains the routines related to qr code.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/*lint -e760 -e766 -e830 */
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

#include "xtvtypes.h"
#include "xt_t048.h"

/* HDI includes */
#include "hditype.h"
#include "hdivideo.h"
#include "hdiscart.h"
#include "hdifront.h"
#include "hdidemux.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apievent.h"
#include "api_cmm.h"


#include "apisienq.h"
#include "apicontext.h"
#include "apiprov.h"
#include "apigui.h"
#include "coretask.h"


#include "apiqrcode.h"
#include "qr.h"
#include "qrenum.h"
#include "qrevent.h"
#include "qrlog.h"

static STATUS ValidateInputParams(QR_CODE_MW_REQ_TYPE req_type, UBYTE* data,USHORT data_length,UBYTE *bm_image_buff,ULONG data_size,UBYTE palette_size);
static STATUS GetPaletteColorIndex(ULONG argb, ULONG *pallete_idx);
STATUS QRCode_BitmapImageFormation( UBYTE *qr_code_data, ULONG bm_buff_size, UBYTE *bm_data );
extern  OS_EVENT *QR_CODE_EV_QUEUE;


/***************************************************************************************************
*
*  Function Name : APIGenerateQRCodeImage
*
****************************************************************************************************/
/*!
*  \brief               Called by the Application to generate the QR Code bitmap data.
*                       APP should allocate the memory for each and every member of
*                       the BITMAP_IMAGE structure pointer and should pass it as
*                       UBYTE* pointer.
*  \param[in]           *req_type      QR Code generate request information type.
*  \param[in]           *data          Buffer containing the data for generating the iamge.
*  \param[in]           data_length    Lenght of the input data.
*  \param[in]           *bm_image_buff  Buffer for the bitmap image.
*  \param[in]           image_buff_size      Size of image buffer allocated by application.
*  \param[in]           palette_size   Size of the palette
*
*  \return              OK
*                       NOT_OK
****************************************************************************************************/
STATUS APIGenerateQRCodeImage
                            (QR_CODE_MW_REQ_TYPE req_type,
                             UBYTE* data,
                             USHORT data_length,
                             UBYTE *bm_image_buff,
                             ULONG image_buff_size,
                             UBYTE palette_size)
{
    UBYTE option_number = 0;
    BOOLEAN flag = FALSE;
    STATUS status = NOT_OK;
    QR_PL_QR_CODE_MSG qr_code_payload;
    MEMORY_TAG payload_tag = NULL;
    UBYTE* uri_data=NULL;
    QR_LOG_FN_ENTRY(("APIGenerateQRCodeImage"));

    do
    {
        /* Validate the input parameters */
        status = ValidateInputParams(req_type, data, data_length,
                                   bm_image_buff, image_buff_size, palette_size);
        if(OK != status)
        {
            QR_LOG_ERROR(("ValidateInputParams failed status = %d", status));
            break;
        }
        QR_LOG_INFO(("req_type = %d data_length = %d image_buff_size = %d palette_size = %d", req_type,data_length,image_buff_size,palette_size));

        /* request memory to copy QR data requested from application. */
        uri_data = (UBYTE *)APIMalloc((data_length+1));
        if(uri_data == NULL)
        {
            QR_LOG_ERROR(("APIMalloc failed to allocate memory"));
            status = NOT_OK;
            break;
        }

        /* Copy the data into the memory */
        memset(uri_data,0,data_length);
        memcpy(uri_data,data,data_length);
        
        uri_data[data_length] = '\0';

        /* memset the payload */
        memset(&qr_code_payload, 0, sizeof(PL_QR_CODE_MSG));

        /* Filling the qr_code_payload */
        qr_code_payload.buffer         = bm_image_buff;
        qr_code_payload.data_size      = image_buff_size;
        qr_code_payload.palette_size   = palette_size;
        qr_code_payload.req_type       = req_type;
        qr_code_payload.payload_length = data_length;
        qr_code_payload.payload_tag = (void *)uri_data;

        if((status = OSQEasyPost((void*) &qr_code_payload, sizeof(QR_PL_QR_CODE_MSG),
            QR_CODE_EV_QUEUE, APP_TASK, QR_CODE_TASK, EV_GENERATE_QR_CODE_BITMAP)) != OK)
        {
            QR_LOG_ERROR(("OSQEasyPost failed status = %d", status));
            APIFree(uri_data);
            break;
        }
    } while(flag);

    QR_LOG_FN_EXIT(("exit status = %d", status));

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : ValidateInputParams
 *  Description   : This function validates the input parameters.
 *                  APP should allocate the memory for each and every member of
 *                  the BITMAP_IMAGE structure pointer and should pass it as
 *                  UBYTE* pointer.
 *
 *  \param[in]           *req_type      QR Code generate request information type.
 *  \param[in]           *data          Buffer containing the data for generating the iamge.
 *  \param[in]           data_length    Lenght of the input data.
 *  \param[in]           *bm_image_buff  Buffer for the bitmap image.
 *  \param[in]           image_buff_size      Size of image buffer allocated by application.
 *  \param[in]           palette_size   Size of the palette
 *
 *  Changes       :
 *
 *  Returns       : STATUS
 *                  OK
 *                  NOT_OK
 ******************************************************************************/
static STATUS ValidateInputParams(QR_CODE_MW_REQ_TYPE req_type,
                                          UBYTE* data,
                                          USHORT data_length,
                                          UBYTE *bm_image_buff,
                                          ULONG data_size,
                                          UBYTE palette_size)
{
    BOOLEAN loop_flag = FALSE;
    STATUS status = NOT_OK;
    BITMAP_IMAGE *bm_image = NULL;

    QR_LOG_FN_ENTRY(("entry"));

    do
    {
        if((QR_CODE_MW_REQ_TYPE_UNDEFINED  >= req_type) ||
           (QR_CODE_MW_REQ_TYPE_MAX_VALUE  <= req_type))
        {
            QR_LOG_FATAL(("Invalid request type : %d", req_type));
            break;
        }
        if( (data == NULL) ||
            (data_length == 0 ))
        {
            QR_LOG_FATAL(("data pointer is NULL || data_lenght is 0"));
            break;
        }

        /* Check for the NULL */
        if(NULL == bm_image_buff)
        {
            QR_LOG_FATAL(("bm_image_buff is NULL"));
            break;
        }



       /* typecast bm_image_buff to BITMAP_IMAGE */
        bm_image = (BITMAP_IMAGE *) (void *) bm_image_buff;

        /* Check whether bm_image->bm is NULL
         * If it is NULL return NOT_OK
         */
        if (NULL == bm_image->bm)
        {
            QR_LOG_FATAL(("bm_image->bm is NULL"));

            break;
        }

        /* Check whether bm_image->bm->data is NULL
         * If it is NULL return NOT_OK
         */
        if (NULL == bm_image->bm->data)
        {
            QR_LOG_FATAL(("bm_image->bm->data is NULL"));
            break;
        }

        /* Check whether bm_image->colour_map is NULL
         * If it is NULL return NOT_OK
         */
        if(NULL == bm_image->colour_map)
        {
            QR_LOG_FATAL(("bm_image->colour_map is NULL"));
            break;
        }

        /* Check that application has allocated required amount of memory
         * This should be minimum of 1K
        */

        if(QR_CODE_BM_DATA_MAX_SIZE > data_size)
        {
            QR_LOG_FATAL(("Insufficient memory data_size : %ld", data_size));
            break;
        }

        /* Check palette size is valid or not */
        if(PALETTE_MIN_SIZE > palette_size)
        {
            QR_LOG_FATAL(("Insufficient memory for palette palette_size : %d",
                    palette_size));
            break;
        }

        status = OK;

    } while(loop_flag);

    QR_LOG_FN_EXIT(("exit status : %d", status));

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : QRCodePrepareBitMap
 *  Description   : This function populates the bitmap image.
 *
 *  Parameters    : [in]  UBYTE *qr_code_data  - array which has qr code data
 *                  [out] UBYTE *bm_buffer     - bitmap data buffer
 *                  [in]  ULONG bm_buff_size   - size of the bitmap data buffer
 *                  [in]  UBYTE palette_size   - size of the palette
 *
 *  Changes       :
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS QRCodePrepareBitMap(UBYTE *qr_code_data, UBYTE *bm_buffer,
                                ULONG bm_buff_size, UBYTE palette_size)
{
    UBYTE indx = 0;
    BOOLEAN loop_flag  = FALSE;
    STATUS status = OK;
    /* initialised white in 0th index and black 1st index */
    ULONG argb[PALETTE_MIN_SIZE] = {ARGB_WHITE_COLOR, ARGB_BLACK_COLOR};
    MEMORY_TAG handle = NULL;
    ULONG *pallete_idx = NULL;
    UBYTE *pallete = NULL;
    UBYTE *p_buffer = NULL;
    UBYTE *bm_data = NULL;
    BITMAP_IMAGE *qr_code_bm = (BITMAP_IMAGE *)(void *)bm_buffer;

    QR_LOG_FN_ENTRY(("entry"));

    do
    {
        /* Fill the height and width of the bitmap image
         * First byte of the byte_array is the height and width
         * For QR code image height and width are same as it is square image
         */
        qr_code_bm->bm->width  = qr_code_data[0];
        qr_code_bm->bm->height = qr_code_data[0];
        bm_data = (UBYTE *)qr_code_bm->bm->data;
        memset((void *)bm_data, 0, bm_buff_size);

        /* formulate and copy the bitmap data provided by Verifier to bitmap
           data in BITMAP structure */
        status = QRCode_BitmapImageFormation(qr_code_data, bm_buff_size, bm_data);
        if(OK != status)
        {
            QR_LOG_ERROR(("QRCode_ConvertByteArrayToBitArray failed status = %d",status));
            break;
        }

        /* Fill the BITMAP_IMAGE header */
        qr_code_bm->prefix_type = BITMAP_IMAGE_NDS_PREFIX_TYPE;

        qr_code_bm->bitmap_type = BITMAP_IMAGE_NDS_BITMAP_TYPE;

        qr_code_bm->scale = SF_1_1;

        p_buffer = (UBYTE *)APIMalloc(palette_size * sizeof(ULONG));
        /* Allocate the memory for pallete_idx */
        if(p_buffer == NULL)
        {
            QR_LOG_ERROR(("MemoryRequest failed status = %d", status));
            break;
        }

        pallete_idx = (ULONG *)p_buffer;

        /* memset the pallete_idx */
        memset(pallete_idx,0,(palette_size * sizeof(ULONG)));
        /* Get the system palette index for all required colors */
        for(indx = 0;(indx < palette_size && status == OK); indx ++)
        {
            status = GetPaletteColorIndex(argb[indx], (ULONG *)&pallete_idx[indx]);
        }

        if(OK != status)
        {
            QR_LOG_ERROR(("GetPaletteColorIndex index : %d, failed status : %d",indx, status));
            break;
        }

        /* Assign the address of colour map to palette */
        pallete = (UBYTE *)qr_code_bm->colour_map;

        pallete[0] = (UBYTE)pallete_idx[0];
        pallete[1] = (UBYTE)pallete_idx[1];

        /* Bitmap image, Bits Per Pixels value is 1 */
        qr_code_bm->bm->bits_per_pixel = BPP1;
        /* Compression is none */
        qr_code_bm->bm->compression = BMP_CMPR_NONE;
    }while(loop_flag);

    /* Free the memory allocated for pallete_idx */
    if(NULL != p_buffer)
    {
        APIFree(p_buffer);
    }

    QR_LOG_FN_EXIT(("exit status : %d", status));

    return (status);
}
//#define QR_CODE_GENERATOR_PROFILING
/*******************************************************************************
 *
 *  Function Name : ActionCreateQRCodeBitmap
 *  Description   : This function populates the QR Code bitmap image from the
 *                  data received from the verifier. Data received from the
 *                  verifier will be in byte format. This needs to be converted
 *                  into bit format. This function sends EV_QR_CODE_BITMAP_STATUS
 *                  event to APP with the payload of type PL_QR_CODE_MSG.
 *                  If the re_status is OK then only APP has to use the bitmap
 *                  image data populated by this function.
 *
 *  Parameters    : [in] void *msg - This is the msg which comes to task
 *                  from APP task. APIGenerateQRCodeBM() sends event
 *                  EV_GENERATE_QR_CODE_BITMAP to QRTask with the payload of type
 *                  QR_PL_QR_CODE_MSG.
 *
 *  Changes       :
 *
 *  Returns       : none
 *
 ******************************************************************************/
void ActionCreateQRCodeBitmap(void *payload)
{
    STATUS status = NOT_OK;
    BOOLEAN loop_flag = FALSE;
    MEMORY_TAG qr_encoded_data_tag = NULL;
    ULONG output_data_size = MAX_QR_CODE_DATA_SIZE;
    UBYTE *request_info  = NULL;
    UBYTE *qr_data = NULL;
    hint_t hint;
    hint_t hint_res;
    PL_QR_CODE_MSG app_qr_code_payload = {NULL, QR_CODE_MW_REQ_TYPE_UNDEFINED, NOT_OK};
    QR_PL_QR_CODE_MSG *qr_bm_info = NULL;

#ifdef QR_CODE_GENERATOR_PROFILING
    ULONG QRTimeVar = 0;
    ULONG QR_CreationReqStartTime = 0;
    QR_CreationReqStartTime = OSTimeGet();
#endif

    QR_LOG_FN_ENTRY(("entry"));

    do
    {
        if(NULL == payload)
        {
            QR_LOG_ERROR(("qr_data is NULL"));
            break;
        }
        qr_bm_info = (QR_PL_QR_CODE_MSG *)payload;

        /* poulating the payload
         * This is required if do while breaks before reaching
         * actual creation of payload. If it breaks also we should post the
         * event with payload, and payload's buffer should have the address
         * of the buffer passed by APP. This will be useful to APP to free the
         * memory.
         */
        app_qr_code_payload.buffer     = qr_bm_info->buffer;
        app_qr_code_payload.req_type   = qr_bm_info->req_type;
        app_qr_code_payload.ret_status = NOT_OK;

        /* allocate 2K of byte array, this byte array address is given to QR library
         * to fill the QR encoded data.
         */
        qr_data = (UBYTE *)APIMalloc(MAX_QR_CODE_DATA_SIZE);
        if(qr_data == NULL)
        {
            QR_LOG_ERROR(("APIMalloc request failed status"));
            status = NOT_OK;
            break;
        }

        memset((void *)qr_data, 0, MAX_QR_CODE_DATA_SIZE);

        request_info = (UBYTE *)qr_bm_info->payload_tag;

        memset((void *)&hint,0,sizeof(hint_t));
        memset((void *)&hint_res,0,sizeof(hint_t));

        hint.useVer = 1;/* Instructing to use the version. the version value can come from client config if required */
#ifdef QR_CODE_GENERATOR_PROFILING
        QRTimeVar = OSTimeGet();
#endif

        hint_res = QR(hint, request_info,(ULONG)qr_bm_info->payload_length, (int)(output_data_size-1), &qr_data[1]);
        /* Fill the first byte with the width/height information */
        qr_data[0]=VERSIZE(hint_res);
#ifdef QR_CODE_GENERATOR_PROFILING
        QR_LOG_INFO(("[PROFILE] QR library took = %u Ticks", (OSTimeGet()-QRTimeVar)));
#endif

        QR_LOG_INFO(("QR Library return Status %d\n",hint_res.valid));
        QR_LOG_INFO(("QR Library returned Version %d\n",hint_res.ver));
        QR_LOG_INFO(("QR Library Used Version [useVer] %d\n",hint_res.useVer));
        QR_LOG_INFO(("QR Library returned ecc [ecc] %d\n",hint_res.ecc));
        QR_LOG_INFO(("QR Library returned Width x Height = %d X %d \n",qr_data[0],qr_data[0]));


        /* formulate and copy the bitmap data provided by QR Library to bitmap
           data in BITMAP structure */
#ifdef QR_CODE_GENERATOR_PROFILING
        QRTimeVar = OSTimeGet();
#endif
        status = (STATUS)QRCodePrepareBitMap(qr_data,
                                                  qr_bm_info->buffer,
                                                  qr_bm_info->data_size,
                                                  qr_bm_info->palette_size);
#ifdef QR_CODE_GENERATOR_PROFILING
         QR_LOG_INFO(("[PROFILE] QRCodePrepareBitMap is taking = %u Ticks", (OSTimeGet()-QRTimeVar)));
#endif
        if(OK != status)
        {
            QR_LOG_ERROR(("PrepareQRCodeBitMap failed status : %d", status));
            status = NOT_OK;
            break;
        }
    }while(loop_flag);

    /* update the status inofrmatin */
    app_qr_code_payload.ret_status = status;

    /* Send EV_QR_CODE_BITMAP_STATUS event to APP */
    status = OSQEasyPostDlyLoop( (void *) &app_qr_code_payload, sizeof(PL_QR_CODE_MSG),
        APP_EV_QUEUE, QR_CODE_TASK, APP_TASK, EV_QR_CODE_BITMAP_STATUS,
        QR_API_WAIT_TICKS, QR_API_TRY_TIMES );

    QR_LOG_INFO(("Posting EV_QR_CODE_BITMAP_STATUS  to application app_qr_code_payload.ret_status = %d", app_qr_code_payload.ret_status));

#ifdef QR_CODE_GENERATOR_PROFILING
      QR_LOG_INFO(("[PROFILE] total time taken = %u Ticks", (OSTimeGet()-QR_CreationReqStartTime)));
#endif
    /* If qr_encoded_data_tag is not null we need to consider releasing it */
    if(NULL != qr_data)
    {
        APIFree(qr_data);
    }

    /* In case of uri data tag which is used also needs to be released */
    if(qr_bm_info->payload_tag != NULL)
    {
        APIFree(qr_bm_info->payload_tag );
    }

    if(OK!= status )
    {
        QR_LOG_ERROR(("OSQEasyPostDlyLoop failed status : %d", status));
    }

    QR_LOG_FN_EXIT(("exit status : %d, ", status));

}

/*******************************************************************************
 *
 *  Function Name : GetPaletteColorIndex
 *  Description   : This function is used to get the system palette index of
 *                  any color by passing the corresponding argb value
 *
 *  Parameters    : [in]  ULONG argb         - argb value of the required color
                    [out] ULONG *pallete_idx - index of the color in the palette
 *
 *  Changes       :
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS GetPaletteColorIndex(ULONG argb, ULONG *pallete_idx)
{
    STATUS status = NOT_OK;

    QR_LOG_FN_ENTRY(("entry"));

    /* Get the system palette index by giving the argb value */
    status = (STATUS)APIDavinci_GetGlobalPaletteIndexForColor(
                                            argb, pallete_idx);

    QR_LOG_FN_EXIT(("exit status : %d"));
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : QRCode_BitmapImageFormation
 *  Description   : This function forms the bitmap data.
 *
 *  Parameters    : [in]  UBYTE *qr_code_data - array of qr code data
                    [in]  ULONG bm_buff_size  - size of the bitmap data buffer
                    [out] UBYTE *bm_data      - array of the data where each pixel
                                                is represented by 1 bit
 *
 *  Changes       :
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS QRCode_BitmapImageFormation( UBYTE *qr_code_data,
                                   ULONG bm_buff_size,
                                   UBYTE *bm_data )
{
    const UBYTE black = 1;
    const UBYTE white = 0;
    UBYTE color = 0;
    UBYTE shift = NUM_OF_BITS_PER_PIXEL - 1;
    STATUS status = OK;
    USHORT padding = 0;
    USHORT bm_width = 0;
    ULONG y = 0;
    ULONG x = 0;
    ULONG jjdx = 0;
    ULONG indx = 0;
    ULONG bm_idx = 0;
    UBYTE *ptr = NULL;

    QR_LOG_FN_ENTRY(("entry"));

    /* Get the bitmap width, first byte specifies the width */
    bm_width = qr_code_data[0];

    padding = (bm_width % NUM_OF_BITS_PER_PIXEL) ? 1 : 0;

    /* points to the QR Code Data, 0th index is width/height and
     * 1st index onwards qr code data will start */
    ptr = &qr_code_data[1];

    /* check whether we have enough memory for bitmap data */
    if (bm_buff_size <= ((bm_width * bm_width) / NUM_OF_BITS_PER_PIXEL))
    {
        QR_LOG_FATAL((" Insufficient Memory, bm_buff_size =%d required memory is greater than %d bm_width = %d",bm_buff_size,((bm_width * bm_width) / NUM_OF_BITS_PER_PIXEL),bm_width));
        status = NOT_OK;
        return (status);
    }
    for (x = 0; x < bm_width; x++)
    {
        for (y = 0; y < bm_width; y++)
        {
            jjdx = (bm_width - y) - 1;
            indx = (((bm_width - x) - 1) * ((bm_width >> 3) + ((bm_width & 7) ? 1 : 0))) + (jjdx >> 3);

            color = (ptr[indx] & (1 << (jjdx & 7))) != 0 ? black : white;
            /* pixel color:  1 = black, 0 = white */
            if (color == black)
            {
                bm_idx = (y * (bm_width/NUM_OF_BITS_PER_PIXEL + padding) ) + (x/NUM_OF_BITS_PER_PIXEL);
                bm_data[bm_idx] |= (UBYTE)(color << (shift - (x % NUM_OF_BITS_PER_PIXEL)));
            }
        }
    }

    QR_LOG_FN_EXIT(("exit status : %d", status));
    return status;
}

