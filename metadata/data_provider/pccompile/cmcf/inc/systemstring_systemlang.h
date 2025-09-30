/*
 Copyright (c) NDS Limited 2005-2008

 P R O P R I E T A R Y  & C O N F I D E N T I A L
 
 The copyright of this code and related documentation together with
 any other associated intellectual property rights are vested in
 NDS Limited and may not be used except in accordance with the terms
 of the licence that you have entered into with NDS Limited.
 Use of this material without an express licence from NDS Limited
 shall be an infringement of copyright and any other intellectual
 property rights that may be incorporated with this material.
 */
 /** \addtogroup SYSTEMSTRING
 * \{
 */
 
 /** \defgroup SYSTEMSTRING_SYSTEMLANG
 
 */
 
 /** \addtogroup SYSTEMSTRING_SYSTEMLANG
 * \{
 */

 #ifndef SYSTEMSTRING_SYSTEMLANG_H_
#define SYSTEMSTRING_SYSTEMLANG_H_

#include <stdint.h>
#include <stdbool.h>
#include <systemlang.h>
#include <system_common.h>

/*------------------------------------------ Macros --------------------------------------------*/

#define SYSTEMSTRING_LANG_MIN_SERIALIZE_BUFFER_SIZE 2

/*------------------------------------------Functions Declarations----------------------------------*/

SYSTEM_STATUS SYSTEMSTRING_DeSerializeLangObject(const uint8_t *buffer,
                                     SYSTEMLANG_ISO639 *language,
                                     int *size);
/**
* \}
*/
#endif /*SYSTEMSTRING_SYSTEMLANG_H_*/
