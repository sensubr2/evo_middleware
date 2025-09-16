/* Next 2 lines must appear before ctm_common_int.h include, because it is used also by CTMEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("CTMTransferRequestFactoryImp.cpp", CTM_FT)

#include "ctm_common_int.h"

using namespace CTM_NS;

#ifndef _MSC_VER
#pragma instantiate StoragePool<CTMTransferRequestImp, CTM_SESSION_TABLE_SIZE>
#endif

CTMTransferRequestFactoryImp::CTMTransferRequestFactoryImp() {}
CTMTransferRequestFactoryImp::CTMTransferRequestFactoryImp(const CTMTransferRequestFactoryImp&) {}
CTMTransferRequestFactoryImp& CTMTransferRequestFactoryImp::operator= (const CTMTransferRequestFactoryImp&) {
	return *this;
}

CTMTransferRequestFactory* CTMTransferRequestFactory::getInstance() {
	static CTMTransferRequestFactoryImp i;
	return &i;
}

void CTMTransferRequestFactoryImp::clear() {
	StoragePool<CTMTransferRequestImp, CTM_SESSION_TABLE_SIZE>::clear();
}

XSTATUS CTMTransferRequestFactoryImp::createRequest(CTMTransferRequest** request, int *idx) {
	CTMTransferRequestImp* r = 0;
	if (!getFreeEntry(idx, &r)) return CTM_ERR_CANT_ALLOCATE;
	r->init(CTM_REQUEST_HTTP_ENUM);
	*request = r;
	return XSTATUS_OK;
}

XSTATUS CTMTransferRequestFactoryImp::createRequestFromUrl(const char* url,
			CTMTransferRequest** request) {
	CTMTransferRequestImp* r = 0;
	int idx = 0;
	if (!getFreeEntry(&idx, &r)) return CTM_ERR_CANT_ALLOCATE;
#ifdef PDL_ITERATION2
	/* url given by MSP in I2 is of a folder with metadata and stream files
	(no need for post processing). */
	r->init(CTM_REQUEST_HTTP_ENUM, url);
#else
	/* From I3 and onwards the url is a location of an NFF */
	r->init(CTM_REQUEST_NFF, url);
#endif /* PDL_ITERATION2 */
	*request = r;
	return XSTATUS_OK;
}

XSTATUS CTMTransferRequestFactoryImp::createRequestFromFolder(const char* url,
			CTMTransferRequest** request) {
	CTMTransferRequestImp* r = 0;
	int idx = 0;
	if (!getFreeEntry(&idx, &r)) return CTM_ERR_CANT_ALLOCATE;
	r->init(CTM_REQUEST_HTTP_ENUM, url);
	*request = r;
	return XSTATUS_OK;
}

XSTATUS CTMTransferRequestFactoryImp::releaseRequest(CTMTransferRequest* request) {
	if (!release((CTMTransferRequestImp*)request)) return CTM_ERR_CANT_ALLOCATE;
	return XSTATUS_OK;
}

CTMTransferRequest* CTMTransferRequestFactoryImp::getReqByIndex(const int idx) {
    CTMTransferRequestImp* retVal;
    return (getObjByIndex(idx, &retVal)) ? retVal : (CTMTransferRequest*)NULL;
}   


