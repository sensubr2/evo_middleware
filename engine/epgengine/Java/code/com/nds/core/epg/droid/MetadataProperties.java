/*****************************************************************************
 *  
Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 Metadata services         
 * 	 Task/Module Name 	:	 Metadata
 * 	 File Name			:	 MetadataProperties.java            
 * 	 Author				:	 Basawaraj B                  
 * 	 Date				:	 Aug 17, 2015           
 *****************************************************************************/
/*
 * this file contains metadata properties of event.
 * these properties would be used to set in a file 
 * so that it can be used/read later for comparing.
 */

package com.nds.core.epg.droid;

public class MetadataProperties {
	private String eventName = null;
	private String eventSynopsis = null;
	private String channelName = null;
	private int startTime;
	private int duration;
	private int rating;
	private int channelNumber;
	private int reminderStatus;
	private int genreCategory;
	private int downloadStatus;

	public void setEventName(String eventName) {
		if (eventName != null) {
			this.eventName = eventName;
		} else {
			System.out.println("invalid eventName = " + eventName);
		}
	}

	public void setStartTime(int startTime) {
		if (startTime != 0) {
			this.startTime = startTime;
		} else {
			System.out.println("invalid startTime = " + startTime);
		}
	}

	public void setDuration(int duration) {
		if (duration != 0) {
			this.duration = duration;
		} else {
			System.out.println("invalid duration = " + duration);
		}
	}

	public void setRating(int rating) {
		this.rating = rating;
	}

	public void setEventSynopsis(String synopsis) {
		if (synopsis != null) {
			this.eventSynopsis = synopsis;
		} else {
			System.out.println("invalid synopsis = " + synopsis);
		}
	}

	public void setChannelName(String channelName) {
		if (channelName != null) {
			this.channelName = channelName;
		} else {
			System.out.println("invalid channelName = " + channelName);
		}
	}

	public void setChannelNumber(int channelNumber) {
		if (channelNumber != -1) {
			this.channelNumber = channelNumber;
		} else {
			System.out.println("invalid channelNumber = " + channelNumber);
		}
	}

	public void setReminderStatus(int reminderStatus) {
		if (reminderStatus != -1) {
			this.reminderStatus = reminderStatus;
		} else {
			System.out.println("invalid reminderStatus = " + reminderStatus);
		}
	}

	public int getGenreCategory() {
		return genreCategory;
	}

	public void setGenreCategory(int genreCategory) {
		this.genreCategory = genreCategory;
	}

	public int getDownloadStatus() {
		return downloadStatus;
	}

	public void setDownloadStatus(int downloadStatus) {
		this.downloadStatus = downloadStatus;
	}

	public String getEventName() {
		return eventName;
	}

	public String getEventSynopsis() {
		return eventSynopsis;
	}

	public String getChannelName() {
		return channelName;
	}

	public int getStartTime() {
		return startTime;
	}

	public int getDuration() {
		return duration;
	}

	public int getRating() {
		return rating;
	}

	public int getChannelNumber() {
		return channelNumber;
	}

	public int getReminderStatus() {
		return reminderStatus;
	}

}