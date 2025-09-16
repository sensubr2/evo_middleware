#ifndef _INCLUDE_CTMTRANSFERITEMIMP_HPP_
#define _INCLUDE_CTMTRANSFERITEMIMP_HPP_

//#include "ctm_common_int.h"
#include "config.h"
#include "CTM.hpp"

namespace CTM_NS {

	class CTMImp;
	typedef enum _CTMTransferItemType {
		METADATA_ITEM,
		CONTENT_CHUNK,
		CONTENT_ITEM
	} CTMTransferItemType;

	class CTMTransferItemImp {
	public:
		XSTATUS initMetadataItem(const char* url, const char* path, const XI64 offset, const XI64 length, bool isTocItem = false);
		XSTATUS initContentChunk(const char* url, const char* path, const IMPEXP_ChunkId chunkId, bool isTocItem = false);
		XSTATUS initContentItem(const char* url, const char* path, const XI64 offset,const XI64 length, bool isTocItem = false);

		CTMTransferItemType getType() const { return itemType_; }
		const char* getUrl() const { return url_; }
		const char* getPath() const { return path_; }
		IMPEXP_ChunkId getChunkId() const { return chunkId_; }
		void getOffset(XI64 &offset) const {XI64Set(&offset,&offset_); }
		void getLength(XI64 &length) const {XI64Set(&length,&length_); }
		void getContentLength(XI64 &contentLength) const {XI64Set(&contentLength,&contentLength_); }
		bool isToc() const { return isToc_; }

		void setPath(const char* path) { strcpy(path_, path); }
		void setOffset(CT_size_t offset) { XI64SetLong(&offset_,0,offset); }
		void setOffset(XI64 offset) { XI64Set(&offset_, &offset); }
		void setLength(CT_size_t length) { XI64SetLong(&length_,0,length); }
		void setLength(XI64 length) { XI64Set(&length_, &length); }
		void setContentLength(XI64 contentLength) { XI64Set(&contentLength_, &contentLength); }

	private:
		XSTATUS init(const char* url, const char* path, CTMTransferItemType itemType);

	private:
		CTMTransferItemType itemType_;
		char url_[IP_DEFS_MAX_HTTP_URL_LEN];
		char path_[MAX_PATH_LENGTH];
		IMPEXP_ChunkId chunkId_;
		XI64 offset_;
		XI64 length_;
		XI64 contentLength_;
		bool isToc_;
	};
}

#endif /* _INCLUDE_CTMTRANSFERITEMIMP_HPP_ */
