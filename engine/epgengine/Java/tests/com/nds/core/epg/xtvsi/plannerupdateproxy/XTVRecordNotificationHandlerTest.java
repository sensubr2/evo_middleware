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
import com.nds.epg.ppm.PlannerRecordEvent;
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.RecordReasonCode;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;

@RunWith(PowerMockRunner.class)
@PrepareForTest({ XTVManager.class, XTVRecordNotificationHandler.class })
public class XTVRecordNotificationHandlerTest {

	private XTVRecordNotificationHandler handler;
	private PlannerEventListenerListProvider listProvider;

	@Before
	public void setup() {
		listProvider = Mockito.mock(PlannerEventListenerListProvider.class);
		handler = new XTVRecordNotificationHandler(listProvider);
	}

	@After
	public void tearDown() {
		listProvider = null;
		handler = null;
	}

	@Test
	public void testRegister_withInvalidMaskRegistration()
			throws InvalidParameterException {
		int plannerNotificationMask = IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK;
		XTVManager xtvManager = mockXTVManager();
		handler.register(plannerNotificationMask);
		
		Mockito.verify(xtvManager, Mockito.never()).registerRecordListener(handler);		
	}

	@Test
	public void testRegister_withNewRegistration()
			throws InvalidParameterException {
		int plannerNotificationMask = IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_RECORD_MASK;
		XTVManager xtvManager = mockXTVManager();
		handler.register(plannerNotificationMask);

		Mockito.verify(xtvManager).registerRecordListener(handler);
	}

	@Test
	public void testRegister_withTwoRegistration()
			throws InvalidParameterException {
		int plannerNotificationMask = IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_RECORD_MASK;
		XTVManager xtvManager = mockXTVManager();
		handler.register(plannerNotificationMask);

		Mockito.verify(xtvManager).registerRecordListener(handler);
		handler.register(plannerNotificationMask);
		Mockito.verify(xtvManager, Mockito.times(1)).registerRecordListener(
				handler);
	}

	@Test
	public void testDeregister_validmask() throws InvalidParameterException {
		int plannerNotificationMask = IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_RECORD_MASK;
		XTVManager xtvManager = mockXTVManager();
		handler.deregister(plannerNotificationMask);

		Mockito.verify(xtvManager, Mockito.never()).deRegisterRecordListener(
				handler);
	}

	@Test
	public void testDeregister_validregistration()
			throws InvalidParameterException {
		int plannerNotificationMask = IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_RECORD_MASK;
		XTVManager xtvManager = mockXTVManager();
		handler.register(plannerNotificationMask);
		Mockito.verify(xtvManager).registerRecordListener(handler);

		handler.deregister(plannerNotificationMask);

		Mockito.verify(xtvManager).deRegisterRecordListener(handler);
	}

	@Test
	public void testRegister_withWrongMask() throws InvalidParameterException {
		int plannerNotificationMask = IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_SESSION_STATUS_MASK;
		XTVManager xtvManager = mockXTVManager();
		handler.register(plannerNotificationMask);
		
		Mockito.verify(xtvManager, Mockito.never()).registerRecordListener(handler);				
	}

	@Test
	public void testXtvEventNotification_noListeners() throws Exception {
		EventLocator eventLocator = Mockito.mock(EventLocator.class);
		int type = RecordNotificationType.RECORD_STARTED;
		int reason = 0;

		PlannerEventListenerStatus status1 = Mockito
				.mock(PlannerEventListenerStatus.class);

		PlannerEventListenerStatus status2 = Mockito
				.mock(PlannerEventListenerStatus.class);

		PlannerEventListenerStatus listenerStatus[] = new PlannerEventListenerStatus[] {
				status1, status2 };
		Mockito.stub(listProvider.getPlannerEventListnerList()).toReturn(
				listenerStatus);

		PlannerRecordEventImpl updateEvent = new PlannerRecordEventImpl(
				eventLocator,
				PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED,
				0);
		PowerMockito
				.whenNew(PlannerRecordEventImpl.class)
				.withArguments(
						eventLocator,
						PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED,
						0).thenReturn(updateEvent);

		handler.recordNotification(eventLocator, type, reason);
	}

	@Test
	public void testXtvEventNotification_RECORDSTARTED() throws Exception {
		EventLocator eventLocator = Mockito.mock(EventLocator.class);
		int type = RecordNotificationType.RECORD_STARTED;
		int reason = 0;

		PlannerEventListener plannerEventListener1 = Mockito
				.mock(PlannerEventListener.class);
		int plannerNotificationMask1 = IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_RECORD_MASK;

		PlannerEventListenerStatus status1 = Mockito
				.mock(PlannerEventListenerStatus.class);
		status1.plannerEventListener = plannerEventListener1;
		status1.plannerNotificationMask = plannerNotificationMask1;

		PlannerEventListenerStatus listenerStatus[] = new PlannerEventListenerStatus[] { status1 };
		Mockito.stub(listProvider.getPlannerEventListnerList()).toReturn(
				listenerStatus);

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

		handler.recordNotification(eventLocator, type, reason);

		Mockito.verify(plannerEventListener1).onPlannerEvent(updateEvent);
	}

	@Test
	public void testXtvEventNotification_RECORDSTOPPED() throws Exception {
		EventLocator eventLocator = Mockito.mock(EventLocator.class);
		int type = RecordNotificationType.RECORD_STOPED;
		int reason = 0;

		PlannerEventListener plannerEventListener1 = Mockito
				.mock(PlannerEventListener.class);
		int plannerNotificationMask1 = IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_RECORD_MASK;

		PlannerEventListenerStatus status1 = Mockito
				.mock(PlannerEventListenerStatus.class);
		status1.plannerEventListener = plannerEventListener1;
		status1.plannerNotificationMask = plannerNotificationMask1;

		PlannerEventListenerStatus listenerStatus[] = new PlannerEventListenerStatus[] { status1 };
		Mockito.stub(listProvider.getPlannerEventListnerList()).toReturn(
				listenerStatus);

		PlannerRecordEventImpl updateEvent = new PlannerRecordEventImpl(
				eventLocator,
				PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED,
				0);
		PowerMockito
				.whenNew(PlannerRecordEventImpl.class)
				.withArguments(eventLocator,
						PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED,
						0)
				.thenReturn(updateEvent);

		handler.recordNotification(eventLocator, type, reason);

		Mockito.verify(plannerEventListener1).onPlannerEvent(updateEvent);
	}
	
	@Test
	public void testXtvEventNotification_RECORDFAILED() throws Exception {
		EventLocator eventLocator = Mockito.mock(EventLocator.class);
		int type = RecordNotificationType.RECORD_FAILED;
		int reason = RecordReasonCode.MOVED_TO_PAST;

		PlannerEventListener plannerEventListener1 = Mockito
				.mock(PlannerEventListener.class);
		int plannerNotificationMask1 = IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_RECORD_MASK;

		PlannerEventListenerStatus status1 = Mockito
				.mock(PlannerEventListenerStatus.class);
		status1.plannerEventListener = plannerEventListener1;
		status1.plannerNotificationMask = plannerNotificationMask1;

		PlannerEventListenerStatus listenerStatus[] = new PlannerEventListenerStatus[] { status1 };
		Mockito.stub(listProvider.getPlannerEventListnerList()).toReturn(
				listenerStatus);

		PlannerRecordEventImpl updateEvent = new PlannerRecordEventImpl(
				eventLocator,
				PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED,
				com.nds.epg.ppm.RecordReasonCode.MOVED_TO_PAST);
		PowerMockito
				.whenNew(PlannerRecordEventImpl.class)
				.withArguments(eventLocator,
						PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED,
						com.nds.epg.ppm.RecordReasonCode.MOVED_TO_PAST)
				.thenReturn(updateEvent);

		handler.recordNotification(eventLocator, type, reason);

		Mockito.verify(plannerEventListener1).onPlannerEvent(updateEvent);
	}
	
	private XTVManager mockXTVManager() {
		PowerMockito.mockStatic(XTVManager.class);
		XTVManager xtvManager = Mockito.mock(XTVManager.class);
		Mockito.stub(XTVManager.getInstance()).toReturn(xtvManager);
		return XTVManager.getInstance();
	}
}
