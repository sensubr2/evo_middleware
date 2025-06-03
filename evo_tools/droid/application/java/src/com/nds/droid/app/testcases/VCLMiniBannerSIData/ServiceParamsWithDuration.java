package com.nds.droid.app.testcases.VCLMiniBannerSIData;

public class ServiceParamsWithDuration {
	private int channelNumber;
	private int channelDeliveryType;
	private int startTimeOfDay;
	private int endTimeOfday;

	public ServiceParamsWithDuration(int channelNumber, int channelDeliveryType,
			int startTimeOfDay, int endTimeOfday) {
		super();
		this.channelNumber = channelNumber;
		this.channelDeliveryType = channelDeliveryType;
		this.startTimeOfDay = startTimeOfDay;
		this.endTimeOfday = endTimeOfday;
	}
	
	public int getChannelNumber() {
		return channelNumber;
	}
		
	public int getChannelDeliveryType() {
		return channelDeliveryType;
	}
	
	
	public int getStartTimeOfDay() {
		return startTimeOfDay;
	}
	
	
	public int getEndTimeOfday() {
		return endTimeOfday;
	}
		
}
