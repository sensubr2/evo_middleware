/*****************************************************************************
*  Copyright (c) 2015       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Threadpool_Util
*  Task/Module Name    : API Functions
*  File Name           : threadpool_api.h
*  Author              : Lokesh B
*  Originated          : 15-Apr-2015
*
*  Description         : This file provides the api's for threadpool utility.
*
******************************************************************************/

#ifndef __INC_API_THREADPOOL__
#define __INC_API_THREADPOOL__

#ifdef __cplusplus
extern  "C"
{
#endif

/*! @file threadpool_api.h
 *  @brief  API header file for Threadpool component.
 *
 * This file provides all the exposed data structures and interfaces.
 */

/*! @brief  - Component Name */
#define THREADPOOL_COMP_NAME            ("THREADPOOL_UTIL")

/*!
 *  @brief - BINXML Component ID
 */
#if !defined (THREADPOOL_COMP_ID)
#define THREADPOOL_COMP_ID              (0x00000053U) /*!< Defines the component ID for THREADPOOL */
#endif

#if defined (SYSTEM_MAKE_COMPONENT_STATUS)

/*! @brief Macro to generate error status. */
#define THREADPOOL_MAKE_COMPONENT_STATUS(COMP_COMP_ID, COMP_IF_ID, SEVERITY, STATUS) \
            SYSTEM_MAKE_COMPONENT_STATUS(COMP_COMP_ID, COMP_IF_ID, SEVERITY, STATUS)

#else

/*! @brief Macro to generate error status. */
#define THREADPOOL_MAKE_COMPONENT_STATUS(COMP_COMP_ID, COMP_IF_ID, SEVERITY, STATUS) \
                ((uint32_t)(((COMP_COMP_ID & (uint32_t)0x3FF) << 22) \
                | ((SEVERITY & (uint32_t)0x3) << 16) \
                | (((uint32_t)COMP_IF_ID & (uint32_t)0xF) << 12) \
                | (((uint32_t)STATUS & (uint32_t)0xFFF))))

#endif /* SYSTEM_MAKE_COMPONENT_STATUS */


/*!
 *  @brief  Various interface ID's of THREADPOOL.
 *          General Interface ID.
 */
#define THREADPOOL_IF_ID_GENERAL        (0x00000001U)

/*! @brief  Various severity level of THREADPOOL.
 *
 * Defines the severity to default values if not provided by middleware
 * header file.
 */
#if defined(SYSTEM_MAKE_COMPONENT_STATUS)
/*!  @brief  Severity level NONE */
#define THREADPOOL_SEVERITY_NONE        (SEVERITY_NONE)
/*! @brief  Severity level WARNING */
#define THREADPOOL_SEVERITY_WARNING     (SEVERITY_WARNING)
/*! @brief  Severity level SEVERE */
#define THREADPOOL_SEVERITY_SEVERE      (SEVERITY_SEVERE)
/*! @brief  Severity level FATAL */
#define THREADPOOL_SEVERITY_FATAL       (SEVERITY_FATAL)
#else
/*!  @brief  Severity level NONE */
#define THREADPOOL_SEVERITY_NONE        (0x00000000U)
/*! @brief  Severity level WARNING */
#define THREADPOOL_SEVERITY_WARNING     (0x00000001U)
/*! @brief  Severity level SEVERE */
#define THREADPOOL_SEVERITY_SEVERE      (0x00000002U)
/*! @brief  Severity level FATAL */
#define THREADPOOL_SEVERITY_FATAL       (0x00000003U)
#endif

/*! @{ */

/*! @brief  Maximum length of bytes for a pool name */
#define THREADPOOL_NAME_LENGTH          (64)

/*!
 *  @brief  Return status of the THREADPOOL requests.
 */
typedef uint32_t THREADPOOL_API_STATUS;

/*! @brief  Handle to the valid THREADPOOL. */
#ifdef ENABLE_LP64_SUPPORT
typedef void * THREADPOOL_API_POOLHANDLE;
#else
typedef uint32_t THREADPOOL_API_POOLHANDLE;
#endif /* ENABLE_LP64_SUPPORT */

/*! @brief Handle to the valid Job in a valid Threadpool */
typedef uint32_t THREADPOOL_API_JOB_HANDLE;

/*! @brief Handle to print the statistics of a Threadpool */
typedef void* THREADPOOL_STATS_TAG;

/*!
 *  @brief  Requested operation was successful.
 *          Except this value, all the other return values are warning
 *          or error.
 */
#define THREADPOOL_API_STATUS_OK \
         (THREADPOOL_MAKE_COMPONENT_STATUS(THREADPOOL_COMP_ID, THREADPOOL_IF_ID_GENERAL, \
            THREADPOOL_SEVERITY_NONE,  0U))

/*!
 *  @brief  There was an unknown error occurred while executing the request.
 */
#define THREADPOOL_API_STATUS_NOT_OK \
         (THREADPOOL_MAKE_COMPONENT_STATUS(THREADPOOL_COMP_ID, THREADPOOL_IF_ID_GENERAL, \
            THREADPOOL_SEVERITY_SEVERE, 1U))

/*! @brief  Various job priorities. */
typedef enum _THREADPOOL_JOB_PRIORITY {
    THREADPOOL_LOW_PRIORITY,
    THREADPOOL_MED_PRIORITY,
    THREADPOOL_HIGH_PRIORITY
} THREADPOOL_JOB_PRIORITY;

/*! @brief  Threadpool attributes to be set by the clients
 *          and passed as argument. Default value will
 *          be used if not set.
 */
typedef enum _THREADPOOL_ATTR_PARAMS_
{
    THREADPOOL_ATTR_MINTHREADS      = 0x00000001,
    THREADPOOL_ATTR_MAXTHREADS      = 0x00000002,
    THREADPOOL_ATTR_THREADPRIO      = 0x00000004,
    THREADPOOL_ATTR_STACKSIZE       = 0x00000008,
    THREADPOOL_ATTR_MAXIDLETIME     = 0x00000010,
    THREADPOOL_ATTR_JOBSPERTHREAD   = 0x00000020,
    THREADPOOL_ATTR_MAXJOBSTOTAL    = 0x00000040,
    THREADPOOL_ATTR_STARVATIONTIME  = 0x00000080
} THREADPOOL_ATTR_PARAMS;

/*! @brief  Threadpool attributes to be set by the clients
 *          if required. Else default attributes shall be used.
 */
typedef struct THREADPOOL_ATTR
{
    THREADPOOL_ATTR_PARAMS params;  /*!< parameters that are set*/
    int     minThreads;     /*!< ThreadPool will always maintain at least this many threads. */
    int     maxThreads;     /*!< ThreadPool will never have more than this number of threads. */
    int     threadprio;     /*!< Priority of the thread to be created */
    size_t  stackSize;      /*!< This is the minimum stack size allocated for each thread. */
    int     maxIdleTime;    /*!< This is the maximum time a thread will
                             *   remain idle before dying (in milliseconds). */
    int     jobsPerThread;  /*!< Jobs per thread to maintain. */
    int     maxJobsTotal;   /*!< Maximum number of jobs that can be queued totally. */
    int     starvationTime; /*!< the time a low priority or med priority job waits before getting
                             *   bumped up a priority (in milliseconds). */
} THREADPOOL_ATTR_t;

/*! @brief  Threadpool parameters to be set by the clients */
typedef struct _THREADPOOL_API_POOLPARAMS
{
    char                pool_name[THREADPOOL_NAME_LENGTH];  /*!< pool name */
    THREADPOOL_ATTR_t   *pool_attr;                         /*!< pool attributes,
                                                                 specify NULL for DEFAULT attributes */
    void *              (*mem_alloc) (size_t size);         /*!< malloc function to use by this threadpool */
    void                (*mem_free) (void*);                /*!< free function to be used */
} THREADPOOL_API_POOLPARAMS;

/*! Client function for executing the job. */
typedef void * (*THREADPOOL_JOB_FUNC) (void *arg);

/*! Function for freeing a thread argument. */
typedef void (*THREADPOOL_JOB_FREE_FUNC)(void *arg);

/*! @} */


/*! @ingroup api_functions
 * @{
 */

/*******************************************************************************
 *  Function Name : THREADPOOL_API_Init
 ******************************************************************************/
/*!
 * @brief           This interface is used to initialise threadpool component.
 *                  - Any DIAG component shall be initialised
 *                  - Any default CONFIG params shall be read
 *
 * @return          Returns the status of the request as #THREADPOOL_API_STATUS.
 *                  Possible values are
 *                      #THREADPOOL_API_STATUS_OK - Executed successfully.
 *                      #THREADPOOL_API_STATUS_NOT_OK - Unknown error occured.
 *
 * @pre             This interface must be called before using the other
 *                  interfaces.
 *
 * @post            Threadpool interfaces are ready for use.
 *
 ******************************************************************************/
THREADPOOL_API_STATUS THREADPOOL_API_Init (void);

/*******************************************************************************
 *  Function Name : THREADPOOL_API_Term
 ******************************************************************************/
/*!
 * @brief           This interface is used to terminate threadpool component.
 *
 * @return          Returns the status of the request as #THREADPOOL_API_STATUS.
 *                  Possible values are
 *                      #THREADPOOL_API_STATUS_OK - Executed successfully.
 *                      #THREADPOOL_API_STATUS_NOT_OK - Unknown error occured.
 *
 * @pre             Threadpool component is initialised.
 *
 * @post            Threadpool component is terminated.
 *
 ******************************************************************************/
THREADPOOL_API_STATUS THREADPOOL_API_Term (void);

/*******************************************************************************
 *  Function Name : THREADPOOL_API_CreatePool
 ******************************************************************************/
/*!
 * @brief           This interface is used to create a threadpool that is
 *                  requested by any client.
 *                  It's the client responsiblity to attach/provide valid memory
 *                  allocation api's.
 *
 * @param[in]       pool_params         - parameters related to pool that is
 *                                        being requested to be created.
 *
 * @param[out]      pool_handle         - A valid pool shall be created and
 *                                        pool_handle shall be used to perform
 *                                        all other jobs.
 *
 * @return          Returns the status of the request as #THREADPOOL_API_STATUS.
 *                  Possible values are
 *                      #THREADPOOL_API_STATUS_OK - Executed successfully.
 *                      #THREADPOOL_API_STATUS_NOT_OK - Unknown error occured.
 *
 * @pre             Threadpool component is initialised.
 *
 * @post            A valid pool will be initialised & created.
 *
 ******************************************************************************/
THREADPOOL_API_STATUS THREADPOOL_API_CreatePool (
                            THREADPOOL_API_POOLPARAMS   *pool_params,
                            THREADPOOL_API_POOLHANDLE   *pool_handle);

/*******************************************************************************
 *  Function Name : THREADPOOL_API_DestroyPool
 ******************************************************************************/
/*!
 * @brief           This interface is used to destroy a threadpool that is
 *                  already created.
 *
 * @param[in]       pool_handle         - A valid pool_handle.
 *
 * @param[out]      None
 *
 * @return          Returns the status of the request as #THREADPOOL_API_STATUS.
 *                  Possible values are
 *                      #THREADPOOL_API_STATUS_OK - Executed successfully.
 *                      #THREADPOOL_API_STATUS_NOT_OK - Unknown error occured.
 *
 * @pre             Threadpool component is initialised.
 *
 * @post            pool will be destroyed.
 *
 ******************************************************************************/
THREADPOOL_API_STATUS THREADPOOL_API_DestroyPool (
                            THREADPOOL_API_POOLHANDLE   pool_handle);

/*******************************************************************************
 *  Function Name : THREADPOOL_API_AddJob
 ******************************************************************************/
/*!
 * @brief           This interface is used to create a job in a valid threadpool.
 *                  Job will be run as soon as possible.
 *
 * @param[in]       pool_handle         - A valid pool_handle.
 *
 * @param[in]       priority            - Job priority, see #THREADPOOL_JOB_PRIORITY.
 *
 * @param[in]       start_func          - function to run, must be valid.
 *
 * @param[in]       arg                 - argument to pass to function.
 *
 * @param[in]       free_func           - free function to free the arg parameter,
 *                                        pass NULL if managed by client.
 *
 * @param[out]      job_handle          - a valid job_handle.
 *
 * @return          Returns the status of the request as #THREADPOOL_API_STATUS.
 *                  Possible values are
 *                      #THREADPOOL_API_STATUS_OK - Executed successfully.
 *                      #THREADPOOL_API_STATUS_NOT_OK - Unknown error occured.
 *
 * @pre             Threadpool component is initialised & a valid is created.
 *
 * @post            Job is created successfully.
 *
 ******************************************************************************/
THREADPOOL_API_STATUS THREADPOOL_API_AddJob (
                            THREADPOOL_API_POOLHANDLE   pool_handle,
                            THREADPOOL_JOB_PRIORITY     priority,
                            THREADPOOL_JOB_FUNC         start_func,
                            void                        *arg,
                            THREADPOOL_JOB_FREE_FUNC    free_func,
                            THREADPOOL_API_JOB_HANDLE   *job_handle);

/*******************************************************************************
 *  Function Name : THREADPOOL_API_RemoveJob
 ******************************************************************************/
/*!
 * @brief           This interface is used to remove a job from a valid threadpool.
 *                  Can only remove jobs which are not currently running.
 *
 * @param[in]       pool_handle         - A valid pool_handle.
 *
 * @param[in]       priority            - Job priority, see #THREADPOOL_JOB_PRIORITY.
 *
 * @param[in]       start_func          - function to run, must be valid.
 *
 * @param[in]       arg                 - argument to pass to function.
 *
 * @param[out]      None
 *
 * @return          Returns the status of the request as #THREADPOOL_API_STATUS.
 *                  Possible values are
 *                      #THREADPOOL_API_STATUS_OK - Executed successfully.
 *                      #THREADPOOL_API_STATUS_NOT_OK - Unknown error occured.
 *
 * @pre             Threadpool component is initialised & a valid is created.
 *
 * @post            Job is created successfully.
 *
 ******************************************************************************/
THREADPOOL_API_STATUS THREADPOOL_API_RemoveJob (
                            THREADPOOL_API_POOLHANDLE   pool_handle,
                            THREADPOOL_API_JOB_HANDLE   job_handle);

/*! @} */

#ifdef __cplusplus
}
#endif

#endif  /* __INC_API_THREADPOOL__ */

