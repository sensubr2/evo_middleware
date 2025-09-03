/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Fusion 1 (F1)
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  drvvideoout.h
*  Author              :  Edd Beale
*  Originated          :  16/08/2005
*
*  Description         :  Internal header file for Video Output Module
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   ravis  $$Date:   Jul 24 2006 14:13:52  $
*
******************************************************************************/
/*CQ=>ULive00863867 -Compatibility of SHIM code for both Little and big endian - v1.76 */
/* CQ=>ULive01471055 - HDMI start fails after soft reboot CI_303 */

#ifndef DRVVIDEOOUT_H_INCLUDED
#define DRVVIDEOOUT_H_INCLUDED

#include <stdint.h>
#include <stdbool.h>

#include <common.h>
#include <surface.h>
#include <blender.h>
#include <viewport.h>
#include "type.h"
#include "hditype.h"
#include "hdivideo.h"


#define IS_HDMIDVI_PORT(x)  ((x == DVI) || (x == HDMI))
typedef enum
{
    VO_SURFACE_STILL=0,
    VO_SURFACE_VIDEO=1,
    VO_SURFACE_OSD=2,
    VO_SURFACE_ILLEGAL=0xff
} VoSurfaceType;

/*Maintain the order of enum values*/
typedef enum
{
   VO_VIEWPORT_STILL=0,
   VO_VIEWPORT_VIDEO=1,
   VO_VIEWPORT_OSD=2,
   VO_VIEWPORT_ILLEGAL=0xff
}VoViewportType;

/* Gets the surface number of the specified surface type */
extern HDI_STATUS VoSurfaceGetSurfaceNumber(VoSurfaceType surfaceType, uint8_t ucindex, uint8_t *pSurfaceNumber);
extern HDI_STATUS VoSurfaceGetWindowAlignment(int surface);
extern HDI_STATUS VoAttachViewportToSurface(ViewportAttach viewport,int viewportid);

/* Gets the supported formats, clut formats, max dimensions and whether the surface supports
   read/write access */
extern HDI_STATUS VoSurfaceGetInfo(uint8_t surfaceNumber, uint32_t *pPixelFormats,
                                       uint32_t *pClutFormats, Dimension *pMaxDimension,
                                       bool *pReadWrite);


/* Sets the format, clut format and dimensions of the specified surface */
/* NOTE: For surfaces that are to be attached to a decoder,
         VoSurfaceAttachDecoder must already have been called */
extern HDI_STATUS VoSurfaceSetConfig(uint8_t surfaceNumber, SurfaceConfiguration *pSurfaceConfig);

/* Mmaps the desired surface and returns a pointer to it and the size of the mapped area in bytes */
/* NOTE: Surfaces not supporting read/write access cannot be mmapped */
/* NOTE: Data written to the area of memory returned by this call will not be displatyed until
         msync() is called */
/* NOTE: VoSurfaceSetConfig must have already been called */
extern HDI_STATUS VoSurfaceMmap(uint8_t surfaceNumber, void **pSurfaceBaseAddr,
                                     uint32_t *pSurfaceMmappedSize);

/* Returns a filled in SurfaceScanlineInformation structure */
/* NOTE: VoSurfaceSetConfig must have already been called */
extern HDI_STATUS VoSurfaceGetScanlineInfo(uint8_t surfaceNumber,
                                                SurfaceScanlineInformation *pScanlineInfo);

/* Writes the given data buffer to the specified surface, at the specified offset */
/* NOTE: VoSurfaceSetConfig must have already been called */
extern HDI_STATUS VoSurfaceWriteData(uint8_t surfaceNumber, const void *pData,
                                          uint32_t dataLen, uint32_t offset);

/* Sets the CLUT of the specified surface */
/* NOTE: VoSurfaceSetConfig must have already been called */
extern HDI_STATUS VoSurfaceSetCLUT(uint8_t surfaceNumber, SurfaceCLUT *pSurfaceClut);

/* Enables/Disables the specified surface */
/* NOTE: VoSurfaceSetConfig must have already been called */
/* NOTE: The Offscreen surface cannot be enabled */
extern HDI_STATUS VoViewPortEnable(uint8_t viewport,bool enable);
extern HDI_STATUS HDI2CDIEnableOSD(int decoder,int viewport,BOOLEAN enable);

/* Blanks/Unblanks the specified surface */
/* NOTE: VoSurfaceSetConfig must have already been called */
/* NOTE: This function only works for surfaces of type VO_SURFACE_VIDEO and VO_SURFACE_STILL */
extern HDI_STATUS VoViewPortVideoBlank(uint8_t viewport, bool blank);

extern HDI_STATUS VoGetViewPortIds(int *viewport,int surface,int *numviewports);

/* Attaches a decoder device to the speciifed surface */
/* NOTE: this must be called before  VoSurfaceSetConfig */
extern HDI_STATUS VoSurfaceAttachDecoder(uint8_t surfaceNumber, DeviceName *pDecoderDevice);

/* Sets the zlist of the OSD surfaces in the blender */
/* pZlist contains a list of surfaceNumbers, as returned by VoSurfaceGetSurfaceNumber */
/* NOTE: zlistLen should never be greater than the total number of OSD surfaces */
extern HDI_STATUS VoBlenderOSDSetZlist(uint8_t *pZlist, uint8_t zlistLen);

/* Gets the supported pixel formats of the background colour */
/* Returns FEATURE_NOT_SUPPORTED if the blender does not support BG colour */
extern HDI_STATUS VoBlenderGetBGColourFormats(uint32_t *pPixelFormats);

/* Sets the background colour */
extern HDI_STATUS VoBlenderSetBGColour(BlenderBackgroundColour *pBackgroundColour);

/* Opens the specified A/V Outlet device and prints its capabilities to DBG_MSG */
extern HDI_STATUS VoOpenAVOutlet(char *devName, int *pFd);
extern HDI_STATUS VoOpenDigitalOutlet(char *devName, int *pFd);

/* Closes the specified A/V Outlet device and resets the fd to -1 */
extern HDI_STATUS VoCloseAVOutlet(int *pFd);
extern HDI_STATUS VoCloseDigitalOutlet(int *pFd);

/* Sets the audio mode for the HDMI digital output */
extern HDI_STATUS VoSetHDMIAudioMode(uint8_t audioMode);
extern void VoSetTeletextPid(int pid);

extern HDI_STATUS VOGetDecoderOutputCapabilities(DECODER_OUTPUT_CAPABILITY *pDecOpCaps);
extern HDI_STATUS VOEnableAVmixer(int avMixerId,int enable);

#endif /* DRVVIDEOOUT_H_INCLUDED */
