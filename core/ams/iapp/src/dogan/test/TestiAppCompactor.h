#ifndef TEST_IAPP_COMPACTOR_H
#define TEST_IAPP_COMPACTOR_H

class EventProcessor;

struct iAppCompactoreFixture{
	iAppCompactoreFixture(){
		pEventProc = NULL;
		CreateiAppCompactor();
	}

	~iAppCompactoreFixture() {
		delete pEventProc;
		delete pComp;
	}
	void CreateiAppCompactor()
	{
		BMOCK_EXPECT(pComp = new iAppCompactor(pEventProc));
		delete pComp;
		BMOCK_REPLAY;	
		pComp = new iAppCompactor(pEventProc);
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
	iAppCompactor *pComp;
};

#endif
