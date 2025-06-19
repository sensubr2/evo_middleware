//[FEATURE_HDSUPPORT_START]//
package com.nds.core.epg.system.hd;

import com.nds.epg.system.hd.HDResInfo;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.hd.HDConstant;

public class HDResInfoImpl implements HDResInfo {

	/**
	 * Field for resolution
	 */
	private int resolution;

	/**
	 * Field for refresh rate
	 */
	private int refreshRate;

	/**
	 * Field indicates whether the resolution is optimal resolution or not
	 * (JNI.TRUE or JNI.FALSE)
	 */
	private int isOptimal;

	/**
	 * Field indicates whether the resolution is preffered resolution or not
	 * (JNI.TRUE or JNI.FALSE)
	 */
	public int isPreferred;

	/**
	 * Default Constructor
	 */
	public HDResInfoImpl() {
		resolution = HDConstant.RESOULUTION_PASSTHROUGH;
		refreshRate = HDConstant.RF_RATE_PASSTHROUGH;
		isOptimal = JNI.FALSE;
		isPreferred = JNI.FALSE;
	}

	/**
	 * Returns the resolution value associated with the HDResInfo object
	 * 
	 * @return byte value representing the resolution value
	 */
	public int getResolution() {
		return resolution;

	}

	/**
	 * Sets the resolution value for the HDResInfo object
	 * 
	 * @param resolution
	 *            resolution value for the HDResInfo object
	 * @see com.nds.epg.system.hd.HDConstant
	 */
	public void SetResolution(final int resolution) {
		this.resolution = resolution;
	}

	/**
	 * Returns the refresh rate associated with the HDResInfo object
	 * 
	 * @return byte value representing the refresh rate
	 */
	public int getRefreshRate() {
		return refreshRate;
	}

	/**
	 * Sets the refresh rate value for the HDResInfo object
	 * 
	 * @param refreshrate
	 *            refresh rate value for the HDResInfo object
	 * @see com.nds.epg.system.hd.HDConstant
	 * 
	 */
	public void setRefreshRate(final int refreshrate) {
		this.refreshRate = refreshrate;
	}

	/**
	 * Returns a bool indicating if the resolution is the optimal resolution for
	 * the HDMI sink device. This interface to be used only while getting the
	 * preferred resolutions from the sink device
	 * 
	 * @return boolean indicating if the resolution is the optimal one or not
	 */
	public boolean isDefaultResoulution() {
		return (isOptimal == JNI.TRUE);
	}

	/**
	 * Returns a bool indicating if the resolution is the preffered resolution
	 * of the user.
	 * 
	 * @return boolean indicating if the resolution is the preffered resolution
	 *         or not
	 */
	public boolean getPreferred() {
		return (isPreferred == JNI.TRUE);
	}

	/**
	 * Set the resolution as the preferred resolution by the user.
	 * 
	 * @param isPreferred
	 *            is set to TRUE if the resolution is to be set as preferred,
	 *            else FALSE.
	 */

	public void setAsPreferred(final boolean isPreferred) {
		this.isPreferred = isPreferred ? JNI.TRUE : JNI.FALSE;
	}
}
//[FEATURE_HDSUPPORT_END]//

