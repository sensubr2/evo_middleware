/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI

  $Id: dynamicargb32common.h,v 1.0 $

*************************************************************************** */

#ifndef DYNAMIC_ARGB32_COMMON_H
#define DYNAMIC_ARGB32_COMMON_H

uint32_t argb32ToPremultDriverColor(DavinciCanvas *canvas, uint32_t argb);
uint32_t argb32FromPremultDriverColor(DavinciCanvas *canvas, uint32_t argb);

int32_t dyn32bitLock( DavinciCanvas *canvas );
int32_t dyn32bitUnLock( DavinciCanvas *canvas );


#endif/* DYNAMIC_ARGB32_COMMON_H */
