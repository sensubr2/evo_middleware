/***********************************************************************************************************************************/
/***********************************************************************************************************************************/
/********																													                                                          ********/
/********						Copyright I.D.P. (INTERACTIF DELTA PRODUCTION, S.A.) © 1999									                            ********/
/********						All Rights Reserved.																		                                                ********/
/********																													                                                          ********/
/***********************************************************************************************************************************/
/***********************************************************************************************************************************/



#ifndef __N_PAGE_H
#define __N_PAGE_H

#include "ttx_idp_main.h"


extern	void	CLA_tltxt_page_decode		( IDP_Player player,CAPPRES_TTX_page * cappres_ttx_page);
extern	void	CLA_tltxt_page_flash		( IDP_Player player );
extern  void    CLA_tltxt_packet_X0_decode	( IDP_Player player );

void ClearAlarm(SYSTEMALARM_ALARM_HANDLE alarm_id);
CAPPRES_APIDEF(int) pes_get_pts( const unsigned char* pes_packet,
             size_t                pes_packet_len,
             size_t               *aPTS_hi,
             size_t               *aPTS_lo);


#endif   /*__N_PAGE_H*/
