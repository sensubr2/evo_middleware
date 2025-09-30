/*
Copyright (c) NDS Limited 2014

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/


/**
 * @file systemtime_thread.c
 */

/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
#include <stdint.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <pthread.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>

#include "systemtime.h"
#include "systemtime_internal.h"
#include "diag_log.h"
#include "systemconfig.h"
#include "systemutil_thread.h"
#include "systemutil_ctx.h"
#include "memman_api.h"
#include "systemalarm.h"


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/

#define SYSTEMTIME_DUMMY_USER_DATA  (10U)

/* Memory configuration definitions */
#define SYSTEMTIME_MEMORY_CONFIG_MAX_ATTRIBUTE_LEN  (128u)
#define SYSTEMTIME_MEM_CONFIG_HELPER_NUM_ELEMENTS   (4)
#define SYSTEMTIME_MAX_SUPPORTED_POOL_NAME_LEN      (128u)  /**< Maximum name length required by SYSTEMTIME_ReadMemoryPoolConfig()
                                                                 function actual_name parameter */

/** @brief Structure to hold a notification listener and associated user tag. */
typedef struct systemtime_registered_notification_data_tag
{
    SYSTEMTIME_TIME_LISTENER listener;  /**< Registered time update notification listener */
    uint32_t                 user_tag;  /**< value to be passed back to the registered time update notification listener */
} SYSTEMTIME_REGISTERED_NOTIFICATION_DATA;

/** @brief Structure to aid reading the memory pool settings from the configuration file. */
typedef struct systemtime_mem_config_helper_tag
{
    uint32_t *value;
    char *postfix;
} SYSTEMTIME_MEM_CONFIG_HELPER;


/******************************************************************************
 *  GLOBAL VARIABLES                                                          *
 ******************************************************************************/

bool f_systemtime_alarm_set_notification = false;

/******************************************************************************
 *  LOCAL VARIABLES                                                           *
 ******************************************************************************/
static SYSTEMUTIL_CTX_Context   f_systemtime_sysutil_context;
static uint32_t                 f_systemtime_free_notification_slots;
extern bool g_notification_thread_exit;
extern uint32_t f_systemtime_timestamp_interval;
extern bool f_systemtime_time_set_notification;
extern SYSTEMALARM_ALARM_HANDLE f_systemtime_alarm_handle;
extern uint8_t f_time_logging_id;

/** Mutex protects the contents of varibles f_systemtime_notification_data and
    f_systemtime_time_file_created across threads */
static pthread_mutex_t          f_systemtime_notification_mut = PTHREAD_MUTEX_INITIALIZER;
static bool                     f_systemtime_time_file_created = false;

/** Maximum number of listeners permitted to register for SYSTEMTIME update
    notifications. This value is read from the SYSTEMTIME configuration file. */
static uint32_t                 f_max_notifications = 0u;

/** Handle to the memory pool used by SYSTEMTIME. */
static MEMMAN_API_MemoryPoolHandle *f_systemtime_memory_pool = NULL;

/** Array of registered listeners to be called when the SYSTEMTIME is changed.
    A listener value of NULL indicates that the array slot is free. */
static SYSTEMTIME_REGISTERED_NOTIFICATION_DATA *f_systemtime_notification_data;

/** SystemUtil thread. */
SYSTEMUTIL_THR_Thread_t thread;


/******************************************************************************
 *  LOCAL FUNCTION PROTOTYPES                                                 *
 ******************************************************************************/



/* ========================================================================== *
 *                           *** LOCAL FUNCTIONS ***                          */

 static void SYSTEMTIME_TimeStampCallback(SYSTEMALARM_ALARM_HANDLE handle,uint32_t user_data_handle)
{
    SYSTEM_STATUS   gettime_status;
    uint32_t        milliseconds_dummy;
    SYSTEMTIME_TIMEDATE systemtime;
    SYSTEMTIME_CLOCK_CALENDAR clockcalendar;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_TimeStampCallback");

    gettime_status = SYSTEMTIME_GetTimeMillis(&systemtime, &milliseconds_dummy);
    if (gettime_status != SYSTEMTIME_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMTIME_GetTimeVals()=0x%08x FAILED", gettime_status));
    }
    else
    {
        if(SYSTEMTIME_STATUS_OK == SYSTEMTIME_ConvertTimeDateToClockCalendar(systemtime, &clockcalendar))
        {
            DIAG_LOG_MIL(f_time_logging_id,("Time has been updated to (Year:Month:Day:Hour:Min:Sec) %d:%d:%d:%d:%d:%d",
                        clockcalendar.year,clockcalendar.month,clockcalendar.day,clockcalendar.hour,clockcalendar.minute,clockcalendar.second));
        }
        else
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMTIME_ConvertTimeDateToClockCalendar() FAILED"));
        }
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id, 0);
}


/**
 * @brief Time update notification thread
 *
 * This thread will check the file created by SYSTEMTIME_SetTime() to determine
 * whether it has been modified. If it has been modified then this indicates
 * that the time has been updated and registered listeners must be notified.
 * The time file is checked once every second.
 * This thread function contains an infinate loop and will never exit.
 *
 * @param[in] arg - Unused parameter.
 */
static void* SYSTEMTIME_NotificationThread(void *arg)
{
    SYSTEM_STATUS       status;
    int                 rv;
    struct stat         stat_buf;
    time_t              file_modification_time = -1;
    uint32_t            slot;
    SYSTEMTIME_TIMEDATE systemtime;
    SYSTEMTIME_TIMEDATE local_time;
    SYSTEMALARM_ALARM_INFO alarm_info;
    SYSTEM_STATUS alarm_stat;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_NotificationThread");

    arg = arg; /* Intentional assignment */

    while(false == g_notification_thread_exit)
    {
        if (0 != pthread_mutex_lock(&f_systemtime_notification_mut))
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("pthread_mutex_lock() failed with errno %d", errno));
        }
        else
        {
            rv = stat(SYSTEMTIME_OFFSET_FILENAME, &stat_buf);
            if (rv != 0)
            {
                if (f_systemtime_time_file_created == true)
                {
                    DIAG_LOG_ERROR(f_time_logging_id, ("stat() failed with errno %d", errno));
                }
                else
                {
                    /* If the file does not exist yet then errno will be set to
                       ENOENT. Anything else is an error. */
                    if (ENOENT != errno)
                    {
                         DIAG_LOG_ERROR(f_time_logging_id, ("stat() failed with errno %d", errno));
                    }
                }
            }
            else
            {
                /* The time offset file exists */
                f_systemtime_time_file_created = true;

                if (file_modification_time != stat_buf.st_mtime)
                {

                    /* If the time file has just been created, leave a little
                       time for the contents to have been written */
                    if (-1 == file_modification_time)
                    {
                        (void)usleep(500000U);
                    }

                    /* The time file has been modified.
                       We will need to notify all registered listeners. */

                    /* Get the current time so we can pass it to the listeners */
                    status = SYSTEMTIME_GetTime(&systemtime);

                    if (SYSTEMTIME_STATUS_OK != status)
                    {
                        DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMTIME_GetTime()=0x%08x FAILED",status));
                    }
                    else
                    {
                        /* We call SYSTEMTIME_GetLocalTime just to be sure that
                           UTC time and local time are both set before calling
                           the listener function */
                        status = SYSTEMTIME_GetLocalTime(&local_time);
                        if (SYSTEMTIME_STATUS_OK != status)
                        {
                            if (SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE != status)
                            {
                                DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMTIME_GetLocalTime()=0x%08x FAILED", status));
                            }
                        }
                        else
                        {
                            /* Notify all registered listeners of the new time */
                            for (slot = 0u; slot < f_max_notifications; slot++)
                            {
                                if (NULL != f_systemtime_notification_data[slot].listener)
                                {
                                    /* Found a used slot - call the listener */
                                    f_systemtime_notification_data[slot].listener(systemtime,f_systemtime_notification_data[slot].user_tag);
                                }
                            }
                        }
                    }
                    file_modification_time = stat_buf.st_mtime;
                }
            }

            if (0 != pthread_mutex_unlock(&f_systemtime_notification_mut))
            {
                DIAG_LOG_ERROR(f_time_logging_id, ("pthread_mutex_unlock() failed with errno %d",errno));
            }
        }


        if((f_systemtime_timestamp_interval != 0U) &&
              (f_systemtime_time_set_notification == true) &&
                 (f_systemtime_alarm_set_notification == false))
        {
            /* set the alarm */
            alarm_info.alarm_data.rel_info.callback = SYSTEMTIME_TimeStampCallback;
            alarm_info.alarm_data.rel_info.user_data = (uint32_t)SYSTEMTIME_DUMMY_USER_DATA;
            alarm_info.alarm_data.rel_info.is_repeating = true;
            alarm_info.alarm_data.rel_info.timeout = f_systemtime_timestamp_interval * 1000U; /* Convert time to milliseconds */
            alarm_info.is_absolute = false;

            /* set the alarm */
            alarm_stat = SYSTEMALARM_Set(&alarm_info,&f_systemtime_alarm_handle);

            if(alarm_stat == SYSTEMALARM_STATUS_OK)
            {
                f_systemtime_alarm_set_notification = true;
            }
        }

        /* Sleep for 1 second before checking the file again */
        (void)sleep(1u);
    }

    return NULL;
}

/**
 * malloc function passed to SYSTEMUTIL for thread creation.
 *
 * @param[in] size.
 *
 * @return Address of malloc'd memory.
 */
static void *SYSTEMTIME_SystemUtil_ThreadMalloc(uint32_t size)
{
    DIAG_DECLARE_FUNCTION("SYSTEMTIME_SystemUtil_ThreadMalloc");
    DIAG_LOG_INFO(f_time_logging_id, ("size = %u", size));

    return MEMMAN_API_AllocStaticP(f_systemtime_memory_pool, size);
}


/**
 * free function passed to SYSTEMUTIL for thread destruction
 *
 * @param[in] ptr
 *
 * @return SYSTEM_STATUS
 */
static SYSTEM_STATUS SYSTEMTIME_SystemUtil_ThreadFree(void *ptr)
{
    return MEMMAN_API_FreeStaticP(f_systemtime_memory_pool, ptr);
}


/**
 * diag function passed to SYSTEMUTIL for thread related messages.
 *
 * @param[in] msg.
 *
 * @return 0
 */
static int SYSTEMTIME_SystemUtil_PrintMsg(char *msg)
{
    DIAG_DECLARE_FUNCTION("SYSTEMTIME_SystemUtil_PrintMsg");
    DIAG_LOG_INFO(f_time_logging_id, ("%s", msg));

    msg = msg; /* Intentional assignment */

    return 0;
}


/**
 * diag function passed to SYSTEMUTIL for thread related  error messages.
 *
 * @param[in] msg.
 *
 * @return 0
 */
static int SYSTEMTIME_SystemUtil_PrintError(char *msg)
{
    DIAG_DECLARE_FUNCTION("SYSTEMTIME_SystemUtil_PrintError");
    DIAG_LOG_ERROR(f_time_logging_id, ("%s", msg));

    msg = msg; /* Intentional assignment */

    return 0;
}


/** @brief Reads the SYSTEMTIME config file for the fields required to create a
  * memory pool.
  *
  * This function will read the SYSTEMTIME config file for the pool name
  * specified and read out the parameters required to create a memory
  * pool.
  *
  * @param[in] pool_name - The name of the pool for the component
  * @param[out] actual_pool_name - The actual pool name to be used
  * @param[in] actual_pool_name_len - The length of the buffer pointed to by
  *            actual_pool_name
  * @param[out] flags - The pool creation flags
  * @param[out] initial_size - The initial size of the pool
  * @param[out] chunk_size - The size the pool grows by if it need to
  * @param[out] max_size - The maximum size the pool is allowed to get to
  *
  * @return SYSTEMCONFIG_STATUS_OK if all parameters were read correctly,
  *         any other return value is an error
  */
static SYSTEM_STATUS SYSTEMTIME_ReadMemoryPoolConfig(char *pool_name,
                                                     char *actual_pool_name,
                                                     uint32_t actual_pool_name_len,
                                                     uint32_t *flags,
                                                     uint32_t *initial_size,
                                                     uint32_t *chunk_size,
                                                     uint32_t *max_size)
{
    char                            attribute_name[SYSTEMTIME_MEMORY_CONFIG_MAX_ATTRIBUTE_LEN];
    SYSTEMTIME_MEM_CONFIG_HELPER    pool_helper[SYSTEMTIME_MEM_CONFIG_HELPER_NUM_ELEMENTS];
    SYSTEMCONFIG_HANDLE             cfg_file_handle;
    int                             ii;
    SYSTEM_STATUS                   status = SYSTEMCONFIG_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_ReadMemoryPoolConfig()");

    pool_helper[0].value = flags;
    pool_helper[0].postfix = "_FLAGS";
    pool_helper[1].value = initial_size;
    pool_helper[1].postfix = "_INITIAL_SIZE";
    pool_helper[2].value = chunk_size;
    pool_helper[2].postfix = "_CHUNK_SIZE";
    pool_helper[3].value = max_size;
    pool_helper[3].postfix = "_MAX_SIZE";

    /* Read the configuration information from the config file */
    status = SYSTEMCONFIG_OpenFile(SYSTEMTIME_CONFIG_FILENAME, &cfg_file_handle);
    if (status != SYSTEMCONFIG_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMTIME config file could not be opened, status=0x%08x", status));
    }
    else
    {
        status = SYSTEMCONFIG_GetStringValue(cfg_file_handle,
                                             "MEMORY_CONFIGURATION",
                                             pool_name,
                                             &actual_pool_name_len,
                                             actual_pool_name);

        if (status != SYSTEMCONFIG_STATUS_OK)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMTIME config unable to get string value, status=0x%08x", status));
        }
        else
        {
            for(ii = 0;
                ((ii < (int)(sizeof(pool_helper) / sizeof(pool_helper[0]))) && (status == SYSTEMCONFIG_STATUS_OK));
                ii++)
            {
                (void)snprintf(attribute_name,
                               SYSTEMTIME_MEMORY_CONFIG_MAX_ATTRIBUTE_LEN,
                               "%s%s",
                               pool_name,
                               pool_helper[ii].postfix);

                status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                      "MEMORY_CONFIGURATION",
                                                      (const char *)attribute_name,
                                                      pool_helper[ii].value);
                if (status != SYSTEMCONFIG_STATUS_OK)
                {
                    DIAG_LOG_FATAL(f_time_logging_id,("SYSTEMTIME config unable to get string value %s, status=0x%08x", attribute_name, status));
                }
            }

            status = SYSTEMCONFIG_CloseFile(cfg_file_handle);
            if (status != SYSTEMCONFIG_STATUS_OK)
            {
                DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMTIME config file could not be closed, status=0x%08x", status));
            }
        }
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    return status;
}


/**
 * @brief Creates a memory pool based on the configuration file settings.
 *
 * @param[in] stack_size - Stack size as read from the configuration file.
 * @param[in] notification_data_size - Memory required to store listener notification data.
 *
 * @return SYSTEMTIME_STATUS_OK if the memory pool was created successfuly.
 * @return SYSTEMTIME_STATUS_INTERNAL_ERROR if the memory pool creation failed.
 */
static SYSTEM_STATUS SYSTEMTIME_CreateMemoryPool(uint32_t stack_size,
                                                 uint32_t notification_data_size)
{
    SYSTEM_STATUS   status = SYSTEMTIME_STATUS_INTERNAL_ERROR;
    uint32_t        memory_pool_flags = 0;
    uint32_t        memory_pool_initial_size = 0;
    uint32_t        memory_pool_grow_size = 0;
    uint32_t        memory_pool_max_size = 0;
    char            actual_pool_name[SYSTEMTIME_MAX_SUPPORTED_POOL_NAME_LEN];
    uint32_t        min_stack_size = 0;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_CreateMemoryPool");

    /* Dynamic memory is required for two purposes:
       1) The thread stack
       2) Storing notification listener details

       The memory pool initial size is calculated at runtime.
       The calculation is:

       S + (N x A) + 512

       where:
       S = Stack size
       N = Value in f_max_notifications (SYSTEMTIME_MAX_NOTIFICATIONS in config file)
       A = Size of struct that holds the notification listener details
           (SYSTEMTIME_REGISTERED_NOTIFICATION_DATA)

       Note that the stack size given above in
       SYSTEMTIME_NOTIFICATION_THREAD_STACKSIZE may not be the actual stack
       size as Fusion OS imposes a minimum stack size that is probably greater
       than this.

       The 512 bytes added on is to cover any overhead added by MEMMAN and
       SYSTEMUTIL. In practice they have required an addition 200 bytes (approx).
    */

    if (SYSTEMTIME_ReadMemoryPoolConfig("SYSTEMTIME_MEMORY",
                                        actual_pool_name,
                                        SYSTEMTIME_MAX_SUPPORTED_POOL_NAME_LEN,
                                        &memory_pool_flags,
                                        &memory_pool_initial_size, /* Ignored - value overwritten below */
                                        &memory_pool_grow_size,
                                        &memory_pool_max_size) != SYSTEMCONFIG_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMTIME_ReadMemoryPoolConfig() FAILED"));
    }
    else
    {
        /* Check the minimum stack size that Fusion OS allows. */
        min_stack_size = (uint32_t)sysconf(_SC_THREAD_STACK_MIN);

        /* Set our stack size either the value in the config file or the minimum
           allowed by Fusion OS (whichever is greater). */
        memory_pool_initial_size = (min_stack_size > stack_size) ? min_stack_size : stack_size;

        /* Add on the memory required by the notification listener details. */
        memory_pool_initial_size += notification_data_size;

        /* Add a reasonable number of bytes onto min_stack_size to accommodate
           any memory allocation overhead added by MEMMAN and SYSTEMUTIL_THR. */
        memory_pool_initial_size += 512u;

        /* Initialise the SYSTEMTIME memory.
         * Note that MEMMAN_Init() must have been called prior to this. Any
         * component that uses SYSTEMTIME notifications should have done this
         * already though.
         */
        status = MEMMAN_API_MemoryPoolCreateP(&f_systemtime_memory_pool,
                                                actual_pool_name,
                                                memory_pool_flags,
                                                NULL,
                                                memory_pool_initial_size,
                                                memory_pool_grow_size,
                                                memory_pool_max_size);
        if (( status != MEMMAN_API_STATUS_OK) && \
            ( status != MEMMAN_API_STATUS_POOL_EXISTS))
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("MEMMAN_API_MemoryPoolCreateP(f_systemtime_memory_pool) FAILED"));
            status = SYSTEMTIME_STATUS_FAILED;
        }
        else
        {
            status = SYSTEMTIME_STATUS_OK;
        }
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    return status;
}


/**
 * @brief Creates a SYSTEMUTIL Context needed for thread creation
 *
 * @return SYSTEMTIME_STATUS_OK if the context was created successfuly.
 * @return SYSTEMTIME_STATUS_INTERNAL_ERROR if the context creation failed.
 */
static SYSTEM_STATUS SYSTEMTIME_CreateSystemUtilContext(void)
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_INTERNAL_ERROR;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_CreateSystemUtilContext");

    /* Create the context object required by SYSTEMUTIL for thread creation */
    if (SYSTEMUTIL_CTX_ContextCreate(&f_systemtime_sysutil_context,
                                     SYSTEMTIME_SystemUtil_ThreadMalloc,
                                     SYSTEMTIME_SystemUtil_ThreadFree,
                                     SYSTEMTIME_SystemUtil_PrintMsg,
                                     SYSTEMTIME_SystemUtil_PrintError)
                                     != SYSTEMUTIL_STATUS_OK)
    {
         DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMUTIL_CTX_ContextCreate() Failed for f_systemtime_sysutil_context"));
    }
    else
    {
        status = SYSTEMTIME_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    return status;
}


/**
 * @brief Wrapper function for the SYSTEMUTIL thread creation API.
 *
 * @return SYSTEMTIME_STATUS_OK if the notification thread was created successfuly.
 * @return SYSTEMTIME_STATUS_INTERNAL_ERROR if the notification thread creation failed.
 */
static SYSTEM_STATUS SYSTEMTIME_CreateNotificationThread(void)
{
    SYSTEM_STATUS           status = SYSTEMTIME_STATUS_INTERNAL_ERROR;


    DIAG_DECLARE_FUNCTION("SYSTEMTIME_CreateThread");

    if (SYSTEMTIME_CreateSystemUtilContext() != SYSTEMTIME_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMTIME_CreateSystemUtilContext() FAILED!"));
    }
    else
    {
        status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&thread,
                                                              SYSTEMTIME_CONFIG_FILENAME,
                                                              "SYSTEMTIME_NOTIFICATION_THREAD");
        if ( status == SYSTEMUTIL_STATUS_OK)
        {
            status = SYSTEMUTIL_THR_SetDetachState( &thread,
                                                   SYSTEMUTIL_THR_STATE_JOINABLE );
            if( status == SYSTEMUTIL_STATUS_OK)
            {
               status = SYSTEMUTIL_THR_Create(&thread,
                                              "SYSTEMTIME_NOTIFICATION_THREAD",
                                               SYSTEMTIME_NotificationThread,
                                               NULL,
                                               f_systemtime_sysutil_context);
                if ( status == SYSTEMUTIL_STATUS_OK )
                {
                    DIAG_LOG_INFO(f_time_logging_id, ("Thread SYSTEMTIME_NOTIFICATION_THREAD successfully created"));
                    status = SYSTEMTIME_STATUS_OK;
                }
                else
                {
                    DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMUTIL_THR_Create(SYSTEMTIME_NOTIFICATION_THREAD) FAILED"));
                }
            }

        }
        else
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMUTIL_THR_InitThreadParamFromConfigFile(SYSTEMTIME_NOTIFICATION_THREAD) FAILED"));
        }
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    return status;
}


/**
 * @brief Add a notification listener to the notification array.
 *
 * Adds a notification listener and user tag to the notification array.
 *
 * @param[in] listener - The listener to be registered for time change notifications.
 * @param[in] user_tag - The tag value supplied by the registering function.
 *
 * @return SYSTEMTIME_STATUS_OK if listener successfuly added to notification array.
 * @return SYSTEMTIME_STATUS_INTERNAL_ERROR if failed to add listener to notification array.
 */
static SYSTEM_STATUS SYSTEMTIME_AddNotification(SYSTEMTIME_TIME_LISTENER listener,
                                                uint32_t user_tag)
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_INTERNAL_ERROR;
    uint32_t      slot;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_AddNotification");

    if (0u == f_systemtime_free_notification_slots)
    {
        DIAG_LOG_ERROR(f_time_logging_id, ("No more free notification slots"));
    }
    else
    {
        for (slot = 0u; slot < f_max_notifications; slot++)
        {
            if (NULL == f_systemtime_notification_data[slot].listener)
            {
                /* Found a free slot */
                f_systemtime_notification_data[slot].listener = listener;
                f_systemtime_notification_data[slot].user_tag = user_tag;

                f_systemtime_free_notification_slots--;

                status = SYSTEMTIME_STATUS_OK;
                break;
            }
        }
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    return status;
}


/**
 * @brief Removes a notification from the notification array.
 *
 * Searches for the supplied listener in the notification array. If it is found
 * then it is removed. An error is returned if it was not found.
 *
 * @param[in] listener - The listener to be removed, as supplied to the
 *                       function SYSTEMTIME_RegisterTimeListener()
 *
 * @return SYSTEMTIME_STATUS_OK If the listener was removed successfuly.
 * @return SYSTEMTIME_STATUS_INVALID_PARAM If the listener has not been registered.
 */
static SYSTEM_STATUS SYSTEMTIME_RemoveNotification(SYSTEMTIME_TIME_LISTENER listener)
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_INVALID_PARAM;
    uint32_t      slot;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_RemoveNotification");

    for (slot = 0u; slot < f_max_notifications; slot++)
    {
        if (listener == f_systemtime_notification_data[slot].listener)
        {
            /* Found the notification that needs to be removed */
            f_systemtime_notification_data[slot].listener = NULL;
            f_systemtime_notification_data[slot].user_tag = 0u;

            f_systemtime_free_notification_slots++;

            status = SYSTEMTIME_STATUS_OK;
            break;
        }
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    return status;
}


/**
 * @brief Initialise the SYSTEMTIME for time update notifications.
 *
 * This function must be called prior to calling any of the notification
 * registration functions.
 *
 * @return SYSTEMTIME_STATUS_OK Initialisation successful.
 * @return SYSTEMTIME_STATUS_INTERNAL_ERROR Initialisation failed.
 */
SYSTEM_STATUS SYSTEMTIME_InitNotifications(void)
{
    SYSTEM_STATUS       status = SYSTEMTIME_STATUS_INTERNAL_ERROR;
    SYSTEM_STATUS       sysconf_status;
    SYSTEMCONFIG_HANDLE cfg_file_handle;
    uint32_t            stack_size = 0u;
    uint32_t            sizeof_notification_data;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_InitNotifications");

    /* Read the config file to find the maximum number of notifications
       permitted and the thread stack size. */
    sysconf_status = SYSTEMCONFIG_OpenFile(SYSTEMTIME_CONFIG_FILENAME,
                                           &cfg_file_handle);
    if (SYSTEMCONFIG_STATUS_OK != sysconf_status)
    {
        DIAG_LOG_ERROR(f_time_logging_id, ("Could not open SYSTEMTIME config file, sysconf_status=0X%08x", sysconf_status));
    }
    else
    {
        sysconf_status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                      "SYSTEMTIME_CONFIGURATION",
                                                      "SYSTEMTIME_MAX_NOTIFICATIONS",
                                                      &f_max_notifications);
        if (sysconf_status != SYSTEMCONFIG_STATUS_OK)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMTIME config file could not be read (SYSTEMTIME_MAX_NOTIFICATIONS), sysconf_status=0X%08x", sysconf_status));
        }
        else
        {
            sysconf_status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                          "SYSTEMUTIL_THREAD",
                                                          "SYSTEMTIME_NOTIFICATION_THREAD_STACKSIZE",
                                                          &stack_size);
            if (sysconf_status != SYSTEMCONFIG_STATUS_OK)
            {
                DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMTIME config file could not be read (SYSTEMTIME_MAX_NOTIFICATIONS), sysconf_status=0X%08x", sysconf_status));
            }
            else
            {
                status = SYSTEMTIME_STATUS_OK;
            }
        }

        sysconf_status = SYSTEMCONFIG_CloseFile(cfg_file_handle);
        if (sysconf_status != SYSTEMCONFIG_STATUS_OK)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("Could not close SYSTEMTIME config file, sysconf_status=0X%08x", sysconf_status));
        }
    }

    /* If we have read the config file okay, then continue initialisation. */
    if (SYSTEMTIME_STATUS_OK == status)
    {
        f_systemtime_free_notification_slots = f_max_notifications;

        sizeof_notification_data = f_max_notifications * sizeof(SYSTEMTIME_REGISTERED_NOTIFICATION_DATA);

        status = MEMMAN_API_Init();
        if (status != MEMMAN_API_STATUS_OK)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("MEMMAN_API_Init()=0x%08x FAILED", status));
        }
        else if (SYSTEMTIME_STATUS_OK !=(status = SYSTEMTIME_CreateMemoryPool(stack_size, sizeof_notification_data)))
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMTIME_CreateMemoryPool()=0x%08x FAILED", status));
        }
        else
        {
            /* Allocate a block of memory to store the notification listener
               data. */
            f_systemtime_notification_data = MEMMAN_API_AllocStaticP(f_systemtime_memory_pool,
                                                                     sizeof_notification_data);
            /* Initlaise the notification data to 0.
               This has the primary effect of setting the listener pointers to
               NULL, indicating that the slot is unused. */
            memset((void *)f_systemtime_notification_data,
                   0,
                   (size_t)sizeof_notification_data);

            /* Create the notifications thread */
            status = SYSTEMTIME_CreateNotificationThread();
            if (SYSTEMTIME_STATUS_OK != status)
            {
                DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMTIME_CreateNotificationThread()=0x%08x FAILED", status));
            }
        }
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    return status;
}



/* ========================================================================== *
 *                           *** GLOBAL FUNCTIONS ***                         */

/** @link SYSTEMTIME_RegisterTimeListener SYSTEMTIME_RegisterTimeListener @endlink */
SYSTEM_STATUS SYSTEMTIME_RegisterTimeListener(SYSTEMTIME_TIME_LISTENER listener,
                                              uint32_t user_tag)
{
    SYSTEM_STATUS       status =  SYSTEMTIME_STATUS_OK;
    SYSTEMTIME_TIMEDATE systemtime;
    SYSTEMTIME_TIMEDATE local_time;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_RegisterTimeListener");

    if (listener == NULL)
    {

        status = SYSTEMTIME_STATUS_INVALID_PARAM;
    }
    else
    {
        if (0 != pthread_mutex_lock(&f_systemtime_notification_mut))
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("pthread_mutex_lock() failed with errno %d", errno));
        }
        else
            {
                if (SYSTEMTIME_STATUS_OK == status)
                {
                    /* Add the listener to the list of registered listeners */
                    status = SYSTEMTIME_AddNotification(listener, user_tag);

                    /* Does the time file already exist? */
                    if (true == f_systemtime_time_file_created)
                    {
                        status = SYSTEMTIME_GetTime(&systemtime);
                        if (SYSTEMTIME_STATUS_OK != status)
                        {
                            DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMTIME_GetTime()=0x%08x FAILED", status));
                        }
                        else
                        {
                            /* We call SYSTEMTIME_GetLocalTime just to be sure that
                               UTC time and local time are both set before calling
                               the listener function */
                            status = SYSTEMTIME_GetLocalTime(&local_time);
                            if (SYSTEMTIME_STATUS_OK != status)
                            {
                                if (SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE != status)
                                {
                                    DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMTIME_GetLocalTime()=0x%08x FAILED", status));
                                }
                            }
                            else
                            {
                                /* Notify the listener straight away of the time */
                                listener(systemtime, user_tag);
                            }
                        }
                    }
                 }

            if (0 != pthread_mutex_unlock(&f_systemtime_notification_mut))
            {
                DIAG_LOG_ERROR(f_time_logging_id, ("pthread_mutex_unlock() failed with errno %d", errno));
                status = SYSTEMTIME_STATUS_INTERNAL_ERROR;
            }
        }
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    return status;
}


/** @link SYSTEMTIME_UnregisterTimeListener SYSTEMTIME_UnregisterTimeListener @endlink */
SYSTEM_STATUS SYSTEMTIME_UnregisterTimeListener(SYSTEMTIME_TIME_LISTENER listener)
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_INTERNAL_ERROR;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_UnregisterTimeListener");

    if (listener == NULL)
    {
        status = SYSTEMTIME_STATUS_INVALID_PARAM;
    }
    else
    {
        if (0 != pthread_mutex_lock(&f_systemtime_notification_mut))
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("pthread_mutex_lock() failed with errno %d", errno));
        }
        else
        {
            status = SYSTEMTIME_RemoveNotification(listener);
            if (SYSTEMTIME_STATUS_OK != status)
            {
                DIAG_LOG_ERROR(f_time_logging_id, ("SYSTEMTIME_RemoveNotification()=0x%08x FAILED - Listener not registered", status));
            }

            if (0 != pthread_mutex_unlock(&f_systemtime_notification_mut))
            {
                DIAG_LOG_ERROR(f_time_logging_id, ("pthread_mutex_unlock() failed with errno %d", errno));
                status = SYSTEMTIME_STATUS_INTERNAL_ERROR;
            }
        }
    }

    DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    return status;
}

SYSTEM_STATUS SYSTEMTIME_TermNotifications(void)
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_INVALID_PARAM;
    void* thread_return;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_TermNotifications");

    /*Lock*/
    if (0 != pthread_mutex_lock(&f_systemtime_notification_mut))
    {
        DIAG_LOG_ERROR(f_time_logging_id, ("pthread_mutex_lock() failed with errno %d", errno));
    }

    f_max_notifications = 0U;
    (void)SYSTEMUTIL_THR_Join(&thread,&thread_return);
    (void)SYSTEMUTIL_CTX_ContextDestroy(f_systemtime_sysutil_context);
    f_systemtime_time_file_created = false;
    (void)MEMMAN_API_FreeStaticP(f_systemtime_memory_pool, f_systemtime_notification_data);
    (void)MEMMAN_API_MemoryPoolDestroyP(f_systemtime_memory_pool);

    /*UnLock*/
    if (0 != pthread_mutex_unlock(&f_systemtime_notification_mut))
    {
        DIAG_LOG_ERROR(f_time_logging_id, ("pthread_mutex_unlock() failed with errno %d", errno));
        status = SYSTEMTIME_STATUS_INTERNAL_ERROR;
    }

   DIAG_LOG_FN_EXIT(f_time_logging_id, status);
   return status;
}

