/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: OTV/XTVFS files synchronization

  ===========================================================================
  VSS file:    $Workfile: OfsSync.c $    $Revision: 3 $
  VSS last change:    $Author: Szak $    $Date: 12/01/03 9:37 $    $Modtime: 12/01/03 9:35 $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
/* project include files */
#include "xtvfs.h"
#include "ofssync.h"
#include "xtvfs_xdebug.h"
XDEBUG_DEFINE_FILE("ofssync.c",XFS)
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static int s_bSyncOn = 1;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/*---------------------------------------------------------------------------*/
void OfsSyncSwitch(int on)
/*!<
  \Description: Switch On/Off OTV/XTVFS files synchronization
  \Parameters: 
      \- on : if 1 - Switch On OTV/XTVFS files synchronization; 0 - Off 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(OfsSyncSwitch) /* automatically added */ 
	s_bSyncOn = on;
	/* Remove the print becuase this function can be called before the H/W which support 
	   the print is ready (UART for example) */
/*	
	if(!on)
			XDEBUG_ERROR_0(0u," SZ@NDS !!!!! OTV/XTVFS files synchronization switced off !!!!!");
*/
}


/*---------------------------------------------------------------------------*/
int OfsSync( void )
/*!<
  \Description: OTV/XTVFS files synchronization
  \Parameters: 
  \Returns: 1, if OtvTable was changed
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(OfsSync) /* automatically added */ 
	int b_write_table = 0;
	if(s_bSyncOn){
		b_write_table = !OtvFsCheck();
		FsOtvCheck();
		OtvFsDump();
	} else {
			XDEBUG_ERROR_0(0u," SZ@NDS !!!!! OTV/XTVFS files synchronization switched off !!!!!");
	}
	return b_write_table;
}

