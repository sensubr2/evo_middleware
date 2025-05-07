#ifndef CAPPRES_HORI_SUBT_PROFILE_MANAGER_H
#define CAPPRES_HORI_SUBT_PROFILE_MANAGER_H

#ifndef ENABLE_TTML_SUBTITLES
#include "cappres_subt_track.h"
#include "capproc_deliver.h"
#include "cappres_common.h"
#include "cappres_display.h"
#include "cappres_horizontal_subt_TTML.h"
#include "cappres_horizontal_subt_SRT.h"
#include "cappres_horizontal_subt_common.h"
#else
#include "cappres_subt_track.h"
#include "cappres_common.h"
#include "cappres_display.h"
#include "cappres_horizontal_subt_TTML.h"
#include "cappres_horizontal_subt_common.h"
#endif

SYSTEM_STATUS CAPPRES_HORI_SUBT_CheckForFormatSupport(const CAPPRES_SUBT_TRACK_PlayerStartParamBag *pstPlayerStartParamBagParam);
SYSTEM_STATUS CAPPRES_HORI_SUBT_InitPlayer(CAPPRES_SUBT_TRACK_Player aPlayer, const CAPPRES_SUBT_TRACK_PlayerStartParamBag *pstPlayerStartParamBagParam);
SYSTEM_STATUS CAPPRES_HORI_SUBT_TermPlayer(CAPPRES_SUBT_TRACK_Player aPlayer);

SYSTEM_STATUS CAPPRES_HORI_SUBT_CreateResource(void);
void CAPPRES_HORI_SUBT_DestroyResource(void);

void CAPPRES_HORI_SUBT_CWB_Delete(CAPPRES_HORI_SUBT_EventManager eventManager);
void CAPPRES_HORI_SUBT_PESBuffer_Reset(CAPPRES_HORI_SUBT_EventManager eventManager);

CAPPRES_HORI_SUBT_EventManager CAPPRES_HORI_SUBT_GetEventManager(CAPPRES_SUBT_TRACK_Player aPlayer);

#endif /* CAPPRES_HORI_SUBT_PROFILE_MANAGER_H */
