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
*  Task/Module Name    :
*  File Name           :  davinci_profiling.c
*  Author              :
*  Originated          :
*
*******************************************************************************/

#ifdef ENABLE_GRAPHICS_PROFILING
/* Enables/Disables the Graphics profiling */

#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>

#include "type.h"
#include "ucos.h"
#include "apitype.h"
#include "xtvtypes.h"
#include "device.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "davinciapi.h"
#include "davinciconfig.h"
#include "davinciglob.h"
#include "davinci2d.h"
#include "softwarerender.h"
#include "davinciwm.h"
#include "davincifm.h"
#include "davinciheap.h"
#include "api_cmm.h"
#include "davincidebug.h"
#include "cdi.h"
#include "plane.h"

#include "davinci_profiling.h"
#include "apigui.h"

BLIT_PROFILING_NODE *blit_profiling_head = NULL;
FILL_PROFILING_NODE  *fill_profiling_head = NULL;
REFRESH_TASK_PROFILING_NODE *refresh_task_profiling_head = NULL;
COMPACTION_PROFILING_NODE *compaction_profiling_head = NULL;
DECODE_PROFILING_NODE *decode_profiling_head = NULL;
DRAWTEXT_PROFILING_NODE *drawtext_profiling_head = NULL;
SUBTITLES_PROFILING_NODE *subtitles_profiling_head = NULL;
CANVAS_PROFILING_NODE *canvas_profiling_list = NULL;
CANVAS_PROFILING_NODE *canvas_profiling_last = NULL;

extern DavinciCanvas *dynamic_canvas_list_head;

#ifdef STATIC_MEM_ALLOC
 BLIT_PROFILING_NODE blit_array[BLIT_PROFILING_LIMIT];
 FILL_PROFILING_NODE fill_array[FILL_PROFILING_LIMIT];
 REFRESH_TASK_PROFILING_NODE refreshtask_array[REFRESH_TASK_PROFILING_LIMIT];
 DECODE_PROFILING_NODE decode_array[DECODE_PROFILING_LIMIT];
 DRAWTEXT_PROFILING_NODE drawtext_array[DRAWTEXT_PROFILING_LIMIT];
 CANVAS_PROFILING_NODE canvas_array[CANVAS_PROFILING_LIMIT];
 SUBTITLES_PROFILING_NODE subtitles_array[SUBTITLES_PROFILING_LIMIT];
 COMPACTION_PROFILING_NODE compaction_array[COMPACTION_PROFILING_LIMIT];
#endif /* STATIC_MEM_ALLOC */

GRAPHICS_OPERATIONS_PROFILING_NODE graphics_operations_array[NO_OF_GRAPHICS_OPERATIONS];

unsigned char f_enable_graphic_profiling = FALSE;

int32_t peak_mem = 0, mem_prof_start = 0, cache_hit_count = 0,canvas_total_memory = 0,plane_total_memory = 0;

int32_t createCanvasCount = 0, createCanvasImageCount = 0, createCachedCanvasImageCount = 0;
uint32_t totalContigMemUsage = 0;

USHORT blit_calls,compaction_calls, fill_calls, decode_calls, drawtext_calls, canvas_calls, refresh_task_calls, subtitles_calls;
uint32_t blit_time,compaction_time, fill_time, decode_time, drawtext_time, refresh_task_time;


struct timeval profiling_start_time;


int time_difference(struct timeval *now, struct timeval *thn)
{   int rc;
    rc = ((now->tv_usec - thn->tv_usec) / 1000);
    rc += (int)((now->tv_sec - thn->tv_sec) * 1000);
    return rc;
}

void* ProfilingMyalloc(uint32_t size, USHORT l_index, DAVINCI_OPERATION_TYPE operation)
{
#ifdef STATIC_MEM_ALLOC
switch(operation)
{
    case OPERATION_DRAW_RECT:
    case OPERATION_FILL_RECT:
    case OPERATION_CLEAR_RECT:
        return &fill_array[l_index];

    case OPERATION_BLIT:
        return &blit_array[l_index];

    case OPERATION_DRAW_IMAGE:
    case OPERATION_CREATE_CANVAS_FROM_IMAGE_DATA:
    case OPERATION_IFRAME_DECODING:
        return &decode_array[l_index];

    case OPERATION_DRAWTEXT:
        return &drawtext_array[l_index];

    case OPERATION_CREATE_CANVAS:
        return &canvas_array[l_index];

    case OPERATION_SUBTITLES:
        return &subtitles_array[l_index];

    case OPERATION_REFRESH_TASK:
        return &refreshtask_array[l_index];

    case OPERATION_BlitterHW_BatchMemmove:
        return &compaction_array[l_index];
    default:
        DBG((CVR_API, MOD_PRF, "\n|----ProfilingMyalloc WRONG ENTRY ----|\n"));
		return NULL;
        break;
}
#else
return daVinciHEAP_allocate(size, DAVINCI_HEAP_USER_PROFILING);
#endif /* STATIC_MEM_ALLOC */
}

/*Once the peak memoryu is hit, all the nodes in the graphics profiling should be marked TRUE,*
denoting the canvas created has contributed for peak memory*/
void setMemoryPeakBit_CanvasList(void)
{
    CANVAS_PROFILING_NODE *canvasprofiling = NULL;

    canvasprofiling = canvas_profiling_list;

    if (canvasprofiling != NULL)
    {
        do
        {
            if(canvasprofiling->in_use == TRUE)
            {
                canvasprofiling->mark_peak = TRUE;
            }
            canvasprofiling = canvasprofiling->next;
        }while(canvasprofiling != canvas_profiling_list);
    }
}

/*When a particular canvas is deleted, the corresponding node in graphics profiling should be marked as not in use*/
void deleteCanvasProfiling(DavinciCanvas *canvas)
{
    if(canvas != NULL)
    {
        /*canvasProfilingPlaceHolder is associated with dynamic canvases only !!*/
        if (canvas->driver->type == DRIVER_TYPE_DYNAMIC)
        {
            if(((CANVAS_PROFILING_NODE*)(canvas->canvasProfilingPlaceHolder)) != NULL)
                ((CANVAS_PROFILING_NODE*)(canvas->canvasProfilingPlaceHolder))->in_use = FALSE;
            canvas_total_memory -= ((canvas->driver->pfBytesPerPixel())*(canvas->driverData->width)*(canvas->driverData->height));\
        }
    }
}

void UpdateCanvasNode(DavinciCanvas *returnResult, int clear_rect_time_taken, DAVINCI_OPERATION_TYPE operation_type, UBYTE taskId, int32_t status)
{
    if(f_enable_graphic_profiling == TRUE)
    {
        updateProfilingCanvasList(returnResult, clear_rect_time_taken, operation_type, taskId, status);

        if((canvas_total_memory > CANVAS_PEAK_MEMORY) &&  (canvas_total_memory > peak_mem))
        {
            peak_mem = canvas_total_memory;

            setMemoryPeakBit_CanvasList();
        }

        if(returnResult != NULL && returnResult->canvasProfilingPlaceHolder != NULL)
        {
            ((CANVAS_PROFILING_NODE *)(returnResult->canvasProfilingPlaceHolder))->cachePriority = CACHE_NOT_APPLICABLE;
            ((CANVAS_PROFILING_NODE *)(returnResult->canvasProfilingPlaceHolder))->cacheId = CACHE_NOT_APPLICABLE;
			memset(((CANVAS_PROFILING_NODE *)(returnResult->canvasProfilingPlaceHolder))->imageName,0,DAVINCI_IMAGE_LENGTH);
        }
    }
}

char* CanvasTypeToString(int32_t input)
{
  switch(input)
  {
    case DRIVER_TYPE_ONSCREEN :
        return "ONSCREEN";

    case DRIVER_TYPE_OFFSCREEN :
        return "OFFSCREEN";

    case DRIVER_TYPE_DYNAMIC:
        return "DYNAMIC";

    case DRIVER_TYPE_ANIMATION :
        return "ANIMATION";

    case DRIVER_TYPE_DYNAMIC_SURFACE :
        return "DYNSURFACE";

    default :
        return "NOT_KNOWN";
  }
}

char* GetOperationType(DAVINCI_OPERATION_TYPE operation)
{
  switch(operation)
  {
    case OPERATION_DRAW_RECT : return "Draw Rect";
    case OPERATION_FILL_RECT : return "Fill Rect";
    case OPERATION_CLEAR_RECT : return "Clear Rect";
    case OPERATION_DRAW_IMAGE : return "Draw Image";
    case OPERATION_CREATE_CANVAS_FROM_IMAGE_DATA : return "Canvas Image";
    case OPERATION_IFRAME_DECODING : return "I Frame";
    case OPERATION_BLIT : return "Blit";
    case OPERATION_DRAWTEXT : return "Draw Text";
    case OPERATION_DRAWTEXT_FITWIDTH : return "DT FitWidth";
    case OPERATION_CREATE_CANVAS : return "Create Canvas";
    case OPERATION_CREATE_CACHED_CANVAS : return "Create Cached Canvas";
    case OPERATION_GET_CACHED_CANVAS : return "Get Cached Canvas";
    case OPERATION_DescribePersonality : return "DescribePersonality";
    case OPERATION_ConnectApplication : return "ConnectApplication";
    case OPERATION_DisconnectApplication : return "DisconnectApplication";
    case OPERATION_ControlFeatures : return "ControlFeatures";
    case OPERATION_RegisterFont : return "RegisterFont";
    case OPERATION_UnregisterFont: return "UnregisterFont";
    case OPERATION_GetExclusiveMode: return "GetExclusiveMode";
    case OPERATION_ReleaseExclusiveMode : return "ReleaseExclusiveMode" ;
    case OPERATION_ScreenFlip : return "ScreenFlip";
    case OPERATION_CheckExclusiveMode : return "CheckExclusiveMode";
    case OPERATION_ResetPalette : return "ResetPalette";
    case OPERATION_SetPaletteRange : return "SetPaletteRange";
    case OPERATION_RemapCanvas : return "RemapCanvas";
    case OPERATION_DestroyCanvas : return "DestroyCanvas";
    case OPERATION_CloneCanvas : return "CloneCanvas";
    case OPERATION_Sync : return "Sync";
    case OPERATION_GetCanvasDriverName  : return "GetCanvasDriverName";
    case OPERATION_CreateCanvasFromImageDataEx : return "CreateCanvasFromImageDataEx";
    case OPERATION_PurgeCanavsCache : return "PurgeCanvasCache";
    case OPERATION_GetImageSize : return "GetImageSize";
    case OPERATION_AsyncImageDecodeOnCanvas : return "AsyncImageDecodeOnCanvas";
    case OPERATION_AsyncImageDecodeCancel : return "AsyncImageDecodeCancel";
    case OPERATION_AsyncImageGetMaxRequest : return "AsyncImageGetMaxRequest";
    case OPERATION_CreateFont : return "CreateFont";
    case OPERATION_DestroyFont : return "DestroyFont";
    case OPERATION_ModifyFontStyle : return "ModifyFontStyle";
    case OPERATION_FillFontMetrics : return "FillFontMetrics";
    case OPERATION_EnableTextAliasing : return "EnableTextAliasing";
    case OPERATION_SetTextAliasingMode : return "SetTextAliasingMode";
    case OPERATION_SetTextMode : return "SetTextMode";
    case OPERATION_GetTextMode : return "GetTextMode";
    case OPERATION_SetLineWidth : return "SetLineWidth";
    case OPERATION_GetLineWidth : return "GetLineWidth";
    case OPERATION_SetGraphicColorARGB : return "SetGraphicColorARGB";
    case OPERATION_GetGraphicColorARGB : return "GetGraphicColorARGB";
    case OPERATION_SetBrushColorARGB : return "SetBrushColorARGB";
    case OPERATION_GetBrushColorARGB : return "GetBrushColorARGB";
    case OPERATION_SetTextColorARGB : return "SetTextColorARGB";
    case OPERATION_GetTextColorARGB : return "GetTextColorARGB";
    case OPERATION_SetTextBackColorARGB : return "SetTextBackColorARGB";
    case OPERATION_GetTextBackColorARGB : return "GetTextBackColorARGB";
    case OPERATION_SetTextShadowColorARGB : return "SetTextShadowColorARGB";
    case OPERATION_GetTextShadowColorARGB : return "GetTextShadowColorARGB";
    case OPERATION_SetXORMode : return "SetXORMode";
    case OPERATION_UnsetXORMode : return "UnsetXORMode";
    case OPERATION_GetOSDFormat : return "GetOSDFormat";
    case OPERATION_OnscreenLock : return "OnscreenLock";
    case OPERATION_OnscreenUnlock : return "OnscreenUnlock";
    case OPERATION_SkipOSDRefresh : return "SkipOSDRefresh";
    case OPERATION_DynamicMemConfig  : return "DynamicMemConfig ";
    case OPERATION_SetFont : return "SetFont";
    case OPERATION_SetFontEx : return "SetFontEx";
    case OPERATION_mapScripts : return "mapScripts";
    case OPERATION_getMaxNumberOfScalableFonts : return "getMaxNumberOfScalableFont";
    case OPERATION_getScriptId : return "getScriptId";
    case OPERATION_GetFont : return "GetFont";
    case OPERATION_GetFontCharacterEncoding : return "GetFontCharacterEncoding";
    case OPERATION_GetFontEngineType : return "GetFontEngineType";
    case OPERATION_TranslateCanvasOrigin : return "TranslateCanvasOrigin";
    case OPERATION_SetClip : return "SetClip";
    case OPERATION_GetClip : return "GetClip";
    case OPERATION_IntersectClipArea : return "IntersectClipArea";
    case OPERATION_ResetClipArea : return "ResetClipArea";
    case OPERATION_GetRealCanvasDimensions : return "GetRealCanvasDimensions";
    case OPERATION_DrawLine : return "DrawLine";
    case OPERATION_DrawPolyLine : return "DrawPolyLine";
    case OPERATION_DrawArc : return "DrawArc";
    case OPERATION_FillArc : return "FillArc";
    case OPERATION_DrawPolygon : return "DrawPolygon";
    case OPERATION_AdjustBrightness : return "AdjustBrightness";
    case OPERATION_ShadeRect : return "ShadeRect";
    case OPERATION_ReadRow : return "ReadRow";
    case OPERATION_DrawRow : return "DrawRow";
    case OPERATION_ReadBlock : return "ReadBlock";
    case OPERATION_DrawBlock : return "DrawBlock";
    case OPERATION_FontStringWidth : return "FontStringWidth";
    case OPERATION_FontCharWidth : return "FontCharWidth";
    case OPERATION_FontStringDimension : return "FontStringDimension";
    case OPERATION_BlitPaletteImageData2D : return "BlitPaletteImageData2D";
    case OPERATION_ScaleAndBlitBuffer : return "ScaleAndBlitBuffer";
    case OPERATION_ConvertTrueColortoSystemColor : return "ConvertTrueColortoSystemCo";
    case OPERATION_PixelVisible : return "PixelVisible";
    case OPERATION_SetColorTestAllowance : return "SetColorTestAllowance";
    case OPERATION_GetColorTestAllowance : return "GetColorTestAllowance";
    case OPERATION_GetPixel : return "GetPixel";
    case OPERATION_TestPixel : return "TestPixel";
    case OPERATION_GetCanvasBytesPerPixel : return "GetCanvasBytesPerPixel";
    case OPERATION_CreateLayer : return "CreateLayer";
    case OPERATION_CreateMultiPartLayer : return "CreateMultiPartLayer";
    case OPERATION_DestroyLayer : return "DestroyLayer";
    case OPERATION_GetLayerTotalFrames : return "GetLayerTotalFrames";
    case OPERATION_SetLayerAnimationSequence : return "SetLayerAnimationSequence";
    case OPERATION_GetLayerAnimationSequenceLength : return "GetLayerAnimationSequenceLength";
    case OPERATION_GetLayerAnimationSequenceIndex : return "GetLayerAnimationSequenceIndex";
    case OPERATION_SetLayerAnimationSequenceIndex : return "SetLayerAnimationSequenceIndex";
    case OPERATION_LayerAnimationNext : return "LayerAnimationNext";
    case OPERATION_LayerAnimationPrevious : return "LayerAnimationPrevious";
    case OPERATION_SetLayerReferencePoint : return "SetLayerReferencePoint";
    case OPERATION_GetLayerReferencePoint : return "GetLayerReferencePoint";
    case OPERATION_SetLayerPosition : return "SetLayerPosition";
    case OPERATION_GetLayerPosition : return "GetLayerPosition";
    case OPERATION_SetLayerPositionByReference : return "SetLayerPositionByReferenc";
    case OPERATION_GetLayerPositionByReference : return "GetLayerPositionByReferenc";
    case OPERATION_RenderLayer : return "RenderLayer";
    case OPERATION_GetLayerLastRenderRect : return "GetLayerLastRenderRect";
    case OPERATION_SetLayerTransform : return "SetLayerTransform";
    case OPERATION_GetLayerFrameSize : return "GetLayerFrameSize";
    case OPERATION_GetLayerVisibleFlag : return "GetLayerVisibleFlag";
    case OPERATION_SetLayerVisibleFlag : return "SetLayerVisibleFlag";
    case OPERATION_CreateTiledLayer : return "CreateTiledLayer";
    case OPERATION_DestroyTiledLayer : return "DestroyTiledLayer";
    case OPERATION_SetTiledLayerPosition : return "SetTiledLayerPosition";
    case OPERATION_GetTiledLayerPosition : return "GetTiledLayerPosition";
    case OPERATION_RenderTiledLayer : return "RenderTiledLayer";
    case OPERATION_GetTiledLayerWorldSize : return "GetTiledLayerWorldSize";
    case OPERATION_GetTiledLayerVisibleFlag : return "GetTiledLayerVisibleFlag";
    case OPERATION_SetTiledLayerVisibleFlag : return "SetTiledLayerVisibleFlag";
    case OPERATION_GetNextEvent : return "GetNextEvent";
    case OPERATION_PushStoredKeyPressEvent : return "PushStoredKeyPressEvent";
    case OPERATION_SendStoredKeyPressEvents : return "SendStoredKeyPressEvents";
    case OPERATION_SetKeyRepeatPeriod : return "SetKeyRepeatPeriod";
    case OPERATION_SendEvent : return "SendEvent";
    case OPERATION_SetEventHandler : return "SetEventHandler";
    case OPERATION_SendKeyEvent : return "SetKeyEvent";
    case OPERATION_CreateWindow : return "CreateWindow";
    case OPERATION_DestroyWindow : return "DestroyWindow";
    case OPERATION_DestroyAllWindowsForClient : return "DestroyAllWindowsForClient";
    case OPERATION_ShowWindow : return "ShowWindow";
    case OPERATION_HideWindow : return "HideWindow";
    case OPERATION_MoveWindow : return "MoveWindow";
    case OPERATION_GetWindowPos : return "GetWindowPos";
    case OPERATION_Repaint : return "Repaint";
    case OPERATION_GetActiveWindow : return "GetActiveWindow";
    case OPERATION_ActivateWindow : return "ActivateWindow";
    case OPERATION_BeginPaint : return "BeginPaint";
    case OPERATION_EndPaint : return "EndPaint";
    case OPERATION_NextWindow : return "NextWindow";
    case OPERATION_GetInputResolution : return "GetInputResolution";
    case OPERATION_GetCurrentOSDWidth : return "GetCurrentOSDWidth";
    case OPERATION_GetCurrentOSDHeight : return "GetCurrentOSDHeight";
    case OPERATION_WindowNavigate : return "WindowNavigate";
    case OPERATION_EnableOSD : return "EnableOSD";
    case OPERATION_UnLockOSD : return "UnLockOSD";
    case OPERATION_LockOSD : return "LockOSD";
    case OPERATION_EnableStillPlane : return "EnableStillPlane";
    case OPERATION_GetStillPlaneEnableStatus : return "GetStillPlaneEnableStatus";
    case OPERATION_SetStillMixWeight : return "SetStillMixWeight";
    case OPERATION_GetStillMixWeight : return "GetStillMixWeight";
    case OPERATION_SetStillInputWindow : return "SetStillInputWindow";
    case OPERATION_GetStillInputWindow : return "GetStillInputWindow";
    case OPERATION_SetStillOutputWindow : return "SetStillOutputWindow";
    case OPERATION_GetStillOutputWindow : return "GetStillOutputWindow";
    case OPERATION_GetStillPlaneDimensions : return "GetStillPlaneDimensions";
    case OPERATION_SetInputResolution : return "SetInputResolution";
    case OPERATION_SetOutputResolution : return "SetOutputResolution";
    case OPERATION_osd_update : return "OsdUpdate";
    case OPERATION_EnableOSDOutput : return "EnableOSDOutput";
    case OPERATION_IsOSDOutputEnabled  : return "IsOSDOutputEnabled";
    case OPERATION_errorstr : return "errorstr";
    case OPERATION_GetGlobalPaletteIndexForColor : return "GetGlobalPaletteIndexForColor";
    case OPERATION_ARGB2AYUV : return "ARGB2AYUV";
    case OPERATION_AYUV2ARGB : return "AYUV2ARGB";
    case OPERATION_GetSurfaceMemory : return "GetSurfaceMemory";
    case OPERATION_ReleaseSurfaceMemory : return "ReleaseSurfaceMemory";
    case OPERATION_UpdateSurface : return "UpdateSurface";
    case OPERATION_SetPixelFormat : return "SetPixelFormat";
    case OPERATION_CreateFontEx : return "CreateFontEx";
    case OPERATION_CopyPixels : return "CopyPixels";
    case OPERATION_GetFreeMemory : return "GetFreeMemory";
    case OPERATION_GetTotalMemory : return "GetTotalMemory";
    case OPERATION_GetUnfragMemory : return "GetUnfragMemory";
    case OPERATION_GetImageInfo : return "GetImageInfo";
    case OPERATION_NotifyOutputVideoWindowParams : return "NotifyOutputVideoWindowParams";
    case OPERATION_NotifyVideoPlaneStatus : return "NotifyVideoPlaneStatus";
    case OPERATION_CreateAnimation : return "CreateAnimation";
    case OPERATION_SetAnimationCfg : return "SetAnimationCfg";
    case OPERATION_StartAnimation : return "StartAnimation";
    case OPERATION_PauseAnimation : return "PauseAnimation";
    case OPERATION_ResumeAnimation : return "ResumeAnimation";
    case OPERATION_StopAnimation : return "StopAnimation";
    case OPERATION_DestroyAnimation : return "DestroyAnimation";
    case OPERATION_DestroyAllAnimations : return "DestroyAllAnimations";
    case OPERATION_HideAnimation : return "HideAnimation";
    case OPERATION_SetAnimationCallback : return "SetAnimationCallback";
    case OPERATION_SetAnimationZIndex : return "SetAnimationZIndex";
    case OPERATION_AnimationBringToFront : return "AnimationBringToFront";
    case OPERATION_AnimationSendToBack : return "AnimationSendToBack";
    case OPERATION_SetAnimationBoundary : return "SetAnimationBoundary";
    case OPERATION_GetZIndex : return "GetZIndex";
    case OPERATION_GroupCreate : return "GroupCreate";
    case OPERATION_GroupAdd : return "GroupAdd";
    case OPERATION_GroupGetCount : return "GroupGetCount";
    case OPERATION_GroupRemoveAll : return "GroupRemoveAll";
    case OPERATION_GroupRemoveAnimation : return "GroupRemoveAnimation";
    case OPERATION_GroupSetZIndex : return "GroupSetZIndex";
    case OPERATION_GroupSendToBack : return "GroupSendToBack";
    case OPERATION_GroupBringToFront : return "GroupBringToFront";
    case OPERATION_GroupStart : return "GroupStart";
    case OPERATION_GroupPause : return "GroupPause";
    case OPERATION_GroupResume : return "GroupResume";
    case OPERATION_GroupStop : return "GroupStop";
    case OPERATION_GroupDestroy : return "GroupDestroy";
    case OPERATION_GroupDispose : return "GroupDispose";
    case OPERATION_GroupHide : return "GroupHide";
    case OPERATION_CreatePlane : return "CreatePlane";
    case OPERATION_DestroyPlane : return "DestroyPlane";
    case OPERATION_SetVisibility : return "SetVisibility";
    case OPERATION_GetPlaneParameters : return "GetPlaneParameters";
    case OPERATION_BeginBatchBlit  : return "BeginBatchBlit";
    case OPERATION_EndBatchBlit : return "EndBatchBlit";
    case OPERATION_GetCurrentAnimationBounds : return "GetCurrentAnimationBounds";
    case OPERATION_SetTextAttributes : return "SetTextAttributes";
    case OPERATION_SetGlobalAlpha : return "SetGlobalAlpha";
    case OPERATION_SetPosition : return "SetPosition";
    case OPERATION_BringToFront : return "BringToFront";
    case OPERATION_SendToBack : return "SendToBack";
    case OPERATION_SetPlaneColor : return "SetPlaneColor";
    case OPERATION_SetZOrder : return "SetZOrder";
    case OPERATION_CMM_LOCK : return "CMM Lock";
    case OPERATION_BlitterHW_BatchMemmove : return "BlitterHW_BatchMemmove";
    case OPERATION_CreateCanvasImageWithSystemPalette: return "CanvasImageWithSystemPalette";
    case OPERATION_CreateCachedCanvasImageWithSystemPalette: return "CachedCanvasImageWithSystemPalette";
    case OPERATION_GetFontID : return "GetFontID";
    case OPERATION_SetUnicodeRange : return "SetUnicodeRange";
    case OPERATION_MultiFontStringDimension : return "MultiFontStringDimension";
    case OPERATION_SetSDOutputArea : return "SetSDOutputArea";
    case OPERATION_SetHDSafeArea : return "SetHDSafeArea";
    case OPERATION_HDOSDFlip : return "HDOSDFlip";
    default :    return "NOT_KNOWN";
  }
}

uint32_t GetBlitterThreshold(uint32_t blitMode)
{
    uint32_t copymode=0,thresholdLimit=0;
    if (blitMode & BLITMODE_NO_TRANSPARENT)
        {
            copymode = WRITEIMAGELINEMODE_COPY;
        }
    else if (blitMode & BLITMODE_TRANSPARENT_BLEND)
        {
            uint32_t  osdformat;
            if ( ERR_DAVINCI_OK == cdi_getosdformat(&osdformat))
            {
                switch(osdformat)
                {
                    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
                    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
                    case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
                    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
                        copymode = WRITEIMAGELINEMODE_TRANSP_BLEND;
                        break;
                    default:
                        copymode = WRITEIMAGELINEMODE_COPY_NON_TRANSP;
                }
            }
        }
    else if (blitMode & BLITMODE_ADJUST_ALPHA)
        {
        uint32_t  osdformat = 0;
        uint16_t  status;
        status = cdi_getosdformat(&osdformat);
        if (status == ERR_DAVINCI_OK)
            {
                switch(osdformat)
                {
                    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
                    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
                    case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
                    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
                        copymode = WRITEIMAGELINEMODE_ADJUST_ALPHA;
                        break;
                    default:
                        copymode = WRITEIMAGELINEMODE_COPY_NON_TRANSP;
                }
            }
        }

    switch (copymode)
        {
            case WRITEIMAGELINEMODE_COPY:
            case WRITEIMAGELINEMODE_TRANSP_BLEND:
            case WRITEIMAGELINEMODE_ADJUST_ALPHA:
            {
#ifdef GRAPHICS_HW_BLITTER_THRESHOLD
                thresholdLimit = GRAPHICS_HW_BLITTER_THRESHOLD;
#endif /* GRAPHICS_HW_BLITTER_THRESHOLD */
            }
                break;

            default:
            {
                thresholdLimit = 0;
            }
                break;
        }
        return thresholdLimit;
}

char* DecoderImageType(USHORT imageType)
{
    switch(imageType)
    {
        case IMAGE_TYPE_PNG:
            return "PNG";

        case IMAGE_TYPE_STILL_GIF:
            return "STILL_GIF";

        case IMAGE_TYPE_ANIM_GIF:
            return "ANIM_GIF";

        case IMAGE_TYPE_JPEG:
            return "JPEG";

        case IMAGE_TYPE_MPEG2_IFRAME:
            return "MPEG2_IFRAME";

        case IMAGE_TYPE_BMP:
            return "BMP";

        case IMAGE_TYPE_NDS_BITMAP:
            return "BITMAP";

        case IMAGE_TYPE_GIF:
            return "GIF";

        case IMAGE_TYPE_UNKNOWN:
        default:
            return "UNKNOWN";

    }
}

char* GetTextMode(uint32_t textMode)
{
    switch(textMode)
    {
        case TEXTMODE_TRANSPARENT:
            return "TRANSPARENT";

        case TEXTMODE_OPAQUE:
            return "OPAQUE";

        case TEXT_MODE_NO_BLEND:
            return "NO BLEND";

        default:
            return "UNKNOWN";
    }
}

char* GetFontEngine(uint32_t fontType)
{
    switch(fontType)
    {
        case TYPE_BM_FONT:
            return "BM";

        case TYPE_DOUBLE_BYTE_BM_FONT:
            return "DOUBLE BYTE BM";

        case TYPE_FFS_FONT:
            return "FFS";

        case TYPE_FFS_EXT_FONT:
            return "FFS EXT";

        case TYPE_SINOTYPE_FONT:
            return "SINOTYPE";

        case TYPE_BORAZONEFONT:
            return "BORAZONE";

        case TYPE_PANORAMA_FONT:
            return "PANORAMA";

        case TYPE_INVALID_FONT:
        default:
            return "INVALID";

    }
}

void UpdateRefreshTaskNode(int32_t time_taken, BOOLEAN iframe_decode, BOOLEAN animagik_feature, BOOLEAN subtitle_feature, int32_t dirtyrect_height, int32_t dirtyrect_width, uint32_t numOfOps, int32_t diff_time_composition, int32_t diff_time_axComputation, int32_t animagik_rendering_time, ULONG refTaskStartTime, int32_t refLockTime, int32_t blitLockTime, int32_t blitExecTime, int32_t diff_time_refWait, int32_t diff_time_inputResolutionChange, int32_t diff_time_outputResolutionChange, DAVINCI_OPERATION_TYPE operation)
{
    static REFRESH_TASK_PROFILING_NODE *refresh_task_profiling_last = NULL;
    REFRESH_TASK_PROFILING_NODE *refresh_task_profiling;

    if(refresh_task_profiling_head == NULL)/* First Node creation */
    {
        refresh_task_profiling = (REFRESH_TASK_PROFILING_NODE*)ProfilingMyalloc(sizeof(REFRESH_TASK_PROFILING_NODE),refresh_task_calls,operation);
        if(refresh_task_profiling!= NULL)
        {
            refresh_task_profiling_head = refresh_task_profiling->next = refresh_task_profiling;
            refresh_task_profiling_last = refresh_task_profiling;
        }
    }
    else
    {
        if (refresh_task_calls < REFRESH_TASK_PROFILING_LIMIT)
        {
            refresh_task_profiling = (REFRESH_TASK_PROFILING_NODE*)ProfilingMyalloc(sizeof(REFRESH_TASK_PROFILING_NODE),refresh_task_calls,operation);
            if(refresh_task_profiling != NULL)
            {
                refresh_task_profiling_last->next = refresh_task_profiling;
                refresh_task_profiling->next = refresh_task_profiling_head;
                refresh_task_profiling_last = refresh_task_profiling;
            }
        }
        else
        {
                refresh_task_profiling_last = refresh_task_profiling_last->next;/*Circular buffer starts overwriting after REFRESH_TASK_PROFILING_LIMIT function calls*/
        }
    }
    if(refresh_task_profiling_last != NULL)/* Get the parameters */
    {
        refresh_task_profiling_last->time_taken = time_taken;
        refresh_task_profiling_last->time_taken_composition = diff_time_composition;
        refresh_task_profiling_last->time_taken_axComputation = diff_time_axComputation;
        refresh_task_profiling_last->time_taken_axRendering = animagik_rendering_time;
        refresh_task_profiling_last->time_taken_refTaskStart = refTaskStartTime;
        refresh_task_profiling_last->time_taken_refLock= refLockTime;
        refresh_task_profiling_last->time_taken_blitLock = blitLockTime;
        refresh_task_profiling_last->time_taken_blitExec = blitExecTime;
        refresh_task_profiling_last->time_taken_refWait = diff_time_refWait;
        refresh_task_profiling_last->iframe_decode = iframe_decode;
        refresh_task_profiling_last->animagik_feature = animagik_feature;
        refresh_task_profiling_last->subtitle_feature = subtitle_feature;
        refresh_task_profiling_last->dirtyrect_height = dirtyrect_height;
        refresh_task_profiling_last->dirtyrect_width = dirtyrect_width;
        refresh_task_profiling_last->num_of_ops = numOfOps;
        refresh_task_profiling_last->time_taken_inputResolutionChange = diff_time_inputResolutionChange;
        refresh_task_profiling_last->time_taken_outputResolutionChange = diff_time_outputResolutionChange;
    }

    refresh_task_calls++;
    refresh_task_time+=time_taken;

#ifdef PROFILING_PRINT_SEQUENCE
    if(refresh_task_profiling_last->animagik_feature == FALSE)
    {
        DBG((CVR_API, MOD_PRF, "%35s - | IFrame:%d | Ax:%d | Subtitle:%d | Ref.Task Time(ms):%d | Composition(HW+SW) Time(ms):%d | Dirty Rect(HxW):%dx%d | No. of Ops:%d | Ax Computation Time(ms):%s| Ax Rendering Time(ms):%s| InputResolution Change: %d| OutputResolution Change:%d|","Refresh Task", refresh_task_profiling_last->iframe_decode, refresh_task_profiling_last->animagik_feature, refresh_task_profiling_last->subtitle_feature, refresh_task_profiling_last->time_taken, refresh_task_profiling_last->time_taken_composition, refresh_task_profiling_last->dirtyrect_height, refresh_task_profiling_last->dirtyrect_width, refresh_task_profiling_last->num_of_ops, "NA", "NA", refresh_task_profiling_last->time_taken_inputResolutionChange, refresh_task_profiling_last->time_taken_outputResolutionChange));
    }
    else
    {
        DBG((CVR_API, MOD_PRF, "%35s - | IFrame:%d | Ax:%d | Subtitle:%d | Ref.Task Time(ms):%d | Composition(HW+SW) Time(ms):%d | Dirty Rect(HxW):%dx%d | No. of Ops:%d | Ax Computation Time(ms):%d| Ax Rendering Time(ms):%d| InputResolution Change: %d| OutputResolution Change:%d|","Refresh Task", refresh_task_profiling_last->iframe_decode, refresh_task_profiling_last->animagik_feature, refresh_task_profiling_last->subtitle_feature, refresh_task_profiling_last->time_taken, refresh_task_profiling_last->time_taken_composition, refresh_task_profiling_last->dirtyrect_height, refresh_task_profiling_last->dirtyrect_width, refresh_task_profiling_last->num_of_ops, refresh_task_profiling_last->time_taken_axComputation, refresh_task_profiling_last->time_taken_axRendering, refresh_task_profiling_last->time_taken_inputResolutionChange, refresh_task_profiling_last->time_taken_outputResolutionChange));
    }
#endif
}


void UpdateCompactionNode(USHORT taskId,size_t sourceSize,BOOLEAN overlap,int32_t num_blit,int32_t num_memmove,int32_t time_taken,int32_t time_taken_blitExec)
{
    static COMPACTION_PROFILING_NODE *compaction_profiling_last = NULL;
    COMPACTION_PROFILING_NODE *compaction_profiling;

    if(compaction_profiling_head == NULL)/* First Node creation */
    {
        compaction_profiling = (COMPACTION_PROFILING_NODE*)ProfilingMyalloc(sizeof(COMPACTION_PROFILING_NODE),compaction_calls,OPERATION_BlitterHW_BatchMemmove);
        if(compaction_profiling != NULL)
        {
            compaction_profiling_head = compaction_profiling->next = compaction_profiling;
            compaction_profiling_last = compaction_profiling;
        }
    }
    else
    {
        if (compaction_calls < COMPACTION_PROFILING_LIMIT)
        {
            compaction_profiling = (COMPACTION_PROFILING_NODE*)ProfilingMyalloc(sizeof(COMPACTION_PROFILING_NODE),compaction_calls,OPERATION_BlitterHW_BatchMemmove);
            if(compaction_profiling != NULL)
                {
                    compaction_profiling_last->next = compaction_profiling;
                    compaction_profiling->next = compaction_profiling_head;
                    compaction_profiling_last = compaction_profiling;
                }
        }
        else
        {
            compaction_profiling_last = compaction_profiling_last->next;/*Circular buffer starts overwriting after COMPACTION_PROFILING_LIMIT function calls*/
        }
    }

    if(compaction_profiling_last != NULL)/* Get the Compaction parameters */
    {
        compaction_profiling_last->taskId = taskId;
        compaction_profiling_last->source_size = sourceSize;
        compaction_profiling_last->overlap = overlap;
        compaction_profiling_last->num_blit = num_blit;
        compaction_profiling_last->num_memmove = num_memmove;
        compaction_profiling_last->time_taken = time_taken;
        compaction_profiling_last->time_taken_blitExec = time_taken_blitExec;
    }
    compaction_calls++;
    compaction_time+=time_taken;

#ifdef PROFILING_PRINT_SEQUENCE
    DBG((CVR_API, MOD_PRF, "%35s - | TaskID:%d | Source Size:%d | Overlap:%s |Num of Blit:%d | Num of Memmove:%d | Overall Time(ms):%d| Blit Exec Time(ms):%d|","Compaction",compaction_profiling_last->graphic_profiling.taskId,compaction_profiling_last->source_size,(compaction_profiling_last->overlap)?"YES":"NO",compaction_profiling_last->num_blit,compaction_profiling_last->num_memmove,compaction_profiling_last->time_taken,compaction_profiling_last->time_taken_blitExec));
#endif
}

void UpdateBlitNode(UBYTE taskId, USHORT l_time, int32_t source, int32_t dest, const uint8_t* source_name, const uint8_t* dest_name, uint32_t blitmode, int32_t sx1, int32_t sy1, int32_t dx1, int32_t dy1, int32_t swidth, int32_t sheight, int32_t dwidth, int32_t dheight, ULONG memsrc, ULONG memdest, USHORT status)
{
    static BLIT_PROFILING_NODE *blit_profiling_last = NULL;
    BLIT_PROFILING_NODE *blit_profiling;
#ifdef PROFILING_PRINT_SEQUENCE
    uint8_t hwsw;
    uint32_t thresholdLimit;
#endif

    if(blit_profiling_head == NULL)/* First Node creation */
    {
        blit_profiling = (BLIT_PROFILING_NODE*)ProfilingMyalloc(sizeof(BLIT_PROFILING_NODE),blit_calls,OPERATION_BLIT);
        if(blit_profiling != NULL)
        {
            blit_profiling_head = blit_profiling->next = blit_profiling;
            blit_profiling_last = blit_profiling;
        }
    }
    else
    {
        if (blit_calls < BLIT_PROFILING_LIMIT)
        {
            blit_profiling = (BLIT_PROFILING_NODE*)ProfilingMyalloc(sizeof(BLIT_PROFILING_NODE),blit_calls,OPERATION_BLIT);
            if(blit_profiling != NULL)
                {
                    blit_profiling_last->next = blit_profiling;
                    blit_profiling->next = blit_profiling_head;
                    blit_profiling_last = blit_profiling;
                }
        }
        else
            {
                blit_profiling_last = blit_profiling_last->next;/*Circular buffer starts overwriting after BLIT_PROFILING_LIMIT function calls*/
            }
    }

    if(blit_profiling_last != NULL)/* Get the blit parameters */
    {
        blit_profiling_last->graphic_profiling.taskId = taskId;
        blit_profiling_last->source = source;
        blit_profiling_last->dest = dest;
		strncpy((char *)blit_profiling_last->source_name,(char *)source_name,strlen((char *)source_name)+1);
		strncpy((char *)blit_profiling_last->dest_name,(char *)dest_name,strlen((char *)dest_name)+1);
        blit_profiling_last->blitMode = blitmode;
        blit_profiling_last->swidth = swidth;
        blit_profiling_last->sheight = sheight;
        blit_profiling_last->dwidth = dwidth;
        blit_profiling_last->dheight = dheight;
        blit_profiling_last->memSrc = memsrc;
        blit_profiling_last->memDest = memdest;
        blit_profiling_last->graphic_profiling.status = status;
        blit_profiling_last->graphic_profiling.time = l_time;
        if(blit_profiling_last->memSrc == blit_profiling_last->memDest)
            blit_profiling_last->scaledConfig = 0;
        else
            blit_profiling_last->scaledConfig = 1;
    }

    blit_time+=l_time;
    blit_calls++;

#ifdef PROFILING_PRINT_SEQUENCE
    thresholdLimit = GetBlitterThreshold(blit_profiling_last->blitMode);
    if((blit_profiling_last->memDest) > thresholdLimit)
        hwsw=1;
    else
        hwsw=0;
    DBG((CVR_API, MOD_PRF, "%35s - | T:%d | SRC:%s | DST:%s | BlitMode:%d | Src(x1,y1):(%d,%d) | Dst(x1,y1):(%d,%d) | srcMem(kB/B):%d*%d=%d/%d | destMem(kB/B):%d*%d=%d/%d | Scaled:%s | %s |","Blit", blit_profiling_last->graphic_profiling.taskId,blit_profiling->source_name,blit_profiling->dest_name,blit_profiling_last->blitMode, sx1, sy1, dx1, dy1, (blit_profiling_last->swidth), (blit_profiling_last->sheight),(blit_profiling_last->memSrc)/SIZE_IN_KB,(blit_profiling_last->memSrc)%SIZE_IN_KB,(blit_profiling_last->dwidth),(blit_profiling_last->dheight),(blit_profiling_last->memDest)/SIZE_IN_KB,(blit_profiling_last->memDest)%SIZE_IN_KB,(blit_profiling_last->scaledConfig == 0)?"NO":"YES",(hwsw == 1)?"HW":"SW"));
#endif
}

void UpdateFillNode(UBYTE taskId, USHORT l_time, DavinciCanvas *canvas, int32_t width, int32_t height, int32_t status, DAVINCI_OPERATION_TYPE operation)
{
    static FILL_PROFILING_NODE *fill_profiling_last = NULL;
    FILL_PROFILING_NODE *fill_profiling;
#ifdef PROFILING_PRINT_SEQUENCE
    uint8_t hwsw;
    uint32_t thresholdLimit;
#endif

    if(fill_profiling_head == NULL)/* First Node creation */
    {
        fill_profiling = (FILL_PROFILING_NODE*)ProfilingMyalloc(sizeof(FILL_PROFILING_NODE),fill_calls,operation);
        if(fill_profiling != NULL)
        {
            fill_profiling_head = fill_profiling->next = fill_profiling;
            fill_profiling_last = fill_profiling;
        }
    }
    else
    {
        if (fill_calls < FILL_PROFILING_LIMIT)
        {
            fill_profiling = (FILL_PROFILING_NODE*)ProfilingMyalloc(sizeof(FILL_PROFILING_NODE),fill_calls,operation);
            if(fill_profiling != NULL)
            {
                fill_profiling_last->next = fill_profiling;
                fill_profiling->next = fill_profiling_head;
                fill_profiling_last = fill_profiling;
            }
        }
        else
        {
                fill_profiling_last = fill_profiling_last->next;/*Circular buffer starts overwriting after FILL_PROFILING_LIMIT function calls*/
        }
    }
    if(fill_profiling_last != NULL)/* Get the fill parameters */
    {
        fill_profiling_last->graphic_profiling.taskId = taskId;
        fill_profiling_last->graphic_profiling.time = l_time;
        fill_profiling_last->dest = canvas->driver->type;
        fill_profiling_last->width = width;
        fill_profiling_last->height = height;
        fill_profiling_last->memDest = width*height*(canvas->driver->pfBytesPerPixel());
        fill_profiling_last->graphic_profiling.status = status;
        fill_profiling_last->operation = operation;
    }

    fill_time+=l_time;
    fill_calls++;

#ifdef PROFILING_PRINT_SEQUENCE
    #ifdef GRAPHICS_HW_FILL_THRESHOLD
        thresholdLimit = GRAPHICS_HW_FILL_THRESHOLD;
    #endif /* GRAPHICS_HW_FILL_THRESHOLD */

    if((fill_profiling_last->memDest) > thresholdLimit)
        hwsw=1;
    else
        hwsw=0;

    DBG((CVR_API, MOD_PRF, "%35s - | T:%d | DEST:%s | destMem(kB/B):%d*%d=%d/%d | HW/SW:%s |",GetOperationType(fill_profiling_last->operation),fill_profiling_last->graphic_profiling.taskId,CanvasTypeToString(fill_profiling_last->dest),(fill_profiling_last->width),(fill_profiling_last->height),(fill_profiling_last->memDest)/SIZE_IN_KB,(fill_profiling_last->memDest)%SIZE_IN_KB,(hwsw == 1)?"HW":"SW"));
#endif
}

void UpdateDecodeNode(DAVINCI_OPERATION_TYPE operation, UBYTE taskID, USHORT l_time, USHORT imageType, int32_t width, int32_t height, ULONG decodeMem, USHORT status)
{
    DBG((CVR_API, MOD_DV3, "ENTRY: UpdateDecodeNode"));
    /*Calling the new function with the paletteInfo field as DAVINCI_USE_IMAGE_PALETTE i.e., 0, indicating the palette used is image palette*/
    UpdateDecodeNodeInfo(operation, taskID, l_time, imageType, width, height, decodeMem, DAVINCI_USE_IMAGE_PALETTE, status);
    DBG((CVR_API, MOD_DV3, "EXIT: UpdateDecodeNode"));
}

/*UpdateDecodeNodeInfo(): Takes an extra parameter 'paletteInfo' to indicate the palette used while decoding*/
void UpdateDecodeNodeInfo(DAVINCI_OPERATION_TYPE operation, UBYTE taskID, USHORT l_time, USHORT imageType, int32_t width, int32_t height, ULONG decodeMem, UBYTE paletteInfo, USHORT status)
{
    static DECODE_PROFILING_NODE *decode_profiling_last = NULL;
    DECODE_PROFILING_NODE *decode_profiling = NULL;
    DBG((CVR_API, MOD_DV3, "ENTRY: UpdateDecodeNodeInfo"));

    if(decode_profiling_head == NULL)// First Node creation
    {
        decode_profiling = (DECODE_PROFILING_NODE*)ProfilingMyalloc(sizeof(DECODE_PROFILING_NODE),decode_calls,operation);
        if(decode_profiling != NULL)
        {
            decode_profiling_head = decode_profiling->next = decode_profiling;
            decode_profiling_last = decode_profiling;
        }
    }
    else
    {
        if (decode_calls < DECODE_PROFILING_LIMIT)
            {
            decode_profiling = (DECODE_PROFILING_NODE*)ProfilingMyalloc(sizeof(DECODE_PROFILING_NODE),decode_calls,operation);
                if(decode_profiling != NULL)
                {
                    decode_profiling_last->next = decode_profiling;
                    decode_profiling->next = decode_profiling_head;
                    decode_profiling_last = decode_profiling;
                }
            }
        else
            {
                decode_profiling_last = decode_profiling_last->next;//Circular buffer starts overwriting after DECODE_PROFILING_LIMIT function calls
            }
    }

    if(decode_profiling_last != NULL) // Fill the decoding parameters into the node
    {
        decode_profiling_last->operation = operation;
        decode_profiling_last->graphic_profiling.taskId = taskID;
        decode_profiling_last->graphic_profiling.time = l_time;
        decode_profiling_last->imageType = imageType;
        decode_profiling_last->width = width;
        decode_profiling_last->height = height;
        decode_profiling_last->decodeMem = decodeMem;
        decode_profiling_last->paletteInfo = paletteInfo;
        decode_profiling_last->graphic_profiling.status = status;
    }

    decode_calls++;
    decode_time+= l_time;

#ifdef PROFILING_PRINT_SEQUENCE
    DBG((CVR_API, MOD_PRF, "%35s - | T:%d | Image Type:%s | Palette Used:%s | Memory(kB/B):%d*%d=%d/%d | HW/SW:%s |", GetOperationType(decode_profiling_last->operation), decode_profiling_last->graphic_profiling.taskId, DecoderImageType(decode_profiling_last->imageType), (decode_profiling_last->paletteInfo == DAVINCI_USE_IMAGE_PALETTE)?"IMAGE":"SYSTEM", (decode_profiling_last->width), (decode_profiling_last->height), (decode_profiling_last->decodeMem)/SIZE_IN_KB, (decode_profiling_last->decodeMem)%SIZE_IN_KB, (decode_profiling_last->operation == OPERATION_IFRAME_DECODING)?"HW":"SW"));
#endif
    DBG((CVR_API, MOD_DV3, "EXIT: UpdateDecodeNodeInfo"));
}


void UpdateDrawtextNode(DAVINCI_OPERATION_TYPE operation, UBYTE taskId, USHORT l_time, USHORT time_fe, uint32_t textMode, uint32_t fontEngine, uint16_t *fontName, uint32_t pointSize, int cache_hits, int cache_misses, USHORT status)
{
    static DRAWTEXT_PROFILING_NODE *drawtext_profiling_last = NULL;
    DRAWTEXT_PROFILING_NODE *drawtext_profiling;
    int len =0, count =0, i=0;

    if(drawtext_profiling_head == NULL)// First Node creation
    {
        drawtext_profiling = (DRAWTEXT_PROFILING_NODE*)ProfilingMyalloc(sizeof(DRAWTEXT_PROFILING_NODE),drawtext_calls,OPERATION_DRAWTEXT);
        if(drawtext_profiling != NULL)
        {
            drawtext_profiling_head = drawtext_profiling->next = drawtext_profiling;
            drawtext_profiling_last = drawtext_profiling;
        }
    }
    else
    {
        if (drawtext_calls < DRAWTEXT_PROFILING_LIMIT)
            {
            drawtext_profiling = (DRAWTEXT_PROFILING_NODE*)ProfilingMyalloc(sizeof(DRAWTEXT_PROFILING_NODE),drawtext_calls,OPERATION_DRAWTEXT);
                if(drawtext_profiling != NULL)
                {
                    drawtext_profiling_last->next = drawtext_profiling;
                    drawtext_profiling->next = drawtext_profiling_head;
                    drawtext_profiling_last = drawtext_profiling;
                }
            }
        else
            {
                drawtext_profiling_last = drawtext_profiling_last->next;//Circular buffer starts overwriting after DRAWTEXT_PROFILING_LIMIT function calls
            }
    }

    if(drawtext_profiling_last != NULL) // Fill the DrawText parameters into the node
    {
        drawtext_profiling_last->operation = operation;
        drawtext_profiling_last->graphic_profiling.taskId = taskId;
        drawtext_profiling_last->graphic_profiling.time = l_time;
        drawtext_profiling_last->timeFontEng = time_fe;
        drawtext_profiling_last->textMode = textMode;
        drawtext_profiling_last->fontType = fontEngine;
        for(len = 0; (fontName[len] || fontName[len+1])!='\0'; len += 2);
        len = (len > 12)?12:len;
        for(i=0;i< (uint32_t) len;i++)
        {
            drawtext_profiling_last->fontName[count++] = fontName[i];
        }
        drawtext_profiling_last->fontName[count] = '\0';
        drawtext_profiling_last->pointSize = pointSize;
        drawtext_profiling_last->char_cache_hits = cache_hits;
        drawtext_profiling_last->char_cache_misses = cache_misses;
        drawtext_profiling_last->graphic_profiling.status = status;
    }

    drawtext_calls++;
    drawtext_time+= l_time;

#ifdef PROFILING_PRINT_SEQUENCE
	 DBG((CVR_API, MOD_PRF, "%35s - | T:%d | FE Time(ms):%d | Text Mode:%s | Font Engine:%s | Font Name:%s | Point Size:%d | Cache Hits:%d | Cache Misses:%d |", GetOperationType(drawtext_profiling_last->operation),
                drawtext_profiling_last->graphic_profiling.taskId, drawtext_profiling_last->timeFontEng,
                GetTextMode(drawtext_profiling_last->textMode), GetFontEngine(drawtext_profiling_last->fontType), drawtext_profiling_last->fontName,
                drawtext_profiling_last->pointSize, drawtext_profiling_last->char_cache_hits, drawtext_profiling_last->char_cache_misses));
#endif
}

void UpdateSubtitlesNode(TAG tag, DAVINCI_OPERATION_TYPE operation_type, ULONG evt_rec_time_ticks, ULONG refreshTask_end_time_ticks, ULONG display_time_ticks, USHORT renderingTime)
{
    static SUBTITLES_PROFILING_NODE *subtitles_profiling_last = NULL;
    SUBTITLES_PROFILING_NODE *subtitles_profiling=NULL;
    uint32_t go_found = 0;

    if(subtitles_profiling_head == NULL)/* First Node creation */
    {
        subtitles_profiling = (SUBTITLES_PROFILING_NODE*)ProfilingMyalloc(sizeof(SUBTITLES_PROFILING_NODE),subtitles_calls,OPERATION_SUBTITLES);
        if(subtitles_profiling != NULL)
        {
                subtitles_profiling_head = subtitles_profiling->next = subtitles_profiling->prev = subtitles_profiling;
                subtitles_profiling_last = subtitles_profiling;
            }
    }
    else
    {
        subtitles_profiling = subtitles_profiling_last;
        do
        {
            if(subtitles_profiling->go_tag == tag)
            {
                go_found = 1;
                break;
            }
        subtitles_profiling = subtitles_profiling -> prev;
        }while(subtitles_profiling != subtitles_profiling_last);

        if(go_found == 0)
        {
            if (subtitles_calls < SUBTITLES_PROFILING_LIMIT)
            {
                subtitles_profiling = (SUBTITLES_PROFILING_NODE*)ProfilingMyalloc(sizeof(SUBTITLES_PROFILING_NODE),subtitles_calls,OPERATION_SUBTITLES);
                if(subtitles_profiling != NULL)
                {
                    subtitles_profiling_last->next = subtitles_profiling;
                    subtitles_profiling->prev = subtitles_profiling_last;
                    subtitles_profiling->next = subtitles_profiling_head;
                    subtitles_profiling_head->prev = subtitles_profiling;
                    subtitles_profiling_last = subtitles_profiling;
                }
            }
            else
            {
                subtitles_profiling_last = subtitles_profiling_last->next;/*Circular buffer starts overwriting after SUBTITLES_PROFILING_LIMIT function calls*/
            }
        }
    }

    if(subtitles_profiling_head == NULL || go_found == 0)
    {
        subtitles_profiling_last->go_tag = 0;
        subtitles_profiling_last->evt_rec_time_ticks = 0;
        subtitles_profiling_last->renderingTime = 0;
        subtitles_profiling_last->refreshTask_end_time_ticks = 0;
        subtitles_profiling_last->display_time_ticks = 0;
        subtitles_profiling_last->refreshTask_initial_update = 0;
    }

    if(subtitles_profiling_last != NULL)/* Get the subtitles parameters */
    {
        switch(operation_type)
        {
            case OPERATION_GuiCreateGraphicObjectEx:
                subtitles_profiling_last->go_tag = tag;
                subtitles_profiling_last->evt_rec_time_ticks = evt_rec_time_ticks;
                subtitles_calls++;
                break;
            case OPERATION_GuiDrawGraphicObjectRow:
            case OPERATION_GuiDrawTextTrueColor:
            case OPERATION_GuiDrawGraphicObjectImage:
                subtitles_profiling_last->renderingTime += renderingTime;
                break;
            case OPERATION_RefreshTaskSubtitles:
                if(subtitles_profiling_last->refreshTask_initial_update == 0)
                {
                    subtitles_profiling_last->refreshTask_end_time_ticks = refreshTask_end_time_ticks;
                    subtitles_profiling_last->refreshTask_initial_update = 1;
                }
                break;
            case OPERATION_GuiDisplayGraphicObject:
                subtitles_profiling_last->display_time_ticks = display_time_ticks;
                break;
            default:
                DBG((CVR_API, MOD_PRF, "\n|Wrong operation type|\n"));
        }
    }

#ifdef PROFILING_PRINT_SEQUENCE
    DBG((CVR_API, MOD_PRF, "%35s - | Tag:%d | Obj Creation Time(ticks):%lu | Obj Decoding Time(ms):%d | Obj Display Time(ticks):%lu | RefreshTask End Time(ticks):%lu ","Subtitle",subtitles_profiling_last->go_tag,subtitles_profiling_last->evt_rec_time_ticks,subtitles_profiling_last->renderingTime,subtitles_profiling_last->display_time_ticks,subtitles_profiling_last->refreshTask_end_time_ticks));
#endif
}

/* This function is used to capture the required data from the canvases which are cretaed before the profiling is started*/
void StartCanvas_Profiling(void)
{
    CANVAS_PROFILING_NODE *canvasprofiling = NULL;
    DavinciCanvas *profCanvas = NULL;

    profCanvas = dynamic_canvas_list_head;

    peak_mem = 0; /* variable store the peak memory usage */
    mem_prof_start = 0; /*variable to store the memory used before the profiling is started*/

    while (profCanvas != NULL)
    {
        if (profCanvas->driver->type == DRIVER_TYPE_DYNAMIC)
        {
            if(canvas_profiling_list == NULL)/*First node Creation*/
            {
                canvasprofiling = (CANVAS_PROFILING_NODE *)ProfilingMyalloc(sizeof(CANVAS_PROFILING_NODE),canvas_calls,OPERATION_CREATE_CANVAS);
                if(canvasprofiling != NULL)
                {
                    canvas_profiling_list = canvasprofiling->next = canvasprofiling;
                                canvas_profiling_last = canvasprofiling;
                }
            }
            else /* If it is not the first node*/
            {
                if (canvas_calls < CANVAS_PROFILING_LIMIT)
                    {
                        canvasprofiling = (CANVAS_PROFILING_NODE *)ProfilingMyalloc(sizeof(CANVAS_PROFILING_NODE),canvas_calls,OPERATION_CREATE_CANVAS);
                        if(canvasprofiling != NULL)
                           {
                                canvas_profiling_last->next = canvasprofiling;
                                canvasprofiling->next = canvas_profiling_list;
                                canvas_profiling_last = canvasprofiling;
                           }
                    }
                    else
                    {
                        canvas_profiling_last = canvas_profiling_last->next;/*Circular buffer starts overwriting after FILL_PROFILING_LIMIT function calls*/
                    }
            }


            if(canvas_profiling_last != NULL)
            {
                /*Filling CANVAS_PROFILING_NODE node properties from the canvas*/
                canvas_profiling_last->canvas_address = (uint32_t *)profCanvas;
                canvas_profiling_last->height = profCanvas->driverData->height;
                canvas_profiling_last->width = profCanvas->driverData->width;
                canvas_profiling_last->time_taken = profCanvas->time;
                canvas_profiling_last->clear_rect_time_taken = CLEAR_RECT_NOT_APPLICABLE;
                canvas_profiling_last->in_use = TRUE;
                canvas_profiling_last->mark_peak = FALSE;
                canvas_profiling_last->cacheId = CACHE_NOT_APPLICABLE;
                canvas_profiling_last->cachePriority = CACHE_NOT_APPLICABLE;
                canvas_profiling_last->operation_type = NOT_APPLICABLE;
                canvas_profiling_last->graphicProfilingNode.taskId = NOT_APPLICABLE;
                canvas_profiling_last->graphicProfilingNode.status = NOT_APPLICABLE;

                /* Associating the CANVAS_PROFILING_NODE to the canvas. Why ? This is just to access the CANVAS_PROFILING_NODE node when destroy canvas is called */

                profCanvas->canvasProfilingPlaceHolder = canvas_profiling_last;

                /*Storing total memory*/

                canvas_total_memory += ((profCanvas->driver->pfBytesPerPixel())*(profCanvas->driverData->width)*(profCanvas->driverData->height));
                canvas_calls++;
            }
        }
        profCanvas = profCanvas->next;
    }
    mem_prof_start = canvas_total_memory;
}

/*This function is called to update the Graphics profiling list with the new node, this will called on each canvas creation after the *
 profiling is started*/
void updateProfilingCanvasList(DavinciCanvas *canvas, int clear_rect_time_taken, DAVINCI_OPERATION_TYPE operation_type, UBYTE taskId, int32_t status)
{
    CANVAS_PROFILING_NODE *canvasprofiling = NULL;

    if(canvas != NULL)
    {
        if (canvas->driver->type == DRIVER_TYPE_DYNAMIC)
        {
            if(canvas_profiling_list == NULL)/* First Node creation */
            {
                canvasprofiling = (CANVAS_PROFILING_NODE *)ProfilingMyalloc(sizeof(CANVAS_PROFILING_NODE),canvas_calls,OPERATION_CREATE_CANVAS);

                if(canvasprofiling != NULL)
                {
                    canvas_profiling_list = canvasprofiling->next = canvasprofiling;
                    canvas_profiling_last = canvasprofiling;
                }
            }
            else /* If it is not the first node*/
            {
                if (canvas_calls < CANVAS_PROFILING_LIMIT)
                {
                    canvasprofiling = (CANVAS_PROFILING_NODE *)ProfilingMyalloc(sizeof(CANVAS_PROFILING_NODE),canvas_calls,OPERATION_CREATE_CANVAS);
                    if(canvasprofiling != NULL)
                    {
                        canvas_profiling_last->next = canvasprofiling;
                        canvasprofiling->next = canvas_profiling_list;
                        canvas_profiling_last = canvasprofiling;
                    }
                }
                else
                {
                    canvas_profiling_last = canvas_profiling_last->next;/*Circular buffer starts overwriting after FILL_PROFILING_LIMIT function calls*/
                }
            }


            if(canvas_profiling_last != NULL)
            {
                /*Filling CANVAS_PROFILING_NODE node properties from the canvas*/
                canvas_profiling_last->canvas_address = (uint32_t *)canvas;
                canvas_profiling_last->height = canvas->driverData->height;
                canvas_profiling_last->width = canvas->driverData->width;
                //canvas_profiling_last->cacheId = canvas->cacheId;
                canvas_profiling_last->time_taken = canvas->time;
                canvas_profiling_last->operation_type = operation_type;
                canvas_profiling_last->clear_rect_time_taken= clear_rect_time_taken;
                canvas_profiling_last->in_use = TRUE;
                canvas_profiling_last->mark_peak = FALSE;
                canvas_profiling_last->graphicProfilingNode.taskId = taskId;
                canvas_profiling_last->graphicProfilingNode.status = status;

                /* Associating the CANVAS_PROFILING_NODE to the canvas. Why ? This is just to access the CANVAS_PROFILING_NODE node when destroy canvas is called */
                canvas->canvasProfilingPlaceHolder = canvas_profiling_last;

                /* Storing total memory*/

                canvas_total_memory += ((canvas->driver->pfBytesPerPixel())*(canvas->driverData->width)*(canvas->driverData->height));
                canvas_calls++;
            }

#ifdef PROFILING_PRINT_SEQUENCE
            if(((canvas_profiling_last->clear_rect_time_taken) == CLEAR_RECT_NOT_APPLICABLE) && (canvas_profiling_last->cacheId == CACHE_NOT_APPLICABLE && canvas_profiling_last->cachePriority == CACHE_NOT_APPLICABLE))
            {
                DBG((CVR_API, MOD_PRF, "%35s - | Width:%d | Height:%d | Memory(KB):%d | Time Taken(ms):%d | Cache ID:%s | Cache Priority:%s | Clear Rect Time Taken(ms):%s | Status:%s | Canvas Address:%x |",(GetOperationType(canvas_profiling_last->operation_type)),canvas_profiling_last->width, canvas_profiling_last->height, ((4*canvas_profiling_last->width*canvas_profiling_last->height)/SIZE_IN_KB), canvas_profiling_last->time_taken, "NA", "NA","NA","NA",canvas_profiling_last->canvas_address));
            }
            else if(((canvas_profiling_last->clear_rect_time_taken) == CLEAR_RECT_NOT_APPLICABLE) && (canvas_profiling_last->cacheId != CACHE_NOT_APPLICABLE && canvas_profiling_last->cachePriority != CACHE_NOT_APPLICABLE))
            {
                DBG((CVR_API, MOD_PRF, "%35s - | T:%d | Width:%d | Height:%d | Memory(KB):%d | Time Taken(ms):%d | Cache ID:%d | Cache Priority:%d | Clear Rect Time Taken(ms):%s | Status:%s | Canvas Address:%x|", (GetOperationType(canvas_profiling_last->operation_type)),canvas_profiling_last->graphicProfilingNode.taskId,canvas_profiling_last->width, canvas_profiling_last->height, ((4*canvas_profiling_last->width*canvas_profiling_last->height)/SIZE_IN_KB), canvas_profiling_last->time_taken, canvas_profiling_last->cacheId, canvas_profiling_last->cachePriority,"NA",(canvas_profiling_last->graphicProfilingNode.status== 0)?"SUCCESS":"FAILURE", canvas_profiling_last->canvas_address));
            }
            else if(((canvas_profiling_last->clear_rect_time_taken) != CLEAR_RECT_NOT_APPLICABLE) && (canvas_profiling_last->cacheId == CACHE_NOT_APPLICABLE && canvas_profiling_last->cachePriority == CACHE_NOT_APPLICABLE))
            {
                DBG((CVR_API, MOD_PRF, "%35s - | T:%d | Width:%d | Height:%d | Memory(KB):%d | Time Taken(ms):%d | Cache ID:%s | Cache Priority:%s | Clear Rect Time Taken(ms):%d | Status:%s | Canvas Address:%x|",(GetOperationType(canvas_profiling_last->operation_type)),canvas_profiling_last->graphicProfilingNode.taskId,canvas_profiling_last->width, canvas_profiling_last->height, ((4*canvas_profiling_last->width*canvas_profiling_last->height)/SIZE_IN_KB), canvas_profiling_last->time_taken, "NA", "NA",canvas_profiling_last->clear_rect_time_taken, (canvas_profiling_last->graphicProfilingNode.status== 0)?"SUCCESS":"FAILURE", canvas_profiling_last->canvas_address));
            }
            else
            {
                DBG((CVR_API, MOD_PRF, "%35s - | T:%d | Width:%d | Height:%d | Memory(KB):%d | Time Taken(ms):%d | Cache ID:%d | Cache Priority:%d | Clear Rect Time Taken(ms):%d | Status:%s | Canvas Address:%x|", (GetOperationType(canvas_profiling_last->operation_type)),canvas_profiling_last->graphicProfilingNode.taskId,canvas_profiling_last->width, canvas_profiling_last->height, ((4*canvas_profiling_last->width*canvas_profiling_last->height)/SIZE_IN_KB), canvas_profiling_last->time_taken, canvas_profiling_last->cacheId, canvas_profiling_last->cachePriority,canvas_profiling_last->clear_rect_time_taken, (canvas_profiling_last->graphicProfilingNode.status== 0)?"SUCCESS":"FAILURE", canvas_profiling_last->canvas_address));
            }
#endif
        }
    }
    return;
}

void UpdateGraphicsOperationsNode(DAVINCI_OPERATION_TYPE operation,int diff_time)
{
    graphics_operations_array[operation].calls++;
    graphics_operations_array[operation].time+=diff_time;
}

void EnableGraphicProfiling(void)
{
    if(!f_enable_graphic_profiling)
    {
        StartCanvas_Profiling();
        f_enable_graphic_profiling = TRUE;
        gettimeofday(&profiling_start_time, NULL);
    }
}

void DisableGraphicProfiling(void)
{
    f_enable_graphic_profiling = FALSE;
}

void ClearBlitProfilingData(void)
{
    if(blit_profiling_head != NULL)
    {
#ifdef STATIC_MEM_ALLOC
        memset(blit_array,0,((sizeof(BLIT_PROFILING_NODE))*(blit_calls>BLIT_PROFILING_LIMIT?BLIT_PROFILING_LIMIT:blit_calls)));
#else
        BLIT_PROFILING_NODE *temp = NULL;

        temp = blit_profiling_head->next;
        while(temp!=blit_profiling_head)
        {
            blit_profiling_head->next = temp->next;
            daVinciHEAP_free(temp);
            temp = blit_profiling_head->next;
        }
        daVinciHEAP_free(blit_profiling_head);
#endif /* STATIC_MEM_ALLOC */
      }

    blit_profiling_head = NULL;
    blit_calls = 0;
    blit_time = 0;
}

void ClearFillProfilingData(void)
{
    if(fill_profiling_head != NULL)
    {
#ifdef STATIC_MEM_ALLOC
        memset(fill_array,0,((sizeof(FILL_PROFILING_NODE))*(fill_calls>FILL_PROFILING_LIMIT?FILL_PROFILING_LIMIT:fill_calls)));
#else
        FILL_PROFILING_NODE *temp = NULL;

        temp = fill_profiling_head->next;
        while(temp!=fill_profiling_head)
        {
            fill_profiling_head->next = temp->next;
            daVinciHEAP_free(temp);
            temp = fill_profiling_head->next;
        }
        daVinciHEAP_free(fill_profiling_head);
#endif /* STATIC_MEM_ALLOC */
    }

    fill_profiling_head = NULL;
    fill_calls = 0;
    fill_time = 0;
}

void ClearDecodeProfilingData(void)
{
    if(decode_profiling_head != NULL)
    {
        #ifdef STATIC_MEM_ALLOC
            memset(decode_array,0,((sizeof(DECODE_PROFILING_NODE))*(decode_calls>DECODE_PROFILING_LIMIT?DECODE_PROFILING_LIMIT:decode_calls)));
        #else
            DECODE_PROFILING_NODE *temp = NULL;

            temp = decode_profiling_head->next;
            while(temp!=decode_profiling_head)
            {
                decode_profiling_head->next = temp->next;
                daVinciHEAP_free(temp);
                temp = decode_profiling_head->next;
            }
            daVinciHEAP_free(decode_profiling_head);
        #endif /* STATIC_MEM_ALLOC */
    }

    decode_profiling_head = NULL;
    decode_calls = 0;
    decode_time = 0;
}

void ClearDrawtextProfilingData(void)
{
    if(drawtext_profiling_head != NULL)
    {
#ifdef STATIC_MEM_ALLOC
        memset(drawtext_array,0,((sizeof(DRAWTEXT_PROFILING_NODE))*(drawtext_calls>DRAWTEXT_PROFILING_LIMIT?DRAWTEXT_PROFILING_LIMIT:drawtext_calls)));
#else
        DRAWTEXT_PROFILING_NODE *temp = NULL;

        temp = drawtext_profiling_head->next;
        while(temp!=drawtext_profiling_head)
        {
            drawtext_profiling_head->next = temp->next;
            daVinciHEAP_free(temp);
            temp = drawtext_profiling_head->next;
        }
        daVinciHEAP_free(drawtext_profiling_head);
#endif /* STATIC_MEM_ALLOC */
    }

    drawtext_profiling_head = NULL;
    drawtext_calls = 0;
    drawtext_time = 0;
}

void ClearRefreshTaskProfilingData(void)
{
    if(refresh_task_profiling_head != NULL)
    {
#ifdef STATIC_MEM_ALLOC
        memset(refreshtask_array,0,((sizeof(REFRESH_TASK_PROFILING_NODE))*(refresh_task_calls>REFRESH_TASK_PROFILING_LIMIT?REFRESH_TASK_PROFILING_LIMIT:refresh_task_calls)));
#else
        REFRESH_TASK_PROFILING_NODE *temp = NULL;

        temp = refresh_task_profiling_head->next;
        while(temp!=refresh_task_profiling_head)
        {
            refresh_task_profiling_head->next = temp->next;
            daVinciHEAP_free(temp);
            temp = refresh_task_profiling_head->next;
        }
        daVinciHEAP_free(refresh_task_profiling_head);
#endif /* STATIC_MEM_ALLOC */
    }

    refresh_task_profiling_head = NULL;
    refresh_task_calls = 0;
    refresh_task_time = 0;
}

void ClearCompactionProfilingData(void)
{
    if(compaction_profiling_head != NULL)
    {
#ifdef STATIC_MEM_ALLOC
        memset(compaction_array,0,((sizeof(COMPACTION_PROFILING_NODE))*(compaction_calls>COMPACTION_PROFILING_LIMIT?COMPACTION_PROFILING_LIMIT:compaction_calls)));
#else
        COMPACTION_PROFILING_NODE *temp = NULL;

        temp = compaction_profiling_head->next;
        while(temp!=compaction_profiling_head)
        {
            compaction_profiling_head->next = temp->next;
            daVinciHEAP_free(temp);
            temp = compaction_profiling_head->next;
        }
        daVinciHEAP_free(compaction_profiling_head);
#endif /* STATIC_MEM_ALLOC */
    }

    compaction_profiling_head = NULL;
    compaction_calls = 0;
    compaction_time = 0;
}

void ClearCanvasProfilingData(void)
{
    if(canvas_profiling_list != NULL)
    {
#ifdef DYNAMIC_MEM_ALLOC
    CANVAS_PROFILING_NODE *temp = NULL;

        temp = canvas_profiling_list->next;
        while(temp!=canvas_profiling_list)
        {
                        canvas_profiling_list->next = temp->next;
                        daVinciHEAP_free(temp);
                        temp = canvas_profiling_list->next;
        }
        daVinciHEAP_free(canvas_profiling_list);
#else
        memset(canvas_array,0,((sizeof(CANVAS_PROFILING_NODE))*(canvas_calls>CANVAS_PROFILING_LIMIT?CANVAS_PROFILING_LIMIT:canvas_calls)));
#endif /* DYNAMIC_MEM_ALLOC */
    }

    canvas_profiling_list = NULL;
    canvas_calls = 0;
    cache_hit_count = createCanvasCount = createCanvasImageCount = createCachedCanvasImageCount = canvas_total_memory = 0;
}

void ClearSubtitlesProfilingData(void)
{
    if(subtitles_profiling_head != NULL)
    {
#ifdef DYNAMIC_MEM_ALLOC
        SUBTITLES_PROFILING_NODE *temp = NULL;
        temp = subtitles_profiling_head->next;
        while(temp!=subtitles_profiling_head)
        {
            subtitles_profiling_head->next = temp->next;
            daVinciHEAP_free(temp);
            temp = subtitles_profiling_head->next;
        }
        daVinciHEAP_free(subtitles_profiling_head);
#else
        memset(subtitles_array,0,((sizeof(SUBTITLES_PROFILING_NODE))*(subtitles_calls>SUBTITLES_PROFILING_LIMIT?SUBTITLES_PROFILING_LIMIT:subtitles_calls)));
#endif /* DYNAMIC_MEM_ALLOC */
    }

    subtitles_profiling_head = NULL;
    subtitles_calls = 0;
}

void ClearGraphicsOperationsProfilingData(void)
{
    int i=0;
    for(i=0;i<NO_OF_GRAPHICS_OPERATIONS;i++)
    {
        graphics_operations_array[i].calls=0;
        graphics_operations_array[i].time=0;
    }
    gettimeofday(&profiling_start_time, NULL);
}

void ClearGraphicProfilingData(void)
{
        ClearBlitProfilingData();
        ClearFillProfilingData();
        ClearDecodeProfilingData();
        ClearDrawtextProfilingData();
        ClearCanvasProfilingData();
        ClearSubtitlesProfilingData();
        ClearGraphicsOperationsProfilingData();
        ClearRefreshTaskProfilingData();
        ClearCompactionProfilingData();
#ifdef FEATURE_ANIMAGIK
      /*ClearAnimagikProfilingData();*/
#endif
}

void printCompileTimeConfigData(void)
{
   DBG((CVR_API, MOD_PRF, "--------------------------- COMPILE TIME CONFIG START -------------------------------------\n"));

   #ifdef FEATURE_ANIMAGIK
       DBG((CVR_API, MOD_PRF, "Animagik Support : %18s", "YES"));
   #else
       DBG((CVR_API, MOD_PRF, "Animagik Support : %18s", "NO"));
   #endif /* FEATURE_ANIMAGIK */

   #ifdef GRAPHICS_VIRTUAL_SCREEN
       DBG((CVR_API, MOD_PRF, "Overlay Configuration : %12s", "YES"));
   #else
       DBG((CVR_API, MOD_PRF, "Overlay Configuration : %12s", "NO"));
   #endif /* GRAPHICS_VIRTUAL_SCREEN */

   #ifdef GRAPHICS_TWO_SURFACE_MODEL
       DBG((CVR_API, MOD_PRF, "Surface Usage : %20s", "YES"));
   #else
       DBG((CVR_API, MOD_PRF, "Surface Usage : %20s", "NO"));
   #endif /* GRAPHICS_TWO_SURFACE_MODEL */

   #ifdef GRAPHICS_ALWAYS_ACTIVE
      DBG((CVR_API, MOD_PRF, "EPG Freeze on ITV Transition: %10s", "FREEZE"));
   #else
      DBG((CVR_API, MOD_PRF, "EPG Freeze on ITV Transition: %10s", "UNFREEZE"));
   #endif /* GRAPHICS_ALWAYS_ACTIVE */

   #ifdef GIFDECODE_USED
       DBG((CVR_API, MOD_PRF, "Image Decoder Support: %20s", "GIF IMAGE"));
   #endif /* GIFDECODE_USED */
   #ifdef JPEGDECODE_USED
       DBG((CVR_API, MOD_PRF, "Image Decoder Support: %21s", "JPEG IMAGE"));
   #endif /* JPEGDECODE_USED */
   #ifdef PNGDECODE_USED
       DBG((CVR_API, MOD_PRF, "Image Decoder Support: %20s", "PNG IMAGE"));
   #endif /* PNGDECODE_USED */

   #ifdef OSD_REFRESH_TIMER_USED
       DBG((CVR_API, MOD_PRF, "Refresh Task Config: %24s", "TIMER based"));
       #ifdef PLATFORM_GRAPHICS_REFRESH_TIMEOUT_TICKS
           DBG((CVR_API, MOD_PRF, "Refresh Timeout Ticks: %12d", PLATFORM_GRAPHICS_REFRESH_TIMEOUT_TICKS));
       #else
           DBG((CVR_API, MOD_PRF, "Refresh Timeout Ticks: %12d", 3));
       #endif /* PLATFORM_GRAPHICS_REFRESH_TIMEOUT_TICKS */
   #else
       DBG((CVR_API, MOD_PRF, "Refresh Task Config: %14s", "EVENT based"));
   #endif /* OSD_REFRESH_TIMER_USED */

   #ifdef OSD_REFRESH_RATE_CORRECTION
       DBG((CVR_API, MOD_PRF, "Refresh Rate Correction Config: %6s", "USED"));
   #else
       DBG((CVR_API, MOD_PRF, "Refresh Rate Correction Config: %6s", "NOT USED"));
   #endif /* OSD_REFRESH_RATE_CORRECTION */

   #ifdef GRAPHICS_CMM_PARTITION_USED
       DBG((CVR_API, MOD_PRF, "Graphics CMM Memory Size: %10d (MB)", (GRAPHICS_CMM_MEMORY_SIZE+GRAPHICS_CANVAS_CACHE_RESERVED_SIZE)/1024/1024));
   #endif /* GRAPHICS_CMM_PARTITION_USED */

   #ifdef GRAPHICS_ENABLE_MEMORY_CACHE
       DBG((CVR_API, MOD_PRF, "Graphics Memory Cache: %19s", "USED"));
   #else
       DBG((CVR_API, MOD_PRF, "Graphics Memory Cache: %19s", "NOT USED"));
   #endif /* GRAPHICS_ENABLE_MEMORY_CACHE */

   #ifdef GRAPHICS_CANVAS_CACHE_RESERVED_SIZE
       DBG((CVR_API, MOD_PRF, "Graphics Image Cache: %16s", "USED"));
   #else
       DBG((CVR_API, MOD_PRF, "Graphics Image Cache: %16s", "NOT USED"));
   #endif /* GRAPHICS_CANVAS_CACHE_RESERVED_SIZE */

   #ifdef GRAPHICS_IFRAME_CACHE_USED
       DBG((CVR_API, MOD_PRF, "Graphics IFrame Cache: %19s", "USED"));
   #else
       DBG((CVR_API, MOD_PRF, "Graphics IFrame Cache: %19s", "NOT USED"));
   #endif /* GRAPHICS_IFRAME_CACHE_USED */

   #ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
       DBG((CVR_API, MOD_PRF, "Flip Configuration: %22s", "USED"));
   #else
       DBG((CVR_API, MOD_PRF, "Flip Configuration: %22s", "NOT USED"));
   #endif /* GRAPHICS_SYNC_REFRESH_FLIP_MODEL */

   #ifdef GRAPHICS_HW_BLITTER_THRESHOLD
       DBG((CVR_API, MOD_PRF, "Blitter Threshold Value: %13x Bytes (HEX)", GRAPHICS_HW_BLITTER_THRESHOLD));
   #endif /* GRAPHICS_HW_BLITTER_THRESHOLD */

   #ifdef GRAPHICS_OSD_PIXEL_FORMAT
       DBG((CVR_API, MOD_PRF, "GRAPHICS OSD PIXEL FORMAT: %12d", GRAPHICS_OSD_PIXEL_FORMAT));
   #endif /* GRAPHICS_OSD_PIXEL_FORMAT */

   #ifdef GRAPHICS_ENABLE_PREMULT
       DBG((CVR_API, MOD_PRF, "ARGB8888 PREMULT: %23s", "ENABLED"));
   #else
       DBG((CVR_API, MOD_PRF, "ARGB8888 PREMULT: %23s", "DISABLED"));
   #endif /* GRAPHICS_ENABLE_PREMULT */

   #ifdef GRAPHICS_HD_OSD
       DBG((CVR_API, MOD_PRF, "GRAPHICS HD OSD: %24s", "ENABLED"));
   #else
       DBG((CVR_API, MOD_PRF, "GRAPHICS HD OSD: %24s", "DISABLED"));
   #endif /* GRAPHICS_HD_OSD */

   #ifdef GRAPHICS_ENABLE_HDOSD_AUTOFIT_TO_SD
       DBG((CVR_API, MOD_PRF, "GRAPHICS HDOSD AUTOFIT TO SD: %11s", "ENABLED"));
   #else
       DBG((CVR_API, MOD_PRF, "GRAPHICS HDOSD AUTOFIT TO SD: %11s", "DISABLED"));
   #endif /* GRAPHICS_ENABLE_HDOSD_AUTOFIT_TO_SD */

   #ifdef BORAZONEFONT_USED
       DBG((CVR_API, MOD_PRF, "Font Engine Enabled: %21s", "BORAZONE"));
   #endif /* BORAZONEFONT_USED */
   #ifdef SINOTYPEFONT_USED
       DBG((CVR_API, MOD_PRF, "Font Engine Enabled: %21s", "SINOTYPE"));
   #endif /* SINOTYPEFONT_USED */
   #ifdef FONTFUSION_USED
       DBG((CVR_API, MOD_PRF, "Font Engine Enabled: %23s", "FONTFUSION"));
   #endif /* FONTFUSION_USED */
   #ifdef PANORAMAFONT_USED
       DBG((CVR_API, MOD_PRF, "Font Engine Enabled: %21s", "PANORAMA"));
   #endif /* PANORAMAFONT_USED */

   #ifdef GRAPHICS_MAX_NUMBER_OF_SCALABLE_FONTS
       DBG((CVR_API, MOD_PRF, "MAX No OF SCALABLE FONTS: %10d", GRAPHICS_MAX_NUMBER_OF_SCALABLE_FONTS));
   #endif /* GRAPHICS_MAX_NUMBER_OF_SCALABLE_FONTS */

   #ifdef GRAPHICS_SYNC_REFRESH_BLIT_MODEL
       DBG((CVR_API, MOD_PRF, "VSYNC Feature: %26s", "ENABLED"));
       DBG((CVR_API, MOD_PRF, "GFX_SYNC_REF_WAIT_TIME_IN_VSYNCS: %d", GRAPHICS_SYNC_REFRESH_WAIT_TIME_IN_VSYNCS));
   #else
       DBG((CVR_API, MOD_PRF, "VSYNC Feature: %27s", "DISABLED"));
   #endif /* GRAPHICS_SYNC_REFRESH_BLIT_MODEL */

   #ifdef GRAPHICS_REFRESH_DELAY
       DBG((CVR_API, MOD_PRF, "GRAPHICS_REFRESH_DELAY: %12d", GRAPHICS_REFRESH_DELAY));
   #endif /* GRAPHICS_REFRESH_DELAY */

   #ifdef OSD_REFRESH_TIMER_USED
       DBG((CVR_API, MOD_PRF, "OSD_REFRESH_TIMEOUT: %14d", OSD_REFRESH_TIMEOUT));
   #endif /* OSD_REFRESH_TIMEOUT */

   #ifdef GRAPHICS_REFRESH_FORCED_DELAY_IN_TICKS
       DBG((CVR_API, MOD_PRF, "GFX_REF_FORCED_DELAY_IN_TICKS: %3d", GRAPHICS_REFRESH_FORCED_DELAY_IN_TICKS));
   #endif /* GRAPHICS_REFRESH_FORCED_DELAY_IN_TICKS */

   #ifdef OSD_REFRESH_RATE_CORRECTION
       DBG((CVR_API, MOD_PRF, "OSD_REFRESH_RATE_CORRECTION: %12s", "ENABLED"));
   #else
       DBG((CVR_API, MOD_PRF, "OSD_REFRESH_RATE_CORRECTION: %12s", "DISABLED"));
   #endif /* OSD_REFRESH_RATE_CORRECTION */

   DBG((CVR_API, MOD_PRF, "--------------------------- COMPILE TIME CONFIG END -------------------------------------\n"));
}

void PrintBlitProfilingData(void)
{
       int32_t canvas_type[10][4];/*canvas_type[][0]->source, canvas_type[][1]->dest, canvas_type[][2]->no of calls frm source to dest, canvas_type[][3]->total time taken*/
       uint32_t num_of_canvas_type=0;/*no of unique source-dest canvas pairs*/
       uint32_t i=0,hwCalls=0,swCalls=0,scaledBlits=0,noOfAPIFailureCalls=0,noOfTimeFailureCalls=0,thresholdLimit;
       uint8_t hwsw;
       BLIT_PROFILING_NODE *blit_profiling;
       for(i=0;i<10;i++)
         {
         canvas_type[i][2]=0;/*initializing total no of calls and time to 0*/
         canvas_type[i][3]=0;
        }
       blit_profiling = blit_profiling_head;
       if(blit_profiling != NULL)
       {
           DBG((CVR_API, MOD_PRF, "--------------------------- BLIT  DIAGNOSTICS START -------------------------------------\n"));
           DBG((CVR_API, MOD_PRF, " | taskId |  source  |    dest   | blitmode | time(ms) |    srcMem(kB/B)    |    destMem(kB/B)   | ScaledConfig | HW/SW | Status(API) | Status(Time) \n"));

           do
           {
                thresholdLimit = GetBlitterThreshold(blit_profiling->blitMode);
                if((blit_profiling->memDest) > thresholdLimit)
                {
                    hwsw=1;hwCalls++;
                }
                else
                {
                    hwsw=0;swCalls++;
                }

                for(i=0;i<num_of_canvas_type;i++)
                {
                    if(canvas_type[i][0]==blit_profiling->source && canvas_type[i][1]==blit_profiling->dest)/*if src-dest pair is present in the existing array*/
                    {
                        canvas_type[i][2]++;
                        canvas_type[i][3]+=blit_profiling->graphic_profiling.time;
                        break;
                    }
                }
                if(i==num_of_canvas_type)/*adding a new src-dest pair to the array*/
                    {
                        canvas_type[num_of_canvas_type][0] = blit_profiling->source;
                        canvas_type[num_of_canvas_type][1] = blit_profiling->dest;
                        canvas_type[num_of_canvas_type][2]++;
                        canvas_type[num_of_canvas_type][3]+=blit_profiling->graphic_profiling.time;
                        num_of_canvas_type++;
                    }

                if(blit_profiling->scaledConfig == 1)
                    scaledBlits++;
                if(blit_profiling->graphic_profiling.status == 1)
                    noOfAPIFailureCalls++;
                if(blit_profiling->graphic_profiling.time > THRESHOLD_TIME_BLIT_PROFILING)
                    noOfTimeFailureCalls++;
                DBG((CVR_API, MOD_PRF, " %7d%11.7s%14.7s%10d%10d%9d*%-4d=%4d/%-4d%8d*%-4d=%4d/%-4d%9s%9s%13s%13s",blit_profiling->graphic_profiling.taskId,blit_profiling->source_name,blit_profiling->dest_name,blit_profiling->blitMode,blit_profiling->graphic_profiling.time,(blit_profiling->swidth), (blit_profiling->sheight),(blit_profiling->memSrc)/SIZE_IN_KB,(blit_profiling->memSrc)%SIZE_IN_KB,(blit_profiling->dwidth),(blit_profiling->dheight),(blit_profiling->memDest)/SIZE_IN_KB,(blit_profiling->memDest)%SIZE_IN_KB,(blit_profiling->scaledConfig == 0)?"NO":"YES",(hwsw == 1)?"HW":"SW",(blit_profiling->graphic_profiling.status == 0)?"SUCCESS":"FAILURE",(blit_profiling->graphic_profiling.time > THRESHOLD_TIME_BLIT_PROFILING)?"WARNING":"OK"));
                blit_profiling = blit_profiling->next;
            }while(blit_profiling!=blit_profiling_head);

            DBG((CVR_API, MOD_PRF, "Total Count : [%d]     Total Time : [%d] \n", blit_calls,blit_time));
            DBG((CVR_API, MOD_PRF, "--------------------------- BLIT  DIAGNOSTICS END-------------------------------------"));
            DBG((CVR_API, MOD_PRF, "--------------------------- BLIT  DIAGNOSTICS SUMMARY START---------------------------\n"));

            DBG((CVR_API, MOD_PRF, " BLIT PROFILING LIMIT(defined for circular buffer implementation) : [%d]\n",BLIT_PROFILING_LIMIT));
            DBG((CVR_API, MOD_PRF, "|  source   |   dest    | noOfCalls | timeTaken(ms) |"));
            for(i=0;i<num_of_canvas_type;i++)
                {
                DBG((CVR_API, MOD_PRF, "%11s %11s %11d %13d",CanvasTypeToString(canvas_type[i][0]),CanvasTypeToString(canvas_type[i][1]),canvas_type[i][2],canvas_type[i][3]));
                }
            DBG((CVR_API, MOD_PRF, "Total HW Calls                : [%3d]  Total SW Calls               : [%3d]",hwCalls,swCalls));
            DBG((CVR_API, MOD_PRF, "Total No of Scaled Blits      : [%3d]  NonScaled Blits              : [%3d]", scaledBlits,((blit_calls>BLIT_PROFILING_LIMIT?BLIT_PROFILING_LIMIT:blit_calls) - scaledBlits)));
            DBG((CVR_API, MOD_PRF, "Total No of API Failure Calls : [%3d]  Total warnings based on Time : [%3d] ", noOfAPIFailureCalls, noOfTimeFailureCalls));
            DBG((CVR_API, MOD_PRF, "Total BLIT calls              : [%3d]  Total Time taken for BLIT    : [%3d] \n", blit_calls,blit_time));

            DBG((CVR_API, MOD_PRF, "--------------------------- BLIT  DIAGNOSTICS SUMMARY END-----------------------------\n"));
        }
}

void PrintFillProfilingData(void)
{
    uint32_t operation_canvas_type[15][4];/*canvas_type[][0]->operation, canvas_type[][1]->dest canvas, canvas_type[][2]->no of calls for (operation,dest), canvas_type[][3]->total time taken*/
    uint32_t i=0,j=0,flag=0,num_of_operation_type=3,total_calls=0,total_time=0;
    uint32_t num_of_operation_canvas_type=0;/*no of unique operation-canvas pairs*/
    uint32_t operation_type[3]={OPERATION_DRAW_RECT,OPERATION_FILL_RECT,OPERATION_CLEAR_RECT};
    uint32_t hwCalls=0,swCalls=0,noOfAPIFailureCalls=0,noOfTimeFailureCalls=0,thresholdLimit=0;
    uint8_t hwsw;
    FILL_PROFILING_NODE *fill_profiling;
    for(i=0;i<15;i++)
    {
        operation_canvas_type[i][2]=0;/*initializing total no of calls and time to 0*/
        operation_canvas_type[i][3]=0;
     }
    fill_profiling = fill_profiling_head;
    if(fill_profiling != NULL)
    {
          DBG((CVR_API, MOD_PRF, " ----------------------------- FILL DIAGNOSTICS START -----------------------------\n"));
          DBG((CVR_API, MOD_PRF, " | taskId |operation |  dest   | time(ms) |   destMem(kB/B)   | HW/SW | Status(API) | Status(Time) \n"));

            do
            {
                #ifdef GRAPHICS_HW_FILL_THRESHOLD
                    thresholdLimit = GRAPHICS_HW_FILL_THRESHOLD;
                #endif /* GRAPHICS_HW_FILL_THRESHOLD */

                if((fill_profiling->memDest) > thresholdLimit)
                    {hwsw=1;hwCalls++;}
                else
                    {hwsw=0;swCalls++;}

                for(i=0;i<num_of_operation_canvas_type;i++)
                {
                    if(operation_canvas_type[i][0]==fill_profiling->operation && operation_canvas_type[i][1]==fill_profiling->dest)/*if operation-canvas pair is present in the existing array*/
                        {
                            operation_canvas_type[i][2]++;
                            operation_canvas_type[i][3]+=fill_profiling->graphic_profiling.time;
                            break;
                        }
                }

                if(i == num_of_operation_canvas_type)/*adding a new operation-canvas pair to the array*/
                {
                    operation_canvas_type[num_of_operation_canvas_type][0] = fill_profiling->operation;
                    operation_canvas_type[num_of_operation_canvas_type][1] = fill_profiling->dest;
                    operation_canvas_type[num_of_operation_canvas_type][2]++;
                    operation_canvas_type[num_of_operation_canvas_type][3]+=fill_profiling->graphic_profiling.time;
                    num_of_operation_canvas_type++;
                }

                if(fill_profiling->graphic_profiling.status == 1)
                    noOfAPIFailureCalls++;
                if(fill_profiling->graphic_profiling.time > THRESHOLD_TIME_FILL_PROFILING)
                    noOfTimeFailureCalls++;

                DBG((CVR_API, MOD_PRF, " %7d%11s%11s%10d%9d*%-4d=%4d/%-4d%6s%12s%13s",fill_profiling->graphic_profiling.taskId,GetOperationType(fill_profiling->operation),CanvasTypeToString(fill_profiling->dest),fill_profiling->graphic_profiling.time,(fill_profiling->width),(fill_profiling->height),(fill_profiling->memDest)/SIZE_IN_KB,(fill_profiling->memDest)%SIZE_IN_KB,(hwsw == 1)?"HW":"SW",(fill_profiling->graphic_profiling.status == 0)?"SUCCESS":"FAILURE",(fill_profiling->graphic_profiling.time > THRESHOLD_TIME_FILL_PROFILING)?"WARNING":"OK"));
                fill_profiling = fill_profiling->next;
            }while(fill_profiling!=fill_profiling_head);

            DBG((CVR_API, MOD_PRF, "Total FILL Calls : [%d]     Total Time taken for FILL: [%d] \n", fill_calls,fill_time));
            DBG((CVR_API, MOD_PRF, "--------------------------- FILL DIAGNOSTICS END--------------------------------------"));
            DBG((CVR_API, MOD_PRF, "--------------------------- FILL  DIAGNOSTICS SUMMARY START---------------------------\n"));

            DBG((CVR_API, MOD_PRF, " FILL PROFILING LIMIT(defined for circular buffer implementation) : [%d]\n",FILL_PROFILING_LIMIT));
            DBG((CVR_API, MOD_PRF, "|   fillOperation_canvas   | noOfCalls | timeTaken(ms) |"));

            for(i=0;i<num_of_operation_type;i++)/*printing the summary of operation_canvas pairs*/
            {
                total_time=0;total_calls=0;
                for(j=0;j<num_of_operation_canvas_type;j++)
                {
                     if(operation_canvas_type[j][0] == operation_type[i])
                    {
                    DBG((CVR_API, MOD_PRF, "%11s _ %9s %10d %12d",GetOperationType(operation_canvas_type[j][0]),CanvasTypeToString(operation_canvas_type[j][1]),operation_canvas_type[j][2],operation_canvas_type[j][3]));
                    total_calls+=operation_canvas_type[j][2];
                    total_time+=operation_canvas_type[j][3];
                    flag=1;
                    }
                }
                if(flag==1)
                {
                    DBG((CVR_API, MOD_PRF, "%11s _ %9s %10d %12d",GetOperationType(operation_type[i]),"TOTAL",total_calls,total_time));
                    flag=0;
                }
            }
            DBG((CVR_API, MOD_PRF, "Total HW Calls                : [%3d]  Total SW Calls               : [%3d]",hwCalls,swCalls));
            DBG((CVR_API, MOD_PRF, "Total No of API Failure Calls : [%3d]  Total Warnings based on Time : [%3d] ", noOfAPIFailureCalls, noOfTimeFailureCalls));
            DBG((CVR_API, MOD_PRF, "Total Count                   : [%3d]  Total Time                   : [%3d]\n ", fill_calls,fill_time));

            DBG((CVR_API, MOD_PRF, "--------------------------- FILL  DIAGNOSTICS SUMMARY END-----------------------------\n"));
        }
}

void PrintDecodeProfilingData(void)
{
    DECODE_PROFILING_NODE *decode_profiling;
    uint32_t noOfAPIFailureCalls=0, noOfTimeFailureCalls = 0, createCanvasCalls = 0, drawImageCalls =0, IFrameCalls =0, hwCalls =0, swCalls =0;

    decode_profiling = decode_profiling_head;

    if(decode_profiling != NULL)
    {
        DBG((CVR_API, MOD_PRF, "-------------------------------- DECODE  DIAGNOSTICS START -------------------------------------\n"));
        DBG((CVR_API, MOD_PRF, " |   Operation   | Task Id | Time Taken(ms) | Image Type  | Palette Used |   Memory(kB/B)   | HW/SW | Status(API) | Status(Time)  \n"));
        do
        {
            if(decode_profiling->graphic_profiling.status !=0)
                noOfAPIFailureCalls++;

            if(decode_profiling->operation == OPERATION_CREATE_CANVAS_FROM_IMAGE_DATA)
            {
                createCanvasCalls++;
                swCalls++;
            }
            else if(decode_profiling->operation == OPERATION_DRAW_IMAGE)
            {
                drawImageCalls++;
                swCalls++;
            }
            else if(decode_profiling->operation == OPERATION_IFRAME_DECODING)
            {
                IFrameCalls++;
                hwCalls++;
            }

            if(decode_profiling->graphic_profiling.time > THRESHOLD_TIME_DECODE_PROFILING)
                noOfTimeFailureCalls++;

            DBG((CVR_API, MOD_PRF, "%15s %9d %12d   %12s %14s %8d*%-4d=%4d/%-4d %7s %10s %10s", GetOperationType(decode_profiling->operation), decode_profiling->graphic_profiling.taskId, decode_profiling->graphic_profiling.time, DecoderImageType(decode_profiling->imageType), (decode_profiling->paletteInfo == DAVINCI_USE_IMAGE_PALETTE)?"IMAGE":"SYSTEM", (decode_profiling->width), (decode_profiling->height), (decode_profiling->decodeMem)/SIZE_IN_KB, (decode_profiling->decodeMem)%SIZE_IN_KB, (decode_profiling->operation == OPERATION_IFRAME_DECODING)?"HW":"SW", (decode_profiling->graphic_profiling.status)==0?"SUCCESS":"FAILURE",(decode_profiling->graphic_profiling.time > THRESHOLD_TIME_DECODE_PROFILING)?"WARNING":"OK"));

            decode_profiling = decode_profiling->next;
        }while(decode_profiling!=decode_profiling_head);

        DBG((CVR_API, MOD_PRF, "Total DECODE Calls : [%d]     Total Time taken for DECODE : [%d] \n", decode_calls,decode_time));
        DBG((CVR_API, MOD_PRF, "--------------------------- DECODE  DIAGNOSTICS END-------------------------------------"));
        DBG((CVR_API, MOD_PRF, "--------------------------- DECODE  DIAGNOSTICS SUMMARY START---------------------------\n"));

        DBG((CVR_API, MOD_PRF, " DECODE PROFILING LIMIT(defined for circular buffer implementation) : [%d]\n",DECODE_PROFILING_LIMIT));
        DBG((CVR_API, MOD_PRF, "Total Count                   : [%3d]   Total Time                   : [%3d]", decode_calls, decode_time));
        DBG((CVR_API, MOD_PRF, "Total Create Canvas calls     : [%3d]   Total Draw Image calls       : [%3d]   Total IFrame Calls : [%d]", createCanvasCalls, drawImageCalls, IFrameCalls));
        DBG((CVR_API, MOD_PRF, "Total HW calls                : [%3d]   Total SW calls               : [%3d]", hwCalls, swCalls));
        DBG((CVR_API, MOD_PRF, "Total No of API failure calls : [%3d]   Total Warnings based on Time : [%3d] \n",noOfAPIFailureCalls, noOfTimeFailureCalls));

        DBG((CVR_API, MOD_PRF, " ---------------------------------DECODE  DIAGNOSTICS SUMMARY END----------------------------------\n"));
    }
}

void PrintDrawtextProfilingData(void)
{
    DRAWTEXT_PROFILING_NODE *drawtext_profiling;
    uint32_t noOfAPIFailureCalls=0, noOfTimeFailureCalls = 0, drawTextCalls = 0, fitWidthCalls =0, total_hits=0, total_misses=0;

    drawtext_profiling = drawtext_profiling_head;
    if(drawtext_profiling != NULL)
    {
        DBG((CVR_API, MOD_PRF, "GRAPHICS --------------------------- DRAWTEXT  DIAGNOSTICS START ---------------------------\n"));
        DBG((CVR_API, MOD_PRF, "| Operation |  Task  |  Total    | Font Engine |    Text Mode  | Font Engine |      Font Name    | Point | Cache | Cache  | Status | Status |"));
        DBG((CVR_API, MOD_PRF, "|           |   Id   | Time (ms) |   Time(ms)  |               |             |                   | Size  |  hits | Misses | (API)  | (Time) |\n"));

        do
        {
            if(drawtext_profiling->graphic_profiling.status !=0)
            noOfAPIFailureCalls++;

            if(drawtext_profiling->operation == OPERATION_DRAWTEXT)
            drawTextCalls++;

            if(drawtext_profiling->operation == OPERATION_DRAWTEXT_FITWIDTH)
            fitWidthCalls++;

            total_hits+=drawtext_profiling->char_cache_hits;
            total_misses+=drawtext_profiling->char_cache_misses;

            if(drawtext_profiling->graphic_profiling.time > THRESHOLD_TIME_DRAWTEXT_PROFILING)
                noOfTimeFailureCalls++;

            DBG((CVR_API, MOD_PRF, "%12s %7d %9d %12d %16s %11s %22s %8d %7d %8d %10s %8s", GetOperationType(drawtext_profiling->operation),
                drawtext_profiling->graphic_profiling.taskId, drawtext_profiling->graphic_profiling.time, drawtext_profiling->timeFontEng,
                GetTextMode(drawtext_profiling->textMode), GetFontEngine(drawtext_profiling->fontType), drawtext_profiling->fontName,
                drawtext_profiling->pointSize, drawtext_profiling->char_cache_hits, drawtext_profiling->char_cache_misses,
                (drawtext_profiling->graphic_profiling.status == 0)?"SUCCESS":"FAILURE", (drawtext_profiling->graphic_profiling.time > THRESHOLD_TIME_DRAWTEXT_PROFILING)?"WARNING":"OK" ));

            drawtext_profiling = drawtext_profiling->next;
        }while(drawtext_profiling!=drawtext_profiling_head);

        DBG((CVR_API, MOD_PRF, "Total Count : [%d]     Total Time : [%d] \n", drawtext_calls,drawtext_time));
        DBG((CVR_API, MOD_PRF, "--------------------------- DRAWTEXT  DIAGNOSTICS END-------------------------------------"));
        DBG((CVR_API, MOD_PRF, "--------------------------- DRAWTEXT  DIAGNOSTICS SUMMARY START---------------------------\n"));

        DBG((CVR_API, MOD_PRF, "DRAWTEXT PROFILING LIMIT(defined for circular buffer implementation)             : [%3d]\n",DRAWTEXT_PROFILING_LIMIT));
        DBG((CVR_API, MOD_PRF, "Total DRAWTEXT Calls          : [%3d]   Total Time taken for DRAWTEXT            : [%3d]", drawtext_calls, drawtext_time));
        DBG((CVR_API, MOD_PRF, "Total Draw Text calls         : [%3d]   Total Drawtext FitWidth calls            : [%3d]", drawTextCalls, fitWidthCalls));
        DBG((CVR_API, MOD_PRF, "Total Glyph Cache hits        : [%3d]   Total Glyph cache misses                 : [%3d]", total_hits, total_misses));
        DBG((CVR_API, MOD_PRF, "Total No of API failure calls : [%3d]   Total No of Warnings based on Time Taken : [%3d] \n",noOfAPIFailureCalls, noOfTimeFailureCalls));

        DBG((CVR_API, MOD_PRF, "--------------------------- DRAWTEXT  DIAGNOSTICS SUMMARY END-----------------------------\n"));
    }
}

/*Prints the summary of the Canvas data*/
void PrintCanvasProfilingData(void)
{
    CANVAS_PROFILING_NODE *canvasprofiling = NULL;
    int32_t active_canvas = 0, deactive_canvas = 0;
    uint32_t unfrag_mem = 0, free_mem = 0, total_time = 0;
    uint32_t graphicsCMMPartitionSize = 0;
    uint32_t IFrameCachePartitionSize = 0;
    uint32_t netFrontCMMPartitionSize = 0;
    int32_t contigMemorySurfaces = 0;
    uint32_t screenBufferSize = 0;
    uint32_t contigMemSize = 0;

    canvasprofiling = canvas_profiling_list;

    if (canvasprofiling != NULL)
    {

        DBG((CVR_API, MOD_PRF, "|-----------------------------------------------------------------DYNAMIC CANVAS MEMORY PROFILING-------------------------------------------------------------------------|\n"));
        DBG((CVR_API, MOD_PRF, "| Task ID|        Operation Type   | In Use| Memory Peak| Width| Height| Memory(KB)| Time Taken(ms)| Cache ID| Cache Priority| Clear Rect Time(ms)| Status| Canvas Address|\n"));

        do
        {
            if(((canvasprofiling->clear_rect_time_taken) == CLEAR_RECT_NOT_APPLICABLE) && (canvasprofiling->cacheId == CACHE_NOT_APPLICABLE && canvasprofiling->cachePriority == CACHE_NOT_APPLICABLE))
            {
                DBG((CVR_API, MOD_PRF, " %7s| %24s| %6d| %11d| %5d| %6d| %10d| %14d| %8s| %14s| %19s| %6s| %14x", "NA",(GetOperationType(canvasprofiling->operation_type)),canvasprofiling->in_use, canvasprofiling->mark_peak,canvasprofiling->width, canvasprofiling->height, ((4*canvasprofiling->width*canvasprofiling->height)/SIZE_IN_KB), canvasprofiling->time_taken, "NA", "NA","NA","NA",canvasprofiling->canvas_address));
            }
            else if(((canvasprofiling->clear_rect_time_taken) == CLEAR_RECT_NOT_APPLICABLE) && (canvasprofiling->cacheId != CACHE_NOT_APPLICABLE && canvasprofiling->cachePriority != CACHE_NOT_APPLICABLE))
            {
                DBG((CVR_API, MOD_PRF, " %7d| %24s| %6d| %11d| %5d| %6d| %10d| %14d| %8d| %14d| %19s| %6s| %14x", canvasprofiling->graphicProfilingNode.taskId,(GetOperationType(canvasprofiling->operation_type)),canvasprofiling->in_use, canvasprofiling->mark_peak,canvasprofiling->width, canvasprofiling->height, ((4*canvasprofiling->width*canvasprofiling->height)/SIZE_IN_KB), canvasprofiling->time_taken, canvasprofiling->cacheId, canvasprofiling->cachePriority,"NA",(canvasprofiling->graphicProfilingNode.status== 0)?"SUCCESS":"FAILURE", canvasprofiling->canvas_address));
            }
            else if(((canvasprofiling->clear_rect_time_taken) == CLEAR_RECT_NOT_APPLICABLE) && (canvasprofiling->cacheId == CACHE_NOT_APPLICABLE && canvasprofiling->imageName[0] != 0 && canvasprofiling->cachePriority != CACHE_NOT_APPLICABLE))
            {
                DBG((CVR_API, MOD_PRF, " %7d| %24s| %6d| %11d| %5d| %6d| %10d| %14d| %s | %14d| %19s| %6s| %14x", canvasprofiling->graphicProfilingNode.taskId,(GetOperationType(canvasprofiling->operation_type)),canvasprofiling->in_use, canvasprofiling->mark_peak,canvasprofiling->width, canvasprofiling->height, ((4*canvasprofiling->width*canvasprofiling->height)/SIZE_IN_KB), canvasprofiling->time_taken, canvasprofiling->imageName, canvasprofiling->cachePriority,"NA",(canvasprofiling->graphicProfilingNode.status== 0)?"SUCCESS":"FAILURE", canvasprofiling->canvas_address));
            }
            else if(((canvasprofiling->clear_rect_time_taken) != CLEAR_RECT_NOT_APPLICABLE) && (canvasprofiling->cacheId == CACHE_NOT_APPLICABLE && canvasprofiling->cachePriority == CACHE_NOT_APPLICABLE))
            {
                DBG((CVR_API, MOD_PRF, " %7d| %24s| %6d| %11d| %5d| %6d| %10d| %14d| %8s| %14s| %19d| %6s| %14x", canvasprofiling->graphicProfilingNode.taskId, (GetOperationType(canvasprofiling->operation_type)),canvasprofiling->in_use, canvasprofiling->mark_peak,canvasprofiling->width, canvasprofiling->height, ((4*canvasprofiling->width*canvasprofiling->height)/SIZE_IN_KB), canvasprofiling->time_taken, "NA", "NA",canvasprofiling->clear_rect_time_taken, (canvasprofiling->graphicProfilingNode.status== 0)?"SUCCESS":"FAILURE", canvasprofiling->canvas_address));
            }
            else
            {
                DBG((CVR_API, MOD_PRF, " %7d| %24s| %6d| %11d| %5d| %6d| %10d| %14d| %8d| %14d| %19d| %6s| %14x", canvasprofiling->graphicProfilingNode.taskId, (GetOperationType(canvasprofiling->operation_type)),canvasprofiling->in_use, canvasprofiling->mark_peak,canvasprofiling->width, canvasprofiling->height, ((4*canvasprofiling->width*canvasprofiling->height)/SIZE_IN_KB), canvasprofiling->time_taken, canvasprofiling->cacheId, canvasprofiling->cachePriority,canvasprofiling->clear_rect_time_taken, (canvasprofiling->graphicProfilingNode.status== 0)?"SUCCESS":"FAILURE", canvasprofiling->canvas_address));
            }
            if(canvasprofiling->in_use == TRUE)
            {
                active_canvas++;
            }
            else if(canvasprofiling->in_use == FALSE)
            {
                deactive_canvas++;
            }

            total_time += canvasprofiling->time_taken;
            canvasprofiling = canvasprofiling->next;
        }while(canvasprofiling != canvas_profiling_list);

    graphicsCMMPartitionSize = getGraphicsCMMPartitionSize();
    netFrontCMMPartitionSize = getNetFrontCMMPartitionSize();
#if defined (CDI_IMPLEMENTATION)
    IFrameCachePartitionSize = init_getDavinciIFrameCachePartitionSize();
    Get_CMMGraphicsInternalMemoryDetails(&contigMemorySurfaces,&screenBufferSize,&contigMemSize);
#endif
    daVinciHEAP_GetUnfragCMM_Memory(&unfrag_mem);
    daVinciHEAP_GetFreeCMM_Memory(&free_mem);

    DBG((CVR_API, MOD_PRF, "|-------------------------------------------------------------------DYNAMIC CANVAS MEMORY PROFILING SUMMARY-----------------------------------------------------------------|\n"));
    DBG((CVR_API, MOD_PRF, " CANVAS PROFILING LIMIT(defined for circular buffer implementation) : [%d]\n",CANVAS_PROFILING_LIMIT));
    DBG((CVR_API, MOD_PRF, "|No. of active canvases                      : [%7d] |", active_canvas));
    DBG((CVR_API, MOD_PRF, "|No. of deleted canvases                     : [%7d] |", deactive_canvas));
    DBG((CVR_API, MOD_PRF, "|No. of Create Canvas call                   : [%7d] |", createCanvasCount));
    DBG((CVR_API, MOD_PRF, "|No. of Create Canvas From Image data        : [%7d] |",(createCanvasImageCount - createCachedCanvasImageCount)));
    DBG((CVR_API, MOD_PRF, "|No. of Create Cached Canvas From Image data : [%7d] |", createCachedCanvasImageCount));
    DBG((CVR_API, MOD_PRF, "|Cache Hit Count                             : [%7d] |", cache_hit_count));
    DBG((CVR_API, MOD_PRF, "|Total time to create canvases(ms)           : [%7d] |", total_time));
    DBG((CVR_API, MOD_PRF, "|Start Memory                                : [%5dKB] |", mem_prof_start/SIZE_IN_KB));
    DBG((CVR_API, MOD_PRF, "|Peak Memory                                 : [%5dKB] |", peak_mem/SIZE_IN_KB));
    DBG((CVR_API, MOD_PRF, "|Total Canvas Memory                         : [%5dKB] |", canvas_total_memory/SIZE_IN_KB));
#if defined (CDI_IMPLEMENTATION)
    DBG((CVR_API, MOD_PRF, "|Total Plane Memory                          : [%5dKB] |", plane_total_memory/SIZE_IN_KB));
#endif
    DBG((CVR_API, MOD_PRF, "|Free CMM Memory                             : [%5dKB] |", free_mem/SIZE_IN_KB));
    DBG((CVR_API, MOD_PRF, "|Unfrag Memory                               : [%5dKB] |", unfrag_mem/SIZE_IN_KB));
    DBG((CVR_API, MOD_PRF, "|Graphics CMM Partition Size                 : [%5dKB] |", graphicsCMMPartitionSize/SIZE_IN_KB));
    DBG((CVR_API, MOD_PRF, "|NetFront CMM Partition size                 : [%5dKB] |", netFrontCMMPartitionSize/SIZE_IN_KB));
#if defined (CDI_IMPLEMENTATION)
    DBG((CVR_API, MOD_PRF, "|IFrame Cache Partition Size                 : [%5dKB] |", IFrameCachePartitionSize/SIZE_IN_KB));
    DBG((CVR_API, MOD_PRF, "|Number of Contig Memory Surfaces            : [%7d] |", contigMemorySurfaces));
    DBG((CVR_API, MOD_PRF, "|Single screen Buffer Size                   : [%5dKB] |", (screenBufferSize/SIZE_IN_KB)));
    DBG((CVR_API, MOD_PRF, "|Contig Memory for graphics buffers          : [%5dKB] |", (contigMemSize/SIZE_IN_KB)));
    DBG((CVR_API, MOD_PRF, "|Total Contig Memory usage                   : [%5dKB] |", totalContigMemUsage/SIZE_IN_KB));
#endif

#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
    DBG((CVR_API, MOD_PRF, "|GRAPHICS_SYNC_REFRESH_FLIP_MODEL            : [%s]|", "ENABLED"));
#else
    DBG((CVR_API, MOD_PRF, "|GRAPHICS_SYNC_REFRESH_FLIP_MODEL            : [%s]|", "DISABLED"));
#endif
    DBG((CVR_API, MOD_PRF, "|-------------------------------END SUMMARY--------------------------------|\n"));

    }

}

void PrintSubtitlesProfilingData(void)
{
    int render_time = 0;
    SUBTITLES_PROFILING_NODE *subtitles_profiling=NULL;
    subtitles_profiling = subtitles_profiling_head;
    if(subtitles_profiling != NULL)
    {
          DBG((CVR_API, MOD_PRF, " ---------------------------------------------- SUBTITLES DIAGNOSTICS START -----------------------------------------------\n"));
          DBG((CVR_API, MOD_PRF, " |   tag   |Obj Creation Time(ticks) | Obj Decoding Time(ms) | Obj Display Time(ticks) | RefreshTask End Time(ticks) \n"));
        do
        {
            if(subtitles_profiling->renderingTime == 0)
            {
                subtitles_profiling->refreshTask_end_time_ticks = 0;
            }
            else
            {
                render_time+=subtitles_profiling->renderingTime;
            }
            DBG((CVR_API, MOD_PRF, " %5d%13lu%30d%25lu%25lu",subtitles_profiling->go_tag,subtitles_profiling->evt_rec_time_ticks,subtitles_profiling->renderingTime,subtitles_profiling->display_time_ticks,subtitles_profiling->refreshTask_end_time_ticks));
            subtitles_profiling = subtitles_profiling->next;
        }while(subtitles_profiling!=subtitles_profiling_head);

        DBG((CVR_API, MOD_PRF, "SUBTITLES PROFILING LIMIT(defined for circular buffer implementation) : [%d]",SUBTITLES_PROFILING_LIMIT));
        DBG((CVR_API, MOD_PRF, "Total Count(No of subtitle objects) : [%d]  ", subtitles_calls));
        DBG((CVR_API, MOD_PRF, "RenderingTime(ms) : [%d] ",render_time));
        DBG((CVR_API, MOD_PRF, "----------------------------------------------- SUBTITLES DIAGNOSTICS END---------------------------------------------------|\n"));
    }
}

/*Prints the summary of the Refresh task data*/
void PrintRefreshTaskProfilingData(void)
{
    REFRESH_TASK_PROFILING_NODE *refreshtask_profiling = NULL;
    uint32_t no_of_refresh_task_operations = 0;
    int32_t totalRefreshTime=0, totalRefLockTime=0, totalBlitLockTime=0, totalBlitExecTime=0, totalRefWaitTime=0;
    int32_t totalInputResolutionChange = 0,totalOutputResolutionChange = 0;

    refreshtask_profiling = refresh_task_profiling_head;

    if (refreshtask_profiling != NULL)
    {

        DBG((CVR_API, MOD_PRF, "|-------------------------------REFRESH TASK PROFILING--------------------------------|\n"));
        DBG((CVR_API, MOD_PRF, "| IFrame| Animagik| Subtitle| RefreshTask Time| Composition(HW+SW)| Blit exec.| Ref task wait| Dirty Rect(Height X Width)| No. of Ops | Ax Computation| Ax Rendering| Ref. task start| Ref. lock| Blit lock| InputResolutionChange| OutputResolutionChange"));
        DBG((CVR_API, MOD_PRF, "|       |         |         |    Taken(ms)    |      Time(ms)     |  time(ms) |   time(ms)   |                           |            |    Time(ms)   |   Time(ms)  |   time(ticks)  | time(ms) | time(ms) |    time(ms)          |    time(ms)           "));

        do
        {
            if(refreshtask_profiling->animagik_feature == FALSE)
            {
                DBG((CVR_API, MOD_PRF, "%7d | %8d| %8d| %16d| %18d| %10d| %13d|  %18dx%4d  | %11d| %14s| %12s| %15ld| %9d| %9d| %18d| %18d|",
                    refreshtask_profiling->iframe_decode, refreshtask_profiling->animagik_feature, refreshtask_profiling->subtitle_feature,
                    refreshtask_profiling->time_taken, refreshtask_profiling->time_taken_composition, refreshtask_profiling->time_taken_blitExec,
                    refreshtask_profiling->time_taken_refWait, refreshtask_profiling->dirtyrect_height, refreshtask_profiling->dirtyrect_width,
                    refreshtask_profiling->num_of_ops, "NA", "NA", refreshtask_profiling->time_taken_refTaskStart,
                    refreshtask_profiling->time_taken_refLock, refreshtask_profiling->time_taken_blitLock, refreshtask_profiling->time_taken_inputResolutionChange, refreshtask_profiling->time_taken_outputResolutionChange));
            }
            else
            {
                DBG((CVR_API, MOD_PRF, "%7d | %8d| %8d| %16d| %18d| %10d| %13d|  %18dx%4d  | %11d| %14d| %12d| %15ld| %9d| %9d| %18d| %18d|",
                    refreshtask_profiling->iframe_decode, refreshtask_profiling->animagik_feature, refreshtask_profiling->subtitle_feature,
                    refreshtask_profiling->time_taken, refreshtask_profiling->time_taken_composition, refreshtask_profiling->time_taken_blitExec,
                    refreshtask_profiling->time_taken_refWait, refreshtask_profiling->dirtyrect_height, refreshtask_profiling->dirtyrect_width,
                    refreshtask_profiling->num_of_ops, refreshtask_profiling->time_taken_axComputation, refreshtask_profiling->time_taken_axRendering,
                    refreshtask_profiling->time_taken_refTaskStart, refreshtask_profiling->time_taken_refLock, refreshtask_profiling->time_taken_blitLock, refreshtask_profiling->time_taken_inputResolutionChange, refreshtask_profiling->time_taken_outputResolutionChange));
            }
            no_of_refresh_task_operations++;
			totalRefreshTime += refreshtask_profiling->time_taken;
            totalRefLockTime += refreshtask_profiling->time_taken_refLock;
            totalBlitLockTime += refreshtask_profiling->time_taken_blitLock;
            totalBlitExecTime += refreshtask_profiling->time_taken_blitExec;
            totalRefWaitTime += refreshtask_profiling->time_taken_refWait;
            totalInputResolutionChange += refreshtask_profiling->time_taken_inputResolutionChange;
            totalOutputResolutionChange += refreshtask_profiling->time_taken_outputResolutionChange;

            refreshtask_profiling = refreshtask_profiling->next;
        }while(refreshtask_profiling != refresh_task_profiling_head);

    DBG((CVR_API, MOD_PRF, "|-------------------------------REFRESH TASK PROFILING SUMMARY--------------------------------|\n"));
	DBG((CVR_API,MOD_PRF,"REF TASK PROFILING LIMIT(defined for circular buffer implementation) : [%d]",REFRESH_TASK_PROFILING_LIMIT));
#if defined(OSD_REFRESH_TIMER_USED) && defined(OSD_REFRESH_RATE_CORRECTION)
    DBG((CVR_API,MOD_PRF,"Refresh Task                           : %s", "TIME BASED"));
#else
    DBG((CVR_API,MOD_PRF,"Refresh Task                           : %s", "EVENT BASED"));
#endif
    DBG((CVR_API,MOD_PRF,"Total No. of Ref task opn              : [%d]", refresh_task_calls));
	if(refresh_task_calls >= REFRESH_TASK_PROFILING_LIMIT)
	{
		DBG((CVR_API,MOD_PRF,"Total No. of Ref task opn(Upto Buffer Limit) : [%d]", no_of_refresh_task_operations));
	}
    DBG((CVR_API,MOD_PRF,"Total Refresh Task Time(ms)            : [%d]",refresh_task_time));
	if(refresh_task_calls >= REFRESH_TASK_PROFILING_LIMIT)
	{
		DBG((CVR_API,MOD_PRF,"Total Refresh Task Time(ms)(Upto Buffer Limit) : [%d]", totalRefreshTime));
	}
    DBG((CVR_API,MOD_PRF,"Avg. Refresh Task Time(ms)              : [%d]",(totalRefreshTime/no_of_refresh_task_operations)));
    DBG((CVR_API,MOD_PRF,"---Avg. Refresh Lock Time(ms)           : [%d]",(totalRefLockTime/no_of_refresh_task_operations)));
    DBG((CVR_API,MOD_PRF,"---Avg. Blit Lock Time(ms)              : [%d]",(totalBlitLockTime/no_of_refresh_task_operations)));
    DBG((CVR_API,MOD_PRF,"---Avg. Blit Execution Time(ms)         : [%d]",(totalBlitExecTime/no_of_refresh_task_operations)));
    DBG((CVR_API,MOD_PRF,"---Avg. Ref task wait Time(ms)          : [%d]",(totalRefWaitTime/no_of_refresh_task_operations)));
    DBG((CVR_API,MOD_PRF,"---Avg. InputResolution ChangeTime(ms)  : [%d]", (totalInputResolutionChange/no_of_refresh_task_operations)));
    DBG((CVR_API,MOD_PRF,"---Avg. OutputResolution ChangeTime(ms) : [%d]", (totalOutputResolutionChange/no_of_refresh_task_operations)));
    DBG((CVR_API, MOD_PRF, "|-------------------------------END SUMMARY--------------------------------|"));

    }

}

/*Prints the summary of the Compaction data*/
void PrintCompactionProfilingData(void)
{
    COMPACTION_PROFILING_NODE *compaction_profiling = NULL;
    uint32_t no_of_compaction_operations = 0;
    uint32_t totalCompactionTime=0, totalBlitExecTime=0;

    compaction_profiling = compaction_profiling_head;

    if (compaction_profiling != NULL)
    {

        DBG((CVR_API, MOD_PRF, "|-------------------------------COMPACTION PROFILING--------------------------------|\n"));
        DBG((CVR_API, MOD_PRF, "| Task ID | Source Size | Compaction Time | Blit Exec Time | No of Blit | No of Memmove | Overlap |"));
        DBG((CVR_API, MOD_PRF, "|         |   (kB/B)    |       (ms)      |      (ms)      |            |               |         |"));

        do
        {
            DBG((CVR_API, MOD_PRF, "|%8d |  %4d/%-4d  | %16d| %15d| %10d | %13d | %7d |",
                compaction_profiling->taskId, (compaction_profiling->source_size)/SIZE_IN_KB,(compaction_profiling->source_size)%SIZE_IN_KB, compaction_profiling->time_taken,compaction_profiling->time_taken_blitExec,
                compaction_profiling->num_blit,compaction_profiling->num_memmove,(compaction_profiling->overlap)));

            no_of_compaction_operations++;
            totalCompactionTime += compaction_profiling->time_taken;
            totalBlitExecTime += compaction_profiling->time_taken_blitExec;
            compaction_profiling = compaction_profiling->next;
        }while(compaction_profiling != compaction_profiling_head);

    DBG((CVR_API, MOD_PRF, "|-------------------------------COMPACTION PROFILING SUMMARY--------------------------------|\n"));
    DBG((CVR_API,MOD_PRF,"COMPACTION PROFILING LIMIT(defined for circular buffer implementation) : [%d]",COMPACTION_PROFILING_LIMIT));
    DBG((CVR_API,MOD_PRF,"Total No. of compaction opn          : [%d]", compaction_calls));
    if(compaction_calls >= COMPACTION_PROFILING_LIMIT)
    {
        DBG((CVR_API,MOD_PRF,"Total No. of compaction opn(Upto Buffer Limit) : [%d]", no_of_compaction_operations));
    }
    DBG((CVR_API,MOD_PRF,"Total Compaction Time(ms)            : [%d]",compaction_time));
    if(compaction_calls >= COMPACTION_PROFILING_LIMIT)
    {
        DBG((CVR_API,MOD_PRF,"Total Compaction Time(ms)(Upto Buffer Limit) : [%d]", totalCompactionTime));
    }
    DBG((CVR_API,MOD_PRF,"Avg. Compaction Time(ms)             : [%d]",(totalCompactionTime/no_of_compaction_operations)));
    DBG((CVR_API,MOD_PRF,"---Avg. Blit Execution Time(ms)      : [%d]",(totalBlitExecTime/no_of_compaction_operations)));
    DBG((CVR_API, MOD_PRF, "|-------------------------------END SUMMARY--------------------------------|"));

    }

}

void PrintGraphicsOperationsProfilingData(void)
{
    int i=0,total_calls=0,total_time=0, diff_time=0;
    struct timeval profiling_end_time;
    DBG((CVR_API, MOD_PRF, "--------------------- SUMMARY OF ALL GRAPHICS OPERATIONS START ---------------------\n"));
    DBG((CVR_API, MOD_PRF, "   |            Operation             | No Of Calls | Time Taken(ms) |  \n"));
    for(i=0;i<NO_OF_GRAPHICS_OPERATIONS;i++)
    {
        if(graphics_operations_array[i].calls > 0)
        {
            DBG((CVR_API, MOD_PRF, "%29s  %15d  %15d", GetOperationType(i), graphics_operations_array[i].calls, graphics_operations_array[i].time));
            if(i!=OPERATION_CMM_LOCK)
            {
            total_calls+=graphics_operations_array[i].calls;
            total_time+=graphics_operations_array[i].time;
            }
        }
    }
    gettimeofday(&profiling_end_time, NULL);
    diff_time = time_difference(&profiling_end_time, &profiling_start_time);
    DBG((CVR_API, MOD_PRF, "---------------------------------------------------------------------------------------"));
    DBG((CVR_API, MOD_PRF, "Total time for which Profiling was ON(ms) : [%d] \n", diff_time));
    DBG((CVR_API, MOD_PRF, "---------------------------------------------------------------------------------------"));
    DBG((CVR_API, MOD_PRF, "Total Graphics Calls : [%d]     Total Graphics Time(ms) : [%d]", total_calls,total_time));
    DBG((CVR_API, MOD_PRF, "---------------------------------------------------------------------------------------\n"));
    DBG((CVR_API, MOD_PRF, "--------------------- SUMMARY OF ALL GRAPHICS OPERATIONS  END------------------------\n"));
}

void PrintGraphicProfilingData(void)
{
    if(f_enable_graphic_profiling == TRUE)
    {
        printCompileTimeConfigData();
        PrintGraphicsOperationsProfilingData();
        PrintBlitProfilingData();
        PrintFillProfilingData();
        PrintDecodeProfilingData();
        PrintDrawtextProfilingData();
        PrintCanvasProfilingData();
        PrintSubtitlesProfilingData();
        PrintRefreshTaskProfilingData();
        PrintCompactionProfilingData();
#ifdef FEATURE_ANIMAGIK
     /* PrintAnimagikProfilingData(); */
#endif
    }
    else
    {
        DBG((CVR_API, MOD_PRF, "--------------------- NO DATA TO PRINT------------------------\n"));
    }
}

#endif /* ENABLE_GRAPHICS_PROFILING */
