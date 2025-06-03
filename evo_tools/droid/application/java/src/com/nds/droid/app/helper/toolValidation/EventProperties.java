package com.nds.droid.app.helper.toolValidation;

public class EventProperties {
	
	public static final int INVALID = -1;
	public static final int DELETED = 0;
	public static final int PROGRAMID = 1;
	public static final int SCHEDULED_START_TIME = 2;
	public static final int SCHEDULED_DURATION = 3;
	public static final int EVENT_STATUS = 4;
	public static final int EVENT_NAME = 5;
	public static final int CHANNEL_NAME = 6;
	public static final int GENRE = 7;
	public static final int SUB_GENRE = 8;
	public static final int RATING = 9;
	public static final int LANGUAGE = 10;
	public static final int LOGICAL_CHANNEL= 11;
	public static final int EXPIRATION_TIME = 12;
	public static final int INTERNAL_RECORD_STATUS = 13;
	public static final int RECORD_REASON = 14;
	public static final int SERIES_ID = 15;
	public static final int REMIND_STATUS = 16;
	public static final int LOCAL_RECORD_TIME = 17;
	public static final int STREAM_DEFINITION_TYPE = 18;
	public static final int BOOKING_TYPE = 19;
	public static final int DISK_QUOTA_ID= 20;
	public static final int RECORD_BOOKING_STATUS = 21;
	public static final int REMINDER_BOOKING_STATUS = 22;
	public static final int DOWNLOAD_BOOKING_STATUS = 23;
	public static final int CONTENT_PARTIAL_STATUS = 24;
	public static final int DURATION_REAL = 25;
	public static final int VIEWED_STATUS = 26;//In Excel it is Extended Status 2nd bit
	public static final int SERIES_STATUS = 27;

	public static int getPropertyValue(String property){
		int val = INVALID;
		EventProperties eventProperties = new EventProperties();
		if(property != null){
			
			String prop = property.toUpperCase();
			
			if(prop.equals("RECORD VALID")){
				val = EventProperties.DELETED;
			} else if(prop.equals("PROGRAM ID")){
				val = EventProperties.PROGRAMID;
			} else if(prop.equals("SCHEDULED START TIME")){
				val = EventProperties.SCHEDULED_START_TIME;
			} else if(prop.equals("SCHEDULED DURATION")){
				val = EventProperties.SCHEDULED_DURATION;
			} else if(prop.equals("EVENT STATUS")){
				val = EventProperties.EVENT_STATUS;
			} else if(prop.equals("EVENT NAME")){
				val = EventProperties.EVENT_NAME;
			} else if(prop.equals("CHANNEL NAME")){
				val = EventProperties.CHANNEL_NAME;
			} else if(prop.equals("GENRE")){
				val = EventProperties.GENRE;
			} else if(prop.equals("SUBGENRE")){
				val = EventProperties.SUB_GENRE;
			} else if(prop.equals("RATING")){
				val = EventProperties.RATING;
			} else if(prop.equals("LANGUAGE")){
				val = EventProperties.LANGUAGE;
			} else if(prop.equals("LOGICAL CHANNEL")){
				val = EventProperties.LOGICAL_CHANNEL;
			} else if(prop.equals("EXPIRATION TIME")){
				val = EventProperties.EXPIRATION_TIME;
			} else if(prop.equals("INTERNAL RECORD STATUS")){
				val = EventProperties.INTERNAL_RECORD_STATUS;
			} else if(prop.equals("RECORD REASON")){
				val = EventProperties.RECORD_REASON;
			} else if(prop.equals("SERIES ID")){
				val = EventProperties.SERIES_ID;
			} else if(prop.equals("REMIND STATUS")){
				val = EventProperties.REMIND_STATUS;
			} else if(prop.equals("LOCAL RECORD TIME")){
				val = EventProperties.LOCAL_RECORD_TIME;
			} else if(prop.equals("STREAM DEFINITION TYPE")){
				val = EventProperties.STREAM_DEFINITION_TYPE;
			} else if(prop.equals("BOOKING TYPE")){
				val = EventProperties.BOOKING_TYPE;
			} else if(prop.equals("DISK QUOTA ID")){
				val = EventProperties.DISK_QUOTA_ID;
			} else if(eventProperties.contains(prop, "RECORD BOOKING STATUS")){
				val = EventProperties.RECORD_BOOKING_STATUS;
			} else if(eventProperties.contains(prop, "REMINDER BOOKING STATUS")){
				val = EventProperties.REMINDER_BOOKING_STATUS;
			} else if(eventProperties.contains(prop, "DOWNLOAD BOOKING STATUS")){
				val = EventProperties.DOWNLOAD_BOOKING_STATUS;
			} else if(eventProperties.contains(prop, "CONTENT PARTIAL STATUS")){
				val = EventProperties.CONTENT_PARTIAL_STATUS;
			} else if(eventProperties.contains(prop, "DURATION REAL")){
				val = EventProperties.DURATION_REAL;
			} else if(eventProperties.contains(prop, "EXTENDED STATUS")){
				val = EventProperties.VIEWED_STATUS;
			} else if(eventProperties.contains(prop, "VIEWED STATUS")){
				val = EventProperties.VIEWED_STATUS;
			} else if(eventProperties.contains(prop, "SERIES ID")){
				val = EventProperties.SERIES_STATUS;
			} else if(eventProperties.contains(prop, "SERIES STATUS")){
				val = EventProperties.SERIES_STATUS;
			} else if(eventProperties.contains(prop, "RECORDED DURATION")){
				val = EventProperties.DURATION_REAL;
			} else {
				//System.out.println(prop.equalsIgnoreCase("RECORD BOOKING STATUS"));
			}
			
		}
				
		return val;
	}
	
	public boolean contains(String parent, String child){
		
		boolean status = false;
		
		if( (parent != null) && (child != null)){
			parent = parent.toUpperCase();
			child = child.toUpperCase();
			
			status = parent.indexOf(child) > -1;
			
		}
		return status;
	}
	
}
