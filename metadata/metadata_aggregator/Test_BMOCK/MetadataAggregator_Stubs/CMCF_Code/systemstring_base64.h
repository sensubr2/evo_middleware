/*****************************************************************************
* Copyright (c) 2010  : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        : SystemString
*  Task/Module Name    : CMCF
*  File Name           : systemstring_base64.h
*  Author              : Sairam G
*  Originated          : 15/10/2012
*
*  Description         : System string convert base 64 prototype functions
*
******************************************************************************/

#ifndef SYSTEMSTRING_BASE64_H_
#define SYSTEMSTRING_BASE64_H_

#ifdef SYSTEMSTRING_BASE64_SUPPORT

/*-----------------------------------Private Functions Declarations---------------------*/

/*-----------------------------------Conversion Functions-------------------------------*/

/*@brief Get byte count required to store Base64 bytes of ASCII encoded characters.*/
bool SYSTEMSTRING_GetBytesCountASCIIToBase64(uint32_t *bytelength);

/*@brief Get byte count required to store ASCII bytes of Base64 encoded characters.*/
bool SYSTEMSTRING_GetBytesCountBase64ToASCII(const uint8_t *src, uint32_t *bytelength);

/*@brief Convert from ASCII to Base64 encoded bytes */
void SYSTEMSTRING_ConvertASCIIToBase64(const uint8_t *src, uint8_t *des, uint16_t actualLen, uint32_t *bytelength);

/*@brief Generic function to convert from Base64 to Binary or ASCII encoded bytes */
void SYSTEMSTRING_ConvertGenericBase64ToBinary(const uint8_t *src, uint8_t *des, uint16_t actualLen, uint32_t *bytelength);

/*@brief Generic function to convert from Base64 to Binary or ASCII encoded bytes */
void SYSTEMSTRING_ConvertBase64ToASCII(const uint8_t *src, uint8_t *des, uint16_t actualLen, uint32_t *bytelength);

/*@brief Generic function to convert from Base64 to Binary or ASCII encoded bytes */
void SYSTEMSTRING_ConvertBase64ToBinary(const uint8_t *src, uint8_t *des, uint16_t actualLen, uint32_t *bytelength);

/*@brief convert byte to Base64 */
uint8_t EncodeToBase64(const uint8_t src);

/*@brief convert byte to ASCII */
uint8_t DecodeToASCII(const uint8_t src);

/*@brief check for valid Base64 characters */
bool IsBase64(const uint8_t src);

#endif /* SYSTEMSTRING_BASE64_SUPPORT */

#endif /* SYSTEMSTRING_BASE64_H_*/
