/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Parameter Bag Library Extension Registration file
			This file should be included by the main Pbag Library only. See
			pbag.c, where this file is included for an example of the use of
			this file in the Pbag Library.

  ===========================================================================
  \File       : pbag_registry.h
  \Created    : May 21, 2007
  \Author     : M.Pfeffer
  ===========================================================================
  \*****************************************************************************/

#ifdef PBAG_REGISTRY_NEED_INCLUDES
#include "play_pbag_extension.h"
#include "live_pbag_extension.h"
#include "dtune_pbag_extension.h"

#include "liveinfo_pbag_extension.h"
#include "dtuneinfo_pbag_extension.h"

#include "ppc_pbag_extension.h"
#include "rb_pbag_extension.h"
#endif

PBAG_REGISTRY_HEADER

    /* Format: PBAG_REGISTRY_ENTRY(
    PbagTag, PbagData, PbagSize, PbagCount, PbagConstructor, PbagCopyConstructor, PbagDestructor) */

    PBAG_REGISTRY_ITEM(PBAG_TAG_PLAY, Play_Pbag_Data, sizeof(PLAY_PBAG), PLAY_PBAG_MAX,
               Play_Pbag_Constructor, Play_Pbag_Copy_Constructor, Play_Pbag_Destructor)

    PBAG_REGISTRY_ITEM(PBAG_TAG_LIVE, Live_Pbag_Data, sizeof(LIVE_PBAG), LIVE_PBAG_MAX,
               Live_Pbag_Constructor, Live_Pbag_Copy_Constructor, Live_Pbag_Destructor)

    PBAG_REGISTRY_ITEM(PBAG_TAG_DTUNE, Dtune_Pbag_Data, sizeof(DTUNE_PBAG), DTUNE_PBAG_MAX,
                 Dtune_Pbag_Constructor, Dtune_Pbag_Copy_Constructor, Dtune_Pbag_Destructor)

    PBAG_REGISTRY_ITEM(PBAG_TAG_LIVEINFO, LiveInfo_Pbag_Data, sizeof(LIVEINFO_PBAG), LIVEINFO_PBAG_MAX,
                       LiveInfo_Pbag_Constructor, XNULL, XNULL)

    PBAG_REGISTRY_ITEM(PBAG_TAG_DTUNEINFO, DtuneInfo_Pbag_Data, sizeof(DTUNEINFO_PBAG), DTUNEINFO_PBAG_MAX,
                       DtuneInfo_Pbag_Constructor, XNULL, XNULL)

    PBAG_REGISTRY_ITEM(
                       PBAG_TAG_PPC_PLAYBACK_POSSIBLE,
                       PPC_PlaybackPossible_Pbag_Data,
                       sizeof(PPC_PLAYBACK_POSSIBLE_PBAG),
                       PPC_PLAYBACK_POSSIBLE_PBAG_MAX,
                       PPC_PlaybackPossible_Pbag_Constructor,
                       PPC_PlaybackPossible_Pbag_Copy_Constructor,
                       PPC_PlaybackPossible_Pbag_Destructor)

    PBAG_REGISTRY_ITEM(PBAG_TAG_RB, Rb_Pbag_Data, sizeof(RB_PBAG), RB_PBAG_MAX,
                       Rb_Pbag_Constructor, Rb_Pbag_Copy_Constructor, Rb_Pbag_Destructor)

PBAG_REGISTRY_FOOTER

