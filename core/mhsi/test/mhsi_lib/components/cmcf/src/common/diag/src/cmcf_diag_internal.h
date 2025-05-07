/*****************************************************************************
* Copyright (c) 2010  : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        	: DIAG
*  Task/Module Name    : CMCF
*  File Name           	: cmcf_diag_internal.h
*  Author              		: Devendar R
*  Originated          	: 10/05/2013
*
*  Description         	: DIAG internal defines for CMCF.
*
******************************************************************************/

#ifndef _CMCF_DIAG_INTERNALH_
#define _CMCF_DIAG_INTERNALH_

/*! \brief number of bits a byte */
#define CMCF_DIAG_BITS_IN_BYTE       (8U)

#define CMCF_DIAG_LOG_BUFFER_LENGTH      (256)
#define CMCF_DIAG_COMP_NAME_LENGTH       (4)
#define CMCF_DIAG_LOG_HEADER_LENGTH      (150)
#define CMCF_DIAG_XDBG_MAX_LEVELS        (16)
#define CMCF_DIAG_XDBG_MAX_LOG_COUNT     (10000)

/*!< \brief max components can fit in diag */
#ifndef CMCF_DIAG_LOG_MAX_COMPONENTS /* Increase this at project leavel if more CMC components added */
#define CMCF_DIAG_LOG_MAX_COMPONENTS    (30U)
#endif

/*#######################################*
 *#######       Structures     *#########*
 *#######################################*/
/*!< \brief structure to hold segment info */
typedef struct _DIAG_LOG_tSegment_t_
{
    uint8_t  component_id;
    uint32_t trace_levels;
} DIAG_LOG_tSegment_t;


/*#######################################*
 *#######       Functions Declarations     *#########*
 *#######################################*/

/******************************************************************************
 *  Function Name : CMCF_DiagLogGetSegmentById
 *****************************************************************************/
 /*!
 *  \brief         Get Segment by Id and return the index of the segment
 *
 *  param[in]      component_id - Identifier of the segment being examined
 *                      obtained by DIAG_LOG_RegisterTraceSegment() call.
 *  param[out]     diag_comp_index - component id matched index in global list
 *
 *  \return        Returns NULL or matched diag segment
 *
 *****************************************************************************/
DIAG_LOG_tSegment_t* CMCF_DiagLogGetSegmentById(uint8_t component_id, uint8_t *diag_comp_index);

/******************************************************************************
 *  Function Name : CMCF_DiagReset
 *****************************************************************************/
 /*!
 *  \brief         Reset the internal structures to default
 *
 *****************************************************************************/
void CMCF_DiagReset(void);

/******************************************************************************
*  Function Name : CMCF_DIAGRegisterCompXDebug
*****************************************************************************/
/*!
*  \brief		This is an interface API to register the components with
*				   XDEBUG module for logging the debugs into HDD
*
*  param[in]  comp_name - component name
*  param[in]  comp_id -  component identifier
*  param[in]  enabled,
*  param[in]  default_levels,
*  param[in]  version_string,
*  param[in]  unit_test_cb.
*  
*  \return		INVALID_PARAMETER or ILLEGAL_FEATURE or OK
*
*****************************************************************************/
STATUS CMCF_DIAGRegisterCompXDebug(const char *comp_name, uint8_t *comp_id, uint8_t enabled, uint32_t default_levels, const char *version_string, void *unit_test_cb);

/*******************************************************************************
 *
 *  Function Name : Cmcfsnprintf
 *  Description   : Copy the given string to alocated buffer
 *
 *  Parameters    : char *s      -> text to be copied
 *                : size_t n     -> max length of the buffer
 *                : const char *format, ...    -> variable number of arguments
 *
 *  Changes       : char *s
 *  Returns       : number of characters copied to the buffer
 *
 ******************************************************************************/
LONG Cmcfsnprintf(char *s, size_t n, const char *format, ...);

/*******************************************************************************
 *
 *  Function Name : Cmcfvsnprintf
 *  Description   : Copy the given string to alocated buffer
 *
 *  Parameters    : char *s      -> text to be copied
 *                : size_t n     -> max length of the buffer
 *                : const char *format   -> variable pointer to the input string
 *                : va_list args  ->pointer to the list of arguments
 *
 *  Changes       : char *s
 *  Returns       : number of characters copied to the buffer
 *
 ******************************************************************************/
LONG Cmcfvsnprintf(char *s, size_t n, const char *format, va_list ap);

#endif    /* _CMCF_DIAG_INTERNALH_ */

