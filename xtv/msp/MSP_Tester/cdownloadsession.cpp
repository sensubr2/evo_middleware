

#include "cmsphelper.hpp"
#include "cdownloadsession.hpp"
#include "cmediasessionmgr.hpp"
#include "cmediasessioneventmgr.hpp"
#include "cmediasessionnotificationmgr.hpp"

CDownloadSession::CDownloadSession ()
				
{

}

CDownloadSession::~CDownloadSession ()
{

}

MSP_STATUS CDownloadSession::Init (PVOID pInitParams)
{
	return 0;
}
MSP_STATUS CDownloadSession::Start ()
{
	return 0;
}
MSP_STATUS CDownloadSession::Stop ()
{
	return 0;
}

MSP_STATUS CDownloadSession::ReloadConfigParams ()
{
	return 0;
}


MSP_STATUS CDownloadSession::ProcessEvent (MEDIA_SESSION_EVENT *pEvent,
										   MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult)
{
	return 0;
}

MSP_STATUS CDownloadSession::GetProperty (SESSION_PROPERTY propSession, PVOID value)
{
	return 0;
}

MSP_STATUS CDownloadSession::SetProperty (SESSION_PROPERTY propSession, PVOID value)

{
	return 0;
}
