#include "iAppCompactor.h"
#include "utils.h"
#include "amsDebug.h"
#include "amsQueue.h"


AMS_DEBUG_DEFINE_FILE_INFO("iAppCompactor.cpp");
/******************************************************
*
******************************************************/
void iAppCompactor::WriteData(OutBufferBe &b)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("iAppCompactor::WriteData");
	switch(recType_){
	case EV_APP_STARTING:
	case EV_APP_END:
		AMS_DEBUG_TRACE((" FOXTEL iAppCompactor: Write EV_APP_STARTING\n"));
	 	b << newApp_.GetNetwork()
		  << newApp_.GetTransponder()
		  << newApp_.GetService()
		  << newApp_.GetProvId()
		  << newApp_.GetAppId();
	  break;
	case EV_APP_DATA:
		b.SetIdx(16);
		b << newApp_.GetNetwork()
		  << newApp_.GetTransponder()
		  << newApp_.GetService()
		  << newApp_.GetProvId()
		  << newApp_.GetAppId()
		  << PRIVAT_DATA_LEN 
		  << newPrivateData_.GetPrivateData();
		  break;
	default:
		break;
	}
}

/************************************************
*
************************************************/
void iAppCompactor::Store(const char *des)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("iAppCompactor::Store");
	unsigned short network = 0;
	SetEventClass(0);
	SetRecordType(NO_CHANGE);
   
	AMS_DEBUG_TRACE(("event %s\n", getAmsEventName((AmsEvent)des[0])));

	switch((des[0] & 0xff)){
		case PROGRAM_OPEN: 
			network = AmsQueue::GetInstance()->GetNetworkId();
			newApp_.SetProgram(network,
				(unsigned short)(SetLong(des+1)),
				(unsigned short)(SetLong(des+5)));
			break;
		case APP_START:
			newApp_.SetApp(SetLong(des + 1), SetLong(des + 5));
			SetRecordType(EV_APP_STARTING);
			SetEventClass(newApp_.GetDataClass());
			break;
		case APP_END:
			newApp_.SetApp(SetLong(des + 1), SetLong(des + 5));
			SetRecordType(EV_APP_END);
			SetEventClass(newApp_.GetDataClass());
			break;
		case APP_DATA:
			newApp_.SetApp(SetLong(des + 1), SetLong(des + 5));
			newPrivateData_.SetPrivateData(des + 9);
			SetEventClass(newPrivateData_.GetDataClass());
			SetRecordType(EV_APP_DATA);
			break;
		default:
			break;
	}
}



