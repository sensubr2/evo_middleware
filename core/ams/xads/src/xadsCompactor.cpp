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

	switch(recType_){
	case EV_PLAY_SUBSTITUTION:
		b	<< data_.GetXadsId();
		break;
	case EV_SUBSTITUTION_FAILURE:
		b	<< data_.GetXadsId()
			<< data_.GetFailureReason();
		break;
	case EV_SPLICE_FAILURE:
		break;
	case EV_EVALUATION_FAILURE:
		b	<< data_.GetADT_Version()
			<< data_.GetAttributeID();
		break;
	case EV_ADT_UPDATE:
		b	<< data_.GetADT_Version();
		break;
	case EV_ATTRIBUTE_UPDATE:
		b	<< data_.GetADT_Version()
			<< data_.GetAttributeID();
		break;
	case EV_ADD_SUBSTITUTION_REC:
		b	<< data_.GetAdInstanceId();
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

	switch((des[0] & 0xff)){
		case SUBSTITUTION_PLAY:
			data_.SetXadsId(SetLong(des + 1));
			SetRecordType(EV_PLAY_SUBSTITUTION);
			SetEventClass(data_.GetDataClass());
			break;
		case SUBSTITUTION_FAILURE:
			data_.SetXadsId(SetLong(des + 1));
			data_.SetFailureReason(des[5]);
			SetRecordType(EV_SUBSTITUTION_FAILURE);
			SetEventClass(data_.GetDataClass());
			break;
		case SPLICE_FAILURE:
			SetRecordType(EV_SPLICE_FAILURE);
			SetEventClass(data_.GetDataClass());
			break;
		case EVALUATION_FAILURE:
			data_.SetADT_Version(des[1]);
			data_.SetAttributeID(SetShort(des+2));
			SetRecordType(EV_EVALUATION_FAILURE);
			SetEventClass(data_.GetDataClass());
			break;
		case ADT_UPDATE:
			data_.SetADT_Version(des[1]);
			SetRecordType(EV_ADT_UPDATE);
			SetEventClass(data_.GetDataClass());
			break;
		case ATTRIBUTE_UPDATE:
			data_.SetADT_Version(des[1]);
			data_.SetAttributeID(SetShort(des+2));
			SetRecordType(EV_ATTRIBUTE_UPDATE);
			SetEventClass(data_.GetDataClass());
			break;
		case ADD_SUBSTITUTION_REC:
			data_.SetAdInstanceId(SetLong(des+1));
			SetRecordType(EV_ADD_SUBSTITUTION_REC);
			SetEventClass(data_.GetDataClass());
			break;
		default:
			break;
	}
}
