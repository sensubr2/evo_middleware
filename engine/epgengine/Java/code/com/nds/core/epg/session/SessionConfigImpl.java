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
 *  File Name           :  SessionConfigImpl.java
 *  Author              :  Jharana Vasavada
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sushovans  $$Date:   Nov 09 2005 13:46:30  $
 *
 ******************************************************************************/

package com.nds.core.epg.session;

import com.nds.core.epg.xtvsi.XTVEventLocatorImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.session.SessionConfig;
import com.nds.epg.session.SessionManager;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * <P>
 * The <CODE>SessionConfig</CODE> is a class used for specifying the
 * configuration of a session. This configuration is used to create the session
 * using {@link SessionManager#createSession(SessionConfig)}.
 * </P>
 * <P>
 * There are several parameters associated with session configuration. These
 * are: Program ID, of the booked asset to be assoicated with this session
 * configuration. Start type, determines whether the session should start
 * immediately or manually. Start option, determines whether session should
 * start normally or should ignore previous transfer. Queue option, determines
 * whether the session should be added to top or bottom of session queue.
 * </P>
 * <P>
 * The default values are: program ID - 0 which is invalid. This must be set by
 * user. Start Type - START_TYPE_IMMEDIATE. Start Option - START_OPTION_NORMAL.
 * Queue option - QUEUE_OPTION_ADD_TO_BOTTOM. Config Info - CONFIG_INFO_NONE.
 * </P>
 * 
 */

public class SessionConfigImpl extends SessionConfig {

	/**
	 * Program ID of the Asset related to this session.
	 */
	private int programID;

	/**
	 * Session start type. Immediate, scheduled or manual.
	 */
	private int startType;

	/**
	 * Session queue option. Add to top or add to bottom.
	 */
	private int queueOption;

	/**
	 * Session config info.
	 */
	private int configInfo;

	/**
	 * Config info suggesting that disk space should be reserved at the start of
	 * the session.
	 */
	private static final int CONFIG_INFO_RESERVE_DISK_ON_START_FLAG = 0x1;

	/**
	 * Config info suggesting that the previous download (content transfer)
	 * should be ignored a the start of the session.
	 */
	private static final int CONFIG_INFO_IGNORE_PREVIOUS_TRANSFER_AT_START = 0x2;

	/**
	 */
	public SessionConfigImpl() {
		programID = -1; // invalid value, this must be set by application.
		startType = START_TYPE_IMMEDIATE;
		queueOption = QUEUE_OPTION_ADD_TO_BOTTOM;
	}

	/**
	 * Get the program ID of the asset associated with this session
	 * configuration. The program ID should be set by the user using
	 * {@link SessionConfig#setXTVEventLocator(XTVEventLocator)} prior to
	 * getting it, for it to be valid value.
	 * 
	 * @return int - the program ID associated with this configuration.
	 */
	public XTVEventLocator getXTVEventLocator() {
		return new XTVEventLocatorImpl(programID);
	}

	/**
	 * Set the program ID for this session configuration. The session ID must be
	 * set by user before creating a session using
	 * {@link SessionManager#createSession(SessionConfig)}. This is required to
	 * associate a booked Asset with the session.
	 * 
	 * @param xtvEventLocator -
	 *            program ID of the asset to be assoicated with this session.
	 * @throws InvalidParameterException -
	 *             if the program ID is invalid.
	 */
	public void setXTVEventLocator(final XTVEventLocator xtvEventLocator)
			throws InvalidParameterException {
		if (xtvEventLocator == null) {
			throw new InvalidParameterException(0, "Invalid Program ID");
		}
		this.programID = xtvEventLocator.getXTVEventId();
	}

	/**
	 * Get the queue option associated with this session configuration.
	 * 
	 * @return int - queue option can be any of the below,<br>
	 *         {@link #QUEUE_OPTION_ADD_TO_BOTTOM} ,<br>
	 *         {@link #QUEUE_OPTION_ADD_TO_TOP},<br>
	 *         {@link #QUEUE_OPTION_ADD_AFTER_CURRENT}<br>
	 */
	public int getQueueOption() {
		return queueOption;
	}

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
	public void setQueueOption(final int queueOption)
			throws InvalidParameterException {
		if ((queueOption < QUEUE_OPTION_ADD_TO_BOTTOM)
				|| (queueOption > QUEUE_OPTION_ADD_AFTER_CURRENT)) {
			throw new InvalidParameterException(0, "Invalid Queue Option");
		}
		this.queueOption = queueOption;
	}

	/**
	 * Get the start type associated with this session configuration object.
	 * START_TYPE_IMMEDIATE, START_TYPE_SCHEDULED or START_TYPE_MANUAL.
	 * 
	 * @return int - start type. START_TYPE_IMMEDIATE, START_TYPE_SCHEDULED or
	 *         START_TYPE_MANUAL.
	 */
	public int getStartType() {
		return startType;
	}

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
	public void setStartType(final int startType) throws InvalidParameterException {
		if (startType < START_TYPE_IMMEDIATE || startType > START_TYPE_MANUAL) {
			throw new InvalidParameterException(0, "Invalid Start Type");
		}
		this.startType = startType;
	}

	/**
	 * Get the disk reservation option at start of download.
	 * 
	 * @return true if the disk is to be reserved at start of download, false
	 *         otherwise.
	 */
	public boolean getDiskReservationAtStart() {
		boolean isReserved = false;

		if ((configInfo & CONFIG_INFO_RESERVE_DISK_ON_START_FLAG) == CONFIG_INFO_RESERVE_DISK_ON_START_FLAG) {
			isReserved = true;
		}

		return isReserved;
	}

	/**
	 * Set the disk reservation option at start of download.
	 * 
	 * @param option -
	 *            true if the disk is required to be reserved at start of
	 *            download, false otherwise.
	 */
	public void setDiskReservationAtStart(final boolean option) {
		if (option) {
			configInfo = (configInfo | CONFIG_INFO_RESERVE_DISK_ON_START_FLAG);
		} else {
			configInfo = (configInfo & (~CONFIG_INFO_RESERVE_DISK_ON_START_FLAG));
		}
	}

	/**
	 * Get the option of ignoring previous content transfer at start of
	 * download.
	 * 
	 * @return true if the previous transfer is to be ignored, false otherwise.
	 */
	public boolean getIgnorePreviousTransferAtStart() {
		boolean ignorePreviousTransfer = false;

		if ((configInfo & CONFIG_INFO_IGNORE_PREVIOUS_TRANSFER_AT_START) == CONFIG_INFO_IGNORE_PREVIOUS_TRANSFER_AT_START) {
			ignorePreviousTransfer = true;
		}

		return ignorePreviousTransfer;
	}

	/**
	 * Set the option of ignoring previous content transfer at start of
	 * download.
	 * 
	 * @param option -
	 *            true if the previous transfer is to be ignored, false
	 *            otherwise.
	 */
	public void setIgnorePreviousTransferAtStart(final boolean option) {
		if (option) {
			configInfo = (configInfo | CONFIG_INFO_IGNORE_PREVIOUS_TRANSFER_AT_START);
		} else {
			configInfo = (configInfo & (~CONFIG_INFO_IGNORE_PREVIOUS_TRANSFER_AT_START));
		}
	}

}
//[FEATURE_IP_PDL_END]//
