#ifndef TEST_SIGNAL_COMPACTOR_H
#define TEST_SIGNAL_COMPACTOR_H

class EventProcessor;

struct SignalCompactoreFixture{
	SignalCompactoreFixture(){
		pEventProc = NULL;
		CreateSignalCompactor();
	}

	~SignalCompactoreFixture() {
		delete pEventProc;
		delete pComp;
	}
	void CreateSignalCompactor()
	{
		BMOCK_EXPECT(pComp = new SignalCompactor(pEventProc));
		delete pComp;
		BMOCK_REPLAY;
		pComp = new SignalCompactor(pEventProc);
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
	SignalCompactor *pComp;
};


#endif
