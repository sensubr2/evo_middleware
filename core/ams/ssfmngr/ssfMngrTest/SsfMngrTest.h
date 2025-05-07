class  AmsQueue;

struct SsfMngrFixture {
	SsfMngrFixture() {
		Ssf_ = SsfMngr::GetInstance();
		Ssf_->SetFileHandle(0);
		ssfAdapt = SsfAdapter::GetInstance();
		cfg_ = Config::GetInstance();
		PerData_ = new PersistData();
		
	}

	~SsfMngrFixture() {
		delete PerData_;
	}
	SsfMngr* Ssf_;
	AmsQueue* AmsQ_;
	SsfAdapter* ssfAdapt;
	Config* cfg_;
	PersistData* PerData_;
};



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

