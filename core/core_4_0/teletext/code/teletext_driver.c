/***********************************************************************************************************************************/
/***********************************************************************************************************************************/
/********                                                                                                                                                                             ********/
/********                       Copyright I.D.P. (INTERACTIF DELTA PRODUCTION, S.A.) © 1999                                                             ********/
/********                       All Rights Reserved.                                                                                                                        ********/
/********                                                                                                                                                                             ********/
/***********************************************************************************************************************************/
/***********************************************************************************************************************************/


#ifdef MH_CORE_4_0_TTXT
#include "fusion2core.h"
#endif

#include "tlt_driver.h"
#include "tlt_idp.h"
#include "ttx_idp_bloc.h"
#include "ttx_idp_main.h"
#include "cappres_magazine_driver.h"

#include <stdio.h>
#ifndef MH_CORE_4_0_TTXT
#include <stdint.h>
#endif
#include <string.h>
/* ==============================================================================================================
  ROLE  :   Lancement de l'acquisition du driver
============================================================================================================== */
void g_TTX_play (IDP_Player player)
{
  (void)player;
  if (player)
  {
    (void) CAPPRES_DRIVER_Play(player->capDriver);
  }
}
/* ==============================================================================================================
  ROLE  :   Arret de l'acquisition du driver
============================================================================================================== */
void g_TTX_stop (IDP_Player player)
{
  (void)player;
  if (player)
  {
    (void) CAPPRES_DRIVER_Stop(player->capDriver);
  }
}

/* ==============================================================================================================
  ROLE  :   Depose d'une requete au driver
============================================================================================================== */

TE_TLTXT_return_value g_TTX_setRequest (IDP_Player player,
                                        uint32_t request_tag,
                                        uint8_t  request_flags,
                                        uint8_t  magazine_number,
                                        uint8_t  page_number,
                                        uint16_t page_subcode,
                                        uint32_t packet_mask,
                                        int      type)
{
 (void)player;
 if (player)
 {
    /*printf("Set request page %d tag = %d\n",page_number,request_tag); */
    (void) CAPPRES_DRIVER_SetRequest(player->capDriver,request_tag,request_flags, magazine_number,page_number,page_subcode,packet_mask,type);
 }
  return(TLTXT_ERROR_NONE);
}



/* ==============================================================================================================
  ROLE  :   Arret d'une requete
============================================================================================================== */
TE_TLTXT_return_value g_TTX_clearRequest ( IDP_Player player,uint32_t request_tag)
{
  (void)player;
  if (player)
  {
      (void) CAPPRES_DRIVER_ClearRequest(player->capDriver,request_tag);
  }
  return(TLTXT_ERROR_NONE);
}


/* ==============================================================================================================
  ROLE  :   Liberation d'une page recue
============================================================================================================== */
void g_TTX_page_free ( uint32_t type, uint32_t ptr_data )
{
}

/* ==============================================================================================================
  ROLE  :   Recup d'une page recue
============================================================================================================== */
void g_TTX_get_data ( uint32_t type,
                      uint32_t ptr_address_buf,
                      uint32_t *ptr_buff_page )
{
  switch(type)
  {
    case PAGE         : (void)memcpy((void *)ptr_buff_page, (void *)ptr_address_buf, sizeof(CAPPRES_DRIVER_page_data));   break;
    case PACKET_0     : (void)memcpy((void *)ptr_buff_page, (void *)ptr_address_buf, sizeof(CAPPRES_DRIVER_PACKET_X0));  break;
    case PACKET_8_30  : (void)memcpy((void *)ptr_buff_page, (void *)ptr_address_buf, sizeof(CAPPRES_DRIVER_PACKET_8_30)); break;
    default           : break;
  }
}


/*  End of file teletext_driver.c */
