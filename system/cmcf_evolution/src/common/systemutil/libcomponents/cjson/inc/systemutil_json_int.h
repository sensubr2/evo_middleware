/*
  Copyright (c) 2009 Dave Gamble

  Permission is hereby granted, free of charge, to any person obtaining a copy
  of this software and associated documentation files (the "Software"), to deal
  in the Software without restriction, including without limitation the rights
  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
  copies of the Software, and to permit persons to whom the Software is
  furnished to do so, subject to the following conditions:

  The above copyright notice and this permission notice shall be included in
  all copies or substantial portions of the Software.

  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
  THE SOFTWARE.
*/

/**
 * @verbatim
 *
 * Copyright (c) NDS Limited 2005-2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 * @brief Systemutil API for handling JSON files
 */

#ifndef _SYSTEMUTIL_JSON_INT_H_
#define _SYSTEMUTIL_JSON_INT_H_



#ifdef __cplusplus
extern "C" {
#endif



/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/



/******************************************************************************/
/***************************** D E F I N I T I O N S **************************/
/******************************************************************************/

typedef struct SYSTEMUTIL_JSON_ItemTag   cJSON;

struct SYSTEMUTIL_JSON_ItemTag
{
    cJSON	*next, *prev;	/* next/prev allow you to walk array/object chains. Alternatively, use GetArraySize/GetArrayItem/GetObjectItem */
    cJSON	*child;			/* An array or object item will have a child pointer pointing to a chain of the items in the array/object. */
    int		 type;          /* The type of the item, as above. */
    char 	*valuestring;	/* The item's string, if type==cJSON_String */
    int 	 valueint;      /* The item's number, if type==cJSON_Number */
    double	 valuedouble;   /* The item's number, if type==cJSON_Number */
    char 	*string;        /* The item's name string, if this item is the child of, or is in the list of subitems of an object. */

    SYSTEMUTIL_CTX_Context ctx;	/* SYSTEMUTIL context of the item */
};


#ifdef __cplusplus
}
#endif

#endif /* _SYSTEMUTIL_JSON_INT_H_ */
