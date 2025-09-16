
/* Next 2 lines must appear before ft_common.h include, because it is used also by FTEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("ft_int.cpp", CTM_FT)

#include "ft_common.h"
#include "ft.h"

using namespace FT_NS;

static const unsigned long FT_TASK_STACK_SIZE = 10240;

/* FT interface */
int FT_Run(int priority) {
	FTTaskClass* task = FTTask::getInstance();
	CHECK_STATUS_AND_RETURN(!task->init(), FT_ERROR);
	CHECK_STATUS_AND_RETURN(!task->run(priority, FT_TASK_STACK_SIZE), FT_ERROR);
	return FT_OK;
}

int FT_Shutdown() {
	FTTaskClass* task = FTTask::getInstance();
	CHECK_STATUS_AND_RETURN(!task->shutdown(), FT_ERROR);
	return FT_OK;
}

/* Transfer interface */
FT_STATUS FT_TransferCreate(FT_TransferHandle* transfer) {
	FTTransfer* transferObj;
	CHECK_FT_STATUS(FT::getInstance()->createTransfer((FTTransfer**)&transferObj));
	*transfer = transferObj->getHandle();
	return FT_OK;
}

#define HANDLE_TO_TRASNFER(handle, transfer) \
	FTTransfer* transfer = FT::getInstance()->getTransferByHandle(handle); \
	if (!transfer) return FT_HANDLE_NOT_FOUND

FT_STATUS FT_TransferOpen(FT_TransferHandle handle, FT_SourceHandle source, 
						  FT_SinkHandle sink, XCONNECTION xcon) {
	HANDLE_TO_TRASNFER(handle, obj);
	FTSourceSinkFactory* sourceSinkFactory = FTSourceSinkFactory::getInstance();
	FTSource* sourceObj = sourceSinkFactory->getUrlSourceByHandle(source);
	if (!sourceObj) return FT_HANDLE_NOT_FOUND;
	
	FTSink* sinkObj = sourceSinkFactory->getUrlSinkByHandle(sink);
	if (!sinkObj) return FT_HANDLE_NOT_FOUND;
	return obj->open(sourceObj, sinkObj, xcon);
}

FT_STATUS FT_TransferClose(FT_TransferHandle handle) {
	HANDLE_TO_TRASNFER(handle, obj);
	// store the adaptor listener, after that close the session 
	// and only after that release the listener
	//FTListener* listener = obj->getListener();
	FT_STATUS st = obj->close();
	//if (0 != listener) CHECK_FT_STATUS(FTListenerAdapter::getInstance()->releaseListener(listener));
	return st;
}

FT_STATUS FT_TransferStop(FT_TransferHandle handle) {
	HANDLE_TO_TRASNFER(handle, obj);
	return obj->stop();
}

FT_STATUS FT_TransferSetProgressListener(FT_TransferHandle handle,
				FT_ProgressListener* listener, unsigned int byteThreshold,
				unsigned int minTimeInterval, unsigned int maxTimeInterval) {
/*
	HANDLE_TO_TRASNFER(handle, obj);
	FTProgressListener* adaptor;
	CHECK_FT_STATUS(FTListenerAdapter::getInstance()->addListener(listener, &adaptor));
	return obj->setListener(adaptor, byteThreshold, minTimeInterval, maxTimeInterval);
*/
	//CTM do not use FT's API to set listeners. This is done with a direct call to FTTransferProxy.
	return FT_OK;
}

FT_STATUS FT_TransferGetLastError(FT_TransferHandle handle, FT_STATUS* errorCode) {
	HANDLE_TO_TRASNFER(handle, obj);
	return obj->getLastError(errorCode);
}

/* Source - Sink interface */
FT_STATUS FT_CreateUrlSource(const char* url, XI64 offset, 
				XI64 length, FT_SourceHandle* source) {
	FTUrlSource* sourceObj;
	FTSourceSinkFactory* sourceSinkFactory = FTSourceSinkFactory::getInstance();
	CHECK_FT_STATUS(sourceSinkFactory->createUrlSource(url, offset, length, 
		(FTSource**)&sourceObj));
	*source = sourceObj->getHandle();
	return FT_OK;
}

FT_STATUS FT_CreateUrlSink(const char* url, XI64 offset, SinkFS fsType,
				FT_SinkHandle* sink) {
	FTUrlSink* sinkObj;
	FTSourceSinkFactory* sourceSinkFactory = FTSourceSinkFactory::getInstance();
	CHECK_FT_STATUS(sourceSinkFactory->createUrlSink(url, offset, 
		fsType, (FTSink**)&sinkObj));
	*sink = sinkObj->getHandle();
	return FT_OK;
}

