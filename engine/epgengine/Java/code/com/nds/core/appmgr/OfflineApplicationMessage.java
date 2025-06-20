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
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core.appmgr
 *  File Name           :  OfflineApplicationMessage.java
 *  Author              :  Mazahir Andaleeb
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   mazahira  $$Date:   May 17 2011 18:53:00  $
 *
 ******************************************************************************/

package com.nds.core.appmgr;

/**
 * <code>OfflineApplicationMessage</code> is a class representing Offline Application Message. Offline Application Message
 * is not non-volatile and will be available across application transitions till box is rebooted or message is deleted by any application.
 * Messages with {@link com.nds.core.appmgr.OfflineApplicationMessageHeader.MessagePriority#LOW} and
 * {@link com.nds.core.appmgr.OfflineApplicationMessageHeader.MessagePriority#MEDIUM} priority sent for
 * {@link com.nds.core.appmgr.OfflineApplicationMessageHeader.ApplicationID#ITV} apps could be deleted while trying to make space for new message.
 * Maximum number of messages that can reside in RAM at a time and maximum memory that is used for offline messages is project configurable.
 * Default values are 10 and 2048 bytes.
 *
 */
public class OfflineApplicationMessage {
	/* The application message identifier */
	private OfflineApplicationMessageHeader offlineApplicationMessageHeaderObj;

	/* The message payload */
	private byte[] messagePayload;

	/* Application constructor */
	protected OfflineApplicationMessage(int messageId) {
		offlineApplicationMessageHeaderObj = new OfflineApplicationMessageHeader(messageId);
		messagePayload = null;
	}

	/**
	 * Gets the message sent by the application.
	 *
	 * @return Byte array representing content part of message.
	 * @throws ApplicationException
	 *             if any error occurs throws
	 *             {@link ApplicationException#GET_FAILED}
	 */
	public byte[] getMessageContent() throws ApplicationException {
		if (messagePayload != null) {
			return messagePayload;
		} else {
			throw new ApplicationException(ApplicationException.GET_FAILED);
		}
	}

	/**
	 * Gets the header part of message encapsulated in {@link com.nds.core.appmgr.OfflineApplicationMessageHeader} object.
	 *
	 * @return The header part of message encapsulated in {@link com.nds.core.appmgr.OfflineApplicationMessageHeader} object.
	 */
	public OfflineApplicationMessageHeader getOfflineApplicationMessageHeader() {
		return this.offlineApplicationMessageHeaderObj;
	}

	/**
	 * Destroys the message and releases any system resources associated with the message.
	 * After destroying the message, message filelds will not be available.
	 *
	 * @throws ApplicationException
	 *             if any error occurs.
	 */
	public void destroy() throws ApplicationException
	{
		if (natDestroyOfflineMessage(this.offlineApplicationMessageHeaderObj.getMessageId()) != true) {
			throw new ApplicationException(ApplicationException.ERROR);
		}
		this.offlineApplicationMessageHeaderObj = null;
		this.messagePayload = null;

	}

	/**
	 * Replaces the message content with new message content.
	 *
	 * @throws ApplicationException
	 *             if any error occurs.
	 */
	public void replaceMessageContent(byte[] newContent) throws ApplicationException
	{
		if (natReplaceMessageContent(newContent) != true) {
			throw new ApplicationException(ApplicationException.ERROR);
		}
		else
		{
		    messagePayload = newContent;
		}
	}

	/**
	 * Destroys the message
	 */
	private native boolean natDestroyOfflineMessage(int messageID);
	private native boolean natReplaceMessageContent(byte[] newContent);
}
