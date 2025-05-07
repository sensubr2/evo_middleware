#include <Config.h>

struct EventProcessorFixture {
	EventProcessorFixture() {
		BMOCK_REPLAY;
		ep=new EventProcessor();
		BMOCK_VERIFY;
	}
	~EventProcessorFixture() {
		delete ep;
	}

	EventProcessor *ep;
};


struct ConfigEPFixture : EventProcessorFixture {
	ConfigEPFixture() {
		CreateCfgProcssor();
	}

	void CreateCfgProcssor()
	{
		BMOCK_REPLAY;
		pEventProc = new ConfigEP();
		BMOCK_VERIFY;
	}

	~ConfigEPFixture() {
		delete pEventProc;
	}

	ConfigEP *pEventProc;	
};

