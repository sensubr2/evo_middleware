/* ***********************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
***************************************************************************************
*
*  Task/Module Name	:	Animagik
*  File Name        :	axlogger.hpp
*  Description		:	Interface to define macros for logging
*  Author		    :	Isha Dave
*
***************************************************************************************/

#ifndef __AXLOGGER_HPP__
#define __AXLOGGER_HPP__

extern "C" void PDdbg_msg(const char *msg, ...);

#ifndef __FUNCTION__
#define __FUNCTION__ " " /* do not print function name */
#endif
#include "type.h" // required for few data-types that cannot be changed to animagik datatypes

#define AX_DEBUG_LOCATION      AXLogger::updateLogLocation(__FILE__ ,__FUNCTION__ ,__LINE__ )
#define MAX_FILE_NAME_SIZE (64)
#define MAX_FUNC_NAME_SIZE (128)
#define MAX_DEBUG_MSG_SIZE (1024)
#define AX_DEFAULT_DEBUG  606 // Hardcoded value for (XDBG_BIT_ID(CORE_SEVERITY_CRITICAL) | XDBG_BIT_ID(CORE_SEVERITY_WARNING) | XDBG_BIT_ID(CORE_SEVERITY_CAUTION) | XDBG_BIT_ID(CORE_SEVERITY_MILESTONE) | XDBG_BIT_ID(CORE_SEVERITY_HIGH_REPORT) | XDBG_BIT_ID(CORE_SEVERITY_LEVEL_API))

/*Used to print the child node of the animator*/
/*#define AX_DEBUG_PRINT_CHILD*/

/*  Caution - DO NOT CHANGE THESE VALUES unless XDebug changes.
    These values are equivalent to xdebug severities
*/
typedef enum
{
    /**
    * Severity Fatal -Unrecoverable error and Triggers Assert.
    */
    CVR_FTL = 0,

    /**
    * Severity Error - Unrecoverable error but No Assert Triggered.
    */
    CVR_ERR = 1,

    /**
    * Severity Warning - errors from which component can recover.
    */

    CVR_WRN = 2,

    /**
    * Severity Caution - Indicates unexpected flow eg: Depricated code.
    */
    CVR_CTN = 3,

    /**
    * Severity Milestone - Report major events.
    */
    CVR_MJR = 4,

    /**
    * Severity High report - Report Frequent Traces.
    */
    CVR_FRQ = 6,

    /**
    * Severity API - Function Entry-Exit logs.
    */
    CVR_API = 9,

    CVR_MAX
}AXDBGLogSeverity;

typedef enum
{
    /*For Animator*/
    MOD_ANIMATOR,

    /* Animation which includes Basic, Sequence, Parallel, 3DBasic, Delay, Loop Animation */
    MOD_ANIM,

    /* Effect */
    MOD_EFFECT,

   /* Interface module */
    MOD_IF,

    /* Effect */
    MOD_MEM,

    MOD_MAX

}AXDBGCompID;


class AXLogger
{
    public:
        static AX_UINT8 debugModuleSeverity[MOD_MAX][CVR_MAX];
        static AX_UINT8 fileName[MAX_FILE_NAME_SIZE];
        static AX_UINT8 functionName[MAX_FUNC_NAME_SIZE];
        static AX_UINT32 lineNo;
        static AX_UINT8 printBuffer[MAX_DEBUG_MSG_SIZE];
        static AX_INT32 xDebugRegisterStatus;
        static AX_UINT8 animagicCompId;

        /**
        *   Animagic debug initialization
        */
        static void init(void);

        /**
        * Register with xdebug
        */
        void registerWithXDebug(void);

        void lock(); /**Isha - ask why required*/
        void unlock();

        /**
        * output to console or disk
        */
       static  void sendOutput(AX_UINT8 severity, AX_UINT8 subComponent, const char *msg, ...);

        /**
        * Updates Filename,function name,line number of debug log.
        */
       static void updateLogLocation(const char* fileName, const char* funcName, AX_UINT32 lineNo);
};

#ifdef AX_V3_DEBUG
/* DEBUG MACRO for LOGs */
#define DBG(params) do{                             \
                        /**AXDebug_lock(); */       \
                        AX_DEBUG_LOCATION;          \
                        AXLogger::sendOutput params;\
                        /** AXDebug_unlock(); */    \
                    }while(0)

/* OTHER DEBUGGING MACROS */
#define AX_STUB_CRASH_N_BURN(x) do { DBG((CVR_FTL, MOD_ANIM,x)); }while(1) /** ALERT!! INFINITE LOOP */
#define AX_ASSERT(x) do { if (!(x)) { DBG((CVR_FTL, MOD_ANIM, "Assertion Failed!"));} } while(0)
#else
#define DBG(params)
#define AX_STUB_CRASH_N_BURN(x)
#define AX_ASSERT(x)
#endif /*AX_V3_DEBUG*/

#endif


