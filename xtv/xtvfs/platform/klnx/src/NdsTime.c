/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: NdsTime.c $    $Revision: 1 $
  VSS last change:    $Author: Szak $    $Date: 8/04/04 18:05 $    $Modtime: 5/17/04 6:19 $
  
\*****************************************************************************/


#include "xtvfs.h"
#include "xtvporting.h"

/*---------------------------------------------------------------------------*/
unsigned long XtvCurrentTime()
/*
  \Description: Generic current time function used by XTVFS,   uses NDS_OS_Get_Time_In_Ticks
  \Returns:     Returns the current time in milliseconds
\*---------------------------------------------------------------------------*/
{
	return ( ( X_NDS_OS_Get_Time_In_Ticks() * 1000UL )/ X_NDS_OS_Time_Tick_Per_Sec() );
}
