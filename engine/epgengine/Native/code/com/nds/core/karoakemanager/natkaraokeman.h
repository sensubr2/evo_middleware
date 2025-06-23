/* ****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Karaoke
*  Task/Module Name    :  natkaraokeman Native header
*  File Name           :  natkaraokeman.h
*  Author              :  harish Golla
*  Originated          :  harish Golla
*
*******************************************************************************/

#ifndef _NAT_KARAOKEMGR_H_
#define _NAT_KARAOKEMGR_H_
#ifdef FEATURE_KARAOKE

#define NATKARAOKEMGR_natplayAudioAndMix    \
    Java_com_nds_core_karaokeManager_KaraokeManager_natplayAudioAndMix

#define NATKARAOKEMGR_natstopAudioAndMix  \
    Java_com_nds_core_karaokeManager_KaraokeManager_natstopAudioAndMix

#define NATKARAOKEMGR_natconfigurePCMPlayerWeight    \
    Java_com_nds_core_karaokeManager_KaraokeManager_natconfigurePCMPlayerWeight


#endif /*FEATURE_KARAOKE*/
#endif /* _NAT_KARAOKEMGR_H_ */
