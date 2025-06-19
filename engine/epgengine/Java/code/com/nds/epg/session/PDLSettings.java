//[FEATURE_IP_PDL_START]//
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
 *  Project Name        :  IP Progressive Download
 *  Task/Module Name    :  SessionManager
 *  File Name           :  PDLSettings.java
 *  Author              :  Jharana Vasavada
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sushovans  $$Date:   Nov 09 2005 13:46:30  $
 *
 ******************************************************************************/

package com.nds.epg.session;

import com.nds.epg.appbase.InvalidParameterException;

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
 * Each of these properties can be set by the user. To retreive the properties
 * there are get methods. The <CODE>PDLSettings</CODE> object can be got using
 * {@link SessionManager#getPDLSettings()}. This gives the current PDL
 * settings.
 * </P>
 * <P>
 * To modify a particular property (setting) user can use the set method. After
 * all the desired properties have been set with <CODE>PDLSettings</CODE>
 * object, these can be commited using
 * {@link SessionManager#setPDLSettings(PDLSettings)}
 * </P>
 */

public interface PDLSettings {

	/* Download Modes */

	/**
	 * Automatic Download mode
	 */
	public static final int MODE_AUTOMATIC = 0;

	/**
	 * Manual Download Mode
	 */

	public static final int MODE_MANUAL = 1;

	/**
	 * Constant for getting and setting minimum notfication frequency time.
	 */
	public static final int MIN_NOTIFICATION_FREQUENCY_TIME = 0;

	/**
	 * Constant for getting and setting maximum notfication frequency time.
	 */
	public static final int MAX_NOTIFICATION_FREQUENCY_TIME = 1;

	/**
	 * Gets the maximum number of sessions allowed
	 *
	 * @return An Integer value specifying the max number of sessions.
	 * @throws SessionException
	 */
	public int getMaxSessionsAllowed();

	/**
	 * Sets the maximum number of sessions allowed
	 *
	 * @param maxSessionsAllowed
	 * @throws InvalidParameterException
	 */
	public void setMaxSessionsAllowed(int maxSessionsAllowed)
			throws InvalidParameterException;

	/**
	 * gets the maximum number of retries
	 *
	 * @return Maximum number of Retries.
	 */
	public int getMaxRetries();

	/**
	 * Sets the maximum number of times a session should be retried for download
	 * in case of failure.
	 *
	 * @param maxRetries -
	 *            the number of retries to be set.
	 *
	 * @throws InvalidParameterException -
	 *             If an invalid value of retries (less than 0) is passed.
	 */
	public void setMaxRetries(int maxRetries) throws InvalidParameterException;

	/**
	 * Gets the mode [Manual, Automatic]
	 *
	 * @return An integer value specifying the mode
	 */
	public int getMode();

	/**
	 * Sets the mode [Manual, Automatic]
	 *
	 * @param mode
	 *            An integer value specifying the mode
	 * @throws InvalidParameterException
	 */
	public void setMode(int mode) throws InvalidParameterException;

	/**
	 * Gets the number of bytes which when downloaded triggers a notification.
	 *
	 * @return integer specifying Number of downloaded bytes to trigger the
	 *         notifications
	 */

	public int getNotificationFrequencySize();

	/**
	 * Sets the number of bytes which when downloaded triggers a notification.
	 *
	 * @param integer
	 *            specifying notificationFrequencySize
	 * @throws InvalidParameterException
	 */
	public void setNotificationFrequencySize(int notificationFrequencySize)
			throws InvalidParameterException;

	/**
	 * Gets the time minimum or maximum time in millisecond within which the
	 * notification should come
	 *
	 * @param type
	 *            min or max - MIN_NOTIFICATION_FREQUENCY_TIME,
	 *            MAX_NOTIFICATION_FREQUENCY_TIME
	 *
	 * @return integer specifying notificationfrequencytime in millisecond.
	 * @throws InvalidParameterException
	 */
	public int getNotificationFrequencyTime(int type)
			throws InvalidParameterException;

	/**
	 * Sets the time minimum or maximum time in millisecond within which the
	 * notification should come
	 *
	 * @param type
	 *            min or max - MIN_NOTIFICATION_FREQUENCY_TIME,
	 *            MAX_NOTIFICATION_FREQUENCY_TIME
	 * @param integer
	 *            specifying notificationFrequencyTime in millisecond.
	 *
	 * @throws InvalidParameterException -
	 *             if invalid value of notification time is passed.
	 */
	public void setNotificationFrequencyTime(int type,
			int notificationFrequencyTime) throws InvalidParameterException;

	/**
	 * The Retry failed flag specifies the retry attempt to be
	 * included or not after 'n' retries in scheduling
	 * by default the flag value is TRUE
	 *	TRUE  - On reboot further attempts will be taken once retries are over.
	 *	FALSE - On reboot further attempts will not be taken once retries are over.
	 *
	 * @return boolean value specifying TRUE or FALSE.
 	 */
	public boolean getRetryFailedFlag();

	/**
	 * If application want to avoid the further attempts once retries are over,
	 * then the retry failed flag need to be set as FALSE. The default value is TRUE
	 *	TRUE  - On reboot further attempts will be taken once retries are over.
	 *	FALSE - On reboot further attempts will not be taken once retries are over.
	 *
	 * @param retryFailedFlag
	 *            An boolean value specifying TRUE or FALSE
 	 */
	public void setRetryFailedFlag(boolean retryFailedFlag);

	/**
	 * Gets the Retry delay value which is used after maximum retry done for
	 * all the assets.
	 * 
	 * @return Retry delay value in milliseconds.
	 */
	public int getRetryDelayAfterMaxRetries();

	/**
	 * Sets the Retry delay value which will be used as a delay after all
	 * maximum number of retry attempted. If there are no further items that can
	 * be downloaded (that is, all assets in the queue are in the suspended
	 * state), then this delay will be used for retry.
	 * 
	 * @param delay
	 *            the value need to be applied as delay after max retry done.
	 *            The delay value has to be set in milliseconds.
	 * 
	 * @throws IllegalArgumentException
	 *             If an invalid value of delay (less than 0) is passed.
	 */
	public void setRetryDelayAfterMaxRetries(int delay);
}
//[FEATURE_IP_PDL_END]//
