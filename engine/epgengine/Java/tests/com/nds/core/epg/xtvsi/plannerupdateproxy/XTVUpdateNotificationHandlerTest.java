package com.nds.core.epg.xtvsi.plannerupdateproxy;

import org.junit.After;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.mockito.Mockito;
import org.powermock.api.mockito.PowerMockito;
import org.powermock.core.classloader.annotations.PrepareForTest;
import org.powermock.modules.junit4.PowerMockRunner;

import com.nds.core.epg.xtvsi.plannerupdateproxy.XTVPlannerUpdateManagerImpl.PlannerEventListenerListProvider;
import com.nds.core.epg.xtvsi.plannerupdateproxy.XTVPlannerUpdateManagerImpl.PlannerEventListenerStatus;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.ppm.IPlannerManagerConstants;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVEventPropertyType;
import com.nds.epg.xtvsi.XTVManager;

@RunWith(PowerMockRunner.class)
@PrepareForTest({ XTVManager.class, XTVUpdateNotificationHandler.class })
public class XTVUpdateNotificationHandlerTest {

	private XTVUpdateNotificationHandler handler;
	private PlannerEventListenerListProvider listProvider;

	@Before
	public void setup() {
		listProvider = Mockito.mock(PlannerEventListenerListProvider.class);
		handler = new XTVUpdateNotificationHandler(listProvider);
	}

	@After
	public void tearDown() {
		listProvider = null;
		handler = null;
	}

	@Test
	public void testRegister_withNewRegistration()
			throws InvalidParameterException {
		int plannerNotificationMask = IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK;
		XTVManager xtvManager = mockXTVManager();
		handler.register(plannerNotificationMask);

		Mockito.verify(xtvManager).registerXTVListener(
				XTVManager.XTV_NOTIFY_ALL_MASK, handler);

	}

	@Test
	public void testRegister_withTwoRegistration()
			throws InvalidParameterException {
		int plannerNotificationMask = IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK;
		XTVManager xtvManager = mockXTVManager();
		handler.register(plannerNotificationMask);

		Mockito.verify(xtvManager).registerXTVListener(
				XTVManager.XTV_NOTIFY_ALL_MASK, handler);
		handler.register(plannerNotificationMask);
		Mockito.verify(xtvManager, Mockito.times(1)).registerXTVListener(
				XTVManager.XTV_NOTIFY_ALL_MASK, handler);

	}

	@Test
	public void testDeregister_validmask() throws InvalidParameterException {
		int plannerNotificationMask = IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK;
		XTVManager xtvManager = mockXTVManager();
		handler.deregister(plannerNotificationMask);

		Mockito.verify(xtvManager, Mockito.never()).deRegisterXTVListener(
				XTVManager.XTV_NOTIFY_ALL_MASK, handler);
	}

	@Test
	public void testDeregister_validregistration()
			throws InvalidParameterException {
		int plannerNotificationMask = IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK;
		XTVManager xtvManager = mockXTVManager();
		handler.register(plannerNotificationMask);
		Mockito.verify(xtvManager).registerXTVListener(
				XTVManager.XTV_NOTIFY_ALL_MASK, handler);

		handler.deregister(plannerNotificationMask);

		Mockito.verify(xtvManager).deRegisterXTVListener(
				XTVManager.XTV_NOTIFY_ALL_MASK, handler);
	}

	@Test
	public void testDeregister_invalidmask() throws InvalidParameterException {
		int plannerNotificationMask = IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_RECORD_MASK;
		XTVManager xtvManager = mockXTVManager();
		handler.deregister(plannerNotificationMask);
		Mockito.verify(xtvManager, Mockito.never()).deRegisterXTVListener(
				XTVManager.XTV_NOTIFY_ALL_MASK, handler);		
	}

	@Test
	public void testRegister_withWrongMask() throws InvalidParameterException {
		int plannerNotificationMask = IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_RECORD_MASK;
		XTVManager xtvManager = mockXTVManager();
		handler.register(plannerNotificationMask);
		Mockito.verify(xtvManager, Mockito.never()).registerXTVListener(
				XTVManager.XTV_NOTIFY_ALL_MASK, handler);			
	}

	@Test
	public void testXtvEventNotification_noListeners() throws Exception {
		EventLocator eventLocator = Mockito.mock(EventLocator.class);
		int type = XTVEventNotificationType.BOOKED;
		int eventPropertyType = BookingType.SCHEDULER_RECORD;

		PlannerEventListenerStatus status1 = Mockito
				.mock(PlannerEventListenerStatus.class);

		PlannerEventListenerStatus status2 = Mockito
				.mock(PlannerEventListenerStatus.class);

		PlannerEventListenerStatus listenerStatus[] = new PlannerEventListenerStatus[] {
				status1, status2 };
		Mockito.stub(listProvider.getPlannerEventListnerList()).toReturn(
				listenerStatus);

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

		handler.xtvEventNotification(eventLocator, type, eventPropertyType);
	}

	@Test
	public void testXtvEventNotification_BOOKED() throws Exception {
		EventLocator eventLocator = Mockito.mock(EventLocator.class);
		int type = XTVEventNotificationType.BOOKED;
		int eventPropertyType = BookingType.SCHEDULER_RECORD;

		PlannerEventListener plannerEventListener1 = Mockito
				.mock(PlannerEventListener.class);
		int plannerNotificationMask1 = IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK;
		PlannerEventListener plannerEventListener2 = Mockito
				.mock(PlannerEventListener.class);
		int plannerNotificationMask2 = IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_CANCELLED_MASK;

		PlannerEventListenerStatus status1 = Mockito
				.mock(PlannerEventListenerStatus.class);
		status1.plannerEventListener = plannerEventListener1;
		status1.plannerNotificationMask = plannerNotificationMask1;

		PlannerEventListenerStatus status2 = Mockito
				.mock(PlannerEventListenerStatus.class);
		status2.plannerEventListener = plannerEventListener2;
		status2.plannerNotificationMask = plannerNotificationMask2;

		PlannerEventListenerStatus listenerStatus[] = new PlannerEventListenerStatus[] {
				status1, status2 };
		Mockito.stub(listProvider.getPlannerEventListnerList()).toReturn(
				listenerStatus);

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

		handler.xtvEventNotification(eventLocator, type, eventPropertyType);
		Mockito.verify(plannerEventListener2, Mockito.never()).onPlannerEvent(
				(com.nds.epg.ppm.PlannerEvent) Mockito
						.any(com.nds.epg.ppm.PlannerEvent.class));

		Mockito.verify(plannerEventListener1).onPlannerEvent(updateEvent);
	}

	@Test
	public void testXtvEventNotification_CANCELLED() throws Exception {
		EventLocator eventLocator = Mockito.mock(EventLocator.class);
		int type = XTVEventNotificationType.CANCELED;
		int eventPropertyType = BookingType.SCHEDULER_RECORD;

		PlannerEventListener plannerEventListener1 = Mockito
				.mock(PlannerEventListener.class);
		int plannerNotificationMask1 = IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK;
		PlannerEventListener plannerEventListener2 = Mockito
				.mock(PlannerEventListener.class);
		int plannerNotificationMask2 = IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_CANCELLED_MASK;

		PlannerEventListenerStatus status1 = Mockito
				.mock(PlannerEventListenerStatus.class);
		status1.plannerEventListener = plannerEventListener1;
		status1.plannerNotificationMask = plannerNotificationMask1;

		PlannerEventListenerStatus status2 = Mockito
				.mock(PlannerEventListenerStatus.class);
		status2.plannerEventListener = plannerEventListener2;
		status2.plannerNotificationMask = plannerNotificationMask2;

		PlannerEventListenerStatus listenerStatus[] = new PlannerEventListenerStatus[] {
				status1, status2 };
		Mockito.stub(listProvider.getPlannerEventListnerList()).toReturn(
				listenerStatus);

		PlannerUpdateEventImpl updateEvent = new PlannerUpdateEventImpl(
				eventLocator,
				PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_CANCELLED,
				PlannerParam.BookingType.RECORD, -1);
		PowerMockito
				.whenNew(PlannerUpdateEventImpl.class)
				.withArguments(eventLocator,
						PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_CANCELLED,
						PlannerParam.BookingType.RECORD, -1)
				.thenReturn(updateEvent);

		handler.xtvEventNotification(eventLocator, type, eventPropertyType);
		Mockito.verify(plannerEventListener1, Mockito.never()).onPlannerEvent(
				(com.nds.epg.ppm.PlannerEvent) Mockito
						.any(com.nds.epg.ppm.PlannerEvent.class));

		Mockito.verify(plannerEventListener2).onPlannerEvent(updateEvent);
	}

	@Test
	public void testXtvEventNotification_UPDATED() throws Exception {
		EventLocator eventLocator = Mockito.mock(EventLocator.class);
		int type = XTVEventNotificationType.UPDATED;
		int eventPropertyType = XTVEventPropertyType.DISK_STORE_TYPE;

		PlannerEventListener plannerEventListener1 = Mockito
				.mock(PlannerEventListener.class);
		int plannerNotificationMask1 = IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK;
		PlannerEventListener plannerEventListener2 = Mockito
				.mock(PlannerEventListener.class);
		int plannerNotificationMask2 = (IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_CANCELLED_MASK | IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_CHANGE_MASK);

		PlannerEventListenerStatus status1 = Mockito
				.mock(PlannerEventListenerStatus.class);
		status1.plannerEventListener = plannerEventListener1;
		status1.plannerNotificationMask = plannerNotificationMask1;

		PlannerEventListenerStatus status2 = Mockito
				.mock(PlannerEventListenerStatus.class);
		status2.plannerEventListener = plannerEventListener2;
		status2.plannerNotificationMask = plannerNotificationMask2;

		PlannerEventListenerStatus listenerStatus[] = new PlannerEventListenerStatus[] {
				status1, status2 };
		Mockito.stub(listProvider.getPlannerEventListnerList()).toReturn(
				listenerStatus);

		PlannerUpdateEventImpl updateEvent = new PlannerUpdateEventImpl(
				eventLocator,
				PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_UPDATED, -1,
				PlannerUpdateEvent.PLANNER_PROPERTY_CHANGE_TYPE_KEEP_FLAG);
		PowerMockito
				.whenNew(PlannerUpdateEventImpl.class)
				.withArguments(
						eventLocator,
						PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_UPDATED,
						-1,
						PlannerUpdateEvent.PLANNER_PROPERTY_CHANGE_TYPE_KEEP_FLAG)
				.thenReturn(updateEvent);

		PlannerUpdateEventImpl cancelEvent = new PlannerUpdateEventImpl(
				eventLocator,
				PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_CANCELLED,
				PlannerParam.BookingType.RECORD, -1);
		PowerMockito
				.whenNew(PlannerUpdateEventImpl.class)
				.withArguments(eventLocator,
						PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_UPDATED,
						PlannerParam.BookingType.RECORD, -1)
				.thenReturn(cancelEvent);

		handler.xtvEventNotification(eventLocator, type, eventPropertyType);

		Mockito.verify(plannerEventListener1, Mockito.never()).onPlannerEvent(
				(com.nds.epg.ppm.PlannerEvent) Mockito
						.any(com.nds.epg.ppm.PlannerEvent.class));

		Mockito.verify(plannerEventListener2).onPlannerEvent(updateEvent);

		type = XTVEventNotificationType.CANCELED;
		eventPropertyType = BookingType.SCHEDULER_RECORD;
		handler.xtvEventNotification(eventLocator, type, eventPropertyType);

		Mockito.verify(plannerEventListener1, Mockito.never()).onPlannerEvent(
				(com.nds.epg.ppm.PlannerEvent) Mockito
						.any(com.nds.epg.ppm.PlannerEvent.class));

		Mockito.verify(plannerEventListener2).onPlannerEvent(cancelEvent);
	}

	private XTVManager mockXTVManager() {
		PowerMockito.mockStatic(XTVManager.class);
		XTVManager xtvManager = Mockito.mock(XTVManager.class);
		Mockito.stub(XTVManager.getInstance()).toReturn(xtvManager);
		return XTVManager.getInstance();
	}
}
