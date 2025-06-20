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
 *  Originated          :  Mapper functions for converting XTV record event to PPM event 
 *
 ******************************************************************************/
package com.nds.core.epg.xtvsi.plannerupdateproxy;

import com.nds.epg.ppm.PlannerRecordEvent;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.RecordReasonCode;

/**
 * The Class XTVRecordNotificationMapper.
 */
class XTVRecordNotificationMapper {

	/**
	 * Gets the record notification type.
	 * 
	 * @param xtvNotificationType
	 *            the xtv notification type
	 * @return the record notification type
	 */
	static int getRecordNotificationType(int xtvNotificationType) {
		int recordNotificationType = -1;
		switch (xtvNotificationType) {
		case RecordNotificationType.RECORD_STARTED:
			recordNotificationType = PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED;
			break;
		case RecordNotificationType.RECORD_STOPED:
			recordNotificationType = PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED;
			break;
		case RecordNotificationType.RECORD_FAILED:
			recordNotificationType = PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED;
			break;
        default:
            break;
		}
		return recordNotificationType;
	}

	/**
	 * Gets the ppm reason code corresponding to the xtv reason code.
	 * 
	 * @param xtvRecordReasonCode
	 * @return
	 */
	static int getRecordReasonCode(int xtvRecordReasonCode) {
		int recordReasonCode = -1;
		switch (xtvRecordReasonCode) {
		case RecordReasonCode.MOVED_TO_PAST:
			recordReasonCode = com.nds.epg.ppm.RecordReasonCode.MOVED_TO_PAST;
			break;
		default:
			recordReasonCode = xtvRecordReasonCode;
			break;
		}
		return recordReasonCode;
	}
}
