#include <SsfMngr\headersCompactor.h>
#include <Framework\outBuffer.h>
#include <Config\config.h>
#include <SsfMngr/VerifierAdapter.h>

AMS_DEBUG_DEFINE_FILE_INFO("headersCompactor.cpp");
/****************************************************
*
****************************************************/
void HeaderCompactor::Send(const char *des)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("HeaderCompactor::Send");

	Store(des);
}

/****************************************************
*
****************************************************/
void HeaderCompactor::WriteData(OutBufferBe &b)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("HeaderCompactor::WriteData");

	switch(recType_){
	case HEADER:
		b << (unsigned char)HEADER  
			<< Config::GetInstance()->GetPanelId()
			<< timeStamp_ 
			<< (unsigned char)LOG_FORMAT_VERSION  
			<< VerifierAdapter::GetInstance()->GetCardId() 
			<< (unsigned short)BUFF_SIZE 
			<< (unsigned char)CLIENT
			<< (unsigned char)DATE_TIME             
			<< timeStamp_;

		lastDateTimeRec_ = timeStamp_;

		//if (sysState == 0)
		//{
		//	b << (unsigned char)EV_POWER_UP << (unsigned short)0;
		//	sysState =  1;
		//}
		WriteToMngr(b.GetBufLength());
		break;
	default:
		break;
	}
}

/****************************************************
*
****************************************************/
void HeaderCompactor::Store(const char *des)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("HeaderCompactor::Store");
	OutBufferBe b(record_);

	recType_ = NO_CHANGE;
	unsigned char ev = (unsigned char)(des[0] & 0xff);
	switch(ev){
		case OPEN_FILE:
			recType_   = HEADER;
			WriteData(b);
			break;
		case CLOSE_FILE:
			SsfMngr::GetInstance()->WriteSize();
			break;
		default:
			break;
	}
}

