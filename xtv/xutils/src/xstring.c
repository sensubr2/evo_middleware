/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

    CODE STANDARDS - for developer to do:
    1. Add implementation details above
    2. Fill in function headers

  ===========================================================================
  VSS file:    $Workfile: xstring.c $    $Revision: 13 $
  VSS last change:    $Author: Dkharito $    $Date: 1/07/04 9:58p $    $Modtime: 1/07/04 9:06p $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* project include files */
#include "xutils_common.h"
#include "xstring.h"
/*Unicode*/
#include "xwchar.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("XSTRING", XUTL)


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/**/
/*Unicode*/
PRVFUNC XUSHORT X_strnlen( _in_ const XUCHAR *str, _in_ XUSHORT maxlen );


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
XSTATUS XSTRING_sprintfMany (_out_ XUCHAR *str,
                             _in_  XBASE  base,
                             _in_  XULONG val)
{
	XDEBUG_DEFINE_FUNC(XSTRING_sprintfMany)

	XUSHORT len;
    XUSHORT digit;
    XULONG  divisor;

    len = XSTRING_strlen((XUCHAR *)str);

    /* if this string isn't empty, add an underscore so we end up with a string like 1_2_3 */
    if (len)
        str[len++] = '_';

    /* find the power of ten that we need as a divisor to
       get the first decimal digit of the number */

    divisor = 1;
    while (val / (divisor*base) > 0 && divisor < 0xffffffffUL / base)
        divisor *= base;

    /* divide by diminishing powers of 10 to get each digit
       and append that digit to the end of the string. */

    while (divisor >= 1) {
        digit = (XUSHORT) (val / divisor);
        val -= divisor * digit;
        divisor /= base;
        str[len++] = (XUCHAR)(digit + '0');
    }

    str[len] = 0;
    return (X_OK);
}

/*===========================================================================*/
XSTATUS XSTRING_sscanfMany (_in_out_ XUCHAR **str,
                            _in_     XBASE  base,
                            _out_    XULONG *pVal)
{
	XDEBUG_DEFINE_FUNC(XSTRING_sscanfMany)

	XUCHAR *s;

    s = *str;
    *pVal = 0;

    /* advance in the string until NULL terminator or undersore found and
       collect the number digit by digit */

    while (*s != 0 && *s != '_') {
        *pVal = (*pVal) * base + (*s) - '0';
        s++;
    }

    /* advance past the underbar*/
    if ((*s) == '_')
        s++;

    /* update the str pointer so it's now pointing
     after the val we just read */
    *str = s;

    return (X_OK);
}


/*===========================================================================*/
XSTATUS XSTRING_sprintfOne (_out_ XUCHAR *str,
                            _in_  XBASE  base,
                            _in_  XULONG val)
{
	XDEBUG_DEFINE_FUNC(XSTRING_sprintfOne)

	XUSHORT len;
    XUSHORT digit;
    XULONG  divisor;

    /* find the power of ten that we need as a divisor to
       get the first decimal digit of the number */

    divisor = 1;
    while (val / (divisor*base) > 0 && divisor < 0xffffffffUL / base)
        divisor *= base;

    /* divide by diminishing powers of 10 to get each digit
       and append that digit to the end of the string */

	len = 0; /* L.R. */
    while (divisor >= 1) {
        digit = (XUSHORT) (val / divisor);
        val -= divisor * digit;
        divisor /= base;
        str[len++] = (XCHAR)(digit + '0');
    }

    str[len] = 0;
    return (X_OK);
}

/*===========================================================================*/
XSTATUS XSTRING_sscanfOne (_in_  XUCHAR *str,
                           _in_  XBASE  base,
                           _out_ XULONG *pVal)
{
	XDEBUG_DEFINE_FUNC(XSTRING_sscanfOne)

	XUCHAR *s;

    s = str;
    *pVal = 0;

    /* advance in the string until NULL terminator or
     _ found and collect the number digit by digit */

    while (*s != 0) {
        *pVal = (*pVal) * base + (*s) - '0';
        s++;
    }

    return (X_OK);
}

/*===========================================================================*/
XUCHAR* XSTRING_strcpy (_out_       XUCHAR *target,
                        _in_  const XUCHAR *source)
{
	XDEBUG_DEFINE_FUNC(XSTRING_strcpy)

/*Unicode*/
	if ((source != 0) && (source[0] == X_DVB_UNICODE_CONTROL_CHAR))
	{
		/* copy wild-characters (not bytes!!), till wild-char null */
		target = (XUCHAR *) XWCHAR_wcscpy ((XWCHAR_T *)(target), (XWCHAR_T *)(source)); 
	}
	
	else if ((source != 0) && (source[0]  == X_DVB_8859_EXT_CONTROL_CHAR))
		{
			target = (XUCHAR *) XWCHAR_DVB8859EXT_scpy ((XUCHAR *)(target), (XUCHAR *)(source)); 
		}
	else
	{

	target = (XUCHAR *) strcpy ((char *)target, (char *)source);
	}
    return target;
}
/*===========================================================================*/
XUCHAR* XSTRING_strncpy (_out_       XUCHAR *target,
                        _in_  const XUCHAR *source,
						_in_ XUSHORT num)
{
	XDEBUG_DEFINE_FUNC(XSTRING_strncpy)

	target = (XUCHAR *) strncpy ((char *)target, (char *)source, num);

    return target;
}

/*===========================================================================*/
XUCHAR* XSTRING_strcat (_out_      XUCHAR *target,
                        _in_ const XUCHAR *source)
{
	XDEBUG_DEFINE_FUNC(XSTRING_strcat)

	target = (XUCHAR *) strcat ((char *)target, (char *)source);
    return target;
}

/*===========================================================================*/
XUCHAR* XSTRING_stnrcat (_out_      XUCHAR *target,
                        _in_ const XUCHAR *source,
						_in_ XUSHORT num)
{
	XDEBUG_DEFINE_FUNC("XSTRING_strncat")

	target = (XUCHAR *) strncat ((char *)target, (char *)source, num);
    return target;
}

/*===========================================================================*/
XUSHORT XSTRING_strlen (_in_ const XUCHAR *source)
{
	XDEBUG_DEFINE_FUNC(XSTRING_strlen)

	XUSHORT len = 0;
	const XUCHAR *pSource=0;

	if ((source != 0) && (source[0] == X_DVB_UNICODE_CONTROL_CHAR))
	{
		pSource=(XUCHAR *)(source); /* skip DVB unicode control char */
		len = ((XUSHORT) XWCHAR_wcslen ((XWCHAR_T *)(pSource)));
	}
	
	else if ((source != 0) && (source[0]  == X_DVB_8859_EXT_CONTROL_CHAR))
		{
			pSource=(XUCHAR *)(source); 
			len = ((XUSHORT)  XWCHAR_DVB8859EXT_slen ((XUCHAR *)(pSource)));
		}
	else 
	{
		len = ((XUSHORT) strlen ((char *) source));
	}

	return len;
}

/*===========================================================================*/
XUSHORT XSTRING_strnlen (_in_ const XUCHAR *source, _in_ XUSHORT maxlen)
{
	XDEBUG_DEFINE_FUNC(XSTRING_strnlen)
	XUSHORT len = 0;
	const XUCHAR *pSource=0;

	if ((source != 0) && (source[0] == X_DVB_UNICODE_CONTROL_CHAR))
	{
		pSource=source+1; /* skip DVB unicode control char */
		len = ((XUSHORT) XWCHAR_wcsnlen ((XWCHAR_T *)(pSource), maxlen));
	}
	else if ((source != 0) && (*source  == X_DVB_8859_EXT_CONTROL_CHAR))
	{
		pSource=source; 
		len = ((XUSHORT)  XWCHAR_DVB8859EXT_snlen ((XUCHAR *)(pSource), maxlen));

	}
	
	else 
	{
		/*
		!!! strlen in general should be replaced with a function such as this
		for the sake of robustness. Alternately should Assert an overrun. Can
		also be used by GetSetProp to allow a string field to not have to support
		memory for the extra null terminator. This affects the API so should be
		closed!!!
		*/
		/* Copy from tbl.c */
		len = ((XUSHORT) X_strnlen (source, maxlen));
	}

	return len;
}

/*===========================================================================*/
XUSHORT XSTRING_StrLenInBytes (_in_ const XUCHAR *source)
{
	XDEBUG_DEFINE_FUNC(XSTRING_StrLenInBytes)
	XUSHORT len = 0;

	if ((source != 0) && (source[0] == X_DVB_UNICODE_CONTROL_CHAR))
	{
		len = ((XUSHORT) XWCHAR_wcslen_bytes ((XUCHAR *)( source)));
	}
	
	else if ((source != 0) && (source[0]  == X_DVB_8859_EXT_CONTROL_CHAR))
		{
			len = ((XUSHORT) XWCHAR_DVB8859EXT_slen_bytes ((XUCHAR *)( source)));
		}
	else 
	{
		len = ((XUSHORT) strlen ((char *) source))*sizeof(char);
	}

    XDEBUG_LOW_REPORT_1(0u, "StrLen = %d \n", len );
	return len;
}

/*===========================================================================*/
XUSHORT XSTRING_StrNLenInBytes (_in_ const XUCHAR *source, _in_ XUSHORT maxlen)
{
	XDEBUG_DEFINE_FUNC(XSTRING_StrNLenInBytes)
	XUSHORT len = 0;

	if ((source != 0) && (source[0] == X_DVB_UNICODE_CONTROL_CHAR))
	{
		len = ((XUSHORT) XWCHAR_wcsnlen_bytes ((XUCHAR *) (source), maxlen));
	    XDEBUG_LOW_REPORT_2(0u, "StrnLen(UCD) = %d max %d\n", len, maxlen );
	}
	
	else if ((source != 0) && (source[0]  == X_DVB_8859_EXT_CONTROL_CHAR))
		{
			len = ((XUSHORT) XWCHAR_DVB8859EXT_snlen_bytes ((XUCHAR *) (source), maxlen));
			
			XDEBUG_LOW_REPORT_3(0u, "StrnLen(Baltic) = %d max %d source[0]:%d\n ", len, maxlen, source[0] );
			
	
		}
	else 
	{
		/*
		!!! strlen in general should be replaced with a function such as this
		for the sake of robustness. Alternately should Assert an overrun. Can
		also be used by GetSetProp to allow a string field to not have to support
		memory for the extra null terminator. This affects the API so should be
		closed!!!
		*/
		/* Copy from tbl.c */
		len = ((XUSHORT) X_strnlen (source, maxlen)) * sizeof(XUCHAR);
	    XDEBUG_LOW_REPORT_2(0u, "StrnLen(ASC) = %d max %d\n", len, maxlen );
	}

	return len;
}

/*===========================================================================*/
XLONG XSTRING_strcmp (_in_ const XUCHAR *source1, _in_ const XUCHAR *source2)
{
	XDEBUG_DEFINE_FUNC(XSTRING_strcmp)
	XLONG result;

	if ((source1 != 0) && (source2 != 0) &&
		((source1[0] == X_DVB_UNICODE_CONTROL_CHAR) ||
		(source2[0] == X_DVB_UNICODE_CONTROL_CHAR)) )
	{
		result = ((XLONG) XWCHAR_wcscmp ((XWCHAR_T *)(source1), (XWCHAR_T *)(source2)));
	}
	
	else if ((source1 != 0) && (source2 != 0) &&
			((source1[0] == X_DVB_8859_EXT_CONTROL_CHAR) ||
			(source2[0] == X_DVB_8859_EXT_CONTROL_CHAR)) )
		{
			result = ((XLONG) XWCHAR_DVB8859EXT_scmp ((XUCHAR *)(source1), (XUCHAR *)(source2)));
		}
	else
	{
		result = ((XLONG) strcmp ((char *)source1, (char *)source2));
	}

	return result;
}

/*===========================================================================*/
XLONG XSTRING_strncmp (_in_ const XUCHAR *source1, _in_ const XUCHAR *source2, _in_ XUSHORT maxlen)
{
	XDEBUG_DEFINE_FUNC(XSTRING_strncmp)
	XLONG result;

	if ((source1 != 0) && (source2 != 0) &&
		((source1[0] == X_DVB_UNICODE_CONTROL_CHAR) ||
		(source2[0] == X_DVB_UNICODE_CONTROL_CHAR)) )
	{
		if (source1[0] == source2[0])
		{
			/* both strs are DVB unicode */
			result = ((XLONG) XWCHAR_wcsncmp ((XWCHAR_T *)(source1), (XWCHAR_T *)(source2), maxlen));
		}
		else
		{
			/* TBD!!!! */
			result = (XULONG)(((XLONG)(*source1)) - ((XLONG)(*source2)));
		}
	}
	
	else if ((source1 != 0) && (source2 != 0) &&
			((source1[0] == X_DVB_8859_EXT_CONTROL_CHAR) ||
			(source2[0] == X_DVB_8859_EXT_CONTROL_CHAR)) )
		{
			if (source1[0] == source2[0])
			{
				/* both strs are DVB unicode */
				result = ((XLONG) XWCHAR_DVB8859EXT_sncmp ((XUCHAR *)(source1), (XUCHAR *)(source2), maxlen));
			}
			else
			{
				/* TBD!!!! */
				result = (XULONG)(((XLONG)(*source1)) - ((XLONG)(*source2)));
			}
	
		}
	else
	{
		result = ((XLONG) strncmp ((char *)source1, (char *)source2, maxlen));
	}

	return result;
}

/*===========================================================================*/
XLONG XSTRING_stricmp (_in_ const XUCHAR *source1, _in_ const XUCHAR *source2)
{
	XDEBUG_DEFINE_FUNC(XSTRING_stricmp)

	XUCHAR ch1, ch2;
	XLONG result;

	if ((source1 != 0) && (source2 != 0) &&
		((source1[0] == X_DVB_UNICODE_CONTROL_CHAR) ||
		(source2[0] == X_DVB_UNICODE_CONTROL_CHAR)) )
	{
		result = ((XLONG) XWCHAR_wcscmp ((XWCHAR_T *)(source1), (XWCHAR_T *)(source2)));
	}
	else
	{
		do 
		{
			ch1 = ((*source1 >= 'A') && (*source1 <= 'Z')) ? (*source1 + ('a' - 'A')) : *source1;
			ch2 = ((*source2 >= 'A') && (*source2 <= 'Z')) ? (*source2 + ('a' - 'A')) : *source2;
			source1++;
			source2++;
		}while ((ch1) && (ch1 == ch2));

		result = (XLONG)(ch1 - ch2);
	}
	return result;
}

/*===========================================================================*/
XUSHORT XSTRING_SizeofNull(_in_ const XUCHAR *source) 
{
	XDEBUG_DEFINE_FUNC(XSTRING_SizeofNull)
	XUSHORT len = 0;

	if ((source != 0) && (source[0] == X_DVB_UNICODE_CONTROL_CHAR))
	{
		len = sizeof(XWCHAR_T);
	}
	else
	{
		len = sizeof (XUCHAR);
	}

	return len;
}

/*===========================================================================*/
XSTATUS XSTRING_StringParser (_in_  XUCHAR  *str,
                              _in_  XUCHAR  separator,
                              _out_ XUCHAR  list_str [] [PARSED_STRING_SIZE],
                              _out_ XUSHORT *pNumWords)
{
	XDEBUG_DEFINE_FUNC(XSTRING_StringParser)

	int     len, i;
    XUSHORT count_words = 0;
    XUSHORT counter = 0;
    XBOOL   in_end = XTRUE;

    len = XSTRING_strlen (str);
    for (i = 0;i < len;i++) {
        if (str[i] == separator) {
            list_str [count_words][counter] = '\0';
            counter = 0;
            count_words++;
            in_end = XTRUE;
        }
        else {
            list_str [count_words][counter] = str[i];
            counter++;
            in_end = XFALSE;
        }
    }
    if (in_end == XFALSE) {
        list_str [count_words][counter] = '\0';
        count_words++;
    }
    *pNumWords = count_words;
    return X_OK;
}

/*-----------------------------------------------------------------------*/
PRVFUNC XUSHORT X_strnlen( _in_ const XUCHAR *str, _in_ XUSHORT maxlen )
/*
!!! strlen in general should be replaced with a function such as this
for the sake of robustness. Alternately should Assert an overrun. Can
also be used by GetSetProp to allow a string field to not have to support
memory for the extra null terminator. This affects the API so should be
closed!!!
COPY FROM XDB tbl.c
*/
{
	XUSHORT i=0;
	const XUCHAR *pSource=0;
	
	pSource=str;
	while (*pSource && i<maxlen) {
		i++;
		pSource++;
	}

	return (XUSHORT)(i);
}

#ifdef XSTRING_UNIT_TEST	
#include "ut_xstring.h"
static test_str Test[] = {
#include "ut_xstring_data.h"
};

PUBFUNC XSTATUS ut_xstring() 
{
	XDEBUG_DEFINE_FUNC(ut_xstring)
	XSTATUS stat = XSTATUS_OK;
	

	XUSHORT len = 0;
	XUCHAR str[256];
	XUSHORT i = 0;
	XLONG cmp=0;
	
	for (i=0;(Test[i].valid != -1); i++) 
	{
		XDEBUG_LOW_REPORT_1(0u, "==== Start %d ====\n",i);
		stat = XSTATUS_OK;

		len=  XSTRING_strlen (Test[i].str);
		XDEBUG_LOW_REPORT_3(0u, "%d. %d=%d.\n",i,Test[i].len,len);
		if (len != Test[i].len) {
			stat = XSTATUS_ERROR;
		}

		len = XSTRING_strnlen (Test[i].str, Test[i].maxlen);
		XDEBUG_LOW_REPORT_3(0u, "%d. %d=%d.\n",i,Test[i].nlen,len);
		if (len != Test[i].nlen) {
			stat = XSTATUS_ERROR;
		}
		
		len = XSTRING_StrLenInBytes(Test[i].str);
		XDEBUG_LOW_REPORT_3(0u, "%d. %d=%d.\n",i,Test[i].len_bytes,len);
		if (len != Test[i].len_bytes) {
			stat = XSTATUS_ERROR;
		}
		
		len = XSTRING_StrNLenInBytes(Test[i].str, Test[i].maxlen_bytes);
		XDEBUG_LOW_REPORT_3(0u, "%d. %d=%d.\n",i,Test[i].nlen_bytes,len);
		if (len != Test[i].nlen_bytes) {
			stat = XSTATUS_ERROR;
		}

		XSTRING_strcpy (str, Test[i].str);
		cmp = XSTRING_strcmp (Test[i].str, str);
		if (cmp != 0) {
			stat = XSTATUS_ERROR;
		}
	
		XDEBUG_LOW_REPORT_2(0u, "==== End %d, status %d ====\n",i, stat);
	}
	return stat;
}
#endif /* XSTRING_UNIT_TEST */
