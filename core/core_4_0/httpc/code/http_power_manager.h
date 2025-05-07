#ifndef _HTTP_POWER_MGR_H_
#define _HTTP_POWER_MGR_H_

#include "http_session_export.h"

#ifdef POWER_MGR_SUPPORT
STATUS HttpPowerMgrCB(POWER_STATES power_state);
#endif

static void CloseSocketsDisconnectedState(HTTP_SESSION *HttpSession);
static void CloseSocketsDefaultAction(HTTP_SESSION *HttpSession);
static void CloseSocktesIdleState(HTTP_SESSION *HttpSession);

STRATEGY_RET_STATUS CloseAllClientsSocketsIfSessionStateIsValid(HTTP_SESSION *HttpSession, void *args);
STATUS CloseAllClientsSockets(void);
STRATEGY_RET_STATUS CloseSocketAndNotifyClientStrategy(HTTP_SESSION *current_session,
                                                                      void *comm_link_payload);


/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
void RegisterHttpCbWithPowerMgr(void);

#endif
