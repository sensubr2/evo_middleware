#include "apitype.h"
//#include "appdebug.h"
#include "applog.h"

/*#define DBG_JDWP_MESSAGES*/

/*#ifdef DBG_JDWP_MESSAGES
    #define JDWPDebug  EngineDebug
#else
    #define JDWPDebug(params)
#endif*/


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_MCHAIDEBUGGER_DBG(params)
#else
    #define EPGE_DBG(params)
#endif
