
#include <stdio.h>
#include <stdlib.h>
//#include <common.h>
#include <ucos.h>

/* header files at settop */
#include "bstd.h"
#include "bkni.h"

#include "type.h"
#include "hditype.h"

/* hdicable.h */
#include "hdicable.h"
HDI_STATUS CORERequestCableRxDataBuffer(
		USHORT length,
		void **buffer)
{
	*buffer = (void *) malloc(length);
	return OK;
}	/* end of CORERequestCableRxDataBuffer() */

