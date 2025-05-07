#include <DVRAdapter.h>
#include <pscAdapter.h>

struct DVRAdapterFixture {
	DVRAdapterFixture() {
		pscCat = new PscAdapter();
		PlaycatHandle_= pscCat->GetCatalogHandle();
		xconnection_ = pscCat->GetXconnection();
		progHandle_ = pscCat->GetProgramHandle();
		BMOCK_EXPECT_RETURN(XSTATUS_ERROR,XCATALOG_Open( &PlaycatHandle_ , (unsigned char*)CLIENT_NAME));
		BMOCK_REPLAY;
		dvrAdpt = new DvrAdapter();
		BMOCK_VERIFY;
	}
	~DVRAdapterFixture() {
		delete dvrAdpt;
		delete pscCat;
	}

	PscAdapter* pscCat;
	DvrAdapter* dvrAdpt;
	XCLIENT_notifyParams ntParam;
	XCATHANDLE PlaycatHandle_;
	XPROGHANDLE progHandle_;
	XCONNECTION xconnection_;
};
