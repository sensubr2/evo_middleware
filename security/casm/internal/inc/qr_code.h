/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CASM
*  Task/Module Name    :  CA Interface Task
*  File Name           :  qr_code.h
*  Author              :  Goutam Hegde
*  Originated          :  11/02/2013
*
*  Description         :  Prototypes for QR code related
*                         functions are available here
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  Issue    Author   Date     Time     Comment
*
*
******************************************************************************/

#ifndef _QR_CODE_H
#define _QR_CODE_H

#define MAX_QR_CODE_DATA_SIZE  (2*1024) /* 2K of size for verifier*/
#define NUM_OF_BITS_PER_PIXEL       (8)

#if CORE >= 40
#define ARGB_WHITE_COLOR             (0xFFFFFFFF)
#define ARGB_BLACK_COLOR             (0xFF000000)
#else
#define ARGB_WHITE_COLOR             (0xD8FFFFFF)
#define ARGB_BLACK_COLOR             (0xD8000000)
#endif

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
GCA_STATUS QRCode_ValidateInputParams(
                             QR_CODE_REQ_INFO *req_info,
                             UBYTE            *bm_image_buff,
                             ULONG            data_size,
                             UBYTE            palette_size);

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
                                ULONG bm_buff_size, UBYTE palette_size);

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
void ActionGenerateQRCodeBitmap(void *msg);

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
GCA_STATUS GetSystemPaletteColorIndex(ULONG argb, ULONG *pallete_idx);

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
                                   UBYTE *bm_data );

/*******************************************************************************
 *
 *  Function Name : QRCode_Free
 *  Description   : This function frees the memory which is allocated by
 *                  the function QRCode_Malloc().
 *
 *  Parameters    : [in]  HANDLE handle - handle got during the malloc
 *
 *  Changes       :
 *
 *  Returns       : none
 *
 ******************************************************************************/
void QRCode_Free(const HANDLE handle);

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
void* QRCode_Malloc(ULONG num_bytes, HANDLE *handle);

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
GCA_STATUS ValidateOptionTag(TAG *purchase_option_tag,
                             int *subset_index, UBYTE *option_number);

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
GCA_STATUS ValidateEventRefAndGetSetIndex(DVB_EVENT_REF *event_ref, int *set_index);

#endif

