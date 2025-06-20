//[FEATURE_HDSUPPORT_START]//
package com.nds.core.epg.system.hd;

import com.nds.epg.appbase.JNI;
import com.nds.epg.system.hd.HDException;
import com.nds.epg.system.hd.HDPort;
import com.nds.epg.system.hd.PortHDMI;

public class PortHDMIImpl extends HDPortImpl implements PortHDMI {

	public PortHDMIImpl() throws HDException {
		super(HDPort.PORT_HDMI);
	}

	public int getCopyProtectionStatus() throws HDException {
		final int ret = natGetCopyProtectionStatus(HDPort.PORT_HDMI);
		if (ret == JNI.ERROR) {
			throw new HDException(HDException.GET_FAILED);
		}
		return ret;
	}

	public boolean isDeviceConnected() throws HDException{
		return super.isDeviceConnected(HDPort.PORT_HDMI);
	}

	protected  static native int natGetCopyProtectionStatus(
			byte port);
}
//[FEATURE_HDSUPPORT_END]//

