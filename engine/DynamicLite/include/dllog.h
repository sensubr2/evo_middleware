/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name         :  DynamicLite                                        *
*  Task/Module Name     :  DynamicLite                                        *
*  File Name            :  dllog.h                                            *
*  Author               :  Rajendra R                                         *
*  Originated           :  Jun 08 2011                                        *
*                                                                             *
*  Description          :  Interface to define macros for logging             *
*                       :                                                     *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author:          $$Date:                              *
*                                                                             *
******************************************************************************/

typedef enum
{
    DL_LOG_SEVERITY_FATAL     = 0,  /* Anything from which the STB cannot recover */
    DL_LOG_SEVERITY_ERROR     = 1,  /* Critical errors from which there is no recovery code */
    DL_LOG_SEVERITY_WARNING   = 2,  /* Intended for errors from which the component can recover */
    DL_LOG_SEVERITY_CAUTION   = 3,  /* Should be used for any unexpected flow */
    DL_LOG_SEVERITY_NOTICE    = 4,  /* To report major events in normal flow (this is called NOTICE) */
    DL_LOG_SEVERITY_DEBUG     = 5,  /* For normal trace messages (this is called DEBUG) */
    DL_LOG_SEVERITY_API       = 6,
    DL_LOG_SEVERITY_NONE      = 7
}DL_LOG_SEVERITY;

#ifdef _DEBUG
#define DL_ALL_DBG
extern UBYTE g_dl_comp_id; /*Dynamic Lite component id */
#endif

#define DL_LOG_NORMAL_DBG \
    (XDBG_BIT_ID(DL_LOG_SEVERITY_ERROR) | XDBG_BIT_ID(DL_LOG_SEVERITY_WARNING) | \
    XDBG_BIT_ID(DL_LOG_SEVERITY_CAUTION) | XDBG_BIT_ID(DL_LOG_SEVERITY_NOTICE) | \
    XDBG_BIT_ID(DL_LOG_SEVERITY_DEBUG) | XDBG_BIT_ID(DL_LOG_SEVERITY_API) | \
    XDBG_BIT_ID(DL_LOG_SEVERITY_NONE))

/*  Error and Fatal logs are needed to be enabled for all the modules all the time.
 *  FATAL LOGS refers to some wrong memory allocation etc.
 */
#ifdef _DEBUG
    #define DL_INFO_HDR             DLDebugHeader(DL_LOG_SEVERITY_NOTICE,COMP_ID,__FILE__,"",__LINE__)
    #define DL_ERROR_HDR            DLDebugHeader(DL_LOG_SEVERITY_ERROR,COMP_ID,__FILE__,"",__LINE__)
    #define DL_FATAL_HDR            DLDebugHeader(DL_LOG_SEVERITY_FATAL,COMP_ID,__FILE__,"",__LINE__)
    #define DL_ERROR_DBG(params)    DLDebug params
    #define DL_FATAL_DBG(params)    DLDebug params
#else
    #define DL_INFO_HDR
    #define DL_ERROR_HDR
    #define DL_FATAL_HDR
    #define DL_ERROR_DBG(params)
    #define DL_FATAL_DBG(params)
#endif

/* ENTRY/EXIT Logs should be ON only when the DL_ENTRY_EXIT_DBG is enabled in makefile */
/* It should be OFF otherwise                                                           */
#if (defined _DEBUG && defined DL_ENTRY_EXIT_DBG)
    #define DL_ENTRY_HDR            DLDebugHeader(DL_LOG_SEVERITY_API,COMP_ID,__FILE__,"",__LINE__)
    #define DL_EXIT_HDR             DLDebugHeader(DL_LOG_SEVERITY_API,COMP_ID,__FILE__,"",__LINE__)
    #define DL_ENTRY_DBG(params)    DL_ENTRY_HDR; DLDebug params
    #define DL_EXIT_DBG(params)     DL_EXIT_HDR; DLDebug params
#else
    #define DL_ENTRY_HDR
    #define DL_EXIT_HDR
    #define DL_ENTRY_DBG(params)
    #define DL_EXIT_DBG(params)

#endif

/* Feature specific logs EPGE_FEATURE_DBG */
#if ( defined _DEBUG && (defined DL_DLDATABSE_DEBUG || defined DL_ALL_DBG))
#define DL_DLDATABSE_DBG(params)   \
               DL_INFO_HDR;       \
               DLDebug params
#else
#define DL_DLDATABSE_DBG(params)
#endif

#if ( defined _DEBUG && (defined DL_DLFILE_DEBUG || defined DL_ALL_DBG))
#define DL_DLFILE_DBG(params)   \
               DL_INFO_HDR;       \
               DLDebug params
#else
#define DL_DLFILE_DBG(params)
#endif

#if ( defined _DEBUG && (defined DL_DLMHC_DEBUG || defined DL_ALL_DBG))
#define DL_DLMHC_DBG(params)   \
               DL_INFO_HDR;       \
               DLDebug params
#else
#define DL_DLMHC_DBG(params)
#endif

#if ( defined _DEBUG && (defined DL_DLPARSER_DEBUG || defined DL_ALL_DBG))
#define DL_DLPARSER_DBG(params)   \
               DL_INFO_HDR;       \
               DLDebug params
#else
#define DL_DLPARSER_DBG(params)
#endif

#if ( defined _DEBUG && (defined DL_DLPERSIST_DEBUG || defined DL_ALL_DBG))
#define DL_DLPERSIST_DBG(params)   \
               DL_INFO_HDR;       \
               DLDebug params
#else
#define DL_DLPERSIST_DBG(params)
#endif


#if ( defined _DEBUG && (defined DL_DLUTIL_DEBUG))
#define DL_DLUTIL_DBG(params)   \
               DL_INFO_HDR;       \
               DLDebug params
#else
#define DL_DLUTIL_DBG(params)
#endif

#if ( defined _DEBUG && (defined DL_DYNAMICLITE_DEBUG || defined DL_ALL_DBG))
#define DL_DYNAMICLITE_DBG(params)   \
               DL_INFO_HDR;       \
               DLDebug params
#else
#define DL_DYNAMICLITE_DBG(params)
#endif

#ifdef FEATURE_NGBH_SUPPORT
#if ( defined _DEBUG && (defined DL_DLCONV_DEBUG || defined DL_ALL_DBG))
#define DL_DLJSONCONVERT_DBG(params)   \
               DL_INFO_HDR;       \
               DLDebug params
#else
#define DL_DLJSONCONVERT_DBG(params)
#endif
#endif /* FEATURE_NGBH_SUPPORT */

/*****************************Defines for the logs*****************************/
#define     DL_MAX_FILE_NAME_SIZE  (32)
#define     DL_MAX_FUNC_NAME_SIZE  (64)
#define     DL_MAX_DEBUG_MSG_SIZE  (256)

/*********************************************************************/
/* Function:    DLDebugRegisterCompXDebug                            */
/*                                                                   */
/* Description: Registers the component Dynamic Lite with XDebug     */
/*              module and returns the id Creates the Debug Header   */
/*                                                                   */
/* Returns:     void                                                 */
/*                                                                   */
/* Parameters:  const char* compName, UBYTE *compId                  */
/*********************************************************************/
STATUS DLDebugRegisterCompXDebug(const char* compName, UBYTE *compId);

/*********************************************************************/
/* Function:    DLDebugHeader                                        */
/*                                                                   */
/* Description: Creates the Debug Header                             */
/*                                                                   */
/*                                                                   */
/* Returns:     void                                                 */
/*                                                                   */
/* Parameters:  ULONG  type, const UBYTE comp_id,                    */
/*              const char* fileName, const char* funcName,          */
/*              ULONG nLine                                          */
/*********************************************************************/
void DLDebugHeader (ULONG  type, const UBYTE comp_id,
                    const char* fileName, const char* funcName,ULONG nLine);

/*********************************************************************/
/* Function:    DLDebug                                              */
/*                                                                   */
/* Description: Prints the Debug message along with header created   */
/*                                                                   */
/* Returns:     void                                                 */
/*                                                                   */
/* Parameters:  const char *msg, ...                                 */
/*********************************************************************/
void DLDebug (const char *msg, ...);

