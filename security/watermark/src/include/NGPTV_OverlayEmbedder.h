/*******************************************************************************************
 *
 * Copyright (c) 2009-2018 NexGuard Labs B.V.
 *                         NexGuard Labs France S.A.S.
 *                         Nagravision S.A.
 *                         All rights reserved.
 *
 * Unauthorized copying of this file, via any medium is strictly prohibited.
 * This file is covered by a proprietary license. For more details, see LICENSE file you
 * should have received.
 *
 * @Classification Strictly Confidential
 *
 *******************************************************************************************/

#ifndef NEXGUARD_EMB_CLIB_H
#define NEXGUARD_EMB_CLIB_H

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

#define MAX_SURFACE_NUMBER 8

typedef void * NGPTVOverlay_Inst;

typedef enum _NGPTVOverlay_SurfaceFormat
{
  NGPTVOverlay_Surface_CLUT8 = 1
} NGPTVOverlay_SurfaceFormat;

typedef struct _NGPTVOverlay_Params
{
  NGPTVOverlay_SurfaceFormat format;
  unsigned int width;
  unsigned int height;
  unsigned int stride;    /* Distance in bytes between vertically aligned neighboring Y samples */
} NGPTVOverlay_Params;

typedef struct _NGPTVOverlay_StbId
{
  unsigned short int msb12;   /* 12-bit (MSB portion of the StbId) */
  unsigned int       lsb32;   /* 32-bit (LSB portion of the StbId) */
} NGPTVOverlay_StbId;


typedef enum _NGPTVOverlay_LogLevel
{
  NGPTVOverlay_LOG_ERROR = 1,
  NGPTVOverlay_LOG_INFO = 2,
  NGPTVOverlay_LOG_DEBUG = 3,
  NGPTVOverlay_LOG_TRACE = 4
} NGPTVOverlay_LogLevel;

typedef void (*NGPTVOverlay_LogFunction) ( NGPTVOverlay_Inst inst, NGPTVOverlay_LogLevel level, const char* pText, void *pUserData );
typedef void* (*NGPTVOverlay_AllocatorFunction) ( unsigned int size );
typedef void (*NGPTVOverlay_DeallocatorFunction) ( void* ptr );

typedef enum
{
  NGPTVOverlay_Err_NONE = 0,
  NGPTVOverlay_Err_NULLPOINTER,
  NGPTVOverlay_Err_INVALID_PARAMETER,
  NGPTVOverlay_Err_CALLED_TWICE,
  NGPTVOverlay_Err_STBID_NOT_SET,
  NGPTVOverlay_Err_TIMECODE_NOT_SET,
  NGPTVOverlay_Err_SURFACEPARAM_NOT_SET,
  NGPTVOverlay_Err_OPERATION_FAILED
} NGPTVOverlay_Err;

/** Registers log functions
  */
NGPTVOverlay_Err NGPTVOverlay_LogRegistration( NGPTVOverlay_Inst inst, NGPTVOverlay_LogFunction logFunction, void* userData );

/** Creates the embedder
  *  @note By default, the watermark and the stub are disable
  *
  *  @param[in] pInst   NGPTVOverlay_Inst Instance pointer
  *
  *  @return NGPTVOverlay_Err_NONE if no error
  */
NGPTVOverlay_Err NGPTVOverlay_Create( NGPTVOverlay_Inst *pInst, NGPTVOverlay_AllocatorFunction allocatorFunction, NGPTVOverlay_DeallocatorFunction deallocatorFunction );

/** Destroys the embedder
  *
  *  @param[in] pInst   NGPTVOverlay_Inst Instance pointer
  *
  *  @return NGPTVOverlay_Err_NONE if no error
  */
NGPTVOverlay_Err NGPTVOverlay_Destroy( NGPTVOverlay_Inst *pInst );

/** Set watermark setting (optional)
  *  If not set, EmbedderOverlay uses default watermark setting
  *
  *  @param[in] inst       NGPTVOverlay_Inst instance
  *  @param[in] settings   21-bytes of watermark setting
  *
  *  @return NGPTVOverlay_Err_NONE if no error
  */
NGPTVOverlay_Err NGPTVOverlay_SetSetting( NGPTVOverlay_Inst inst, const unsigned char* setting );

  /** Sets the surface parameters
  *
  *  @param[in] inst      NGPTVOverlay_Inst instance
  *  @param[in] pParams   pointer on an initialized NGPTVOverlay_Params structure
  */
NGPTVOverlay_Err NGPTVOverlay_SetSurfaceParams ( NGPTVOverlay_Inst inst, const NGPTVOverlay_Params* pParams );

/** Updates the embedder with a new identifier
  *
  *  @param[in] inst       NGPTVOverlay_Inst instance
  *  @param[in] stbId      Identifier to be insterted in the payload
  *
  *  @return NGPTVOverlay_Err_NONE if no error
  */
NGPTVOverlay_Err NGPTVOverlay_UpdateStbId( NGPTVOverlay_Inst inst, const NGPTVOverlay_StbId* stbId );

/** Updates the timecode, call this function every 30 minutes
  *
  *  @param[in] inst       NGPTVOverlay_Inst instance
  *  @param[in] timecode   POSIX timecode in UTC representing the number of seconds since the Epoch
  *
  *  @return NGPTVOverlay_Err_NONE if no error
  */
NGPTVOverlay_Err NGPTVOverlay_UpdateTimeCode( NGPTVOverlay_Inst inst, const unsigned int timecode );

/** Turns Embedding on/off
  *  Default is disabled (No watermark at all)
  *
  *  @param[in] inst       NGPTVOverlay_Inst instance
  *  @param[in] isEnabled  TRUE to enable watermark
  *
  *  @return NGPTVOverlay_Err_NONE if no error
  */
NGPTVOverlay_Err NGPTVOverlay_SetActive( NGPTVOverlay_Inst inst, const int isEnabled );

/** Flush cached surfaces (optional)
  *
  *  @param[in] inst       NGPTVOverlay_Inst instance
  *
  *  @return NGPTVOverlay_Err_NONE if no error
  */
NGPTVOverlay_Err NGPTVOverlay_FlushSurfaceCache ( NGPTVOverlay_Inst inst );

/** Enable or Disable the stub watermark or the barcode
  *  Default is disabled (-> Real watermark or barcode is applied when enabled)
  *
  *  @param[in] inst       NGPTVOverlay_Inst instance
  *  @param[in] stubType   0 : no stub, 1 : enable stub watermark, 2 : enable barcode
  *
  *  @return NGPTVOverlay_Err_NONE if no error
  */
NGPTVOverlay_Err NGPTVOverlay_SetStubEmbedding( NGPTVOverlay_Inst inst, const int stubType );

/** Update internal state. Must be called at regular pace. Check documentation
  *
  *  @param[in] inst            NGPTVOverlay_Inst instance
  *
  *  @return NGPTVOverlay_Err_NONE if no error
  */
NGPTVOverlay_Err NGPTVOverlay_UpdateSignal( NGPTVOverlay_Inst inst );

/** Applies watermark to an overlay surface - DEPRECATED - kept for backward compatibility
  *
  *  @param[in]  inst             NGPTVOverlay_Inst instance
  *  @param[out] pSurfaceBuffer   Pointer to the surface buffer
  *  @param[out] pPalette         Pointer to the palette buffer
  *
  *  @return NGPTVOverlay_Err_NONE if no error
  */
NGPTVOverlay_Err NGPTVOverlay_ProcessSurface( NGPTVOverlay_Inst inst, unsigned char * const pSurfaceBuffer, unsigned int  * const pPalette );

/** Applies watermark to an overlay surface
  *
  *  @param[in]  inst             NGPTVOverlay_Inst instance
  *  @param[out] pSurfaceBuffer   Pointer to the surface buffer
  *  @param[out] pPalette         Pointer to the palette buffer
  *  @param[out] isSurfaceUpdated 0: surface has not been updated, 1: surface has been updated
  *
  *  @return NGPTVOverlay_Err_NONE if no error
  */
NGPTVOverlay_Err NGPTVOverlay_ProcessSurface2( NGPTVOverlay_Inst inst, unsigned char * const pSurfaceBuffer, unsigned int  * const pPalette, unsigned int * isSurfaceUpdated );

/** Get the current version
  *
  * @return Current version
  */
const char* NGPTVOverlay_GetVersion( void );

#ifdef __cplusplus
}   /* extern "C" { */
#endif // __cplusplus

#endif // NEXGUARD_EMB_CLIB_H
