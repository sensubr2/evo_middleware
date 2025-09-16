/* Next 2 lines must appear before ctm_common_int.h include, because it is used also by CTMEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("CTMTransferItemImp.cpp", CTM_FT)

#include "ctm_common_int.h"

using namespace CTM_NS;

XSTATUS CTMTransferItemImp::init(const char* url,
			const char* path, CTMTransferItemType itemType) {
	itemType_ = itemType;
	strcpy(url_, url);
	strcpy(path_, path);
	return XSTATUS_OK;
}

XSTATUS CTMTransferItemImp::initMetadataItem(const char* url,
			const char* path, const XI64 offset, const XI64 length, bool isTocItem) {
	 init(url, path, METADATA_ITEM);
	 XI64Set(&offset_, &offset);
	 XI64Set(&length_, &length);
	 XI64SetLong(&contentLength_,0,0);
	 chunkId_ = UNDEF_UINT;
	 isToc_ = isTocItem;
	 return XSTATUS_OK;
}

XSTATUS CTMTransferItemImp::initContentChunk(const char* url,
			const char* path, const IMPEXP_ChunkId chunkId, bool isTocItem) {
	init(url, path, CONTENT_CHUNK);
	chunkId_ = chunkId;
	XI64SetLong(&offset_,0,UNDEF_ULONG);
	XI64SetLong(&length_,0,UNDEF_ULONG);
	XI64SetLong(&contentLength_,0,0);
	isToc_ = isTocItem;
	return XSTATUS_OK;
}

XSTATUS CTMTransferItemImp::initContentItem(const char* url,
			const char* path, const XI64 offset, const XI64 length, bool isTocItem) {
	init(url, path, CONTENT_ITEM);
	XI64Set(&offset_, &offset);
	XI64Set(&length_, &length);
	XI64SetLong(&contentLength_,0,0);
	chunkId_ = UNDEF_UINT;
	isToc_ = isTocItem;
	return XSTATUS_OK;
}

