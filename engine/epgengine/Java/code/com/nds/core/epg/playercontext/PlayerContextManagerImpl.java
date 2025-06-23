/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  PiP                                                  *
 *  Task/Module Name    :  com.nds.core.epg.playercontext                       *
 *  File Name           :  PlayerContextManagerImpl.java                        *
 *  Author              :  Ashwin N                                             *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to manage and control Player Contexts      *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.core.epg.playercontext;

import com.nds.epg.appbase.JNI;
import com.nds.epg.playercontext.ContextSwapStatusListener;
import com.nds.epg.playercontext.PlayerContext;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.PlayerContextManager;

public class PlayerContextManagerImpl extends PlayerContextManager {

	protected static final int CONTEXT_ID_INVALID = 0xFFFF;

	private PlayerContextSwapHandler swapHandler = null;
	private ContextSwapStatusListener swapListener = null;

	public PlayerContextManagerImpl() {
		super();
	}

	public PlayerContext[] getContext() throws PlayerContextException {

		PlayerContext[] playerContextArray = null;
		int ret = 0;
		ret = natGetNumberOfContexts();

		if (ret > 0) {
			playerContextArray = new PlayerContext[ret];

			for (int i = 0; i < ret; i++) {
				playerContextArray[i] = new PlayerContextImpl(
						PlayerContextManagerImpl.CONTEXT_ID_INVALID);
			}

			if (natGetPlayerContextArray(playerContextArray) != JNI.OK) {
				throw new PlayerContextException(
						PlayerContextException.GET_FAILED);
			}

		} else {
			throw new PlayerContextException(PlayerContextException.GET_FAILED);
		}
		return playerContextArray;
	}

	public PlayerContext getContext(final int contextID)
			throws PlayerContextException {

		if (false == natIsValidContextID(contextID)) {
			throw new PlayerContextException(
					PlayerContextException.INVALID_DATA);
		}
		return new PlayerContextImpl(contextID);
	}

	public void swapContext(final PlayerContext context1,
			final PlayerContext context2,
			final ContextSwapStatusListener listener)
			throws PlayerContextException {

		if ((context1 == null) || (context2 == null) || (listener == null)) {
			throw new IllegalArgumentException();
		}

		if (context1.getContextID() == context2.getContextID()) {
			throw new PlayerContextException(
					PlayerContextException.INVALID_DATA);
		}

		if (null == swapHandler) {
			swapHandler = new PlayerContextSwapHandler();
			natSetSwapCallBack(swapHandler);
		}

		final int ret = natSwapContext(context1.getContextID(),
				context2.getContextID());
		if (PlayerContextException.STREAM_TRANSITION_IN_PROGRESS == ret) {
			throw new PlayerContextException(
					PlayerContextException.STREAM_TRANSITION_IN_PROGRESS);
		} else if (JNI.OK != ret) {
			throw new PlayerContextException(PlayerContextException.SWAP_FAILED);
		}
		swapListener = listener;
	}

	private native void natSetSwapCallBack(PlayerContextSwapHandler swapHandler);

	private native int natGetNumberOfContexts();

	private native int natGetPlayerContextArray(
			PlayerContext[] playerContextArray);

	private native boolean natIsValidContextID(int contextID);

	private native int natSwapContext(int contextID1, int contextID2);

	private class PlayerContextSwapHandler {

		private void swapEvent(final int swapStatus) {
			if (null != swapListener) {
				swapListener.notifySwapStatus(swapStatus);
				swapListener = null;
			}
			natSetSwapCallBack(null);
			swapHandler = null;
		}

		public PlayerContextSwapHandler() {
			super();
		}

	}
}
