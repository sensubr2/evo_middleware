/****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Unified planner update
 *  Task/Module Name    :  com.nds.core.epg.xtvsi.plannerupdateproxy
 *  File Name           :  XTVRecordNotificationMapper.java
 *  Author              :  Jatinder Pal
 *  Originated          :  Mapper functions for converting XTV update event to PPM event 
 *
 ******************************************************************************/
package com.nds.core.epg.xtvsi.plannerupdateproxy;

import com.nds.epg.ppm.IPlannerManagerConstants;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVEventPropertyType;
import com.nds.epg.xtvsi.XTVManager;

abstract class XTVUpdateNotificationMapper {

	/**
	 * Gets PPM notification type from PPM event type
	 * 
	 * @param xtvType
	 * @return int
	 */
	static int getPlannerUpdateEventType(int xtvType) {
		int eventType = -1;
		switch (xtvType) {
		case XTVEventNotificationType.BOOKED:
			eventType = PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_BOOKED;
			break;
		case XTVEventNotificationType.UPDATED:
			eventType = PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_UPDATED;
			break;
		case XTVEventNotificationType.CANCELED:
			eventType = PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_CANCELLED;
			break;
        default:
            break;
		}
		return eventType;
	}

	/**
	 * Gets the PPM booking type from XTV booking type
	 * 
	 * @param xtvType
	 * @param eventPropertyType
	 * @return planner bookingType
	 */
	static int getEventBookingType(int xtvType, int eventPropertyType) {
		int bookingType = -1;
		if (xtvType == XTVEventNotificationType.BOOKED
			|| xtvType == XTVEventNotificationType.CANCELED 
			|| xtvType == XTVEventNotificationType.UPDATED) {
			switch (eventPropertyType) {
			case BookingType.REMIND:
			case BookingType.AUTO_TUNE_REMIND:
				bookingType = PlannerParam.BookingType.REMIND;
				break;
			case BookingType.REMOTE_BOOK_REMIND:
				bookingType = PlannerParam.BookingType.REMOTE_REMIND;
				break;
			case BookingType.MANUAL_RECORD:
			case BookingType.SCHEDULER_RECORD:
			case BookingType.SERIES_RECORD:
				bookingType = PlannerParam.BookingType.RECORD;
				break;
			case BookingType.REMOTE_BOOK_RECORD:
				bookingType = PlannerParam.BookingType.REMOTE_RECORD;
				break;
			case BookingType.CONTENT_DOWNLOAD:
				bookingType = PlannerParam.BookingType.CONTENT_DOWNLOAD;
				break;
			case BookingType.REMOTE_BOOK_CONTENT_DOWNLOAD:
				bookingType = PlannerParam.BookingType.REMOTE_CONTENT_DOWNLOAD;
				break;
			case BookingType.XPUSH:
				bookingType = PlannerParam.BookingType.XPUSH;
				break;
			default:
				break;
			}
		}
		return bookingType;
	}

	/**
	 * Gets the PPM booking type from XTV booking type
	 * 
	 * @param xtvType
	 * @param eventPropertyType
	 * @return planner bookingStrategy
	 */
	static int getEventBookingStrategy(int xtvType, int eventPropertyType) {
		int bookingStrategy = -1;
		if (xtvType == XTVEventNotificationType.BOOKED
			|| xtvType == XTVEventNotificationType.CANCELED
			|| xtvType == XTVEventNotificationType.UPDATED) {
			switch (eventPropertyType) {
			case BookingType.REMIND:
			case BookingType.REMOTE_BOOK_REMIND:
			case BookingType.AUTO_TUNE_REMIND:
			case BookingType.SCHEDULER_RECORD:
			case BookingType.REMOTE_BOOK_RECORD:
			case BookingType.SERIES_RECORD:
			case BookingType.XPUSH:
				bookingStrategy = PlannerParam.BookingStrategy.SCHEDULE;
				break;
			case BookingType.MANUAL_RECORD:
				bookingStrategy = PlannerParam.BookingStrategy.TIMEBASE;
				break;
			case BookingType.CONTENT_DOWNLOAD:
			case BookingType.REMOTE_BOOK_CONTENT_DOWNLOAD:
				bookingStrategy = PlannerParam.BookingStrategy.ON_DEMAND;
				break;
			default:
				break;
			}
		}
		return bookingStrategy;
	}

	/**
	 * Gets the PPM booking type from XTV booking type
	 * 
	 * @param xtvType
	 * @param eventPropertyType
	 * @return planner bookingRecurrence
	 */
	static int getEventBookingRecurrence(int xtvType, int eventPropertyType) {
		int bookingRecurrence = -1;
		if (xtvType == XTVEventNotificationType.BOOKED
			|| xtvType == XTVEventNotificationType.CANCELED
			|| xtvType == XTVEventNotificationType.UPDATED) {
			switch (eventPropertyType) {
			case BookingType.REMIND:
			case BookingType.AUTO_TUNE_REMIND:
			case BookingType.SCHEDULER_RECORD:
			case BookingType.CONTENT_DOWNLOAD:
			case BookingType.REMOTE_BOOK_CONTENT_DOWNLOAD:
			case BookingType.MANUAL_RECORD:
			case BookingType.REMOTE_BOOK_REMIND:
			case BookingType.REMOTE_BOOK_RECORD:                
				bookingRecurrence = PlannerParam.BookingRecurrence.SINGLE;
				break;
			case BookingType.XPUSH:
			case BookingType.SERIES_RECORD:
				bookingRecurrence = PlannerParam.BookingRecurrence.MULTIPLE;
				break;
			default:
				break;
			}
		}
		return bookingRecurrence;
	}

	/**
	 * Gets unified property type from xtv type
	 * 
	 * @param xtvType
	 * @param eventPropertyType
	 * @return unified planner property type
	 */
	static int getChangedPropertyType(int xtvType, int eventPropertyType) {
		int changedProperty = -1;
		if (xtvType == XTVEventNotificationType.UPDATED) {
			switch (eventPropertyType) {
			case XTVEventPropertyType.DISK_STORE_TYPE:
				changedProperty = PlannerUpdateEvent.PLANNER_PROPERTY_CHANGE_TYPE_KEEP_FLAG;
				break;
			case XTVEventPropertyType.RECORD_DURATION:
				changedProperty = PlannerUpdateEvent.PLANNER_PROPERTY_CHANGE_TYPE_DURATION;
				break;
            default:
                break;                
			}
		}
		return changedProperty;
	}

	/**
	 * Gets XTV notification mask from PPM notification mask
	 * 
	 * @param plannerNotificationMask
	 * @return XTV notification mask
	 */
	static int getXTVNotificationMask(int plannerNotificationMask) {
		int xtvNotificationMask = -1;
		switch (plannerNotificationMask) {
		case IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_CANCELLED_MASK:
			xtvNotificationMask = XTVManager.XTV_NOTIFY_CANCELED_MASK;
			break;
		case IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK:
			xtvNotificationMask = XTVManager.XTV_NOTIFY_BOOKED_MASK;
			break;
		case IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_CHANGE_MASK:
			xtvNotificationMask = XTVManager.XTV_NOTIFY_UPDATED_MASK;
			break;
        default:
            break;            
		}
		return xtvNotificationMask;
	}

	/**
	 * Gets PPM notification mask from xtv mask
	 * 
	 * @param xtvNotificationMask
	 * @return PPM notification mask
	 */
	static int getPlannerNotificationMask(int xtvType) {
		int plannerNotificationMask = -1;
		switch (xtvType) {
		case XTVEventNotificationType.CANCELED:
			plannerNotificationMask = IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_CANCELLED_MASK;
			break;
		case XTVEventNotificationType.BOOKED:
			plannerNotificationMask = IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK;
			break;
		case XTVEventNotificationType.UPDATED:
			plannerNotificationMask = IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_CHANGE_MASK;
			break;
        default:
            break;            
		}
		return plannerNotificationMask;
	}
}
