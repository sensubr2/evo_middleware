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

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */

#ifdef  FSI_UA_REGISTERED_COMMAND
int FSI_UA_ClientPluginRegisterCommand( FSI_UA_PluginRegisteredCommand *px_array, uint8_t x_size )
{
  int z_return = FSI_TEST_OK;

  DIAG_DECLARE_FUNCTION("FSI_UA_ClientPluginRegisterCommand");
  DIAG_LOG_FN_ENTRY(FSI_UA_GetDiagSegment());

  DIAG_LOG_FN_EXIT(FSI_UA_GetDiagSegment(), z_return);
  return z_return;
}
#endif  /* FSI_UA_REGISTERED_COMMAND */

/* -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=- */
