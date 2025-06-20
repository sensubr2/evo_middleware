/* ******************************************************************************
 *           Copyright (c) 2006       : CISCO - News Digital Systems            *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  EpgEngine                                            *
 *  Task/Module Name    :  com.nds.epg.xtvsi                                    *
 *  File Name           :  SideloadInfo.java                                    *
 *  Author              :  Guruprasad Jois                                      *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to return the transcode event info         *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/
//[FEATURE_SYNC_AND_GO_START]//

package com.nds.epg.xtvsi;

import com.nds.epg.appbase.Locator;

/**
 * The <code>SideloadInfo.java</code> provides an interface to access the
 * various information about transcoded event
 *
 */

public interface SideloadInfo {

	/**
	 * Item is booked for transcoding.
	 */
	public static final int TRANSCODE_STATE_NONE = 0;

	/**
	 * Item is booked for transcoding.
	 */
	public static final int TRANSCODE_STATE_BOOKED = 1;

	/**
	 * Transcoding is starting.
	 */
	public static final int TRANSCODE_STATE_STARTING = 2;

	/**
	 * Transcoding going on.
	 */
	public static final int TRANSCODE_STATE_IN_PROGRESS = 3;

	/**
	 * Transcoding is ending.
	 */
	public static final int TRANSCODE_STATE_ENDING = 4;

	/**
	 * Transcoding is successfully completed.
	 */
	public static final int TRANSCODE_STATE_COMPLETED = 5;

	/**
	 * Transcoding is suspended temporarily due to some reasons.
	 */
	public static final int TRANSCODE_STATE_SUSPENDED = 6;

	/**
	 * Transcoding is failed.
	 */
	public static final int TRANSCODE_STATE_FAILED = 7;

	/**
	 * Transcode ended but partially transcoded.
	 */
	public static final int TRANSCODE_STATE_PARTIAL = 8;

	/**
	 * Transferring state unknown.
	 */
	public static final int TRANSFER_STATE_NONE = 0;

	/**
	 * Item is being transferred to other horizontal device.
	 */
	public static final int TRANSFER_STATE_IN_PROGRESS = 1;

	/**
	 * Item is successfully transferred.
	 */
	public static final int TRANSFER_STATE_COMPLETED = 2;

	/**
	 * This method returns the locator of the trancoded event.
	 *
	 * @return an transcoded event locator {@link XTVEventLocator}
	 */
	public Locator getLocator();

	/**
	 * This method returns the current transcode state of the event
	 *
	 * @return various transcoding states. possible values are
	 * TRANSCODE_STATE_NONE to TRANSCODE_STATE_FAILED
	 *
	 */
	public int getTranscodeState();

	/**
	 * This method returns the current transfer status of the event
	 *
	 * @return various transfer states. Possible values are
	 * TRANSFER_STATE_NONE to TRANSFER_STATE_COMPLETED
	 *
	 */
	public int getTransferState();
}
//[FEATURE_SYNC_AND_GO_END]//