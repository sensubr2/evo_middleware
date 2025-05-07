#include "Timer.h"
#include "utils.h"
#include "amsDebug.h"
#include <Windows.h>

AMS_DEBUG_DEFINE_FILE_INFO("Timer.cpp");

typedef struct
{
	DWORD			mSec;
	unsigned long	tag;
	TimerCallback	f;
} TimerThreadParam;

TimerThreadParam ttp[ TIMERS_NUM ];

DWORD WINAPI TimerThreadProc( LPVOID lpParameter )
{
	TimerThreadParam *p = (TimerThreadParam *)lpParameter;

	Sleep( p->mSec );
	p->f( p->tag );
	
	return 0;
};

/******************************************************
*	Init Timer
******************************************************/
void AmsTimer::Init(TimerCallback t, unsigned long )
{
	//set timer callback pointer
	timerCallback_ = t;
}


/******************************************************
*	Start Timer
******************************************************/
unsigned long AmsTimer::Start(int sec, TimerInfo info)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsTimer::Start");
	unsigned long tag = 0;

	if( info.tag )
	{
		//Stop timer if exists
		Stop( info );
	}

	for( int i = 0; i < TIMERS_NUM; i++ )
	{
		if( 0 == handles[ i ].tag )
		{
			handles[ i ].tag = info.tag;
			ttp[ i ].f = timerCallback_;
			ttp[ i ].mSec = (DWORD)( sec * 1000 );
			ttp[ i ].tag = info.tag;
			handles[ i ].handle = CreateThread(	NULL,
												1000,
												(LPTHREAD_START_ROUTINE)TimerThreadProc,
												(LPVOID)&ttp[ i ],
												0,
												NULL );
			if( NULL != handles[ i ].handle )
			{
				tag = info.tag;
				AMS_DEBUG_TRACE(("%d Sec, timer tag= %d", sec, info.tag));
			}
			else
			{
				tag = 0;
				handles[ i ].tag = 0;
				AMS_DEBUG_ERROR(("Error strart timer for %d Sec, timer tag= %d", sec, info.tag));
			}
			break;
		}
	}

	return tag;
}


/******************************************************
*	Stop Timer
******************************************************/
unsigned long AmsTimer::Stop(TimerInfo info)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsTimer::Start");

	for( int i = 0; i < TIMERS_NUM; i++ )
	{
		if( info.tag == handles[ i ].tag )
		{
			if( NULL != handles[ i ].handle )
			{
				CloseHandle( handles[ i ].handle );
				handles[ i ].handle = NULL;
				handles[ i ].tag = 0;
				AMS_DEBUG_TRACE(("stop timer, tag = %d\n", info.tag));
			}
			break;
		}
	}

	return (unsigned long)0;
}

/******************************************************
*
******************************************************/
long AmsTimer::GetCurrTime()
{
	return (long)GetCurrentTime();
}

/******************************************************
*
******************************************************/
long AmsTimer::GetHour()
{
	long seconds = 0;
	/*
	
	This function is not in use... (for now)

	SYSTEMTIME st;
	GetLocalTime(&st);	
	seconds = (st.wHour * 3600) + (st.wMinute * 60); */
	return seconds;
}

