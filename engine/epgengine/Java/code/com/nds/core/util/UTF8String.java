/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Java Platform
*  Task/Module Name    :  UTF8String : UTF8 routines
*  File Name           :  UTF8String.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   Couls  $$Date:   28 Mar 2002 16:05:26  $
*
******************************************************************************/

package com.nds.core.util;

/**
 * A variant of java.lang.String which uses UTF8 encoded data.
 *
 */

public final 
class UTF8String
{ 
	private static native
	boolean utf8ToUcs2( byte[] utf8Data, int utf8Len, StringBuffer dest, Integer destLen);

	private
	int	utf8Len;

	private
	byte[] utf8Data;

	public 
	UTF8String()
	{
		utf8Len = 0;
		utf8Data = null;
	}

	/**
	 * Create a UTF8 String from the byte array given.
	 *
	 * @param
	 *        array    byte array that contains the data.
	 *        len      length of the array to convert.
	 */
	public 
	UTF8String( byte[] array, int len )
	{
		utf8Len = len;
		utf8Data = array;
	}

	/**
	 * Return a Java UCS2 String object for this UTF8 String.
	 *
	 * @return    string specifying the UCS2 string.
	 */
	public
	String toString()
	{
		String rc = null;
		final Integer len = new Integer(0);
		if ( utf8ToUcs2( utf8Data, utf8Len, null, len ) == true )
		{
			final StringBuffer stringBuffer = new StringBuffer( len.intValue() + 1 );
			if ( stringBuffer != null )
			{
				utf8ToUcs2( utf8Data, utf8Len, stringBuffer, len );
				rc = stringBuffer.toString();
			}
		}

		return rc;
	}

	/**
	 * Get the length in characters
	 *
	 * @return    length of UTF8 string.
	 */
	public
	int length()
	{
		int rc = -1;
		final Integer len = new Integer(0);
		if ( utf8ToUcs2( utf8Data, utf8Len, null, len ) == true )
		{
			rc = len.intValue();
		}
		return rc;
	}

};

