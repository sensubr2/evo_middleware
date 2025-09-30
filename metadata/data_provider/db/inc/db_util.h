/*****************************************************************************
*  Copyright (c) 2014       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO Systems without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Database (DB)
*  Task/Module Name     : DB
*  File Name            : db_util.h
*  Author               : Pravallika Choudhary T
*  Originated           : 27-Sep-2013
*
*  Description          : Utility Functions of database
*
******************************************************************************/

#ifndef _DB_UTIL_
#define _DB_UTIL_

/******************************************************************************
 *  Function Name : DB_UTIL_HexByteToInt
 *****************************************************************************/
 /*!
 *  \brief          This function converts hexadecimal character to Decimal.
 *
 *  \param[IN]      hex_char - Hexadecimal character
 *
 *  \return         Converted decimal byte.
 *
 *  \pre            None.
 *
 *  \post           None.
 *
 *****************************************************************************/
UBYTE DB_UTIL_HexByteToDecimal(UBYTE hex_char);

/******************************************************************************
 *  Function Name : DB_UTIL_Atoi
 *****************************************************************************/
 /*!
 *  \brief          Gets the numeric value from string.
 *
 *  \param[IN]      string - input string
 *
 *  \return         Converted numeric value.
 *
 *  \pre            None.
 *
 *  \post           None.
 *
 *****************************************************************************/
LONG DB_UTIL_Atoi(UBYTE *string);

/******************************************************************************
 *  Function Name : DB_UTIL_Atoll
 *****************************************************************************/
 /*!
 *  \brief          Gets the numeric value for long long value from string.
 *
 *  \param[IN]      string - input string
 *
 *  \return         Converted numeric value.
 *
 *  \pre            None.
 *
 *  \post           None.
 *
 *****************************************************************************/
long long int DB_UTIL_Atoll(UBYTE *string);

/******************************************************************************
* Function Name : DB_UTIL_HandleSpecialCharacters
*****************************************************************************/
/*!
* \brief            Handles special character parsing of the input string.
*
* \param[IN] string - input string.
*
*\param[OUT]        format_string - formatted string.
*
* \return void
*
* \pre None.
*
* \post None.
*
*NOTE : Always pass length_to_copy with 2 character less of maximum length of
buffer to handle worst case of having special charater at the end and one for
NULL termination
*****************************************************************************/
void DB_UTIL_HandleSpecialCharacters(UBYTE* string, UBYTE* format_string, USHORT *length_to_copy);

/******************************************************************************
* Function Name : DB_UTIL_HandleSpecialCharacters
*****************************************************************************/
/*!
* \brief            Handles conversion of string to unique hash key
*
* \param[IN] string - input string.
*
*\param[OUT]       
*
* \return ULONG
*
* \pre None.
*
* \post None.
*****************************************************************************/
ULONG DB_UTIL_GetHash(const char* string); 
#endif /* _DB_UTIL_ */

