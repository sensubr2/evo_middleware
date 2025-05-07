/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Xtv
*  Task/Module Name    : Service Monitor
*  File Name           : fav_hndl.h
*  Author              : Chris Power
*  Originated          : 22/8/01
*
*  Description         : This is a header file for fav_hndl.c
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   CERQUEIA  $$Date:   May 28 2002 14:39:02  $
*
******************************************************************************/
#ifndef __FAV_HNDL_H__
#define __FAV_HNDL_H__

/* favourite languages stored as:
base address
[num of audio codes]    [au code1 byte1]   [au code1 byte2]   [au code1 byte3]
[au code2 byte1]        [au code2 byte2]   [au code2 byte3]   [au code3 byte1]
[au code3 byte2]        [au code3 byte3]   [au code4 byte1]   [au code4 byte2]
[au code4 byte3]        [au code5 byte1]   [au code5 byte2]   [au code5 byte3]
[num of subtitle codes] [st code1 byte1]   [st code1 byte2]   [st code1 byte3]
[st code2 byte1]        [st code2 byte2]   [st code2 byte3]   [st code3 byte1]
[st code3 byte2]        [st code3 byte3]   [st code4 byte1]   [st code4 byte2]
[st code4 byte3]        [st code5 byte1]   [st code5 byte2]   [st code5 byte3]
*/

/* Size of language code length */
#define ISO639_LANG_CODE_LEN		3

/* Labels to tell Read and Write NvRAM functions the information to which it is refering */
#define SUBTITLE_LANGS  (0)
#define AUDIO_LANGS     (1)

void InitialiseFavouritesSearchArrays(void);
XSTATUS ReadFavouritesFromNvRam(XDATA *langs, USHORT fav_type);
XSTATUS WriteFavouritesToNvRam(const XCDATA *langs, USHORT fav_type);

#endif /* __FAV_HNDL_H__ */

