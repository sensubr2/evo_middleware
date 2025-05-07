#include "System.h"
#include "amsDebug.h"
#include "amsEvents.h"

/******************************************************
*
******************************************************/
char* getAmsEventName( AmsEvent ev )
{
#ifdef AMS_DEBUG
	static char name[64];
	unsigned char i;

	i = ( ev < LAST_EVENT ) ? ((unsigned char)ev) : ((unsigned char)LAST_EVENT);
	AMS_Sprintf( name, "%s [0x%02X]", _AmsEventName[i], ev );
#else
	#define name "?????"
#endif /* AMS_DEBUG */
	return name;
}

char* getAmsEventName( unsigned char ev )
{
	return getAmsEventName( (AmsEvent)ev );
}

