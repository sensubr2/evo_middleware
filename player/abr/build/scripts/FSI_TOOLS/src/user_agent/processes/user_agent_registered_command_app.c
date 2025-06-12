/*
    Copyright (c) NDS Limited 2009-2011

    P R O P R I E T A R Y  &  C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

#include "user_agent_local.h"

#ifdef  FSI_UA_REGISTERED_COMMAND
#ifdef  WEBKITQT
#include "htmlproxy_api.h"
int FSI_UA_ClientCommand_WebKitQtMemoryUsage( FSI_UA_ClientCommandContext *px_client_context );
#endif  /* WEBKITQT */
#endif  /* FSI_UA_REGISTERED_COMMAND */

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

#ifdef  FSI_UA_REGISTERED_COMMAND
int FSI_UA_ClientPluginRegisterCommand( FSI_UA_PluginRegisteredCommand *px_array, uint8_t x_size )
{
  int z_return = FSI_TEST_OK;

  DIAG_DECLARE_FUNCTION("FSI_UA_ClientPluginRegisterCommand");
  DIAG_LOG_FN_ENTRY(FSI_UA_GetDiagSegment());

#ifdef  WEBKITQT
  px_array->command  = FSI_UA_CMD_WEBKITQT_MEMORY_USAGE;
  px_array->callback = &FSI_UA_ClientCommand_WebKitQtMemoryUsage;
#endif  /* WEBKITQT */

  DIAG_LOG_FN_EXIT(FSI_UA_GetDiagSegment(), z_return);
  return z_return;
}

#ifdef  WEBKITQT
int FSI_UA_ClientCommand_WebKitQtMemoryUsage( FSI_UA_ClientCommandContext *px_client_context )
{
  int z_return = FSI_TEST_OK;
  HTMLPROXY_API_MemoryInfo z_memory_instrumentation;
  FSI_UA_CMD_Priv_WebKitQtMemoryUsageClientAnswer z_client_answer;
  uint8_t msgBuffer[32];
  ssize_t fifoMsgLength;

  DIAG_DECLARE_FUNCTION("FSI_UA_ClientCommand_WebKitQtMemoryUsage");
  DIAG_LOG_FN_ENTRY(FSI_UA_GetDiagSegment());

  HTMLPROXY_API_GetMemoryUsageInfo(&z_memory_instrumentation);

  // Copy returned values to private structure
  memset(&z_client_answer, 0, sizeof(FSI_UA_CMD_Priv_WebKitQtMemoryUsageClientAnswer));
  z_client_answer.mallocNb     = z_memory_instrumentation.mallocNb;
  z_client_answer.mallocSize   = z_memory_instrumentation.mallocBytes;
  z_client_answer.osAllocSize  = z_memory_instrumentation.osallocBytes;
  z_client_answer.gfxAllocNb   = z_memory_instrumentation.gfxallocNb;
  z_client_answer.gfxAllocSize = z_memory_instrumentation.gfxallocBytes;

  if (0 == z_client_answer.mallocNb)
  {
    z_return = FSI_TEST_ERROR;
  }

  z_client_answer.gcThreshold = HTMLPROXY_API_GetGCThreshold();
  z_client_answer.restartThreshold = HTMLPROXY_API_GetRestartThreshold(); 

  z_client_answer.status = z_return;

  // Send the message marker to the server.
  msgBuffer[0] = 0;
  fifoMsgLength = FSI_UA_CMN_WriteFifo( px_client_context->srvFifo, msgBuffer, 1 );

  // Build the payload for the remaining of the message
  // And send it as a whole to the server.
  FSI_UA_BufferWrite16( msgBuffer,    z_client_answer.status );
  FSI_UA_BufferWrite32( msgBuffer+2,  z_client_answer.mallocNb );
  FSI_UA_BufferWrite32( msgBuffer+6,  z_client_answer.mallocSize );
  FSI_UA_BufferWrite32( msgBuffer+10, z_client_answer.osAllocSize );
  FSI_UA_BufferWrite32( msgBuffer+14, z_client_answer.gfxAllocNb );
  FSI_UA_BufferWrite32( msgBuffer+18, z_client_answer.gfxAllocSize );
  FSI_UA_BufferWrite32( msgBuffer+22, z_client_answer.gcThreshold );
  FSI_UA_BufferWrite32( msgBuffer+26, z_client_answer.restartThreshold );
  fifoMsgLength = FSI_UA_CMN_WriteFifo( px_client_context->srvFifo, msgBuffer, 30 );

  DIAG_LOG_FN_EXIT(FSI_UA_GetDiagSegment(), z_return);
  return z_return;
}
#endif  /* WEBKITQT */
#endif  /* FSI_UA_REGISTERED_COMMAND */

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */
