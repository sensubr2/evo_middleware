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
CDI header file for the i-frame decoder device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_IFRAMEDECODER_H__
#define __NDS_CDI_IFRAMEDECODER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* IframeDecoder Event definitions. */
#define IFRAME_DECODER_EVENT_UNRECOVERABLE_ERROR    (0x00000001U)
#define IFRAME_DECODER_EVENT_IFRAME_DECODED         (0x00000002U)

/* IframeDecoderCaps structure */
typedef struct IframeDecoderCaps_cdi
{
    uint32_t  streamFormats;
    uint32_t  inputBufferSize;
    uint8_t   sharedHardwareDecoder;
    uint8_t   sharedHardwareDecoderIndex;
} IframeDecoderCaps;

/* IframeDecoderConfiguration structure */
typedef struct IframeDecoderConfiguration_cdi
{
    uint32_t  streamFormat;
} IframeDecoderConfiguration;

/* Info Present definitions. */
#define IFRAME_DECODER_PARAMETER_VIDEO_RESOLUTION    (0x00000001U)
#define IFRAME_DECODER_PARAMETER_SCANTYPE            (0x00000002U)
#define IFRAME_DECODER_PARAMETER_DAR                 (0x00000004U)
#define IFRAME_DECODER_PARAMETER_SAR                 (0x00000008U)

/* IframeParameters structure */
typedef struct IframeParameters_cdi
{
    uint32_t   infoPresent;
    Dimension  videoResolution;
    uint8_t    aspectRatio;
    uint8_t    scanType;
} IframeParameters;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == IFRAME_DECODER_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define IFRAME_DECODER_SUBSCRIBE_EVENTS         (int)CDI_IOW_I(CDI_DECODERS_ID, (CDI_DEV_IFMDEC_BASE+0U))

/* int ioctl(int fd,
             int request == IFRAME_DECODER_GET_EVENTS,
             int *events);
*/
#define IFRAME_DECODER_GET_EVENTS               (int)CDI_IOR_I(CDI_DECODERS_ID, (CDI_DEV_IFMDEC_BASE+1U))

/* int ioctl(int fd,
             int request == IFRAME_DECODER_GET_CAPS,
             IframeDecoderCaps *arg);
*/
#define IFRAME_DECODER_GET_CAPS                 (int)CDI_IOR_T(CDI_DECODERS_ID, (CDI_DEV_IFMDEC_BASE+2U), IframeDecoderCaps)

/* int ioctl(int fd,
             int request == IFRAME_DECODER_CONFIGURE,
             IframeDecoderConfiguration *config);
*/
#define IFRAME_DECODER_CONFIGURE                (int)CDI_IOW_T(CDI_DECODERS_ID, (CDI_DEV_IFMDEC_BASE+3U), IframeDecoderConfiguration)

/* int ioctl(int fd,
             int request == IFRAME_DECODER_START);
*/
#define IFRAME_DECODER_START                    (int)CDI_IO(CDI_DECODERS_ID, (CDI_DEV_IFMDEC_BASE+4U))

/* int ioctl(int fd,
             int request == IFRAME_DECODER_ABORT);
*/
#define IFRAME_DECODER_ABORT                    (int)CDI_IO(CDI_DECODERS_ID, (CDI_DEV_IFMDEC_BASE+5U))

/* int ioctl(int fd,
             int request == IFRAME_DECODER_GET_PARAMETERS,
             IframeParameters *arg);
*/
#define IFRAME_DECODER_GET_PARAMETERS           (int)CDI_IOR_T(CDI_DECODERS_ID, (CDI_DEV_IFMDEC_BASE+6U), IframeParameters)

#endif
/* End of File. */
