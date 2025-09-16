/******************************************************************************\

  Copyright (C) 2007: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name   	: 			plugin_man.c
  Originated by  	:        	Moshe Pfeffer & Yoni Levi On  : 3/12/2007
  ==============================================================================
  \Implementation Details:
   		This module is responsible for management of the PVR Plugin Management.
\******************************************************************************/
/* To be placed in xstatus error list file */
#define PVR_PLUGIN_ERR_WRONG_STATE		 101
#define PVR_PLUGIN_ERR_NOT_REGISTERED	 102
#define PVR_PLUGIN_ERR_INVALID_PLUGIN_ID 103
#define PVR_PLUGIN_ERR_UNKNOWN_MESSAGE	 104

/******************************************************************************\
  \Include files
\******************************************************************************/
#include "plugin_man.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PLUGIN_MAN", PVR)

typedef struct PVR_PIM_PLUGIN_REGISTRY_ENTRY_ {
	const PVR_PIM_PLUGIN_ID					   pluginId;
	const int								   msgRangeStart;
	const int								   msgRangeEnd;
	const PVR_PIM_PLUGIN_CONTROL_LISTENER_FUNC controlListenerFunc;
	PVR_PIM_PLUGIN_STATE					   pluginState;
} PVR_PIM_REGISTRY_ENTRY;

/******************************************************************************\
  \Variables
\******************************************************************************/
#include "plugin_registry_table.h" /* contains the initialization of the */
								   /* PvrPimPluginRegistry static array  */

/******************************************************************************\
  \Constants
\******************************************************************************/
#define PVR_PIM_PLUGIN_REGISTRY_SIZE (sizeof(PvrPimPluginRegistry)/sizeof(PVR_PIM_REGISTRY_ENTRY) - 1)
#define PVR_PIM_PLUGIN_INDEX_INVALID PVR_PIM_PLUGIN_REGISTRY_SIZE
/******************************************************************************\
  \Function prototypes
\******************************************************************************/

/******************************************************************************\
  \Function bodies
\******************************************************************************/


/* Public Functions */
PUBFUNC XSTATUS PVR_PIM_Init(void)
{
	XSTATUS stat = X_OK;
	unsigned int index;

	if (PvrPimPluginRegistry[0].msgRangeStart < E_PSC_NOTIFY_INTERNAL_PVR_PIM_MODULE_RANGE_START)
	{
		/* Debug: msg range start before plugin manager range start for plugin #0 */
		stat = X_ERROR;
	}
	
	for (index = 0; (index < PVR_PIM_PLUGIN_REGISTRY_SIZE); index++)
	{
		if (PvrPimPluginRegistry[index].msgRangeStart > PvrPimPluginRegistry[index].msgRangeEnd)
		{
			/* Debug: msg range start after end for plugin # <index> */
			stat = X_ERROR;
		} else if (PvrPimPluginRegistry[index].msgRangeEnd >
						E_PSC_NOTIFY_INTERNAL_PVR_PIM_MODULE_RANGE_END) {
			/* Debug: msg range past end of global range for plugin # <index> */
			stat = X_ERROR;

		} else if (index > 0) {
			if (PvrPimPluginRegistry[index].msgRangeStart <=
				PvrPimPluginRegistry[index-1].msgRangeEnd) {
				/* Debug: msg range start overlaps previous message range for plugin # <index> */
				stat = X_ERROR;
			}
		}
	}
	/* ASSERT(stat) */

	return stat;
}

/*--------------------------------------------------------------------------------------------------*/

PUBFUNC XSTATUS PVR_PIM_Term(void)
{
	int index;
	XSTATUS stat = X_OK;
	XSTATUS terminate_stat;

	stat = PVR_PIM_TermPlugin(PVR_PIM_PLUGIN_ID_ALL);
	return stat;
}

/*--------------------------------------------------------------------------------------------------*/

PUBFUNC XSTATUS PVR_PIM_InitPlugin(_in_ PVR_PIM_PLUGIN_ID pluginId)
{
	XSTATUS stat = X_OK;
	unsigned int index;

	stat = getPluginRegistryIndex(pluginId, &index);
	if (stat == X_OK)
	{
		if (PvrPimPluginRegistry[index].pluginState == PVR_PIM_PLUGIN_STATE_UNDEF)
		{
			stat = PvrPimPluginRegistry[index].
						controlListenerFunc(PVR_PIM_PLUGIN_CONTROL_MSG_TYPE_INIT, XNULL, 0);

			if (stat == X_OK)
			{
				PvrPimPluginRegistry[index].pluginState = PVR_PIM_PLUGIN_STATE_ACTIVE;
			} else {
				PvrPimPluginRegistry[index].pluginState = PVR_PIM_PLUGIN_STATE_FATAL_ERROR;
			}
		} else {
			stat = PVR_PLUGIN_ERR_WRONG_STATE;
		}
	}
	return stat;
}

/*--------------------------------------------------------------------------------------------------*/

/* Terminates a PlugIn. */
PUBFUNC XSTATUS PVR_PIM_TermPlugin(_in_ PVR_PIM_PLUGIN_ID pluginId)
{
	XSTATUS stat = X_OK;

	unsigned int index;
	XSTATUS terminate_stat;

	if (pluginId == PVR_PIM_PLUGIN_ID_ALL)
	{
		for (index = 0; index < PVR_PIM_PLUGIN_REGISTRY_SIZE; index++)
		{
			terminate_stat = PVR_PIM_TermPlugin(PvrPimPluginRegistry[index].pluginId);

			if (stat == X_OK)
			{
				stat = terminate_stat;
			}
		}
	} else {
		stat = getActivePluginRegistryIndex(pluginId, &index);
		if (stat == X_OK)
		{
			stat = PvrPimPluginRegistry[pluginId].
						controlListenerFunc(PVR_PIM_PLUGIN_CONTROL_MSG_TYPE_TERM, XNULL, 0);

			if (stat == X_OK)
			{
				PvrPimPluginRegistry[pluginId].pluginState = PVR_PIM_PLUGIN_STATE_TERMINATED;
			} else {
				PvrPimPluginRegistry[pluginId].pluginState = PVR_PIM_PLUGIN_STATE_FATAL_ERROR;
			}
		}
	}
	return stat;
}

/*--------------------------------------------------------------------------------------------------*/

/* Checks if a PlugIn is registered. */
PUBFUNC XSTATUS PVR_PIM_IsPluginRegistered(
	_in_ PVR_PIM_PLUGIN_ID pluginId,
	_out_ XBOOL *isPluginRegistered)
{
	XSTATUS stat = X_OK;
	unsigned int index;
	*isPluginRegistered = XFALSE;

	stat= getPluginRegistryIndex(pluginId, &index);
	if (stat != X_OK)
		*isPluginRegistered = XTRUE;
	}
	return stat;
}

/*--------------------------------------------------------------------------------------------------*/

/* Returns a plugin descriptor for registered plugIns. */
/* Can return error PVR_PLUGIN_ERR_NOT_REGISTERED or PVR_PLUGIN_ERR_WRONG_STATE */
PUBFUNC XSTATUS PVR_PIM_GetPluginDescriptor(
	_in_ PVR_PIM_PLUGIN_ID pluginId,
	_out_ PVR_PIM_PLUGIN_DESCRIPTOR pluginDescriptor)
{
	XSTATUS stat = X_OK;
	unsigned int index;

	stat = getActivePluginRegistryIndex(pluginId, &index);

	if (stat == X_OK)
	{
		stat = PvrPimPluginRegistry[index].
					controlListenerFunc(
						PVR_PIM_PLUGIN_CONTROL_MSG_TYPE_GET_DESCRIPTOR,
						(void *) &pluginDescriptor, sizeof(PVR_PIM_PLUGIN_DESCRIPTOR *));
	}

	return stat;
}

/*--------------------------------------------------------------------------------------------------*/

/* Returns the plugin state of a registerd plugin. */
/* Can return error PVR_PLUGIN_ERR_NOT_REGISTERED */
PUBFUNC XSTATUS PVR_PIM_GetPluginState(
	_in_ PVR_PIM_PLUGIN_ID pluginId,
	_out_ PVR_PIM_PLUGIN_STATE *pluginState)
{
	XSTATUS stat = X_OK;
	XBOOL	is_registered;
	unsigned int index;
	
	stat = getPluginRegistryIndex(pluginId, &index);

	if (stat == X_OK)
	{
		*pluginState = PvrPimPluginRegistry[index].pluginState;
	}
	return stat;
}

/*--------------------------------------------------------------------------------------------------*/

/* Call all registered plugins' callbacks */
PUBFUNC XSTATUS PVR_PIM_Notify(_in_ E_PSC_EVENT event,
                       _in_ PSC_EVENT_DATA *pEventData)
{
	XSTATUS stat = X_OK;
	XSTATUS notify_stat;
	XUSHORT index;

	PVR_PIM_PSC_EVENT psc_event;

	psc_event.event		 = event;
	psc_event.pEventData = pEventData;

	for (index = 0; index < PVR_PIM_PLUGIN_REGISTRY_SIZE; index++)
	{
		if (PvrPimPluginRegistry[index].pluginState == PVR_PIM_PLUGIN_STATE_ACTIVE)
			{
				notify_stat = PvrPimPluginRegistry[index].
								controlListenerFunc(
									PVR_PIM_PLUGIN_CONTROL_MSG_TYPE_PSC_NOTIFICATION,
									&psc_event, sizeof(PVR_PIM_PSC_EVENT *));

				if (stat == X_OK)
				{
					stat = notify_stat;
				}
			}
	}
	return stat;
}

/*--------------------------------------------------------------------------------------------------*/

/* Check the msg type is in the specific plugin range (also assert) and forward the msg */
PKGFUNC XSTATUS PVR_PIM_SendMsg(_in_ PVR_PIM_PLUGIN_ID pluginId,  _in_ XMSG *pMsg)
{
	XSTATUS	stat = X_OK;
	unsigned int index;
	XMSG pluginMsg;

	stat = getActivePluginRegistryIndex(pluginId, &index);
	if (stat == X_OK) {

		/* If the plugin message is in range... */
		if ((int)pMsg->XTYPE <= 
			(PvrPimPluginRegistry[index].msgRangeEnd - PvrPimPluginRegistry[index].msgRangeStart))
		{
			/* Shift into the global PSC message space. */
			pluginMsg = *pMsg;
			pluginMsg.XTYPE += PvrPimPluginRegistry[index].msgRangeStart;

			/* Add general fields used for all plugin messages.  */
			pluginMsg.XCLASS = PSC_MSG_CLASS;

			/* Send the message. */
			if (stat == X_OK) {
				stat = XTV_SendMessage (&pluginMsg);
			}
		} else {
			stat = X_ERROR;
			/* ASSERT: Message out of range for the plugin. Increase message range for plugin #<index>. */
		}
	}

	return stat;
}

/*--------------------------------------------------------------------------------------------------*/

/* Check the type of the msg to see to what plugin to send and send to the specific plugin. */
PUBFUNC XSTATUS PVR_PIM_ReceiveMsg(_in_ XMSG *pMsg)
{
	XSTATUS			  stat;
	XUSHORT			  index;
	PVR_PIM_PLUGIN_ID pluginId = PVR_PIM_PLUGIN_ID_UNDEF;
	XMSG			  pluginMsg;

	if ((pMsg-> XTYPE >=  E_PSC_NOTIFY_INTERNAL_PVR_PIM_MODULE_RANGE_START) &&
		(pMsg-> XTYPE <= E_PSC_NOTIFY_INTERNAL_PVR_PIM_MODULE_RANGE_END))
	{
		for (index = 0; index < PVR_PIM_PLUGIN_REGISTRY_SIZE; index++)
		{
			if ((pMsg-> XTYPE >= PvrPimPluginRegistry[index].msgRangeStart) &&
				(pMsg-> XTYPE <= PvrPimPluginRegistry[index].msgRangeEnd))
			{
				break;
			}
		}

		if (index != PVR_PIM_PLUGIN_REGISTRY_SIZE)
		{
			if (PvrPimPluginRegistry[index].pluginState == PVR_PIM_PLUGIN_STATE_ACTIVE)
			{
				pluginMsg		 = *pMsg;
				pluginMsg.XTYPE -= PvrPimPluginRegistry[index].msgRangeStart;

				stat = PvrPimPluginRegistry[index].
							controlListenerFunc(
									PVR_PIM_PLUGIN_CONTROL_MSG_TYPE_PRIVATE_MSG,
									&pluginMsg, sizeof(XMSG *));
			} else {
				stat = PVR_PLUGIN_ERR_WRONG_STATE;
			}
		} else {
			stat = PVR_PLUGIN_ERR_UNKNOWN_MESSAGE;
			// ASSERT;
		}
	} else {
		stat = PVR_PLUGIN_ERR_UNKNOWN_MESSAGE;
		// ASSERT;
	}
	return stat;
}

/*--------------------------------------------------------------------------------------------------*/

/* XMACRO to expose Exported Plugin Functions: based on the plugin_function_registry.h */
#define BEGINREGS 
#define REGENTRY(plugin_id, fname, datatype, msg_id) \
PUBFUNC XSTATUS fname(datatype d) { return PvrPimExternalCall(plugin_id, msg_id, (void *) &d); }
#define ENDREGS
#include plugin_function_registry.h

/*--------------------------------------------------------------------------------------------------*/

/* Private Functions */

PRVFUNC XSTATUS PvrPimExternalCall(_in_ PVR_PIM_PLUGIN_ID pluginId, _in_ int msg_id, void *data)
{
	XSTATUS stat = X_OK;
	unsigned int index;
	PVR_PIM_EXTERNAL_CALL call_data;

	stat = getActivePluginRegistryIndex(pluginId, &index);

	if (stat == X_OK)
	{
		call_data.msg_id = msg_id;
		call_data.data   = data;

		stat = PvrPimPluginRegistry[index].
					controlListenerFunc(
						PVR_PIM_PLUGIN_CONTROL_MSG_TYPE_EXTERNAL_CALL_MSG,
						&call_data, sizeof(PVR_PIM_EXTERNAL_CALL *));
	}
	return stat;
}

/*--------------------------------------------------------------------------------------------------*/

PRVFUNC XSTATUS getActivePluginRegistryIndex(PVR_PIM_PLUGIN_ID pluginId,	unsigned int *index)
{
	XSTATUS stat = X_OK;

	stat = getPluginRegistryIndex(pluginId, index);

	if ((stat == X_OK) && (PvrPimPluginRegistry[index].pluginState != PVR_PIM_PLUGIN_STATE_ACTIVE))
		stat = PVR_PLUGIN_ERR_WRONG_STATE;
}

/*--------------------------------------------------------------------------------------------------*/

PRVFUNC XSTATUS getPluginRegistryIndex(PVR_PIM_PLUGIN_ID pluginId, unsigned int *index)
{
	unsigned int search_index;
	XSTATUS stat = X_OK;

	*index = PVR_PIM_PLUGIN_INDEX_INVALID;

	if ((pluginId > PVR_PIM_PLUGIN_ID_FIRST) && (pluginId < PVR_PIM_PLUGIN_ID_LAST))
	{
		for (search_index = 0; search_index < PVR_PIM_PLUGIN_REGISTRY_SIZE; search_index++)
		{
			if (PvrPimPluginRegistry[search_index].pluginId == pluginId)
			{
				*index = search_index;
				break;
			}
		}
	} else {
		stat = PVR_PLUGIN_ERR_INVALID_PLUGIN_ID;
	}
}
