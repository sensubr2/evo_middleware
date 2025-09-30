/*
	plstyle_default.c
	Copyright(c) 2007-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_USE_PLATE_DEFAULT_SKIN
/* for backward-compatibility */
#define SLIM_CONFIG_USE_PLATE_DEFAULT_STYLE
#endif


#ifdef SLIM_CONFIG_USE_PLATE_DEFAULT_STYLE

/* alignment by union trick */
#define PLATE_CONFIG_ALIGNMENT_BY_UNION



struct TPLStyle_DefaultStyleBinary_ {
#ifdef PLATE_CONFIG_ALIGNMENT_BY_UNION
	union {
		slim_byte fData[SLIM_CONFIG_CC_STRUCTALIGN];
		slim_int fDummy;
	} u;
#else
	slim_byte fData;
#endif
};
typedef struct TPLStyle_DefaultStyleBinary_ TPLStyle_DefaultStyleBinary;


SLIM_PRIVATE SLIM_ROM TPLStyle_DefaultStyleBinary cSlim_DefaultStyle[] = {
#ifdef SLIM_CONFIG_CC_BIGENDIAN
#include "default_style_resolve_be.h"
#else
#include "default_style_resolve_le.h"
#endif
};

void
PLDefaultStyle_GetDefaultStyle(slim_byte **out_ptr, slim_int *out_size)
{
#ifdef PLATE_CONFIG_ALIGNMENT_BY_UNION
	SLIM_ASSERT((void *)&cSlim_DefaultStyle[0] == (void *)&cSlim_DefaultStyle[0].u.fData[0]);
#endif

	*out_ptr = (slim_byte *)&cSlim_DefaultStyle[0];
	*out_size = sizeof(cSlim_DefaultStyle);
}


#else  /* SLIM_CONFIG_USE_PLATE_DEFAULT_STYLE */


void
PLDefaultStyle_GetDefaultStyle(slim_byte **out_ptr, slim_int *out_size)
{
	*out_ptr = (slim_byte *)slim_nil;
	*out_size = 0;
}

#endif	/* SLIM_CONFIG_USE_PLATE_DEFAULT_STYLE */
