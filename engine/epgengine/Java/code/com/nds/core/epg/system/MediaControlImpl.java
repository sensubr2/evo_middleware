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
 *  Project Name        :  EPGEngine
 *  Task/Module Name    :  com.nds.core.epg.system
 *  File Name           :  MediaControlImpl.java
 *  Author              :  MohanT
 *  Originated          :
 *  Description         :
 ******************************************************************************/
package com.nds.core.epg.system;

import com.nds.epg.system.MediaControl;

public class MediaControlImpl implements MediaControl {

	private static final int COMMIT_NONE_MASK = 0x0000;

	private static final int COMMIT_DELAY_MASK = 0x0001;

	/*
	 * mask to commit only the intended field in NVRAM
	 */
	private int commitMask;

	private byte delay;

	public MediaControlImpl() {
		commitMask = COMMIT_NONE_MASK;
		delay = 0;
	}

	public byte getSlideShowDelay() {
		return this.delay;
	}

	public void setSlideShowDelay(final byte delay)
			throws IllegalArgumentException {

		if (delay < 0) {
			throw new IllegalArgumentException("Invalid delay value");
		}

		this.delay = delay;
		commitMask |= COMMIT_DELAY_MASK;
	}

	public int getCommitMask() {
		return commitMask;
	}

	public void clearCommitMask() {
		commitMask = COMMIT_NONE_MASK;
	}

}
