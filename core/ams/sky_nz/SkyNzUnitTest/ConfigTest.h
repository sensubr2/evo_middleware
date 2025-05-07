#include <Config/Config.h>

class EventProcessor;

struct EventProcessorFixture {
	EventProcessorFixture() {
		BMOCK_EXPECT(ep=new EventProcessor());
		delete ep;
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
		BMOCK_EXPECT(pEventProc = new ConfigEP());
		delete pEventProc;
		BMOCK_REPLAY;
		pEventProc = new ConfigEP();
		BMOCK_VERIFY;
	}

	~ConfigEPFixture() {
		delete pEventProc;
	}

	ConfigEP *pEventProc;	
};

