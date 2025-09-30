
#ifndef _WKSTRUTIL_H_
#define _WKSTRUTIL_H_

/* includes to go here */


STATUS WKSTRUTIL_APIStrLen(const UBYTE *string, USHORT *length);
STATUS WKSTRUTIL_APIStrCpy(UBYTE *dest, const UBYTE *src);
STATUS WKSTRUTIL_APIStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count);
STATUS WKSTRUTIL_APIStrCat(UBYTE *dest, const UBYTE *src);
STATUS WKSTRUTIL_APIStrCmp(const UBYTE *string1, const UBYTE *string2, BOOLEAN *same);
STATUS WKSTRUTIL_APISprintf(UBYTE charset, UBYTE *dest, const UBYTE *format, ...);

#endif /* _WKSTRUTIL_H_ */

