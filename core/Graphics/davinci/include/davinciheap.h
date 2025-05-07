/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI

  $Id: daVinciHEAP.h,v 1.1 2004/06/14 14:00:49 steve Exp $

*************************************************************************** */
#ifndef __daVinciHEAP_h__
#define __daVinciHEAP_h__

#include "apitype.h" /* STATUS */
#include "davincidebug.h"

typedef void *DAVINCI_MEM_HANDLE;

#define INVALID_DAVINCI_MEM_HANDLE  ((DAVINCI_MEM_HANDLE)0)

typedef enum tagDavinciHeapUsers
{
    DAVINCI_HEAP_USER_UNKNOWN = 0,
    DAVINCI_HEAP_USER_WINDOW,
    DAVINCI_HEAP_USER_CANVAS_DRIVER,
    DAVINCI_HEAP_USER_CANVAS_BITMAP,
    DAVINCI_HEAP_USER_CANVAS_LINE_CACHE,
    DAVINCI_HEAP_USER_CACHE_MANAGER,
    DAVINCI_HEAP_USER_SCRATCH,
    DAVINCI_HEAP_USER_UNICODE_BUFFER,
    DAVINCI_HEAP_USER_FONT_MANAGER,
    DAVINCI_HEAP_USER_STRUCT_FONT,
    DAVINCI_HEAP_USER_STRUCT_CANVAS,
    DAVINCI_HEAP_USER_POLYGON,
    DAVINCI_HEAP_USER_BLITTER,
    DAVINCI_HEAP_USER_STRUCT_LAYER,
    DAVINCI_HEAP_USER_LAYER_DATA,
    DAVINCI_HEAP_USER_STRUCT_TILED_LAYER,
    DAVINCI_HEAP_USER_HAL,
    DAVINCI_HEAP_USER_ANIMAGIK,
    DAVINCI_HEAP_USER_FONT_ENGINE,
    DAVINCI_HEAP_USER_LEGACY,
    DAVINCI_HEAP_USER_SUBTITLE,
    DAVINCI_HEAP_USER_FINGERPRINT,
    DAVINCI_HEAP_USER_ASYNC_IMAGE_DECODE_REQUEST,
    DAVINCI_HEAP_USER_IMAGE_DECODE,
    DAVINCI_HEAP_USER_PROFILING,
    DAVINCI_HEAP_USER_PLANE,
    DAVINCI_HEAP_USER_BITMAP_LOADER_3D,
    DAVINCI_HEAP_USER_IPC,
    DAVINCI_HEAP_WORKER_THREAD,
    DAVINCI_HEAP_USER_ADVANCE_KEY,
    DAVINCI_HEAP_NUM_USERS


} DAVINCI_HEAP_USER;

extern void daVinciHEAP_free(void *p);
extern void *daVinciHEAP_allocate( int size, int user);
extern void *daVinciHEAP_reallocate( void *base, int newsize);
extern DAVINCI_MEM_HANDLE daVinciHEAP_allocateMoveableBlock( int size, int user);
extern uint32_t daVinciHEAP_availableMoveableBlock(int size);
extern STATUS daVinciHEAP_releaseMoveableBlock( DAVINCI_MEM_HANDLE h);
extern STATUS daVinciHEAP_isCMMAvailable(int size);

extern void daVinciHEAP_start( void *heap, uint32_t heapsize, uint32_t scratchAreaSize);
extern void daVinciHEAP_destroy(void);
extern uint16_t*daVinciHEAP_copyUnicodeString( uint16_t *source);
extern int32_t daVinciHEAP_GetFreeCMM_Memory(uint32_t *free_mem);
extern int32_t  daVinciHEAP_GetTotalCMM_Memory(uint32_t *total_mem);
extern int32_t daVinciHEAP_GetUnfragCMM_Memory(uint32_t *unfrag_memory);
extern void *daVinciHEAP_lock( DAVINCI_MEM_HANDLE h );
extern uint32_t davinciHeap_ensureCMMMemory(uint32_t size);
extern STATUS daVinciHEAP_unlock( DAVINCI_MEM_HANDLE h );

int32_t acquireCMMBitmapBuffer(DAVINCI_MEM_HANDLE bmhandle, int32_t *updateCount, void **bitmap);
int32_t releaseCMMBitmapBuffer(DAVINCI_MEM_HANDLE bmhandle, int32_t *updateCount, void **bitmap);

/* Hook for a private heap or buffer - rest as required at API level */
extern void daVinciHEAP_getScratchSpace( void **pbuffer, int *psize );
extern void daVinciHEAP_RequestPartition(int  size, void *base_addr );
extern void daVinciHEAP_ReleasePartition(void);

/* Configure Graphics CMM Memory Size, if not already configured for the project
   ----------------------------------------------------------------------------
*/
#ifdef GRAPHICS_CMM_PARTITION_USED
/*  GRAPHICS_CMM_MEMORY_SIZE represents Graphics CMM Partition size to be created.
    Usually, this is project specific and is generally defined in Project specific makefile */
#ifndef GRAPHICS_CMM_MEMORY_SIZE
/* set default Graphics CMM Memory Size, if the same was not defined in project specific makefile */
#define GRAPHICS_CMM_MEMORY_SIZE (8*1024*1024)
#endif
#endif

#ifndef GRAPHICS_CMM_MEMORY_SIZE
#define GRAPHICS_CMM_MEMORY_SIZE (0) /* No one defined GRAPHICS_CMM_MEMORY_SIZE, so define it make compiler happy */
#endif


extern void setGraphicsCMMPartitionSize(uint32_t size);
extern uint32_t getGraphicsCMMPartitionSize(void);

extern void setNetFrontCMMPartitionSize(uint32_t size);
extern uint32_t getNetFrontCMMPartitionSize(void);

extern void setWatermarkCMMPartitionSize(uint32_t size);
extern uint32_t getWatermarkCMMPartitionSize(void);


#ifdef GRAPHICS_DEBUG
/*
 * The below include will override the allocation and deallocation method for memory tracking
 * This include should be at the end for overriding
 */
#include "davinci_memtracer.h"
#endif /* GRAPHICS_DEBUG */

#endif /* __daVinciHEAP_h__ */

