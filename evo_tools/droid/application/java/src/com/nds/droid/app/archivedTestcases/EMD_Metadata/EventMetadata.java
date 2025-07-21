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
 * 	 Project Name   	:	 EMD         
 * 	 Task/Module Name 	:	 Metadata
 * 	 File Name			:	 EventMetadata.java            
 * 	 Author				:	 Basawaraj B                  
 * 	 Date				:	 Jun 16, 2015           
 *****************************************************************************/
/*
 * this file contains metadata properties of event.
 * these properties would be used to set in a file 
 * so that it can be used/read later for comparing.
 */

package com.nds.droid.app.testcases.EMD_Metadata;


public class EventMetadata {
	private String eventName = null;	
	private int startTime;
	private int duration;	
	private int rating;
	private int type;	
	private String description = null;
	
	public void setEventName(String eventName) {
		if(eventName != null){
			this.eventName = eventName;
		}else{
			System.out.println("invalid eventName = " + eventName);
		}		
	}
	
	public void setStartTime(int startTime) {
		if(startTime != 0){
			this.startTime = startTime;
		}else{
			System.out.println("invalid startTime = " + startTime);
		}		
	}
	
	public void setDuration(int duration) {
		if(duration != 0) {
			this.duration = duration;
		}else{
			System.out.println("invalid duration = " + duration);
		}
	}
	
	public void setRating(int rating) {
		this.rating = rating;
	}
	
	public void setType(int type) {
		this.type = type;
	}
	
	public void setDescription(String description) {
		if(description != null){
			this.description = description;
		}else{
			System.out.println("invalid description = " + description);
		}
	}
	
	public String getEventName() {
		return eventName;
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

	public int getType() {
		return type;
	}

	public String getDescription() {
		return description;
	}
	
	
	
}