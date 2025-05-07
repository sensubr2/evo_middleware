
class EventProcessor;

struct MorCompactoreFixture{
	MorCompactoreFixture(){
		pEventProc = NULL;
		CreateMorCompactor();
		UpdateCurrMor();
	}
	~MorCompactoreFixture() {
		delete pEventProc;
		delete pComp;
	}
	void CreateMorCompactor()
	{
		BMOCK_EXPECT(pComp = new sysInfoCompactor(pEventProc));
		delete pComp;
		BMOCK_REPLAY;
		pComp = new sysInfoCompactor(pEventProc);
		BMOCK_VERIFY;

	}
	void UpdateCurrMor()
	{
		const char buff[] = {1,1,1,1,1};
	   pComp->GetData()->SetCompData(buff, 5);
	   pComp->GetData()->SetCompId(3);
	   pComp->GetData()->SetDataType(2);
	   pComp->GetData()->SetDataSize(5);
	}

	
	unsigned short compareBuffer(unsigned char* b1, unsigned char* b2, short buflen)
	{
		if (buflen == 0)
			return 1;
		for(int i = 0; i < buflen; i++ ){
			if (b1[i] != b2[i])
			{
				if(i == 0) i =0xff;
				return i;
			}
		}

		return 0;
	}

	EventProcessor *pEventProc;
	sysInfoCompactor *pComp;
};

