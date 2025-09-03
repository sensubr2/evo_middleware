
//#include <common.h>
#include <ucos.h>

/* header files at settop */
#include "bstd.h"
#include "bkni.h"

#include "type.h"
#include "hditype.h"
#include "hdiosd.h"

HDI_STATUS CORESetOSDCapability (BOOLEAN      OSD_625_line,
                                 COLOUR_DEPTH supported_colours)
{
	return FEATURE_NOT_IMPLEMENTED;
}

HDI_STATUS CORESetOSDFormats(OSD_FORMATS formats)
{
	return OK;
}

HDI_STATUS CORESetOSDAreaCapability (USHORT  max_areas,
                                            BOOLEAN overlap_diff_format_areas)
{
    return FEATURE_NOT_IMPLEMENTED;
}


