/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: DirectTvPlatformConst.c $    $Revision: 3 $
  VSS last change:    $Author: Szak $    $Date: 8/04/04 17:53 $    $Modtime: 7/29/04 14:00 $
  
\*****************************************************************************/

const int g_StreamAllocationUnit = 4224; /* 2 times the minimum cluster size which is 2112 sectors */ 
const int g_XTVFS_PacketSize = 132;
const char *xtvfs_StreamAllocation_str =
	"@(#)XTVFS.StreamAllocationUnit = " "4224";

