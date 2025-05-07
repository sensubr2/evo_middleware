/***********************************************************************************************************************************/
/***********************************************************************************************************************************/
/********                                                                                                                                                                             ********/
/********                       Copyright I.D.P. (INTERACTIF DELTA PRODUCTION, S.A.) © 1999                                                             ********/
/********                       All Rights Reserved.                                                                                                                        ********/
/********                                                                                                                                                                             ********/
/***********************************************************************************************************************************/
/***********************************************************************************************************************************/


#ifndef __IDP_TELETEXTE_GENERAL_H
#define __IDP_TELETEXTE_GENERAL_H



#include "cappres_magazine_friend.h"

/****************************/
/*****  Defines divers  *****/
/****************************/

#define BOOL(x)   ((x) ? "TRUE" : "FALSE")
#define STR(x)    ((x == NULL) ? "NULL" : x)
#define MOTIF(c)  ((uint32_t)((((((((((((((c << 4) + c) << 4) + c) << 4) + c) << 4) + c) << 4) + c) << 4) + c) << 4) + c))

#define CAPPRES_MAGAZINE_Alloc(x)      MEMMAN_API_AllocStaticP(g_cappresConfig.memPool[CAPPRES_MEMPOOL_CAPPRES_INDEX].pool, (x) )
#define CAPPRES_MAGAZINE_Realloc(x,y)  MEMMAN_API_ReallocStaticP(g_cappresConfig.memPool[CAPPRES_MEMPOOL_CAPPRES_INDEX].pool, (x), (y) )
#define CAPPRES_MAGAZINE_Free(p)       MEMMAN_API_FreeStaticP(g_cappresConfig.memPool[CAPPRES_MEMPOOL_CAPPRES_INDEX].pool, (p) )


/*#define LINE_MASK  */ /* Activation du line_mask */
#define FULL_TELETEXT   /* Utilisation des parties FULL TELETEXT */

/********************/
/*****  Langues *****/
/********************/

#define UNDEFINED_LANGUAGE  0x7F
#define FRENCH              0
#define ENGLISH             1
#define GERMAN              2
#define SWEDISH_FINNISH     3
#define ITALIAN             4
#define PORTUGUESE_SPAINSH  5
#define CZECH_SLOVAK        6
#define POLISH                   7
#define TURKISH                  8
#define SERBIAN_CROATIAN         9
#define SERBIAN_CROATIAN_NOTE3  10
#define RUMANIAN                11
#define ESTONIAN                12
#define LETTISH_LITHUANIAN      13
#define RUSSIAN_BULGARIAN       14
#define UKRAINIAN               15
#define GREEK                   16
#define ARABIC                  17
#define HEBREW                  18

#define NB_LANGUAGE             19

#define DEFAULT_LANGUAGE    ENGLISH

#define NB_SPECIAL_CHARACTERS 13

/************************************/
/*****  Parametres d'affichage  *****/
/************************************/

#define NB_LINES_MAX                25
#define NB_COLUMN_MAX               40

#define LARGEUR_CARACTERES          12
#define HAUTEUR_CARACTERES          20

#define X_DEBUT_ECRITURE            119
#define Y_DEBUT_ECRITURE             30 

#define LARGEUR_ZONE_ECRITURE       (NB_COLUMN_MAX * LARGEUR_CARACTERES)
#define HAUTEUR_ZONE_ECRITURE       (NB_LINES_MAX  * HAUTEUR_CARACTERES)

#if 1
#define X_DEBUT_ZONE_OSD_TELETEXTE  96
#define Y_DEBUT_ZONE_OSD_TELETEXTE  10
#define X_FIN_ZONE_OSD_TELETEXTE    624
#define Y_FIN_ZONE_OSD_TELETEXTE    560 /* Limite basse de l'affichage sur OSD */
#else
#define X_DEBUT_ZONE_OSD_TELETEXTE  0
#define Y_DEBUT_ZONE_OSD_TELETEXTE  0
#define X_FIN_ZONE_OSD_TELETEXTE    624
#define Y_FIN_ZONE_OSD_TELETEXTE    560 /* Limite basse de l'affichage sur OSD */
#endif

/**********************************************************************/
/*****  Caracteristiques du bitmap de travail pour l'OSD en natif *****/
/**********************************************************************/

#define HAUTEUR_BITMAP_DE_TRAVAIL   80    /* Doit etre proportionnel a HAUTEUR_CARACTERES */
#define X_DEBUT_BITMAP              X_DEBUT_ZONE_OSD_TELETEXTE
#define X_FIN_BITMAP                X_FIN_ZONE_OSD_TELETEXTE


/********************************/
/************  Couleurs *********/
/********************************/
#define IDP_BLACK               0
#define IDP_RED                 1
#define IDP_GREEN               2
#define IDP_YELLOW              3
#define IDP_BLUE                4
#define IDP_MAGENTA             5
#define IDP_CYAN                6
#define IDP_WHITE               7
#define TRANSPARENT             8
#ifdef MH_CORE_4_0_TTXT
#define IDP_BLACK_DUPLICATE     9
#endif

#define FULL_COLOR        230
#define NO___COLOR         20

#define NB_COLOR_PALETTE   16

/**********************************************************************/
/*****  Codes, tag et types pour le fonctionnement du teletexte   *****/
/**********************************************************************/

#define NO_TAG                       0      /* Numero de tag bidon pour un request de page */
#define NO_PAGE                      0      /* Numero de page bidon */
#define NO_SUBPAGE                  -1      /* Numero de sous page bidon (sous page non definie) */
#define WAIT_SUBPAGE                -2      /* Numero de sous page bidon (sous page en  attente) */

#define NULL_PAGE                   0xFF    /* Numero de page null    (NORME) */
#define NULL_SUBPAGE                0x3F7F  /* Numero de sous page null  (NORME) */

#define NB_TRIPLET_PACKET_26        13
#define MAX_PACKET_26_NUMBER        16

#define PAGE_SOMMAIRE_DEFAULT       100

#define BLINKING_TIME               500

#define X0_NOTIFICATION_FREQUENCY   40       /* Frequence a laquelle le driver doit nous envoyer les trames X0 */

#define WITHOUT_SUBPAGE_EMPILAGE 1
/********************************************************************/
/*****  GESTION DES REQUETES DU DRIVER                          *****/
/*****  4 requetes de page + 1 requete X0                       *****/
/*****  ( + 1 requete 8/30 faite seule donc n'apparait pas ici) *****/
/********************************************************************/

enum
{
  REQUETE_PAGE_COURANTE = 0,
  REQUETE_X0,
  REQUETE_AUTRE,
  REQUETE_AUTRE_2,
  REQUETE_AUTRE_3,

  NB_REQ_MAX
};



#endif /* __IDP_TELETEXTE_GENERAL_H */

