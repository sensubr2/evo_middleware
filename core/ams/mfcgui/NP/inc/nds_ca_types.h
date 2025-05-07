#ifndef ___CA_TYPES_CONVS_H__
#define ___CA_TYPES_CONVS_H__

#include "np_types.h"
#include "nds_ca_return_codes.h"

/*! \file nds_ca_types.h
	
    \brief CA primitive Data Types.
    	  	 
*/
typedef NP_INT8 CA_INT8; /*!< Char 1 byte*/
typedef NP_UINT8 CA_UINT8; /*!< Unsigned Char 1 byte*/
typedef NP_BYTE CA_BYTE; /*!< Unsigned Char 1 byte*/
typedef NP_INT32 CA_INT32; /*!< Signed Integer 4 bytes */
typedef NP_UINT32 CA_UINT32; /*!< Unsigned Integer 4 bytes*/
typedef NP_INT16 CA_INT16;  /*!< Signed Integer 2 bytes*/
typedef NP_UINT16 CA_UINT16; /*!< Unsigned Integer 2 bytes */

typedef NP_INT64 CA_INT64; /*!< Signed Integer 8 bytes*/
typedef NP_UINT64 CA_UINT64; /*!< Unsigned Integer 8 bytes*/
													
//typedef NP_UINT32 NP_UINT64;																
typedef NP_WCHAR CA_WCHAR; /*!< Unsigned Integer 2 bytes*/
typedef NP_HANDLE CA_HANDLE; /*!< Handle */
typedef NP_FHANDLE CA_FHANDLE; /*!< File Handle (Platform specific) <br> for example can be <b>typedef FILE*</b> */
typedef NP_MHANDLE CA_MHANDLE; /*!< Mutex Handle (Platform specific)*/
typedef NP_BOOL CA_BOOL; /*!< Boolean*/

#define CA_TRUE NP_TRUE /*!< CA_TRUE*/
#define CA_FALSE NP_FALSE  /*!< CA_FALSE*/

typedef CA_RESULT CA_STATUS;

#endif //___CA_TYPES_CONVS_H__
