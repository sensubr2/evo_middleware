//[FEATURE_TELETEXT_MAGAZINE_DECODER_START]//
package com.nds.core.epg.system;

import com.nds.epg.appbase.JNI;
import com.nds.epg.system.TeletextControl;
import com.nds.epg.system.ControlException;

public class TeletextControlImpl implements TeletextControl {

	public void enableDisplayTeletext(final boolean teletextMode)
			throws ControlException {
		if (JNI.ERROR == natEnableDisplayTeletext(teletextMode)) {
			throw new ControlException(ControlException.SET_OPERATION_FAILED);
		}
	}

	public void sendTeletextKey(final int keyToSend) throws ControlException {
		if (JNI.ERROR == natSendTeletextKey(keyToSend)) {
			throw new ControlException(ControlException.OPERATION_UNSUPPORTED);
		}
	}

	public void setTeletextTransparencyLevel(final int transparencyLevel)
			throws ControlException {
		if (JNI.ERROR == natSetTeletextTransparencyLevel(transparencyLevel)) {
			throw new ControlException(ControlException.SET_OPERATION_FAILED);
		}
	}

	private static native int natEnableDisplayTeletext(boolean teletextMode);

	private static native int natSendTeletextKey(int keyToSend);

	private static native int natSetTeletextTransparencyLevel(
			int transparencyLevel);

}
//[FEATURE_TELETEXT_MAGAZINE_DECODER_END]//
