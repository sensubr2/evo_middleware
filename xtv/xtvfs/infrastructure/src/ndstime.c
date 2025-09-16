/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: NdsTime.c $    $Revision: 2 $
  VSS last change:    $Author: Obeneliy $    $Date: 15/04/04 16:11 $    $Modtime: 15/04/04 16:11 $
  
\*****************************************************************************/
#ifndef __KERNEL__


#include "xtvfs.h"
#include "xtvporting.h"

/*---------------------------------------------------------------------------*/
unsigned long XtvCurrentTime()
/*
  \Description: Generic current time function used by XTVFS,   uses X_NDS_OS_Get_Time_In_Ticks
  \Returns:     Returns the current time in milliseconds
\*---------------------------------------------------------------------------*/
{
	return ( ((unsigned long) X_NDS_OS_Get_Time_In_Ticks() * 1000 )/ X_NDS_OS_Time_Tick_Per_Sec() );
}
#endif /*__KERNEL__ */
