/*****************************************************************************
 *  Copyright (c) 2005  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  SHIM
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  shim_debug.h
 *  Author              :  Sridhar Gaddam
 *  Originated          :  02/09/2008
 *
 *  Description         :  Header file for hdi2cdi debug macros
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sridharg  $$Date:   Sep  2 2008 14:00:00  $
 *
 ******************************************************************************/
#ifndef PARSER_DEBUG_H_INCLUDED
#define PARSER_DEBUG_H_INCLUDED



#define SHIM_LOG_BUFFER_LENGTH  512

/* LOG Levels */
#define LOG_FUNCTION_ENTRY     0x00000001
#define LOG_FUNCTION_EXIT      0x00000002
#define LOG_DEBUG_MSG          0x00000004
#define LOG_WARNING            0x00000008
#define LOG_ERR                0x00000010


#ifdef SHIM_PARSER_BUILTYPE_DEBUG

    /* Uncomment this macro to get all the debug logs.
     * Be careful there are just too many of them:) */
    /* #define SHIM_PARSER_EXTENDED_DBG */

    /*This macro enables only error messages*/
    #define SHIM_PARSER_LOG_DEBUG
#else
    /*Undef Both the debug Macros in release mode*/
    #undef SHIM_PARSER_LOG_DEBUG
    #undef SHIM_PARSER_EXTENDED_DBG
#endif /* SHIM_PARSER_BUILTYPE_DEBUG */


#ifndef SHIM_PARSER_LOG_DEBUG

	/*In Release mode no traces at all*/
	#define LOG_INFO(format, args...)   
	#define LOG_WARN(format, args...)   
	#define LOG_ERROR(format, args...)  
	#define LOG_FN_ENTRY() 
	#define LOG_FN_EXIT()  

#else

	/* For traces in different middleware we have to modifiy this section.
	 * First we have to include the headers (diag.h in case of fusion) and then
	 * map our debug function (LOG_ERROR() etc) to the respective function in
	 * diag. IN case of fusion we can map it in the following way
	 *
	 */
	#ifdef DEBUG_BASED_ON_DIAG_API
		#include "diag_log.h"
		extern DIAG_LOG_uiSegmentId_t gAvcuSegmentId;
 
		#ifdef SHIM_PARSER_EXTENDED_DBG
			#define LOG_INFO(...)   DIAG_LOG_INFO(gAvcuSegmentId, (__VA_ARGS__))
			#define LOG_WARN(...)   DIAG_LOG_WARN(gAvcuSegmentId, (__VA_ARGS__))
			#define LOG_ERROR(...)  DIAG_LOG_ERROR(gAvcuSegmentId, (__VA_ARGS__))

			#define LOG_FN_ENTRY()  DIAG_DECLARE_FUNCTION(__func__);DIAG_LOG_FN_ENTRY(gAvcuSegmentId)
			#define LOG_FN_EXIT()   DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0)

		#else /* !SHIM_PARSER_EXTENDED_DBG */
			#define LOG_INFO(...)
			#define LOG_WARN(...)
			#define LOG_ERROR(...)  DIAG_LOG_ERROR(gAvcuSegmentId, (__VA_ARGS__))

			#define LOG_FN_ENTRY()  DIAG_DECLARE_FUNCTION(__func__);
			#define LOG_FN_EXIT()
		#endif /* SHIM_PARSER_EXTENDED_DBG */

	#else /* !FUSION_BUILD */
		void ParserLogMsg(int loglevel, const char *function, const char *file, int line, char *msg,...);
		#ifdef SHIM_PARSER_EXTENDED_DBG

			/* Enable these only for extened Debug Info, enabling this 
			 * will generate too much of debug information.*/
			#define LOG_INFO(format, args...)     ParserLogMsg(LOG_DEBUG_MSG,      __func__, __FILE__, __LINE__, format, ## args) 
			#define LOG_WARN(format, args...)     ParserLogMsg(LOG_WARNING,        __func__, __FILE__, __LINE__, format, ## args) 
			#define LOG_FN_ENTRY()                ParserLogMsg(LOG_FUNCTION_ENTRY, __func__, __FILE__, __LINE__, NULL)  
			#define LOG_FN_EXIT()                 ParserLogMsg(LOG_FUNCTION_EXIT,  __func__, __FILE__, __LINE__, NULL) 

		#else

			#define LOG_INFO(format, args...)   
			#define LOG_WARN(format, args...)   
			#define LOG_FN_ENTRY() 
			#define LOG_FN_EXIT()  

		#endif /* SHIM_PARSER_EXTENDED_DBG */

		#define LOG_ERROR(format, args...)          ParserLogMsg(LOG_ERR,(char*) __func__, __FILE__,  __LINE__, format, ## args) 
	#endif /* FUSION_BUILD */
#endif /* SHIM_PARSER_LOG_DEBUG */

#endif /* PARSER_DEBUG_H_INCLUDED */
