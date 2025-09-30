/*****************************************************************************
*  Copyright(c) 2021  : Synamedia Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : middleware-connected-blocked
*  File Name           : dpa_json_mw_connected_blocked.h
*  Author              : vnagamai
*  Originated          : 15-Nov-2021
*
*  Description         : setting the blocked channel list for the current
*                        active profile when multi-user profile is enabled in
*                        connected mode
*
******************************************************************************/

#ifndef _DPA_JSON_MW_CONNECTED_BLOCKED_H_
#define _DPA_JSON_MW_CONNECTED_BLOCKED_H_

#define JSON_STRING_LCN                     "lcn"
SYSTEM_STATUS DPA_JSON_MiddlewareApi_PutConnectedBlockedChannels(
                            DPA_JSON_REQUEST_PARAMS *request_params);


#endif /* _DPA_JSON_MW_CONNECTED_BLOCKED_H_ */
