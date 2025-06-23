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
 *  Task/Module Name    :  com.nds.epg.videoguard
 *  File Name           :  Bmail.java
 *  Author              :  Dipankar Dey
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $Author:   dipankard  $Date:   Apr 30 2007 18:34:38  $
 *
 ******************************************************************************/

package com.nds.epg.videoguard;

import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;

/**
 * A Bmail is a textual message transmitted by the broadcaster to the STB via
 * the Subscriber Management System. A Bmail message has a title and body, and
 * could be sent in different languages. It can be displayed at specified
 * locations in the EPG screens.
 * <p>
 * Bmail interface has methods to obtain various information related to the
 * Bmail.
 * </p>
 * 
 * {@link com.nds.epg.videoguard.BMailManager#getBMailList(BmailFilter)} method
 * provides the list of bmails.The Bmail object is obtained from the
 * {@link com.nds.epg.videoguard.BmailList} interface.
 */
public interface Bmail {

	/**
	 * Returns a unique ID for identifying this bmail.
	 */
	public abstract int getBmailID();

	/**
	 * Returns the Title of this bmail
	 * 
	 * @return String containing the title.
	 * @throws BmailException
	 *             if unable to get Title.
	 */
	public abstract String getTitle() throws BmailException;

	/**
	 * Returns the Body of this bmail.
	 * 
	 * @return String containing the body of the message.
	 * @throws BmailException
	 *             if unable to find the bmail or read the body
	 */
	public abstract String getBody() throws BmailException;

	/**
	 * Returns the Language Type (character set) of a Bmail Header. To see the
	 * Language type please refer {@link com.nds.epg.appbase.DVBString}
	 * 
	 * @return integer specifying the character set of the title
	 */

	public int getTitleLangType();

	/**
	 * Returns the Language Type (character set) of a Bmail Body. To see the
	 * Language type please refer {@link com.nds.epg.appbase.DVBString}
	 * 
	 * @return integer specifying the character set of the body
	 */

	public int getBodyLangType();

	/**
	 * Returns the Body of this bmail as a byte Array. Requirement of this
	 * function came from when CASM sends the numeric value, and if that has
	 * zero integer in between it will be truncated in between while creating a
	 * string.So this API will give all the byte array as it is to JEPG so that
	 * they can perform the action.
	 * 
	 * @return byte array containing the message body.
	 * @throws BmailException
	 *             if the specified operation failed.
	 */

	public abstract byte[] getBodyAsByteArray() throws BmailException;

	/**
	 * Returns the bmail text as a byte Array. This API will give all the byte
	 * array as it is to JEPG including header so that they can perform the
	 * parsing.
	 * 
	 * @return byte[]raw data of the message
	 * @throws BmailException
	 *             if the operation failed.
	 */

	public abstract byte[] getRawData() throws BmailException;

	/**
	 * Returns the destination 1 ( could be of "A to Z" ) of this bmail. This is
	 * the same value as conveyed in the 1st byte of the bmail.
	 */
	public abstract char getDestination1();

	/**
	 * Returns the destination 2 ( could be of "A to Z" ) of this bmail. This is
	 * the same value as conveyed in the 2nd byte of the bmail. Mostly
	 * destination 1 & 2 are same.
	 */
	public abstract char getDestination2();

	/**
	 * Returns true if this bmail is urgent false otherwise.
	 */
	public abstract boolean isUrgent();

	/**
	 * Returns true if this bmail is deleteable by the viewer false otherwise.
	 */
	public abstract boolean isDeleteable();

	/**
	 * Returns true if this bmail is marked as read false otherwise.
	 */
	public abstract boolean isRead();

	/**
	 * Returns true if this bmail is unicode false otherwise.
	 */
	public abstract boolean isUnicode();

	/**
	 * Returns the transmission date of this bmail.
	 */
	public abstract int getTransmissionDate();

	/**
	 * Returns the expiration date of this bmail. This is the date at the end of
	 * which the bmail would be deleted automatically by the STB system.
	 */
	public abstract int getExpirationDate();

	/**
	 * Marks the specified mail as read. A successful call to this function
	 * would cause the bmailStatusChanged() method of the registered Bmail
	 * listener to be invoked.
	 * 
	 * @throws BmailException
	 *             if the operation failed.
	 */
	public abstract void markAsRead() throws BmailException;

	/**
	 * Deletes the specified mail.This command can only be executed when the
	 * bmail is deleteable. A successful call to this function would cause the
	 * bmailStatusChanged() method of the registered Bmail listener to be
	 * invoked.
	 * 
	 * @throws BmailException
	 *             if unable to delete the bmail.
	 */
	public abstract void delete() throws BmailException;

	/**
	 * Returns true if a Promo-bmail can be shown on the particular channel
	 * Number, else false. This function ALWAYS returns true if a Non-Promo
	 * Bmail is sent to this channel number.
	 * 
	 * @param channelNum
	 *            -channel Number of the service
	 * @return Returns true if a Promo-bmail can be shown on the particular
	 *         channel Number, else false
	 * 
	 */
	public abstract boolean canBeShown(int channelNum);

	/**
	 * Returns true if a Promo-bmail can be shown on the particular Locator,
	 * else false. This function ALWAYS returns true if a Non-Promo Bmail is
	 * sent to the serviceRef from this locator.
	 * 
	 * @param locator
	 *            of the service
	 * @return Returns true if a Promo-bmail can be shown on the particular
	 *         Locator
	 * @throws InvalidLocatorException
	 *             if locator is not valid
	 */
	public abstract boolean canBeShown(Locator locator)
			throws InvalidLocatorException;
}
