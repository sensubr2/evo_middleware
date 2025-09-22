#include "xtvlite.h"

#define	_GROUP_ID_       XDEBUG_G_HARM
#define	_FILE_NAME_     "xtvlitestubs.c"


XL_STATUS XL_RecordStart(
		unsigned long  			tunerNumber,
		char*		   			fileName,
		XL_PROGRAM_DESCRIPTOR*	xlProgramDescriptor,
		unsigned long  			otherStreamsCount,
		unsigned long* 			otherStreamsArray,
		unsigned long* 			xConnection
)
{return (XL_STATUS)0;}

XL_STATUS XL_RecordStop(unsigned long   xConnection)
{return (XL_STATUS)0;}

XL_STATUS XL_PlayStart(
		char*	  				fileName,
		XL_PROGRAM_DESCRIPTOR*	xlProgramDescriptor,
		unsigned long* 			xConnection
)
{return (XL_STATUS)0;}



XL_STATUS XL_PlayStop(unsigned long   xConnection)
{return (XL_STATUS)0;}

XL_STATUS XL_Seek(
		unsigned long			xConnection,
		unsigned long			position,
		unsigned long			seekMode
)
{return (XL_STATUS)0;}

XL_STATUS XL_SetSpeed(
		unsigned long			xConnection,
		unsigned long			speed,
		unsigned long			direction		/* Play direction, XL_FORWARD or XL_BACKWARD*/
)
{return (XL_STATUS)0;}



