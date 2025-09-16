#include "xutils_common.h"
#include "xwchar.h"
#include "xstring.h"

PUBFUNC XUSHORT XWCHAR_wcsnlen_bytes (_in_ XUCHAR *source, _in_ XUSHORT maxlen)
{
	//XDEBUG_DEFINE_FUNC(XWCHAR_wcsnlen_bytes)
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

   // XDEBUG_LOW_REPORT_2(0u, "UC StrnLen = %d max %d\n", len, maxlen );
	return (XUSHORT)(len);
}





PUBFUNC XUSHORT XWCHAR_DVB8859EXT_snlen_bytes (_in_ XUCHAR *source, _in_ XUSHORT maxlen)
{
	//XDEBUG_DEFINE_FUNC(XWCHAR_DVB8859EXT_snlen_bytes)
	XUSHORT len =1;
	XUSHORT null_len =0;
	XUSHORT count_null =0;
	XUSHORT wchar_size =0;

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

	//XDEBUG_LOW_REPORT_2 (0u, "UC StrnLen = %d max %d\n", len, maxlen );
	return (XUSHORT)(len);
}

