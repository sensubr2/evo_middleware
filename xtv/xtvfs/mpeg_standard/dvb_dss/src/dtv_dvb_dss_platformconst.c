/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================

\*****************************************************************************/

/* Cluster size for DVB (188 bytes per packet) and for DSS (130 bytes per packet)
   The minimal stream cluster size is the lowest common denominator of sector size and packets size.
   LCD (512, 188,130) = 1564160 bytes.
   Because this project includes high definition and XPUSH in higher bitrate than in live, the stream
   cluster size will be 2*1564160 = 3128320 bytes = 16640 DVB packets = 24064 DSS packets  = 6110 sectors  */

const int g_StreamAllocationUnit = 6110;
const int g_XTVFS_PacketSize = 0; /* In order not to forget that we can not use this constant because there
								      are two different packet sizes */
const char *xtvfs_StreamAllocation_str =
	"@(#)XTVFS.StreamAllocationUnit = " "6110";

