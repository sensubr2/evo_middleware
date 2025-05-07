#include <Framework\compactor.h>
#include <Framework\notifier.h>
#include <SsfMngr\headersCompactor.h>
#include <SsfMngr\ssfMngr.h>
#include <AmsPortingLayer\System.h>
#include <AmsPortingLayer\Timer.h>
#include <Framework\outBuffer.h>
#include <Config\config.h>
#include <outRecords.h>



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
	case HEADER:
		b << (unsigned char)HEADER  
			<< (unsigned char)LOG_FORMAT_VERSION  
			<< (unsigned char)HEADER_FLAG
			<< SsfAdapter::GetInstance()->GetCardId() 
			<< (unsigned char)CLIENT
			<< timeStamp_ 
		  << (unsigned short)Config::GetInstance()->GetPanelId()
		  << (unsigned short)DEFAULT_EVENT_CLASS
		  << (unsigned char)DATE_TIME             
		  << timeStamp_;

		  lastDateTimeRec_ = timeStamp_;

		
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
	OutBufferBe b(record_);

    recType_ = NO_CHANGE;

	unsigned char ev = (unsigned char)(des[0] & 0xff);
	switch(ev){
		case OPEN_FILE:
			recType_   = HEADER;
			WriteData(b);
			break;
		case CLOSE_FILE:
			//SsfMngr::GetInstance()->WriteSize();
			break;
		default:
			break;
	}
}

