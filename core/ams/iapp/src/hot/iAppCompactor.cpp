#include <framework/inc/utils.h>
#include <iapp/inc/iAppCompactor.h>
#include "amsDebug.h"
#include "outRecords.h"


/******************************************************
*
******************************************************/
void iAppCompactor::WriteData(OutBufferBe &b)
{
	switch(recType_){
	case EV_APP_STARTING:
	  b << newApp_.GetAppId()
		<< newApp_.GetProvId();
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
	    default:
			break;
	}
}



