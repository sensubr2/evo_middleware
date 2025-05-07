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


struct SsfMngrEPFixture : EventProcessorFixture {
	SsfMngrEPFixture() {
		CreateSsfProcssor();
	}

	void CreateSsfProcssor()
	{
		BMOCK_REPLAY;
		pEventProc = new SsfMngrEP();
		BMOCK_VERIFY;
	}

	~SsfMngrEPFixture() {
		delete pEventProc;
	}

	SsfMngrEP *pEventProc;	
};

