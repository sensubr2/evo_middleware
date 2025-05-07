#include "ssfMngrEP.h"
#include "scheduler.h"
#include "compactor.h"
#include "config.h"
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("ssfMngrEP.cpp");

AmsEvent ev;
/************************************************
*
************************************************/
SsfMngrEP::SsfMngrEP()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngrEP::SsfMngrEP");

	ssf_ = SsfMngr::GetInstance();
	Config::GetInstance()->AddObserver(this);
	ssf_->AddObserver(this);
}

/************************************************
*
************************************************/
void SsfMngrEP::ProcessEvent(const char *des)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngrEP::ProcessEvent");

	ev = NO_AMS_EVENT;
	switch((des[0] & 0xff)){
		case PREPARE_FORWARD:
			AMS_DEBUG_TRACE(("PREPARE_FORWARD event arrived\n"));
			EventProcessor::ProcessEvent(des); /*  for diagnostic !!! */
			ssf_->ForwardArrived( des );
			break;
		case HEADEND_REQUESTED_SESSION:
			AMS_DEBUG_TRACE(("HEADEND_REQUESTED_SESSION event arrived\n"));
			ssf_->ForwardArrived( des );
			break;
/* Ghost file. CQ075540: AMS daily callback does not work */
		case CLOSE_SSF_SESSION:
			AMS_DEBUG_TRACE(("CLOSE_SSF_SESSION event arrived\n"));
			ssf_->CloseSsfSession( des );
			break;
		case GHOST_FILE_TIMER:
			AMS_DEBUG_TRACE(("GHOST_FILE_TIMER event arrived\n"));
			ssf_->CloseGhost();
			break;
/* END_of Ghost file */
		case INIT_SYSTEM:
			ev = INIT_SYSTEM;
			AMS_DEBUG_TRACE(("INIT_SYSTEM event arrived\n"));
			ssf_->Init();
		default:
			AMS_DEBUG_TRACE(("0x%02X event arrived\n", (des[0] & 0xff)));
			break;
	}
}

/************************************************
*
************************************************/
void SsfMngrEP::ProcessNotification(unsigned short message)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngrEP::ProcessNotification");

	char des[1] = {0};

	switch( message )
	{
	case ADD_PANEL:
		AMS_DEBUG_TRACE(("got ADD_PANEL[0x%04X] notification\n", message));
		ssf_->Open();
		break;
	case REMOVE_PANEL:
		AMS_DEBUG_TRACE(("got REMOVE_PANEL[0x%04X] notification\n", message));
		ssf_->InitFiles(); //Need to delete all files
		break;
	case CHANGE_PANEL:
		AMS_DEBUG_TRACE(("got CHANGE_PANEL[0x%04X] notification\n", message));
		ssf_->InitFiles();
		break;
	case CHANGE_EVENT_CLASS:
		AMS_DEBUG_TRACE(("got CHANGE_EVENT_CLASS[0x%04X] notification\n", message));
		ssf_->Close();
		break;
	case OPEN_FILE:
		AMS_DEBUG_TRACE(("got OPEN_FILE[0x%04X] notification\n", message));
		des[0] = (unsigned char)OPEN_FILE;
		EventProcessor::ProcessEvent(des);
		break;
	case OPEN_EXISTING_FILE:
		AMS_DEBUG_TRACE(("got OPEN_EXISTING_FILE[0x%04X] notification\n", message));
		des[0] = (unsigned char)OPEN_EXISTING_FILE;
		EventProcessor::ProcessEvent(des);
		break;
	case OPEN_FILE_WITHOUT_HEADER:
		AMS_DEBUG_TRACE(("got OPEN_FILE_WITHOUT_HEADER[0x%04X] notification\n", message));
		des[0] = (unsigned char)OPEN_FILE_WITHOUT_HEADER;
		EventProcessor::ProcessEvent(des);
		break;			
	case CLOSE_FILE:
		AMS_DEBUG_TRACE(("got CLOSE_FILE[0x%04X] notification\n", message));
		des[0] = (unsigned char)CLOSE_FILE;
		EventProcessor::ProcessEvent(des);
		GetDefualtCompactor()->ResetData();
		break;
	default:
		AMS_DEBUG_TRACE(("got 0x%04X notification\n", message));
		break;
	}
}

/************************************************
*
************************************************/
