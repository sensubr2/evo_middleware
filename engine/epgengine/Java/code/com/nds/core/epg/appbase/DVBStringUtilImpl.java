/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.epg.appbase								*
 *  File Name           :  DVBStringUtilImpl.java                              	*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with dvb string utiliy function   	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   ramarajb  $$Date:   Apr 13 2006 14:42:28  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.appbase;

import com.nds.epg.appbase.DVBStringUtil;
import com.nds.epg.appbase.InvalidDVBStringException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.DVBLanguageType;

public class DVBStringUtilImpl extends DVBStringUtil {

	public static String convertByteArrayToString(final byte[] dvbByteArray)
			throws InvalidParameterException, InvalidDVBStringException {

		return natGetDVBStringFromDVBByteArray(dvbByteArray);
	}

	public static byte[] convertStringToByteArray(final String dvbString)
			throws InvalidParameterException, InvalidDVBStringException {
		return natGetDVBByteArrayFromDVBString(dvbString);

	}

	public static byte[] convertUNICodeStringToDVBByteArray(
			final String uniCodeString,final byte encodingtype)
			throws InvalidParameterException, InvalidDVBStringException {

		if ((encodingtype < DVBLanguageType.DVB_CHARSET_ANSI)
				|| (encodingtype > DVBLanguageType.DVB_CHARSET_UTF8)) {
			throw new InvalidParameterException(0, "Invalid DVB Languaga Type ");
		}
		if (uniCodeString == null) {
			throw new InvalidParameterException(0, "NULL UNICODE STRING");
		}
		return natGetDVBByteArrayFromUNICodeString(uniCodeString, encodingtype);
	}

	 private static native String natGetDVBStringFromDVBByteArray(
			byte[] javaByteArray);

	 private static native byte[] natGetDVBByteArrayFromDVBString(
			String javaString);

 	 private static native byte[] natGetDVBByteArrayFromUNICodeString(
			String javaString,byte encodingtype);

}
