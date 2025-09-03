
#include <stdio.h>
//#include <common.h>
#include <ucos.h>

/* header files at settop */
#include "bstd.h"
#include "bkni.h"

void XTV_Harm_trace (const char * format,...)
{
	va_list variableArgs;
	char	finalString[1000];
	char*	opPoint;

//	printf("[XTV_Harm_trace]:");
	opPoint = finalString;
	/*evaluate the variable arguments*/
	va_start(variableArgs,format);
	vsprintf(opPoint, format, variableArgs);
	va_end(variableArgs);
	/*all done, output the string*/
   	printf(finalString);
}

#if (defined(HARMONIZER) && defined(RASP))
#include "meta_def.h"
#include "meta_rpl.h"
META_STATUS MetaSetPlaybackIFrameTime(META_CONTEXT contextHandle, int timeOrigin, META_TIME	timeOffset, META_PACKET_TIME *pPacketTime)
{}

META_STATUS MetaGetNextIFrames(META_CONTEXT			contextHandle,
							   unsigned int			requestedIFrameCount,
							   META_PACKET_TIME	   *aIFrameArray,
							   unsigned int		   *pReturnedIFrameCount)
{}

META_STATUS MetaGetPreviousIFrames	(META_CONTEXT			contextHandle,
									 unsigned int			requestedIFrameCount,
									 META_PACKET_TIME	   *aIFrameArray,
									 unsigned int		   *pReturnedIFrameCount)
{}

#endif

