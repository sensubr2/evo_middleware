/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:			daVinci CDI
  Component:		daVinci Graphics Library for CDI Builds
  CVS Module		middleware/davinciCDI

  $Id: DynamicARGB.c,v 1.8 2005/06/03 17:27:25 steve Exp $

*************************************************************************** */

#include <stddef.h>
#include <string.h>	/* for memmove */
#include "type.h"

#include "davinciapi.h"
#include "davinciconfig.h"
#include "davinciheap.h"
#include "davinci2d.h"
#include "dynamicargb32common.h"

int32_t dyn32bitLock( DavinciCanvas *canvas )
{
    DynamicARGBDriverData *dd = (DynamicARGBDriverData *)canvas->driverData;


    return acquireCMMBitmapBuffer(dd->bmhandle, &dd->lockCount, (void **)&dd->bitmap);
}

/* ************************************************************************ */

int32_t dyn32bitUnLock( DavinciCanvas *canvas )
{
    DynamicARGBDriverData *dd = (DynamicARGBDriverData *)canvas->driverData;

    return releaseCMMBitmapBuffer(dd->bmhandle, &dd->lockCount, (void **)&dd->bitmap);
}


