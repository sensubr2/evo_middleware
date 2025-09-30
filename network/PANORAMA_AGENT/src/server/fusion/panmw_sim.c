/*
Copyright (c) NDS Limited 2011

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include "pan_common.h"
#include "panmw.h"
#include "panorama_mwf_debug.h"
#include "panorama_mwf_common.h"

#include "panmw_sim.h"

#include "pan_mt.h"
#include "panorama_agent.h"

#include "sim_si_clientsession.h"
#include "sim_si_dbase.h"
#include "sim_si_list.h"

#include "pan_db.h"
#include "pan_params.h"

/*############*/
/*# defines #*/
/*############*/

#define NUM_FILTERS_FOR_HIDDEN 1U
static SIM_SI_PROPERTY_MATCH sim_si_prop_match =
{
	.property_id = SIM_SI_SERVICE_PROPID_I_ALL_FLAGS,
	.property = { .flags = {.mask = SIM_SI_SERVICE_FLAG_HIDDEN_FROM_GUIDE,
							.match = SIM_SI_SERVICE_FLAG_HIDDEN_FROM_GUIDE}},
};
static SIM_SI_SERVICE_FILTER sim_si_filter_only_hidden =
{
	.tag = SIM_SI_SERVICE_FILTER_PROPERTY_MATCH,
	.exclude = false
};

static SIM_SI_SERVICE_FILTER sim_si_filter_out_hidden =
{
	.tag = SIM_SI_SERVICE_FILTER_PROPERTY_MATCH,
	.exclude = true
};

/*#############*/
/*# listeners #*/
/*#############*/

static void panParamSimSiClientSessionHandleListener(SIM_SI_TAG user_tag,SYSTEM_STATUS completion_status,SIM_SI_HANDLE object_handle);
static void panParamSimSiClientSessionHandleListenerImp(void *data);
static void panParamSimSiEventListener (SIM_SI_TAG user_tag, SIM_SI_CLIENT_SESSION_EVENT_DATA *p_event_data);
static void panParamSimSiListListener (SIM_SI_TAG user_tag, SYSTEM_STATUS completion_status, SIM_SI_LIST_HANDLE list_handle);
static void panParamSimSiListListenerImp (void* data);

/*###########*/
/*# handles #*/
/*###########*/

static SIM_SI_CLIENT_SESSION_HANDLE s_sim_si_client_session_handle = SIM_SI_NULL_HANDLE;
static SIM_SI_REQUEST_HANDLE s_sim_si_client_session_handle_cre_req = SIM_SI_NULL_HANDLE;
static SIM_SI_REQUEST_HANDLE s_sim_si_list_handle_req = SIM_SI_NULL_HANDLE;
static SIM_SI_DBASE_HANDLE s_sim_si_dbase_handle = SIM_SI_NULL_HANDLE;

static SIM_SI_LIST_HANDLE s_services_list_handle = SIM_SI_NULL_HANDLE;
static SIM_SI_LIST_HANDLE s_hidden_services_list_handle = SIM_SI_NULL_HANDLE;
static bool isInited = false;

SYSTEM_STATUS panmw_sim_init(void)
{
	SYSTEM_STATUS sysStat = PANORAMA_AGENT_STATUS_OK;
	PANOS_DECLARE_FUNCTION("panmw_sim_init");

	/* - init static */
	sim_si_filter_only_hidden.filter.property_match = sim_si_prop_match;
	sim_si_filter_out_hidden.filter.property_match = sim_si_prop_match;
	/* - create session */
	isInited = true;
	sysStat = SIM_SI_Init();
	E(sysStat);
	sysStat = SIM_SI_ClientSession_Create(panParamSimSiClientSessionHandleListener, 0, &s_sim_si_client_session_handle_cre_req);
	E(sysStat);

E_EXIT:
	if ( !SYSTEM_STATUS_IS_OK(sysStat) )
	{
		isInited = false;
	}
	return sysStat;
}


void panmw_sim_term(void)
{
	SYSTEM_STATUS sysStat = PANORAMA_AGENT_STATUS_OK;
	PANOS_DECLARE_FUNCTION("panmw_sim_term");

	isInited = false;

	if (s_hidden_services_list_handle != SIM_SI_NULL_HANDLE)
	{
		sysStat = SIM_SI_List_Destroy(s_hidden_services_list_handle);
		s_hidden_services_list_handle = SIM_SI_NULL_HANDLE;
		E_WARN_STAT(sysStat);
	}
	if (s_services_list_handle != SIM_SI_NULL_HANDLE)
	{
		sysStat = SIM_SI_List_Destroy(s_services_list_handle);
		s_services_list_handle = SIM_SI_NULL_HANDLE;
		E_WARN_STAT(sysStat);
	}
	s_sim_si_dbase_handle = SIM_SI_NULL_HANDLE; /* no need to destroy */
	if (s_sim_si_client_session_handle != SIM_SI_NULL_HANDLE)
	{
		sysStat = SIM_SI_ClientSession_UnregisterEventListener(s_sim_si_client_session_handle, panParamSimSiEventListener);
		E_WARN_STAT(sysStat);
		sysStat = SIM_SI_ClientSession_Destroy(s_sim_si_client_session_handle);
		s_sim_si_client_session_handle = SIM_SI_NULL_HANDLE;
		E_WARN_STAT(sysStat);
		sysStat = SIM_SI_Term();
		E_WARN_STAT(sysStat);
	}
	s_sim_si_client_session_handle_cre_req = SIM_SI_NULL_HANDLE; /* no longer need, to expect client handle, to arrive */
}


static void panParamSimSiClientSessionHandleListener(SIM_SI_TAG user_tag,SYSTEM_STATUS completion_status,SIM_SI_HANDLE object_handle)
{
	SYSTEM_STATUS sysStat = PANORAMA_AGENT_STATUS_OK;
	PANOS_DECLARE_FUNCTION("panParamSimSiClientSessionHandleListener");

	if (SYSTEM_STATUS_IS_OK(completion_status) && isInited && (SIM_SI_NULL_HANDLE != s_sim_si_client_session_handle_cre_req))
	{
		s_sim_si_client_session_handle=object_handle;
		sysStat = PAN_MT_CallByVal(panParamSimSiClientSessionHandleListenerImp ,&object_handle, sizeof(SIM_SI_HANDLE));
	}
	if (!isInited || (!SYSTEM_STATUS_IS_OK(sysStat)))
	{
		/* TODO with SIM, edge case, need to clean object, but can't use destroy from their context */
		E_WARN_STAT(sysStat);
	}
}

/* 1st async handler, listen to session handle creation, then register more listeners. */
static void panParamSimSiClientSessionHandleListenerImp(void *data)
{
	SYSTEM_STATUS sysStat = PANORAMA_AGENT_STATUS_OK;
	PANOS_DECLARE_FUNCTION("panParamSimSiClientSessionHandleListenerImp");

	if (!isInited)
	{
		/* - we got handle, but we no longer need it, clean it */
		if (SIM_SI_NULL_HANDLE != s_sim_si_client_session_handle)
		{
			sysStat = SIM_SI_ClientSession_Destroy(s_sim_si_client_session_handle);
			E_WARN_STAT(sysStat);
		}
	}
	else if (SIM_SI_NULL_HANDLE != s_sim_si_client_session_handle_cre_req)
	{
		/* - we got answer for the request */
		s_sim_si_client_session_handle_cre_req = SIM_SI_NULL_HANDLE;
		sysStat = SIM_SI_ClientSession_GetDbaseInstance(s_sim_si_client_session_handle, 0U, &s_sim_si_dbase_handle); /* init dbase handle */
		E_WARN_STAT(sysStat);

		sysStat = SIM_SI_ClientSession_RegisterEventListener(s_sim_si_client_session_handle, SIM_SI_CLIENT_SESSION_EVENT_CACHE_STATE,
			panParamSimSiEventListener, (SIM_SI_TAG) 0U); /* 2nd async handler*/ E_WARN_STAT(sysStat);
		sysStat = SIM_SI_Dbase_CreateServiceList(s_sim_si_dbase_handle, SIM_SI_FROM_CACHE_ONLY, SIM_SI_NETWORK_INTERFACE_ID_ALL,
					NUM_FILTERS_FOR_HIDDEN, &sim_si_filter_out_hidden, SIM_SI_SORT_SERVICES_BY_NOTHING,
					panParamSimSiListListener, panParamSimSiListListener,
					(SIM_SI_TAG) 0U , &s_sim_si_list_handle_req); /* 3rd async handler - for services */ E_WARN_STAT(sysStat);
		sysStat = SIM_SI_Dbase_CreateServiceList(s_sim_si_dbase_handle, SIM_SI_FROM_CACHE_ONLY, SIM_SI_NETWORK_INTERFACE_ID_ALL,
					NUM_FILTERS_FOR_HIDDEN, &sim_si_filter_only_hidden, SIM_SI_SORT_SERVICES_BY_NOTHING,
					panParamSimSiListListener, panParamSimSiListListener,
					(SIM_SI_TAG) NUM_FILTERS_FOR_HIDDEN, &s_sim_si_list_handle_req); /* 3rd async handler - for hidden services */	E_WARN_STAT(sysStat);
	}
	else
	{
		/* - we already have handle, do nothing */
	}
}

/* 2nd async handler, listen to grid cache get filled */
static void panParamSimSiEventListener (SIM_SI_TAG user_tag, SIM_SI_CLIENT_SESSION_EVENT_DATA *p_event_data)
{
	if (((p_event_data->event & SIM_SI_CLIENT_SESSION_EVENT_CACHE_STATE) == SIM_SI_CLIENT_SESSION_EVENT_CACHE_STATE) &&
		((p_event_data->payload.cache_state_update.cache_state.flags & SIM_CACHE_FLAGS_CACHE_UP_TO_DATE) == SIM_CACHE_FLAGS_CACHE_UP_TO_DATE))
	{
		PANDB_SampledParam val = { PAN_PARAM_D_SERVICE_CACHE_FILLED_TIME, {0,0,0,0}, {.dt = PAN_DATATYPE_dateTime, .ds={.dateTime = PANOS_TIME_GetTime()}}};
		PANMW_M2P_CacheParam(&val, false);
	}
}


/* 3rd async handler, listen to service list creation/change */
static void panParamSimSiListListener (SIM_SI_TAG user_tag, SYSTEM_STATUS completion_status, SIM_SI_LIST_HANDLE list_handle)
{
	SYSTEM_STATUS sysStat = PANORAMA_AGENT_STATUS_OK;
	PANOS_DECLARE_FUNCTION("panParamSimSiListListener");
	if ((list_handle != SIM_SI_NULL_HANDLE)
		&& (completion_status == SIM_SI_STATUS_OK
		|| completion_status == SIM_SI_STATUS_OK_PARTIAL_LIST
		|| completion_status == SIM_SI_STATUS_OBJECT_STALE
		|| completion_status == SIM_SI_STATUS_OK_LIST_CHANGED
		|| completion_status == SIM_SI_STATUS_OK_LIST_GROWN	))
	{
		/* - remember the list handle for using and terminating. */
		if (!isInited)
		{
			/* TODO with SIM, edge case, can't free the handle */
		}
		else if (user_tag == NUM_FILTERS_FOR_HIDDEN)
		{
			s_hidden_services_list_handle=list_handle;
		}
		else
		{
			s_services_list_handle=list_handle;
		}
		/* - update cached value */
		if (SYSTEM_STATUS_IS_OK(completion_status) && isInited)
		{
			sysStat = PAN_MT_CallByRef(panParamSimSiListListenerImp , NULL);
			E_WARN_STAT(sysStat);
		}
	}
}

/* 3rd async handler continued, updated service list cached values */
static void panParamSimSiListListenerImp (void* data)
{
	SYSTEM_STATUS sysStat = PANORAMA_AGENT_STATUS_OK;
	PANOS_DECLARE_FUNCTION("panParamSimSiListListenerImp");
	if (s_hidden_services_list_handle != SIM_SI_NULL_HANDLE)
	{
		PANDB_SampledParam val = { PAN_PARAM_U_SERVICE_HIDDEN_SERVICES_COUNT, {0,0,0,0}, {.dt = PAN_DATATYPE_uint32 }};
		sysStat = SIM_SI_List_GetCount(s_hidden_services_list_handle,&val.val.ds.uint32);
		E_WARN_STAT(sysStat);
		PANMW_M2P_CacheParam(&val, false);
	}
	if (s_services_list_handle != SIM_SI_NULL_HANDLE)
	{
		PANDB_SampledParam val = { PAN_PARAM_U_SERVICE_SERVICES_COUNT, {0,0,0,0}, {.dt = PAN_DATATYPE_uint32 }};
		sysStat = SIM_SI_List_GetCount(s_services_list_handle,&val.val.ds.uint32);
		E_WARN_STAT(sysStat);
		PANMW_M2P_CacheParam(&val, false);
	}
}


