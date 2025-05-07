/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:			daVinci CDI
  Component:		daVinci Graphics Library for CDI Builds
  CVS Module		middleware/davinciCDI

  $Id: daVinciSE.h,v 1.1 2004/06/14 14:00:49 steve Exp $

*************************************************************************** */

#ifndef __daVinciSE_h__
#define __daVinciSE_h__

#include "davinci2d.h"

extern int32_t spriteEngineBlit_NoTransform( DavinciCanvas *dest, int32_t x1, int32_t y1, int32_t x2, int32_t y2, DavinciCanvas *src, int32_t sx, int32_t sy, int32_t sw, int32_t sh, int32_t noTransparentPixels );
extern int32_t spriteEngineBlit_Rot90Transform( DavinciCanvas *dest, int32_t x1, int32_t y1, int32_t x2, int32_t y2, DavinciCanvas *src, int32_t sx, int32_t sy, int32_t sw, int32_t sh );
extern int32_t spriteEngineBlit_Rot180Transform( DavinciCanvas *dest, int32_t x1, int32_t y1, int32_t x2, int32_t y2, DavinciCanvas *src, int32_t sx, int32_t sy, int32_t sw, int32_t sh );
extern int32_t spriteEngineBlit_Rot270Transform( DavinciCanvas *dest, int32_t x1, int32_t y1, int32_t x2, int32_t y2, DavinciCanvas *src, int32_t sx, int32_t sy, int32_t sw, int32_t sh );
extern int32_t spriteEngineBlit_MirrorTransform( DavinciCanvas *dest, int32_t x1, int32_t y1, int32_t x2, int32_t y2, DavinciCanvas *src, int32_t sx, int32_t sy, int32_t sw, int32_t sh );
extern int32_t spriteEngineBlit_MirrorRot90Transform( DavinciCanvas *dest, int32_t x1, int32_t y1, int32_t x2, int32_t y2, DavinciCanvas *src, int32_t sx, int32_t sy, int32_t sw, int32_t sh );
extern int32_t spriteEngineBlit_MirrorRot180Transform( DavinciCanvas *dest, int32_t x1, int32_t y1, int32_t x2, int32_t y2, DavinciCanvas *src, int32_t sx, int32_t sy, int32_t sw, int32_t sh );
extern int32_t spriteEngineBlit_MirrorRot270Transform( DavinciCanvas *dest, int32_t x1, int32_t y1, int32_t x2, int32_t y2, DavinciCanvas *src, int32_t sx, int32_t sy, int32_t sw, int32_t sh );

#endif /* __daVinciSE_h__ */
