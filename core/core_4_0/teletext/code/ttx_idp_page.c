/***********************************************************************************************************************************/
/***********************************************************************************************************************************/
/********																													                                                          ********/
/********						Copyright I.D.P. (INTERACTIF DELTA PRODUCTION, S.A.) © 1999									                            ********/
/********						All Rights Reserved.																		                                                ********/
/********																													                                                          ********/
/***********************************************************************************************************************************/
/***********************************************************************************************************************************/


#ifdef MH_CORE_4_0_TTXT
#include "fusion2core.h"
#endif
#include "idp_general.h"
#include "ttx_idp_main.h"
#include "ttx_idp_decode.h"
#include "ttx_idp_page.h"
#include "system_common.h"


/* ==============================================================================================================
	ROLE	:	Fait "flasher" la page courante
	ROLE	:	make the current page to blink
============================================================================================================== */
void CLA_tltxt_page_flash(IDP_Player player)
{
	TD_TLTXT_bloc_ressource		*local_curr_page_blocs,*ptr_blocs;

	/* Est-on en mode affichage ? */
	if ((player->N_TLTNUM_mode_teletexte != MODE_TELETEXTE_AFFICHAGE) || (!player->N_TLTNUM_curr_page_blinking))
        {
            return;
        }

	player->N_TLTNUM_flash = !player->N_TLTNUM_flash;

  /* Dans le cas d'un ZOOM_DOUBLE_HEIGHT_BOTTOM */
  local_curr_page_blocs = player->N_TLTNUM_curr_page_blocs;
  
	/* On ne rafraichit pas la 1ere ligne en flashant (sauf en Double_Height_Bottom) */
	if( player->N_TLTNUM_zoom_mode != ZOOM_DOUBLE_HEIGHT_BOTTOM )
  {
    for (local_curr_page_blocs = player->N_TLTNUM_curr_page_blocs ; local_curr_page_blocs != NULL ; local_curr_page_blocs = local_curr_page_blocs->nextBloc)
    {
        if (local_curr_page_blocs->Position.Y >= (uint16_t)(Y_DEBUT_ECRITURE + HAUTEUR_CARACTERES * player->zoom))
        {
          break;
        }
    }
    if (local_curr_page_blocs == NULL)
    {
      return;
    }
  }

	/* Affichage de la page teletexte (Header + suite de la page) */
	IDP_bloc_update(player,local_curr_page_blocs, TRUE);

  	/* Parse du header teletexte */
	ptr_blocs = ParseHeader(player,(unsigned char *)player->N_TLTNUM_ligne_0);

	/* Affichage de la page teletexte */
	IDP_bloc_update_header(player,ptr_blocs);

	ReleaseHeader(player);

	/* Relance le clignotement */
  {
    CAPPRES_Event    event;
    SYSTEM_STATUS    status;

    event.type = (int32_t)CAPPRES_MAG_EVENT_SET_ALARM;
    event.data = player;

    /* Arret du timer */
    status = CAPPRES_EVENTBUFFER_PostEvent(player->capDriver->eventBuffer,&event);
  }

}

/* ==============================================================================================================
	ROLE	:	Affiche une nouvelle page
	ROLE	:	Decode the page
============================================================================================================== */
void CLA_tltxt_page_decode(IDP_Player player,CAPPRES_TTX_page *ptr_page)
{
	TD_TLTXT_bloc_ressource		*ptr_bloc;
  CAPPRES_Event             event;
  SYSTEM_STATUS             status;


  /* Utile ? */
  if (player->N_TLTNUM_mode_teletexte != MODE_TELETEXTE_AFFICHAGE) {return;}
	
	/* Stop the flash timer if it's already started */
  if (player->flashTimerId != SYSTEMALARM_HANDLE_ILLEGAL)
  {
    event.type = CAPPRES_MAG_EVENT_CANCEL_ALARM;
    event.data = player;

    status = CAPPRES_EVENTBUFFER_PostEvent(player->capDriver->eventBuffer,&event);
  }

	player->N_TLTNUM_flash = 1; /*FLASH ON*/

	/* Liberation des blocs */
  ReleasePage(player);

	/* Parse de la page teletexte */
	player->N_TLTNUM_curr_page_blocs = ParsePage(player,ptr_page);

  /* Mise a jour du flag transparent */
	UpdateModeTransparent(player);

	/* Affichage de la page teletexte */
	IDP_bloc_update(player,player->N_TLTNUM_curr_page_blocs, FALSE);

	/* Lance le clignotement ( sauf en double hauteur )*/
	player->N_TLTNUM_curr_page_blinking = 0;
	if (player->N_TLTNUM_zoom_mode == ZOOM_SIMPLE_HEIGHT)
  {
    for (ptr_bloc =  player->N_TLTNUM_curr_page_blocs ; ptr_bloc != NULL ; ptr_bloc = ptr_bloc->nextBloc)
    {
      if (ptr_bloc->IsTextBlinking == TLTXT_BLINK_TEXT)
      {
	player->N_TLTNUM_curr_page_blinking = 1;

        event.type = (int32_t)CAPPRES_MAG_EVENT_SET_ALARM;
        event.data = player;

        /* Se the timer */
        status = CAPPRES_EVENTBUFFER_PostEvent(player->capDriver->eventBuffer,&event);

			  break;
      }
    }
  }
}

/* ==============================================================================================================
	ROLE	:	Affiche une nouvelle ligne 0
	ROLE	:	Decode the row 0
============================================================================================================== */
void CLA_tltxt_packet_X0_decode(IDP_Player player)
{
	TD_TLTXT_bloc_ressource		*ptr_blocs;

	if ((player->N_TLTNUM_mode_teletexte != MODE_TELETEXTE_AFFICHAGE) /*|| (N_TLTNUM_mode_subtitling == SUBTITLE)*/) {return;}
	/* Parse du header teletexte */
	ptr_blocs = ParseHeader(player,(unsigned char *)player->N_TLTNUM_ligne_0);

	/* Affichage de la page teletexte */
	IDP_bloc_update_header(player,ptr_blocs);
	/* Liberation des blocs */
	ReleaseHeader(player);
}

