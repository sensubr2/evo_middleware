//[FEATURE_HDSUPPORT_START]//
package com.nds.core.epg.system.hd;

import java.util.NoSuchElementException;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.hd.HDException;
import com.nds.epg.system.hd.HDPort;
import com.nds.epg.system.hd.HDPortList;

public class HDPortListImpl extends ListIteratorImpl implements HDPortList {

	private static final byte DVI_PORT_MASK = 0x01;

	private static final byte HDMI_PORT_MASK = 0x02;

	private static final byte RGBHV_PORT_MASK = 0x04;

	private static final byte YPRPB_PORT_MASK = 0x08;

	public HDPortListImpl() throws HDException {
		final int ret = natGetHDPortList();

		if (ret == JNI.ERROR) {
			throw new HDException(HDException.LIST_CREATION_FAILED,
					"List creation Failed");
		}

		for (byte portMask = DVI_PORT_MASK; portMask <= YPRPB_PORT_MASK; portMask <<= 1) {
			byte port = (byte) 0xFF;
			if ((ret & portMask) != 0x00) {
				switch (portMask) {
				case DVI_PORT_MASK:
					port = HDPort.PORT_DVI;
					break;
				case HDMI_PORT_MASK:
					port = HDPort.PORT_HDMI;
					break;
				case RGBHV_PORT_MASK:
					port = HDPort.PORT_RGBHV;
					break;
				case YPRPB_PORT_MASK:
					port = HDPort.PORT_YpbPr;
					break;
				default:
					break;
				}
				getPortObjectFromPortId(port);
			}
		}
	}

	private void getPortObjectFromPortId(final byte port) {
		HDPort iPort = null;
		try {
			switch (port) {
			case HDPort.PORT_HDMI:
				iPort = new PortHDMIImpl();
				break;
			case HDPort.PORT_DVI:
				iPort = new PortDVIImpl();
				break;
			case HDPort.PORT_YpbPr:
				iPort = new PortYpbPrImpl();
				break;
			case HDPort.PORT_RGBHV:
				iPort = new PortRGBHVImpl();
				break;
			default:
				break;

			}
			addPortToList(iPort);
		} catch (HDException hdException) {
			throw new NoSuchElementException();
		}
	}

	private void addPortToList(final Object obj) {
		super.addElement(obj);
	}

	private static native int natGetHDPortList();

}
//[FEATURE_HDSUPPORT_END]//

