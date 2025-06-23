//[FEATURE_HDSUPPORT_START]//
package com.nds.core.epg.system.hd;


import com.nds.epg.system.hd.HDException;
import com.nds.epg.system.hd.HDPort;
import com.nds.epg.system.hd.PortYpbPr;

public class PortYpbPrImpl extends HDPortImpl implements PortYpbPr {
	public PortYpbPrImpl() throws HDException{
		super(HDPort.PORT_YpbPr);
	}
}
//[FEATURE_HDSUPPORT_END]//

