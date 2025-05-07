struct EventProcessorFixture {
	EventProcessorFixture() {
		BMOCK_EXPECT(ep=new EventProcessor());
	}
	~EventProcessorFixture() {
		delete ep;
	}

	EventProcessor *ep;
};

struct LiveEventProcessorFixture : EventProcessorFixture {
	LiveEventProcessorFixture() {
		CreateLiveProcssor();
		CreateLiveCompactor();
		UpdateCompactoreData();
	}

	void CreateLiveCompactor()
	{
		BMOCK_EXPECT(pComp = new LiveCompactor(pEventProc));
		delete pComp;
		BMOCK_REPLAY;
		pComp = new LiveCompactor(pEventProc);
		BMOCK_VERIFY;
		pEventProc->SetDefualtCompactor((Compactor*) pComp);
	}
	void CreateLiveProcssor()
	{
		BMOCK_REPLAY;
		pEventProc = new LiveEP();
		BMOCK_VERIFY;
	}
	~LiveEventProcessorFixture() {
		delete pEventProc;
		delete pComp;
	}
	void UpdateCompactoreData()
	{
		pComp->GetNewData()->SetChannelObject(0);
		pComp->GetNewData()->SetVideo(0);
		pComp->GetNewData()->SetAudio(0);
		pComp->GetNewData()->SetData(0);

		pComp->GetCurrData()->SetChannelObject(0);
		pComp->GetCurrData()->SetVideo(0);
		pComp->GetCurrData()->SetAudio(0);
		pComp->GetCurrData()->SetData(0);
	}

	unsigned short compareData()
	{
		if ((pComp->GetCurrData()->GetChannelObject() == pComp->GetNewData()->GetChannelObject()) &&
			(pComp->GetCurrData()->GetVideo() == pComp->GetNewData()->GetVideo()) &&
			(pComp->GetCurrData()->GetAudio() == pComp->GetNewData()->GetAudio()) &&
			(pComp->GetCurrData()->GetData() == pComp->GetNewData()->GetData()))
			return 0;
		return 1;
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

	LiveEP *pEventProc;
	LiveCompactor *pComp;
};
