#include <framework/inc/utils.h>
#include <iapp/inc/iAppCompactor.h>
#include "amsDebug.h"


/******************************************************
*
******************************************************/
void iAppCompactor::WriteData(OutBufferBe &b)
{
	switch(recType_){
	case EV_APP_STARTING:
	case EV_APP_END:
		b	<< newApp_.GetProvId()
			<< newApp_.GetAppId();
	  break;
	case EV_APP_DATA:
		b.SetIdx(PRIVAT_DATA_LEN);
		b << newApp_.GetProvId()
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
	SetEventClass(0);
	SetRecordType(NO_CHANGE);

	switch((des[0] & 0xff)){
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
			SetRecordType(EV_APP_DATA);
			SetEventClass(newPrivateData_.GetDataClass());
			break;
		default:
			break;
	}
}
