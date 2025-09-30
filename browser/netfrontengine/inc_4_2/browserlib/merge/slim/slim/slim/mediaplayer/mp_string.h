#ifndef _MP_STRING_H_
#define _MP_STRING_H_

#include <slim/basis/string.h>

#ifdef __cplusplus
extern "C"
{
#endif

/*!
\addtogroup mpString
@{
*/

/*! 
MPString type that is used for ensuring that 
MediaPlayer specific strings that are exchanged between platform and browser 
are allocated on the browser side.
MPString is used for all cases where the browser asks the 
platform for MediaPlayer specific string information.
*/
typedef PeerString MPString;

/*! 
Allocates a MediaPlayer specific string on the browser's memory management side. 

\param in_str an array of bytes, UTF-8 encoded.
\param in_len length of the string

\return a newly allocated MPString, or slim_nil on allocation failure
*/
#define MP_AllocateString(in_str,in_len) Peer_AllocateString(in_str,in_len)	

/* @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _MP_STRING_H_ */

