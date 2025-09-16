/* Next 2 lines must appear before ctm_common_int.h include, because it is used also by CTMEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("CTMIndexComponent.cpp", CTM_FT)

#include "ctm_common_int.h"

using namespace CTM_NS;

CTMIndexComponent::CTMIndexComponent(CTMSessionServant* session)
: CTMAssetComponent(session, CTMAssetComponentEmpty::getInstance()) {
}

XSTATUS CTMIndexComponent::startComponent() {
    return session_->startMetadata();
}

XSTATUS CTMIndexComponent::endComponent() {
    return session_->finishMetadata();
}

XSTATUS CTMIndexComponent::stopComponent()
{
	return session_->notifyStoppedMetadata();
}

XSTATUS CTMIndexComponent::notifyStarted() {
	return session_->notifyStartedMetadata();
}

XSTATUS CTMIndexComponent::notifyProgress(XULONG monitorId, XI64 byteCount, XULONG timeStamp, XI64 totalFileBytes) {
	return session_->notifyProgressToListeners(monitorId, byteCount, timeStamp, totalFileBytes);
}

XSTATUS CTMIndexComponent::notifyFailure(XSTATUS reason)
{
	return session_->notifyFailureMetadata(reason);
}

CTM_CONTENT_TYPE CTMIndexComponent::getType() const {
    return E_CTM_CONTENT_TYPE_METADATA;
}

XSTATUS CTMIndexComponent::getNextItem(CTMTransferItemImp** item) {
    return session_->getNextMetadataItem(item);
}

XSTATUS CTMIndexComponent::openItem(CTMTransferItemImp* it) {
    return session_->openDataItem(it);
}

XSTATUS CTMIndexComponent::closeItem() {
    return session_->closeItem();
}

XSTATUS CTMIndexComponent::stopItem()
{
	return session_->stopItem();
}

bool CTMIndexComponent::isComplete()
{
    return session_->isMetadataReady();
}
