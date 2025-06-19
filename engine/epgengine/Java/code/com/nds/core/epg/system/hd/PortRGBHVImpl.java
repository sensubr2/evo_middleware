//[FEATURE_HDSUPPORT_START]//
package com.nds.core.epg.system.hd;

import com.nds.epg.system.hd.HDException;
import com.nds.epg.system.hd.HDPort;
import com.nds.epg.system.hd.PortRGBHV;

public class PortRGBHVImpl extends HDPortImpl implements PortRGBHV {
	
	public PortRGBHVImpl() throws HDException{
		super(HDPort.PORT_RGBHV);
	}
}
//[FEATURE_HDSUPPORT_END]//

