/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  com.nds.core.TransientCookie  object implementation
*  File Name           :  TransientCookie .java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   wilsonj  $$Date:   Jan 03 2003 11:28:06  $
*
******************************************************************************/

package com.nds.core;
import java.io.UnsupportedEncodingException;
/**
 * This class provides simple direct access to the global, transient cookie
 * file within the STB.
 */

public final
class TransientCookie
{
    /*Don't remove these native calls though not used in code - required for maintaining
    compatibility for non-incremental fdr compiled against fdcon 2.4*/
    private native static int getCookieFile( byte[] array );
    private native static boolean setCookie( String cookie );
    /*Don't remove these native calls though not used in code - required for maintaining
    compatibility for non-incremental fdr compiled against fdcon 2.4*/

    /*New native calls to consider unicode*/
    private native static int getCookieFile_Unicode( byte[] array, boolean isUnicode);
    private native static boolean setCookie_Unicode( String cookie, boolean isUnicode );

	/**
	 * Attempt to set/reset the given cookie.
	 *
	 * @param	name		Name of the cookie.
	 * @param	value		Text value for the cookie.
	 *
	 * @return	<code>true</code> on success, <code>false</code> if the cookie file couldn't be written to.
	 */
	public static 
	boolean set( final String name, final String value )
	{
        boolean ret = false;

        String rc = searchCookie(name, false);
        if(rc != null)
        {
            ret = setCookie_Unicode(name+"="+value, false);
        }
        if( (rc == null) || ( (rc != null) && (ret == true)) )
        {
            rc = searchCookie(name, true);
            ret = setCookie_Unicode(name+"="+value, true);
        }
        return ret;
    }

	/** 
	 * Attempt to read a cookie's value.
	 *
	 * @param	name			Name of cookie to read.
	 * @param	defaultValue	Default value to return if the cookie does not exist.
	 */
	public static
	String get( final String name, final String defaultValue )
	{
        String rc = null;

        rc = searchCookie(name, false);

        if(rc == null)
        {
            rc = searchCookie(name, true);
        }
        if(rc == null)
        {
            rc = new String( defaultValue );
        }
        return rc;
    }

    private static String searchCookie(final String name, final boolean unicode)
    {
        String rc = null;
        final int s = getCookieFile_Unicode( null, unicode);
        if ( s != -1 )
        {
        	final byte[] a = new byte[ s + 1 ];
            getCookieFile_Unicode( a, unicode);
            String cookieFile = null;
            try
            {
                if(unicode == false)
                {
                    cookieFile = new String( a, 0, s );
                }
                else
                {
                    cookieFile = new String(a, 0, s, "UNICODE");
                }
            }
            catch(UnsupportedEncodingException e)
            {
                cookieFile = null;
            }
            if ( (cookieFile != null) && (cookieFile.length() > 0) )
            {
                /* Search for cookie string. The first cookie is not prefixed by "; " so a return of 0
                   whilst serching for name+"=" is OK. */

                int i = cookieFile.indexOf( name+"=" );

                if ( i != 0)
                {
                    i = cookieFile.indexOf( "; "+name+"=" );
                }

                if ( i != -1 )
                {
                    i = cookieFile.indexOf('=', i );
                    int j = cookieFile.indexOf( ';', i );
                    if ( j == -1 )
                    {
                        j = cookieFile.length()-1;
                    }
                    rc = cookieFile.substring( i+1, j );
                }
            }
        }
        return rc;
    }

}


