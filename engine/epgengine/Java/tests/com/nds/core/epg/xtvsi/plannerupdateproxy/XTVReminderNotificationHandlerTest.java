package com.nds.core.epg.xtvsi.plannerupdateproxy;

import junit.framework.Assert;

import org.junit.After;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.mockito.Mockito;
import org.powermock.api.mockito.PowerMockito;
import org.powermock.core.classloader.annotations.PrepareForTest;
import org.powermock.modules.junit4.PowerMockRunner;
import org.powermock.reflect.Whitebox;

import com.nds.core.epg.xtvsi.plannerupdateproxy.XTVPlannerUpdateManagerImpl.PlannerEventListenerListProvider;
import com.nds.core.epg.xtvsi.plannerupdateproxy.XTVPlannerUpdateManagerImpl.PlannerEventListenerStatus;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.ppm.IPlannerManagerConstants;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerReminderEvent;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.ReminderNotificationType;
import com.nds.epg.xtvsi.XTVManager;

@RunWith(PowerMockRunner.class)
@PrepareForTest({ XTVManager.class, XTVReminderNotificationHandler.class })
public class XTVReminderNotificationHandlerTest {

	private XTVReminderNotificationHandler handler;
	private PlannerEventListenerListProvider listProvider;
	private PlannerEvent plannerEvent;

	@Before
	public void onStartUp() {
		listProvider = Mockito.mock(PlannerEventListenerListProvider.class);
		handler = new XTVReminderNotificationHandler(listProvider);
		mockXTVManager();
	}

	@After
	public void onTearDown() {
		plannerEvent = null;
		listProvider = null;
		handler = null;
	}

	@Test
	public void testRegisterationFowReminderMask_OneTime()
			throws InvalidParameterException {
		handler.register(IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_REMINDER_MASK);
		Mockito.verify(XTVManager.getInstance()).registerReminderListener(
				handler);
	}

	@Test
	public void testRegisterationFowReminderMask_TwoTimes()
			throws InvalidParameterException {
		handler.register(IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_REMINDER_MASK);
		Mockito.verify(XTVManager.getInstance()).registerReminderListener(
				handler);
		handler.register(IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_REMINDER_MASK);
		Mockito.verifyZeroInteractions(XTVManager.getInstance());
	}

	@Test
	public void testNoRegisterationFowNonReminderMask() {
		handler.register(IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_RECORD_MASK);
		Mockito.verifyZeroInteractions(XTVManager.getInstance());
	}

	@Test
	public void testDeregisterWithNonReminderMask() {
		Whitebox.setInternalState(handler, "isRegistered", true);
		handler.deregister(IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_RECORD_MASK);
		Mockito.verifyZeroInteractions(XTVManager.getInstance());
	}

	@Test
	public void testDeregisterWithReminderMask_whenNoReminderMaskInList()
			throws InvalidParameterException {
		Whitebox.setInternalState(handler, "isRegistered", true);
		PlannerEventListenerStatus[] list = new PlannerEventListenerStatus[] { new XTVPlannerUpdateManagerImpl().new PlannerEventListenerStatus(
				null, IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_RECORD_MASK) };
		Mockito.when(listProvider.getPlannerEventListnerList())
				.thenReturn(list);
		handler.deregister(IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_REMINDER_MASK);
		Mockito.verify(XTVManager.getInstance()).deRegisterReminderListener(
				handler);
	}

	@Test
	public void testDeregisterWithReminderMask_whenReminderMaskInList()
			throws InvalidParameterException {
		Whitebox.setInternalState(handler, "isRegistered", true);
		PlannerEventListenerStatus[] list = new PlannerEventListenerStatus[] { new XTVPlannerUpdateManagerImpl().new PlannerEventListenerStatus(
				null,
				IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_REMINDER_MASK) };
		Mockito.when(listProvider.getPlannerEventListnerList())
				.thenReturn(list);
		handler.deregister(IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_REMINDER_MASK);
		Mockito.verifyZeroInteractions(XTVManager.getInstance());
	}

	@Test
	public void testReminderNotification_forReminder() {
		PlannerEventListenerStatus[] list = new PlannerEventListenerStatus[] { new XTVPlannerUpdateManagerImpl().new PlannerEventListenerStatus(
				new PlannerEventListenerImpl(),
				IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_REMINDER_MASK) };
		Mockito.when(listProvider.getPlannerEventListnerList())
				.thenReturn(list);
		EventLocator eventLocator = Mockito.mock(EventLocator.class);
		handler.reminderNotification(eventLocator, ReminderNotificationType.REMINDER);
		PlannerReminderEvent reminderEvent = (PlannerReminderEvent)plannerEvent; 
		Assert.assertEquals(ReminderNotificationType.REMINDER, reminderEvent.getNotificationType());
		Assert.assertEquals(eventLocator, reminderEvent.getLocator());
	}

	@Test
	public void testReminderNotification_forAutoTune() {
		PlannerEventListenerStatus[] list = new PlannerEventListenerStatus[] { new XTVPlannerUpdateManagerImpl().new PlannerEventListenerStatus(
				new PlannerEventListenerImpl(),
				IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_REMINDER_MASK) };
		Mockito.when(listProvider.getPlannerEventListnerList())
				.thenReturn(list);
		EventLocator eventLocator = Mockito.mock(EventLocator.class);
		handler.reminderNotification(eventLocator, ReminderNotificationType.TUNE);
		PlannerReminderEvent reminderEvent = (PlannerReminderEvent)plannerEvent; 
		Assert.assertEquals(ReminderNotificationType.TUNE, reminderEvent.getNotificationType());
		Assert.assertEquals(eventLocator, reminderEvent.getLocator());
	}
	
	private void mockXTVManager() {
		PowerMockito.mockStatic(XTVManager.class);
		XTVManager mockManager = Mockito.mock(XTVManager.class);
		Mockito.when(XTVManager.getInstance()).thenReturn(mockManager);

	}

	private class PlannerEventListenerImpl implements PlannerEventListener {

		public void onPlannerEvent(PlannerEvent plannerEvent) {
			XTVReminderNotificationHandlerTest.this.plannerEvent = plannerEvent;
		}

	}
}
