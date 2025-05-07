/* *************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    :  Davinci Graphic Profiling
*  File Name           :  davinci_profiling.h
*  Description         :  Functions and structures related to Graphics Davinci Profiling
*  Author              :  Ajay V, Daniel R & Pooja N
*  Originated          :
*
***************************************************************************************/
#ifndef DAVINCI_PROFILING_H_INCLUDED
#define DAVINCI_PROFILING_H_INCLUDED

#ifdef ENABLE_GRAPHICS_PROFILING

#include <sys/time.h>
#include <time.h>

extern unsigned char f_enable_graphic_profiling;
extern int char_cache_hits, char_cache_misses, alloc_count, free_count, cached_count;
extern  int32_t createCanvasCount, createCanvasImageCount, createCachedCanvasImageCount, cache_hit_count,canvas_total_memory,plane_total_memory;
extern uint32_t totalContigMemUsage;

#ifndef THRESHOLD_TIME_GRAPHICS_OPERATIONS
#define THRESHOLD_TIME_GRAPHICS_OPERATIONS          0 /* Set to 0 to trace entry-exit of function */
#endif

#ifndef THRESHOLD_TIME_BLIT_PROFILING
#define THRESHOLD_TIME_BLIT_PROFILING               5 /* Threshold time to capture success/failure according to the time taken for individual operation */
#endif

#ifndef THRESHOLD_TIME_FILL_PROFILING
#define THRESHOLD_TIME_FILL_PROFILING               5
#endif
#ifndef THRESHOLD_TIME_DECODE_PROFILING
#define THRESHOLD_TIME_DECODE_PROFILING             50
#endif
#ifndef THRESHOLD_TIME_DRAWTEXT_PROFILING
#define THRESHOLD_TIME_DRAWTEXT_PROFILING           5
#endif

#ifndef BLIT_PROFILING_LIMIT
#define BLIT_PROFILING_LIMIT                        500 /* Defined for circular buffer implementation */
#endif

#ifndef COMPACTION_PROFILING_LIMIT
#define COMPACTION_PROFILING_LIMIT                  500 /* Defined for circular buffer implementation */
#endif

#ifndef FILL_PROFILING_LIMIT
#define FILL_PROFILING_LIMIT                        500
#endif
#ifndef CANVAS_PROFILING_LIMIT
#define CANVAS_PROFILING_LIMIT                      500
#endif
#ifndef DECODE_PROFILING_LIMIT
#define DECODE_PROFILING_LIMIT                      500
#endif
#ifndef DRAWTEXT_PROFILING_LIMIT
#define DRAWTEXT_PROFILING_LIMIT                    500
#endif
#ifndef SUBTITLES_PROFILING_LIMIT
#define SUBTITLES_PROFILING_LIMIT                   500
#endif
#ifndef REFRESH_TASK_PROFILING_LIMIT
#define REFRESH_TASK_PROFILING_LIMIT                500
#endif

#ifndef GRAPHICS_HW_BLITTER_THRESHOLD
#define GRAPHICS_HW_BLITTER_THRESHOLD               0x4000 /* Blitter Threshold for each operation */
#endif
#define CLEAR_RECT_NOT_APPLICABLE                   0xFFFF
#define CACHE_NOT_APPLICABLE                        0xFFFF
#define NOT_APPLICABLE                              0xFFFF
#define SIZE_IN_KB                                  1024
#define CANVAS_PEAK_MEMORY                          5120 * 1024
#define DAVINCI_IMAGE_LENGTH                        100
#define PROFILING_COUNT_INCREMENT(count)            if(f_enable_graphic_profiling == TRUE)\
                                                    count++;
#define PROFILING_CACHE_HIT_COUNT(cache_hit_count)  cache_hit_count++;
#define PROFILING_CACHED_CANVAS_FUNCTION_CALL_COUNT(cached_canvas_count) cached_canvas_count++;
#define PROFILING_FILL_UP_CACHE_DETAILS\
                                                    if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                        PROFILING_CACHED_CANVAS_FUNCTION_CALL_COUNT(createCachedCanvasImageCount);\
                                                        if(((CANVAS_PROFILING_NODE *)((*(cacheImageData->returnResult))->canvasProfilingPlaceHolder)) != NULL)\
                                                        {\
                                                            ((CANVAS_PROFILING_NODE *)((*(cacheImageData->returnResult))->canvasProfilingPlaceHolder))->cachePriority = cacheImageData->cachePriority;\
                                                            if(cacheImageData->imageType == DAVINCI_CACHE_IMAGE_TYPE_ID )\
                                                            {\
                                                                ((CANVAS_PROFILING_NODE *)((*(cacheImageData->returnResult))->canvasProfilingPlaceHolder))->cacheId = cacheImageData->cacheID;\
                                                            }\
                                                            else\
                                                            {\
															    uint8_t *imageName = NULL;\
															    imageName = ((CANVAS_PROFILING_NODE *)((*(cacheImageData->returnResult))->canvasProfilingPlaceHolder))->imageName;\
															    memset(imageName, 0, DAVINCI_IMAGE_LENGTH);\
															    strncpy((int8_t*)imageName, (int8_t*)cacheImageData->imageName ,DAVINCI_IMAGE_LENGTH-1 );\
                                                            }\
                                                            ((CANVAS_PROFILING_NODE *)((*(cacheImageData->returnResult))->canvasProfilingPlaceHolder))->operation_type = OPERATION_CREATE_CACHED_CANVAS;\
                                                        }\
                                                    }
#define PROFILING_HITS_MISSES_DECLARATION           int hits_initial, misses_initial;
#define PROFILING_HITS_MISSES_INITIALIZATION        if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                        hits_initial = char_cache_hits;\
                                                        misses_initial = char_cache_misses;\
                                                    }

#define PROFILING_REFRESH_TASK_START_TIME_DECL      ULONG refTaskStartTime = 0;

#if defined (CDI_IMPLEMENTATION)

#define PROFILING_TIME_DECLARATION(start_time,end_time,diff_time)\
                                                    struct timeval start_time, end_time;\
                                                    int diff_time=0;\
                                                    start_time.tv_sec = start_time.tv_usec = 0;\
                                                    end_time.tv_sec = end_time.tv_usec = 0;

#define PROFILING_VARIABLE_DECLARATION(start_time,end_time)\
                                                    struct timeval start_time;\
                                                    struct timeval end_time;\
                                                    start_time.tv_sec = start_time.tv_usec = 0;\
                                                    end_time.tv_sec = end_time.tv_usec = 0;

#define PROFILING_GET_START_TIME(start_time)        if(f_enable_graphic_profiling == TRUE)\
                                                    gettimeofday(&start_time, NULL);
#define PROFILING_GET_CANVAS_START_TIME(start_time) gettimeofday(&start_time, NULL);
#define PROFILING_GET_CANVAS_TIME_DIFFERENCE(start_time,end_time,diff_time)\
                                                    gettimeofday(&end_time, NULL);\
                                                    diff_time = time_difference(&end_time, &start_time);\
                                                    (*returnResult)->time = diff_time;
#define PROFILING_GET_TIME_DIFFERENCE(start_time,end_time,diff_time)\
                                                    if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                        gettimeofday(&end_time, NULL);\
                                                        diff_time = time_difference(&end_time, &start_time);\
                                                    }
#define PROFILING_UPDATE_PREV_TIME                 if (prev_time.tv_sec == 0 && prev_time.tv_usec==0)\
                                                    {\
                                                        PROFILING_GET_START_TIME(prev_time);\
                                                    }
#else

#define PROFILING_TIME_DECLARATION(start_time,end_time,diff_time)\
                                                    ULONG start_time, end_time;\
                                                    int diff_time=0;\
                                                    start_time = end_time = 0;

#define PROFILING_VARIABLE_DECLARATION(start_time,end_time)\
                                                    ULONG start_time;\
                                                    ULONG end_time;\
                                                    start_time = end_time = 0;
#define PROFILING_GET_START_TIME(start_time)        if(f_enable_graphic_profiling == TRUE)\
                                                    APIGetTimeInMS(&start_time);
#define PROFILING_GET_CANVAS_START_TIME(start_time) APIGetTimeInMS(&start_time);
#define PROFILING_GET_CANVAS_TIME_DIFFERENCE(start_time,end_time,diff_time)\
                                                    APIGetTimeInMS(&end_time);\
                                                    diff_time = end_time - start_time;\
                                                    (*returnResult)->time = diff_time;
#define PROFILING_GET_TIME_DIFFERENCE(start_time,end_time,diff_time)\
                                                    if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                        APIGetTimeInMS(&end_time);\
                                                        diff_time = end_time - start_time;\
                                                    }
#define PROFILING_UPDATE_PREV_TIME                 if (prev_time == 0)\
                                                    {\
                                                        PROFILING_GET_START_TIME(prev_time);\
                                                    }
#endif

#define PROFILING_SUBTITLE_VARIABLE_DECL            ULONG diff_time;
#define PROFILING_GET_TICKS                         if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                        APIGetOSTime(&diff_time);\
                                                    }
#ifdef PROFILING_PRINT_SEQUENCE
#define PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(operation,diff_time)\
                                                    if(f_enable_graphic_profiling == TRUE)\
                                                        {\
                                                            UpdateGraphicsOperationsNode(operation,diff_time);\
                                                            if(THRESHOLD_TIME_GRAPHICS_OPERATIONS >= 0)\
                                                            DBG((CVR_API, MOD_PRF, "%35s - Time(ms): %3d", GetOperationType(operation),diff_time));\
                                                        }
#else
#define PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(operation,diff_time)\
                                                    if(f_enable_graphic_profiling == TRUE)\
                                                        {\
                                                            UpdateGraphicsOperationsNode(operation,diff_time);\
                                                        }
#endif
#define PROFILING_UPDATE_DECODE_NODE(operation,taskId,time,imageType,width,height,decodeMem,status)\
                                                    if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                        UpdateDecodeNode(operation,taskId,time,imageType,width,height,decodeMem,status);\
                                                    }
#define PROFILING_UPDATE_DECODE_NODE_INFO(operation,taskId,time,imageType,width,height,decodeMem,paletteInfo,status)\
                                                    if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                        UpdateDecodeNodeInfo(operation,taskId,time,imageType,width,height,decodeMem,paletteInfo,status);\
                                                    }
#define PROFILING_UPDATE_DRAWTEXT_NODE(operation)   if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                        UpdateDrawtextNode(operation, OSGetTaskID(), diff_time, diff_time_fe,\
                                                        canvas->textMode, getFontType(canvas->currentFont->nativeFont), canvas->currentFont->fontName,\
                                                        canvas->currentFont->fontFormatProperties.pointSize, (char_cache_hits - hits_initial), (char_cache_misses - misses_initial), rc);\
                                                    }
#define PROFILING_UPDATE_CANVAS_NODE(clear_rect_time_taken,operation_type)\
                                                    if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                        UpdateCanvasNode(*returnResult, clear_rect_time_taken, operation_type,OSGetTaskID(),rc);\
                                                    }
#define PROFILING_UPDATE_BLIT_NODE                  if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                        UpdateBlitNode(OSGetTaskID(), diff_time, ((DavinciCanvas*)source)->driver->type,\
                                                        ((DavinciCanvas*)canvas)->driver->type,((DavinciCanvas*)source)->driver->ansiName,((DavinciCanvas*)canvas)->driver->ansiName,\
                                                        blitMode, sx1, sy1, dx1, dy1, (sx2-sx1+1), (sy2-sy1+1), (dx2-dx1+1), (dy2-dy1+1),\
                                                        (sx2-sx1+1)*(sy2-sy1+1)*(((DavinciCanvas*)source)->driver->pfBytesPerPixel()),\
                                                        (dx2-dx1+1)*(dy2-dy1+1)*(((DavinciCanvas*)canvas)->driver->pfBytesPerPixel()), status);\
                                                    }

#define PROFILING_UPDATE_COMPACTION_NODE(sourceSize,overlap,num_blit,num_memcpy,diff_time,diff_time_blitExec)\
                                                    if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                        UpdateCompactionNode(OSGetTaskID(),sourceSize,overlap,num_blit,num_memcpy,diff_time,diff_time_blitExec);\
                                                    }

#define PROFILING_UPDATE_FILL_NODE(operation)       if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                        UpdateFillNode(OSGetTaskID(),diff_time,(DavinciCanvas*)canvas,width,height,status,operation);\
                                                    }
#define PROFILING_UPDATE_SUBTITLES_NODE(tag, operation_type, evt_rec_time_ticks, refreshTask_end_time_ticks, display_time_ticks, renderingTime)\
                                                    if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                        UpdateSubtitlesNode(tag, operation_type, evt_rec_time_ticks,\
                                                        refreshTask_end_time_ticks, display_time_ticks,\
                                                        renderingTime);\
                                                    }
#define PROFILING_UPDATE_REFRESH_TASK_NODE(dirtyrect_height,dirtyrect_width,no_of_operations,diff_time_composition,diff_time_axComputation,animagik_rendering_time,refTaskStartTime,refLockTime,blitLockTime,blitExecTime,diff_time_refWait,diff_time_inputResolutionChange,diff_time_outputResolutionChange)\
                                                    if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                        UpdateRefreshTaskNode(diff_time,iframe_decode,animagik_feature,subtitle_feature,dirtyrect_height,dirtyrect_width,numOfOps,diff_time_composition,diff_time_axComputation,animagik_rendering_time,refTaskStartTime,refLockTime,blitLockTime,blitExecTime,diff_time_refWait,diff_time_inputResolutionChange,diff_time_outputResolutionChange,OPERATION_REFRESH_TASK);\
                                                    }
#define PROFILING_REFRESH_TASK_ANIMAGIK             if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                        animagik_feature = TRUE;\
                                                    }
#define PROFILING_REFRESH_TASK_SUBTITLE             if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                        subtitle_feature = TRUE;\
                                                    }

#define PROFILING_REFRESH_TASK_IFRAME               if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                        iframe_decode = TRUE;\
                                                    }
#define PROFILING_REFRESH_TASK_VARIABLE_DECL        BOOLEAN iframe_decode = FALSE;\
                                                    BOOLEAN animagik_feature = FALSE;
#define PROFILING_REFRESH_TASK_SUBTITLE_VARIABLE_DECL subtitle_feature = FALSE;
#define PROFILING_REFRESH_TASK_ANIMAGIK_TIME_TAKEN  if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                        animagik_rendering_time = diff_time_axRendering;\
                                                    }
#define PROFILING_REFRESH_TASK_START_TIME           if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                        refTaskStartTime = OSTimeGet();\
                                                    }
#define PROFILING_EXTERN_BLITLOCK_TIME_VARIABLE     extern int32_t blitLockTime;
#define PROFILING_UPDATE_BLITLOCK_TIME              if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                        blitLockTime = diff_time_blitLock;\
                                                    }
#define PROFILING_REFRESH_TASK_GET_DIRTYRECT_HEIGHT_WIDTH\
                                                    if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                        dirtyrect_height = compositorData.currentDirtyRect.height;\
                                                        dirtyrect_width = compositorData.currentDirtyRect.width;\
                                                    }
#define PROFILING_REFRESH_TASK_BLIT_EXEC_TIME_AND_NUM_OF_OPS\
                                                    if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                       numOfOps = compositorData.num_of_ops;\
                                                       blitExecTime = diff_time_blitExec;\
                                                    }
#ifdef GRAPHICS_SYNC_REFRESH_BLIT_MODEL
#define PROFILING_UPDATE_COMPOSITION_TIME			diff_time_composition -= diff_time_refWait;
#else
#define PROFILING_UPDATE_COMPOSITION_TIME
#endif

#define PROFILING_UPDATE_REF_WAIT_TIME(time)              diff_time_refWait+=time;


#define PROFILING_ADD_REFRESH_TASK_BLIT_EXEC_TIME_AND_NUM_OF_OPS\
													if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                       blitExecTime += diff_time_blitExec;\
                                                       numOfOps 	+= compositorData.num_of_ops;\
                                                    }
#define PROFILING_REFRESH_TASK_GLOBAL_VARIABLE_DECL\
                                                    int32_t dirtyrect_height = 0, dirtyrect_width = 0;\
                                                    int32_t animagik_rendering_time, blitExecTime, blitLockTime;\
                                                    uint32_t numOfOps = 0;\
                                                    BOOLEAN subtitle_feature = FALSE;\
                                                    int diff_time_refWait=0;\
                                                    int diff_time_refDelay=0;
#define PROFILING_REFRESH_TASK_RESET_ANIMAGIK_AND_IFRAME_FLAG\
                                                    if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                        iframe_decode = FALSE;\
                                                        animagik_feature = FALSE;\
                                                    }
#define PROFILING_GET_CMM_GRAPHICS_INTERNAL_MEMORY_DETAILS\
                                                    void Get_CMMGraphicsInternalMemoryDetails(int32_t *noOfContigMemorySurfaces,uint32_t *sizePerSurface, uint32_t *totalSurfaceMemory)\
                                                    {\
                                                        *noOfContigMemorySurfaces = NUMBER_OF_CONTIG_MEMORY_SURFACES;\
                                                        *sizePerSurface = SINGLE_SCREENBUFFER_SIZE;\
                                                        *totalSurfaceMemory = CONTIG_MEM_SIZE;\
                                                    }

#define PROFILING_SET_TOTAL_CONTIG_MEM_SIZE(totalContigMemorySize)\
                                                    totalContigMemUsage = totalContigMemorySize;

#define PROFILING_GET_CANVAS_POINTER                dynamic_canvas_list_head = canvas_list;
#define PROFILING_DELETE_CANVAS                     if(f_enable_graphic_profiling == TRUE)\
                                                    {\
                                                    deleteCanvasProfiling((*canvas));\
                                                    }


#define PROFILING_INITIALISE_CANVAS_PLACEHOLDER     canvas->canvasProfilingPlaceHolder= NULL;

#define PROFILING_CREATE_PLANE(planeParams)         plane_total_memory+= (planeParams->size.width * planeParams->size.height * 4);

#define PROFILING_DESTROY_PLANE(plane)              plane_total_memory-=(plane->data.surfacePlane.surface.pixWidth * plane->data.surfacePlane.surface.pixHeight * 4);

typedef enum tag_operation_type
{
    OPERATION_DRAW_IMAGE = 0,
    OPERATION_CREATE_CANVAS_FROM_IMAGE_DATA,
    OPERATION_IFRAME_DECODING,
    OPERATION_BLIT,
    OPERATION_DRAWTEXT,
    OPERATION_DRAWTEXT_FITWIDTH,
    OPERATION_DRAW_RECT,
    OPERATION_FILL_RECT,
    OPERATION_CLEAR_RECT,
    OPERATION_CREATE_CANVAS,
    OPERATION_CREATE_CACHED_CANVAS,
    OPERATION_GET_CACHED_CANVAS,
    OPERATION_DescribePersonality,
    OPERATION_ConnectApplication,
    OPERATION_DisconnectApplication,
    OPERATION_ControlFeatures,
    OPERATION_RegisterFont,
    OPERATION_UnregisterFont,
    OPERATION_GetExclusiveMode,
    OPERATION_ReleaseExclusiveMode,
    OPERATION_ScreenFlip,
    OPERATION_CheckExclusiveMode,
    OPERATION_ResetPalette,
    OPERATION_SetPaletteRange,
    OPERATION_RemapCanvas,
    OPERATION_DestroyCanvas,
    OPERATION_CloneCanvas,
    OPERATION_Sync,
    OPERATION_GetCanvasDriverName ,
    OPERATION_CreateCanvasFromImageDataEx,
    OPERATION_PurgeCanavsCache,
    OPERATION_GetImageSize,
    OPERATION_AsyncImageDecodeOnCanvas,
    OPERATION_AsyncImageDecodeCancel,
    OPERATION_AsyncImageGetMaxRequest,
    OPERATION_CreateFont,
    OPERATION_DestroyFont,
    OPERATION_ModifyFontStyle,
    OPERATION_FillFontMetrics,
    OPERATION_EnableTextAliasing,
    OPERATION_SetTextAliasingMode,
    OPERATION_SetTextMode,
    OPERATION_GetTextMode,
    OPERATION_SetLineWidth,
    OPERATION_GetLineWidth,
    OPERATION_SetGraphicColorARGB,
    OPERATION_GetGraphicColorARGB,
    OPERATION_SetBrushColorARGB,
    OPERATION_GetBrushColorARGB,
    OPERATION_SetTextColorARGB,
    OPERATION_GetTextColorARGB,
    OPERATION_SetTextBackColorARGB,
    OPERATION_GetTextBackColorARGB,
    OPERATION_SetTextShadowColorARGB,
    OPERATION_GetTextShadowColorARGB,
    OPERATION_SetXORMode,
    OPERATION_UnsetXORMode,
    OPERATION_GetOSDFormat,
    OPERATION_OnscreenLock,
    OPERATION_OnscreenUnlock,
    OPERATION_SkipOSDRefresh,
    OPERATION_DynamicMemConfig ,
    OPERATION_SetFont,
    OPERATION_SetFontEx,
    OPERATION_mapScripts,
    OPERATION_getMaxNumberOfScalableFonts,
    OPERATION_getScriptId,
    OPERATION_GetFont,
    OPERATION_GetFontCharacterEncoding,
    OPERATION_GetFontEngineType,
    OPERATION_TranslateCanvasOrigin,
    OPERATION_SetClip,
    OPERATION_GetClip,
    OPERATION_IntersectClipArea,
    OPERATION_ResetClipArea,
    OPERATION_GetRealCanvasDimensions,
    OPERATION_DrawLine,
    OPERATION_DrawPolyLine,
    OPERATION_DrawArc,
    OPERATION_FillArc,
    OPERATION_DrawPolygon,
    OPERATION_AdjustBrightness,
    OPERATION_ShadeRect,
    OPERATION_ReadRow,
    OPERATION_DrawRow,
    OPERATION_ReadBlock,
    OPERATION_DrawBlock,
    OPERATION_FontStringWidth,
    OPERATION_FontCharWidth,
    OPERATION_FontStringDimension,
    OPERATION_BlitPaletteImageData2D,
    OPERATION_ScaleAndBlitBuffer,
    OPERATION_ConvertTrueColortoSystemColor,
    OPERATION_PixelVisible,
    OPERATION_SetColorTestAllowance,
    OPERATION_GetColorTestAllowance,
    OPERATION_GetPixel,
    OPERATION_TestPixel,
    OPERATION_GetCanvasBytesPerPixel,
    OPERATION_CreateLayer,
    OPERATION_CreateMultiPartLayer,
    OPERATION_DestroyLayer,
    OPERATION_GetLayerTotalFrames,
    OPERATION_SetLayerAnimationSequence,
    OPERATION_GetLayerAnimationSequenceLength,
    OPERATION_GetLayerAnimationSequenceIndex,
    OPERATION_SetLayerAnimationSequenceIndex,
    OPERATION_LayerAnimationNext,
    OPERATION_LayerAnimationPrevious,
    OPERATION_SetLayerReferencePoint,
    OPERATION_GetLayerReferencePoint,
    OPERATION_SetLayerPosition,
    OPERATION_GetLayerPosition,
    OPERATION_SetLayerPositionByReference,
    OPERATION_GetLayerPositionByReference,
    OPERATION_RenderLayer,
    OPERATION_GetLayerLastRenderRect,
    OPERATION_SetLayerTransform,
    OPERATION_GetLayerFrameSize,
    OPERATION_GetLayerVisibleFlag,
    OPERATION_SetLayerVisibleFlag,
    OPERATION_CreateTiledLayer,
    OPERATION_DestroyTiledLayer,
    OPERATION_SetTiledLayerPosition,
    OPERATION_GetTiledLayerPosition,
    OPERATION_RenderTiledLayer,
    OPERATION_GetTiledLayerWorldSize,
    OPERATION_GetTiledLayerVisibleFlag,
    OPERATION_SetTiledLayerVisibleFlag,
    OPERATION_GetNextEvent,
    OPERATION_PushStoredKeyPressEvent,
    OPERATION_SendStoredKeyPressEvents,
    OPERATION_SetKeyRepeatPeriod,
    OPERATION_SendEvent,
    OPERATION_SetEventHandler,
    OPERATION_SendKeyEvent,
    OPERATION_CreateWindow,
    OPERATION_DestroyWindow,
    OPERATION_DestroyAllWindowsForClient,
    OPERATION_ShowWindow,
    OPERATION_HideWindow,
    OPERATION_MoveWindow,
    OPERATION_GetWindowPos,
    OPERATION_Repaint,
    OPERATION_GetActiveWindow,
    OPERATION_ActivateWindow,
    OPERATION_BeginPaint,
    OPERATION_EndPaint,
    OPERATION_NextWindow,
    OPERATION_GetInputResolution,
    OPERATION_GetCurrentOSDWidth,
    OPERATION_GetCurrentOSDHeight,
    OPERATION_WindowNavigate,
    OPERATION_EnableOSD,
    OPERATION_UnLockOSD,
    OPERATION_LockOSD,
    OPERATION_EnableStillPlane,
    OPERATION_GetStillPlaneEnableStatus,
    OPERATION_SetStillMixWeight,
    OPERATION_GetStillMixWeight,
    OPERATION_SetStillInputWindow,
    OPERATION_GetStillInputWindow,
    OPERATION_SetStillOutputWindow,
    OPERATION_GetStillOutputWindow,
    OPERATION_GetStillPlaneDimensions,
    OPERATION_SetInputResolution,
    OPERATION_SetOutputResolution,
    OPERATION_osd_update,
    OPERATION_EnableOSDOutput,
    OPERATION_IsOSDOutputEnabled ,
    OPERATION_errorstr,
    OPERATION_GetGlobalPaletteIndexForColor,
    OPERATION_ARGB2AYUV,
    OPERATION_AYUV2ARGB,
    OPERATION_GetSurfaceMemory,
    OPERATION_ReleaseSurfaceMemory,
    OPERATION_UpdateSurface,
    OPERATION_SetPixelFormat,
    OPERATION_CreateFontEx,
    OPERATION_CopyPixels,
    OPERATION_GetFreeMemory,
    OPERATION_GetTotalMemory,
    OPERATION_GetUnfragMemory,
    OPERATION_GetImageInfo,
    OPERATION_NotifyOutputVideoWindowParams,
    OPERATION_NotifyVideoPlaneStatus,
    OPERATION_CreateAnimation,
    OPERATION_SetAnimationCfg,
    OPERATION_StartAnimation,
    OPERATION_PauseAnimation,
    OPERATION_ResumeAnimation,
    OPERATION_StopAnimation,
    OPERATION_DestroyAnimation,
    OPERATION_DestroyAllAnimations,
    OPERATION_HideAnimation,
    OPERATION_SetAnimationCallback,
    OPERATION_SetAnimationZIndex,
    OPERATION_AnimationBringToFront,
    OPERATION_AnimationSendToBack,
    OPERATION_SetAnimationBoundary,
    OPERATION_GetZIndex,
    OPERATION_GroupCreate,
    OPERATION_GroupAdd,
    OPERATION_GroupGetCount,
    OPERATION_GroupRemoveAll,
    OPERATION_GroupRemoveAnimation,
    OPERATION_GroupSetZIndex,
    OPERATION_GroupSendToBack,
    OPERATION_GroupBringToFront,
    OPERATION_GroupStart,
    OPERATION_GroupPause,
    OPERATION_GroupResume,
    OPERATION_GroupStop,
    OPERATION_GroupDestroy,
    OPERATION_GroupDispose,
    OPERATION_GroupHide,
    OPERATION_CreatePlane,
    OPERATION_DestroyPlane,
    OPERATION_SetVisibility,
    OPERATION_SetGlobalAlpha,
    OPERATION_SetPosition,
    OPERATION_BringToFront,
    OPERATION_SendToBack,
    OPERATION_SetPlaneColor,
    OPERATION_SetZOrder,
    OPERATION_GetPlaneParameters,
    OPERATION_BeginBatchBlit ,
    OPERATION_EndBatchBlit,
    OPERATION_GetCurrentAnimationBounds,
    OPERATION_SetTextAttributes,
    OPERATION_SUBTITLES,
    OPERATION_GuiCreateGraphicObjectEx,
    OPERATION_GuiDrawGraphicObjectRow,
    OPERATION_GuiDrawGraphicObjectImage,
    OPERATION_GuiDrawTextTrueColor,
    OPERATION_RefreshTaskSubtitles,
    OPERATION_GuiDisplayGraphicObject,
    OPERATION_REFRESH_TASK,
    OPERATION_CMM_LOCK,
    OPERATION_GetTextAttributes,
    OPERATION_GetPlaneIDFromSurfacePlaneName,
    OPERATION_DecodeImageOnClientBuffer,
    OPERATION_BlitterHW_BatchMemmove,
    OPERATION_SetSDOutputArea,
    OPERATION_SetHDSafeArea,
    OPERATION_CreateCanvasImageWithSystemPalette,
    OPERATION_CreateCachedCanvasImageWithSystemPalette,
    OPERATION_SetFingerprintSafeArea,
    OPERATION_GetFontID,
    OPERATION_SetUnicodeRange,
    OPERATION_MultiFontStringDimension,
    OPERATION_SetPlaneParams,
    OPERATION_HDOSDFlip,
    NO_OF_GRAPHICS_OPERATIONS
}DAVINCI_OPERATION_TYPE;

typedef struct _GRAPHICS_OPERATIONS_PROFILING_NODE{
    USHORT time, calls;
}GRAPHICS_OPERATIONS_PROFILING_NODE;

typedef struct _GRAPHIC_PROFILING_NODE{
    USHORT time,status,taskId;
}GRAPHIC_PROFILING_NODE;


typedef struct _REFRESH_TASK_PROFILING_NODE{
    struct _REFRESH_TASK_PROFILING_NODE *next;
    int32_t time_taken, time_taken_composition, time_taken_axComputation, time_taken_axRendering;
    int32_t time_taken_refLock, time_taken_blitLock, time_taken_blitExec, time_taken_refWait;
    int32_t time_taken_inputResolutionChange,time_taken_outputResolutionChange;
    ULONG time_taken_refTaskStart;
    int32_t dirtyrect_height, dirtyrect_width;
    uint32_t num_of_ops;
    BOOLEAN iframe_decode, animagik_feature, subtitle_feature;
}REFRESH_TASK_PROFILING_NODE;

typedef struct _COMPACTION_PROFILING_NODE{
    struct _COMPACTION_PROFILING_NODE *next;
    USHORT taskId;
    size_t source_size;
    BOOLEAN overlap;
    int32_t num_blit,num_memmove;
    int32_t time_taken,time_taken_blitExec;
}COMPACTION_PROFILING_NODE;

typedef struct _BLIT_PROFILING_NODE{
    struct _BLIT_PROFILING_NODE *next;
    uint32_t blitMode;
    uint8_t scaledConfig;
    int32_t source,dest;
	uint8_t source_name[20],dest_name[20];
    int32_t swidth, sheight, dwidth, dheight;
    ULONG memSrc,memDest;
    GRAPHIC_PROFILING_NODE graphic_profiling;
}BLIT_PROFILING_NODE;

typedef struct _FILL_PROFILING_NODE{
    struct _FILL_PROFILING_NODE *next;
    int32_t dest;
    int32_t width, height;
    ULONG memDest;
    DAVINCI_OPERATION_TYPE operation;
    GRAPHIC_PROFILING_NODE graphic_profiling;
}FILL_PROFILING_NODE;

typedef struct _DECODE_PROFILING_NODE{
    struct _DECODE_PROFILING_NODE *next;
    USHORT imageType;
    int32_t width, height;
    ULONG decodeMem;
    uint32_t paletteInfo;
    DAVINCI_OPERATION_TYPE operation;
    GRAPHIC_PROFILING_NODE graphic_profiling;
}DECODE_PROFILING_NODE;

typedef struct _SUBTITLES_PROFILING_NODE{
    struct _SUBTITLES_PROFILING_NODE *next;
    struct _SUBTITLES_PROFILING_NODE *prev;
    TAG go_tag;
    ULONG evt_rec_time_ticks, refreshTask_end_time_ticks, display_time_ticks;
    USHORT renderingTime, refreshTask_initial_update;
}SUBTITLES_PROFILING_NODE;

typedef struct _DRAWTEXT_PROFILING_NODE{
    struct _DRAWTEXT_PROFILING_NODE *next;
    uint32_t pointSize, textMode, fontType;
    USHORT timeFontEng;
    uint8_t fontName[13];
    int char_cache_hits, char_cache_misses;
    DAVINCI_OPERATION_TYPE operation;
    GRAPHIC_PROFILING_NODE graphic_profiling;
}DRAWTEXT_PROFILING_NODE;

typedef struct tagGraphicsprofiling
{
    struct tagGraphicsprofiling *previous;
    struct tagGraphicsprofiling *next;

    int clear_rect_time_taken;
    int time_taken;
    uint32_t *canvas_address;
    uint32_t cacheId;
    uint32_t cachePriority;
    int32_t height;
    int32_t width;
    BOOLEAN in_use;
    BOOLEAN mark_peak;
	uint8_t imageName[DAVINCI_IMAGE_LENGTH];
    DAVINCI_OPERATION_TYPE operation_type;
    GRAPHIC_PROFILING_NODE graphicProfilingNode;
}CANVAS_PROFILING_NODE;

extern BLIT_PROFILING_NODE *blit_profiling_head;
extern FILL_PROFILING_NODE  *fill_profiling_head;
extern DECODE_PROFILING_NODE *decode_profiling_head;
extern DRAWTEXT_PROFILING_NODE *drawtext_profiling_head;
extern CANVAS_PROFILING_NODE *canvas_profiling_list;
extern CANVAS_PROFILING_NODE *canvas_profiling_last;
extern REFRESH_TASK_PROFILING_NODE *refresh_task_profiling_head;


void EnableGraphicProfiling(void);

void DisableGraphicProfiling(void);

void InitializeGraphicsOperationsNode(void);

void PrintGraphicProfilingData(void); /* Dumps the data of Graphic calls profiling */

void PrintGraphicsOperationsProfilingData(void);

void PrintBlitProfilingData(void);

void PrintFillProfilingData(void);

void PrintDecodeProfilingData(void);

void PrintDrawtextProfilingData(void);

void PrintSubtitlesProfilingData(void);

void PrintCanvasProfilingData(void);

void PrintRefreshTaskProfilingData(void);

void PrintCompactionProfilingData(void);

void printCompileTimeConfigData(void);

void ClearGraphicProfilingData(void);/* To Free the memory assigned to each operation */

void ClearGraphicsOperationsProfilingData(void);

void ClearFillProfilingData(void);

void ClearBlitProfilingData(void);

void ClearDecodeProfilingData(void);

void ClearDrawtextProfilingData(void);

void ClearSubtitlesProfilingData(void);

void ClearCanvasProfilingData(void);

void ClearRefreshTaskProfilingData(void);

void ClearCompactionProfilingData(void);

char* CanvasTypeToString(int32_t input);

char* GetOperationType(DAVINCI_OPERATION_TYPE operation);

char* GetTextMode(uint32_t textMode);

char* GetFontEngine(uint32_t fontType);

char* DecoderImageType(USHORT imageType);

void* ProfilingMyalloc(uint32_t size, USHORT l_index, DAVINCI_OPERATION_TYPE operation);

uint32_t GetBlitterThreshold(uint32_t blitMode);

void UpdateRefreshTaskNode(int32_t time_taken, BOOLEAN iframe_decode, BOOLEAN animagik_feature, BOOLEAN subtitle_feature, int32_t dirtyrect_height, int32_t dirtyrect_width, uint32_t numOfOps, int32_t diff_time_composition, int32_t diff_time_axComputation, int32_t animagik_rendering_time, ULONG refTaskStartTime, int32_t refLockTime, int32_t blitLockTime, int32_t blitExecTime, int32_t diff_time_refWait, int32_t diff_time_inputResolutionChange, int32_t diff_time_outputResolutionChange, DAVINCI_OPERATION_TYPE operation);

void UpdateCompactionNode(USHORT taskId,size_t sourceSize,BOOLEAN overlap,int32_t num_blit,int32_t num_memmove,int32_t time_taken,int32_t time_taken_blitExec);

void UpdateFillNode(UBYTE taskId, USHORT l_time, DavinciCanvas *canvas, int32_t width, int32_t height, int32_t status, DAVINCI_OPERATION_TYPE operation);

void UpdateDecodeNode(DAVINCI_OPERATION_TYPE operation, UBYTE taskID, USHORT l_time, USHORT imageType, int32_t width, int32_t height, ULONG decodeMem, USHORT status);

void UpdateDecodeNodeInfo(DAVINCI_OPERATION_TYPE operation, UBYTE taskID, USHORT l_time, USHORT imageType, int32_t width, int32_t height, ULONG decodeMem, UBYTE paletteInfo, USHORT status);

void UpdateDrawtextNode(DAVINCI_OPERATION_TYPE operation, UBYTE taskId, USHORT l_time, USHORT time_fe, uint32_t textMode, uint32_t fontEngine, uint16_t *fontName, uint32_t pointSize, int cache_hits, int cache_misses, USHORT status);

void UpdateBlitNode(UBYTE taskId, USHORT l_time, int32_t source, int32_t dest, const uint8_t *source_name, const uint8_t *dest_name, uint32_t blitmode, int32_t sx1, int32_t sy1, int32_t dx1, int32_t dy1, int32_t swidth, int32_t sheight, int32_t dwidth, int32_t dheight, ULONG memsrc, ULONG memdest, USHORT status);

void UpdateCanvasNode(DavinciCanvas *returnResult, int clear_rect_time_taken, DAVINCI_OPERATION_TYPE operation_type, UBYTE taskId, int32_t status);

void UpdateSubtitlesNode(TAG tag, DAVINCI_OPERATION_TYPE operation_type, ULONG evt_rec_time_ticks, ULONG refreshTask_end_time_ticks, ULONG display_time_ticks, USHORT renderingTime);

void updateProfilingCanvasList(DavinciCanvas *canvas, int clear_rect_time_taken, DAVINCI_OPERATION_TYPE operation_type, UBYTE taskId, int32_t status);

void UpdateGraphicsOperationsNode(DAVINCI_OPERATION_TYPE operation, int diff_time);

int time_difference(struct timeval *now, struct timeval *thn);

void deleteCanvasProfiling(DavinciCanvas *canvas);

void setMemoryPeakBit_CanvasList(void);

void StartCanvas_Profiling(void);

extern uint32_t init_getDavinciIFrameCachePartitionSize(void);

extern void Get_CMMGraphicsInternalMemoryDetails(int32_t *noOfContigMemorySurfaces,uint32_t *sizePerSurface, uint32_t *totalSurfaceMemory);

#else

#define PROFILING_COUNT_INCREMENT(count)

#define PROFILING_CACHE_HIT_COUNT(cache_hit_count)

#define PROFILING_CACHED_CANVAS_FUNCTION_CALL_COUNT(cached_canvas_count)

#define PROFILING_FILL_UP_CACHE_DETAILS

#define PROFILING_HITS_MISSES_DECLARATION

#define PROFILING_HITS_MISSES_INITIALIZATION

#define PROFILING_REFRESH_TASK_START_TIME_DECL

#define PROFILING_TIME_DECLARATION(start_time,end_time,diff_time)

#define PROFILING_VARIABLE_DECLARATION(start_time,end_time)

#define PROFILING_GET_START_TIME(start_time)

#define PROFILING_GET_CANVAS_START_TIME(start_time)

#define PROFILING_GET_CANVAS_TIME_DIFFERENCE(start_time,end_time,diff_time)

#define PROFILING_GET_TIME_DIFFERENCE(start_time,end_time,diff_time)

#define PROFILING_UPDATE_DECODE_NODE(operation,taskId,time,imageType,width,height,decodeMem,status)

#define PROFILING_UPDATE_DECODE_NODE_INFO(operation,taskId,time,imageType,width,height,decodeMem,paletteInfo,status)

#define PROFILING_UPDATE_DRAWTEXT_NODE(operation)

#define PROFILING_UPDATE_CANVAS_NODE(clear_rect_time_taken,operation_type)

#define PROFILING_UPDATE_BLIT_NODE

#define PROFILING_UPDATE_COMPACTION_NODE(sourceSize,overlap,num_blit,num_memcpy,diff_time,diff_time_blitExec)

#define PROFILING_UPDATE_FILL_NODE(operation)

#define PROFILING_GET_CMM_GRAPHICS_INTERNAL_MEMORY_DETAILS

#define PROFILING_SET_TOTAL_CONTIG_MEM_SIZE(totalContigMemorySize)

#define PROFILING_GET_CANVAS_POINTER

#define PROFILING_DELETE_CANVAS

#define PROFILING_INITIALISE_CANVAS_PLACEHOLDER

#define PROFILING_UPDATE_REFRESH_TASK_NODE(dirtyrect_height,dirtyrect_width,no_of_operations,diff_time_composition,diff_time_axComputation,animagik_rendering_time,refTaskStartTime,refLockTime,blitLockTime,blitExecTime,diff_time_refWait,diff_time_inputResolutionChange, diff_time_outputResolutionChange)

#define PROFILING_REFRESH_TASK_ANIMAGIK

#define PROFILING_REFRESH_TASK_SUBTITLE

#define PROFILING_REFRESH_TASK_IFRAME

#define PROFILING_REFRESH_TASK_VARIABLE_DECL

#define PROFILING_REFRESH_TASK_SUBTITLE_VARIABLE_DECL

#define PROFILING_REFRESH_TASK_ANIMAGIK_TIME_TAKEN

#define PROFILING_REFRESH_TASK_START_TIME

#define PROFILING_EXTERN_BLITLOCK_TIME_VARIABLE

#define PROFILING_UPDATE_BLITLOCK_TIME

#define PROFILING_REFRESH_TASK_GET_DIRTYRECT_HEIGHT_WIDTH

#define PROFILING_REFRESH_TASK_BLIT_EXEC_TIME_AND_NUM_OF_OPS

#define PROFILING_UPDATE_COMPOSITION_TIME

#define PROFILING_ADD_REFRESH_TASK_BLIT_EXEC_TIME_AND_NUM_OF_OPS

#define PROFILING_REFRESH_TASK_GLOBAL_VARIABLE_DECL

#define PROFILING_REFRESH_TASK_RESET_ANIMAGIK_AND_IFRAME_FLAG

#define PROFILING_UPDATE_SUBTITLES_NODE(tag, operation_type, evt_rec_time_ticks, refreshTask_end_time_ticks, display_time_ticks, renderingTime)

#define PROFILING_SUBTITLE_VARIABLE_DECL

#define PROFILING_GET_TICKS

#define PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(x,y)

#define PROFILING_UPDATE_PREV_TIME

#define PROFILING_CREATE_PLANE(planeParams)

#define PROFILING_DESTROY_PLANE(plane)

#define PROFILING_UPDATE_REF_WAIT_TIME(time)

#endif /* ENABLE_GRAPHICS_PROFILING */

#endif /* DAVINCI_PROFILING_H_INCLUDED */

