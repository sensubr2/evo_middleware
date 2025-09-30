#ifndef  _MHWMEMORY_H_
#define  _MHWMEMORY_H_

/*
 * Copyright (c) CANAL+ Technologies All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
*  be used, copied, modified, distributed or transmitted, in any form or
*  by any means, without the prior written permission of CANAL+
 Technologies. */



/*
**  PROJET       : MHW+
**  PACKAGE      : Memory
**
**  COMPONENT    : MhwMemory.h
**  VERSION      :
**
**  IDENTIFIER   : $Id: MhwMemory.h,v 1.21 2001/06/08 10:52:44 htaleb Exp
$ **
**  CREATION     : 20 Avril 2000 (14:13)
**  AUTHOR       : Hassan TALEB **
**  MODIFICATION : 31 Octobre 2003 (16:33)
**  BY           : Mathieu GROSS (mgross)
**  EVOLUTION    :
**  $No-Log: MhwMemory.h,v $ ** **
**  COMMENTS     :
**
*/

/*! \file MhwMemory.h
  \brief Memory Manager public interfaces
  \author Hassan TALEB
  \date 1998-2001
 */
/*!\addtogroup MEMORY
 * Memory management interfaces
 * @{
 */
#include <MhwMemoryDefs.h>

typedef	struct	_MhwMemHash MhwMemHash;


#ifdef	MHWMEMORY_GENERATING
#include <protofMhwMemory.h>
#else
#include <protoMhwMemory.h>
#endif

/*! @} */
#if	(! defined(__MHWMEMORY_GENERATING__))
#include <MhwMemoryMacrosDebug.h>
#endif


#endif /*_MHWMEMORY_H_*/
