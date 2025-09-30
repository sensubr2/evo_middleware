#include "stdafx.h"

#include "parambagtypes.h"
#include "parambagapi.h"
#include "navitypes.h"
#include "naviapi.h"


NAV_API_STATUS NAVIGATOR_API_DeviceDiscoveryGetCloneHandle(
                     NAV_IN     NAV_OPERATION_HANDLE discovery_handle,
                     NAV_IN_OUT NAV_OPERATION_HANDLE *clone_handle,
                     NAV_IN     NAV_DeviceDiscoveryCallBackFn discovery_callback)
{
    MOCK(3, (IN(discovery_handle), IN_OUT(clone_handle), IN(discovery_callback)));
    return NAV_STATUS_OK;
}

NAV_API_STATUS NAVIGATOR_API_DeviceDiscoverySetObserver(
                     NAV_IN  NAV_ObserverCallBackFn observer_CB,
                     NAV_IN  PARAMBAG_PARAMETER_BAG param_bag )
{
    MOCK(2, (IN(observer_CB),IN(param_bag)));
    return NAV_STATUS_OK;
}

NAV_API_STATUS NAVIGATOR_API_GetSessionProperties
                        (NAV_IN         NAV_SESSION_TYPE session_type,
                         NAV_IN         NAV_OPERATION_HANDLE session_handle,
                         NAV_IN_OUT		NAV_SESSION_PROPERTY *properties,
                         NAV_IN         NAV_USHORT num_properties_requested,
                         NAV_IN         NAV_GetSessionPropertiesCallBackFn GetParmeter_Callback)
{
    MOCK(5,(IN(session_type),IN(session_handle),IGN(properties),IN(num_properties_requested),CLBK(GetParmeter_Callback)));
    return NAV_STATUS_OK;
}

NAV_API_STATUS NAVIGATOR_API_BrowseCreateSession
                        (NAV_IN_OUT NAV_OPERATION_HANDLE *browse_session_handle,
                         NAV_IN        PARAMBAG_PARAMETER_BAG param_bag,
                         NAV_IN        NAV_BrowseCallBackFn browse_CallBackFn)
{
    MOCK(3, (OUT(browse_session_handle), IGN(param_bag), CLBK(browse_CallBackFn)));
    return NAV_STATUS_OK;
}

NAV_API_STATUS NAVIGATOR_API_Browse
                              ( NAV_IN  NAV_OPERATION_HANDLE browse_session_handle,
                                NAV_IN  PARAMBAG_PARAMETER_BAG param_bag,
                                NAV_IN  NAV_BROWSE_REQUEST *browse_request,
                                NAV_IN  NAV_USER_COOKIE user_ctx)
{
    MOCK(4,(IN(browse_session_handle),IGN(param_bag),IGN(browse_request),IGN(user_ctx)));
    return NAV_STATUS_OK;
}

 NAV_API_STATUS NAVIGATOR_API_DeviceDiscoveryDestroyCloneHandle(
                     NAV_IN     NAV_OPERATION_HANDLE discovery_handle)
 {
    MOCK(1, (IN(discovery_handle)));
    return NAV_STATUS_OK;
 }
