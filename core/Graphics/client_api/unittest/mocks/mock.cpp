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

#if 0
#include "testcases.h"

#include <inttypes.h>
#include <stddef.h>
#include <fcntl.h>
#include <xegl.h>
#include "cmmapper.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"

#include "gfx_ipc_msg_id.h"

#include "gfx_ipc_client_config.h"
#include "gfx_ipc_client_debug.h"
#include "gfx_clientapi.h"
#include "gfx_clientapi_plane_xegl_stream.h"
#include "gfx_clientapi_plane.h"
#include "gfx_ipc_types.h" /* to pack the parameters to the message */
#include "gfx_ipc_client_mgmt.h"
#include "gfx_ipc_client_plane_xegl_stream.h" /* for function pointers */ 
#include "gfx_ipc_client.h"
#endif 

using namespace bmock;

//BMOCK_FUNCTION (void *, daVinciHEAP_allocate, 2, (IN(int, size), IN(int, user)))
//BMOCK_FUNCTION(int32_t, GFX_createClient, 2, (IN(int32_t *, params), OUT(int32_t *, clientID)))