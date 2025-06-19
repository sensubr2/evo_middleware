/* ***************************************************************************
*  Copyright (c) 2008  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  iTv Engine
*  Task/Module Name    :  iEngine util wrappers
*  File Name           :  api_util.h
*  Author              :  Amit Sharma
*  Originated          :  7th July 2007
*  Description         :  This file contains utilitiy & debug functions
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   amits  $$Date:       $
*
******************************************************************************/
#ifndef API_UTIL_H
#define API_UTIL_H


#include "type.h"
#include "apitype.h"
#include "api_cmm.h"


#ifdef _WINDOWS
#define OutputDebugString(x)    OutputDebugStringA(x)
extern void __stdcall OutputDebugStringA(const char *lpOutputString);
/* Outputs to the windows simulator error window */
extern void PrintErrorLine(const char*);
#endif /* _WINDOWS */

/************************************************************************/
/*  Define INTERACTIVE_DEBUG_PRINTS_ENABLED to get RS232 Prints         */
/*  Other wise related definations and decleration code will not compile*/
/************************************************************************/
/* #define INTERACTIVE_DEBUG_ENABLED */
/* #define INTERACTIVE_DEBUG_PRINTS_ENABLED */

/* Length of the Debug giTv_dbg_buffer for RS232 prints in iengutil.c*/
#define iTV_DEBUG_BUFF_MAXLEN   1024

/* Max file name length that can be printed for __FILE__ */
#define FILE_NAME_LEN_BYTES 10

#ifdef INTERACTIVE_DEBUG_ENABLED
    /* If RS232 Debug out for Box is enabled enable Debug messages */
    #ifdef INTERACTIVE_DEBUG_PRINTS_ENABLED
       /* Comment debug options as per the requirements See below Note... */
        #define INTERACTIVE_NDS_DEBUG_MSG_ENABLED
        #define INTERACTIVE_ITVENGINE_TYPE_MSG_ENABLED
        #define INTERACTIVE_ITVENGINE_ASSERT_MSG_ENABLED
        #define INTERACTIVE_ITVENGINE_COUNTER_MSG_ENABLED
        #define INTERACTIVE_ITVENGINE_TIME_STMP_MSG_ENABLED
        #define INTERACTIVE_ITVENGINE_TASKID_MSG_ENABLED
       /* #define INTERACTIVE_ITVENGINE_DEBUG_BUFF_RANGE_CHECK_ENABLED */
	#endif
#endif /* INTERACTIVE_DEBUG_ENABLED */

/*
 * NOTE:---------
 *
 * Flag can be enabled for the specified purpose.
 *
 * INTERACTIVE_NDS_DEBUG_MSG_ENABLED:
 *              It will append the "NDS:" prefix to debug message(to recognize it is from NDS component).
 *
 * INTERACTIVE_ITVENGINE_TYPE_MSG_ENABLED:
 *              It will append the ["Component Name"=iEng/VmEng etc":"Message type"=Info/Warning/Error]
 *              prefix to debug message(to recognize it is from which component and type of message).
 *
 * INTERACTIVE_ITVENGINE_ASSERT_MSG_ENABLED:
 *              It will append the ["File Name":"Line Number"]
 *              prefix to debug message(to recognize it is from which file and  which line).
 *
 * INTERACTIVE_ITVENGINE_COUNTER_MSG_ENABLED:
 *              It will append the [C:"counter":"date stamp"]
 *              prefix to debug message(Counter to allow us to detect problems in the drivers
 *              related to missing and duplicated telegrams ).
 *
 * INTERACTIVE_ITVENGINE_TIME_STMP_MSG_ENABLED:
 *              It will append the [TStmp:"time stamp"]
 *              prefix to debug message(to check add milliseconds to allow performance evaluation).
 *
 * INTERACTIVE_ITVENGINE_TASKID_MSG_ENABLED:
 *              It will append the [Task:"taskID"]
 *              prefix to debug message(to check the Task).
 *
 * INTERACTIVE_ITVENGINE_DEBUG_BUFF_RANGE_CHECK_ENABLED:
 *              It will trankate the debug message if it is bigger then the
 *              Max debug buffer length(for safety).
 *
 */

#ifdef INTERACTIVE_DEBUG_PRINTS_ENABLED

/* Generic function for Debug */
void iTvEngDebugInfo(char *fmt, ...);

/************************************************************************/
/*  Generic Print */
/*  Specially useful if want prints with __FILE__ & __LINE__
 *  msgType could be component name and message type example: "iEng:Info"
 */
/************************************************************************/
void iTvEngDebugPrint(const char *msgType, const char *file, int line,char *fmt, ...);

#endif /* INTERACTIVE_DEBUG_PRINTS_ENABLED */




/* Enable this flag for complete MEMORY_DIAGNOSTIC */
/* #define iTVENGINE_MEMORY_DIAGNOSTIC_ENABLED */

/************************************************************************/

/* iTVENGINE_MEMORY_DIAGNOSTIC_ENABLED is used for enabling statics and
    error messages for Heap and CMM memory by calling:
 Heap:
     void iTvEng_ReportHeapMemStats(iTV_MEM_COMP_TYPE compType)

 CMM:
     void iTvEng_ReportCMMStats(iTV_MEM_COMP_TYPE compType);

************************************************************************/
#ifdef iTVENGINE_MEMORY_DIAGNOSTIC_ENABLED

    /*  NOTE:
     *  Feel free to add more components in iTV_MEM_COMP_TYPE with respective changes for
     *  there calling functions for example:iEng_Malloc,iEng_ReportMemStats
     */

    #define MAX_COMPONENT 4

    typedef enum itv_mem_comp_type
    {
        BROWSER_COMPONENT = 0,
        APPMGR_COMPONENT  = 1,
        IENGINE_COMPONENT = 2,
        VNENGINE_COMPONENT= 3,
        UNKNOWN_COMPONENT = 4

    }iTV_MEM_COMP_TYPE;

    UBYTE* getComponentName(iTV_MEM_COMP_TYPE compType);


#ifndef INTERACTIVE_DEBUG_PRINTS_ENABLED
/* To get all types of Debug messages */
    #define INTERACTIVE_DEBUG_PRINTS_ENABLED
#endif

    #define iTVENGINE_HEAP_MEMORY_DIAGNOSTIC_ENABLED

    /************************************************************************/
    /*                                                                      */
    /* Component specific Heap Diagnostics defines and declarations         */
    /*                                                                      */
    /************************************************************************/
    #ifdef iTVENGINE_HEAP_MEMORY_DIAGNOSTIC_ENABLED

        #define iTVENG_IENGINE_HEAP_MEM_DEBUG

        /* TODO:
        #define iTVENG_APPMGR_HEAP_MEM_DEBUG
        #define iTVENG_BROWSER_HEAP_MEM_DEBUG
        #define iTVENG_VMENGINE_HEAP_MEM_DEBUG
        */

        /*
         * Note: Please add component specific defines for getting statics for other components
         *       for example APPMGR_MALLOC and function where called function will be
         *       iTvEng_Malloc(XXXX_COMPONENT,size,__FILE__,__LINE__);
         *
         */

        void * iTvEng_Malloc(iTV_MEM_COMP_TYPE compType,size_t size,const char * fileName, int lineNo);
        void iTvEng_free(iTV_MEM_COMP_TYPE compType,void *memblock, const char * fileName, int lineNo);
        void * iTvEng_Realloc(iTV_MEM_COMP_TYPE compType, void *memblock, size_t new_size, const char * fileName, int lineNo);
        void iTvEng_ReportHeapMemStats(iTV_MEM_COMP_TYPE compType);

        /*  NOTE:
         *  Flags can be defined according to the usages for the respective components
         *  For Example:
         *  1. iTVENG_XXXXXX_HEAP_MEM_DEBUG:
         *          flag for minimum messages error case only.
         *
         *  2. HEAP_XXXXXX_DEBUG_COUNTER_INFO:
         *          flag is to give the statics like Max size allocated,
         *          non freed memory(memory counter) and its size etc.
         *
         *  3. HEAP_XXXXXXX_DEBUG_STAT_INFO_LIST:
         *          flag will enable to retrieve info related currently non free pointers
         *          etc.
         *
         */

        /************************************************************************/
        /*             AppManager heap debug defines and declarations          */
        /************************************************************************/

        /* TODO: */

        /************************************************************************/
        /*            iEngine heap debug defines and declarations               */
        /************************************************************************/

        #ifdef iTVENG_IENGINE_HEAP_MEM_DEBUG

            #define HEAP_ITVENG_DEBUG_COUNTER_INFO

            #define HEAP_ITVENG_DEBUG_STAT_INFO_LIST

            /* iEngine Heap wrapper function Replacement */

            #define IENG_MALLOC(size) \
                        iTvEng_Malloc(IENGINE_COMPONENT,size,__FILE__,__LINE__)

            #define IENG_REALLOC(ptr,newSize) \
                        iTvEng_Realloc(IENGINE_COMPONENT,ptr,newSize,__FILE__,__LINE__)

            #define IENG_FREE(ptr) \
                        iTvEng_free(IENGINE_COMPONENT,ptr,__FILE__,__LINE__)

        #else  /* iTVENG_IENGINE_HEAP_MEM_DEBUG */


        /* If not iTVENGINE_MEMORY_DIAGNOSTIC_ENABLED under
         * iTVENGINE_HEAP_MEMORY_DIAGNOSTIC_ENABLED (if debugs are required for
         * other then iEngine Components) put the actual calls.
         */


            #define IENG_MALLOC(size)  APIMalloc(size)

            #define IENG_REALLOC(ptr,newSize) APIRealloc(ptr,newSize)

            #define IENG_FREE(ptr)  APIFree(ptr)

        #endif /* iTVENG_IENGINE_HEAP_MEM_DEBUG */

        /************************************************************************/
        /*            Browser heap debug defines and declarations               */
        /************************************************************************/

        /* TODO: */

        /************************************************************************/
        /*            VmEngine heap debug defines and declarations              */
        /************************************************************************/

        /* TODO: */

    #endif /* iTVENGINE_HEAP_MEMORY_DIAGNOSTIC_ENABLED */

    /****************** COMPONENT HEAP DIAGNOSTICS ENDS HERE *************************/

#else /* if NOT iTVENGINE_MEMORY_DIAGNOSTIC_ENABLED */

    /* If not iTVENGINE_MEMORY_DIAGNOSTIC_ENABLED (Wrappers) put the actual calls */

    /* iEngine Heap actual function Replacement */

        #define IENG_MALLOC(size)  APIMalloc(size)

        #define IENG_REALLOC(ptr,newSize) APIRealloc(ptr,newSize)

        #define IENG_FREE(ptr)  APIFree(ptr)

#endif /* iTVENGINE_MEMORY_DIAGNOSTIC_ENABLED */
/*************XXXXXX************* iTVENGINE_MEMORY_DIAGNOSTIC_ENABLED ENDS HERE ************XXXXXXXX**************/


/*************XXXXXX************* INTERACTIVE_COMPONENT_DEBUG_PRINTS_ENABLED STARTS HERE ************XXXXXXXX**************/

/* TODO: */

/*************XXXXX*********** INTERACTIVE_COMPONENT_DEBUG_PRINTS_ENABLED ENDS HERE **********XXXXXX**********/


#endif /* API_UTIL_H */









