package com.nds.droid.app.helper.toolValidation;

public class EventInfo {
	
	public static final int RESOLUTION_TYPE_SD = 1;
	public static final int RESOLUTION_TYPE_HD = 2;
	public static final int RESOLUTION_TYPE_3D_HD = 3;
	
	public static final int RECORD_STATUS_SCHEDULED_TO_RECORD = 1;
	public static final int RECORD_STATUS_RECORDING = 2;
	public static final int RECORD_STATUS_PARTIAL_RECORDED = 3;
	public static final int RECORD_STATUS_FAILED_TO_RECORD = 4;
	public static final int RECORD_STATUS_FULLY_RECORDED = 5;
	public static final int RECORD_STATUS_PARTIAL_RECORDING = 6;
		
	private String eventName = null;
	private String channelName = null;
	private int logicalChannel = 0;
	private int streamResolutionType = 0;
	private int recordStatus = 0;
	private int startTime = 0;
	private int recordDuration = 0;
	private int seriesID = 0;
	
	private boolean isViewed = false;
	private boolean isSeries = false;
	
	public String getEventName() {
		return eventName;
	}
	public void setEventName(String eventName) {
		this.eventName = eventName;
	}
	public String getChannelName() {
		return channelName;
	}
	public void setChannelName(String channelName) {
		this.channelName = channelName;
	}
	public int getLogicalChannel() {
		return logicalChannel;
	}
	public void setLogicalChannel(int logicalChannel) {
		this.logicalChannel = logicalChannel;
	}
	public int getStreamResolutionType() {
		return streamResolutionType;
	}
	public void setStreamResolutionType(int streamResolutionType) {
		this.streamResolutionType = streamResolutionType;
	}
	public int getRecordStatus() {
		return recordStatus;
	}
	public void setRecordStatus(int recordStatus) {
		this.recordStatus = recordStatus;
	}
	public int getStartTime() {
		return startTime;
	}
	public void setStartTime(int startTime) {
		this.startTime = startTime;
	}
	public int getRecordDuration() {
		return recordDuration;
	}
	public void setRecordDuration(int recordDuration) {
		this.recordDuration = recordDuration;
	}
	public boolean isViewed() {
		return isViewed;
	}
	public void setViewed(boolean isViewed) {
		this.isViewed = isViewed;
	}
	public boolean isSeries() {
		return isSeries;
	}
	public void setSeries(boolean isSeries) {
		this.isSeries = isSeries;
	}
	public int getSeriesID() {
		return seriesID;
	}
	public void setSeriesID(int seriesID) {
		this.seriesID = seriesID;
	}
		
}
