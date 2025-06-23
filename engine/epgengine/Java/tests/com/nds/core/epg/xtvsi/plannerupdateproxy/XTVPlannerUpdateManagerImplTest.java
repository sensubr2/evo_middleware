package com.nds.core.epg.xtvsi.plannerupdateproxy;

import org.junit.After;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.mockito.Mockito;
import org.powermock.api.mockito.PowerMockito;
import org.powermock.core.classloader.annotations.PrepareForTest;
import org.powermock.modules.junit4.PowerMockRunner;
import org.powermock.reflect.Whitebox;

import com.nds.core.epg.xtvsi.plannerupdateproxy.XTVPlannerUpdateManagerImpl.PlannerEventListenerStatus;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.ppm.IPlannerManagerConstants;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerRecordEvent;
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;

@RunWith(PowerMockRunner.class)
@PrepareForTest({ XTVManager.class, XTVPlannerUpdateManagerImpl.class,
		XTVUpdateNotificationHandler.class })
public class XTVPlannerUpdateManagerImplTest {
	private XTVPlannerUpdateManagerImpl pUpdateManager;

	@Before
	public void setup() {
		pUpdateManager = new XTVPlannerUpdateManagerImpl();
	}

	@After
	public void tearDown() {
		pUpdateManager = null;
	}

	@Test(expected = IllegalArgumentException.class)
	public void testRegister_NewRegistrationwithNullListener()
			throws InvalidParameterException {
		int plannerNotificationMask = IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK;
		XTVManager xtvManager = mockXTVManager();

		pUpdateManager.addPlannerEventListener(plannerNotificationMask, null);
	}

	@Test(expected = IllegalArgumentException.class)
	public void testDeRegister_NewDeRegistrationNullListener()
			throws InvalidParameterException {
		int plannerNotificationMask = IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK;
		XTVManager xtvManager = mockXTVManager();

		pUpdateManager
				.removePlannerEventListener(plannerNotificationMask, null);
	}

	@Test
	public void testRegister_withUnsupportedMask()
			throws InvalidParameterException {
		int plannerNotificationMask = 0x8000;
		XTVManager xtvManager = mockXTVManager();
		PlannerEventListener listener = Mockito
				.mock(PlannerEventListener.class);

		pUpdateManager.addPlannerEventListener(plannerNotificationMask,
				listener);

		XTVNotificationHandler notificationHandlers[] = Whitebox
				.getInternalState(pUpdateManager, "notificationHandlers");

		Mockito.verify(xtvManager, Mockito.never())
				.registerRecordListener(
						(com.nds.core.epg.xtvsi.plannerupdateproxy.XTVRecordNotificationHandler) notificationHandlers[1]);

		Mockito.verify(xtvManager, Mockito.never())
				.registerXTVListener(
						XTVManager.XTV_NOTIFY_ALL_MASK,
						(com.nds.core.epg.xtvsi.plannerupdateproxy.XTVUpdateNotificationHandler) notificationHandlers[0]);
	}

	@Test
	public void testRegister_NewRegistration() throws InvalidParameterException {
		int plannerNotificationMask = IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK;
		XTVManager xtvManager = mockXTVManager();
		PlannerEventListener listener = Mockito
				.mock(PlannerEventListener.class);

		pUpdateManager.addPlannerEventListener(plannerNotificationMask,
				listener);

		XTVNotificationHandler notificationHandlers[] = Whitebox
				.getInternalState(pUpdateManager, "notificationHandlers");

		Mockito.verify(xtvManager, Mockito.never())
				.registerRecordListener(
						(com.nds.core.epg.xtvsi.plannerupdateproxy.XTVRecordNotificationHandler) notificationHandlers[1]);

		Mockito.verify(xtvManager)
				.registerXTVListener(
						XTVManager.XTV_NOTIFY_ALL_MASK,
						(com.nds.core.epg.xtvsi.plannerupdateproxy.XTVUpdateNotificationHandler) notificationHandlers[0]);
	}

	@Test
	public void testRegister_UpdateAndRecordMak()
			throws InvalidParameterException {
		int plannerNotificationMask = IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK
				| IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_RECORD_MASK;
		XTVManager xtvManager = mockXTVManager();
		PlannerEventListener listener = Mockito
				.mock(PlannerEventListener.class);

		pUpdateManager.addPlannerEventListener(plannerNotificationMask,
				listener);

		XTVNotificationHandler notificationHandlers[] = Whitebox
				.getInternalState(pUpdateManager, "notificationHandlers");

		Mockito.verify(xtvManager)
				.registerRecordListener(
						(com.nds.core.epg.xtvsi.plannerupdateproxy.XTVRecordNotificationHandler) notificationHandlers[1]);

		Mockito.verify(xtvManager)
				.registerXTVListener(
						XTVManager.XTV_NOTIFY_ALL_MASK,
						(com.nds.core.epg.xtvsi.plannerupdateproxy.XTVUpdateNotificationHandler) notificationHandlers[0]);
	}

	@Test
	public void testRegister_AllMask() throws InvalidParameterException {
		int plannerNotificationMask = IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_ALL_MASK;
		XTVManager xtvManager = mockXTVManager();
		PlannerEventListener listener = Mockito
				.mock(PlannerEventListener.class);

		pUpdateManager.addPlannerEventListener(plannerNotificationMask,
				listener);

		XTVNotificationHandler notificationHandlers[] = Whitebox
				.getInternalState(pUpdateManager, "notificationHandlers");

		Mockito.verify(xtvManager)
				.registerRecordListener(
						(com.nds.core.epg.xtvsi.plannerupdateproxy.XTVRecordNotificationHandler) notificationHandlers[1]);

		Mockito.verify(xtvManager)
				.registerXTVListener(
						XTVManager.XTV_NOTIFY_ALL_MASK,
						(com.nds.core.epg.xtvsi.plannerupdateproxy.XTVUpdateNotificationHandler) notificationHandlers[0]);
	}

	@Test
	public void testDeRegister_AllMask() throws InvalidParameterException {
		int plannerNotificationMask = IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_ALL_MASK;
		XTVManager xtvManager = mockXTVManager();
		PlannerEventListener listener = Mockito
				.mock(PlannerEventListener.class);

		pUpdateManager.addPlannerEventListener(plannerNotificationMask,
				listener);

		pUpdateManager.removePlannerEventListener(plannerNotificationMask,
				listener);

		XTVNotificationHandler notificationHandlers[] = Whitebox
				.getInternalState(pUpdateManager, "notificationHandlers");

		Mockito.verify(xtvManager)
				.deRegisterRecordListener(
						(com.nds.core.epg.xtvsi.plannerupdateproxy.XTVRecordNotificationHandler) notificationHandlers[1]);

		Mockito.verify(xtvManager)
				.deRegisterXTVListener(
						XTVManager.XTV_NOTIFY_ALL_MASK,
						(com.nds.core.epg.xtvsi.plannerupdateproxy.XTVUpdateNotificationHandler) notificationHandlers[0]);

	}

	@Test
	public void testDeRegister_withUnsupportedMask()
			throws InvalidParameterException {
		int plannerNotificationMask = 0x8000;
		XTVManager xtvManager = mockXTVManager();
		PlannerEventListener listener = Mockito
				.mock(PlannerEventListener.class);

		pUpdateManager.addPlannerEventListener(plannerNotificationMask,
				listener);

		pUpdateManager.removePlannerEventListener(plannerNotificationMask,
				listener);

		XTVNotificationHandler notificationHandlers[] = Whitebox
				.getInternalState(pUpdateManager, "notificationHandlers");

		Mockito.verify(xtvManager, Mockito.never())
				.deRegisterRecordListener(
						(com.nds.core.epg.xtvsi.plannerupdateproxy.XTVRecordNotificationHandler) notificationHandlers[1]);

		Mockito.verify(xtvManager, Mockito.never())
				.deRegisterXTVListener(
						XTVManager.XTV_NOTIFY_ALL_MASK,
						(com.nds.core.epg.xtvsi.plannerupdateproxy.XTVUpdateNotificationHandler) notificationHandlers[0]);
	}

	@Test
	public void testXtvEventNotification_BOOKED() throws Exception {
		EventLocator eventLocator = Mockito.mock(EventLocator.class);
		int type = XTVEventNotificationType.BOOKED;
		int eventPropertyType = BookingType.SCHEDULER_RECORD;

		XTVManager xtvManager = mockXTVManager();
		PlannerEventListener plannerEventListener1 = Mockito
				.mock(PlannerEventListener.class);
		int plannerNotificationMask1 = IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK
				| IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_RECORD_MASK;
		PlannerEventListener plannerEventListener2 = Mockito
				.mock(PlannerEventListener.class);
		int plannerNotificationMask2 = IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_RECORD_MASK;

		pUpdateManager.addPlannerEventListener(plannerNotificationMask1,
				plannerEventListener1);

		pUpdateManager.addPlannerEventListener(plannerNotificationMask2,
				plannerEventListener2);

		PlannerUpdateEventImpl updateEvent = new PlannerUpdateEventImpl(
				eventLocator,
				PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_BOOKED,
				PlannerParam.BookingType.RECORD, -1);

		PowerMockito
				.whenNew(PlannerUpdateEventImpl.class)
				.withArguments(eventLocator,
						PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_BOOKED,
						PlannerParam.BookingType.RECORD, -1)
				.thenReturn(updateEvent);

		int rectype = RecordNotificationType.RECORD_STARTED;
		int reason = 0;

		PlannerRecordEventImpl recordEvent = new PlannerRecordEventImpl(
				eventLocator,
				PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED,
				0);
		
		PowerMockito
				.whenNew(PlannerRecordEventImpl.class)
				.withArguments(
						eventLocator,
						PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED,
						0).thenReturn(recordEvent);
		
		XTVNotificationHandler notificationHandlers[] = Whitebox
				.getInternalState(pUpdateManager, "notificationHandlers");

		((com.nds.core.epg.xtvsi.plannerupdateproxy.XTVUpdateNotificationHandler) (notificationHandlers[0]))
				.xtvEventNotification(eventLocator, type, eventPropertyType);

		Mockito.verify(plannerEventListener2, Mockito.never()).onPlannerEvent(
				(com.nds.epg.ppm.PlannerEvent) Mockito
						.any(com.nds.epg.ppm.PlannerEvent.class));
		Mockito.verify(plannerEventListener1).onPlannerEvent(updateEvent);
		
		((com.nds.core.epg.xtvsi.plannerupdateproxy.XTVRecordNotificationHandler) (notificationHandlers[1]))
				.recordNotification(eventLocator, rectype, reason);

		Mockito.verify(plannerEventListener2).onPlannerEvent(recordEvent);

		Mockito.verify(plannerEventListener1).onPlannerEvent(recordEvent);
	}

	@Test
	public void testXtvEventNotification_RECORDSTARTED() throws Exception {
		EventLocator eventLocator = Mockito.mock(EventLocator.class);
		int type = RecordNotificationType.RECORD_STARTED;
		int reason = 0;

		XTVManager xtvManager = mockXTVManager();

		PlannerEventListener plannerEventListener2 = Mockito
				.mock(PlannerEventListener.class);
		int plannerNotificationMask2 = IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_RECORD_MASK;

		pUpdateManager.addPlannerEventListener(plannerNotificationMask2,
				plannerEventListener2);

		PlannerRecordEventImpl updateEvent = new PlannerRecordEventImpl(
				eventLocator,
				PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED,
				0);
		PowerMockito
				.whenNew(PlannerRecordEventImpl.class)
				.withArguments(eventLocator,
						PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED,
						0)
				.thenReturn(updateEvent);

		XTVNotificationHandler notificationHandlers[] = Whitebox
				.getInternalState(pUpdateManager, "notificationHandlers");
		
		((com.nds.core.epg.xtvsi.plannerupdateproxy.XTVRecordNotificationHandler) (notificationHandlers[1]))
				.recordNotification(eventLocator, type, reason);

		Mockito.verify(plannerEventListener2).onPlannerEvent(updateEvent);
	}
	
	private XTVManager mockXTVManager() {
		PowerMockito.mockStatic(XTVManager.class);
		XTVManager xtvManager = Mockito.mock(XTVManager.class);
		Mockito.stub(XTVManager.getInstance()).toReturn(xtvManager);
		return XTVManager.getInstance();
	}

}
