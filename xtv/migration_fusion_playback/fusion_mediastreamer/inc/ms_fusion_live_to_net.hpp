/*
  Copyright (c) NDS Limited 2005

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/


#ifndef MS_FUSION_LIVE_TO_NET_HPP_
#define MS_FUSION_LIVE_TO_NET_HPP_

#ifdef __cplusplus
extern "C"
{
#endif

#include "ms.h"
#include "systemlocator.h" /* needed for SYSTEMLOCATOR_Handle */
#include "mcm_mediaconn.h"
#include "msm_common.h"
#include "msm_deviceman.h"
#include "msm_network.h"
#include "msm_params_bag.h"
#include "systemlocator.h"
#include "systemobject.h"
#include "ms_deviceman.h"
#include "ms_sp.h"
#include "frontend_server.h"

#ifdef __cplusplus
}
#endif

#include "event_mgr.hpp"
#include "net_requests_mgr.hpp"


#ifdef __cplusplus
namespace MSCPP
{
#endif
    class MS_FUSION_LIVE_TO_NET
    {

    public:

	static MS_STATUS Open(MCM_MEDIACONN_HANDLE            h_media_connection,
			      MCM_MEDIACONN_HANDLE            h_replace_mc,
			      MCM_MEDIACONN_TYPE              mc_type,
			      SYSTEMLOCATOR_Handle            source_locator,
			      SYSTEMLOCATOR_Handle            destination_locator,
			      MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag,
			      ITEM_PARAMS                    *p_params);

	static MS_STATUS HandleOpen(MCM_MEDIACONN_HANDLE                    h_media_connection,
				    MCM_MEDIACONN_HANDLE                    h_replace_mcon,
				    MS_XCON_TYPE                            xcon_type,
				    MS_CONNECTION_ENCRYPTION_TYPE           encryption_type,
				    NET_REQUESTS_MGR::CLIENT_REQUEST_ENTRY *p_associated_client_request,
				    ITEM_PARAMS                            *p_params,
				    MSM_PARAMS_BAG_CONN_PARAMS_BAG         *p_ms_media_connection_pbag);

	static MS_STATUS HandlePrepare(MCM_MEDIACONN_HANDLE     xcon,
				       MSM_DEVICEMAN_Activity   activity);

	static MS_STATUS HandleRun(MCM_MEDIACONN_HANDLE h_media_connection);

	static MS_STATUS HandleStop(MCM_MEDIACONN_HANDLE h_media_connection);

	static MS_STATUS HandleFree(MCM_MEDIACONN_HANDLE       xcon,
				    MSM_DEVICEMAN_Activity  	activity);

	static void      HandleClose(MCM_MEDIACONN_HANDLE        h_media_connection);

	static void      ParseConnParamBag(MCM_MEDIACONN_HANDLE h_media_connection, 
					   MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag);

	static MS_STATUS HandleDTIUpdateRequest(MCM_MEDIACONN_HANDLE h_media_connection,
						SYSTEMOBJECT_HANDLE  mso_handle,
						ITEM_PARAMS         *p_item_params);

	static void      HandleCASIUpdateRequest(MCM_MEDIACONN_HANDLE h_media_connection,
						 SYSTEMOBJECT_HANDLE  casi_handle,
						 ITEM_PARAMS         *p_item_params);

	static void      HandleVerticalHttpRequest(MCM_MEDIACONN_HANDLE h_media_connection,
						   ITEM_PARAMS         *p_item_params);


    private:

	static MS_STATUS GetSharingCriteria(MCM_MEDIACONN_TYPE mc_type,
					    MCM_MEDIACONN_HANDLE h_media_connection,
					    ITEM_PARAMS *p_params);

        static void HandlePrepareDemuxOutputResolvedDevice_LiveToNet(
                                        void                  *p_user_data,
                                        XCONNECTION            xconn,
                                        RESOLVE_DEVICE_RESULT *p_results,
                                        int                    num_results);

	static void      RunStreamToNetCallback(ITEM             *p_item,
						ITEM_ACTION_LIST *p_action_list,
						ITEM_PARAMS      *p_out_params,
						MS_STATUS         result);

	static void      UndoStreamToNet(ITEM *p_item);

	static void      ConnectionStoppedInternally(ITEM             *p_item,
						     ITEM_ACTION_LIST *p_action_list,
						     MS_STATUS         result);

	static void      ItemEventCallback(ITEM            *p_item,
					   ITEM_EVENT      *p_event);
	
	static void      RaiseItemError(ITEM            *p_item,
					MS_STATUS        ms_error_status);
    }; /* end of class*/

#ifdef __cplusplus
}; /* end of namespace */
#endif /* __cplusplus */

#endif  /* MS_FUSION_LIVE_TO_NET_HPP_ */














