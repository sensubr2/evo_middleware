#include <ssfmngr\inc\headersCompactor.h>
#include <amsportinglayer\inc\Timer.h>
#include <framework\inc\outBuffer.h>
#include <config\inc\config.h>
#include <ssfmngr\inc\VerifierAdapter.h>


/****************************************************
*
****************************************************/
void HeaderCompactor::Send(const char *des)
{
	Store(des);
}

/****************************************************
*
****************************************************/
void HeaderCompactor::WriteData(OutBufferBe &b)
{
	switch(recType_){
	case EV_EOF:
		b << (unsigned char)EV_EOF << timeStamp_;
		break;
	case HEADER:
		b << (unsigned char)HEADER  
		<< (unsigned char)LOG_FORMAT_VERSION 
		<< (unsigned char)HEADER_FLAG
		<< VerifierAdapter::GetInstance()->GetCardId()
		<< (unsigned char)CLIENT
		<< timeStamp_ 
		<< Config::GetInstance()->GetPanelId() 
		<< Config::GetInstance()->GetEventClass()
		<< (unsigned char)DATE_TIME             
		<< timeStamp_;
		lastDateTimeRec_ =  timeStamp_;
		break;
	
	default:
		break;
	}

	if (b.GetBufLength())
		WriteToMngr(b.GetBufLength(),false);
}

/****************************************************
*
****************************************************/
void HeaderCompactor::Store(const char *des)
{
	OutBufferBe b(record_);
  
	unsigned char ev = (unsigned char)(des[0] & 0xff);
	switch(ev){
		case CLOSE_FILE:
			recType_ = EV_EOF;
          	timeStamp_ = AmsTimer::GetCurrTime();
			WriteData(b);
			break;
		case OPEN_FILE:
			recType_   = HEADER;
			timeStamp_ = AmsTimer::GetCurrTime();
			WriteData(b);
			break;
		default:
			break;
	}
}

