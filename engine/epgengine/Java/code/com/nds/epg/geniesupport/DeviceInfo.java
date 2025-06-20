package com.nds.epg.geniesupport;

public class DeviceInfo {
	
	/* IR/FP device */
	public static final int USER_INPUT_IF_RF_DEVICE = 0;
	
	/* RF Front end */
	public static final int RF_FRONT_END_DEVICE = 1;
	
	private int deviceType;

	public void setDevieType(int deviceType) {

		this.deviceType = deviceType;
	}
}