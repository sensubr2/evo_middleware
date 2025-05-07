#include "System.h"
#include "amsDebug.h"
#include "amsEvents.h"

AMS_DEBUG_DEFINE_FILE_INFO("AmsDebugUtils.cpp");
/******************************************************
*
******************************************************/
#ifdef AMS_DEBUG
char* getAmsEventName( AmsEvent ev )
{
	AMS_DEBUG_DEFINE_FUNC_INFO("getAmsEventName(AmsEvent)");
	
	static char name[64];
	unsigned char i;

	i = ( ev < LAST_EVENT ) ? ((unsigned char)ev) : ((unsigned char)LAST_EVENT);
	AMS_Sprintf( name, "%s [0x%02X]", _AmsEventName[i], ev );

	return name;
}
#else
char* getAmsEventName(AmsEvent)
{
	#define name "?????"
	return name;
}
#endif /* AMS_DEBUG */

