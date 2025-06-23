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
*  Task/Module Name    :  com.nds.core.BiDi object implementation
*  File Name           :  BiDi.java
*  Author              :  James Wilson
*  Originated          :  James Wilson
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   amitavam  $$Date:   Apr 17 2006 16:22:12  $
*
******************************************************************************/

package com.nds.core.text;

/**
A class to allow processing of Bi-directional text. For use with Hebrew and Arabic string processing
*/

public class BiDi {

    private static final int DVB_ARABIC = 2;
    private static final int DVB_HEBREW = 4;

	private static native void natSetAutoReverse(boolean setVar);
	private static native boolean natGetAutoReverse();

    private static native String nat_reverse(int DVB_charset, String src);

    private static native int nat_determineDVBCharacterSet (String s);

    /**
	 *
	 * @return true if this string requires BiDi analysis
     */
    public static boolean requiresAnalysis(String string)
    {
    	final int charset = nat_determineDVBCharacterSet (string);
        /* Arabic strings are reversed internally when drawText is called.*/
        if (charset == DVB_HEBREW)
        {
            return true;
        }
        else
        {
            return false;
        }
    }

    /**
    Perform BiDi analysis on the given string
    @param source The string to perform BiDi analysis on
    @return A new string that is the result of the BiDi analysis
    @throws UnsupportedEncodingException if the string does not require BiDi
            analysis or is not supported by the BiDi implementation
    */
    public static String reverse(String source) throws java.io.UnsupportedEncodingException
    {
    	final int charset = nat_determineDVBCharacterSet (source);
        /* Arabic strings are reversed internally when drawText is called.*/
        if (charset == DVB_HEBREW)
        {
            return nat_reverse(charset, source);
        }
        else
        {
            throw new java.io.UnsupportedEncodingException();
        }
    }

    private static native String nat_shape(int DVB_charset, String src);

    /**
    Currently un-implemented. Make public when implemented
    */
    private static String shape(String source) throws java.io.UnsupportedEncodingException
    {
    	final int charset = nat_determineDVBCharacterSet (source);
        if (charset == DVB_ARABIC)
        {
            return nat_shape(charset, source);
        }
        else
        {
            throw new java.io.UnsupportedEncodingException();
        }
    }
	
    /**
		Method to set the variable for automatic reversal
		@param enable Accepts boolean value; set true to enable and false to disable auto reversal.
    */
	public static void setAutoReverse(boolean enable)
	{
		natSetAutoReverse(enable);
	}

    /**
		Method to get the status whether automatic reversal is enabled or not
		@return A boolean value; true if auto reversal is enabled, otherwise returns false.
    */
	public static boolean getAutoReverse()
	{
		return natGetAutoReverse();
	}


}
