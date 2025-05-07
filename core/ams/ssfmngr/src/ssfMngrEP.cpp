#include "ssfMngrEP.h"
#include "scheduler.h"
#include "compactor.h"
#include "config.h"
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("ssfMngrEP.cpp");

/************************************************
* SsfMngrEP constructor
************************************************/
SsfMngrEP::SsfMngrEP()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngrEP::SsfMngrEP");

	ssf_ = SsfMngr::GetInstance();
	Config::GetInstance()->AddObserver(this);
	ssf_->AddObserver(this);
}

/************************************************
* process of input events
************************************************/
void SsfMngrEP::ProcessEvent(const char *des)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngrEP::ProcessEvent");

	ev_ = (AmsEvent)(des[0] & 0xff);

	switch( ev_ ){
		case FS_UPDATE:
			AMS_DEBUG_TRACE(("FS_UPDATE event arrived\n"));
			startCallbackTimer(0);                 /* start timer to safety_value sec till FS updated */
			break;
		case CALLBACK_TIMER:
			AMS_DEBUG_TRACE(("CALLBACK_TIMER event arrived\n"));
			EventProcessor::ProcessEvent(des);     /* for diagnostic event */
			ssf_->CallbackTimerArrived(des);
			startCallbackTimer(ssf_->UpdateForwardTime());
			break;
		case RESTART_TIMER:
			AMS_DEBUG_TRACE(("RESTART_TIMER event arrived\n"));
			startCallbackTimer(ssf_->UpdateForwardTime());
			break;
		case HEADEND_REQUESTED_SESSION:
			AMS_DEBUG_TRACE(("HEADEND_REQUESTED_SESSION event arrived\n"));
			ssf_->ImmediateCallback( ev_ );
			break;
		case IMMEDIATE_CALLBACK:
            AMS_DEBUG_TRACE(("IMMEDIATE_CALLBACK event arrived\n"));
            EventProcessor::ProcessEvent(des);     /* for diagnostic event */
			if(Config::GetInstance()->IsAmsIntervalMethod())
			{
				HandleIntervalMethodTimer();
			}
			else
			{
				ssf_->ImmediateCallback( ev_ );
			}
			break;
		case RANDOMIZE_TIMER_CALLBACK:
			AMS_DEBUG_TRACE(("RANDOMIZE_TIMER_CALLBACK event arrived\n"));
			EventProcessor::ProcessEvent(des);	   /* for diagnostic event */
			if(Config::GetInstance()->IsAmsIntervalMethod())
			{
				HandleIntervalMethodTimer();
			}
			break;
		case INIT_SYSTEM:
			AMS_DEBUG_TRACE(("INIT_SYSTEM event arrived\n"));
			ssf_->Init();
			if(Config::GetInstance()->IsAmsIntervalMethod())
			{
				HandleIntervalMethodTimer();
			}else
			{
				startCallbackTimer(ssf_->UpdateForwardTime());

			}
			break;
		case BOOTUP_DATA:
			AMS_DEBUG_TRACE(("BOOTUP_DATA event arrived\n"));
			ssf_->SetPreviousRebootReason(des[1]);
			break;
		default:
			AMS_DEBUG_TRACE(("0x%02X event arrived\n", ev_));
			break;
	}
	ev_= NO_AMS_EVENT;
}

/************************************************
* process of input notifications
************************************************/
void SsfMngrEP::ProcessNotification(unsigned short message)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngrEP::ProcessNotification");

	char des[1] = {0};

	switch( message )
	{
	case ADD_PANEL:
		AMS_DEBUG_TRACE(("got ADD_PANEL[0x%04X] notification\n", message));
		startCallbackTimer(ssf_->UpdateForwardTime());
		ssf_->Open();
		break;
	case REMOVE_PANEL:
		AMS_DEBUG_TRACE(("got REMOVE_PANEL[0x%04X] notification\n", message));
		stopCallbackTimer();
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
	case CHANGE_FORWARD_PARAMS:
		AMS_DEBUG_TRACE(("got CHANGE_FORWARD_PARAMS[0x%04X] notification\n", message));
		if( Config::GetInstance()->IsAmsForwardParams() )
		{
			startCallbackTimer(ssf_->UpdateForwardTime());
		}
		else
		{
			if(Config::GetInstance()->IsAmsIntervalMethod())
			{
				HandleIntervalMethodTimer();
			}
			else
			{
				AMS_DEBUG_ERROR(("CHANGE_FORWARD_PARAMS not supported in this ssfmngr!\n"));
			}
		}
		break;
	default:
		AMS_DEBUG_TRACE(("got 0x%04X notification\n", message));
		break;
	}

}

/************************************************
*
************************************************/
void SsfMngrEP::startCallbackTimer(int status)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngrEP::startCallbackTimer");

	long interval_2_forward;
	long timer_interval = Config::GetInstance()->GetTimerInterval();
	long safety_value = Config::GetInstance()->GetSafetyValue();

	AMS_DEBUG_TRACE(("Start\n"));
    stopCallbackTimer();  /* To prevent two timers at same time */

	if( ( INIT_SYSTEM == ev_ ) || ( FS_UPDATE == ev_ ) )
	{
	   Scheduler::GetInstance()->StartTimer(safety_value, RESTART_TIMER, 0);
	   return;
	}

	if( ( 0 != status ) || ( ev_ == CALLBACK_TIMER ) )
	{
		AMS_DEBUG_WARN(("calculate forward time failed, start for event RESTART_TIMER\n"));
		Scheduler::GetInstance()->StartTimer(timer_interval, RESTART_TIMER, 0);
		return;
	}

	/* RESTART_TIMER callback */
	interval_2_forward = getTimeTillConnectionWin();

	if( ( interval_2_forward > timer_interval ) ||
		( interval_2_forward < 0 ) ) // in connection windows
	{
		AMS_DEBUG_TRACE(("StartTimer for RESTART_TIMER event\n"));
		Scheduler::GetInstance()->StartTimer(timer_interval, RESTART_TIMER, 0);
		return;
	}

	if( interval_2_forward > safety_value )
		interval_2_forward = interval_2_forward - safety_value;
	else
		interval_2_forward = 1;

	Scheduler::GetInstance()->StartTimer(interval_2_forward, CALLBACK_TIMER, 0);
	AMS_DEBUG_TRACE(("StartTimer for CALLBACK_TIMER event, %d sec\n", interval_2_forward));
}

/************************************************
*
************************************************/
void SsfMngrEP::stopCallbackTimer()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngrEP::stopCallbackTimer");

	AMS_DEBUG_TRACE(("Start\n"));
	Scheduler::GetInstance()->StopTimer(RESTART_TIMER ,0);
	Scheduler::GetInstance()->StopTimer(CALLBACK_TIMER ,0);
}

/************************************************
*
************************************************/
long SsfMngrEP::getTimeTillConnectionWin()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngrEP::getTimeTillConnectionWin");

	long currTime = AmsTimer::GetCurrTime();
	unsigned long conWin = ssf_->GetConnectionWin();
	long interval = 0;

	interval =  conWin - currTime;
	AMS_DEBUG_TRACE(("current Time = %d, Connection windows = %d, interval= %d\n", currTime, conWin, interval));

	return interval;
}

/************************************************
*
************************************************/
void SsfMngrEP::HandleIntervalMethodTimer()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngrEP::HandleIntervalMethodTimer");


	long forwardInterval = Config::GetInstance()->GetForwardRecurrence();
	long currTime = AmsTimer::GetCurrTime();
    long lastForwardTime = ssf_->GetLastForwardTime();

	if(forwardInterval < TIMER_INTERVAL)
	{
		forwardInterval = TIMER_INTERVAL;
	}

	if(lastForwardTime == 0) /* Init case */
	{
		lastForwardTime = currTime;
		ssf_->SetLastForwardTime(lastForwardTime);
		AMS_DEBUG_TRACE(("lastForwardTime = 0 update it to currTime= %d\n", currTime));
	}

	stopCallbackTimer();


	long timeFromLastForward = currTime - lastForwardTime;

	AMS_DEBUG_TRACE(("lastForwardTime= %d, forwardInterval= %d, currTime= %d, ev_=%d\n", lastForwardTime, forwardInterval, currTime, ev_));


	if(( timeFromLastForward > forwardInterval) || ( ev_ == IMMEDIATE_CALLBACK) || ( ev_ == RANDOMIZE_TIMER_CALLBACK))
	{
		ssf_->ImmediateCallback(ev_);
		ssf_->SetLastForwardTime(currTime);
		AMS_DEBUG_TRACE(("Timer interval expired - Request Immediate Callback\n"));
	}

	Scheduler::GetInstance()->StartTimer(forwardInterval, RANDOMIZE_TIMER_CALLBACK, 0);
	AMS_DEBUG_TRACE(("Start RANDOMIZE_TIMER_CALLBACK timer\n"));

}


