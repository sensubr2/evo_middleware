#include <framework/inc/PscAdapter.h>
#include "opentv_sspfunc.h"
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("OtvPscCAdapter.cpp");
/******************************************************
*
******************************************************/
void PscAdapter::SetLocatorEvent()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::SetLocatorEvent");

	XLOCATOR_EVENT xlocator;
	XDATA locator;
	XBOOL b;
	locator.data = (XUCHAR *)&xlocator ;
	locator.length = sizeof(XLOCATOR_EVENT);

	XCATALOG_GetPropData(catHandle_ , progHandle_ , E_XCATALOG_PROP_LOCATOR_EVENT, &locator);
	XMW_LOCATOR_EVENT_Read( (XLOCATOR_EVENT*)locator.data, &b , &locator_event_);

	AMS_DEBUG_TRACE(("channel key = %d\n",locator_event_.service_ref.channel_key ));
}

/******************************************************
*
******************************************************/
long PscAdapter::GetCatChannelObjectId()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::SetLocatorEvent");

	return (long)(locator_event_.service_ref.channel_key);
}

/******************************************************
*
******************************************************/
long PscAdapter::GetCatChannelNetworkId()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::SetLocatorEvent");

	return 0;
}

/******************************************************
*
******************************************************/
long PscAdapter::GetCatChannelStreamId()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::SetLocatorEvent");

	return 0;
}
