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
 *  File Name           :  ApplicationMessage.java
 *  Author              :  Satish Ambati
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   Satisha  $$Date:   Jun 02 2009 15:32:58  $
 *
 ******************************************************************************/

package com.nds.core.appmgr;

import com.nds.core.FeatureNotSupportedException;

/**
 * <code>ApplicationMessage</code> interface provides the application to read
 * and manage the application sent messages from the Buffer.
 *
 * @see com.nds.core.appmgr.ApplicationManager#addApplicationMessageListener(
 *      ApplicationMessageListener)
 * @see com.nds.core.appmgr.Application#sendMessage(byte[])
 */
public class ApplicationMessage {
//[FEATURE_OVERLAY_APP_START]//
	public static final int APPLICATION_MESSAGE_TYPE_NORMAL = 1;
	public static final int APPLICATION_MESSAGE_TYPE_WEBINTENT_REQUEST = 2;
	public static final int APPLICATION_MESSAGE_TYPE_WEBINTENT_RESPONSE = 3;

	/* The message payload */
	private String messagePayload;

	/*Type of the message*/
	private int messageType;

	/* The application message identifier */
	private int messageID;


	/* The message size in Bytes */
	private int messageSize;

	/* The sender application Id */
	private int senderApplicationID;

	/* The message sender provider Id */
	private int senderProviderID;
//[FEATURE_OVERLAY_APP_END]//

	/* Application constructor */
	public ApplicationMessage(int type, String message) {
		this(0, message, 0, 0, 0);
//[FEATURE_OVERLAY_APP_START]//
		this.messageType = type;
		this.messageID = this.hashCode();
//[FEATURE_OVERLAY_APP_END]//
	}


	ApplicationMessage(int type, int messageID, String message) {
		this(messageID, message, 0, 0, 0);
//[FEATURE_OVERLAY_APP_START]//
		this.messageType = type;
//[FEATURE_OVERLAY_APP_END]//
	}

	protected ApplicationMessage() {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			messageType = APPLICATION_MESSAGE_TYPE_NORMAL;
			messageID = 0;
			messagePayload = null;
			messageSize = 0;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	protected ApplicationMessage(int messageId, String messageData, int size,
			int senderAppID, int providerID) {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			messageType = APPLICATION_MESSAGE_TYPE_NORMAL;
			messageID = messageId;
			messagePayload = messageData;
			messageSize = size;
			senderApplicationID = senderAppID;
			senderProviderID = providerID;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Gets the ID of the message .
	 * @return ID of the message.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */

	public int getMessageID() {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			return messageID;
		} else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Gets the type of the message .
	 *
	 * @return type of the message.
	 * @throws com.nds.core.FeatureNotSupportedException
	 *             if FEATURE_OVERLAY_APP is not available.
	 */
	public int getType() {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			return messageType;
		} else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Gets the message sent by the application.
	 *
	 * @return The number of bytes read from the message stream.
	 * @throws ApplicationException
	 *             if any error occurs throws
	 *             {@link ApplicationException#GET_FAILED}
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public byte[] getMessage() throws ApplicationException {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			if (messagePayload != null) {
				return (messagePayload.getBytes());
			} else {
				throw new ApplicationException(ApplicationException.GET_FAILED);
			}
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Gets the sender application ID.
	 *
	 * @return The unique identifier for that application.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public int getSenderApplicationID() {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			return this.senderApplicationID;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Gets the application provider ID.
	 *
	 * @return The unique identifier for that application provider.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public int getProviderID() {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled)
		{
			return this.senderProviderID;
		}
		else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Destroy the message when EPG recieved the message and parsed succesfully,
	 * and releases any system resources associated with the message.
	 *
	 * @throws ApplicationException
	 *             if any error occurs.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_OVERLAY_APP is not available.
	 */
	public void destroy() throws ApplicationException {
//[FEATURE_OVERLAY_APP_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			if (this.messageType == APPLICATION_MESSAGE_TYPE_NORMAL) {
				if (natDestroyMessage(this.messageID) != true) {
					throw new ApplicationException(ApplicationException.ERROR);
				}
			}
		} else
//[FEATURE_OVERLAY_APP_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

//[FEATURE_OVERLAY_APP_START]//
	/**
	 * Destroys the message
	 */
	private static native boolean natDestroyMessage(int messageID);
//[FEATURE_OVERLAY_APP_END]//
}
