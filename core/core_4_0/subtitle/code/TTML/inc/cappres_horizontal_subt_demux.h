#ifndef CAPPRES_HORI_SUBT_DEMUX_H
#define CAPPRES_HORI_SUBT_DEMUX_H

/* Copyright © 2005 : NDS Ltd
 *
 *	 PROPRIETARY & CONFIDENTIAL	
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior
 * written permission its content must not be published, adapted or reproduced
 * in any form or disclosed or issued to any third party.
*/

#include "cappres_horizontal_subt_player.h"




SYSTEM_STATUS   CAPPRES_HORI_SUBT_DemuxStart(CAPPRES_SUBT_TRACK_Player         aPlayer,
                                            uint32_t                        aStreamHandle );


SYSTEM_STATUS   CAPPRES_HORI_SUBT_DemuxStop(CAPPRES_SUBT_TRACK_Player  aPlayer);

void  CAPPRES_HORI_SUBT_DemuxCallback_p( uint8_t                   *anAddr,
                                        uint32_t                  aSize,
                                        ClockValue                aCurrent_STC,
                                        CAPPROC_CLIENT_COOKIE     aClient_cookie,
                                        CAPPROC_DELIVER_FLAGS     anAux_data);




#endif /* CAPPRES_HORI_SUBT_DEMUX_H */
