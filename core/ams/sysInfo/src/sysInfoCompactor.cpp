#include "sysInfoCompactor.h"
#include "utils.h"

#include "amsDebug.h"


/******************************************************
*
******************************************************/
void sysInfoCompactor::WriteData(OutBufferBe &b)
{

	char data_size = 0;
	switch(recType_){
	case EV_DELETE_AMS_FILE:
	   b << data_.GetDeleteReason();
	  break;
	case EV_COMPONENT_DATA:
		data_size = data_.GetDataSize();
		b.SetIdx(data_size);
       b << data_.GetCompId()
         << data_.GetDataType()
		 << data_size
		 << data_.GetCompData();
	   break;
	default:
		break;
	}
}

/************************************************
*
************************************************/
void sysInfoCompactor::Store(const char *des)
{
	SetEventClass(0);
	SetRecordType(NO_CHANGE);
	unsigned char data_s = 0;

	switch((des[0] & 0xff)){
		case AMS_FILE_DELETE:
			SetRecordType(EV_DELETE_AMS_FILE);
			SetEventClass(data_.GetDataClass());
			data_.SetDeleteReason((unsigned char)des[1]);
			break;
		case COMPONENT_DATA:
			SetRecordType(EV_COMPONENT_DATA);
			SetEventClass(data_.GetDataClass());
			data_s = (char)SetShort(des + 3);
			data_.SetCompId((unsigned char) des [1]);
			data_.SetDataType((unsigned char) des [2]);
			data_.SetDataSize(data_s);
			data_.SetCompData((char*)(des + 5), data_s);
			break;
		default:
			break;
	}
}



