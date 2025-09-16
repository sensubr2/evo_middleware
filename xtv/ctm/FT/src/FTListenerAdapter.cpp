/*#include <ft_common.h>

using namespace FT_NS; */
/*
#ifndef _MSC_VER
#pragma instantiate StoragePool<FTProgressListenerImp, FT_TRANSFER_TABLE_SIZE>
#endif

void FTProgressListenerImp::init(FT_ProgressListener* listener) {
	listener_ = listener;
}
void FTProgressListenerImp::notify(const FTTransfer* transfer, FT_TriggerEvent event, 
					CT_size_t currByteCount) {
	listener_->FT_Notify(listener_, const_cast<FTTransfer*>(transfer)->getHandle(),
		event, currByteCount);
}


//////////////////////////////////////////////////////////////////////////

FTListenerAdapterClass::FTListenerAdapterClass(){}
FT_STATUS FTListenerAdapterClass::addListener(FT_ProgressListener* listener, 
					FTProgressListener** adapter) {
	FTProgressListenerImp* l = 0;
	int idx;
	if (!getFreeEntry(&idx, &l)) return FT_OBJ_POOL_IS_FULL;
	l->init(listener);
	*adapter = l;
	return FT_OK;
}

FT_STATUS FTListenerAdapterClass::releaseListener(FTProgressListener* adaptor) {
	if (!release((FTProgressListenerImp*)adaptor)) return FT_OBJ_NOT_FOUND;
	return FT_OK;
}
*/
