#ifndef _OIPFPEER_STRING_H_
#define _OIPFPEER_STRING_H_

#ifdef SLIM_CONFIG_USE_HBBTV

#include <slim/hbbtv/oipfpeer_types.h>
#include <slim/slim.h>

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
strings that are exchanged between platform and browser 
are allocated on the browser side.
OIPFString is used for all cases where the browser asks the 
platform for string information.
*/
typedef slim_opaque OIPFString;

/*! 
Allocates a OIPF-specific string on the browser's memory management side. 

\param in_str an array of bytes, UTF-8 encoded.
\param in_len length of the string

\return a newly allocated OIPFString, or slim_nil on allocation failure
*/
OIPFString OIPF_AllocateString(const slim_char *in_str, slim_word in_len);

/*!
Makes an OIPFString accessible as as slim_char*, zero terminated. 
The returned slim_char* is temporary, 
don't use after leaving current scope.

\param in_oipfString OIPFString to be made accessible
\return temporarily available pointer to a UTF-8 slim_char array
*/
slim_char* OIPF_OIPFString2Char(OIPFString in_oipfString);

/* @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /*SLIM_CONFIG_USE_HBBTV*/
#endif /* _OIPFPEER_STRING_H_ */

