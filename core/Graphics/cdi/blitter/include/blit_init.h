/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MHC-Graphics
*  Task/Module Name    : batch blit
*  File Name           : blit_list.h
*  Description         : This file would be used to maintain prototypes
*                        for batch blit APIs.
*  Author              : Uvaraja P
******************************************************************************/

#ifndef __BLIT_INIT_H__
#define __BLIT_INIT_H__

#include <string.h> /*memset*/
#include <ucos.h> /*ULONG*/
#include "davinciapi.h"/*int32_t*/
#include <common.h> /*Required for real function*/
#include <fcntl.h>/*Required for real function*/
#include <sys/types.h>
#ifndef  BMOCK_TEST_ENABLE /* Not required for BMOCK */
#include<unistd.h>
#endif
#include <errno.h> /*Required for real function*/
#include <blitter.h>
#include "davincidebug.h" /*GRAPHICS_CDI_DEBUG_OUTPUT*/
#include "cdi.h" /*CDI_OK*/
#include "cdi_blitter.h" /*BLITTER PRTOTYPE*/
#ifdef GRAPHICS_COMPACTION_THROUGH_BLITTER
#include "api_cmm.h"
#endif
typedef union tagBlitterOperationParameter
{
    BlitterFillAreaOperation opFillArea;
    BlitterBlendAreaOperation opBlend;
    BlitterResizeAreaOperation opResizeArea;
    BlitterResizeAndBlendAreaOperation opResizeAndBlend;
    BlitterCopyAreaOperation opCopyArea;
    BlitterShadeAreaOperation opShadeArea;

}BlitterOperationParameter;

int32_t Blitter_APILock(uint16_t timeout);
void Blitter_APIUnLock(void);
void Blitter_PopulateBlitBufferExFromCanvasWithoutDataPtr(DavinciCanvas *canvas, BlitterBufferEx *blitBuffer);
int32_t Blitter_GetSrcAndDestBlitterBufferEx(BlitterOperation *blitOperation, BlitterBufferEx **srcBlitBuffer, BlitterBufferEx **dstBlitBuffer);
void Blitter_LockCanvasAndUpdateBlitBufferExWithDataPtr(DavinciCanvas *canvas, BlitterBufferEx *blitBuffer);
void Blitter_GetBlitBufferExFromCanvas(DavinciCanvas *canvas, BlitterBufferEx *blitBuffer);
void Blitter_ReleaseCanvas(DavinciCanvas *canvas);
int32_t Blitter_GetBlitterDeviceFD(void);
DavinciBlitter * Blitter_GetCapabilities(void);
uint32_t Blitter_GetCapVersion(void);
int32_t blitter_getBlitterOperationCaps(BlitterOperationCaps *blitterOperationCaps);
uint32_t Blitter_GetMaxOpList(void);
int32_t Blitter_Init(void);
uint32_t Blitter_GetSourcePixelFormat(void);
void Blitter_DeInit(void);
int32_t openBlitterDevice(void);

#ifdef GRAPHICS_COMPACTION_THROUGH_BLITTER
OVERRIDE_MEMMOVE getBlitterMemmoveFunction(void);
#endif

#endif /* __BLIT_INIT_H__ */

