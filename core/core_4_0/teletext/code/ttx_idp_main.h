/***********************************************************************************************************************************/
/***********************************************************************************************************************************/
/********                                                                                                                                                                             ********/
/********                       Copyright I.D.P. (INTERACTIF DELTA PRODUCTION, S.A.) © 1999                                                             ********/
/********                       All Rights Reserved.                                                                                                                        ********/
/********                                                                                                                                                                             ********/
/***********************************************************************************************************************************/
/***********************************************************************************************************************************/



#ifndef __IDP_MAIN_H
#define __IDP_MAIN_H

#include "tlt_driver.h"
#include "tlt_idp.h"
#include "ttx_idp_bloc.h"
#include "ttx_idp_decode.h"
#ifndef MH_CORE_4_0_TTXT
#include "systemalarm.h"
#endif


#define   NO_SUBTITLING_MODE          -1

#define   TAILLE_HEADER_DATA                    32
#define   NOMBRE_CARACTERE_NO_PAGE    8                         /* Partie "P100" ou "P1??" de la premiere ligne */
#define   NOMBRE_CARACTERE_HORLOGE    8                         /* Partie horloge a la fin de la premiere ligne */
#define   BASE_HEADER_DANS_LIGNE_0    NOMBRE_CARACTERE_NO_PAGE  /* Header positionne en N_TLTNUM_ligne_0[8]     */


#define CAPPRES_MAGAZINE_IDP_PLAYER_THREAD                      "CAPPRES_Magazine_Idp_Player_Thread"



/******************************************************************************************/
/*******                                    Fonts                                  *******/
/******************************************************************************************/

extern  unsigned short      g0      [];
extern  unsigned short      g1      [];
extern  unsigned short      g1_s    [];
extern  unsigned short      g2      [];

typedef struct
{
  uint8_t     default_g0;
  uint8_t     default_g2;
  uint8_t     second_g0;
  uint8_t     second_g2;
  uint8_t     default_national_option;
  uint8_t     second_national_option;
} CAPPRES_Language;

/******************************************************************************************/
/*******              Tableau de gestion des requetes aux driver teletexte          *******/
/******************************************************************************************/



#define   TAG_REQUETE_X0        0x7FFFFFFF
#define   TAG_REQUETE_X30       0x7FFFFFFE
#define   REQUEST_FAILED_TIME   30000


typedef struct
{
  unsigned short    page_no;
  uint32_t            request_tag;
  /*system_timer      *timer;  */
} request_page;


/******************************************************************************************/
/*******                  Memoire Cache et pile de bufferisation                    *******/
/******************************************************************************************/


#define   NMAX_CACHE      50    /* Nombre max de pages dans la cache */


typedef struct
{
    unsigned long         request_tag;
    short                 page;
    short                 subpage;
    CAPPRES_DRIVER_page_data    *ptr;

} PageCache;

typedef enum
{
    BOX_UNUSED,
    BOX_STARTED,
    BOX_ENDED
} TYP_Box;


/******************************************************************************************/
/*******                          Memoire Interne                                   *******/
/******************************************************************************************/


#define   VALEUR_NOMBRE_PAGE_MEMORISEE          24
#define   BUFFER_DE_PAGES                   (NMAX_CACHE + 5)
#define   MAX_BLOCS                         (2 * (NB_LINES_MAX * NB_COLUMN_MAX))
#define   NB_GADGET_BLOCS                   2



/******************************************************************************************/
/*******                  Prototypes de fonctions                                   *******/
/******************************************************************************************/

extern  TE_TLTXT_return_value     idp_tltxt_page_request ( IDP_Player player,unsigned long request_tag, unsigned char request_flags,unsigned short page_number,  unsigned short page_subcode, unsigned long packet_mask, short ind);
extern  void                            AllocateCache       ( IDP_Player player );
extern  void                            DesallocateCache    ( IDP_Player player );
extern  void                            AjoutePageCache ( IDP_Player player,short sht, short sht1, unsigned long ulg);
extern  void                            Empile          ( IDP_Player player,short sht, short sht1, CAPPRES_DRIVER_page_data * cappres_driver_page_data, unsigned long ulg);
extern  char                            UpdatePageCache ( IDP_Player player,CAPPRES_DRIVER_page_data * cappres_driver_page_data);
extern  void                            SupprimePageCache   ( IDP_Player player,short sht );
extern  void                            ChangeLangue        ( IDP_Player player,short sht);
extern  void                            AfficheHeader       ( IDP_Player player);
extern  TD_TLTXT_bloc_ressource   *N_TLTNUM_AllocBloc   ( IDP_Player player,char chr);
extern  void                            N_TLTNUM_DesallocBloc   ( IDP_Player player,char chr);
extern  char                            *N_TLTNUM_AllocString   ( IDP_Player player,char chr, short sht);
extern  void                            N_TLTNUM_DesallocString( IDP_Player player,char chr);
extern  void                            UpdateModeTransparent   ( IDP_Player player);
extern  void                      PrepareCache(IDP_Player player);
extern  void                      N_TLTNUM_EffaceOSDTeletexte(IDP_Player player);


/******************************************************************************************/
/*******                              Player IDP                                   *******/
/******************************************************************************************/
typedef struct IDP_Player_Tag_
{
  /* Bitmap de travail */
  TYP_N_TLTNUM_bitmap                     N_TLTNUM_bitmap;

  CAPPRES_DRIVER_page_data                   *N_TLTNUM_curr_page;
  TD_TLTXT_bloc_ressource              *N_TLTNUM_curr_page_blocs;
  CAPPRES_DRIVER_PACKET_X0                    N_TLTNUM_curr_packet_X0;
  int8_t                                        N_TLTNUM_packet_X0_Init;
  CAPPRES_DRIVER_PACKET_8_30                  N_TLTNUM_curr_packet_8_30;
  uint16_t                                    N_TLTNUM_curr_page_number_entree;         /* No de la page courante ENTREE PAR L'UTILISATEUR      */
  uint16_t                                    N_TLTNUM_curr_page_number_request;        /* No de la page courante DONT LE REQUEST A ETE FAIT    */
  uint16_t                                    N_TLTNUM_curr_page_number;                        /* No de la page courante AFFICHEE                      */
  uint16_t                                    N_TLTNUM_last_number_P1,                        /* No des pages P+1 P+2 demandes                      */
                                                  N_TLTNUM_last_number_P2;
  int16_t                                       N_TLTNUM_curr_souspage_number;
  uint16_t                                    N_TLTNUM_page_sommaire_number;
  int8_t                                        N_TLTNUM_en_attente_mode;                         /* En attente de la page courante                     */
  int8_t                                        N_TLTNUM_curr_page_blinking;                    /* Y a-t-il un bloc clignotant dans la page affichée    */

  uint16_t                                    N_TLTNUM_curr_page_flux;                        /* Numero de la page qui passe sur le flux                */

  uint32_t                                    N_TLTNUM_curr_request_tag;                        /* Compteur incremental pour les tag de request         */

  int8_t                                        N_TLTNUM_transparent_mode;                      /* Mode TRANSPARENT                                     */
  int8_t                                        N_TLTNUM_conceal_mode;                            /* Mode CONCEAL/REVEAL                                    */
  int8_t                                        N_TLTNUM_halt_mode;                               /* Mode HALT                                          */
  int8_t                                        N_TLTNUM_zoom_mode;                               /* Mode ZOOM                                          */
  uint16_t                          zoom;
  uint32_t                                    N_TLTNUM_background_fill;
  uint32_t                                    N_TLTNUM_background_fill_motif;

  int8_t                                        N_TLTNUM_mode_teletexte;
  TltxtType                                 N_TLTNUM_mode_subtitling;

  int8_t                                        N_TLTNUM_flash;
  int8_t                                        N_TLTNUM_Sous_titre_seul;/* Flag mode de teletext
                                                                                              0 : Mode non initialisé
                                                                                              1 : Mode soustitres SEULS
                                                                                              2 : Mode teletext complet
                                                                                         */
  /** Tableaux de gestion des Fontes & Langues  **/
  uint32_t                                    N_TLTNUM_language_offsets[NB_LANGUAGE];
  uint8_t                                       N_TLTNUM_language;
  /*CAPPRES_Language                N_TLTNUM_language*/
  request_page                            N_TLTNUM_request_en_cours[NB_REQ_MAX];/* Tableau des requetes en cours au driver teletext */
  uint32_t                                    REQUEST_TIMER_TAG[NB_REQ_MAX];

  uint16_t                                    N_TLTNUM_t_TLTNbPageMemo      ;                       /* Nombre de pages (presentes ou non dans le flux) dans la liste predefinie T_TLTBeforDispPage      */
  uint16_t                                   *N_TLTNUM_t_TLTBeforeDispPage ;

  int16_t                                       N_TLTNUM_Premiere_page_liste_fixe;      /* Indice de la premiere page (contigues) de la liste predefinie T_TLTBeforDispPage dans le cache   */
  uint16_t                                    N_TLTNUM_Nb_page_liste_fixe;                /* Nombre de pages (reellement demandées) dans la liste predefinie T_TLTBeforDispPage dans le cache   */

  int16_t                                       N_TLTNUM_dessus_pile;                             /* Indice de la premiere page dans la pile du le cache                                                */
  int16_t                                       N_TLTNUM_base_pile;                             /* Indice de la derniere page dans la pile du le cache                                              */
  int16_t                           N_TLTNUM_Nb_page_pile;                          /* Nombre de pages renseignees dans la pile du le cache                                             */

  PageCache                                *N_TLTNUM_Cache;                         /* MEMOIRE CACHE TOTALE                                                                             */

 /***********************************    Memoire Interne                                ************************************/
  CAPPRES_DRIVER_page_data               *N_TLTNUM_MemoirePages;                    /* BUFFER DE PAGES                              */
  CAPPRES_DRIVER_page_data                page_sous_titre_seul;                                        /* UNE Page pour le mode sous titre seul */
  uint8_t                                *N_TLTNUM_MemoirePages_CTRL;
  TD_TLTXT_bloc_ressource          *N_TLTNUM_MemoireBlocs[NB_GADGET_BLOCS], /* BUFFER DE BLOCS (POUR UNE PAGE)              */
                                         *N_TLTNUM_MemoireBlocs_CTRL    [NB_GADGET_BLOCS],
                                                 *N_TLTNUM_MemoireBlocs_LIM [NB_GADGET_BLOCS]   ;
  char                                     *N_TLTNUM_MemoireString      [NB_GADGET_BLOCS],  /* BUFFER DE STRINGS DE BLOCS (POUR UNE PAGE)   */
                                                 *N_TLTNUM_MemoireString_CTRL[NB_GADGET_BLOCS],
                                                 *N_TLTNUM_MemoireString_LIM    [NB_GADGET_BLOCS];
  uint32_t                                    N_TLTNUM_MemoireBloc_MAX  [NB_GADGET_BLOCS];

  char                                      N_TLTNUM_new_page_string[NOMBRE_CARACTERE_NO_PAGE + 1];
  char                                      N_TLTNUM_last_printf_string[NOMBRE_CARACTERE_NO_PAGE + 1];
  int8_t                                      N_TLTNUM_en_saisie,
                                                  N_TLTNUM_HeaderInit_1, N_TLTNUM_HeaderInit_2;
  char                                      N_TLTNUM_ligne_0[NB_COLUMN_MAX];
  
  /*Attributes  for decode stuff*/
  char                                     decode_bloc_num;
  short                                    Def_X;
  TD_TLTXT_bloc_ressource            *PtrDebLine;
  long                                     mode_header;

  unsigned short                         N_TLTNUM_ActivePosition_X, N_TLTNUM_ActivePosition_Y;
  unsigned short                         N_TLTNUM_Nb_Caracteres_G2;
  unsigned short                         N_TLTNUM_Nb_Caracteres_G0;
  Type_Caractere_G2                  N_TLTNUM_Caracteres_G2[NB_TRIPLET_PACKET_26 * MAX_PACKET_26_NUMBER];
  Type_Caractere_G2                  N_TLTNUM_Caracteres_G0[NB_TRIPLET_PACKET_26 * MAX_PACKET_26_NUMBER];
  
  unsigned char                        *dStart, *dCurr;     /*  Start and Current pointer to data area  */
  unsigned char                        *txtPt;

  long                                     magazine, packNum;  /* Current magazine and packet number        */
  long                                     pageNum;                     /* Current pageNumber                       */

  TD_TLTXT_bloc_ressource           *ttxPageBlocs,        /* Pointer to OpenTV generated blocs      */
                                              ttxCurrBloc;        /* Struct of current bloc                 */
  TD_TLTXT_bloc_ressource           *ttxLigneFirstBloc; /* Dernier bloc d'une ligne                 */

  long                                    ttxPageBlocsCount;    /* Bloc count                               */
  unsigned char                       ttxString[MAX_CHAR];/* Current bloc string                        */

  unsigned char                       spaceMode,
                                              holdMosaicMode, heldMosaic,
                                              mosaicMode, separatedMode, changeMosaicsType,
                                    currSize,
                                              doubleHeightMode,
                                              lastLine,
                                              newline;
  TYP_Box                             ModeBox;
                                    
  /*Attributes needed as an interface with CAPPRES*/
  GFX_PixelFormat                   pixelFormat;
  CAPPRES_MAGAZINE_DISPLAY_Object   capDisplay[1];
  CAPPRES_TTX_Driver                capDriver;
  void*                             bitmap;
  int32_t*                          ptr_data;
  int32_t                           nb_byte_p_line;
  SYSTEMALARM_ALARM_HANDLE          flashTimerId;
  SYSTEMALARM_ALARM_INFO            flashTimerInfo;
  
  CWB_ArrayHeader                   displayPageArray [1];
  SYSTEMALARM_ALARM_HANDLE          subDisplayTimerId;
  SYSTEMALARM_ALARM_INFO            subAlarmInfo;

  SYSTEMALARM_ALARM_HANDLE          timeoutSubDisplayTimerId;
  SYSTEMALARM_ALARM_INFO            timeoutSubAlarmInfo;
  uint32_t                          subPageTimeoutDelay;
  bool                              subIgnoreEmptyPages;
  bool                              displayUpdate; /*used to signal SUBTITLE/TELETEXTE/FLASH transition to clean the OSD*/

}IDP_Player_Tag_;



/******************************************************************************************/
/*******                  Fonctions  du moteur IDP                                 *******/
/******************************************************************************************/
extern void N_TLTNUM_Reponse_TLTX(IDP_Player player,uint32_t   type,uint32_t   packet_mask,uint32_t   data);
extern char N_TTX_InitTELETEXT_TYPE(IDP_Player player);
extern void N_TTX_QuitTELETEXT_TYPE(IDP_Player player);
extern char N_TTX_Init_SUBTITLE_TYPE(IDP_Player player,long page_soustitre);
extern void N_TTX_Quit_SUBTITLE_TYPE(IDP_Player player);
extern char N_TTX_InitTltnum(IDP_Player player,uint16_t initial_page);
extern void N_TTX_QuitTltnum(IDP_Player player);
extern void N_TLTNUM_Display(IDP_Player player);
extern void N_TLTNUM_Undisplay(IDP_Player player);
extern void N_TLTNUM_New_page(IDP_Player player,uint32_t   pageNbr);
extern void N_TLTNUM_Select_previous_page(IDP_Player player);
extern void N_TLTNUM_Select_next_page(IDP_Player player);
extern void N_TLTNUM_Previous_sub_page(IDP_Player player);
extern void N_TLTNUM_Next_sub_page(IDP_Player player);
extern void N_TLTNUM_Transparent_mode(IDP_Player player);
extern void N_TLTNUM_Opaque_mode(IDP_Player player);
extern void N_TLTNUM_Double_height_top(IDP_Player player);
extern void N_TLTNUM_Double_height_bottom(IDP_Player player);
extern void N_TLTNUM_Simple_height(IDP_Player player);
extern void N_TLTNUM_Fasttext(IDP_Player player,short color);
extern void N_TLTNUM_Conceal(IDP_Player player);
extern void N_TLTNUM_Reveal(IDP_Player player);
extern void N_TLTNUM_Rolling_start(IDP_Player player);
extern void N_TLTNUM_Rolling_stop(IDP_Player player);
extern void RemoveAllDisplayElements( IDP_Player   player_loc);
extern SYSTEM_STATUS TeletextMagazineAlarmCancelAll(IDP_Player player);

extern void IDPPlayerSubDisplay (IDP_Player player);
extern void IDPPlayerSubClear (IDP_Player player);
#endif  /* __IDP_MAIN_H */




