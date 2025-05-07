#include <Config/config.h>
#include "configParams.h"


/************************************************
*
************************************************/
Config::Config()
{}

/************************************************
*
************************************************/
Config* Config::GetInstance()
{
	static Config cfg;
	return &cfg;
}

/************************************************
*
************************************************/
unsigned short Config::GetPanelId()
{
	return DEFAULT_LIVE_DURATION;
}

/************************************************
*
************************************************/
unsigned short Config::GetEventClass()
{
	return (short)DEFAULT_EVENT_CLASS;
}

/************************************************
*
************************************************/
unsigned short Config::GetMinDuration()
{
	return DEFAULT_LIVE_DURATION;
}

/************************************************
*
************************************************/
short Config::Init(){return 0;}
void Config::UpdateNp(const char *des){}

