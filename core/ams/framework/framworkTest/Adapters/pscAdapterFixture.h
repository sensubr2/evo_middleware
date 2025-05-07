#include <PscAdapter.h>

struct pscAdapterFixture {
	pscAdapterFixture() {
		BMOCK_REPLAY;
		pscCat = new PscAdapter();
		catHandle_= pscCat->GetCatalogHandle();
		progHandle_= pscCat->GetProgramHandle();
		clientId_ = pscCat->GetClientId();
		xconnection_ = pscCat->GetXconnection();
		BMOCK_VERIFY;
	}
	~pscAdapterFixture() {
		delete pscCat;
	}

	PscAdapter* pscCat;
	XCATHANDLE catHandle_;
	XPROGHANDLE progHandle_;
	XCLIENT_ID clientId_;
	XCONNECTION xconnection_;
};
