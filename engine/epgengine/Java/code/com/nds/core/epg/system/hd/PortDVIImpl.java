//[FEATURE_HDSUPPORT_START]//
package com.nds.core.epg.system.hd;

import com.nds.epg.system.hd.HDException;
import com.nds.epg.system.hd.HDPort;
import com.nds.epg.system.hd.PortDVI;

public class PortDVIImpl extends HDPortImpl implements PortDVI {

	public PortDVIImpl() throws HDException {
		super(HDPort.PORT_DVI);
	}

	public boolean isDeviceConnected() throws HDException {

		return super.isDeviceConnected(HDPort.PORT_DVI);
	}

}
//[FEATURE_HDSUPPORT_END]//

