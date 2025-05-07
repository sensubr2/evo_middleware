#ifndef __N_DECODE_H
#define __N_DECODE_H

/***********************************************************************************************************************************/
/***********************************************************************************************************************************/
/********                                                                                                                                                                             ********/
/********                       Copyright I.D.P. (INTERACTIF DELTA PRODUCTION, S.A.) © 1999                                                             ********/
/********                       All Rights Reserved.                                                                                                                        ********/
/********                                                                                                                                                                             ********/
/***********************************************************************************************************************************/
/***********************************************************************************************************************************/

#include "ttx_idp_bloc.h"


/*------------------------------------------------------------------------------------------
//
//  Mapping CHAR
//
//----------------------------------------------------------------------------------------*/

#define TTXPAGESIZE     984

#define TTXNBLINE         25

#define TTXFIRSTCHAR    6
#define TTXLASTCHAR     45

#define TTXOFFSETCLUT  0

/*------------------------------------------------------------------------------------------
//
//  types
//
//----------------------------------------------------------------------------------------*/

typedef struct
{
    unsigned short        X, Y;
    unsigned char           ascii;
    
} Type_Caractere_G2;


/*------------------------------------------------------------------------------------------
//
//  prototypes
//
//----------------------------------------------------------------------------------------*/

extern  TD_TLTXT_bloc_ressource         *ParsePage                  ( IDP_Player player,CAPPRES_TTX_page * cappres_ttx_page);
extern  TD_TLTXT_bloc_ressource         *ParseHeader                ( IDP_Player player,unsigned char * unsc);
extern  void                                      ReleasePage                 ( IDP_Player player );
extern  void                                      ReleaseHeader             ( IDP_Player player );
extern  short                                     GetLanguage                 ( CAPPRES_TTX_page * cappres_ttx_page);
extern  TltxtType                               GetTeletexteType        ( CAPPRES_TTX_page * cappres_ttx_page);
extern  char                                      GetFastTextPageNumber ( CAPPRES_TTX_page * cappres_ttx_page, short sht, uint8_t * ut8_1, uint8_t * ut8_2, uint16_t * ut16_1);
extern  short                                   GetFirstPageNumber      ( CAPPRES_DRIVER_PACKET_8_30 * cappres_driver_packet_8_30);


#endif
