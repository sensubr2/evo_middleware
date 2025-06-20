package com.nds.core.epg.xtvsi.plannerupdateproxy;

import com.nds.epg.ppm.PlannerReminderEvent;
import com.nds.epg.xtvsi.ReminderNotificationType;

/**
 * The Class XTVReminderNotificationMapper
 * <p>
 * To avoid having two implementations in EPG for listening planner events
 * through XTVManagaer/PPMManager, unified planner listeners being implemented
 * in XTVSI package. <code>XTVUpdateNotificationHandler</code> makes
 * <code>PlannerUpdateEvent</code> from XTVmanager update listener
 * </p>
 * @author jatindera
 */
class XTVReminderNotificationMapper {

	/**
	 * Gets the remind notification type.
	 *
	 * @param xtvRemindNotifcationType the xtv remind notifcation type
	 * @return the remind notification type
	 */
	static int getRemindNotificationType(int xtvRemindNotifcationType) {
		int plannerRemindNotificationType = -1;
		switch (xtvRemindNotifcationType) {
		case ReminderNotificationType.REMINDER:
			plannerRemindNotificationType = PlannerReminderEvent.PLANNER_REMINDER_NOTIFICATION_TYPE_REMINDER;
			break;
		case ReminderNotificationType.TUNE:
			plannerRemindNotificationType = PlannerReminderEvent.PLANNER_REMINDER_NOTIFICATION_TYPE_AUTO_TUNE;
			break;
		}
		return plannerRemindNotificationType;
	}
}
