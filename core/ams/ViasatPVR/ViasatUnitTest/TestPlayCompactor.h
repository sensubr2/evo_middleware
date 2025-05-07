#ifndef TEST_PLAY_COMPACTOR_H
#define TEST_PLAY_COMPACTOR_H

class EventProcessor;

struct PlayCompactoreFixture{
	PlayCompactoreFixture(){
		pEventProc = NULL;
		CreatePlayCompactor();
		UpdateCurrPlay();
	}
	~PlayCompactoreFixture() {
		delete pEventProc;
		delete pComp;
	}
	void CreatePlayCompactor()
	{
		BMOCK_EXPECT(pComp = new PlayCompactor(pEventProc));
		delete pComp;
		BMOCK_REPLAY;
		pComp = new PlayCompactor(pEventProc);
		BMOCK_VERIFY;
	}
	void UpdateCurrPlay()
	{
		//pComp->GetNewData()->SetChannelKey(1);
		pComp->GetNewData()->SetRecordedTime(0x11);
		pComp->GetNewData()->SetSpeed(1000);
		pComp->GetNewData()->SetReviewBufferFlag(1);
		//pComp->GetNewData()->SetBookingType(1);
	
		//pComp->GetCurrData()->SetChannelKey(1);
		pComp->GetCurrData()->SetRecordedTime(0x11);
		pComp->GetCurrData()->SetSpeed(1000);
		pComp->GetCurrData()->SetReviewBufferFlag(1);
		//pComp->GetCurrData()->SetBookingType(1);
	}

	unsigned short compareData()
	{
		if (/*(pComp->GetCurrData()->GetChannelKey() == pComp->GetNewData()->GetChannelKey()) &&*/
			(pComp->GetCurrData()->GetRecordedTime() == pComp->GetNewData()->GetRecordedTime()) &&
			(pComp->GetCurrData()->GetSpeed() == pComp->GetNewData()->GetSpeed()) )
			return 0;
		return 1;
	}

	unsigned short compareBuffer(unsigned char* b1, unsigned char* b2, short buflen)
	{
		if (buflen == 0)
			return 1;
		for(int i = 0; i < buflen; i++ ){
			if (b1[i] != b2[i])
				return i;
		}

		return 0;
	}

	EventProcessor *pEventProc;
	PlayCompactor *pComp;
};


struct PlayAdapterFixture{
	PlayAdapterFixture(){
		pEventProc = NULL;
		CreatePlayAdapter();
	}
	~PlayAdapterFixture() {
		delete pEventProc;
		delete pAdapt;
	}
	void CreatePlayAdapter()
	{
		BMOCK_EXPECT_RETURN(1,pAdapt->OpenCatalog(E_XFILTER_RECORD_AND_MARKED_DELETED));
		BMOCK_REPLAY;
		pAdapt = new PlayAdapter();
		BMOCK_VERIFY;
	}

	unsigned short compareBuffer(unsigned char* b1, unsigned char* b2, short buflen)
	{
		if (buflen == 0)
			return 1;
		for(int i = 0; i < buflen; i++ ){
			if (b1[i] != b2[i])
				return i;
		}

		return 0;
	}

	EventProcessor *pEventProc;
	PlayAdapter *pAdapt;
};


#endif
