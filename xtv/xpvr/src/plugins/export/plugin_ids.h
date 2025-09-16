#ifndef _PLUGIN_IDS_H_
#define _PLUGIN_IDS_H_

/* For Plugin Manager User:
		This file is already included in "plugins/export/plugin_man.h".
 */

/* For Plugin Writer:
		This file is already included in "plugins/src/inc/plugin_common.h".
		For "cookbook" instructions for adding a plugin, see "plugin_common.h"
 */
					   

/*****************************************************************************\
  Definitions
\*****************************************************************************/

typedef enum PVR_PIM_PLUGIN_ID_ {
	PVR_PIM_PLUGIN_ID_UNDEF = 0,
	PVR_PIM_PLUGIN_ID_ALL,
	PVR_PIM_PLUGIN_FIRST,
	PVR_PIM_PLUGIN_ID_PPC,
	PVR_PIM_PLUGIN_ID_LAST
} PVR_PIM_PLUGIN_ID;
#endif