#ifndef TEST_DVR_COMPACTOR_H
#define TEST_DVR_COMPACTOR_H

class EventProcessor;

struct DVRCompactoreFixture{
	DVRCompactoreFixture(){
		pEventProc = NULL;
		CreateDVRCompactor();
		UpdateCurrDVR();
	}
	~DVRCompactoreFixture() {
		delete pEventProc;
		delete pComp;
	}
	void CreateDVRCompactor()
	{
		BMOCK_EXPECT(pComp = new DVRCompactor(pEventProc));
		delete pComp;
		BMOCK_REPLAY;
		pComp = new DVRCompactor(pEventProc);
		pComp->SetTimeStamp(47872);
		BMOCK_VERIFY;
	}
	void UpdateCurrDVR()
	{
		pComp->GetNewData()->SetChannelObject(1);
		pComp->GetNewData()->SetStartRecord(1212);
		pComp->GetNewData()->SetEndRecord(1400);
		pComp->GetNewData()->SetRecordedTime(4444);
		pComp->GetNewData()->SetReviewBufferFlag('1');
		pComp->GetNewData()->SetBookingType(1);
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
	DVRCompactor *pComp;
};


#endif
