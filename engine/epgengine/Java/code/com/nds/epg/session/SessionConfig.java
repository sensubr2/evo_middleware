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
 *  Task/Module Name    :  Session
 *  File Name           :  SessionConfig.java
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

import com.nds.core.epg.session.SessionConfigImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * <P>
 * The <CODE>SessionConfig</CODE> is a class used for specifying the
 * configuration of a session. This configuration is used to create the session
 * using {@link SessionManager#createSession(SessionConfig)}.
 * </P>
 * <P>
 * There are several parameters associated with session configuration. These
 * are:<br>
 * XTV Event locator, of the booked asset to be assoicated with this session
 * configuration.</br> <br>
 * Start type, determines whether the session should start immediately or
 * manually.</br> <br>
 * Start option, determines whether session should start normally or should
 * ignore previous transfer.</br> <br>
 * Queue option, determines whether the session should be added to top or bottom
 * of session queue.</br>
 * </P>
 * <P>
 * The default values are:<br>
 * XTV Event Locator. This must be set by user.</br> <br>
 * Start Type - START_TYPE_IMMEDIATE. </br> <br>
 * Queue option - QUEUE_OPTION_ADD_TO_BOTTOM. </br> <br>
 * Disk Reservation at start option - false </br> <br>
 * Ignore previous transfer at start option - false </br>
 * </P>
 * 
 */

public abstract class SessionConfig {

	/* Session start types */

	/**
	 * Suggests that the session should start immediately.
	 */
	public static final int START_TYPE_IMMEDIATE = 0;

	/**
	 * Suggests that the session should start at a scheduled time. Currently
	 * this type is not supported.
	 */
	public static final int START_TYPE_SCHEDULED = 1;

	/**
	 * Suggests that session would be started manually by user.
	 */
	public static final int START_TYPE_MANUAL = 2;

	/* Session queue options */

	/**
	 * Suggests that the session should be added to the bottom of the session
	 * queue.
	 */
	public static final int QUEUE_OPTION_ADD_TO_BOTTOM = 0;

	/**
	 * Suggests that the sesion should be added to the top of the session queue.
	 */
	public static final int QUEUE_OPTION_ADD_TO_TOP = 1;
	
	/**
	  * Suggests that the session should be added to the top of the session queue
	  * after the current ongoing session.
	  *
	  * This option can be used when Application doesn't want to disturb the
	  * current downloading and put it after the current download.
	  */
	public static final int QUEUE_OPTION_ADD_AFTER_CURRENT = 2;

	/**
	 * Returns a default Session Configuration object. The default values are:
	 * XTV Event Locator - with invalid program ID. This must be set by user.
	 * Start Type - START_TYPE_IMMEDIATE. Start Option - START_OPTION_NORMAL.
	 * Queue option - QUEUE_OPTION_ADD_TO_BOTTOM.
	 * 
	 * @return SessionConfig - Default SessionConfig object.
	 */
	public static SessionConfig getSessionConfig() {
		return new SessionConfigImpl();
	}

	/**
	 * Get the XTV Event Locator of the asset associated with this session
	 * configuration. The locator should be set by the user using
	 * {@link SessionConfig#setXTVEventLocator(XTVEventLocator)} prior to
	 * getting it, for it to be valid value.
	 * 
	 * @return XTVEventLocator - the XTV Event Locator associated with this
	 *         configuration.
	 */
	public abstract XTVEventLocator getXTVEventLocator();

	/**
	 * Set the XTV Event Locator for this session configuration. The locator
	 * must be set by user before creating a session using
	 * {@link SessionManager#createSession(SessionConfig)}. This is required to
	 * associate a booked Asset with the session.
	 * 
	 * @param xtvEventLocator -
	 *            XTV event Locator of the asset to be assoicated with this
	 *            session.
	 * @throws InvalidParameterException -
	 *             if the XTV Event Locator is null.
	 */
	public abstract void setXTVEventLocator(XTVEventLocator xtvEventLocator)
			throws InvalidParameterException;

	/**
	 * Get the start type associated with this session configuration object.
	 * START_TYPE_IMMEDIATE, START_TYPE_SCHEDULED or START_TYPE_MANUAL.
	 * 
	 * @return int - start type. START_TYPE_IMMEDIATE, START_TYPE_SCHEDULED or
	 *         START_TYPE_MANUAL.
	 */
	public abstract int getStartType();

	/**
	 * Set the start type to be associated with this session configuration
	 * object. START_TYPE_IMMEDIATE, START_TYPE_SCHEDULED or START_TYPE_MANUAL.
	 * 
	 * @param startType -
	 *            START_TYPE_IMMEDIATE, START_TYPE_SCHEDULED or
	 *            START_TYPE_MANUAL.
	 * 
	 * @throws InvalidParameterException -
	 *             If the start type value is invalid.
	 */
	public abstract void setStartType(int startType)
			throws InvalidParameterException;

	/**
	 * Get the queue option associated with this session configuration.
	 * 
	 * @return int - queue option can be any of the below,<br>
	 *         {@link #QUEUE_OPTION_ADD_TO_BOTTOM} ,<br>
	 *         {@link #QUEUE_OPTION_ADD_TO_TOP},<br>
	 *         {@link #QUEUE_OPTION_ADD_AFTER_CURRENT}<br>
	 */
	public abstract int getQueueOption();

	/**
	 * Set the queue option to be associated with this session configuration.
	 * QUEUE_OPTION_ADD_TO_BOTTOM or QUEUE_OPTION_ADD_TO_TOP.
	 * 
	 * @param queueOption
	 *            - Can be any of the below,<br>
	 *            {@link #QUEUE_OPTION_ADD_TO_BOTTOM} ,<br>
	 *            {@link #QUEUE_OPTION_ADD_TO_TOP},<br>
	 *            {@link #QUEUE_OPTION_ADD_AFTER_CURRENT}<br>
	 * 
	 * @throws InvalidParameterException
	 *             - If the queue option value is invalid.
	 */
	public abstract void setQueueOption(int queueOption)
			throws InvalidParameterException;

	/**
	 * Get the disk reservation option at start of download.
	 * 
	 * @return true if the disk is to be reserved at start of download, false
	 *         otherwise.
	 */
	public abstract boolean getDiskReservationAtStart();

	/**
	 * Set the disk reservation option at start of download.
	 * 
	 * @param option -
	 *            true if the disk is required to be reserved at start of
	 *            download, false otherwise.
	 */
	public abstract void setDiskReservationAtStart(boolean option);

	/**
	 * Get the option of ignoring previous content transfer at start of
	 * download.
	 * 
	 * @return true if the previous transfer is to be ignored, false otherwise.
	 */
	public abstract boolean getIgnorePreviousTransferAtStart();

	/**
	 * Set the option of ignoring previous content transfer at start of
	 * download.
	 * 
	 * @param option -
	 *            true if the previous transfer is to be ignored, false
	 *            otherwise.
	 */
	public abstract void setIgnorePreviousTransferAtStart(boolean option);

}

//[FEATURE_IP_PDL_END]//
