/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Common Utils                                        *
*  Task/Module Name    :  Utilities file for Any components                   *
*  File Name           :  common_utils.h                                      *
*  Author              :  Anusha K                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Common utility component                            *
*                      :                                                      *
*                                                                             *
******************************************************************************/

#ifndef COMMON_UTILS_H
#define COMMON_UTILS_H

/* Defines the maximum length of the http user agent string */
#define MAX_HTTP_USER_AGENT_LENGTH         (64)
#define HTTP_USER_AGENT_DEFAULT_VALUE  ("NDS/http_user_agent")

/*******************************************************************************
 *  Function Name : ConvertHexToDecArray
 *  Description   : Input is hex decimal string and output is decimal string.
 *
 *  Parameters    : [in]hex_string => This holds hex decimal string
                    [in]hex_string_len=> This holds lenght of input buffer
 *                  [in-out]dec_array => Buffer in which converted decimal number is put
                                         in as string
                    [out]dec_array_len => Output buffer length which has to be atleast 3 more than input length
 *  Returns       : STATUS  => OK      if Integer added successfully to buffer
                               ERROR   if there's a failure
                            Eg  IN:CA913F73 OUT:3398516595
 ******************************************************************************/
STATUS ConvertHexToDecArray(UBYTE *hex_string,USHORT hex_string_len,UBYTE *dec_array,USHORT dec_array_len);

/*******************************************************************************
 *  Function Name : CommonUtilGetHttpUserAgentHeader
 *  Description   : Creates an http user agent string of the format.
 *                  "STB/HW_9E_DB_40/SW_21.4.7"
 *                  In case of failure in parsing version string, HTTP_USER_AGENT_DEFAULT_VALUE
 *                  value is given as output.
 *                  This API attempts to create user agent string atmost MAX_USER_AGENT_CREATION_ATTEMPT times
 *                  and then fallback to default value to avoid continous parsing of software version string.
 *
 *  Parameters    : [out]user_agent => http user agent buffer, which has to be atleast MAX_HTTP_USER_AGENT_LENGTH
                    [in]length=> length of the user_agent buffer
 *  Returns       : STATUS  => OK      if user agent string created properly
                               ERROR   if there's a failure.
 ******************************************************************************/
STATUS CommonUtilGetHttpUserAgentHeader(UBYTE *user_agent, USHORT length);

#endif

