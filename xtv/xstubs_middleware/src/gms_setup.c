/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "xdebug_ng.h" 
#include "xt_t048.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, GMS)
#ifndef min
# define min(a,b) ((a)>(b)?(b):(a))
#endif

/*****************************************************************************\
  \Constants
\*****************************************************************************/

#define MAX_LANGUAGE_LENGTH		3

/*****************************************************************************\
  \Variables
\*****************************************************************************/


static char SETUP_FavoriteAudioLang[MAX_LANGUAGE_LENGTH];
static char SETUP_FavoriteSubtitleLang[MAX_LANGUAGE_LENGTH];


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
XSTATUS XMW_SETUP_SetFavoriteAudioLangs(_in_out_ XDATA* pLangs)
{
	strncpy (SETUP_FavoriteAudioLang, (char*)pLangs->data, MAX_LANGUAGE_LENGTH);

	return (XSTATUS_OK);
}

/*===========================================================================*/
XSTATUS XMW_SETUP_GetFavoriteAudioLangs(_in_out_ XDATA *pLangs)
{
	pLangs->length = min(strlen(SETUP_FavoriteAudioLang) , MAX_LANGUAGE_LENGTH);
	strncpy ((char *)pLangs->data, SETUP_FavoriteAudioLang, MAX_LANGUAGE_LENGTH);

	return (XSTATUS_OK);
}

/*===========================================================================*/
XSTATUS XMW_SETUP_SetFavoriteSubtitleLangs(_in_out_ XDATA* pLangs)
{
	strncpy (SETUP_FavoriteSubtitleLang, (char *)pLangs->data, MAX_LANGUAGE_LENGTH);

	return (XSTATUS_OK);
} 

/*===========================================================================*/
XSTATUS XMW_SETUP_GetFavoriteSubtitleLangs(_in_out_ XDATA *pLangs)
{
	pLangs->length = min(strlen(SETUP_FavoriteSubtitleLang) , MAX_LANGUAGE_LENGTH);
	strncpy ((char *)pLangs->data, SETUP_FavoriteSubtitleLang, MAX_LANGUAGE_LENGTH);

	return (XSTATUS_OK);
}

/*===========================================================================*/
XSTATUS XMW_SETUP_SetClosedCaptions(_in_ XBOOL on)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/
XSTATUS XMW_SETUP_GetClosedCaptions(_out_ XBOOL *pOn)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/
XSTATUS XMW_SETUP_SetShowRedundantSubtitle(_in_ XBOOL show)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/
XSTATUS XMW_SETUP_GetShowRedundantSubtitle(_out_ XBOOL *pShow)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/
XSTATUS XMW_SETUP_SetLangsInfo(_in_out_ XUCHAR* pLangs)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/
XSTATUS XMW_SETUP_GetLangsInfo(_in_out_ XUCHAR* pLangs)
{
	return (XSTATUS_OK);
} 
