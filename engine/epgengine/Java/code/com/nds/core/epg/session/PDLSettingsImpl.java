//[FEATURE_IP_PDL_START]//
/****************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  IP Progressive Download
 *  Task/Module Name    :  Session
 *  File Name           :  PDLSettingsImpl.java
 *  Author              :  Latish Gianchandani
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sushovans  $$Date:   Nov 09 2005 13:46:30  $
 *
 ******************************************************************************/

package com.nds.core.epg.session;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.session.PDLSettings;
import com.nds.epg.session.SessionManager;

/**
 * <P>
 * This interface represents the settings for Progressive Download
 * functionality. These settings apply to all the download sessions equally. The
 * settings include: maximum number of download sessions allowed, the maximum
 * number of retries for a download session, download mode (Manual or automatic)
 * and frequency of notifications for download status in terms of minimum bytes
 * downloaded as well as minimum time duration.
 * </P>
 * <P>
 * Each of these properties has can be set by the user. To retreive the
 * properties there are get methods. The <CODE>PDLSettings</CODE> can be got
 * using {@link SessionManager#getPDLSettings()}. This gives the current PDL
 * settings.
 * </P>
 * <P>
 * To modify a particular property (setting) user can use the set method. After
 * all the desired properties have been set with <CODE>PDLSettings</CODE>
 * object, it can be commited using
 * {@link SessionManager#setPDLSettings(PDLSettings)}
 * </P>
 */

public class PDLSettingsImpl implements PDLSettings {

	/**
	 * PDL settings Mask Constants
	 */
	protected static final int COMMIT_NONE_MASK = 0x0000;

	private static final int COMMIT_MAX_RETRIES_MASK  = 0x0001;

	private static final int COMMIT_MAX_SESSION_ALLOWED_MASK = 0x0002;

	private static final int COMMIT_MODE_MASK = 0x0004;

	private static final int COMMIT_NOTIFY_FREQ_SIZE_MASK = 0x0008;

	private static final int COMMIT_MIN_NOTIFY_FREQ_TIME_MASK = 0x0010;

	private static final int COMMIT_MAX_NOTIFY_FREQ_TIME_MASK = 0x0020;

	private static final int COMMIT_RETRY_FAILED_FLAG_MASK = 0x0040;

	private static final int COMMIT_RETRY_DELAY_AFTER_MAX_RETRIES_MASK = 0x0080;

	/**
	 * Maximum retries.
	 */
	private int maxRetries;

	/**
	 * Maximum number of sessions allowed by PDL.
	 */
	private int maxSessionsAllowed;

	/**
	 * PDL download mode. MODE_MANUAL or MODE_AUTOMATIC.
	 */
	private int mode;

	/**
	 * Minimum number of bytes for notification.
	 */
	private int notificationFrequencySize;

	/**
	 * Minimum time for notification to be sent.
	 */
	private int minNotificationFrequencyTime;

	/**
	 * Minimum time for notification to be sent.
	 */
	private int maxNotificationFrequencyTime;

	/**
	 * PDL settings Commit Mask
	 */
	private int commitMask;

	/**
	 * Rety delay value.
	 */
	private int retryDelayAfterMaxRetries;

	/**
	 * Rety failed flag for the asset.
	 */
	private boolean retryFailedFlag;

	/**
	 * Constructor
	 */
	public PDLSettingsImpl() {
		commitMask = COMMIT_NONE_MASK;
	}

	public int getMaxRetries() {
		return maxRetries;
	}

	public void setMaxRetries(final int maxRetries) throws InvalidParameterException {
		if (maxRetries < 0) {
			throw new InvalidParameterException(0,
					"Number of retries cannot be less than zero");
		}
		this.maxRetries = maxRetries;
		commitMask |= COMMIT_MAX_RETRIES_MASK;
	}

	public int getMaxSessionsAllowed() {
		return maxSessionsAllowed;
	}

	public void setMaxSessionsAllowed(final int maxSessionsAllowed)
			throws InvalidParameterException {
		if (maxSessionsAllowed < 0) {
			throw new InvalidParameterException(0,
					"Number of sessions cannot be less than zero");
		}
		this.maxSessionsAllowed = maxSessionsAllowed;
		commitMask |= COMMIT_MAX_SESSION_ALLOWED_MASK;
	}

	public int getMode() {
		return mode;
	}

	public void setMode(final int mode) throws InvalidParameterException {
		if (mode < MODE_AUTOMATIC || mode > MODE_MANUAL) {
			throw new InvalidParameterException(0, "Invalid mode");
		}
		this.mode = mode;
		commitMask |= COMMIT_MODE_MASK;
	}

	public int getNotificationFrequencySize() {
		return notificationFrequencySize;
	}

	public void setNotificationFrequencySize(final int notificationFrequencySize)
			throws InvalidParameterException {
		if (notificationFrequencySize < 0) {
			throw new InvalidParameterException(0,
					"Notification frequency size cannot be less than zero bytes");
		}
		this.notificationFrequencySize = notificationFrequencySize;
		commitMask |= COMMIT_NOTIFY_FREQ_SIZE_MASK;
	}

	public int getNotificationFrequencyTime(final int type)
			throws InvalidParameterException {

		if (type != MIN_NOTIFICATION_FREQUENCY_TIME
				&& type != MAX_NOTIFICATION_FREQUENCY_TIME) {
			throw new InvalidParameterException(0,
					"Invalid notification frequency type");
		}

		int frequency = 0;

		if (type == MIN_NOTIFICATION_FREQUENCY_TIME) {
			frequency = this.minNotificationFrequencyTime;
		} else {
			frequency = this.maxNotificationFrequencyTime;
		}
		return frequency;
	}

	public void setNotificationFrequencyTime(final int type,
			final int notificationFrequencyTime) throws InvalidParameterException {
		if (notificationFrequencyTime < 0) {
			throw new InvalidParameterException(0,
					"Notification frequency time cannot be less than zero");
		}

		if (type == MIN_NOTIFICATION_FREQUENCY_TIME) {
			this.minNotificationFrequencyTime = notificationFrequencyTime;
			commitMask |= COMMIT_MIN_NOTIFY_FREQ_TIME_MASK;
		} else if (type == MAX_NOTIFICATION_FREQUENCY_TIME) {
			this.maxNotificationFrequencyTime = notificationFrequencyTime;
			commitMask |= COMMIT_MAX_NOTIFY_FREQ_TIME_MASK;
		} else {
			throw new InvalidParameterException(0,
					"Invalid notification frequency type");
		}
	}

	public boolean getRetryFailedFlag() {
		return retryFailedFlag;
	}

	public void setRetryFailedFlag(final boolean retryFailedFlag) {
		this.retryFailedFlag = retryFailedFlag;
		commitMask |= COMMIT_RETRY_FAILED_FLAG_MASK;
	}

	public int getRetryDelayAfterMaxRetries() {
		return this.retryDelayAfterMaxRetries;
	}

	public void setRetryDelayAfterMaxRetries(final int delay) {
		if (delay < 0) {
			throw new IllegalArgumentException();
		}
		this.retryDelayAfterMaxRetries = delay;
		commitMask |= COMMIT_RETRY_DELAY_AFTER_MAX_RETRIES_MASK;
	}

	/**
	 * Used to get the value of commitMask.
	 */
	public int getCommitMask() {
		return commitMask ;
	}

	/**
	 * Used to clear the commitMask, this method should be called once the
	 * setPDLSettings method is called.
	 */
	public void clearCommitMask() {
		commitMask = COMMIT_NONE_MASK;
	}
}
//[FEATURE_IP_PDL_END]//
