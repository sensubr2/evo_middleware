/***********************************************************************************************************************************/
/***********************************************************************************************************************************/
/********                                                                                                                                                                             ********/
/********                       Copyright I.D.P. (INTERACTIF DELTA PRODUCTION, S.A.) © 1999                                                             ********/
/********                       All Rights Reserved.                                                                                                                        ********/
/********                                                                                                                                                                             ********/
/***********************************************************************************************************************************/
/***********************************************************************************************************************************/
/* ANSI includes */
#include <string.h>

/* General includes */
#include "xtvtypes.h"

/* HDI includes */
#ifdef MH_CORE_4_0_TTXT
#include "type.h"
#include "hditype.h"
#include "hdidemux.h"
#endif

/* API includes */
#include "apitype.h"

/* intermodule includes */
#include "pes.h"

/* intramodule includes */
#ifdef MH_CORE_4_0_TTXT
#include "fusion2core.h"
#endif
#include "idp_general.h"
#include "tlt_idp.h"
#include "ttx_idp_main.h"
#include "ttx_idp_bloc.h"
#include "ttx_idp_page.h"
#include "ttx_idp_decode.h"
#include "cappres_magazine.h"

/* Fonts */
#include "g0.idp"
#include "g1.idp"
#include "g1_s.idp"
#include "g2.idp"


static  char                full_trace = 0;
#define CAPPRES_MAGAZINE_IDP_PLAYER_THREAD    "CAPPRES_Magazine_Idp_Player_Thread"
#define PAGE_800    (800)

DIAG_LOG_uiSegmentId_t          CAPPRES_MAGAZINE_segId;
#ifdef MH_CORE_4_0_TTXT
void IDP_SubtitleTimerCallback (void *aCallbackData);
void IDP_SubtitleTimerTimeoutCallback (void *aCallbackData);
#else
void IDP_SubtitleTimerCallback (SYSTEMALARM_ALARM_HANDLE handle,uint32_t aCallbackData);
void IDP_SubtitleTimerTimeoutCallback (SYSTEMALARM_ALARM_HANDLE handle,uint32_t aCallbackData);
#endif

#ifdef MH_CORE_4_0_TTXT
static  uint8_t   g_idp_player_ready = false;
#endif
/***********************************    Memoire Cache et pile de bufferisation      ************************************/

uint16_t            HOOK_t_TLTBeforeDispPage_INIT[VALEUR_NOMBRE_PAGE_MEMORISEE] =
                {
                        (uint16_t)100, (uint16_t)101, (uint16_t)102,    
                    (uint16_t)200, (uint16_t)201, (uint16_t)202,    
                    (uint16_t)300, (uint16_t)301, (uint16_t)302,    
                    (uint16_t)400, (uint16_t)401, (uint16_t)402,    
                    (uint16_t)500, (uint16_t)501, (uint16_t)502,    
                    (uint16_t)600, (uint16_t)601, (uint16_t)602,    
                    (uint16_t)700, (uint16_t)701, (uint16_t)702,    
                    (uint16_t)800, (uint16_t)801, (uint16_t)802,    
                };

/***********************************    Tableau des caracteres speciaux             ************************************/
/***********************************    (accentues) des differentes langues         ************************************/
/***********************************    Array of special characters             ************************************/
/***********************************    (accents) for different languages        ************************************/

uint16_t N_TLTNUM_special_characters_array[NB_SPECIAL_CHARACTERS] =
{
    (uint16_t)0x23 - (uint16_t)CARACTERE_DEBUT_FONTES,
    (uint16_t)0x24 - (uint16_t)CARACTERE_DEBUT_FONTES,

    (uint16_t)0x40 - (uint16_t)CARACTERE_DEBUT_FONTES,

    (uint16_t)0x5B - (uint16_t)CARACTERE_DEBUT_FONTES,
    (uint16_t)0x5C - (uint16_t)CARACTERE_DEBUT_FONTES,
    (uint16_t)0x5D - (uint16_t)CARACTERE_DEBUT_FONTES,
    (uint16_t)0x5E - (uint16_t)CARACTERE_DEBUT_FONTES,
    (uint16_t)0x5F - (uint16_t)CARACTERE_DEBUT_FONTES,
    (uint16_t)0x60 - (uint16_t)CARACTERE_DEBUT_FONTES,
    
    (uint16_t)0x7B - (uint16_t)CARACTERE_DEBUT_FONTES,
    (uint16_t)0x7C - (uint16_t)CARACTERE_DEBUT_FONTES,
    (uint16_t)0x7D - (uint16_t)CARACTERE_DEBUT_FONTES,
    (uint16_t)0x7E - (uint16_t)CARACTERE_DEBUT_FONTES
};




/******************************************************************************************/
/*******                            Prototypes of fonctions                         *******/
/******************************************************************************************/
/* Ask for page already loaded*/
extern      void                          DemandePagePrechargeeSuivante ( IDP_Player player );
/* Ask for page to be put in Memory */
extern      char                          DemandePageAMemoriserSuivante ( IDP_Player player );
/* Ask for page P1 P2 */
extern      void                          DemandePage_P1_P2                 ( IDP_Player player );
extern    TE_TLTXT_return_value   my_O_SA_tltxt_clear_request(IDP_Player player,uint32_t tag);
/* waiting for response until unblocked  */
char      AttenteReponseBlocante(IDP_Player player);



/***********************************************************************************************************************************************/
/***********************************************************************************************************************************************/
/********                                                       ALLOC IDP                                                               ********/
/***********************************************************************************************************************************************/
/***********************************************************************************************************************************************/

/* ==============================================================================================================
    ROLE    :   new function to replace calloc() 
                (allocation + set all bytes to zeroes)
============================================================================================================== */
/* ==============================================================================================================
    ROLE    :   Reecriture du calloc() 
                (allocation + mise a zero de toute la zone allouee)
============================================================================================================== */
static void *my_calloc(size_t nitems, size_t size)
{
    void    *ptr;
  /*void *ft = NULL;Je vois pas son intéret*/
  
    /* Allocation */
  ptr = CAPPRES_MAGAZINE_Alloc(nitems * size);
  
    if (ptr == NULL) {return(NULL);}

    /* setting to zero */
    /* Mise a zero */
    (void)memset(ptr, 0, nitems * size);

    return(ptr);
}



/* ==============================================================================================================
    ROLE    :   Liberation memoire generale
============================================================================================================== */
/* ==============================================================================================================
    ROLE    :   Free entire memory when quit the IDP
============================================================================================================== */

static void N_TLTNUM_QuitAlloc(IDP_Player player,char trace)
{
  /*void *ft = NULL;je vois pas d'interet*/

    /* Liberation */
    /* Freeing */

    if (player->N_TLTNUM_MemoirePages   != NULL)
  {
    (void)CAPPRES_MAGAZINE_Free( player->N_TLTNUM_MemoirePages);
    player->N_TLTNUM_MemoirePages           = NULL;
  }
    if (player->N_TLTNUM_MemoirePages_CTRL  != NULL)
  {
    (void)CAPPRES_MAGAZINE_Free( player->N_TLTNUM_MemoirePages_CTRL);
    player->N_TLTNUM_MemoirePages_CTRL  = NULL;
  }
    if (player->N_TLTNUM_MemoireBlocs[0]        != NULL)
  {
    (void)CAPPRES_MAGAZINE_Free( player->N_TLTNUM_MemoireBlocs[0]);
    player->N_TLTNUM_MemoireBlocs[0]        = NULL;
  }
    if (player->N_TLTNUM_MemoireBlocs[1]        != NULL)
  {
    (void)CAPPRES_MAGAZINE_Free( player->N_TLTNUM_MemoireBlocs[1]);
        player->N_TLTNUM_MemoireBlocs[1]        = NULL;
  }
    if (player->N_TLTNUM_MemoireString[0]       != NULL)
  {
    (void)CAPPRES_MAGAZINE_Free( player->N_TLTNUM_MemoireString[0]);
    player->N_TLTNUM_MemoireString[0]       = NULL;
  }
    if (player->N_TLTNUM_MemoireString[1]       != NULL)
  {
    (void)CAPPRES_MAGAZINE_Free( player->N_TLTNUM_MemoireString[1]);
    player->N_TLTNUM_MemoireString[1]       = NULL;
  }
    if (player->N_TLTNUM_Cache                      != NULL)
  {
    (void)CAPPRES_MAGAZINE_Free( player->N_TLTNUM_Cache);
    player->N_TLTNUM_Cache                      = NULL;
  }

#ifdef MH_CORE_4_0_TTXT
  if ((player->N_TLTNUM_bitmap).bitmap          != NULL)
  {
    (void)CAPPRES_MAGAZINE_Free( (player->N_TLTNUM_bitmap).bitmap);
         (player->N_TLTNUM_bitmap).bitmap           = NULL;
  }
#else
  (void)player->capDisplay->bitmapDestroy(player->capDisplay->displayContext,player->bitmap);

#endif
}

/* ==============================================================================================================
    ROLE    :   Allocation of all memory needed by IDP init 
============================================================================================================== */
/* ==============================================================================================================
    ROLE    :   Allocation memoire generale
============================================================================================================== */
static char N_TLTNUM_InitAlloc(IDP_Player player)
{

  /* Par securite */

  /* Safe check to release memory */
    N_TLTNUM_QuitAlloc(player,0);

    /* Buffer de pages */

    /* Buffer the pages */
    player->N_TLTNUM_MemoirePages               = (CAPPRES_DRIVER_page_data *)my_calloc((size_t)BUFFER_DE_PAGES, sizeof(CAPPRES_DRIVER_page_data));
    player->N_TLTNUM_MemoirePages_CTRL    = (unsigned char      *)my_calloc((size_t)BUFFER_DE_PAGES, sizeof(char));
 
    /* Buffer de blocs (pour une page et la 1iere ligne) */
    /* Buffer of blocks (for block = page + page header) */
    player->N_TLTNUM_MemoireBlocs[0]        = (TD_TLTXT_bloc_ressource *)my_calloc((size_t)((NB_LINES_MAX * NB_COLUMN_MAX) + 1), sizeof(TD_TLTXT_bloc_ressource));
    player->N_TLTNUM_MemoireBlocs[1]        = (TD_TLTXT_bloc_ressource *)my_calloc( (size_t)(NB_COLUMN_MAX + 1), sizeof(TD_TLTXT_bloc_ressource));
    player->N_TLTNUM_MemoireBlocs_CTRL[0]   = player->N_TLTNUM_MemoireBlocs[0];
    player->N_TLTNUM_MemoireBlocs_CTRL[1]   = player->N_TLTNUM_MemoireBlocs[1];
    player->N_TLTNUM_MemoireBlocs_LIM[0]    = player->N_TLTNUM_MemoireBlocs[0] + (NB_LINES_MAX * NB_COLUMN_MAX);
    player->N_TLTNUM_MemoireBlocs_LIM[1]    = player->N_TLTNUM_MemoireBlocs[1] +  NB_COLUMN_MAX;

    /* Buffer de strings de blocs (pour une page et la 1iere ligne) */
    /* Buffer for all strings in the  blocks (for block = page + page header) */
    player->N_TLTNUM_MemoireString[0]       = (char *)my_calloc((size_t)((2 * MAX_BLOCS) + 1), sizeof(char));
    player->N_TLTNUM_MemoireString[1]       = (char *)my_calloc((size_t)((2 * NB_COLUMN_MAX) + 1), sizeof(char));
    player->N_TLTNUM_MemoireString_CTRL[0]= player->N_TLTNUM_MemoireString[0];
    player->N_TLTNUM_MemoireString_CTRL[1]= player->N_TLTNUM_MemoireString[1];
    player->N_TLTNUM_MemoireString_LIM[0]   = player->N_TLTNUM_MemoireString[0] + (2 * MAX_BLOCS);
    player->N_TLTNUM_MemoireString_LIM[1]   = player->N_TLTNUM_MemoireString[1] + (2 * NB_COLUMN_MAX);

    /* Buffer de bloc_control (pour une page et la 1iere ligne) */
    /* Buffer for block_control (safe check)(for block = page + page header) */
    player->N_TLTNUM_MemoireBloc_MAX[0]     = (uint32_t)MAX_BLOCS;
    player->N_TLTNUM_MemoireBloc_MAX[1]     = (uint32_t)(2 * NB_COLUMN_MAX);

    /* Memoire cache */
    /* cache Memory */
    player->N_TLTNUM_Cache                      = (PageCache *)my_calloc((size_t)NMAX_CACHE, sizeof(PageCache));

  /* Bitmap OSD de travail */
  /* Bitmap OSD for processing */
    N_TLTNUM_InitBitmap(player);

    return ((player->N_TLTNUM_MemoirePages      != NULL) &&
          (player->N_TLTNUM_MemoirePages_CTRL   != NULL) &&
                (player->N_TLTNUM_MemoireBlocs[0]     != NULL) &&
                (player->N_TLTNUM_MemoireBlocs[1]     != NULL) &&
                (player->N_TLTNUM_MemoireString[0]  != NULL) &&
                (player->N_TLTNUM_MemoireString[1]  != NULL) &&
                (player->N_TLTNUM_Cache                   != NULL) &&
                (player->N_TLTNUM_bitmap.bitmap     != NULL) );
}

/* ==============================================================================================================
    ROLE    :   Page Allocation into the N_TLTNUM_MemoirePages
============================================================================================================== */

/* ==============================================================================================================
    ROLE    :   Allocation d'une page dans N_TLTNUM_MemoirePages
============================================================================================================== */
static CAPPRES_DRIVER_page_data *N_TLTNUM_AllocPage(IDP_Player player)
{
    short   i, count = 0;
    
  CAPPRES_MAGZINE_PRINT_FN_DECLARE("****ALLOC_PAGE \n\r ");
    if ((player->N_TLTNUM_MemoirePages == NULL) || (player->N_TLTNUM_MemoirePages_CTRL == NULL))
  {
      CAPPRES_MAGZINE_PRINT_E(("  ERROR : Alloc Page failed N_TLTNUM_MemoirePages %d N_TLTNUM_MemoirePages_CTRL %d\n\r",player->N_TLTNUM_MemoirePages,player->N_TLTNUM_MemoirePages_CTRL ));
      return(NULL);
  }  

  /* On compte la memoire disponible et on trace */
  /* Check for the available memory */
  for (i = 0 ; i < BUFFER_DE_PAGES ; i++)
  {
    if (player->N_TLTNUM_MemoirePages_CTRL[i] == (uint8_t)0)
    {
      count++;
    }
  }
  CAPPRES_MAGZINE_PRINT_I((" BUFFER DE PAGES : %d page(s) disponible(s)\n\r", count));
  
  for (i = 0 ; i < BUFFER_DE_PAGES ; i++)
    {
        if (player->N_TLTNUM_MemoirePages_CTRL[i] == (uint8_t)0)
        {
            player->N_TLTNUM_MemoirePages_CTRL[i] = (uint8_t)1;
            return(&(player->N_TLTNUM_MemoirePages[i]));
        }
    }
    CAPPRES_MAGZINE_PRINT_W((" WARNING : Alloc Page failed (Memoire saturee)\n\r"));
    return(NULL);
}
/* ==============================================================================================================
    ROLE    :   Deallocation of the page in the N_TLTNUM_MemoirePages
============================================================================================================== */

/* ==============================================================================================================
    ROLE    :   Desallocation d'une page dans N_TLTNUM_MemoirePages
============================================================================================================== */
static void N_TLTNUM_DesallocPage(IDP_Player player,CAPPRES_DRIVER_page_data *adr)
{
    unsigned long   i;

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("*-*-*-*DESALLOC_PAGE ... \n\r");

    /* On demande de desallouer une page qui n'est pas allouee */
    /* Asking for deallocating of unallcoated page */
  if (adr == NULL) {return;}
  if ((player->N_TLTNUM_MemoirePages == NULL) || (player->N_TLTNUM_MemoirePages_CTRL == NULL)) {return;}
  
  /* Calcul de l'indice dans la zone memoire */
  /* calculate the memory index */
    i = ((unsigned long)adr - (unsigned long)player->N_TLTNUM_MemoirePages) / sizeof(CAPPRES_DRIVER_page_data);

  if (i < (unsigned long)BUFFER_DE_PAGES)
    {
        player->N_TLTNUM_MemoirePages_CTRL[i] = (uint8_t)0;
        (void)memset(&(player->N_TLTNUM_MemoirePages[i]), 0, sizeof(CAPPRES_DRIVER_page_data));
    }
  else {CAPPRES_MAGZINE_PRINT_E((" ERROR : N_TLTNUM_DesallocPage = %d\n\r",i  ));}

}
/* ==============================================================================================================
    ROLE    :   Allocation of the bloc in the N_TLTNUM_MemoireBlocs[]
    Notes     :   allocation of blocks is always consecutive
============================================================================================================== */
/* ==============================================================================================================
    ROLE    :   Allocation d'un bloc dans N_TLTNUM_MemoireBlocs[]
    RMQ     :   L'allocation des blocs est toujours consecutive
============================================================================================================== */
TD_TLTXT_bloc_ressource *N_TLTNUM_AllocBloc(IDP_Player player,char num_gadget)
{
    short   ind = (short)num_gadget - (short)1;

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("N_TLTNUM_AllocBloc");
  
    if ((ind < 0) || (ind > 1)) {CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : N_TLTNUM_AllocBloc(%d) incorrect\n\r", num_gadget));    return(NULL);}
    if (player->N_TLTNUM_MemoireBlocs_CTRL[ind] > player->N_TLTNUM_MemoireBlocs_LIM[ind]) {return(NULL);}

    (player->N_TLTNUM_MemoireBlocs_CTRL[ind])++;
    return(player->N_TLTNUM_MemoireBlocs_CTRL[ind] - 1);
}

/* ==============================================================================================================
    ROLE    :   Deallocation of all the blocks 
    ROLE    :   Desallocation de TOUS LES BLOCS
============================================================================================================== */
void N_TLTNUM_DesallocBloc(IDP_Player player,char num_gadget)
{
    short   ind = (short)num_gadget - (short)1;

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("N_TLTNUM_DesallocBloc");
  
    if ((ind < 0) || (ind > 1)) {CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : N_TLTNUM_DesallocBloc(%d) incorrect\n\r", num_gadget)); return;}
    player->N_TLTNUM_MemoireBlocs_CTRL[ind] = player->N_TLTNUM_MemoireBlocs[ind];
    if (num_gadget == 1) {player->N_TLTNUM_curr_page_blocs = NULL;}
}


/* ==============================================================================================================
    ROLE    :   Allocation of string  of size str_len
    Notes     :  allocation of the strings is always consecutive 
    ROLE    :   Allocation d'une string de taille str_len
    RMQ     :   L'allocation des string est toujours consecutive
============================================================================================================== */
char *N_TLTNUM_AllocString(IDP_Player player,char num_gadget, short str_len)
{
    short   ind = (short)num_gadget - (short)1;
    char    *ret;
    CAPPRES_MAGZINE_PRINT_FN_DECLARE("N_TLTNUM_AllocString");
    if ((ind < 0) || (ind > 1)) {CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : N_TLTNUM_AllocString(%d) incorrect\n\r", num_gadget));  return(NULL);}
    if (player->N_TLTNUM_MemoireString_CTRL[ind] > player->N_TLTNUM_MemoireString_LIM[ind]) {return(NULL);}
    ret = player->N_TLTNUM_MemoireString_CTRL[ind];
    (player->N_TLTNUM_MemoireString_CTRL[ind]) += str_len;
    if (player->N_TLTNUM_MemoireString_CTRL[ind] > player->N_TLTNUM_MemoireString_LIM[ind]) {return(NULL);}
    return(ret);
}

/* ==============================================================================================================
    ROLE    :   Desallocation de TOUTES LES STRING
    ROLE    :   Deallocation of all the strings
============================================================================================================== */
void N_TLTNUM_DesallocString(IDP_Player player,char num_gadget)
{
    short   ind = (short)num_gadget - (short)1;

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("N_TLTNUM_DesallocString");
    if ((ind < 0) || (ind > 1)) {CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : N_TLTNUM_DesallocString(%d) incorrect\n\r", num_gadget));   return;}
    player->N_TLTNUM_MemoireString_CTRL[ind] = player->N_TLTNUM_MemoireString[ind];
}



/***********************************************************************************************************************************************/
/***********************************************************************************************************************************************/
/********                                               INITIALISATION du N-TLTNUM                                                      ********/

/********                                               INITIALISATION of N-TLTNUM                                                      ********/
/***********************************************************************************************************************************************/
/***********************************************************************************************************************************************/


/* ==============================================================================================================
    ROLE      : Initialise l'application teletext (executee une seule fois)
                    Reponse au message INIT_ONCE
    SORTIE  :   1 si OK, 0 sinon
    ROLE      : Initialise the teletext application (execute once only)
                    Response to this message INIT_ONCE
    return  :   1 if OK, 0 else
============================================================================================================== */
char N_TTX_InitTELETEXT_TYPE(IDP_Player player)
{

  (void)DIAG_LOG_RegisterTraceSegment ("CAPPRESMAGAZINE", strlen("CAPPRESMAGAZINE"),NULL, &CAPPRES_MAGAZINE_segId);
  (void)DIAG_LOG_SetTraceSettings (CAPPRES_MAGAZINE_segId,
                             /*(unsigned)DIAG_CMN_TRACE_INFO     |
                             (unsigned)DIAG_CMN_TRACE_FN_ENTRY |
                             (unsigned)DIAG_CMN_TRACE_FN_EXIT  |*/
                             (unsigned)DIAG_CMN_TRACE_WARN     |
                             (unsigned)DIAG_CMN_TRACE_ERROR    |
                             (unsigned)DIAG_CMN_TRACE_FATAL
                              );

  player->N_TLTNUM_curr_page = NULL;
  player->N_TLTNUM_curr_page_blocs = NULL;
  player->zoom =(uint16_t)1;
  player->REQUEST_TIMER_TAG[0]= (uint32_t)FLASH_TIMER_TAG + (uint32_t)1;
  player->REQUEST_TIMER_TAG[1]= (uint32_t)FLASH_TIMER_TAG + (uint32_t)2;
  player->REQUEST_TIMER_TAG[2]= (uint32_t)FLASH_TIMER_TAG + (uint32_t)3;
  player->REQUEST_TIMER_TAG[3]= (uint32_t)FLASH_TIMER_TAG + (uint32_t)4;
  player->REQUEST_TIMER_TAG[4]= (uint32_t)FLASH_TIMER_TAG + (uint32_t)5;
  player->N_TLTNUM_MemoirePages = NULL;
  player->N_TLTNUM_MemoirePages_CTRL    = NULL;
  player->N_TLTNUM_MemoireBlocs[0]= NULL;
  player->N_TLTNUM_MemoireBlocs[1]= NULL;
    player->N_TLTNUM_MemoireBlocs_CTRL[0]= NULL;
    player->N_TLTNUM_MemoireBlocs_CTRL[1]= NULL;
    player->N_TLTNUM_MemoireBlocs_LIM[0]    = NULL;
    player->N_TLTNUM_MemoireBlocs_LIM[1]    = NULL;
  player->N_TLTNUM_MemoireString[0]= NULL;
  player->N_TLTNUM_MemoireString[1]= NULL;
    player->N_TLTNUM_MemoireString_CTRL[0]= NULL;
    player->N_TLTNUM_MemoireString_CTRL[1]= NULL;
    player->N_TLTNUM_MemoireString_LIM[0]= NULL;
    player->N_TLTNUM_MemoireString_LIM[1]= NULL;
  player->N_TLTNUM_MemoireBloc_MAX [0]= (uint32_t)0;
  player->N_TLTNUM_MemoireBloc_MAX [1]= (uint32_t)0;
  
  player->decode_bloc_num = 0;
  player->Def_X = 0;
  player->mode_header = 0;

  /************************/
  /*  Allocation memoire  */
  /*  Memory Allocation   */
  /************************/
  if (!N_TLTNUM_InitAlloc(player))
  {
    return(0);
  }
  /**********************/
  /*  Parametres divers */
  /*  Other Parameters */
  /**********************/
  player->N_TLTNUM_curr_page                = NULL;
  player->N_TLTNUM_mode_teletexte           = MODE_TELETEXTE_OFF;
  player->N_TLTNUM_mode_subtitling          = TELETEXT_TYPE/*(TltxtType)NO_SUBTITLING_MODE*/;

  player->N_TLTNUM_t_TLTNbPageMemo          = (uint16_t)VALEUR_NOMBRE_PAGE_MEMORISEE;
  player->N_TLTNUM_t_TLTBeforeDispPage      = HOOK_t_TLTBeforeDispPage_INIT;

  player->N_TLTNUM_curr_page_number_entree  = (uint16_t)NO_PAGE;
  player->N_TLTNUM_curr_page_number_request = (uint16_t)NO_PAGE;
  player->N_TLTNUM_curr_page_number         = (uint16_t)NO_PAGE;
  player->N_TLTNUM_last_number_P1           = (uint16_t)NO_PAGE;
  player->N_TLTNUM_last_number_P2           = (uint16_t)NO_PAGE;
/* current sub page */
  player->N_TLTNUM_curr_souspage_number     = NO_SUBPAGE;
  player->N_TLTNUM_curr_page_flux           = (uint16_t)NO_PAGE;
  player->N_TLTNUM_curr_page_blinking       = 0;
    
/* waiting mode */    
  player->N_TLTNUM_en_attente_mode          = 0;

/* number of the page in the list */    
  player->N_TLTNUM_Nb_page_liste_fixe       = (uint16_t)0;
/* number of the page in the page stack */    
  player->N_TLTNUM_Nb_page_pile             = 0;
/* number of the first page in the list */ 
  player->N_TLTNUM_Premiere_page_liste_fixe = -1;
/* Top of stack */ 
  player->N_TLTNUM_dessus_pile              = -1;
/* bottom of stack */
  player->N_TLTNUM_base_pile                = -1;
  player->N_TLTNUM_curr_request_tag         = (uint32_t)NO_TAG;

  player->N_TLTNUM_curr_page_blocs          = NULL;

  player->N_TLTNUM_transparent_mode         = 0;
  player->N_TLTNUM_conceal_mode             = 1;
  player->N_TLTNUM_halt_mode                = 0;
  player->N_TLTNUM_zoom_mode                = ZOOM_SIMPLE_HEIGHT;
/*Request a number */
  player->N_TLTNUM_en_saisie                = 0;

  player->N_TLTNUM_HeaderInit_1             = 0;
  player-> N_TLTNUM_HeaderInit_2             = 0;
  player->N_TLTNUM_packet_X0_Init           = 0;
/* ligne = row  ligne_0 = row 0 (header)*/
  (void)memset(player->N_TLTNUM_ligne_0, (int)' ', NB_COLUMN_MAX * sizeof(char));

  /* Mode non initialised */
  player->N_TLTNUM_Sous_titre_seul          =  0;               /* Mode non initialisé */

  player->displayUpdate                     =  false;
  /****************************************/
  /*  Caracteres accentues de la fonte G0 */
  /*  Characters with accents from the character set G0 */
  /****************************************/

  /* Offsets for the characters with accents for the national options (sotred in the G0 character set after 0x80 */
  /* Offsets des caracteres accentues des langues (stockes au dela de 0x80 dans la fonte G0) */
  player->N_TLTNUM_language_offsets[FRENCH            ] = (uint32_t)0x80 - (uint32_t)CARACTERE_DEBUT_FONTES;
  player->N_TLTNUM_language_offsets[ENGLISH           ] = (uint32_t)0x90 - (uint32_t)CARACTERE_DEBUT_FONTES;
  player->N_TLTNUM_language_offsets[GERMAN            ] = (uint32_t)0xA0 - (uint32_t)CARACTERE_DEBUT_FONTES;
  player->N_TLTNUM_language_offsets[SWEDISH_FINNISH   ] = (uint32_t)0xB0 - (uint32_t)CARACTERE_DEBUT_FONTES;
  player->N_TLTNUM_language_offsets[ITALIAN           ] = (uint32_t)0xC0 - (uint32_t)CARACTERE_DEBUT_FONTES;
  player->N_TLTNUM_language_offsets[PORTUGUESE_SPAINSH] = (uint32_t)0xD0 - (uint32_t)CARACTERE_DEBUT_FONTES;
  player->N_TLTNUM_language_offsets[CZECH_SLOVAK      ] = (uint32_t)0xE0 - (uint32_t)CARACTERE_DEBUT_FONTES;
  player->N_TLTNUM_language_offsets[POLISH            ] = (uint32_t)0xF0 - (uint32_t)CARACTERE_DEBUT_FONTES;
  player->N_TLTNUM_language_offsets[ESTONIAN          ] = (uint32_t)0x100 - (uint32_t)CARACTERE_DEBUT_FONTES;
  player->N_TLTNUM_language_offsets[LETTISH_LITHUANIAN] = (uint32_t)0x110 - (uint32_t)CARACTERE_DEBUT_FONTES;
  player->N_TLTNUM_language_offsets[RUMANIAN          ] = (uint32_t)0x120 - (uint32_t)CARACTERE_DEBUT_FONTES;
  player->N_TLTNUM_language_offsets[SERBIAN_CROATIAN  ] = (uint32_t)0x130 - (uint32_t)CARACTERE_DEBUT_FONTES;
  player->N_TLTNUM_language_offsets[TURKISH           ] = (uint32_t)0x140 - (uint32_t)CARACTERE_DEBUT_FONTES;

  /* Langue par defaut */
  /* Language by defaut */
  /* change language */ 
  ChangeLangue(player,DEFAULT_LANGUAGE);


  {
    CWB_Error                   errorCWB;
    CWB_ARRAY_RAZ(player->displayPageArray);
    errorCWB = CWB_arrayInitialize ((CWB_ArrayId) player->displayPageArray, (Int32) sizeof (struct CAPPRES_DRIVER_PAGE_Tag), (Int32) 3);
    if(errorCWB != CWB_SUCCESS)
    {
      CAPPRES_MAGZINE_PRINT_E(("Can't initialize displayPageArray"));
      return 0;
    }
#ifdef MH_CORE_4_0_TTXT
    g_idp_player_ready = true;
#endif
    player->subDisplayTimerId = SYSTEMALARM_HANDLE_ILLEGAL;

  }

  /* Initialisation terminee correctement */
  /* Initialisation successfully completed */
  return(1);
    
}

/* ==============================================================================================================
    ROLE    :   quitte l'application teletext (executee une seule fois)
                  Reponse au message END_ONCE
    ROLE    :   quit teletext application(executed only once)
                  Response to message END_ONCE
============================================================================================================== */
void N_TTX_QuitTELETEXT_TYPE(IDP_Player player)
{
  CAPPRES_Event    event;


  event.type = CAPPRES_MAG_EVENT_SUB_ALARM_CANCEL;
  event.data = player;
  (void) CAPPRES_EVENTBUFFER_PostEvent(player->capDriver->eventBuffer,&event);
  (void) CWB_arrayDelete(player->displayPageArray);
#ifdef MH_CORE_4_0_TTXT
  g_idp_player_ready = false;
#endif

  /* Liberation Memoire */
  /* releasing Memory */
  ReleasePage(player);
  N_TLTNUM_QuitAlloc(player,1);
#ifndef MH_CORE_4_0_TTXT
 (void) DIAG_LOG_UnregisterTraceSegment(CAPPRES_MAGAZINE_segId);
#endif
}


/* NOUVELLE VERSION D'INIT */
/* NEW VERSION D'INIT */
#ifdef NON_BLOQUANT_8_30
/* ==============================================================================================================
    ROLE      : Initialise le mode teletext (executee a chaque entree en mode teletext, cad a chaque arrivee
                      sur un service avec du teletext)
    SORTIE  :   1 si OK, 0 sinon
    ROLE      : Initialise in the mode teletext (execute each time in mode teletext, each time you have service with
                teletext)
    SORTIE  :   1 if OK, 0 else
============================================================================================================== */
char N_TTX_InitTltnum(IDP_Player player,uint16_t  initial_page)
{
    unsigned short  i;

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("N_TTX_InitTltnum");

  /* Mode FULL TELETEXT_TYPE */
  player->N_TLTNUM_Sous_titre_seul = 2;

  /* Init des pages du cache (toutes les pages) */
  /* Initialisation of all page in the IDP cache */
  PrepareCache(player);

  /**********************/
  /* Other  Parameters  */
  /**********************/
  player->N_TLTNUM_curr_page                = NULL;
  player->N_TLTNUM_mode_teletexte           = MODE_TELETEXTE_OFF;
  player->N_TLTNUM_mode_subtitling          = TELETEXT_TYPE/*(TltxtType)NO_SUBTITLING_MODE*/;

  player->N_TLTNUM_t_TLTNbPageMemo          = (uint16_t)VALEUR_NOMBRE_PAGE_MEMORISEE;
  player->N_TLTNUM_t_TLTBeforeDispPage      = HOOK_t_TLTBeforeDispPage_INIT;

  player->N_TLTNUM_curr_page_number_entree  = (uint16_t)NO_PAGE;
  player->N_TLTNUM_curr_page_number_request = (uint16_t)NO_PAGE;
  player->N_TLTNUM_curr_page_number         = (uint16_t)NO_PAGE;
  player->N_TLTNUM_last_number_P1           = (uint16_t)NO_PAGE;
  player->N_TLTNUM_last_number_P2           = (uint16_t)NO_PAGE;
  player->N_TLTNUM_curr_souspage_number     = NO_SUBPAGE;
  player->N_TLTNUM_curr_page_flux           = (uint16_t)NO_PAGE;
  player->N_TLTNUM_curr_page_blinking       = 0;
    
  player->N_TLTNUM_en_attente_mode          = 0;

  player->N_TLTNUM_Nb_page_liste_fixe       = (uint16_t)0;
  player->N_TLTNUM_Nb_page_pile             = 0;
  player->N_TLTNUM_Premiere_page_liste_fixe = -1;
  player->N_TLTNUM_dessus_pile              = -1;
  player->N_TLTNUM_base_pile                = -1;
  player->N_TLTNUM_curr_request_tag         = (uint32_t)NO_TAG;

  player->N_TLTNUM_curr_page_blocs          = NULL;

  player->N_TLTNUM_transparent_mode         = 0;
  player->N_TLTNUM_conceal_mode             = 1;
  player->N_TLTNUM_halt_mode                = 0;
  player->N_TLTNUM_zoom_mode                = ZOOM_SIMPLE_HEIGHT;
  player->N_TLTNUM_en_saisie                = 0;
  player->displayUpdate                     =  false;
  /* effacement du  bandeau x0 */
  /* Erasing the header x0 */
    player->N_TLTNUM_HeaderInit_1             = 0;
    player->N_TLTNUM_HeaderInit_2             = 0;
    player->N_TLTNUM_packet_X0_Init           = 0;
    (void)memset(player->N_TLTNUM_ligne_0, (int)' ', NB_COLUMN_MAX * sizeof(char));

    /* Type de teletext */
    /* Type of teletext */
    player->N_TLTNUM_halt_mode = 0;
    for (i = (unsigned short)0 ; i < (unsigned short)NB_REQ_MAX ; i++)
    {
        player->N_TLTNUM_request_en_cours[i].page_no          = (unsigned short)NO_PAGE;
        player->N_TLTNUM_request_en_cours[i].request_tag    = (uint32_t)NO_TAG;
    }

    /* Lancement de l'acquisition */
    /* start of Acquisition */
    g_TTX_play(player);
#if 0
    /* On pose la requete X0 permanente */
    if (idp_tltxt_page_request((IDP_Player)player,(unsigned long)TAG_REQUETE_X0, (unsigned char)CAPMAG_REQUEST_PACKET, (unsigned short)NO_PAGE,  (unsigned short)X0_NOTIFICATION_FREQUENCY, (unsigned long)CAPMAG_PACKET_TYPE_0,(short) REQUETE_X0) != TLTXT_ERROR_NONE)
  { CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : Impossible de poser la requete X0 permanente\n\r")); }
#endif
    /* Lancement de l'acquisition du packet 8/30 pour connaitre la premiere page */
    /* starting to acquire the packet 8/30 to check the first page */
    /* SOMMAIRE = contents */
    player->N_TLTNUM_page_sommaire_number = (uint16_t)initial_page;/*(uint16_t)PAGE_SOMMAIRE_DEFAULT; */

#if 0
  if (idp_tltxt_page_request((IDP_Player)player,(unsigned long)TAG_REQUETE_X30, (unsigned char)CAPMAG_REQUEST_PACKET, (unsigned short)NO_PAGE,  (unsigned short)0, (unsigned long)CAPMAG_PACKET_TYPE_30, (short)REQUETE_AUTRE) == TLTXT_ERROR_NONE)
    {
        CAPPRES_MAGZINE_PRINT_I(("Attente de la trame 8/30 d'initialisation\n\r"));
    }
    else {CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : Impossible de poser la requete 8/30\n\r"));}
#endif
   
    /* Request le chargement de toutes les pages du tableau N_TLTNUM_t_TLTBeforeDispPage */
    /* Request for loading all the pages of N_TLTNUM_t_TLTBeforeDispPage */
    if (player->N_TLTNUM_Cache == NULL) {return(1);}
    player->N_TLTNUM_Premiere_page_liste_fixe = (int16_t)NMAX_CACHE - (int16_t)(player->N_TLTNUM_t_TLTNbPageMemo);
    player->N_TLTNUM_Nb_page_liste_fixe = (uint16_t)0;
    player->N_TLTNUM_curr_page_number_request = player->N_TLTNUM_t_TLTBeforeDispPage[0];

 #if 0
  /* Lance la requete pour les pages 'speciales' (les plus utilisees) */
  for (i = (unsigned short)0 ; i < (unsigned short)player->N_TLTNUM_t_TLTNbPageMemo ; i++)
    {
        if (!DemandePageAMemoriserSuivante(player))
        {
            CAPPRES_MAGZINE_PRINT_I(("Arret des pages a memoriser en %d\n\r", player->N_TLTNUM_Nb_page_liste_fixe));
            break;
        }
    }
#endif
  player->N_TLTNUM_Nb_page_pile = 0;
    player->N_TLTNUM_base_pile = player->N_TLTNUM_dessus_pile = player->N_TLTNUM_Premiere_page_liste_fixe - 1;
  
  /* Parametres d'affichage par defaut pour le Full-Page */
  /* Default Parameters for display when in full page mode   */
  player->N_TLTNUM_zoom_mode        = ZOOM_SIMPLE_HEIGHT;
    player->N_TLTNUM_transparent_mode = 0;


  /* ECRAN NOIR */
  /* Black screen */
  UpdateModeTransparent(player);
  /* Clear screen */
  Efface_OSD(player);
  
  return(1);

}
#endif /* NON_BLOQUANT_8_30 */

/* ==============================================================================================================
    ROLE    :   Quitte le mode teletext (executee a chaque sortie du mode teletext)
    ROLE    :   Quit in the teletext mode (execute each time when we exit in teletext mode)
============================================================================================================== */
void N_TTX_QuitTltnum(IDP_Player player)
{
  /* Plus d'affichage */
  /* disable the display  */
  /* Sous_titre_seul = subtitle only */
  player->N_TLTNUM_Sous_titre_seul = 0;
  player->N_TLTNUM_mode_teletexte = MODE_TELETEXTE_OFF;

#if 0
  {
        short   i;
      /* Stop les requests des pages en cours */
        for (i = 0 ; i < NB_REQ_MAX ; i++)
        if (player->N_TLTNUM_request_en_cours[i].request_tag != NO_TAG) my_O_SA_tltxt_clear_request(player,player->N_TLTNUM_request_en_cours[i].request_tag);
    
      /* Stop des timers de requetes */
    CAPPRES_MAGZINE_PRINT_I(("  END_FULL : Reset des TIMERS de requetes\n\r"));
  for (i = 0 ; i < NB_REQ_MAX ; i++)
    system_timer_stop(player->N_TLTNUM_request_en_cours[i].timer);
#endif
    /* Stop du driver (fonction Synchrone) */

    /* Stop the driver ( Synchronous function) */
    g_TTX_stop(player);
}


/* ==============================================================================================================
    ROLE      : Initialise in teletext subtitle mode : start the acquistion of the subtitle page
    Return  :   1 if OK, 0 else

    ROLE      : Initialise le mode soustitre teletext : Lance l'acquisition de la page de sous-titre
    SORTIE  :   1 si OK, 0 sinon
============================================================================================================== */
char N_TTX_Init_SUBTITLE_TYPE(IDP_Player player,long page_soustitre)
{
  unsigned short    i;

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("N_TTX_Init_SUBTITLE_TYPE");

  /* init soustitres */
  /* init subtitles */
  player->N_TLTNUM_Sous_titre_seul = 1;
  player->page_sous_titre_seul.page.header.magazine_number  = (uint8_t)0;
  CAPPRES_MAGZINE_PRINT_I(("Demande de la page de soustitre %d\n\r", page_soustitre));
 
  /* Type de teletext */
  /* Type of teletext */
  player->N_TLTNUM_halt_mode = 0;
  for (i = (unsigned short)0 ; i < (unsigned short)NB_REQ_MAX ; i++)
  {
    player->N_TLTNUM_request_en_cours[i].page_no      = (unsigned short)NO_PAGE;
    player->N_TLTNUM_request_en_cours[i].request_tag  = (uint32_t)NO_TAG;
  }

  /* Lancement de l'acquisition */
  /* start acquisition */
  g_TTX_play(player);

  /* Request le chargement de toutes les pages du tableau N_TLTNUM_t_TLTBeforeDispPage */
  /* Request for loading all pages in the  N_TLTNUM_t_TLTBeforeDispPage */
  if (player->N_TLTNUM_Cache == NULL) {return(0);}
  player->N_TLTNUM_Nb_page_liste_fixe = (uint16_t)0;
  player->N_TLTNUM_t_TLTBeforeDispPage = NULL;
  player->N_TLTNUM_curr_page_number_request = (uint16_t)NO_PAGE;

  player->N_TLTNUM_Nb_page_pile = 0;
  player->N_TLTNUM_base_pile = player->N_TLTNUM_dessus_pile = player->N_TLTNUM_Premiere_page_liste_fixe - 1;
  player->displayUpdate                     =  false;
  /* NON - On pose la requete X0 permanente */
  /* No sets of X0 permanent requests */ 
  /*
  if (idp_tltxt_page_request(player,TAG_REQUETE_X0, CAPMAG_REQUEST_PACKET, NO_PAGE,  0, CAPMAG_PACKET_TYPE_0, REQUETE_X0) != TLTXT_ERROR_NONE) { CAPPRES_MAGZINE_PRINT_I(("N-TLTNUM ERROR : Impossible de poser la requete X0 permanente\n\r")); }
  */  
  /* On pose la requete de la page soustitre demandee */
  /* Request the required subtitle page */
  if (idp_tltxt_page_request((IDP_Player)player,(unsigned long)++player->N_TLTNUM_curr_request_tag,(unsigned char) CAPMAG_REQUEST_PAGE_NUMBER, (unsigned short)page_soustitre, (unsigned short)0, (unsigned long)0, (short)REQUETE_PAGE_COURANTE) != TLTXT_ERROR_NONE)
  {
    CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : Impossible de poser la requete de page soustitre %d\n\r", page_soustitre));
  }
  else
  {
    player->N_TLTNUM_curr_page_number_request = (uint16_t)page_soustitre;
  }

  return(1);
}

/* ==============================================================================================================
    ROLE    :   Quitte le mode soustitre teletext : Stop l'acquisition de la page de sous-titre
    ROLE    :   Quit in teletext subtitle mode : Stop acquisition of subtitle pages
============================================================================================================== */
void N_TTX_Quit_SUBTITLE_TYPE(IDP_Player player)
{

  player->N_TLTNUM_Sous_titre_seul = 0;

    /* Stop le request de la page de sous-titre en cours */
    /* Stop request for the current subtitle page */
  (void)my_O_SA_tltxt_clear_request(player,player->N_TLTNUM_request_en_cours[REQUETE_PAGE_COURANTE].request_tag);
    
    /* Stop du driver (fonction Synchrone) */
    /* Stop the driver ( Synchronous function) */
    g_TTX_stop(player);


}


/***********************************************************************************************************************************************/
/***********************************************************************************************************************************************/
/********                                                       Divers                                                                  ********/
/***********************************************************************************************************************************************/
/***********************************************************************************************************************************************/



/* ==============================================================================================================
    ROLE      : Change la langue courante de la fonte G0
    ENTREE  :   indice de la langue (de FRENCH a CZECH_SLOVAK)
    ROLE      : Change the current language from the G0 chanracter set
    inputs  :   index of the language (from  FRENCH to CZECH_SLOVAK)
============================================================================================================== */
void ChangeLangue(IDP_Player player,short langue)
{
    unsigned long   i, nb_octet_caractere, offset_langue;

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("ChangeLangue");
  
    /* Test */
    if ((langue < FRENCH) || (langue > HEBREW))
    {
        CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM Error : Langue %d INCONNU\n\r", langue));
        langue = DEFAULT_LANGUAGE;
    }

    /* Modif. du tableau de la fonte G0 */
    /* change the array for the G0 character set */
    nb_octet_caractere = HAUTEUR_FONTES * sizeof(unsigned short);
    offset_langue = player->N_TLTNUM_language_offsets[langue] * HAUTEUR_FONTES;
    for (i = (unsigned long)0 ; i < (unsigned long)NB_SPECIAL_CHARACTERS ; i++)
        {(void)memcpy(&(g0[N_TLTNUM_special_characters_array[i] * HAUTEUR_FONTES]), &(g0[offset_langue + (i * HAUTEUR_FONTES)]), (size_t)nb_octet_caractere);}

  /* Copie des 32 caracteres 0x40 a 0x5F de la fonte g0 vers les fontes g1 et g1_s */
  /* Copies the 32 caracteres from 0x40 to 0x5F of g0 character set to g1 and g1_s character sets*/
    (void)memcpy(&(g1[(0x40 - CARACTERE_DEBUT_FONTES) * HAUTEUR_FONTES]), &(g0[(0x40 - CARACTERE_DEBUT_FONTES) * HAUTEUR_FONTES]), (size_t)(32 * nb_octet_caractere));
    (void)memcpy(&(g1_s[(0x40 - CARACTERE_DEBUT_FONTES) * HAUTEUR_FONTES]), &(g0[(0x40 - CARACTERE_DEBUT_FONTES) * HAUTEUR_FONTES]), (size_t)(32 * nb_octet_caractere));
  

}

/* ==============================================================================================================
    ROLE          : Attente blocante de la trame 8/30
    ATTENTION   :   Tout message de classe OPTV_EXTERNAL_CLASS intercepte pendant cette attente est consomme et detruit
    ROLE          : waiting until we receive 8/30 packets
    ATTENTION   :   Each message from OPTV_EXTERNAL_CLASS class during the waiting state, processing and deletion will be done

============================================================================================================== */
char AttenteReponseBlocante(IDP_Player player)
{
#if 0

  optv_message  loc_msg;
    time_o          time,time_ref;
    long            timeout_time;

    /* Calcul du Time-Out */
    o_time_get(&time);
  time_ref = time;
    timeout_time = time.standard + 2; /* + 2 -> 2s d'attente pour le packet 8/30 */
    
    /* Boucle d'attente */
    while (1)
    {
        /* Attente d'un message */
        if (user_queue_extract_message(&loc_msg, OPTV_EXTERNAL_CLASS) == GOOD)
        {
            if (loc_msg.type == MSG_TYPE_TLTXT_NEW_PACKET)
            {
                /* Trame 8/30 */
                if (loc_msg.info.l[1] == CAPMAG_PACKET_TYPE_30)
                {
                    /* Page sommaire */
                    g_TTX_get_data(PACKET_8_30, loc_msg.info.l[0], (uint32_t *)(&N_TLTNUM_curr_packet_8_30));
                    N_TLTNUM_page_sommaire_number = GetFirstPageNumber(&N_TLTNUM_curr_packet_8_30);
              o_time_get(&time);
                    CAPPRES_MAGZINE_PRINT_I(("\nLE PAQUET 8/30 A MIS %d SECONDES A ARRIVER\n",time.standard - time_ref.standard));
                    return(1);
                }
                else
                    CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM : ERROR 1\n\r"));
            }
            else
                CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM : ERROR 2\n\r"));
        }

        /* Le time-out doit-il etre declenche ? */
        o_time_get(&time);
        if (time.standard > timeout_time) break;
    }
#endif
    return(0);
}

/* ==============================================================================================================
    ROLE    :   Trace des requests en cours
    RMQ     :   Cette fonction peut etre supprimee en version finale
    ROLE    :   display current requests
    RMQ     :   this function can't be used for final version
============================================================================================================== */
#if 0
static void AfficheRequest(IDP_Player player,char *s)
{
    long    i;

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("AfficheRequest");
  
    CAPPRES_MAGZINE_PRINT_I(("-----------------------------------------------------\n\r"));
    CAPPRES_MAGZINE_PRINT_I(("            REQUEST EN ATTENTE : %s\n\r", s));
    CAPPRES_MAGZINE_PRINT_I(("-----------------------------------------------------\n\r"));
    for (i = 0 ; i < NB_REQ_MAX ; i++)
    {
        switch(i)
        {
            case REQUETE_PAGE_COURANTE  : CAPPRES_MAGZINE_PRINT_I(("1 - REQUETE_PAGE_COURANTE :")); break;
            case REQUETE_X0                   : CAPPRES_MAGZINE_PRINT_I(("2 - REQUETE_X0            :"));   break;
            case REQUETE_AUTRE              : CAPPRES_MAGZINE_PRINT_I(("3 - REQUETE_AUTRE (1)     :")); break;
            case REQUETE_AUTRE_2            : CAPPRES_MAGZINE_PRINT_I(("4 - REQUETE_AUTRE (2)     :")); break;
            case REQUETE_AUTRE_3            : CAPPRES_MAGZINE_PRINT_I(("5 - REQUETE_AUTRE (3)     :")); break;
        }
        CAPPRES_MAGZINE_PRINT_I(("page %d, tag %d\n\r", player->N_TLTNUM_request_en_cours[i].page_no, player->N_TLTNUM_request_en_cours[i].request_tag));
    }
    CAPPRES_MAGZINE_PRINT_I(("-----------------------------------------------------\n\r"));
}
#endif

/* ==============================================================================================================
    ROLE    :   Surcharge de g_TTX_setRequest()
    ROLE    :   overrides g_TTX_setRequest()
============================================================================================================== */
TE_TLTXT_return_value idp_tltxt_page_request(IDP_Player player,unsigned long request_tag, unsigned char request_flags, unsigned short page_number,  unsigned short page_subcode, unsigned long packet_mask, short ind)
{
    TE_TLTXT_return_value   ret;
  uint8_t                centaines       = (uint8_t)((uint16_t)page_number / (uint16_t)100),
                        dizaines_unites = (uint8_t)((uint16_t)page_number % (uint16_t)100);
  int                   type  = PAGE;

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("idp_tltxt_page_request");

  switch (ind)
    {
        case REQUETE_PAGE_COURANTE  :
                                        CAPPRES_MAGZINE_PRINT_I((">> REQUEST : %d, %d, %d, tag = %d (PAGE_COURANTE)\n\r", centaines, dizaines_unites, page_subcode, request_tag));
                                        if (player->N_TLTNUM_request_en_cours[REQUETE_PAGE_COURANTE].request_tag != (uint32_t)NO_TAG)
                                        {
                                            CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : une demande de page courante existe deja (%d, %d)\n\r", request_tag, page_number));
                                            return(TLTXT_ERROR_OCCURED);
                                        }
                      /* Test de validite de no de page (par securite) */

                      /* check of the proper page number ( safe check)  */
                      if ((page_number < (unsigned short)FIRST_POSSIBLE_PAGE_NUMBER) || (page_number > (unsigned short)LAST_POSSIBLE_PAGE_NUMBER))
                      {     
                          CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : Le numero de page '%d' n'est pas compris entre %d et %d\n\r", page_number, FIRST_POSSIBLE_PAGE_NUMBER, LAST_POSSIBLE_PAGE_NUMBER));
                      return(TLTXT_ERROR_OCCURED);
                    }
                                        break;
        case REQUETE_X0                   :
                                        CAPPRES_MAGZINE_PRINT_I((">> REQUEST X0\n\r"));
                                        if (player->N_TLTNUM_request_en_cours[REQUETE_X0].request_tag != (uint32_t)NO_TAG)
                                        {
                                            CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : une demande de trame X0 existe deja (%d)\n\r", request_tag));
                                            return(TLTXT_ERROR_OCCURED);
                                        }
                                        type=PACKET_0 ;
                                        break;
        case REQUETE_AUTRE              :
                                        CAPPRES_MAGZINE_PRINT_I((">> REQUEST : %d, %d, %d (AUTRE)\n\r", page_number, page_subcode, request_tag));
                                        if ((page_number != (unsigned short)NO_PAGE) && ((player->N_TLTNUM_request_en_cours[REQUETE_AUTRE].page_no == (unsigned short)page_number) || (player->N_TLTNUM_request_en_cours[REQUETE_AUTRE_2].page_no == (unsigned short)page_number)
                    || (player->N_TLTNUM_request_en_cours[REQUETE_AUTRE_3].page_no == page_number)))
                                        {
                                            CAPPRES_MAGZINE_PRINT_I(("N-TLTNUM : requete page %d deja pendante\n\r", page_number));
                                            return(TLTXT_ERROR_NONE);
                                        }
                                        if ((player->N_TLTNUM_request_en_cours[REQUETE_AUTRE].request_tag != (uint32_t)NO_TAG) && (player->N_TLTNUM_request_en_cours[REQUETE_AUTRE_2].request_tag != (uint32_t)NO_TAG) && (player->N_TLTNUM_request_en_cours[REQUETE_AUTRE_3].request_tag != (uint32_t)NO_TAG))
                                        {
                                            CAPPRES_MAGZINE_PRINT_I(("N-TLTNUM : toutes requetes utilisees (%d, %d)\n\r", request_tag, page_number));
                                            return(TLTXT_ERROR_OCCURED);
                                        }
                                        break;
    }

    if ((ind == REQUETE_AUTRE) && (player->N_TLTNUM_request_en_cours[REQUETE_AUTRE].request_tag != (uint32_t)NO_TAG))
    {
        if (player->N_TLTNUM_request_en_cours[REQUETE_AUTRE_2].request_tag == (uint32_t)NO_TAG)
            {ind = REQUETE_AUTRE_2;}
        else
            {ind = REQUETE_AUTRE_3;}
    }

    player->N_TLTNUM_request_en_cours[ind].page_no        = page_number;
    player->N_TLTNUM_request_en_cours[ind].request_tag  = request_tag;

  /* Pour le driver, le magazine 8 est le magazine 0 */
  /*if (centaines == (uint8_t)8) {centaines = (uint8_t)0;}*/

    ret = g_TTX_setRequest(player,request_tag, request_flags, centaines, dizaines_unites, (uint16_t) page_subcode, packet_mask,type);
    if (ret != TLTXT_ERROR_NONE)
    {CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : Le driver refuse la demande de page %d, %d\n\r", page_number, request_tag));}
    /*else*/
        /* Lancement d'un timer (sauf requete X0) */
    /*if (ind != REQUETE_X0) system_timer_start(N_TLTNUM_request_en_cours[ind].timer, N_TLTNUM_time_out_request);  */
/*  AfficheRequest ( "LISTE DES REQUETES DRIVER (apres SetRequest)" );*/
    return(ret);
}

/* ==============================================================================================================
    ROLE    :   Surcharge de g_TTX_clearRequest()
    ROLE    :   overrides g_TTX_clearRequest()
============================================================================================================== */
TE_TLTXT_return_value my_O_SA_tltxt_clear_request(IDP_Player player,uint32_t tag)
{
    short                   i;
    TE_TLTXT_return_value   ret;

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("my_O_SA_tltxt_clear_request");
  
  for (i = 0 ; i < NB_REQ_MAX ; i++)
        {if (player->N_TLTNUM_request_en_cours[i].request_tag == tag)
        {
            CAPPRES_MAGZINE_PRINT_I((">>>>>>>>>>>>>>>CLEAR : %d, %d\n\r", tag, player->N_TLTNUM_request_en_cours[i].page_no));
      ret = g_TTX_clearRequest(player,tag);
      if (ret != TLTXT_ERROR_NONE) { CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : Le driver refuse la demande de clear %d\n\r", tag)); }
            player->N_TLTNUM_request_en_cours[i].page_no        = (unsigned short)NO_PAGE;
            player->N_TLTNUM_request_en_cours[i].request_tag    = (uint32_t)NO_TAG;
            if (tag == (uint32_t)TAG_REQUETE_X30) {return(TLTXT_ERROR_NONE);}       /* Pas de message pour la trame 8/30 */
/*      AfficheRequest ( "LISTE DES REQUETES DRIVER (apres ClearRequest)" );*/
      return(ret);
        }}
    CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : Clear impossible : request de tag %d inconnu\n\r", tag));
    return(TLTXT_ERROR_NONE);
}

/* ==============================================================================================================
    ROLE    :   Supprime une demande de page a partir du numero de page (si une telle demande est en cours) sauf pour la page courante.
    ROLE    :   clear the requests using the page number (if this page is currently processed ) except for current page request
============================================================================================================== */
static TE_TLTXT_return_value NTLTNUM_clear_request_page(IDP_Player player,unsigned short page_number)
{
    short   i;

    for (i = REQUETE_AUTRE ; i < NB_REQ_MAX ; i++)
        {
        if (player->N_TLTNUM_request_en_cours[i].page_no == page_number)
        {
            return(my_O_SA_tltxt_clear_request(player,player->N_TLTNUM_request_en_cours[i].request_tag));
        }
        }
    return(TLTXT_ERROR_NONE);
}

/* ==============================================================================================================
    ROLE    :  Gestion du buffer apres reception d'une page. Arrete le request si necessaire
    ROLE    :  process of IDP buffer after page reception,. It stops the request if necessary.
============================================================================================================== */
#if 0
static void PageRecue(IDP_Player player,uint32_t tag)
{
    short   i;

    CAPPRES_MAGZINE_PRINT_FN_DECLARE("PageRecue");
    
    /* Traitement de la page recue */
    /*CAPPRES_MAGZINE_PRINT_I(("PAGE RECUE : %d \n\r", tag));*/
    for (i = 0 ; i < NB_REQ_MAX ; i++)
        {if ((player->N_TLTNUM_request_en_cours[i].request_tag == tag) && (i >= REQUETE_AUTRE))
    {  
      CAPPRES_MAGZINE_PRINT_I(("PAGE RECUE DE REQUEST AUTRE (tag = %d)\n\r", player->N_TLTNUM_request_en_cours[i].request_tag));
      my_O_SA_tltxt_clear_request(player,tag);
      
      #if 0
      /* Seulement en mode Full teletext */
      if (( player->N_TLTNUM_Sous_titre_seul == 2) && (player->N_TLTNUM_mode_subtitling == TELETEXT_TYPE))
      {
        /* Demande de page en attente ou de P+1, P+2 */
          DemandePagePrechargeeSuivante(player);
      }
      #endif
    }
}
}
#endif
/* ==============================================================================================================
    ROLE    :   Efface l'OSD
    ROLE    :   clean OSD
============================================================================================================== */
static void N_TLTNUM_EffaceOSDteletext(IDP_Player player)
{
    /* Efface l'OSD */
    Nettoie_OSD(player);

}

/* ==============================================================================================================
    ROLE    :   Gestion du mode transparent
    ROLE    :   process transparent mode
============================================================================================================== */
void UpdateModeTransparent(IDP_Player player)
{
    /* Couleur du fond */
	player->N_TLTNUM_background_fill       = (player->N_TLTNUM_transparent_mode || (player->N_TLTNUM_mode_subtitling == SUBTITLE_TYPE)|| (player->N_TLTNUM_mode_subtitling == FLASH_TYPE)) ? ((uint32_t)TRANSPARENT) : ((uint32_t)IDP_BLACK);
    player->N_TLTNUM_background_fill_motif = MOTIF(player->N_TLTNUM_background_fill);
}


/* ==============================================================================================================
    ROLE    :   Initialisation du header
    ROLE    :   header Initialisation
============================================================================================================== */
/* display header intialisation */
static void AfficheHeader_Init(IDP_Player player)
{
  CAPPRES_MAGZINE_PRINT_FN_DECLARE("AfficheHeader_Init");
  
  /* Premiere partie */
    if (!player->N_TLTNUM_HeaderInit_1)
    {
        if (player->N_TLTNUM_curr_page_number_request != (uint16_t)NO_PAGE)
        {
            snprintf(player->N_TLTNUM_new_page_string,(NOMBRE_CARACTERE_NO_PAGE + 1), "%c%03d    ", (player->N_TLTNUM_halt_mode) ? CARACTERE_MODE_HALT : CARACTERE_MODE_NORMAL, player->N_TLTNUM_curr_page_number_request);
            (void)memcpy(player->N_TLTNUM_ligne_0, player->N_TLTNUM_new_page_string, NOMBRE_CARACTERE_HORLOGE * sizeof(char));
            CLA_tltxt_packet_X0_decode(player);
            player->N_TLTNUM_HeaderInit_1 = 1;
      CAPPRES_MAGZINE_PRINT_I(("  AfficheHeader_Init(main)- 1 : P%d (N_TLTNUM_curr_page_number_request)\n\r", player->N_TLTNUM_curr_page_number_request));
        }
        else if (player->N_TLTNUM_curr_page_number != (uint16_t)NO_PAGE)
        {
            snprintf(player->N_TLTNUM_new_page_string,(NOMBRE_CARACTERE_NO_PAGE + 1), "%c%03d    ", (player->N_TLTNUM_halt_mode) ? CARACTERE_MODE_HALT : CARACTERE_MODE_NORMAL, player->N_TLTNUM_curr_page_number);
            (void)memcpy(player->N_TLTNUM_ligne_0, player->N_TLTNUM_new_page_string, NOMBRE_CARACTERE_HORLOGE * sizeof(char));
            CLA_tltxt_packet_X0_decode(player);
            player->N_TLTNUM_HeaderInit_1 = 1;
      CAPPRES_MAGZINE_PRINT_I(("  AfficheHeader_Init(main)- 1 : P%d (N_TLTNUM_curr_page_number)\n\r", player->N_TLTNUM_curr_page_number));
    }else{/*faire plaisir à MISRA*/}
    CAPPRES_MAGZINE_PRINT_I(("  AfficheHeader_Init(main)- N_TLTNUM_HeaderInit_1 non realise : X0 -> '%s'\n\r", player->N_TLTNUM_new_page_string));
    }

    /* 2ieme et 3ieme partie */
    if (!player->N_TLTNUM_HeaderInit_2)
    {
        if (player->N_TLTNUM_packet_X0_Init)
        {
            if (player->N_TLTNUM_curr_page_flux != NO_PAGE)
            {
                /* On met les 32 caracteres du header */
            (void)memcpy(&(player->N_TLTNUM_ligne_0[BASE_HEADER_DANS_LIGNE_0]), player->N_TLTNUM_curr_packet_X0.header.header_data, TAILLE_HEADER_DATA * sizeof(char));
            }
            else
            {
                /* On met seulement les 8 derniers caracteres du header (header de page 1FF, 2FF, ...) */
                (void)memcpy(&(player->N_TLTNUM_ligne_0[NB_COLUMN_MAX - NOMBRE_CARACTERE_HORLOGE]), &(player->N_TLTNUM_curr_packet_X0.header.header_data[TAILLE_HEADER_DATA - NOMBRE_CARACTERE_HORLOGE]), NOMBRE_CARACTERE_HORLOGE * sizeof(char));
            }
            /* memcpy(&(player->N_TLTNUM_ligne_0[BASE_HEADER_DANS_LIGNE_0]), player->N_TLTNUM_curr_packet_X0.header.header_data, TAILLE_HEADER_DATA * sizeof(char)); */
            CLA_tltxt_packet_X0_decode(player);
            player->N_TLTNUM_HeaderInit_2 = 1;
        }
        else if (player->N_TLTNUM_curr_page != NULL)
        {
            /* On met les 32 caracteres du header de la page */
            (void)memcpy(&(player->N_TLTNUM_ligne_0[BASE_HEADER_DANS_LIGNE_0]), player->N_TLTNUM_curr_page->page.header.header_data, TAILLE_HEADER_DATA * sizeof(char));
            CLA_tltxt_packet_X0_decode(player);
            player->N_TLTNUM_HeaderInit_2 = 1;
        }else{/*Faire plaisir à MISRA*/}
    }
}

/* ==============================================================================================================
    ROLE    :   Affichage du header sur reception d'une trame X0
    ROLE    :   display of the header when X0 is received
============================================================================================================== */
/* display header reception*/
static void AfficheHeader_Reception_X0(IDP_Player player)
{
    char Temp_N_TLTNUM_ligne_0[NB_COLUMN_MAX];

    /* Init */
    if((!player->N_TLTNUM_HeaderInit_1)||(!player->N_TLTNUM_HeaderInit_2))
    {
        AfficheHeader_Init(player);
    }

    /* Mise a jour utile ? */
    if (player->N_TLTNUM_mode_teletexte != MODE_TELETEXTE_AFFICHAGE)
    {
        return;
    }

    /* Handle bit C9 and C7 */
    /* This is done for CQ674195, For the ttx magazines which has valid page, when the page number 0xFF is transmitted
    with the C7 control bit not set, ttx magazine clock should be updated(whether the control bit C9 is set or not) */	
    if (((player->N_TLTNUM_curr_packet_X0.header.page_number != 0xff) && 
		(((player->N_TLTNUM_curr_packet_X0.header.control_flags) & (uint16_t)0x00140) != (uint16_t)0)) || 
		(((player->N_TLTNUM_curr_packet_X0.header.control_flags) & (uint16_t)0x00040) != (uint16_t)0))
    {
        return;
    }
  
    if ((player->N_TLTNUM_curr_page_number_request == player->N_TLTNUM_curr_page_number) &&  ((player->N_TLTNUM_mode_subtitling == SUBTITLE_TYPE)|| (player->N_TLTNUM_mode_subtitling == FLASH_TYPE)))
    {
        return;
    }

    if( 0 == memcmp(&(player->N_TLTNUM_ligne_0[NOMBRE_CARACTERE_HORLOGE]), &(player->N_TLTNUM_curr_packet_X0.header.header_data), TAILLE_HEADER_DATA ))
    {
        /*printf("No header update1 AfficheHeader_Reception_X0\n"); */
        return;
    }

    (void)memcpy(&(Temp_N_TLTNUM_ligne_0), player->N_TLTNUM_ligne_0, NB_COLUMN_MAX * sizeof(char));
  
    if ( player->N_TLTNUM_halt_mode)
    {
        goto Copy_Horloge;
    }

    if (player->N_TLTNUM_curr_packet_X0.header.page_number==0xff)
    {
        goto Copy_Horloge;  
    }


    if (player->N_TLTNUM_en_attente_mode)
    {
        if (player->N_TLTNUM_curr_page_flux != (uint16_t)NO_PAGE)
        {
            /* On met les 32 caracteres du header */
            if( 0 != memcmp(&(player->N_TLTNUM_ligne_0[NB_COLUMN_MAX - NOMBRE_CARACTERE_HORLOGE]), &(player->N_TLTNUM_curr_packet_X0.header.header_data[TAILLE_HEADER_DATA - NOMBRE_CARACTERE_HORLOGE]), NOMBRE_CARACTERE_HORLOGE ))
            {
                (void)memcpy(&(player->N_TLTNUM_ligne_0[BASE_HEADER_DANS_LIGNE_0]), player->N_TLTNUM_curr_packet_X0.header.header_data, TAILLE_HEADER_DATA * sizeof(char));
            }
            else
            {
                (void)memcpy(&(player->N_TLTNUM_ligne_0[BASE_HEADER_DANS_LIGNE_0]), player->N_TLTNUM_curr_packet_X0.header.header_data, (TAILLE_HEADER_DATA - NOMBRE_CARACTERE_HORLOGE) * sizeof(char));
            }

            goto Exit;
        }
        else
        {
            /* On met seulement les 8 derniers caracteres du header (header de page 1FF, 2FF, ...) */
            goto Copy_Horloge;
        }
    }
    else
    {
        /* On met seulement les 8 derniers caracteres du header */
        goto Copy_Horloge;
    }

Copy_Horloge:
    if( 0 != memcmp(&(player->N_TLTNUM_ligne_0[NB_COLUMN_MAX - NOMBRE_CARACTERE_HORLOGE]), &(player->N_TLTNUM_curr_packet_X0.header.header_data[TAILLE_HEADER_DATA - NOMBRE_CARACTERE_HORLOGE]), NOMBRE_CARACTERE_HORLOGE ))
    {
        (void)memcpy(&(player->N_TLTNUM_ligne_0[NB_COLUMN_MAX - NOMBRE_CARACTERE_HORLOGE]), &(player->N_TLTNUM_curr_packet_X0.header.header_data[TAILLE_HEADER_DATA - NOMBRE_CARACTERE_HORLOGE]), NOMBRE_CARACTERE_HORLOGE  * sizeof(char));
    }
    else {return;}
Exit:
    /* Affichage si utile */
    if( 0 == memcmp(&(player->N_TLTNUM_ligne_0), &(Temp_N_TLTNUM_ligne_0), NB_COLUMN_MAX ))
    {
        /*printf("No header update2 AfficheHeader_Reception_X0\n"); */
        return;
    }

    if (player->N_TLTNUM_Sous_titre_seul == 2)
    {
        /*printf("%s AfficheHeader_Reception_X0\n",player->N_TLTNUM_ligne_0);*/
        CLA_tltxt_packet_X0_decode(player);
    }
}
/* ==============================================================================================================
    ROLE    :   Affichage du header sur reception d'un ordre "CAPPRES_MAGZINE_PRINT_I(" en provenance du HOOK
    ROLE    :  Display header when request for header display is received
============================================================================================================== */
#if 0
static void AfficheHeader_printf(IDP_Player player)
{
    CAPPRES_MAGZINE_PRINT_FN_DECLARE("AfficheHeader_printf");

    /* Init */
    AfficheHeader_Init(player);

    /* Mise a jour utile ? */
    if (player->N_TLTNUM_mode_teletexte != MODE_TELETEXTE_AFFICHAGE) {return;}

    CAPPRES_MAGZINE_PRINT_I(("  AfficheHeader_printf((main) : X0 -> '%s'\n\r", player->N_TLTNUM_last_printf_string));

    /* On met seulement les 8 premiers caracteres du CAPPRES_MAGZINE_PRINT_I( */
    (void)memcpy(player->N_TLTNUM_ligne_0, player->N_TLTNUM_last_printf_string, NOMBRE_CARACTERE_HORLOGE * sizeof(char));

    /* Affichage si utile */
    if (player->N_TLTNUM_Sous_titre_seul == 2) {CLA_tltxt_packet_X0_decode(player);}
}
#endif
/* ==============================================================================================================
    ROLE    :   Affichage du header sur demande d'une page
    ROLE    :   Display of header when page is requested
============================================================================================================== */
/* display header request page */
static void AfficheHeader_DemandePage(IDP_Player player)
{
  CAPPRES_MAGZINE_PRINT_FN_DECLARE("AfficheHeader_DemandePage");

  /* Init */
    AfficheHeader_Init(player);

    /* Mise a jour utile ? */
    if (player->N_TLTNUM_mode_teletexte != MODE_TELETEXTE_AFFICHAGE) {return;}

  CAPPRES_MAGZINE_PRINT_I(("  AfficheHeader_DemandePage(main) : X0 -> '%s'\n\r", player->N_TLTNUM_new_page_string));

  /* On met seulement les 8 premiers caracteres du numero de page */
	(void)memcpy((void *)player->N_TLTNUM_ligne_0, (void *)player->N_TLTNUM_new_page_string, NOMBRE_CARACTERE_HORLOGE * sizeof(char));

    /* Affichage si utile */
    if (player->N_TLTNUM_Sous_titre_seul == 2) {CLA_tltxt_packet_X0_decode(player);}
}

/* ==============================================================================================================
    ROLE    :   Affichage du header sur modification du mode HALT
    ROLE    :   Display the header when page is in HALT mode
============================================================================================================== */
/* display header in halt mode */
static void AfficheHeader_ModeHalt(IDP_Player player)
{
    /* Init */
    AfficheHeader_Init(player);

    /* Mise a jour utile ? */
  if (player->N_TLTNUM_mode_teletexte != MODE_TELETEXTE_AFFICHAGE) {return;}

    /* On met le caractere correct */
    player->N_TLTNUM_ligne_0[0] = (player->N_TLTNUM_halt_mode) ? CARACTERE_MODE_HALT : CARACTERE_MODE_NORMAL;

    /* Affichage si utile */
  if (player->N_TLTNUM_Sous_titre_seul == 2) {CLA_tltxt_packet_X0_decode(player);}
}


/* ==============================================================================================================
    ROLE    :   Affiche la page courante (N_TLTNUM_curr_page)
   ROLE    :   Display current page (N_TLTNUM_curr_page)
============================================================================================================== */
/* Display page */
static void AffichePage(IDP_Player player,char force)
{
  char                                      Temp_N_TLTNUM_ligne_0[NB_COLUMN_MAX];
  
  CAPPRES_MAGZINE_PRINT_FN_DECLARE("AffichePage");

  /*CAPPRES_MAGZINE_PRINT_I(("  Fonction AffichePage (main)\n\r"));*/
    if (player->N_TLTNUM_curr_page != NULL)
    {
    if ((!force) && (player->N_TLTNUM_curr_page_number_request == (uint16_t)NO_PAGE))
    {
      return;
    }

    /* Memorise le No de page affiche */
    /* Magazine number 0 (from transmission) is used as magazine number 8 for 
       calculating currently selected page number */
    if(player->N_TLTNUM_curr_page->page.header.magazine_number == 0)
    {
        player->N_TLTNUM_curr_page_number = PAGE_800 + player->N_TLTNUM_curr_page->page.header.page_number;
    }
    else
    {
        player->N_TLTNUM_curr_page_number = (player->N_TLTNUM_curr_page->page.header.magazine_number * 100)
                                           + player->N_TLTNUM_curr_page->page.header.page_number;
    }
    player->N_TLTNUM_curr_souspage_number   =  player->N_TLTNUM_curr_page->page.header.page_subcode;
    CAPPRES_MAGZINE_PRINT_I(("************************ affiche page %d, ss-page %d ************************\n\r",
                             (player->N_TLTNUM_curr_page_number != NO_PAGE) ? player->N_TLTNUM_curr_page_number : -1 , player->N_TLTNUM_curr_souspage_number));

    /* Memorise que la page demandee a ete affichee */
    /* CAUTION!!! DO NOT set the below variable to NO_PAGE since page 
        seraching is supported and is rely on this variable */
    /* player->N_TLTNUM_curr_page_number_entree = (uint16_t)NO_PAGE; */
    player->N_TLTNUM_en_attente_mode = 0;

    if( 0 == memcmp(&(player->N_TLTNUM_ligne_0[NOMBRE_CARACTERE_HORLOGE]), &(player->N_TLTNUM_curr_page->page.header.header_data), TAILLE_HEADER_DATA ))
    {
      /*printf("No header update1 AffichePage\n"); */
      goto Page_Decode;
    }
    
    (void)memcpy(&Temp_N_TLTNUM_ligne_0, player->N_TLTNUM_ligne_0, NB_COLUMN_MAX * sizeof(char));

    /* Header si page teletext */
    /* Removed halt mode check under ULIVE00456652*/
    if ( player->N_TLTNUM_mode_subtitling != SUBTITLE_TYPE ) 
    {
      /* On met les 32 caracteres du header de la page dans le header d'affichage */
      if (((player->N_TLTNUM_curr_page->page.header.control_flags) & (uint16_t)0x00060) == (uint16_t)0) /*if C6,C7 don't display header*/
      {
        if( 0 > memcmp(&(player->N_TLTNUM_ligne_0[NB_COLUMN_MAX - NOMBRE_CARACTERE_HORLOGE]), &(player->N_TLTNUM_curr_page->page.header.header_data[TAILLE_HEADER_DATA - NOMBRE_CARACTERE_HORLOGE]), NOMBRE_CARACTERE_HORLOGE ))
          {
          (void)memcpy(&(player->N_TLTNUM_ligne_0[BASE_HEADER_DANS_LIGNE_0]), player->N_TLTNUM_curr_page->page.header.header_data, TAILLE_HEADER_DATA * sizeof(char));
        }
        else if (0 <= memcmp(&(player->N_TLTNUM_ligne_0[NB_COLUMN_MAX - NOMBRE_CARACTERE_HORLOGE]), &(player->N_TLTNUM_curr_page->page.header.header_data[TAILLE_HEADER_DATA - NOMBRE_CARACTERE_HORLOGE]), NOMBRE_CARACTERE_HORLOGE ))
        {
          (void)memcpy(&(player->N_TLTNUM_ligne_0[BASE_HEADER_DANS_LIGNE_0]), player->N_TLTNUM_curr_page->page.header.header_data, (TAILLE_HEADER_DATA - NOMBRE_CARACTERE_HORLOGE)* sizeof(char));
        }
        if( 0 == memcmp(&(player->N_TLTNUM_ligne_0), &(Temp_N_TLTNUM_ligne_0), NB_COLUMN_MAX ))
        {
        /*printf("No header update2 AffichePage\n"); */
        goto Page_Decode;
        }
        /*printf("%s AffichePage\n",player->N_TLTNUM_ligne_0); */
      CLA_tltxt_packet_X0_decode(player);
    }
    }
Page_Decode:
    /* Affiche la page */
    CLA_tltxt_page_decode(player,&(player->N_TLTNUM_curr_page->page));
  }
  else
  {
    Efface_OSD(player);
  }

}

/* ==============================================================================================================
    ROLE    :   Affiche une nouvelle page si necessaire
    ROLE    :   Display page if necessary
============================================================================================================== */
/*Display page if necessary*/
static void AffichePageSiNecessaire(IDP_Player player,unsigned short no_page, CAPPRES_DRIVER_page_data *ptr)
{
    
    if (player->N_TLTNUM_curr_page_number_request == (uint16_t)NO_PAGE) {return;}

    if (no_page == player->N_TLTNUM_curr_page_number_request)
    {
        player->N_TLTNUM_curr_page = ptr;
        if (player->N_TLTNUM_mode_teletexte == MODE_TELETEXTE_AFFICHAGE)
        {
            if (player->displayUpdate)
            {         
                UpdateModeTransparent(player);
                Efface_OSD(player);
                player->displayUpdate = false;
            }
            /* Lance l'affichage de la page */
            AffichePage(player,0);
        }   
    }

}

/* ==============================================================================================================
    ROLE    :   Demande la nouvelle page courante apres avoir stoppe un precedant request de page courante
    RMQ     :   Ne tient pas compte de l'eventuelle presence de la page dans le cache
    ROLE    :   Requests for new page after stopping the requests for the previous requests for current page
    RMQ     :   Dont check if page is already in cache

============================================================================================================== */
static char DemandePage(IDP_Player player,unsigned short no_page, char deja_affiche)
{
  CAPPRES_MAGZINE_PRINT_FN_DECLARE("DemandePage");
 
  if (full_trace)
  {CAPPRES_MAGZINE_PRINT_I(("************************   demande page %d   ************************\n\r", no_page));}

  if (no_page ==  player->N_TLTNUM_request_en_cours[REQUETE_PAGE_COURANTE].page_no)
  {
    if (!deja_affiche) {player->N_TLTNUM_en_attente_mode = 1;}
    player->N_TLTNUM_curr_page_number_request = no_page;

        /* Compteur de page */
        snprintf(player->N_TLTNUM_new_page_string,(NOMBRE_CARACTERE_NO_PAGE + 1), "%c%03d    ", (player->N_TLTNUM_halt_mode) ? CARACTERE_MODE_HALT : CARACTERE_MODE_NORMAL, player->N_TLTNUM_curr_page_number_request);
        AfficheHeader_DemandePage(player);

    return(1);
  }
  
    /* Stop le precedant request */
    if (player->N_TLTNUM_request_en_cours[REQUETE_PAGE_COURANTE].request_tag != (uint32_t)NO_TAG)
    {
        (void)my_O_SA_tltxt_clear_request(player,player->N_TLTNUM_request_en_cours[REQUETE_PAGE_COURANTE].request_tag);
    }
    /* Demande la page */
    if (idp_tltxt_page_request((IDP_Player)player,(unsigned long)++player->N_TLTNUM_curr_request_tag, (unsigned char)CAPMAG_REQUEST_PAGE_NUMBER, (unsigned short)no_page, (unsigned short)0,            (unsigned long)0, (short)REQUETE_PAGE_COURANTE) == TLTXT_ERROR_NONE)
    {

        /* Memorisation du tag */
        AjoutePageCache((IDP_Player)player,(short)no_page, (short)WAIT_SUBPAGE, (unsigned long)player->N_TLTNUM_curr_request_tag);
        if (!deja_affiche) {player->N_TLTNUM_en_attente_mode = 1;}
        player->N_TLTNUM_curr_page_number_request = no_page;

        /* Compteur de page */
        sprintf(player->N_TLTNUM_new_page_string, "%c%03d    ", (player->N_TLTNUM_halt_mode) ? CARACTERE_MODE_HALT : CARACTERE_MODE_NORMAL, player->N_TLTNUM_curr_page_number_request);
        AfficheHeader_DemandePage(player);

        return(1);
    }
    else
    {
        CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : g_TTX_setRequest(suite) retourne FAILED\n\r"));
        return(0);
    }
}
/* ==============================================================================================================
    ROLE    :   Demande la nouvelle page courante et l'affiche si presente dans le cache
    ROLE    :   Requests for new current page and display it if already present in cache
============================================================================================================== */
/* reequest page in cache */
static char DemandePageCache(IDP_Player player,unsigned short no_page)
{
    short   i;

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("DemandePageCache");
  
    /* Page demandee => memorisation & affichage */
  player->N_TLTNUM_curr_page_number_entree = no_page;
    if (no_page <= (unsigned short)899)
    {
        sprintf(player->N_TLTNUM_new_page_string, "%c%03d    ", (player->N_TLTNUM_halt_mode) ? CARACTERE_MODE_HALT : CARACTERE_MODE_NORMAL, player->N_TLTNUM_curr_page_number_entree);
        AfficheHeader_DemandePage(player);
    }

    /* Recherche dans le cache */
/*  if (N_TLTNUM_mode_subtitling != SUBTITLE_TYPE)*/
        for (i = 0 ; i < NMAX_CACHE ; i++)
        {
            if ((player->N_TLTNUM_Cache[i].page == (signed short)no_page) && (player->N_TLTNUM_Cache[i].ptr != NULL))
            {
            CAPPRES_MAGZINE_PRINT_I(("  DemandePageCache: La page courante demandee existe dans le cache en %d\n\r", i));
        
                /* Affichage si necessaire (on simule un request car la page est presente) */
                player->N_TLTNUM_curr_page_number_request = no_page;
                AffichePageSiNecessaire(player,no_page, player->N_TLTNUM_Cache[i].ptr);

                /* On demande la page pour la rafraichir */
                return(DemandePage(player,no_page, 1));
            }
        }

    /* On demande la page car elle n'a pas ete trouvee dans le cache */
    return(DemandePage(player,no_page, 0));
}

/* ==============================================================================================================
    ROLE      : Demande une nouvelle sous-page dans le cache (uniquement) et l'affiche
    ENTREE  :   no_page                 :   Numero page courante
                    no_souspage_courante    :   Numero sous-page courante
                    offset_souspage         :   +/-1 selon sous-page suivante/precedante

    ROLE      : Requests for sub page in the cache and display it
    ENTREE  :   no_page                 :   Current page number
                    no_souspage_courante    :   Current sub page number
                    offset_souspage         :   +/-1 Dependent on previous or next sub page

============================================================================================================== */
static void DemandeSousPageCache(IDP_Player player,unsigned short no_page, unsigned short no_souspage_courante, signed char offset_souspage)
{
    short   i, prec = -1, suiv = -1, first = -1, last = -1;
    bool from_main_cache = true;
    CAPPRES_DRIVER_page_data *page_data = NULL;
    uint16_t souspage = 0;

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("DemandeSousPageCache");
  
    /* Seulement pour le teletext */
  CAPPRES_MAGZINE_PRINT_I(("  DemandeSousPageCache : Page %d Ss-page %d\n\r", no_page, no_souspage_courante));
  
    /* Request for previous sub page */
    if(offset_souspage == -1)
    {
        if(no_souspage_courante == 0)
        {
            souspage = HIGHEST_DISPLAYABLE_SUB_PAGE;
        }
        else
        {
            souspage = no_souspage_courante - 1;
            /* If current displayed subpage is multiple of 0x10 then 
               displayable subpage to be requested will be multiple of 0x09 */
            if(no_souspage_courante%0x10 == 0)
            {
                souspage -= 6;
            }
        }
    }
    else    /* Request for next sub page */
    {
        souspage = no_souspage_courante + 1;
        /* If current displayed subpage is multiple of 0x09 then 
           displayable subpage to be requested will be multiple of 0x10 */
        if(no_souspage_courante%0x10 == 0x09)
        {
            souspage += 6;
        }
    }

    /* Check if requested subpage is present in Mini cache */
    for (i = 0 ; i < NMAX_CACHE ; i++)
    {
        if ((player->N_TLTNUM_Cache[i].page == (signed short)no_page)
         &&(player->N_TLTNUM_Cache[i].ptr != NULL)
         &&(souspage == (uint16_t)player->N_TLTNUM_Cache[i].subpage))
        {
            from_main_cache = false;
            break;
        }
    }

    /* If requested subpage is not present in Mini cache */
    if(from_main_cache == true)
    {
        if(offset_souspage == 1)
        {
            page_data = (CAPPRES_DRIVER_page_data *)CAPPRES_DRIVER_GetNextSubPageData(player->capDriver, no_page, souspage);
        }
        else
        {
            page_data = (CAPPRES_DRIVER_page_data *)CAPPRES_DRIVER_GetPrevSubPageData(player->capDriver, no_page, souspage);
        }

        /* If current displayed subpage is not equal to retrieved subpage */
        if((page_data != NULL)&&(page_data->page.header.page_subcode != no_souspage_courante))
        {
            player->N_TLTNUM_curr_page_number_request = no_page;
            AffichePageSiNecessaire(player,no_page, page_data);
            /* Update the mini cache with retrieved subpage from main cache */
            UpdatePageCache(player, page_data);
            return;
        }
    }

    for (i = 0 ; i < NMAX_CACHE ; i++)
    {
        if ((player->N_TLTNUM_Cache[i].page == (signed short)no_page) && (player->N_TLTNUM_Cache[i].ptr != NULL))
        {
            /* est-ce la courante, precedant ou suivant */
            souspage = (uint16_t)player->N_TLTNUM_Cache[i].subpage;
            if ((souspage < no_souspage_courante) && ((prec == -1) || (souspage > (uint16_t)player->N_TLTNUM_Cache[prec].subpage)))
              {prec = i;}
            else if ((souspage > no_souspage_courante) && ((suiv == -1) || (souspage < (uint16_t)player->N_TLTNUM_Cache[suiv].subpage)))
                {suiv = i;}else{/*MISRA Pleasure*/}
            if ((first == -1) || (souspage < (uint16_t)player->N_TLTNUM_Cache[first].subpage)) {first = i;}
            if ((last  == -1) || (souspage > (uint16_t)player->N_TLTNUM_Cache[last ].subpage)) {last = i;}
        }
    }
    if (prec == -1) {prec = last;}
    if (suiv == -1) {suiv = first;}


    /* Affichage */
    if (offset_souspage == -1)
    {
        /* Sous-page precedante */
        if (prec >= 0)
        {
            player->N_TLTNUM_curr_page_number_request = no_page;
            AffichePageSiNecessaire(player,no_page, player->N_TLTNUM_Cache[prec].ptr);
        }
    }
    else
    {
        /* Sous-page suivante */
        if (suiv >= 0)
        {
            player->N_TLTNUM_curr_page_number_request = no_page;
            AffichePageSiNecessaire(player,no_page, player->N_TLTNUM_Cache[suiv].ptr);
        }
    }
}


/* ==============================================================================================================
    ROLE    :   Preparation/Nettoyage du cache
    ROLE    :   prepare and clear the cache
============================================================================================================== */
void PrepareCache(IDP_Player player)
{
    short   i;

  /* Inutile en mode soustitre seuls */
  if (player->N_TLTNUM_Sous_titre_seul == 1) {return;}

    if (player->N_TLTNUM_Cache == NULL) {return;}

  /* Init des pages en memoire */
  for (i = 0; i < BUFFER_DE_PAGES; i++)
    {
        player->N_TLTNUM_MemoirePages_CTRL[i] = (uint8_t)0;
     (void)memset(&(player->N_TLTNUM_MemoirePages[i]), 0, sizeof(CAPPRES_DRIVER_page_data));
    }
  
  /* Reset du cache */
    for (i = 0 ; i < NMAX_CACHE ; i++)
    {
        /* On decale tout vers le haut */
        player->N_TLTNUM_Cache[i].request_tag = (unsigned long)NO_TAG;
        player->N_TLTNUM_Cache[i].page          = NO_PAGE;
        player->N_TLTNUM_Cache[i].subpage       = NO_SUBPAGE;
        player->N_TLTNUM_Cache[i].ptr             = NULL;
    }   

}

/* ==============================================================================================================
    ROLE    :   Libere une place dans la pile en decalant vers le bas SI NECESSAIRE
    ROLE    :   Free spcae in the stack by moving top to bottom if necessary
============================================================================================================== */
/* moving across the stack */
static void DecalePile(IDP_Player player)
{
    /* Seulement pour le teletext */
/*  if (N_TLTNUM_mode_subtitling == SUBTITLE_TYPE) return;*/
  /* Inutile en mode soustitre seuls */
  if (player->N_TLTNUM_Sous_titre_seul == 1) {return;}

    /* Seulement si la pile est pleine */
  if (player->N_TLTNUM_dessus_pile > 0) {return;}
    
  /* On desalloue la derniere page du cache (en bas de pile) qui sera supprimee */
    N_TLTNUM_DesallocPage(player,player->N_TLTNUM_Cache[player->N_TLTNUM_base_pile].ptr);
  
  /* On deplace toutes les pages du cache (sauf une) vers le bas */  
  (void)memmove(&(player->N_TLTNUM_Cache[1]), &(player->N_TLTNUM_Cache[0]), player->N_TLTNUM_base_pile * sizeof(PageCache));

    /* Liberation d'une place dans la pile */
  player->N_TLTNUM_Cache[0].request_tag                 = (unsigned long)NO_TAG;
    player->N_TLTNUM_Cache[0].page                            = NO_PAGE;
    player->N_TLTNUM_Cache[0].subpage                         = NO_SUBPAGE;
    player->N_TLTNUM_Cache[0].ptr                               = NULL;
    
  /* Mise a jour des indices de pile */
  player->N_TLTNUM_Nb_page_pile--;
    player->N_TLTNUM_dessus_pile = 1;
}

/* ==============================================================================================================
    ROLE    :   Empile un element dans la pile du cache
    ROLE    :   Adding elements in the stack
============================================================================================================== */
void Empile(IDP_Player player,short p, short s, CAPPRES_DRIVER_page_data *ptr, unsigned long tag)
{
  /* Inutile en mode soustitre seuls */
  if (player->N_TLTNUM_Sous_titre_seul == 1) {return;}
    /* Seulement pour le teletext */
    if ((ptr != NULL) && (GetTeletexteType(&(ptr->page)) == SUBTITLE_TYPE)) {return;}

    DecalePile(player);
    if (player->N_TLTNUM_Nb_page_pile > 0) {player->N_TLTNUM_dessus_pile--;}
    player->N_TLTNUM_Cache[player->N_TLTNUM_dessus_pile].request_tag = tag;
    player->N_TLTNUM_Cache[player->N_TLTNUM_dessus_pile].page        = p;
    player->N_TLTNUM_Cache[player->N_TLTNUM_dessus_pile].subpage     = s;
    N_TLTNUM_DesallocPage(player,player->N_TLTNUM_Cache[player->N_TLTNUM_dessus_pile].ptr);
    player->N_TLTNUM_Cache[player->N_TLTNUM_dessus_pile].ptr         = ptr;
    player->N_TLTNUM_Nb_page_pile++;
}

/* ==============================================================================================================
    ROLE    :   Ajoute une page dans le cache (Si cela est necessaire)
    ROLE    :   Adding the page in the cache if necessary
============================================================================================================== */
/* Adding page in the cache */
void AjoutePageCache(IDP_Player player,short page, short subpage, unsigned long request_tag)
{
    short               i;

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("AjoutePageCache");
  
    /* Seulement pour le teletext */
    if (player->N_TLTNUM_mode_subtitling == SUBTITLE_TYPE) {return;}
    
  /* Inutile en mode soustitre seuls */
  if (player->N_TLTNUM_Sous_titre_seul == 1) {return;}

    if (player->N_TLTNUM_Cache == NULL) {return;}
    CAPPRES_MAGZINE_PRINT_I(("AjoutePageCache(%d, %d, %d)\n\r", page, subpage, request_tag));

    /* On cherche la page (sans sous-page) dans la pile seulement et on ne fait rien */
    for (i = player->N_TLTNUM_dessus_pile ; i <= player->N_TLTNUM_base_pile ; i++)
    {
        if (player->N_TLTNUM_Cache[i].page == page)
        {
            return;
        }
    }

    /* Non present => mise dans la pile */
    Empile(player,page, subpage, NULL, request_tag);
}

/* ==============================================================================================================
    ROLE    :   Update l'etat du cache sur reception d'une page
    ROLE    :   Update the cache when page is received
============================================================================================================== */
char UpdatePageCache(IDP_Player player,CAPPRES_DRIVER_page_data *page)
{
    short   i, p, s;

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("UpdatePageCache");
  
  if (page == NULL){return(1);}
  /* Inutile en mode soustitre seuls */
  if (player->N_TLTNUM_Sous_titre_seul == 1) {return(1);}

   CAPPRES_MAGZINE_PRINT_I(("  Entree UpdatePageCache\n\r"));
    
    /* Seulement pour le teletext */
    if ((page != NULL) && (GetTeletexteType(&(page->page)) == SUBTITLE_TYPE)) {return(1);}

    p = (page->page.header.magazine_number * 100) + page->page.header.page_number;
    s = page->page.header.page_subcode;
    
        /* si la page est deja dans le cache/sous-page */
    CAPPRES_MAGZINE_PRINT_I(("        (page %d, ss-p %d) \n\r", p, s));
        for (i = 0 ; i < NMAX_CACHE ; i++)
    {
    if ((player->N_TLTNUM_Cache[i].page == p) && (player->N_TLTNUM_Cache[i].subpage == s))
            {
                /* Mise a jour */
                CAPPRES_MAGZINE_PRINT_I(("        ... (ALLOC) deja presente en %d du cache\n\r", i));
                N_TLTNUM_DesallocPage(player,player->N_TLTNUM_Cache[i].ptr);
                player->N_TLTNUM_Cache[i].ptr           = page;
                player->N_TLTNUM_Cache[i].request_tag   = (unsigned long)NO_TAG;
                return(1);
        }
 }
        /* sinon, on recherche cette page dans les pages/sous-pages en attente */
        for (i = 0 ; i < NMAX_CACHE ; i++)
    {
    if ((player->N_TLTNUM_Cache[i].page == p) && (player->N_TLTNUM_Cache[i].subpage == WAIT_SUBPAGE))
            {
                /* Mise a jour */
                CAPPRES_MAGZINE_PRINT_I(("        ... (ALLOC) PAGE en attente(%d)\n\r", i));
                N_TLTNUM_DesallocPage(player,player->N_TLTNUM_Cache[i].ptr);
                player->N_TLTNUM_Cache[i].ptr           = page;
                player->N_TLTNUM_Cache[i].request_tag   = (unsigned long)NO_TAG;
                player->N_TLTNUM_Cache[i].subpage       = s;
                return(1);
        }
 }
        
        /* sinon : on empile la sous-page */
        CAPPRES_MAGZINE_PRINT_I(("      (ALLOC) Empilage car on n'a pas la sous-page ! ...\n\r"));
        Empile(player,p, s, page, (unsigned long)NO_TAG);
        return(1);
}

/* ==============================================================================================================
    ROLE    :   Supprime une page du cache (pile seulement) avec liberation memoire
    RMQ     :   Supprime toutes les sous-pages de la page
    ROLE    :   Remove the page from the cache and freeing the memory
    RMQ     :   Removes all the sub pages of the page
============================================================================================================== */
/* remove page from cache */
void SupprimePageCache(IDP_Player player,short p)
{
    short   i;

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("SupprimePageCache");
  
    /* Seulement pour le teletext */
    if (player->N_TLTNUM_mode_subtitling == SUBTITLE_TYPE) {return;}
  /* Inutile en mode soustitre seuls */
  if (player->N_TLTNUM_Sous_titre_seul == 1) {return;}

    if (player->N_TLTNUM_Cache == NULL) {return;}
    CAPPRES_MAGZINE_PRINT_I(("??? : SupprimePageCache(%d)\n\r", p));
    CAPPRES_MAGZINE_PRINT_I(("Gestion pile Entrée SupprimePageCache : N_TLTNUM_dessus_pile(%d), N_TLTNUM_base_pile(%d) \n\r", player->N_TLTNUM_dessus_pile,player->N_TLTNUM_base_pile));
    CAPPRES_MAGZINE_PRINT_I(("SupprimePageCache : N_TLTNUM_Nb_page_pile(%d)) \n\r", player->N_TLTNUM_Nb_page_pile));

    /* Recherche dans le cache (pile seulement) */
    for (i = player->N_TLTNUM_dessus_pile ; i <= player->N_TLTNUM_base_pile ; i++)
        {if (player->N_TLTNUM_Cache[i].page == p)
        {
            /* On n'efface pas la page courante */
      if ( player->N_TLTNUM_Cache[i].ptr != player->N_TLTNUM_curr_page )
      {
        /* On decale tout vers le haut */
              CAPPRES_MAGZINE_PRINT_I(("  trouvee en %d\n\r", i));
              (void)memcpy(&(player->N_TLTNUM_Cache[player->N_TLTNUM_dessus_pile + 1]), &(player->N_TLTNUM_Cache[player->N_TLTNUM_dessus_pile]), (player->N_TLTNUM_dessus_pile - i) * sizeof(PageCache));
              player->N_TLTNUM_Cache[player->N_TLTNUM_dessus_pile].request_tag = (unsigned long)NO_TAG;
              player->N_TLTNUM_Cache[player->N_TLTNUM_dessus_pile].page      = NO_PAGE;
              player->N_TLTNUM_Cache[player->N_TLTNUM_dessus_pile].subpage   = NO_SUBPAGE;
              N_TLTNUM_DesallocPage(player,player->N_TLTNUM_Cache[player->N_TLTNUM_dessus_pile].ptr);
              player->N_TLTNUM_Cache[player->N_TLTNUM_dessus_pile].ptr       = NULL;
              player->N_TLTNUM_Nb_page_pile--;
          if (player->N_TLTNUM_Nb_page_pile != 0) {player->N_TLTNUM_dessus_pile++;}
        }
      else {CAPPRES_MAGZINE_PRINT_I(("   !!!! SupprimePageCachePage (position %d) = PAGE COURANTE non effacee\n\r", i));}
        }}
        CAPPRES_MAGZINE_PRINT_I(("Gestion pile Sortie SupprimePageCache : N_TLTNUM_dessus_pile(%d), N_TLTNUM_base_pile(%d) \n\r", player->N_TLTNUM_dessus_pile,player->N_TLTNUM_base_pile));
      CAPPRES_MAGZINE_PRINT_I(("Sortie SupprimePageCache : N_TLTNUM_Nb_page_pile(%d)) \n\r", player->N_TLTNUM_Nb_page_pile));

}



/***********************************************************************************************************************************************/
/***********************************************************************************************************************************************/
/********                                                       Demandes de pages                                                       ********/
/********                                                       Requests for pages                                                       ********/
/***********************************************************************************************************************************************/
/***********************************************************************************************************************************************/



/* ==============================================================================================================
    ROLE    :   Demande une page NON COURANTE (sauf cas exceptionnel) dans la liste des pages a memoriser
    ROLE    :   Requests for page which is not current page (except sometimes) 

============================================================================================================== */
/* request for next pages to be kept in memory
*/
char DemandePageAMemoriserSuivante(IDP_Player player)
{

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("DemandePageAMemoriserSuivante");

  CAPPRES_MAGZINE_PRINT_I(("  Pages a memoriser = %d sur %d\n\r", player->N_TLTNUM_Nb_page_liste_fixe, player->N_TLTNUM_t_TLTNbPageMemo));

    if (player->N_TLTNUM_Nb_page_liste_fixe >= player->N_TLTNUM_t_TLTNbPageMemo) {return(0);}

#ifndef NON_BLOQUANT_8_30
    if ((player->N_TLTNUM_Nb_page_liste_fixe > 0) && (player->N_TLTNUM_t_TLTBeforeDispPage[player->N_TLTNUM_Nb_page_liste_fixe] == player->N_TLTNUM_page_sommaire_number)) player->N_TLTNUM_Nb_page_liste_fixe++;
    if (player->N_TLTNUM_Nb_page_liste_fixe >= player->N_TLTNUM_t_TLTNbPageMemo) return(0);
#endif

    /* La page est elle presente dans le flux + REQUEST */
    if (idp_tltxt_page_request(player,(unsigned long)++player->N_TLTNUM_curr_request_tag, (unsigned char)CAPMAG_REQUEST_PAGE_NUMBER, (unsigned short)(player->N_TLTNUM_t_TLTBeforeDispPage[player->N_TLTNUM_Nb_page_liste_fixe]), (unsigned short)0,
  (unsigned long)0, (short)((player->N_TLTNUM_t_TLTBeforeDispPage[player->N_TLTNUM_Nb_page_liste_fixe] == player->N_TLTNUM_curr_page_number_request) ? REQUETE_PAGE_COURANTE : REQUETE_AUTRE)) == TLTXT_ERROR_NONE)
    {
        /* Page en attente de reception */
        player->N_TLTNUM_Cache[(uint16_t)player->N_TLTNUM_Premiere_page_liste_fixe + player->N_TLTNUM_Nb_page_liste_fixe].request_tag   = (unsigned long)player->N_TLTNUM_curr_request_tag;
        player->N_TLTNUM_Cache[(uint16_t)player->N_TLTNUM_Premiere_page_liste_fixe + player->N_TLTNUM_Nb_page_liste_fixe].page      = (short)player->N_TLTNUM_t_TLTBeforeDispPage[player->N_TLTNUM_Nb_page_liste_fixe];
        player->N_TLTNUM_Cache[(uint16_t)player->N_TLTNUM_Premiere_page_liste_fixe + player->N_TLTNUM_Nb_page_liste_fixe].subpage       = (short)WAIT_SUBPAGE;
        N_TLTNUM_DesallocPage(player,player->N_TLTNUM_Cache[(uint16_t)player->N_TLTNUM_Premiere_page_liste_fixe + player->N_TLTNUM_Nb_page_liste_fixe].ptr);
        player->N_TLTNUM_Cache[(uint16_t)player->N_TLTNUM_Premiere_page_liste_fixe + player->N_TLTNUM_Nb_page_liste_fixe].ptr           = NULL;
        player->N_TLTNUM_Nb_page_liste_fixe++;
        return(1);
    }
    else
        {return(0);}
}


/* ==============================================================================================================
    ROLE    :   Stop les eventuelles demande de pages (page courante + 1) ou (page courante + 2)
    ROLE    :   Stop the page requests (current page + 1) and (current page + 2)
============================================================================================================== */
/* stop request */
static void StopDemande_P1_P2(IDP_Player player)
{
    if (player->N_TLTNUM_last_number_P1 != (uint16_t)NO_PAGE) {NTLTNUM_clear_request_page(player,player->N_TLTNUM_last_number_P1);}
    if (player->N_TLTNUM_last_number_P2 != (uint16_t)NO_PAGE) {NTLTNUM_clear_request_page(player,player->N_TLTNUM_last_number_P2);}
    player->N_TLTNUM_last_number_P1 = (uint16_t)NO_PAGE;
    player->N_TLTNUM_last_number_P2 = (uint16_t)NO_PAGE;
}

/* ==============================================================================================================
    ROLE    :   Demande les eventuelles pages (page courante + 1) ou (page courante + 2)
    ROLE    :   Set requests for pages (current page + 1) and (current page + 2)
============================================================================================================== */
/* request page */
void DemandePage_P1_P2(IDP_Player player)
{
    unsigned short  P1, P2, i;
    
    CAPPRES_MAGZINE_PRINT_FN_DECLARE("DemandePage_P1_P2");
    
    CAPPRES_MAGZINE_PRINT_I(("  Pages P1-P2 de %d\n\r", player->N_TLTNUM_curr_page_number));
    
  if (player->N_TLTNUM_curr_page_number == (uint16_t)NO_PAGE) {return;}

    /* Arrete la demande precedante */
    StopDemande_P1_P2(player);

    P1 = player->N_TLTNUM_curr_page_number_request + (unsigned short)1;
    P2 = player->N_TLTNUM_curr_page_number_request + (unsigned short)2;
    for ( i = (unsigned short)0 ; i < (unsigned short)NB_REQ_MAX ; i++)
    {
        if (player->N_TLTNUM_request_en_cours[i].page_no == P1) {P1 = (unsigned short)NO_PAGE;}
        if (player->N_TLTNUM_request_en_cours[i].page_no == P2) {P2 = (unsigned short)NO_PAGE;}
    }

    if (P1 != (unsigned short)NO_PAGE)
    {
        if (idp_tltxt_page_request((IDP_Player)player,(unsigned long)++player->N_TLTNUM_curr_request_tag, (unsigned char)CAPMAG_REQUEST_PAGE_NUMBER, (unsigned short)P1, (unsigned short)0, (unsigned long)0, (short)REQUETE_AUTRE) == TLTXT_ERROR_NONE)
        {
            /* Memorisation du tag */
            player->N_TLTNUM_last_number_P1 = P1;
            AjoutePageCache((IDP_Player)player,(short)P1, (short)WAIT_SUBPAGE, (unsigned long)player->N_TLTNUM_curr_request_tag);
        }
        else
            {return;}   /* Inutile d'essayer P2 */
    }
    if (P2 != (unsigned short)NO_PAGE)
    {
        if (idp_tltxt_page_request((IDP_Player)player,(unsigned long)++player->N_TLTNUM_curr_request_tag, (unsigned char)CAPMAG_REQUEST_PAGE_NUMBER, (unsigned short)P2, (unsigned short)0, (unsigned long)0, (short)REQUETE_AUTRE) == TLTXT_ERROR_NONE)
        {
            /* Memorisation du tag */
            player->N_TLTNUM_last_number_P2 = P2;
            AjoutePageCache((IDP_Player)player,(short)P2, (short)WAIT_SUBPAGE, (unsigned long)player->N_TLTNUM_curr_request_tag);
        }
    }
}

/* ==============================================================================================================
    ROLE    :   Demande les pages prechargees eventuelles (Liste fixe puis P+1, P+2)
    ROLE    :  Request for loaded pages (fixed list and then P+1, P+2)
============================================================================================================== */
/* Request for loaded pages */
void DemandePagePrechargeeSuivante(IDP_Player player)
{
    /* Pages prechargees eventuelles */
    if (!DemandePageAMemoriserSuivante(player))
    /* Pas de demande de page P1 P2 en mode HALT */
    {if (!player->N_TLTNUM_halt_mode) {DemandePage_P1_P2(player);}}
}


/* ==============================================================================================================
    ROLE    :   Demande la page courante et les pages prechargees eventuelles
    ROLE    :   Requests for current page and loaded pages
============================================================================================================== */
#if 0
/* Request current page */
char DemandePageCourante(IDP_Player player,unsigned short no_page)
{
  /* Page courante */
  if (!DemandePageCache(player,no_page)) 
  {
    /* if the requested page is available in the cache then stop page rolling display in header */
    /*player->capDriver->bRolling = false; */
    return(0);
  }
  /* if the requested page is not available in the cache then start page rolling display in header */
  /*player->capDriver->bRolling = true;*/

  /* Pages prechargees eventuelles */
  DemandePagePrechargeeSuivante(player);

  return(1);
}
#else
/* Request current page */
static char DemandePageCourante(IDP_Player player,unsigned short no_page)
{
    /* Page courante */
    if (!DemandePageCache(player,no_page)) {return(0);}


    /* Pages prechargees eventuelles */
    DemandePagePrechargeeSuivante(player);

    return(1);
}
#endif

/***********************************************************************************************************************************************/
/***********************************************************************************************************************************************/
/********                                           Reponse aux messages recus du O-Code                                                ********/
/********                                           Response for messages received from O-Code                                                ********/
/***********************************************************************************************************************************************/
/***********************************************************************************************************************************************/


/* ==============================================================================================================
                Fin du mode actif
                Stop active mode
============================================================================================================== */
#if 0
static void N_TLTNUM_Stop(IDP_Player player)
{
    short   i;

    /* Test la presence de teletext */
    player->N_TLTNUM_mode_teletexte = MODE_TELETEXTE_OFF;
    
    /* Stop les requests des pages en cours */
    for (i = 0 ; i < NB_REQ_MAX ; i++)
        {if (player->N_TLTNUM_request_en_cours[i].request_tag == (uint32_t)NO_TAG) {my_O_SA_tltxt_clear_request(player,player->N_TLTNUM_request_en_cours[i].request_tag);}}
    
    /* Stop du driver (fonction Synchrone) */
    g_TTX_stop(player);
}
#endif
/* ==============================================================================================================
                  Passe en mode affichage
                  Switch to display mode
============================================================================================================== */
void N_TLTNUM_Display(IDP_Player player)
{

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("N_TLTNUM_Display");
  /* Trace */
  CAPPRES_MAGZINE_PRINT_I(("Fonction N_TLTNUM_Display (main)\n\r"));
 
  /* Passe en mode affichage */
    player->N_TLTNUM_mode_teletexte = MODE_TELETEXTE_AFFICHAGE;

    /* Lance l'affichage de la page */
  if (player->N_TLTNUM_Sous_titre_seul == 2)
  {
    /* Full teletext */
    CAPPRES_MAGZINE_PRINT_I(("Affichage FULL TELETEXT_TYPE\n\r"));
      /* Pour afficher les X0 */
      player->N_TLTNUM_en_attente_mode = 1;
    if (player->N_TLTNUM_curr_page_number!=NO_PAGE)
    (void)DemandePageCourante(player,player->N_TLTNUM_curr_page_number);
    else
    (void)DemandePageCourante(player,player->N_TLTNUM_page_sommaire_number);
  }
  else if (player->N_TLTNUM_Sous_titre_seul == 1)
  {
    /* Parametres d'affichage par defaut pour le Full-Page */
    player->N_TLTNUM_zoom_mode        = ZOOM_SIMPLE_HEIGHT;
      player->N_TLTNUM_transparent_mode = 0;

   /* Couleur du fond */
    UpdateModeTransparent(player);

    /* Sous-titres seuls */
    CAPPRES_MAGZINE_PRINT_I(("Affichage SOUS TITRES\n\r"));
    if (player->page_sous_titre_seul.page.header.magazine_number != 0)
    {
      player->N_TLTNUM_curr_page = &player->page_sous_titre_seul;
      AffichePage(player,1);
    }
  }
  else {CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : N_TLTNUM_Display : Rien a afficher\n\r"));}

}

/* ==============================================================================================================
                  Fin du mode affichage
                  Stop the display
============================================================================================================== */
void N_TLTNUM_Undisplay(IDP_Player player)
{
  CAPPRES_Event    event;
  SYSTEM_STATUS    status;

  event.type = CAPPRES_MAG_EVENT_CANCEL_ALARM;
  event.data = player;

    /* Arret du timer */
  status = CAPPRES_EVENTBUFFER_PostEvent(player->capDriver->eventBuffer,&event);

    /* Passe en mode actif */
    player->N_TLTNUM_mode_teletexte = MODE_TELETEXTE_ACTIF;

  /* Efface l'OSD */
  N_TLTNUM_EffaceOSDteletext(player);
}

/* ==============================================================================================================
                  Lance le request de la page
                  New Page request
============================================================================================================== */

void N_TLTNUM_New_page(IDP_Player player,uint32_t   pageNbr)
{
    unsigned short  No = (unsigned short)pageNbr;

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("N_TLTNUM_New_page");
  
  player->N_TLTNUM_en_saisie = 0;

  player->N_TLTNUM_mode_subtitling = TELETEXT_TYPE;
  player->N_TLTNUM_curr_page_number_request = (uint16_t)pageNbr;

    /* Test */
    if ((No < (unsigned short)FIRST_POSSIBLE_PAGE_NUMBER) || (No > (unsigned short)LAST_POSSIBLE_PAGE_NUMBER))
    {
        CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : N_TLTNUM_New_page(%d) : Numero de page incorrect\n\r", No));
        return;
    }

    /* Premiere demande (manuelle) de la page */
    if (!DemandePageCourante(player,No))
    {
        CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : DemandePageCourante(%d) retourne SA_FAILURE\n\r", No));
    }
}

/* ==============================================================================================================
                  Lance le request de la page precedante
                  Select the previous page
============================================================================================================== */
void N_TLTNUM_Select_previous_page(IDP_Player player)
{
  CAPPRES_MAGZINE_PRINT_FN_DECLARE("N_TLTNUM_Select_previous_page");
  
    /* Test */
    if (player->N_TLTNUM_curr_page_number_request == (uint16_t)NO_PAGE)
    {
        CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : N_TLTNUM_Select_previous_page() : page courante incorrect\n\r"));
        return;
    }
    if (player->N_TLTNUM_curr_page_number_request <= (uint16_t)FIRST_POSSIBLE_PAGE_NUMBER)
    {
        CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : N_TLTNUM_Select_previous_page() : page courante = %d. Operation impossible\n\r", player->N_TLTNUM_curr_page_number_request));
        return;
    }
    
    /* Premiere demande (manuelle) de la page */
    if (!DemandePageCourante(player,(unsigned short)(player->N_TLTNUM_curr_page_number_request - (uint16_t)1)))
    {
        CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : N_TLTNUM_Select_previous_page(%d)\n\r", player->N_TLTNUM_curr_page_number_request - (uint16_t)1));
    }
}

/* ==============================================================================================================
                  Lance le request de la page suivante
                  Request the next page
============================================================================================================== */
void N_TLTNUM_Select_next_page(IDP_Player player)
{
  CAPPRES_MAGZINE_PRINT_FN_DECLARE("N_TLTNUM_Select_next_page");

  /* test */
    if (player->N_TLTNUM_curr_page_number_request == (uint16_t)NO_PAGE)
    {
        CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : N_TLTNUM_Select_next_page() : page courante incorrect\n\r"));
        return;
    }
    if (player->N_TLTNUM_curr_page_number_request >= (uint16_t)LAST_POSSIBLE_PAGE_NUMBER)
    {
        CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : N_TLTNUM_Select_next_page() : page courante = %d. Operation impossible\n\r", player->N_TLTNUM_curr_page_number_request));
        return;
    }

    /* Premiere demande (manuelle) de la page */
    if (!DemandePageCourante(player,(unsigned short)(player->N_TLTNUM_curr_page_number_request + (uint16_t)1)))
    {
        CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : N_TLTNUM_Select_next_page(%d)\n\r", player->N_TLTNUM_curr_page_number_request + (uint16_t)1));
    }
}

/* ==============================================================================================================
                  Lance le request de la sous-page precedante
                  Request the previous sub page
============================================================================================================== */
void N_TLTNUM_Previous_sub_page(IDP_Player player)
{
    if (player->N_TLTNUM_halt_mode == 1)
    {
        DemandeSousPageCache((IDP_Player)player,(unsigned short)player->N_TLTNUM_curr_page_number, (unsigned short)player->N_TLTNUM_curr_souspage_number, (signed char)-1);
    }
}

/* ==============================================================================================================
                  Lance le request de la sous-page suivante
                  Request the next sub page
============================================================================================================== */
void N_TLTNUM_Next_sub_page(IDP_Player player)
{
    if (player->N_TLTNUM_halt_mode == 1)
    {
        DemandeSousPageCache((IDP_Player)player,(unsigned short)player->N_TLTNUM_curr_page_number, (unsigned short)player->N_TLTNUM_curr_souspage_number, (unsigned char)+1);
    }
}

/* ==============================================================================================================
                  Passe en mode transparent
                  Set transparent mode
============================================================================================================== */
void N_TLTNUM_Transparent_mode(IDP_Player player)
{
    char defilement_x0;
  
  CAPPRES_MAGZINE_PRINT_FN_DECLARE("N_TLTNUM_Transparent_mode");
  
  /* Mode Transparent */
    player->N_TLTNUM_transparent_mode = 1;

    CAPPRES_MAGZINE_PRINT_I(("N-TLTNUM : Entree en mode TRANSPARENT\n\r"));
  /* Update */
	if ((player->N_TLTNUM_mode_subtitling == TELETEXT_TYPE) || (player->N_TLTNUM_mode_subtitling == FLASH_TYPE))
    {
        /* Etat du defilement des X0 avant l'affichage en transparent */
    defilement_x0 = player->N_TLTNUM_en_attente_mode;
    
    UpdateModeTransparent(player);
    Efface_OSD(player);
        AffichePage(player,1);
        
    /* Retablissement de l'ancien etat de defilement */
    player->N_TLTNUM_en_attente_mode = defilement_x0;
    }
}

/* ==============================================================================================================
                  Fin du mode transparent
                  Start in opaque by resetting the transparent mode
============================================================================================================== */
void N_TLTNUM_Opaque_mode(IDP_Player player)
{
    char defilement_x0;
    
    CAPPRES_MAGZINE_PRINT_FN_DECLARE("N_TLTNUM_Opaque_mode");
    
  /* Mode Opaque */
    player->N_TLTNUM_transparent_mode = 0;
    
    CAPPRES_MAGZINE_PRINT_I(("N-TLTNUM : Sortie du mode TRANSPARENT\n\r"));
    /* Update */
	if ((player->N_TLTNUM_mode_subtitling == TELETEXT_TYPE)  || (player->N_TLTNUM_mode_subtitling == FLASH_TYPE))
    {
        /* Etat du defilement des X0 avant l'affichage en transparent */
    defilement_x0 = player->N_TLTNUM_en_attente_mode;
    
    UpdateModeTransparent(player);
    Efface_OSD(player);
        AffichePage(player,1);
    /* Retablissement de l'ancien etat de defilement */
    player->N_TLTNUM_en_attente_mode = defilement_x0;
    }
}

/* ==============================================================================================================
                  Lance le request de la page concernee (si le fasttext existe sur ce service)
                  Requests the required page (if fasttext exists for the service)
============================================================================================================== */

void N_TLTNUM_Fasttext(IDP_Player player,short color)
{
    uint8_t    magazine, page;
    uint16_t     souspage;

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("N_TLTNUM_Fasttext");
  
    /* Recherche la page a afficher */
    if ((player->N_TLTNUM_curr_page != NULL) && (GetFastTextPageNumber(&(player->N_TLTNUM_curr_page->page),color, &magazine, &page, &souspage)))
    {
        /* If teletext subtitle page has fast page links then background should 
           be set to black */
        if(player->N_TLTNUM_background_fill == TRANSPARENT)
        {
            player->N_TLTNUM_background_fill = (uint32_t)IDP_BLACK;
            Efface_OSD(player);
        }

        /* Correction du numero de magazine */
        if (magazine == (uint8_t)0) 
        {
            magazine = (uint8_t)8;
        }

    /* Affiche la page */
        if (!DemandePageCourante(player,(unsigned short)((magazine * 100) + page)))
        {
            CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : N_TLTNUM_Fasttext(%d, %d)\n\r", (magazine * 100) + page, souspage));
        }
    }
}

/* ==============================================================================================================
                  Sortie du mode HALT
                  Stop HALT moe
============================================================================================================== */
void N_TLTNUM_Rolling_start(IDP_Player player)
{
  int i;

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("N_TLTNUM_Rolling_start");

  if ((player->N_TLTNUM_mode_subtitling == TELETEXT_TYPE) && (player->N_TLTNUM_halt_mode == 1))
    {
      player->N_TLTNUM_halt_mode = 0;
      AfficheHeader_ModeHalt(player);
      
      if (player->N_TLTNUM_curr_page_number_request  == player->N_TLTNUM_curr_page_number)  return;

    /*player->N_TLTNUM_curr_souspage_number = -1; */

      for (i = 0 ; i < NMAX_CACHE ; i++)
        {
            if ((player->N_TLTNUM_Cache[i].page == (signed short)player->N_TLTNUM_curr_page_number_request) && (player->N_TLTNUM_Cache[i].ptr != NULL))
            {
                /* Affichage si necessaire (on simule un request car la page est presente) */
                AffichePageSiNecessaire(player,player->N_TLTNUM_curr_page_number_request, player->N_TLTNUM_Cache[i].ptr);
            }
        }
      CAPPRES_MAGZINE_PRINT_I(("N-TLTNUM : Sortie du mode HALT\n\r"));
  }
}

/* ==============================================================================================================
                  Entree en mode HALT
                  Start HALT mode
============================================================================================================== */
void N_TLTNUM_Rolling_stop(IDP_Player player)
{
  CAPPRES_MAGZINE_PRINT_FN_DECLARE("N_TLTNUM_Rolling_stop");

  if ((player->N_TLTNUM_mode_subtitling == TELETEXT_TYPE) && (player->N_TLTNUM_halt_mode == 0) )
    {
        player->N_TLTNUM_halt_mode = 1;
        AfficheHeader_ModeHalt(player);
        CAPPRES_MAGZINE_PRINT_I(("N-TLTNUM : Entree en mode HALT\n\r"));
    }
}


/* ==============================================================================================================
                  Passage en mode Conceal (texte cache non affiche)
                  Switch to conceal mode (Text in the cache is not displayed)
============================================================================================================== */
void N_TLTNUM_Conceal(IDP_Player player)
{
  CAPPRES_MAGZINE_PRINT_FN_DECLARE("N_TLTNUM_Conceal");

  /* Mode Opaque */
    player->N_TLTNUM_conceal_mode = 1;
    CAPPRES_MAGZINE_PRINT_I(("N-TLTNUM : Entree en mode CONCEAL (CONCEAL => Cache)\n\r"));
    
    /* Update */
    if (player->N_TLTNUM_mode_subtitling == TELETEXT_TYPE)
    {
        UpdateModeTransparent(player);
        AffichePage(player,1);
    }
}

/* ==============================================================================================================
                  Passage en mode Reveal (texte cache affiche)
                  Set to Reveal mode (text in the cache will be displayed)
============================================================================================================== */
void N_TLTNUM_Reveal(IDP_Player player)
{
  CAPPRES_MAGZINE_PRINT_FN_DECLARE("N_TLTNUM_Reveal");

  /* Mode Opaque */
    player->N_TLTNUM_conceal_mode = 0;
    CAPPRES_MAGZINE_PRINT_I(("N-TLTNUM : Sortie du mode CONCEAL (REVEAL => Affiche)\n\r"));
    
    /* Update */
    if (player->N_TLTNUM_mode_subtitling == TELETEXT_TYPE)
    {
        UpdateModeTransparent(player);
        AffichePage(player,1);
    }
}

/* ==============================================================================================================
                  Zoom sur le haut de la page
                  Zoom for the page top
============================================================================================================== */
void N_TLTNUM_Double_height_top(IDP_Player player)
{
    CAPPRES_MAGZINE_PRINT_FN_DECLARE("N_TLTNUM_Double_height_top");

    /* Update */
/*  if (N_TLTNUM_mode_subtitling == TELETEXT_TYPE)
    {*/
      /* Mode zoom normal */
      player->N_TLTNUM_zoom_mode = ZOOM_DOUBLE_HEIGHT_TOP;
      player->zoom = (uint16_t)2;
    CAPPRES_MAGZINE_PRINT_I(("N-TLTNUM : Zoom HAUT\n\r"));
      
    /* Efface l'OSD */
        UpdateModeTransparent(player);
      Efface_OSD(player);
      
    AffichePage(player,1);
/*  }*/
}

/* ==============================================================================================================
                  Zoom sur le bas de la page
                  Zoom for the page bottom
============================================================================================================== */
void N_TLTNUM_Double_height_bottom(IDP_Player player)
{
   CAPPRES_MAGZINE_PRINT_FN_DECLARE("N_TLTNUM_Double_height_bottom");
    /* Update */
/*  if (N_TLTNUM_mode_subtitling == TELETEXT_TYPE)
    {*/
      /* Mode zoom normal */
      player->N_TLTNUM_zoom_mode = ZOOM_DOUBLE_HEIGHT_BOTTOM;
      player->zoom = (uint16_t)2;
      CAPPRES_MAGZINE_PRINT_I(("N-TLTNUM : Zoom BAS\n\r"));

    /* Efface l'OSD */
        UpdateModeTransparent(player);
      Efface_OSD(player);

    AffichePage(player,1);
/*  }*/
}

/* ==============================================================================================================
                  Sortie dumode Zoom
                  Start of zoom mode
============================================================================================================== */
void N_TLTNUM_Simple_height(IDP_Player player)
{

    CAPPRES_MAGZINE_PRINT_FN_DECLARE("N_TLTNUM_Simple_height");
    /* Update */
/*  if (N_TLTNUM_mode_subtitling == TELETEXT_TYPE)
    {*/
      /* Mode zoom normal */
      player->N_TLTNUM_zoom_mode = ZOOM_SIMPLE_HEIGHT;
      player->zoom = (uint16_t)1;
      CAPPRES_MAGZINE_PRINT_I(("N-TLTNUM : Zoom normal\n\r"));

    /* Efface l'OSD */
        UpdateModeTransparent(player);
      Efface_OSD(player);

    AffichePage(player,1);
/*  }*/
}


/*****************************************************************************************************************/
/*****************************************************************************************************************/
/********                                  Reponse aux messages driver                                    ********/
/********                                  Response for driver messages                               ********/
/*****************************************************************************************************************/
/*****************************************************************************************************************/


/* ==============================================================================================================
    ROLE    :   Transfert la page de la memoire "driver" vers la memoire "application"
    ROLE    :   Move the page from the "driver" memory to  "application" memory
============================================================================================================== */
/* move page */
static CAPPRES_DRIVER_page_data *TransfertPage(IDP_Player player,CAPPRES_DRIVER_page_data *native)
{
  CAPPRES_DRIVER_page_data  *ptr_data;

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("TransfertPage");
  
  /* Allocation */
  if (player->N_TLTNUM_Sous_titre_seul == 1)
  {    /* Sous titre seul */
    ptr_data = &player->page_sous_titre_seul;
  }
  else
  {
    /* Full teletext */
    ptr_data = N_TLTNUM_AllocPage(player);
    if (ptr_data == NULL)
    {
      CAPPRES_MAGZINE_PRINT_E(("ERROR : can't allocate memory (native -> application)\n\r"));
      return(NULL);
    }
  }
  
  /* Duplication donnees */
  g_TTX_get_data((uint32_t)PAGE, (uint32_t)native, (uint32_t*)ptr_data);

  return(ptr_data);
}

/* ==============================================================================================================*/
 /* Get the index where the subtitle page will be insrted regarding the PTS value */
static int
CAPPRES_Mag_DisplayPageGetInsertionIndex(CWB_ArrayId aPageArray, Int64 aPts)
{
  CWB_Error             errorCWB;
  CAPPRES_TTX_PAGE      page = NULL;
  int                   insertionIndex = (int) CWB_ARRAY_LENGTH(aPageArray);

    while(insertionIndex > 0)
    {
      errorCWB = CWB_arrayGetElt(aPageArray, (Int32)insertionIndex - (Int32)1, (void **)&page);
      if(errorCWB == CWB_SUCCESS)
      {
        if(ll_gt(aPts, page->pts))
        {
          /* Insertion index is good */
          goto Exit;
        }
      }
    insertionIndex--;
    }
Exit:
  return insertionIndex;
}

/* ==============================================================================================================
    ROLE    :   Traite les receptions du driver teletext (Reception de trame ou page)
    ROLE    :   Process the driver messages
============================================================================================================ */
/*reponse = response */
void N_TLTNUM_Reponse_TLTX(IDP_Player player,uint32_t   type,uint32_t   packet_mask,uint32_t   data)
{
  CAPPRES_DRIVER_page_data  *ptr_recu, *ptr_page;
  unsigned long                  no_page_recu;
  unsigned long                no_sous_page_recu;
  int32_t                      old_sub_type;
#ifdef AVOID_FREQUENT_PAGE_UPDATE            
  static ULONG tick = 0;
#endif

  CAPPRES_MAGZINE_PRINT_FN_DECLARE("N_TLTNUM_Reponse_TLTX");

  switch (type)
  {
    case MSG_TYPE_TLTXT_NEW_PACKET  :
        switch (packet_mask)
        {
          case CAPMAG_PACKET_TYPE_0  :   /* PACKET X0 */

              g_TTX_get_data((uint32_t)PACKET_0, (uint32_t)data, (uint32_t *)(&player->N_TLTNUM_curr_packet_X0));

                  /* Utilisation de la trame recue */
             if (((player->capDriver->parallel)&& (player->N_TLTNUM_curr_packet_X0.header.magazine_number %8) == (player->N_TLTNUM_curr_page_number_request/100)%8)
                  || (player->capDriver->parallel == false))
             {
            player->N_TLTNUM_packet_X0_Init = 1;
            /* Recuperation du numero de page courante */
                player->N_TLTNUM_curr_page_flux = (player->N_TLTNUM_curr_packet_X0.header.magazine_number * 100) + player->N_TLTNUM_curr_packet_X0.header.page_number;
                    AfficheHeader_Reception_X0(player);
             }
              break;

          case CAPMAG_PACKET_TYPE_30 :   /* PACKET 8/30 */
                        /* Extraction de la page sommaire */
              CAPPRES_MAGZINE_PRINT_I(("************************ 8 / 30 ************************\n\r"));
                        g_TTX_get_data((uint32_t)PACKET_8_30, (uint32_t)data, (uint32_t *)(&player->N_TLTNUM_curr_packet_8_30));
                        player->N_TLTNUM_page_sommaire_number = (uint16_t)GetFirstPageNumber(&player->N_TLTNUM_curr_packet_8_30);
              break;
        }
        break;

    case MSG_TYPE_TLTXT_NEW_PAGE          :
        /* PAGE */
        CAPPRES_MAGZINE_PRINT_I(("+++ Reception PAGE ++++\n\r"));
        ptr_recu = (CAPPRES_DRIVER_page_data *)data;

        /* TRAITEMENT = Quelle page recoit-on ? */
        no_page_recu          = (unsigned long)((unsigned long)(ptr_recu->page.header.magazine_number) * 100) + (unsigned long)(ptr_recu->page.header.page_number);
        no_sous_page_recu   = ptr_recu->page.header.page_subcode;
        /* Correction magazine: magazine #0 est egal au #8 pour le driver*/
        if (no_page_recu <= (unsigned long)99)
        {
            no_page_recu += (unsigned long)800;
        }

#ifdef AVOID_FREQUENT_PAGE_UPDATE
        /*ULIVE00460180 : When the frequency of page updates is very high, the teletext task consumes too much CPU time (over 80%)
         in trying to process the current page information. This causes the box to hang and should be avoided.
         The problem is seen in the 'Ale Kino' channel teletext magazine in AsterCity project - which had only 4 pages but transmited 
         at the rate of 6 updates per page per second!
         To prevent processing frequent updates, we now ensure that only ONE page update is accepted per second if the information 
         corresponds to the current teletext page.  */
   
        /*CQ 786462*/
        if (player->N_TLTNUM_mode_subtitling != SUBTITLE_TYPE)
        {
            if((no_page_recu != player->N_TLTNUM_curr_page_number_request)||((OSTimeGet() - tick) < 100))
            {
                return;
            }
            else
            {
                tick = OSTimeGet();
            }
        }
#endif

            /* Copie de la page recue en memoire native */
            ptr_page = TransfertPage(player,ptr_recu);
            if (ptr_page == NULL)
            {
              CAPPRES_MAGZINE_PRINT_E(("ERROR : Can't memorize page in application memory\n\r"));
              /* Liberation du pointeur de la memoire native */
              /* g_TTX_page_free((uint32_t)PAGE, (uint32_t)ptr_recu); */
              return;
            }

            if (no_page_recu >= (unsigned long)800)
            {
              ptr_page->page.header.magazine_number = (unsigned long)8;
            }

            if (player->N_TLTNUM_curr_page_number_request == no_page_recu)
            {
              old_sub_type = (int32_t)player->N_TLTNUM_mode_subtitling;
              player->N_TLTNUM_mode_subtitling = GetTeletexteType(&(ptr_page->page));
              if ((TltxtType)old_sub_type != player->N_TLTNUM_mode_subtitling)
              {
                player->displayUpdate = true;
              }
            }

            /* Mode teletext (SUBTITLE_TYPE ou TELETEXT_TYPE) */
            if ((player->N_TLTNUM_mode_subtitling == SUBTITLE_TYPE || player->N_TLTNUM_mode_subtitling == FLASH_TYPE) && (player->N_TLTNUM_curr_page_number_request == no_page_recu))
            {
                UpdateModeTransparent(player);
            }

           if (player->N_TLTNUM_mode_subtitling == SUBTITLE_TYPE && (player->N_TLTNUM_curr_page_number_request == no_page_recu))
           {
            int             insertionIndex;
            CWB_Error       errorCWB;
            SYSTEM_STATUS   status;
            USHORT hdi_status;
            PCR PCR_data_structure;
            UBYTE *PCR_data = PCR_data_structure.pcr_value;

            /*** CQ796772 ***/
            /* Teletext pages in the range from 800 to 899 have magazine number 0. Magazine number
             * needs to be converted to 8 before calculating teletext page number. Page data used
             * for copying into subtitle page array should have magazine number converted to 8.
             */

              /* Subtitle Page is ready for display */
            insertionIndex = CAPPRES_Mag_DisplayPageGetInsertionIndex(player->displayPageArray,
                                                                      ptr_page->page.pts);

            errorCWB = CWB_arrayInsertElt(player->displayPageArray,
                                            (Int32)insertionIndex,
                                            ptr_page);
            if(errorCWB == CWB_SUCCESS)
            {
              if(insertionIndex <= 0)
              {
                if (player->subDisplayTimerId != SYSTEMALARM_HANDLE_ILLEGAL)
                {
                  CAPPRES_Event    event;
                  event.data  =    player;
                  event.type =     (int32_t)CAPPRES_MAG_EVENT_SUB_ALARM_CANCEL;

                  status = CAPPRES_EVENTBUFFER_PostEvent(player->capDriver->eventBuffer,&event);
                  if(!SYSTEM_STATUS_IS_OK(status))
                  {
                    CAPPRES_MAGZINE_PRINT_E(("Can't Post Event: Alarm Cancel\n"));
                  }
                }

                /* Presentation delay should be calculated using the current PCR and page PTS
                   before setting the display timer for page. This will avoid the delay in 
                   displaying page if pages are queued */
                hdi_status = PesGetPcr(&PCR_data_structure);

                if (hdi_status == OK)
                {
                    player->capDriver->stc.high = (Int32) (PCR_data[4] & 0x01);

                    player->capDriver->stc.low = (Card32) ((((ULONG)PCR_data[3]) << 24 )
                                            | (((ULONG)PCR_data[2]) << 16 )
                                            | (((ULONG)PCR_data[1]) << 8 )
                                            | ((ULONG)PCR_data[0]));

                    ptr_page->page.delay = (uint32_t)CAPPRES_MagazineComputePresentationDelay(player->capDriver, ptr_page->page.pts);
                }

                CAPPRES_MAGZINE_PRINT_I(("Page inserted at index %d,pts.high=0x%08x,pts.low=0x08%x, timeout=%d, start timer with delay = %d\n",
                            insertionIndex,ll_high(ptr_page->page.pts),ll_low(ptr_page->page.pts),ptr_page->page.delay,ptr_page->page.delay));

                /* Minimum delay of 20ms will be set if unable to get PCR or calculated delay 
                   is greater than or equal to 20 seconds. */
                if ((hdi_status != OK)||(ptr_page->page.delay >= CAPPRES_MAG_DRIVER_MAX_DELAY))
                {
                    ptr_page->page.delay = 20;  /* Delay More than 20 is not expected. Display now! */
                }

                /* Background will be set to Transparent mode when first subtitle page 
                   of selected page arrives */
                if (player->displayUpdate)
                {
                    UpdateModeTransparent(player);
                    Efface_OSD(player);
                    player->displayUpdate = false;
                }

#ifdef MH_CORE_4_0_TTXT
                player->subAlarmInfo.AlarmCallback = IDP_SubtitleTimerCallback;
                player->subAlarmInfo.alarm_id = SUBT_ALARM_ID;
                player->subAlarmInfo.alarm_duration = (uint32_t)ptr_page->page.delay;
#else
                player->subAlarmInfo.alarm_data.rel_info.callback = IDP_SubtitleTimerCallback;
                player->subAlarmInfo.is_absolute = false;
                player->subAlarmInfo.alarm_data.rel_info.user_data = (uint32_t)player;
                player->subAlarmInfo.alarm_data.rel_info.timeout = (uint32_t)ptr_page->page.delay;
                player->subAlarmInfo.alarm_data.rel_info.is_repeating = false;
#endif

                {
                CAPPRES_Event    event;
                event.data  =    player;
                event.type =     (int32_t)CAPPRES_MAG_EVENT_SUB_ALARM_SET;
                status = CAPPRES_EVENTBUFFER_PostEvent(player->capDriver->eventBuffer,&event);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                CAPPRES_MAGZINE_PRINT_E(("Can't Post Subtitle Event: Alarm Set\n"));
                }
                else {CAPPRES_MAGZINE_PRINT_I((" Post Subtitle Event: Alarm Set\n"));}
                }
              }
            }
            else
            {
              CAPPRES_MAGZINE_PRINT_E(("ERRRRRRRRROR CWB insertion failed\n"));
            }
            N_TLTNUM_DesallocPage(player,ptr_page);
           }
           else if (player->N_TLTNUM_mode_subtitling == SUBTITLE_TYPE && (player->N_TLTNUM_curr_page_number_request != no_page_recu))
           {
             N_TLTNUM_DesallocPage(player,ptr_page);
             return;
           }
           else
           {

            /* Faut-il arreter la requete de cette page ? */
            /*PageRecue(player,0); */
            /* 
             CQ279842, 'Canal+filmHD' service in Astercity had 4 to 5 empty teletext pages
             with only header packet and these empty pages are being transmitted very frequently.
             rate @ which the packets received are so frequent that for every empty packet, 
             the French decoder used to do the legacy teletext process like updating the cache,
             clearing the previous page, decoding and displaying the current page(empty page).
             This was leading to other threads(EPG - no responce on key press) being blocked.
             So to avoide above scenario if empty page found donot display it.
            */      
            if ((player->subIgnoreEmptyPages)&&(ptr_page->page.empty))
            {
                N_TLTNUM_DesallocPage(player,ptr_page);
                return;
            }
            ptr_page->page.line_mask =0x097FBFFF;

            /* Memorisation de la page dans le cache (pas en mode sous-titre)*/
            if (UpdatePageCache(player,ptr_page))
            {
              /* Affichage de la page */
              if (!player->N_TLTNUM_halt_mode)
              {
                if ((player->N_TLTNUM_curr_page_number != no_page_recu ) && (player->N_TLTNUM_curr_page_number_request == no_page_recu))
                player->N_TLTNUM_curr_souspage_number = -1;
                
#if 1  /*to display all the subpages as soon as they are received*/
                if ((player->N_TLTNUM_curr_souspage_number == -1) || (ptr_page->displaySubpage==1))
                {
    	            AffichePageSiNecessaire(player,(unsigned short)no_page_recu, ptr_page);
                }
#else /*to re-display only the subpage currently selected or the subpages with a lower subpage number*/            
                if (player->N_TLTNUM_curr_souspage_number == -1)
                {
                  AffichePageSiNecessaire(player,(unsigned short)no_page_recu, ptr_page);
                }
#endif
              }
              /* Si on est en mode HALT, on rafraichit le pointeur de la page affichee */
              else if ((no_sous_page_recu == (unsigned long)player->N_TLTNUM_curr_souspage_number)
                       && (no_page_recu == (unsigned long)player->N_TLTNUM_curr_page_number))
              {
                player->N_TLTNUM_curr_page = ptr_page;
              }
              else
              {/*Pour MISRA*/}

              /* Page de sous-titre non garde dans le cache, donc on la desalloue */
              if ((GetTeletexteType(&(ptr_page->page)) == SUBTITLE_TYPE) && (player->N_TLTNUM_Sous_titre_seul == 2))
              {
                N_TLTNUM_DesallocPage(player,ptr_page);
                if (player->N_TLTNUM_curr_page_number_request == no_page_recu) {player->N_TLTNUM_curr_page = NULL;}
                CAPPRES_MAGZINE_PRINT_I(("-----Sous-titre enleve du cache\n\r"));
              }
            }
            else
            {
              /* Cas anormal (Page demandee mais non attendue dans le cache) */
              N_TLTNUM_DesallocPage(player,ptr_page);
              CAPPRES_MAGZINE_PRINT_E(("----- ERROR : Page n° %d recue mais non attendue dans le cache -----\n\r",no_page_recu));
            }
           }
        break;


    case MSG_TYPE_TLTXT_REQUEST_ACCEPTED:   CAPPRES_MAGZINE_PRINT_W(("N-TLTNUM WARNING : message MSG_TYPE_TLTXT_REQUEST_ACCEPTED Inattendu\n\r"));  break;
    case MSG_TYPE_TLTXT_REQUEST_FAILED  :   CAPPRES_MAGZINE_PRINT_W(("N-TLTNUM WARNING : message MSG_TYPE_TLTXT_REQUEST_FAILED Inattendu\n\r"));   break;
    case MSG_TYPE_TLTX                  :   CAPPRES_MAGZINE_PRINT_W(("N-TLTNUM WARNING : message MSG_TYPE_TLTX Inattendu\n\r"));                   break;

    default                             :   CAPPRES_MAGZINE_PRINT_E(("N-TLTNUM ERROR : message MSG_TYPE_TLTX inconnu \n\r"));break;
  }
}

/*----------------------------------------------------------------------------*/
/* callback function to display subtitles */
#ifdef MH_CORE_4_0_TTXT
void IDP_SubtitleTimerCallback (void *aCallbackData)
{
  IDP_Player                       player;
#else
void IDP_SubtitleTimerCallback (SYSTEMALARM_ALARM_HANDLE handle,uint32_t aCallbackData)
{
  IDP_Player                       player =(IDP_Player)aCallbackData ;
#endif
  SYSTEM_STATUS                    status;
  CAPPRES_Event                    event;

  CAPPRES_MAGZINE_PRINT_FN_ENTRY("IDP_SubtitleTimerCallback");

#ifdef MH_CORE_4_0_TTXT
    if ( !g_idp_player_ready)
        return;

    player = GetMagazinePlayer()->idpPlayer;
    /* Since the subtitle display timer is expired, subt_alarm_handle has to be set NULL */
    ClearAlarm(player->subAlarmInfo.alarm_id);
#endif

  event.data  =    player;
  event.type =     (int32_t)CAPPRES_MAG_EVENT_SUB_DISPLAY;

  status = CAPPRES_EVENTBUFFER_PostEvent(player->capDriver->eventBuffer,&event);
  if(!SYSTEM_STATUS_IS_OK(status))
  {
    CAPPRES_MAGZINE_PRINT_E(("Can't Post Event Display Sub\n"));
  }
  return;
}
/*----------------------------------------------------------------------------*/
/* callback function to clear displayed subtitles */

#ifdef MH_CORE_4_0_TTXT
void IDP_SubtitleTimerTimeoutCallback (void *aCallbackData)
{
  IDP_Player                       player =(IDP_Player)aCallbackData ;
#else
void IDP_SubtitleTimerTimeoutCallback (SYSTEMALARM_ALARM_HANDLE handle,uint32_t aCallbackData)
{
  IDP_Player                       player =(IDP_Player)aCallbackData ;
#endif
  SYSTEM_STATUS                    status;
  CAPPRES_Event                    event;

  CAPPRES_MAGZINE_PRINT_FN_ENTRY("IDP_SubtitleTimerTimeoutCallback");

#ifdef MH_CORE_4_0_TTXT
    if ( !g_idp_player_ready)
        return;
    
    player = GetMagazinePlayer()->idpPlayer;
    /* Since the subtitle timeout timer is expired, subt_erase_handle has to be set NULL */
    ClearAlarm(player->timeoutSubAlarmInfo.alarm_id);
#endif

  event.data  =    player;
  event.type =     (int32_t)CAPPRES_MAG_EVENT_TIMEOUT_SUB_CLEAR;

  status = CAPPRES_EVENTBUFFER_PostEvent(player->capDriver->eventBuffer,&event);
  if(!SYSTEM_STATUS_IS_OK(status))
  {
    CAPPRES_MAGZINE_PRINT_E(("Can't Post Event Clear Sub\n"));
  }
  return;
}
/*----------------------------------------------------------------------------*/
/* Function to display the subtitles */
void IDPPlayerSubDisplay(IDP_Player   player)
{
  CWB_Error                        errorCWB;
  CAPPRES_DRIVER_PAGE              tempPage;
  unsigned long                    no_page_recu;
  int                              nbPages;
  SYSTEM_STATUS                    status;
  
  CAPPRES_MAGZINE_PRINT_FN_ENTRY("IDPPlayerSubDisplay");

  errorCWB = CWB_arrayGetElt(player->displayPageArray,
                              0,
                              (void**)&tempPage);
  if(errorCWB != CWB_SUCCESS)
  {
      return;
  }

  no_page_recu= (unsigned long)((unsigned long)(tempPage->page.header.magazine_number)*100) + (unsigned long)(tempPage->page.header.page_number);

  /* Display the new page */
  AffichePageSiNecessaire(player,(unsigned short)no_page_recu, tempPage);
  player->N_TLTNUM_curr_page = tempPage;
  
 (void) CWB_arrayRemoveElt(player->displayPageArray, 0);

  /* Create a timer for the next page */
  nbPages = (int) CWB_ARRAY_LENGTH (player->displayPageArray);
  if(nbPages != 0)
  {
    CAPPRES_DRIVER_PAGE   page;

    (void) CWB_arrayGetElt(player->displayPageArray, 0, (void **)&page);

    if(page)
    {
        USHORT hdi_status;
        PCR PCR_data_structure;
        UBYTE *PCR_data = PCR_data_structure.pcr_value;

      CAPPRES_MAGZINE_PRINT_I(("Add Timer - delay = %d - %d pending pages(s)\n", (uint32_t)page->page.delay, nbPages));

        /* Presentation delay should be calculated using the current PCR and page PTS
           before setting the display timer for page. This will avoid the delay in 
           displaying page if pages are queued */
        hdi_status = PesGetPcr(&PCR_data_structure);

        if (hdi_status == OK)
        {
            player->capDriver->stc.high= (Int32) (PCR_data[4] & 0x01);

            player->capDriver->stc.low = (Card32) ((((ULONG)PCR_data[3]) << 24 )
                                    | (((ULONG)PCR_data[2]) << 16 )
                                    | (((ULONG)PCR_data[1]) << 8 )
                                    | ((ULONG)PCR_data[0]));
            page->page.delay = (uint32_t)CAPPRES_MagazineComputePresentationDelay(player->capDriver, page->page.pts);
        }

        if (page->page.delay >= CAPPRES_MAG_DRIVER_MAX_DELAY)
        {
            page->page.delay = 20;  /* Delay More than 20 is not expected. Display now! */
        }


#ifdef MH_CORE_4_0_TTXT
      player->subAlarmInfo.AlarmCallback = IDP_SubtitleTimerCallback;
      player->subAlarmInfo.alarm_id = SUBT_ALARM_ID;
      player->subAlarmInfo.alarm_duration = (uint32_t)page->page.delay;
#else
      player->subAlarmInfo.alarm_data.rel_info.callback = IDP_SubtitleTimerCallback;
      player->subAlarmInfo.is_absolute = false;
      player->subAlarmInfo.alarm_data.rel_info.user_data = (uint32_t) player;
      player->subAlarmInfo.alarm_data.rel_info.timeout = (uint32_t)page->page.delay;
      player->subAlarmInfo.alarm_data.rel_info.is_repeating = false;
#endif
      {
        CAPPRES_Event    event;
        event.data  =    player;
        event.type =     (int32_t)CAPPRES_MAG_EVENT_SUB_ALARM_SET;

        status = CAPPRES_EVENTBUFFER_PostEvent(player->capDriver->eventBuffer,&event);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
          CAPPRES_MAGZINE_PRINT_E(("Can't Post Event\n"));
        }
      }
    }
  }
  /*Create a timer to clean the screen if timeout is reached*/
  /*fisrt cancel the previous alarm*/
  if (player->timeoutSubDisplayTimerId != SYSTEMALARM_HANDLE_ILLEGAL)
  {
  CAPPRES_Event                    event;
      event.data  =    player;
      event.type =     (int32_t)CAPPRES_MAG_EVENT_TIMEOUT_SUB_ALARM_CANCEL;

      status = CAPPRES_EVENTBUFFER_PostEvent(player->capDriver->eventBuffer,&event);
      if(!SYSTEM_STATUS_IS_OK(status))
      {
          CAPPRES_MAGZINE_PRINT_E(("Can't Post Event: Timeout Alarm Cancel\n"));
      }
  }
  /*then recreate another one*/
  {
      CAPPRES_MAGZINE_PRINT_I(("Add Timer Pag timeout- delay = %d \n", player->subPageTimeoutDelay));

#ifdef MH_CORE_4_0_TTXT
      player->timeoutSubAlarmInfo.AlarmCallback = IDP_SubtitleTimerTimeoutCallback;
      player->timeoutSubAlarmInfo.alarm_id = SUBT_ERASE_ALARM_ID;
      player->timeoutSubAlarmInfo.alarm_duration = player->subPageTimeoutDelay;
#else

      player->timeoutSubAlarmInfo.alarm_data.rel_info.callback = IDP_SubtitleTimerTimeoutCallback;
      player->timeoutSubAlarmInfo.is_absolute = false;
      player->timeoutSubAlarmInfo.alarm_data.rel_info.user_data = (uint32_t) player;
      player->timeoutSubAlarmInfo.alarm_data.rel_info.timeout = player->subPageTimeoutDelay;
      player->timeoutSubAlarmInfo.alarm_data.rel_info.is_repeating = false;
#endif
      {
        CAPPRES_Event    event;
        event.data  =    player;
        event.type =     (int32_t)CAPPRES_MAG_EVENT_TIMEOUT_SUB_ALARM_SET;

        status = CAPPRES_EVENTBUFFER_PostEvent(player->capDriver->eventBuffer,&event);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
          CAPPRES_MAGZINE_PRINT_E(("Can't Post Event\n"));
        }
      }
  }
  return;
}
/* Function to clear the displayed subtitle */
void IDPPlayerSubClear(IDP_Player   player)
{
  CAPPRES_MAGZINE_PRINT_FN_ENTRY("IDPPlayerSubClear");
  (void)Nettoie_OSD(player);
}

void RemoveAllDisplayElements( IDP_Player   player_loc)
{
    CWB_Error               errorCWB;
    int32_t                 insertionIndex = (int32_t)CWB_ARRAY_LENGTH(player_loc->displayPageArray);
    CAPPRES_DRIVER_PAGE     tempPage;

    while(insertionIndex >= 1)
    {
        errorCWB = CWB_arrayGetElt(player_loc->displayPageArray, insertionIndex - 1, (void**)&tempPage);
        if(errorCWB == CWB_SUCCESS)
        {
          (void)CWB_arrayRemoveElt (player_loc->displayPageArray, insertionIndex - 1);
        }
        insertionIndex--;
    }
}

SYSTEM_STATUS TeletextMagazineAlarmCancelAll(IDP_Player player)
{
  SYSTEM_STATUS               status = CAPPRES_TELETEXT_MAGAZINE_STATUS_OK;
  
  if(player->subDisplayTimerId != SYSTEMALARM_HANDLE_ILLEGAL)
  {
    status = SYSTEMALARM_Cancel(player->subDisplayTimerId);
    if (!(SYSTEM_STATUS_IS_OK (status)))
    {
      CAPPRES_MAGZINE_PRINT_E(("TeletextMagazineAlarmCancelAll : Can't Cancel the flashing Alarm"));
      status = CAPPRES_STATUS_ERROR;
    }
    player->subDisplayTimerId = SYSTEMALARM_HANDLE_ILLEGAL;
  }
  
  if(player->flashTimerId != SYSTEMALARM_HANDLE_ILLEGAL)
  {
    status = SYSTEMALARM_Cancel(player->flashTimerId);
    if (!(SYSTEM_STATUS_IS_OK (status)))
    {
      CAPPRES_MAGZINE_PRINT_E(("TeletextMagazineAlarmCancelAll : Can't Cancel the Sub display Alarm"));
      status = CAPPRES_STATUS_ERROR;
    }
    player->flashTimerId = SYSTEMALARM_HANDLE_ILLEGAL;
  }         
  
  if(player->timeoutSubDisplayTimerId != SYSTEMALARM_HANDLE_ILLEGAL)
  {
    status = SYSTEMALARM_Cancel(player->timeoutSubDisplayTimerId);
    if (!(SYSTEM_STATUS_IS_OK (status)))
    {
      CAPPRES_MAGZINE_PRINT_E(("TeletextMagazineAlarmCancelAll : Can't Cancel the Sub timeout Alarm"));
      status = CAPPRES_STATUS_ERROR;
    }
    player->timeoutSubDisplayTimerId = SYSTEMALARM_HANDLE_ILLEGAL;
  }
  
  return status;
}

