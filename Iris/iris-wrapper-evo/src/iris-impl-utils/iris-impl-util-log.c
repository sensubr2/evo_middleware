
/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL-EVO
*  Task/Module Name    : IRIS-IMPL Utils
*  File Name           : iris-impl-util-log.c
*  Author              :
*  Originated          :
*
*  Description         : Implementation of IRIS-IMPL log
******************************************************************************/
/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
#define FORCE_INCLUDE_IRIS_IMPL_LOG
#include "iris-impl-util-log.h"
#undef FORCE_INCLUDE_IRIS_IMPL_LOG

#include "systemconfig.h"
#include "systemtime.h"
#include "systemutil_thread.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include<stdarg.h>
/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

/*If needed we can change this in Future*/
#define IRIS_IMPL_UTIL_LOG_MAX_COMPONENTS                  (10U)
#define IRIS_IMPL_UTIL_LOG_MAX_COMPONENT_NAME_LENGTH       (15U)
#define IRIS_IMPL_UTIL_LOG_DEFAULT_TRACE_LEVEL             (0U)
#define IRIS_IMPL_UTIL_INVALID_COMP_ID                     (0xFF)
#define IRIS_IMPL_UTIL_CMN_USERMSG_STRLEN 256

#ifdef SET_TIME_IN_KERNEL
#define IRIS_IMPL_UTIL_MONOTONIC_CLOCK CLOCK_MONOTONIC
#else
#define IRIS_IMPL_UTIL_MONOTONIC_CLOCK CLOCK_REALTIME
#endif

#define IRIS_IMPL_UTIL_LOG_CFG_FILE_NAME "irisImpl_diag.cfg"
#define IRIS_IMPL_UTIL_CFG_TRACE_INFO "TRACE_INFO"

#define IRIS_IMPL_UTIL_CFG_TRACE_BUFFER_LENGTH (30U)

/*! \brief get component ID of segment in global diag segment list */
#define IRIS_IMPL_UTIL_GET_COMPONENT_ID(segment_id)      (segment_id & 0x000000FFU)

/*! \brief get component Index of segment in global diag segment list */
#define IRIS_IMPL_UTIL_GET_COMPONENT_INDEX(segment_id)   segment_id-1


/*!< \brief structure to hold segment info */
typedef struct _IRIS_IMPL_UTIL_LOG_tSegment_t_
{
    uint32_t trace_levels;
    char comp_name[IRIS_IMPL_UTIL_LOG_MAX_COMPONENT_NAME_LENGTH];
    uint8_t  component_id;
} iris_impl_util_log_tSegment_t;


static iris_impl_util_log_tSegment_t f_diag_segment_info[IRIS_IMPL_UTIL_LOG_MAX_COMPONENTS];

#define IRIS_IMPL_UTIL_LOG_SET_COMPONENT_ID(diag_component_index, component_id_value)      (f_diag_segment_info[diag_component_index].component_id = component_id_value)

/*! \brief set trace level of segment in global diag segment list */
#define IRIS_IMPL_UTIL_LOG_SET_TRACE_LEVEL(diag_component_index, trace_level)              (f_diag_segment_info[diag_component_index].trace_levels = trace_level)

/*! \brief set trace level of segment in global diag segment list */
#define IRIS_IMPL_UTIL_LOG_INVALID_COMPONENT_NAME(diag_component_index)                    (f_diag_segment_info[diag_component_index].comp_name[0]= '\0')

/* Logs shall be mapped to printf */
#if defined(BUILD_TYPE_DEBUG)|| defined(BUILD_TYPE_RELEASE_DBG)
#define IRIS_IMPL_UTIL_PRINTF(args)   printf args
#else
#define IRIS_IMPL_UTIL_PRINTF(args)
#endif
#define GETTID()                  syscall (__NR_gettid)

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
static uint8_t g_diag_init_counter = 0U;
static bool g_initialised = false;
static char f_log_buffer[IRIS_IMPL_UTIL_CMN_USERMSG_STRLEN] = {0};
static SYSTEMCONFIG_HANDLE g_log_cfg_handle    = IRIS_IMPL_STATUS_INVALID_PARAM;
static SYSTEMUTIL_THR_Mutex_t g_log_init_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static SYSTEMUTIL_THR_Mutex_t g_log_mutex      = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */

static void iris_impl_util_DiagReset(void);
IRIS_IMPL_STATUS iris_impl_util_LOG_SetTraceSettings(IRIS_IMPL_LOG_uiSegmentId_t uiSegmentId,uint32_t uiTraceBitPattern);
static void iris_impl_util_GetTraceLevelFromConfig(const char *comp_name,uint32_t *trace_level);
static iris_impl_util_log_tSegment_t* iris_impl_util_DiagLogGetSegmentById(uint8_t component_id, uint8_t *diag_comp_index);

/* ========================================================================= */
/*                   IRIS-IMPL GLOBAL API FUNCTIONS                          */
/* ========================================================================= */


/******************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_LOG_Init
 *****************************************************************************/
 /*!
 *  \brief         Initialize Iris-impl log Util
 *
 *  \return        Returns the status of the request as IRIS_IMPL_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK Nothing to be done in evolution.
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_LOG_Init(void)
{
    (void)SYSTEMUTIL_THR_MutexLock(&g_log_init_mutex);

    if(0U == g_diag_init_counter)
    {
        if (IRIS_SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_Init()))
        {
            if(IRIS_SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_OpenFile(IRIS_IMPL_UTIL_LOG_CFG_FILE_NAME, &g_log_cfg_handle)))
            {
               g_initialised = true;
               g_diag_init_counter++;
               iris_impl_util_DiagReset();
            }
        }
    }
    else if(g_initialised == true)
    {
        ++g_diag_init_counter;
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&g_log_init_mutex);

    return (IRIS_IMPL_STATUS_OK);
}

/******************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_LOG_RegisterTraceSegment
 *****************************************************************************/
 /*!
 *  \brief         Register segment usig segemnt name provided and return
 *                      segment id
 *
 * \param[in]      pSegmentName - Pointer to a string containing the segment name.
 * \param[in]      uiSegmentLength - Length of the string in bytes, not
 *                      including the null terminator.(zero can be passed for
 *                      evolution)
 * \param[out]     SegmentId - Segment identifier returned .
 *
 *  \return        Returns the status of the request as IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - A new trace segment have been
 *                          registered. The client is able to output traces.
 *                      IRIS_IMPL_STATUS_FAILED        Registration failed.
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_LOG_RegisterTraceSegment(const char *pSegmentName,
                                            uint32_t uiSegmentLength,
                                            IRIS_IMPL_LOG_uiSegmentId_t * puiSegmentId)
{
    IRIS_IMPL_STATUS        return_status = IRIS_IMPL_STATUS_FAILED;
    iris_impl_util_log_tSegment_t*  diag_segment = NULL;
    uint32_t             trace_level = IRIS_IMPL_UTIL_LOG_DEFAULT_TRACE_LEVEL;
    uint8_t              diag_comp_index = 0U;
    uint8_t              component_id = IRIS_IMPL_UTIL_INVALID_COMP_ID;
    bool                 flag = false;

    (void)SYSTEMUTIL_THR_MutexLock(&g_log_init_mutex);

    do
    {
        if ((pSegmentName == NULL) || (puiSegmentId == NULL))
        {
            break;
        }

        /* Get a Free segment */
        diag_segment = iris_impl_util_DiagLogGetSegmentById(component_id,&diag_comp_index);

        if (diag_segment == NULL)
        {
            break;
        }

        diag_segment->component_id = diag_comp_index+1;

        *puiSegmentId   =  diag_segment->component_id;

        if((uiSegmentLength>0) && (uiSegmentLength< IRIS_IMPL_UTIL_LOG_MAX_COMPONENT_NAME_LENGTH))
        {
            strncpy(diag_segment->comp_name,pSegmentName,uiSegmentLength);

            diag_segment->comp_name[uiSegmentLength]='\0';

            iris_impl_util_GetTraceLevelFromConfig(pSegmentName, &trace_level);

            iris_impl_util_LOG_SetTraceSettings(*puiSegmentId, trace_level);

            return_status   = IRIS_IMPL_STATUS_OK;
            IRIS_IMPL_UTIL_PRINTF(("\nSegment Registered:%s :%d %d\n",
                            diag_segment->comp_name,
                            diag_segment->component_id,
                            diag_segment->trace_levels));
        }
        else
        {
            return_status   = IRIS_IMPL_STATUS_OK;
        }

    }while(flag);

    (void)SYSTEMUTIL_THR_MutexUnlock(&g_log_init_mutex);

    return return_status;
}

/******************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_LOG_UnregisterTraceSegment
 *****************************************************************************/
 /*!
 *  \brief         Remove an existing segment name from the database of registered client.
 *
 * \param[In]      uiSegmentId - Identifier of the segment being examined obtained by
 *                      IRIS_IMPL_UTIL_LOG_RegisterTraceSegment() call.
 *
 *  \return        Returns the status of the request as IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - no action take in evolution to
 *                      get failure
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_LOG_UnregisterTraceSegment(IRIS_IMPL_LOG_uiSegmentId_t uiSegmentId)
{
    uint8_t diag_component_index = (uint8_t)IRIS_IMPL_UTIL_GET_COMPONENT_INDEX(uiSegmentId);

    (void)SYSTEMUTIL_THR_MutexLock(&g_log_init_mutex);

    if(IRIS_IMPL_UTIL_LOG_MAX_COMPONENTS > diag_component_index)
    {
        /* Initialize to invalid component ID */
        IRIS_IMPL_UTIL_LOG_SET_COMPONENT_ID(diag_component_index, IRIS_IMPL_UTIL_INVALID_COMP_ID);
        /* Initialize to default trace level to o/p all debugs */
        IRIS_IMPL_UTIL_LOG_SET_TRACE_LEVEL(diag_component_index, IRIS_IMPL_UTIL_LOG_DEFAULT_TRACE_LEVEL);
        /* Initialise component name to invalid */
        IRIS_IMPL_UTIL_LOG_INVALID_COMPONENT_NAME(diag_component_index);
        IRIS_IMPL_UTIL_PRINTF(("\nSegment UnRegistered: Segment id:%d component index:%d %s :%d %d\n",
                        uiSegmentId, diag_component_index,
                        f_diag_segment_info[diag_component_index].comp_name,
                        f_diag_segment_info[diag_component_index].component_id,
                        f_diag_segment_info[diag_component_index].trace_levels));
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&g_log_init_mutex);

    return (IRIS_IMPL_STATUS_OK);
}

/******************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_LOG_Term
 *****************************************************************************/
 /*!
 *  \brief         Destroy all ressources needed by the client library
 *
 *  \return        Returns the status of the request as IRIS_IMPL_STATUS.
 *                    on success returns IRIS_IMPL_STATUS_OK
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_LOG_Term(void)
{
    IRIS_IMPL_STATUS return_status = IRIS_IMPL_STATUS_OK;

    (void)SYSTEMUTIL_THR_MutexLock(&g_log_init_mutex);

    if(g_diag_init_counter != 0)
    {
        g_diag_init_counter--;
    }
    if((g_initialised == true) && (g_diag_init_counter == 0))
    {
       if (!IRIS_SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_CloseFile(g_log_cfg_handle)))
       {
          IRIS_IMPL_UTIL_PRINTF(("\nSystem config CloseFile failed\n"));
          return_status = IRIS_IMPL_STATUS_INTERNAL_ERROR;
       }
       else if(!IRIS_SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_Term()))
       {
          IRIS_IMPL_UTIL_PRINTF(("\nSystem config Term failed\n"));
          return_status = IRIS_IMPL_STATUS_INTERNAL_ERROR;
       }
       else
       {
          iris_impl_util_DiagReset();
          g_initialised = false;
       }
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&g_log_init_mutex);

    return return_status;
}

/******************************************************************************
 *  Function Name : iris_impl_util_LOG_ValidTrace
 *****************************************************************************/
 /*!
 *  \brief         Find out whether the level if set for this component or not
 *
 * \param[in]      uiSegmentId - Segment identifier.
 * \param[in]      eLevel - Trace level.
 *
 *  \return        Returns the status of the request as bool.
 *                      TRUE - if valid trace is found
 *                      FALSE - if valid trace is not found
 *
 *****************************************************************************/
bool iris_impl_util_LOG_ValidTrace( IRIS_IMPL_LOG_uiSegmentId_t uiSegmentId,
                          IRIS_IMPL_CMN_eTraceLevel_t eLevel)
{
    /* Check and see that it is still within the right range */
    /* and then check that the trace pattern is enabled */
    /* Check independently the grouping and the detail levels */

    iris_impl_util_log_tSegment_t *diag_segment = NULL;
    uint32_t             trace_levels;
    uint8_t              diag_comp_index;
    uint8_t              component_id = (uint8_t)IRIS_IMPL_UTIL_GET_COMPONENT_ID(uiSegmentId);
    bool                 segment_found = false;

    /* Retrieve the index of the segment in the registry array */
    diag_segment = iris_impl_util_DiagLogGetSegmentById(component_id, &diag_comp_index);

    if(diag_segment != NULL)
    {
        trace_levels = diag_segment->trace_levels;

        /* Check trace levels */
        if((trace_levels & (uint32_t)eLevel))
        {
            segment_found = true;
        }
    }

    return (segment_found);
}

/******************************************************************************
 *  Function Name : iris_impl_util_DIAGDebug
 *****************************************************************************/
 /*!
 *  \brief         To print the log segment header
 *
 *  param[in]      uiSegmentId
 *  param[in]      trace_level
 *
 *  \return        void
 *
 *****************************************************************************/
void iris_impl_util_DIAGDebug(IRIS_IMPL_LOG_uiSegmentId_t uiSegmentId,char *file_name,
                     const char *func_name, uint32_t line,
                     const char* trace_level ,const char *msg, ...)
{
    struct timespec ts;
    char clockcalms[SYSTEMTIME_MILLI_STRING_BUFFER_SIZE] = {0};
    char thread_name_buf[16];
    iris_impl_util_log_tSegment_t *diagsegment = NULL;
    uint8_t              diag_comp_index;

    (void)SYSTEMUTIL_THR_MutexLock(&g_log_mutex);

    if (msg == NULL)
    {
       (void) snprintf(f_log_buffer, IRIS_IMPL_UTIL_CMN_USERMSG_STRLEN, "<null>");
    }
    else
    {
       va_list l;
       va_start(l, msg);
       (void) vsnprintf(f_log_buffer, IRIS_IMPL_UTIL_CMN_USERMSG_STRLEN, msg, l);
       va_end(l);
    }

    diagsegment = iris_impl_util_DiagLogGetSegmentById(uiSegmentId, &diag_comp_index);

    if(diagsegment == NULL)
    {
        (void)SYSTEMUTIL_THR_MutexUnlock(&g_log_mutex);
        IRIS_IMPL_UTIL_PRINTF(("\n Invalid Sgment \n"));
        return;
    }

    (void) clock_gettime(IRIS_IMPL_UTIL_MONOTONIC_CLOCK, &ts);

    if(!IRIS_SYSTEM_STATUS_IS_OK(SYSTEMTIME_GetClockCalenderStr(sizeof(clockcalms), clockcalms)))
    {
       snprintf(clockcalms,sizeof(clockcalms),"%s","00/00/0000 00:00:00:000");
    }

    (void) prctl(PR_GET_NAME, (unsigned long) thread_name_buf, 0, 0, 0);

    /*Used to print the function name, file name and line number.*/

    IRIS_IMPL_UTIL_PRINTF(("IRIS:(%.010lu.%.03lu) %s !%-6s !%-6s <P:0x%04x t:0x%04x T:%s M:%s F:%s L:%d> %s\n",
                    ts.tv_sec, (ts.tv_nsec / 1000000), clockcalms,
                    trace_level, diagsegment->comp_name,
                    getpid(), GETTID(), thread_name_buf,
                    file_name, func_name, line,
                    f_log_buffer));

    (void)SYSTEMUTIL_THR_MutexUnlock(&g_log_mutex);
}


/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */


/******************************************************************************
 *  Function Name : iris_impl_util_DiagReset
 *****************************************************************************/
 /*!
 *  \brief         Reset the internal structures to default
 *
 *****************************************************************************/
static void iris_impl_util_DiagReset(void)
{
    uint8_t diag_component_index;

    for(diag_component_index = 0U; diag_component_index < IRIS_IMPL_UTIL_LOG_MAX_COMPONENTS; diag_component_index++)
    {
        /* Initialize to invalid component ID */
        IRIS_IMPL_UTIL_LOG_SET_COMPONENT_ID(diag_component_index, IRIS_IMPL_UTIL_INVALID_COMP_ID);
        /* Initialize to default trace level to o/p all debugs */
        IRIS_IMPL_UTIL_LOG_SET_TRACE_LEVEL(diag_component_index, IRIS_IMPL_UTIL_LOG_DEFAULT_TRACE_LEVEL);
        /* Initialise component name to invalid */
        IRIS_IMPL_UTIL_LOG_INVALID_COMPONENT_NAME(diag_component_index);
    }
}

/******************************************************************************
 *  Function Name : iris_impl_util_DiagLogGetSegmentById
 *****************************************************************************/
 /*!
 *  \brief         Get Segment by Id and return the index of the segment
 *
 *  param[in]       component id to be searched
 *  param[out]     diag_comp_index - component id matched index in global list
 *
 *  \return        Returns NULL or matched diag segment
 *
 *****************************************************************************/
static iris_impl_util_log_tSegment_t* iris_impl_util_DiagLogGetSegmentById(uint8_t component_id, uint8_t *diag_comp_index)
{
    iris_impl_util_log_tSegment_t* diag_segment = NULL;
    uint8_t               diag_component_index;

    for(diag_component_index = 0U; diag_component_index < IRIS_IMPL_UTIL_LOG_MAX_COMPONENTS; diag_component_index++)
    {
        if(f_diag_segment_info[diag_component_index].component_id == component_id)
        {
            diag_segment = &(f_diag_segment_info[diag_component_index]);
            *diag_comp_index   = diag_component_index;
            break;
        }
    }

    return diag_segment;
}

/******************************************************************************
 *  Function Name : iris_impl_util_LOG_SetTraceSettings
 *****************************************************************************/
 /*!
 *  \brief         set tracelevel from config for the Iris component
 *
 *  param[in]      trace_level
 *
 *  \return        void
 *
 *****************************************************************************/
IRIS_IMPL_STATUS iris_impl_util_LOG_SetTraceSettings(IRIS_IMPL_LOG_uiSegmentId_t uiSegmentId,uint32_t uiTraceBitPattern)
{
    IRIS_IMPL_STATUS        return_status = IRIS_IMPL_STATUS_FAILED;
    uint8_t                diag_comp_index;
    iris_impl_util_log_tSegment_t* diag_segment = NULL;
    uint8_t               component_id = (uint8_t)IRIS_IMPL_UTIL_GET_COMPONENT_ID(uiSegmentId);

    diag_segment = iris_impl_util_DiagLogGetSegmentById(component_id, &diag_comp_index);

    if (NULL != diag_segment)
    {
        diag_segment->trace_levels = uiTraceBitPattern;
        IRIS_IMPL_UTIL_PRINTF(("\n Trace Level Overwritten for segmentid:%d Level:%d\n",
                        uiSegmentId, uiTraceBitPattern));
        return_status = IRIS_IMPL_STATUS_OK;
    }

    return return_status;
}

/******************************************************************************
 *  Function Name : iris_impl_util_GetTraceLevelFromConfig
 *****************************************************************************/
 /*!
 *  \brief         Get tracelevel from config for the Iris component
 *
 *  param[in]      trace_level
 *
 *  \return        void
 *
 *****************************************************************************/
static void iris_impl_util_GetTraceLevelFromConfig(const char *comp_name,uint32_t *trace_level)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    char trace_buffer[IRIS_IMPL_UTIL_CFG_TRACE_BUFFER_LENGTH] = {0};
    uint32_t trace_buffer_len = IRIS_IMPL_UTIL_CFG_TRACE_BUFFER_LENGTH;
    char ch;
    uint8_t trace_bufer_indx = 0;


    if(IRIS_IMPL_STATUS_INVALID_PARAM != g_log_cfg_handle)
    {
        status = SYSTEMCONFIG_GetStringValue(g_log_cfg_handle,
                                             IRIS_IMPL_UTIL_CFG_TRACE_INFO,
                                             comp_name,
                                             &trace_buffer_len,
                                             trace_buffer);

        if(IRIS_SYSTEM_STATUS_IS_OK(status))
        {
            *trace_level = 0;

            while((ch = trace_buffer[trace_bufer_indx]) && (trace_bufer_indx < trace_buffer_len))
            {
                switch(ch)
                {
                    case ',':
                    {
                        /* Ignore */
                        /* This is not added to default because unnecessarly error will be printed */
                    }
                    break;

                    case 'f':
                    case 'F':
                    {
                        *trace_level |= IRIS_IMPL_CMN_TRACE_FATAL;
                    }
                    break;

                    case 'e':
                    case 'E':
                    {
                        *trace_level |= IRIS_IMPL_CMN_TRACE_ERROR;
                    }
                    break;

                    case 'i':
                    case 'I':
                    {
                        *trace_level |= IRIS_IMPL_CMN_TRACE_INFO;
                    }
                    break;

                    case '<':
                    {
                        *trace_level |= IRIS_IMPL_CMN_TRACE_FN_ENTRY;
                    }
                    break;

                    case '>':
                    {
                        *trace_level |= IRIS_IMPL_CMN_TRACE_FN_EXIT;
                    }
                    break;

                    case '!':
                    {
                        *trace_level |= IRIS_IMPL_CMN_TRACE_EVENT;
                    }
                    break;

                    case 'p':
                    case 'P':
                    {
                        *trace_level |= IRIS_IMPL_CMN_TRACE_PARAMS;
                    }
                    break;

                    case 'r':
                    case 'R':
                    {
                        *trace_level |= IRIS_IMPL_CMN_TRACE_RETURN;
                    }
                    break;

                    case 'w':
                    case 'W':
                    {
                        *trace_level |= IRIS_IMPL_CMN_TRACE_WARN;
                    }
                    break;

                    case 'a':
                    case 'A':
                    {
                        *trace_level |= IRIS_IMPL_CMN_TRACE_ASSERT;
                    }
                    break;

                    case 'm':
                    case 'M':
                    {
                        *trace_level |= IRIS_IMPL_CMN_TRACE_MILESTONE;
                    }
                    break;

                    case '[':
                    {
                        *trace_level |= IRIS_IMPL_CMN_TRACE_API_ENTRY;
                    }
                    break;

                    case ']':
                    {
                        *trace_level |= IRIS_IMPL_CMN_TRACE_API_EXIT;
                    }
                    break;

                    case '(':
                    {
                        *trace_level |= IRIS_IMPL_CMN_TRACE_CB_ENTRY;
                    }
                    break;

                    case ')':
                    {
                        *trace_level |= IRIS_IMPL_CMN_TRACE_CB_EXIT;
                    }
                    break;

                    default:
                    {

                    }
                    break;
                }
                trace_bufer_indx++;
            }
        }
    }
}
