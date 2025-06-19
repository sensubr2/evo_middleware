/********************************************************************************
 *           Copyright (c) 2019 Synamedia. All rights reserved.                 *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in Synamedia.                       *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        : EPG Engine                                            *
 *  Task/Module Name    : com.nds.epg.system.dda                                *
 *  File Name           : DDAAction.java  DDA->Detect Distrupt Agent            *
 *  Author              : Basavantakumar                                        *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         : This interface gives the list of supported actions    *
 *                        and events. Using these EPG can log dda data          *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.system.dda;

public interface DDAAction {

	/**
	 * Action Id none.
	 */
	public static final int ACTION_NONE = 0;

	/**
	 * Action Id channel changed
	 */
	public static final int ACTION_CHANNEL_CHANGE = 1;

	/**
	 * Below are the list of reasons for action id {@link #ACTION_CHANNEL_CHANGE}
	 */
	/**
	 * AOCC(Act Of Channel Change) None.
	 */
	public static final int AOCC_NONE = -1;

	/**
	 * AOCC(Act Of Channel Change) reason power on.
	 */
	public static final int AOCC_POWER_ON = 0;

	/**
	 * AOCC(Act Of Channel Change) reason DCA.
	 */
	public static final int AOCC_TUNE_DCA = 1;

	/**
	 * AOCC(Act Of Channel Change) reason channel up.
	 */
	public static final int AOCC_CHANNEL_UP = 2;

	/**
	 * AOCC(Act Of Channel Change) reason channel down.
	 */
	public static final int AOC_CHANNEL_DOWN = 3;

	/**
	 * AOCC(Act Of Channel Change) reason reminder tune.
	 */
	public static final int AOCC_REMINDER_TUNE = 4;

	/**
	 * AOCC(Act Of Channel Change) reason favourite zap.
	 */
	public static final int AOCC_FAVOURITE_ZAP = 5;

	/**
	 * AOCC(Act Of Channel Change) reason swap(pig and main window) tune.
	 */
	public static final int AOCC_SWAP_TUNE = 6;

	/**
	 * AOCC(Act Of Channel Change) reason tune from guide.
	 */
	public static final int AOCC_GUIDE_TUNE = 7;

	/**
	 * AOCC(Act Of Channel Change) reason channel list tune.
	 */
	public static final int AOCC_CHANNEL_LIST = 8;

	/**
	 * AOCC(Act Of Channel Change) reason tune from PF banner.
	 */
	public static final int AOCC_PF_BANNER = 9;
}

