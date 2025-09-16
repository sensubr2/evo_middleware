
/* Next 2 lines must appear before ft_common.h include, because it is used also by FTEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("FTSourceSinkFactoryImp.cpp", CTM_FT)

#include "ft_common.h"

using namespace FT_NS;

#ifndef _MSC_VER
#pragma instantiate StoragePool<FTUrlSource, FT_SOURCE_SINK_TABLE_SIZE>
#pragma instantiate StoragePool<FTUrlSink, FT_SOURCE_SINK_TABLE_SIZE>
#endif

FTSourceSinkFactoryImp::FTSourceSinkFactoryImp() {}
FTSourceSinkFactoryImp::FTSourceSinkFactoryImp(const FTSourceSinkFactoryImp&) {}
FTSourceSinkFactoryImp& FTSourceSinkFactoryImp::operator= (const FTSourceSinkFactoryImp&) {
	return *this;
}

FTSourceSinkFactory* FTSourceSinkFactory::getInstance() {
	static FTSourceSinkFactoryImp i;
	return &i;
}

void FTSourceSinkFactoryImp::clear() {
	sourceUrl_.clear();
	sinkUrl_.clear();
}

FT_STATUS FTSourceSinkFactoryImp::createUrlSource(const char* url, XI64 offset, 
					XI64 length, FTSource** source) {
	FTUrlSource* s = 0;
	int idx;
	if (!sourceUrl_.getFreeEntry(&idx, &s)) return FT_OBJ_POOL_IS_FULL;
	s->open(url, offset, length);
	*source = s;
	return FT_OK;
}

FT_STATUS FTSourceSinkFactoryImp::createUrlSink(const char* url, XI64 offset, 
												SinkFS fsType, FTSink** sink) {
	FTUrlSink* s = 0;
	int idx;
	if (!sinkUrl_.getFreeEntry(&idx, &s)) return FT_OBJ_POOL_IS_FULL;
	s->open(url, offset, fsType);
	
	*sink = s;
	return FT_OK;
}

FTSource* FTSourceSinkFactoryImp::getUrlSourceByHandle(const FT_SourceHandle handle) {
	FTUrlSource* source = 0;
	sourceUrl_.getObjByIndex(handle, &source);
	return source;
}

FTSink* FTSourceSinkFactoryImp::getUrlSinkByHandle(const FT_SinkHandle handle) {
	FTUrlSink* sink = 0;
	sinkUrl_.getObjByIndex(handle, &sink);
	return sink;
}

FT_STATUS FTSourceSinkFactoryImp::closeUrlSource(FTUrlSource* source) {
	if (!sourceUrl_.release(source)) return FT_OBJ_NOT_FOUND;
	return FT_OK;
}

FT_STATUS FTSourceSinkFactoryImp::closeUrlSink(FTUrlSink* sink) {
	if (!sinkUrl_.release(sink)) return FT_OBJ_NOT_FOUND;
	return FT_OK;
}

unsigned int FTSourceSinkFactoryImp::getUrlSourceFreeCount() {
	return sourceUrl_.getFreeCount();
}

unsigned int FTSourceSinkFactoryImp::getUrlSinkFreeCount() {
	return sinkUrl_.getFreeCount();
}

bool FTSourceSinkFactoryImp::getIndexByUrlSource(FTUrlSource* source, int* idx) {
	return sourceUrl_.getIndexByObj(source, idx);
}

bool FTSourceSinkFactoryImp::getIndexByUrlSink(FTUrlSink* sink, int* idx) {
	return sinkUrl_.getIndexByObj(sink, idx);
}

