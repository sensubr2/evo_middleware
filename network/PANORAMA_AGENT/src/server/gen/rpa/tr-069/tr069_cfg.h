/*
	Copyright (c) NDS Limited 2009

	P R O P R I E T A R Y & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.
*/

#ifndef _TR069_CFG_H_
#define _TR069_CFG_H_

#include "panmw_common.h"
#include "pan_common.h"
#include "cwmp_session.h"
#include "pan_db.h"
#include "pan_dynamic_dm.h"

typedef struct TR069_CFG_PARAM_Tag{
	char *name;
	PAN_PARAM param;
	char *access;
	bool supportActive;
        bool forcedInform;
} TR069_CFG_PARAM;

typedef struct TR069_CFG_PARAM_LIST_Tag{
	TR069_CFG_PARAM *param;
	uint32_t num;
} TR069_CFG_PARAM_LIST;

extern TR069_CFG_PARAM_LIST g_tr069CfgParamList;

typedef struct TR069_CFG_OBJECT_Tag{
	/* Object name, always terminated by '.' e.g."Device.Obj." */
	char *name;
	/* ID of param that can provide number of instances */
	PAN_PARAM instanceResolver;
	/* the position in a multi level param e.g. if the param PAN_PARAM_U_FOO_i_BAR_i
	is used to resolve instance-number for both FOO and BAR objects	this field should
	indicate 0 for FOO and 1 for BAR */
	uint32_t instanceResolverIdx;
	bool supportActive;
} TR069_CFG_OBJECT;

extern struct TR069_CFG_OBJECT_LIST{
	TR069_CFG_OBJECT *objects;
	uint32_t len;
} g_tr069CfgObjectList;

typedef struct TR069_CFG_NUMBER_PARAM_Tag{
	char *name;
	/* ID of param that can provide number of instances */
	PAN_PARAM instanceResolver;
	/* the position in a multi level param e.g. if the param PAN_PARAM_U_FOO_i_BAR_i
	is used to resolve instance-number for both FOO and BAR objects	this field should
	indicate 0 for FOO and 1 for BAR */
	uint32_t instanceResolverIdx;
} TR069_CFG_NUMBER_PARAM;

extern struct TR069_CFG_NUMBER_PARAM_LIST{
	TR069_CFG_NUMBER_PARAM *params;
	uint32_t len;
} g_tr069CfgNumberParamsList;

/* list of custom CWMP events, if any for this project */
extern lookup_t event_codes_proj_lookup;

/*  Project specific RPC handlers
	Usage example:
		cwmp_session_methods_t g_tr069CfgRpcHandlers[] = {
			{.method_string = "X_MY_RPC", .func = myRpcHandler },
			{ NULL }
		};
	* All handlers are registered as non-response handlers.
	* The context pointer passed to the handlers will be pointer to cwmp_t object.
	* This pointer may be NULL if no custom handler is required.
*/
extern cwmp_session_methods_t g_tr069CfgRpcHandlers[];
extern uint32_t g_tr069CfgCwmpEventsSize;

typedef struct TR069_CFG_PARAM_MAP_tag{
	PAN_PARAM param;
	int32_t *indexes;
}TR069_CFG_PARAM_MAP;

extern struct TR069_CFG_GENERIC_PARAMS_Tag{
	TR069_CFG_PARAM_MAP currentIP;
	/* Device ID Params */
	TR069_CFG_PARAM_MAP devId_Manufacturer;
	TR069_CFG_PARAM_MAP devId_ManufacturerOUI;
	TR069_CFG_PARAM_MAP devId_ProductClass;
	TR069_CFG_PARAM_MAP devId_SerialNumber;
	/* Device info */
	TR069_CFG_PARAM_MAP devInfo_AdditionalHardwareVersion;
	TR069_CFG_PARAM_MAP devInfo_DeviceStatus;
	TR069_CFG_PARAM_MAP devInfo_DeviceSummary;
	TR069_CFG_PARAM_MAP devInfo_HardwareVersion;	
	TR069_CFG_PARAM_MAP devInfo_ModelName;
	TR069_CFG_PARAM_MAP devInfo_SoftwareVersion;
}g_tr069CfgGenericParams;

/* List of Forced-Inform parameters - NULL terminated */
extern const char *g_tr069CfgForcedInformParams[];

/* List of Forced-Active parameters - NULL terminated */
extern const char *g_tr069CfgForcedActiveParams[];

/* List of standard parameters to be included in the project (null terminated) all available
parameters can be found at tr069_rpa.h */
extern struct TR069_CFG_StdObjList{
	const char **list;
	int len;
}g_tr069CfgStdObjList;
/* helper MACRO */
#define TR069_CFG_STD_OBJ_LIST(list) struct TR069_CFG_StdObjList g_tr069CfgStdObjList = {(list),sizeof((list))/sizeof((list)[0])}

SYSTEM_STATUS TR069_CFG_Init(void);
void TR069_CFG_Term(void);


#endif /* #ifndef _TR069_CFG_H_ */
