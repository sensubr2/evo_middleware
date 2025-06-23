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
*  Task/Module Name    :  iVideoGuard access (BMail)
*  File Name           :  IVGBMail.java
*  Author              :  Simon King
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   kings  $$Date:   Jun 26 2003 17:25:38  $
*
******************************************************************************/

package com.nds.core.iVideoGuard;
//[FEATURE_IVG_START]//

/**
 * <P>
 * The NDS VideoGuard CA system has the ability to store a number of mail
 * messages that originate from the broadcaster. These are known as "Bmail".
 * </P>
 * <I>BMail</I> is an iVideoGuard component that provides applications with the
 * following features:
 * <UL>
 * <LI>
 * <B>Query number of stored and unread Bmail messages</B><BR>
 * The interactive application can determine both the total number of stored
 * mail messages and the number of unread mail messages using the numTotal and
 * numUnread properties. The iVG Bmail component notifies the application each
 * time these numbers change using the iVGBmailListener.</LI>
 * <LI>
 * <B>Query if the Bmail is urgent</B><BR>
 * The interactive application can determine if the currently selected mail is
 * urgent or not using the isUrgent() method.</LI>
 * <LI>
 * <B>Read Bmail message</B><BR>
 * The interactive application may read header/body text, header/body character
 * set bytes and destionation bytes of the mail using the methods getHeader(),
 * getBody(), getHeaderCharacterset(), getBodyCharacterset() and
 * getDestinationbyte(n).</LI>
 * <LI>
 * <B>Mark Bmail message as read</B><BR>
 * When a message is considered by the interactive application to have been
 * read, it indicates this to the iVG Bmail component by calling the
 * markAsRead() method (causing the isRead property to return true).</LI>
 * <LI>
 * <B>Delete a Bmail message</B><BR>
 * The iVG Bmail component is responsible for the deletion of stored mail
 * messages. Mail message deletion may be initiated in the following ways:
 * <UL>
 * <LI>By an NDS Videoguard CA system message received from the broadcaster</LI>
 * <LI>By the NDS Videoguard CA component when the expiration date passes</LI>
 * <LI>By the interactive application following subscriber request by using the
 * deleteBmail() method.</LI>
 * </UL>
 * </LI>
 * <LI>
 * <B>Notification of change in Bmail status (e.g. new Bmail received)</B><BR>
 * Changes may occur to the stored set of Bmail messages due to over-the-air
 * reception of new messages and cancellations. If in the middle of reading
 * Bmail messages, the interactive application is notified that the status of
 * the Bmail messages have changed, the interactive application needs to read
 * the Bmail messages from the beginning (by querying the number of Bmail
 * messages and setting the index again). The interactive application is
 * informed of Bmail status change events by the iVGBmailListener.</LI>
 * <LI>
 * <B>Interactive application permission certificate</B><BR>
 * Access to the Bmails can be restricted only to authorised interactive
 * applications. The permission certificate is set by the
 * setCertificate(certificate_string) method.</LI>
 * </UL>
 * <BR>
 */
public final class IVGBMail {
	/********************************************************************************
	 * Implementation note : The layout of the private fields of this class are
	 * assumed by native code. If for any reason the order changes, also change
	 * the native code!!
	 *********************************************************************************/
	private byte[] currentCertificate;
	private String bmail_header;
	private String bmail_body;
	private int currentIndex;
	private int currentStatusHandle;
	private int numTotal;
	private int numUnread;
	private int emailId;
	private int totalTextLength;
	private int emailBroadcastType;
	private int language;
	private int characterCode;
	private int deletable;
	private int read;
	private int urgent;
	private int destination_1;
	private int destination_2;
	private int bmail_header_character_set;
	private int bmail_body_character_set;

	private native int ivgbmail_gettotals();

	private native int ivgbmail_setindex(int index);

	private native int ivgbmail_gettext(natBMailText text, int offset,
			int length);

	private native int ivgbmail_delete();

	private native int ivgbmail_markasread();

	private static native void natIvgBmailListenerFinalizer(
			iVGBmailEventHandler e);

	/****************** Start of Event Handler bits ****************************/

	private static native void setCallback(iVGBmailEventHandler e);

	static class iVGBmailEventHandler {
		// The event() method must be the first method in the class
		// to enable the magic callback functionality to work
		// DO NOT CHANGE - or die

		protected iVGBmailListener theListener = null;

		void event() {
			if (theListener != null) {
				theListener.statusChange();
			}
		}

		protected iVGBmailEventHandler(iVGBmailListener listener) {
			theListener = listener;
		}

		protected void finalize() {
			natIvgBmailListenerFinalizer(this);
		}
	}

	private static iVGBmailEventHandler bmeh = null;

	/**
	 * Register a listener for iVG Bmail Status Change events
	 * 
	 * @param listener
	 *            Event handler to receive status events.
	 */
	public static void setListener(iVGBmailListener listener) {
		if (listener == null) {
			com.nds.lang.Persistent.clearPersistent(bmeh);
			bmeh = null;
			setCallback(null);
		} else {
			if (bmeh == null) {
				bmeh = new iVGBmailEventHandler(listener);
				setCallback(bmeh);
				com.nds.lang.Persistent.setPersistent(bmeh);
			}
		}
	}

	// *************** End of event handler bits *******************

	public IVGBMail() {
		/* Initialise values */
		currentIndex = -1;
		currentCertificate = null;
		currentStatusHandle = -1;
		numTotal = 0;
		numUnread = 0;
		emailId = -1;
		totalTextLength = -1;
		destination_1 = -1;
		destination_2 = -1;
		urgent = -1;
		bmail_header_character_set = -1;
		bmail_header = null;
		bmail_body = null;
		bmail_body_character_set = -1;
	}

	/**
	 * Query whether currently selected bmail is urgent.
	 * 
	 * Currently selected B-Mail is set by {@link #setIndex(int)} or
	 * {@link #setIndexBySlotID(int)}.
	 * 
	 * @return true if bmail is of type urgent, else false.
	 * 
	 * @throws IVGActionFailedException
	 *             If an error occured.
	 */
	public boolean isUrgent() throws IVGActionFailedException {
		if (urgent == -1) {
			throw new IVGActionFailedException();
		}

		return (urgent == 1);
	}

	/**
	 * Query the destination byte of the currently selected bmail.
	 * 
	 * Represents EPG screen where to display the Bmail. Bmail consists of 2
	 * Destination bytes.
	 * 
	 * Currently selected B-Mail is set by {@link #setIndex(int)} or
	 * {@link #setIndexBySlotID(int)}.
	 * 
	 * @param n
	 *            Represents 'n'th byte. 'n' can be either 1 or 2.
	 * 
	 * @return 'n'th destination byte of the Bmail.
	 * 
	 * @throws IVGActionFailedException
	 *             If an error occured.
	 */
	public byte getDestinationbyte(int n) throws IVGActionFailedException,
			IllegalArgumentException {

		if (n == 1) {
			if (destination_1 == -1)
				throw new IVGActionFailedException();
			return ((byte) destination_1);
		} else if (n == 2) {
			if (destination_2 == -1)
				throw new IVGActionFailedException();
			return ((byte) destination_2);
		} else {
			throw new IllegalArgumentException(
					"There are only two destination bytes. Wrong value for n");
		}

	}

	/**
	 * Query Header characterset of the currently selected bmail.
	 * 
	 * DVB character set types are available in the class
	 * {@link com.nds.core.FontManager.FontDescription}.
	 * 
	 * Currently selected B-Mail is set by {@link #setIndex(int)} or
	 * {@link #setIndexBySlotID(int)}.
	 * 
	 * @return Header characterset if Header is of Unicode type, else returns 0
	 *         if Header is of ANSI type.
	 * 
	 * @throws IVGActionFailedException
	 *             If an error occured.
	 */
	public byte getHeaderCharacterset() throws IVGActionFailedException {
		if (bmail_header_character_set == -1) {
			throw new IVGActionFailedException();
		}

		return ((byte) bmail_header_character_set);
	}

	/**
	 * Query Body characterset of the currently selected bmail.
	 * 
	 * DVB character set types are available in the class
	 * {@link com.nds.core.FontManager.FontDescription}.
	 * 
	 * Currently selected B-Mail is set by {@link #setIndex(int)} or
	 * {@link #setIndexBySlotID(int)}.
	 * 
	 * @return Body characterset if Body is of Unicode type, else returns 0 if
	 *         Body is of ANSI type.
	 * 
	 * @throws IVGActionFailedException
	 *             If an error occured.
	 */
	public byte getBodyCharacterset() throws IVGActionFailedException {
		if (bmail_body_character_set == -1) {
			throw new IVGActionFailedException();
		}

		return ((byte) bmail_body_character_set);
	}

	/**
	 * Query Bmail header of the currently selected bmail.
	 * 
	 * Currently selected B-Mail is set by {@link #setIndex(int)} or
	 * {@link #setIndexBySlotID(int)}.
	 * 
	 * @return Bmail header text
	 * 
	 * @throws IVGActionFailedException
	 *             If an error occured.
	 */
	public String getHeader() throws IVGActionFailedException {
		if ((currentIndex == -1) || (totalTextLength == -1)) {
			throw new IVGActionFailedException();
		}

		if (bmail_header == null) {
			throw new IVGActionFailedException();
		}

		return (bmail_header);
	}

	/**
	 * Query Bmail body of the currently selected bmail.
	 * 
	 * Currently selected B-Mail is set by {@link #setIndex(int)} or
	 * {@link #setIndexBySlotID(int)}.
	 * 
	 * @return Bmail body text
	 * 
	 * @throws IVGActionFailedException
	 *             If an error occured.
	 */
	public String getBody() throws IVGActionFailedException {
		if ((currentIndex == -1) || (totalTextLength == -1)) {
			throw new IVGActionFailedException();
		}

		if (bmail_body == null) {
			throw new IVGActionFailedException();
		}

		return (bmail_body);
	}

	/**
	 * Query total number of B-Mails currently stored.
	 * 
	 * @return Total number of B-Mails
	 * 
	 * @throws IVGActionFailedException
	 *             If an error occured.
	 */
	public int numTotal() throws IVGActionFailedException {
		if (ivgbmail_gettotals() == -1) {
			throw new IVGActionFailedException();
		}

		/* numTotal will have been set to -1 in native if there was an error */

		return (numTotal);
	}

	/**
	 * Query number of unread B-Mails currently stored
	 * 
	 * @return Number of unread B-Mails
	 * 
	 * @throws IVGActionFailedException
	 *             If an error occured.
	 */
	public int numUnread() throws IVGActionFailedException {
		if (ivgbmail_gettotals() == -1) {
			throw new IVGActionFailedException();
		}

		/* numUnread will have been set to -1 in native if there was an error */

		return (numUnread);
	}

	/**
	 * Set the current B-Mail message index. Indicate which B-Mail should be
	 * used for future queries such as the {@link #getText(int, int)},
	 * {@link #isDeletable()} and {@link #isRead()}.
	 * 
	 * @param index
	 *            index position of B-Mail required
	 * 
	 * @throws IVGBMailException
	 *             If index out of bounds
	 * @throws IVGActionFailedException
	 *             If an unspecified error occured
	 */
	public void setIndex(int index) throws IVGActionFailedException,
			IVGBMailException {
		final int ret = ivgbmail_setindex(index);
		if (ret != 0) {
			if (ret == 1) {
				throw new IVGBMailException(ret);
			} else {
				throw new IVGActionFailedException();
			}
		}
	}

	/**
	 * Query index of currently selected B-Mail.
	 * 
	 * Currently selected B-Mail is set by {@link #setIndex(int)} or
	 * {@link #setIndexBySlotID(int)}.
	 * 
	 * @throws IVGActionFailedException
	 *             If an error occured
	 */
	public int index() throws IVGActionFailedException {
		if (currentIndex == -1) {
			throw new IVGActionFailedException();
		}

		return (currentIndex);
	}

	/**
	 * Set the current B-Mail message index based on the Slot Number provided.
	 * Indicates which B-Mail should be used for future queries such as the
	 * {@link #getText(int, int)}, {@link #isDeletable()} and {@link #isRead()}
	 * </code>.
	 * 
	 * @param slotID
	 *            Slot Number of B-Mail required
	 * 
	 * @throws IVGBMailException
	 *             If not found
	 * @throws IVGActionFailedException
	 *             If an unspecified error occured
	 */
	public void setIndexBySlotID(int slotID) throws IVGActionFailedException,
			IVGBMailException {
		int i;
		boolean bFound = false;

		for (i = 0; i < numTotal; i++) {
			switch (ivgbmail_setindex(i)) {
			case 0:
				if (slotID == emailBroadcastType) {
					bFound = true;
				}
				break;

			case 1:
				/* end of index list reached */
				throw new IVGBMailException(1);

			case -1:
				/* unknown access error */
				throw new IVGActionFailedException();

			default:
				break;
			}
			if (bFound) {
				break;
			} else {
				currentIndex = -1;
			}
		}
	}

	/**
	 * Query Slot ID of currently selected B-Mail.
	 * 
	 * Currently selected B-Mail is set by {@link #setIndex(int)} or
	 * {@link #setIndexBySlotID(int)}.
	 * 
	 * @throws IVGActionFailedException
	 *             If an error occured
	 */
	public int slotID() throws IVGActionFailedException {
		if (currentIndex == -1) {
			throw new IVGActionFailedException();
		}
		return (emailBroadcastType);
	}

	/**
	 * Query language code of currently selected B-Mail.
	 * 
	 * Currently selected B-Mail is set by {@link #setIndex(int)} or
	 * {@link #setIndexBySlotID(int)}.
	 * 
	 * @throws IVGActionFailedException
	 *             If an error occured
	 */
	public int language() throws IVGActionFailedException {
		if (currentIndex == -1) {
			throw new IVGActionFailedException();
		}

		return (language);
	}

	/**
	 * @deprecated use new methods {@link #getHeaderCharacterset()} and
	 *             {@link #getBodyCharacterset()}.
	 * 
	 *             Query character code of currently selected B-Mail.
	 * 
	 *             Currently selected B-Mail is set by {@link #setIndex(int)} or
	 *             {@link #setIndexBySlotID(int)}.
	 * 
	 * @throws IVGActionFailedException
	 *             If an error occured
	 */
	public int characterCode() throws IVGActionFailedException {
		if (currentIndex == -1) {
			throw new IVGActionFailedException();
		}

		return (characterCode);
	}

	/**
	 * Query ID of currently selected B-Mail.
	 * 
	 * Currently selected B-Mail is set by {@link #setIndex(int)} or
	 * {@link #setIndexBySlotID(int)}.
	 * 
	 * @throws IVGActionFailedException
	 *             If an error occured
	 */
	public int bmailId() throws IVGActionFailedException {
		if (currentIndex == -1) {
			throw new IVGActionFailedException();
		}

		return (emailId);
	}

	/**
	 * Query whether the currently selected B-Mail may be deleted by the user.
	 * 
	 * Currently selected B-Mail is set by {@link #setIndex(int)} or
	 * {@link #setIndexBySlotID(int)}.
	 * 
	 * @return true if can be deleted by the subscriber or false if not.
	 * 
	 * @throws IVGActionFailedException
	 *             If an error occured
	 */
	public boolean isDeletable() throws IVGActionFailedException {
		if (currentIndex == -1) {
			throw new IVGActionFailedException();
		}

		return ((deletable == 0 ? false : true));
	}

	/**
	 * Query whether the currently selected B-Mail has been marked as read.
	 * 
	 * Currently selected B-Mail is set by {@link #setIndex(int)} or
	 * {@link #setIndexBySlotID(int)}.
	 * 
	 * @return true if mail has been read or false if not.
	 * 
	 * @throws IVGActionFailedException
	 *             If an error occured
	 */
	public boolean isRead() throws IVGActionFailedException {
		if (currentIndex == -1) {
			throw new IVGActionFailedException();
		}

		return ((read == 0 ? false : true));
	}

	/**
	 * Query the text length of the currently selected B-Mail.
	 * 
	 * Currently selected B-Mail is set by {@link #setIndex(int)} or
	 * {@link #setIndexBySlotID(int)}.
	 * 
	 * @throws IVGActionFailedException
	 *             If an unspecified error occured
	 */
	public int length() throws IVGActionFailedException {
		if ((currentIndex == -1) || (totalTextLength == -1)) {
			throw new IVGActionFailedException();
		}

		return (totalTextLength);
	}

	/**
	 * Set the iVG B-Mail certificate via the provided string. The
	 * certificate_string dictates which functionality of iVG B-Mail the
	 * application is allowed to access.
	 * 
	 * @param certificate
	 *            String.
	 */
	public void setCertificate(String certificate) {
		currentCertificate = certificate.getBytes();
	}

	/**
	 * Set the iVG Bmail certificate via the provided byte array. The
	 * certificate_string dictates which functionality of iVG B-Mail the
	 * application is allowed to access.
	 * 
	 * @param certificate
	 *            byte array.
	 */
	public void setCertificate(byte[] certificate) {
		currentCertificate = certificate;
	}

	/*
	 * IMPLEMENTATION - a private class that gets passed to the native code. We
	 * use this as the native code cannot easily construct a java.util.String
	 * object.
	 */
	private class natBMailText {
		java.lang.String text;
	}

	/**
	 * @deprecated use new methods {@link #getHeader()} and {@link #getBody()}.
	 * 
	 *             Returns a string containing the text from the current B-Mail
	 *             message index. The returned String will start from the
	 *             <code>offset</code> in the text and with a maximum of
	 *             <code>length</code> characters. The first character is offset
	 *             0.
	 * 
	 *             Currently selected B-Mail is set by {@link #setIndex(int)} or
	 *             {@link #setIndexBySlotID(int)}.
	 * 
	 * @param offset
	 *            start position from which to read the text of the B-Mail.
	 * @param length
	 *            maximum number of characters to read
	 * @return String containing B-Mail text.
	 * 
	 * @throws IVGActionFailedException
	 *             If anything went wrong.
	 */
	public String getText(int offset, int length)
			throws IVGActionFailedException {
		final natBMailText nbmText = new natBMailText();

		if ((currentIndex == -1) || (totalTextLength == -1)) {
			throw new IVGActionFailedException();
		}

		if (ivgbmail_gettext(nbmText, offset, length) != 0) {
			throw new IVGActionFailedException();
		}
		return (nbmText.text);
	}

	/**
	 * Delete the Bmail at the current B-Mail message index.
	 * 
	 * Currently selected B-Mail is set by {@link #setIndex(int)} or
	 * {@link #setIndexBySlotID(int)}.
	 * 
	 * @throws IVGBMailException
	 *             If index out of bounds or B-Mail is not deletable.
	 * @throws IVGAccessDeniedException
	 *             If insufficient rights to delete the B-Mail.
	 * @throws IVGActionFailedException
	 *             If anything else went wrong.
	 */
	public void delete() throws IVGAccessDeniedException,
			IVGActionFailedException, IVGBMailException {
		/*
		 * 0 = OK 1 = Index out of bounds 2 = Access denied
		 * (IVGAccessDeniedException) 3 = Bmail not deletable -1 = Unspecified
		 * error
		 */
		final int ret = ivgbmail_delete();

		switch (ret) {
		case 0:
			/* No error so drop out */
			break;
		case 2:
			throw new IVGAccessDeniedException();
		case -1:
			throw new IVGActionFailedException();
		default:
			throw new IVGBMailException(ret);
		}
	}

	/**
	 * Mark the Bmail at the current B-Mail message index as having been read
	 * 
	 * Currently selected B-Mail is set by {@link #setIndex(int)} or
	 * {@link #setIndexBySlotID(int)}.
	 * 
	 * @throws IVGBMailException
	 *             If index out of bounds.
	 * @throws IVGAccessDeniedException
	 *             If insufficient rights to access the B-Mail.
	 * @throws IVGActionFailedException
	 *             If anything else went wrong.
	 */
	public void markAsRead() throws IVGAccessDeniedException,
			IVGActionFailedException, IVGBMailException {
		/*
		 * 0 = OK 1 = Index out of bounds 2 = Access denied
		 * (IVGAccessDeniedException) -1 = Unspecified error
		 */
		final int ret = ivgbmail_markasread();

		switch (ret) {
		case 0:
			/* No error so drop out */
			break;
		case 2:
			throw new IVGAccessDeniedException();
		case -1:
			throw new IVGActionFailedException();
		default:
			throw new IVGBMailException(ret);
		}
	}
}
/****************************************************************************
 ********************* END OF BMAIL *****************************************
 ****************************************************************************/
//[FEATURE_IVG_END]//