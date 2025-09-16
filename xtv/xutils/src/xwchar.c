/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: <TBD>

  	Project:		XTV
	Module:			<TBD>
    File:			<TBD>
    Author:			<TBD>

  Description: <TBD>.
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xutils_common.h"
#include "xwchar.h"
#include "xstring.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("XWCHAR", XUTL)


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* version string_for WHAT.COM */


/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/* Internal routines */


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/* API function's bodies */

#ifndef XTVSER_CONFIG_HAVE_WCHAR_H
/*===========================================================================*/
PUBFUNC XUSHORT XWCHAR_wcslen (_in_ XWCHAR_T *str)
{
	XDEBUG_DEFINE_FUNC(XWCHAR_wcslen)
	XUSHORT len = 0;
	char *charstr = (char*)str;

	if (*charstr == X_DVB_UNICODE_CONTROL_CHAR)
		charstr ++;

	str = (XWCHAR_T*)charstr;

	while (str[len] != 0)
	{
		len++;
	}

	return len;
}

/*===========================================================================*/
PUBFUNC XUCHAR* XWCHAR_wcscpy (_out_ XWCHAR_T *target, _in_ XWCHAR_T *source)
{
	XDEBUG_DEFINE_FUNC(XWCHAR_wcscpy)
	XWCHAR_T *pTarget = target;
	XWCHAR_T *pSource = source;
	char *charstr1 = (char*)source;
	char *charstr2 = (char*)target;

	if (*charstr1 == X_DVB_UNICODE_CONTROL_CHAR)
		*charstr2 ++ = *charstr1++;
	pTarget = (XWCHAR_T*)charstr1;
	pSource = (XWCHAR_T*)charstr2;


	
	for (; (*target == *pSource); ++pSource, ++target);
	
	if (*charstr1 == X_DVB_UNICODE_CONTROL_CHAR)
	{
	XDEBUG_LOW_REPORT_1(0u, "Printing the sourcecharacter %s", pSource);
	XDEBUG_LOW_REPORT_1(0u, "Printing the targetcharacter %s", pTarget);
	}
	return (XUCHAR *)pTarget;
}

/*===========================================================================*/
PUBFUNC XLONG XWCHAR_wcscmp (_in_ XWCHAR_T *source1, _in_ XWCHAR_T *source2)
{
	XDEBUG_DEFINE_FUNC(XWCHAR_wcscmp)
	
	int i;

	i=0;
	while (source1[i] == source2[i])
	{
		if (source1[i] == 0)
			return 0;
/*		source1++;
		source2++;*/
		i++;
	}

/*	return (XLONG)((XULONG)(*source1) - (XULONG)(*source2));*/
	return (XLONG)((XULONG)(source1[i]) - (XULONG)(source2[i]));
	
}

/*===========================================================================*/
PUBFUNC XLONG XWCHAR_wcsncmp (_in_ XWCHAR_T *source1, _in_ XWCHAR_T *source2, _in_ XUSHORT maxlen)
{
	XDEBUG_DEFINE_FUNC(XWCHAR_wcsncmp)
	XUSHORT count = maxlen;

	while ((*source1) == (*source2) && count > 0)
	{
		if (*source1 == 0)
			return 0;
		source1++;
		source2++;
		count--;
	}
	
	return (XLONG)((XULONG)(*source1) - (XULONG)(*source2));
}

/*===========================================================================*/
PUBFUNC XLONG XWCHAR_wcsicmp (_in_ XWCHAR_T *source1, _in_ XWCHAR_T *source2)
{
	XDEBUG_DEFINE_FUNC(XWCHAR_wcsicmp)
	XWCHAR_T wch1, wch2;

	do 
	{
		wch1 = ((*source1 >= 'A') && (*source1 <= 'Z')) ? (*source1 + ('a' - 'A')) : *source1;
		wch2 = ((*source2 >= 'A') && (*source2 <= 'Z')) ? (*source2 + ('a' - 'A')) : *source2;
		source1++;
		source2++;
	}while ((wch1) && (wch1 == wch2));
	
	return (XLONG)((XULONG)wch1 - (XULONG)wch2);	
}

#endif /* XTVSER_CONFIG_HAVE_WCHAR_H */

/*===========================================================================*/
PUBFUNC XUSHORT XWCHAR_wcsnlen (_in_ XWCHAR_T *str, _in_ XUSHORT maxlen)
{
	XDEBUG_DEFINE_FUNC(XWCHAR_wcsnlen)
	XUSHORT len=0;
	char *charstr = (char*)str;

	if (*charstr == X_DVB_UNICODE_CONTROL_CHAR)
		charstr ++;
	str = (XWCHAR_T*)charstr;

	while ((str[len] != 0) && (len < maxlen)) 
	{
		len++;
	}

    XDEBUG_LOW_REPORT_2(0u, "UC WS StrnLen = %d max %d\n", len, maxlen );
	return (XUSHORT)(len);
}

/*===========================================================================*/
PUBFUNC XUSHORT XWCHAR_wcslen_bytes (_in_ XUCHAR *source)
{
	XDEBUG_DEFINE_FUNC(XWCHAR_wcslen_bytes)
	XUSHORT len =1;
	XUSHORT count_null =0;
	XUSHORT wchar_size =0;

	if (*source == X_DVB_UNICODE_CONTROL_CHAR)
		len = 1;
	else
		len = 0;

	wchar_size = sizeof(XWCHAR_T);
	while (count_null < wchar_size)
	{
		if ((source[len] == 0) && (source[len+1] == 0))
		{
			count_null+=2;
		} 
		else 
		{
			count_null = 0;
		}

		len++;
		len++;
	}
	
	len = len - count_null;

    XDEBUG_LOW_REPORT_1(0u, "UC StrnLen = %d max %d\n", len );
	return (XUSHORT)(len);

}

/*===========================================================================*/
PUBFUNC XUSHORT XWCHAR_wcsnlen_bytes (_in_ XUCHAR *source, _in_ XUSHORT maxlen)
{
	XDEBUG_DEFINE_FUNC(XWCHAR_wcsnlen_bytes)
	XUSHORT len =1;
	XUSHORT null_len =0;
	XUSHORT count_null =0;
	XUSHORT wchar_size =0;

	if (*source == X_DVB_UNICODE_CONTROL_CHAR)
		len = 1;
	else
		len = 0;

	wchar_size = sizeof(XWCHAR_T);
	while ((len < maxlen) && (count_null < wchar_size))
	{
		if ((source[len] == 0) && (source[len+1] == 0))
		{
			count_null +=2;
		} 
		else 
		{
			count_null = 0;
		}

		len+=2;
	}

	/* there is a problem in definition of the function:
		if maxlen is exactly after the first null byte, 
		then we need to check the second byte, in order not to 
		get len that includes one null byte. */
	if (count_null == wchar_size)
		len = len - count_null;
	else if (count_null > 0) /* the last byte was 0 */
	{
		null_len = len ;
		while ((count_null < wchar_size) && (source[null_len] == 0))
		{
			count_null++;
			null_len++;
		}
		if (count_null == wchar_size)
		{
			len = null_len - count_null;
		}
	}	 

    XDEBUG_LOW_REPORT_2(0u, "UC StrnLen = %d max %d\n", len, maxlen );
	return (XUSHORT)(len);
}

/*===========================================================================*/
PUBFUNC XUSHORT XWCHAR_DVB8859EXT_slen (_in_ XUCHAR *str)
{
	XDEBUG_DEFINE_FUNC(XWCHAR_DVB8859EXT_slen)
	XUSHORT len = 0;
	char *charstr = (char*)str;

	if  (*charstr == X_DVB_8859_EXT_CONTROL_CHAR)
	{
		//Ignoring the first three controll characters
		charstr = &charstr[len+3];
	}	
	
	str = (XUCHAR*)charstr;

	while (str[len] != 0)
	{
		len++;
	}

	return len;
}

/*===========================================================================*/
PUBFUNC XUCHAR* XWCHAR_DVB8859EXT_scpy (_out_ XUCHAR *target, _in_ XUCHAR *source)
{
	XDEBUG_DEFINE_FUNC(XWCHAR_DVB8859EXT_scpy)
	XUCHAR *pTarget = target;
	XUCHAR *pSource = source;
	char *charstr1 = (char*)source;
	char *charstr2 = (char*)target;
	
	if ((*charstr1 == X_DVB_8859_EXT_CONTROL_CHAR))
	{
		charstr2 [0] = charstr1[0];
		charstr2 [1] = charstr1[1];
		charstr2 [2] = charstr1[2];
		charstr1 = &charstr1 [3];
		charstr2 = &charstr2 [3];
	}	
	pTarget = (XUCHAR*)charstr1;
	pSource = (XUCHAR*)charstr2;

	for (; (*target = *pSource); ++pSource, ++target);
	
	if ((*charstr1 == X_DVB_8859_EXT_CONTROL_CHAR))
	{
		XDEBUG_LOW_REPORT_1(0u, "Printing the sourcecharacter %s", pSource);
		XDEBUG_LOW_REPORT_1(0u, "Printing the targetcharacter %s", pTarget);
	}
	return (XUCHAR *)pTarget;
}

/*===========================================================================*/
PUBFUNC XLONG XWCHAR_DVB8859EXT_scmp (_in_ XUCHAR *source1, _in_ XUCHAR *source2)
{
	XDEBUG_DEFINE_FUNC(XWCHAR_DVB8859EXT_scmp)
	
	int i=0;
	
	//Ignoring the first three controll characters
		i+=3;
	while (source1[i] == source2[i])
	{
		if (source1[i] == 0)
			return 0;
/*		source1++;
		source2++;*/
		i++;
	}

/*	return (XLONG)((XULONG)(*source1) - (XULONG)(*source2));*/
	return (XLONG)((XULONG)(source1[i]) - (XULONG)(source2[i]));
	
}

/*===========================================================================*/
PUBFUNC XLONG XWCHAR_DVB8859EXT_sncmp (_in_ XUCHAR *source1, _in_ XUCHAR *source2, _in_ XUCHAR maxlen)
{
	XDEBUG_DEFINE_FUNC(XWCHAR_DVB8859EXT_sncmp)
	XUSHORT count = maxlen;
	int i=0;

	//Ignoring the first three controll characters
	i+=3;
	
	while ((source1[i]) == (source2[i]) && count > 0)
	{
		if (source1[i] == 0)
			return 0;
		i++;
		count--;
	}
	
	return (XLONG)((XULONG)(source1[i]) - (XULONG)(source2[i]));
}

/*===========================================================================*/
PUBFUNC XUSHORT XWCHAR_DVB8859EXT_snlen (_in_ XUCHAR *str, _in_ XUSHORT maxlen)
{
	XDEBUG_DEFINE_FUNC(XWCHAR_DVB8859EXT_snlen)
	XUSHORT len=0;
	char *charstr = (char*)str;

	if  (*charstr  == X_DVB_8859_EXT_CONTROL_CHAR)
	{
		//Ignoring the first three controll characters
		charstr = &charstr[3];
	}

	str = (XUCHAR*)charstr;

	while ((str[len] != 0) && (len < maxlen)) 
	{
		len++;
	}

	XDEBUG_LOW_REPORT_2 (0u, "UC WS StrnLen = %d max %d\n", len, maxlen );
	
	return (XUSHORT)(len);
}

/*===========================================================================*/
PUBFUNC XUSHORT XWCHAR_DVB8859EXT_slen_bytes (_in_ XUCHAR *source)
{
	XDEBUG_DEFINE_FUNC(XWCHAR_DVB8859EXT_slen_bytes)
	XUSHORT len =1;

	if  (*source  == X_DVB_8859_EXT_CONTROL_CHAR) 
	{
		len = 3;
	}	
	else
	{
		len = 0;
	}	

    	while (source[len] != '\0')
         len=len+1;
	
       XDEBUG_LOW_REPORT_1 (0u, "UC StrnLen = %d max %d\n", len );
	return (XUSHORT)(len);

}

/*===========================================================================*/
PUBFUNC XUSHORT XWCHAR_DVB8859EXT_snlen_bytes (_in_ XUCHAR *source, _in_ XUSHORT maxlen)
{
	XDEBUG_DEFINE_FUNC(XWCHAR_DVB8859EXT_snlen_bytes)
	XUSHORT len =1;
	

	if  (*source  == X_DVB_8859_EXT_CONTROL_CHAR) 
	{
		len = 3;
	}	
	else
	{
		len = 0;
	}	

    	while ((source[len] != '\0') && (len < maxlen) )
         len=len+1;

	XDEBUG_LOW_REPORT_2 (0u, "UC StrnLen = %d max %d\n", len, maxlen );
	return (XUSHORT)(len);
}



