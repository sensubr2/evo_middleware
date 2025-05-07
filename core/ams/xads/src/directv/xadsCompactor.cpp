#include <framework/inc/utils.h>
#include "xadsCompactor.h"
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("xadsCompactor.cpp");
/******************************************************
*
******************************************************/
void XadsCompactor::WriteData(OutBufferBe &b)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("XadsCompactor::WriteData");

    unsigned short data_len = data_.GetAdnDataLen();

	switch(recType_){
	case EV_LOG_ADN:
		b.SetIdx(data_len);
		b << data_len << (char*)data_.GetAdnData();
		break;
	case EV_ADD_SUBSTITUTION_REC:
		b	<< dvrData_.GetAdInstancesId();
		break;
	case EV_ADD_SUBSTITUTION_DEL:
		b	<< dvrData_.GetAdInstancesId();
		break;
	default:
		break;
	}
}

/************************************************
*
************************************************/
void XadsCompactor::Store(const char *des)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("XadsCompactor::Store");

	SetEventClass(0);
	SetRecordType(NO_CHANGE);
	unsigned short data_len = 0;

	switch((des[0] & 0xff)){
		case LOG_ADN_DATA:
            data_len = SetShort(des + 1);
			if ( data_len > MAX_ADN_DATA_LEN)
			{
				data_len = MAX_ADN_DATA_LEN;
			}

			data_.SetAdnDataLen(data_len);
			data_.SetAdnData((unsigned char*)(des + 3));
			SetRecordType(EV_LOG_ADN);
			SetEventClass(data_.GetDataClass());
			break;
		case ADD_SUBSTITUTION_REC:
			dvrData_.SetAdInstanceId(SetLong(des+1));
			SetRecordType(EV_ADD_SUBSTITUTION_REC);
			SetEventClass(dvrData_.GetDataClass());
			break;
		case ADD_SUBSTITUTION_DEL:
			dvrData_.SetAdInstanceId(SetLong(des+1));
			SetRecordType(EV_ADD_SUBSTITUTION_DEL);
			SetEventClass(dvrData_.GetDataClass());
			break;
		default:
			break;
	}
}

