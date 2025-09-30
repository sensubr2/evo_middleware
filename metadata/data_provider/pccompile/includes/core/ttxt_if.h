/*****************************************************************************
*  Copyright (c) 2008 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core version 4.0
*  Task/Module Name    :  Teletext - STB Decoding
*  File Name           :  ttxt_if.h
*  Author              :  Arunagiri PL
*  Originated          :  24/04/2008
*
*  Description         :  Header file for the Interfacing APIs of Teletext Magazine Player
*                      :  
*
******************************************************************************/

#ifndef TTXT_IF_INCLUDED
#define TTXT_IF_INCLUDED

void TeletextMagazineStart ( TAG osd_tag );
void TeletextMagazineStop ( void );
void SetTeletextTransparencyLevel( UBYTE transparency_level);
void HandleTeletextKey (ULONG key);
void CallbackFromPESTask(UBYTE*  aPes,ULONG data_len);

#endif
