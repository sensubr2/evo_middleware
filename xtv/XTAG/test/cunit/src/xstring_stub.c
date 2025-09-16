#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

/* project include files */
#include "xutils_common.h"
#include "xstring.h"
/*Unicode*/
#include "xwchar.h"


PRVFUNC XUSHORT X_strnlen1( _in_ const XUCHAR *str, _in_ XUSHORT maxlen );
PUBFUNC XSTATUS TYPE2STR_XtimeDate (XTIME time, XSTRING str);
XSTATUS XSTRING_StringParser (_in_  XUCHAR  *str,
                              _in_  XUCHAR  separator,
                              _out_ XUCHAR  list_str [] [PARSED_STRING_SIZE],
                              _out_ XUSHORT *pNumWords);
XSTATUS CreateManualCrid (char *str); 

XUSHORT XSTRING_SizeofNull(_in_ const XUCHAR *source) 
{
	//XDEBUG_DEFINE_FUNC(XSTRING_SizeofNull)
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

XUSHORT XSTRING_StrNLenInBytes (_in_ const XUCHAR *source, _in_ XUSHORT maxlen)
{
	//XDEBUG_DEFINE_FUNC(XSTRING_StrNLenInBytes)
	XUSHORT len = 0;

	if ((source != 0) && (source[0] == X_DVB_UNICODE_CONTROL_CHAR))
	{
		len = ((XUSHORT) XWCHAR_wcsnlen_bytes ((XUCHAR *) (source), maxlen));
	   // XDEBUG_LOW_REPORT_2(0u, "StrnLen(UCD) = %d max %d\n", len, maxlen );
	}
	
	else if ((source != 0) && (source[0]  == X_DVB_8859_EXT_CONTROL_CHAR))
		{
			len = ((XUSHORT) XWCHAR_DVB8859EXT_snlen_bytes ((XUCHAR *) (source), maxlen));
			
			//XDEBUG_LOW_REPORT_3(0u, "StrnLen(Baltic) = %d max %d source[0]:%d\n ", len, maxlen, source[0] );
			
	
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
		len = ((XUSHORT) X_strnlen1 (source, maxlen)) * sizeof(XUCHAR);
	   // XDEBUG_LOW_REPORT_2(0u, "StrnLen(ASC) = %d max %d\n", len, maxlen );
	}

	return len;
}




PRVFUNC XUSHORT X_strnlen1( _in_ const XUCHAR *str, _in_ XUSHORT maxlen )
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

XSTATUS XSTRING_StringParser (_in_  XUCHAR  *str,
                              _in_  XUCHAR  separator,
                              _out_ XUCHAR  list_str [] [PARSED_STRING_SIZE],
                              _out_ XUSHORT *pNumWords)
{
	int     len, i;
    XUSHORT count_words = 0;
    XUSHORT counter = 0;
    XBOOL   in_end = XTRUE;

    len = strlen(str);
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

PUBFUNC XSTATUS TYPE2STR_XtimeDate (XTIME time, XSTRING str){
	return X_OK;

}


XSTATUS CreateManualCrid (char *str) {
	time_t t = time(NULL);
	XTIME tv;
	struct tm tm;
	XSTATUS stat = X_OK;

	stat = GMS_TIME_GetCurrent((XTIME *)&tv);
	if(stat == X_OK) {
		t = tv.time;

		tm = *localtime(&t);
			
		strcpy(str,"CRID:///MANUAL/007000560001/EVERYDAY/");
		str[strlen(str)] = '\0';
		
		sprintf(&str[strlen(str)],"%02d",tm.tm_mon + 1);
		//sprintf(&str[strlen(str)],"%02d",3);
		str[strlen(str)] = '\0';

		sprintf(&str[strlen(str)],"%02d/",tm.tm_mday);
		//sprintf(&str[strlen(str)],"%02d/",9);
		str[strlen(str)] = '\0';

		sprintf(&str[strlen(str)],"%02d",tm.tm_hour);
		str[strlen(str)] = '\0';

		sprintf(&str[strlen(str)],"%02d/",tm.tm_min);
		str[strlen(str)] = '\0';

		strcpy(&str[strlen(str)],"0010");
		str[strlen(str)] = '\0';
	}
	return stat;
}
