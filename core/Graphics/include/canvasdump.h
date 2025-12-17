/*****************************************************************************
*  Copyright (c) 2025  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    iEngine
*  Task/Module Name    :    Graphics Canvas Dump Utility
*  File Name           :    canvasdump.h
*  Description         :    Canvas dump utility for debugging and image serialization
*
******************************************************************************
*
*  Modification History
*  --------------------
*
******************************************************************************/

#ifndef CANVASDUMP_H
#define CANVASDUMP_H

#include "type.h"
#include "hditype.h"
#include "hdievent.h"

/* =========================================================================
   Macro Definitions
   ========================================================================= */
/* Enables Full screen OSD dump */
#ifndef ENABLE_FULL_SCREEN_OSD_DUMP
#define ENABLE_FULL_SCREEN_OSD_DUMP 0
#endif

/* Enables Key Press based dump */
#ifndef ENABLE_KEY_PRESS_DUMP
#define ENABLE_KEY_PRESS_DUMP 1
#endif

/* Key code which trigger the dump of Cached Dynamic Canvas based on remote key press */
#ifndef CANVAS_DUMP_TRIGGER_KEY
#define CANVAS_DUMP_TRIGGER_KEY HDI_EV_IR_KEY_RED
#endif

/* Enables Background Compaction based dump */
#ifndef ENABLE_BACKGROUND_COMPACTION_DUMP
#define ENABLE_BACKGROUND_COMPACTION_DUMP 0
#endif

/* Enables Foreground Compaction based dump */
#ifndef ENABLE_FOREGROUND_COMPACTION_DUMP
#define ENABLE_FOREGROUND_COMPACTION_DUMP 0
#endif

/* Enable Period timer dump */
#ifndef ENABLE_PERIODIC_TIMER_DUMP
#define ENABLE_PERIODIC_TIMER_DUMP 1
#endif

#ifndef ENABLE_FILE_COUNT_LIMIT
#define ENABLE_FILE_COUNT_LIMIT 0
#endif

#ifndef ENABLE_CANVAS_DUMP_LOGS
#define ENABLE_CANVAS_DUMP_LOGS 1
#endif

#ifdef ENABLE_CANVAS_DUMP_LOGS
#define CANVAS_DBG(params) printf("canvasdump: %s %d ",__FUNCTION__,__LINE__); printf params; printf("\n"); fflush(0)
#else
#define CANVAS_DBG(params)
#endif


   /* Macros for image dump directory management */
#define IMAGE_DUMP_DIR "/NDS/bin/images"
#define MAX_IMAGE_FILES 50

/* Size-based cleanup configuration */
#define MAX_DUMP_DIR_SIZE_GB 2              /* Maximum directory size in GB */
#define MAX_DUMP_DIR_SIZE_BYTES (MAX_DUMP_DIR_SIZE_GB * 1024ULL * 1024ULL * 1024ULL)  /* Convert to bytes */

/* Sparse format control */
#define ENABLE_SPARSE_DUMP 0  /* Set to 1 to enable sparse format, 0 for dense */
#define SPARSE_CHUNK_SIZE 4096  /* Only save chunks with non-zero data */

/* Cleanup interval in milliseconds
 * NOTE: Timer-based cleanup has undergone only basic validation.
 *       When enabling this feature (setting ENABLE_TIMER_CLEANUP to 1),
 *       perform extensive validation to ensure proper operation.
 */
#define ENABLE_TIMER_CLEANUP 0
#define CLEANUP_INTERVAL_MS (60 * 60 * 1000)    /* 1 hour in milliseconds */

/* Periodic canvas dump timer configuration */
#define PERIODIC_DUMP_INTERVAL_MINUTES 15    /* Dump cached canvas every 15 minutes */
#define PERIODIC_DUMP_INTERVAL_MS (PERIODIC_DUMP_INTERVAL_MINUTES * 60 * 1000)  /* Convert to milliseconds */

/* Driver type identifier for dynamic canvas objects.
 * 0x08020000 is a unique value used to distinguish dynamic canvas drivers
 * in the graphics subsystem. Update this value if driver type definitions change.
 */
#define DRIVER_TYPE_DYNAMIC_CANVAS (0x08020000)

void* DavinciCanvasCache_getCanvasCacheCntxPtr(void);

/* =========================================================================
   Function Declarations
   ========================================================================= */

/*******************************************************************************
 * Function Name: CanvasDump_initPeriodicDumpTimer
 * Description:  Initializes the periodic canvas dump timer
 *               Called from DavinciCanvasCache_initPartition()
 *               Timer will trigger CanvasDump_dumpAllCachedCanvas() every PERIODIC_DUMP_INTERVAL_MINUTES
 * Parameters:   void
 * Returns:      void
 *******************************************************************************/
void CanvasDump_initPeriodicDumpTimer(void);

/*******************************************************************************
 * Function Name: CanvasDump_writeImageData
 * Description:  Writes image data to disk file with optional sparse encoding
 *               Manages directory size and file count automatically
 * Parameters:   data - Pointer to image data buffer
 *               size - Size of image data in bytes
 *               w - Image width
 *               h - Image height
 *               file_suffix - suffix to add into file name
 * Returns:      void
 *******************************************************************************/
void CanvasDump_writeImageData(UBYTE* data, int size, int w, int h, char* file_suffix);

/*******************************************************************************
 * Function Name: CanvasDump_dumpAllCachedCanvas
 * Description:  Iterates through all cache partitions and extracts canvas pointers
 *               from the cached canvas list. Logs each canvas found with a counter
 *               indicating how many canvases have been found so far.
 *               
 *               This function traverses the linked list structure in each partition:
 *               - For each partition (0 to GRAPHICS_MAX_CACHE_PARTITIONS)
 *               - For each node in the cacheList linked list
 *               - Extract the canvas pointer and log it with counter
 *
 * Parameters:   char *dumpContext - file name suffix to add on image file created
 * Returns:      void
 *
 * Usage:        Call this function to enumerate and log all cached canvases
 *               for debugging and verification purposes.
 *               Only available when GRAPHICS_CANVAS_DUMP is defined.
 *******************************************************************************/
void CanvasDump_dumpAllCachedCanvas(char *dumpContext);

#endif /* CANVASDUMP_H */
