/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:			daVinci CDI
  Component:		daVinci Graphics Library for CDI Builds
  CVS Module		middleware/davinciCDI

  $Id: dynamiccommon.c,v 1.8 2005/06/03 17:27:25 steve Exp $

*************************************************************************** */

#include <stddef.h>
#include <string.h>	/* for memmove */
#include "type.h"
#include "ucos.h"

#include "davinciapi.h"
#include "davinciconfig.h"
#include "davinciheap.h"
#include "davinciglob.h"

int32_t acquireCMMBitmapBuffer(DAVINCI_MEM_HANDLE bmhandle, int32_t *updateCount, void **bitmap)
{

    daVinciGLOB_dynLock(0);
    if((*updateCount) == 0)
    {
        *bitmap = daVinciHEAP_lock(bmhandle);

        if(*bitmap == NULL)
        {
            daVinciGLOB_dynUnLock();
            return ERR_DAVINCI_FAILED;
        }
    }
    (*updateCount)++;
    daVinciGLOB_dynUnLock();


    return ERR_DAVINCI_OK;
}

int32_t releaseCMMBitmapBuffer(DAVINCI_MEM_HANDLE bmhandle, int32_t *updateCount, void **bitmap)
{

    daVinciGLOB_dynLock(0);
    (*updateCount)--;

    if ((*updateCount) == 0)
    {
        daVinciHEAP_unlock(bmhandle);
        *bitmap = NULL;
    }

    daVinciGLOB_dynUnLock();
    return ERR_DAVINCI_OK;
}



