/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.videoguard
 *  File Name           :  BmailImpl.java
 *  Author              :  Dipankar Dey
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.1  $Author:   dipankard  $Date:   May 24 2006 10:28:02  $
 *
 ******************************************************************************/

//[FEATURE_BMAIL_START]//
package com.nds.core.epg.videoguard;

import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.videoguard.Bmail;
import com.nds.epg.videoguard.BmailException;

/**
 * Implementation class of the Bmail interface and provides the behaviour of
 * Bmail
 */
public class BmailImpl implements Bmail {

	/*
	 * The id of this Bmail.
	 */
	private int bmailId;

	/*
	 * The Transmission date of this Bmail
	 */
	private int transmissionDate;

	/*
	 * The Expiration date of this Bmail
	 */
	private int expirationDate;

	/*
	 * Destination 1 of this Bmail
	 */
	private int dest1;

	/*
	 * Destination 2 of this Bmail
	 */
	private int dest2;

	/*
	 * Unicode flag of this Bmail
	 */
	private int isUnicode;

	/*
	 * Read flag of this Bmail
	 */
	private int isRead;

	/*
	 * Deletable flag of this Bmail
	 */
	private int isDeleteable;

	/*
	 * Urgent flag of this Bmail
	 */
	private int isUrgent;

	/**
	 * Constructor of Bmail object which takes bmail id as an argument and
	 * creates a Bmail object.
	 */
	public BmailImpl(final int bmailId) throws BmailException {
		this.bmailId = bmailId;
		if (natGetBmail(this) != JNI.OK) {
			throw new BmailException(BmailException.UNABLE_TO_GET_THE_BMAIL);
		}
	}

	/**
	 * @see Bmail for more information.
	 */
	public int getBmailID() {
		return bmailId;
	}

	/**
	 * @see Bmail for more information.
	 */
	public String getTitle() throws BmailException {
		final String title = natTitleText(bmailId);

		if (title == null) {
			throw new BmailException(BmailException.UNABLE_TO_GET_THE_TITLE);
		}

		return title;
	}

	/**
	 * @see Bmail for more information.
	 */
	public String getBody() throws BmailException {
		final String body = natBodyText(bmailId);

		if (body == null) {
			throw new BmailException(BmailException.UNABLE_TO_GET_THE_BODY);
		}

		return body;
	}


	/**
		 * @see Bmail for more information.
		 */
		public byte[] getBodyAsByteArray() throws BmailException {
		
			final byte[] body = natGetBmailbodyTextAsByteArray(bmailId);
	
			if (body == null) {
				throw new BmailException(BmailException.UNABLE_TO_GET_THE_BODY);
			}
	
			return body;
		}
		/**
		 * @see Bmail for more information.
		 */
		public byte[] getRawData() throws BmailException {
		
			final byte[] rawData = natRawDataText(bmailId);
	
			if (rawData == null) {
				throw new BmailException(BmailException.UNABLE_TO_GET_THE_RAW_DATA);
			}
	
			return rawData;
		}

		/**
	 * @see Bmail for more information.
	 */
		public int getBodyLangType()
		{
			final int Charaset_type = natBodyTextCharSet(bmailId);
		
			return Charaset_type;
		}

		/**
	 * @see Bmail for more information.
	 */	
		public int getTitleLangType()
		{
			final int Charaset_type = natTitleTextCharSet(bmailId);
		
			return Charaset_type;
		}
		

	/**
	 * @see Bmail for more information.
	 */
	public char getDestination1() {
		return (char) dest1;
	}

	/**
	 * @see Bmail for more information.
	 */
	public char getDestination2() {
		return (char) dest2;
	}

	/**
	 * @see Bmail for more information.
	 */
	public boolean isUrgent() {
		return (isUrgent == 1);
	}

	/**
	 * @see Bmail for more information.
	 */
	public boolean isDeleteable() {
		return (isDeleteable == 1);
	}

	/**
	 * @see Bmail for more information.
	 */
	public boolean isRead() {
		return (isRead == 1);
	}

	/**
	 * @see Bmail for more information.
	 */
	public boolean isUnicode() {
		return (isUnicode == 1);
	}

	/**
	 * @see Bmail for more information.
	 */
	public int getTransmissionDate() {
		return transmissionDate;
	}

	/**
	 * @see Bmail for more information.
	 */
	public int getExpirationDate() {
		return expirationDate;
	}

	/**
	 * @see Bmail for more information.
	 */
	public void markAsRead() throws BmailException {
		final int ret = natMarkAsRead(bmailId);

		if (ret != JNI.OK) {
			throw new BmailException(BmailException.UNABLE_TO_MARK_AS_READ);
		}
	}

	/**
	 * @see Bmail for more information.
	 */
	public void delete() throws BmailException {
		final int ret = natDelete(bmailId);

		if (ret != JNI.OK) {
			throw new BmailException(BmailException.UNABLE_TO_DELETE);
		}
	}

	/**
	 * @see Bmail for more information.
	 */
	public boolean canBeShown(final int channelNum) {
		return (natCanBeShownOnChannelNum(bmailId, channelNum) == JNI.OK);
	}

	/**
	 * @see Bmail for more information.
	 */
	public boolean canBeShown(final Locator locator) throws InvalidLocatorException {
		return (natCanBeShownOnService(bmailId, locator) == JNI.OK);
	}

	/** **************** NATIVE FUNCTIONS ***************** */

	/**
	 * Populates the Bmail object's properties
	 * 
	 * @param bmail
	 *            --- Bmail object reference
	 * @return --- true if this method successfuly populates the Bmail object,
	 *         false otherwise.
	 */
	private native  static int natGetBmail(BmailImpl bmail);

	/**
	 * Gets the title of the Bmail with the id specified.
	 * 
	 * @param bmailId
	 * @return --- The title as an String object
	 */
	private native  static String natTitleText(int bmailId);

	/**
	 * Gets the body of the Bmail with the id specified.
	 * 
	 * @param bmailId
	 * @return --- The body as an String object
	 */
	private native  static String natBodyText(int bmailId);

	
	/**
	 * Gets the body of the Bmail with the id specified as Byte array.
	 * 
	 * @param bmailId
	 * @return --- The body as an byte array object
	 */

	private native  static byte[] natGetBmailbodyTextAsByteArray(int bmailId);

/**
	 * Gets the Bmail text with the id specified as Byte array.
	 * 
	 * @param bmailId
	 * @return --- The text as an byte array object
	 */

	private native static byte[] natRawDataText(int bmailId);
	/**
	 * This method marked the Bmail with the id specified as a read.
	 * 
	 * @param bmailId
	 * @return --- JNI.OK if successfuly marked JNI.ERROR otherwise
	 */
	private static  native int natMarkAsRead(int bmailId);

	/**
	 * This method delete the Bmail with the id specified.
	 * 
	 * @param bmailId
	 * @return --- JNI.OK if successfuly deletes JNI.ERROR otherwise
	 */
	private static  native int natDelete(int bmailId);

	/**
	 * This method will tell if this Bmail can be shown on this specified
	 * channel number or not.
	 * 
	 * @param bmailId
	 * @param channelNum
	 * @return JNI.OK/JNI.ERROR
	 */
	private static  native int natCanBeShownOnChannelNum(
			int bmailId, int channelNum);

	/**
	 * This method will tell if this Bmail can be shown on this specified
	 * service locator or not.
	 * 
	 * @param bmailId
	 * @param locator
	 * @return JNI.OK/JNI.ERROR
	 */
	private static  native int natCanBeShownOnService(int bmailId,
			Locator locator);

	/**
	 * This method will return language type of the specified Bmail Body.
	 * 
	 * @param bmailId
	 * @return Language Type
	 */
	private static  native int natBodyTextCharSet(int bmailId);

	/**
	 * This method will return language type of the specified Bmail Title.
	 * 
	 * @param bmailId
	 * @return Language Type
	 */
	private static  native int natTitleTextCharSet(int bmailId);
	
	
}
//[FEATURE_BMAIL_END]//
