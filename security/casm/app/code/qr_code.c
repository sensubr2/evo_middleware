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
*  Project Name        :    CASM
*  Task/Module Name    :    CA Interface Task
*  File Name           :    qr_code.c
*  Author              :    Goutam Hegde
*  Originated          :    11/02/2013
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
/* API includes */
#include "apitype.h"
#include "apigui.h"
#include "apicagen.h"
#include "apixdbg.h"
#include "apicaprv.h"

#include "ndstypes.h"

#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */

/* Intermodule includes */
#include "ca_core.h"
#include "_n3t008.h"
#include "n3t009.h"
#include "coredbg.h"
#include "casm_ev.h"
#include "caoshndl.h"

#include "cappv.h"
#include "cappvopt.h"
/* Intra module includes */
#include "qr_code.h"
/*lint +e760 +e766 +e830 */

extern GCA_STATUS GetOptionSetIndex(const DVB_EVENT_REF * event_ref, int * set_index);
extern STATUS DV2_GetPaletteIndex(ULONG argb, ULONG *palette_index);

/*******************************************************************************
 *
 *  Function Name : QRCode_ValidateInputParams
 *  Description   : This function validates the input parameters.
 *                  APP should allocate the memory for each and every member of
 *                  the BITMAP_IMAGE structure pointer and should pass it as
 *                  UBYTE* pointer.
 *
 *  Parameters    : [in]  *req_info      QR Code request informtions with request type.
 *                  [in]  *bm_image_buff Buffer for the bit map image.
 *                  [in]  data_size      Size of bitmap buffer allocated by application.
 *                  [in]  palette_size   Size of the palette
 *
 *  Changes       :
 *
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS QRCode_ValidateInputParams(QR_CODE_REQ_INFO *req_info,
                             UBYTE *bm_image_buff, ULONG data_size,
                             UBYTE palette_size)
{
    GCA_STATUS   status     = NOT_OK;
    BOOLEAN      loop_flag  = FALSE;
    BITMAP_IMAGE *bm_image  = NULL;

    CASM_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "QRCode_ValidateInputParams", "entry"));

    do
    {
        /* NULL validation for req_info */
        if(NULL == req_info)
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "QRCode_ValidateInputParams",
                    "req_info is NULL"));
            break;
        }
        /* Check for the NULL */
        if(NULL == bm_image_buff)
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, 
                    "QRCode_ValidateInputParams", 
                    "bm_image_buff is NULL"));
            break;
        }

        if((QR_CODE_REQ_TYPE_UNDEFINED  >= req_info->req_type) ||
           (QR_CODE_REQ_TYPE_MAX_VALUE  <= req_info->req_type))
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "QRCode_ValidateInputParams", 
                    "Invalid request type : %d", req_info->req_type));
            break;
        }

        /* Validation of purchase_info */
        if(NULL == req_info->req.purchase_info)
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "QRCode_ValidateInputParams", 
                    "req_info->req.purchase_info is NULL"));
            break;
        }

        /* typecast bm_image_buff to BITMAP_IMAGE */
        bm_image = (BITMAP_IMAGE *) (void *) bm_image_buff;

        /* Check whether bm_image->bm is NULL
         * If it is NULL return NOT_OK
         */
        if (NULL == bm_image->bm)
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, 
                    "QRCode_ValidateInputParams", 
                    "bm_image->bm is NULL"));
            break;
        }

        /* Check whether bm_image->bm->data is NULL
         * If it is NULL return NOT_OK
         */
        if (NULL == bm_image->bm->data)
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, 
                    "QRCode_ValidateInputParams", 
                    "bm_image->bm->data is NULL"));
            break;
        }

        /* Check whether bm_image->colour_map is NULL
         * If it is NULL return NOT_OK
         */
        if(NULL == bm_image->colour_map)
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, 
                    "QRCode_ValidateInputParams", 
                    "bm_image->colour_map is NULL"));
            break;
        }

        /* Check that application has allocated required amount of memory
         * This should be minimum of 1K
        */

        if(MAX_SIZE_OF_QR_CODE_BM_DATA > data_size)
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, 
                    "QRCode_ValidateInputParams", 
                    "Insufficient memory data_size : %ld", data_size));
            break;
        }

        /* Check palette size is valid or not */
        if(MIN_SIZE_OF_PALETTE > palette_size)
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, 
                    "QRCode_ValidateInputParams", 
                    "Insufficient memory for palette palette_size : %d",
                    palette_size));
            break;
        }

        status = GCA_OK;

    } while(loop_flag);

    CASM_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
                "QRCode_ValidateInputParams",
                "exit status : %d", status));

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ValidateOptionTag
 *  Description   : This function validates purchase_option_tag.
 *                  After validating it will return the subset_index and option_number.
 *
 *  Parameters    : [in]  *purchase_option_tag : tag which has the option_number
 *                                               and subset_index info.
 *                  [out] *subset_index : subset index of the sub option set.
 *                  [out] *option_number : option number
 *
 *  Changes       :
 *
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS ValidateOptionTag( TAG *purchase_option_tag,
                              int *subset_index, UBYTE *option_number )
{
    GCA_STATUS ret_status   = GCA_OK;
    UBYTE      price_type   = 0;

    CASM_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
              "ValidateOptionTag", "entry"));

    /* extract subset_index and option_number */
    DecodeOptionDataTag(*purchase_option_tag, subset_index, option_number, &price_type);

    if((CA_MAX_SUB_SETS < (*subset_index)) ||
       (CA_MAX_SUB_SET_OPTS <= (*option_number)))
    {
        ret_status = NOT_OK;
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ValidateOptionTag",
                  "subset_index or option_number is not correct"));
    }

    CASM_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
              "ValidateOptionTag",
              "subset_index = %d, option_number = %d, ret_status = %d",
              *subset_index, *option_number, ret_status));

    return (ret_status);
}

/*******************************************************************************
 *
 *  Function Name : ValidateEventRefAndGetSetIndex
 *  Description   : This function validates event reference.
 *                  After validating it will return the set_index.
 *
 *  Parameters    : [in]  *event_ref : dvb event reference.
 *                  [out] *set_index : option set index.
 *
 *  Changes       :
 *
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS ValidateEventRefAndGetSetIndex(DVB_EVENT_REF *event_ref, int *set_index)
{
    GCA_STATUS status = OK;

    CASM_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
              "ValidateEventRefAndGetSetIndex", "entry"));

    status = GetOptionSetIndex(event_ref, set_index);

    CASM_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
              "ValidateEventRefAndGetSetIndex", "exit status = %d", status));

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : QRCode_PrepareBitMap
 *  Description   : This function populates the bitmap image.
 *
 *  Parameters    : [in]  UBYTE *qr_code_data  - array which has qr code data
 *                  [out] UBYTE *bm_buffer     - bitmap data buffer
 *                  [in]  ULONG bm_buff_size   - size of the bitmap data buffer
 *                  [in]  UBYTE palette_size   - size of the palette
 *
 *  Changes       :
 *
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS QRCode_PrepareBitMap(UBYTE *qr_code_data, UBYTE *bm_buffer,
                                ULONG bm_buff_size, UBYTE palette_size)
{
    GCA_STATUS status                    = OK;
    UBYTE      *pallete                  = NULL;
    ULONG      *pallete_idx              = NULL;
    BITMAP_IMAGE *qr_code_bm             = (BITMAP_IMAGE *)(void *)bm_buffer;
    UBYTE     *bm_data                   = NULL;
    BOOLEAN    loop_flag                 = FALSE;
    HANDLE     handle                    = NULL;
    /* initialised white in 0th index and black 1st index */
    ULONG      argb[MIN_SIZE_OF_PALETTE] = {ARGB_WHITE_COLOR, ARGB_BLACK_COLOR};
    UBYTE      indx                      = 0;

    CASM_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "QRCode_PrepareBitMap", "entry"));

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
        status = QRCode_BitmapFormation(qr_code_data, bm_buff_size, bm_data);
        if(GCA_OK != status)
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, 
                    "QRCode_BitmapFormation", 
                    "QRCode_ConvertByteArrayToBitArray failed status = %d",
                    status));
            break;
        }

        /* Fill the BITMAP_IMAGE header */
        qr_code_bm->prefix_type = BITMAP_IMAGE_NDS_PREFIX_TYPE;

        qr_code_bm->bitmap_type = BITMAP_IMAGE_NDS_BITMAP_TYPE;

        qr_code_bm->scale = SF_1_1;

        /* Allocate the memory for pallete_idx */
        pallete_idx = (ULONG *)QRCode_Malloc(
                                (palette_size * sizeof(ULONG)),
                                &handle);
        if(NULL == pallete_idx)
        {
            status = NOT_OK;
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, 
                        "QRCode_PrepareBitMap", 
                    "pallete_idx is NULL"));
                break;
        }
        /* memset the pallete_idx */
        memset(pallete_idx,0,(palette_size * sizeof(ULONG)));
        /* Get the system palette index for all required colors */
        for(indx = 0;(indx < palette_size && status == GCA_OK); indx ++)
        {
            status = GetSystemPaletteColorIndex(argb[indx], (ULONG *)&pallete_idx[indx]);
        }

        if(GCA_OK != status)
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, 
                "QRCode_PrepareBitMap",
                "GetSystemPaletteColorIndex index : %d, failed status : %d",
                indx, status));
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
    if(NULL != pallete_idx)
    {
        QRCode_Free(handle);
    }

    CASM_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
            "QRCode_PrepareBitMap",
            "exit status : %d", status));

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ActionGenerateQRCodeBitmap
 *  Description   : This function populates the QR Code bitmap image from the
 *                  data received from the verifier. Data received from the
 *                  verifier will be in byte format. This needs to be converted
 *                  into bit format. This function sends EV_CA_QR_CODE_BITMAP_STATUS
 *                  event to APP with the payload of type PL_APP_QR_CODE_MSG.
 *                  If the re_status is OK then only APP has to use the bitmap
 *                  image data populated by this function.
 *
 *  Parameters    : [in] void *msg - This is the msg which comes to CASM task
 *                  from APP task. APICaGenerateQRCodeBM() sends event
 *                  CASM_EV_GENERATE_QR_CODE casm task with the payload of type
 *                  PL_CASM_QR_CODE_MSG.
 *
 *  Changes       :
 *
 *  Returns       : none
 *
 ******************************************************************************/
void ActionGenerateQRCodeBitmap(void *msg)
{
    GCA_STATUS status                      = NOT_OK;
    NDS_UBYTE *qr_data                     = NULL;
    NDS_ULONG output_data_size             = MAX_QR_CODE_DATA_SIZE;
    PL_CASM_QR_CODE_MSG *qr_bm_info        = NULL;
    PL_APP_QR_CODE_MSG app_qr_code_payload = {NULL, QR_CODE_REQ_TYPE_UNDEFINED, NOT_OK};
    BOOLEAN            loop_flag           = FALSE;
    HANDLE             handle              = NULL;
    NDS_UBYTE          *request_info       = NULL;

    CASM_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
              "ActionGenerateQRCodeBitmap", "entry"));

    do
    {
        if(NULL == msg)
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, 
                        "ActionGenerateQRCodeBitmap",
                        "qr_data is NULL"));
            break;
        }
        qr_bm_info = (PL_CASM_QR_CODE_MSG *)msg;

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

        /* allocate 2K of byte array, this byte array address is given to verifier
         * to fill the QR code data.
         */
        qr_data = (NDS_UBYTE *) QRCode_Malloc(
                                    MAX_QR_CODE_DATA_SIZE,
                                    &handle);

        /* NULL check for the qr_data */
        if(NULL == qr_data)
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, 
                        "ActionGenerateQRCodeBitmap",
                        "qr_data is NULL"));
            break;
        }

        memset((void *)qr_data, 0, MAX_QR_CODE_DATA_SIZE);

        /* Lock the memory using the tag */
        request_info = (NDS_UBYTE *)CORE_MLock(qr_bm_info->payload_tag);

        if(NULL == request_info)
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, 
                        "ActionGenerateQRCodeBitmap",
                        "CORE_MLock is failed request_info = 0x%x", request_info));
            break;
        }
        /* Call verifier interface to  get the QR code data in the byte array form */
        status = (GCA_STATUS)X_PerformVerifierOperation(
                                    VOP_GET_QR_CODE_INFO, request_info,
                                    (NDS_ULONG)qr_bm_info->payload_length, qr_data, &output_data_size);
        /* Unlock the memory */
        CORE_MUnlock(qr_bm_info->payload_tag);

        /* If status is OK then procede with bit map population otherwise break it
         * Here checking for the validity of "output_data_size" is not required.
         */
        if(GCA_OK != status)
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, 
                "ActionGenerateQRCodeBitmap", 
                "X_PerformVerifierOperation failed status : %d, output_data_size : %ld",
                status, output_data_size));
            break;
        }
        /* formulate and copy the bitmap data provided by Verifier to bitmap
           data in BITMAP structure */
        status = (NDS_STATUS)QRCode_PrepareBitMap(qr_data,
                                                  qr_bm_info->buffer,
                                                  qr_bm_info->data_size,
                                                  qr_bm_info->palette_size);
        if(GCA_OK != status)
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, 
            "ActionGenerateQRCodeBitmap", 
            "PrepareQRCodeBitMap failed status : %d", status));
            break;
        }

        app_qr_code_payload.ret_status = status;

    }while(loop_flag);

    if(NULL != qr_data)
    {
        /* free the qr_data */
        QRCode_Free(handle);
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, 
            "ActionGenerateQRCodeBitmap", 
            "ret_status : %d", app_qr_code_payload.ret_status));

    /* Send EV_CA_QR_CODE_BITMAP_STATUS event to APP */
    status = (NDS_STATUS)CaOsEventSendToApp(EV_CA_QR_CODE_BITMAP_STATUS,
                                (void *) &app_qr_code_payload,
                                sizeof(PL_APP_QR_CODE_MSG));

    CASM_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
                "ActionGenerateQRCodeBitmap", 
                "exit status : %d", status));

    return;
}

/*******************************************************************************
 *
 *  Function Name : GetSystemPaletteColorIndex
 *  Description   : This function is used to get the system palette index of
 *                  any color by passing the corresponding argb value
 *
 *  Parameters    : [in]  ULONG argb         - argb value of the required color
                    [out] ULONG *pallete_idx - index of the color in the palette
 *
 *  Changes       :
 *
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS GetSystemPaletteColorIndex(ULONG argb, ULONG *pallete_idx)
{
    GCA_STATUS status = NOT_OK;

    CASM_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
            "GetSystemPaletteColorIndex", "entry"));

    /* Get the system palette index by giving the argb value */
#if CORE >=40
    status = (GCA_STATUS)APIDavinci_GetGlobalPaletteIndexForColor(
                                            argb, pallete_idx);
#else
    status = (GCA_STATUS)DV2_GetPaletteIndex(argb, pallete_idx);
#endif

    CASM_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
            "GetSystemPaletteColorIndex", 
            "exit status : %d", status));
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : QRCode_BitmapFormation
 *  Description   : This function forms the bitmap data.
 *
 *  Parameters    : [in]  UBYTE *qr_code_data - array of qr code data
                    [in]  ULONG bm_buff_size  - size of the bitmap data buffer
                    [out] UBYTE *bm_data      - array of the data where each pixel
                                                is represented by 1 bit
 *
 *  Changes       :
 *
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS QRCode_BitmapFormation( UBYTE *qr_code_data,
                                   ULONG bm_buff_size,
                                   UBYTE *bm_data )
{
    GCA_STATUS status            = OK;
    ULONG      y                 = 0;
    ULONG      x                 = 0;
    ULONG      jjdx              = 0;
    ULONG      indx              = 0;
    USHORT     bm_width          = 0;
    UBYTE      color             = 0;
    UBYTE     *ptr               = NULL;
    ULONG     bm_idx             = 0;
    USHORT     padding           = 0;
    UBYTE      shift             = NUM_OF_BITS_PER_PIXEL - 1;
    const UBYTE black            = 1;
    const UBYTE white            = 0;

    CASM_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
            "QRCode_BitmapFormation", "entry"));

    /* Get the bitmap width, first byte specifies the width */
    bm_width = qr_code_data[0];

    padding = (bm_width % NUM_OF_BITS_PER_PIXEL) ? 1 : 0;

    /* points to the QR Code Data, 0th index is width/height and
     * 1st index onwards qr code data will start */
    ptr = &qr_code_data[1];

    /* check whether we have enough memory for bitmap data */
    if (bm_buff_size <= ((bm_width * bm_width) / NUM_OF_BITS_PER_PIXEL))
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, 
            "QRCode_BitmapFormation",
            " Insufficient Memory"));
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

    CASM_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
              "QRCode_BitmapFormation", "exit status : %d", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : QRCode_Malloc
 *  Description   : This function is used to allocate memory from CMM.
 *
 *  Parameters    : [in]  ULONG num_bytes  - total number of bytes
                    [out] HANDLE *handle   - handle to the memory
 *
 *  Changes       :
 *
 *  Returns       : ULONG * address of the memory location
 *
 ******************************************************************************/
void* QRCode_Malloc(ULONG num_bytes, HANDLE *handle)
{
    BOOLEAN loop_flag = FALSE;
    void    *tag      = NULL;

    CASM_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
            "QRCode_Malloc", 
            "entry"));

    do
    {
        /* Get the handle */
        *handle = CORE_MAlloc(num_bytes);

        /* Check whether handle is NULL */
        if(NULL == *handle)
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, 
                "QRCode_Malloc", 
                "tag is NULL"));
            break;
        }

        /* Get the tag for the memory 
         * tag is the actual address
         */
        tag = CORE_MLock(*handle);
        /* If tag is NULL then free the handle */
        if(tag == NULL)
        {
            CORE_MFree(*handle);
            *handle = NULL;
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "QRCode_Malloc", 
                        "m_buff is NULL lock failed"));
        }
    } while(loop_flag);

    CASM_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
            "QRCode_Malloc", 
            "exit"));

    return tag;
}

/*******************************************************************************
 *
 *  Function Name : QRCode_Free
 *  Description   : This function frees the memory which is allocated by
 *                  the function QRCode_Malloc().
 *
 *  Parameters    : [in]  HANDLE handle - handle of the memory
 *
 *  Changes       :
 *
 *  Returns       : none
 *
 ******************************************************************************/
void QRCode_Free(const HANDLE handle)
{
    CASM_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "QRCode_Free", 
                "entry"));

    /* Validate the handle before unlock */
    if(NULL == handle)
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, 
                    "QRCode_Free", 
                    "handle is NULL"));
        return;
    }

    CORE_MUnlock(handle);

    CORE_MFree(handle);

    CASM_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
                "QRCode_Free", 
                "exit"));

    return;
}

