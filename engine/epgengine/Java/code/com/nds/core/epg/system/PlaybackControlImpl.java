/* ***************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  com.nds.epg.system
 *  File Name           :  PlaybackControlImpl.java
 *  Author              :  balaramn
 *  Originated          :
 *  Description         :
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/
package com.nds.core.epg.system;

import com.nds.epg.system.PlaybackControl;

/**
 * <code>PlaybackControlImpl</code> is the implementation of the
 * <code>PlaybackControl</code> abstract class
 * 
 */
public class PlaybackControlImpl implements PlaybackControl {

	/**
	 * Mask Constants
	 */
	private static final int COMMIT_NONE_MASK = 0x0000;
	private static final int COMMIT_JUMP_OFFSET_DURATION_MASK = 0x0001;
	private static final int COMMIT_TRICKPLAY_BANNER_TIMEOUT_MASK = 0x0002;

	/**
	 * Commit Mask
	 */
	private int commitMask;

	/**
	 * jump offset duration
	 */
	private int jumpOffsetDuration;

	/**
	 * trickplay Banner Timeout
	 */
	private int trickplayBannerTimeout;

	private static final int MAX_JUMP_DURATION = 65535;
	private static final int MAX_TRICK_PLAY_BANNER_TIMEOUT = 65535;

	/**
	 * Constructor, it makes a native call and populates the
	 * <code>PlaybackControl</code> object
	 */
	public PlaybackControlImpl() {
		commitMask = COMMIT_NONE_MASK;
		jumpOffsetDuration = 0;
		trickplayBannerTimeout = 0;
	}

	/**
	 * Get the jump offset duration.
	 * 
	 * @return the jump offset duration.
	 */
	public int getJumpDuration() {
		return jumpOffsetDuration;
	}

	/**
	 * Set the jump offset duration.
	 * 
	 * @param iSecs
	 *            The jump offset duration.
	 * @throws IllegalArgumentException
	 */
	public void setJumpDuration(final int jumpDuration) {
		if ((jumpDuration < 0) || (jumpDuration > MAX_JUMP_DURATION)) {
			throw new IllegalArgumentException();
		}
		jumpOffsetDuration = jumpDuration;
		commitMask |= COMMIT_JUMP_OFFSET_DURATION_MASK;
	}

	/**
	 * Get the trickplay Banner Timeout.
	 * 
	 * @return the trickplay Banner Timeout.
	 */
	public int getTrickplayBannerTimeout() {
		return trickplayBannerTimeout;
	}

	/**
	 * Set the trickplay Banner Timeout.
	 * 
	 * @param iSecs
	 *            The trickplay Banner Timeout.
	 * @throws IllegalArgumentException
	 */
	public void setTrickplayBannerTimeout(final int trickplayBannTimeout) {
		if ((trickplayBannTimeout < 0)
				|| (trickplayBannTimeout > MAX_TRICK_PLAY_BANNER_TIMEOUT)) {
			throw new IllegalArgumentException();
		}
		trickplayBannerTimeout = trickplayBannTimeout;
		commitMask |= COMMIT_TRICKPLAY_BANNER_TIMEOUT_MASK;
	}

	/**
	 * Used to get the value of commitMask.
	 */
	public int getCommitMask() {
		return commitMask;
	}

	/**
	 * Used to clear the commitMask, this method should be called once the
	 * setPlayControl method is called.
	 */
	public void clearCommitMask() {
		commitMask = COMMIT_NONE_MASK;
	}
}
