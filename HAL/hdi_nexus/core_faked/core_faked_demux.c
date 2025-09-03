
#include <ucos.h>

/* header files at settop */
#include "bstd.h"
#include "bkni.h"

#include "type.h"
#include "hditype.h"
#include "xtvtypes.h"

#include "hdidemux.h"
HDI_STATUS CORESetNumDataFilters (
		UBYTE num_data_filters)
{
	return FEATURE_NOT_IMPLEMENTED;
}

HDI_STATUS CORERequestLowSpeedDataTransfer (
		UBYTE  pes_data_filter_id,
		USHORT filter_qualifier,
		USHORT length,
		PACKET_TRANSFER_PARAMS *buffer_params_p)
{
	return FEATURE_NOT_IMPLEMENTED;
}

HDI_STATUS CORERequestSubtitleTransfer (
		UBYTE  pes_data_filter_id,
		USHORT filter_qualifier,
		USHORT length,
		PACKET_TRANSFER_PARAMS *buffer_params_p)
{
	return FEATURE_NOT_IMPLEMENTED;
}

HDI_STATUS CORELowSpeedDataTransferred (
		UBYTE  pes_data_filter_id,
		USHORT filter_qualifier)
{
	return FEATURE_NOT_IMPLEMENTED;
}

HDI_STATUS CORESubtitleTransferred (
		UBYTE  pes_data_filter_id,
		USHORT filter_qualifier)
{
	return FEATURE_NOT_IMPLEMENTED;
}

