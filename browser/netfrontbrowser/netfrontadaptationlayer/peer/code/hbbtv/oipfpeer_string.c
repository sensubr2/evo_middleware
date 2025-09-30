
#include <ebl.h>
#include "nfengine.h"

#ifdef SLIM_CONFIG_USE_HBBTV
#include <slim/hbbtv/oipfpeer.h>

#ifdef NF_VERSION_MAJOR_THREE
OIPFString OIPF_AllocateString( const slim_char *in_str, slim_word in_len )
{ 
    return (OIPFString)String_NewSS((slim_char*)in_str, in_len);
}
#endif /* NF_VERSION_MAJOR_THREE */

slim_char* OIPF_OIPFString2Char(OIPFString in_oipfString)
{
	/* ugh, dangerous, this function should only be used in rare cases */
	slim_char* ptrToContents = 0;
	ptrToContents = TString_Lock((TString)in_oipfString);
	TString_Unlock((TString)in_oipfString);
	return ptrToContents;
}
#endif /*SLIM_CONFIG_USE_HBBTV*/
