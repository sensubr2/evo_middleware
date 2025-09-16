#ifndef _PLUGIN_MAN_H_
#define _PLUGIN_MAN_H_
#include "pvr_common.h"
#include "plugin_ids.h"
/*****************************************************************************\
  Definitions
\*****************************************************************************/


typedef struct PVR_PIM_PSC_EVENT_
{
	E_PSC_EVENT		 event;
	PSC_EVENT_DATA * pEventData;
} PVR_PIM_PSC_EVENT;

typedef struct PVR_PIM_EXTERNAL_CALL_
{
	int msg_number;
	void *pData;
} PVR_PIM_EXTERNAL_CALL;

typedef enum PVR_PIM_PLUGIN_CONTROL_MSG_TYPE_ {
	PVR_PIM_PLUGIN_CONTROL_MSG_TYPE_UNDEF = 0,

	/*--------------------------------------------------------------------------------------*/
	/* Get Descriptor
		in:
			payload 	= PVR_PIM_PLUGIN_DESCRIPTOR *
			payloadSize = sizeof(PVR_PIM_PLUGIN_DESCRIPTOR *)
		out:
			payload = the plugin descriptor
	*/
	PVR_PIM_PLUGIN_CONTROL_MSG_TYPE_GET_DESCRIPTOR,

	PVR_PIM_PLUGIN_CONTROL_MSG_TYPE_INIT, /* no payload */
	PVR_PIM_PLUGIN_CONTROL_MSG_TYPE_TERM, /* no payload */

	/*--------------------------------------------------------------------------------------*/
	/* PSC Notification
		in:
			payload 	= PVR_PIM_PSC_EVENT * (see declaration above)
			payloadSize = sizeof(PVR_PIM_PSC_EVENT *)
		out:
			N/A
	*/
	PVR_PIM_PLUGIN_CONTROL_MSG_TYPE_PSC_NOTIFICATION,

	/*--------------------------------------------------------------------------------------*/
	/* Private Msg
		in:
			payload		= XMSG *
			payloadSize = sizeof(XMSG *)

		out:
			N/A
	*/
	PVR_PIM_PLUGIN_CONTROL_MSG_TYPE_PRIVATE_MSG,

	/*--------------------------------------------------------------------------------------*/
	/* External Call Msg.
		in:
			payload		= PVR_PIM_EXTERNAL_CALL * (see declaration above)
			payloadSize = sizeof(PVR_PIM_EXTERNAL_CALL *)

		out:
			N/A
	*/
	PVR_PIM_PLUGIN_CONTROL_MSG_TYPE_EXTERNAL_CALL_MSG,

	PVR_PIM_PLUGIN_CONTROL_MSG_TYPE_LAST
} PVR_PIM_PLUGIN_CONTROL_MSG_TYPE;

 /* NOTE: INIT for a plugin can't be called to init after terminated. */
 typedef enum PVR_PIM_PLUGIN_STATE_ {
	PVR_PIM_PLUGIN_STATE_UNDEF = 0,
	PVR_PIM_PLUGIN_STATE_ACTIVE,
	PVR_PIM_PLUGIN_STATE_TERMINATED,
	PVR_PIM_PLUGIN_STATE_FATAL_ERROR,
	PVR_PIM_PLUGIN_STATE_LAST
} PVR_PIM_PLUGIN_STATE;

typedef void PVR_PIM_PLUGIN_PAYLOAD;

typedef XSTATUS (*PVR_PIM_PLUGIN_CONTROL_LISTENER_FUNC) (
	_in_	 PVR_PIM_PLUGIN_CONTROL_MSG_TYPE msgType,
	_in_out_ PVR_PIM_PLUGIN_PAYLOAD *		 payload,
	_in_	 unsigned int					 payloadSize);
	/* The payload should be copied by the plugin if needed after returning. */

#define PVR_PIM_PLUGIN_DESCRIPTOR_VERSION (1)
#define PVR_PIM_MAX_PLUGIN_NAME_LEN (64)
#define PVR_PIM_MAX_PLUGIN_DEPENDENCIES (8)

/* Plugin Descriptor. */
typedef struct PVR_PIM_PLUGIN_DESCRIPTOR_ {
	unsigned int						 descriptorVersion;
	unsigned int						 pluginVersion;					
	PVR_PIM_PLUGIN_ID					 pluginID;
	char								 pluginName[PVR_PIM_MAX_PLUGIN_NAME_LEN + 1];

	/* Dependency list size. currently unimplemented. */
	PVR_PIM_PLUGIN_ID					 dependencies[PVR_PIM_MAX_PLUGIN_DEPENDENCIES];
	unsigned int						 numOfDependencies;
} PVR_PIM_PLUGIN_DESCRIPTOR;

/*****************************************************************************\
  Functions prototypes
\*****************************************************************************/
PUBFUNC XSTATUS PVR_PIM_Init(void); /* Init the PVR_PIM module. No Plugins are started by this API. */
PUBFUNC XSTATUS PVR_PIM_Term(void); /* Terminate all Plugins and terminate the PVR_PIM module. */


/*
 Future: 
 Dependency handling (currently unimplemented):
 
 API PVR_PIM_InitPlugin() to Starting a Plugin x:
 1. Start all plugins that the starting plugin depends on, if not running.
 2. Mark any plugin started as a result of this start, as "auto-started".

 3. If one or more of the dependencies fails to start, stop all the running plugins
    started by this plugin (execute #6, below). Fail this start.

 4. If successful, mark the plugin as "started externally".
 
 API PVR_PIM_TermPlugin() Stopping a plugin x:

 5. If any plugin which depends on the stopping plugin is running, don't allow the stop.
 6. Stop all the plugins which this one depends on, if they are marked as "auto-started" and
    no other running plugin is depending on them.

 API PVR_PIM_Notify() to plugIns

 7. Store a "notification level" associated with the plugin.
    Calculate this "notification level" as follows when starting the plugin, after starting
	the dependencies:

	a. A plugin with no dependencies gets "notification level" 0.
	b. Find the highest "notification level" of all plugin's dependencies.
	c. Add one to this level and this will be the notification level for the plugin.

 8. When notifying plugins, notify all plugins at level 0, then 1, etc..until all notified.
 
*/

/*----------------------------------------------------------------------------------------------*/
/* Initialize a PlugIn.  If PVR_PIM_PLUGIN_ID_ALL is passed, initialize all registered plugins */
/* Returns: 
		XSTATUS_PLUGIN_WRONG_STATE:    If plugin state doesn't allow InitPlugin
		XSTATUS_PLUGIN_NOT_REGISTERED: If plugin not registered
		otherwise: plugin init result status.
*/
PUBFUNC XSTATUS PVR_PIM_InitPlugin(_in_ PVR_PIM_PLUGIN_ID pluginId);

/*----------------------------------------------------------------------------------------------*/
/* Terminates a PlugIn. */
PUBFUNC XSTATUS PVR_PIM_TermPlugin(_in_ PVR_PIM_PLUGIN_ID pluginId);

/*----------------------------------------------------------------------------------------------*/
/* Checks if a PlugIn is registered. */
PUBFUNC XSTATUS PVR_PIM_IsPluginRegistered(
	_in_ PVR_PIM_PLUGIN_ID pluginId,
	_out_ XBOOL *isPluginRegistered);

/*----------------------------------------------------------------------------------------------*/
/* Returns a plugin descriptor for registered plugIns. */
/* Can return error XSTATUS_PLUGIN_NOT_REGISTERED */
PUBFUNC XSTATUS PVR_PIM_GetPluginDescriptor(
	_in_ PVR_PIM_PLUGIN_ID pluginId,
	_out_ PVR_PIM_PLUGIN_DESCRIPTOR *pluginDescriptor);


/*----------------------------------------------------------------------------------------------*/
/* Returns the plugin state of a registerd plugin. */
/* Can return error XSTATUS_PLUGIN_NOT_REGISTERED */
PUBFUNC XSTATUS PVR_PIM_GetPluginState(
	_in_ PVR_PIM_PLUGIN_ID pluginId,
	_out_ PVR_PIM_PLUGIN_STATE *pluginState);

/*----------------------------------------------------------------------------------------------*/
/* Call all active plugins' callbacks, ordered by dependencies. */
PUBFUNC XSTATUS PVR_PIM_Notify(_in_ E_PSC_EVENT event,
							   _in_ PSC_EVENT_DATA *pEventData);

/*----------------------------------------------------------------------------------------------*/
/* This API is called by the PVR to deliver messages in the PIM message range to the appropriate plugin. */
/* Checks the type of the msg to see to what plugin to deliver the message. */
PUBFUNC XSTATUS PVR_PIM_ReceiveMsg(_in_ XMSG *pMsg);

/* This section exports Plugin APIs. - move to separate file. */
#include "ppc.h"
#define BEGINREGS
#define REGENTRY(plugin_id, fname, datatype, msg_id) XSTATUS fname(datatype d); 
#define ENDREGS
#include plugin_function_registry_table.h
#endif
