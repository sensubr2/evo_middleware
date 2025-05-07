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

#include "idp_general.h"
#include "ttx_idp_main.h"
#include "ttx_idp_bloc.h"
#include "tlt_driver.h"
#include "tlt_idp.h"

#include <stdio.h>
#include <string.h>

static    uint32_t    N_TLTNUM_taille_partie_ligne_vide_fonte = (uint32_t)CODAGE_LIGNE_FONTES - (uint32_t)LARGEUR_FONTES;

void DefiniZone(Rect *zone, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);
void N_TLTNUM_InitBitmap(IDP_Player player);
void Nettoie_bitmap_de_travail(IDP_Player player);
void Affiche_bitmap_de_travail(IDP_Player player,uint16_t bas);
/*void Nettoie_OSD(IDP_Player player);
void Efface_OSD(IDP_Player player);   */
void AfficheString(IDP_Player player,uint16_t x, uint16_t y, TD_TLTXT_Color couleur_ecrit, TD_TLTXT_Color couleur_fond, char *str, TD_TLTXT_CharacterSet identifieur_fonte, TD_TLTXT_MosaicsType type_mosaique,
TD_TLTXT_Height TextHeight, TD_TLTXT_Width TextWidth);
void AfficheListeBlocs(IDP_Player player,TD_TLTXT_bloc_ressource *bloc_debut, TD_TLTXT_bloc_ressource *bloc_fin);
void AfficheListeBlocsForFlashMode(IDP_Player player,TD_TLTXT_bloc_ressource *bloc_debut, TD_TLTXT_bloc_ressource *bloc_fin);



/* ==============================================================================================================
    ROLE    :   Definition d'une zone
    ROLE    :   Define a zone (zone is part of bitmap) 
============================================================================================================== */
void DefiniZone(Rect *zone, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
  zone->left   = x1;
  zone->top    = y1;
  zone->right  = x2;
  zone->bottom = y2;
}


/* ==============================================================================================================
    ROLE    :   Allocation et initialisation du bitmap OSD de travail
    ROLE    :   Allocation and initialisation of bitmap OSD 
============================================================================================================== */
void N_TLTNUM_InitBitmap(IDP_Player player)
{
  uint32_t  nb_pixels;
  Rect      loc_rect;

      /* Au cas ou */
  if (player->N_TLTNUM_bitmap.bitmap != NULL) {(void)CAPPRES_MAGAZINE_Free( player->N_TLTNUM_bitmap.bitmap);}

  /* Zone OSD */
  player->N_TLTNUM_bitmap.zone_osd.left   = (uint32_t)X_DEBUT_ZONE_OSD_TELETEXTE;
  player->N_TLTNUM_bitmap.zone_osd.top    = (uint32_t)Y_DEBUT_ZONE_OSD_TELETEXTE;
  player->N_TLTNUM_bitmap.zone_osd.right  = (uint32_t)X_FIN_ZONE_OSD_TELETEXTE;
  player->N_TLTNUM_bitmap.zone_osd.bottom = (uint32_t)Y_FIN_ZONE_OSD_TELETEXTE;

  /* Allocation & initialisation */
  player->N_TLTNUM_bitmap.hauteur           = (uint32_t)HAUTEUR_BITMAP_DE_TRAVAIL;
  DefiniZone(&(player->N_TLTNUM_bitmap.zone), (uint16_t)X_DEBUT_BITMAP, (uint16_t)0, (uint16_t)X_FIN_BITMAP, (uint16_t)(player->N_TLTNUM_bitmap.hauteur));
  
  player->N_TLTNUM_bitmap.nb_pix_ligne      = (uint32_t)player->N_TLTNUM_bitmap.zone_osd.right - (uint32_t)player->N_TLTNUM_bitmap.zone_osd.left;
  player->N_TLTNUM_bitmap.OOSD_byte_per_line= player->N_TLTNUM_bitmap.nb_pix_ligne;
  nb_pixels = (((uint32_t)player->N_TLTNUM_bitmap.zone.right - (uint32_t)player->N_TLTNUM_bitmap.zone.left) * ((uint32_t)player->N_TLTNUM_bitmap.zone.bottom - (uint32_t)player->N_TLTNUM_bitmap.zone.top));
  player->N_TLTNUM_bitmap.taille_alloc      = nb_pixels + (uint32_t)10;


  loc_rect.left = player->N_TLTNUM_bitmap.zone.left;
    loc_rect.top    = player->N_TLTNUM_bitmap.zone.top;
    loc_rect.right  = player->N_TLTNUM_bitmap.zone.right;
    loc_rect.bottom = player->N_TLTNUM_bitmap.zone.bottom;

  player->bitmap =  (void *)player->capDisplay->bitmapAlloc(player->capDisplay->displayContext,X_FIN_ZONE_OSD_TELETEXTE - X_DEBUT_ZONE_OSD_TELETEXTE,
  Y_FIN_ZONE_OSD_TELETEXTE - Y_DEBUT_ZONE_OSD_TELETEXTE,&player->ptr_data,&player->nb_byte_p_line);

  player->N_TLTNUM_bitmap.OOSD_byte_per_line= (uint32_t)player->nb_byte_p_line;
  player->N_TLTNUM_bitmap.bitmap = (uint8_t *)player->ptr_data;
}

/* ==============================================================================================================
    ROLE    :   Nettoyage du bitmap OSD de travail
                A utiliser avant tout travail dessus
    ROLE    :   Clean the bitmap before process  
============================================================================================================== */
void Nettoie_bitmap_de_travail(IDP_Player player)
{
  (void)memset(player->N_TLTNUM_bitmap.bitmap,(int)player->N_TLTNUM_background_fill, (size_t)player->N_TLTNUM_bitmap.taille_alloc);
}

/* ==============================================================================================================
    ROLE    :   Affichage du bitmap OSD de travail
                A utiliser apres remplissage / modification
    ROLE    :  Displaying of bitmap OSD 
                To be used after filling or modifying the bitmap
============================================================================================================== */
void Affiche_bitmap_de_travail(IDP_Player player,uint16_t bas)
{
    Rect                               loc_rect;
  static uint16_t                  s_clut2ARGB16[NB_COLORS];
  static uint32_t                  s_clut2ARGB32[NB_COLORS];
  static int                       s_colorInit16 = 0;
  static int                       s_colorInit32 = 0;

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("Affiche_bitmap_de_travail");
  
  loc_rect.left = player->N_TLTNUM_bitmap.zone.left;
    loc_rect.top    = player->N_TLTNUM_bitmap.zone.top;
    loc_rect.right  = player->N_TLTNUM_bitmap.zone.right;
    loc_rect.bottom = (bas < player->N_TLTNUM_bitmap.zone.bottom) ? bas : player->N_TLTNUM_bitmap.zone.bottom;


  if (player != NULL)
  {
   switch(player->pixelFormat)
   {
     case GFX_PIXEL_FORMAT_CLUT8:

      (void)player->capDisplay->bitmapDraw((void* )player->capDisplay->displayContext,(void* )player->bitmap,0,0,(uint16_t)(loc_rect.right - loc_rect.left) ,
                                          (uint16_t)(loc_rect.bottom - loc_rect.top),(int32_t) loc_rect.left,
                                          (int32_t) loc_rect.top);
     break;

     case GFX_PIXEL_FORMAT_ARGB16_4444:
     case GFX_PIXEL_FORMAT_ARGB16_4444_PREMULT:
     {
      if(s_colorInit16 == 0)
      {
        uint8_t*   palette;
        int        i;

        palette = (uint8_t*)cappres_magazine_palette;
        for (i=0;i<NB_COLORS;i++)
        {
          s_clut2ARGB16[i]  = ((Card16)(palette[(i * 4)    ] & (Card16)0xF0)) << 8;
          s_clut2ARGB16[i] |= ((Card16)(palette[(i * 4) + 1] & (Card16)0xF0)) << 4;
          s_clut2ARGB16[i] |= ((Card16)(palette[(i * 4) + 2] & (Card16)0xF0))     ;
          s_clut2ARGB16[i] |= ((Card16)(palette[(i * 4) + 3]       )) >> 4;
        }
        s_colorInit16 = 1;
      }
      {
        int         i;
        uint8_t*    ptr = player->N_TLTNUM_bitmap.bitmap;
        uint16_t*   buffer;

        buffer  = (uint16_t *) CAPPRES_MAGAZINE_Alloc( (X_FIN_ZONE_OSD_TELETEXTE - X_DEBUT_ZONE_OSD_TELETEXTE)*
                                                       (Y_FIN_ZONE_OSD_TELETEXTE - Y_DEBUT_ZONE_OSD_TELETEXTE)* sizeof(uint16_t));
        for(i=0;i<((X_FIN_ZONE_OSD_TELETEXTE - X_DEBUT_ZONE_OSD_TELETEXTE)*(Y_FIN_ZONE_OSD_TELETEXTE - Y_DEBUT_ZONE_OSD_TELETEXTE));i++)
        {
          buffer[i] =  (Card16)s_clut2ARGB16[ptr[i]];
        }
        (void)memcpy(ptr,buffer,(X_FIN_ZONE_OSD_TELETEXTE - X_DEBUT_ZONE_OSD_TELETEXTE)*(Y_FIN_ZONE_OSD_TELETEXTE - Y_DEBUT_ZONE_OSD_TELETEXTE));
        (void)CAPPRES_MAGAZINE_Free(buffer);

       (void)player->capDisplay->bitmapDraw((void* )player->capDisplay->displayContext,(void* )player->bitmap,0,0,(uint16_t)(loc_rect.right - loc_rect.left) ,
                                          (uint16_t)(loc_rect.bottom - loc_rect.top),(int32_t) loc_rect.left,
                                          (int32_t) loc_rect.top);
      }
    }
    break;
     
     case GFX_PIXEL_FORMAT_ARGB32_8888:
     case GFX_PIXEL_FORMAT_ARGB32_8888_PREMULT:
     {
      if(s_colorInit32 == 0)
      {
        uint8_t*   palette;
        int        i;

        palette = (uint8_t*)cappres_magazine_palette;
        for(i = 0; i < NB_COLORS; i++)
        {
        s_clut2ARGB32[i]  = ((Card32)(palette[(i * 4)    ] & (Card32)0xFF)) << 24;
        s_clut2ARGB32[i] |= ((Card32)(palette[(i * 4) + 1] & (Card32)0xFF)) << 16;
        s_clut2ARGB32[i] |= ((Card32)(palette[(i * 4) + 2] & (Card32)0xFF)) <<  8;
        s_clut2ARGB32[i] |= ((Card32)(palette[(i * 4) + 3] & (Card32)0xFF)) ;
        }
      s_colorInit32 = 1;
      }
      {
        int         i;
        uint8_t*    ptr = player->N_TLTNUM_bitmap.bitmap;
        uint32_t*   buffer;


        buffer  = (uint32_t *) CAPPRES_MAGAZINE_Alloc( (X_FIN_ZONE_OSD_TELETEXTE - X_DEBUT_ZONE_OSD_TELETEXTE)*
                                                       (Y_FIN_ZONE_OSD_TELETEXTE - Y_DEBUT_ZONE_OSD_TELETEXTE)* sizeof(uint32_t));
                                       
        for(i=0;i<((X_FIN_ZONE_OSD_TELETEXTE - X_DEBUT_ZONE_OSD_TELETEXTE)*(Y_FIN_ZONE_OSD_TELETEXTE - Y_DEBUT_ZONE_OSD_TELETEXTE));i++)
        {
          buffer[i] =  (Card32)s_clut2ARGB32[ptr[i]];
        }

        memcpy(ptr,buffer,(X_FIN_ZONE_OSD_TELETEXTE - X_DEBUT_ZONE_OSD_TELETEXTE)*(Y_FIN_ZONE_OSD_TELETEXTE - Y_DEBUT_ZONE_OSD_TELETEXTE));
        (void)CAPPRES_MAGAZINE_Free(buffer);
       (void)player->capDisplay->bitmapDraw((void* )player->capDisplay->displayContext,(void* )player->bitmap,0,0,(uint16_t)(loc_rect.right - loc_rect.left) ,
                                          (uint16_t)(loc_rect.bottom - loc_rect.top),(int32_t) loc_rect.left,
                                          (int32_t) loc_rect.top);
      }
    }
    break;
    default:
       CAPPRES_MAGZINE_PRINT_E(("Unknown pixel format"));
   }
 }

  return;
}

/* ==============================================================================================================
    ROLE    :   Nettoyage de tout l'OSD en transparent (Pour la fin du teletexte ou sous-titre)
    ROLE    :   Drawing the screen with transparency ( for subtitles or when teletext is stopped )
============================================================================================================== */
void Nettoie_OSD(IDP_Player player)
{
  if (player != NULL)
  {
     int32_t  w,h;
     (void) CAPPRES_MAGAZINE_PLAYER_GetFrameDimension((CAPPRES_MAGAZINE_Player)player,&w,&h);
     player->capDisplay->fill(player->capDisplay->displayContext,(uint32_t)TRANSPARENT,(int32_t)0,(int32_t)0,(uint16_t)w,(uint16_t)h);
  }
}

/* ==============================================================================================================
    ROLE    :   Nettoyage de tout l'OSD en couleur de fond
    ROLE    :   Drawing the OSD background colour based on mode
============================================================================================================== */
void Efface_OSD(IDP_Player player)
{
  if (player != NULL)
  {
     int32_t  w,h;
     (void) CAPPRES_MAGAZINE_PLAYER_GetFrameDimension((CAPPRES_MAGAZINE_Player)player,&w,&h);
     player->capDisplay->fill(player->capDisplay->displayContext,(uint32_t)player->N_TLTNUM_background_fill,(int32_t)0,(int32_t)0,(uint16_t)w,(uint16_t)h);
  }
}


/* ==============================================================================================================
    ROLE        :   Ecrire une chaine de caractere dans une zone memoire pour OSD (4 bits / pixels)
    ROLE        :   Writing character string in OSD memory area (4 bits / pixels)

    ENTREE      :   x, y                    : Coordonnees relative (dans le bitmap) du point haut / gauche
                          couleur_ecrit       : Indice de la couleur d'ecriture dans la palette [0, 16]
                          couleur_fond        : Indice de la couleur de fond dans la palette [0, 16] ou 0xFF si pas
                                                          d'ecriture du fond
                          str                         : Chaine de caracteres a ecrire
                        identifieur_fonte   : Fonte (TLTXT_CHARACTER_SET_G0, TLTXT_CHARACTER_SET_G1 ou TLTXT_CHARACTER_SET_G2)
                          type_mosaique     : Fonte continue ou separée (TLTXT_CONTIGUOUS_GRAPHICS ou TLTXT_SEPARETED_GRAPHICS)
                          TextHeight            : Hauteur fonte (simple ou double)
                          TextWidth             : Largeur fonte (simple ou double)
    REMARQUE    :   Si la string est double hauteur, le bitmap doit etre assez grand
                          Le bitmap n'est pas nettoyé avant ecriture
    ENTREE      :   x, y                    : Relative coordinates of the top left coordinates of bitmap.
                          couleur_ecrit       : Text Colour index in the palette [0, 16]
                          couleur_fond        : BAckground colour index in palette [0, 16] or 0xFF if no
                                                          foreground colour
                          str                 : String to write
                          identifieur_fonte   : character sets (TLTXT_CHARACTER_SET_G0, TLTXT_CHARACTER_SET_G1 or TLTXT_CHARACTER_SET_G2)
                          type_mosaique     : mosaic (TLTXT_CONTIGUOUS_GRAPHICS or TLTXT_SEPARETED_GRAPHICS)
                          TextHeight            : height of text (simple or double)
                          TextWidth             : width of text (simple or double)
    REMARQUE    :  If string is in double height, the bitmap should be large enough
                          Bitmap should not be cleared before writing

============================================================================================================== */
/* Display String */
void AfficheString(IDP_Player player,uint16_t x, uint16_t y, TD_TLTXT_Color couleur_ecrit, TD_TLTXT_Color couleur_fond, char *str, TD_TLTXT_CharacterSet identifieur_fonte, TD_TLTXT_MosaicsType type_mosaique,
TD_TLTXT_Height TextHeight, TD_TLTXT_Width TextWidth)
{
    char           *ptr;
    uint8_t      *ptr_bitmap, *local_bitmap_ptr, caractere_min, caractere_max;
    uint16_t       *ptr_fonte, *fonte, car, count, base_count, i, j;
    uint32_t        base_offset_pix_lettre, offset_pix_lettre, offset_pix_y, offset_pix,
                      offset_ptr_fonte;

#ifdef MH_CORE_4_0_TTXT
    /* VERY IMPORTANT: if the color index is zero we should map it to the duplicated index */
    if ( IDP_BLACK == couleur_fond )
    {   
        couleur_fond = IDP_BLACK_DUPLICATE;
    }
    if ( IDP_BLACK == couleur_ecrit )
    {   
        couleur_ecrit = IDP_BLACK_DUPLICATE;
    }
#endif
    /* Init */
    local_bitmap_ptr    = player->N_TLTNUM_bitmap.bitmap;
  offset_pix_lettre = ((y * player->N_TLTNUM_bitmap.nb_pix_ligne) + x);
    caractere_min       = (uint8_t)CARACTERE_DEBUT_FONTES;
    

  switch (identifieur_fonte)
    {
        case TLTXT_CHARACTER_SET_G0 :   fonte = g0;
                                                      caractere_max = (uint8_t)CARACTERE_FIN_FONTE_G0;
                                                      break;
        case TLTXT_CHARACTER_SET_G1 : fonte = (type_mosaique == TLTXT_CONTIGUOUS_GRAPHICS) ? g1 : g1_s;
                                                      caractere_max = (uint8_t)CARACTERE_FIN_FONTE_G1;
                                                      break;
        case TLTXT_CHARACTER_SET_G2 :   fonte = g2; 
                                                      caractere_max = (uint8_t)CARACTERE_FIN_FONTE_G2;  
                                  /* CS : Prise en compte des caracteres colonne 4 de G2 */
                                  /* On n'écrit alors pas les pixels de fond             */
                                  if ((*str >= (char)0x41) && (*str <= (char)0x4F)) {couleur_fond = (TD_TLTXT_Color)0xFF;}
                                                      break;

        default                               : return;
    }
  
  /* 1. The below  code of limiting text width is added for CQ:
   *    CQ 644293: CLONE of 641959: Unwanted bar/patch on teletext pages and
   *    channel name not displayed properly. 
   *
   * 2. Below Comment by Arunagiri P:
   *    we hard code the text_width as NORMAL 
   *    (though the input char is DOUBLE_WIDTH or DOUBLE_SIZE).
   *    At present DOUBLE_WIDTH is not handled in IDP module properly. This needs more time.
   *    To be removed after appropriate changes are made in IDP.
   */
  TextWidth  = TLTXT_NORMAL_WIDTH;

  base_count = (TextHeight == TLTXT_NORMAL_HEIGHT) ? (uint16_t)HAUTEUR_FONTES : ((uint16_t)2 * (uint16_t)HAUTEUR_FONTES) ;
    base_offset_pix_lettre = (TextWidth  == TLTXT_NORMAL_WIDTH) ? (uint32_t)LARGEUR_FONTES : ((uint32_t)2 * (uint32_t)LARGEUR_FONTES);

  /* Pour chaque lettre */
    for (ptr = str ; *ptr > 0 ; ptr++, offset_pix_lettre += base_offset_pix_lettre)
    {
    if ((*ptr < (int)caractere_min) || (*ptr > (int)caractere_max)) {continue;}
        offset_pix_y = offset_pix_lettre;

        /* Pour chaque ligne de la lettre */
        count = base_count;
        for (ptr_fonte = &(fonte[(*ptr - CARACTERE_DEBUT_FONTES) * HAUTEUR_FONTES]), offset_ptr_fonte = (uint32_t)0 ; count > (uint16_t)0 ; count--, offset_ptr_fonte++)
        {
      /* Si on est en ZOOM, on ecrit 2 fois les lignes */
      for ( j = (uint16_t)0; j < (uint16_t)player->zoom; j++ )
      {
        offset_pix = offset_pix_y;
              car = (*ptr_fonte) << N_TLTNUM_taille_partie_ligne_vide_fonte;
              if (TextWidth  == TLTXT_NORMAL_WIDTH)
              {
                  for (i = (uint16_t)0 ; i < (uint16_t)LARGEUR_FONTES ; i++, car = car << 1, offset_pix++)
                  {
                      /* Pour chaque pixel */
                      if (car >= (uint16_t)0x8000)
                      {
                          /* Pixel de la lettre */
              ptr_bitmap = local_bitmap_ptr + offset_pix ; /* Cast : arrondi de l'offset */
              *ptr_bitmap = couleur_ecrit ;
            }
                      else if (couleur_fond != (TD_TLTXT_Color)0xFF)
                      {
                          /* Pixel de fond (si necessaire) */
              ptr_bitmap = local_bitmap_ptr + offset_pix ;
                          *ptr_bitmap = couleur_fond;
                      }else{/*Pour Misra*/}
                  }
              }
              else
              {
          /* Double Largeur */
                  for (i = (uint16_t)0 ; i < (uint16_t)LARGEUR_FONTES ; i++, car = car << 1, offset_pix++)
                  {
                      /* Pour chaque pixel */
                      if (car >= (uint16_t)0x8000)
                      {
                          /* Pixels de la lettre */
              ptr_bitmap = local_bitmap_ptr + offset_pix;
                          *ptr_bitmap = couleur_ecrit;
                          ptr_bitmap = local_bitmap_ptr + (++offset_pix);
                          *ptr_bitmap = couleur_ecrit;
                      }
                      else if (couleur_fond != (TD_TLTXT_Color)0xFF)
                      {
              ptr_bitmap = local_bitmap_ptr + offset_pix ;
                          *ptr_bitmap = couleur_fond ;
                          ptr_bitmap = local_bitmap_ptr + (++offset_pix);
                          *ptr_bitmap = couleur_fond ;
                      }
                      else
                          {offset_pix++;}
                  }
              }
        offset_pix_y += player->N_TLTNUM_bitmap.nb_pix_ligne;
      }

      ptr_fonte += (TextHeight == TLTXT_NORMAL_HEIGHT) ? (uint16_t)1 : ((uint16_t)offset_ptr_fonte % (uint16_t)2);
        }
    }
}


/* ==============================================================================================================
    ROLE          : Ecrire d'une serie de blocs mono-style SUR TOUTE UNE PAGE, en utilisant une zone memoire
                          pour OSD (4 bits / pixels)
    ENTREE      :   Pointeur sur debut et fin de liste chainée des blocs (Le pointeur de fin peut etre NULL)
    REMARQUE    :   La hauteur de la zone de travail (bitmap) DOIT etre n fois la hauteur d'un caractere
                          simple hauteur (HAUTEUR_CARACTERES) avec n >= 2
                        La zone de travail (bitmap) DOIT etre de largeur [X_DEBUT_BITMAP , X_FIN_BITMAP]

    ROLE          : Write a series of mono-block style ALL ON ONE PAGE using a memory area
                          in the OSD (4 bits / pixels)
    ENTREE      :   Pointers to first and last element in the linked list ( pointer for last element can be NULL)
    REMARQUE    :   Space used for the bitmap should be n times simple height of the character 
                          (HAUTEUR_CARACTERES) with n >= 2
                        Space used for the bitmap should be large [X_DEBUT_BITMAP , X_FIN_BITMAP]

============================================================================================================== */
void AfficheListeBlocs(IDP_Player player,TD_TLTXT_bloc_ressource *bloc_debut, TD_TLTXT_bloc_ressource *bloc_fin)
{
    uint32_t                          y_deb, y_deb_relatif, y_deb_lim, y_stop;
    uint32_t                          ligne;
    Rect                            zone_premiere_ligne;
    TD_TLTXT_bloc_ressource   *ptr_bloc;
  /* Au cas ou */
    if (bloc_debut == NULL) {return;}

  /* On efface toujours le bord haut de l'OSD */
  player->N_TLTNUM_bitmap.zone_osd.bottom   = Y_DEBUT_ECRITURE;
  /* removed the below since it clears and redisplay the entire 
   * page every time and it appears to be flickering
   */

  /* Efface_OSD(player); */
  player->N_TLTNUM_bitmap.zone_osd.bottom   = Y_FIN_ZONE_OSD_TELETEXTE;

  /* Init*/
  y_stop = Y_DEBUT_ECRITURE + (HAUTEUR_CARACTERES * (NB_LINES_MAX + 1)); /* on arrete apres 26 lignes (X0 + X1 a X25 ) */
  if (player->zoom == 2) {y_stop = Y_DEBUT_ECRITURE + (HAUTEUR_CARACTERES * (NB_LINES_MAX - 1));} /* on arrete apres 24 lignes (X0 + X1 a X23 car X25 doit etre vide et X24 reserve au fast-text) */
    
    player->N_TLTNUM_bitmap.zone.left  = X_DEBUT_BITMAP;
    player->N_TLTNUM_bitmap.zone.right = X_FIN_BITMAP;

    /* Parcours de tout l'ecran et des blocs en parallele */
    for (y_deb = (bloc_debut->Position.Y), ptr_bloc = bloc_debut ; (y_deb < y_stop) && (ptr_bloc != bloc_fin) ; y_deb += (player->N_TLTNUM_bitmap.hauteur))
    {
        /* Nouvelles coordonnes */
    y_deb_lim = (y_stop < (y_deb + (player->N_TLTNUM_bitmap.hauteur))) ? y_stop : (y_deb + (player->N_TLTNUM_bitmap.hauteur));
        player->N_TLTNUM_bitmap.zone.top = y_deb;
        player->N_TLTNUM_bitmap.zone.bottom = y_deb_lim;
        y_deb_relatif = y_deb;

        /* Nettoyage (MOTIF(0) inutile)*/
        Nettoie_bitmap_de_travail(player);


        /* Parcours des blocs utiles */
        if (player->N_TLTNUM_flash)
        {   
      /* FLASH ON */
            /* Parcours des blocs utiles */
            for ( ; (ptr_bloc != bloc_fin) && (ptr_bloc->Position.Y < y_deb_lim) ; ptr_bloc = ptr_bloc->nextBloc)
            {
        if ((ptr_bloc->TextHeight == TLTXT_DOUBLE_HEIGHT) && ((uint16_t)(ptr_bloc->Position.Y + (2*HAUTEUR_CARACTERES * player->zoom)) > (uint16_t)player->N_TLTNUM_bitmap.zone.bottom))
                {
          /* Ecriture de la premiere ligne (simple hauteur * player->zoom) */
                    zone_premiere_ligne.left  = X_DEBUT_BITMAP; zone_premiere_ligne.top     = player->N_TLTNUM_bitmap.zone.top;
                    zone_premiere_ligne.right = X_FIN_BITMAP;   zone_premiere_ligne.bottom  = player->N_TLTNUM_bitmap.zone.top + (HAUTEUR_CARACTERES * player->zoom);

          Affiche_bitmap_de_travail(player,(uint16_t)zone_premiere_ligne.bottom);

          /*player->N_TLTNUM_bitmap.zone.top = zone_premiere_ligne.top;
          player->N_TLTNUM_bitmap.zone.bottom = zone_premiere_ligne.bottom; */

                    /* Decalage vers le haut d'une ligne (simple hauteur) */
          ligne = player->N_TLTNUM_bitmap.OOSD_byte_per_line * HAUTEUR_CARACTERES;

          (void)memmove(player->N_TLTNUM_bitmap.bitmap, player->N_TLTNUM_bitmap.bitmap + (player->zoom * ligne), (player->zoom == 1) ? (( 3*ligne)) : (( 2*ligne)));
          (void)memset ((player->zoom == 1) ? (player->N_TLTNUM_bitmap.bitmap + (3 * ligne)) : (player->N_TLTNUM_bitmap.bitmap + (2 * ligne)), player->N_TLTNUM_background_fill, (player->zoom == 1) ? ligne : ( 2*ligne));

          /* Decalage pour remonter d'une ligne */
                    player->N_TLTNUM_bitmap.zone.top      += HAUTEUR_CARACTERES * player->zoom ;
                    player->N_TLTNUM_bitmap.zone.bottom += HAUTEUR_CARACTERES * player->zoom ;
                    y_deb_relatif                       += HAUTEUR_CARACTERES * player->zoom ;
                    y_deb_lim                             += HAUTEUR_CARACTERES * player->zoom ;
                    y_deb                                   += HAUTEUR_CARACTERES * player->zoom ;
        }

                /* Mode Conceal/Reveal : Affiche seulement si REVEAL */
                if ((ptr_bloc->IsTextHidden == TLTXT_HIDDEN_TEXT) && (!player->N_TLTNUM_conceal_mode)) {ptr_bloc->IsTextHidden = TLTXT_VISIBLE_TEXT;}

                /* Affiche la string */
                if (ptr_bloc->IsTextHidden == TLTXT_VISIBLE_TEXT)
                {
                    if (player->N_TLTNUM_transparent_mode)
                    {
                        AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - y_deb_relatif),
ptr_bloc->ForegroundColor, TRANSPARENT, ptr_bloc->StringText, ptr_bloc->CharacterSet,
ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);
                    }
                    else
                    {
                        AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - y_deb_relatif),
ptr_bloc->ForegroundColor, ptr_bloc->BackgroundColor, ptr_bloc->StringText,
ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight , ptr_bloc->TextWidth);
                    }
                }
        /* Hidden text */
        else
        {
                    if (player->N_TLTNUM_transparent_mode)
                    {
                        AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - y_deb_relatif),
TRANSPARENT, TRANSPARENT, ptr_bloc->StringText, ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);
                    }
                    else
                    {
            AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - y_deb_relatif),
ptr_bloc->BackgroundColor, ptr_bloc->BackgroundColor, ptr_bloc->StringText, ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);
                    }
        }
            }
        }
        else
        {   
      /* FLASH OFF */

            /* Parcours des blocs utiles */
            for ( ; (ptr_bloc != bloc_fin) && (ptr_bloc->Position.Y < y_deb_lim) ; ptr_bloc = ptr_bloc->nextBloc)
            {

                /* Cas particulier : Caractere double hauteur sur la derniere ligne */
                if ((ptr_bloc->TextHeight == TLTXT_DOUBLE_HEIGHT) && ((uint16_t)(ptr_bloc->Position.Y + ( 2*HAUTEUR_CARACTERES * player->zoom)) > (uint16_t)(player->N_TLTNUM_bitmap.zone.bottom)))
                {

          /*printf(("        UN BLOC DEBORDE DE LA BITMAP -> DECALAGE (FLASH OFF)\n\r"));*/
          /* Ecriture de la premiere ligne (simple hauteur * player->zoom) */
                    zone_premiere_ligne.left  = X_DEBUT_BITMAP; zone_premiere_ligne.top     = player->N_TLTNUM_bitmap.zone.top;
                    zone_premiere_ligne.right = X_FIN_BITMAP;   zone_premiere_ligne.bottom  = player->N_TLTNUM_bitmap.zone.top + (HAUTEUR_CARACTERES * player->zoom);
          Affiche_bitmap_de_travail(player,(uint16_t)zone_premiere_ligne.bottom);

                    /* Decalage vers le haut d'une ligne (simple hauteur) */
          ligne = player->N_TLTNUM_bitmap.OOSD_byte_per_line * HAUTEUR_CARACTERES;
          (void)memmove(player->N_TLTNUM_bitmap.bitmap, player->N_TLTNUM_bitmap.bitmap + (player->zoom * ligne), (player->zoom == 1) ? ((3 * ligne)) : ((2 * ligne)));
          (void)memset ((player->zoom == 1) ? (player->N_TLTNUM_bitmap.bitmap + (3 * ligne)) : (player->N_TLTNUM_bitmap.bitmap + (2 * ligne)), player->N_TLTNUM_background_fill, (player->zoom == 1) ? ligne : (2 * ligne));

                    /* Decalage pour remonter d'une ligne */
                    player->N_TLTNUM_bitmap.zone.top      += HAUTEUR_CARACTERES * player->zoom;
                    player->N_TLTNUM_bitmap.zone.bottom += HAUTEUR_CARACTERES * player->zoom;
                    y_deb_relatif                       += HAUTEUR_CARACTERES * player->zoom;
                    y_deb_lim                             += HAUTEUR_CARACTERES * player->zoom;
                    y_deb                                   += HAUTEUR_CARACTERES * player->zoom;
        }

                /* Mode Conceal/Reveal : Affiche seulement si REVEAL */
                if ((ptr_bloc->IsTextHidden == TLTXT_HIDDEN_TEXT) && (!player->N_TLTNUM_conceal_mode)) {ptr_bloc->IsTextHidden = TLTXT_VISIBLE_TEXT;}

                /* Affiche la string */
                if (ptr_bloc->IsTextHidden == TLTXT_VISIBLE_TEXT)
                {
                    if (ptr_bloc->IsTextBlinking == TLTXT_BLINK_TEXT)
                    {
            if (player->N_TLTNUM_transparent_mode) {AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - y_deb_relatif), TRANSPARENT, TRANSPARENT, ptr_bloc->StringText, ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);}
            else {AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - y_deb_relatif), ptr_bloc->BackgroundColor, ptr_bloc->BackgroundColor, ptr_bloc->StringText, ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);}
                    }
                else if (player->N_TLTNUM_transparent_mode)
                    {
                        AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - y_deb_relatif), ptr_bloc->ForegroundColor, TRANSPARENT, ptr_bloc->StringText, ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);
                    }
                    else
                    {
                        AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - y_deb_relatif), ptr_bloc->ForegroundColor, ptr_bloc->BackgroundColor, ptr_bloc->StringText, ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);
                    }
                }
        /* Hidden text */
        else
        {
            if (ptr_bloc->IsTextBlinking == TLTXT_BLINK_TEXT)
            {
            if (player->N_TLTNUM_transparent_mode) {AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left),(uint16_t) (ptr_bloc->Position.Y - y_deb_relatif), TRANSPARENT, TRANSPARENT, ptr_bloc->StringText, ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);}
            else {AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - y_deb_relatif), ptr_bloc->BackgroundColor, ptr_bloc->BackgroundColor, ptr_bloc->StringText, ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);}
            }
            else if (player->N_TLTNUM_transparent_mode)
            {
                        AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - y_deb_relatif), TRANSPARENT, TRANSPARENT, ptr_bloc->StringText, ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);
            }
            else
            {
                        AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - y_deb_relatif), ptr_bloc->BackgroundColor, ptr_bloc->BackgroundColor, ptr_bloc->StringText, ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);
            }          
        }
    }
        }

        /* Affichage de la bande */
        Affiche_bitmap_de_travail(player,(uint16_t)y_stop);
    }
}


/* ==============================================================================================================
    ROLE    :   Affiche toute une page
    ROLE    :   Display entire page
============================================================================================================== */
void IDP_bloc_update(IDP_Player player,TD_TLTXT_bloc_ressource *Bloc_info, int blink_flag)
{
    TD_TLTXT_bloc_ressource     *b1 = NULL;
  TD_TLTXT_bloc_ressource   *base = NULL;
  TD_TLTXT_bloc_ressource   *fin = NULL;
  TD_TLTXT_bloc_ressource   *base_ft = NULL;
  TD_TLTXT_bloc_ressource   *fin_ft = NULL;
  char                      ft_line = 0;

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("IDP_bloc_update");

  if (player->N_TLTNUM_bitmap.bitmap == NULL)
    {
        CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM Error : IDP_bloc_update() : bitmap NULL\015\012"));
        return;
    }
    if (Bloc_info == NULL)
    {
    if ((player->N_TLTNUM_mode_subtitling == SUBTITLE_TYPE) || (player->N_TLTNUM_mode_subtitling == FLASH_TYPE))
    {
        CAPPRES_MAGZINE_PRINT_I(("      SOUS-TITRE VIDE : Rien a afficher\n\r"));
      if (player->N_TLTNUM_Sous_titre_seul == 1)
        {Nettoie_OSD(player);}
          else if (player->N_TLTNUM_Sous_titre_seul == 2)
      {
        /* On ne nettoie que les ligne en-dessous de X/0 et le bord superieur de l'ecran*/
        player->N_TLTNUM_bitmap.zone_osd.bottom   = (uint32_t)Y_DEBUT_ECRITURE;
        Nettoie_OSD(player);
        player->N_TLTNUM_bitmap.zone_osd.bottom   = (uint32_t)Y_FIN_ZONE_OSD_TELETEXTE;

        player->N_TLTNUM_bitmap.zone_osd.top    = (uint32_t)Y_DEBUT_ECRITURE + ((uint32_t)HAUTEUR_CARACTERES * (uint32_t)player->zoom);
        Nettoie_OSD(player);
        player->N_TLTNUM_bitmap.zone_osd.top    = (uint32_t)Y_DEBUT_ZONE_OSD_TELETEXTE;

      }else{/*Pour MISRA*/}
      }
    else {CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM Error : IDP_bloc_update() : liste de bloc NULL\015\012"));}
        return;
    }

  if ((player->N_TLTNUM_mode_subtitling == SUBTITLE_TYPE) || (player->N_TLTNUM_mode_subtitling == FLASH_TYPE))
    {
    /* Le mode Full-Page double-hauteur est different du mode sous-titrage normal */
    if ((player->N_TLTNUM_Sous_titre_seul == 2) && (player->N_TLTNUM_zoom_mode != ZOOM_SIMPLE_HEIGHT))
    {
      /* Le double hauteur est actif en mode sous-titre */
      player->zoom = (uint16_t)2;
      /* Les types de double hauteur */
      if (player->N_TLTNUM_zoom_mode == ZOOM_DOUBLE_HEIGHT_TOP)
      {
        /* Bornes */
        fin = Bloc_info;
        base = Bloc_info;
        for (b1 = Bloc_info ; b1 != NULL ; b1 = b1->nextBloc)
              {
          /* Arret */
          if (b1->Position.Y >= (((uint16_t)12 * (uint16_t)HAUTEUR_CARACTERES) + (uint16_t)Y_DEBUT_ECRITURE))
          {
            fin = b1;
            break;
          }
                /* Ligne 1 enlevee */
                if (b1->Position.Y <= ((uint16_t)Y_DEBUT_ECRITURE + ((uint16_t)2 * (uint16_t)HAUTEUR_CARACTERES))) {base = b1->nextBloc;}
                /* Ajustement position des blocs */
          b1->Position.Y = (( b1->Position.Y - (uint16_t)Y_DEBUT_ECRITURE) * (uint16_t)2 )+ (uint16_t)Y_DEBUT_ECRITURE;
              }
        /* On ne nettoie que les ligne en-dessous de X/0 */
        player->N_TLTNUM_bitmap.zone_osd.top    = (uint32_t)Y_DEBUT_ECRITURE + ((uint32_t)HAUTEUR_CARACTERES * (uint32_t)player->zoom);
        Nettoie_OSD(player);
        player->N_TLTNUM_bitmap.zone_osd.top    = (uint32_t)Y_DEBUT_ZONE_OSD_TELETEXTE;
      }
      else if (player->N_TLTNUM_zoom_mode == ZOOM_DOUBLE_HEIGHT_BOTTOM)
      {
        /* Bornes */
              fin = NULL;
              base = NULL;
        for (b1 = Bloc_info ; b1 != NULL ; b1 = b1->nextBloc)
              {
          /* Ligne 12 */
          if (b1->Position.Y >= ((uint16_t)Y_DEBUT_ECRITURE + ((uint16_t)12 * (uint16_t)HAUTEUR_CARACTERES)))
          {
            base = b1;
            break;
          }
              }
              /* On décale vers le haut et on double la position tous les blocs jusqu'a la fin*/
        for( b1 = base; b1 != NULL ; b1 = b1->nextBloc)
        {
          /* Ajustement position des blocs  */
          b1->Position.Y = (( (((uint16_t)b1->Position.Y - (uint16_t)Y_DEBUT_ECRITURE) / (uint16_t)HAUTEUR_CARACTERES) - (uint16_t)12) * (uint16_t)HAUTEUR_CARACTERES * (uint16_t)2) + (uint16_t)Y_DEBUT_ECRITURE;
        }
        /* Ici, l'OSD peut etre totalement nettoye */
        Nettoie_OSD(player);
      }else{/*Pour MISRA*/}      
    }
    else
    {
      /* Bornes pour le mode sous-titre */
      base =  Bloc_info;
      fin =   NULL;
      /* En Zoom normal */
      player->zoom = (uint16_t)1;
      /* Equivalent a mode transparent & pas de player->zoom SAUF pas de 1iere et derniere ligne */
          for (b1 = Bloc_info ; b1 != NULL ; b1 = b1->nextBloc)
          {
              /* Ligne 25( Debut de l'avant derniere ligne affichable ) = Arret */
              if (b1->Position.Y == ((uint16_t)Y_DEBUT_ECRITURE + ((uint16_t)25 * (uint16_t)HAUTEUR_CARACTERES))) {fin = b1;    break;}

              /* Ligne 1 */
              if (b1->Position.Y <= ((uint16_t)Y_DEBUT_ECRITURE + ((uint16_t)1 * (uint16_t)HAUTEUR_CARACTERES))) {base = b1->nextBloc;}
          }
      /* Page effacee sauf si elle clignote (utile ?) */
      if (!player->N_TLTNUM_curr_page_blinking)
      {
        if (player->N_TLTNUM_Sous_titre_seul == 1)
          {Nettoie_OSD(player);}
            else if (player->N_TLTNUM_Sous_titre_seul == 2)
        {
          /* On ne nettoie que les lignes en-dessous de X/0 */
          player->N_TLTNUM_bitmap.zone_osd.top    = (uint32_t)Y_DEBUT_ECRITURE + ((uint32_t)HAUTEUR_CARACTERES * (uint32_t)player->zoom);
          Nettoie_OSD(player);
          player->N_TLTNUM_bitmap.zone_osd.top    = (uint32_t)Y_DEBUT_ZONE_OSD_TELETEXTE;
        }else{/*Pour MISRA*/}
      }
    }
  }
    else
    {
        if (player->N_TLTNUM_zoom_mode == ZOOM_SIMPLE_HEIGHT)
        {
      player->zoom = (uint16_t)1;
            /* On affiche tout (MODE TELETEXTE) */
            base = Bloc_info;
            fin = NULL;
#if 0
      /* Don't draw the first line of the page if the in halt mode. Seems not to be usefull anymore. */
          if (player->N_TLTNUM_halt_mode)
      {
        for (b1 = Bloc_info ; b1 != NULL ; b1 = b1->nextBloc)
            {
                /* Ligne 1 */
                if (b1->Position.Y <= ((uint16_t)Y_DEBUT_ECRITURE + ((uint16_t)1 * (uint16_t)HAUTEUR_CARACTERES))) {base = b1->nextBloc;}
            }
      }
#endif
        }
        else if (player->N_TLTNUM_zoom_mode == ZOOM_DOUBLE_HEIGHT_TOP)
        {
      player->zoom = (uint16_t)2;
            /* Parcours du tableau de textes sur les 13 premieres lignes (MODE TELETEXTE) */
      fin = Bloc_info;
      base = Bloc_info;
            
      for (b1 = Bloc_info ; b1 != NULL ; b1 = b1->nextBloc)
            {
        /* Arret */
        if (b1->Position.Y >= (((uint16_t)12 * (uint16_t)HAUTEUR_CARACTERES) + (uint16_t)Y_DEBUT_ECRITURE))
        {
          fin = b1;
          break;
        }
              /* Ajustement position des blocs */
        b1->Position.Y = (( (uint16_t)b1->Position.Y - (uint16_t)Y_DEBUT_ECRITURE) * (uint16_t)2) + (uint16_t)Y_DEBUT_ECRITURE;
            }
      /* Suite : Ligne 25 = Fast Text */
      fin_ft  = NULL;
      base_ft = NULL;
          for ( b1 = fin ; (b1 != NULL) && (b1->Position.Y <= ((uint16_t)Y_DEBUT_ECRITURE + ((uint16_t)24 * (uint16_t)HAUTEUR_CARACTERES))); b1 = b1->nextBloc)
          {
              /* Ligne 25 (debut) */
              if (b1->Position.Y == ((uint16_t)Y_DEBUT_ECRITURE + ((uint16_t)24 * (uint16_t)HAUTEUR_CARACTERES)))
        {
          /* Il y a une line 25 de fast-text (flag) */
          ft_line = 1;
          /* positionnement du bloc */
          base_ft = b1;
          break;
        }
          }
        }
        else if (player->N_TLTNUM_zoom_mode == ZOOM_DOUBLE_HEIGHT_BOTTOM)
        {
      player->zoom = (uint16_t)2;
      /* Parcours du tableau de textes sur les 13 dernieres lignes (MODE TELETEXTE) */
            fin = NULL;
            base = NULL;
      for (b1 = Bloc_info ; b1 != NULL ; b1 = b1->nextBloc)
            {
        /* Ligne 12 */
        if (b1->Position.Y >= ((uint16_t)Y_DEBUT_ECRITURE + ((uint16_t)12 * (uint16_t)HAUTEUR_CARACTERES)))
        {
          base = b1;
          break;
        }
            }
            /* On décale vers le haut et on double la position */
      for( b1 = base; b1 != NULL ; b1 = b1->nextBloc)
      {
        /* Ajustement position des blocs  */
        b1->Position.Y = (((( b1->Position.Y - (uint16_t)Y_DEBUT_ECRITURE) / (uint16_t)HAUTEUR_CARACTERES) - (uint16_t)12) * (uint16_t)HAUTEUR_CARACTERES * (uint16_t)2) + (uint16_t)Y_DEBUT_ECRITURE;
        /* Fin des blocs */
        fin = b1;
              /* Arret */
        if (b1->Position.Y >= (((uint16_t)24 * (uint16_t)HAUTEUR_CARACTERES) + (uint16_t)Y_DEBUT_ECRITURE)) {break;}
      }
      /* Suite : Ligne 25 = Fast Text */
      fin_ft  = NULL;
      base_ft = NULL;
          for ( b1 = fin; (b1 != NULL) && (b1->Position.Y <= ((uint16_t)Y_DEBUT_ECRITURE + ((uint16_t)24 * (uint16_t)HAUTEUR_CARACTERES))); b1 = b1->nextBloc)
          {
              /* Ligne 25 (debut) */
              if (b1->Position.Y == ((uint16_t)Y_DEBUT_ECRITURE + ((uint16_t)24 * (uint16_t)HAUTEUR_CARACTERES)))
        {
          /* Il y a une line 25 de fast-text (flag) */
          ft_line = 1;
          /* positionnement du bloc */
          base_ft = b1;
          break;
        }
          }
    }else{/*Pour MISRA*/}
    }

    /* Affichage de la partie utile */
  if (blink_flag)
  {
    AfficheListeBlocsForFlashMode(player,base, fin);
  }
  else
  {
    AfficheListeBlocs(player,base, fin);
  }
  if (player->capDisplay->bitmapDrawEnd)(void)player->capDisplay->bitmapDrawEnd((void* )player->capDisplay->displayContext,(void* )player->bitmap);
  
  /* Affichage de la derniere ligne (en mode full_teletexte) */
  if (ft_line)
  {
    /* On ecrit une ligne en simple hauteur (temporairement) */
    player->zoom = (uint16_t)1;
    if (blink_flag)
    {
      AfficheListeBlocsForFlashMode(player,base_ft, fin_ft);
    }
    else
    {
      AfficheListeBlocs(player,base_ft, fin_ft);
    }
    player->zoom = (uint16_t)2;
    ft_line = 0;
    if (player->capDisplay->bitmapDrawEnd)(void)player->capDisplay->bitmapDrawEnd((void* )player->capDisplay->displayContext,(void* )player->bitmap);
  }
}


/* ==============================================================================================================
    ROLE    :   Affiche tout le header
    ROLE    :   Display header
============================================================================================================== */
void IDP_bloc_update_header(IDP_Player player,TD_TLTXT_bloc_ressource *Bloc_info)
{
    TD_TLTXT_bloc_ressource     *ptr_bloc;

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("IDP_bloc_update_header");

    /* Tests et verifications */
    if (player->N_TLTNUM_bitmap.bitmap == NULL)
    {
        CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM Error : IDP_bloc_update_header() : bitmap NULL\015\012"));
        return;
    }
    if (Bloc_info == NULL) 
    {
      return;
    }

    /* Utile ? */
    if (player->N_TLTNUM_zoom_mode != ZOOM_DOUBLE_HEIGHT_BOTTOM)
    {
        /* Init */
        player->N_TLTNUM_bitmap.zone.left     = (uint32_t)X_DEBUT_BITMAP;
        player->N_TLTNUM_bitmap.zone.top      = (uint32_t)Y_DEBUT_ECRITURE;
        player->N_TLTNUM_bitmap.zone.right  = (uint32_t)X_FIN_BITMAP;
        player->N_TLTNUM_bitmap.zone.bottom = (uint32_t)Y_DEBUT_ECRITURE + ((uint32_t)HAUTEUR_CARACTERES * (uint32_t)player->zoom);

        Nettoie_bitmap_de_travail(player);

        for (ptr_bloc = Bloc_info ; (ptr_bloc != NULL) ; ptr_bloc = ptr_bloc->nextBloc)
        {
            /* Mode Conceal/Reveal : Affiche seulement si REVEAL */
            if ((ptr_bloc->IsTextHidden == TLTXT_HIDDEN_TEXT) && (!player->N_TLTNUM_conceal_mode)) 
            {
                ptr_bloc->IsTextHidden = TLTXT_VISIBLE_TEXT;
            }

            /* Affiche la string */
            if (player->N_TLTNUM_transparent_mode)
            {
                if (ptr_bloc->IsTextHidden == TLTXT_VISIBLE_TEXT) 
                {
                    AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - Y_DEBUT_ECRITURE), (TD_TLTXT_Color)ptr_bloc->ForegroundColor, (TD_TLTXT_Color)TRANSPARENT,ptr_bloc->StringText, ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);
                }
      }
            else
            {
                if (ptr_bloc->IsTextHidden == TLTXT_VISIBLE_TEXT) 
                {
                    AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - Y_DEBUT_ECRITURE), (TD_TLTXT_Color)ptr_bloc->ForegroundColor, (TD_TLTXT_Color)ptr_bloc->BackgroundColor,   ptr_bloc->StringText, ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);
                }
            }
        }
        /* Affichage de la bande */
        Affiche_bitmap_de_travail(player,(uint16_t)player->N_TLTNUM_bitmap.zone.bottom);
        if (player->capDisplay->bitmapDrawEnd)(void)player->capDisplay->bitmapDrawEnd((void* )player->capDisplay->displayContext,(void* )player->bitmap);
        player->N_TLTNUM_bitmap.zone.bottom = player->N_TLTNUM_bitmap.zone.top + (uint16_t)(player->N_TLTNUM_bitmap.hauteur);
    }
}


/* ==============================================================================================================
    ROLE          : Writing mono-style blocs in all the page using memory space
                          in the OSD (4 bits / pixels) for flash mode

============================================================================================================== */
void AfficheListeBlocsForFlashMode(IDP_Player player,TD_TLTXT_bloc_ressource *bloc_debut, TD_TLTXT_bloc_ressource *bloc_fin)
{
    uint16_t                          y_deb, y_deb_relatif, y_deb_lim, y_stop;
    uint32_t                          ligne;
    Rect                            zone_premiere_ligne;
    TD_TLTXT_bloc_ressource   *ptr_bloc;
    uint8_t                     bDisplayBlock = 0;
  /* Au cas ou */
    if (bloc_debut == NULL) return;

  /* On efface toujours le bord haut de l'OSD */
  player->N_TLTNUM_bitmap.zone_osd.bottom   = Y_DEBUT_ECRITURE;
  player->N_TLTNUM_bitmap.zone_osd.bottom   = Y_FIN_ZONE_OSD_TELETEXTE;

  /* Init*/
  y_stop = Y_DEBUT_ECRITURE + (HAUTEUR_CARACTERES * (NB_LINES_MAX + 1)); /* on arrete apres 26 lignes (X0 + X1 a X25 ) */
  if (player->zoom == 2) y_stop = Y_DEBUT_ECRITURE + (HAUTEUR_CARACTERES * (NB_LINES_MAX - 1)); /* on arrete apres 24 lignes (X0 + X1 a X23 car X25 doit etre vide et X24 reserve au fast-text) */
    
    player->N_TLTNUM_bitmap.zone.left  = X_DEBUT_BITMAP;
    player->N_TLTNUM_bitmap.zone.right = X_FIN_BITMAP;

    /* Parcours de tout l'ecran et des blocs en parallele */

   /* while (TLTXT_BLINK_TEXT != bloc_debut->IsTextBlinking )
    {
        bloc_debut = bloc_debut->nextBloc;
    }
  */
    
    for (y_deb = (uint16_t)(bloc_debut->Position.Y), ptr_bloc = bloc_debut ; (y_deb < y_stop) && (ptr_bloc != bloc_fin) ; y_deb += (uint16_t)(player->N_TLTNUM_bitmap.hauteur))
    {
        bDisplayBlock = 0;
        /* Nouvelles coordonnes */
        y_deb_lim = (y_stop < (y_deb + (uint16_t)(player->N_TLTNUM_bitmap.hauteur))) ? y_stop : (y_deb + (uint16_t)(player->N_TLTNUM_bitmap.hauteur));
        player->N_TLTNUM_bitmap.zone.top = y_deb;
        player->N_TLTNUM_bitmap.zone.bottom = y_deb_lim;
        y_deb_relatif = y_deb;

        /* Nettoyage (MOTIF(0) inutile)*/
        Nettoie_bitmap_de_travail(player);


        /* Parcours des blocs utiles */
        if (player->N_TLTNUM_flash)
        {   
        /* FLASH ON */
            /* Parcours des blocs utiles */
            for ( ; (ptr_bloc != bloc_fin) && (ptr_bloc->Position.Y < y_deb_lim) ; ptr_bloc = ptr_bloc->nextBloc)
            {
                if (TLTXT_BLINK_TEXT == ptr_bloc->IsTextBlinking )
                {
                    bDisplayBlock = 1;
                }
                if ((ptr_bloc->TextHeight == TLTXT_DOUBLE_HEIGHT) && ((ptr_bloc->Position.Y + (uint32_t)(2*HAUTEUR_CARACTERES * player->zoom)) > player->N_TLTNUM_bitmap.zone.bottom))
                {
          /* Ecriture de la premiere ligne (simple hauteur * player->zoom) */
                    zone_premiere_ligne.left  = X_DEBUT_BITMAP; zone_premiere_ligne.top     = player->N_TLTNUM_bitmap.zone.top;
                    zone_premiere_ligne.right = X_FIN_BITMAP;   zone_premiere_ligne.bottom  = player->N_TLTNUM_bitmap.zone.top + (HAUTEUR_CARACTERES * player->zoom);

          Affiche_bitmap_de_travail(player,(uint16_t)zone_premiere_ligne.bottom);

          /*player->N_TLTNUM_bitmap.zone.top = zone_premiere_ligne.top;
          player->N_TLTNUM_bitmap.zone.bottom = zone_premiere_ligne.bottom; */
                    /* Decalage vers le haut d'une ligne (simple hauteur) */
          ligne = player->N_TLTNUM_bitmap.OOSD_byte_per_line * HAUTEUR_CARACTERES;

          memmove(player->N_TLTNUM_bitmap.bitmap, player->N_TLTNUM_bitmap.bitmap + (player->zoom * ligne), (player->zoom == 1) ? ((size_t)( 3*ligne)) : ((size_t)( 2*ligne)));
          memset ((player->zoom == 1) ? (player->N_TLTNUM_bitmap.bitmap + (3 * ligne)) : (player->N_TLTNUM_bitmap.bitmap + (2 * ligne)), (int)player->N_TLTNUM_background_fill, (player->zoom == 1) ? (size_t)ligne : (size_t)(2 * ligne));

          /* Decalage pour remonter d'une ligne */
                    player->N_TLTNUM_bitmap.zone.top      += HAUTEUR_CARACTERES * player->zoom ;
                    player->N_TLTNUM_bitmap.zone.bottom += HAUTEUR_CARACTERES * player->zoom ;
                    y_deb_relatif                       += HAUTEUR_CARACTERES * player->zoom ;
                    y_deb_lim                             += HAUTEUR_CARACTERES * player->zoom ;
                    y_deb                                   += HAUTEUR_CARACTERES * player->zoom ;
        }

                /* Mode Conceal/Reveal : Affiche seulement si REVEAL */
                if ((ptr_bloc->IsTextHidden == TLTXT_HIDDEN_TEXT) && (!player->N_TLTNUM_conceal_mode)) ptr_bloc->IsTextHidden = TLTXT_VISIBLE_TEXT;

                /* Affiche la string */
                if (ptr_bloc->IsTextHidden == TLTXT_VISIBLE_TEXT)
                {
                    if (player->N_TLTNUM_transparent_mode)
                    {
                        AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - y_deb_relatif),ptr_bloc->ForegroundColor, TRANSPARENT, ptr_bloc->StringText, ptr_bloc->CharacterSet,ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);
                    }
                    else
                    {
                        AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - y_deb_relatif),ptr_bloc->ForegroundColor, ptr_bloc->BackgroundColor, ptr_bloc->StringText,ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight , ptr_bloc->TextWidth);
                    }
                }
        /* Hidden text */
        else
        {
                    if (player->N_TLTNUM_transparent_mode)
                    {
                        AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - y_deb_relatif),TRANSPARENT, TRANSPARENT, ptr_bloc->StringText, ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);
                    }
                    else
                    {
                        AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - y_deb_relatif),ptr_bloc->BackgroundColor, ptr_bloc->BackgroundColor, ptr_bloc->StringText, ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);
                    }
        }
            }
        }
        else
        {   
      /* FLASH OFF */

            /* Parcours des blocs utiles */
            for ( ; (ptr_bloc != bloc_fin) && (ptr_bloc->Position.Y < y_deb_lim) ; ptr_bloc = ptr_bloc->nextBloc)
            {
                if (TLTXT_BLINK_TEXT == ptr_bloc->IsTextBlinking ) 
                {
                    bDisplayBlock = 1;
                }

                /* Cas particulier : Caractere double hauteur sur la derniere ligne */
                if ((ptr_bloc->TextHeight == TLTXT_DOUBLE_HEIGHT) && (ptr_bloc->Position.Y + (uint32_t)(2 * HAUTEUR_CARACTERES * player->zoom) > player->N_TLTNUM_bitmap.zone.bottom))
                {

          /*printf(("        UN BLOC DEBORDE DE LA BITMAP -> DECALAGE (FLASH OFF)\n\r"));*/
          /* Ecriture de la premiere ligne (simple hauteur * player->zoom) */
                    zone_premiere_ligne.left  = X_DEBUT_BITMAP; zone_premiere_ligne.top     = player->N_TLTNUM_bitmap.zone.top;
                    zone_premiere_ligne.right = X_FIN_BITMAP;   zone_premiere_ligne.bottom  = player->N_TLTNUM_bitmap.zone.top + (HAUTEUR_CARACTERES * player->zoom);
          Affiche_bitmap_de_travail(player,(uint16_t)zone_premiere_ligne.bottom);

                    /* Decalage vers le haut d'une ligne (simple hauteur) */
          ligne = player->N_TLTNUM_bitmap.OOSD_byte_per_line * HAUTEUR_CARACTERES;
          memmove(player->N_TLTNUM_bitmap.bitmap, player->N_TLTNUM_bitmap.bitmap + (player->zoom * ligne), (player->zoom == 1) ? ((size_t)(3 * ligne)) : ((size_t)(2 * ligne)));
          memset ((player->zoom == 1) ? (player->N_TLTNUM_bitmap.bitmap + (3 * ligne)) : (player->N_TLTNUM_bitmap.bitmap + (2 * ligne)), (int)player->N_TLTNUM_background_fill, (player->zoom == 1) ? (size_t)ligne : (size_t)(2 * ligne));

                    /* Decalage pour remonter d'une ligne */
                    player->N_TLTNUM_bitmap.zone.top      += HAUTEUR_CARACTERES * player->zoom;
                    player->N_TLTNUM_bitmap.zone.bottom += HAUTEUR_CARACTERES * player->zoom;
                    y_deb_relatif                       += HAUTEUR_CARACTERES * player->zoom;
                    y_deb_lim                             += HAUTEUR_CARACTERES * player->zoom;
                    y_deb                                   += HAUTEUR_CARACTERES * player->zoom;
        }

                /* Mode Conceal/Reveal : Affiche seulement si REVEAL */
                if ((ptr_bloc->IsTextHidden == TLTXT_HIDDEN_TEXT) && (!player->N_TLTNUM_conceal_mode)) ptr_bloc->IsTextHidden = TLTXT_VISIBLE_TEXT;

                /* Affiche la string */
                if (ptr_bloc->IsTextHidden == TLTXT_VISIBLE_TEXT)
                {
                    if (ptr_bloc->IsTextBlinking == TLTXT_BLINK_TEXT)
                    {
                        if (player->N_TLTNUM_transparent_mode) 
                        {
                            AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - y_deb_relatif), TRANSPARENT, TRANSPARENT, ptr_bloc->StringText, ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);
                        }
                        else 
                        {
                            AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - y_deb_relatif), ptr_bloc->BackgroundColor, ptr_bloc->BackgroundColor, ptr_bloc->StringText, ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);
                        }
                    }
                else if (player->N_TLTNUM_transparent_mode)
                    {
                        AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - y_deb_relatif), ptr_bloc->ForegroundColor, TRANSPARENT, ptr_bloc->StringText, ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);
                    }
                    else
                    {
                        AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - y_deb_relatif), ptr_bloc->ForegroundColor, ptr_bloc->BackgroundColor, ptr_bloc->StringText, ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);
                    }
                }
        /* Hidden text */
        else
        {
            if (ptr_bloc->IsTextBlinking == TLTXT_BLINK_TEXT)
            {
                if (player->N_TLTNUM_transparent_mode) 
                {
                    AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - y_deb_relatif), TRANSPARENT, TRANSPARENT, ptr_bloc->StringText, ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);
                }
                else 
                {
                    AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - y_deb_relatif), ptr_bloc->BackgroundColor, ptr_bloc->BackgroundColor, ptr_bloc->StringText, ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);
                }
            }
            else if (player->N_TLTNUM_transparent_mode)
            {
                AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - y_deb_relatif), TRANSPARENT, TRANSPARENT, ptr_bloc->StringText, ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);
            }
            else
            {
                AfficheString(player,(uint16_t)(ptr_bloc->Position.X - player->N_TLTNUM_bitmap.zone.left), (uint16_t)(ptr_bloc->Position.Y - y_deb_relatif), ptr_bloc->BackgroundColor, ptr_bloc->BackgroundColor, ptr_bloc->StringText, ptr_bloc->CharacterSet, ptr_bloc->MosaicsType, ptr_bloc->TextHeight, ptr_bloc->TextWidth);
            }          
        }
    }
        }

        /* Affichage de la bande */
        if (bDisplayBlock)
        {
            Affiche_bitmap_de_travail(player,(uint16_t)y_stop);
        }
    }
}






