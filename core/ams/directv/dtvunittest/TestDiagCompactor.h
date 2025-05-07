#ifndef TEST_Diag_COMPACTOR_H
#define TEST_Diag_COMPACTOR_H

class EventProcessor;

struct DiagCompactoreFixture{
	DiagCompactoreFixture(){
		pEventProc = NULL;
		CreateDiagCompactor();
	}
	~DiagCompactoreFixture() {
		delete pEventProc;
		delete pComp;
	}
	void CreateDiagCompactor()
	{
		BMOCK_EXPECT(pComp = new DiskMngCompactor(pEventProc));
		delete pComp;
		BMOCK_REPLAY;
		pComp = new DiskMngCompactor(pEventProc);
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
	DiskMngCompactor *pComp;
};


#endif
