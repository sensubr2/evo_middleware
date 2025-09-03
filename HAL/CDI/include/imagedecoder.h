/*
Copyright ((c)) NDS Limited 2005-2020

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source CDI
Specification file in XML format.
*/
/*
CDI Issue 25
*/

/*
CDI header file for the image decoder device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_IMAGEDECODER_H__
#define __NDS_CDI_IMAGEDECODER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>
#include <graphics.h>

/* Definitions and types. */
/* Capabilities Version  definitions. */
#define IMAGE_DECODER_CAP_V0    (0x00000001U)

/* Still Image Type  definitions. */
#define IMAGE_DECODER_ENCODED_FORMAT_JPEG    (0x00000001U)
#define IMAGE_DECODER_ENCODED_FORMAT_PNG     (0x00000002U)
#define IMAGE_DECODER_ENCODED_FORMAT_GIF     (0x00000004U)

/* Event  definitions. */
#define IMAGE_DECODER_EVENT_IMAGE_DECODED          (0x00000001U)
#define IMAGE_DECODER_EVENT_UNRECOVERABLE_ERROR    (0x00000002U)

/* Scaling Support  definitions. */
#define IMAGE_DECODER_SCALE_1_2    (0x00000001U)
#define IMAGE_DECODER_SCALE_1_4    (0x00000002U)
#define IMAGE_DECODER_SCALE_1_8    (0x00000004U)
#define IMAGE_DECODER_SCALE_2_1    (0x00000010U)
#define IMAGE_DECODER_SCALE_4_1    (0x00000020U)
#define IMAGE_DECODER_SCALE_8_1    (0x00000040U)

/* ImageDecoderCapsEx structure */
typedef struct ImageDecoderCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} ImageDecoderCapsEx;

/* JPEG Application Marker Tag  definitions. */
#define IMAGE_DECODER_JPEG_MARKER_APP0     (0x00000001U)
#define IMAGE_DECODER_JPEG_MARKER_APP1     (0x00000002U)
#define IMAGE_DECODER_JPEG_MARKER_APP14    (0x00000004U)

/* JPEG Start of Frame Marker Tag (ITU-T T.81)  definitions. */
#define IMAGE_DECODER_JPEG_MARKER_SOF0     (0x00000001U)
#define IMAGE_DECODER_JPEG_MARKER_SOF1     (0x00000002U)
#define IMAGE_DECODER_JPEG_MARKER_SOF2     (0x00000004U)
#define IMAGE_DECODER_JPEG_MARKER_SOF3     (0x00000008U)
#define IMAGE_DECODER_JPEG_MARKER_SOF5     (0x00000010U)
#define IMAGE_DECODER_JPEG_MARKER_SOF6     (0x00000020U)
#define IMAGE_DECODER_JPEG_MARKER_SOF7     (0x00000040U)
#define IMAGE_DECODER_JPEG_MARKER_SOF9     (0x00000080U)
#define IMAGE_DECODER_JPEG_MARKER_SOF10    (0x00000100U)
#define IMAGE_DECODER_JPEG_MARKER_SOF11    (0x00000200U)
#define IMAGE_DECODER_JPEG_MARKER_SOF13    (0x00000400U)
#define IMAGE_DECODER_JPEG_MARKER_SOF14    (0x00000800U)
#define IMAGE_DECODER_JPEG_MARKER_SOF15    (0x00001000U)

/* JPEG Source Colour Format  definitions. */
#define IMAGE_DECODER_JPEG_SRC_COLOUR_FORMAT_GRAYSCALE    (0x00000001U)
#define IMAGE_DECODER_JPEG_SRC_COLOUR_FORMAT_RGB          (0x00000002U)
#define IMAGE_DECODER_JPEG_SRC_COLOUR_FORMAT_Y4UV2        (0x00000004U)
#define IMAGE_DECODER_JPEG_SRC_COLOUR_FORMAT_Y4U2V2       (0x00000008U)
#define IMAGE_DECODER_JPEG_SRC_COLOUR_FORMAT_YCBCR        (0x00000010U)
#define IMAGE_DECODER_JPEG_SRC_COLOUR_FORMAT_CMYK         (0x00000020U)
#define IMAGE_DECODER_JPEG_SRC_COLOUR_FORMAT_YCBCRK       (0x00000040U)

/* ImageDecoderCapsV0 structure */
typedef struct ImageDecoderCapsV0_cdi
{
    uint32_t   features;
    uint32_t   imageFormats;
    Dimension  imageMax;
    uint32_t   appMarkers;
    uint32_t   sofMarkers;
    uint32_t   srcColourFormats;
} ImageDecoderCapsV0;

/* ImageDecoderCompressedImage structure */
typedef struct ImageDecoderCompressedImage_cdi
{
    uint32_t  imageFormat;
    void      *compressedImage;
    uint32_t  length;
} ImageDecoderCompressedImage;

/* ImageDecoderDestinationPixelFormats structure */
typedef struct ImageDecoderDestinationPixelFormats_cdi
{
    uint32_t  pixelFormats;
} ImageDecoderDestinationPixelFormats;

/* ImageDecoderDestinationScaleOptions structure */
typedef struct ImageDecoderDestinationScaleOptions_cdi
{
    uint32_t  pixelFormat;
    uint32_t  horizontalScaling;
    uint32_t  verticalScaling;
} ImageDecoderDestinationScaleOptions;

/* ImageDecoderBufferRequirements structure */
typedef struct ImageDecoderBufferRequirements_cdi
{
    uint32_t   pixelFormat;
    uint32_t   horizontalScaling;
    uint32_t   verticalScaling;
    Dimension  imageDimensions;
    uint32_t   numBytesPerLine;
    uint32_t   alignment;
    uint32_t   additionalStorage;
    uint32_t   additionalStorageAlignment;
} ImageDecoderBufferRequirements;

/* Decode Destination  definitions. */
#define IMAGE_DECODER_DEST_SURFACE    (0x00000001U)
#define IMAGE_DECODER_DEST_BITMAP     (0x00000002U)

typedef BitmapDescriptor ImageDecoderBitmap;

/* ImageDecoderDest structure */
typedef struct ImageDecoderDest_cdi
{
    uint32_t  destinationType;
    uint32_t  pixelFormat;
    uint32_t  horizontalScaling;
    uint32_t  verticalScaling;
    union
    {
        uint8_t             surfaceID;
        ImageDecoderBitmap  bitmap;
    } u;
    void      *additionalStorage;
    uint32_t  additionalSize;
} ImageDecoderDest;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == IMAGE_DECODER_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define IMAGE_DECODER_SUBSCRIBE_EVENTS                (int)CDI_IOW_I(CDI_GRAPHICS_ID, (CDI_DEV_IMAGE_DECODER_BASE+0U))

/* int ioctl(int fd,
             int request == IMAGE_DECODER_GET_EVENTS,
             int *events);
*/
#define IMAGE_DECODER_GET_EVENTS                      (int)CDI_IOR_I(CDI_GRAPHICS_ID, (CDI_DEV_IMAGE_DECODER_BASE+1U))

/* int ioctl(int fd,
             int request == IMAGE_DECODER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define IMAGE_DECODER_GET_CAPS_EX_VERSIONS            (int)CDI_IOR_T(CDI_GRAPHICS_ID, (CDI_DEV_IMAGE_DECODER_BASE+2U), uint32_t)

/* int ioctl(int fd,
             int request == IMAGE_DECODER_GET_CAPS_EX,
             ImageDecoderCapsEx *arg);
*/
#define IMAGE_DECODER_GET_CAPS_EX                     (int)CDI_IORW_T(CDI_GRAPHICS_ID, (CDI_DEV_IMAGE_DECODER_BASE+3U), ImageDecoderCapsEx)

/* int ioctl(int fd,
             int request == IMAGE_DECODER_SRC_COMPRESSED_IMAGE,
             ImageDecoderCompressedImage *details);
*/
#define IMAGE_DECODER_SRC_COMPRESSED_IMAGE            (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_IMAGE_DECODER_BASE+4U), ImageDecoderCompressedImage)

/* int ioctl(int fd,
             int request == IMAGE_DECODER_GET_DEST_PIXEL_FORMATS,
             ImageDecoderDestinationPixelFormats *formats);
*/
#define IMAGE_DECODER_GET_DEST_PIXEL_FORMATS          (int)CDI_IOR_T(CDI_GRAPHICS_ID, (CDI_DEV_IMAGE_DECODER_BASE+5U), ImageDecoderDestinationPixelFormats)

/* int ioctl(int fd,
             int request == IMAGE_DECODER_GET_SCALE_OPTIONS,
             ImageDecoderDestinationScaleOptions *scaleOptions);
*/
#define IMAGE_DECODER_GET_SCALE_OPTIONS               (int)CDI_IORW_T(CDI_GRAPHICS_ID, (CDI_DEV_IMAGE_DECODER_BASE+6U), ImageDecoderDestinationScaleOptions)

/* int ioctl(int fd,
             int request == IMAGE_DECODER_GET_BUFFER_REQUIREMENTS,
             ImageDecoderBufferRequirements *details);
*/
#define IMAGE_DECODER_GET_BUFFER_REQUIREMENTS         (int)CDI_IORW_T(CDI_GRAPHICS_ID, (CDI_DEV_IMAGE_DECODER_BASE+7U), ImageDecoderBufferRequirements)

/* int ioctl(int fd,
             int request == IMAGE_DECODER_START,
             ImageDecoderDest *dest);
*/
#define IMAGE_DECODER_START                           (int)CDI_IOW_T(CDI_GRAPHICS_ID, (CDI_DEV_IMAGE_DECODER_BASE+8U), ImageDecoderDest)

/* int ioctl(int fd,
             int request == IMAGE_DECODER_ABORT);
*/
#define IMAGE_DECODER_ABORT                           (int)CDI_IO(CDI_GRAPHICS_ID, (CDI_DEV_IMAGE_DECODER_BASE+9U))

#endif
/* End of File. */
