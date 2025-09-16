/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: StreamFileTest.c $    $Revision: 9 $
  VSS last change:    $Author: Obeneliy $    $Date: 24/09/03 14:36 $    $Modtime: 24/09/03 14:36 $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "xtvdisk.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MAX_BAD_SECTORS 2
/*****************************************************************************\
  \Constants
\*****************************************************************************/
static XULONG s_bad_sector[MAX_BAD_SECTORS];
static int last = -1;

/*****************************************************************************\
  \Variables
\*****************************************************************************/
 
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
XSTATUS add_bad_sector (XULONG lba);
void remove_bad_sector (XULONG lba,XUSHORT count);
XBOOL check_bad_sector (XULONG lba,XUSHORT count);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

XSTATUS add_bad_sector (XULONG lba)
{
	/*assert(last <= MAX_BAD_SECTORS);*/
	if((last+1) == MAX_BAD_SECTORS)
		return X_ERROR;
	last++;
	s_bad_sector[last] = lba;
	return X_OK ; 
}

void remove_bad_sector (XULONG lba,XUSHORT count)
{
	int idx=0;

	/*assert(count);count cannot be less then 1*/
	for(idx = 0; idx <= last; idx++)
	{
		if((lba <= s_bad_sector[idx]) && ((lba+count-1) >= s_bad_sector[idx]))
		{
		    if (idx > 0)
		    {
				s_bad_sector[idx-1] = s_bad_sector[last];
				last--;
		    }
		}
	}
}

XBOOL check_bad_sector (XULONG lba,XUSHORT count)
{
	int idx;

	/*assert(count == 0);count cannot be less then 1*/
	for(idx = 0; idx <= last; idx++)
	{
		if((lba <= s_bad_sector[idx]) && ((lba+count-1) >= s_bad_sector[idx]))
			return TRUE;
	}
	return FALSE;
}
