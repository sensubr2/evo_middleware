#include <framework/inc/PscAdapter.h>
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
}

/******************************************************
*
******************************************************/
long PscAdapter::GetCatChannelObjectId()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::GetCatChannelObjectId");

	return locator_event_.channel_object_id;
}

/******************************************************
*
******************************************************/
long PscAdapter::GetCatChannelNetworkId()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::GetCatChannelNetworkId");

	return 0;
}

/******************************************************
*
******************************************************/
long PscAdapter::GetCatChannelStreamId()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PscAdapter::GetCatChannelStreamId");

	return 0;
}
