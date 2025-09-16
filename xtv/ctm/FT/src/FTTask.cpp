
/* Next 2 lines must appear before ft_common.h include, because it is used also by FTEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("FTTask.cpp", CTM_FT)

#include "ft_common.h"

using namespace NDS_NS;
using namespace FT_NS;

#define FTTaskName "FT Task"

#ifdef _MSC_VER
/*static int o_fs_register_client( secure_attb *client_attb, const charF client_home ) {
	return 0;
}*/
#endif

FTTaskClass::FTTaskClass() : Task(FTTaskName) {}

static inline bool continueCondition(bool flag) {
#ifdef _MSC_VER
    return flag;
#else
    return true;
#endif
}

void FTTaskClass::main(void* data) {
	// Wait till the task is ready
	while (FTTask::getInstance()->handle_ == UNDEF_ULONG) {
		NDSOS::timeDelay(NDSOS::timeTickPerSec() / 2);
	}

	bool res = true;
    NDS_NS::Queue* queue = FTTask::getInstance()->getQueue();
	if (FT::getInstance()->init(queue)) return;

#ifdef CTM_MW_OTV
	FTTask::getInstance()->registerWithOtvfs();
#endif /* CTM_MW_OTV */
    do {
        res = queue->processNextMsg();
    }
    while (continueCondition(res));
}

bool FTTaskClass::run(int priority, unsigned long stackSize) {
	return Task::run(main, priority, stackSize);
}

bool FTTaskClass::shutdown() {
	return FT_OK == FT::getInstance()->shutdown();
}

#ifdef CTM_MW_OTV
void FTTaskClass::registerWithOtvfs() 
{
	static secure_attb register_client_attributes; /* must be static */
	static char PROD_NAME[10]="NDS XSG";
	static char APP_NAME[10]="IEPG";

	register_client_attributes.prod_name = F_make(char,0,PROD_NAME);
	register_client_attributes.appl_name = F_make(char,0,APP_NAME);
	register_client_attributes.prodid = 0x01;
	register_client_attributes.applid = 0x10;
	register_client_attributes.expiration_date = 0x7fffffff;
	register_client_attributes.authorization_flags = 0x28cd8;
	register_client_attributes.file_usage = 0xffffffff;
	register_client_attributes.file_limits = 0xffffffff;

	XSTATUS stat = o_fs_register_client(&register_client_attributes, NULL);
}
#endif /* CTM_MW_OTV */
