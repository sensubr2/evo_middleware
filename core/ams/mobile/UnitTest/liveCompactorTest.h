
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
		pComp->GetNewData()->SetNetworkId(3);
		pComp->GetNewData()->SetTransportStreamId(2);
		pComp->GetNewData()->SetServiceId(1);
		pComp->GetNewData()->SetComponentTag(9);
		pComp->GetNewData()->SetSrcAddressType(6);
		pComp->GetNewData()->SetSrcAddress("222222");
		pComp->GetNewData()->SetDestAddressType(4);
		pComp->GetNewData()->SetDestAddress("555555");
	}

	unsigned short compareData()
	{
		if ((pComp->GetCurrData()->GetNetworkId() == pComp->GetNewData()->GetNetworkId()) &&
			(pComp->GetCurrData()->GetTransportStreamId() == pComp->GetNewData()->GetTransportStreamId())&&
			(pComp->GetCurrData()->GetServiceId() == pComp->GetNewData()->GetServiceId())&&
			(pComp->GetCurrData()->GetComponentTag() == pComp->GetNewData()->GetComponentTag())&&
			(pComp->GetCurrData()->GetSrcAddressType() == pComp->GetNewData()->GetSrcAddressType()) &&
			(pComp->GetCurrData()->GetDestAddressType() == pComp->GetNewData()->GetDestAddressType()) &&
			(strncmp((const char*)pComp->GetCurrData()->GetSrcAddress(),(const char*)pComp->GetNewData()->GetSrcAddress(),6)==0) &&
			(strncmp((const char*)pComp->GetCurrData()->GetDestAddress(),(const char*)pComp->GetNewData()->GetDestAddress(),6)==0))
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

