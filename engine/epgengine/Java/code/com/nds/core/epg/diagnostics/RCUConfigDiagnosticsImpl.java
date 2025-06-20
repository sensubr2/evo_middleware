//[FEATURE_REMOTE_QUICKSET_START]//
package com.nds.core.epg.diagnostics;

import com.nds.epg.appbase.JNI;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.RCUConfigDiagnostics;
import com.nds.epg.rcuconfig.RCUConfigError;
import com.nds.epg.rcuconfig.RCUConfigException;
import com.nds.epg.rcuconfig.RCUProperties;

public class RCUConfigDiagnosticsImpl implements RCUConfigDiagnostics {

	public RCUConfigDiagnosticsImpl() {

	}

	public String getVendorInfo() throws DiagnosticsException {
		RCUConfigError rcuConfigError = new RCUConfigError();
		final Integer exceptionId = new Integer(0);

		final String vendorInfo = natgetVendorInfo(exceptionId, rcuConfigError);
		if (vendorInfo == null) {
			throw new DiagnosticsException(exceptionId.intValue()); //rcuConfigError
		}
		return vendorInfo;

	}

	public RCUProperties getRCUProperties(int remoteType, byte[] address) throws DiagnosticsException{
		RCUProperties data = new RCUProperties();
		RCUConfigError rcuConfigError = new RCUConfigError();

		final int ret = natGetRCUProperties(address, data, rcuConfigError);

		if (ret != JNI.OK) {
			throw new DiagnosticsException(ret); //rcuConfigError
		}
		return data;
	}
	private native String natgetVendorInfo(Integer exceptionId, RCUConfigError rcuConfigError);
	private native int natGetRCUProperties(byte[] address, RCUProperties data, RCUConfigError rcuConfigError);
}
//[FEATURE_REMOTE_QUICKSET_END]//
