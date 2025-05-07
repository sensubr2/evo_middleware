/***********************************************************************************************************************************/
/***********************************************************************************************************************************/
/********                                                                                                                                                                             ********/
/********                       Copyright I.D.P. (INTERACTIF DELTA PRODUCTION, S.A.) © 1999                                                             ********/
/********                       All Rights Reserved.                                                                                                                        ********/
/********                                                                                                                                                                             ********/
/***********************************************************************************************************************************/
/***********************************************************************************************************************************/

#ifndef __N_BLOC_H
#define __N_BLOC_H


#ifndef MH_CORE_4_0_TTXT
#include "system_common.h"

#include <stdint.h>
#else
#include "system_common.h"
#endif


/************************************************************************************/
/*****                          Parametres des fontes                                                     *****/
/************************************************************************************/
#define         HAUTEUR_FONTES                      20      /* Hauteur de la fonte (taille normale) */
#define         LARGEUR_FONTES                      12      /* Largeur de la fonte (taille normale) */
#define         CODAGE_LIGNE_FONTES             16      /* Chaque ligne d'un caractere de la fonte est code sur un unsigned short (16 bits) */

#define         COULEUR_TRANSPARENTE              0

#define         FONTE_G0                                0
#define         FONTE_G1                                1
#define         FONTE_G1_S                            2
#define         FONTE_G2                                3
#define     FONTE_G0_CYRILLIC_OPTION1   4
#define     FONTE_G0_CYRILLIC_OPTION2   5
#define     FONTE_G0_CYRILLIC_OPTION3   6
#define     FONTE_G0_GREEK              7
#define     FONTE_G0_ARABIC             8
#define     FONTE_G0_HEBREW             9
#define     FONTE_G2_CYRILLIC           10
#define     FONTE_G2_GREEK              11
#define     FONTE_G2_ARABIC             12

#define         CARACTERE_DEBUT_FONTES          0x20    /* Premier caractere des fontes (inclu)           */
#define         CARACTERE_FIN_FONTE_G0          0xEC    /* Dernier caractere de la fonte  G0 (inclu)    */
#define         CARACTERE_FIN_FONTE_G1          0x7F    /* Dernier caractere des   fontes G1 (inclu)    */
#define         CARACTERE_FIN_FONTE_G2          0x7F    /* Dernier caractere de la fonte  G2 (inclu)    */
#define         CARACTERE_FIN_FONTE_G0_CYRILLIC_OPTION1         0x7F    /* Dernier caractere de la fonte  G0 Cyrillic Option1 (inclu)   */
#define     CARACTERE_FIN_FONTE_G0_CYRILLIC_OPTION2     0x7F  /* Dernier caractere de la fonte  G0 Cyrillic Option2 (inclu) */
#define     CARACTERE_FIN_FONTE_G0_CYRILLIC_OPTION3     0x7F  /* Dernier caractere de la fonte  G0 Cyrillic Option3 (inclu) */
#define     CARACTERE_FIN_FONTE_G0_GREEK                0x7F  /* Dernier caractere de la fonte  G0 Greek (inclu)    */
#define     CARACTERE_FIN_FONTE_G0_ARABIC               0x7F  /* Dernier caractere de la fonte  G0 Arabic (inclu)   */
#define     CARACTERE_FIN_FONTE_G0_HEBREW               0x7F  /* Dernier caractere de la fonte  G0 Hebrew (inclu)   */
#define     CARACTERE_FIN_FONTE_G2_CYRILLIC             0x7F  /* Dernier caractere de la fonte  G2 Cyrillic (inclu) */
#define     CARACTERE_FIN_FONTE_G2_GREEK                0x7F  /* Dernier caractere de la fonte  G2 Greek (inclu)    */
#define     CARACTERE_FIN_FONTE_G2_ARABIC               0x7F  /* Dernier caractere de la fonte  G2 Arabic (inclu)   */



/************************************************************************************/
/*****                      Type et parametres des Blocs mono-style                             *****/
/************************************************************************************/
#define             MAX_CHAR                            255


typedef struct
{
  uint16_t  X, Y;
}TD_TLTXT_Coordinates;
typedef uint8_t  TD_TLTXT_Color;
typedef enum
{
  TLTXT_CHARACTER_SET_G0,
  TLTXT_CHARACTER_SET_G1,
  TLTXT_CHARACTER_SET_G2,
  TLTXT_CHARACTER_SET_G0_CYRILLIC_OPTION1,
  TLTXT_CHARACTER_SET_G0_CYRILLIC_OPTION2,
  TLTXT_CHARACTER_SET_G0_CYRILLIC_OPTION3,
  TLTXT_CHARACTER_SET_G0_GREEK,
  TLTXT_CHARACTER_SET_G0_ARABIC,
  TLTXT_CHARACTER_SET_G0_HEBREW,
  TLTXT_CHARACTER_SET_G2_CYRILLIC,
  TLTXT_CHARACTER_SET_G2_GREEK,
  TLTXT_CHARACTER_SET_G2_ARABIC
}   TD_TLTXT_CharacterSet;
typedef enum
{
  TLTXT_CONTIGUOUS_GRAPHICS,
  TLTXT_SEPARETED_GRAPHICS
} TD_TLTXT_MosaicsType;
typedef enum
{
  TLTXT_NORMAL_HEIGHT,
  TLTXT_DOUBLE_HEIGHT
}   TD_TLTXT_Height;
typedef enum
{
  TLTXT_NORMAL_WIDTH,
  TLTXT_DOUBLE_WIDTH
}   TD_TLTXT_Width;
typedef enum
{
  TLTXT_VISIBLE_TEXT,
  TLTXT_HIDDEN_TEXT
}   TD_TLTXT_Hidden;
typedef enum
{
  TLTXT_STABLE_TEXT,
  TLTXT_BLINK_TEXT
}   TD_TLTXT_Blinking;


typedef struct _TD_TLTXT_bloc_ressource
{
    TD_TLTXT_Coordinates      Position;
    TD_TLTXT_CharacterSet     CharacterSet;/*first G0 character set*/
    TD_TLTXT_CharacterSet     SecondCharacterSet;    /*second G0 character set*/
    TD_TLTXT_CharacterSet     G2CharacterSet;    /*G2 character set*/
    TD_TLTXT_MosaicsType      MosaicsType;
    TD_TLTXT_Color            BackgroundColor;
    TD_TLTXT_Color            ForegroundColor;
    TD_TLTXT_Height           TextHeight;
    TD_TLTXT_Width            TextWidth;
    TD_TLTXT_Hidden           IsTextHidden;
    TD_TLTXT_Blinking         IsTextBlinking;
    char                     *StringText;
    struct _TD_TLTXT_bloc_ressource *nextBloc;

} TD_TLTXT_bloc_ressource;

/************************************************************************************/
/*****              Prototype des fonctions d'affichage             *****/
/************************************************************************************/
extern  void            N_TLTNUM_InitBitmap     ( IDP_Player player );
extern  void            Nettoie_OSD                 ( IDP_Player player );
extern  void            Efface_OSD                  ( IDP_Player player );
extern	void			IDP_bloc_update			  ( IDP_Player player,TD_TLTXT_bloc_ressource * td_tltxt_bloc_ressource, int a);
extern  void            IDP_bloc_update_header( IDP_Player player,TD_TLTXT_bloc_ressource * td_tltxt_bloc_ressource);
    


/************************************************************************************/
/*****                              Bitmap de travail                                                       *****/
/************************************************************************************/
typedef struct
{
   uint32_t left;
   uint32_t top;
   uint32_t right;
   uint32_t bottom;
}Rect;

typedef  struct  Rect*     RectPtr;


typedef struct
{
  uint8_t                        *bitmap;
    Rect                            zone_osd;                       /* Zone OSD hardware (74 %)     */
    Rect                            zone;                             /* Zone du bitmap (n lignes)  */
    uint32_t                      taille_alloc;             /* Taille en octets du bitmap   */
    uint32_t                        hauteur;                        /* Hauteur en pixels du bitmap*/
    uint32_t                        nb_pix_ligne;               /* Nombre de pixels par ligne   */
    uint32_t                        OOSD_byte_per_line; /* Nombre d'octets par ligne    */

} TYP_N_TLTNUM_bitmap;


#endif
