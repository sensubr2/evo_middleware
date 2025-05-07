/*****************************************************************************
*  Copyright (c) 1995-99  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :        API 2.5
*  Task/Module Name    :        Graphics Effects Task API routines
*  File Name           :
*  Author              :        Alan Goodwin
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.10  $$Author:   lokeshb  $$Date:   Mar 22 2007 19:23:22  $
*
******************************************************************************/

#ifndef APIGFX_H
#define APIGFX_H

/*! \file apigfx.h
 *  \brief  Header file for the API functions related to grafix
 *
 */


/**************
 *  Defines   *
 **************/

/*! \ingroup apigfx_status_values
 * @{
 */

/*! \brief   STATUS type return values */
#define WAITING_FOR_DECODE_COMPLETE (1)     /*!<  Waiting for decode complete  */
#define INPUT_WINDOW_NOT_SET        (2)     /*!<  Input window not set  */
#define OUTPUT_WINDOW_NOT_SET       (3)     /*!<  Output window not set  */
#define VIDEO_IS_ACTIVE             (4)     /*!<  Video is active  */
#define STILL_PLANE_DATA_ERROR      (5)     /*!<  Still plane data error  */
/*! @} */


/**************
 *  typedefs  *
 **************/

/*! \ingroup apigfx_types
 * @{
 */

/*! \brief  IMAGE type */
typedef enum
{
    PNG_IMAGE,
    GIF_IMAGE
} IMAGE_TYPE;
/*! @} */


/************************************************************************
* API GFX FUNCTION PROTOTYPES
************************************************************************/
/*! \ingroup apigfx_functions
 * @{
 */

/*! \brief  Still Plane function prototypes */


/******************************************************************************
 * Function: APIDrawDataToStillPlane
 ******************************************************************************/
 /*!
 *
 * \brief      .        This routine allows the application draw an I Frame onto
 *                      the Still Plane. The I Frame data is passed in directly as a
 *                      parameter.
 *
 * \param[in]  .        num_bytes       - number of bytes of I Frame data
 *
 * \param[in]  .        x               - top left x-coord of area to be drawn
 *
 * \param[in]  .        y               - top left y-coord of area to be drawn
 *                                        event_qualifier - uniquely identifies the call
 * \param[in]  .        i_frame         - I Frame data
 *
 * \return     .        status
 *                      OK                - success
 *                      ERROR             - failure
 *                      ILLEGAL_FEATURE   - feature not supported
 *                      ILLEGAL_PARAMETER - invalid parameter passed
 *
 ******************************************************************************/
STATUS APIDrawDataToStillPlane(UBYTE *i_frame, ULONG num_bytes, USHORT x, USHORT y, UBYTE event_qualifier);


/******************************************************************************
 * Function: APIEnableStillPlane
 ******************************************************************************/
 /*!
 *
 * \brief      .        This routine allows the application to control whether the
 *                      still plane is enabled or disabled The still plane should
 *                      first have been drawn using APIDrawStillPictMem() or
 *                      APIDrawStillPictObj
 *
 * \param[in]  .        still_plane_enabled     It tells whether the
 *                      still plane is enabled or disabled
 *
 * \return     .        status
 *                      OK                - success
 *                      ILLEGAL_FEATURE   - feature not supported
 *                      ILLEGAL_PARAMETER - invalid parameter passed
 *                      ERROR             - failure
 *
 ******************************************************************************/
STATUS APIEnableStillPlane(BOOLEAN still_plane_enabled);


/******************************************************************************
 * Function: APIClearStillPlane
 ******************************************************************************/
 /*!
 *
 * \brief      .        This routine allows the application to clear an area of the Still Plane
 *                      specified by the input parameters. The Still Plane is cleared
 *                      with a colour specified by one of the parameters.
 *
 * \param[in]  .        x        - top left x co-ordinate of area to clear
 *                      y        - top left y co-ordinate of area to clear
 *                      width    - width of area to clear in pixels
 *                      height   - height of area to clear in rows
 *                      colour_p - pointer to structure containing the colour to
 *                                 clear the still plane to. The colour is
 *                                 specified in 8 bit YUV format.  The transp
 *                                 parameter in this structure is ignored in this
 *                                 function
 *
 * \return     .        status
 *                      OK                - success
 *                      ILLEGAL_PARAMETER - invalid parameter passed
 *                      ERROR             - failure
 *
 ******************************************************************************/
STATUS APIClearStillPlane(USHORT x, USHORT y, USHORT width, USHORT height, OSDYUVCOLOUR *colour_p);


/*! \brief  video window function prototypes */

/******************************************************************************
 * Function: APISetInputVideoWindow
 ******************************************************************************/
 /*!
 *
 * \brief      .        This routine sets up the input window which determines the
*                       area of incoming video to be displayed.
 *
 * \param[in]  .        horz_ratio -   horizontal point in the incoming video which
 *                                     corresponds to the top left hand corner of the
 *                                     area to be displayed.
 *                      vert_ratio -   vertical point in the incoming video which
 *                                     corresponds to the top left hand corner of the
 *                                     area to be displayed.
 *                      width_ratio  - width of area to be displayed in pixels
 *                      height_ratio - height of area to be displayed in rows
 *
 *                      All parameters are input as a percentage of the size of the
 *                      incoming video, using the range 0 (0%) to 32768 (100%)
 *
 * \return     .        status
 *                      OK                - success
 *                      ILLEGAL_PARAMETER - invalid parameter passed
 *                      ERROR             - failure
 *
 ******************************************************************************/
STATUS APISetInputVideoWindow(USHORT horz_ratio, USHORT vert_ratio, USHORT width_ratio, USHORT height_ratio);


/******************************************************************************
 * Function: APISetOutputVideoWindow
 ******************************************************************************/
 /*!
 *
 * \brief      .        This routine specifies the output window. This window
 *                      determines where on the TV display the encoded video is
 *                      shown. Unlike the input window, the output window parameters
 *                      are specified in absolute values.
 *
 * \param[in]  .        x - horizontal value of top left corner of output window in pixels
 *                      y - vertical value of top left corner of output window in rows
 *                      width - width of output window in pixels
 *                      height - height of output window in rows
 *
 * \return     .        status
 *                      OK                - success
 *                      ILLEGAL_PARAMETER - invalid parameter passed
 *                      ERROR             - failure
 *
 ******************************************************************************/
STATUS APISetOutputVideoWindow(USHORT x, USHORT y, USHORT width, USHORT height);


/******************************************************************************
 * Function: APIEnableIOVideoWindows
 ******************************************************************************/
 /*!
 *
 * \brief      .        This routine allows the application to individually enable/disable
 *                      the input and output video windows.
 *
 * \param[in]  .        input_enable -  TRUE enables the input window
 *                                      FALSE disables the output window
 *
 * \param[in] .         output_enable - TRUE enables the input window
 *                                      FALSE enables the output window
 *
 * \return     .        status
 *                      OK                - success
 *                      ILLEGAL_PARAMETER - invalid parameter passed
 *                      ERROR             - failure
 *
 ******************************************************************************/
STATUS APIEnableIOVideoWindows(BOOLEAN input_enable, BOOLEAN output_enable);


/******************************************************************************
 * Function: APISetBackground
 ******************************************************************************/
 /*!
 *
 * \brief      .        This routine sets the background plane to the specified
 *                      colour.
 *
 * \param[in]  .        colour_p - pointer to structure containing the colour to be
 *                                 used as the background colour. The colour is
 *                                 specified in 8 bit YUV format.  The transp
 *                                 parameter in this structure is ignored in this
 *                                 function
 *
 * \return     .         status
 *                       OK                - success
 *                       ILLEGAL_PARAMETER - invalid parameter passed
 *                       ILLEGAL_FEATURE   - feature not supported
 *                       ERROR             - failure
 *
 ******************************************************************************/
STATUS APISetBackground(OSDYUVCOLOUR *colour_p);


/******************************************************************************
 * Function: APIEnableVideoPlane
 ******************************************************************************/
 /*!
 *
 * \brief      .        This routine allows the application to control whether the
 *                      video plane is enabled or disabled. If the video plane
 *                      is enabled then its contents should be used when the various
 *                      image planes are combined to form the final image.
 *
 * \param[in]  .        video_plane_enabled - TRUE enables the video plane
 *                                            FALSE disables the video plane
 * \return     .        status
 *                      OK                - success
 *                      ILLEGAL_PARAMETER - invalid parameter passed
 *                      ERROR             - failure
 *
 ******************************************************************************/
STATUS APIEnableVideoPlane(BOOLEAN video_plane_enabled);


/*! \brief  Start of PNG definitions  */

/******************************************************************************
 * Function: APIDrawBitmapPng
 ******************************************************************************/
 /*!
 *
 * \brief      .        This api is used to draw bitmap png (Portable Network Graphics)
 *                      A bitmapped graphic format similar to GIF, used as a standard
 *                      format on the Web.
 *
 * \param[in]  .        area    Object tag
 *
 * \param[in]  .        x
 *
 * \param[in]  .        y
 *
 * \param[in]  .        png_data       pointer to png(Portable Network Graphics) data
 *
 * \param[in]  .        png_tag        png tag(Portable Network Graphics)
 *
 * \return     .        status
 *                      OK                - success
 *                      ILLEGAL_PARAMETER - invalid parameter passed
 *                      ERROR             - failure
 *
 ******************************************************************************/
STATUS APIDrawBitmapPng(TAG area, USHORT x, USHORT y, const UBYTE *png_data, TAG *png_tag);


/******************************************************************************
 * Function: APIGetPngSize
 ******************************************************************************/
 /*!
 *
 * \brief      .        Get png size
 *
 * \param[in]  .        png_data
 *
 * \param[out] .        width
 *
 * \param[out] .        width
 *
 * \return     .        status
 *                      OK                - success
 *                      ILLEGAL_PARAMETER - invalid parameter passed
 *                      ERROR             - failure
 *
 ******************************************************************************/
STATUS APIGetPngSize(const UBYTE *png_data, USHORT *width, USHORT *height);
/* @} */

/* ----- end of PNG ----- */


/**************
 *  Defines   *
 **************/

/*! \ingroup apigfx_defines
* @{
*/

#define GIF_PARTITION_SIZE (720 * 576)      /*!<  Memory area that will be used for GIF  */

/*! \brief  Error codes for Animated GIF */
#define INVALID_AREA_TAG	(0xFF2F)        /*!<  Area tag is invalid  */
#define NOT_ENOUGH_MEMORY	(0xFF2E)        /*!<  Not enough memory  */
#define ERROR_MAX_TAGS	    (0xFF2D)        /*!<  ERROR: Maximum Tags  */
#define BLIT_ERROR	        (0xFF2C)        /*!<  Blit ERROR  */
#define REPEATED_OPERATION	        (0xFF2B)        /*!<  Repeated operation  */
#define INVALID_OPERATION_SEQUENCE	(0xFF2A)        /*!<  Invalid operation sequence  */
#define INVALID_GIF_TAG	            (0xFF29)        /*!<  invalid GIF Tag  */


/**************
 *  typedefs  *
 **************/

/*! \ingroup apigfx_types
 * @{
 */

/*! \brief  ANIMATION_STATE  */
typedef enum
{
   START_ANIMATION,
   STOP_ANIMATION,
   ERASE
} ANIMATION_STATE;

/*! \brief  Enum which is used as animation status and for notify application task as a call back */
typedef enum _animation_status
{
	DECODE_ERROR = 1,
	INITIALISED,
	SHOWN,
	HIDDEN,
	STARTED,
	STOPPED,
	DESTROYED,
	RUNNING
}ANIMATION_STATUS;
/* @} */


/************************************************************************
* API GFX FUNCTION PROTOTYPES
************************************************************************/
/*! \ingroup apigfx_functions
 * @{
 */

/*! \brief  extern GIF function prototypes  */

/******************************************************************************
 * Function: APIGifInitialize
 ******************************************************************************/
 /*!
 *
 * \brief      .        Initializes the structure ANIMATED_GIF with the parameters specified
 *                      which gives information on displayed image
 *
 * \param[in]  .        gif_data
 *
 * \param[out] .        gif_tag
 *
 * \return     .        status
 *                      OK                - success
 *                      ILLEGAL_PARAMETER - invalid parameter passed
 *                      ERROR             - failure
 *
 ******************************************************************************/
extern STATUS APIGifInitialize(const UBYTE *gif_data, TAG *gif_tag);

/******************************************************************************
 * Function: APIGifSetDisplayParameters
 ******************************************************************************/
 /*!
 *
 * \brief      .        The api is called to post message to the GFX task containing
 *                      a payload with the data required to draw an animated gif
 *
 * \param[in]  .        area	    - The OSD area to be drawn to
 *
 * \param[in]  .        x      - Co-ordinates of image.
 *
 * \param[in]  .        y      - Co-ordinates of image.
 *
 * \param[in]  .        dw     - destination width and height (if not specified no scaling)
 *
 * \param[in]  .        dh     - destination width and height (if not specified no scaling)
 *
 * \param[in]  .        gif_tag  - input, existing gif_tag should be used
 *
 * \return     .        status
 *                      OK                - success
 *                      ERROR             - failure
 *
 ******************************************************************************/
extern STATUS APIGifSetDisplayParameters(TAG area, TAG gif_tag, USHORT x, USHORT y, USHORT dw, USHORT dh);

/******************************************************************************
 * Function: APIGifShow
 ******************************************************************************/
 /*!
 *
 * \brief      .        Always shows only first frame
 *
 * \param[in]  .        gif_tag  - gif tag of the gif to be started.
 *
 * \return     .        status
 *                      OK                - success
 *                      ERROR             - failure
 *
 ******************************************************************************/
extern STATUS APIGifShow(TAG gif_tag);

/******************************************************************************
 * Function: APIGifHide
 ******************************************************************************/
 /*!
 *
 * \brief      .        Hides the gif, i.e., clears the gif from the screen
 *
 * \param[in]  .        gif_tag  - gif tag of the gif to be started.
 *
 * \return     .        status
 *                      OK                - success
 *                      ERROR             - failure
 *
 ******************************************************************************/
extern STATUS APIGifHide(TAG gif_tag);

/******************************************************************************
 * Function: APIGifStart
 ******************************************************************************/
 /*!
 *
 * \brief      .        To start animating the GIF.
 *
 * \param[in]  .        gif_tag  - gif tag of the gif to be started.
 *
 * \param[in]  .        anim_infinite   - tells about the rotation of the gif
 * \param[out] .
 *
 * \return     .        status
 *                      OK                - success
 *                      ERROR             - failure
 *
 ******************************************************************************/
extern STATUS APIGifStart(TAG gif_tag, BOOLEAN anim_infinite);

/******************************************************************************
 * Function: APIGifStop
 ******************************************************************************/
 /*!
 *
 * \brief      .        To stop the GIF animation.
 *
 * \param[in]  .        gif_tag  - gif tag of the gif to be stopped
 *
 * \return     .        status
 *                      OK                - success
 *                      ERROR             - failure
 *
 ******************************************************************************/
extern STATUS APIGifStop(TAG gif_tag);

/******************************************************************************
 * Function: APIGifDestroy
 ******************************************************************************/
 /*!
 *
 * \brief      .        This function sends the message to destroy the gif memory contents
 *
 * \param[in]  .        gif_tag  - gif tag of the gif to be Destroyed.
 *
 * \return     .        status
 *                      OK                - success
 *                      ERROR             - failure
 *
 ******************************************************************************/
extern STATUS APIGifDestroy(TAG gif_tag);

/******************************************************************************
 * Function: APIGifGetAnimationStatus
 ******************************************************************************/
 /*!
 *
 * \brief      .        Gets the status of the animation.
 *
 * \param[in]  .        gif_tag
 *
 * \param[out] .        ani_status      To expose the status of the gif
 *
 * \param[out] .        frame_number    Nuber of frames
 *
 * \return     .        status
 *                      OK                - success
 *                      ERROR             - failure
 *
 ******************************************************************************/
extern STATUS APIGifGetAnimationStatus(TAG gif_tag, USHORT *ani_status, USHORT *frame_number);

/******************************************************************************
 * Function: APIGetGifSize
 ******************************************************************************/
 /*!
 *
 * \brief      .        Gets the size of the GIF (logical screen size)
 *
 * \param[in]  .        gif_data          - File emulator(first byte)
 *
 * \param[out] .        width, height
 *
 * \return     .        status
 *                      OK                - success
 *                      ERROR             - failure
 *
 ******************************************************************************/
extern STATUS APIGetGifSize(const UBYTE *gif_data, USHORT *width, USHORT *height);

/******************************************************************************
 * Function: APIIsAnimatedGif
 ******************************************************************************/
 /*!
 *
 * \brief      .        Checks whether gif is animated one or not
 *
 * \param[in]  .        gif_data          - File emulator(first byte)
 *
 * \param[out] .        isAnimated
 *
 * \return     .        status
 *                      OK                - success
 *                      ERROR             - failure
 *
 ******************************************************************************/
extern STATUS APIIsAnimatedGif(const UBYTE *gif_data, BOOLEAN *isAnimated);

/******************************************************************************
 * Function: APIGifDecodeIntoBuffer
 ******************************************************************************/
 /*!
 *
 * \brief      .        Gets the decoded image into buffer.
 *
 * \param[in]  .        imageBuffer       - TAG area
 *
 * \param[in]  .        palette           - YUV colour information
 *
 * \param[in]  .        gif_data          - File emulator(first byte)
 *
 * \return     .        status
 *                      OK                - success
 *                      ERROR             - failure
 *
 ******************************************************************************/
extern STATUS APIGifDecodeIntoBuffer(/*TAG area, */UBYTE *imageBuffer, OSDYUVCOLOUR *palette, const UBYTE *gif_data);
/* @} */


/* ----- end of GIF ----- */
/*! \brief  Start of JPEG definitions  */

/**************
 *  Defines   *
 **************/

/*! \ingroup apigfx_jpeg_defines
* @{
*/

/*! \brief  Status Messages returned by JPEG Decoder  */
#define STATUS_JPEG_FAILURE                                 0x8000      /*!<  JPEG failure  */
#define STATUS_JPEG_INSUFFICIENT_OUTPUT_IMAGE_MEMORY        0x8001      /*!<  JPEG Insufficient output immage memory  */
#define STATUS_JPEG_INSUFFICIENT_INTERNAL_MEMORY            0x8002      /*!<  JPEG Insufficient internal memory  */
#define STATUS_JPEG_INPUT_IMAGE_BUFFER_NULL_POINTER         0x8003      /*!<  JPEG Input image buffer NULL pointer  */
#define STATUS_JPEG_OUTPUT_IMAGE_BUFFER_NULL_POINTER        0x8004      /*!<  JPEG Output image buffer NULL pointer  */
#define STATUS_JPEG_OUTPUT_COLOUR_DEPTH_INVALID             0x8005      /*!<  JPEG Output colour depth invalid  */
#define STATUS_JPEG_UNABLE_TO_DECODE                        0x8006      /*!<  JPEG Unable to decode  */
#define STATUS_JPEG_INPUT_IMAGE_INVALID                     0x8007      /*!<  JPEG Input image invalid  */
#define STATUS_JPEG_INPUT_IMAGE_DATA_INSUFFICIENT           0x8008      /*!<  JPEG Input image data insufficient  */
#define STATUS_JPEG_INPUT_IMAGE_SIZE_MORE_THAN_ALLOWED      0x8009      /*!<  JPEG Inpu image size more than allowed  */
#define STATUS_JPEG_ARITHMETIC_DECODING_FEATURE_UNSUPPORTED 0x800A      /*!<  JPEG Arithmatic decoding feature unsupported  */
#define STATUS_JPEG_FEATURE_UNSUPPORTED                     0x800B      /*!<  JPEG Feature unsupported  */
#define STATUS_JPEG_INPUT_PALETTE_COLORS_TRANSPARENT        0x800C      /*!<  JPEG Input palette colors transparent  */
#define STATUS_JPEG_INPUT_AND_OUTPUT_PALETTE_NULL_POINTERS  0x800D      /*!<  JPEG IP and OP Palette NULL pointers  */
/* @} */


/************************************************************************
* API GFX FUNCTION PROTOTYPES
************************************************************************/
/*! \ingroup apigfx_functions
 * @{
 */

/******************************************************************************
 * Function: APIJPEGGetImageSize
 ******************************************************************************/
 /*!
 *
 * \brief      .        Parses the JPEG image header to extract the
 *                      image height and width
 *
 * \param[in]  .        input_image_buffer  - input image buffer containing
 *                                            data in JPEG compressed format
 *                      input_buffer_length - number of bytes in the input
 *             :                              image buffer
 *
 * \param[out] .        image_height        - output image height in pixels
 *                      image_width         - output image width in pixels
 *
 * \return     .        OK - if parsing is successful
 *                      STATUS_JPEG_INPUT_IMAGE_BUFFER_NULL_POINTER
 *                          - on input image buffer pointer being NULL
 *                      STATUS_JPEG_INPUT_IMAGE_INVALID
 *                          - in case of corrupted input image
 *                      STATUS_JPEG_INPUT_IMAGE_DATA_INSUFFICIENT
 *                          - unexpected end of file
 *                      STATUS_JPEG_INPUT_IMAGE_SIZE_MORE_THAN_ALLOWED
 *                          - if the image size is more than allowed
 *
 ******************************************************************************/
STATUS APIJPEGGetImageSize(
                            BYTE  *input_image_buffer,
                            ULONG input_buffer_length,
                            USHORT *image_width,USHORT *image_height
                          );

/******************************************************************************
 * Function: APIJPEGDecodeIntoBuffer
 ******************************************************************************/
 /*!
 *
 * \brief      .        Decodes the JPEG compressed image and produces
 *             : decompressed output in 24-bit or 16-bit or 8-bit format
 *
 * \param[in]  .        input_image_buffer  - input image buffer containing
 *                                    data in JPEG compressed format
 *              input_buffer_length - number of bytes in the input
 *                                    image buffer
 *              colour_depth        - colour depth of the output data
 *              input_palette       - colour palette provided
 *                                    by the application
 *
 * \param[out] .        output_image_buffer - output image buffer filled
 *                                    with the uncompressed data
 *              output_buffer_length - length of the output image buffer
 *              output_palette       - output colour palette
 *                                     created by the JPEG Decoder
 *
 * \return     .        OK - if parsing is successful
 *                      STATUS_JPEG_INPUT_IMAGE_BUFFER_NULL_POINTER
 *                                    - on input image buffer pointer being NULL
 *                      STATUS_JPEG_OUTPUT_COLOUR_DEPTH_INVALID
 *                                    - colour depth being invalid
 *                      STATUS_JPEG_OUTPUT_IMAGE_BUFFER_NULL_POINTER
 *                                    - output image buffer being NULL
 *                      STATUS_JPEG_INPUT_IMAGE_INVALID
 *                                    - in case of corrupted input image
 *                      STATUS_JPEG_INPUT_IMAGE_DATA_INSUFFICIENT
 *                                    - unexpected end of file
 *                      STATUS_JPEG_INPUT_IMAGE_SIZE_MORE_THAN_ALLOWED
 *                                    - if the image size is more than allowed
 *                      JPEG_INPUT_PALETTE_COLOURS_TRANSPARENT
 *                                    - if all the colours present in the Application
 *                                      supplied palette are transparent
 *                      STATUS_JPEG_ARITHMETIC_DECODING_FEATURE_UNSUPPORTED
 *                                    - JPEG images encoded using arithmetic encoding
 *                                      technique cant be decoded as the support for
 *                                      arithmetic decoding is not present
 *                      STATUS_JPEG_INSUFFICIENT_OUTPUT_IMAGE_MEMORY
 *                                    - if the output image buffer size
 *                                      is lesser than required
 *                      STATUS_JPEG_INSUFFICIENT_INTERNAL_MEMORY
 *                                    - if the internal memory required for
 *                                      decoding is not sufficient
 *                      STATUS_JPEG_INPUT_AND_OUTPUT_PALETTE_NULL_POINTERS
 *                                    - if both the input & output palette parameters
 *                                      are null(& colour_depth being 256 colours)
 *
 * \sa          .      apigfx_jpeg_defines
 *
 ******************************************************************************/
STATUS APIJPEGDecodeIntoBuffer(
                                 BYTE         *input_image_buffer,
                                 ULONG        input_buffer_length,
                                 COLOUR_DEPTH color_depth,
                                 OSDYUVCOLOUR *input_palette,
                                 UBYTE        *output_image_buffer,
                                 ULONG        output_buffer_length,
                                 OSDYUVCOLOUR *output_palette
                              );
/* @} */

/* ------- End of JPEG definitions ----- */

/* ----- Start of Event Payloads ----- */

/***************
*  Structuress
***************/

/*! \ingroup apigfx_types
 * @{
 */
 /*! \brief  holds payload of the status message(picture status) */
typedef struct pl_clear_still_plane_status
{
    STATUS status;
} PL_CLEAR_STILL_PLANE_STATUS;

 /*! \brief  holds payload of the status message(picture status) */
typedef struct pl_draw_still_pict_status
{
    STATUS status;
    UBYTE  event_qualifier;
} PL_DRAW_STILL_PICT_STATUS;

 /*! \brief  holds payload of the still plane tiling status */
typedef struct pl_still_plane_tiling_status
{
    STATUS status;
} PL_STILL_PLANE_TILING_STATUS;

 /*! \brief  holds payload of the image decoded image status */
typedef struct pl_image_decoded_status
{
   IMAGE_TYPE image_type;
   TAG image_tag;
   STATUS status;
} PL_IMAGE_DECODED_STATUS;
/* @} */

/* ----- end of Event Payloads ----- */

/*! \brief   ---- Start of OSD Effects ---------- */

/************************************************************************
* API GFX FUNCTION PROTOTYPES
************************************************************************/
/*! \ingroup apigfx_functions
 * @{
 */

/******************************************************************************
 * Function: APIMoveOutputVideoWindow
 ******************************************************************************/
 /*!
 *
 * \brief      .        This routine is similar to  APISetOutputVideoWindow. The extra
 *                      parameter is to control the speed of moving the window.  When
 *                      output windows are not enabled, this command's behaviour is
 *                      identical to APISetOutputVideoWindow.  When output windowing
 *                      is enabled the window is moved in N stepsto the specified
 *                      position and size.  Unlike the input window, the output window
 *                      parameters are specified in absolute values.
 *
 * \param[in]  .        x - horizontal value of top left corner of output window in pixels
 *                      y - vertical value of top left corner of output window in rows
 *                      width - width of output window in pixels
 *                      height - height of output window in rows
 *                      steps - Number of steps (frames ) to execute the move.
 *
 * \return     .       status
 *                     OK                - success
 *                     ILLEGAL_PARAMETER - invalid parameter passed
 *                     ERROR             - failure
 *
 ******************************************************************************/
STATUS APIMoveOutputVideoWindow(USHORT x, USHORT y, USHORT width, USHORT height, USHORT steps );
/* @} */


/**************
 *  typedefs  *
 **************/

/*! \ingroup apigfx_types
 * @{
 */

/*! \brief  API_OSD_SLIDE_DIRECTION  */
typedef enum
{
    SLIDE_UP,
    SLIDE_DOWN
} API_OSD_SLIDE_DIRECTION;
/* @} */


/************************************************************************
* API GFX FUNCTION PROTOTYPES
************************************************************************/
/*! \ingroup apigfx_functions
 * @{
 */

/******************************************************************************
 * Function: APISlideOSDArea
 ******************************************************************************/
 /*!
 *
 * \brief      .         Slides an OSD onto or off screen from the bottom of the screen
 *                       only.
 *
 * \param[in]  .        area - area tag
 *                      direction - up onto the screen or down off screen only allowed
 *                      duration - time taken to complete whole process in 10ms units
 *
 * \return     .        status
 *                      OK                - success
 *                      ILLEGAL_PARAMETER - invalid parameter passed
 *                      ERROR             - failure
 *
 ******************************************************************************/
STATUS APISlideOSDArea(TAG area, API_OSD_SLIDE_DIRECTION direction, USHORT duration);

/******************************************************************************
 * Function: APIFadeOSDArea
 ******************************************************************************/
 /*!
 *
 * \brief      .        Fades an OSD into or out of view.
 *                      THIS RELIES ON ALL PALETTE ENTRIES CURRENTLY VISIBLE HAVING
 *                      A TRANSPARENCY VALUE OTHER THAN FULLY OPAQUE.
 *
 * \param[in]  .        area - area tag
 *                      fade_out TRUE for fading out (getting invisible with time)
 *                               FALSE for coming into view.
 *                      synchronous TRUE for allowing synchrous writing to the OSD
 *                      while it is fading.
 *                      duration - time taken to complete whole process in 10ms units
 *
 * \return     .       status
 *                     OK                - success
 *                     ILLEGAL_PARAMETER - invalid parameter passed
 *                     ERROR             - failure
 *
 ******************************************************************************/
STATUS APIFadeOSDArea( TAG area, BOOLEAN fade_out, BOOLEAN synchronous, USHORT duration );
/* @} */

/* ------- End of OSD Effects ------------ */

/*! \brief  ---- Start of MARQUEE ---------- */
/**************
 *  Defines   *
 **************/

/*! \ingroup apigfx_defines
* @{
*/

#define	MARQUEE_MODE_LEFT	    (0x00)      /*!<   MARQUEE_MODE_LEFT  */
#define MARQUEE_MODE_RIGHT	    (0x01)      /*!<   MARQUEE_MODE_RIGHT  */
#define MARQUEE_MODE_SCROLL	    (0x00)      /*!<   MARQUEE_MODE_SCROLL  */
#define MARQUEE_MODE_SLIDE	    (0x02)      /*!<   MARQUEE_MODE_SLIDE  */
#define MARQUEE_MODE_CONTINUOUS	(0x00)      /*!<   MARQUEE_MODE_CONTINUOUS  */
#define MARQUEE_MODE_SINGLE	    (0x04)      /*!<   MARQUEE_MODE_SINGLE  */
#define MARQUEE_MODE_RESERVED_1	(0x08)      /*!<   MARQUEE_MODE_RESERVED_1  */
#define MARQUEE_MODE_RESERVED_2	(0x10)      /*!<   MARQUEE_MODE_RESERVED_2  */
#define MARQUEE_MODE_RESERVED_3	(0x20)      /*!<   MARQUEE_MODE_RESERVED_3  */
#define MARQUEE_MODE_RESERVED_4	(0x40)      /*!<   MARQUEE_MODE_RESERVED_4  */
#define MARQUEE_MODE_RESERVED_5	(0x80)      /*!<   MARQUEE_MODE_RESERVED_5  */
/* @} */


/************************************************************************
* API GFX FUNCTION PROTOTYPES
************************************************************************/
/*! \ingroup apigfx_functions
 * @{
 */

/******************************************************************************
 * Function: APIMarqueeCreate
 ******************************************************************************/
 /*!
 *
 * \brief      .        Attempt to construct a marquee with the given parameters, and
 *                      if successful add to the internal list ready for updates.
 *
 * \param[in]  .        area		Area TAG for screen display
 *                      x,y,w,h	    	Position and size of marquee on screen.
 *                      text	    	Text to scroll.
 *                      ff	        	Fontformat describing marquee text.
 *                      scrollStep		Number of pixels to "update" by.
 *                  	marquee_mode	    	Marquee display mode bitmask.
 *                      tick_Delay		Ms between updates.
 *                      border	    	Pixel width of any border to apply.
 *                      group_id	    	Id to associate for group deletion.
 *                      id	        	Pointer to return result, giving unique id for
 *                                  	this marquee if successfully created.
 *
 * \return     .       status
 *                     OK                - success
 *                     ILLEGAL_PARAMETER - invalid parameter passed
 *                     ERROR             - failure
 *
 ******************************************************************************/
extern STATUS APIMarqueeCreate( TAG area, USHORT x, USHORT y, USHORT w, USHORT h, UBYTE *text, FONT_FORMAT *ff,
                                USHORT scroll_step, UBYTE marquee_mode, USHORT tick_delay, USHORT border,
                               	ULONG group_id, ULONG *id );

/******************************************************************************
 * Function: APIMarqueeDestroy
 ******************************************************************************/
 /*!
 *
 * \brief      .        Search the active list for a marquee with the given unique
 *                      ID and delete it.
 *
 * \param[in]  .        id      Unique ID of the marquee to remove.
 *
 * \param[out] .
 *
 * \return     .       status
 *                     OK                - success
 *                     ERROR             - if the ID was not recognized.
 *
 ******************************************************************************/
extern STATUS APIMarqueeDestroy( ULONG id );

/******************************************************************************
 * Function: APIMarqueeDestroyGroup
 ******************************************************************************/
 /*!
 *
 * \brief      .        Walk the active list and delete any marquee which
 *                      has the given group ID.
 *
 * \param[in]  .        group_id	    	Group ID of the marquee(s) to remove.
 *
 * \param[out] .
 *
 * \return     .        OK                - success
 *
 ******************************************************************************/
extern STATUS APIMarqueeDestroyGroup( ULONG group_id );
/* @} */

/* ---- End of MARQUEE ---------- */

/******************************************************************************
 * Function: APIRegisterForGFXKeyEvents
 ******************************************************************************/
 /*!
 *^M
 * \brief      .        Registers the callback to be invoked upon key press^M
 *                      registers the KH_HandleKey as the handler^M
 * \param[in]  .        ^M
 *^M
 * \param[out] .^M
 * \return     .        OK                - success^M
 * ^M
 ******************************************************************************/
unsigned int APIRegisterForGFXKeyEvents(void);


/******************************************************************************
 * Function: APIUnRegisterGXFKeyEvents
 ******************************************************************************/
 /*!
 *^M
 * \brief      .        UnRegisters the callback. When unregisters happens during a key^M
 *                      press, there is chance of crash in callback invocation. This function^M
 *                      needs to be invoked after fixing this synchonization issue with KH_HandleKey.   ^M
 * \param[in]  .        ^M
 *^M
 * \param[out] .^M
 * \return     .        OK                - success^M
 * ^M
 ******************************************************************************/
unsigned int APIUnRegisterGXFKeyEvents(void);
#endif
