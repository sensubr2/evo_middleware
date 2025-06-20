/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  QR Code Module                                      *
*  File Name           :  qrcode.c                                            *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with QR code                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:                                                                 *
*                                                                             *
******************************************************************************/

/* Common Includes */
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apidev.h"


#include "apigui.h"
#include "api_dvci.h"

#include "qrcode.h"
#include "apiqrcode.h"

#ifdef SAFEC_LIB_SUPPORT
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* SAFEC_LIB_SUPPORT */

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) printf params; printf("\n");
    #define EPGE_ENTRY_DBG(params)  printf params; printf("\n");
    #define EPGE_ERROR_DBG(params) printf params; printf("\n");
    #define EPGE_EXIT_DBG(params) printf params; printf("\n");
    #define EPGE_FATAL_DBG(params) printf params; printf("\n");
#else
    #define EPGE_ENTRY_DBG(params)
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
    #define EPGE_EXIT_DBG(params)
    #define EPGE_FATAL_DBG(params)
#endif

#ifdef FEATURE_OPEN_APP_SUPPORT
/* Following configurations are required for generating the bitmap file */
#define BMP_FILE_SIGNATURE                 "BM"
#define BMP_FILE_SIGNATURE_SIZE            2
#define BMP_FILE_HEADER_SIZE               14
#define BMP_DIB_HEADER_SIZE                40
#define BMP_NUMBER_OF_PLANES_1             1
#define BMP_NUMBER_OF_PIXELS_PER_BYTE      8
#define BMP_MAX_PIXEL_PER_METER            5669  /* In General this value is used for big QR code which is 143 dpi = 5669 */
#define BMP_ARGB_WHITE_COLOR               (0xFFFFFFFF)
#define BMP_ARGB_BLACK_COLOR               (0xFF000000)
#define BMP_BITMASK_HEX_FF                 0xFF /* All bits of bytes are set */
#define BMP_BITMASK_HEX_80                 0x80 /* the first Bit of the byte is set */
#define BMP_QR_CODE_TMP_DIR                "/tmp/qr_code/"
#define BMP_QR_CODE_FILE_NAME_PRIFIX       "qr_code_"
#define BMP_FILE_EXT                       "bmp"

/* As per BMP standard the Width Scan Line should be Multiple of 4 bytes */
#define BMP_WIDTH_BOUNDARY_MULTIPLE_FACTOR       4

/* Unsigned  4 byte quantity. We need this for BITMAP Header, but not included in type.h*/
#ifndef UINT
#define UINT                               unsigned int
#endif

/*! \brief  Structure to support Standard BitMap File Header Info */
/* BITMAP File Header size of 14bytes*/
#pragma pack(1) /* This is required becuase bitmap header is of 14bytes size*/
typedef struct _BMP_FILE_HEADER
{
    UBYTE file_signature[BMP_FILE_SIGNATURE_SIZE];
    UINT file_size;
    UINT reserved;
    UINT file_offset_to_pixel_array;
} BMP_File_Header;

/*! \brief  Structure to support Standard BitMap Header Info */
/*(DIB)DEVICE_INDEPENDENT_BITMAP_Header size of 40bytes*/
typedef struct _DIB_HEADER
{
    UINT DIB_header_size;
    UINT width;
    UINT height;
    USHORT planes;
    USHORT bits_per_pixel;
    UINT compression;
    UINT image_size;
    UINT y_pixel_permeter;
    UINT x_pixel_permeter;
    UINT colors_in_pallette;
    UINT most_important_color;
} DIB_Header;

/*! \brief  Structure to support Standard BitMap Imgae */
/*(DIB)DEVICE_INDEPENDENT_BITMAP_Header size of 40bytes*/
typedef struct _BMP_FILE_IMAGE
{
    BMP_File_Header bmp_file_header;
    DIB_Header dib_header;
    UINT argb[PALETTE_MIN_SIZE];
} BMP_File_Image;

/* For given request type this will carry the Dimension Information */
typedef struct qr_code_req_info
{
    USHORT              qr_image_width;
    USHORT              qr_image_height;
} QR_CODE_DIMENSION_INFO;

static QR_CODE_DIMENSION_INFO f_qr_code_dim_info_list[MAX_NUM_QR_CODE_TYPES] = {0};

static QRCodeBmpTMSResponseHandler NotifyQRCodeBmpTMSResponseHandler[MAX_NUM_QR_CODE_TYPES] = {NULL};

#endif /*FEATURE_OPEN_APP_SUPPORT*/
static QRCodeBMResponseHandler NotifyQRCodeBMResponseHandler[MAX_NUM_QR_CODE_TYPES] = {NULL};

#ifdef FEATURE_OPEN_APP_SUPPORT
static STATUS QRCodeBitMapFileEventHandler(_in_ void *payload);
static STATUS QRCodeCreateBitMapFileFromImageData(_in_ QR_CODE_MW_REQ_TYPE request_type, _in_ BITMAP_IMAGE *bmp_image, _out_ UBYTE *bmp_file_uri, _in_out_ ULONG bmp_file_uri_len );
static STATUS GetBitMapImageFileURI(_out_ UBYTE *uri_info,_in_out_ ULONG *uri_len);
static STATUS ConvertNdsBppToStandardBpp(_in_ BPP nds_bpp, _out_ USHORT *std_bpp);
static STATUS UpdateColorTableInfo(_out_ UINT *argb_info);
static STATUS UpdateDIBHeaderinfo(_in_ BITMAP_IMAGE *bmp_image, _out_ DIB_Header *dib_header);
static STATUS GetPaddingByteCountForNdsPixelData(_in_ USHORT bmp_width,_out_ ULONG *padding_count);
static void ConvertNdsPixelFormatToStandardPixelFormat(_in_ UBYTE *nds_pixel_data,_in_  ULONG nds_pixel_data_size,_in_  ULONG bmp_width,
                                                                        _in_ ULONG padding,_out_ UBYTE *std_pixel_data,_out_ ULONG *std_pixel_data_size);
static STATUS ScaleBmpImage(ULONG src_width, ULONG src_height, UBYTE *src_pixel_data, ULONG src_pixel_data_size ,
                          ULONG *dst_width, ULONG *dst_height,UBYTE **dst_pixel_array, ULONG *dst_pixel_array_size);

#endif /* FEATURE_OPEN_APP_SUPPORT */

static STATUS QRCodeBitMapCanvasEventHandler(_in_ void *payload);
STATUS QRCODE_HandleQRCodeStatusEvents (_in_ ULONG event, _in_ void* payload);
static STATUS QRCodeStatusEvents(_in_ ULONG event, _in_ void* payload);
static STATUS NewBMImage(_in_ BITMAP_IMAGE **bm_image);
static void FreeBMImage(_in_ BITMAP_IMAGE *bm_image);
static STATUS ProcessQRCodeRequest(_in_ USHORT request_type, _in_ UBYTE* data, _in_ USHORT data_length);


void ENGAPIRegisterQRCodeBMResponseHandler(_in_ QRCodeBMResponseHandler handler,USHORT requestType)
{
    EPGE_ENTRY_DBG(("ENGAPIQRCodeRegisterQRCodeBMResponseHandler"));
    EPGE_DBG(("ENGAPIQRCodeRegisterQRCodeBMResponseHandler: Input - handler address = 0x%x", handler));
    NotifyQRCodeBMResponseHandler[requestType] = handler;
    EPGE_EXIT_DBG(("ENGAPIQRCodeRegisterQRCodeBMResponseHandler"));
}

void ENGAPIdRegisterQRCodeBMResponseHandler(_in_ QRCodeBMResponseHandler handler,USHORT requestType)
{
    EPGE_ENTRY_DBG(("ENGAPIdRegisterQRCodeBMResponseHandler"));
    EPGE_DBG(("ENGAPIdRegisterQRCodeBMResponseHandler: Input - handler address = 0x%x", handler));
    if(requestType == QR_CODE_MW_REQ_TYPE_UNDEFINED)
    {
        memset(NotifyQRCodeBMResponseHandler,NULL,sizeof(NotifyQRCodeBMResponseHandler));
    }
    else
    {
        NotifyQRCodeBMResponseHandler[requestType] = handler;
    }
    EPGE_EXIT_DBG(("ENGAPIdRegisterQRCodeBMResponseHandler"));
}

/* This function shall create a QR-Code for the given data */
STATUS ENGAPIRequestQRCode(_in_ USHORT request_type, _in_ UBYTE* data, _in_ USHORT data_length)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIRequestQRCode:"));

    if( ( NULL != data ) &&
        ( data_length > 0 ) )
    {
        status = ProcessQRCodeRequest(request_type, data, data_length);
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIRequestQRCode: invalid input parameter"));
    }

    EPGE_EXIT_DBG(("ENGAPIRequestQRCode: status = %d",status));
    return status;
}


static STATUS HandleQRCodeBitMapEvent(_in_ void *payload)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    return(QRCodeBitMapFileEventHandler(payload));
#else
    return(QRCodeBitMapCanvasEventHandler(payload));
#endif
}

/* This is existing logic where Canvas is created from QR-code BitMap event */
static STATUS QRCodeBitMapCanvasEventHandler(_in_ void *payload)
{
    STATUS status = OK;
    BITMAP_IMAGE *bm_image = NULL;
    DavinciCanvas *native_canvas = NULL;
    PL_QR_CODE_MSG *response_payload = payload;
    EPGE_ENTRY_DBG(("QRCodeBitMapCanvasEventHandler"));

    if (NULL != response_payload)
    {
        bm_image = (BITMAP_IMAGE *)response_payload->buffer;
        EPGE_DBG(("QRCodeBitMapCanvasEventHandler recieved response_payload->ret_status %d bm_image %x \n",
            response_payload->ret_status,bm_image));

        if (NULL != bm_image)
        {
            /* Create native canvas */
            if (OK == response_payload->ret_status)
            {
                status = APIDavinci_CreateCanvasFromImageData((UBYTE *)"DYNAMIC_MEMORY",
                    (UBYTE *)bm_image, QR_CODE_BM_DATA_MAX_SIZE, &native_canvas);

                if (OK != status)
                {
                    /* canvas creation failed, set qr code response status as ERROR */

                    response_payload->ret_status = ERROR;
                }
                EPGE_DBG(("QRCodeBitMapCanvasEventHandler: APIDavinci_CreateCanvasFromImageData: status = %d",status));
            }
            else/* throw error to EPG */
            {
                EPGE_DBG(("QRCodeBitMapCanvasEventHandler: Notify EPG with ERROR\n"));
                response_payload->ret_status = ERROR;
            }

            /* Free Bitmap Image memory */
            FreeBMImage(bm_image);
            if (NULL != NotifyQRCodeBMResponseHandler[response_payload->req_type])
            {
                EPGE_DBG(("QRCodeBitMapCanvasEventHandler: NotifyQRCodeBMResponseHandler"));
                NotifyQRCodeBMResponseHandler[response_payload->req_type](response_payload->ret_status,
                    response_payload->req_type, (ULONG)native_canvas);
            }
            else
            {
                EPGE_DBG(("QRCodeBitMapCanvasEventHandler: NotifyQRCodeBMResponseHandler is not registered!!!"));
            }
        }
    }

    EPGE_DBG(("QRCodeBitMapCanvasEventHandler: status = %d",status));

    return status;
}


/* This function shall make request to QR library to generate the QR-Code */
static STATUS ProcessQRCodeRequest(_in_ USHORT request_type, _in_ UBYTE* data, _in_ USHORT data_length)
{
    STATUS status = ERROR;
    BITMAP_IMAGE *bm_image = NULL;
    EPGE_ENTRY_DBG(("ENGAPIRequestQRCode:"));

    if(NULL != data)
    {
        /* Free this memory in QR code respose handler */
        status = NewBMImage(&bm_image);

        if (OK == status)
        {
            status = (STATUS)APIGenerateQRCodeImage(request_type, data, data_length, (UBYTE *)bm_image, QR_CODE_BM_DATA_MAX_SIZE, PALETTE_MIN_SIZE);

            if (OK != status)
            {
                EPGE_ERROR_DBG(("ENGAPIRequestQRCode: APICaGenerateQRCodeBM status = %d",status));
                FreeBMImage(bm_image);
            }
        }
    }

    EPGE_DBG(("ENGAPIRequestQRCode: status = %d",status));
    return status;
}


/* Main Handler for all the CA related events */
STATUS QRCODE_HandleQRCodeStatusEvents(_in_ ULONG event, _in_ void* payload)
{
    STATUS              status                  = OK            ;

    EPGE_ENTRY_DBG((" HandleQRCodeStatusEvents Handler"));
    EPGE_DBG((" HandleQRCodeStatusEvents Handler: event =  0x%X", event));

    status = QRCodeStatusEvents(event, payload);

    EPGE_DBG((" HandleQRCodeStatusEvents Status = %u", status));
    EPGE_EXIT_DBG((" HandleQRCodeStatusEvents "));
    return status;
}


static STATUS QRCodeStatusEvents(_in_ ULONG event, _in_ void* payload)
{
    STATUS status = ERROR ;
    EPGE_ENTRY_DBG(("QRCodeStatusEvents:"));

    switch(event)
    {
        case EV_QR_CODE_BITMAP_STATUS:
            status = HandleQRCodeBitMapEvent(payload);
        break;
        default:
            status = STATUS_CONTINUE;
        break;
    }
    EPGE_EXIT_DBG((" QRCodeStatusEvents "));
    return status;
}

static STATUS NewBMImage(_in_ BITMAP_IMAGE **bitmap_image)
{
    STATUS status = ERROR;
    BITMAP_IMAGE *bm_image = NULL;

    bm_image = (BITMAP_IMAGE *)APIMalloc(sizeof(BITMAP_IMAGE));
    if (bm_image != NULL)
    {
        bm_image->colour_map = (UBYTE *)APIMalloc(PALETTE_MIN_SIZE * sizeof(UBYTE));
        if (NULL != bm_image->colour_map)
        {
            bm_image->bm =(BITMAP *) APIMalloc(sizeof(BITMAP));
            if (NULL != bm_image->bm)
            {
                bm_image->bm->data = (UBYTE *)APIMalloc(QR_CODE_BM_DATA_MAX_SIZE);
                if(NULL != bm_image->bm->data)
                {
                    status = OK;
                    *bitmap_image = bm_image;
                }
                else
                {
                    EPGE_FATAL_DBG(("NewBMImage: APIMalloc Data Malloc operation failed!"));
                    APIFree(bm_image->bm);
                    bm_image->bm = NULL;
                    APIFree((UBYTE *)(bm_image->colour_map));
                    bm_image->colour_map = NULL;
                    APIFree(bm_image);
                    bm_image = NULL;
                }
            }
            else
            {
                EPGE_FATAL_DBG(("NewBMImage: BITMAP Malloc operation failed!"));
                APIFree((UBYTE *)(bm_image->colour_map));
                bm_image->colour_map = NULL;
                APIFree(bm_image);
                bm_image = NULL;
            }
        }
        else
        {
            EPGE_FATAL_DBG(("NewBMImage: colur_map Malloc operation failed!"));
            APIFree(bm_image);
            bm_image = NULL;
        }
    }
    else
    {
        EPGE_FATAL_DBG(("NewBMImage: BITMAP_IMAGE Malloc operation failed!"));
    }

    EPGE_DBG(("NewBMImage: status = %d",status));
    return status;
}

static void FreeBMImage(_in_ BITMAP_IMAGE *bm_image)
{
    if (NULL != bm_image)
    {
        if (NULL != bm_image->colour_map)
        {
            APIFree((UBYTE *)(bm_image->colour_map));
            bm_image->colour_map = NULL;
        }
        if (NULL != bm_image->bm)
        {
            if (NULL != bm_image->bm->data)
            {
                APIFree((UBYTE *)(bm_image->bm->data));
                bm_image->bm->data = NULL;
            }
            APIFree(bm_image->bm);
            bm_image->bm = NULL;
        }
        APIFree(bm_image);
        bm_image = NULL;
    }
}

#ifdef FEATURE_OPEN_APP_SUPPORT

/* This function will create bitmap file for QR-code BitMap event recieved from QR-LIBRARY*/
static STATUS QRCodeBitMapFileEventHandler(_in_ void *payload)
{
    STATUS status = OK;
    BITMAP_IMAGE *bmp_image = NULL;
    PL_QR_CODE_MSG *response_payload = payload;
    UBYTE *bmp_file_uri = NULL;
    ULONG bmp_file_uri_len = MAX_URI_LEN;

    EPGE_ENTRY_DBG(("QRCodeBitMapFileEventHandler"));

    if (NULL != response_payload)
    {
        bmp_image = (BITMAP_IMAGE *)response_payload->buffer;
        EPGE_DBG(("QRCodeBitMapFileEventHandler recieved response_payload->ret_status %d bmp_image %x \n",
                    response_payload->ret_status,bmp_image));

        if (NULL != bmp_image)
        {
            /* Create bmp file from response data*/
            if (OK == response_payload->ret_status)
            {
                if( (bmp_file_uri = (UBYTE *)APIMalloc(MAX_URI_LEN)) == NULL)
                {
                    response_payload->ret_status = ERROR;
                    status = ERROR;
                    EPGE_ERROR_DBG(("QRCodeBitMapFileEventHandler : APIMalloc for BMP file URI failed..!"));
                }
                else if( EOK != memset_s(bmp_file_uri,MAX_URI_LEN,0,MAX_URI_LEN) )
                {
                    response_payload->ret_status = ERROR;
                    status = ERROR;
                    EPGE_ERROR_DBG(("QRCodeBitMapFileEventHandler : memset_s failed..!"));
                }
                else if ( (status = QRCodeCreateBitMapFileFromImageData(response_payload->req_type, bmp_image, bmp_file_uri, bmp_file_uri_len) ) != OK )
                {
                    response_payload->ret_status = ERROR;
                    status = ERROR;
                    EPGE_ERROR_DBG(("QRCodeBitMapFileEventHandler : QRCodeCreateBitMapFileFromImageData failed..!"));
                }
                else
                {
                    /* QR image creation completed, qr code response status will be OK*/
                    EPGE_DBG(("QRCodeBitMapFileEventHandler: QRCodeCreateBitMapFileFromImageData: Success status = %d",status));
                }
            }
            else/* throw QR error creation to application */
            {
                EPGE_DBG(("QRCodeBitMapFileEventHandler: Notify application with ERROR\n"));
                response_payload->ret_status = ERROR;
            }

            /* Free Bitmap Image memory */
            FreeBMImage(bmp_image);
            if (NULL != NotifyQRCodeBmpTMSResponseHandler[response_payload->req_type])
            {
                EPGE_DBG(("QRCodeBitMapFileEventHandler: NotifyQRCodeBMResponseHandler"));
                NotifyQRCodeBmpTMSResponseHandler[response_payload->req_type](response_payload->ret_status,
                                            response_payload->req_type, bmp_file_uri);
            }
            else
            {
                EPGE_DBG(("QRCodeBitMapFileEventHandler: NotifyQRCodeBMResponseHandler is not registered!!!"));
            }

            /* Free URI memory */
            if(bmp_file_uri != NULL)/* Free The Memory */
            {
                APIFree((UBYTE *)(bmp_file_uri));
                bmp_file_uri = NULL;
            }
        }
        /* Reset the QR_code dimension information */
        f_qr_code_dim_info_list[response_payload->req_type].qr_image_height = 0;
        f_qr_code_dim_info_list[response_payload->req_type].qr_image_width = 0;
    }

    EPGE_DBG(("QRCodeBitMapFileEventHandler: status = %d",status));

    return status;
}

/* This function creates the bmp file from the BITMAP_IMAGE data.*/
static STATUS QRCodeCreateBitMapFileFromImageData(_in_ QR_CODE_MW_REQ_TYPE request_type, _in_ BITMAP_IMAGE *bmp_image, _out_ UBYTE *bmp_file_uri, _in_out_ ULONG bmp_file_uri_len )
{
    STATUS status = ERROR;
    BMP_File_Image *bmp_file_image = NULL;
    ULONG bmp_header_len = 0;
    ULONG pixel_array_size = 0;
    ULONG padding = 0;
    UBYTE *std_pixel_data = NULL;
    ULONG std_pixel_data_size = 0;
    ULONG dst_scale_width = 0;
    ULONG dst_scale_height = 0;
    ULONG pixel_data_to_write_size = 0;
    UBYTE *pixel_data_to_write = NULL;

    EPGE_ENTRY_DBG(("QRCodeCreateBitMapFileFromImageData:"));

    do
    {
        dst_scale_height = f_qr_code_dim_info_list[ request_type ].qr_image_height;
        dst_scale_width  = f_qr_code_dim_info_list[ request_type ].qr_image_width;

        bmp_header_len = sizeof(BMP_File_Image);
        if( (bmp_file_image = (BMP_File_Image *)APIMalloc(bmp_header_len)) == NULL)
        {
            EPGE_ERROR_DBG(("QRCodeCreateBitMapFileFromImageData : APIMalloc for BMP FILE header failed..!"));
            break;
        }
        else if(EOK != memset_s(bmp_file_image,bmp_header_len,0,bmp_header_len) )
        {
            EPGE_ERROR_DBG(("QRCodeCreateBitMapFileFromImageData : memset_s failed..!"));
            break;
        }
        /* This is to find the total length of the Pixel array generated by QR library */
        padding = (bmp_image->bm->width % BMP_NUMBER_OF_PIXELS_PER_BYTE) ? 1 : 0;
        pixel_array_size = ((bmp_image->bm->height-1) * (bmp_image->bm->width/BMP_NUMBER_OF_PIXELS_PER_BYTE + padding) ) +
                            ((bmp_image->bm->width-1)/BMP_NUMBER_OF_PIXELS_PER_BYTE) + 1;
        EPGE_DBG(("QRCodeCreateBmpFileFromImageData: pixel_array_size %d",pixel_array_size));

        /* Get the BitMap File Name */
        if( (status = GetBitMapImageFileURI(bmp_file_uri,&bmp_file_uri_len) ) == ERROR)
        {
            EPGE_ERROR_DBG(("QRCodeCreateBitMapFileFromImageData: GetBitMapImageFileURI status = %d",status));
            break;
        }
        else if(UpdateDIBHeaderinfo(bmp_image,&bmp_file_image->dib_header) == ERROR)
        {
            EPGE_ERROR_DBG(("QRCodeCreateBitMapFileFromImageData: UpdateDIBHeaderinfo status = %d",status));
            break;
        }
        else if(UpdateColorTableInfo(bmp_file_image->argb) == ERROR)
        {
            EPGE_ERROR_DBG(("QRCodeCreateBitMapFileFromImageData: UpdateColorTableInfo status = %d",status));
            break;
        }
        /* Update the file signature */
        memcpy_s( bmp_file_image->bmp_file_header.file_signature,BMP_FILE_SIGNATURE_SIZE,BMP_FILE_SIGNATURE,BMP_FILE_SIGNATURE_SIZE);

        /* Check If scaling of the Image required */
        if( ( dst_scale_width > bmp_file_image->dib_header.width ) ||
            ( dst_scale_height > bmp_file_image->dib_header.height ) )
        {
            EPGE_DBG(("QRCodeCreateBitMapFileFromImageData: Scalled Image Width [%d] & height [%d]", bmp_image->bm->width, bmp_image->bm->height));
            if( ScaleBmpImage( bmp_image->bm->width, bmp_image->bm->height, bmp_image->bm->data, pixel_array_size,
                                &dst_scale_width, &dst_scale_height, &std_pixel_data, &std_pixel_data_size) == OK )
            {
                bmp_file_image->dib_header.width = dst_scale_width;
                bmp_file_image->dib_header.height = dst_scale_height;
                pixel_data_to_write_size = std_pixel_data_size;
                pixel_data_to_write = std_pixel_data;
                EPGE_DBG(("QRCodeCreateBitMapFileFromImageData: Scalled Image Width [%d] & height [%d]", dst_scale_width, dst_scale_height));
                EPGE_DBG(("QRCodeCreateBitMapFileFromImageData: std_pixel_data_size  = %d", std_pixel_data_size));
            }
            else
            {
                EPGE_ERROR_DBG(("QRCodeCreateBmpFileFromImageData: Failed to scale the image std_pixel_data %X", std_pixel_data));
                /* Not breaking so that the actual unscaled image will be returned to application. Just a recovery method */
            }
        }

        /* If no scalling required or not able to scale the image, then try to return the unscaled Standard Bitmap itself */
        if(pixel_data_to_write_size == 0)
        {
            if( GetPaddingByteCountForNdsPixelData( bmp_file_image->dib_header.width, &padding ) != OK)
            {
                EPGE_ERROR_DBG(("QRCodeCreateBmpFileFromImageData: GetPaddingByteCountForNdsPixelData status = %d",status));
                break;
            }
            else if( padding > 0 ) /* In case if padding is require to convert to standard Bitmap format */
            {
                std_pixel_data_size = pixel_array_size + ( padding * bmp_file_image->dib_header.height);
                EPGE_DBG(("QRCodeCreateBmpFileFromImageData: std_pixel_data_size std_pixel_data_size [%d]",std_pixel_data_size));
                if( (std_pixel_data = (UBYTE *)APIMalloc( std_pixel_data_size ) ) == NULL)
                {
                    EPGE_ERROR_DBG(("QRCodeCreateBmpFileFromImageData : APIMalloc failed..!"));
                    break;
                }
                else if(EOK != memset_s( std_pixel_data, std_pixel_data_size, 0, std_pixel_data_size) )
                {
                    EPGE_ERROR_DBG(("QRCodeCreateBitMapFileFromImageData : memset_s failed..!"));
                    break;
                }
                ConvertNdsPixelFormatToStandardPixelFormat( bmp_image->bm->data, pixel_array_size,
                                                bmp_file_image->dib_header.width, padding, std_pixel_data, &std_pixel_data_size);
                pixel_data_to_write = std_pixel_data;
                pixel_data_to_write_size = std_pixel_data_size;
                EPGE_DBG(("QRCodeCreateBmpFileFromImageData: ConvertNdsPixelFormatToStandardPixelFormat completed...!"));
            }
            else /* In case  if padding is not required then put the pixel data to file as it is */
            {
                pixel_data_to_write = bmp_image->bm->data;
                pixel_data_to_write_size = pixel_array_size;
            }
        }
        /* Fill BMP file header Information */
        bmp_file_image->bmp_file_header.file_size = bmp_header_len + pixel_data_to_write_size;/* total size of the file including header and pixel data */
        bmp_file_image->bmp_file_header.file_offset_to_pixel_array = bmp_header_len;/* excluding the pixel data */
        bmp_file_image->dib_header.image_size = pixel_data_to_write_size;
        EPGE_DBG(("QRCodeCreateBmpFileFromImageData:bmp_file_image->dib_header.height %d", bmp_file_image->dib_header.height));
        EPGE_DBG(("QRCodeCreateBmpFileFromImageData:bmp_file_image->dib_header.width %d", bmp_file_image->dib_header.width));
        EPGE_DBG(("QRCodeCreateBitMapFileFromImageData: QR-Code BMP file pixel_array_size [%d]", pixel_data_to_write_size));
        EPGE_DBG(("QRCodeCreateBitMapFileFromImageData: QR-Code BMP file size [%d]", bmp_file_image->bmp_file_header.file_size));


        /* Put the BitMap header into the given path */
        if( (status = SYSTEMUIUTIL_PutImageData(bmp_file_uri,(UBYTE *)bmp_file_image, bmp_file_image->bmp_file_header.file_offset_to_pixel_array ) ) == ERROR)
        {
            EPGE_ERROR_DBG(("QRCodeCreateBitMapFileFromImageData: SYSTEMUIUTIL_PutImageData status = %d", status));
            break;
        }
        /* Append the BitMap pixel data into the given path */
        else if( (status = SYSTEMUIUTIL_AppendImageData(bmp_file_uri, pixel_data_to_write, pixel_data_to_write_size) ) == ERROR)
        {
            EPGE_ERROR_DBG(("QRCodeCreateBitMapFileFromImageData: SYSTEMUIUTIL_AppendImageData status = %d", status));
            break;
        }
        else
        {
            EPGE_DBG(("QRCodeCreateBitMapFileFromImageData: Created QR-Code BMP file at location [%s]", bmp_file_uri));
            status = OK;
        }
    }while(0);

    if(bmp_file_image != NULL)/* Free bmp file header Memory */
    {
        APIFree(bmp_file_image);
        bmp_file_image = NULL;
    }

    if(std_pixel_data != NULL)/* Free Standard Pixel Memory */
    {
        APIFree(std_pixel_data);
        std_pixel_data = NULL;
        pixel_data_to_write = NULL; /* this is to make sure twice the memroy is not freed */
    }
    if(pixel_data_to_write != NULL ) /* Avoid coverity warning */
    {
        APIFree(pixel_data_to_write);
        pixel_data_to_write = NULL;
    }

    EPGE_EXIT_DBG((" QRCodeCreateBitMapFileFromImageData "));
    return status;
}

/* This function creates the URI for qr-code bnp image */
static STATUS GetBitMapImageFileURI(_out_ UBYTE *uri_info,_in_out_ ULONG *uri_len)
{
    STATUS status = ERROR;
    static ULONG bmp_file_count = 0;
    UBYTE bmp_file_uri[MAX_URI_LEN] = {0};
    ULONG bmp_uri_len = 0;

    EPGE_ENTRY_DBG(("GetBitMapImageFileURI:"));
    do
    {
        /* Create Directory for the first time */
        if( (bmp_file_count == 0) && (mkdir(BMP_QR_CODE_TMP_DIR,0777)))
        {
            EPGE_ERROR_DBG(("GetBitMapImageFileURI: failed to create directory [%s]",BMP_QR_CODE_TMP_DIR));
            break;
        }
        bmp_uri_len = sprintf((char*)bmp_file_uri,"%s%s%d.%s",BMP_QR_CODE_TMP_DIR,BMP_QR_CODE_FILE_NAME_PRIFIX,bmp_file_count,BMP_FILE_EXT);
        bmp_file_count++; /* Increment the bmp image file count */

        if(bmp_uri_len <= *uri_len)
        {
            strcpy_s(uri_info,*uri_len,bmp_file_uri);
            *uri_len = bmp_uri_len;
            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("GetBitMapImageFileURI: failed to copy file URI = %d",status));
            break;
        }
    }
    while(0);
    EPGE_EXIT_DBG((" GetBitMapImageFileURI "));
    return status;
}

/* This function shall convert NDS BPP to Standard BPP as per the BMP specification*/
static STATUS ConvertNdsBppToStandardBpp(_in_ BPP nds_bpp, _out_ USHORT *std_bpp)
{
    STATUS status = OK;
    EPGE_ENTRY_DBG(("ConvertNdsBppToStandardBpp:"));

    switch(nds_bpp)
    {
        case BPP1:
            *std_bpp = 1;
        break;
        case BPP2:
            *std_bpp = 2;
        break;
        case BPP4:
            *std_bpp = 4;
        break;
        case BPP8:
            *std_bpp = 8;
        break;
        case BPP32:
            *std_bpp = 32;
        break;
        default:
            status = ERROR;
        break;
    }
    EPGE_EXIT_DBG((" ConvertNdsBppToStandardBpp "));
    return status;
}

/* This function shall updates the ARGB color table informaiton as per the BMP standard*/
static STATUS UpdateColorTableInfo(UINT *argb_info)
{
    STATUS status = OK;
    UBYTE indx = 0;
    /* initialised white in 0th index and black in 1st index */
    UINT argb[PALETTE_MIN_SIZE] = {BMP_ARGB_WHITE_COLOR, BMP_ARGB_BLACK_COLOR};

    EPGE_ENTRY_DBG(("UpdateColorTableInfo:"));

    for( indx = 0; indx < PALETTE_MIN_SIZE; indx ++ )
    {
        argb_info[indx] = argb[indx];
    }

    EPGE_EXIT_DBG((" UpdateColorTableInfo "));
    return status;
}

/* DIB => Device Independent BitMap Header information update.*/
static STATUS UpdateDIBHeaderinfo(BITMAP_IMAGE *bmp_image, DIB_Header *dib_header)
{
    STATUS status = OK;
    USHORT std_bpp = 0;

    EPGE_ENTRY_DBG(("UpdateDIBHeaderinfo:"));

    /* Create the DIB header info to put into the file */
    dib_header->DIB_header_size = BMP_DIB_HEADER_SIZE;
    dib_header->width = bmp_image->bm->width;
    dib_header->height = bmp_image->bm->height;
    dib_header->planes = BMP_NUMBER_OF_PLANES_1;
    dib_header->compression = bmp_image->bm->compression;
    dib_header->x_pixel_permeter = BMP_MAX_PIXEL_PER_METER;
    dib_header->y_pixel_permeter = BMP_MAX_PIXEL_PER_METER;
    dib_header->colors_in_pallette = PALETTE_MIN_SIZE;

    if((status = ConvertNdsBppToStandardBpp(bmp_image->bm->bits_per_pixel,&std_bpp) ) == ERROR)
    {
        EPGE_ERROR_DBG(("UpdateDIBHeaderinfo: ConvertNdsBppToStandardBpp status = %d",status));
        status = ERROR;
    }
    else
    {
        dib_header->bits_per_pixel = std_bpp;
    }

    EPGE_EXIT_DBG((" UpdateDIBHeaderinfo"));
    return status;
}

/* This Function shall provide the Number of Padding Bytes to be added as per
    the BMP standard in the Pixel Data In each of the Scanning Line(row) */
static STATUS GetPaddingByteCountForNdsPixelData(_in_ USHORT bmp_width,_out_ ULONG *padding_count)
{
    ULONG bmp_width_round_off = 0;
    STATUS status = OK;

    EPGE_DBG(("GetPaddingByteCountForNdsPixelData: called for bmp_width = %d",bmp_width));

    *padding_count = 0;
    /* bmp_width needs to be always multiple of 8 */
    bmp_width_round_off = bmp_width;
    if(bmp_width % BMP_NUMBER_OF_PIXELS_PER_BYTE)
    {
        bmp_width_round_off = (ULONG)(bmp_width + (BMP_NUMBER_OF_PIXELS_PER_BYTE - bmp_width % BMP_NUMBER_OF_PIXELS_PER_BYTE));
    }

    /* In BMP Pixel data, each row will be zero padded to the nearest 4-byte boundary as per standard */
    bmp_width_round_off = bmp_width_round_off/BMP_NUMBER_OF_PIXELS_PER_BYTE;
    if(bmp_width_round_off % BMP_WIDTH_BOUNDARY_MULTIPLE_FACTOR)
    {
        /* This will provide the number of bytes to be padded */
        *padding_count = (BMP_WIDTH_BOUNDARY_MULTIPLE_FACTOR - bmp_width_round_off % BMP_WIDTH_BOUNDARY_MULTIPLE_FACTOR);
    }
    EPGE_DBG(("GetPaddingByteCountForNdsPixelData: bmp_width[%d] *padding_count [%d] status = %d",bmp_width,*padding_count,status));

    return status;
}

/* In BMP Pixel data, each row should be zero padded to the 4-byte boundary as per BMP standard if width is not multiple of 4,
    i.e. if image has a width which is not divisible by four then the padding data need to added in each row to make it multiple of 4.
*/
static void ConvertNdsPixelFormatToStandardPixelFormat(_in_ UBYTE *nds_pixel_data,_in_  ULONG nds_pixel_data_size,_in_  ULONG bmp_width,
                                                                       _in_ ULONG padding,_out_ UBYTE *std_pixel_data,_out_ ULONG *std_pixel_data_size)
{
    ULONG pixel_indx = 0;
    ULONG std_pixel_data_indx = 0;
    ULONG bmp_width_byte_count = 0; /* this will be in Bytes */
    STATUS status = ERROR;

    /* bmp_width needs to be always multiple of 8 */
    if(bmp_width % BMP_NUMBER_OF_PIXELS_PER_BYTE)
    {
        bmp_width_byte_count = bmp_width + ( BMP_NUMBER_OF_PIXELS_PER_BYTE - ( bmp_width % BMP_NUMBER_OF_PIXELS_PER_BYTE ) );
    }
    else
    {
        bmp_width_byte_count = bmp_width;
    }
    bmp_width_byte_count = bmp_width_byte_count / BMP_NUMBER_OF_PIXELS_PER_BYTE;

    memset_s(std_pixel_data, *std_pixel_data_size, 0, *std_pixel_data_size);/* Since it is monochrome and 0 is white set the full Sandard Pixel data with it*/
    while( ( pixel_indx < nds_pixel_data_size ) &&
           ( std_pixel_data_indx < *std_pixel_data_size ) )
    {
        memcpy_s(std_pixel_data,*std_pixel_data_size,nds_pixel_data,bmp_width_byte_count);

        /* Increment the Source and Destination pixel arrary pointer and the length */
        nds_pixel_data += bmp_width_byte_count;
        std_pixel_data_indx += (bmp_width_byte_count + padding);

        /* Increment both width and padding byte since complete pixel data is set with 0
            No need to fill the pading space with any data */
        std_pixel_data += (bmp_width_byte_count + padding);
        pixel_indx += bmp_width_byte_count;
    }

    *std_pixel_data_size  = std_pixel_data_indx; /* total data copied */
    status = OK;

    EPGE_DBG(("ConvertNdsPixelFormatToStandardPixelFormat: nds_pixel_data_size[%d] *std_pixel_data_size [%d]",nds_pixel_data_size,*std_pixel_data_size));
    EPGE_DBG(("ConvertNdsPixelFormatToStandardPixelFormat: bmp_width[%d] *padding [%d] status = %d",bmp_width,padding,status));

    return;
}

/* This function shall scale the source Image to destination Image Size */
static STATUS ScaleBmpImage(ULONG src_width, ULONG src_height, UBYTE *src_pixel_data, ULONG src_pixel_data_size ,
                          ULONG *dst_width, ULONG *dst_height,UBYTE **dst_pixel_array, ULONG *dst_pixel_array_size)
{
    STATUS status = OK;
    ULONG bit_shift = 0;
    ULONG width_scale_factor = 0;
    ULONG height_scale_factor = 0;
    ULONG height_scaling_count = 0;
    ULONG dest_bit_index_pos = 0;
    ULONG dst_pixel_buff_idx = 0;
    ULONG dst_width_length = 0;
    ULONG dst_pixel_buff_start_idx = 0;
    ULONG bits_count = 0;
    ULONG remaining_bits_to_copy = 0;
    ULONG bytes_to_copy=0;
    UBYTE width_scale_value_array[BMP_NUMBER_OF_PIXELS_PER_BYTE] = {0};
    ULONG height_idx = 0;
    ULONG width_idx = 0;
    UBYTE *dst_pixel_data = NULL;
    ULONG dst_pixel_data_size = 0;
    ULONG prefix_row_padding = 0;
    ULONG postfix_row_padding = 0;
    ULONG nds_to_std_padding = 0;
    ULONG number_of_padding_bits = 0;
    ULONG original_src_width = 0;

    do
    {
        /* Source width has to be always multiple of 8 */
        /* This is required  to do since pixel array size will be in multiple of 8*/
        original_src_width = src_width;
        number_of_padding_bits = ( BMP_NUMBER_OF_PIXELS_PER_BYTE - ( src_width % BMP_NUMBER_OF_PIXELS_PER_BYTE ) );
        src_width = src_width + number_of_padding_bits;
        EPGE_DBG(("ScaleBmpImage: src_width of the generated pixel data: %d with Padding [%d]\n", src_width, number_of_padding_bits));

        /* Find the scaling factor for both width and height which is destination/source values */
        width_scale_factor = (*dst_width / src_width);
        height_scale_factor = (*dst_height / src_height);

        EPGE_DBG(("ScaleBmpImage: width_scale_factor : %d\n",width_scale_factor));
        EPGE_DBG(("ScaleBmpImage: height_scale_factor : %d\n",height_scale_factor));

        /* If both width and height scale factor is less than or equal to 1 No scaling required */
        if ( ( width_scale_factor <= 1 ) &&
             ( height_scale_factor <= 1 ) )
        {
            EPGE_ERROR_DBG(("ScaleBmpImage: No Scalling Required, Same Source width and height will fill the destination Image...!"));
            status = ERROR;
            break;
        }

        /* We shall restrict scalling max to ULONG value Not beyond this*/
        if (width_scale_factor > (sizeof(ULONG) * BMP_NUMBER_OF_PIXELS_PER_BYTE))
        {
            width_scale_factor = (sizeof(ULONG) * BMP_NUMBER_OF_PIXELS_PER_BYTE);
            EPGE_DBG(("ScaleBmpImage restricting width_scale_factor to : %d\n", width_scale_factor));
        }
        if (height_scale_factor > ( sizeof(ULONG) * BMP_NUMBER_OF_PIXELS_PER_BYTE ))
        {
            height_scale_factor = (sizeof(ULONG) * BMP_NUMBER_OF_PIXELS_PER_BYTE);
            EPGE_DBG(("ScaleBmpImage restricting height_scale_factor to : %d\n", height_scale_factor));
        }

        /* To keep QR as a Square image */
        if (height_scale_factor > width_scale_factor)
        {
            EPGE_DBG(("ScaleBmpImage restricting height_scale_factor from [%d] to : [%d] \n", height_scale_factor, width_scale_factor));
            height_scale_factor = width_scale_factor;
        }

        /* This is to create an array of Bits for mapping individual bit to scale factor */
        else if( EOK != memset_s(width_scale_value_array, BMP_NUMBER_OF_PIXELS_PER_BYTE, 0, BMP_NUMBER_OF_PIXELS_PER_BYTE) )
        {
            EPGE_ERROR_DBG(("QRCodeCreateBitMapFileFromImageData : memset_s failed..!"));
            break;
        }
        for (bit_shift = 0; bit_shift < width_scale_factor; bit_shift++)
        {
            width_scale_value_array[bit_shift/BMP_NUMBER_OF_PIXELS_PER_BYTE] |= ( BMP_BITMASK_HEX_80 >> ( bit_shift % BMP_NUMBER_OF_PIXELS_PER_BYTE ) );
        }

        /* Get Pixel array generated by QR library  in Bytes count */
        src_width = ( src_width / BMP_NUMBER_OF_PIXELS_PER_BYTE);
        EPGE_DBG(("ScaleBmpImage src_width : %d\n", src_width));

        if( number_of_padding_bits )/* if there are padding bits splt equaly in beginning and the end */
        {
            /* Half padding bits in the front */
            prefix_row_padding = ( number_of_padding_bits * width_scale_factor ) / 2;
            /* Half padding bits in the end. Also if it is odd then add one etxra bit */
            postfix_row_padding = prefix_row_padding + ( ( number_of_padding_bits * width_scale_factor ) % 2 );

            EPGE_DBG(("ScaleBmpImage: Prefix number of bits Padding [%d]\n", prefix_row_padding));
            EPGE_DBG(("ScaleBmpImage: Postfix number of bits Padding [%d]\n", postfix_row_padding));
        }

        /* Get the padding byte count which is required for NDS to standard Bitmap Conversion */
        nds_to_std_padding = 0;
        if( GetPaddingByteCountForNdsPixelData( ( width_scale_factor * src_width * BMP_NUMBER_OF_PIXELS_PER_BYTE ), &nds_to_std_padding ) != OK)
        {
            EPGE_ERROR_DBG(("ScaleBmpImage: GetPaddingByteCountForNdsPixelData status = %d",status));
            status = ERROR;
            break;
        }
        EPGE_DBG(("ScaleBmpImage: NDS to Standard Padding Bytes [%d]\n", nds_to_std_padding));

        /* This shall give the Size of the scaled Pixel array */
        dst_pixel_data_size = ( ( ( width_scale_factor * src_width ) + nds_to_std_padding ) *
                                 ( height_scale_factor * src_height ) );

        EPGE_DBG(("QRCodeCreateBmpFileFromImageData: std_pixel_data_size dst_pixel_data_size [%d]",dst_pixel_data_size));
        /* Allocate memory for the requested scaled dimension */
        if( (dst_pixel_data = (UBYTE *)APIMalloc(dst_pixel_data_size) ) == NULL)
        {
            EPGE_ERROR_DBG(("QRCodeCreateBmpFileFromImageData : APIMalloc failed..!"));
            break;
        }
        else if( EOK != memset_s(dst_pixel_data, dst_pixel_data_size, 0, dst_pixel_data_size ) )
        {
            EPGE_ERROR_DBG(("QRCodeCreateBitMapFileFromImageData : memset_s failed..!"));
            break;
        }

        /* Creation of new array by parsing the length and the width */
        for (height_idx = 0; height_idx < src_height; height_idx++)
        {
            dst_pixel_buff_start_idx = dst_pixel_buff_idx; /* This is needed for height scaling */
            dest_bit_index_pos = 0;/* Reset for the next row bit parsing.*/

            /* Check If Width scaling is required */
            if (width_scale_factor > 1)
            {
                /* padding in the beginning of the row */
                if (number_of_padding_bits)/* if there are padding bits split padding equaly in beginning and the end */
                {
                    dst_pixel_buff_idx += prefix_row_padding / BMP_NUMBER_OF_PIXELS_PER_BYTE; /* total bytes increment */
                    dest_bit_index_pos += prefix_row_padding % BMP_NUMBER_OF_PIXELS_PER_BYTE; /* total bits increment */
                }
                for (width_idx = 0; width_idx < src_width; width_idx++) /* Pass through the source rows of the image */
                {
                    /* Parse through the individual byte for scaling */
                    for (bits_count = 0; bits_count < BMP_NUMBER_OF_PIXELS_PER_BYTE; bits_count++)
                    {
                        if(number_of_padding_bits )/* if there are padding bits split padding equaly in beginning and the end */
                        {
                            /* Padding in the end of the row */
                            if ((width_idx == ( src_width - 1 )) &&
                                (bits_count  == ( original_src_width % BMP_NUMBER_OF_PIXELS_PER_BYTE )))
                            {
                                remaining_bits_to_copy = 0;
                                /* Check if number of bits space in the given byte is less than postfix_row_padding */
                                if (postfix_row_padding > (BMP_NUMBER_OF_PIXELS_PER_BYTE - dest_bit_index_pos))
                                {
                                    remaining_bits_to_copy = (postfix_row_padding - (BMP_NUMBER_OF_PIXELS_PER_BYTE - dest_bit_index_pos) );
                                    dst_pixel_buff_idx++; /* Point to next index to increment next free byte. */
                                    dst_pixel_buff_idx += remaining_bits_to_copy / BMP_NUMBER_OF_PIXELS_PER_BYTE;
                                    /* This will get the remaining bits only */
                                    remaining_bits_to_copy -= (remaining_bits_to_copy / BMP_NUMBER_OF_PIXELS_PER_BYTE) * BMP_NUMBER_OF_PIXELS_PER_BYTE;
                                    dest_bit_index_pos = remaining_bits_to_copy;/* Increment to the next copying bit position */
                                }
                                else
                                {
                                    /* just increment the bit position */
                                    dest_bit_index_pos += postfix_row_padding;
                                }
                                /* wrap around to next byte */
                                if (dest_bit_index_pos == BMP_NUMBER_OF_PIXELS_PER_BYTE)
                                {
                                    dst_pixel_buff_idx++; /* Point to next index to increment the Next Byte of data */
                                    dest_bit_index_pos = 0;
                                }
                                break; /* the padding bytes are filled break the inner for loop */
                            }
                        }
                        /* check wether the bit is set in the source array */
                        if (src_pixel_data[(src_width * height_idx) + width_idx] & ( BMP_BITMASK_HEX_80 >> bits_count ))
                        {
                            /* Scalling value crossing byte boundary value copy only from the bit position by right shifitng */
                            if (dest_bit_index_pos)
                            {
                                dst_pixel_data[dst_pixel_buff_idx] |= ( width_scale_value_array[0] >> dest_bit_index_pos );
                            }
                            else
                            {
                                /* Since dest_bit_index_pos is 0 copy the width_scale_value_array as it is */
                                dst_pixel_data[dst_pixel_buff_idx] = width_scale_value_array[0];
                            }
                            remaining_bits_to_copy = 0;
                            bytes_to_copy=0;
                            /* If number of bits copied is less than Width scale factor then increment and continue*/
                            if (width_scale_factor > (BMP_NUMBER_OF_PIXELS_PER_BYTE - dest_bit_index_pos ))
                            {
                                remaining_bits_to_copy = (width_scale_factor - (BMP_NUMBER_OF_PIXELS_PER_BYTE - dest_bit_index_pos) );
                                dst_pixel_buff_idx++; /* Point to next index to copy the Next Byte of data */
                            }
                            else
                            {
                                dest_bit_index_pos += width_scale_factor;
                                /* wrap around to next byte if bit position is equal to ppb */
                                if (dest_bit_index_pos == BMP_NUMBER_OF_PIXELS_PER_BYTE)
                                {
                                    dst_pixel_buff_idx++; /* Point to next index to increment the Next Byte of data */
                                    dest_bit_index_pos = 0;
                                }
                                continue;
                            }

                            /* Check is there some more bits/Bytes to copy */
                            if (remaining_bits_to_copy)
                            {
                                bytes_to_copy = remaining_bits_to_copy / BMP_NUMBER_OF_PIXELS_PER_BYTE;
                                if (bytes_to_copy)
                                {
                                    /* All bits of bytes will be set  since it is multiple of bytes*/
                                    if( EOK != memset_s(&dst_pixel_data[dst_pixel_buff_idx], bytes_to_copy, BMP_BITMASK_HEX_FF, bytes_to_copy ) )
                                    {
                                        EPGE_ERROR_DBG(("QRCodeCreateBitMapFileFromImageData : memset_s failed..!"));
                                        break;
                                    }
                                    dst_pixel_buff_idx += bytes_to_copy; /* Increment the memory */
                                    /* Still any more bits to copy */
                                    remaining_bits_to_copy -= bytes_to_copy * BMP_NUMBER_OF_PIXELS_PER_BYTE;
                                }

                                /* Check if there are Some more bits after copying bytes */
                                if (remaining_bits_to_copy)
                                {
                                    dst_pixel_data[dst_pixel_buff_idx] = (BMP_BITMASK_HEX_FF << (BMP_NUMBER_OF_PIXELS_PER_BYTE - remaining_bits_to_copy ));
                                    dest_bit_index_pos = remaining_bits_to_copy;
                                }
                                else /* No more bits to copy so reset the index bit posiiton */
                                {
                                    dest_bit_index_pos = 0;
                                }
                            }
                        }
                        else /* If the current bit is set to 0 */
                        {
                            remaining_bits_to_copy = 0;
                            /* Check if number of bits space in the given byte is less than Width scale factor */
                            if (width_scale_factor > (BMP_NUMBER_OF_PIXELS_PER_BYTE - dest_bit_index_pos))
                            {
                                remaining_bits_to_copy = (width_scale_factor - (BMP_NUMBER_OF_PIXELS_PER_BYTE - dest_bit_index_pos) );
                                dst_pixel_buff_idx++; /* Point to next index to increment next free byte. */
                                dst_pixel_buff_idx += remaining_bits_to_copy / BMP_NUMBER_OF_PIXELS_PER_BYTE;
                                /* This will get the remaining bits only */
                                remaining_bits_to_copy -= (remaining_bits_to_copy / BMP_NUMBER_OF_PIXELS_PER_BYTE) * BMP_NUMBER_OF_PIXELS_PER_BYTE;
                                dest_bit_index_pos = remaining_bits_to_copy;/* Increment to the next copying bit position */
                            }
                            else
                            {
                                /* just increment the bit position */
                                dest_bit_index_pos += width_scale_factor;
                            }
                            /* wrap around to next byte */
                            if (dest_bit_index_pos == BMP_NUMBER_OF_PIXELS_PER_BYTE)
                            {
                                dst_pixel_buff_idx++; /* Point to next index to increment the Next Byte of data */
                                dest_bit_index_pos = 0;
                            }
                        }
                     }
                }
            }
            else/* Since width scale factor is same as source just copy the row data */
            {
                if( ( dst_pixel_buff_idx + src_width ) > dst_pixel_data_size)/* going beyond allocated memory space */
                {
                    EPGE_ERROR_DBG(("ScaleBmpImage: Destination Pixel memcpy going beyond allocated memory: required [%d] - Allocated [%d]...!",
                                      ( dst_pixel_buff_idx + src_width ), dst_pixel_data_size));
                    status = ERROR; /* This is an error case since complete scaling can't be completed */
                    break;
                }
                else
                {
                    memcpy_s(&dst_pixel_data[dst_pixel_buff_idx], src_width, &src_pixel_data[( src_width * height_idx )], src_width);
                    dst_pixel_buff_idx += src_width;
                }
            }

            /* Increment the Number of Byets of padding required to meet the Standard BitMap row width */
            dst_pixel_buff_idx += nds_to_std_padding;

            /* Since one row is generated so start from next index replicating the
               same row length by Copying each row to do height scaling*/
            if (height_scale_factor > 1)
            {
                dst_width_length = dst_pixel_buff_idx - dst_pixel_buff_start_idx;
                /* Since One row is already generated start from the second row copying */
                for (height_scaling_count = 1; height_scaling_count < height_scale_factor; height_scaling_count++)
                {
                    memcpy_s(&dst_pixel_data[dst_pixel_buff_idx], dst_width_length, &dst_pixel_data[dst_pixel_buff_start_idx], dst_width_length);
                    dst_pixel_buff_start_idx = dst_pixel_buff_idx;
                    dst_pixel_buff_idx += dst_width_length;
                }
            }
            /* The destination Index should be always less than the total memory allocated for destination pixel array */
            if (dst_pixel_buff_idx > dst_pixel_data_size)
            {
                EPGE_ERROR_DBG(("ScaleBmpImage: Destination Pixel Array going beyond allocated memory: required [%d] - Allocated [%d]...!",
                                  dst_pixel_buff_idx, dst_pixel_data_size));
                status = ERROR; /* This is an error case since complete scaling can't be completed */
                break;
            }
        }
        EPGE_ERROR_DBG(("ScaleBmpImage: Parsing and scaling Completed.....!"));
        EPGE_ERROR_DBG(("ScaleBmpImage: dst_pixel_buff_idx = %d dst_pixel_data_size = %d\n",dst_pixel_buff_idx,dst_pixel_data_size));

        /* If parsing was successfull then copy the data */
        if ( status == OK )
        {
            *dst_pixel_array_size = dst_pixel_buff_idx; /* Copy the actual Length of the generated Pixel Data */
            *dst_pixel_array = dst_pixel_data;/* return the address of the copied data */

            /* return the actual width and height of the generated image */
            *dst_width = width_scale_factor * src_width * BMP_NUMBER_OF_PIXELS_PER_BYTE;
            *dst_height = height_scale_factor * src_height;

            EPGE_DBG(("ScaleBmpImage: Generated pixel data size  = %d",dst_pixel_data_size));
            EPGE_DBG(("ScaleBmpImage: Generated image width   = %d",*dst_width));
            EPGE_DBG(("ScaleBmpImage: Generated image height    = %d",*dst_height));
        }
        else
        {
            if(dst_pixel_data != NULL)/* Free dst_pixel_data Memory */
            {
                APIFree(dst_pixel_data);
                dst_pixel_data = NULL;
            }
            EPGE_ERROR_DBG(("ScaleBmpImage: scaling failed status %d",status));
            break;
        }
    }while(0);

    /* Free dst_pixel_data Memory if return status is not OK */
    if( (status != OK) &&
        (dst_pixel_data != NULL))
    {
        APIFree(dst_pixel_data);
        dst_pixel_data = NULL;
    }

    EPGE_EXIT_DBG((" ScaleBmpImage status %d", status));
    return status;
}

/* This function will alow TMS to register for the QR-Code response events */
void ENGAPIRegisterQRCodeBmpTMSResponseHandler(_in_ QRCodeBmpTMSResponseHandler handler,_in_ USHORT request_type)
{
    EPGE_ENTRY_DBG(("ENGAPIRegisterQRCodeBmpTMSResponseHandler"));
    EPGE_DBG(("ENGAPIRegisterQRCodeBmpTMSResponseHandler: Input - handler address = 0x%x", handler));
    NotifyQRCodeBmpTMSResponseHandler[request_type] = handler;
    EPGE_EXIT_DBG(("ENGAPIRegisterQRCodeBmpTMSResponseHandler"));
}

/* This function will alow TMS to de-register from the QR-Code response events */
void ENGAPIDeRegisterQRCodeBmpTMSResponseHandler(_in_ QRCodeBmpTMSResponseHandler handler,_in_ USHORT request_type)
{
    EPGE_ENTRY_DBG(("ENGAPIDeRegisterQRCodeBmpTMSResponseHandler"));
    EPGE_DBG(("ENGAPIDeRegisterQRCodeBmpTMSResponseHandler: Input - handler address = 0x%x", handler));
    if(request_type == QR_CODE_MW_REQ_TYPE_UNDEFINED)
    {
        memset_s(NotifyQRCodeBmpTMSResponseHandler,sizeof(NotifyQRCodeBmpTMSResponseHandler),0,sizeof(NotifyQRCodeBmpTMSResponseHandler));
    }
    else
    {
        NotifyQRCodeBmpTMSResponseHandler[request_type] = handler;
    }
    EPGE_EXIT_DBG(("ENGAPIDeRegisterQRCodeBmpTMSResponseHandler"));
}

/* This function will allow caller to delete the QR code image which was generated */
STATUS ENGAPIDeleteQRCode(_in_ UBYTE* qr_file_name, _in_ USHORT qr_file_name_length)
{
    STATUS status = ERROR;
    UBYTE bmp_file_uri[MAX_URI_LEN] = {0};
    ULONG bmp_uri_len = 0;

    EPGE_ENTRY_DBG(("ENGAPIDeleteQRCode:"));

    if( ( NULL != qr_file_name ) &&
        ( qr_file_name_length > 0 ) )
    {
        bmp_uri_len = sprintf((char*)bmp_file_uri,"%s%s",BMP_QR_CODE_TMP_DIR,qr_file_name);
        if( ( bmp_uri_len > 0 ) &&
            ( remove(bmp_file_uri) == 0 ) )
        {
            EPGE_DBG(("ENGAPIDeleteQRCode: QR file [%s] deleted successfully.",bmp_file_uri));
            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIDeleteQRCode: failed to delete QR file [%s] length [%d]",bmp_file_uri,bmp_uri_len));
        }
    }

    EPGE_EXIT_DBG(("ENGAPIDeleteQRCode: status = %d",status));
    return status;
}

STATUS ENGAPIRequestQRCodeEx(_in_ QRCODE_REQUEST_PARAM *qr_code_req_param)
{
    STATUS status = ERROR;
    USHORT list_idx = 0;
    EPGE_ENTRY_DBG(("ENGAPIRequestQRCodeEx:"));

    do
    {
        if( ( qr_code_req_param == NULL ) || ( qr_code_req_param->data_payload == NULL ) ||
             ( qr_code_req_param->data_length <= 0 ) )
        {
            EPGE_ERROR_DBG(("ENGAPIRequestQRCode: invalid input parameter"));
            status = ILLEGAL_PARAMETER;
            break;
        }

        /* Update the list with dimension informaiton  */
        if( ( qr_code_req_param->image_width > 0 ) ||
            ( qr_code_req_param->image_height > 0 ) )
        {
            f_qr_code_dim_info_list[qr_code_req_param->request_type ].qr_image_height = qr_code_req_param->image_height;
            f_qr_code_dim_info_list[qr_code_req_param->request_type ].qr_image_width = qr_code_req_param->image_width;
            EPGE_DBG(("ENGAPIRequestQRCodeEx: Requested QR Dimensions height [%d] width [%d]", qr_code_req_param->image_height, qr_code_req_param->image_width));
        }

         /* Call Process QR code to generate the QR-Code */
        if ( ( status = ProcessQRCodeRequest(qr_code_req_param->request_type , qr_code_req_param->data_payload,
                        qr_code_req_param->data_length) ) != OK )
        {
            EPGE_ERROR_DBG(("ENGAPIRequestQRCodeEx: ProcessQRCodeRequest call failed status = %d", status));
            break;
        }
    }while(0);

    EPGE_EXIT_DBG(("ENGAPIRequestQRCodeEx: status = %d",status));
    return status;
}


#endif /* FEATURE_OPEN_APP_SUPPORT */
