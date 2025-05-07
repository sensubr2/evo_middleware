/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Core
*  Task/Module Name    : DVBSI: TDT/TOT processing functions
*  File Name           : TDT_NQ.c
*  Author              : Chris Power
*  Originated          : 27/6/01
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.9  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:15:10  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "xt_t048.h" /* needed for rtc.h */
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apirtc.h"

/* Intermodule includes */
#include "enqutils.h"
#include "database.h"
#include "dvb.h"
#include "sienq.h"
#include "si_nq.h"
#include "rtc.h"
#include "tdt_nq.h"

#define BITS_UTC_TIME 40

#define BITS_POLARITY 1
#define BITS_OFFSET     16
#define BITS_TIME_OF_CHANGE 40
#define BITS_NEXT_OFFSET 16

#define BCD_SECONDS 8


/*******************************************************************************
 *
 *  Function Name : GetTimeDate
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS GetTimeDate(ULONG *time_info, USHORT *date)
{
  STATUS status;
  DB_ACCESS_CONTROL access;
  UBYTE *section;
  USHORT bits_processed;
  USHORT section_bytes_remaining;

  time_info[0] = 0;
  date[0] = 0;

  /* TDT is a global table, so no valid xconnection is need */
  status = InitTableAccess(&access, &section, TDT, UNUSED_EXTENSION, XCONNECTION_INVALID);

  if (status == OK)
  {
    bits_processed = (BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND + BITS_RESERVED_3);
    section_bytes_remaining = RetrieveThreeNibblesFromSection(section, &bits_processed);
    if (section_bytes_remaining == (LENGTH_OF_TDT - LEN_SEC_START))
    {
      date[0] = RetrieveShortFromSection(section, &bits_processed);
      time_info[0] = BcdTimeToBinary(RetrieveThreeBytesFromSection(section, &bits_processed));
      status = OK;
    }
    else
    {
      status = ERROR;
    }
    CloseTable(&access);
  }
  return (status);
}

/*******************************************************************************
 *
 *  Function Name : GetTimeOffset
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS GetTimeOffset(COUNTRY_CODE temp_country, UBYTE temp_region, TIME_OFFSET *seconds_offset)
{
    STATUS status;
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    USHORT bits_processed;
    USHORT end_of_section,end_of_descriptor_loop;
    DESCRIPTOR_HEAD desc;
    ULONG country_code, offset, next_offset;
    UBYTE country_region_id;

  /* TOT is a common table. Application doesn't have to give xconn number */
  status = InitTableAccess(&access, &section, TOT, UNUSED_EXTENSION, XCONNECTION_INVALID);

  if (status == OK)
  {
    status = ERROR;
    bits_processed = (BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND + BITS_RESERVED_3);
    end_of_section = ((RetrieveThreeNibblesFromSection(section, &bits_processed)  - LEN_CRC + LEN_SEC_START) * BITS_IN_BYTE);
    bits_processed += (BITS_UTC_TIME + BITS_RESERVED_4);
    end_of_descriptor_loop = RetrieveThreeNibblesFromSection(section, &bits_processed);
    end_of_descriptor_loop = ((end_of_descriptor_loop * BITS_IN_BYTE) + bits_processed);
    if (bits_processed < end_of_section  )
    {
      while (bits_processed < end_of_descriptor_loop)
      {
        ExtractDescriptorHeader(section, &bits_processed, &desc);
        if (desc.tag == DT_LOCAL_TIME_OFFSET)
        {
          while (bits_processed < desc.end_of_descriptor)
          {
            country_code = RetrieveThreeBytesFromSection(section, &bits_processed);
            country_region_id = RetrieveByteBitsFromSection(section, &bits_processed, 6);
            bits_processed += BITS_RESERVED_1;
            if ((CountryMatch(country_code,&temp_country)==TRUE) && (temp_region == country_region_id))
            {
              seconds_offset->polarity = RetrieveByteBitsFromSection(section, &bits_processed, 1);
              offset = (ULONG)RetrieveShortFromSection(section, &bits_processed);
              offset <<= BCD_SECONDS;
              seconds_offset->offset = BcdTimeToBinary(offset);
              seconds_offset->time_of_change_mjd = RetrieveShortFromSection(section, &bits_processed);
              seconds_offset->time_of_change_mutc = BcdTimeToBinary(RetrieveThreeBytesFromSection(section, &bits_processed));
              next_offset = (ULONG)RetrieveShortFromSection(section, &bits_processed);
              next_offset <<= BCD_SECONDS;
              seconds_offset->next_offset = BcdTimeToBinary(next_offset);
              status = OK;
              break; /* early exit from while loop */
            }
            else
            {
              bits_processed += BITS_POLARITY + BITS_OFFSET + BITS_TIME_OF_CHANGE + BITS_NEXT_OFFSET;
            }
          }
        }
        bits_processed = desc.end_of_descriptor;
      }
    }
    CloseTable(&access);
  }
  return (status);
}
#ifdef TIME_DATE_FROM_TOT
/*******************************************************************************
 *
 *  Function Name : GetTimeDateTimefromTOT
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS 	GetTimeDatefromTOT(ULONG *time_info, USHORT *date)
{
    STATUS status;
    DB_ACCESS_CONTROL access;
    UBYTE *section;
    USHORT bits_processed;
    USHORT end_of_section;

    time_info[0] = 0;
    date[0] = 0;

  /* TOT is a common table. Application doesn't have to give xconn number */
  status = InitTableAccess(&access, &section, TOT, UNUSED_EXTENSION, XCONNECTION_INVALID);

  if (status == OK)
  {
    status = ERROR;
    bits_processed = (BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND + BITS_RESERVED_3);
    end_of_section = ((RetrieveThreeNibblesFromSection(section, &bits_processed)  - LEN_CRC + LEN_SEC_START) * BITS_IN_BYTE);
    date[0] = RetrieveShortFromSection(section, &bits_processed);
    time_info[0] = BcdTimeToBinary(RetrieveThreeBytesFromSection(section, &bits_processed)); 
	status = OK;
    CloseTable(&access);
  }
  return (status);
}
#endif