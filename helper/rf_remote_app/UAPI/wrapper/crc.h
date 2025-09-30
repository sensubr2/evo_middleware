
/**
 * @file 
 *		  
 * @brief	CRC16 supporting defines.
 *
 */

#ifndef CRC_H
#define CRC_H
#ifdef __cplusplus
extern "C"{
#endif

#include "uapi_defs.h"
#define CRC_INIT 0xFFFF
#define GOOD_CRC 0xf0b8  /* Good final FCS value */



#define CRC(crcval,newchar, table) 	crcval = (crcval >> 8) ^ \
									table[(crcval ^ newchar) & 0x00ff]

#define FINALIZE_CRC(x)      (x) = (x)^ CRC_INIT
void crcappend(UINT8 *, UINT16);
UINT8 crcverify(const UINT8 *, UINT8);
extern UINT16 ComputeCRC16(UINT16 originalCRC, const UINT8* message, UINT16 length);
extern UINT16 FinalizeCRC(UINT16 crc);
extern UINT8 ValidateCRC(UINT16 crc, UINT16 originalCRC);
#ifdef __cplusplus
}
#endif

#endif /* CRC_H*/
