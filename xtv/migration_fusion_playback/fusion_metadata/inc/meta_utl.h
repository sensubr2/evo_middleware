 /*===========================================================================*/
/** @mainpage  meta_utl.h -- Meta Manager utility definitions
 *
 * This file contains all definitions required for access to the Meta Manager
 * utilities, plus other definitions that are required by all files in the Meta
 * Manager.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 * @author Eric Goldstein
 *
 * @date 6-06-04
 *
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/

#ifndef META_UTL_H
#define META_UTL_H

/** @brief META_MAX_URL Define the maximum size (in bytes) of URL strings
*/
#define META_MAX_URL			200

#ifdef META_BUILD_MHA
#define	MHA_MAX_DIR_NAME						254		/*	MHA_MAX_DIR_NAME can not be defined with a value > 254.
															MHA_MAX_DIR_NAME is used in meta_clone for saving the greaDirName
															in the header struct.
															This variable is saved on the disk. In order to save it in
															msb format (the field type is STRUCT_FIELD_VAR_BASE),
															the first byte is used for storing the length of the string.
															Thus, when defining this variable we need to add one to MHA_MAX_DIR_NAME,
															making it total of 255 bytes --> Because STRUCT_FIELD_VAR_BASE is XUCHAR,
															we can't have a string longer than 255 bytes.. */
#endif

/*
  Define the debug format messages for the MDI.
  The macro FILE_NAME must be defined in each source file

  At most 8 parameters can be passed because of a limitation in XDEBUG.
*/

#if defined (META_BUILD_FUSION) || defined (META_BUILD_MHA)

#ifdef META_BUILD_MHA
#define SEGMENT_LOG_INFO MHAP_LOGS_INFO_MDI
#endif

#include "fusion_to_ivp_wrapper_debug.h"


typedef enum _XDEBUG_FUSION_META_FILE_ID {
    E_XDEBUG_FUSION_META_ALM_FILE_ID,
    E_XDEBUG_FUSION_META_AUD_FILE_ID,
    E_XDEBUG_FUSION_META_BUF_FILE_ID,
    E_XDEBUG_FUSION_META_CFG_FILE_ID,
    E_XDEBUG_FUSION_META_DAR_FILE_ID,
    E_XDEBUG_FUSION_META_FIL_FILE_ID,
    E_XDEBUG_FUSION_META_FS_FILE_ID,
    E_XDEBUG_FUSION_META_FS_XTVFS_FILE_ID,
    E_XDEBUG_FUSION_META_IDV_FILE_ID,
    E_XDEBUG_FUSION_META_IND_FILE_ID,
    E_XDEBUG_FUSION_META_IUP_FILE_ID,
    E_XDEBUG_FUSION_META_MAN_FILE_ID,
    E_XDEBUG_FUSION_META_MEM_FILE_ID,
    E_XDEBUG_FUSION_META_MFS_FILE_ID,
    E_XDEBUG_FUSION_META_MIT_FILE_ID,
    E_XDEBUG_FUSION_META_MST_FILE_ID,
    E_XDEBUG_FUSION_META_MW_FILE_ID,
    E_XDEBUG_FUSION_META_PARAMS_FILE_ID,
    E_XDEBUG_FUSION_META_PDL_FILE_ID,
    E_XDEBUG_FUSION_META_PDL_PRJ_FILE_ID,
    E_XDEBUG_FUSION_META_PMT_FILE_ID,
    E_XDEBUG_FUSION_META_PRP_FILE_ID,
    E_XDEBUG_FUSION_META_RPL_FILE_ID,
    E_XDEBUG_FUSION_META_RSP_FILE_ID,
    E_XDEBUG_FUSION_META_SRV_FILE_ID,
    E_XDEBUG_FUSION_META_SRV_PRJ_FILE_ID,
    E_XDEBUG_FUSION_META_STB_FILE_ID,
    E_XDEBUG_FUSION_META_SUP_FILE_ID,
    E_XDEBUG_FUSION_META_UTC_FILE_ID,
    E_XDEBUG_FUSION_META_UTL_FILE_ID,
    E_XDEBUG_FUSION_META_VAR_FILE_ID,
    E_XDEBUG_FUSION_MSM_INDEXER_FILE_ID,
    E_XDEBUG_FUSION_MSM_RASP_FILE_ID,
    E_XDEBUG_FUSION_META_EXPORT_FILE_ID
} XDEBUG_FUSION_META_FILE_ID;


/*
  Map meta define func to xdebug define func
*/
#define META_DEBUG_DEFINE_FUNC(fname)	XDEBUG_DEFINE_FUNC_INFO(fname)

#define META_PRINT_TRACE_0(text)                                        XDEBUG_TRACE1_0(text)
#define META_PRINT_TRACE_1(text, p1)                                    XDEBUG_TRACE1_1((text), (p1))
#define META_PRINT_TRACE_2(text, p1, p2)                                XDEBUG_TRACE1_2((text), (p1), (p2))
#define META_PRINT_TRACE_3(text, p1, p2, p3)                            XDEBUG_TRACE1_3((text), (p1), (p2), (p3))
#define META_PRINT_TRACE_4(text, p1, p2, p3, p4)                        XDEBUG_TRACE1_4((text), (p1), (p2), (p3), (p4))
#define META_PRINT_TRACE_5(text, p1, p2, p3, p4, p5)                    XDEBUG_TRACE1_5((text), (p1), (p2), (p3), (p4), (p5))
#define META_PRINT_TRACE_6(text, p1, p2, p3, p4, p5, p6)                XDEBUG_TRACE1_6((text), (p1), (p2), (p3), (p4), (p5), (p6))
#define META_PRINT_TRACE_7(text, p1, p2, p3, p4, p5, p6, p7)            XDEBUG_TRACE1_7((text), (p1), (p2), (p3), (p4), (p5), (p6), (p7))
#define META_PRINT_TRACE_8(text, p1, p2, p3, p4, p5, p6, p7, p8)        XDEBUG_TRACE1_8((text), (p1), (p2), (p3), (p4), (p5), (p6), (p7), (p8))


#define META_PRINT_DEBUG_0(text)									XDEBUG_TRACE1_0(text)
#define META_PRINT_DEBUG_1(text, p1)								XDEBUG_TRACE1_1((text), (p1))
#define META_PRINT_DEBUG_2(text, p1, p2)							XDEBUG_TRACE1_2((text), (p1), (p2))
#define META_PRINT_DEBUG_3(text, p1, p2, p3)						XDEBUG_TRACE1_3((text), (p1), (p2), (p3))
#define META_PRINT_DEBUG_4(text, p1, p2, p3, p4)					XDEBUG_TRACE1_4((text), (p1), (p2), (p3), (p4))
#define META_PRINT_DEBUG_5(text, p1, p2, p3, p4, p5)				XDEBUG_TRACE1_5((text), (p1), (p2), (p3), (p4), (p5))
#define META_PRINT_DEBUG_6(text, p1, p2, p3, p4, p5, p6)			XDEBUG_TRACE1_6((text), (p1), (p2), (p3), (p4), (p5), (p6))
#define META_PRINT_DEBUG_7(text, p1, p2, p3, p4, p5, p6, p7)		XDEBUG_TRACE1_7((text), (p1), (p2), (p3), (p4), (p5), (p6), (p7))
#define META_PRINT_DEBUG_8(text, p1, p2, p3, p4, p5, p6, p7, p8)	XDEBUG_TRACE1_8((text), (p1), (p2), (p3), (p4), (p5), (p6), (p7), (p8))


/*
  Map meta warn to xdebug warn
*/
#define META_PRINT_WARN_0(text)										XDEBUG_WARN1_0(text)
#define META_PRINT_WARN_1(text, p1)									XDEBUG_WARN1_1((text), (p1))
#define META_PRINT_WARN_2(text, p1, p2)								XDEBUG_WARN1_2((text), (p1), (p2))
#define META_PRINT_WARN_3(text, p1, p2, p3)							XDEBUG_WARN1_3((text), (p1), (p2), (p3))
#define META_PRINT_WARN_4(text, p1, p2, p3, p4)						XDEBUG_WARN1_4((text), (p1), (p2), (p3), (p4))
#define META_PRINT_WARN_5(text, p1, p2, p3, p4, p5)					XDEBUG_WARN1_5((text), (p1), (p2), (p3), (p4), (p5))
#define META_PRINT_WARN_6(text, p1, p2, p3, p4, p5, p6)				XDEBUG_WARN1_6((text), (p1), (p2), (p3), (p4), (p5), (p6))
#define META_PRINT_WARN_7(text, p1, p2, p3, p4, p5, p6, p7)			XDEBUG_WARN1_7((text), (p1), (p2), (p3), (p4), (p5), (p6), (p7))
#define META_PRINT_WARN_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		XDEBUG_WARN1_8((text), (p1), (p2), (p3), (p4), (p5), (p6), (p7), (p8))

/*
  Map meta error to xdebug err2
*/
#define META_PRINT_ERROR_0(text)									XDEBUG_ERR2_0(text)
#define META_PRINT_ERROR_1(text, p1)								XDEBUG_ERR2_1((text), (p1))
#define META_PRINT_ERROR_2(text, p1, p2)							XDEBUG_ERR2_2((text), (p1), (p2))
#define META_PRINT_ERROR_3(text, p1, p2, p3)						XDEBUG_ERR2_3((text), (p1), (p2), (p3))
#define META_PRINT_ERROR_4(text, p1, p2, p3, p4)					XDEBUG_ERR2_4((text), (p1), (p2), (p3), (p4))
#define META_PRINT_ERROR_5(text, p1, p2, p3, p4, p5)				XDEBUG_ERR2_5((text), (p1), (p2), (p3), (p4), (p5))
#define META_PRINT_ERROR_6(text, p1, p2, p3, p4, p5, p6)			XDEBUG_ERR2_6((text), (p1), (p2), (p3), (p4), (p5), (p6))
#define META_PRINT_ERROR_7(text, p1, p2, p3, p4, p5, p6, p7)		XDEBUG_ERR2_7((text), (p1), (p2), (p3), (p4), (p5), (p6), (p7))
#define META_PRINT_ERROR_8(text, p1, p2, p3, p4, p5, p6, p7, p8)	XDEBUG_ERR2_8((text), (p1), (p2), (p3), (p4), (p5), (p6), (p7), (p8))


/*
  Map meta fatal to xdebug err1
*/
#define META_PRINT_FATAL_0(text)									XDEBUG_ERR1_0(text)
#define META_PRINT_FATAL_1(text, p1)								XDEBUG_ERR1_1((text), (p1))
#define META_PRINT_FATAL_2(text, p1, p2)							XDEBUG_ERR1_2((text), (p1), (p2))
#define META_PRINT_FATAL_3(text, p1, p2, p3)						XDEBUG_ERR1_3((text), (p1), (p2), (p3))
#define META_PRINT_FATAL_4(text, p1, p2, p3, p4)					XDEBUG_ERR1_4((text), (p1), (p2), (p3), (p4))
#define META_PRINT_FATAL_5(text, p1, p2, p3, p4, p5)				XDEBUG_ERR1_5((text), (p1), (p2), (p3), (p4), (p5))
#define META_PRINT_FATAL_6(text, p1, p2, p3, p4, p5, p6)			XDEBUG_ERR1_6((text), (p1), (p2), (p3), (p4), (p5), (p6))
#define META_PRINT_FATAL_7(text, p1, p2, p3, p4, p5, p6, p7)		XDEBUG_ERR1_7((text), (p1), (p2), (p3), (p4), (p5), (p6), (p7))
#define META_PRINT_FATAL_8(text, p1, p2, p3, p4, p5, p6, p7, p8)	XDEBUG_ERR1_8((text), (p1), (p2), (p3), (p4), (p5), (p6), (p7), (p8))



/* goto macros*/
#define META_GO_IMMEDIATE()  goto META_EXIT_POINT
#define META_GO(expression) do { if ( ! (expression) ) {META_GO_IMMEDIATE();}} while(0)

#define META_GO_WARN_0(expression, text)										do { if (!(expression)) {META_PRINT_WARN_0(text); META_GO_IMMEDIATE();}} while(0)
#define META_GO_WARN_1(expression, text, p1)									do { if (!(expression)) {META_PRINT_WARN_1((text), (p1)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_WARN_2(expression, text, p1, p2)								do { if (!(expression)) {META_PRINT_WARN_2((text), (p1), (p2)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_WARN_3(expression, text, p1, p2, p3)							do { if (!(expression)) {META_PRINT_WARN_3((text), (p1), (p2), (p3)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_WARN_4(expression, text, p1, p2, p3, p4)						do { if (!(expression)) {META_PRINT_WARN_4((text), (p1), (p2), (p3), (p4)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_WARN_5(expression, text, p1, p2, p3, p4, p5)					do { if (!(expression)) {META_PRINT_WARN_5((text), (p1), (p2), (p3), (p4), (p5)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_WARN_6(expression, text, p1, p2, p3, p4, p5, p6)				do { if (!(expression)) {META_PRINT_WARN_6((text), (p1), (p2), (p3), (p4), (p5), (p6)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_WARN_7(expression, text, p1, p2, p3, p4, p5, p6, p7)			do { if (!(expression)) {META_PRINT_WARN_7((text), (p1), (p2), (p3), (p4), (p5), (p6), (p7)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_WARN_8(expression, text, p1, p2, p3, p4, p5, p6, p7, p8)		do { if (!(expression)) {META_PRINT_WARN_8((text), (p1), (p2), (p3), (p4), (p5), (p6), (p7), (p8)); META_GO_IMMEDIATE();}} while(0)

#define META_GO_ERROR_0(expression, text)										do { if (!(expression)) {META_PRINT_ERROR_0(text); META_GO_IMMEDIATE();}} while(0)
#define META_GO_ERROR_1(expression, text, p1)									do { if (!(expression)) {META_PRINT_ERROR_1((text), (p1)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_ERROR_2(expression, text, p1, p2)								do { if (!(expression)) {META_PRINT_ERROR_2((text), (p1), (p2)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_ERROR_3(expression, text, p1, p2, p3)							do { if (!(expression)) {META_PRINT_ERROR_3((text), (p1), (p2), (p3)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_ERROR_4(expression, text, p1, p2, p3, p4)						do { if (!(expression)) {META_PRINT_ERROR_4((text), (p1), (p2), (p3), (p4)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_ERROR_5(expression, text, p1, p2, p3, p4, p5)					do { if (!(expression)) {META_PRINT_ERROR_5((text), (p1), (p2), (p3), (p4), (p5)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_ERROR_6(expression, text, p1, p2, p3, p4, p5, p6)				do { if (!(expression)) {META_PRINT_ERROR_6((text), (p1), (p2), (p3), (p4), (p5), (p6)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_ERROR_7(expression, text, p1, p2, p3, p4, p5, p6, p7)			do { if (!(expression)) {META_PRINT_ERROR_7((text), (p1), (p2), (p3), (p4), (p5), (p6), (p7)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_ERROR_8(expression, text, p1, p2, p3, p4, p5, p6, p7, p8)		do { if (!(expression)) {META_PRINT_ERROR_8((text), (p1), (p2), (p3), (p4), (p5), (p6), (p7), (p8)); META_GO_IMMEDIATE();}} while(0)

#define META_GO_FATAL_0(expression, text)										do { if (!(expression)) {META_PRINT_FATAL_0(text); META_GO_IMMEDIATE();}} while(0)
#define META_GO_FATAL_1(expression, text, p1)									do { if (!(expression)) {META_PRINT_FATAL_1((text), (p1)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_FATAL_2(expression, text, p1, p2)								do { if (!(expression)) {META_PRINT_FATAL_2((text), (p1), (p2)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_FATAL_3(expression, text, p1, p2, p3)							do { if (!(expression)) {META_PRINT_FATAL_3((text), (p1), (p2), (p3)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_FATAL_4(expression, text, p1, p2, p3, p4)						do { if (!(expression)) {META_PRINT_FATAL_4((text), (p1), (p2), (p3), (p4)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_FATAL_5(expression, text, p1, p2, p3, p4, p5)					do { if (!(expression)) {META_PRINT_FATAL_5((text), (p1), (p2), (p3), (p4), (p5)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_FATAL_6(expression, text, p1, p2, p3, p4, p5, p6)				do { if (!(expression)) {META_PRINT_FATAL_6((text), (p1), (p2), (p3), (p4), (p5), (p6)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_FATAL_7(expression, text, p1, p2, p3, p4, p5, p6, p7)			do { if (!(expression)) {META_PRINT_FATAL_7((text), (p1), (p2), (p3), (p4), (p5), (p6), (p7)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_FATAL_8(expression, text, p1, p2, p3, p4, p5, p6, p7, p8)		do { if (!(expression)) {META_PRINT_FATAL_8((text), (p1), (p2), (p3), (p4), (p5), (p6), (p7), (p8)); META_GO_IMMEDIATE();}} while(0)

#define META_GO_SET(expression, status, newStatus) do { if (!(expression)) {(status)=(newStatus); META_GO_IMMEDIATE();}} while(0)

#define META_GO_SET_WARN_0(expression, status, newStatus, text)										do { if (!(expression)) {(status)=(newStatus); META_PRINT_WARN_0(text); META_GO_IMMEDIATE();}} while(0)
#define META_GO_SET_WARN_1(expression, status, newStatus, text, p1)									do { if (!(expression)) {(status)=(newStatus); META_PRINT_WARN_1((text), (p1)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_SET_WARN_2(expression, status, newStatus, text, p1, p2)								do { if (!(expression)) {(status)=(newStatus); META_PRINT_WARN_2((text), (p1), (p2)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_SET_WARN_3(expression, status, newStatus, text, p1, p2, p3)							do { if (!(expression)) {(status)=(newStatus); META_PRINT_WARN_3((text), (p1), (p2), (p3)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_SET_WARN_4(expression, status, newStatus, text, p1, p2, p3, p4)						do { if (!(expression)) {(status)=(newStatus); META_PRINT_WARN_4((text), (p1), (p2), (p3), (p4)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_SET_WARN_5(expression, status, newStatus, text, p1, p2, p3, p4, p5)					do { if (!(expression)) {(status)=(newStatus); META_PRINT_WARN_5((text), (p1), (p2), (p3), (p4), (p5)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_SET_WARN_6(expression, status, newStatus, text, p1, p2, p3, p4, p5, p6)				do { if (!(expression)) {(status)=(newStatus); META_PRINT_WARN_6((text), (p1), (p2), (p3), (p4), (p5), (p6)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_SET_WARN_7(expression, status, newStatus, text, p1, p2, p3, p4, p5, p6, p7)			do { if (!(expression)) {(status)=(newStatus); META_PRINT_WARN_7((text), (p1), (p2), (p3), (p4), (p5), (p6), (p7)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_SET_WARN_8(expression, status, newStatus, text, p1, p2, p3, p4, p5, p6, p7, p8)		do { if (!(expression)) {(status)=(newStatus); META_PRINT_WARN_8((text), (p1), (p2), (p3), (p4), (p5), (p6), (p7), (p8)); META_GO_IMMEDIATE();}} while(0)

#define META_GO_SET_ERROR_0(expression, status, newStatus, text)										do { if (!(expression)) {(status)=(newStatus); META_PRINT_ERROR_0(text); META_GO_IMMEDIATE();}} while(0)
#define META_GO_SET_ERROR_1(expression, status, newStatus, text, p1)									do { if (!(expression)) {(status)=(newStatus); META_PRINT_ERROR_1((text), (p1)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_SET_ERROR_2(expression, status, newStatus, text, p1, p2)								do { if (!(expression)) {(status)=(newStatus); META_PRINT_ERROR_2((text), (p1), (p2)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_SET_ERROR_3(expression, status, newStatus, text, p1, p2, p3)							do { if (!(expression)) {(status)=(newStatus); META_PRINT_ERROR_3((text), (p1), (p2), (p3)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_SET_ERROR_4(expression, status, newStatus, text, p1, p2, p3, p4)						do { if (!(expression)) {(status)=(newStatus); META_PRINT_ERROR_4((text), (p1), (p2), (p3), (p4)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_SET_ERROR_5(expression, status, newStatus, text, p1, p2, p3, p4, p5)					do { if (!(expression)) {(status)=(newStatus); META_PRINT_ERROR_5((text), (p1), (p2), (p3), (p4), (p5)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_SET_ERROR_6(expression, status, newStatus, text, p1, p2, p3, p4, p5, p6)				do { if (!(expression)) {(status)=(newStatus); META_PRINT_ERROR_6((text), (p1), (p2), (p3), (p4), (p5), (p6)); META_GO_IMMEDIATE();}} while(0)
#define META_GO_SET_ERROR_7(expression, status, newStatus, text, p1, p2, p3, p4, p5, p6, p7)			do { if (!(expression)) {(status)=(newStatus); META_PRINT_ERROR_7((text), (p1), (p2), (p3), (p4), (p5), (p6), (p7))); META_GO_IMMEDIATE();}} while(0)
#define META_GO_SET_ERROR_8(expression, status, newStatus, text, p1, p2, p3, p4, p5, p6, p7, p8)		do { if (!(expression)) {(status)=(newStatus); META_PRINT_ERROR_8((text), (p1), (p2), (p3), (p4), (p5), (p6), (p7), (p8)); META_GO_IMMEDIATE();}} while(0)

#endif /* META_BUILD_FUSION */



/*
  Define the debug format messages in the MDI for the RASP high.
  The file and line are received from the RASP high and thus there is no need
  to add them again.
  The macro FILE_NAME must be defined in each source file
*/
#ifndef META_NON_DEBUG
#define META_RASP_PRINT_0(level, text) MetaUtlPrintf(level, "RHI: " (text))
#define META_RASP_PRINT_1(level, text, p1) MetaUtlPrintf(level, "RHI: " (text), (p1))
#define META_RASP_PRINT_2(level, text, p1, p2) MetaUtlPrintf(level, "RHI: " (text), (p1),(p2))
#define META_RASP_PRINT_3(level, text, p1, p2, p3) MetaUtlPrintf(level, "RHI: " (text), (p1), (p2), (p3))
#define META_RASP_PRINT_4(level, text, p1, p2, p3, p4) MetaUtlPrintf(level, "RHI: " (text), (p1), (p2), (p3), (p4))
#define META_RASP_PRINT_5(level, text, p1, p2, p3, p4, p5) MetaUtlPrintf(level, "RHI: " (text), (p1), (p2), (p3), (p4), (p5))
#define META_RASP_PRINT_6(level, text, p1, p2, p3, p4, p5, p6) MetaUtlPrintf(level, "RHI: " (text), (p1), (p2), (p3), (p4), (p5), (p6))
#define META_RASP_PRINT_7(level, text, p1, p2, p3, p4, p5, p6, p7) MetaUtlPrintf(level, "RHI: " (text), (p1), (p2), (p3), (p4), (p5), (p6), (p7))
#define META_RASP_PRINT_8(level, text, p1, p2, p3, p4, p5, p6, p7, p8) MetaUtlPrintf(level, "RHI: " (text), (p1), (p2), (p3), (p4), (p5), (p6), (p7), (p8))
#define META_RASP_PRINT_9(level, text, p1, p2, p3, p4, p5, p6, p7, p8, p9) MetaUtlPrintf(level, "RHI: " (text), (p1), (p2), (p3), (p4), (p5), (p6), (p7), (p8), (p9))
#else
#define META_RASP_PRINT_0(level, text)
#define META_RASP_PRINT_1(level, text, p1)
#define META_RASP_PRINT_2(level, text, p1, p2)
#define META_RASP_PRINT_3(level, text, p1, p2, p3)
#define META_RASP_PRINT_4(level, text, p1, p2, p3, p4)
#define META_RASP_PRINT_5(level, text, p1, p2, p3, p4, p5)
#define META_RASP_PRINT_6(level, text, p1, p2, p3, p4, p5, p6)
#define META_RASP_PRINT_7(level, text, p1, p2, p3, p4, p5, p6, p7)
#define META_RASP_PRINT_8(level, text, p1, p2, p3, p4, p5, p6, p7, p8)
#define META_RASP_PRINT_9(level, text, p1, p2, p3, p4, p5, p6, p7, p8, p9)
#endif /* META_NON_DEBUG */

/*
  Define assert for
*/
#ifdef META_ASSERT_ENABLED
#define META_ASSERT {				\
						int a=5;	\
						printf("Go to break it %d\n", 1/(a-5));	\
					}
#else
#define META_ASSERT
#endif /* META_ASSERT_ENABLED */


#ifndef META_NON_DEBUG
#define META_PRINT_TO_SERIAL_AND_DISK_0(level, text) MetaUtlPrintToSerialAndDisk((level), "MDI: f=%s l=%d:" text, FILE_NAME, __LINE__)
#define META_PRINT_TO_SERIAL_AND_DISK_1(level, text, p1) MetaUtlPrintToSerialAndDisk((level), "MDI: f=%s l=%d:" text, FILE_NAME, __LINE__, (p1))
#else
#define META_PRINT_TO_SERIAL_AND_DISK_0(level, text)
#define META_PRINT_TO_SERIAL_AND_DISK_1(level, text, p1)
#endif

/** @brief the flush period for the automatic buffers' flushes in milliseconds
*/
#define META_FLUSH_PERIOD		15000
#define UNUSED_ARGUMENT(x) (void)(x)

/******************** TYPE DEFINITIONS ****************************************/

/** @brief Define types used by the Porting Layer, but which aren't defined in porting.h.
 */
typedef void			   *META_OS_SEMAPHORE;
typedef unsigned long		META_OS_PROCESS_HANDLE;

/** @brief define types that are used throughout the Metadata, but need not be exported
  to functions outside it.
 */
typedef	XULONG				META_BUFFER_OFF;	/*!< @brief offset within buffer	*/

typedef	XULONG				META_PID;			/*!< @brief MPEG-2 stream PID		*/
#define META_INVALID_PID	0xffffffff			/*!< @brief invalid PID value		*/

/** @brief Many "handles" are used by the Meta Manager.  For all of them, define
*	1)	an invalid or undefined handle; and
*	2)	the base handle value, for use in converting between handles and array
*		indices.
 */
#define META_NULL_HANDLE	0U
#define META_BASE_HANDLE	(META_NULL_HANDLE + 1U)

/** @brief The range of the master context handles is
*  META_BASE_HANDLE ... META_PLAY_BASE_HANDLE - 1.
*  The range of the play context handles is META_PLAY_BASE_HANDLE ... 0xffffffff
 */
#define META_PLAY_BASE_HANDLE		0x80000000U

/** @brief returns TRUE if the given context is a master context
 */
#define META_IS_MASTER_HANDLE(contextHandle) \
	(((contextHandle) >= META_BASE_HANDLE) && !(META_PLAY_BASE_HANDLE & (contextHandle)))

/** @brief returns TRUE if the given context is a play context
 */
#define META_IS_PLAY_HANDLE(contextHandle) 	(META_PLAY_BASE_HANDLE & (contextHandle))

/** @brief ensures that the given context handle is a master context, i.e. in the range
*  META_BASE_HANDLE ... META_PLAY_BASE_HANDLE - 1.
*  The do ... while(0) is for enabling the usage of the semicolon when calling
*  the macro
*  Note that the calling function must have already defined the variable
*  META_STATUS status
*  and it should be checked after calling this macro.
 */
#define META_ENSURE_MASTER(contextHandle) \
do \
{ \
	if(!META_IS_MASTER_HANDLE(contextHandle)) \
	{   \
		META_PRINT_ERROR_1(  \
			  "META_ENSURE_MASTER con 0x%lx: expected Master Handle given Play Handle", \
			   (contextHandle)); \
		(status) = META_FAIL_INVALID_CONTEXT; \
	}\
} while(0)

/** @brief ensures that the given context handle is a play context, i.e. in the range
*  META_PLAY_BASE_HANDLE ... 0xffffffff.
*  The do ... while(0) is for enabling the usage of the semicolon when calling
*  the macro
*  Note that the calling function must have already defined the variable
*  META_STATUS status
*  and it should be checked after calling this macro.
 */
#define META_ENSURE_PLAY(contextHandle)	\
do \
{ \
	if(!META_IS_PLAY_HANDLE(contextHandle)) \
	{   \
		META_PRINT_ERROR_1(  \
			  "META_ENSURE_PLAY con 0x%lx: expected Play Handle given Master Handle", \
			   (contextHandle)); \
		(status) = META_FAIL_INVALID_CONTEXT; \
	}\
} while(0)

/** @brief returns TRUE if the given META_ACTION_TYPE use files.
*	In BDL we don't create MDI files
*     In Live for Rasp sharing with recording, only at recording time the MDI files are created.
*/
#define META_ARE_FILES_USED_IN_REC(actionType) \
		(	((actionType) != META_ACTION_TYPE_BDL) \
		&&	((actionType) != META_ACTION_TYPE_LIVE_TO_HTTP))

#define META_IS_I_FRAME_DETECTION_USED_IN_REC(actionType) 	\
		(	((actionType) == META_ACTION_TYPE_RECORD)			\
		|| 	((actionType) == META_ACTION_TYPE_LIVE_TO_HTTP))


/* define Context modes as a bit mask, since a Context may be active in more than
*  one of these modes at a time.
 */

typedef unsigned int META_CONTEXT_MODES;

#define META_NULL_MODE		(META_CONTEXT_MODES)0U
#define META_RECORD_MODE	(META_CONTEXT_MODES)1U
#define META_PLAY_MODE		(META_CONTEXT_MODES)2U
#define META_LIVE_MODE		(META_CONTEXT_MODES)4U

/* define action type to distinguish between those types in functions
*   that have different implementation for different action types.
 */
typedef unsigned int META_ACTION_TYPE;

#define META_ACTION_TYPE_UNDEF		(META_ACTION_TYPE)0U	/* undefined action type */
#define META_ACTION_TYPE_RECORD		(META_ACTION_TYPE)1U	/* record action type */
#define META_ACTION_TYPE_PLAYBACK	(META_ACTION_TYPE)2U	/* playback action type */
#define META_ACTION_TYPE_PDL		(META_ACTION_TYPE)4U	/* progressive download
												action type */
#define META_ACTION_TYPE_GC			(META_ACTION_TYPE)8U	/* garbage collection
												action type */
#define META_ACTION_TYPE_BDL        (META_ACTION_TYPE)16U	/*!< @brief broadcast download action type */
#define META_ACTION_TYPE_CLEAR_PLAYBACK	(META_ACTION_TYPE)32U
												/* substitusion /clear playback action type */
#define META_ACTION_TYPE_GENERAL	(META_ACTION_TYPE)64U	/* conversion (minimal play) */
#define META_ACTION_TYPE_LIVE_TO_HTTP (META_ACTION_TYPE)128U  /* live to http type */

#define META_ACTION_TYPE_LAST		(META_ACTION_TYPE)256U	   /* Last value */

/* the active operation indicate that an operation is occurred, it used mainly to avoid performing two operation that can damage each other.
e.g. truncate that start during export, may damage the export (it can cased the export copied files to be inconsistent) */
#define META_ACTIVE_OPERATION_TYPE_UNDEF		(unsigned int)0U	/* undefined action type */
#define META_ACTIVE_OPERATION_TYPE_RECORDING	(unsigned int)1U	/* active recording the files are open for recording
																(this will not be set for just GC or just truncate) */
#define META_ACTIVE_OPERATION_TYPE_REFRESH		(unsigned int)2U	/* refresh mblock */
#define META_ACTIVE_OPERATION_TYPE_FLUSH		(unsigned int)4U	/* priodic flush */
#define META_ACTIVE_OPERATION_TYPE_GC			(unsigned int)8U	/* externally triggered GC */
#define META_ACTIVE_OPERATION_TYPE_TRUNCATE		(unsigned int)16U	/* undefined action type */
#define META_ACTIVE_OPERATION_TYPE_EXPORT		(unsigned int)32U	/* export (shared planner) */
#define META_ACTIVE_OPERATION_TYPE_LAST			(unsigned int)64U	/* Last value */

/** @defgroup enums Enumerations
*
* @{
*/

/** @brief Define the memory connection types.
The memory is related to one of these connection type
*/
/* 	Due to compilation problems (in include files) this enum was
	moved from meta_mem.h to meta_utl.h	*/
typedef enum _META_MEMORY_CONNECTION_TYPE
{
	META_MEMORY_CONNECTION_TYPE_INVALID = 0,
	META_MEMORY_CONNECTION_TYPE_MASTER_OF_RECORD,
	META_MEMORY_CONNECTION_TYPE_MASTER_OF_GC,		/* real gc (but not gc that is part of record) */
	META_MEMORY_CONNECTION_TYPE_MASTER_OF_IMPORT,	/* PDL */
	META_MEMORY_CONNECTION_TYPE_MASTER_OF_GENERAL,	/* master of minimal play for conversion (time to byte)*/
	META_MEMORY_CONNECTION_TYPE_MASTER_OF_PLAYBACK,
	META_MEMORY_CONNECTION_TYPE_MASTER_OF_CLEAR_PLAYBACK,
	META_MEMORY_CONNECTION_TYPE_PLAY_OF_RECORD,
	META_MEMORY_CONNECTION_TYPE_PLAY_OF_GC,
	META_MEMORY_CONNECTION_TYPE_PLAY_OF_IMPORT,
	META_MEMORY_CONNECTION_TYPE_PLAY_OF_GENERAL,  	/* minimal play for conversion (time to byte)*/
	META_MEMORY_CONNECTION_TYPE_PLAY_OF_PLAYBACK,
	META_MEMORY_CONNECTION_TYPE_PLAY_OF_CLEAR_PLAYBACK,
	META_MEMORY_CONNECTION_TYPE_SHARED, 			/* shared memory, memory that is used for more than one connection
													   e.g. refresh resources that shared between all the recordings */
	META_MEMORY_CONNECTION_TYPE_NO_MEMORY_USED, 	/* e.g bdl */
	META_MEMORY_CONNECTION_TYPE_LAST,
} META_MEMORY_CONNECTION_TYPE;


typedef enum _META_CONTEXT_STATE
{
	META_STATE_INVALID = 0,	/* invalid state */
	META_STATE_OPEN,
	META_STATE_PREPARE,
	META_STATE_PREPARE_FREE_WAITING,
	META_STATE_PREPARE_FINISHED,
	META_STATE_RUN,
	META_STATE_RUN_STOP_WAITING,
	META_STATE_RUN_FINISHED,
	META_STATE_RUNNING,  /* logical state, for errors during record/play */
	META_STATE_STOP,
	META_STATE_FREE,
	META_STATE_CLOSE,	/* this state is not used */
	META_STATE_LAST
} META_CONTEXT_STATE;


/** @brief define the current position of playback according to GC hole
*/
typedef enum _META_GC_PLAY_POSITION
{
	META_GC_PLAY_POSITION_UNDEF	= 0,	/*!< @brief play position */
	META_GC_PLAY_POSITION_BEFORE_GC,		/*!< @brief play position is before the GC hole*/
	META_GC_PLAY_POSITION_AFTER_GC,		/*!< @brief play position is before the GC hole */
	META_GC_PLAY_POSITION_LAST				/*!< @brief Last value*/
} META_GC_PLAY_POSITION;


typedef enum _META_PREPARE_ACTIVITY
{
	META_PREPARE_ACTIVITY_UNDEF = 0,			/*!< @brief undefined prepare activity */
	META_PREPARE_ACTIVITY_OPEN_INDEX_FILES ,		/*!< @brief open the indexing files */
	META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP,	/*!< @brief open and configure the rasp */
	META_PREPARE_ACTIVITY_LAST					/*!< @brief Last value*/
} META_PREPARE_ACTIVITY;

/** @}
    * End of group belonging
    */

/** @brief define a type that is a given Context's offset with an array of
*  META_MAX_CONTEXTS elements.  Such an offset may be used with the Meta Manager.
*/
typedef	XUCHAR				META_CONTEXT_OFF;

/** @brief define a buffer for MetaUtlXi64ToHex to store an ASCII hex string.  Its length
*  must be consistent with the format string in the function.
 */
#define META_HEX64_LENGTH 20
typedef char				META_HEX64[META_HEX64_LENGTH];

/** @brief define a buffer for a (null-terminated) url
 */
typedef char		META_URL[META_MAX_URL];

/** @brief define a buffer for the (null-terminated) peer address on the network.
 */
typedef char		META_NET_PEER_ADDRESS[META_MAX_URL];

/** @brief define a buffer for the (null-terminated) network activity.
 */
typedef char		META_NET_ACTIVITY[META_MAX_URL];

 /*!< @addtogroup enums Enumerations
   *  @{
   */

/** @brief Define the different files that will be opened for Metadata Variables, and
  also the ones that will have buffers for windowing into them.
 */
typedef enum _META_CONTEXT_FILE
{
	META_INDEX_FILE,					/*!< @brief  */
	META_VALUES_FILE,					/*!< @brief  */
	META_ASSIGNMENTS_FILE,				/*!< @brief  */
	META_DESC_FILE,						/*!< @brief  */
	META_VALUES2_FILE,					/*!< @brief  */
	META_ASSIGNMENTS2_FILE,				/*!< @brief  */
	META_DESC2_FILE,					/*!< @brief  */
	META_DESC3_FILE,					/*!< @brief  */
	META_MIT_INDEX_FILE,				/*!< @brief  */
	META_MIT_ASSIGN_FILE,				/*!< @brief  */
	META_MIT_INDEX2_FILE,				/*!< @brief  */
	META_MIT_INDEX3_FILE,				/*!< @brief  */
	META_MIT_ASSIGN2_FILE,				/*!< @brief  */
	META_MIT_ASSIGN3_FILE,				/*!< @brief  */
	META_NUM_CONTEXT_BUFFERS			/*!< @brief  */
} META_CONTEXT_FILE;


typedef enum _META_PLAYBACK_TYPE
{
	META_PLAYBACK_INVALID = 0,			/*!< @brief  */
	META_PLAYBACK_STANDALONE,			/*!< @brief  */
	META_PLAYBACK_SERVER,				/*!< @brief  */
	META_PLAYBACK_CLIENT				/*!< @brief  */
} META_PLAYBACK_TYPE;

/*! @} */

/** @brief Define a macro to map a buffer type to its primary or secondary file number.
*	buffer	- a META_CONTEXT_FILE value < META_NUM_CONTEXT_BUFFERS
*	primary	- True for primary file, False for secondary
*  Also define a macro for the maximum number of files per Context.
 */
#define META_BUFFER_FILE_NUM(buffer,primary)	(((buffer) * 2) + (unsigned int)(!(primary)))
#define META_NUM_CONTEXT_FILES					(META_NUM_CONTEXT_BUFFERS * 2)

/** @defgroup structs Structs
 *
 * @{
 */

/** @brief define a field in a structure: a handle (identifier) for the field, along with
*  its size and byte offset within the structure.  This is used for converting a
*  structure to and from MSB format by the functions declared below.
 */
typedef struct _STRUCT_FIELD_DESC
{
	XUCHAR					fieldHandle;	/*!< @brief identifies field in structure */
	XUCHAR					fieldLength;	/*!< @briefnumber of bytes in field */
	XUSHORT					fieldOffset;	/*!< @brief -> field within structure */
} STRUCT_FIELD_DESC;

/** @}
    * End of group belonging
 */

 /*!< @addtogroup enums Enumerations
   *  @{
   */

/** @brief define field types, which are stored in the 2 most significant bits of the
*  handle.
*	- Required integer, which must be recognized by MetaUtlMsbToStruct;
*	- Optional integer, which need not be recognized;
*	- Optional-if-zero integer, which need not be recognized if value is 0;
*	- Variable-length byte string, which need not be recognized.
*  For each type, define a base value for its fields' handles.
*/
typedef XUCHAR STRUCT_FIELD;

#define	STRUCT_FIELD_TYPE_REQ			0x00U				/*!< @brief  */
#define	STRUCT_FIELD_INT_BASE			0x01U				/*!< @brief  */
#define	STRUCT_FIELD_TYPE_OPT			0x40U				/*!< @brief  */
#define	STRUCT_FIELD_OPT_BASE			0x41U				/*!< @brief  */
#define	STRUCT_FIELD_TYPE_VAR			0x80U				/*!< @brief  */
#define	STRUCT_FIELD_VAR_BASE			0x81U				/*!< @brief  */
#define	STRUCT_FIELD_TYPE_OPT0			0xc0U				/*!< @brief  */
#define	STRUCT_FIELD_OPT0_BASE			0xc1U				/*!< @brief  */
#define	STRUCT_FIELD_OPT0_PLACE_HOLDER1	0xc2U	/* THIS IS A PLACE HOLDER THAT SHOULD NOT BE USED */
#define	STRUCT_FIELD_OPT0_PLACE_HOLDER2 0xc3U  /* THIS IS A PLACE HOLDER THAT SHOULD NOT BE USED */

#define STRUCT_FIELD_TYPE_MASK	(STRUCT_FIELD)(0xc0)

/*!< @addtogroup enums Enumerations
  *  @{
  */

typedef enum _META_CONTROL_STATE
{
	META_CONTROL_NONE = 0,				/*!< @brief  */
	META_CONTROL_ACTIVE,				/*!< @brief  */
	META_CONTROL_TERMINATING,			/*!< @brief  */
	META_CONTROL_TERMINATED				/*!< @brief  */
} META_CONTROL_STATE;




 /** @brief Define META_STATUS codes for use within the component, but that need not be
 *  visible outside it.  They must start after the range allocated for externally
 *  visible codes defined in meta_def.h.
 */
enum
{
	META_STATUS_INT_BASE = 0x100,	/*!< @brief end of range for externally visible	*/
	META_FAIL_INVALID_GROUP,		/*!< @brief invalid Group ID					*/
	META_FAIL_INVALID_VARIABLE,		/*!< @brief invalid Variable ID					*/
	META_FAIL_INVALID_ASSIGNMENT,	/*!< @brief invalid Assignment ID				*/
	META_FAIL_INVALID_BUFFER_TYPE,	/*!< @brief invalid buffer number				*/
	META_FAIL_INVALID_CONTEXT_MODE,	/*!< @brief invalid mode parameter				*/
	META_FAIL_NAME_TOO_LONG,		/*!< @brief supplied name is too long			*/
	META_FAIL_NAME_BLOCK_FULL,		/*!< @brief out of room for group/variable names*/
	META_FAIL_TOOMANY_GROUP_LEVELS,	/*!< @brief groups nested too far				*/
	META_FAIL_TOOMANY_GROUPS,		/*!< @brief too many groups defined				*/
	META_FAIL_TOOMANY_VARIABLES,	/*!< @brief too many variables defined			*/
	META_FAIL_BUFFER_TOO_SHORT,		/*!< @brief buffer too small for required data	*/
	META_FAIL_BUFFER_NOT_ALLOC,		/*!< @brief buffer not allocated when should be	*/
	META_FAIL_BUFFER_ALREADY_ALLOC,	/*!< @brief buffer allocated when shouldn't be	*/
	META_FAIL_DATA_TOO_LONG,		/*!< @brief variable value too long for buffer	*/
	META_FAIL_DATA_NOT_IN_BUFFER,	/*!< @brief requested data outside Play Window	*/
	META_FAIL_FILE_NOT_OPEN,		/*!< @brief file not open when should be		*/
	META_FAIL_FILE_ALREADY_OPEN,	/*!< @brief file open when shouldn't be			*/
	META_FAIL_INVALID_TIME,			/*!< @brief invalid time						*/
	META_FAIL_INVALID_PACKET_NUM,	/*!< @brief invalid packet number				*/
	META_FAIL_INVALID_CONNECTION,	/*!< @brief invalid XConnection specified		*/
	META_FAIL_TOOMANY_SCR_PIDS,		/*!< @brief scrambled PIDs in one Connection	*/
	META_FAIL_INVALID_PID,			/*!< @brief PID not defined in this context		*/
	META_FAIL_TOOMANY_ASSIGNMENTS,	/*!< @brief too many Assignments in Context		*/
	META_FAIL_INVALID_DESCRIPTOR,	/*!< @brief invalid internal Metadata Desc.		*/
	META_FAIL_KEY_PERIOD_NO_PECM,	/*!< @brief no PECM was stored for a Key Period	*/
	META_FAIL_TOOMANY_ECM_PIDS,		/*!< @brief ECM PIDs in one Connection			*/
	META_FAIL_INVALID_RASP_NOTIFY,	/*!< @brief invalid RASP High Level Notification*/
	META_FAIL_MSB_BUFFER_TOO_SHORT,	/*!< @brief for structure's fields being stored	*/
	META_FAIL_INVALID_MSB_DATA,		/*!< @brief buffer contents not valid MSB		*/
	META_FAIL_TOOMANY_NOTIFY_REG,	/*!< @brief notification registrations			*/
	META_FAIL_INVALID_NOTIFY_REG,	/*!< @brief parm in notification registration	*/
	META_FAIL_OUT_OF_FILE_RANGE,	/*!< @brief read/write past file boundary		*/
	META_STATUS_FILES_NOT_CUT,		/*!< @brief files not cut, when Recording Cut	*/
	META_FAIL_FILE_NOT_FOUND,		/*!< @brief file not found						*/
	META_FAIL_NOTHING_WRITTEN,		/*!< @brief no data was written					*/
	META_FAIL_TOOMANY_CANDIDATES,	/*!< @brief too many GOP candidates				*/
	META_FAIL_SOURCE_URL_NOT_FOUND,	/*!< @brief source url not found				*/
	META_FAIL_NO_PLAY_TYPE,			/*!< @brief can not determine the playback type */
	META_FAIL_INVALID_STRING,		/*!< @brief string parsing failed				*/
	META_FAIL_NSL_ERROR,			/*!< @brief NSL operation failed				*/
	META_FAIL_INVALID_MODULE_ID,	/*!< @brief module ID is invalid				*/
	META_FAIL_INVALID_KEY_PERIOD,	/*!< @brief no valid key period was found		*/
	META_FAIL_MORE_DATA_NEEDED,		/*!< @brief the available data is not sufficient*/
									/*!< @brief to provide the requested service	*/
	META_FAIL_INVALID_CONDITION,	/*!< @brief condition param has invalid value	*/
	META_FAIL_TOOMANY_BOOKMARKS,	/*!< @brief PECM bookmarks						*/
	META_FAIL_INVALID_VALUE,		/*!< @brief value is invalid					*/
	META_FAIL_FS_HARDWARE_ERROR,	/*!< @brief XTVFS returned XTVFS_E_HARDWARE		*/
	META_FAIL_ALREADY_EXIST,		/*!< @brief file /dir already exist		*/
	META_FAIL_BUSY			 		/*!< @brief busy- can't preform the operation currently	*/
};


/** @brief scrambling polarity types */
enum
{
	SCRAMBLING_EVEN = 0,			/*!< @brief  */
	SCRAMBLING_ODD,					/*!< @brief  */
	SCRAMBLING_NONE,				/*!< @brief  */
	SCRAMBLING_UNDEFINED			/*!< @brief  */
};

/** @brief the policy according to which assignment should be created*/
typedef enum _META_STORE_POLICY
{
	META_STORE_POLICY_INVALID = 0,			/*!< @brief  invalid value */
	META_STORE_POLICY_DEFAULT,				/*!< @brief  default value -
												 don't allow to store an assignment
												 on the same packet
											*/
	META_STORE_POLICY_ALLOW_SAME_PACKET		/*!< @brief  allow to store an assignment
											     on the same packet	- by adding 1 to
												 the last stored packet number
											*/
} META_STORE_POLICY;
/*! @} */

/*!< @addtogroup structs Structs
   *  @{
   */

typedef enum _RECORD_STATE
{
    META_RECORD_STATE_UNDEF  = 0,	   /*!< @brief undefined record state */
	META_RECORD_STATE_RUNNING,
	META_RECORD_STATE_STOPPING,
	META_RECORD_STATE_LAST
} META_RECORD_STATE;

typedef enum _META_RECORD_FORMAT
{
    META_FILE_FORMAT_UNDEF  = 0,	   /*!< @brief undefined record format */
	META_FILE_FORMAT_OLD,
	META_FILE_FORMAT_MULTIPLE
} META_FILE_FORMAT;

/** @brief define a master context info common to all modules.
 */
typedef struct _MASTER_CONTEXT_INFO
{
	META_CONTEXT			masterConHandle;	/*!< @brief  */
	META_CONTEXT_MODES		contextModes;		/*!< @brief META_RECORD_MODE,
												   META_PLAY_MODE or both
												 */
	unsigned int			playbackCounter;	/*!< @brief the number of play contexts
												   associated with this master
												   context
												 */
	META_CONTEXT			playConHandle;		/*!< @brief the play context used by the
												   master context for minimal
												   play buffer
												 */
	META_RECORD_STATE       recordState;        /*!< @brief current state of recording */
	META_ACTION_TYPE		actionType;			/*!< @brief to distinguish
													between record, playback
													and PDL
												*/
	META_FILE_FORMAT		fileFormat;		/*!< @brief to distinguish
													between old and new records
											*/
	unsigned long			activeOperations;/*!< @brief bit mask of the operation that currently occurred  */
	XBOOL					bDirtyWrite; 	 /*!< @brief true if wrire was done */
	unsigned long			lastFlushTimeSec;
	META_CONTEXT_STATE		contextState;
} MASTER_CONTEXT_INFO;

/** @brief Define a play context info common to all modules.
 */
typedef struct _PLAY_CONTEXT_INFO
{
	META_CONTEXT		playConHandle;      /*!< @brief  */
	META_CONTEXT		masterConHandle;	/*!< @brief the master context associated with this
												 play context	 */
	META_PLAYBACK_TYPE	playType;			/*!< @brief  */
	META_ACTION_TYPE	actionType;
}PLAY_CONTEXT_INFO;

/*! @} */

/**
 * @defgroup structs Structs
 *
 * @{
 */

typedef struct _STB_RECORD_PARAMS
{
    XULONG		indexWinWid;		/*!< @brief Index Entries in buffer for writing to file			*/
    XULONG		groupLevels;		/*!< @brief max levels of Groups that may be defined			*/
    XULONG		maxGroups;		/*!< @brief max Groups that may be defined				*/
    XULONG		maxVars;		/*!< @brief max Variables that may be defined				*/
    XULONG		nameBlockLen;		/*!< @brief length of block to store Group and Variable names	        */
    XULONG		assignBufWid;		/*!< @brief Assignments in Record Assignments Buffer			*/
    XULONG		assignWinWid;		/*!< @brief Assignments in buffer for writing to file			*/
    XULONG		valueWinWid;		/*!< @brief bytes in buffer for writing to Values file			*/
    XULONG              indexMblocksInBuffer;
    XULONG              assignMblocksInBuffer;
    const char	       *versionId;		/*!< @brief version string to store in Metadata files			*/
} STB_RECORD_PARAMS;

typedef struct _STB_PLAY_PARAMS
{
    XULONG		indexWinWid;		/*!< @brief Index Entries in buffer for writing to file			*/
    XULONG		assignWinWid;		/*!< @brief Assignments in buffer for writing to file			*/
    XULONG		valueWinWid;		/*!< @brief bytes in buffer for writing to Values file			*/
    XULONG              indexMblocksInBuffer;
    XULONG              assignMblocksInBuffer;
} STB_PLAY_PARAMS;

/*
   mblock number - consecutive number starting at 1
*/
typedef	XUSHORT				META_MBLOCK_NUM;

#define META_INVALID_MBLOCK_NUM		0U

/** @}
    * End of group belonging
    */

/*!< @brief Numbers used by all modules */
extern XI64		Zero64;
extern XI64		One64;
extern XI64		Two64;
extern XI64		Invalid64;

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/**
 * @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief Meta Manager print facility level setting
 *
 *   This function sets the message printing facility to print messages, on the
 *   debug console, only from a specified minimum level.
 *
 *   This function should be called at the beginning of the Meta Manager
 *  initialization sequence, because until it is, *no* messages will be printed.
 *
 *	 @param[in] level				specifies the level, as defined above
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlPrintfSetLevel	(META_MESSAGE_LEVEL		level);

/*===========================================================================*/
/** @brief Meta Manager utilities
 *
 *   This function initializes the utilities.
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlInit	(void);

/*===========================================================================*/
/** @brief  release resources at shut down
 *
 *
 *   @return META_SUCCESS
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlShutdown(void);

/*===========================================================================*/
/** @brief Module initialization
 *
 *   This function initializes the module.  This is called after memory allocation has finished.
 *   Requesting the memory and initializing it.
 *
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlSecondInit	(void);

/*===========================================================================*/
/** @brief Set the control state of the MDI
 *
 *   This function set the control state of the MDI
 *
 *   @param[in] state		the new state
 *
 *   @return META_SUCCESS
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlSetControlState (META_CONTROL_STATE state);

/*===========================================================================*/
/** @brief Get the control state of the MDI
 *
 *   This function get the control state of the MDI
 *
 *   @return META_SUCCESS
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlGetControlState (META_CONTROL_STATE *pState);

/*===========================================================================*/
/** @brief gives permission to start a recording or playback
 *
 *   This function gives permission to start a recording or playback
 *
 *	 If we are not terminating, a recording or playback can start
 *
 *   @param[out] pCanOpen		XTRUE if can open a new context, either for
 *								or for playback, otherwise XFALSE.
 *
 *   @return META_SUCCESS
 */
/*===========================================================================*/
META_STATUS MetaUtlCanOpenNewContext (XBOOL *pCanOpen);

/*===========================================================================*/
/** @brief Returns true if we can terminate
 *
 *   This function returns true if we can terminate.
 *
 *	 If there are no active contexts then we can terminate.
 *
 *   @param[out] pCanTerminate	returns XTRUE if can terminate, otherwise XFALSE.
 *
 *   @return META_SUCCESS
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlCanTerminate	(XBOOL *pCanTerminate);

/*===========================================================================*/
/** @brief Allocate a new Master Context Handle
 *
 *   This function assigns a new Master Context Handle, and stores it in the
 *   appropriate entry in the MasterContextInfo array.
 *
 *   @param[in] memoryConnectionType	connection type for meta_mem
 *
 *   @param[out] pMasterConHandle		if META_SUCCESS, set to new Context Handle
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlAllocMasterContextHandle	(META_MEMORY_CONNECTION_TYPE memoryConnectionType, META_CONTEXT	*pMasterConHandle);


/*===========================================================================*/
/** @brief Allocate a new Play Context Handle
 *
 *   This function assigns a new Play Context Handle, and stores it in the
 *   appropriate entry in the PlayContextInfo array.
 *
 *	 @param[in]  masterConHandle	The Master Context associated with the Play Context
 *
 *	 @param[in]  playType			the playback type
 *
 *   @param[in] memoryConnectionType	connection type for meta_mem
 *
 *   @param[out] pPlayConHandle		if META_SUCCESS, set to new Context Handle
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/

META_STATUS MetaUtlAllocPlayContextHandle (META_CONTEXT					masterConHandle,
										   META_PLAYBACK_TYPE			playType,
										   META_ACTION_TYPE				actionType,
										   META_MEMORY_CONNECTION_TYPE	memoryConnectionType,
										   META_CONTEXT					*pPlayConHandle);

/*===========================================================================*/
/** @brief Deallocate a Master Context Handle
 *
 *   This function removes a Master Context Handle from its entry in the
 *   MasterContextInfo array.
 *
 *	 @param[in]  masterConHandle		Master Context Handle
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlDeallocMasterContextHandle	(META_CONTEXT	masterConHandle);

/*===========================================================================*/
/** @brief Deallocate a Play Context Handle
 *
 *   This function removes a Play Context Handle from its entry in the
 *   PlayContextInfo array.
 *
 *	 @param[in]  playConHandle		Play Context Handle
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlDeallocPlayContextHandle	(META_CONTEXT	playConHandle);

#ifdef META_PRINT_SEMAPHORE
#define MetaUtlAcquireContextSem(x) MetaUtlAcquireContextSemEx(x, FILE_NAME, __LINE__)
#define MetaUtlReleaseContextSem(x) MetaUtlReleaseContextSemEx(x, FILE_NAME, __LINE__)
/*===========================================================================*/
META_STATUS MetaUtlAcquireContextSemEx	(META_CONTEXT			masterConHandle,
										 char					*file,
										 int					line);
/*===========================================================================*/
META_STATUS MetaUtlReleaseContextSemEx	(META_CONTEXT			masterConHandle,
										 char					*file,
										 int					line);
#else
/*===========================================================================*/
/** @brief Acquire Context Semaphore
 *
 *   This function acquires a Master Context's semaphore or the Context Control
 *   Semaphore.
 *
 *	 @param[in]  masterConHandle		Master Context number or META_NULL_HANDLE
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlAcquireContextSem	(META_CONTEXT			masterConHandle);

/*===========================================================================*/
/** @brief Release Context Semaphore
 *
 *   This function releases a Master Context's semaphore or the Context Control
 *   Semaphore.
 *
 *	 @param[in]  masterConHandle		Master Context number or META_NULL_HANDLE
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlReleaseContextSem	(META_CONTEXT			masterConHandle);
#endif
#if 0
#define	MetaUtlGetPlayContextOffset(x, y)	MetaUtlGetPlayContextOffsetEx(x, y, FILE_NAME, __LINE__)

META_STATUS	MetaUtlGetPlayContextOffsetEx	(	META_CONTEXT				playConHandle,
													META_CONTEXT_OFF			*pContextOff,
													char 						*file,
													int 						line);
#endif
META_STATUS MetaUtlGetPlayContextOffset	(META_CONTEXT			playConHandle,
											 META_CONTEXT_OFF	   *pContextOff);

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
/** @brief Acquire Synch Semaphore
 *
 *   This function acquires the synch semaphore.
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlAcquireSynchSem(void);
#endif

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
/** @brief Release Synch Semaphore
 *
 *   This function releases the synch semaphore.
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlReleaseSynchSem(void);
#endif

/*===========================================================================*/
/** @brief Return a Master Context's Info
 *
 *   This function looks up the Master Context Info for a specified Master
 *   Context Handle.
 *
 *	 @param[in]  masterConHandle		Master Context Handle
 *	 @param[in]  shouldAcquire		    If XTRUE, the master context semaphore is acquired
 *									    and released,
 *										If XFALSE, This function assumes that it is called
 *										with the Master context semaphore already acquired.
 *
 *   @param[out] pMasterConInfo			if META_SUCCESS, set to Master Context's Info
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlGetMasterContextInfo	(META_CONTEXT			masterConHandle,
										 XBOOL					shouldAcquire,
										 MASTER_CONTEXT_INFO    *pMasterConInfo);

/*===========================================================================*/
/** @brief Return a Play Context's Info
 *
 *   This function looks up the Play Context Info for a specified Play
 *   Context Handle.
 *
 *** No semaphore is acquired so if the play driver calls with a play context
 *** for which it has already called to stop play, there may be a race condition
 *** and the consequence is not clear. The call to stop play will not necessarily
 *** stop the play immediately, only when the attach count at meta_sup reaches
 *** zero the play is stopped.
 *
 *	 @param[in]  playConHandle	Play Context Handle
 *
 *   @param[out] pPlayConInfo		if META_SUCCESS, set to Play Context's Info
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlGetPlayContextInfo	(META_CONTEXT			playConHandle,
										 PLAY_CONTEXT_INFO		*pPlayConInfo);

/*===========================================================================*/
/** @brief Return true if the given playback is a real playback
 *
 *
 *	 @param[in]  playConHandle		play Context Handle
 *   @param[in]  pPlayConInfo		the Play Context's Info related to the
 *									given play handle
 *   @param[in]  pMasterConInfo		the Master Context's Info related to the
 *									given play handle
 *
 *   @return XTRUE if the given playback is a real playback, XFALSE if not
 *
 */
/*===========================================================================*/
XBOOL MetaUtlIsRealPlayback (META_CONTEXT			playConHandle,
							 const PLAY_CONTEXT_INFO	   *pPlayConInfo,
							 const MASTER_CONTEXT_INFO   *pMasterConInfo);

/*===========================================================================*/
/** @brief Attach to a Master Context, for Record or Play
 *
 *   This function "attaches" to a Master Context
 *
 *** This function assumes that it is called with the Master context
 *** semaphore already acquired.
 *
 *	 @param[in]  masterConHandle		Master Context number
 *	 @param[in]  contextMode			META_RECORD_MODE or META_PLAY_MODE
 *   @param[in]  playConHandle			If META_RECORD_MODE, the Play Context of the
 *										Master Context.
 *   @param[in]	 actionType				action type for this context
 *   @param[in]	 fileFormat				file format for this context
 *
 *   @return META_SUCCESS if successful, failure if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlRecordPlayAttach	(META_CONTEXT			masterConHandle,
									 unsigned int			contextMode,
									 META_CONTEXT			playConHandle,
									 META_ACTION_TYPE		actionType,
									 META_FILE_FORMAT		fileFormat);

/*===========================================================================*/
/** @brief Set action type  for Record  *
  *
 *	 @param[in]  masterConHandle		Master Context number
 *	 @param[in]  shouldAcquire		    If XTRUE, the master context semaphore is acquired
 *									    and released,
 *										If XFALSE, This function assumes that it is called
 *										with the Master context semaphore already acquired.
 *   @param[in]	 actionType				action type for this context
 *
 *   @return META_SUCCESS if successful, failure if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlSetActionType(META_CONTEXT			masterConHandle,
										XBOOL				   shouldAcquire,
									 META_ACTION_TYPE		actionType);

/*===========================================================================*/
/** @brief add active operation for master context *
  *
 *	 @param[in]  masterConHandle		Master Context number
 *	 @param[in]  shouldAcquire			If XTRUE, the master context semaphore is acquired and released,
 *										If XFALSE, This function assumes that it is called
 *										with the Master context semaphore already acquired.
 *   @param[in]	 activeOperation		active operation to add, for this context
 *
 *   @return META_SUCCESS if successful, failure if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlAddActiveOperation(	META_CONTEXT			masterConHandle,
										XBOOL					shouldAcquire,
									 	unsigned int			activeOperations);

/*===========================================================================*/
/** @brief remove active operation from master context *
  *
 *	 @param[in]  masterConHandle		Master Context number
 *	 @param[in]  shouldAcquire			If XTRUE, the master context semaphore is acquired and released,
 *										If XFALSE, This function assumes that it is called
 *										with the Master context semaphore already acquired.
 *   @param[in]	 activeOperation		active operation to remove, for this context
 *
 *   @return META_SUCCESS if successful, failure if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlRemoveActiveOperation(	META_CONTEXT			masterConHandle,
											XBOOL					shouldAcquire,
										 	unsigned int			activeOperations);

/*===========================================================================*/
/** @brief Set if it is a write done
 *		this flag set to true for each write,
 *
 *	@param[in]  masterConHandle		Master Context number
 *	@param[in]  shouldAcquire		If XTRUE, the master context semaphore is acquired and released,
 *										If XFALSE, This function assumes that it is called
 *										with the Master context semaphore already acquired.
 *	@param[in]  bDirtyWrite		true if write done, false - to clear the flag
 *
 *   @return META_SUCCESS if successful, failure if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlSetDirtyWrite(	META_CONTEXT	masterConHandle,
									XBOOL			bShouldAcquire,
									XBOOL			bDirtyWrite);

/*===========================================================================*/
/** @brief Detach from a Master Context, for Record or Play
 *
 *   This function "detaches" from a Master Context that the caller previously
 *   "attached" to.
 *
 *** This function assumes that it is called with the Master context
 *** semaphore already acquired.
 *
 *	 @param[in]  masterConHandle			Master Context number
 *	 @param[in]  contextMode				META_RECORD_MODE or META_PLAY_MODE
 *
 *   @return META_SUCCESS if successful, failure if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlRecordPlayDetach	(META_CONTEXT			masterConHandle,
									 unsigned int			contextMode);

/*===========================================================================*/
/** @brief Set a recording's state
 *
 *** This function acquires the Master context semaphore
 *
 *	 @param[in]  masterConHandle			Master Context number
 *	 @param[in]  recordState				record state to set
 *
 *   @return META_SUCCESS if successful, failure if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlSetRecordState   	(META_CONTEXT			masterConHandle,
										 META_RECORD_STATE	    recordState);

/*===========================================================================*/
/** @brief Set a recording's context state
 *
 *** This function acquires the Master context semaphore
 *
 *	 @param[in]  masterConHandle			Master Context number
 *	 @param[in]  contextState				context state to set
 *
 *   @return META_SUCCESS if successful, failure if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlSetContextState   	(META_CONTEXT			masterConHandle,
										 META_CONTEXT_STATE	    contextState);

/*===========================================================================*/
/** @brief gets the next Play Context associated with the specified Master Context
 *
 *   This function get the next Play Context associated with the specified Master
 *   Context start searching from the given offset.
 *
 *** This function assumes that it is called with the Master context
 *** already acquired.
 *
 *	 @param[in]   masterConHandle		Master Context number
 *	 @param[in]   pOffset				The offset from which Play Contexts should
 *										be searched for.
 *
 *   @param[out] pOffset				if META_SUCCESS, the offset of the next Play Context
 *   @param[out] pPlayConHandle		if META_SUCCESS, the next Play Context
 *
 *   @return META_SUCCESS if successful,
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlGetNextPlayContext(	META_CONTEXT			masterConHandle,
										META_CONTEXT_OFF	   *pOffset,
									    META_CONTEXT		   *pPlayConHandle);

/*===========================================================================*/
/** @brief gets the minimal Play Context associated with the specified Master
*			Context
*
*** This function assumes that it is called with the Master context
*** already acquired.
*
*	@param[in] masterConHandle		Master Context number
*
*   @param[out] pPlayConHandle		if META_SUCCESS, the Play Context
*
*   @return META_SUCCESS if successful, failure status otherwise
*/
/*===========================================================================*/
META_STATUS MetaUtlGetMinimalPlayContext(
										META_CONTEXT			masterConHandle,
										META_CONTEXT		   *pPlayConHandle);

/*===========================================================================*/
/** @brief gets the next real Play Context associated with the specified Master
*			Context
*
*** This function assumes that it is called with the Master context
*** already acquired.
*
*	@param[in] masterConHandle		Master Context number
*	@param[in] pOffset				start scaning offset
*
*   @param[out] pOffset				if META_SUCCESS, the Play Context offset
*   @param[out] pPlayConHandle		if META_SUCCESS, the Play Context
*
*   @return META_SUCCESS if successful, failure status otherwise
*/
/*===========================================================================*/
META_STATUS MetaUtlGetNextRealPlayContext(
										META_CONTEXT			masterConHandle,
										META_CONTEXT_OFF	   *pOffset,
										META_CONTEXT		   *pPlayConHandle);

/*===========================================================================*/
/** @brief gets the next Play Context associated with the specified Master Context
*			indicate if the returned playback is real or minimal
*
*** This function assumes that it is called with the Master context
*** already acquired.
*
*	@param[in] masterConHandle		Master Context number
*	@param[in] pOffset				start scaning offset
*
*   @param[out] pOffset				if META_SUCCESS, the Play Context offset
*   @param[out] pPlayConHandle		if META_SUCCESS, the Play Context
*   @param[out] pbRealPlayback		true if the play context is real playback
*
*   @return META_SUCCESS if successful, failure status otherwise
*/
/*===========================================================================*/
META_STATUS MetaUtlGetPlayOrMinPlayContext(
										META_CONTEXT			masterConHandle,
										META_CONTEXT_OFF	   *pOffset,
										META_CONTEXT		   *pPlayConHandle,
										XBOOL				   *pbRealPlayback);

/*===========================================================================*/
/** @brief Return a Master Context's Offset
 *
 *   This function looks up the Master Context Offset for a specified Master
 *   Context Handle.
 *
 *	 @param[in]  masterConHandle	    Master Context Handle
 *
 *   @param[out] pContextOff			if META_SUCCESS, set to new Context's Offset
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlGetMasterContextOffset	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_OFF	   *pContextOff);

/*===========================================================================*/
/** @brief Return a Play Context's Offset
 *
 *   This function looks up the Play Context Offset for a specified Play
 *   Context Handle.
 *
 *	 @param[in]  playConHandle	Play Context Handle
 *
 *   @param[out] pContextOff			if META_SUCCESS, set to new Context's Offset
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
#if 0
META_STATUS MetaUtlGetPlayContextOffset	(META_CONTEXT			playConHandle,
										 META_CONTEXT_OFF	   *pContextOff);
#endif
/*===========================================================================*/
/** @brief Generate an MSB Header from a structure
 *
 *   This function generate an MSB Header for use by in
 *	 converting a structure to MSB format.  It also returns the lengths of the
 *	 resulting header and MSB structure.
 *
 *	 For each field, we store in the header
 *		fieldHandle		1 byte
 *		fieldLength		1 byte
 *
 *
 *	 @param[in]  pFieldDescs				array of field descriptors,
 *											terminated by one with null fieldHandle
 *	 @param[in]  pHeadBuffer				-> where to store the MSB Header {SIZEPARAM(bufferLength) SIZECONST(UNDEFINED)}
 *	 @param[in]	 bufferLength		    	length of pHeadBuffer
 *
 *   @param[out] pHeadLength				-> total length of MSB Header, if META_SUCCESS
 *	 @param[out] pMsbLength				    -> total length of MSB strings, if META_SUCCESS
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlStructToMsbHead	(const STRUCT_FIELD_DESC	   *pFieldDescs,
									 XUCHAR						   *pHeadBuffer,
									 unsigned int					bufferLength,
									 unsigned int				   *pHeadLength,
									 unsigned int				   *pMsbLength);

/*===========================================================================*/
/** @brief Convert a structure to MSB format
 *
 *   This function converts (some or all of) a structure to MSB format, with each
 *   field a separate MSB string.  The strings are stored according to the Field
 *   Descriptors; they can be accessed in conjuction with the MSB Header generated
 *   by MetaUtlStructToMsbHead above.
 *
 *	  - Integer fields are converted to MSB format.
 * 	  - Variable-length byte string fields are simply copied.
 *
 *	 @param[in]  pStruct					-> the structure
 *
 *	 @param[in]  pFieldDescs				array of field descriptors,
 *											terminated by one with null fieldHandle
 *
 *	 @param[in]	 pMsbBuffer				 	-> where to store the MSB strings  {SIZEPARAM(bufferLength) SIZECONST(UNDEFINED)}
 *
 *   @param[in]  bufferLength			    length of pMsbBuffer
 *
 *   @return META_SUCCESS if successful,failure status if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlStructToMsb	(const void					   *pStruct,
								 const STRUCT_FIELD_DESC	   *pFieldDescs,
								 XUCHAR						   *pMsbBuffer,
								 unsigned int					bufferLength);

/*===========================================================================*/
/** @brief Convert a structure from MSB format
 *
 *   This function converts (some or all of) a structure from MSB format, with
 *   each field a separate MSB string.
 *
 *	  - Integer fields are converted from MSB format.
 *	  - Variable-length byte string fields are simply copied.
 *
 *
 *	 @param[in]  pMsbBuffer			    	-> MSB strings for the structure
 *
 *	 @param[in]  pHeadBuffer				-> MSB Header for the structure {SIZEPARAM(headLength) SIZECONST(UNDEFINED)}
 *
 *	 @param[in]  headLength					total length of MSB Header
 *
 *	 @param[in]	 pFieldDescs				array of field descriptors,
 *											terminated by one with null fieldHandle
 *
 *   @param[in]  pStruct					-> the stored fields have been retrieved
 *
 *   @return META_SUCCESS if successful,failure status if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlMsbToStruct	(const XUCHAR				   *pMsbBuffer,
								 const XUCHAR				   *pHeadBuffer,
								 unsigned int					headLength,
								 void						   *pStruct,
								 const STRUCT_FIELD_DESC	   *pFieldDescs);

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
/** @brief Convert msb head to msb length
 *
 *   This function converts an msb head to the length of msb struct itself.
 *
 *	 @param[in]  pMsbHead			-> the MSB header struct {SIZEPARAM(msbHeadSize) SIZECONST(UNDEFINED)}
 *
 *	 @param[in]  msbHeadSize		size of MSB header in bytes
 *
 *	 @param[out] pMsbLength			length of the MSB struct
 *
 *   @return META_SUCCESS if successful,failure status if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlMsbHeadToMsbLen  (XUCHAR					   *pMsbHead,
									 unsigned int				msbHeadSize,
									 unsigned int			   *pMsbLength);
#endif

/*===========================================================================*/
/** @brief Convert an integer to MSB format
 *
 *   This function converts an integer to a string of bytes, Most Significant
 *   Byte first, from native format of the specified length.
 *
 *	 @param[in]  pInt					-> the native-format integer
 *
 *	 @param[in]  pMsbBuffer				-> where to store the MSB string {SIZEPARAM(length) SIZECONST(UNDEFINED)}
 *   @param[in]  length					length of both formats
 *
 *	 @param[out] pMsbBuffer				-> MSB string, if META_SUCCESS
 *
 *   @return META_SUCCESS if successful,failure status if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlIntToMsb	(const void				   *pInt,
							 XUCHAR					   *pMsbBuffer,
							 unsigned int				length);

/*===========================================================================*/
/** @brief Convert an integer from MSB format
 *
 *   This function converts an integer from a string of bytes, Most Significant
 *   Byte first, to native format of the specified length.
 *
 *	 @param[in]  pMsbBuffer				-> the MSB string {SIZEPARAM(msbLength) SIZECONST(UNDEFINED)}
 *
 *	 @param[in]  msbLength				number of bytes in the MSB string
 *
 *   @param[in]  pInt					-> where to store the native-format integer
 *
 *	 @param[in]  intLength				length of the native-format type
 *
 *	 @param[out] pInt					-> native-format integer, if META_SUCCESS {SIZEPARAM(intLength) SIZECONST(UNDEFINED)}
 *
 *   @return META_SUCCESS if successful,failure status if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlMsbToInt	(const XUCHAR			   *pMsbBuffer,
							 unsigned int				msbLength,
							 void					   *pInt,
							 unsigned int				intLength);

/*===========================================================================*/
/** @brief Returns the offset of the given field handle in the
 *		   struct according to the given MSB header.
 *
 *   This function returns the offset of the given field handle in the
 *	 struct according to the given MSB header.
 *
 *	 @param[in]  pHeadBuffer		MSB Header for the structure {SIZEPARAM(headLength) SIZECONST(UNDEFINED)}
 *
 *	 @param[in]	 headLength			total length of MSB Header
 *
 *   @param[in]  reqFieldHandle		The requested field hanlde
 *
 *	 @param[out] pOffset			-> the offset of the field, if META_SUCCESS
 *
 *   @return META_SUCCESS if successful,
 *
 *   @return META_FAIL_INVALID_DESCRIPTOR if the reqFieldHandle is not found
 */
/*===========================================================================*/
META_STATUS MetaUtlGetFieldOffset	(const XUCHAR				   *pHeadBuffer,
									 unsigned int					headLength,
									 XUCHAR							reqFieldHandle,
									 unsigned int				   *pOffset);

/*===========================================================================*/
/** @brief Convert a 64-bit integer to ASCII hex
 *
 * This function converts a 64-bit integer to an ASCII string of hex digits,
 * suitable for inclusion in a debug message.  The function returns a pointer to
 * the string, excluding leading 0s; either this pointer or the full buffer can
 * be used as a printf argument.
 *
 * THIS FUNCTION IS ONLY USED FOR DEBUG MESSAGES!!!!!!!!!!!
 *
 *	 @param[in]  int64					the 64-bit integer
 *
 *	 @param[out] hex64					the hex string
 *
 *   @return the hex string, excluding leading 0s
 *
 */
/*===========================================================================*/
char *MetaUtlXi64ToHex	(XI64						int64,
						 META_HEX64					hex64);

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
/** @brief Return time since last call
 *
 * This function returns the elapsed time, in milliseconds, since a previous
 * call.  The time of each call is saved in a static variable allocated by the
 * caller, allowing multiple clients for this function.
 *
 *	 @param[in]  pLastCallTime			-> time set by this function at previous call
 *
 *	 @param[out] pLastCallTime			-> time for next call to this function
 *
 *   @return the number of milliseconds since the last call
 *
 */
/*===========================================================================*/
XULONG MetaUtlMsecSinceLast	(XULONG					   *pLastCallTime);

#endif
#ifndef META_NON_DEBUG

/*===========================================================================*/
/** @brief Print a formatted message on the debug console
 *
 * This function formats and prints a message on the debug console.  The
 * message is preceded by an introductory string, for easier identification.
 *
 * The function takes a parameter indicating its severity level.  The message is
 * *not* printed unless MetaMessageLevel indicates that messages of that level
 * should be printed.  Because this is a run-time parameter, messages at a
 * given level can be enabled or disabled at run time.
 *
 *	 @param[in]  messageLevel		severity level of the message
 *
 *	 @param[in]  formatString		standard C formatting string
 *				...					arguments to be formatted
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlPrintf	(META_MESSAGE_LEVEL		messageLevel,
							 const char			   *formatString, ...);

/*===========================================================================*/
/** @brief This function is the same than the previous one except that it uses special
 *  XDEBUG macros to send prints to the serial port and to the disk together.
 *
 *	 @param[in]  messageLevel		severity level of the message
 *
 *	 @param[in]  formatString		standard C formatting string
 *				...					arguments to be formatted
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlPrintToSerialAndDisk	(META_MESSAGE_LEVEL		messageLevel,
										 const char			   *formatString, ...);
#endif

/*===========================================================================*/
/** @brief Set a variable's value to an invalid value
 *
 *   This function sets a variable's value to an invalid 64 bit value.
 *
 *	 @param[in]  varToSet		64 bit variable to set
 *
 *   @return NONE
 *
 */
/*===========================================================================*/
void MetaUtlSetInvalidUI64 (XI64 *varToSet);

/*===========================================================================*/
/** @brief Tests whether a variable's value is set
 *         to an invalid value
 *
 *	This function tests whether a 64 bit variable's value is set to an invalid
 *	value
 *
 *	 @param[in]  varToSet		64 bit variable to set
 *
 *   @return XTRUE if value is invalid
 *   @return XFALSE if value is not invalid
 */
/*===========================================================================*/
XBOOL MetaUtlTestInvalidUI64	(const XI64 *varToTest);

#ifdef META_BUILD_HN
/*===========================================================================*/
/** @brief Parse string and extract address and activity
 *
 *   This function parses the input string and stores in the supplied address and
 *   activity strings the relevant sections.  If not found this function returns
 *   a failure.
 *
 *	 @param[in]  pString		string to parse
 *
 *	 @param[in]  pAddress		string to hold address part of the string
 *
 *	 @param[in]	 pActivity		string to hold activity part of the string
 *
 *   @return META_SUCCESS if address and activity found,
 *
 *	 @return META_FAIL_DATA_NOT_IN_BUFFER if failed to find address and activity
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlGetAddrAct(const char   *pString,
							  char		   *pAddress,
							  char		   *pActivity);
#endif

#ifdef META_BUILD_HN
/*===========================================================================*/
/** @brief Parse string and extract path
 *
 *   This function parses the input string and stores in the supplied path string
 *   the relevant section.  If not found this function returns a failure.
 *
 *	 @param[in]  pString		string to parse
 *
 *	 @param[in]  pPath			string to hold the path part of the string
 *
 *   @return META_SUCCESS if address and activity found,
 *
 *	 @return META_FAIL_DATA_NOT_IN_BUFFER if failed to find address and activity
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlGetPath(	const char	   *pString,
							char		   *pPath);

#endif
#ifdef META_BUILD_HN
/*===========================================================================*/
/** @brief Parse string and attrib and val pair
 *
 *   This function parses the input string and returns one pair of attribute and
 *   value.
 *
 *	  NOTES:
 *
 *	  1) The input is overwritten as part of the parsing
 *	  2) Caller should initialize cursor with 0
 *	  3) For tagname attrib is returned as ""
 *
 *	  Tag must be of the form:
 *	  Parm1="val1" Parm2="val2" ... ParmN="valN"
 *
 *	 @param[in]   url				string to parse
 *
 *	 @param[out]  attrib			pointer to where attribute starts
 *	 @param[out]  value				pointer to where value starts
 *	 @param[out]  cont				where to continue parsing from for next pair
 *
 *   @return META_SUCCESS if a pair of attrib/value found
 *
 *	 @return META_FAIL_DATA_NOT_IN_BUFFER if failed to find a pair
 *
 *	 @return META_FAIL_INVALID_STRING if error occured
 */
/*===========================================================================*/
META_STATUS MetaUtlParseUrl(const char  *url,
							char  *attrib,
							char  *value,
							char **cont);
#endif

#ifdef META_BUILD_HN
/*===========================================================================*/
/** @brief Return if dest_url string is to display
 *
 *   This function parses the input dest_url string and returns whether the
 *   destination is to local display.
 *
 *	 @param[in]   dest_url		dest_url string to parse
 *
 *   @return META_SUCCESS if local display is found
 *
 *	 @return META_FAIL_DATA_NOT_IN_BUFFER if failed to find local display
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlGetDisplay(const char		   *dest_url);

#endif
/*===========================================================================*/
/** @brief Set the playback type of the playback context
 *
 *	 @param[in]  playConHandle	playback context
 *
 *   @param[in] PlayType		the playback type of the context
 *
 *   META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaUtlSetPlaybackType(META_CONTEXT			playConHandle,
								   META_PLAYBACK_TYPE	playType);

/*===========================================================================*/
/** @brief Get the playback type of the playback context
 *
 *	 @param[in]   playConHandle			playback context
 *
 *   @param[out] pPlayType		the playback type of the context
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaUtlGetPlaybackType(META_CONTEXT			playConHandle,
								   META_PLAYBACK_TYPE  *pPlayType);


/*===========================================================================*/
/** @brief  flush all the active recordings.
 *
 * This function perform flashes on all the existing recordings. It will be
 * called by meta_sup, as the result of MSG_FLUSH_ALL message
 * from the MetaSupFlushTimer, called by MetaUtlFlushTimer.
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaUtlFlushAll(void);

#ifndef META_NON_DEBUG
/*===========================================================================*/
/** @brief Convert status to a string
 *
 *	 @param[in]		status
 *
 *   @return		the status, coverted to a string
 *
 */
/*===========================================================================*/
const char *MetaUtlStatusToString(int status);
#endif

#ifndef META_NON_DEBUG
/*===========================================================================*/
/** @brief Convert state to a string
 *
 *	 @param[in]		state
 *
 *   @return		the state, coverted to a string
 *
 */
/*===========================================================================*/
const char *MetaUtlStateToString(META_CONTEXT_STATE state);
#endif

#ifndef META_NON_DEBUG
/*===========================================================================*/
/** @brief Convert prepare activity to a string
 *
 *	 @param[in]		prepareActivity
 *
 *   @return		the prepareActivity, coverted to a string
 *
 */
/*===========================================================================*/
const char *MetaUtlPrepareActivityToString(META_PREPARE_ACTIVITY prepareActivity);
#endif

#ifndef META_NON_DEBUG
XLONG MetaUtlGetHighFromXi64(const XI64 *xi64Val);
#endif

#ifndef META_NON_DEBUG
XULONG MetaUtlGetLowFromXi64(const XI64 *xi64Val);
#endif


/*===========================================================================*/
/** @brief Show status of Meta Manager utilities
 *
 *  This function is called, for test purposes, to show the utility's status.
 *  The function supports multitasking.
 *
 *   @param[in]  fullStat		 indicates how much status info to print
 *
 */
/*===========================================================================*/
void MetaUtlStat	(int				fullStat);

/** @}
    * End of group belonging
    */
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
#define DISK_SECTOR_UNIT		4096
#else
#define DISK_SECTOR_UNIT		512
#endif

#endif
