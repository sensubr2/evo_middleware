/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: BSD Sockets Interface (tfInetToAscii)
 *
 * Filename: trnetasc.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:48  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 


/*
 * Include
 */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"

/*
 * Convert an IP address to a dotted string 
 * The input must be in network byte order
 */

#ifdef ENABLE_LP64_SUPPORT
void ConvertInetToAscii(unsigned long ip_addr, unsigned char *ip_addr_string);
#endif /* ENABLE_LP64_SUPPORT */

/******************************************************************************
 *
 *  Function Name : ConvertInetToAscii
 *  Description   : 
 *
 *  Input Params  : 
 *  Output Params :
 *  Changes       :
 *  Returns       : 
 *
 ******************************************************************************/
void ConvertInetToAscii(unsigned long ip_addr, unsigned char *ip_addr_string)
{
	tfInetToAscii(ip_addr, ip_addr_string);    
}


void tfInetToAscii(ttUser32Bit      ipAddress,
                   char    TM_FAR * outputIpAddressString)
{
   char          TM_FAR *outDataPtr;
   unsigned int          value;
   unsigned int          charValue;
   int                   index;
   tt8Bit                leadingZeroDigit;
#ifndef TM_TMS320_C3_C5
   unsigned char TM_FAR *inputAddrPtr;
      
   inputAddrPtr=(unsigned char TM_FAR *)&ipAddress;
#endif /* TM_TMS320_C3_C5 */   
   outDataPtr=outputIpAddressString;
   for (index=0; index < (int)(tm_byte_count(sizeof(ttIpAddress))); index++)
   {  
/* Assume leading digit is zero */
       leadingZeroDigit = TM_8BIT_YES;
#ifdef TM_TMS320_C3_C5
       value = (unsigned int)((ipAddress >> (24 - (index << 3))) & 0x0ff);
#else /* !TM_TMS320_C3_C5 */
       value = (unsigned int)*inputAddrPtr;
       inputAddrPtr++;
#endif /* TM_TMS320_C3_C5 */
       charValue = value/100;
       if (charValue != 0)
/* Do not output leading zero digit */
       {
           *outDataPtr++ = (char)((unsigned char) (charValue) + '0');
           value -= charValue * 100;
           leadingZeroDigit = TM_8BIT_ZERO; /* leading digit is not zero */
       }
       charValue = value/10;
       if ( (charValue != 0) || (leadingZeroDigit == TM_8BIT_ZERO) )
/*
 * Output middle digit if it is non zero, or if first leading digit was not
 * a zero digit.
 */
       {
           *outDataPtr++ = (char)((unsigned char) (charValue) + '0');
           if (charValue != 0)
           {
               value -= ((unsigned int) charValue)*10;
           }
       }
       charValue = value;
/* Always output last digit */
       *outDataPtr++ = (char)((unsigned char)charValue + '0');
       *outDataPtr++ = '.';
   }   
   *(outDataPtr-1) = '\0'; 


   return; 
}

