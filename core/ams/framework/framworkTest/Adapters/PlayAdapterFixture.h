#include <PlayAdapter.h>
#include <pscAdapter.h>

struct playAdapterFixture {
	playAdapterFixture() {
		pscCat = new PscAdapter();
		PlaycatHandle_= pscCat->GetCatalogHandle();
		xconnection_ = pscCat->GetXconnection();
		progHandle_ = pscCat->GetProgramHandle();
		BMOCK_EXPECT_RETURN(XSTATUS_ERROR,XCATALOG_Open( &PlaycatHandle_ , (unsigned char*)CLIENT_NAME));
		BMOCK_REPLAY;
		pAdpt = new PlayAdapter();
		BMOCK_VERIFY;		
	}
	~playAdapterFixture() {
		delete pAdpt;
		delete pscCat;
	}

	PscAdapter* pscCat;
	PlayAdapter* pAdpt;
	XCLIENT_notifyParams ntParam;
	XCATHANDLE PlaycatHandle_;
	XPROGHANDLE progHandle_;
	XCONNECTION xconnection_;
};
