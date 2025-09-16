
/*****************************************************************************\
  Private pim_manager datatypes
\*****************************************************************************/

#ifdef PPC
#include "ppc/export/ppc.h"
#endif

#define PVR_PIM_REGISTER_PLUGIN(pluginId, pluginMsgStart, pluginMsgEnd, pluginControlFunc) \
	{pluginId,  pluginMsgStart, pluginMsgEnd, pluginControlFunc, PVR_PIM_PLUGIN_STATE_UNDEF}

static PVR_PIM_REGISTRY_ENTRY PvrPimPluginRegistry[] = {

#ifdef PPC
	PVR_PIM_REGISTER_PLUGIN(
		PVR_PIM_PLUGIN_ID_PPC,
		E_PSC_NOTIFY_INTERNAL_PVR_PIM_MODULE_RANGE_START,
		E_PSC_NOTIFY_INTERNAL_PVR_PIM_MODULE_RANGE_START+6,
		PpcFM_OnPimControlMsg),
#endif

	/* Need one at the end to terminate the comma-separated list. */
	PVR_PIM_REGISTER_PLUGIN(PVR_PIM_PLUGIN_ID_UNDEF, 0, 0, (PVR_PIM_PLUGIN_CONTROL_LISTENER_FUNC)0)
};



