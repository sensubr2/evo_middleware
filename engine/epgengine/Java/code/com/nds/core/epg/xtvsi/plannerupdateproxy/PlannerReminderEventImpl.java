package com.nds.core.epg.xtvsi.plannerupdateproxy;

import com.nds.epg.appbase.Locator;
import com.nds.epg.ppm.PlannerReminderEvent;


/**
 * The Class PlannerReminderEventImpl, implementation class for unified planner
 * event update interface <code>PlannerReminderEvent</code>
 * <p>
 * To avoid having two implementations in EPG for listening planner events
 * through XTVManagaer/PPMManager, unified planner listeners being implemented
 * in XTVSI package. <code>XTVUpdateNotificationHandler</code> makes
 * <code>PlannerUpdateEvent</code> from XTVmanager update listener
 * </p>
 * @author jatindera
 */
public class PlannerReminderEventImpl implements PlannerReminderEvent {

	/** The locator. */
	private Locator locator;
	
	/** The rem notification type. */
	private int remNotificationType;

	/**
	 * Instantiates a new planner reminder event impl.
	 *
	 * @param locator the locator
	 * @param remNotificationType the rem notification type
	 */
	PlannerReminderEventImpl(Locator locator, int remNotificationType) {
		this.locator = locator;
		this.remNotificationType = remNotificationType;
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.ppm.PlannerEvent#getLocator()
	 */
	public Locator getLocator() {
		return locator;
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.ppm.PlannerReminderEvent#getNotificationType()
	 */
	public int getNotificationType() {
		return remNotificationType;
	}

}
