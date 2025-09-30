#ifndef _OIPFPEER_AVCOMPONENT_H__
#define _OIPFPEER_AVCOMPONENT_H__
#ifdef SLIM_CONFIG_USE_HBBTV
#include <slim/hbbtv/oipfpeer.h>

struct _avcomponents_
{
	slim_char*  fId; /*skip first 8*/
	slim_int    fType;
	slim_double	fAspectRatio;
	slim_int	fAudioChannels;
	slim_char	*fEncoding;
	slim_bool	fEncrypted;
	slim_bool	fHearingImpaired;
	slim_char  *fLanguage;
	slim_bool	fAudioDescription;
};

#endif /*SLIM_CONFIG_USE_HBBTV*/

#endif






