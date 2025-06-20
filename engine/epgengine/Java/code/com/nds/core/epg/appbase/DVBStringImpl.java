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
 *  Task/Module Name    :  com.nds.core.epg.si.event							*
 *  File Name           :  DVBString.java               						*
 *  Author              :  Rajesh Jain                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with String and Language type of that String          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   rajeshj  $$Date:   Jan 30 2008 23:11:48  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.appbase;

import com.nds.epg.appbase.DVBString;

/**
 * <p>
 * <code>DVBStringImpl</code> is an implementation class.
 * </p>
 * 
 * <p>
 * <code>DVBStringImpl</code>Implements the <code>DVBString</code>interface .
 * </p>
 */


public class DVBStringImpl implements DVBString{

	/*Gives the String to application */
	private String dvbString;

	/*Gives the DVB short service name */
	private String dvbShortString;

	/*Gives the DVB long service name */
	private String dvbLongString;

	/*dvb character set gives the character set of the string*/
	private int dvbCharacterSet;

	public DVBStringImpl()
	{
		this.dvbString = null;
        this.dvbShortString = null;
        this.dvbLongString = null;
		this.dvbCharacterSet =0;
	}

	public DVBStringImpl(final byte[] byteArr,final int charSet)
	{
		try{
			this.dvbString = new String(byteArr,"DVB");
		}catch(Exception e){
		/*
		  *This exception will never come in this case as we are passing "DVB"
		  *which is supported encoding type, but it's required for java compilation
		  */
		}
		this.dvbCharacterSet = charSet;
	}
	
	public DVBStringImpl(final String str,final int charSet)
	{
		this.dvbString = new String(str);
		this.dvbCharacterSet = charSet;		
	}
	
	public String getString()
	{
		return this.dvbString;
	}

	public int getDVBCharacterSet()
	{
		return this.dvbCharacterSet;
	}

    public String toShortString() {
    	final StringBuffer shortStrBuffer = new StringBuffer();
		int startIndex = 0;
		int endIndex = 0;

		if (this.dvbShortString != null)
			return this.dvbShortString;

		if (dvbString != null) {
			while (((startIndex = dvbString.indexOf(0x0086, startIndex)) >= 0)
			    || ((startIndex = dvbString.indexOf(0xE086, startIndex)) >= 0)) {
				if (((endIndex = dvbString.indexOf(0x0087, startIndex)) >= 0)
				    || ((endIndex = dvbString.indexOf(0xE087, startIndex)) >= 0)) {
					shortStrBuffer.append(dvbString.substring(startIndex + 1,
							endIndex));
					startIndex = endIndex + 1;
				} else {
					break;
				}
			}
			if (shortStrBuffer.length() != 0)
				this.dvbShortString = shortStrBuffer.toString();
		}
		return this.dvbShortString;
	}

	public String toLongString() {
		final StringBuffer longStrBuffer = new StringBuffer();
		char character;
		int startIndex = 0;

		if (this.dvbLongString != null)
			return this.dvbLongString;

		if (dvbString != null) {
			while (startIndex < dvbString.length()) {
				character = dvbString.charAt(startIndex);

				if (character != 0x0086 && character != 0x0087 && character != 0xE086 && character != 0xE087) {
					character = dvbString.charAt(startIndex);
					longStrBuffer.append(character);
				}
				++startIndex;
			}
			this.dvbLongString = longStrBuffer.toString();
		}
		return this.dvbLongString;
	}
}

