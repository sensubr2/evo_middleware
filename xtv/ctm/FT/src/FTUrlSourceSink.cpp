
/* Next 2 lines must appear before ft_common.h include, because it is used also by FTEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("FTUrlSourceSink.cpp", CTM_FT)

#include "ft_common.h"

using namespace FT_NS;

//static FTSourceSinkFactoryImp* factory_ = (FTSourceSinkFactoryImp*)FTSourceSinkFactory::getInstance();

FT_STATUS FTUrlSource::open(const char* url, XI64 offset, XI64 length) {
	strcpy(url_, url);
	XI64Set(&offset_, &offset);
	XI64Set(&length_, &length);
	return FT_OK;
}

FT_STATUS FTUrlSource::close() {
	((FTSourceSinkFactoryImp*)FTSourceSinkFactory::getInstance())->closeUrlSource(this);
	return FT_OK;
}

FT_SourceHandle FTUrlSource::getHandle() {
	FT_SourceHandle handle;
	((FTSourceSinkFactoryImp*)FTSourceSinkFactory::getInstance())->getIndexByUrlSource(this, &handle);
	return handle;
}

const char* FTUrlSource::getUrl() { return  url_; }
void FTUrlSource::getOffset(XI64 &offset) { XI64Set(&offset, &offset_); }
void FTUrlSource::getLength(XI64 &length) { XI64Set(&length, &length_); }


//////////////////////////////////////////////////////////////////////////////////////
FT_STATUS FTUrlSink::open(const char* url, XI64 offset,SinkFS fsType) {
	strcpy(url_, url);
	XI64Set(&offset_, &offset);
	fsType_ = fsType;
	return FT_OK;
}

FT_STATUS FTUrlSink::close() {
	((FTSourceSinkFactoryImp*)FTSourceSinkFactory::getInstance())->closeUrlSink(this);
	return FT_OK;
}

FT_SinkHandle FTUrlSink::getHandle() {
	FT_SinkHandle handle;
	((FTSourceSinkFactoryImp*)FTSourceSinkFactory::getInstance())->getIndexByUrlSink(this, &handle);
	return handle;
}

const char* FTUrlSink::getUrl() { return  url_; }
void FTUrlSink::getOffset(XI64& offset) { XI64Set(&offset, &offset_); }
SinkFS FTUrlSink::getFSType()   { return fsType_; }
