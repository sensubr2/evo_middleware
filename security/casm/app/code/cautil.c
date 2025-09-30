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
*  File Name           :  CaUtil.c
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Utilities for NDS Jupiter N3T009 based CA Module
*                       :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*    08.01.96 - v1.0        Initial version.
*
*  $Revision:   1.4  $$Author:   MOOREI  $$Date:   Mar 12 2003 16:39:48  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apicagen.h"
#include "apicaprv.h"

/* Intermodule includes */
#include "n3t009.h"
#include "sgw_api.h"
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */

/*Added for the latest verifer version 1.7*/
#include "syntypes.h"
#include "_n3t008.h"
#include "nmt175.h"

/* Intramodule includes */
#include "caerr.h"
#include "cautil.h"
#include "caprice.h"
#include "causer.h"
#include "ca_core.h"
#include "casm_ev.h"
#include "cappv.h"
#include "cautil.h"

#ifdef VG_SESSION_SUPPORT
#include "vg_cadrm_types.h"
#endif

/* The following #define is a duplicate of that in the core file - rtc.h */
#define MJD_01JAN1970   40587   /* Modified Julian Date representation */


static OS_EVENT *g_ca_options_sem;

#ifdef VG_SESSION_SUPPORT
GCA_STATUS ConvertVGVStatusToGCAStatus (VG_STATUS vgStatus);
#endif

/******************************************************************************
 *
 *  Function Name : CaInitUtil
 *  Description   :
 *
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void CaInitUtil(void)
{
  /*Create a semaphore of depth 1*/
  if((g_ca_options_sem = OSSemCreate(0)) == NULL)
  {
    CaAssert(CA_UTIL_CREATE_SEM_ERROR);
  }
}

/******************************************************************************
 *
 *  Function Name : PendOnSemaphore
 *  Description   :
 *
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS PendOnSemaphore(USHORT timeout)
{
  GCA_STATUS status;
  UBYTE sem_error;

  /*Only the APP thread should be pending on semaphores!*/
  OSSemPend(g_ca_options_sem, timeout, &sem_error);

  if(sem_error == 0)
  {
    status = GCA_OK;
  }
  else
  {
    status = GCA_UNSPECIFIED;
  }

  return (status);
}

/******************************************************************************
 *
 *  Function Name : PostSemaphore
 *  Description   :
 *
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS PostSemaphore(void)
{
  GCA_STATUS status = GCA_OK;

  OSSemPost(g_ca_options_sem);

  return (status);
}

/******************************************************************************
 *
 *  Function Name : GetULongFromBigEndienDesc
 *  Description   :    Retrieves a Long from an array of bytes
 *
 *  Parameters    :    UBYTE *inbytes Pointer to the start of the array of bytes
 *  Changes       :
 *  Returns       : USHORT The Long required
 *
 ******************************************************************************/
ULONG GetULongFromBigEndienDesc(UBYTE *inbytes)
{
    ULONG outval;

    outval = (ULONG)((inbytes[0] * LONG_OFFSET)
                + (inbytes[1] * SHORT_OFFSET)
                + (inbytes[2] * BYTE_OFFSET)
                + (inbytes[3]));

    return (outval);
}


/******************************************************************************
 *
 *  Function Name : GetUShortFromBigEndienDesc
 *  Description   :    Retrieves Short from an array of bytes
 *
 *  Parameters    :    UBYTE *inbytes Pointer to the start of the array of bytes
 *  Changes       :
 *  Returns       : USHORT The Short required
 *
 ******************************************************************************/
USHORT GetUShortFromBigEndienDesc(UBYTE *inbytes)
{
    USHORT outval;

    outval = (USHORT)((inbytes[0] * BYTE_OFFSET) + inbytes[1]);

    return (outval);
}

/*******************************************************************************
 *
 *  Function Name : GetValueFromBigEndienDesc
 *  Description   : calculates integer value from big endian integer buffer
 *
 *  Parameters    :    buffer is a pointer to start of integer buffer.
 *                  length is size of buffer
 *  Changes       :
 *  Returns       : integer result
 *
 ******************************************************************************/
ULONG GetValueFromBigEndienDesc(const UBYTE *buffer, int length)
{
  int i;
  ULONG result = 0;

  for (i = 0; i < length; i++)
  {
  #ifdef ENABLE_LP64_SUPPORT
    result +=(uint32_t)(buffer[i] << ((length - i - 1)<< 3)); //to resolve sign extension and overflow_before_wider in coverity
  #else
    result += buffer[i] << ((length - i - 1)<< 3);
  #endif /* ENABLE_LP64_SUPPORT */
  }

  return (result);
}


/*******************************************************************************
 *
 *  Function Name : PutValueIntoBigEndien
 *  Description   : copies big endian representaion of integer value into supplied
 *                  buffer truncating most significant bytes as determined by
 *                  supplied buffer length
 *  Parameters    :    buffer is a pointer to the start of the buffer to be used to
 *                  copy big endian repn. integer.
 *                  length is size of buffer.
 *                  value is the integer value to be converted from native
 *                  processor form to a big endian form.
 *  Changes       : contents of buffer.
 *  Returns       : non-zero return indicates that truncation has occurred of
 *                  most significant bytes in order for result to fit
 *                  supplied buffer
 *
 ******************************************************************************/
ULONG PutValueIntoBigEndien(UBYTE *buffer, int length, ULONG value)
{
  int i;

  for (i = --length; i >= 0; i--, value >>= 8)
  {
    buffer[i] = (UBYTE)(value & 0xFF);
  }

  return (value);
}

/*******************************************************************************
 *
 *  Function Name : CA_CompareTwoBuffers
 *  Description   :  Compares two buffers.
 *
 *  Parameters    : [IN]: p_source - points to source buffer   
 *                       [IN]: source_len - source buffer length
 *                       [IN]: p_target - points to target buffer   
 *                       [IN]: target_len - target buffer length
 *
 *  Changes       : none
 *
 *  Returns       : returns value = 0 - if the p_source and p_target are same. 
 *                     returns value < 0 - if the p_source is less than p_target. 
 *                     returns value > 0 - if the p_source is greater than p_target. 
 *
 ******************************************************************************/
LONG CA_CompareTwoBuffers(UBYTE *p_source, ULONG source_len, 
                                UBYTE *p_target, ULONG target_len)
{
    LONG ret_val = 0;

    ret_val = source_len - target_len;
    
    if(0 == ret_val)
    {
        ret_val = memcmp((const void*)p_source, (const void*)p_target, source_len);
    }

    return ret_val;
}

/*********************************************************************************************
 *
 *  Function Name : ConvertHexToAscii
 *  Description   : Converts a given HEX string to its Ascii equivalent
 *
 *  Parameters    :  IN/OUT: str - string_buffer
 *                        IN       : hex - hex_bytes 
 *                        IN       : len - hex_bytes length
 *
 *  Changes       : *nonce_ver
 *  Returns       : void
 *
 *********************************************************************************************/
void CA_ConvertHexToAscii(UBYTE *str, UBYTE *hex, USHORT len)
{
    USHORT i = 0;

    /*lint -e685 -e568*/
    while(i < len)
    {
        str[i*2] = (hex[i] >> 4) & 0x0F;

        if(str[i*2] < 0x0A)
        {
            str[i*2] += '0';
        }
        else if(str[(i*2)] >= 0x0A && str[(i*2)] <= 0x0F)
        {
            str[(i*2)] += 'A'-10;
        }

        str[(i*2)+1] = hex[i] & 0x0F;

        if(str[(i*2)+1] < 0x0A)
        {
            str[(i*2)+1] += '0';
        }
        else if(str[(i*2)+1] >= 0x0A && str[(i*2)+1] <= 0x0F)
        {
            str[(i*2)+1] += 'A'-10;
        }

        i++;
    }
    /*lint +e685 +e568*/
}

/*********************************************************************************************
 *
 *  Function Name : CA_ConvertBCDToDecimal
 *  Description   : Converts a given BCD to its Decimal equivalent
 *
 *  Parameters    : IN:    UBYTE *bcd,int len
 *                  IN/OUT:ULONG *decimal
 *
 *  Returns       : Decimal equivalent
 *
 *********************************************************************************************/
 
 void CA_ConvertBCDToDecimal(UBYTE *bcd, UBYTE length, ULONG *decimal)
 {
     SHORT loop_idx = 0;
     ULONG pow_10   = 1; 
     
     *decimal = 0;

     for(loop_idx = (length-1); loop_idx >= 0; loop_idx--)
     {
         *decimal += ((bcd[loop_idx] & 0xF) * pow_10);
          pow_10   *= 10;    /* next power of ten */
          *decimal += ( ((bcd[loop_idx] & 0xF0) >> 4) * pow_10 );
          pow_10   *= 10;    /* next power of ten */
     }
 }



/*********************************************************************************************
 *
 *  Function Name : CA_ConvertAsciiToHex
 *  Description   : Converts a given ascii character string to its Hex equivalent
 *
 *  Parameters    : IN:    UBYTE *str,int len
 *                  IN/OUT:UBYTE *hex
 *
 *  Changes       : *hex
 *  Returns       : USHORT j(lenght of the Hex Array of bytes)
 *
 *********************************************************************************************/
USHORT CA_ConvertAsciiToHex(UBYTE *str, UBYTE *hex, USHORT len)
{
    UBYTE temp1 = 0;
    UBYTE temp2 = 0;
    USHORT i = 0, j = 0;

    /*lint -e685 -e568*/    

    while((j < len) && (i < len))
    {
        while((str[i] != '-') && (str[i] != 0) && (j < len) )
        {
            if('0' <= str[i] && '9' >= str[i])
                temp1 = (str[i]- '0');
            else if('a' <= str[i] && 'f' >= str[i])
                temp1 = (str[i]- 'a') + 10;
            else if('A' <= str[i] && 'F' >= str[i])
                temp1 = (str[i]- 'A') + 10;
            ++i;

            if('0' <= str[i] && '9' >= str[i])
                temp2 = (str[i]- '0') ;
            else if('a' <= str[i] && 'f' >= str[i])
                temp2 = (str[i]- 'a') + 10 ;
            else if('A' <= str[i] && 'F' >= str[i])
                temp2 = (str[i]- 'A') + 10 ;
            ++i;

            hex[j++] = (temp1 << 4) | temp2;

        }
        ++i;
    }
    /*lint +e685 +e568*/
    return j;
}

/*******************************************************************************
 *
 *  Function Name : ConvertBigEndienULongToFourBytes
 *  Description   : 
 *
 *  Parameters    :    
 *                  
 *  Changes       :
 *  Returns       : 
 *
 ******************************************************************************/
int ConvertBigEndienULongToFourBytes (unsigned char *bts, unsigned long *val)
{
   /**************************/
   bts[0] = (unsigned char) ((*val & 0xFF000000) >> 24);
   bts[1] = (unsigned char) ((*val & 0x00FF0000) >> 16);
   bts[2] = (unsigned char) ((*val & 0x0000FF00) >> 8);
   bts[3] = (unsigned char)  (*val & 0x000000FF) ;
   
   return (0);
}

/*******************************************************************************
 *
 *  Function Name : ConvertBigEndienUShortToTwoBytes
 *  Description   : 
 *
 *  Parameters    :    
 *                  
 *  Changes       :
 *  Returns       : 
 *
 ******************************************************************************/
int ConvertBigEndienUShortToTwoBytes (unsigned char *bts, unsigned short *val)
{
   /**************************/
   bts[0] = (*val & 0xFF00) >> 8;
   bts[1] = (*val & 0x00FF);
   return ( 0 );
   
}

/*******************************************************************************
 *
 *  Function Name : BitmapToValue
 *  Description   : Converts bitmap to value (see notes)
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *  Notes:
 *                                      BITMAP
 *
 *                     Byte 0          Byte 1           Byte 2
 *                 7 6 5 4 3 2 1 0  7 6 5 4 3 2 1 0  7 6 5 4 3 2 1 0
 *
 *    0            0 0 0 0 0 0 0 0  0 0 0 0 0 0 0 0  0 0 0 0 0 0 0 0
 * V  1            0 0 0 0 0 0 0 1  0 0 0 0 0 0 0 0  0 0 0 0 0 0 0 0
 * A  2            0 0 0 0 0 0 1 1  0 0 0 0 0 0 0 0  0 0 0 0 0 0 0 0
 * L  ..
 * U  8            1 1 1 1 1 1 1 1  0 0 0 0 0 0 0 0  0 0 0 0 0 0 0 0
 * E  9            1 1 1 1 1 1 1 1  0 0 0 0 0 0 0 1  0 0 0 0 0 0 0 0
 *    ..
 *   15            1 1 1 1 1 1 1 1  0 1 1 1 1 1 1 1  0 0 0 0 0 0 0 0
 *    ..
 ****************************************************************************/
int BitmapToValue(UBYTE *rating_bitmap, int bitmap_length)
{
/* WARNING:: ON EXIT FROM THIS FUNCTION, THE VALUE REFERENCED BY rating_bitmap IS DESTROYED */
  int bit;
  int byte = bitmap_length - 1; /* start at maximum significant byte */
  int rating_value = 0; /* initialise rating_value to zero */

  do
  {
    if (rating_bitmap[byte])
    {
      for (bit = 0; rating_bitmap[byte]; bit++)
      {
        rating_bitmap[byte] >>= 1;
      }
      rating_value = bit + byte * 8;
      break;
    }
  } while(byte--); /* post decrement */

  if (rating_value > 0)
  {
    rating_value--;        /* The bitmap that was generated by ValueToBitmap was incremented by 1 - CQ10630 */
  }

  return (rating_value);
}

/*******************************************************************************
 *
 *  Function Name : ValueToBitmap
 *  Description   : Converts value to bitmap
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 *******************************************************************************/

void ValueToBitmap(UBYTE *rating_bitmap, int bitmap_length, int rating_value)
{
  int byte;

  /*CQ 858091 > this is not requirement from the verifier to reduce by 1*/
  /*bitmap_length--;*/
  rating_value++;   /* The Verifier only allows upto but not including the bitmap value, so increment by 1 - CQ10630*/

  for (byte = 0; byte < bitmap_length; byte++)
  {
    if (rating_value < 9)
    {
      /* left shift 0 to 8 0's into all 1's then EXCLUSIVELY OR result with all 1's */
      rating_bitmap[byte] = 0xFF << rating_value ^ 0xFF;
      break;
    }
    else
    {
      rating_value -= 8;
      /* set this byte to all 1's */
      rating_bitmap[byte] = 0xFF;
    }
  }
}


/*******************************************************************************
 *
 *  Function Name : ConvertJupiterDateToSecondsSince1970
 *  Description   : Converts Jupiter date descriptor to a 32 bit seconds from
 *                  Midnight Jan 1 1970.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
ULONG ConvertJupiterDateToSecondsSince1970(UBYTE *jupiter_date_desc)
{
  ULONG seconds_since_1970;
  ULONG jupiter_mjd;
  UBYTE leap;
  USHORT year;
  USHORT month;
  USHORT day;

  /* Get Jupiter Date - Format described in N3T009 */
  year = GetUShortFromBigEndienDesc(&jupiter_date_desc[0]);  /*Year 2 bytes  (starts 0)*/
  month = GetUShortFromBigEndienDesc(&jupiter_date_desc[2]); /*Month 2 bytes (0-11)*/
  day = GetUShortFromBigEndienDesc(&jupiter_date_desc[4]);   /*Day 2 bytes   (1-31)*/

  /* Put year and month into suitable format for MJD conversion */
  year -= 1900;      /* Years since 1900 */
  month++;           /* Adjust range to 1-12 */

  if(month < 3)      /*If month is January or February*/
    leap = 1;
  else
    leap = 0;

  /* Convert from YMD to MJD according to Annex C of DVB spec ETSI EN 300 468 */
  /* Note that truncation caused by lines 2 and 3 is deliberate */
  jupiter_mjd =  14956 + day;
  jupiter_mjd += ((year - leap) * 36525 ) / 100;
  jupiter_mjd += ((month + 1 + (leap * 12)) * 306001 ) / 10000;

  /* Now subtract MJD of 01 Jan 1970 to get days since 1970 */
  jupiter_mjd -= MJD_01JAN1970;

  seconds_since_1970 = jupiter_mjd*24*60*60;

  return (seconds_since_1970);
}

/*******************************************************************************
 *
 *  Function Name : IsValidDateandTime
 *  Description   : Checks whether Jupiter date & time is correct.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
 BOOLEAN IsValidDateandTime(UBYTE *jupiter_date_time_desc)
{
    USHORT indx = 0;
    BOOLEAN is_valid = TRUE;
    USHORT day = 0;

    day = GetUShortFromBigEndienDesc(&jupiter_date_time_desc[4]);
    if(day != 0) /* check day */
    {
        for(indx = 0; indx < DATETIME_LENGTH; indx++)
        {
           /* According to N3t009G, Date and time format is :
             * year - 2bytes - starts from zero
             * month - 2bytes - from 0 to 11
             * day -- 2bytes -- from 1 to 31
             * hours -- 2bytes - from 0 to 23
             * minutes - 2bytes - from 0 to 59
             * seconds - 2bytes - from 0 to 59 */

             if(jupiter_date_time_desc[indx] == 0xFF )
             {
                 is_valid = FALSE;
                 break;
             }
        }
    }
    else
    {
        is_valid = FALSE;
    }
    return (is_valid);
}

/*******************************************************************************
 *
 *  Function Name : ConvertJupiterDateToSecondsSince1970
 *  Description   : Converts Jupiter date & time descriptor to a 32 bit seconds from
 *                  Midnight Jan 1 1970.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
ULONG ConvertJupiterDateTimeToSecondsSince1970(UBYTE *jupiter_date_time_desc)
{
  ULONG seconds_since_1970;
  USHORT hours;
  USHORT minutes;
  USHORT seconds;

  if(TRUE == IsValidDateandTime(jupiter_date_time_desc))
  {
     /*Decode Jupiter Date from the first 6 bytes*/
     seconds_since_1970 = ConvertJupiterDateToSecondsSince1970(&jupiter_date_time_desc[0]);

     /*Decode Jupiter Time from the next 6 bytes*/
     hours = GetUShortFromBigEndienDesc(&jupiter_date_time_desc[6]);   /*hours 2 bytes   (0-23)*/
     minutes = GetUShortFromBigEndienDesc(&jupiter_date_time_desc[8]);   /*minutes 2 bytes  (0-59)*/
     seconds = GetUShortFromBigEndienDesc(&jupiter_date_time_desc[10]);   /*seconds 2 bytes  (0-59)*/

     seconds_since_1970 += ((hours*60 + minutes)*60 + seconds);
  }
  else
  {
      seconds_since_1970 = 0xFFFF; /* The date and time is invalid. */
  }
  return (seconds_since_1970);
}


/*******************************************************************************
 *
 *  Function Name : ExtractDescHeader
 *  Description   : Extract the Jupiter descripter tag and length
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void ExtractDescHeader(UBYTE *desc_start, unsigned int *bytes_processed, UBYTE *desc_tag, UBYTE *desc_len)
{
  /*Get the descriptor tag and length*/
  *desc_tag = desc_start[*bytes_processed];
  (*bytes_processed)++;
  *desc_len = desc_start[*bytes_processed];
  (*bytes_processed)++;
}

void ExtractExtendedDescHeader(UBYTE *desc_start, unsigned int *bytes_processed, UBYTE *desc_tag, ULONG *desc_len)
{

  /*Get the descriptor tag and length*/
  *desc_tag = desc_start[*bytes_processed];
  (*bytes_processed)++;
  *desc_len = desc_start[*bytes_processed];
  (*bytes_processed)++;

    /* If verifier sends extended descriptor */
  if(*desc_len == 0)
  {
    *desc_len = GetULongFromBigEndienDesc(&desc_start[*bytes_processed]);
    (*bytes_processed) += 4;
  }

}


/*******************************************************************************
 *
 *  Function Name : ConvertStatusJupiterToCore
 *  Description   : Convert the returned Jupiter status return to Core status
 *
 *  Parameters    : Jupiter status
 *  Changes       :
 *  Returns       : Core status
 *
 ******************************************************************************/
GCA_STATUS ConvertStatusJupiterToCore(int jupiter_status)
{
  GCA_STATUS core_status;

  switch(jupiter_status)
  {
    case NDS_OK:
      core_status = GCA_OK;
      break;
    case CARD_ERROR:
      core_status = GCA_CARD_ERROR;
      break;
    case ACTION_FAILED:
      core_status = GCA_ACTION_FAILED;
      break;
    case INVALID_PARAMETER:
      core_status = GCA_INVALID_PARAMETERS;
      break;
    case INVALID_PIN:
      core_status = GCA_INVALID_PASSWORD;
      break;
    case INVALID_USER_ID:
      core_status = GCA_INVALID_USER;
      break;
    case UNKNOWN_HANDLE:
      core_status = GCA_UNKNOWN_HANDLE;
      break;
    case WRONG_CARD_NEED_NEW:
      core_status = GCA_WRONG_CARD_NEED_NEW;
      break;
    case WRONG_CARD_NEED_OLD:
      core_status = GCA_WRONG_CARD_NEED_OLD;
      break;
    case CARD_NOT_CHAINABLE:
      core_status = GCA_CARD_NOT_CHAINABLE;
      break;
    case INSUFFICIENT_MEMORY_AVAILABLE:
      core_status = GCA_INSUFFICIENT_MEMORY_AVAILABLE;
      break;
    case INVALID_MAIL_MESSAGE_NUMBER:
      core_status = GCA_INVALID_MAIL_MESSAGE_NUMBER;
      break;
    case UNDELETABLE_EMAIL:
      core_status = GCA_UNDELETABLE_EMAIL;
      break;
    case CALLBACK_NOT_ENABLED:
      core_status = GCA_CALLBACK_NOT_ENABLED;
      break;
    case CALLBACK_MODULE_BUSY:
      core_status = GCA_CALLBACK_MODULE_BUSY;
      break;

    case NO_OSD_MESSAGES:
    case IPPV_MODULE_BUSY:
    case INFO_NOT_AVAILABLE:
    case CARD_IN_TRANSITION:
    case INVALID_LIMIT_ID:
    case INSUFFICIENT_BUFFER:
    default:
      core_status = GCA_UNSPECIFIED;
      break;
  }

  return (core_status);
}

/*******************************************************************************
 *
 *  Function Name : ConvertJupiterCardStatusToGCAStatus
 *  Description   : Converts the returned Jupiter status from SGW interface
 *                  NDS_Authenticate() to GCA status
 *
 *  Parameters    : card_status
 *  Changes       :
 *  Returns       :  status
 *
 ******************************************************************************/
GCA_STATUS ConvertJupiterCardStatusToGCAStatus(GCA_STATUS card_status)
{
    GCA_STATUS status = GCA_GENERAL_FAILURE;

    switch(card_status)
    {
        case AUTH_OK:
            status = GCA_OK;
            break;

        case CARD_NOT_INSERTED:
            status = GCA_CARD_NOT_INSERTED;
            break;

        case CARD_NOT_ANSWER:
            status = GCA_CARD_NOT_ANSWERED;
            break;

        case CARD_NOT_VALID:
            status = GCA_CARD_NOT_VALID;
            break;

        case CARD_NOT_READY_YET:
            status = GCA_CARD_NOT_READY_YET;
            break;

        case GENERAL_FAILURE:
        default:
            status = GCA_GENERAL_FAILURE;
            break;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ConvertVGVStatusToGCAStatus
 *  Description   : Converts the VGV status to GCA Status
 *
 *  Parameters    : vgStatus
 *  Changes       :
 *  Returns       : GCA status
 *
 ******************************************************************************/
 #ifdef VG_SESSION_SUPPORT
GCA_STATUS ConvertVGVStatusToGCAStatus (VG_STATUS vgStatus)
{
    GCA_STATUS status = GCA_ACTION_FAILED;

    switch (vgStatus)
    {
        case VG_STATUS_OK:
            status = GCA_OK;
            break;

        case VG_STATUS_OUT_OF_RESOURCES:
            status = GCA_INVALID_PARAMETERS;
            break;

        case VG_STATUS_FAIL:
        default:
            status = GCA_ACTION_FAILED;
            break;
    }
    return status;
}
#endif

