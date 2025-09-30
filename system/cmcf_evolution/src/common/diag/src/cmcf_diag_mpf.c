/*****************************************************************************
* Copyright (c) NDS Limited 2005
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
* Project Name     : MH Core
* Task/Module Name : Common Middleware Components Framework.
* File Name        : cmcf_diag_mpf.c
* Author           : Devendar Rao
* Originated       : 10th May 2013
*
* Description      : Diagnostics
*                    Enable traces, traces are output into standard output or
*                    routed via the Controller.
*
*
******************************************************************************/
	/* ANSI includes */
	/*lint -e129 -e745 -e578 -e10 -e101 -e132 */
#include <stdio.h>
#include <stdint.h>
#include <unistd.h>
#include <string.h>
#include <stdarg.h>
#include "stdbool.h"
#include <sys/time.h>
/*lint +e129 +e745 +e578 +e10 +e101 +e132 */

/* General includes */
#include "ucos.h"

/* Intramodule includes */
#include "diag_log.h"

/* Intermodule includes */
#include "coredbg.h"

#include "cmcf_diag_internal.h"

#define CMCF_DIAG_INVALID_PARAMETER       	27

/* Debug_levels */
uint8_t *CMCF_DIAG_XDBG_levels[CMCF_DIAG_XDBG_MAX_LEVELS] = {
                                             (uint8_t *)"FTL",     /* CMCF_DIAG_SEVERITY_FATAL          */
                                             (uint8_t *)"ERR",     /* CMCF_DIAG_SEVERITY_CRITICAL       */
                                             (uint8_t *)"WRN",     /* CMCF_DIAG_SEVERITY_WARNING        */
                                             (uint8_t *)"CTN",     /* CMCF_DIAG_SEVERITY_CAUTION        */
                                             (uint8_t *)"MIL",     /* CMCF_DIAG_SEVERITY_MILESTONE      */
                                             (uint8_t *)"LOW",     /* CMCF_DIAG_SEVERITY_LOW_REPORT     */
                                             (uint8_t *)"HI ",     /* CMCF_DIAG_SEVERITY_HIGH_REPORT    */
                                             (uint8_t *)"OLD",     /* CMCF_DIAG_SEVERITY_LEVEL_ALL_OLD  */
                                             (uint8_t *)"MSG",     /* CMCF_DIAG_SEVERITY_LEVEL_MSG      */
                                             (uint8_t *)"API",     /* CMCF_DIAG_SEVERITY_LEVEL_API      */
                                             (uint8_t *)"EVN"      /* CMCF_DIAG_SEVERITY_LEVEL_EVN      */
                                             };


/*#######################################*
 *#######   Global Variables    *########*
 *#######################################*/
/*!< \brief Process ID for debug messages */
uint32_t g_pid;

extern int g_diag_init_counter ;

/*#######################################*
 *#######       Structures     *#########*
 *#######################################*/
/*!< \ brief structure to hold registered component name and id  */
typedef struct _CMCF_DIAG_REGISTERED_COMP_
{
    uint8_t comp_id;
    uint8_t comp_name[CMCF_DIAG_COMP_NAME_LENGTH + 1];
} CMCF_DIAG_REGISTERED_COMP;

/*#######################################*
 *#######   Static Variables    *########*
 *#######################################*/
/*!< \brief total components registered with diag */
static uint8_t f_dbg_total_comps = 0;

static CMCF_DIAG_REGISTERED_COMP f_cmcf_registered_comp[CMCF_DIAG_LOG_MAX_COMPONENTS];

/*#######################################*
 *#######   Static Functions Declarations   *########*
 *#######################################*/
static STATUS CMCF_DIAGPrintDebug (uint8_t comp_id, uint32_t pid, char *file_name, char *func_name, uint32_t line, uint32_t flags, const char *format, ...);


/*#######################################*
 *#######   Global Functions Definitions   *########*
 *#######################################*/

#if defined(CMCF_ENABLE_XDEBUG_SUPPORT) || defined(DEBUG_STRINGS_TO_RS232)

 /******************************************************************************
  *  Function Name : DIAG_LOG_Init
  *****************************************************************************/
  /*!
  *  \brief 		Initialize all ressources needed by the client library.
  *
  *  \return		Returns the status of the request as SYSTEM_STATUS.
  * 				posssible values are
  * 				 SYSTEMSTRING_STATUS_OK Nothing to be done in evolution.
  *
  *****************************************************************************/
 SYSTEM_STATUS DIAG_LOG_Init(void)
 {
	 if(0U == g_diag_init_counter)
	 {
		 g_pid = getpid();
		 CMCF_DiagReset();
	 }
	 g_diag_init_counter++;

	 return (DIAG_LOG_STATUS_SUCCESS);
 }

 /******************************************************************************
  *  Function Name : DIAG_LOG_RegisterTraceSegment
  *****************************************************************************/
  /*!
  *  \brief 		Register segment usig segemnt name provided and return
  * 					 segment id
  *
  * \param[in]		pSegmentName - Pointer to a string containing the segment name.
  * \param[in]		uiSegmentLength - Length of the string in bytes, not
  * 					 including the null terminator.(zero can be passed for
  * 					 evolution)
  * \param[in]		ptRPCTable - NULL (not yet implemented).
  * \param[out] 	SegmentId - Segment identifier returned .
  *
  *  \return		Returns the status of the request as SYSTEM_STATUS.
  * 					 DIAG_LOG_STATUS_SUCCESS - A new trace segment have been
  * 						 registered. The client is able to output traces.
  * 					 DIAG_LOG_STATUS_FAILURE		Registration failed.
  *
  *****************************************************************************/
 SYSTEM_STATUS DIAG_LOG_RegisterTraceSegment(const char *pSegmentName,
											 uint32_t uiSegmentLength,
											 DIAG_CMN_tRPCTable_t * ptRPCTable,
											 DIAG_LOG_uiSegmentId_t * puiSegmentId)
 {
	 SYSTEM_STATUS		  return_status = DIAG_LOG_STATUS_FAILURE;
	 DIAG_LOG_tSegment_t* diag_segment = NULL;
	 DIAG_LOG_tSegment_t* diag_segment_existing = NULL;
	 uint8_t			  diag_comp_index = 0U;
	 STATUS 			  status = OK;
	 UBYTE				  component_id = INVALID_COMP_ID;
	 bool				  flag = false;

	  /* For MISRA compliance */
	 (void)uiSegmentLength;
	 (void)ptRPCTable;
	 do
	 {
		 if ((pSegmentName == NULL) || (puiSegmentId == NULL))
		 {
#ifdef CDI
			 printf("Invalid parameters pSegmentName 0x%X puiSegmentId 0x%X\n", pSegmentName, puiSegmentId);
#endif
			 break;
		 }

		 /* Get a Free segment */
		 diag_segment = CMCF_DiagLogGetSegmentById((uint8_t)component_id, &diag_comp_index);

		 DIAG_LOG_ASSERT_NOT_EQUAL(component_id,diag_segment,NULL);
		 if (diag_segment == NULL)
		 {
#ifdef CDI
			 printf("WARNING: No more segment available with DIAG %u: Increase at project Level\n", diag_comp_index);
#endif
			 break;
		 }

		 status = CMCF_DIAGRegisterCompXDebug(
								pSegmentName,
								&component_id,
								true,
								CORE_NORMAL_DBG,
								NULL,
								NULL);

		 if(OK == status)
		 {
			 diag_segment_existing = CMCF_DiagLogGetSegmentById((uint8_t)component_id, &diag_comp_index);

			 if(NULL == diag_segment_existing)
			 {
				 diag_segment->component_id = component_id;
#ifdef CDI
				 printf("DIAG Segment %s is registered with component ID 0x%X for First Time diag_comp_index 0x%X\n", pSegmentName, component_id, diag_comp_index);
#endif
			 }
			 else
			 {
#ifdef CDI
				 printf("Warning: DIAG Segment %s is registered with component ID 0x%X Again diag_comp_index 0x%X\n", pSegmentName, component_id, diag_comp_index);
#endif
			 }
		 /* Unique Segment Id is returned as
			  *
			  *-----------------------------------------------------------*
			  *31							 16 			 8			 0*
			  * 			 Unused 		 *	Array Index  *	 Comp Id  */
			 *puiSegmentId	 = (DIAG_LOG_uiSegmentId_t)((diag_comp_index << CMCF_DIAG_BITS_IN_BYTE) | component_id);
#ifdef CDI
			 printf("DIAG Segment %s is registered with component ID 0x%X\n", pSegmentName, *puiSegmentId);
#endif
			 return_status	 = DIAG_LOG_STATUS_SUCCESS;
		 }
		 else
		 {
#ifdef CDI
			 printf("DIAG Segment %s registeration failed %u\n", pSegmentName, status);
#endif
		 }
	 }while(flag);

	 return return_status;
 }

#else

 /******************************************************************************
  *  Function Name : DIAG_LOG_Init
  *****************************************************************************/
  /*!
  *  \brief 		Initialize all ressources needed by the client library.
  *
  *  \return		Returns the status of the request as SYSTEM_STATUS.
  * 				posssible values are
  * 				 SYSTEMSTRING_STATUS_OK Nothing to be done in evolution.
  *
  *****************************************************************************/
 SYSTEM_STATUS DIAG_LOG_Init(void)
 {
	 return (DIAG_LOG_STATUS_SUCCESS);
 }

/******************************************************************************
 *  Function Name : DIAG_LOG_RegisterTraceSegment
 *****************************************************************************/
 /*!
 *  \brief         Register segment usig segemnt name provided and return
 *                      segment id
 *
 *  \param[in]      pSegmentName - Pointer to a string containing the segment name.
 *  \param[in]      uiSegmentLength - Length of the string in bytes, not
 *                      including the null terminator.(zero can be passed for
 *                      evolution)
 *  \param[in]      ptRPCTable - NULL (not yet implemented).
 *  \param[out]     SegmentId - Segment identifier returned .
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                      DIAG_LOG_STATUS_SUCCESS - A new trace segment have been
 *                          registered. The client is able to output traces.
 *                      DIAG_LOG_STATUS_FAILURE        Registration failed.
 *
 *****************************************************************************/
SYSTEM_STATUS DIAG_LOG_RegisterTraceSegment(const char *pSegmentName,
                                            uint32_t uiSegmentLength,
                                            DIAG_CMN_tRPCTable_t * ptRPCTable,
                                            DIAG_LOG_uiSegmentId_t * puiSegmentId)
{
    (void)pSegmentName;
    (void)uiSegmentLength;
    (void)ptRPCTable;
    *puiSegmentId = DIAG_LOG_INVALID_SEGMENTID;
    return (DIAG_LOG_STATUS_SUCCESS);
}

#endif /*! (CMCF_ENABLE_XDEBUG_SUPPORT) || (DEBUG_STRINGS_TO_RS232) */

 /******************************************************************************
 *  Function Name : CMCF_DIAGRegisterCompXDebug
 *****************************************************************************/
 /*!
 *  \brief       This is an interface API to register the components with
 *                  XDEBUG module for logging the debugs into HDD
 *
 *  param[in]  comp_name - component name
 *  param[in]  comp_id -  component identifier
 *  param[in]  enabled,
 *  param[in]  default_levels,
 *  param[in]  version_string,
 *  param[in]  unit_test_cb.
 *
 *  \return      INVALID_PARAMETER or ILLEGAL_FEATURE or OK
 *
 *****************************************************************************/
STATUS CMCF_DIAGRegisterCompXDebug(const char *comp_name, uint8_t *comp_id, uint8_t enabled,
	uint32_t default_levels, const char *version_string, void *unit_test_cb)
{
    STATUS status = OK;

    if (NULL == comp_id)
    {
        status = CMCF_DIAG_INVALID_PARAMETER;
    }
    else if (NULL == comp_name)
    {
        status = CMCF_DIAG_INVALID_PARAMETER;
        *comp_id = INVALID_COMP_ID;
    }
    else
    {
#ifdef DEBUG_STRINGS_TO_RS232
        static uint8_t compid_loc;
        uint8_t index_loc = 0;
        BOOLEAN flag = FALSE;

        if(f_dbg_total_comps >= CMCF_DIAG_LOG_MAX_COMPONENTS)
        {
            status = NOT_OK;
        }
        else
        {
            if (strlen(comp_name) < CMCF_DIAG_COMP_NAME_LENGTH)
            {
                status = NOT_OK;
            }
            else
            {
                for (;(index_loc < f_dbg_total_comps);index_loc++)
                {
                    if(!strncmp(comp_name, (const char *) f_cmcf_registered_comp[index_loc].comp_name,
                        (size_t)CMCF_DIAG_COMP_NAME_LENGTH))
                    {
                        flag = TRUE;
                        break;
                    }
                }

                if (flag)
                {
                    /* Component is already registered */
                    *comp_id = index_loc;
                }
                else
                {
                    strncpy((char *) f_cmcf_registered_comp[f_dbg_total_comps].comp_name,
                        comp_name, CMCF_DIAG_COMP_NAME_LENGTH);
                     f_cmcf_registered_comp[f_dbg_total_comps].comp_name[CMCF_DIAG_COMP_NAME_LENGTH] = '\0';
                     f_cmcf_registered_comp[f_dbg_total_comps].comp_id = *comp_id = compid_loc++;
                    f_dbg_total_comps++;
                }
            }
        }

#else /* !DEBUG_STRINGS_TO_RS232 */
        status = ILLEGAL_FEATURE;
        *comp_id = INVALID_COMP_ID;
#endif /* DEBUG_STRINGS_TO_RS232 */
    }
    return status;
}

 /******************************************************************************
 *  Function Name : CMCF_DIAGDebug
 *****************************************************************************/
 /*!
 *  \brief         It formats the debug strings as per the XDEBUG standard
 *
 * param[in]    comp_id - component identifier
 * param[in] 	pid - process identifier
 * param[in]    file_name - name of debug file
 * param[in]    func_name - debug function name
 * param[in]    line - debug line number in debug file
 * param[in]    severity - WARNING/FATEL/SEVERE, etc
 * param[in]    msg - additional info to be displayed
 *
 *  \return        OK or NOT_OK
 *
 *****************************************************************************/
STATUS CMCF_DIAGDebug(uint8_t comp_id, uint32_t pid, char *file_name, char *func_name, uint32_t line, uint32_t severity, const char *msg, ...)
{
    STATUS status = OK;

#ifdef DEBUG_STRINGS_TO_RS232
    va_list argptr;
    char log_buffer[CMCF_DIAG_LOG_BUFFER_LENGTH] = {0};

    va_start(argptr, msg);
    (void)Cmcfvsnprintf(log_buffer, CMCF_DIAG_LOG_BUFFER_LENGTH, msg, argptr);
    va_end(argptr);

    status = CMCF_DIAGPrintDebug(comp_id, pid, file_name, func_name, line, severity, log_buffer);
#else /* ! DEBUG_STRINGS_TO_RS232 */
	status = NOT_OK;
#endif /* DEBUG_STRINGS_TO_RS232 */
    return status;
}

/*#######################################*
 *#######   Static Functions Definitions   *########*
 *#######################################*/

/******************************************************************************
*  Function Name : CMCF_DIAGPrintDebug
*****************************************************************************/
/*!
*  \brief         This function takes the formatted debug information and
*                  logs the same onto RS232 or HDD.
*
* param[in]    comp_id - component identifier
* param[in]    pid - process identifier
* param[in]    file_name - name of debug file
* param[in]    func_name - debug function name
* param[in]    line - debug line number in debug file
* param[in]    flags - WARNING/FATEL/SEVERE, etc
* param[in]    msg - additional info to be displayed
*
 *  \return        OK or NOT_OK
 *
 *****************************************************************************/
static STATUS CMCF_DIAGPrintDebug (uint8_t comp_id, uint32_t pid, char *file_name, char *func_name, uint32_t line, uint32_t flags, const char *format, ...)
{
    STATUS status = OK;

#ifdef DEBUG_STRINGS_TO_RS232
    char core_log_buffer[CMCF_DIAG_LOG_BUFFER_LENGTH]={0};
    uint16_t header_length = 0;
    uint8_t index_loc;
    BOOLEAN comp_found = FALSE;
    char *comp_name = NULL;
    struct timeval tv;

    for(index_loc = 0; index_loc < f_dbg_total_comps; index_loc++)
    {
        if( f_cmcf_registered_comp[index_loc].comp_id == comp_id)
        {
            comp_name = (char *) f_cmcf_registered_comp[index_loc].comp_name;
            comp_found = TRUE;
        }
    }
    if(comp_found)
    {
        if(!(flags & CORE_RAW_MSG_FLAG) && (comp_id != INVALID_COMP_ID))
        {
            uint32_t severity = (flags & 0x0000FFFF);
            static uint16_t msg_no;

	    /* Instead of APIGetOSTime() */
            gettimeofday (&tv, NULL);

            header_length = Cmcfsnprintf(core_log_buffer, CMCF_DIAG_LOG_BUFFER_LENGTH,
                "%04u NDS:(%d.%06d) !%s -%s <M: %s F: %s L: %u T: %d  P: %u>",
                msg_no, (int)tv.tv_sec, (int)tv.tv_usec, CMCF_DIAG_XDBG_levels[severity], comp_name, file_name,
                func_name, line, OSGetTaskID(), pid);

            msg_no += 1;
            if(msg_no == CMCF_DIAG_XDBG_MAX_LOG_COUNT)
            {
                msg_no = 0;
            }

            /* if the xdebug header string exceeds the size of CMCFDBG_LOG_HEADER_LENGTH, truncate it. Add a SPACE at the end */
            if (header_length > (CMCF_DIAG_LOG_HEADER_LENGTH - 1))
            {
                header_length = CMCF_DIAG_LOG_HEADER_LENGTH - 1;
            }
            core_log_buffer[header_length] = ' ';
            header_length += 1;
        }

        (void)Cmcfsnprintf(core_log_buffer + header_length, (CMCF_DIAG_LOG_BUFFER_LENGTH - header_length), "%s", format );
#ifdef PRINTF_SUPPORTED
        printf ("CORE_LOG_BUFFER: %s \n", core_log_buffer);
#endif
    }
    else
    {
        status = NOT_OK;
    }

#else /* !DEBUG_STRINGS_TO_RS232 */
    status = NOT_OK;
#endif /* DEBUG_STRINGS_TO_RS232 */

    return status;
}



