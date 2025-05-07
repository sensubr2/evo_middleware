#ifndef __NDS_NP_TYPES_H__
#define __NDS_NP_TYPES_H__

#ifndef PLT_EXTERN_WCHAR
#include <windows.h>
#endif
/*!
	\file np_types.h
	\brief Data types
	
  Data types and definitions 

    
  \ref Porting "Porting Guide"<br>

*/

#include "np_errors.h"

/** @name Type definitions
 */
//@{
typedef char	NP_INT8; /*!< Char 1 byte*/
typedef unsigned char NP_UINT8; /*!< Unsigned Char 1 byte*/
typedef unsigned char NP_BYTE; /*!< Unsigned Char 1 byte*/
typedef int NP_INT32; /*!< Signed Integer 4 bytes */
typedef unsigned int NP_UINT32; /*!< Unsigned Integer 4 bytes*/
typedef short NP_INT16; /*!< Signed Integer 2 bytes*/
typedef unsigned short NP_UINT16; /*!< Unsigned Integer 2 bytes */

typedef __int64 NP_INT64; /*!< Signed Integer 8 bytes*/
typedef unsigned __int64 NP_UINT64; /*!< Unsigned Integer 8 bytes*/
													
//typedef NP_UINT32 NP_UINT64;	
#ifndef PLT_EXTERN_WCHAR
typedef wchar_t NP_WCHAR; /*!< Unsigned Integer 2 bytes*/
#else
typedef unsigned short NP_WCHAR;
#endif
typedef void* NP_HANDLE; /*!< Handle */
typedef void* NP_FHANDLE; /*!< File Handle (Platform specific) <br> for example can be <b>typedef FILE*</b> */
typedef void* NP_FIND_HANDLE; /*!< File FIND Handle (Platform specific) */
typedef void* NP_MHANDLE; /*!< Mutex Handle (Platform specific)*/
typedef unsigned char NP_BOOL; /*!< Boolean*/
//@}

/** @name Boolean Values
 */
//@{
#define NP_TRUE 1 /*!< NP_TRUE*/
#define NP_FALSE 0 /*!< NP_FALSE*/
#ifndef NULL
#define NULL 0
#endif
#define PNULL 0
//@} 

typedef unsigned long NP_TASK_MESSAGE; /*!< CA Message */
typedef unsigned long NP_CRITICAL_SECTION; /*!< CA Critical Section*/

/** @name CA Task Entry function
 */
//@{
typedef void NP_TASK_MAIN_FUNCTION (void *); /*!< CA Task Entry Point*/
//@}



#ifndef I64_2_I32
/** @name Conversion Macros 
 */
//@{
#define I64_2_I32(x) ((NP_INT32) (x)) /*!< Conversion Macro*/
#define I64_2_UI32(x) ((NP_UINT32)(x)) /*!< Conversion Macro*/
#define I64_2_I16(x) ((NP_INT16) (x)) /*!< Conversion Macro*/
#define I64_2_UI16(x) ((NP_UINT16)(x)) /*!< Conversion Macro*/
//@} 
#endif //I64_2_I32

#endif //__NDS_NP_TYPES_H__
