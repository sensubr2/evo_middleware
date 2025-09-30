/*****************************************************************************
*  Copyright (c) 2013       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : DP UTIL
*  File Name           : dpa_json_util.h
*  Author              : Lokesh B
*  Originated          : 5-May-2015
*
*  Description         : Internal Utility functions.
*
******************************************************************************/

#ifndef DPA_JSON_UTIL_H_
#define DPA_JSON_UTIL_H_

#ifdef __cplusplus
extern  "C"
{
#endif

#define STRCMP(x,y)         (strcmp((const char*)x, (const char*)y) == 0)
#define STRNCMP(x,y,n)      (strncmp((const char*)x, (const char*)y,n) == 0)

#define IS_HEX(in) ((in >= 'a' && in <= 'f') || \
                      (in >= 'A' && in <= 'F') || \
                      (in >= '0' && in <= '9'))

#define IS_INT(in) ((in >= '0' && in <= '9'))


#define GET_LONG_INT_PARAMVALUE(src_param, out_param) (sscanf((const char*)src_param,"%lu",out_param) > 0)
#define GET_SHORT_INT_PARAMVALUE(src_param, out_param) (sscanf((const char*)src_param,"%hu",out_param) > 0)
#define GET_SIGNED_SHORT_INT_PARAMVALUE(src_param,out_param) (sscanf((const char *)src_param,"%hd",out_param) > 0)

#define COMMA_DELIMITER                     ','

void DPA_JSON_UTIL_ParseRestfulQueryString(const UBYTE *query, USHORT query_len, USHORT *offset,
                                           const UBYTE **name, USHORT *name_len,
                                           const UBYTE **value, USHORT *value_len);

USHORT DPA_JSON_UTIL_GetWordFromPath(const UBYTE *src_str, UBYTE *keyword, UBYTE delimiter);

STATUS DPA_JSON_UTIL_ConvertEncTypeDVBToUTF8(UBYTE* dest_string, UBYTE* src_string, USHORT src_length, USHORT *dest_buffer_len);

/***************************************************************************************************************************
 *  @brief          This function will validate integer characters '0'-'9', get the value from string and validate the range
 *
 *  @param[IN]      const UBYTE *param_value, USHORT param_value_length, USHORT *return_param
 *
 *  @return         SYSTEM_STATUS,  DPA_STATUS_OK - Upon success, DPA_STATUS_NOT_OK - Otherwise.
 *
 ****************************************************************************************************************************/

SYSTEM_STATUS DPA_JSON_UTIL_ValidateAndGetRangeIntegerParam(const UBYTE *param_value, USHORT param_value_length, USHORT *return_param);


#ifdef __cplusplus
}
#endif

#endif /* !DPA_JSON_UTIL_H_ */

