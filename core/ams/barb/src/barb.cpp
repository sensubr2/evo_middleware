extern "C"{
#include "barb.h"
}

#include "barbMngr.h"
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("barb.cpp");
/***********************************************************
*
***********************************************************/
void pvr_barb_driver_register(pvr_monitor_fct report)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("pvr_barb_driver_register");

	AMS_DEBUG_TRACE(("start\n" ));
	BarbMngr::GetInstance()->SetReportFunc(report);

}
