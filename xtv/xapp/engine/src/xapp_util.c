/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

   

  
  ===========================================================================
   File name: xapp_util.c    Author: eorian  Date: 23/02/06

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xapp.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Private Functions Definitions
\*****************************************************************************/

/*****************************************************************************/
/* General definitions section */


/*****************************************************************************\
  \Functions Implementation
\*****************************************************************************/

/* utils */

/*===========================================================================*/
XSTATUS XAPP_UTIL_Init ( void )  
/*!<
  \Description: Initializes the XAPP_UTIL module
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{

	return XSTATUS_OK ;
}


/*===========================================================================*/
XSTATUS XAPP_UTIL_DiskFreeSizeInSeconds ( _out_ XDURATION * duration ) 
/*!<
  \Description: 
  \Parameters:
      \- duration
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS status ; 

	status = XUTIL_DiskFreeSizeInSeconds ( duration ) ;
	XAPP_Debug ( status, "XUTIL_DiskFreeSizeInSeconds: duration [%d], returned status [%d]", duration , status) ;

	return XSTATUS_OK ;
}
//Snigdhad:Added this function to get the time in hh:mm:ss format.We can use this function in several ways.
void Get_pctime_strformat()
{
struct tm *timeptr;
time_t tm;

tm = time(NULL);
	timeptr = localtime(&tm);
	asctime(timeptr);

//	XAPP_Debug ( XSTATUS_OK, "%d In function %d:%d:%d: hour %d min %d sec %d",x,timeptr->tm_year,timeptr->tm_mon+1,timeptr->tm_mday,timeptr->tm_hour,timeptr->tm_min,timeptr->tm_sec) ;
	XAPP_Debug ( XSTATUS_OK, "Time:-----  %d : %d : %d",timeptr->tm_hour,timeptr->tm_min,timeptr->tm_sec) ;

}

