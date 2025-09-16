#ifndef _INCLUDE_CTMTRANSFERREQUESTIMP_HPP_
#define _INCLUDE_CTMTRANSFERREQUESTIMP_HPP_

#include "CTM.hpp"
#include "CTMTransferItemImp.hpp"
#include "storagepool.h"

namespace CTM_NS {

    using namespace NDS_NS;

	typedef enum _CTMTransferRequestType {
		CTM_REQUEST_NFF,
		CTM_REQUEST_HTTP_ENUM,
	} CTMTransferRequestType;

    enum CTMTransferRequestDefs {
		CTM_REQUEST_ITEM_TABLE_SIZE = 9
	};

	class CTMTransferRequestImp;

	class CTMTransferRequestStrategy {
	public:
		XSTATUS init(CTMTransferRequestImp* request);
		virtual XSTATUS open() = 0;
		virtual XSTATUS nextMetadata(CTMTransferItemImp** item);
		virtual XSTATUS nextContent(CTMTransferItemImp** item);
		virtual XSTATUS close();

	protected:
		char* getFileNameFromPath(char* path);

	protected:
		CTMTransferRequestImp* request_;
	};

	class CTMTransferRequestStrategyHttpEnum : public CTMTransferRequestStrategy {
	public:
		XSTATUS open();

	protected:
		void processManual();
		void preparePath(char* path, char* source);
	};

	class CTMTransferRequestStrategyNFF : public CTMTransferRequestStrategy {
	public:
		static const char TOC_NAME[];
		enum {TOC_LENGTH = 188};

		XSTATUS open();
		XSTATUS nextMetadata(CTMTransferItemImp** item);
		XSTATUS nextContent(CTMTransferItemImp** item);
		XSTATUS close();

	private:
		void prepareTocPath();
		XSTATUS isTocReady(CTMTransferItemImp** item, bool& isReady);
		XSTATUS parseToc();

		char tocPath_[MAX_PATH_LENGTH];
		bool tocReady_;
		bool tocRequested_;
		CTMTransferItemImp* metadataItem_;
		CTMTransferItemImp* contentItem_;
		CTMTransferItemImp tocItem_;
	};

	class CTMTransferRequestImp : public CTMTransferRequest,
		private StoragePool<CTMTransferItemImp, CTM_REQUEST_ITEM_TABLE_SIZE> {
	public:
		friend class CTMTransferRequestStrategy;
		friend class CTMTransferRequestStrategyHttpEnum;
		friend class CTMTransferRequestStrategyNFF;

		XSTATUS init(CTMTransferRequestType type, const char* url = "");
		XSTATUS addMetadataItem(const char* url, XI64 offset, XI64 length);
		XSTATUS addContentChunk(const char* url, IMPEXP_ChunkId chunkId);
		XSTATUS addContentItem(const char* url, XI64 offset, XI64 length);
		XSTATUS open(const char* metadataPath, const char* contentPath);
		XSTATUS close();
		XSTATUS nextMetadata(CTMTransferItemImp** item);
		XSTATUS nextContent(CTMTransferItemImp** item);

		XSTATUS addMetadataItem(const char* url, const char* path, 
			XI64 offset, XI64 length, CTMTransferItemImp** item);
		XSTATUS addContentChunk(const char* url, const char* path, 
			IMPEXP_ChunkId chunkId, CTMTransferItemImp** item);
		XSTATUS addContentItem(const char* url, const char* path, 
			XI64 offset, XI64 length, CTMTransferItemImp** item);

		CTMTransferRequestType getType() { return type_; }

	private:
		CTMTransferItemImp* getFreeItem();

	private:
		char url_[IP_DEFS_MAX_HTTP_URL_LEN];
		char* contentPath_;
		char* metadataPath_;
		CTMTransferRequestType type_;

		CTMTransferRequestStrategy* strategy_;
		CTMTransferRequestStrategyNFF nffStrategy_;
		CTMTransferRequestStrategyHttpEnum httpEnumStrategy_;

		char iterMem_[2][sizeof(CTMTransferRequestImp::Iterator)];
		CTMTransferRequestImp::Iterator* metadataIter_;
		CTMTransferRequestImp::Iterator* contentIter_;
	};
}


#endif /* _INCLUDE_CTMTRANSFERREQUESTIMP_HPP_ */
