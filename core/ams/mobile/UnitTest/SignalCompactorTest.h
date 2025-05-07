
class EventProcessor;

struct SignalCompactoreFixture{
	SignalCompactoreFixture(){
		pEventProc = NULL;
		CreateSignalCompactor();
		UpdateCurrSignal();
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
	void UpdateCurrSignal()
	{
		pComp->GetTunerDataById(0)->SetNetworkId(3);
		pComp->GetTunerDataById(0)->SetTransportStreamId(2);
		pComp->GetTunerDataById(0)->SetServiceId(1);
		pComp->GetTunerDataById(0)->SetComponentTag(9);
		pComp->GetTunerDataById(0)->SetSrcAddressType(6);
		pComp->GetTunerDataById(0)->SetSrcAddress("222222");
		pComp->GetTunerDataById(0)->SetDestAddressType(4);
		pComp->GetTunerDataById(0)->SetDestAddress("555555");
	}

	unsigned short compareData()
	{
		if ((pComp->GetTunerDataById(0)->GetNetworkId() == pComp->GetTunerDataById(0)->GetNetworkId()) &&
			(pComp->GetTunerDataById(0)->GetTransportStreamId() == pComp->GetTunerDataById(0)->GetTransportStreamId())&&
			(pComp->GetTunerDataById(0)->GetServiceId() == pComp->GetTunerDataById(0)->GetServiceId())&&
			(pComp->GetTunerDataById(0)->GetComponentTag() == pComp->GetTunerDataById(0)->GetComponentTag())&&
			(pComp->GetTunerDataById(0)->GetSrcAddressType() == pComp->GetTunerDataById(0)->GetSrcAddressType()) &&
			(pComp->GetTunerDataById(0)->GetDestAddressType() == pComp->GetTunerDataById(0)->GetDestAddressType()) &&
			(strncmp((const char*)pComp->GetTunerDataById(0)->GetSrcAddress(),(const char*)pComp->GetTunerDataById(0)->GetSrcAddress(),6)==0) &&
			(strncmp((const char*)pComp->GetTunerDataById(0)->GetDestAddress(),(const char*)pComp->GetTunerDataById(0)->GetDestAddress(),6)==0))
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
	SignalCompactor *pComp;
};

