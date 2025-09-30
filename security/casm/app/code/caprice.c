/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  CA Generic Interface
*  File Name           :  CaPrice.c
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Price functionality for NDS Jupiter N3T009 based CA Module
*			           :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*	08.01.96 - v1.0		Initial version.
*
*  $Revision:   1.10  $$Author:   vimaladhithank  $$Date:   Jun 20 2006 13:01:04  $
*
******************************************************************************/
/*lint -e10*/

/* General include */
#include <stdio.h>
#include <string.h>
#include "type.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "_n3t008.h"
#include "n3t009.h"

/* Intramodule includes */
#include "ca_core.h"
#include "caprvtab.h"
#include "can3app.h"
#include "catable.h"
#include "causer.h"
#include "caprice.h"

/*lint +e10*/

void CasmANSIToUnicode(UBYTE * str, int max_size);
extern NDS_STATUS APIStrLen(const UBYTE *string, USHORT *length);
extern NDS_STATUS APIStrCat(UBYTE *dest, const UBYTE *src);
extern STATUS APIStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count);

/******************************************************************************
 *
 *  Function Name : CurrencyUnitsToPriceString
 *  Description   : Constructs a Price string from currency units
 *
 *
 *  Parameters    :	spending_limit
 *                  buffer
 *                  buffer_length
 *  Changes       :
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS CurrencyUnitsToPriceString(USHORT currency_units, CA_DATA *price_string)
{
  GCA_STATUS status;
  PRICE price = {0};

  /*Given token value, retrieve price and price format from currency table*/
  if((status = CaTableGetPrice(currency_units, &price)) ==GCA_OK)
  {
    /*Convert this price and price format into a string*/
    status = GetPriceStr(price.value, price_string, (CA_PRICE_DISPLAY*)&price.format);
  }

  return (status);
}

/******************************************************************************
 *
 *  Function Name : CA_GetFormattedPriceString
 *  Description   : Takes the actual price(not tokens) and returns formatted
 *                  string of the given price
 *
 *  Parameters    : ULONG price
 *                  UBYTE* price_string
 *
 *  Changes       :UBYTE* price_string
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
void CA_GetFormattedPriceString( ULONG price, UBYTE* price_string, USHORT *price_length )
{
   GCA_STATUS status = GCA_ACTION_FAILED;
   /* CQ:863468 */
   CA_PRICE_DISPLAY ca_price_format = {{0}};
   UBYTE ca_price_buffer[MAX_SPEND_LIMIT_STR];
   CA_DATA ca_price_string;
   *price_length = 0;
   ca_price_string.buffer = ca_price_buffer;
   ca_price_string.buffer_length = MAX_SPEND_LIMIT_STR;
   if (CaUserGetPriceDisplayFormat(&ca_price_format) == GCA_OK && price>=0 )
   {
      status = GetPriceStr(price, &ca_price_string, &ca_price_format);
      if (status == GCA_OK)
      {
         *price_length = ca_price_string.data_length - 3; /* -1=pre, -1=middle, -1=post */
         memcpy((UBYTE*)price_string, (UBYTE*)ca_price_string.buffer, *price_length );
      }
   }
}


/******************************************************************************
 *
 *  Function Name : CapriceToCurrencyUnits
 *  Description   : Calculates currency units from a CA_PRICE structure.
 *
 *
 *  Parameters    :	ca_price is a pointer to CA_PRICE structure
 *                  units is the currency tokens returned
 *  Changes       :
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS CapriceToCurrencyUnits(CA_PRICE *ca_price, USHORT *units)
{
  GCA_STATUS status;
  PRICE price;

  price.value = (int)ca_price->mantissa;
  price.format.decimal_places = ca_price->exponent;

  status = CaTableGetTokens(&price, units);

  return (status);
}

/******************************************************************************
 *
 *  Function Name : CasmANSIToUnicode
 *  Description   : Converts ANSI code to Unistring
 *
 *
 *  Parameters    :	 string to be converted from ANSI to Unicode
 *
 *  Changes       :
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/

void CasmANSIToUnicode(UBYTE * str, int max_size)
{
    UBYTE Buf[UNICODE_STR_LENGTH];
    unsigned int i;

    if (max_size > UNICODE_STR_LENGTH)
    {
        max_size = UNICODE_STR_LENGTH;
    }
    memcpy (Buf, str, max_size);
    for (i=0; i<=strlen((char *)Buf) && i*2<(unsigned int)(max_size-2); ++i)
    {
        if (Buf[i] == DVB_NEW_LINE_SB)
        {
            str[(2*i)] = (UBYTE)((DVB_NEW_LINE_DB & 0xFF00) >> 8);
            str[(2*i)+1] = (UBYTE)((DVB_NEW_LINE_DB & 0x00FF));
        } else if (Buf[i] == DVB_EMPHASIS_ON_SB) {
            str[(2*i)] = (UBYTE)((DVB_EMPHASIS_ON_DB & 0xFF00) >> 8);
            str[(2*i)+1] = (UBYTE)((DVB_EMPHASIS_ON_DB & 0x00FF));
        } else if (Buf[i] == DVB_EMPHASIS_OFF_SB) {
            str[(2*i)] = (UBYTE)((DVB_EMPHASIS_OFF_DB & 0xFF00) >> 8);
            str[(2*i)+1] = (UBYTE)((DVB_EMPHASIS_OFF_DB & 0x00FF));
        } else {
            str[(2*i)] = 0x00;
            str[(2*i)+1] = Buf[i];
        }
    }
    str[2*i] = 0x00;
    str[(2*i)+1] = 0x00;
}

/******************************************************************************
 *
 *  Function Name : GetPriceStr
 *  Description   : Works out the price string using the currency format
 *                  passed in
 *
 *  Parameters    :	price
 *                  price_str
 *                  currency_format
 *
 *  Changes       :
 *  Returns       : GCA_STATUS
 *
 *****************************************************************************/
GCA_STATUS GetPriceStr(ULONG price, CA_DATA *price_str, CA_PRICE_DISPLAY *currency_format)
{
    UBYTE             buffer[MAX_SPEND_LIMIT_STR];/* MAXIMUM string length for price including decimal places NULL and thosands separator */
    USHORT          digit = sizeof(buffer);
    SHORT            counter;
    ULONG            value = price;
    UBYTE             *finished_string=NULL;
    SHORT            trailing_zeros = 0;
    GCA_STATUS  status = NOT_OK;
    USHORT          TotalLen=0;
    USHORT          PreLen=0,PostLen=0,StrLen=0;
    UBYTE             tempBuf[MAX_SPEND_LIMIT_STR]={0};
    UBYTE             *ptr = tempBuf;


    if (price_str != NULL) /* Fill in the price string without the symbol */
    {
    /*set default parameters */
        price_str->buffer[0] = 0;

        counter = - currency_format->decimal_places;

        if (counter > 0) /* then there are trailing zeros */
        {
            trailing_zeros = counter;
            counter = 0;
        }

        buffer[--digit] = '\x0'; /* Terminate the buffer string */

        /* Starting from the right hand side of the string fill in the padding zeros,
           thousand characters, decimal characters and value into the buffer.
         */
        do
        {
            if (trailing_zeros > 0)
            {
                counter ++;
                trailing_zeros --;
                buffer[--digit] = '0';
            }

            if (counter == 3)
            {
                if (currency_format->thousands_char != '\x00')
                {
                    buffer[--digit] = currency_format->thousands_char;
                    counter = 0; /* ready for the next thousand, miss out decimal char as that is in the else if */
                }
            }
            else if ((counter == 0) &&
                (currency_format->decimal_char != '\x00') &&
                (currency_format->decimal_places != 0))
            {
                buffer[--digit] = currency_format->decimal_char;
            }

            if (trailing_zeros == 0) /* if true we have finished putting zeros in so start on the real number */
            {
                counter ++;
                buffer[--digit] = '0' + (UBYTE) (value % 10);
                value /= 10;
            }
        } while ((value > 0) || (counter <= 0));

        finished_string = buffer + digit;

        /* Check if any of the symbol infers as Unicode */
        if( (DVB_UNICODE_PREFIX == currency_format->pre_symbol[0]) ||
            (DVB_UNICODE_PREFIX == currency_format->post_symbol[0]))
        {
            /* Post fix is next to the string, so place the Unicod prefix to the string before you convert */
            (*ptr) = DVB_UNICODE_PREFIX;
            /*  Get past the DVB prefix  */
            ptr++;

            /* Copy the buffer content to temp buffer so that you can convert it to UNICODE */
            APIStrnCpy(ptr, finished_string, (MAX_SPEND_LIMIT_STR-1));

            /* Convert normal string to UNICODE string */
            CasmANSIToUnicode(ptr, (MAX_SPEND_LIMIT_STR-1));

            /* Now place the final pointer to the covnerted string */
            finished_string = tempBuf;

            /* Now calculate the overall string length */
            (void)APIStrLen(finished_string,&StrLen);
            (void)APIStrLen(currency_format->pre_symbol,&PreLen);
            (void)APIStrLen(currency_format->post_symbol,&PostLen);
            TotalLen = StrLen+PreLen+PostLen;
        }
        else if( ((currency_format->pre_symbol[0] >= 0x01) && (currency_format->pre_symbol[0] <= 0x0F) ) ||
            ((currency_format->post_symbol[0] >= 0x01) && (currency_format->post_symbol[0] <= 0x0F)))
        {
            price_str->buffer[0] = (currency_format->post_symbol[0] | currency_format->pre_symbol[0] );
            price_str->buffer[1] = '\0';
            (void)APIStrLen(finished_string,&StrLen);
            (void)APIStrLen(currency_format->pre_symbol,&PreLen);
            (void)APIStrLen(currency_format->post_symbol,&PostLen);
            TotalLen = StrLen+PreLen+PostLen;
        }
        else
        {
            (void)APIStrLen(finished_string,&StrLen);
            (void)APIStrLen(currency_format->pre_symbol,&PreLen);
            (void)APIStrLen(currency_format->post_symbol,&PostLen);
            TotalLen = StrLen+PreLen+PostLen;
        }
        if (TotalLen < price_str->buffer_length)
        {
            (void)APIStrCat(price_str->buffer, currency_format->pre_symbol);
            (void)APIStrCat(price_str->buffer, finished_string);
            (void)APIStrCat(price_str->buffer, currency_format->post_symbol);

            price_str->data_length = TotalLen;
            status = GCA_OK;
        }
        else
        {
            /*
             * following error return changed from GCA_UNSPECIFIED in order to
             * discriminate this error type in CurrencyUnitsToPriceString().
             */
            status = GCA_INVALID_PARAMETERS; /* supplied buffer too short */
            price_str->data_length = 0;
        }
    }

    return (status);
}

