/* ***************************************************************************
 *  Copyright (c) 2006  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.AppBase
 *  File Name           :  DVBStringUtil.java
 *  Author              :  Ramaraj Bijur
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.1  $$Author:   raghug  $$Date:   Apr 26 2006 18:35:36  $
 *
 ******************************************************************************/

package com.nds.epg.appbase;

import com.nds.core.epg.appbase.DVBStringUtilImpl;

/**
 * The <code>DVBStringUtil</code> provides String utility methods, that the
 * application can use to perform conversions between native byte arrays and DVB
 * Strings.
 * 
 */
public abstract class DVBStringUtil {

	/**
	 * Converts a byte array to DVB String
	 * 
	 * @param dvbByteArray
	 *            the raw byte array
	 * @return String which is converted from the byte array
	 * @throws InvalidParameterException
	 *             if the byte array is invalid
	 * @throws InvalidDVBStringException
	 *             if the conversion failed
	 */
	public static String DVBByteArrayToString(byte[] dvbByteArray)
			throws InvalidParameterException, InvalidDVBStringException {
		return DVBStringUtilImpl.convertByteArrayToString(dvbByteArray);
	}

	/**
	 * Converts a DVB String to a raw byte array
	 * 
	 * @param dvbString
	 *            the DVB String that is to be converted
	 * @return byte array that is converted from the String
	 * @throws InvalidParameterException
	 *             if the String is invalid
	 * @throws InvalidDVBStringException
	 *             if the conversion failed
	 */
	public static byte[] DVBStringToByteArray(String dvbString)
			throws InvalidParameterException, InvalidDVBStringException {
		return DVBStringUtilImpl.convertStringToByteArray(dvbString);
	}

	/**
	 * Converts a Unicode String to a DVB byte array
	 * 
	 * @param UnicodeString
	 *            the UNI code String that is to be converted
	 * @param encodingType
	 *            the DVB string language/encoding type. Parameter should be
	 *            one of DVBLanguageType: example :
	 *            {@link DVBLanguageType#DVB_CHARSET_HEBREW}.
	 * @return byte array that is converted from the String
	 * @throws InvalidParameterException
	 *             if the String is invalid
	 * @throws InvalidDVBStringException
	 *             if the conversion failed
	 */
	public static byte[] DVBByteArrayFromUNICodeString(String uniCodeString,
			byte encodingType) throws InvalidParameterException,
			InvalidDVBStringException {
		return DVBStringUtilImpl.convertUNICodeStringToDVBByteArray(
				uniCodeString, encodingType);
	}
}
