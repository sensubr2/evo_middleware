/* Next 2 lines must appear before ctm_common_int.h include, because it is used also by CTMEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("CTMAssetComponent.cpp", CTM_FT)

#include "ctm_common_int.h"

using namespace CTM_NS;

CTMAssetComponent::CTMAssetComponent(CTMSessionServant* session, CTMAssetComponentState* initState)
: state_(initState), session_(session)  {
}

CTMAssetComponent::~CTMAssetComponent() {

}

void CTMAssetComponent::init() {
	setState(CTMAssetComponent::getInitialState());
}

XSTATUS CTMAssetComponent::download() {
    return state_->download(this);
}

XSTATUS CTMAssetComponent::stop()
{
	return state_->stop(this);
}

XSTATUS CTMAssetComponent::close() {
    return state_->close(this);
}

XSTATUS CTMAssetComponent::stopped()
{
	return state_->stopped(this);
}

XSTATUS CTMAssetComponent::started()
{
	return state_->started(this);
}

XSTATUS CTMAssetComponent::complete(XI64 byteCount) {
    return state_->complete(this, byteCount);
}

XSTATUS CTMAssetComponent::failure(XSTATUS reason) {
	return state_->failure(this, reason);
}

XSTATUS CTMAssetComponent::failureInCTM(XSTATUS reason) {
	return state_->failureInCTM(this, reason);
}

XSTATUS CTMAssetComponent::progress(XULONG monitorId, XI64 byteCount, XULONG timeStamp, XI64 totalFileBytes) {
	return state_->progress(this, monitorId, byteCount, timeStamp, totalFileBytes);
}

void CTMAssetComponent::setState(CTMAssetComponentState* state) {
    state_ = state;
}

CTMAssetComponentState* CTMAssetComponent::getInitialState() {
    if (isComplete())  
        return CTMAssetComponentAlreadyComplete::getInstance();
    else  
        return CTMAssetComponentEmpty::getInstance();
}

