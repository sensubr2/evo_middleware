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
#include "ttx_idp_decode.h"
#include <string.h>
#include <stdarg.h>



static  unsigned char                 ligne_vide[NB_COLUMN_MAX] = {(unsigned char)0x00,
                                       (unsigned char)0x00,
                                       (unsigned char)0x00,
                                           (unsigned char)0x00,
                                           (unsigned char)0x00,
                                           (unsigned char)0x00,
                                           (unsigned char)0x00,
                                           (unsigned char)0x00, 
                                                                           (unsigned char)0x00,
                                                                           (unsigned char)0x00,
                                           (unsigned char)0x00,
                                           (unsigned char)0x00,
                                           (unsigned char)0x00,
                                               (unsigned char)0x00,
                                               (unsigned char)0x00,
                                               (unsigned char)0x00,
                                               (unsigned char)0x00,
                                               (unsigned char)0x00,
                                               (unsigned char)0x00,
                                               (unsigned char)0x00,
                                               (unsigned char)0x00,
                                                       (unsigned char)0x00,
                                                   (unsigned char)0x00,
                                                   (unsigned char)0x00,
                                                   (unsigned char)0x00,
                                                   (unsigned char)0x00,
                                                   (unsigned char)0x00,
                                                   (unsigned char)0x00,
                                                   (unsigned char)0x00,
                                                       (unsigned char)0x00,
                                                       (unsigned char)0x00,
                                                       (unsigned char)0x00,
                                                       (unsigned char)0x00,
                                                       (unsigned char)0x00,
                                                       (unsigned char)0x00,
                                                       (unsigned char)0x00,
                                                       (unsigned char)0x00,
                                                           (unsigned char)0x00,
                                                           (unsigned char)0x00,
                                                           (unsigned char)0x00};

#define HAMMING

/*------------------------------------------------------------------------------------------
//
//  Constantes et valeurs de config
//  Configuration values
//
//----------------------------------------------------------------------------------------*/

unsigned char   bMask[] = { (unsigned char)0, (unsigned char)0x01, (unsigned char)0x02, (unsigned char)0x04, (unsigned char)0x08, (unsigned char)0x10, (unsigned char)0x20, (unsigned char)0x40, (unsigned char)0x80 };


/*------------------------------------------------------------------------------------------
//
//  Extraction de certains bits d'un octet code Hamming
//  Extraction of some bits from Hamming coded bytes
//
//  -- Entries :
//      v : value to extract from
//      b... : bit list to extract, power of to ordered. 0 if no bit for that rank.
//      -1 : to close the list
//
//----------------------------------------------------------------------------------------*/

#if 0
static unsigned char fromHam84(unsigned char v, ...)
{
#ifdef HAMMING
    va_list pa;             /* Pointer to current variable argument */
    long    bx;
    unsigned char   d, p;
    
    /* Point to first variable argument */
    va_start(pa, v);
    d = (unsigned char)0; p = (unsigned char)0;
    
    /* For each argument (bit index) */
    while ((bx = va_arg(pa, long)) >= 0) {
    
        /* Power of to order */
        ++p;
        
        /* Add value if needed */
        if (v & bMask[bx]) {d |= bMask[p];}
    }
    
    /* End of variable list method */
    va_end(pa);
    
    return(d);
#else
    return(v);
#endif
}
#endif

/*------------------------------------------------------------------------------------------
//                                                                  
//  memLastBloc
//  
//  Memorisation du precedent bloc cree
//  To put the previous created block in memory 
//
//----------------------------------------------------------------------------------------*/

static void memLastBloc(IDP_Player player)
{
  static    TD_TLTXT_bloc_ressource     *pt, *ptPrev;
    short                       l;

  static long t=0;

    /* Arret du stockage des caracteres */
    *player->txtPt = (unsigned char)0;
    
    /* Ne pas enregistrer les blocs de taille nulle ou 1 espace */
    l = strlen((char*)player->ttxString);
    if (l == 0) {return;}
/*  if ((l == 1) && (*player->ttxString == ' ') && (player->N_TLTNUM_mode_subtitling == SUBTITLE_TYPE)) return;*/

    /* Mode sous-titre, hors BOX */
    if ((player->ModeBox == BOX_ENDED) && (player->mode_header == 0)) {return;}

    /* Allocation de la memoire necessaire */
  t++;
  if ((player->ttxCurrBloc.Position.X == (uint16_t)119) && (player->ttxCurrBloc.Position.Y == (uint16_t)50)) {t = 0;}
    if ((pt = N_TLTNUM_AllocBloc(player,player->decode_bloc_num)) == NULL)
    {
        return;
    }
    if ((player->ttxCurrBloc.StringText = N_TLTNUM_AllocString(player,player->decode_bloc_num, (short)(strlen((char *)player->ttxString)+1))) == NULL)
    {
        return;
    }

    /* memorise pointeur sur dernier bloc d'une ligne */
    if (player->newline == (unsigned char)1)
  {
        player->ttxLigneFirstBloc = pt;
        player->newline = (unsigned char)0;
    }

    /* memorise pointeur sur premier bloc d'une ligne */
  if (player->PtrDebLine == NULL)  {player->PtrDebLine = pt;}

    /* Copie de la zone de travail */
    strcpy(player->ttxCurrBloc.StringText, (char *)player->ttxString);
    memcpy(pt, &player->ttxCurrBloc, sizeof(TD_TLTXT_bloc_ressource));
  
    /* Construction de la chaine des blocs */
    if (player->ttxPageBlocs == NULL)
  {
        player->ttxPageBlocs = pt;
    } 
  else 
  {
        ptPrev->nextBloc = pt;
    }
    
    /* nouvelle fin de chaine */
    ptPrev = pt;
}

/*------------------------------------------------------------------------------------------
//                                                                  
//  setPageDefValues
//  
//  Set default values for the page
//  Definition des valeurs par defaut d'une page
//
//----------------------------------------------------------------------------------------*/

static void setPageDefValues(IDP_Player player)
{
    
  /* OUI == Valeurs par defaut de la page */
    player->ttxCurrBloc.Position.X          = (uint16_t)X_DEBUT_ECRITURE + ((uint16_t)player->Def_X * (uint16_t)LARGEUR_CARACTERES);
    player->ttxCurrBloc.Position.Y          = (uint16_t)Y_DEBUT_ECRITURE;
    player->ttxCurrBloc.CharacterSet        = TLTXT_CHARACTER_SET_G0;
    player->ttxCurrBloc.MosaicsType         = TLTXT_CONTIGUOUS_GRAPHICS;
    player->ttxCurrBloc.BackgroundColor = (TD_TLTXT_Color)TTXOFFSETCLUT + (TD_TLTXT_Color)0x00;
    player->ttxCurrBloc.ForegroundColor = (TD_TLTXT_Color)TTXOFFSETCLUT + (TD_TLTXT_Color)0x07;
    player->ttxCurrBloc.TextHeight          = TLTXT_NORMAL_HEIGHT;
    player->ttxCurrBloc.TextWidth             = TLTXT_NORMAL_WIDTH;
    player->ttxCurrBloc.IsTextHidden        = TLTXT_VISIBLE_TEXT;
    player->ttxCurrBloc.IsTextBlinking  = TLTXT_STABLE_TEXT;
    
    player->txtPt  = player->ttxString;
    *player->txtPt = (unsigned char)0;

    player->doubleHeightMode = (unsigned char)0;
}

/*------------------------------------------------------------------------------------------
//                                                                  
//  setRowDefValues
//  
//  Definition des valeurs par defaut d'une ligne
//  Set the default values for the page row
//
//----------------------------------------------------------------------------------------*/

static void setRowDefValues(IDP_Player player)
{
    /* OUI == Valeurs par defaut de la page */
    player->ttxCurrBloc.Position.X          = (uint16_t)X_DEBUT_ECRITURE + ((uint16_t)player->Def_X * (uint16_t)LARGEUR_CARACTERES);
    player->ttxCurrBloc.Position.Y          = (uint16_t)Y_DEBUT_ECRITURE + (((uint16_t)((player->mode_header) ? 0 : (player->packNum + 1)) * (uint16_t)HAUTEUR_CARACTERES));
    player->ttxCurrBloc.CharacterSet        = TLTXT_CHARACTER_SET_G0;
    player->ttxCurrBloc.MosaicsType         = TLTXT_CONTIGUOUS_GRAPHICS;
    player->ttxCurrBloc.BackgroundColor = (TD_TLTXT_Color)TTXOFFSETCLUT + (TD_TLTXT_Color)0x00;
    player->ttxCurrBloc.ForegroundColor = (TD_TLTXT_Color)TTXOFFSETCLUT + (TD_TLTXT_Color)0x07;
    player->ttxCurrBloc.TextHeight          = TLTXT_NORMAL_HEIGHT;
    player->ttxCurrBloc.TextWidth             = TLTXT_NORMAL_WIDTH;
    player->ttxCurrBloc.IsTextBlinking  = TLTXT_STABLE_TEXT;

  player->ttxCurrBloc.IsTextHidden    = TLTXT_VISIBLE_TEXT;

    player->txtPt = player->ttxString;
    *player->txtPt = (unsigned char)0;
}

/*------------------------------------------------------------------------------------------
//                                                                  
//  Ajoute un bloc vide
//  Adding empty block
//
//----------------------------------------------------------------------------------------*/

#if 0
static void SetEmptyBloc(IDP_Player player)
{
    player->ModeBox = (player->N_TLTNUM_mode_subtitling == SUBTITLE_TYPE) ? BOX_ENDED : BOX_UNUSED;
    player->newline = (unsigned char)1;

    /* bloc vide */
    player->ttxCurrBloc.Position.X          = (uint16_t)X_DEBUT_ECRITURE;
    player->ttxCurrBloc.Position.Y          = (uint16_t)Y_DEBUT_ECRITURE + ((uint16_t)(player->packNum + 1) * (uint16_t)HAUTEUR_CARACTERES);
    player->ttxCurrBloc.CharacterSet        = TLTXT_CHARACTER_SET_G0;
    player->ttxCurrBloc.MosaicsType         = TLTXT_CONTIGUOUS_GRAPHICS;
    player->ttxCurrBloc.BackgroundColor = (TD_TLTXT_Color)TTXOFFSETCLUT + (TD_TLTXT_Color)0x00;
    player->ttxCurrBloc.ForegroundColor = (TD_TLTXT_Color)TTXOFFSETCLUT + (TD_TLTXT_Color)0x07;
    player->ttxCurrBloc.TextHeight          = TLTXT_NORMAL_HEIGHT;
    player->ttxCurrBloc.TextWidth             = TLTXT_NORMAL_WIDTH;
    player->ttxCurrBloc.IsTextBlinking  = TLTXT_STABLE_TEXT;

    player->txtPt = player->ttxString;
    *player->txtPt++ = (unsigned char)' ';
    *player->txtPt++ = (unsigned char)' ';

    /* MEMORISATION */
    memLastBloc(player);

}
#endif
/*------------------------------------------------------------------------------------------
//                                                                  
//  setNewBloc
//  
//  Memorisation du precedent bloc cree et init d'un nouveau
//  Setting memory for previous bloc and initialisation of new block
//
//----------------------------------------------------------------------------------------*/

static void setNewBloc(IDP_Player player)
{
    /* MEMORISATION */
    memLastBloc(player);
        
    /* Preparation de la structure pour le bloc suivant */
    player->ttxCurrBloc.Position.X += (uint16_t)(strlen((char *)player->ttxString) * LARGEUR_CARACTERES);

    /* Nombre de bloc stockes*/
    player->ttxPageBlocsCount++;

    /* Remise a zero du stockage des caracteres */
    player->txtPt = player->ttxString;
    *player->txtPt =(unsigned char)0;
}


/*------------------------------------------------------------------------------------------
//                                                                  
//  copyBloc
//  
//  Duplication d'un bloc particulier
//  Duplicates the block
//
//----------------------------------------------------------------------------------------*/

static void copyBloc(IDP_Player player,TD_TLTXT_bloc_ressource  *pt)
{
    size_t  len = strlen(pt->StringText);

    /* Copie de la zone de travail */
    memset(player->ttxString, ' ', len);
    player->txtPt = player->ttxString + len;
    memcpy(&player->ttxCurrBloc, pt, sizeof(TD_TLTXT_bloc_ressource));
    
    /* Preparation de la structure pour le bloc suivant */
    player->ttxCurrBloc.Position.Y += (uint16_t)HAUTEUR_CARACTERES;
    player->ttxCurrBloc.TextHeight = TLTXT_NORMAL_HEIGHT;
    player->ttxCurrBloc.IsTextBlinking = TLTXT_STABLE_TEXT;
    player->ttxCurrBloc.nextBloc = NULL;
    
    /* Nombre de bloc stockes*/
    player->ttxPageBlocsCount++;

    /* MEMORISATION */
    memLastBloc(player);
        
    /* Remise a zero du stockage des caracteres */
    player->txtPt = player->ttxString;
    *player->txtPt = (unsigned char)0;
}


/*------------------------------------------------------------------------------------------
//                                                                  
//  dumpBlocs
//  
//  Dump du bloc en cours
//  Dump block contents
//
//----------------------------------------------------------------------------------------*/
#if 0
static void dumpBlocs(TD_TLTXT_bloc_ressource   *blocList)
{
    while (blocList != NULL) {
        blocList = blocList->nextBloc;
    }
}
#endif
/*------------------------------------------------------------------------------------------
//                                                                  ETS 300 706 : ¤ 9.3.1
//  Get Page Header Packet
//  
//  Bytes       
//  6       Page Num Units  : b-b-b-b-
//  7       Page Num Tens   : b-b-b-b-
//                            
//
//  -- Return number of interpreted data
//
//----------------------------------------------------------------------------------------*/
#if 0
static long getPageHeaderPack(IDP_Player player,unsigned char *pt, unsigned char **ptEnd)
{
    unsigned char   b6, b7, *dpt;
    unsigned char   ttxData[MAX_CHAR];
    long            i;
    
    if (pt == NULL) {return(0);}

    /* get values for Page Number */
    b6 = *pt++;
    b7 = *pt++;
    
    player->pageNum = (long)(10*(long)fromHam84((unsigned char)b7, 2, 4, 6, 8, -1)) + (long)fromHam84((unsigned char)b6, 2, 4, 6, 8, -1);
       
    /* get values for Page sub-code */
    pt += 4;

    /* get values for Control bits */
    pt += 2;

    /* get data bytes */
    for (dpt = ttxData, (i = 14); i <= 45; i++) {
        *dpt++ = *pt++ & (unsigned char)0x7F;
    }
    *dpt = (unsigned char)0;
    
    
    /* Pointeur sur la prochaine donnee a traiter */
    if (ptEnd != NULL) {*ptEnd = pt;}

    return(*ptEnd - pt);
}
#endif
/*------------------------------------------------------------------------------------------
//                                                                  
//  setSpace
//  
//  -- Remplace un code par un char
//  -- Replaces the code by char
//
//----------------------------------------------------------------------------------------*/

static unsigned char setSpace(IDP_Player player)
{
  return ((player->holdMosaicMode) ? (unsigned char)player->heldMosaic : (unsigned char)' ');
}

/*------------------------------------------------------------------------------------------
//                                                                  ETS 300 706 : ¤ 9.3.2
//  Get Normal Packet
//  
//  Bytes       
//
//  -- Return number of interpreted data
//
//----------------------------------------------------------------------------------------*/

static long getNormalPack(IDP_Player player,unsigned char *pt, unsigned char **ptEnd)
{
    unsigned char           v;
    long                    i, theY;
    TD_TLTXT_bloc_ressource *ptloc;
    
  if (pt == NULL) {return(0);}

    /* Debut de ligne, alors nouveau bloc */
    setRowDefValues(player);
    
    /* Flags de traitement d'une ligne */
    player->PtrDebLine = NULL;
    player->spaceMode = (unsigned char)0;
    player->holdMosaicMode = (unsigned char)0;
    player->heldMosaic = (unsigned char)' ';
    player->mosaicMode = (unsigned char)0;
  player->changeMosaicsType = (unsigned char)0;
  player->separatedMode = (unsigned char)0;
    player->currSize = (unsigned char)0;
  player->ModeBox = ((player->N_TLTNUM_mode_subtitling == SUBTITLE_TYPE) || (player->N_TLTNUM_mode_subtitling == FLASH_TYPE)) ? BOX_ENDED : BOX_UNUSED;

    /* Sauter la ligne si double hauteur sur la precedente */

    if (player->doubleHeightMode)
  {
        /* Creer un nouveau bloc pour les caract simple hauteur de la ligne haute */
        ptloc = player->ttxLigneFirstBloc;
    theY = (uint16_t)ptloc->Position.Y;
        do
    {
            if (ptloc->TextHeight != TLTXT_DOUBLE_HEIGHT) {copyBloc(player,ptloc);}
            ptloc = ptloc->nextBloc;
        }
    while ((ptloc != NULL) && (ptloc->Position.Y == (uint16_t)theY));
        
        /* jeter les char correspondants */
        pt += ((TTXLASTCHAR - TTXFIRSTCHAR) + 1);
        player->doubleHeightMode = (unsigned char)0;
        
        /* Pointeur sur la prochaine donnee a traiter */
        if (ptEnd != NULL) {*ptEnd = pt;}

        return(*ptEnd - pt);
    }

    player->newline = (unsigned char)1;


    /* get data bytes */
    for (i = TTXFIRSTCHAR; i <= TTXLASTCHAR; i++) {
        switch(v = *pt++ & (unsigned char)0x7F) {
        
            /* ALPHA COLOUR Codes */
            case 0x00:
            case 0x01:
            case 0x02:
            case 0x03:
            case 0x04:
            case 0x05:
            case 0x06:
            case 0x07:
                *player->txtPt++ = setSpace(player);
              if (player->mosaicMode != (unsigned char)0)
        { player->heldMosaic = (unsigned char)' '; player->mosaicMode = (unsigned char)0;}
        setNewBloc(player);
                player->ttxCurrBloc.CharacterSet        = TLTXT_CHARACTER_SET_G0;
                player->ttxCurrBloc.ForegroundColor     = ((uint16_t)TTXOFFSETCLUT + (uint16_t)v);
        player->ttxCurrBloc.IsTextHidden        = TLTXT_VISIBLE_TEXT;
                player->spaceMode = (unsigned char)0;
                break;
                
            /* FLASH */
            case 0x08:
                *player->txtPt++ = setSpace(player);
        setNewBloc(player);
                player->ttxCurrBloc.IsTextBlinking      = TLTXT_BLINK_TEXT;
                break;
                
            /* STEADY */
            case 0x09:
                setNewBloc(player);
                player->ttxCurrBloc.IsTextBlinking      = TLTXT_STABLE_TEXT;
        *player->txtPt++ = setSpace(player);
                break;
                
            /* END BOX */
            case 0x0A:
                *player->txtPt++ = setSpace(player);
                if (player->ModeBox == BOX_STARTED)
                {
                    setNewBloc(player);
                    player->ModeBox = BOX_ENDED;
                }
                break;
                
            /* START BOX */
            case 0x0B:
                *player->txtPt++ = setSpace(player);
                if (player->ModeBox == BOX_ENDED)
                {
                    setNewBloc(player);
                    player->ModeBox = BOX_STARTED;
                }
                break;
                
            /* NORMAL SIZE */
            case 0x0C:
            if (player->currSize != v) {player->heldMosaic = (unsigned char)' ';}
                player->currSize = v;

        setNewBloc(player);
                player->ttxCurrBloc.TextHeight          = TLTXT_NORMAL_HEIGHT;
                player->ttxCurrBloc.TextWidth             = TLTXT_NORMAL_WIDTH;
        *player->txtPt++ = setSpace(player);
                break;
                
            /* DOUBLE HEIGHT */
            case 0x0D:
        if (player->currSize != v) {player->heldMosaic = (unsigned char)' ';}
        player->currSize = v;
                *player->txtPt++ = setSpace(player);
                if (player->packNum >= 23) {break;}
                setNewBloc(player);
                player->doubleHeightMode = (unsigned char)1;
                player->ttxCurrBloc.TextHeight          = TLTXT_DOUBLE_HEIGHT;
                player->ttxCurrBloc.TextWidth             = TLTXT_NORMAL_WIDTH;
                break;
                
            /* DOUBLE WIDTH */
            case 0x0E:
        if (player->currSize != v) {player->heldMosaic = (unsigned char)' ';}
        player->currSize = v;
                *player->txtPt++ = setSpace(player);
        setNewBloc(player);
                player->ttxCurrBloc.TextHeight          = TLTXT_NORMAL_HEIGHT;
                player->ttxCurrBloc.TextWidth           =  TLTXT_DOUBLE_WIDTH  /*TLTXT_NORMAL_WIDTH*/;
                break;
                
            /* DOUBLE SIZE */
            case 0x0F:
        if (player->currSize != v) {player->heldMosaic = (unsigned char)' ';}
        player->currSize = v;
                *player->txtPt++ = setSpace(player);
                if (player->packNum >= 23) {break;}
                setNewBloc(player);
                player->doubleHeightMode = (unsigned char)1;
                player->ttxCurrBloc.TextHeight          = TLTXT_DOUBLE_HEIGHT;
                player->ttxCurrBloc.TextWidth           = TLTXT_DOUBLE_WIDTH /*TLTXT_NORMAL_WIDTH*/;
                break;
                
            /* MOSAIC COLOUR Codes */
            case 0x10: /* cf Norme (v1.5): mise en garde  */
            case 0x11:
            case 0x12:
            case 0x13:
            case 0x14:
            case 0x15:
            case 0x16:
            case 0x17:
              if (player->mosaicMode != (unsigned char)1)
        { player->heldMosaic = (unsigned char)' '; player->mosaicMode = (unsigned char)1;}
                *player->txtPt++ = setSpace(player);
        setNewBloc(player);
                player->ttxCurrBloc.CharacterSet        = TLTXT_CHARACTER_SET_G1;
                player->ttxCurrBloc.ForegroundColor = (((TD_TLTXT_Color)TTXOFFSETCLUT + (TD_TLTXT_Color)v) - (TD_TLTXT_Color)0x10);
        player->ttxCurrBloc.IsTextHidden        = TLTXT_VISIBLE_TEXT;
                player->spaceMode = (unsigned char)0;
                break;
                
            /* CONCEAL */
            case 0x18:
                setNewBloc(player);
                player->ttxCurrBloc.IsTextHidden = TLTXT_HIDDEN_TEXT;
        *player->txtPt++ = setSpace(player);
                break;
                
            /* CONTIGUOUS MOSAIC GRAPHICS */
            case 0x19:
        player->separatedMode = (unsigned char)0;
        player->changeMosaicsType = (unsigned char)1;
        *player->txtPt++ = setSpace(player);
                break;
                
            /* SEPARATED MOSAIC GRAPHICS */
            case 0x1A:
        player->separatedMode = (unsigned char)1;
        player->changeMosaicsType = (unsigned char)1;
        *player->txtPt++ = setSpace(player);
        break;
                
            /* ESC */
            case 0x1B:
                *player->txtPt++ = setSpace(player);
                break;
                
            /* BLACK BACKGROUND */
            case 0x1C:
                setNewBloc(player);
                player->ttxCurrBloc.BackgroundColor     = (TD_TLTXT_Color)TTXOFFSETCLUT + (TD_TLTXT_Color)0x00;
        *player->txtPt++ = setSpace(player);
                break;
                
            /* NEW BACKGROUND */
            case 0x1D:
                setNewBloc(player);
                player->ttxCurrBloc.BackgroundColor     = player->ttxCurrBloc.ForegroundColor;
        *player->txtPt++ = setSpace(player);
                break;
                
            /* HOLD MOSAIC */
            case 0x1E:
                player->holdMosaicMode = (unsigned char)1;
                *player->txtPt++ = setSpace(player);
                break;

            /* RELEASE MOSAIC */
            case 0x1F:
                *player->txtPt++ = setSpace(player);
                setNewBloc(player);
        player->holdMosaicMode = (unsigned char)0;
        break;

            /* Caracteres lisibles */
            default:
        if (player->changeMosaicsType)
        { 
          setNewBloc(player);
          if (player->separatedMode == (unsigned char)1)
          { player->ttxCurrBloc.MosaicsType     = TLTXT_SEPARETED_GRAPHICS; }
          else {player->ttxCurrBloc.MosaicsType  = TLTXT_CONTIGUOUS_GRAPHICS;}
          player->changeMosaicsType = (unsigned char)0;
        }
        *player->txtPt++ = (player->spaceMode) ? (unsigned char)' ' : (unsigned char)v;
          /* On met en memoire le caractere 'Holdmosaic' */
        if (player->mosaicMode && ((unsigned char)v & (unsigned char)0x20))  {player->heldMosaic = v;}
        
                break;
        }
    }
    /* Fin de ligne : Memorisation du dernier Bloc */
    memLastBloc(player);
    
    /* Pointeur sur la prochaine donnee a traiter */
    if (ptEnd != NULL) {*ptEnd = pt;}

        
    return(*ptEnd - pt);
}


/*------------------------------------------------------------------------------------------
//                                                                  
//  Desallocation des blocs d'une page/packet
//  Deallocation of blocks of a page/packet
//  
//----------------------------------------------------------------------------------------*/
void ReleasePage(IDP_Player player)
{
  N_TLTNUM_DesallocString(player,1);
    N_TLTNUM_DesallocBloc(player,1);
}

void ReleaseHeader(IDP_Player player)
{
    N_TLTNUM_DesallocString(player,2);
    N_TLTNUM_DesallocBloc(player,2);
}




/* ==============================================================================================================
    ROLE    :   Retourne le numero de page d'une touche de couleur
    ROLE    :   Returns the page number for colour key
============================================================================================================== */
char GetFastTextPageNumber(CAPPRES_TTX_page *ptr_page, short couleur, uint8_t *magazine, uint8_t *page, uint16_t *souspage)
{
    short   ind;
    uint8_t mag, pg, base;


    /* Couleur */
    switch (couleur)
    {
        case TLT_RED      :   ind = 0;  break;
        case TLT_GREEN  :     ind = 1;  break;
        case TLT_YELLOW :     ind = 2;  break;
        case TLT_BLUE     :   ind = 3;  break;
        default             :     return(0);
    }

    /* No de page */
    if (ptr_page->p27.designation_code <= (uint8_t)3)
    {
    	/* Only if bit 4 of Link Control byte is set to 1, allow link navigation */
    	if (ptr_page->p27.link_control < 0x08)
    	{
    		return (0);
    	}
    	else
    	{
    		/* X/27/0 a X/27/3 */
    		mag = ptr_page->p27.data[ind].packet27_0.relative_magazine_number;
    		pg  = ptr_page->p27.data[ind].packet27_0.page_number;
    	}

    }
    else if (ptr_page->p27.designation_code <= (uint8_t)7)
    {
        /* X/27/4 a X/27/5 */
        mag = ptr_page->p27.data[ind].packet27_4.relative_magazine_number;
        pg  = ptr_page->p27.data[ind].packet27_4.page_number;
    }
    else
    {
        return(0);
    }
    /*if ( (mag == 0xFF) || (pg == 0xFF) || ((mag == 0) && (pg == 0)) )*/
        /* return false if page numbe is greater than 99 or either of
           the magazine number or page number is invalid */
    if ( (pg == (uint8_t)0xFF) || (pg > (uint8_t)99) || (mag == (uint8_t)0xFF ) )
    {
        return(0);
    }

    /* Complement a 1 des 3 derniers bits de la base si le bit correspondant du relative_magazine_number vaut 1 */
    base = ptr_page->header.magazine_number;
    if (base == 8) {base=0;}
    if ((mag & (uint8_t)0x01) != (uint8_t)0) {base ^= (uint8_t)0x01;}
    if ((mag & (uint8_t)0x02) != (uint8_t)0) {base ^= (uint8_t)0x02;}
    if ((mag & (uint8_t)0x04) != (uint8_t)0) {base ^= (uint8_t)0x04;}

    *magazine   = base;
    *page       = pg;
    *souspage   = ptr_page->p27.data[ind].packet27_0.page_subcode;
    return(1);
}

/* ==============================================================================================================   */

typedef struct MagazinePacket29Tag
{
 bool    valid;
 char    control_bits_from_header;
 char    triplet_bits;
 
}MagazinePacket29;

static  MagazinePacket29    MagazinesPacket29[8]= {{0,0,0}};  /*an array of possibly packet 29 for each magazine if available*/

/* ==============================================================================================================
    ROLE    :   Retourne la langue de la page (Control Bit C12, C13, C14)
    ROLE    :   Returns the page language (Control Bit C12, C13, C14)
============================================================================================================== */
short GetLanguage(CAPPRES_TTX_page *page)
{
    char        control_bits_from_header, c12, c13, c14,triplet_bits;
    uint16_t    control_flags;


  if (page->p28.packet_type.packet28_0.valid_packet)/* There is a packet X28_0 relating to this page*/
  {
    control_bits_from_header = (page->p28.packet_type.packet28_0.data.tltxt_page.default_G0_G2) & 0x07;
    triplet_bits = (page->p28.packet_type.packet28_0.data.tltxt_page.default_G0_G2) >> 3;
  }
  else if (page->p29.packet_type.packet29_0.valid_packet)/* There is a new packet M29_0 relating to this magazine page*/
  {
    control_bits_from_header = (page->p29.packet_type.packet29_0.tltxt_page.default_G0_G2) & 0x07;
    triplet_bits = (page->p29.packet_type.packet29_0.tltxt_page.default_G0_G2) >> 3;
    MagazinesPacket29[page->header.magazine_number - 1].valid = 1;
    MagazinesPacket29[page->header.magazine_number - 1].control_bits_from_header = control_bits_from_header;
    MagazinesPacket29[page->header.magazine_number - 1].triplet_bits = triplet_bits;
  }
  else if (MagazinesPacket29[page->header.magazine_number - 1].valid)/* There was a  packet M29_0 relating to this magazine page*/
  {
    control_bits_from_header = MagazinesPacket29[page->header.magazine_number - 1].control_bits_from_header;
    triplet_bits = MagazinesPacket29[page->header.magazine_number - 1].triplet_bits;
  }
  else /*No packet X28_0 or M29_0 use control flags from page header*/
  {
    /* control bits from header (C12, C13, C14) */
    control_flags = page->header.control_flags;
    c12 = ((control_flags & (uint16_t)0x0800) != (uint16_t)0) ? (char)1 : (char)0;
  c13 = ((control_flags & (uint16_t)0x1000) != (uint16_t)0) ? (char)1 : (char)0;
  c14 = ((control_flags & (uint16_t)0x2000) != (uint16_t)0) ? (char)1 : (char)0;
    control_bits_from_header = (c12 << 2) + (c13 << 1) + c14;
  triplet_bits = 0;
  }

  
    /* Choix de la langue */
    switch (triplet_bits)
    {
        case 0x00 :
                    switch (control_bits_from_header)
                    {
                        case 0x00   :   return(ENGLISH);
                        case 0x01   :   return(GERMAN);
                        case 0x02   :   return(SWEDISH_FINNISH);
                        case 0x03   :   return(ITALIAN);
                        case 0x04   :   return(FRENCH);
                        case 0x05   :   return(PORTUGUESE_SPAINSH);
                        case 0x06   :   return(CZECH_SLOVAK);
                    }
                    break;

        case 0x01 :
                    switch (control_bits_from_header)
                    {
                        case 0x00   :   return(POLISH);
                        case 0x01   :   return(GERMAN);
                        case 0x02   :   return(SWEDISH_FINNISH);
                        case 0x03   :   return(ITALIAN);
                        case 0x04   :   return(FRENCH);
                        case 0x06   :   return(CZECH_SLOVAK);
                    }
                    break;

        case 0x02 :
                    switch (control_bits_from_header)
                    {
                        case 0x00   :   return(ENGLISH);
                        case 0x01   :   return(GERMAN);
                        case 0x02   :   return(SWEDISH_FINNISH);
                        case 0x03   :   return(ITALIAN);
                        case 0x04   :   return(FRENCH);
                        case 0x05   :   return(PORTUGUESE_SPAINSH);
                        case 0x06   :   return(TURKISH);
                    }
                    break;

        case 0x03 :
                    switch (control_bits_from_header)
                    {
                        case 0x05   :   return(SERBIAN_CROATIAN);
                        case 0x07   :   return(RUMANIAN);
                    }
                    break;

        case 0x04 :
                    switch (control_bits_from_header)
                    {
                        case 0x00   :   return(DEFAULT_LANGUAGE);/*return(SERBIAN_CROATIAN_NOTE3);*/
                        case 0x01   :   return(GERMAN);
                        case 0x02   :   return(ESTONIAN);
                        case 0x03   :   return(LETTISH_LITHUANIAN);
                        case 0x04   :   return(DEFAULT_LANGUAGE); /*return(RUSSIAN_BULGARIAN);*/
                        case 0x05   :   return(DEFAULT_LANGUAGE); /*return(UKRAINIAN); */
                        case 0x06   :   return(CZECH_SLOVAK);
                    }
                    break;
					
        case 0x06 :
                    switch (control_bits_from_header)
                    {
                        case 0x06   :   return(TURKISH);
                        case 0x07   :   return(DEFAULT_LANGUAGE); /*return(GREEK);  */
                    }
                    break;

        case 0x08 :
                    switch (control_bits_from_header)
                    {
                        case 0x00   :   return(ENGLISH);
                        case 0x04   :   return(FRENCH);
                        case 0x07   :   return(DEFAULT_LANGUAGE); /*return(ARABIC); */
                    }
                    break;
					
        case 0x10 :
                    switch (control_bits_from_header)
                    {
                        case 0x05   :   return(DEFAULT_LANGUAGE); /*return(HEBREW); */
                        case 0x07   :   return(DEFAULT_LANGUAGE); /*return(ARABIC); */
                    }
                    break;

    }
    return(DEFAULT_LANGUAGE);

}


/* ==============================================================================================================
    ROLE    :   Retourne le No de la page sommaire du service teletexte
    ROLE    :   Return initial page number for the service
============================================================================================================== */
short GetFirstPageNumber(CAPPRES_DRIVER_PACKET_8_30 *packet_8_30)
{
    uint16_t    n;

    /* Complement a 1 ... INUTILE car base du player->magazine number = 0 */
    n = (packet_8_30->packet.relative_magazine_number * 100) + packet_8_30->packet.page_number;
    if (n >= (uint16_t)800) {n -= (uint16_t)700;}
    return(n);
}

/* ==============================================================================================================
	ROLE	:	Retourne le type de teletexte (SUBTITLE_TYPE ou TELETEXT_TYPE ou FLASH_TYPE) (Control Bit C6 et C5)
	ROLE	:	Returns the teletext type (SUBTITLE_TYPE or TELETEXT_TYPE or FLASH_TYPE) (Control Bit C6 and C5)
============================================================================================================== */
TltxtType GetTeletexteType(CAPPRES_TTX_page *page)
{

  TltxtType  type;
  
  if(((page->header.control_flags) & (uint16_t)0x0020) != (uint16_t)0)
  {
     type = (TltxtType)SUBTITLE_TYPE;
  }
  else if (((page->header.control_flags) & (uint16_t)0x0010) != (uint16_t)0)
  {
     type = (TltxtType)FLASH_TYPE;
  }
  else
  {
     type = (TltxtType)TELETEXT_TYPE;
  }

  return type;
}


/* ==============================================================================================================
    ROLE    :   Analyse un triplet du packet 26
    ROLE    :   Processing of packet 26 triplet 
============================================================================================================== */
static void GetPacket26TripletInfo(IDP_Player player,CAPPRES_TTX_Data26 *triplet)
{
  uint8_t   Address = triplet->address,
                Mode      = triplet->mode,
                Data      = triplet->data;
    
  if ((Address >= (uint8_t)40) && (Address <= (uint8_t)63))
    {
      /* Code de terminaison */
    if (Mode == (uint8_t)0x1F) {return;}
    
        /* Row Adress Group */
        switch (Mode)
        {
      #if 0  /*not supported in level 1.5*/
      case 01   :   /* Full Row Color       */
                    player->N_TLTNUM_ActivePosition_Y = (Address - 40);
                    if (Address == 40) player->N_TLTNUM_ActivePosition_Y = 24;
                    player->N_TLTNUM_ActivePosition_X = 0;
          break;
      #endif
            case 04 :   /* Set Active Position  */
        /*printf("Set Active Position adress = %d,data=%d\n",Address,Data);  */
                    player->N_TLTNUM_ActivePosition_Y = ((unsigned short)Address - (unsigned short)40);
                    if (Address == (uint8_t)40) {player->N_TLTNUM_ActivePosition_Y = (unsigned short)24;}
                    if (Data < (uint8_t)40) {player->N_TLTNUM_ActivePosition_X = (unsigned short)Data;}
          /*printf("Set Active Position x = %d,y=%d\n",player->N_TLTNUM_ActivePosition_X,player->N_TLTNUM_ActivePosition_Y);*/
          break;

            case 07 :   /* Adress Display Row 0 */
                if (Address  ==(uint8_t)0x3F)
                {player->N_TLTNUM_ActivePosition_X = (unsigned short)0;player->N_TLTNUM_ActivePosition_Y = (unsigned short)0;}
                    break;

            default :   /* Non traite           */
                    break;
        }
    }
    else if (Address <= (uint8_t)39)
    {
        /* Column Adress Group (Tous les modes definissent la colone active) */
        player->N_TLTNUM_ActivePosition_X = Address;

        switch (Mode)
        {
            case 15 :   /* Character from G2    */
          /*printf("  Character from G2 data = %x, x= %d, y=%d \n",Data,player->N_TLTNUM_ActivePosition_X,player->N_TLTNUM_ActivePosition_Y);*/
          if ((Data >= (uint8_t)0x20) && (Data <= (uint8_t)0x7F))
                    {
                        player->N_TLTNUM_Caracteres_G2[player->N_TLTNUM_Nb_Caracteres_G2].X       = player->N_TLTNUM_ActivePosition_X;
                        player->N_TLTNUM_Caracteres_G2[player->N_TLTNUM_Nb_Caracteres_G2].Y       = player->N_TLTNUM_ActivePosition_Y;
                        player->N_TLTNUM_Caracteres_G2[player->N_TLTNUM_Nb_Caracteres_G2].ascii = Data;
                        player->N_TLTNUM_Nb_Caracteres_G2++;
                    }
          /* CS : si <0x20 alors positionnement du nouveau caractere */
          else
          {
                        player->N_TLTNUM_Caracteres_G2[player->N_TLTNUM_Nb_Caracteres_G2].X       = player->N_TLTNUM_ActivePosition_X;
                        player->N_TLTNUM_Caracteres_G2[player->N_TLTNUM_Nb_Caracteres_G2].Y       = player->N_TLTNUM_ActivePosition_Y;
          }
                    break;

      case 16 : /* CS : Charactere fonte G0 non modifié */
          /*printf("CS : Charactere fonte G0 non modifié\n");*/
          if ((Data >= (uint8_t)0x20) && (Data <= (uint8_t)0x7F))
          {
                        player->N_TLTNUM_Caracteres_G0[player->N_TLTNUM_Nb_Caracteres_G0].X       = player->N_TLTNUM_ActivePosition_X;
                        player->N_TLTNUM_Caracteres_G0[player->N_TLTNUM_Nb_Caracteres_G0].Y       = player->N_TLTNUM_ActivePosition_Y;
                        player->N_TLTNUM_Caracteres_G0[player->N_TLTNUM_Nb_Caracteres_G0].ascii = Data;
                        player->N_TLTNUM_Nb_Caracteres_G0++;
          }
          break;

      default   :   /* CS le 20/07/01 : Composition G2 avec G0 */
          if ((Mode >= (uint8_t)17) && (Mode <= (uint8_t)31) && (Data >= (uint8_t)0x20) && (Data <= (uint8_t)0x7F))
          {
                        /* Accentuation */
            player->N_TLTNUM_Caracteres_G2[player->N_TLTNUM_Nb_Caracteres_G2].X       = player->N_TLTNUM_ActivePosition_X;
                        player->N_TLTNUM_Caracteres_G2[player->N_TLTNUM_Nb_Caracteres_G2].Y       = player->N_TLTNUM_ActivePosition_Y;
                        player->N_TLTNUM_Caracteres_G2[player->N_TLTNUM_Nb_Caracteres_G2].ascii = (unsigned char)0x40 + ((unsigned char) Mode - (unsigned char)16); /* le mode définit le caractere G2 (entre 0x41 et 0x4F) */
                        player->N_TLTNUM_Nb_Caracteres_G2++;

            /* Caractere G0 */
            player->N_TLTNUM_Caracteres_G0[player->N_TLTNUM_Nb_Caracteres_G0].X       = player->N_TLTNUM_ActivePosition_X;
                        player->N_TLTNUM_Caracteres_G0[player->N_TLTNUM_Nb_Caracteres_G0].Y       = player->N_TLTNUM_ActivePosition_Y;
                        player->N_TLTNUM_Caracteres_G0[player->N_TLTNUM_Nb_Caracteres_G0].ascii = Data;
                        player->N_TLTNUM_Nb_Caracteres_G0++;
          }               
                
                    break;
        }
    }else{}
}

/* ==============================================================================================================
    ROLE    :   Parcours les 13 triplets des packets X/26
    ROLE    :   Processing the 13 triplets of packets X/26
============================================================================================================== */
static void GetPacket26Info(IDP_Player player,CAPPRES_TTX_page *page)
{
    short   i, j;
    
  /* A FAIRE ??? */
  /* Recherche du nombre reel de paquets X/26 sur cette page  */

  /* Initialisations diverses */
    memset( player->N_TLTNUM_Caracteres_G2, 0, NB_TRIPLET_PACKET_26 * MAX_PACKET_26_NUMBER * sizeof(Type_Caractere_G2));
    memset( player->N_TLTNUM_Caracteres_G0, 0, NB_TRIPLET_PACKET_26 * MAX_PACKET_26_NUMBER * sizeof(Type_Caractere_G2));

    player->N_TLTNUM_Nb_Caracteres_G2 = (unsigned short)0;
    player->N_TLTNUM_Nb_Caracteres_G0 = (unsigned short)0;
  player->N_TLTNUM_ActivePosition_X = (unsigned short)0;
  player->N_TLTNUM_ActivePosition_Y = (unsigned short)0;

    for (j = 0 ; j < MAX_PACKET_26_NUMBER ; j++)
      {for (i = 0 ; i < NB_TRIPLET_PACKET_26 ; i++)
          {GetPacket26TripletInfo(player,&(page->p26.data[j][i]));}}

}

/* ==============================================================================================================
    ROLE    :   Ajoute un bloc d'un caractere G0 en fin de ligne
          (Autor: Cedric Siroen)
    ROLE    :   Adding block with character from G0 character set to the final row
============================================================================================================== */
/* adding block G0*/
static void AjouteBlocG0(IDP_Player player)
{
    TD_TLTXT_bloc_ressource     *ptr, *last;
    unsigned short                  j, theX;

  if ((player->PtrDebLine != NULL) && (player->N_TLTNUM_Nb_Caracteres_G0 > (unsigned short)0))
    {
        for (j = (unsigned short)0 ; j < player->N_TLTNUM_Nb_Caracteres_G0 ; j++)
            {if (player->N_TLTNUM_Caracteres_G0[j].Y == ((unsigned short)player->packNum+(unsigned short)1))
            {
        /* Recherche le bloc correspondant */
                theX = (unsigned short)X_DEBUT_ECRITURE + (player->N_TLTNUM_Caracteres_G0[j].X * (unsigned short)LARGEUR_CARACTERES);

        for ((ptr)=(player->PtrDebLine), last = NULL; ptr != NULL ; (ptr)=(ptr->nextBloc))
                {   
          if ((ptr->Position.X) > theX) {break;}
                    last = ptr;
                }

        /* Ajout du bloc G0 en bout de ligne */
                if (last != NULL)
                {
          player->ttxCurrBloc.Position.X            = theX;
                    player->ttxCurrBloc.Position.Y          = last->Position.Y;
                    player->ttxCurrBloc.CharacterSet        = TLTXT_CHARACTER_SET_G0;
                    player->ttxCurrBloc.MosaicsType         = TLTXT_CONTIGUOUS_GRAPHICS;
                    player->ttxCurrBloc.BackgroundColor = last->BackgroundColor;
                    player->ttxCurrBloc.ForegroundColor = last->ForegroundColor;
                    player->ttxCurrBloc.TextHeight          = last->TextHeight;
                    player->ttxCurrBloc.TextWidth             = last->TextWidth;
                    player->ttxCurrBloc.IsTextHidden        = last->IsTextHidden;
                    player->ttxCurrBloc.IsTextBlinking  = last->IsTextBlinking;

          
          /* Initialisation */
          player->txtPt     = player->ttxString;
            *player->txtPt    = (unsigned char)0;
          /* Ecriture du caractere G0 dans la string */
            *player->txtPt++  = player->N_TLTNUM_Caracteres_G0[j].ascii;
          *player->txtPt++  = (unsigned char)0;
          /* Enregistrement du nouveau bloc */
                    memLastBloc(player);
                }
            }}
    }
}

/* ==============================================================================================================
    ROLE    :   Ajoute un bloc d'un caractere G2 en fin de ligne
    ROLE    :   Adding block with character from G2 character set to the final row
============================================================================================================== */
/* adding block G2 */
static void AjouteBlocG2(IDP_Player player)
{
    TD_TLTXT_bloc_ressource     *ptr, *last;
    unsigned short                  j, theX;

  AjouteBlocG0(player);

  if ((player->PtrDebLine != NULL) && (player->N_TLTNUM_Nb_Caracteres_G2 > (unsigned short)0))
    {
        for (j = (unsigned short)0 ; j < player->N_TLTNUM_Nb_Caracteres_G2 ; j++)
            {if (player->N_TLTNUM_Caracteres_G2[j].Y == ((unsigned short)(player->packNum)+(unsigned short)1))
            {
        /* Recherche le bloc correspondant */
                theX = (unsigned short)X_DEBUT_ECRITURE + (player->N_TLTNUM_Caracteres_G2[j].X * (unsigned short)LARGEUR_CARACTERES);

        for ((ptr)=(player->PtrDebLine), last = NULL; ptr != NULL ; (ptr)=(ptr->nextBloc))
                {   
          if ((ptr->Position.X) > theX) {break;}
                    last = ptr;
                }

        /* Ajout du bloc G2 en bout de ligne */
                if (last != NULL)
                {
          player->ttxCurrBloc.Position.X            = theX;
                    player->ttxCurrBloc.Position.Y          = last->Position.Y;
                    player->ttxCurrBloc.CharacterSet        = TLTXT_CHARACTER_SET_G2;
                    player->ttxCurrBloc.MosaicsType         = TLTXT_CONTIGUOUS_GRAPHICS;
                    player->ttxCurrBloc.BackgroundColor = last->BackgroundColor;
                    player->ttxCurrBloc.ForegroundColor = last->ForegroundColor;
                    player->ttxCurrBloc.TextHeight          = last->TextHeight;
                    player->ttxCurrBloc.TextWidth             = last->TextWidth;
                    player->ttxCurrBloc.IsTextHidden        = last->IsTextHidden;
                    player->ttxCurrBloc.IsTextBlinking  = last->IsTextBlinking;

          
          /* Initialisation */
          player->txtPt     = player->ttxString;
            *player->txtPt    = (unsigned char)0;
          /* Ecriture du caractere G2 dans la string */
            *player->txtPt++  = player->N_TLTNUM_Caracteres_G2[j].ascii;
          *player->txtPt++  = (unsigned char)0;
          /* Enregistrement du nouveau bloc */
                    memLastBloc(player);
                }
            }}
    }
}

/* ==============================================================================================================
    ROLE    :   Change la langue du jeu de caractere G0
    ROLE    :   Update the language and updates G0 characters to be used
============================================================================================================== */
static void UpdateLangue(IDP_Player player,CAPPRES_TTX_page *page)
{
  player->N_TLTNUM_language = (uint8_t)GetLanguage(page);
    ChangeLangue(player,(short)player->N_TLTNUM_language);
}

/*------------------------------------------------------------------------------------------
//                                                                  
//  Decodage d'une entete : Point d'entree secondaire
//  Decoding of header : secondary entry point
//  
//----------------------------------------------------------------------------------------*/
TD_TLTXT_bloc_ressource *ParseHeader(IDP_Player player,unsigned char *ligne)
{

    /* Init des fonctions de gestion de blocs */
    player->Def_X = 0;
    player->mode_header = 1;
    player->decode_bloc_num = 2;
    player->ttxPageBlocs = NULL;
    player->ttxPageBlocsCount = 0;

    /* Parametres par defaut d'affichage d'une page */
    setPageDefValues(player);

    /* Page header packet */
    player->packNum = 0;
    player->dStart = (unsigned char *)ligne;
    player->dCurr = player->dStart;
    getNormalPack(player,player->dCurr, &player->dCurr);

    player->mode_header = 0;
    
    return(player->ttxPageBlocs);
}

/*------------------------------------------------------------------------------------------
//                                                                  
//  Decodage d'une page : Point d'entre principal
//  Decoding of page : main entry point
//  
//----------------------------------------------------------------------------------------*/
TD_TLTXT_bloc_ressource *ParsePage(IDP_Player player,CAPPRES_TTX_page *page)
{
    long                     St = 0, i;
    char                     loc_mode_subtitling, box;
    uint32_t                mask, l_mask;
  unsigned char *dbox;  
    
  /* Debut du parsing */
  player->Def_X = 0;
    player->decode_bloc_num = 1;

    /* Init des fonctions de gestion de blocs */
    player->ttxPageBlocs = NULL;
    player->ttxPageBlocsCount = 0;

    /* Parametres par defaut d'affichage d'une page */
    setPageDefValues(player);

    /* Choix de la langue */
    UpdateLangue(player,page);

    /* Sous-titrage */
    loc_mode_subtitling = (char)GetTeletexteType(page);

    /* Caracteres G2 */
    GetPacket26Info(player,page);

  /* Correction du line_mask (sous-titrage) */
  l_mask = (page->line_mask) ;


    if (loc_mode_subtitling == TELETEXT_TYPE)
    {
        /* Ligne X0 reconstituee a partir du header */
        player->packNum = 0;
        player->mode_header = 1;
        player->dStart = (unsigned char *)player->N_TLTNUM_ligne_0;
        player->dCurr = player->dStart;
        getNormalPack(player,player->dCurr, &player->dCurr);
        player->mode_header = 0;

        /* Normal packet : The body of a page */
        for (player->packNum = (long)St, mask = (uint32_t)2; player->packNum < (long)TTXNBLINE; player->packNum++, mask = mask << 1)
        {
            /* Do not display line 24 if bit 4 of Link Control byte is not set to 1*/
            if ( (player->packNum == 23 ) && (page->p27.link_control < 0x08) )
            {
                /* Setting the 40 bytes to zero will erase the last displayed page line 24 data */
                memset(page->line[player->packNum], 0 , 40);
            }

            /* Pointeurs sur la zone a analyser */
            player->dStart = (unsigned char *)page->line[player->packNum];
            player->dCurr = player->dStart;

#ifdef LINE_MASK

            if (((page->line_mask & mask) == 0) && (!player->doubleHeightMode))
            {
                SetEmptyBloc(player);
                continue;
            }

#endif /* NO_LINE_MASK */

            /* Analyse */
            getNormalPack(player,player->dCurr, &player->dCurr);

    /* Ajout d'un eventuel bloc G2 */
            AjouteBlocG2(player);
        }
    }
    else
    {
    /* Normal packet : The body of a page */
        player->lastLine = (unsigned char)0;

    for (player->packNum = (long)St, mask = (uint32_t)2; player->packNum < (long)TTXNBLINE; player->packNum++, mask = mask << 1)
        {
      /* Pointeurs sur la zone a analyser */
            player->dStart = (unsigned char *)page->line[player->packNum];
            player->dCurr = player->dStart;

#ifdef LINE_MASK

      if (((l_mask & mask) == 0) && (!player->doubleHeightMode))
            {
                SetEmptyBloc(player);
                continue;
            }

#endif /* LINE_MASK */

          /* Vérif de l'existence d'une 'BOX' dans la ligne (mode SUBTITLE_TYPE) */
      /* Si OK alors Affichage de la ligne */
      for (i = 0, dbox = player->dStart, box = 0; i < NB_COLUMN_MAX; i++, dbox++) {if (*dbox == (unsigned char)0x0B) {box = (char)1;}}
            /* La ligne est-elle vide ? */
      if ((memcmp(player->dStart, ligne_vide, NB_COLUMN_MAX) != 0) && (box == (char)1))

            {
        
        /* Analyse */
                getNormalPack(player,player->dCurr, &player->dCurr);
                player->lastLine = (unsigned char)1;

                /* Ajout d'un eventuel bloc G2 en mode sous-titrage */
              /* Pour pouvoir ajouter ces blocs, player->ModeBox est initialise pour passer la fonction memlastbloc avec les G2 */
        player->ModeBox = BOX_UNUSED;
                AjouteBlocG2(player);
            }
            else if (player->doubleHeightMode)
            {
        /* Analyse */
       (void)getNormalPack(player,player->dCurr, &player->dCurr);
       player->lastLine = (unsigned char)0;

       /* Ajout d'un eventuel bloc G2 */
       AjouteBlocG2(player);
            }else{}
        }
    }
    return(player->ttxPageBlocs);
}

