#ifndef SIGNALEVENTPROCESSORTEST_H
#define SIGNALEVENTPROCESSORTEST_H




struct EventProcessorFixture {
	EventProcessorFixture() {
		BMOCK_EXPECT(ep=new EventProcessor());
	}
	~EventProcessorFixture() {
		delete ep;
	}

	EventProcessor *ep;
};

struct SignalEventProcessorFixture : EventProcessorFixture {
	SignalEventProcessorFixture() {
		CreateSignalProcssor();
		CreateSignalCompactor();
		
	}

	void CreateSignalCompactor()
	{
		BMOCK_EXPECT(pComp = new SignalCompactor(pEventProc));
		delete pComp;
		BMOCK_REPLAY;
		pComp = new SignalCompactor(pEventProc);
		BMOCK_VERIFY;
		pEventProc->SetDefualtCompactor((Compactor*) pComp);
	}
	void CreateSignalProcssor()
	{
		BMOCK_REPLAY;
		pEventProc = new SignalEP();
		BMOCK_VERIFY;
	}
	~SignalEventProcessorFixture() {
		delete pEventProc;
		delete pComp;
	}
	void UpdateCompactoreData()
	{
		
	}

	unsigned short compareData()
	{
		/*if ((pComp->GetCurrData()->GetChannelObject() == pComp->GetNewData()->GetChannelObject()) &&
			(pComp->GetCurrData()->GetVideo() == pComp->GetNewData()->GetVideo()) &&
			(pComp->GetCurrData()->GetAudio() == pComp->GetNewData()->GetAudio()) &&
			(pComp->GetCurrData()->GetData() == pComp->GetNewData()->GetData()))
			return 0;
		return 1;*/
	}

	unsigned short compareBuffer(unsigned char* b1, unsigned char* b2, short buflen)
	{
		if (buflen == 0)
			return 1;
		for(int i = 0; i < buflen; i++ ){
			if (b1[i] != b2[i])
				return 1;
		}

		return 0;
	}

	SignalEP *pEventProc;
	SignalCompactor *pComp;
};


#endif