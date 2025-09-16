/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: 


\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */

/*****************************************************************************\
  \Constants
\*****************************************************************************/



/*****************************************************************************\
  \Definitions
\*****************************************************************************/


typedef struct _CATALOG_ENTRY {
	char	name[10];
	XULONG	startTime;
	XULONG	duration;
	XBOOL	isKeep;
	XBOOL	isPPV;
	XBOOL	isTemp;
	XBOOL	isRB;
	XBOOL	isForeground;
	XBOOL	isPlaying;
	XULONG	eventStatus;
	XUSHORT expectedLevel;
	
} CATALOG_ENTRY;



/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
void CATALOG_STUB_ReadProgProperties(char *line,  char *seps, 
									int prog_id, XRCM_JOB_HANDLE jobHandle);

