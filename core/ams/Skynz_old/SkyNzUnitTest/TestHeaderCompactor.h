#ifndef TEST_HEADER_COMPACTOR_H
#define TEST_HEADER_COMPACTOR_H

class EventProcessor;

struct HeaderCompactoreFixture{
	HeaderCompactoreFixture(){
		pEventProc = NULL;
		CreateHdrCompactor();
	}
	~HeaderCompactoreFixture() {
		delete pEventProc;
		delete pComp;
	}
	void CreateHdrCompactor()
	{
		BMOCK_EXPECT(pComp = new HeaderCompactor(pEventProc));
		delete pComp;
		BMOCK_REPLAY;
		pComp = new HeaderCompactor(pEventProc);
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
	HeaderCompactor *pComp;
	PersistData PerData_;
};

#endif