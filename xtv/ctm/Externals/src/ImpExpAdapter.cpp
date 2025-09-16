#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers
#define _CRT_SECURE_NO_DEPRECATE
#define _SCL_SECURE_NO_DEPRECATE
#define _CRT_SECURE_NO_DEPRECATE

#include <string.h>
#include "ImpExpAdapter.hpp"
#include "FixedSizeAllocator.hpp"
#include "FixedSizeAllocator.cpp"
#include "BitMap.cpp"
#include "config.h"

using namespace NDS_NS;


//////////////////////////////////////////////////////////////////////////
#ifndef _MSC_VER
#pragma instantiate FixedSizeAllocator<sizeof(ImpExpSession), IMPEXP_SESSION_TABLE_SIZE>
#pragma instantiate BitMap<IMPEXP_SESSION_TABLE_SIZE>
#endif

static FixedSizeAllocator<sizeof(ImpExpSession), IMPEXP_SESSION_TABLE_SIZE>
	sessionAllocator;

ImpExpSession::ImpExpSession(IMPEXP_HANDLE handle, XPROGRAM_ID progId, CTM_SESSION_HANDLE ctmSessionHandle, ImpExpListener* listener) :
impExpHandle_(handle),
progId_(progId),
ctmSessionHandle_(ctmSessionHandle),
ImpExpListener_(listener)
{

}

bool ImpExpSession::getSessionHandle(IMPEXP_HANDLE* handle)
{
	CHECK_STATUS_AND_RETURN(!impExpHandle_, false);
	*handle = impExpHandle_;
	return true;
}

bool ImpExpSession::getProgramId(XPROGRAM_ID* progId)
{
	CHECK_STATUS_AND_RETURN(!progId_, false);
	*progId = progId_;
	return true;
}

bool ImpExpSession::getDestinationLocator(XLOCATOR* xlocator) {
	return false;
}


XSTATUS ImpExpSession::getFileInfo(IMPEXP_AssetFileType type, char* path, XI64* fileSize)
{
	XSTATUS st = X_OK;
	XI64SetLong(fileSize,0,0);

	IMPEXP_MD_INFO mdInfo;
	IMPEXP_CONT_INFO contentInfo;

	switch(type)
	{
		case IMPEXP_METADATA :
			st = IMPEXP_MD_GetDownloadInfo(impExpHandle_,&mdInfo);
			if (st) return st;
			strcpy(path, (char*)mdInfo.fullPath);
			break;
		case IMPEXP_CONTENT :			
			st = IMPEXP_CONT_GetDownloadInfo(impExpHandle_,&contentInfo);
			if (st) return st;
			strcpy(path, (char*)contentInfo.fullPath);
			XI64Set(fileSize,&contentInfo.appendPoint);
			break;
	}	
	return st;
}

/*
bool ImpExpSession::getFileInfo(IMPEXP_AssetFileType type, char* path, CT_size_t* fileSize) {
	switch(type) {
	case IMPEXP_CONTENT:
		strcpy(path, "\\10\\10.STR");
		//path = "\\A\\A.str"; //dest file   //"\\A\\A.ext"
		*fileSize = 0;
		break;
	case IMPEXP_XMA:
		strcpy(path, "\\10\\META_MAN.xma");
		*fileSize = 0;
		break;
	case IMPEXP_XMD:
		strcpy(path, "\\10\\META_MAN.xmd");
		*fileSize = 0;
		break;
	case IMPEXP_XMI:
		strcpy(path, "\\10\\META_MAN.xmi");
		*fileSize = 0;
		break;
	}
	return true;
}
*/
void ImpExpSession::setListener(ImpExpListener* listener)
{
	ImpExpListener_ = listener;
}

void ImpExpSession::setCtmSessionHandle(CTM_SESSION_HANDLE ctmSessionHandle)
{
	ctmSessionHandle_ = ctmSessionHandle;
}

XSTATUS ImpExpSession::startingMetadataImport(XI64 contentFileSize) 
{ 
	return IMPEXP_MD_StartingImport(impExpHandle_, contentFileSize);	
}

XSTATUS ImpExpSession::finishedMetadataImport() 
{	
	return IMPEXP_MD_FinishedImport(impExpHandle_);		
}

XSTATUS ImpExpSession::stopMetadataImport(IMPEXP_SESSION_CALLBACK ie_callback, void* tag)
{
	return IMPEXP_MD_Stop(impExpHandle_, ie_callback, tag);
}

XSTATUS ImpExpSession::getMetadataState(IMPEXP_MD_STATE* state) 
{
	return IMPEXP_MD_GetState(impExpHandle_, state);
	/*
	Convert from :
typedef enum _IMPEXP_MD_STATE {
	E_IMPEXP_MD_STATE_START = 0,
	E_IMPEXP_MD_STATE_IMPORTING,
	E_IMPEXP_MD_STATE_IMPORT_DONE,

	E_IMPEXP_MD_STATE_LAST
} IMPEXP_MD_STATE;
	
	to :

typedef enum _IMPEXP_MetadataStatus {	
	IMPEXP_METADATA_NOT_READY = 0,
	IMPEXP_METADATA_CHECK_PASS,
	IMPEXP_METADATA_CHECK_FAILED,
	IMPEXP_METADATA_READY
} IMPEXP_MetadataStatus;
*/
}

XSTATUS ImpExpSession::startingContentImport(XI64 contentFileSize) 
{ 	
	return IMPEXP_CONT_StartingImport(impExpHandle_, ctmSessionHandle_, contentFileSize);
}

XSTATUS ImpExpSession::finishedContentImport() 
{
	return IMPEXP_CONT_FinishedImport(impExpHandle_);
}

XSTATUS ImpExpSession::stopContentImport(IMPEXP_SESSION_CALLBACK ie_callback, void* tag)
{
	return IMPEXP_CONT_Stop(impExpHandle_, ie_callback, tag);
}

XSTATUS ImpExpSession::failedContentImport()
{
	return IMPEXP_CONT_Suspended(impExpHandle_);
}

bool ImpExpSession::contentImportProgress(CT_size_t bytesComplete) 
{
	//progress_ += bytesComplete;
	return true;
}

bool ImpExpSession::abort() { 
	//TODO: implement abort()
	return false; 
}

bool ImpExpSession::close() 
{
	bool closeFlag = ImpExp::getInstance()->releaseSession(this);
	return closeFlag; 
}

void* ImpExpSession::operator new(size_t block_size) {
	return sessionAllocator.allocateBlock();
}

void ImpExpSession::operator delete(void* mem_block) {
	sessionAllocator.freeBlock(mem_block);
}
