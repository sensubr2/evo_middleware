/***********************************************************************************************************************************/
/***********************************************************************************************************************************/
/********																													                                                          ********/
/********						Copyright I.D.P. (INTERACTIF DELTA PRODUCTION, S.A.) © 1999									                            ********/
/********						All Rights Reserved.																		                                                ********/
/********																													                                                          ********/
/***********************************************************************************************************************************/
/***********************************************************************************************************************************/



#ifndef __TELETEXT_IDP_H__
#define __TELETEXT_IDP_H__

#ifndef MH_CORE_4_0_TTXT
#include <cappres_magazine_friend.h>
#else
#include "cappres_magazine_friend.h"
#endif

#define FULL_TELETEXT_TYPE   4


/* TYPES MESSAGES */
typedef enum
{

  MSG_TYPE_TLT = 1100,
  MSG_TYPE_TLTXT_NEW_PAGE,
  MSG_TYPE_TLTXT_NEW_PACKET,
  MSG_TYPE_TLTXT_REQUEST_ACCEPTED,
  MSG_TYPE_TLTXT_REQUEST_FAILED,
  MSG_TYPE_8_30,
  MSG_TYPE_TLTX /* not used */

} tlt_message_type;


#define TIMER_TAG_8_30         100
#define TIMER_8_30_VALUE       3000 /* Temps en millisecondes d'attente de la trame 8/30 */

/**********************************************************************/
/*****  Codes, tag et types commun Appli O_code et native         *****/
/**********************************************************************/

#define NON_BLOQUANT_8_30 /* Nouvelle attente 8-30 */

#define FIRST_POSSIBLE_PAGE_NUMBER  100     /* No de page minimum */
#define LAST_POSSIBLE_PAGE_NUMBER   899     /* No de page maximum */

#define NB_DIGITS_NUMERO_DE_PAGE    3
#define CARACTERE_MODE_NORMAL       'P'
#define CARACTERE_MODE_HALT         'H'
#define CARACTERE_SAISIE            '?'

#define MODE_TELETEXTE_OFF          0
#define MODE_TELETEXTE_ACTIF        1
#define MODE_TELETEXTE_AFFICHAGE    2

#define       TLT_RED                       0x001c
#define       TLT_GREEN                     0x001d
#define       TLT_YELLOW                    0x001f
#define       TLT_BLUE                      0x001e

/**********************/
/*****  MESSAGES  *****/
/**********************/
enum
{
  ZOOM_SIMPLE_HEIGHT = 0,
  ZOOM_DOUBLE_HEIGHT_TOP,
  ZOOM_DOUBLE_HEIGHT_BOTTOM
};

#endif /* __TELETEXT_IDP_H__ */
