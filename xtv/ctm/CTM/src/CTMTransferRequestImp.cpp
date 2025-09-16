/* Next 2 lines must appear before ctm_common_int.h include, because it is used also by CTMEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("CTMTransferRequestImp.cpp", CTM_FT)

#include "ctm_common_int.h"
/*CQ 1274027:new.h missing - compilation issue in CTM due to migration to recent version of GCC
Change in code to include 'new' instead of 'new.h' This requires that tool chain of all projects include this file*/
#include <new> //placement new support

using namespace NDS_NS;
using namespace CTM_NS;

#ifndef _MSC_VER
#pragma instantiate StoragePool<CTMTransferItemImp, CTM_REQUEST_ITEM_TABLE_SIZE>
#endif

//////////////////////////////////////////////////////////////////////////

XSTATUS CTMTransferRequestImp::init(CTMTransferRequestType type, const char* url) {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestImp::init)
	clear();
	type_ = type;
	strcpy(url_, url);
	strategy_ = ((CTM_REQUEST_NFF == type) ?
		(CTMTransferRequestStrategy*)&nffStrategy_ : (CTMTransferRequestStrategy*)&httpEnumStrategy_);
	strategy_->init(this);
	metadataIter_ = new((char*)iterMem_[0]) Iterator(*this);
	contentIter_ = new((char*)iterMem_[1]) Iterator(*this);
	return XSTATUS_OK;
}

XSTATUS CTMTransferRequestImp::open(const char* metadataPath, const char* contentPath) {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestImp::open)
	metadataPath_ = const_cast<char*>(metadataPath);
	contentPath_ = const_cast<char*>(contentPath);
	return strategy_->open();
}

XSTATUS CTMTransferRequestImp::close() {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestImp::close)
	strategy_->close();
    ((CTMTransferRequestFactoryImp*)CTMTransferRequestFactory::getInstance())
        ->releaseRequest(this);
    return XSTATUS_OK;
}

XSTATUS CTMTransferRequestImp::addMetadataItem(const char* url, XI64 offset,
				XI64 length) {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestImp::addMetadataItem)
	CTMTransferItemImp* item;
    return addMetadataItem(url, "", offset, length, &item);
}

XSTATUS CTMTransferRequestImp::addContentChunk(const char* url, IMPEXP_ChunkId chunkId) {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestImp::addContentChunk)
	CTMTransferItemImp* item;
    return addContentChunk(url, "", chunkId, &item);
}

XSTATUS CTMTransferRequestImp::addContentItem(const char* url, XI64 offset,
                XI64 length) {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestImp::addContentItem)
	CTMTransferItemImp* item;
	return addContentItem(url, "", offset, length, &item);
}

XSTATUS CTMTransferRequestImp::addMetadataItem(const char* url, const char* path,
				XI64 offset, XI64 length, CTMTransferItemImp** item) {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestImp::addMetadataItem)
	*item = getFreeItem();
	if (!(*item)) return CTM_ERR_CANT_ALLOCATE;
	(*item)->initMetadataItem(url, path, offset,length);
	return XSTATUS_OK;
}

XSTATUS CTMTransferRequestImp::addContentChunk(const char* url, const char* path, 
				IMPEXP_ChunkId chunkId, CTMTransferItemImp** item) {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestImp::addContentChunk)
	*item = getFreeItem();
	if (!(*item)) return CTM_ERR_CANT_ALLOCATE;
	(*item)->initContentChunk(url, path, chunkId);
	return XSTATUS_OK;
}

XSTATUS CTMTransferRequestImp::addContentItem(const char* url, const char* path,
				XI64 offset, XI64 length, CTMTransferItemImp** item) {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestImp::addContentItem)
	*item = getFreeItem();
	if (!(*item)) return CTM_ERR_CANT_ALLOCATE;
	(*item)->initContentItem(url, path, offset, length);
	return XSTATUS_OK;
}

XSTATUS CTMTransferRequestImp::nextContent(CTMTransferItemImp** item) {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestImp::nextContent)
	return strategy_->nextContent(item);
}

XSTATUS CTMTransferRequestImp::nextMetadata(CTMTransferItemImp** item) {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestImp::nextMetadata)
	return strategy_->nextMetadata(item);
}

CTMTransferItemImp* CTMTransferRequestImp::getFreeItem() {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestImp::getFreeItem)
    CTMTransferItemImp* item = 0;
    int idx;
    if (!getFreeEntry(&idx, &item)) return 0;
    return item;
}

//////////////////////////////////////////////////////////////////////////
XSTATUS CTMTransferRequestStrategy::init(CTMTransferRequestImp* request) {
	request_ = request;
	return XSTATUS_OK;
}

static char* getFileName(char *path, char tok)
{
	XDEBUG_DEFINE_FUNC(getFileName)
	int i;
	bool found = false;
	for (i = strlen(path)-1; i >= 0; i--)
	{
		if (path[i] == tok)
		{
			found = true;
			break;
		}
		if (!path[i])
		{
			/* End of string */
			break;
		}
	}
	if (found)
	{
		return path+i;
	}
	return ((char*)0);
}

char* CTMTransferRequestStrategy::getFileNameFromPath(char* path) {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestStrategy::getFileNameFromPath)
	/* The glorified POSIX subset does not support strrchr :( */
//	char* pathPos = strrchr(path, '\\'); 
	char* pathPos = getFileName(path, '\\'); 
	if (pathPos) return pathPos+1;
//	pathPos = strrchr(path, '/');
	pathPos = getFileName(path, '/');
	if (pathPos) return pathPos+1;
	return (char*)NULL;
}

XSTATUS CTMTransferRequestStrategy::nextContent(CTMTransferItemImp** item) {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestStrategy::nextContent)
	while (request_->contentIter_->next(item)) {
		if (CONTENT_ITEM == (*item)->getType() || CONTENT_CHUNK == (*item)->getType())
			return XSTATUS_OK;
	}
	*item = 0;
	return XSTATUS_OK;
}

XSTATUS CTMTransferRequestStrategy::nextMetadata(CTMTransferItemImp** item) {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestStrategy::nextMetadata)
	while (request_->metadataIter_->next(item)) {
		if (METADATA_ITEM == (*item)->getType()) 
			return XSTATUS_OK;
	}
	*item = 0;
	return XSTATUS_OK;
}

XSTATUS CTMTransferRequestStrategy::close() {
	return XSTATUS_OK;
}
//////////////////////////////////////////////////////////////////////////
const char CTMTransferRequestStrategyNFF::TOC_NAME[] = "TOC.DAT";

void CTMTransferRequestStrategyNFF::prepareTocPath() {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestStrategyNFF::prepareTocPath)
	strcpy(tocPath_, request_->metadataPath_);
	char* pathPos = getFileNameFromPath(tocPath_);
	/* Assert that pathPos is not null !!!!!! */
	strcpy(pathPos, TOC_NAME);
}

XSTATUS CTMTransferRequestStrategyNFF::parseToc() {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestStrategyNFF::parseToc)
	char buff[TOC_LENGTH];
	char tocErrorMsg[TOC_ERROR_MSG_SIZE];
	TocData info;

	CHECK_STATUS_AND_RETURN(!XTVFSAdapter::readFileToBuffer(tocPath_, buff, TOC_LENGTH), CTM_ERR_INVALID_PARAMS);
	InStream in(buff, TOC_LENGTH);
	TocReader reader(&info);
	XSTATUS stat = reader.parse(&in);
	if (stat) {
		if (reader.getErrorMsg(tocErrorMsg)) 
		{
			XDEBUG_HIGH_REPORT_1(XDEBUG_LABU_MSG_FLAG, "Error in TOC: %s", tocErrorMsg);
		}
		else 
		{
			XDEBUG_HIGH_REPORT_0(XDEBUG_LABU_MSG_FLAG, "Error in TOC");
		}
		return stat; //error in TOC
	}

	XI64 offset;
	XI64 length;
	info.GetIndexObjectInfo(offset, length);
	metadataItem_->setOffset(offset);
	metadataItem_->setLength(length);

	info.GetMediaObjectInfo(offset, length);
	contentItem_->setOffset(offset);
	contentItem_->setLength(length);

	//set content-length both in metadata and in content items
	metadataItem_->setContentLength(length);
	contentItem_->setContentLength(length);
	return XSTATUS_OK;
}

XSTATUS CTMTransferRequestStrategyNFF::open() {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestStrategyNFF::open)
	tocRequested_ = tocReady_ = false;
	prepareTocPath();

	XI64 zeroOffset;
	XI64 zeroLength;
	XI64 tocLength;
	XI64SetLong(&zeroOffset,0,0);
	XI64SetLong(&zeroLength,0,0);
	XI64SetLong(&tocLength,0,TOC_LENGTH);
	CHECK_CTM_STATUS(tocItem_.initMetadataItem(request_->url_, tocPath_, zeroOffset, tocLength, true));
	CHECK_CTM_STATUS(request_->addMetadataItem(request_->url_, request_->metadataPath_, zeroOffset, zeroLength, &metadataItem_));
	CHECK_CTM_STATUS(request_->addContentItem(request_->url_, request_->contentPath_, zeroOffset, zeroLength, &contentItem_));
	return XSTATUS_OK;
}

XSTATUS CTMTransferRequestStrategyNFF::isTocReady(CTMTransferItemImp** item, bool& isReady) {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestStrategyNFF::isTocReady)
	if (!tocRequested_) {
		tocRequested_ = true;
		*item = &tocItem_;
		isReady = false;
	} else if (!tocReady_) {
		tocReady_ = true;
		CHECK_CTM_STATUS(parseToc());
		isReady = true;
	} else {
		isReady = true;
	}
	return XSTATUS_OK;
}

XSTATUS CTMTransferRequestStrategyNFF::nextContent(CTMTransferItemImp** item) {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestStrategyNFF::nextContent)
	bool isReady = false;
	CHECK_CTM_STATUS(isTocReady(item, isReady)); //item is point to toc
	if (!isReady) return XSTATUS_OK;
	return CTMTransferRequestStrategy::nextContent(item);
}

XSTATUS CTMTransferRequestStrategyNFF::nextMetadata(CTMTransferItemImp** item) {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestStrategyNFF::nextMetadata)
	bool isReady = false;
	CHECK_CTM_STATUS(isTocReady(item, isReady)); //item is point to toc
	if (!isReady) return XSTATUS_OK;
	return CTMTransferRequestStrategy::nextMetadata(item);
}

XSTATUS CTMTransferRequestStrategyNFF::close() {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestStrategyNFF::close)
	//delete TOC file
	if (tocReady_) {
		if (!XTVFSAdapter::deleteFile(tocPath_)) {
			XDEBUG_HIGH_REPORT_1(XDEBUG_LABU_MSG_FLAG, "Failed to delete TOC file. path=%s", tocPath_);
			return XSTATUS_ERROR;
		}
	}
	tocRequested_ = tocReady_ = false;
	return XSTATUS_OK;
}
//////////////////////////////////////////////////////////////////////////
void CTMTransferRequestStrategyHttpEnum::preparePath(char* path, char* url) {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestStrategyHttpEnum::preparePath)
	strcpy(path, request_->metadataPath_);
	char* pathPos = getFileNameFromPath(path);
	if (0 == pathPos) return;
	char* sourcePos = getFileNameFromPath(url);
	if (0 == sourcePos) return;
	strcpy(pathPos, sourcePos);
}

void CTMTransferRequestStrategyHttpEnum::processManual() {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestStrategyHttpEnum::processManual)
	CTMTransferRequestImp::Iterator iter(*request_);
	CTMTransferItemImp* item;
	while (iter.next(&item)) {
		if (METADATA_ITEM == item->getType()) {
			char path[MAX_PATH_LENGTH];
			preparePath(path, (char*)item->getUrl());
			item->setPath(path);
		} else {
			item->setPath(request_->contentPath_);
		}
	}
}

XSTATUS CTMTransferRequestStrategyHttpEnum::open() {
	XDEBUG_DEFINE_FUNC(CTMTransferRequestStrategyHttpEnum::open)
	char* url;
	IMPEXP_AssetFileType type;
	CTMTransferItemImp* item = 0;
	XI64 zeroOffset;
	XI64 zeroLength;
	XI64SetLong(&zeroOffset,0,0);
	XI64SetLong(&zeroLength,0,0);

	processManual();
	if (!strlen(request_->url_)) return XSTATUS_OK;
	if (!HTTPFSEnumerate::enumerate(request_->url_)) return XSTATUS_ERROR;
	while (HTTPFSEnumerate::next(&url, &type)) {
		if (IMPEXP_CONTENT == type) {
			CHECK_CTM_STATUS(request_->addContentItem(url, request_->contentPath_, zeroOffset, zeroLength, &item));
		} else  {
			char path[MAX_PATH_LENGTH];
			preparePath(path, url);
			CHECK_CTM_STATUS(request_->addMetadataItem(url, path, zeroOffset, zeroLength, &item));
		}
	}
	return XSTATUS_OK;
}


