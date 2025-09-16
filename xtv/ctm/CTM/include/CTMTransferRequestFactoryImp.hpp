#ifndef _INCLUDE_CTMTRANSFERREQUESTFACTORYIMP_HPP_
#define _INCLUDE_CTMTRANSFERREQUESTFACTORYIMP_HPP_

#include "CTM.hpp"
#include "CTMTransferRequestImp.hpp"
#include "storagepool.h"
#include "CTMImp.hpp"


namespace CTM_NS {
    using namespace NDS_NS;

    class CTMTransferRequestFactoryImp : public CTMTransferRequestFactory,
		StoragePool<CTMTransferRequestImp, CTM_SESSION_TABLE_SIZE> {
	private:
		friend class CTMTransferRequestFactory;
		// private copy constructor and assignment operator to avoid object copying
		CTMTransferRequestFactoryImp();
		CTMTransferRequestFactoryImp(const CTMTransferRequestFactoryImp&);
		CTMTransferRequestFactoryImp& operator= (const CTMTransferRequestFactoryImp&);

	public:
		XSTATUS createRequest(CTMTransferRequest** request, int *idx);
		XSTATUS createRequestFromUrl(const char* url, CTMTransferRequest** request);
		XSTATUS createRequestFromFolder(const char* url, CTMTransferRequest** request);
		XSTATUS releaseRequest(CTMTransferRequest* request);
        CTMTransferRequest* getReqByIndex(const int idx);

	private:
		void clear();
	};
}

#endif /* _INCLUDE_CTMTRANSFERREQUESTFACTORYIMP_HPP_ */

