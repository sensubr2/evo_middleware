#include <live/liveEP.h>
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
		pComp->GetNewData()->SetSCIds(3);
		pComp->GetNewData()->SetSid((unsigned char *)"1234");
	}

	unsigned short compareData()
	{
		if ((pComp->GetCurrData()->GetSCIds() == pComp->GetNewData()->GetSCIds()) &&
			(strncmp((const char*)pComp->GetCurrData()->GetSid(),(const char*)pComp->GetNewData()->GetSid(),6)==0))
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

	LiveEP *pEventProc;
	LiveCompactor *pComp;
};

