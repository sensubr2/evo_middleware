/*****************************************************************************
 *  Copyright (c) 2001  : NDS
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS . without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name         : XTV
 *  Task/Module Name     :
 *  File Name            : crparser.c
 *  Author               : NDS
 *  Creation Date        :
 *
 *  Description         : Defines API's for the metadata parser, extracting
 *                      : information for known fields. All the string
 *                      : comparison expects the incoming string to be in
 *                      : lower case.
 *
 ******************************************************************************
 *
 *  Modification History
 *  --------------------
 *
 *  $Revision:   1.3  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:14:06  $
 *
 ******************************************************************************/

/* ANSI includes */
#include <string.h>     /* memcpy, strlen, etc. */
#include <stdlib.h>
#include <ctype.h>
#include <time.h>       /**** Needed for gdb.h */

/* General includes */
#include "ucos.h"       /* Needed for Apitype.h */
#include "type.h"       /**** General types */
#include "xtvtypes.h"   /* common XTV types */

/* API includes */
#include "apitype.h"    /* STATUS definition */
#include "api_cmm.h"    /* Needed by crparser.h */
#include "apixdbg.h"
#include "apirtc.h"

/* Intermodule includes */
#include "crcommon.h"   /* CRID type enum. */

#include "tv_core.h"    /* Needed by Xt_t310.h */
#include "cridres.h"
#include "rtc.h"        /* Needed by crtimes.h */
#include "crtimes.h"
#include "crsmain.h"    /* for CRS_DEBUGINFO */
#include "coredbg.h"

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
#include "crievent.h"
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

#include "crparser.h"


#ifdef CRS_DEBUG
#include <string.h>
extern UBYTE           g_crsmain_debug_level;       /* CRS Debug level */
#endif

/* local constants, not macros */
static const XCHAR CRID_PREAMBLE[] = "crid:///";
static const XCHAR CATEGORY_FLD[] = "/category/";

/*
 * Maximum number of hexidecimal digits allowed in
 * the category label index.
 */
static const XUCHAR MAX_HEX_DIGITS = 4;

/* local enumerations */
typedef enum cr_metadata_type {
     CR_FIELD_UNKNOWN = 0,
     CR_VISIBLE_DATE,
     CR_EXP_DATE,
     CR_DISPLAY_ORDER
} CR_METADATA_TYPE;

/* local structs / unions etc. */

/*
 * Note: when Adding new CRID types these must be placed before
 *       the group CRID string, and string needs to be in lower
 *       case.
 */
static struct
{
    char * cridString;
    CR_SEARCH_TYPE cridType;
} CRID_FORMATS[] = {
            {"crid:///series/",         CR_S_CRID},     /* Series CRID */
			{"crid:///push/",           CR_P_CRID},     /* Push CRID */

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
         {"crid:///cse/",           CR_CSER_CRID},     /* Consecutive Events CRID */
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

            {"",                        CR_NOT_SET}    /* End of list */
        };

#if 0 /* commented while warning check as its not used */
/*
 * Maximum number of days in a month, no leap year checking.
 */
static XUCHAR DaysInMonth[13] = {   0,  /* Blank so that month index 1-12 works */
                                    31, /* jan */ 29, /* feb */ 31, /* mar */
                                    30, /* apr */ 31, /* may */ 30, /* jun */
                                    31, /* jul */ 31, /* aug */ 30, /* sep */
                                    31, /* oct */ 30, /* nov */ 31, /* dec */
                                };
#endif

/* local data created */

/* public function prototypes */
/*---None---*/

/* local function prototypes */
static XUSHORT htoi(const XCHAR * hexString);

static XUSHORT getUniqueStringSz(const XCHAR * cridString);

#if 0
static XUSHORT getFieldOffSet(const XCHAR * cridString,
                              const XCHAR * field);

static BOOLEAN validDateFormat( const char * dateFormat,
                                XUSHORT * yr, XUSHORT * mn, XUSHORT * day );

static void CridYMDToMjd(XULONG * mjd, const XULONG yr, const XULONG mn, const XULONG day);

static void CridAtoi(const XUCHAR* string, XUSHORT maxValue, XUSHORT* result);

#endif
static BOOLEAN stringCmp( const XCHAR * cridString,
                          const XCHAR * fieldString );



/* local macros */
#define EOS                 '\0'
#define EOS_LEN             (1)        /* End of string marker length */
#define DATE_LEN            (6)
#define QUESTION_MARK       '?'
#define FORWARD_SLASH       '/'
#define FIELD_SEPERATOR     '&'
#define UNIQUE_STR_SIZE (100)/*To be changed*/

/******************************************************************************
 * Public function definitions
 ******************************************************************************/

/*******************************************************************************
 *
 *  Function Name     : CridParserCheckCRID
 *  Description       : Check that the CRID string is in a format supported.
 *
 *  Parameters        : cridString - Actual crid string request.
 *
 *  Changes           : N/A
 *
 *  Returns           : CR_OK else an error
 *
 ******************************************************************************/
CR_PARSER_STATUS CridParserCheckCrid(const XCHAR * cridString)
{
    CR_PARSER_STATUS retVal = CR_FORMAT_ERROR;
    XUSHORT cridMinlen = sizeof(CRID_PREAMBLE);
    XUSHORT cridLen = 0;
    XUSHORT cridFormatLen = 0;
    XUSHORT lp = 0;

    /* Invalid pointer */
    if (cridString == NULL)
    {
        retVal = CR_PTR_ERROR;
    }
    else
    {
        /* Invalid length check */
        if ((strlen((char *) cridString) > cridMinlen) &&
            (strlen((char *) cridString) < CRID_BUF_SIZE))
        {
            cridLen = strlen((char *)cridString);

            /* Check that the format is one that is supported */
            for (lp = 0; CRID_FORMATS[lp].cridType != CR_NOT_SET; lp++)
            {
                cridFormatLen = strlen(CRID_FORMATS[lp].cridString);
                if ((stringCmp(cridString, (XCHAR *)CRID_FORMATS[lp].cridString) == TRUE) &&
                    (cridLen > cridFormatLen ))
                {
                    retVal = CR_OK;
                    break; /* stop searching crid format array */
                }
            }
        } /* if (strlen(cridString) > cridMinlen) */
    }
    return (retVal);
}

/*******************************************************************************
 *
 *  Function Name     : CridParserGetCridType
 *  Description       : Returns the type of CRID.
 *
 *  Parameters        : cridString - Actual crid string request.
 *
 *  Changes           : N/A
 *
 *  Returns           : The appropriate CRID type else CR_NOT_SET.
 *
 ******************************************************************************/
CR_SEARCH_TYPE CridParserGetCridType(const XCHAR * cridString)
{
    XULONG lp = 0;
    CR_SEARCH_TYPE retVal = CR_NOT_SET;

    /* Invalid pointer */
    if (cridString != NULL)
    {
        /* Extract CRID type */
        for (lp = 0; CRID_FORMATS[lp].cridType != CR_NOT_SET; lp++)
        {
            if (stringCmp(cridString, (XCHAR *)CRID_FORMATS[lp].cridString) == TRUE)
            {
                retVal = CRID_FORMATS[lp].cridType ;
                break; /* stop searching crid format array */
            }
        }
    }
    return (retVal);
}

/*******************************************************************************
 *
 *  Function Name     : CridParserGetUniqueStringSz
 *  Description       : Calculates the length of the unique string, includes the
 *                      size of the EOS marker.
 *
 *  Parameters        : cridString - Actual crid string request.
 *
 *  Changes           : N/A
 *
 *  Returns           : 0 or size of unique string
 *
 ******************************************************************************/
XUSHORT CridParserGetUniqueStringSz(const XCHAR * cridString)
{
    XUSHORT cridLen = 0;
    XUSHORT cridFormatLen = 0;
    XUSHORT stringSz = 0;
    XUSHORT indx = 0;
    XULONG lp = 0;
    XCHAR fieldSeperator = QUESTION_MARK;

    /* Invalid pointer */
    if (cridString != NULL)
    {
        cridLen = strlen((char *)cridString);

        /*
         * Find the CRID format type, then work out how long the unique string
         * or primary ID is.
         */
        for (lp = 0; CRID_FORMATS[lp].cridType != CR_NOT_SET; lp++)
        {
            cridFormatLen = strlen(CRID_FORMATS[lp].cridString);
            if ((stringCmp(cridString, (XCHAR *)CRID_FORMATS[lp].cridString) == TRUE) &&
                (cridLen > cridFormatLen ))
            {


                indx = cridFormatLen;
                while ((cridString[indx] != fieldSeperator ) &&
                    (indx < cridLen ))
                    ++indx;

                /* Check for an invalid format */
                if ((indx-cridFormatLen) != 0)
                {
                    stringSz = (indx-cridFormatLen) + EOS_LEN;
                }
                break; /* stop searching crid format array */
            }
        }
    }

    return stringSz;
}

/*******************************************************************************
 *
 *  Function Name     : CridParserGetUniqueStringOffset
 *  Description       : Returns the offset to the start of the unique string
 *
 *  Parameters        : cridString - Actual crid string request.
 *
 *  Changes           : N/A
 *
 *  Returns           : O if an error
 *
 ******************************************************************************/
XUSHORT CridParserGetUniqueStringOffset(const XCHAR * cridString)
{
    XUSHORT cridLen = 0;
    XUSHORT cridFormatLen = 0;
    XUSHORT stringOffset = 0;
    XULONG lp = 0;

    /* Invalid pointer */
    if (cridString != NULL)
    {
        cridLen = strlen((char *)cridString);

       /*
        * Find the CRID format type, then work out how long the unique string
        * or primary ID is.
        */
        for (lp = 0; CRID_FORMATS[lp].cridType != CR_NOT_SET; lp++)
        {
            cridFormatLen = strlen(CRID_FORMATS[lp].cridString);
            if ((stringCmp(cridString, (XCHAR *)CRID_FORMATS[lp].cridString) == TRUE) &&
                (cridLen > cridFormatLen))
            {
                /* Match found, return offset to start of unique ID */
                stringOffset = cridFormatLen;
                break; /* stop searching crid format array */
            }
        }
    }

    return stringOffset;
}

/*******************************************************************************
 *
 *  Function Name   : CridParserGetUniqueString
 *  Description     : Extract a copy of the unique string/primary ID.
 *
 *  Parameters      : cridString - Actual crid string request.
 *                  : outBuffer - pointer to buffer to store unique string
 *                  : bufferLen - size of buffer.
 *                  : cridPreamble: indcates if the preamble "CRID:///"
 *
 *  Changes         : N/A
 *
 *  Returns         : N/A
 *
 ******************************************************************************/
CR_PARSER_STATUS  CridParserGetUniqueString(const XCHAR * cridString,
                                                  XCHAR * outBuffer,
                                            const XUSHORT bufferLen,
                                            const BOOLEAN cridPreamble)
{
    XUSHORT uniqueIdLen = 0;
    XUSHORT uniqueIdOffset = 0;
    CR_PARSER_STATUS retVal = CR_OK;

    if ((cridString == NULL) || (outBuffer == NULL))
    {
        retVal = CR_PTR_ERROR;
    }
    else
    {
        /* Find the length and the offset of the unique ID to copy. */
        if ( cridPreamble == TRUE )
        {
            uniqueIdLen = CridParserGetUniqueStringSz(cridString);
            uniqueIdOffset = CridParserGetUniqueStringOffset(cridString);

            if (uniqueIdLen == 0 || uniqueIdOffset == 0)
            {
                retVal = CR_FORMAT_ERROR;
            }
        }
        else
        {
            /*
             * Preamble is not present, therefore unique string is persumed
             * to start at the beginning of the string.
             */
            uniqueIdLen = getUniqueStringSz(cridString);
            uniqueIdOffset = 0;

            if (uniqueIdLen == 0 )
            {
                retVal = CR_FORMAT_ERROR;
            }
        }

        /* Extract a copy of the unique string if it is present */
        if ( retVal == CR_OK)
        {
            /*
             * Check that the buffer is big enough to handle the uniqueId. The
             * uniqueIdLen also includes the EOS marker.
             */
            if (uniqueIdLen > bufferLen)
            {
                retVal = CR_SIZE_ERROR;
            }
            else
            {
                /* Copy the unique ID string, excluding the EOS marker */
                memset(outBuffer, 0x00, bufferLen);
                memcpy(outBuffer, &cridString[uniqueIdOffset], (uniqueIdLen - EOS_LEN));
            }
        }
    }

    return retVal;
}


/*******************************************************************************
 *
 *  Function Name   : CridStringReformat
 *  Description     : Converts a string to lowercase and removes the URI escape
 *                    sequences "%20".
 *
 *  Parameters      : p_str - String fto convert to lower case.
 *
 *  Changes         : p_str to lower case string & removal of URI escape
 *                    sequences
 *
 *  Returns         : N/A
 *
 ******************************************************************************/
void CridStringReformat(XUCHAR * p_str )
{
    XUSHORT index1 = 0, index2 = 0;
    XUSHORT len = 0;

    /* Invalid pointer check */
    if (p_str != NULL)
    {
        len = strlen((char *)p_str);

        /* Convert the incoming string to lower case */
        while ((p_str[index2] != EOS) && (index2 <= len))
        {
            p_str[index1] = tolower(p_str[index2]);

            /* Check for a possible URI escape character */
            if (p_str[index1] == '%')
            {
                /*
                 * Check if the URI escape character "%20" needs to
                 * be converted to a space character.
                 */
                if (strncmp((char *)&p_str[index1], "%20", 3) == 0)
                {
                    /* Change delimiter to a space */
                    p_str[index1] = ' ';

                    /* Move to the end of the escape character */
                    index2 += 2;
                }
            }

            ++index1; ++index2;
        }

        /* Reset EOS marker */
        p_str[index1] = EOS;
    }
}

/******************************************************************************
 * Local function definitions
 ******************************************************************************/

/*******************************************************************************
 *
 *  Function Name     : getUniqueStringSz
 *  Description       : Calculates the length of the unique string, includes the
 *                      size of the EOS marker. Crid string passed excludes the
 *                      CRID preamble ((CRID Label) + (CRID Authority)).
 *
 *  Parameters        : cridString - Actual crid string request.
 *
 *  Changes           : N/A
 *
 *  Returns           : Size of unique string
 *
 ******************************************************************************/
static XUSHORT getUniqueStringSz(const XCHAR * cridString)
{
    XUSHORT cridLen = 0;
    XUSHORT stringSz = 0;

    cridLen = strlen((char *)cridString);

    /* calculate unique string length */
    while ((cridString[stringSz] != QUESTION_MARK ) && (stringSz < cridLen ))
    {
        ++stringSz;
    }

    /* String size includes the EOS marker */
    if (stringSz != 0 )
    {
        stringSz +=  EOS_LEN;
    }

    return stringSz;
}

#if 0
/*******************************************************************************
 *
 *  Function Name     : getFieldOffSet
 *  Description       : Finds a field within a string
 *
 *  Parameters        : cridString - Actual crid string request.
 *                    : field - Field to find in string
 *
 *  Changes           : N/A
 *
 *  Returns           : offset to end of field found
 *
 ******************************************************************************/
static XUSHORT getFieldOffSet(const XCHAR * cridString, const XCHAR * field)
{
    XUSHORT cridLen = 0;
    XUSHORT fieldLen = 0;
    XSHORT indx = 0;

    cridLen = strlen((char *)cridString);
    fieldLen = strlen((char *)field);

    /* ignore search, as the pattern will not be found */
    if (fieldLen > cridLen)
    {
        return 0;
    }

    /* start the search from right to left */
    indx = cridLen - fieldLen;

    while (indx > 0)
    {
        /* Does it look like the start of the field */
        if ((field[0] == cridString[indx]) &&
            (field[1] == cridString[indx+1]))
        {
            /* Could be the field of interest, perform a full check to confirm */
            if (stringCmp((XCHAR*)&cridString[indx], field) == TRUE)
            {
                /*
                 * Return the offset to the first character after
                 * the end of the field.
                 */
                return (indx+fieldLen);
            }
        }
        --indx;
    }

    return 0;
}
#endif

#if 0 /* commented while warning check as its not used */
/*******************************************************************************
 *
 *  Function Name     : htoi
 *  Description       : hexidecimal to integer conversion
 *
 *  Parameters        : hexString - hexidecimal string.
 *
 *  Changes           : N/A
 *
 *  Returns           : Integer value of hex string
 *
 ******************************************************************************/
static XUSHORT htoi(const XCHAR * hexString)
{
    XUSHORT maxUshort = 0;
    XUSHORT indx = 0;
    XUCHAR value = 0;
    XUCHAR noHexDigits = 0;
    XCHAR c = '\0';

    c = tolower(hexString[indx]);

    while ((isxdigit(c) != 0) && (c != EOS))
    {
        if (c <= '9')
        {
            value = c - '0';
        }
        else
            value = (c - 'a') + 10;

        if (noHexDigits < MAX_HEX_DIGITS)
        {
            maxUshort = (maxUshort << 4) | value;
        }
        else
        {
            /* hex string exceeds maximum value allowed */
            maxUshort = 0;
        }

        ++noHexDigits;

        /* Extract the next character */
        c = tolower(hexString[++indx]);
    }

    return maxUshort;
}
#endif

#if 0
/*******************************************************************************
 *
 *  Function Name     : CridAtoi
 *  Description       : Converts a numerical string found in a CRID into
 *                      a XUSHORT.
 *
 *  Parameters        : string - String number from Crid.
 *                    : maxValue - If the value found in the string is
 *                                 greater than this nothing will be written
 *                                 to *result.
 *                    : result - Result will be written to this address.
 *
 *  Changes           : N/A
 *
 ******************************************************************************/
static void CridAtoi(const XUCHAR* string, XUSHORT maxValue, XUSHORT* result)
{
    LONG value;
    BYTE* endptr = NULL;

    value = strtol((const char*)string, (char**)&endptr, 0);
    if(*string != EOS &&
       *string != FIELD_SEPERATOR &&
       (*endptr == EOS || *endptr == FIELD_SEPERATOR) &&
       value <= maxValue &&
       value >= 0)
    {
        *result = (XUSHORT)value;
    }
}

#endif
/*******************************************************************************
 *
 *  Function Name     : stringCmp
 *  Description       : Compare two strings ignoring case & URI escape sequences
 *
 *  Parameters        : cridString - Actual crid string request.
 *                    : field - Field to find in string.
 *
 *  Changes           : N/A
 *
 *  Returns           : TRUE if the field is found otherwise FALSE
 *
 ******************************************************************************/
static BOOLEAN stringCmp( const XCHAR * cridString,
                            const XCHAR * fieldString )
{
    XUCHAR strBuffer[CRID_BUF_SIZE];
    BOOLEAN found = FALSE;
    XUSHORT fieldLen = 0;

    memset(strBuffer, 0x00, CRID_BUF_SIZE);
    fieldLen = strlen((char *)fieldString);

    if(fieldLen <= CRID_BUF_SIZE)
    {
        /*
         * Create a copy of the string before converting it to lower case and
         * removing any URI escape sequences.
         */
        memcpy(strBuffer, cridString, fieldLen);
        CridStringReformat(strBuffer);

        /* Check for a mtach */
        if (strncmp((char *)strBuffer, (char *)fieldString, fieldLen) == 0)
        {
    	    found = TRUE;
        }
    }
    return found;
}

#if 0
/*******************************************************************************
 *
 *  Function Name   : validDateFormat
 *  Description     : checks that the string format is YYMMDD and set the fields
 *                  : yy, mm, dd to the correct value. No checks are performed
 *                  : for leap years, for days of the month in february.
 *
 *  Parameters      : dateFormat - date format.
 *                  : yy - year
 *                  : mm - month
 *                  : dd - day
 *
 *  Changes         : yy, mm, dd
 *
 *  Returns         : TRUE if the field is a valid date otherwise FALSE
 *
 ******************************************************************************/
static BOOLEAN validDateFormat( const char * dateFormat,
                                XUSHORT * yr, XUSHORT * mn, XUSHORT * day )
{
    BOOLEAN validFormat = FALSE;
    XUCHAR temp[3] = {0};
    char * endptr = NULL;

    /* Reset date format */
    *yr = *mn = *day = 0;

    if (strlen(dateFormat) == 6)
    {
        /* check that it is actual 6 digits and nothing else */
        (void)strtol(dateFormat, &endptr, 0);

        if (*endptr == EOS)
        {
        	/* Calculate the month, supported range 1 - 12 */
            temp[0] = dateFormat[2]; temp[1] = dateFormat[3];
            *mn = atoi((char *)temp);

            /* verify valid month */
            if ((*mn >= 1) && (*mn <= 12))
            {
            	/* Calculate the day */
                temp[0] = dateFormat[4]; temp[1] = dateFormat[5];
                *day = atoi((char *)temp);

                /* verify valid number of days */
                if ((*day >= 1) && (*day <= DaysInMonth[*mn]))
                {
                    /* Calculate the year */
                    temp[0] = dateFormat[0]; temp[1] = dateFormat[1];
                    *yr = 2000 + atoi((char *)temp);

                    validFormat = TRUE;
                }
                else
                {
                	/* Invalid date, reset parameters */
                	*mn = *day = 0;
                }
            }
            else
            {
            	/* invalid month */
            	*mn = 0;
            }
        } /* end of endptr == NULL */
    }

    return validFormat;
}

/*******************************************************************************
 *
 *  Function Name   : CridYMDToMjd
 *  Description     : Converts the year month day to modified Julian date.
 *
 *  Parameters      : mjd - modified julian date.
 *                  : yy - year
 *                  : mm - month
 *                  : dd - day
 *
 *  Changes         : N/A
 *
 *  Returns         : Modifed Julian Date else 0
 *
 ******************************************************************************/
static void CridYMDToMjd(XULONG * mjd, const XULONG yr, const XULONG mn, const XULONG day)
{
    XCHAR LeapYr = 0;
    XULONG prt1 = 0, prt2 = 0, prt3 = 0;
    XULONG julianDate = 0;


    /* in leap years, -1 for Jan, Feb */
    if( (mn == 1) || (mn == 2) )
    {
        LeapYr = -1;
    }

    /*
     * Converting days to Julian days is based on the following algorithm
     * from Henry F. Fliegal & Thomas C. Van Flandern
     * jd = ( 1461 * ( y + 4800 + ( m - 14 ) / 12 ) ) / 4 +
     *      ( 367 * ( m - 2 - 12 * ( ( m - 14 ) / 12 ) ) ) / 12 -
     *      ( 3 * ( ( y + 4900 + ( m - 14 ) / 12 ) / 100 ) ) / 4 +
     *      d - 32075
     */
    prt1 = day - 32075 + (1461 * (yr + 4800 + LeapYr) / 4);
    prt2 = 367 * (mn - 2 - (XLONG)LeapYr * 12) / 12;
    prt3 = 3 * (((yr + 4900 + LeapYr) / 100) / 4);

    julianDate = prt1 + prt2 - prt3;

    /*
     * Adjust Julian date to MJD, normal subtraction should be
     * -2400000.5. However all previous calculations used integer
     * arithmetic, therefore rounded the value up.
     */
    *mjd = julianDate - 2400001;
}
#endif

/*******************************************************************************
 *
 *  Function Name   : CridParserGetSeriesid
 *  Description     : Parses crid string and returns series_id
 *
 *  Parameters      : const XCHAR * cridString
 *                         : XULONG *series_id
 *  Changes         : series_id
 *
 *  Returns         : CR_PARSER_STATUS
 *
 ******************************************************************************/
CR_PARSER_STATUS CridParserGetCridid(const XCHAR * cridString, XULONG *crid_id)
{
  XCHAR unique_string[UNIQUE_STR_SIZE];
  XULONG temp_crid_id = 0;
  CR_PARSER_STATUS retVal = CR_OK;

  CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridParserGetCridid", "Crisd String passed is : %s",cridString));

  if(NULL == cridString)
  {
      retVal = CR_PTR_ERROR;
  }
  else
  {
  	retVal = CridParserGetUniqueString(cridString,unique_string,UNIQUE_STR_SIZE,TRUE);

  	temp_crid_id = atoi((char*)unique_string);

	*crid_id = temp_crid_id;
   }

   return retVal;
}


#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE

CR_PARSER_STATUS CridParserGetCeCridInfo(const XCHAR * cridString, CRI_PL_ADD_CRID* crid_info)
{
   CR_PARSER_STATUS  retVal = CR_OK;

   CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CridParserGetCeCridInfo", "Crisd String passed is : %s",cridString));
  

   if(NULL == cridString)
   {
       retVal = CR_PTR_ERROR;
   }
   else
   {
		sscanf((const char *) cridString, "CRID:///CSE/%04hX%04hX%04hX/%05ld/%05ld/%05ld/%05ld",
				 &(crid_info->service.service_id),
				 &(crid_info->service.original_network_id),
				 &(crid_info->service.transport_stream_id),
				 &crid_info->start_time,
				 &crid_info->duration,
				 &crid_info->start_guard_duration,
				 &crid_info->end_guard_duration);

    }

    return retVal;
}

#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/



