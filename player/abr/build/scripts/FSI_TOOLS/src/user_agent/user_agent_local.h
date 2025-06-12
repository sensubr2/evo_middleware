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

#ifndef __USER_AGENT_LOCAL_H__
#define __USER_AGENT_LOCAL_H__

#include "user_agent.h"
#include "systemutil_thread.h"

#define FSI_UA_VERSION_MAJOR   2
#define FSI_UA_VERSION_MINOR   2
#define FSI_UA_VERSION_REVISON 0

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

#define FSI_UA_PRINT_ERROR(_x)  DIAG_LOG_ERROR(FSI_UA_GetDiagSegment(), _x)
#define FSI_UA_PRINT_WARN(_x)   DIAG_LOG_WARN(FSI_UA_GetDiagSegment(), _x)
#define FSI_UA_PRINT_INFO(_x)   DIAG_LOG_INFO(FSI_UA_GetDiagSegment(), _x)
#define FSI_UA_PRINT_MIL(_x)    DIAG_LOG_MIL(FSI_UA_GetDiagSegment(), _x)
#define FSI_UA_PRINT_METRIC(_x) DIAG_LOG_MIL(FSI_UA_GetDiagMetricSegment(), _x)
#define FSI_UA_PRINT_DEBUG(_x)  // DIAG_LOG_MIL(FSI_UA_GetDiagSegment(), _x)
#define FSI_UA_PRINT_TRACE(_x)  // DIAG_LOG_MIL(FSI_UA_GetDiagSegment(), _x)

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

#define FSI_UA_SEGMENT_NAME        "FSI_UA"
#define FSI_UA_METRIC_SEGMENT_NAME "FSI_UA_METRIC"

#define FSI_UA_MAX_UA_CLIENTS 8U
#define FSI_UA_FIFO_NAME_MAX_LEN   32U

#define FSI_UA_ROOT_FIFO_DIR  "/fifo/test"
#define FSI_UA_ROOT_FIFO_NAME FSI_UA_ROOT_FIFO_DIR "/UA_"
#define FSI_UA_SVR_FIFO       FSI_UA_ROOT_FIFO_NAME FSI_UA_SVR_PROCESS_SHORT
#define FSI_UA_SCD_FIFO       FSI_UA_ROOT_FIFO_NAME FSI_UA_SCD_PROCESS_SHORT
#define FSI_UA_MWS_FIFO       FSI_UA_ROOT_FIFO_NAME FSI_UA_MWS_PROCESS_SHORT
#define FSI_UA_APP_FIFO       FSI_UA_ROOT_FIFO_NAME FSI_UA_APP_PROCESS_SHORT
#define FSI_UA_CAK_FIFO       FSI_UA_ROOT_FIFO_NAME FSI_UA_CAK_PROCESS_SHORT
#define FSI_UA_FSP_FIFO       FSI_UA_ROOT_FIFO_NAME FSI_UA_FSP_PROCESS_SHORT

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

/** @brief "Client Info" structure definition type */
typedef struct FSI_UA_FifoInfo_Struct
{
  char fifoName[FSI_UA_FIFO_NAME_MAX_LEN];
  struct pollfd pollFD;
} FSI_UA_FifoInfo;

typedef struct FSI_UA_Server_ClientInfo_Struct
{
    bool slotUsed;
    char clientName[FSI_UA_CLIENT_NAME_MAX_LEN];
    FSI_UA_FifoInfo fifoInfo;
} FSI_UA_Server_ClientInfo;

typedef struct FSI_UA_ClientCommandContext_Struct
{
    const char      *clientName;
    uint16_t         index;
    uint16_t         status;
    FSI_UA_FifoInfo *srvFifo;
    FSI_UA_FifoInfo *clientFifo;
} FSI_UA_ClientCommandContext;

typedef struct FSI_UA_CMD_Priv_PoolsUsageClientAnswer_Struct
{
    char processName[FSI_UA_CLIENT_NAME_MAX_LEN];
    char poolName[MEMMAN_API_MAX_POOL_NAME_LEN];
    uint16_t status;
    uint32_t size;
    uint32_t free;
    uint32_t peak;
    uint32_t highWatermark;
    uint32_t fragments;
    uint32_t biggestBlock;
    uint16_t blockHeaderSize;
} FSI_UA_CMD_Priv_PoolsUsageClientAnswer;

typedef struct FSI_UA_CMD_Priv_ThreadInfoClientAnswer_Struct
{
  char     processName[FSI_UA_CLIENT_NAME_MAX_LEN];
  char     threadName[SYSTEMUTIL_THR_MAX_NAME_SIZE];
  uint16_t status;
  uint32_t pid;
  uint32_t tid;
  uint32_t priority;
  uint32_t stackBase;
  uint32_t stackSize;
  uint32_t stackPeakUsage;
} FSI_UA_CMD_Priv_ThreadInfoClientAnswer;

#ifdef  FSI_UA_REGISTERED_COMMAND
typedef int (*FSI_UA_Priv_PluginRegisteredCommandCallback)(FSI_UA_ClientCommandContext *px_client_context);

typedef struct FSI_UA_PluginRegisteredCommand_Struct
{
  int command;
  FSI_UA_Priv_PluginRegisteredCommandCallback callback;
} FSI_UA_PluginRegisteredCommand;

#ifdef  WEBKITQT
typedef struct FSI_UA_CMD_Priv_WebKitQtMemoryUsageClientAnswer_Struct
{
  char processName[FSI_UA_CLIENT_NAME_MAX_LEN];
    uint16_t status;
  uint32_t mallocNb;
  uint32_t mallocSize;
  uint32_t osAllocSize;
  uint32_t gfxAllocNb;
  uint32_t gfxAllocSize;
  uint32_t gcThreshold;
  uint32_t restartThreshold;
} FSI_UA_CMD_Priv_WebKitQtMemoryUsageClientAnswer;
#endif  /* WEBKITQT */
#endif  /* FSI_UA_REGISTERED_COMMAND */

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

#define STR(x)  #x
#define XSTR(x) STR(x)

#define OPEN_IN  1
#define OPEN_OUT 2

#define FSI_UA_POOLSUSAGE_CSVFILE_HEADER    "Memory_pool_name,free_size_in_bytes,total_size_in_bytes,block_header_size_in_bytes,max_allocated_in_bytes\n"
#define FSI_UA_POOLSUSAGE_CSVFILE_HEADER_V2 "Pool name,Status,Pool size,Peak filling,Current filling,High watermark,Biggest block,Fragments,Block header size\n"
#define FSI_UA_THREADINFO_CSVFILE_HEADER    "Thread name,Thread Id,Thread priority,Thread stack base,Thread stack size,Thread stack peak usage\n"

#ifdef  FSI_UA_REGISTERED_COMMAND
#ifdef  WEBKITQT
#define FSI_UA_WEBKITQT_MEMORY_USAGE_CSVFILE_HEADER    "malloc_nb,malloc_size_in_bytes,os_alloc_size_in_bytes,gfx_alloc_nb,gfx_alloc_size_in_bytes,gc_threshold,restart_threshold\n"
#endif  /* WEBKITQT */
#endif  /* FSI_UA_REGISTERED_COMMAND */

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

/** @brief User Agent Management Common functions */
extern DIAG_LOG_uiSegmentId_t FSI_UA_GetDiagSegment( void );
extern DIAG_LOG_uiSegmentId_t FSI_UA_GetDiagMetricSegment( void );

extern int FSI_UA_CMN_DiagInit(void);
extern int FSI_UA_CMN_CreateFifo( const char *fifoName );
extern int FSI_UA_CMN_OpenFifo( const char *callerStr, int way, int tempo, FSI_UA_FifoInfo *fifoInfo );
extern int FSI_UA_CMN_CloseFifo( const char *callerStr, FSI_UA_FifoInfo *fifoInfo );
extern ssize_t FSI_UA_CMN_WriteFifo( FSI_UA_FifoInfo *fifoInfo, const uint8_t *buffer, ssize_t length );
extern ssize_t FSI_UA_CMN_ReadFifoWithTimeout( FSI_UA_FifoInfo *fifoInfo, uint8_t *buffer, ssize_t length, int32_t timeout);
#define FSI_UA_CMN_ReadFifo(F, B, L) FSI_UA_CMN_ReadFifoWithTimeout((F), (B), (L), -1)
extern ssize_t FSI_UA_CMN_WriteFifoString( FSI_UA_FifoInfo *fifoInfo, const char *string );
extern ssize_t FSI_UA_CMN_ReadFifoStringWithTimeout( FSI_UA_FifoInfo *fifoInfo, char *buffer, ssize_t bufferSize, int32_t timeout );
#define FSI_UA_CMN_ReadFifoString(F, B, S) FSI_UA_CMN_ReadFifoStringWithTimeout((F), (B), (S), -1)

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

extern int FSI_UA_CMD_ClientRegister( FSI_UA_ClientCommandContext *clientCtxt );
extern int FSI_UA_CMD_TestFifo( FSI_UA_ClientCommandContext *clientCtxt );
extern int FSI_UA_CMD_PoolsUsage( FSI_UA_ClientCommandContext *clientCtxt );
extern int FSI_UA_CMD_CheckMemory( const char* px_process_name, void * px_context );
extern int FSI_UA_CMD_TagMemoryMarker( FSI_UA_ClientCommandContext *clientCtxt );
extern int FSI_UA_CMD_ThreadInfo( FSI_UA_ClientCommandContext *clientCtxt );
extern int FSI_UA_CMD_SwitchProfiling( FSI_UA_ClientCommandContext *clientCtxt );
extern int FSI_UA_CMD_Crash( FSI_UA_ClientCommandContext *clientCtxt );
extern int FSI_UA_CMD_Plugin( FSI_UA_ClientCommandContext *clientCtxt, int command );

/** @brief User Agent Management Client Side - Plugin */
extern int FSI_UA_ClientPluginProcess( const char *px_process_name, int x_command );

#ifdef  FSI_UA_REGISTERED_COMMAND
/** @brief User Agent Management Client Side - Plugin Register Command */
extern int FSI_UA_ClientPluginRegisterCommand( FSI_UA_PluginRegisteredCommand *px_array, uint8_t x_size );
#endif  /* FSI_UA_REGISTERED_COMMAND */

// Write a 32 bits integer in Big Endian to a buffer.
static inline void FSI_UA_BufferWrite32( uint8_t *buffer, uint32_t val )
{
    buffer[0] = (uint8_t)((val >> 24) & 0x000000FF);
    buffer[1] = (uint8_t)((val >> 16) & 0x000000FF);
    buffer[2] = (uint8_t)((val >>  8) & 0x000000FF);
    buffer[3] = (uint8_t)((val >>  0) & 0x000000FF);
}

// Write a 16 bits integer in Big endian to a buffer.
static inline void FSI_UA_BufferWrite16( uint8_t *buffer, uint16_t val )
{
    buffer[0] = (uint8_t)((val >> 8) & 0x00FF);
    buffer[1] = (uint8_t)(val & 0x00FF);
}

// Read a 32 bits integer in Big Endian from a buffer.
static inline uint32_t FSI_UA_BufferRead32( const uint8_t *buffer )
{
    return (((uint32_t)(buffer[0])) << 24 & 0xFF000000) |
           (((uint32_t)(buffer[1])) << 16 & 0x00FF0000) |
           (((uint32_t)(buffer[2])) <<  8 & 0x0000FF00) |
           (((uint32_t)(buffer[3])) <<  0 & 0x000000FF);
}

// Read a 16 bits integer in Big Endian from a buffer.
static inline uint16_t FSI_UA_BufferRead16( const uint8_t *buffer )
{
    return (((uint16_t)(buffer[0])) << 8 & 0xFF00) |
           (((uint16_t)(buffer[1])) << 0 & 0x00FF);
}

#endif /* __USER_AGENT_LOCAL_H__ */
