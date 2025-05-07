/*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  CLIENT API                                          *
*  Task/Module Name    :  BMOCK                                               *
*  File Name           :  mock.cpp                                            *
*  Author              :                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Mock functions.                                     *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:     $$Date:   May 18 2010  12:13:12   *
*                                                                             *
******************************************************************************/
#include "stdafx.h"
//#include "testcases.h"
#include "stubs.h"
#include <inttypes.h>
#include <stddef.h>
#include <inttypes.h>
#include <stddef.h>
#include <fcntl.h>
//#include <xegl.h>
//#include "cmmapper.h"
#include "system_common.h"
#include <ucos.h> /*ULONG*/
#include "davinciapi.h"/*int32_t*/
#include "type.h"
#include "apitype.h" 
#include "davinciheap.h"
#include "cdi.h"
#include "davinciapi_type.h"
#include "plane.h"
#include "system_common.h"
#include "gfx_ipc_msg_id.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#include "gfx_ipc_common_config.h"
#include "gfx_clientapi.h"
#include "gfx_clientapi_plane_xegl_stream.h"
#include "gfx_clientapi_plane.h"
#include "gfx_ipc_types.h"
#include "gfx_ipc_server_client_manager.h"
#include "davinciapi_type.h"
using namespace bmock;

//BMOCK_FUNCTION (void *, daVinciHEAP_allocate, 2, (IN(int, size), IN(int, user)))
//int32_t serializeOutput(GfxIPCMessageID msgID, IPCUtil_Message *msg, void *outputStructure, int32_t outputSize)
BMOCK_FUNCTION(int32_t, serializeOutput, 4,(IN(GfxIPCMessageID , msgID),IN_PTR(IPCUtil_Message *, msg), IN_PTR(void *, outputStructure), IN(int32_t, outputSize) ))