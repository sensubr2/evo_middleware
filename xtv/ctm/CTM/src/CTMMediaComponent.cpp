/* Next 2 lines must appear before ctm_common_int.h include, because it is used also by CTMEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("CTMMediaComponent.cpp", CTM_FT)

#include "ctm_common_int.h"

using namespace CTM_NS;


CTMMediaComponent::CTMMediaComponent(CTMSessionServant* session)
: CTMAssetComponent(session, CTMAssetComponentEmpty::getInstance()) {

}

XSTATUS CTMMediaComponent::startComponent() {
    return session_->startContent();
}

XSTATUS CTMMediaComponent::endComponent() {
    return session_->finishContent();
}

XSTATUS CTMMediaComponent::stopComponent()
{
	return session_->notifyStoppedContent();
}

XSTATUS CTMMediaComponent::notifyStarted() 
{
	return session_->notifyStartedContent();
}

XSTATUS CTMMediaComponent::notifyProgress(XULONG monitorId, XI64 byteCount, XULONG timeStamp, XI64 totalFileBytes) {
	return session_->notifyProgressToListeners(monitorId, byteCount, timeStamp, totalFileBytes);
}

XSTATUS CTMMediaComponent::notifyFailure(XSTATUS reason)
{
	return session_->notifyFailureContent(reason);
}

CTM_CONTENT_TYPE CTMMediaComponent::getType() const {
    return E_CTM_CONTENT_TYPE_STREAM;
}

XSTATUS CTMMediaComponent::getNextItem(CTMTransferItemImp** item) {
    return session_->getNextContentItem(item);
}

XSTATUS CTMMediaComponent::openItem(CTMTransferItemImp* it) {
    return session_->openStreamItem(it);
}

XSTATUS CTMMediaComponent::closeItem() {
    return session_->closeItem();
}

XSTATUS CTMMediaComponent::stopItem()
{
	return session_->stopItem();
}

bool CTMMediaComponent::isComplete()
{
    return false;
}

