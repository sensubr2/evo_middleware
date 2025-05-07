struct EventProcessorFixture {
	EventProcessorFixture() {
		BMOCK_EXPECT(ep=new EventProcessor());
	}
	~EventProcessorFixture() {
		delete ep;
	}

	EventProcessor *ep;
};

struct PlayEventProcessorFixture : EventProcessorFixture {
	PlayEventProcessorFixture() {
		CreatePlayProcessor();
		CreatePlayCompactor();
		UpdateCompactoreData();
	}

	void CreatePlayCompactor()
	{
		BMOCK_EXPECT(pComp = new PlayCompactor(pEventProc));
		delete pComp;
		BMOCK_REPLAY;
		pComp = new PlayCompactor(pEventProc);
		BMOCK_VERIFY;
		pEventProc->SetDefualtCompactor((Compactor*) pComp);
	}
	void CreatePlayProcessor()
	{
		BMOCK_REPLAY;
		pEventProc = new PlayEP();
		BMOCK_VERIFY;
	}
	~PlayEventProcessorFixture() {
		delete pEventProc;
		delete pComp;
	}
	void UpdateCompactoreData()
	{
		pComp->GetNewData()->SetChannelObjectId(0);
		pComp->GetNewData()->SetRecordedTime(0);
		pComp->GetNewData()->SetSpeed(0);
		pComp->GetNewData()->SetReviewBufferFlag(0);

		pComp->GetCurrData()->SetChannelObjectId(0);
		pComp->GetCurrData()->SetRecordedTime(0);
		pComp->GetCurrData()->SetSpeed(0);
		pComp->GetCurrData()->SetReviewBufferFlag(0);
	}

	PlayEP *pEventProc;
	PlayCompactor *pComp;
};
