/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI

  $Id: dynamicargb32common.h,v 1.0 $

*************************************************************************** */

#ifndef DYNAMIC_ARGB16_COMMON_H
#define DYNAMIC_ARGB16_COMMON_H
#include <stddef.h>
#include <string.h> /* for memmove */
#include "type.h"

#include "davinciapi.h"
#include "davinciconfig.h"
#include "davinci2d.h"
#include "davinciheap.h"
#include "davinciglob.h"

typedef struct tagDynamic16bitDriverData
{
    COMMON_DRIVER_DATA_FIELDS
    uint16_t  *bitmap;
    DAVINCI_MEM_HANDLE  bmHandle;
} Dynamic16bitDriverData;

int32_t dyn16bitLock( DavinciCanvas *canvas );
int32_t dyn16bitUnLock( DavinciCanvas *canvas );


#endif/* DYNAMIC_ARGB16_COMMON_H */
