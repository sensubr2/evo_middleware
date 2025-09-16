/*
Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
*/

/**
 * 
 *
 * @author Yanor Barros
 * @version ?
 * @date
 *
 */

/**
 * @brief MediaStreamer Header File for Progressive Download
 *
 */

#ifndef MS_PDL_H
#define MS_PDL_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* project include files */
#include "xtvtypes.h"
#include "ms.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* MULTI_CLIENT_PATCH is a temporary solution, for working with both PVR 
   client and PDL client. It is defined in makefile, if ENABLE_FT is on. */
#ifndef MULTI_CLIENT_PATCH
#define MULTI_CLIENT_PATCH
#endif /* MULTI_CLIENT_PATCH */

#ifdef MULTI_CLIENT_PATCH
/* xconnection number that is to be used for PDL (file transfer) clients */
#define PDL_XCONN 0xFFFFFFFE
#endif /* MULTI_CLIENT_PATCH */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#ifdef MULTI_CLIENT_PATCH
PUBFUNC MS_STATUS MS_PDL_RegisterNfyState(MSNFY_State   func);
PUBFUNC MS_STATUS MS_PDL_RegisterNfyConfigComponent(MSNFY_ConfigComponent func);
PUBFUNC MS_STATUS MS_PDL_RegisterNfyControlComponent(MSNFY_ControlComponent func);
PUBFUNC MS_STATUS MS_PDL_RegisterNfySpeed(MSNFY_Speed    func);
PUBFUNC MS_STATUS MS_PDL_RegisterNfyPosition(MSNFY_Position   func);
PUBFUNC MS_STATUS MS_PDL_RegisterNfyBitRate(MSNFY_BitRate    func);
PUBFUNC MS_STATUS MS_PDL_RegisterNfyFramesAdvanced(MSNFY_FramesAdvanced  func);
PUBFUNC MS_STATUS MS_PDL_RegisterNfyXConInfo(MSNFY_XConInfo  func);
PUBFUNC MS_STATUS MS_PDL_RegisterNfyPrivateData(MSNFY_PrivateData   func);
PUBFUNC MS_STATUS MS_PDL_RegisterNfyEOF(MSNFY_EOF   func);
PUBFUNC MS_STATUS MS_PDL_RegisterNfyItemEvent(MSNFY_ItemEvent   func);
PUBFUNC MS_STATUS MS_PDL_RegisterNfyFileTransferInfo(MSNFY_FileTransferInfo func);
#endif /* MULTI_CLIENT_PATCH */


/* The below defines are in order to keep the existing API
   to the higher levels. The original functions exist in "ms.h".
   @todo remove the special definitions when CTM is changed to
   use the new names 
*/
#define MS_PDL_ITEM_INFO_TYPE                MS_FILE_TRANSFER_INFO_TYPE
#define MS_PDL_ITEM_INFO_TYPE_INVALID        MS_FILE_TRANSFER_INFO_TYPE_INVALID
#define MS_PDL_ITEM_INFO_TYPE_REDIRECTED_URL MS_FILE_TRANSFER_INFO_TYPE_REDIRECTED_URL

#define MS_PDL_ITEM_INFO           MS_FILE_TRANSFER_INFO
#define MSNFY_PDL_ItemInfo         MSNFY_FileTransferInfo
#define MS_PDL_RegisterNfyItemInfo MS_PDL_RegisterNfyFileTransferInfo
#define MS_PDL_GetItemInfo         MS_GetFileTransferInfo
/* @todo end */

#endif /* MS_PDL_H */
