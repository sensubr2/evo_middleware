/*****************************************************************************
*  Copyright (c) 2002 : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core
*  Task/Module Name    :    SYSTEM: String utility functions
*  File Name           :    strlib.h
*  Author              :    Vijay R.
*  Creation Date       :    22/07/2008
*
*  Description         :    All the string function prototypes exposed
*                           by system to core are declared in this file.
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.0  $$Author:   Arjun Kumar B. $$Date:   July 22 2008 12:12:12  $
*
******************************************************************************/

#ifndef _STRLIB_H_
#define _STRLIB_H_

/*******************************************************************************
 *
 *  Function Name : strlwc
 *  Description   : Converts a string to lower-case.
 *
 *  Parameters    : Input : const char *src_str,Input String.
 *                  Output: char *dest_str, Pointer to user allocated buffer
 *                          to hold lower case version of source.
 *
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void strlwc (const char *src_str, char *dest_str);

/*******************************************************************************
 *
 *  Function Name : strupc
 *  Description   : Converts a string to upper-case.
 *
 *  Parameters    : Input : const char *src_str,Input String.
 *                  Output: char *dest_str, Pointer to user allocated buffer
 *                          to hold upper case version of source.
 *
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void strupc (const char *src_str, char *dest_str);

/*******************************************************************************
 *
 *  Function Name : strskp
 *  Description   : Returns a pointer to the first non-blank character in the
 *                  given string.
 *
 *  Parameters    : Input : const char *src_str,Input String.
 *
 *  Changes       : none
 *  Returns       : Pointer to the first non-blank character in the
 *                  given string
 *
 ******************************************************************************/
char* strskp (const char *src_str);

/*******************************************************************************
 *
 *  Function Name : strcrop
 *  Description   : Remove blanks at the end of a string.
 *
 *  Parameters    : Input : const char *src_str,Input String.
 *                  Output: char *dest_str, Pointer to user allocated buffer to hold modified source.
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void strcrop (const char *src_str, char *dest_str);

/*******************************************************************************
 *
 *  Function Name : strstrip
 *  Description   : Remove blanks at the beginning and the end of a string.
 *
 *  Parameters    : Input : const char *src_str,Input String.
 *                  Output: char *dest_str, Pointer to user allocated buffer to hold modified source.
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void strstrip (const char *src_str, char *dest_str) ;

/*******************************************************************************
 *
 *  Function Name : strstrci
 *  Description   : Case in-sensitive version of strstr,
 *                  returns the pointer to the first occurence of the search_str in src_str.
 *
 *  Parameters    : Input : const char *src_str,Input String.
 *                  Input : const char *search_str, string to be searched in src_str.
 *  Changes       : none
 *  Returns       : Pointer to the first instance of search_str in src_str.
 *
 ******************************************************************************/
char* strstrci (const char *src_str, const char *search_str);

/*******************************************************************************
 *
 *  Function Name : strgetline
 *  Description   : Extracts the part of the string fron src_str till the delimiter_str
 *                  and writes it to the buffer provided.
 *
 *  Parameters    : Input : const char *src_str,Input String.
 *                  Output: char *buff_str, string to be copied into.
 *                  Input : char *termination_str, denotes termination sequence.
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void strgetline(char *src_str, char *buff_str, char *termination_str);

/******************************************************************************
 *
 *  Function Name : stritoa
 *  Description   : The itoa() function converts an integer value into an
 *                  ASCII string of digits.
 *
 *  Input Params  : number  : The integer to be converted to ascii
 *                  base    : The base argument specifies the number base for
 *                            the conversion.
 *
 *  Output Params : *buffer : Holds the output ascii string 
 *
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
void stritoa(unsigned int number, unsigned char *buf, unsigned char base);
#endif /* _STRLIB_H_ */

