#ifndef _PLUGIN_MAN_COMMON_H_
#define _PLUGIN_MAN_COMMON_H_
#include "pvr_common.h"
#include "plugin_ids.h"

/* Cookbook for adding a plugin: */
 *
 * 1. Add an ID to file "plugins/export/plugin_ids.h"
 *
 * 2. Add an entry to file "plugins/src/manager/inc/plugin_registry_table.h"
 *    defining the new plugin to the Plugin Manager, using the ID added above.
 *    Follow the instructions in that file for adding the registry entry.
 */

/*****************************************************************************\
  Definitions
\*****************************************************************************/

/*----------------------------------------------------------------------------------------------*/
/* This API is called by Plugins to send messages to themselves. */
/* It checks the msg type is in the specific plugin's range (also assert) and sends the msg. */
PKGFUNC XSTATUS PVR_PIM_SendMsg(PVR_PIM_PLUGIN_ID pluginId, _in_ XMSG *pMsg);
#endif
