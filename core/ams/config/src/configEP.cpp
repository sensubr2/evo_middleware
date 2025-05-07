#include <config/inc/configEP.h>
#include <framework/inc/scheduler.h>
#include <framework/inc/amsEvents.h>
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("configEP.cpp");
/****************************************************
*
****************************************************/
ConfigEP::ConfigEP()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("ConfigEP::ConfigEP");

	cfg_ = Config::GetInstance();
}
/****************************************************
*
****************************************************/
void ConfigEP::ProcessEvent(const char *des)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("ConfigEP::ProcessEvent");

	switch((des[0] & 0xff)){
		case NP_PARAM:
			AMS_DEBUG_TRACE(("INIT NP_PARAM event arrived\n"));
			cfg_->UpdateNp(des);
			break;
		case INIT_CONFIGURATION:
			AMS_DEBUG_TRACE(("INIT_CONFIGURATION event arrived\n"));
			cfg_->Init();
			break;
		default:
			AMS_DEBUG_TRACE(("event = 0x%02X\n", (des[0] & 0xff)));
			break;
	}
}

