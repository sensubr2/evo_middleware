/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: milestones API macros include header file

  ===========================================================================

  Written by Ilan Cohen
  12/1/2007
\*****************************************************************************/

#ifndef _MIL_DEBUG_API_
#define _MIL_DEBUG_API_


#define NO_MIL_DEBUG

#ifdef NO_MIL_DEBUG

#define MIL_LOG_0(stat, mil_id)

#define MIL_LOG_1(stat, mil_id, p1)

#define MIL_LOG_2(stat, mil_id, p1, p2)

#define MIL_LOG_3(stat, mil_id, p1, p2, p3)

#define MIL_LOG_4(stat, mil_id, p1, p2, p3, p4)

#define MIL_LOG_5(stat, mil_id, p1, p2, p3, p4, p5)

#define MIL_LOG_6(stat, mil_id, p1, p2, p3, p4, p5, p6)

#define MIL_LOG_7(stat, mil_id, p1, p2, p3, p4, p5, p6, p7)

#define MIL_LOG_8(stat, mil_id, p1, p2, p3, p4, p5, p6, p7, p8)

#endif

#endif
