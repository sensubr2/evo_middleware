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
*  File Name           :    canvasdump.c
*  Description         :    Canvas dump utility for debugging and image serialization
*
******************************************************************************
*
*  Modification History
*  --------------------
*
******************************************************************************/
#include <sys/mman.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <string.h>
#include <stdio.h>
#include <dirent.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#include "type.h"
#include "device.h"
#include "apitype.h"
#include "apirtc.h"
#include "davinci2d.h"
#include "davinciheap.h"
#include "davincidebug.h"
#include "davinciconfig.h"
#include "davincidebug.h"
#include "davinci_canvascache.h"
#include "inline.h"
#include "ucos.h"
#include "davinciglob.h"
#include "canvasdump.h"
/* =========================================================================
   External Declarations
   ========================================================================= */
extern ULONG OSTimeGetInMilliSecs(void);
/* Below struct needs to be in sync with the original type defs present in davinci_canvascache.c */
typedef struct tagDavinciCacheEntry
{
    uint32_t cachePartitionID; /* NOT USED - The partition ID of cache from which memory is consumed */
    uint32_t cacheID;/* Unique ID representing an entry in the cache table corresponding to the resource */
    DavinciCanvas *canvas;  /* Davinci Canvas to be cached    */
    uint32_t referenceCount; /*The number of canvas objects that were created using the canvas in this entry and are currently being referenced by  Applications */
    uint32_t priority; /* Priority  for each canvas  consider while disposal*/
    uint32_t timeStamp;
    DavincicacheImageType imageType;
    uint8_t *imageName;
} DavinciCacheEntry;
typedef struct _CacheNode
{
    DavinciCacheEntry entry;
    struct _CacheNode *next;
}CacheNode;
/* Graphics Canvas cache context */
typedef struct _CanvasCacheCntx
{
    uint32_t totalCacheSize[GRAPHICS_MAX_CACHE_PARTITIONS];
    uint32_t consumedCacheSize[GRAPHICS_MAX_CACHE_PARTITIONS]; /* size of all the canvases in the cache */
    CacheNode *cacheList[GRAPHICS_MAX_CACHE_PARTITIONS];
    DAVINCI_MUTEX_WRAP lock;
}CanvasCacheCntx;
/* =========================================================================
   Global Variables
   ========================================================================= */
/* =========================================================================
   Static Function Declarations
   ========================================================================= */
/*******************************************************************************
 * Function Name: imageCleanupTimerCallback
 * Description:  Timer callback that triggers directory size management and
 *               reschedules itself for the next hour.
 * Parameters:   user_data - User data passed from timer (not used)
 * Returns:      void
 *******************************************************************************/
static void imageCleanupTimerCallback(TAG user_data);
/*******************************************************************************
 * Function Name: initializeImageCleanupTimer
 * Description:  Initializes the periodic directory cleanup timer
 *               Called once when the first image file is created
 * Parameters:   void
 * Returns:      STATUS - OK on success, ERROR otherwise
 *******************************************************************************/
static STATUS initializeImageCleanupTimer(void);
/*******************************************************************************
 * Function Name: manageImageFiles
 * Description:  Helper function to count and delete oldest files if limit exceeded
 * Parameters:   void
 * Returns:      void
 *******************************************************************************/
static void manageImageFiles(void);
/*******************************************************************************
 * Function Name: manageImageFilesBySize
 * Description:  Helper function to manage directory size and delete oldest files
 *               if size limit exceeded. Monitors total directory size and cleans up
 *               when MAX_DUMP_DIR_SIZE_BYTES is exceeded.
 * Parameters:   void
 * Returns:      void
 *******************************************************************************/
static void manageImageFilesBySize(void);
/*******************************************************************************
 * Function Name: isChunkZero
 * Description:  Check if a data chunk is all zeros
 * Parameters:   chunk - Pointer to data chunk
 *               chunk_size - Size of chunk in bytes
 * Returns:      BOOLEAN - TRUE if chunk is all zeros, FALSE otherwise
 *******************************************************************************/
static BOOLEAN isChunkZero(UBYTE *chunk, int chunk_size);
/*******************************************************************************
 * Function Name: serializeDenseToSparseFile
 * Description:  Serialize dense data to sparse format using two-pass approach
 *               Pass 1: Scan and count non-zero chunks
 *               Pass 2: Write non-zero chunks directly to file
 *
 *               Sparse Format Structure:
 *               - Bytes 0-3: num_chunks (uint32_t, little-endian)
 *               - For each non-zero chunk:
 *                 - Bytes 0-3: offset in dense data (uint32_t)
 *                 - Bytes 4-7: chunk size (uint32_t)
 *                 - Bytes 8+: actual chunk data
 *
 *               Memory Usage: Minimal (only metadata buffer for output operations)
 * Parameters:   dense_data - Pointer to dense data buffer
 *               dense_size - Size of dense data in bytes
 *               fp - FILE pointer for output
 * Returns:      int - Actual bytes written to file, -1 on failure
 *******************************************************************************/
static int serializeDenseToSparseFile(UBYTE *dense_data, int dense_size, FILE *fp);
/*******************************************************************************
 * Function Name: periodicDumpTimerCallback
 * Description:  Timer callback that triggers periodic canvas dump and
 *               reschedules itself for the next interval
 * Parameters:   user_data - User data passed from timer (not used)
 * Returns:      void
 *******************************************************************************/
static void periodicDumpTimerCallback(TAG user_data);
/*******************************************************************************
 * Function Name: reschedulePeriodicDumpTimer
 * Description:  Helper function to initialize/reschedule the periodic dump timer.
 *               Handles both initial setup and rescheduling of the timer.
 *               Manages clearing the previous timer (if active) and setting up the next interval.
 * Parameters:   void
 * Returns:      STATUS - OK on success, ERROR otherwise
 *******************************************************************************/
static STATUS reschedulePeriodicDumpTimer(void);
static void dumpOneCanvas(DavinciCanvas *canvas, char* contextName);
static int32_t getCanvasDriverType(DavinciCanvas *canvas);
/* Timer state for periodic directory cleanup */
static ULONG f_cleanup_timer_id = 0;            /* Global timer ID */
static BOOLEAN f_cleanup_timer_active = FALSE;  /* Timer status */
static BOOLEAN f_first_file_created = FALSE;    /* Track first file creation */
/* Periodic dump timer state */
static ULONG f_periodic_dump_timer_id = API_TIMER_ID_INVALID;            /* Periodic dump timer ID */
static BOOLEAN f_periodic_dump_timer_active = FALSE;  /* Periodic dump timer status */
/* =========================================================================
   Function Implementations
   ========================================================================= */
/* =========================================================================
   Timer Callback for Periodic Directory Cleanup
   ========================================================================= */
/*******************************************************************************
 * Function Name: imageCleanupTimerCallback
 * Description:  Timer callback that triggers directory size management and
 *               reschedules itself for the next hour.
 * Parameters:   user_data - User data passed from timer (not used)
 * Returns:      void
 *******************************************************************************/
static void imageCleanupTimerCallback(TAG user_data)
{
    STATUS timer_status = OK;
    CANVAS_DBG(("[TIMER] Image cleanup timer expired. Running directory size management..."));
    /* Execute size-based directory cleanup */
    manageImageFilesBySize();
    /* Reschedule the timer for another hour */
    CANVAS_DBG(("[TIMER] Rescheduling cleanup timer for next hour..."));
    /* Set new timer for 1 hour from now */
    timer_status = APISetTimerCallback(CLEANUP_INTERVAL_MS,
                                       0,  /* user_data */
                                       imageCleanupTimerCallback,
                                       &f_cleanup_timer_id);
    if (timer_status == OK)
    {
        f_cleanup_timer_active = TRUE;
        CANVAS_DBG(("[TIMER] New cleanup timer scheduled successfully (ID: %lu, interval: 1 hour)",
               f_cleanup_timer_id));
    }
    else
    {
        f_cleanup_timer_active = FALSE;
        CANVAS_DBG(("[TIMER] Failed to reschedule cleanup timer (status: %d)", timer_status));
    }
}
/*******************************************************************************
 * Function Name: initializeImageCleanupTimer
 * Description:  Initializes the periodic directory cleanup timer. Called once
 *               when the first image file is created.
 * Parameters:   void
 * Returns:      STATUS - OK on success, ERROR otherwise
 *******************************************************************************/
static STATUS initializeImageCleanupTimer(void)
{
    STATUS timer_status = OK;
    /* Check if timer is already active */
    if (f_cleanup_timer_active)
    {
        CANVAS_DBG(("[TIMER] Cleanup timer already active (ID: %lu)", f_cleanup_timer_id));
        return OK;
    }
    CANVAS_DBG(("[TIMER] Initializing image cleanup timer (1 hour interval)..."));
    /* Set initial timer for 1 hour */
    timer_status = APISetTimerCallback(CLEANUP_INTERVAL_MS,
                                       0,  /* user_data */
                                       imageCleanupTimerCallback,
                                       &f_cleanup_timer_id);
    if (timer_status == OK)
    {
        f_cleanup_timer_active = TRUE;
        f_first_file_created = TRUE;
        CANVAS_DBG(("[TIMER] Cleanup timer initialized successfully (ID: %lu, interval: 1 hour)",
               f_cleanup_timer_id));
        return OK;
    }
    else
    {
        f_cleanup_timer_active = FALSE;
        CANVAS_DBG(("[TIMER] Failed to initialize cleanup timer (status: %d)", timer_status));
        return ERROR;
    }
}
/* =========================================================================
   Timer Callback for Periodic Canvas Dump
   ========================================================================= */
/*******************************************************************************
 * Function Name: periodicDumpTimerCallback
 * Description:  Timer callback that triggers periodic canvas dump and
 *               reschedules itself for the next interval.
 * Parameters:   user_data - User data passed from timer (not used)
 * Returns:      void
 *******************************************************************************/
static void periodicDumpTimerCallback(TAG user_data)
{
    CANVAS_DBG(("[PERIODIC_DUMP_TIMER] Canvas dump timer expired at time:%ld", OSTimeGetInMilliSecs()));
    f_periodic_dump_timer_active = FALSE;
    /* Execute canvas dump */
    CANVAS_DBG(("[PERIODIC_DUMP_TIMER] Invoking CanvasDump_dumpAllCachedCanvas() ..."));
    CanvasDump_dumpAllCachedCanvas("PD");
    /* Reschedule the timer for next interval using helper function */
    reschedulePeriodicDumpTimer();
}
/*******************************************************************************
 * Function Name: reschedulePeriodicDumpTimer
 * Description:  Helper function to initialize/reschedule the periodic dump timer.
 *               Handles both initial setup and rescheduling of the timer.
 *               Manages clearing the previous timer (if active) and setting up the next interval.
 * Parameters:   void
 * Returns:      STATUS - OK on success, ERROR otherwise
 *******************************************************************************/
static STATUS reschedulePeriodicDumpTimer(void)
{
    STATUS timer_status = OK;
    /* Check if timer is already active and needs clearing */
    if (f_periodic_dump_timer_active)
    {
        CANVAS_DBG(("[PERIODIC_DUMP_TIMER] Rescheduling dump timer for next interval (%d minutes)...",
               PERIODIC_DUMP_INTERVAL_MINUTES));
        /* Clear the old timer if still active */
        if (APIClearTimerCallback(f_periodic_dump_timer_id) != OK)
        {
            CANVAS_DBG(("[PERIODIC_DUMP_TIMER] Warning: Failed to clear previous timer ID %lu",
                   f_periodic_dump_timer_id));
        }
    }
    else
    {
        CANVAS_DBG(("[PERIODIC_DUMP_TIMER] Initializing periodic canvas dump timer "
               "(interval: %d minutes)...", PERIODIC_DUMP_INTERVAL_MINUTES));
    }
    /* Set new timer for next interval */
    timer_status = APISetTimerCallback(PERIODIC_DUMP_INTERVAL_MS,
                                       0,  /* user_data */
                                       periodicDumpTimerCallback,
                                       &f_periodic_dump_timer_id);
    if (timer_status == OK)
    {
        f_periodic_dump_timer_active = TRUE;
        CANVAS_DBG(("[PERIODIC_DUMP_TIMER] Periodic dump timer scheduled successfully "
               "(ID: %lu, interval: %d minutes)",
               f_periodic_dump_timer_id, PERIODIC_DUMP_INTERVAL_MINUTES));
    }
    else
    {
        f_periodic_dump_timer_active = FALSE;
        CANVAS_DBG(("[PERIODIC_DUMP_TIMER] Failed to schedule periodic dump timer (status: %d)", timer_status));
        timer_status = ERROR;
    }
    return timer_status;
}
/* Helper function to count and delete oldest files if limit exceeded */
static void manageImageFiles(void)
{
    DIR *dir;
    struct dirent *entry;
    int file_count = 0;
    char oldest_file[256] = {0};
    time_t oldest_time = (time_t)-1;
    struct stat file_stat;
    char file_path[256];
    /* Loop until file count is below limit */
    while (1)
    {
        file_count = 0;
        oldest_time = (time_t)-1;
        memset(oldest_file, 0, sizeof(oldest_file));
        dir = opendir(IMAGE_DUMP_DIR);
        if (dir == NULL)
        {
            CANVAS_DBG(("Failed to open directory path: %s", IMAGE_DUMP_DIR));
            return;
        }
        /* Count files and find oldest */
        while ((entry = readdir(dir)) != NULL)
        {
            if (entry->d_type == DT_REG)
            {
                file_count++;
                snprintf(file_path, sizeof(file_path), "%s/%s", IMAGE_DUMP_DIR, entry->d_name);
                if (stat(file_path, &file_stat) == 0)
                {
                    if (file_stat.st_mtime < oldest_time || oldest_time == (time_t)-1)
                    {
                        oldest_time = file_stat.st_mtime;
                        snprintf(oldest_file, sizeof(oldest_file), "%s", file_path);
                    }
                }
            }
        }
        closedir(dir);
        /* Check if we're below the limit */
        if (file_count <= MAX_IMAGE_FILES)
            break;
        /* Delete oldest file if above limit */
        if (oldest_file[0] != '\0')
        {
            if (unlink(oldest_file) == 0)
            {
                CANVAS_DBG(("Deleted oldest file: %s (file count: %d)", oldest_file, file_count - 1));
            }
            else
            {
                CANVAS_DBG(("Failed to delete oldest file: %s", oldest_file));
                break;  /* Exit loop if deletion fails to avoid infinite loop */
            }
        }
        else
        {
            break;  /* Exit if no oldest file found */
        }
    }
}
/* Helper function to manage directory size and delete oldest files if size limit exceeded
   Monitors total directory size and cleans up when MAX_DUMP_DIR_SIZE_BYTES is exceeded
*/
static void manageImageFilesBySize(void)
{
    DIR *dir;
    struct dirent *entry;
    off_t total_size = 0;
    struct stat file_stat;
    char file_path[256];
    char oldest_file[256] = {0};
    time_t oldest_time = (time_t)-1;
    off_t bytes_to_free = 0;
    /* Loop until directory size is below limit */
    while (1)
    {
        total_size = 0;
        oldest_time = (time_t)-1;
        memset(oldest_file, 0, sizeof(oldest_file));
        dir = opendir(IMAGE_DUMP_DIR);
        if (dir == NULL)
            return;
        /* Calculate total directory size and find oldest file */
        while ((entry = readdir(dir)) != NULL)
        {
            if (entry->d_type == DT_REG)
            {
                snprintf(file_path, sizeof(file_path), "%s/%s", IMAGE_DUMP_DIR, entry->d_name);
                if (stat(file_path, &file_stat) == 0)
                {
                    total_size += file_stat.st_size;
                    if (file_stat.st_mtime < oldest_time || oldest_time == (time_t)-1)
                    {
                        oldest_time = file_stat.st_mtime;
                        snprintf(oldest_file, sizeof(oldest_file), "%s", file_path);
                    }
                }
            }
        }
        closedir(dir);
        /* Check if we're below the size limit */
        if (total_size <= MAX_DUMP_DIR_SIZE_BYTES)
            break;
        bytes_to_free = total_size - MAX_DUMP_DIR_SIZE_BYTES;
        /* Delete oldest file if above size limit */
        if (oldest_file[0] != '\0')
        {
            if (stat(oldest_file, &file_stat) == 0)
            {
                CANVAS_DBG(("[SIZE_MANAGER] Directory size: %.2f MB / %.2f MB (limit exceeded by %.2f MB)",
                       (float)total_size / (1024 * 1024),
                       (float)MAX_DUMP_DIR_SIZE_BYTES / (1024 * 1024),
                       (float)bytes_to_free / (1024 * 1024)));
            }
            if (unlink(oldest_file) == 0)
            {
                CANVAS_DBG(("[SIZE_MANAGER] Deleted: %s (%.2f MB freed)",
                       oldest_file, (float)file_stat.st_size / (1024 * 1024)));
            }
            else
            {
                CANVAS_DBG(("[SIZE_MANAGER] Failed to delete: %s", oldest_file));
                break;  /* Exit loop if deletion fails to avoid infinite loop */
            }
        }
        else
        {
            CANVAS_DBG(("[SIZE_MANAGER] Directory size limit exceeded but no files found to delete"));
            break;
        }
    }
    /* Final status report */
    CANVAS_DBG(("[SIZE_MANAGER] Cleanup complete. Final directory size check:"));
    total_size = 0;
    dir = opendir(IMAGE_DUMP_DIR);
    if (dir != NULL)
    {
        while ((entry = readdir(dir)) != NULL)
        {
            if (entry->d_type == DT_REG)
            {
                int n = snprintf(file_path, sizeof(file_path), "%s/%s", IMAGE_DUMP_DIR, entry->d_name);
                if (n < 0 || n >= (int)sizeof(file_path)) {
                    CANVAS_DBG(("[SIZE_MANAGER] Warning: file path truncated for file '%s'", entry->d_name));
                    continue;
                }
                if (stat(file_path, &file_stat) == 0)
                    total_size += file_stat.st_size;
            }
        }
        closedir(dir);
        CANVAS_DBG(("[SIZE_MANAGER] Final directory size: %.2f MB / %.2f MB",
               (float)total_size / (1024 * 1024),
               (float)MAX_DUMP_DIR_SIZE_BYTES / (1024 * 1024)));
    }
}
/* Check if a chunk is all zeros */
static BOOLEAN isChunkZero(UBYTE *chunk, int chunk_size)
{
    int i = 0;
    for (i = 0; i < chunk_size; i++)
    {
        if (chunk[i] != 0)
            return FALSE;
    }
    return TRUE;
}
/* Serialize dense data to sparse format using two-pass approach
   Pass 1: Scan and count non-zero chunks
   Pass 2: Write non-zero chunks directly to file
   Sparse Format Structure:
   - Bytes 0-3: num_chunks (uint32_t, little-endian)
   - For each non-zero chunk:
     - Bytes 0-3: offset in dense data (uint32_t)
     - Bytes 4-7: chunk size (uint32_t)
     - Bytes 8+: actual chunk data
   Memory Usage: Minimal (only metadata buffer for output operations)
   Returns: Actual bytes written to file via sparse_size_out
*/
static int serializeDenseToSparseFile(UBYTE *dense_data, int dense_size, FILE *fp)
{
    int chunk_size = SPARSE_CHUNK_SIZE;
    int num_chunks = (dense_size + chunk_size - 1) / chunk_size;
    int chunk_count = 0;
    int saved_chunks = 0;
    int file_size = 0;
    int chunks_written = 0;
    BOOLEAN write_error = FALSE;
    CANVAS_DBG(("  [SPARSE] Scanning %d chunks for non-zero data...", num_chunks));
    /* PASS 1: Count non-zero chunks without allocating large buffer */
    for (chunk_count = 0; chunk_count < num_chunks; chunk_count++)
    {
        int current_chunk_offset = chunk_count * chunk_size;
        int current_chunk_size = (dense_size - current_chunk_offset > chunk_size) ?
                                 chunk_size : (dense_size - current_chunk_offset);
        UBYTE *chunk_ptr = &dense_data[current_chunk_offset];
        if (!isChunkZero(chunk_ptr, current_chunk_size))
            saved_chunks++;
    }
    CANVAS_DBG(("  [SPARSE] Found %d non-zero chunks out of %d (%.1f%%)",
           saved_chunks, num_chunks, ((float)saved_chunks / num_chunks * 100.0)));
    /* Write header: total number of non-zero chunks */
    if (fwrite(&saved_chunks, 4, 1, fp) != 1)
    {
        CANVAS_DBG(("  Failed to write sparse header"));
        write_error = TRUE;
    }
    else
    {
        file_size = 4;
        /* PASS 2: Write non-zero chunks directly to file (no intermediate buffer) */
        CANVAS_DBG(("  [SPARSE] Writing %d chunks to file...", saved_chunks));
        for (chunk_count = 0; chunk_count < num_chunks && !write_error; chunk_count++)
        {
            int current_chunk_offset = chunk_count * chunk_size;
            int current_chunk_size = (dense_size - current_chunk_offset > chunk_size) ?
                                     chunk_size : (dense_size - current_chunk_offset);
            UBYTE *chunk_ptr = &dense_data[current_chunk_offset];
            if (!isChunkZero(chunk_ptr, current_chunk_size))
            {
                /* Write offset (4 bytes) */
                if (fwrite(&current_chunk_offset, sizeof(uint32_t), 1, fp) != 1)
                {
                    CANVAS_DBG(("  Failed to write chunk offset at index %d", chunk_count));
                    write_error = TRUE;
                    break;
                }
                file_size += sizeof(uint32_t);
                /* Write size (4 bytes) */
                if (fwrite(&current_chunk_size, sizeof(uint32_t), 1, fp) != 1)
                {
                    CANVAS_DBG(("  Failed to write chunk size at index %d", chunk_count));
                    write_error = TRUE;
                    break;
                }
                file_size += sizeof(uint32_t);
                /* Write chunk data */
                if (fwrite(chunk_ptr, 1, current_chunk_size, fp) != (size_t)current_chunk_size)
                {
                    CANVAS_DBG(("  Failed to write chunk data at index %d", chunk_count));
                    write_error = TRUE;
                    break;
                }
                file_size += current_chunk_size;
                chunks_written++;
            }
        }
        if (!write_error)
        {
            CANVAS_DBG(("  [SPARSE] Successfully wrote %d chunks, total file size: %d bytes",
                   chunks_written, file_size));
        }
    }
    if (write_error)
    {
        file_size = -1;
    }
    return file_size;
}
static int32_t getCanvasDriverType(DavinciCanvas *canvas)
{
    int32_t canvasDriverType = 0;
    if (canvas != NULL && canvas->driver != NULL)
    {
        canvasDriverType = canvas->driver->type;
    }
    return canvasDriverType;
}
static void dumpOneCanvas(DavinciCanvas *canvas, char* contextName)
{
    STATUS davinci_status  = ERR_DAVINCI_OK;
    struct timeval t1  = {0};
    struct timeval t2  = {0};
    size_t size        = 0;
    LONG   CanvasWidth = 0;
    LONG   CanvasHeight= 0;
    uintptr_t address  = 0;
    if ( getCanvasDriverType(canvas) == DRIVER_TYPE_DYNAMIC_CANVAS )
    {
        davinci_status = daVinci2D_GetCanvasContigMemoryAddress(canvas, &address);
        if(ERR_DAVINCI_OK == davinci_status)
        {
             davinci_status = daVinci2D_GetRealCanvasDimensions(canvas, &CanvasWidth, &CanvasHeight);
             if(ERR_DAVINCI_OK != davinci_status)
             {
                  CANVAS_DBG(("APIDavinci_GetRealCanvasDimensions Failed status = 0x%X", davinci_status));
             }
        }
        else
        {
            CANVAS_DBG(("daVinci2D_GetCanvasContigMemoryAddress Failed status = 0x%X", davinci_status));
        }
        CANVAS_DBG(("dumpOneCanvas called from[%s] for Canvas Width[%d] Height[%d]",
                                        contextName, CanvasWidth, CanvasHeight));
        if(ERR_DAVINCI_OK == davinci_status)
        {
            size = (size_t) CanvasWidth * CanvasHeight * 4;
            /* if required filter below canvas to get
               Guide, settings screen left side OSD.
               (CanvasWidth == 404 && CanvasHeight == 560) ||
               (CanvasWidth == 814 && CanvasHeight == 384)
            */
            CANVAS_DBG(("dumpOneCanvas called from[%s] for Canvas:%X Width[%d] Height[%d] addr_size:0x%X canvas_size:0x%X address:%x", contextName, canvas, CanvasWidth, CanvasHeight, size, (CanvasWidth*CanvasHeight*4), (address & 0xfffffff000)));
            CanvasDump_writeImageData((UBYTE*)(address), size, CanvasWidth, CanvasHeight, contextName);
        }
    }
    else
    {
        CANVAS_DBG(("dumpOneCanvas with canvas:%p as NULL or canvas driver type not Dynamic", canvas));
    }
}
void CanvasDump_writeImageData(UBYTE* data, int size, int w, int h, char* file_suffix)
{
    static int fileCounter = 0;
    char filename[256];
    FILE *fp = NULL;
    int bytes_written = 0;
    int chunk_size = SPARSE_CHUNK_SIZE;  /* 4KB chunks */
    int remaining = size;
    UBYTE *ptr = data;
    int fd = -1;
    int write_size = size;
    BOOLEAN use_sparse = FALSE;
    int sparse_size = 0;
    struct tm rtc_time;
    struct tm *time_info;
    char time_suffix[32];
    /* Initialize cleanup timer on first file creation */
    if (!f_first_file_created)
    {
        /* Create IMAGE_DUMP_DIR directory with rw permissions for user and group */
        mkdir(IMAGE_DUMP_DIR, 0770);
        #if ENABLE_TIMER_CLEANUP
        if (initializeImageCleanupTimer() == OK)
        {
            CANVAS_DBG(("[CANVAS_DUMP] Image cleanup timer started (runs every 1 hour)"));
        }
        else
        {
            CANVAS_DBG(("[CANVAS_DUMP] Warning: Failed to start image cleanup timer"));
        }
        #else
            f_first_file_created = TRUE;
        #endif
    }
    /* Manage file count: delete oldest file if limit exceeded */
    #ifdef ENABLE_FILE_COUNT_LIMIT
    manageImageFiles();
    #endif
    /* Initialize time_info pointer */
    time_info = &rtc_time;
    memset(time_info, 0, sizeof(struct tm));
    /* Get current system time using RTC API */
    if (APIGetRTCTimeDate(time_info) == OK)
    {
        /* Check if system time is valid (year >= 2000, which is tm_year >= 100) */
        if (time_info->tm_year < 100)
        {
            CANVAS_DBG(("[CANVAS_DUMP] Warning: System time appears incorrect (year: %d). Using timestamp fallback.", time_info->tm_year + 1900));
            /* Use OSTimeGetInMilliSecs() converted to seconds as fallback */
            snprintf(time_suffix, sizeof(time_suffix), "TIME_%lu", OSTimeGetInMilliSecs() / 1000);
        }
        else
        {
            /* Format time suffix as DDMMMYYYY_HH_MM_SS */
            strftime(time_suffix, sizeof(time_suffix), "%d%b%Y_%H_%M_%S", time_info);
        }
    }
    else
    {
        CANVAS_DBG(("[CANVAS_DUMP] Warning: Failed to get RTC time. Using timestamp fallback."));
        /* Use OSTimeGetInMilliSecs() converted to seconds as fallback */
        snprintf(time_suffix, sizeof(time_suffix), "TIME_%lu", OSTimeGetInMilliSecs() / 1000);
    }
    /* Generate incrementing filename with date and time, optionally appending file suffix */
    if (file_suffix != NULL && file_suffix[0] != '\0')
    {
        snprintf(filename, sizeof(filename), "%s/img_%04d_%d_%d_%s_%s.raw", IMAGE_DUMP_DIR,
                 fileCounter++, w, h, time_suffix, file_suffix);
    }
    else
    {
        snprintf(filename, sizeof(filename), "%s/img_%04d_%d_%d_%s.raw", IMAGE_DUMP_DIR,
                 fileCounter++, w, h, time_suffix);
    }
    /* Open file with specific permissions (0770: rw for user and group) */
    fd = open(filename, O_CREAT | O_WRONLY | O_TRUNC, 0770);
    if (fd != -1)
    {
        /* Convert file descriptor to FILE stream for fwrite */
        fp = fdopen(fd, "wb");
        if (fp != NULL)
        {
            /* Try sparse format if enabled */
            if (ENABLE_SPARSE_DUMP)
            {
                CANVAS_DBG(("[CANVAS_DUMP] Attempting sparse format serialization..."));
                sparse_size = serializeDenseToSparseFile(data, size, fp);
                if (sparse_size > 0 && sparse_size < size)
                {
                    use_sparse = TRUE;
                    write_size = sparse_size;
                    bytes_written = sparse_size;
                    CANVAS_DBG(("[CANVAS_DUMP] Sparse compression: %d -> %d bytes (%.1f%% reduction)",
                           size, sparse_size, ((float)(size - sparse_size) / size * 100.0)));
                }
                else if (sparse_size > 0)
                {
                    /* Sparse didn't save space, but already written to file */
                    use_sparse = TRUE;
                    write_size = sparse_size;
                    bytes_written = sparse_size;
                    CANVAS_DBG(("[CANVAS_DUMP] Sparse format used (no compression): %d bytes", sparse_size));
                }
                else
                {
                    /* Sparse failed, fall back to dense format */
                    CANVAS_DBG(("[CANVAS_DUMP] Sparse serialization failed, falling back to dense format"));
                    rewind(fp);
                    ftruncate(fileno(fp), 0);
                    use_sparse = FALSE;
                }
            }
            /* Write dense format if sparse is disabled or failed */
            if (!use_sparse)
            {
                bytes_written = 0;
                remaining = size;
                ptr = data;
                /* Write raw image data in 4KB chunks */
                while (remaining > 0)
                {
                    int to_write = (remaining < chunk_size) ? remaining : chunk_size;
                    size_t written = fwrite(ptr, 1, to_write, fp);
                    if (written != (size_t)to_write)
                    {
                        CANVAS_DBG(("[CANVAS_DUMP] Failed to write chunk at offset %d to %s (wrote %zu of %d bytes)",
                               bytes_written, filename, written, to_write));
                        break;
                    }
                    /* Flush after each chunk */
                    if (fflush(fp) != 0)
                    {
                        CANVAS_DBG(("[CANVAS_DUMP] Failed to fflush at offset %d for %s", bytes_written, filename));
                        break;
                    }
                    bytes_written += written;
                    ptr += written;
                    remaining -= written;
                }
                write_size = bytes_written;
            }
            /* Sync filesystem before closing */
            if (fsync(fileno(fp)) != 0)
            {
                CANVAS_DBG(("[CANVAS_DUMP] Warning: Failed to fsync file %s", filename));
            }
            /* Close file - handles both fp and fd cleanup */
            if (fclose(fp) != 0)
            {
                CANVAS_DBG(("[CANVAS_DUMP] Error: Failed to close file %s", filename));
            }
            else if (bytes_written == write_size)
            {
                CANVAS_DBG(("[CANVAS_DUMP] Image written: %s (size=0x%X bytes, format=%s, original=%d bytes) at time:%ld",
                       filename, write_size, use_sparse ? "SPARSE" : "DENSE", size, OSTimeGetInMilliSecs()));
            }
            else
            {
                CANVAS_DBG(("[CANVAS_DUMP] Partial write to %s: wrote %X of %X bytes", filename, bytes_written, write_size));
            }
            fp = NULL;
        }
        else
        {
            close(fd);
            CANVAS_DBG(("[CANVAS_DUMP] Failed to convert file descriptor to FILE stream for %s", filename));
        }
    }
    else
    {
        CANVAS_DBG(("[CANVAS_DUMP] Failed to open file %s for writing", filename));
    }
}
void CanvasDump_dumpAllCachedCanvas(char *dumpContext)
{
    uint32_t partition_count = 0;
    uint32_t canvas_count = 0;
    CanvasCacheCntx *canvasCacheCntx_ptr = NULL;
    CANVAS_DBG(("[CANVAS_CACHE_DUMP] Starting CanvasDump_dumpAllCachedCanvas at time:%ld",
           OSTimeGetInMilliSecs()));
    CANVAS_DBG(("[CANVAS_CACHE_DUMP] Iterating through %d partitions...", GRAPHICS_MAX_CACHE_PARTITIONS));
    canvasCacheCntx_ptr = DavinciCanvasCache_getCanvasCacheCntxPtr();
    daVinciGLOB_OSWrapMutexSemWait(&(canvasCacheCntx_ptr->lock), 0);
    /* Iterate through all cache partitions */
    for (partition_count = 0; partition_count < GRAPHICS_MAX_CACHE_PARTITIONS; partition_count++)
    {
        CacheNode *list = NULL;
        CANVAS_DBG(("[CANVAS_CACHE_DUMP] Partition %d:", partition_count));
        /* Get the head of the linked list for this partition */
        list = canvasCacheCntx_ptr->cacheList[partition_count];
        /* Traverse the linked list in this partition */
        while (list != NULL)
        {
            if (list->entry.canvas != NULL)
            {
                canvas_count++;
                CANVAS_DBG(("[CANVAS_CACHE_DUMP]   Canvas #%d found: pointer=0x%p, "
                       "cacheID=%u, referenceCount=%u, priority=%u, timeStamp=%u",
                       canvas_count,
                       (void *)list->entry.canvas,
                       list->entry.cacheID,
                       list->entry.referenceCount,
                       list->entry.priority,
                       list->entry.timeStamp));
                /* Log image name if it exists (for string-based cache entries) */
                if (list->entry.imageName != NULL)
                {
                    CANVAS_DBG(("[CANVAS_CACHE_DUMP]     ImageName: %s", (char *)list->entry.imageName));
                }
                daVinci2D_LockCanvas((DavinciCanvas*)list->entry.canvas);
                dumpOneCanvas((DavinciCanvas*)list->entry.canvas, dumpContext);
                daVinci2D_UnlockCanvas((DavinciCanvas*)list->entry.canvas);
            }
            /* Move to next node in the list */
            list = list->next;
        }
        if (canvas_count == 0)
        {
            CANVAS_DBG(("[CANVAS_CACHE_DUMP]   (No canvases in this partition)"));
        }
    }
    daVinciGLOB_OSWrapMutexSemSignal(&(canvasCacheCntx_ptr->lock));
    CANVAS_DBG(("[CANVAS_CACHE_DUMP] Dump complete: Total %d canvases found across all partitions",
           canvas_count));
    CANVAS_DBG(("[CANVAS_CACHE_DUMP] Finished CanvasDump_dumpAllCachedCanvas at time:%ld",
           OSTimeGetInMilliSecs()));
}
void CanvasDump_initPeriodicDumpTimer(void)
{
    if (ENABLE_PERIODIC_TIMER_DUMP && API_TIMER_ID_INVALID == f_periodic_dump_timer_id)
    {
        reschedulePeriodicDumpTimer();
    }
}
