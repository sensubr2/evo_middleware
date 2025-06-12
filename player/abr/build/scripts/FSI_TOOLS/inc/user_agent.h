/*
    Copyright (c) NDS Limited 2007-2012

    P R O P R I E T A R Y  &  C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

//! \defgroup UAInitAPI   User Agent initialization API
//! \brief The User Agent initialization API, to integrate User Agent in your project.
//!
//! This API is rarely used, because is useful once per project, when integrating
//! User Agent to a new project, or for understanding the initialization process of
//! User Agent for already integrated projects.

//! \defgroup UAPublicAPI User Agent public API
//! \brief The User Agent public API, for users to send commands to User Agent.
//!
//! Use this API to send commands to User Agent with a C API. This let an integrator or
//! a developer to send commands in code instead of another method like the interactive
//! menu or RProf. This is a lower level access to User Agent, that can be useful for
//! some investigations.

#ifndef __USER_AGENT_H__
#define __USER_AGENT_H__

#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

#include <unistd.h>
#include <fcntl.h>
#include <semaphore.h>
#include <poll.h>
#include <sys/stat.h>

#include <fcntl.h>

#include "gfx_input.h"

#include "diag.h"
#include "diag_log.h"

#include "memman_api.h"

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

#ifndef FSI_TEST_OK
#define FSI_TEST_OK 0
#endif  // FSI_TEST_OK
#ifndef FSI_TEST_ERROR
#define FSI_TEST_ERROR 1
#endif  // FSI_TEST_ERROR

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

#define FSI_UA_CLIENT_NAME_MAX_LEN 16U

#define FSI_UA_SVR_PROCESS_SHORT "SVR"
#define FSI_UA_SCD_PROCESS_SHORT "SCD"
#define FSI_UA_MWS_PROCESS_SHORT "MWS"
#define FSI_UA_APP_PROCESS_SHORT "APP"
#define FSI_UA_CAK_PROCESS_SHORT "CAK"
#define FSI_UA_FSP_PROCESS_SHORT "FSP"

enum FSI_UA_PROCESS_ID_LIST
{
   FSI_UA_PROCESS_ID_SCD    /*  0 */
  ,FSI_UA_PROCESS_ID_MWS    /*  1 */
  ,FSI_UA_PROCESS_ID_APP    /*  2 */
  ,FSI_UA_PROCESS_ID_CAK    /*  3 */
  ,FSI_UA_PROCESS_ID_FSP    /*  4 */
  ,FSI_UA_LEGACY_MAX_CLIENT /*  5 */
};

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

// FSI_UA_CMD_LIST
//
//! \ingroup UAPublicAPI
//
//! \brief Command identifiers.
//
//! Enumerate all the possible command identifiers. Note that `FSI_UA_CMD_PLUGIN_ACTIONxx`
//! commands are reserved for plugins. Only built-in commands are documented here.

enum FSI_UA_CMD_LIST
{
    FSI_UA_CMD_CLIENT_REGISTER, // Internal command
    FSI_UA_CMD_SHUTDOWN,
    FSI_UA_CMD_TEST_FIFO,
    FSI_UA_CMD_POOLS_USAGE,
    FSI_UA_CMD_TAG_MEMORY_MARKER,
    FSI_UA_CMD_THREAD_INFO,
    FSI_UA_CMD_THREAD_INFO_CSV,
    FSI_UA_CMD_SWITCH_PROFILING,
    FSI_UA_CMD_CRASH,
    FSI_UA_CMD_TRIGGER_FILE,
    // Legacy commands
    FSI_UA_CMD_CHECK_MEMORY_USAGE,
    FSI_UA_CMD_CHECK_POOL_USAGE_CSV,
    // New commands
#ifdef  FSI_UA_REGISTERED_COMMAND
#ifdef  WEBKITQT
    FSI_UA_CMD_WEBKITQT_MEMORY_USAGE,
    FSI_UA_CMD_WEBKITQT_CHECK_MEMORY_USAGE,
    FSI_UA_CMD_WEBKITQT_CHECK_MEMORY_USAGE_CSV,
#endif  // WEBKITQT
#endif  // FSI_UA_REGISTERED_COMMAND
    // Every new command must be added before this comment.
    FSI_UA_CMD_HELP = 100,
    FSI_UA_CMD_PLUGIN_ACTION00,
    FSI_UA_CMD_PLUGIN_ACTION01,
    FSI_UA_CMD_PLUGIN_ACTION02,
    FSI_UA_CMD_PLUGIN_ACTION03,
    FSI_UA_CMD_PLUGIN_ACTION04,
    FSI_UA_CMD_PLUGIN_ACTION05,
    FSI_UA_CMD_PLUGIN_ACTION06,
    FSI_UA_CMD_PLUGIN_ACTION07,
    FSI_UA_CMD_PLUGIN_ACTION08,
    FSI_UA_CMD_PLUGIN_ACTION09,
    FSI_UA_CMD_PLUGIN_ACTION10,
    FSI_UA_CMD_PLUGIN_ACTION11,
    FSI_UA_CMD_PLUGIN_ACTION12,
    FSI_UA_CMD_PLUGIN_ACTION13,
    FSI_UA_CMD_PLUGIN_ACTION14,
    FSI_UA_CMD_PLUGIN_ACTION15,
    FSI_UA_CMD_PLUGIN_ACTION16,
    FSI_UA_CMD_PLUGIN_ACTION17,
    FSI_UA_CMD_PLUGIN_ACTION18,
    FSI_UA_CMD_PLUGIN_ACTION19,
    FSI_UA_CMD_PLUGIN_ACTION20,
    FSI_UA_CMD_PLUGIN_ACTION21,
    FSI_UA_CMD_PLUGIN_ACTION22,
    FSI_UA_CMD_PLUGIN_ACTION23,
    FSI_UA_CMD_PLUGIN_ACTION24,
    FSI_UA_CMD_PLUGIN_ACTION25,
    FSI_UA_CMD_PLUGIN_ACTION26,
    FSI_UA_CMD_PLUGIN_ACTION27,
    FSI_UA_CMD_PLUGIN_ACTION28,
    FSI_UA_CMD_PLUGIN_ACTION29,
    FSI_UA_CMD_PLUGIN_ACTION30,
    FSI_UA_CMD_PLUGIN_ACTION31,
    FSI_UA_CMD_PLUGIN_ACTION32,
    FSI_UA_CMD_PLUGIN_ACTION33,
    FSI_UA_CMD_PLUGIN_ACTION34,
    FSI_UA_CMD_PLUGIN_ACTION35,
    FSI_UA_CMD_PLUGIN_ACTION36,
    FSI_UA_CMD_PLUGIN_ACTION37,
    FSI_UA_CMD_PLUGIN_ACTION38,
    FSI_UA_CMD_PLUGIN_ACTION39,
    FSI_UA_CMD_PLUGIN_ACTION40,
    FSI_UA_CMD_PLUGIN_ACTION41,
    FSI_UA_CMD_PLUGIN_ACTION42,
    FSI_UA_CMD_PLUGIN_ACTION43,
    FSI_UA_CMD_PLUGIN_ACTION44,
    FSI_UA_CMD_PLUGIN_ACTION45,
    FSI_UA_CMD_PLUGIN_ACTION46,
    FSI_UA_CMD_PLUGIN_ACTION47,
    FSI_UA_CMD_PLUGIN_ACTION48,
    FSI_UA_CMD_PLUGIN_ACTION49,
    FSI_UA_CMD_LAST
};

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

// FSI_UA_COMMON_CONTEXT_LIST
//
//! \ingroup UAPublicAPI
//
//! \brief Generic command context.

enum FSI_UA_COMMON_CONTEXT_LIST
{
   FSI_UA_COMMON_CONTEXT_INDEX  /*  0 */
  ,FSI_UA_COMMON_CONTEXT_STATUS /*  1 */
  ,FSI_UA_COMMON_CONTEXT_NUMBER /*  2 */
};

/**** Memman Check Pool Usage ****/

enum FSI_UA_CHECK_MEMORY_USAGE_CONTEXT_LIST
{
   FSI_UA_CHECK_MEMORY_USAGE_CONTEXT_INDEX  /*  0 */
  ,FSI_UA_CHECK_MEMORY_USAGE_CONTEXT_STATUS /*  1 */
  ,FSI_UA_CHECK_MEMORY_USAGE_CONTEXT_NAME   /*  2 */
  ,FSI_UA_CHECK_MEMORY_USAGE_CONTEXT_USED   /*  3 */
  ,FSI_UA_CHECK_MEMORY_USAGE_CONTEXT_MAX    /*  4 */
  ,FSI_UA_CHECK_MEMORY_USAGE_CONTEXT_TOTAL  /*  5 */
  ,FSI_UA_CHECK_MEMORY_USAGE_CONTEXT_NUMBER /*  6 */
};

/**** Memman Check Pools Usage - CSV version ****/

enum FSI_UA_CHECK_POOLS_USAGE_CSV_CONTEXT_LIST
{
   FSI_UA_CHECK_POOL_USAGE_CSV_CONTEXT_INDEX     /*  0 */
  ,FSI_UA_CHECK_POOL_USAGE_CSV_CONTEXT_STATUS    /*  1 */
  ,FSI_UA_CHECK_POOL_USAGE_CSV_CONTEXT_NAME      /*  2 */
  ,FSI_UA_CHECK_POOL_USAGE_CSV_CONTEXT_FILEDESC  /*  3 */
  ,FSI_UA_CHECK_POOL_USAGE_CSV_CONTEXT_FILENAME  /*  4+16 */
};

/**** Memman Tag Memory Marker ****/

enum FSI_UA_TAG_MEMORY_MARKER_CONTEXT_LIST
{
   FSI_UA_TAG_MEMORY_MARKER_CONTEXT_INDEX  /*  0 */
  ,FSI_UA_TAG_MEMORY_MARKER_CONTEXT_STATUS /*  1 */
  ,FSI_UA_TAG_MEMORY_MARKER_CONTEXT_NUMBER /*  2 */
};

/**** SystemUtil Thread Info ****/

enum FSI_UA_SU_THREAD_INFO_CONTEXT_LIST
{
   FSI_UA_SU_THREAD_INFO_CONTEXT_INDEX  /*  0 */
  ,FSI_UA_SU_THREAD_INFO_CONTEXT_STATUS /*  1 */
  ,FSI_UA_SU_THREAD_INFO_CONTEXT_NAME   /*  2 */
};

enum FSI_UA_SU_THREAD_INFO_CSV_CONTEXT_LIST
{
   FSI_UA_SU_THREAD_INFO_CSV_CONTEXT_INDEX    /*  0 */
  ,FSI_UA_SU_THREAD_INFO_CSV_CONTEXT_STATUS   /*  1 */
  ,FSI_UA_SU_THREAD_INFO_CSV_CONTEXT_NAME     /*  2 */
  ,FSI_UA_SU_THREAD_INFO_CSV_CONTEXT_FILEDESC /*  3 */
  ,FSI_UA_SU_THREAD_INFO_CSV_CONTEXT_FILENAME /*  4+16 */
};

#ifdef  FSI_UA_REGISTERED_COMMAND
#ifdef  WEBKITQT
/**** SystemUtil WebKit/Qt Memory Usage - DIAG version ****/

enum FSI_UA_WEBKITQT_MEMORY_USAGE_CONTEXT_LIST
{
   FSI_UA_WEBKITQT_MEMORY_USAGE_CONTEXT_INDEX             /*  0 */
  ,FSI_UA_WEBKITQT_MEMORY_USAGE_CONTEXT_STATUS            /*  1 */
  ,FSI_UA_WEBKITQT_MEMORY_USAGE_CONTEXT_MALLOC_NB         /*  2 */
  ,FSI_UA_WEBKITQT_MEMORY_USAGE_CONTEXT_MALLOC_SIZE       /*  3 */
  ,FSI_UA_WEBKITQT_MEMORY_USAGE_CONTEXT_OSALLOC_SIZE      /*  4 */
  ,FSI_UA_WEBKITQT_MEMORY_USAGE_CONTEXT_GFX_ALLOC_NB      /*  5 */
  ,FSI_UA_WEBKITQT_MEMORY_USAGE_CONTEXT_GFX_ALLOC_SIZE    /*  6 */
  ,FSI_UA_WEBKITQT_MEMORY_USAGE_CONTEXT_GC_THRESHOLD      /*  7 */
  ,FSI_UA_WEBKITQT_MEMORY_USAGE_CONTEXT_RESTART_THRESHOLD /*  8 */
  ,FSI_UA_WEBKITQT_MEMORY_USAGE_CONTEXT_NUMBER            /*  9 */
};

/**** SystemUtil WebKit/Qt Memory Usage - CSV version ****/

enum FSI_UA_WEBKITQT_MEMORY_USAGE_CSV_CONTEXT_LIST
{
   FSI_UA_WEBKITQT_MEMORY_USAGE_CSV_CONTEXT_INDEX     /*  0 */
  ,FSI_UA_WEBKITQT_MEMORY_USAGE_CSV_CONTEXT_STATUS    /*  1 */
  ,FSI_UA_WEBKITQT_MEMORY_USAGE_CSV_CONTEXT_NAME      /*  2 */
  ,FSI_UA_WEBKITQT_MEMORY_USAGE_CSV_CONTEXT_FILEDESC  /*  3 */
  ,FSI_UA_WEBKITQT_MEMORY_USAGE_CSV_CONTEXT_FILENAME  /*  4+16 */
};
#endif  // WEBKITQT
#endif  // FSI_UA_REGISTERED_COMMAND

#define FSI_UA_MAX_CONTEXT_NUMBER FSI_UA_CHECK_POOL_USAGE_CSV_CONTEXT_FILENAME+16

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

// FSI_UA_OUTPUT_Traces
//
//! \ingroup UAPublicAPI
//
//! \brief Configure User Agent command traces output.
//
//! This structure is currently unused, because traces output currently does not need
//! any configuration.

typedef struct FSI_UA_OUTPUT_Traces_Struct
{
} FSI_UA_OUTPUT_Traces;

// FSI_UA_OUTPUT_CSV
//
//! \ingroup UAPublicAPI
//
//! \brief Configure User Agent command CSV output.
//
//! This structure let the User Agent caller to configure the CSV output. Note that not
//! all commands support CSV output. Check the command documentation for details.

typedef struct FSI_UA_OUTPUT_CSV_Struct
{
    const char *pathName;   //!< \brief Input   : The absolute path where to set the CSV file(s).
    int fd;                 //!< \brief Internal: The CSV file descriptor.
                            //!<        Callers should set this field to 0 before calling User Agent.
} FSI_UA_OUTPUT_CSV;

// FSI_UA_OUTPUT_RProf
//
//! \ingroup UAPublicAPI
//
//! \brief Configure User Agent command RProf output.
//
//! This structure is reserved for the RProf sub component. It lets to configure
//! the User Agent command output for RProf. Note that not all commands support
//! RProf output. Check the command documentation for details.

typedef struct FSI_UA_OUTPUT_RProf_Struct
{
    void *ctxt;       //!< \brief Input   : A pointer to the RProf context.
    void *callback;   //!< \brief Input   : An optional callback that depend on the command.
                      //!<                  See command documentation for callback details.
} FSI_UA_OUTPUT_RProf;

// FSI_UA_Output_Union
//
//! \ingroup UAPublicAPI
//
//! \brief Configure User Agent command output.
//
//! This union aggregate all the output channels configuration. Depending on the
//! channel output chosen in FSI_UA_CommandContext.output, the relevant structure
//! in this union is used.

typedef union FSI_UA_Output_Union
{
    //! \brief Used if FSI_UA_CommandContext.output is FSI_UA_CMD_OUTPUT_TRACES or FSI_UA_CMD_OUTPUT_TRACES_V2.
    FSI_UA_OUTPUT_Traces traces;
    //! \brief Used if FSI_UA_CommandContext.output is FSI_UA_CMD_OUTPUT_CSV or FSI_UA_CMD_OUTPUT_CSV_V2.
    FSI_UA_OUTPUT_CSV    csv;
    //! \brief Used if FSI_UA_CommandContext.output is FSI_UA_CMD_OUTPUT_RPROF.
    FSI_UA_OUTPUT_RProf  rprof;
} FSI_UA_Output;

// FSI_UA_CommandContext
//
//! \ingroup UAPublicAPI
//
//! \brief Configure User Agent command.
//
//! This structure is the start point for a User Agent caller. This is the one that
//! will be passed to all command sending functions.
//!
//! Before calling a User Agent command, the user must instantiate a structure of this
//! type, all necessary sub structures, and fill them.

typedef struct FSI_UA_CommandContext_Struct
{
    //! \brief Input : Id of the command.
    //!        See \ref FSI_UA_CMD_LIST for possible values.
    uint16_t command;

    //! \brief Input : Id of the output channel chosen for this command.
    //!        See \ref FSI_UA_CMD_OUTPUT for possible values.
    uint16_t output;

    //! \brief Output : User Agent reports here the number of time this command id has
    //!        been executed since User Agent is alive, starting from 0 (you can also
    //!        consider this is the number this command id has been executed before this
    //!        execution). Each command maintain its own counter. RProf is considered as
    //!        an exception: it does not increment the counter.
    //!        User Agent also report this number in most command result traces (when
    //!        traces output are requested or imposed).
    uint16_t index;

    //! \brief Output: The command status (0: success, other values depend of the command).
    uint16_t status;

    //! \brief Input and/or output data specific to the command.
    //!        Some commands has no such parameters. In such cases, this field should be
    //!        null. For the commands that have such parameters, this field is generally
    //!        a pointer to a specific structure. See each command documentation for
    //!        details.
    void    *cmdData;

    //! \brief Output parameters for the command. This field is a union of structures,
    //!        and the structure to use depend on the \ref output field.
    FSI_UA_Output outputParams;
} FSI_UA_CommandContext;

// FSI_UA_CMD_DATA_PoolsUsage
//
//! \ingroup UAPublicAPI
//
//! \brief Output data for the command FSI_UA_CMD_POOLS_USAGE.
//
//! This structure is dedicated to the FSI_UA_CMD_POOLS_USAGE command, and should be
//! pointed by FSI_UA_CommandContext.cmdData when calling it. It is good hygiene to set
//! its fields to 0 before calling the command, however its not mandatory (User Agent
//! will do this cleanup before executing the command).
//!
//! It contains only output parameters. This is a summary of the pools usage for all
//! User Agent clients (processes).

typedef struct FSI_UA_CMD_DATA_PoolsUsage_Struct
{
    size_t size;   //!< Output: Summed size of all pools (all processes).
    size_t free;   //!< Output: Summed free size of all pools (all processes).
    size_t peak;   //!< Output: Summed peak size allocated of all pools (all processes).
} FSI_UA_CMD_DATA_PoolsUsage;

// FSI_UA_CMD_DATA_Crash
//
//! \ingroup UAPublicAPI
//
//! \brief Input data for the command FSI_UA_CMD_CRASH.
//
//! This structure is dedicated to the FSI_UA_CMD_CRASH command, and must be
//! pointed by FSI_UA_CommandContext.cmdData when calling it.
//!
//! It contains only an input parameter: the client id of the process to crash.
//! Its value is unchanged by the command execution.

typedef struct FSI_UA_CMD_DATA_Crash_Struct
{
    int clientId;        //!< Input : Id of the client to crash.
} FSI_UA_CMD_DATA_Crash;

#ifdef  FSI_UA_REGISTERED_COMMAND
#ifdef  WEBKITQT
// FSI_UA_CMD_DATA_WebKitQtMemoryUsage
//
//! \ingroup UAPublicAPI
//
//! \brief Output data for the command FSI_UA_CMD_WEBKITQT_MEMORY_USAGE.
//
//! This structure is dedicated to the FSI_UA_CMD_WEBKITQT_MEMORY_USAGE, and should be
//! pointed by FSI_UA_CommandContext.cmdData when calling it. It is good hygiene to set
//! its fields to 0 before calling the command, however its not mandatory (User Agent
//! will do this cleanup before executing the command).
//!
//! It contains only output parameters. This is a summary of the WebKit/Qt memory usage.

typedef struct FSI_UA_CMD_DATA_WebKitQtMemoryUsage_Struct
{
    size_t mallocNb;         //!< Output: Number of allocations through default allocator.
    size_t mallocSize;       //!< Output: Size of allocations through default allocator.
    size_t osAllocSize;      //!< Output: Size of allocations through os allocator.
    size_t gfxAllocNb;       //!< Output: Number of allocations through gfx allocator.
    size_t gfxAllocSize;     //!< Output: Size of allocations through gfx allocator.
    size_t gcThreshold;      //!< Output: Garbage Collecting threshold (constant)
    size_t restartThreshold; //!< Output: Kill and Restart threshold (constant)
} FSI_UA_CMD_DATA_WebKitQtMemoryUsage;
#endif  // WEBKITQT
#endif  // FSI_UA_REGISTERED_COMMAND

// FSI_UA_CMD_OUTPUT
//
//! \ingroup UAPublicAPI
//
//! \brief Command output channels ids.
//
//! Enumerate all the possible identifiers for a command output channel. Note that not
//! all command implement all of these channels. Check the command documentation to know
//! what output channel it supports.

enum FSI_UA_CMD_OUTPUT
{
    //! No output. Use this id for commands where channel output is non applicable.
    FSI_UA_CMD_OUTPUT_NONE,
    //! Output to system traces.
    FSI_UA_CMD_OUTPUT_TRACES,
    //! Some commands have legacy, and FSI_UA_CMD_OUTPUT_TRACES implement an old form of
    //! traces that has been kept for compatibility. In this case, this id is used for a
    //! newer form of traces output.
    FSI_UA_CMD_OUTPUT_TRACES_V2,
    //! Output to a CSV format.
    FSI_UA_CMD_OUTPUT_CSV,
    //! Some commands have legacy or can implement several CSV formats. In these cases,
    //! id is used for the newer or other CSV format.
    FSI_UA_CMD_OUTPUT_CSV_V2,
    //! Output to RProf. This id should be used only by RProf, it is not intended for
    //! user direct call.
    FSI_UA_CMD_OUTPUT_RPROF
};

enum FSI_UA_POOL_STATUS
{
    FSI_UA_POOL_STATUS_OK,
    FSI_UA_POOL_STATUS_CORRUPTED,
    FSI_UA_POOL_STATUS_NOT_FREE,
    FSI_UA_POOL_STATUS_UNINITIALIZED,
    FSI_UA_POOL_STATUS_UNKNOWN
};

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

extern int FSI_UA_ServerInit(void);

// Initialize AEM link
extern int FSI_UA_ServerPluginInit(void);
extern int FSI_UA_ServerProcessCommand( FSI_UA_CommandContext *command );
extern int FSI_UA_ServerSendCommand(int x_command, void *px_context);
extern int FSI_UA_ServerSendPeriodicCommand(int x_command, int periodicTime, int nbLoops, void *px_context,
                                            void (*callback)( void *context, int lastIter ));
// px_event is an event from GFX_INPUT
extern int FSI_UA_ServerSendEvent(GFX_INPUT_Event *px_event, void *px_context);
// Central counter management
extern uint32_t FSI_UA_ServerGetCheckMemoryCounter(void);
extern void     FSI_UA_ServerSetCheckMemoryCounter(uint32_t x_value);

// User Agent Management Client Side
extern int FSI_UA_ClientInit(int x_index);
extern int FSI_UA_ClientLoop( const char *clientName );
extern int FSI_UA_ClientLoop_Old( const char *processName );

// User Agent Memman Dump Memory pool
extern int FSI_UA_ClientDumpMemoryPool( MEMMAN_API_MemoryPoolHandle *px_pool_handle );

#endif /* __USER_AGENT_H__ */
