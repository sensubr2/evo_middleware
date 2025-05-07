#ifndef TEST_IAPP_COMPACTOR_H
#define TEST_IAPP_COMPACTOR_H

class EventProcessor;

struct LiveCompactoreFixture{
	LiveCompactoreFixture(){
		pEventProc = NULL;
		CreateLiveCompactor();
		UpdateCurrLive();
	}
	~LiveCompactoreFixture() {
		delete pEventProc;
		delete pComp;
	}
	void CreateLiveCompactor()
	{
		BMOCK_EXPECT(pComp = new LiveCompactor(pEventProc));
		delete pComp;
		BMOCK_REPLAY;
		pComp = new LiveCompactor(pEventProc);
		BMOCK_VERIFY;
	}
	void UpdateCurrLive()
	{
		pComp->GetNewData()->SetProgram(1,1,1);
		pComp->GetNewData()->SetVideo(1);
		pComp->GetNewData()->SetAudio(1);
		pComp->GetNewData()->SetData(1);

		pComp->GetCurrData()->SetProgram(2,2,2);
		pComp->GetCurrData()->SetVideo(0xA);
		pComp->GetCurrData()->SetAudio(0xB);
		pComp->GetCurrData()->SetData(0xC);
	}

	unsigned short compareData()
	{
		if ((pComp->GetCurrData()->GetNetwork() == pComp->GetNewData()->GetNetwork()) &&
			(pComp->GetCurrData()->GetTransponder() == pComp->GetNewData()->GetTransponder()) &&
			(pComp->GetCurrData()->GetService() == pComp->GetNewData()->GetService()) &&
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
				return i;
		}

		return 0;
	}

	EventProcessor *pEventProc;
	LiveCompactor *pComp;
};

#endif