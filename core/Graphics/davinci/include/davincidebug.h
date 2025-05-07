/* *************************************************************************************
*  Copyright (c) 2010  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    :  Davinci
*  File Name           :  davincidebug.h
*  Description         :  Interface to define macros for logging
*  Author              :  Shailesh Alva
*  Originated          :
*
***************************************************************************************
*
*  Last Modification
*  -------------------------------------------------------
*  $Revision:   $$Author:janakiramr     $$Date: 2011 Sept 12    $
*
***************************************************************************************/
#ifndef DAVINCIDEBUG_H_INCLUDED
#define DAVINCIDEBUG_H_INCLUDED

#ifdef __cplusplus
extern "C" {
#endif


#ifdef GRAPHICS_DEBUG

#ifdef DAVINCI_DEBUG_ENABLED
#define DAVINCI_DEBUG_HEAP_STATS
#endif


#ifndef __FUNCTION__
#define __FUNCTION__ " " 
#endif

#ifdef HDI_IMPLEMENTATION
#ifndef __func__
#define __func__ " " 
#endif
#endif

#ifdef STBS_PLATFORM
#undef __func__
#define __func__  __FUNCTION__ 
#endif

#define DAVINCI_DEBUG_LOCATION   davinciDebug_logLocation(__FILE__ ,__func__ ,__LINE__ )


/*  DO NOT CHANGE THESE VALUES unless XDebug changes -
    These values are equivalent to xdebug severities
*/
typedef enum 
{
    CVR_FTL = 0,   /* Severity Fatal -Unrecoverable error and Triggers Assert */
    CVR_ERR = 1,   /* Severity Error - Unrecoverable error but No Assert Triggered */
    CVR_WRN = 2,   /* Severity Warning - errors from which component can recover*/
    CVR_CTN = 3,   /* Severity Caution - Indicates unexpected flow eg: Depricated code*/
    CVR_MJR = 4,   /* Severity Milestone - Report major events*/
    CVR_FRQ = 6,   /* Severity High report - Report Frequent Traces*/
    CVR_API = 9,   /* Severity API - Function Entry-Exit logs */
    CVR_MAX
}DavinciDBGLogSeverity;

typedef enum
{
    MOD_FON,     /* Module Font Engine */
    MOD_DAL,     /* Module Driver Adaptation layer (CDI,HDI)*/
    MOD_IMG,     /* Module Image  Decoder */
    MOD_LGC,     /* Module Legacy */
    MOD_DV3,     /* Module Davinci3 */
    MOD_STT,     /* Module SubTitle */
    MOD_MEM,    /* For Memory Usage Statistics - for both CMM and Heap */
    MOD_REF,     /* Module Refresh Task (Compositor) */
    MOD_PRF,    /* For Graphic Profiling */
    MOD_PLN,     /* For Plane related debugs */
    MOD_DV3D,    /* For opengl 3d */
    MOD_SRV,     /* For Multi process Services */  
    MOD_CHE,     /* Module cache */
    MOD_TRD,     /* For Worker Thread Debug Logs*/ 
    MOD_FP,     /* For Native FP */
    MOD_FPS,     /* For Frame Rate */
    MOD_APPS,     /* For info about the 3rd Party app launch */
    MOD_MAX        
}DavinciDBGCompID;

#ifdef DAVINCI_ENABLE_CANVAS_VALIDATION
void davinciDebug_enableCanvasValidation(void);
#endif

void davinciDebug_init(void);
void davinciDebug_RegisterWithXDebug(void); 
void davinciDebug_enableComponentSeverity(UBYTE module, UBYTE severity, BOOLEAN enableLogs); /* control what should be logged */
void davinciDebug_lock(void);
void davinciDebug_unlock(void);
void davinciDebug_output(UBYTE severity, UBYTE subComponent, const char *msg, ...);
void davinciDebug_logLocation(const char* fileName, const char* funcName, ULONG lineNo); /* Updates Filename,function name,line number of debug log. */
void davinciDebug_UpdateDebugConfigStatus(void);
void davinciDebug_printUnicodeString(USHORT *string);


/* DEBUG MACRO for LOGs */
#define DBG(CVR_MOD_LOG) do{     /* davinciDebug_lock(); */ DAVINCI_DEBUG_LOCATION; \
                            davinciDebug_output CVR_MOD_LOG; \
                            /* davinciDebug_unlock(); */ \
                      }while(0)

/* OTHER DEBUGGING MACROS */
#define DAVINCI_STUB_CRASH_N_BURN(x) do { DBG((CVR_FTL, MOD_DV3,x)); }while(1) /* ALERT!! INFINITE LOOP */
#define DAVINCI_ASSERT(x) do { if (!(x)) { DBG((CVR_FTL, MOD_DV3, "Assertion Failed!"));} } while(0)
#define DAVINCI_DBG_PRINT_ON_ERROR(RET_STATUS, _MOD_NAME_) do { if (!(RET_STATUS)) { DBG((CVR_ERR, _MOD_NAME_, "Failed To Execute! Status[%x]", RET_STATUS));} } while(0)
#else
#define DBG(CVR_MOD_LOG) 
#define DAVINCI_STUB_CRASH_N_BURN(x) 
#define DAVINCI_ASSERT(x) 
#define DAVINCI_DBG_PRINT_ON_ERROR(__STATUS__, __MOD_NAME__)  
#endif

#ifdef __cplusplus
}
#endif

#endif

