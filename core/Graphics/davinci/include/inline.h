/* ***************************************************************************
      N D S ( c ) 2 0 1 0   N D S   L t d

  Project:			daVinci 
  Component:		daVinci Graphics Library for CDI & HDI Builds
  Description: Configure compiler specific inline options here.
  $Id: inline.h,v 1.10 2010/10/30 17:29:54 janakiramr Exp $
*************************************************************************** */
#ifndef INLINE_H
#define INLINE_H

#define inline  /* not supported for other compilers */

#ifdef _ICC   
#undef inline   
#define inline __inline
#endif

#ifdef WIN32
#undef inline   
#define inline __inline
#endif

/*
#ifdef __mips__
#undef inline   
#define inline inline
#endif
*/

#endif
