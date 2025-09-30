#ifndef _OIPFPEER_STRING_H_
#define _OIPFPEER_STRING_H_

#include <slim/basis/string.h>

#ifdef __cplusplus
extern "C"
{
#endif

/*!
\addtogroup oipfString
@{
*/

/*! 
OIPFString type that is used for ensuring that 
OIPF specific strings that are exchanged between platform and browser 
are allocated on the browser side.
OIPFString is used for all cases where the browser asks the 
platform for OIPF specific string information.
*/
typedef PeerString OIPFString;

/*! 
Allocates a OIPF-specific string on the browser's memory management side. 

\param in_str an array of bytes, UTF-8 encoded.
\param in_len length of the string

\return a newly allocated OIPFString, or slim_nil on allocation failure
*/
#define OIPF_AllocateString(in_str,in_len) Peer_AllocateString(in_str,in_len)	

/* @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _OIPFPEER_STRING_H_ */

