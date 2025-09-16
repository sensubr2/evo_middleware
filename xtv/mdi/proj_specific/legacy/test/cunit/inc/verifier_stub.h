/*===========================================================================*/
/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
/*===========================================================================*/

#ifndef _INC_VERIFIER_STUB
#define _INC_VERIFIER_STUB

#include "ndstypes.h"
#ifdef META_BUILD_PACKET_ACQUISITION
#include "pkt_cntr.h"
#endif

#ifdef META_BUILD_PACKET_ACQUISITION
/*******************************************************************************************/
/*	For NSK2 - for Cunit to instruct the verifier stub to ask meta_ver for packet number */

PKT_COUNTER_ACQUISITION_STATUS getPacketNumForPECM(NDS_ULONG x_connection,
										   NDS_BYTE  *pack_counter_buf,
										   NDS_ULONG buf_size);
#endif

/*******************************************************************************************/

#endif /*_INC_VERIFIER_STUB*/