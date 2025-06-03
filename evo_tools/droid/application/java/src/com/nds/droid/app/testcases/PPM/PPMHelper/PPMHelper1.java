package com.nds.droid.app.testcases.PPM.PPMHelper;

import java.util.Hashtable;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.globalsearch.CollapsedInfo;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerManager;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerParam.BookingCancellationType;
import com.nds.epg.ppm.PlannerParam.BookingRecurrence;
import com.nds.epg.ppm.PlannerParam.BookingStrategy;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.ppm.PlannerParam.BookingUpdateType;
import com.nds.epg.ppm.PlannerParam.TBRFrequency;
import com.nds.epg.ppm.PlannerParam.TargetType;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestParamType;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerSessionConfig;
import com.nds.epg.ppm.PlannerSessionControlData;
import com.nds.epg.ppm.PlannerTBRInfo;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.IPEventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Helper methods added which is used across PPM test cases
 * 
 * */
public class PPMHelper1 {

	public static PlannerManager plannerManager = null;

	private PlannerRequestInfo plannerRequestInfo = null;
	private Hashtable reqTable;
	// private static PPMHelper1 instance;
	private static PPMHelper1 instance;

	private static String curentClassName = "PPMHelper1";
	
	public static int THOUSAND_VALUE_MASK = 1000;

	static {
		plannerManager = PlannerManager.getInstance();
	}

	/**
	 * while creating instance register required listener
	 * */
	public PPMHelper1(PlannerEventListener plannerEventListener) {
		TestLog.info(curentClassName + " Constuctor");
		TestLog.info(" Registering for PlannerEventListener");

		reqTable = new Hashtable();

		if (plannerManager != null) {

			if (plannerEventListener != null) {
				plannerManager.addPlannerEventListener(
						PlannerManager.PLANNER_EVENT_NOTIFY_ALL_MASK,
						plannerEventListener);
				TestLog.info(" Registering for PlannerEventListener");
			} else {
				TestLog.info(" Not Registering plannerEventListener");
			}
		} else {

			TestLog.info(" plannerManager is NULL");
		}

		TestLog.info(curentClassName + " Constuctor end");
	}

	/**
	 * Method to get the <code>PlannerRequestInfo</code> object.<br>
	 * we can pass the required request type and request table , can get the
	 * request info object which can be used further to set the request input
	 * parameters etc.
	 * 
	 * @param : PlannerRequestType
	 * @param : Hashtable
	 * 
	 * @return {@link PlannerRequestInfo}
	 */
	public PlannerRequestInfo getPlannerRequestInfo(int plannerRequestType,
			Hashtable requestTable) {
		TestLog.info(curentClassName + " getPlannerRequestInfo  start ");

		if (plannerRequestType != PPMContantFields.INVALID) {
			plannerRequestInfo = plannerManager
					.createPlannerRequestInfo(plannerRequestType);
			TestLog.info(curentClassName + "created PlannerRequestInfo");
		}

		if (requestTable != null && plannerRequestInfo != null) {
			plannerRequestInfo.setRequestParams(requestTable);
		}
		TestLog.info(curentClassName
				+ " getPlannerRequestInfo  end  plannerRequestInfo ?? "
				+ plannerRequestInfo);
		return plannerRequestInfo;

	}

	public PlannerRequestInfo getPlannerRequestInfo(int plannerRequestType,
			Hashtable requestTable[]) {
		TestLog.info(curentClassName + " getPlannerRequestInfo  start ");

		if (plannerRequestType != PPMContantFields.INVALID) {
			plannerRequestInfo = plannerManager
					.createPlannerRequestInfo(plannerRequestType);
			TestLog.info(curentClassName + "created PlannerRequestInfo");
		}

		if (requestTable != null && plannerRequestInfo != null) {
			plannerRequestInfo.setRequestParams(requestTable);
		}
		TestLog.info(curentClassName
				+ " getPlannerRequestInfo  end  plannerRequestInfo ?? "
				+ plannerRequestInfo);
		return plannerRequestInfo;

	}

	/**
	 * Method to create the <code>PlannerRequest</code> object.
	 * 
	 * <p>
	 * <code>PlannerRequest</code> object can be used to set information that is
	 * associated with request object like <code>PlannerRequestInfo</code> and
	 * <code>PlannerRequestListener</code>. <br>
	 * we can make use of the same <code>PlannerRequest</code> object just by
	 * changing either of the above request parameters for same request types.
	 * </p>
	 * 
	 * @param reqInfo
	 *            object {@link PlannerRequestInfo}.
	 * @param plannerRequestListener
	 *            object {@link PlannerRequestListener}.
	 * 
	 * @return {@link PlannerRequest}, planner request object.
	 * 
	 */
	public PlannerRequest getPlannerRequestInstance(
			PlannerRequestListener plannerRequestListener,
			PlannerRequestInfo plannerRequestInfo) {
		PlannerRequest plannerRequest = null;
		TestLog.info(curentClassName + " getPlannerRequestInstance  start ");
		try {

			if (plannerRequestInfo != null && plannerManager != null) {
				plannerRequest = plannerManager
						.createPlannerRequest(plannerRequestInfo);
				plannerRequest
						.registerPlannerRequestListener(plannerRequestListener);

			} else {
				TestLog.info("PPMHelperClass getPlannerRequestInstance () plannerRequestInfo is  "
						+ plannerRequestInfo
						+ "plannerManager"
						+ plannerManager);
			}
		} catch (PlannerException e) {
			TestLog.info(" PPMHelperClass getPlannerRequestInstance () :PlannerException : while creating planner Request "
					+ e.getMessageId());
		}
		TestLog.info(curentClassName
				+ " getPlannerRequestInstance  end plannerRequest ?? "
				+ plannerRequest);
		return plannerRequest;

	}

	/**
	 * Method to destroy all instance and remove listener which are used.<br>
	 * 
	 * @param conflictListener
	 *            : {@link #ConflictListener}.
	 * @param recordListener
	 *            : It should be {@link RecordListener}.
	 * @param plannerUpdateListener
	 *            : {@link #PlannerUpdateListener}.
	 * @param reminderListener
	 *            : {@link #ReminderListener}.
	 * 
	 * 
	 * @return : true if status PLANNER_SUBCRIPTION_STATUS_ENABLED else false
	 * 
	 * 
	 */
	public boolean destroyInstances(PlannerEventListener plannerEventListener) {
		boolean status = false;
		TestLog.info(curentClassName + " destroyInstances  start");
		if (plannerManager != null) {

			if (plannerEventListener != null)
				plannerManager.removePlannerEventListener(
						PlannerManager.PLANNER_EVENT_NOTIFY_ALL_MASK,
						plannerEventListener);

			status = true;

		}

		if (instance != null) {
			instance = null;
			status = true;
		}
		TestLog.info(curentClassName + " destroyInstances  end " + status);
		return status;

	}

	/**
	 * Method to get instance of PPMHelperClass class<br>
	 * 
	 * @param conflictListener
	 *            : {@link #ConflictListener}.
	 * @param recordListener
	 *            : It should be {@link RecordListener}.
	 * @param plannerUpdateListener
	 *            : {@link #PlannerUpdateListener}.
	 * @param reminderListener
	 *            : {@link #ReminderListener}.
	 * 
	 * 
	 * @return : instance of PPMHelperClass
	 * 
	 * 
	 */
	public static PPMHelper1 getInstance(
			PlannerEventListener plannerEventListener) {
		TestLog.info("instance" + instance);
		if (instance == null) {
			instance = new PPMHelper1(plannerEventListener);
		}
		return instance;
	}

	/**
	 * 
	 * @param currevent
	 *            The event to be test for boundary condition
	 * @return -1 if the event is about to expire in 20 seconds or if the
	 *         elapsed duration is less than 20 seconds. 0 if it does not
	 *         matches the boundary condition
	 * @throws InvalidParameterException
	 */

	public int checkForBoundaryCondition(Event currevent)
			throws InvalidParameterException {
		TestLog.info(curentClassName + "checkForBoundaryCondition[] Entry");
		if (currevent == null) {
			throw new InvalidParameterException(1, "Service is null");
		}

		int currentTime = 0, eventStartTime = 0, eventDuration = 0, waitTime = 0;

		currentTime = EPGTime.getUTCCurrentTime();
		eventStartTime = currevent.getEventStartTime();
		eventDuration = ((currevent.getEventDuration()) / 1000);

		TestLog.info(curentClassName
				+ " checkForBoundaryCondition[] event name "
				+ currevent.getEventName());
		TestLog.info(" checkForCurrentEvent Event start time = "
				+ eventStartTime);
		TestLog.info(curentClassName
				+ " checkForBoundaryCondition[] current time = " + currentTime);
		TestLog.info(curentClassName
				+ " checkForBoundaryCondition[] event duration = "
				+ eventDuration);

		if ((currentTime - eventStartTime) > 0) {
			TestLog.info(curentClassName
					+ " checkForBoundaryCondition[] event has already started");
			if (((eventStartTime + eventDuration) - currentTime) < 20) {
				TestLog.info(curentClassName
						+ " checkForBoundaryCondition[] has less than 20s to expire");
				waitTime = -1;
			} else {
				TestLog.info(curentClassName
						+ " checkForBoundaryCondition[] event has more than 20s to expire");
			}
		} else if ((eventStartTime - currentTime) > 0) {
			TestLog.info(curentClassName
					+ " checkForBoundaryCondition[] event is future");
			if ((eventStartTime - currentTime) < 20) {
				waitTime = eventStartTime - currentTime;
				TestLog.info(curentClassName
						+ " checkForBoundaryCondition[] wait for " + waitTime
						+ "s for event to start");
			} else {
				waitTime = 0;
				TestLog.info(curentClassName
						+ " checkForBoundaryCondition[] wait for " + waitTime
						+ "s for event to start");
			}
		}
		TestLog.info(curentClassName + "checkForBoundaryCondition[] Exit");
		return waitTime;
	}

	/**
	 * Method to get event locator of an event.<br>
	 * 
	 * @param service
	 *            : {@link #Service}.
	 * 
	 * @param futureEvent
	 *            : {if true get future event}.
	 * @param isSeriesEvent
	 *            : {if true get series event}.
	 * 
	 * @return : eventLocator : {@link #EventLocator}.
	 * 
	 */
	public Event getEvent(Service service, boolean futureEvent,
			boolean isSeriesEvent) {

		TestLog.info(curentClassName + " getEvent[]  getEventLocator  start ");

		TestLog.info(curentClassName
				+ " getEvent[] getEventLocator : futureEvent " + futureEvent);

		TestLog.info(curentClassName
				+ " getEvent[] getEventLocator : isSeriesEvent "
				+ isSeriesEvent);
		EventLocator eventLocator = null;
		Event event = null;

		DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
				.getDVBEventFilter();

		try {
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterDuration(6 * 60 * 60 * 1000);
			DVBEventList eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			int listSize = eventList.size();
			TestLog.info(curentClassName
					+ " getEvent[] getEventLocator event list size " + listSize);

			/* If the event is series */

			if (isSeriesEvent) {
				if (eventList.size() > 0) {
					for (int i = 0; i < listSize; i++) {
						event = (Event) eventList.elementAt(i);
						TestLog.info(curentClassName
								+ " getEvent[] Series event at index" + i);
						if (event.isSeriesEvent()) {
							break;
						} else {
							TestLog.info(curentClassName
									+ " getEvent[] no series event ");
						}
					}
				} else {
					TestLog.info(curentClassName + " getEvent[] no  event ");
				}

				// If the event is a future event, get the last events from the
				// event list

			} else if (futureEvent) {
				if (eventList.size() > 3) {
					for (int i = 3; i < listSize; i++) {
						event = (Event) eventList.elementAt(i - 1);
						if (!event.isSeriesEvent()) {
							break;
						} else {
							TestLog.info(curentClassName
									+ "  getEvent[] series event ");
						}
					}
				}
			}
			// If the event is a current event
			else {
				if (eventList.size() > 0) {
					event = (Event) eventList.elementAt(0);
					int waitTime = checkForBoundaryCondition(event);
					if (waitTime == -1) {
						TestLog.info(curentClassName
								+ " getEvent[] Current Event is going to expire within 20 seconds. So waiting for next event to book");
						TimerManager timerManager = TimerManager.getInstace();
						TestLog.info(curentClassName + " getEvent[] Waiting");
						timerManager.setWaitTime(20 * 1000);
						TestLog.info(curentClassName
								+ " getEvent[] Getting the next event which is now current");
						event = (Event) eventList.elementAt(1);
					}
				}
			}

			if (event != null) {
				TestLog.info(curentClassName + " getEvent[] getEventLocator   "
						+ event.getEventName());
				eventLocator = event.getEventLocator();
				TestLog.info(curentClassName
						+ " getEvent[] getEventLocator : isEventLocator is null ? "
						+ eventLocator);
			} else {
				TestLog.info(curentClassName
						+ " getEvent[] getEventLocator : event is null" + event);
			}
		} catch (InvalidParameterException e) {
			TestLog.info(curentClassName
					+ " getEvent[] getEventLocator  InvalidParameterException "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			TestLog.info(curentClassName
					+ " getEvent[] getEventLocator  InvalidServiceException "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (InvalidEventFilterException e) {
			TestLog.info(curentClassName
					+ " getEvent[] getEventLocator  InvalidEventFilterException "
					+ e.getMessageId());
			e.printStackTrace();
		}

		TestLog.info(curentClassName
				+ " getEvent[] getEventLocator end  eventLocator ?? "
				+ eventLocator);
		TestLog.info(curentClassName + " getEvent[] getEventName "
				+ event.getEventName());
		TestLog.info(curentClassName + " getEvent[] getEventStartTime "
				+ event.getEventStartTime());
		TestLog.info(curentClassName + " getEvent[] getEventDuration "
				+ event.getEventDuration());
		return event;
	}

	public Event getFutureSeriesEvent(Service service, boolean futureEvent,
			boolean isSeriesEvent) {

		TestLog.info(curentClassName
				+ " getFutureSeriesEvent[] getEventLocator  start ");

		TestLog.info(curentClassName
				+ " getFutureSeriesEvent[] getEventLocator : futureEvent "
				+ futureEvent);

		TestLog.info(curentClassName
				+ " getFutureSeriesEvent[] getEventLocator : isSeriesEvent "
				+ isSeriesEvent);
		EventLocator eventLocator = null;
		Event event = null;

		DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
				.getDVBEventFilter();

		try {
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterDuration(6 * 60 * 60 * 1000);
			DVBEventList eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			int listSize = eventList.size();
			TestLog.info(curentClassName
					+ " getFutureSeriesEvent[] getEventLocator event list size "
					+ listSize);

			/* If the event is series */

			if (isSeriesEvent) {
				if (listSize > 0) {
					for (int i = 0; i < listSize; i++) {
						event = (Event) eventList.elementAt(i + 2);
						if (event.isSeriesEvent()) {
							TestLog.info(curentClassName
									+ " getFutureSeriesEvent[] series event at index "
									+ (i + 2));
							break;
						} else {
							TestLog.info(curentClassName
									+ " getFutureSeriesEvent[] no series event ");
						}
					}
				} else {
					TestLog.info(curentClassName
							+ " getFutureSeriesEvent[] no  event ");
				}

				// If the event is a future event, get the last events from the
				// event list

			} else if (futureEvent) {
				if (listSize > 3) {
					for (int i = 3; i < listSize; i++) {
						event = (Event) eventList.elementAt(i - 1);
						if (!event.isSeriesEvent()) {
							break;
						} else {
							TestLog.info(curentClassName
									+ " getFutureSeriesEvent[] series event ");
						}
					}
				}
			}
			// If the event is a current event
			else {
				if (eventList.size() > 0) {
					event = (Event) eventList.elementAt(0);
					int waitTime = checkForBoundaryCondition(event);
					if (waitTime == -1) {
						TestLog.info(curentClassName
								+ " getFutureSeriesEvent[] Current Event is going to expire within 20 seconds. So waiting for next event to book");
						TimerManager timerManager = TimerManager.getInstace();
						TestLog.info(curentClassName
								+ " getFutureSeriesEvent[] Waiting");
						timerManager.setWaitTime(20 * 1000);
						TestLog.info(curentClassName
								+ " getFutureSeriesEvent[] Getting the next event which is now current");
						event = (Event) eventList.elementAt(1);
					}
				}
			}

			if (event != null) {
				TestLog.info(curentClassName
						+ " getFutureSeriesEvent[] getEventLocator   "
						+ event.getEventName());
				eventLocator = event.getEventLocator();
				TestLog.info(curentClassName
						+ " getFutureSeriesEvent[] getEventLocator : isEventLocator is null ? "
						+ eventLocator);
			} else {
				TestLog.info(curentClassName
						+ " getFutureSeriesEvent[] getEventLocator : event is null"
						+ event);
			}
		} catch (InvalidParameterException e) {
			TestLog.info(curentClassName
					+ " getFutureSeriesEvent[] getEventLocator  InvalidParameterException "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			TestLog.info(curentClassName
					+ " getFutureSeriesEvent[] getEventLocator  InvalidServiceException "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (InvalidEventFilterException e) {
			TestLog.info(curentClassName
					+ " getFutureSeriesEvent[] getEventLocator  InvalidEventFilterException "
					+ e.getMessageId());
			e.printStackTrace();
		}

		TestLog.info(curentClassName
				+ " getFutureSeriesEvent[] getEventLocator end  eventLocator ?? "
				+ eventLocator);
		TestLog.info(curentClassName + " getFutureSeriesEvent[] getEventName "
				+ event.getEventName());
		TestLog.info(curentClassName
				+ " getFutureSeriesEvent[] getEventStartTime "
				+ event.getEventStartTime());
		TestLog.info(curentClassName
				+ " getFutureSeriesEvent[] getEventDuration "
				+ event.getEventDuration());
		return event;
	}

	/**
	 * Method to get event list of perticular suite.<br>
	 * 
	 * @param service
	 *            : {@link #Service}.
	 * 
	 * 
	 * @return : eventList : {@link #EventList}.
	 * 
	 */
	public EventList getEventList(Service service) {

		TestLog.info(curentClassName + " getEventList[]  start ");

		DVBEventList eventList = null;

		DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
				.getDVBEventFilter();

		try {
			eventFilter
					.setEventFilterStartTime(EPGTime.getUTCCurrentTime() + 60);
			eventFilter.setEventFilterDuration(6 * 60 * 60);
			eventList = (DVBEventList) service.getServiceEventList(eventFilter);
			TestLog.info(curentClassName + " getEventList[] event list size "
					+ eventList.size());

			/*
			 * for (int i = 0; i < eventList.size(); i++) { DVBEvent event =
			 * (DVBEvent) eventList.elementAt(i); TestLog.info(curentClassName +
			 * " getEventList: Event Name : " + event.getEventName());
			 * TestLog.info(curentClassName + " getEventList: Event Duration : "
			 * + event.getEventDuration()); TestLog.info(curentClassName +
			 * " getEventList: Event Start time : " +
			 * event.getEventStartTime()); TestLog.info(curentClassName +
			 * " getEventList: Event Type : " + event.getEventType()); }
			 */

		} catch (InvalidParameterException e) {
			TestLog.info(curentClassName
					+ " getEventList[]  InvalidParameterException "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			TestLog.info(curentClassName
					+ " getEventList[]  InvalidServiceException "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (InvalidEventFilterException e) {
			TestLog.info(curentClassName
					+ " getEventList[]  InvalidEventFilterException "
					+ e.getMessageId());
			e.printStackTrace();
		}

		TestLog.info(curentClassName + " getEventList[] end  eventList ?? "
				+ eventList);

		return eventList;
	}

	/**
	 * Method to get print exception.<br>
	 * 
	 * @param exception
	 *            : {@link #Eexception}.
	 * 
	 * 
	 */
	public static void PrintException(Exception exception, String className) {
		TestLog.info(curentClassName + " PrintException() entry ");
		exception.printStackTrace();
		if (exception instanceof InvalidLocatorException) {
			InvalidLocatorException e1 = (InvalidLocatorException) exception;
			TestLog.info(curentClassName
					+ " PrintException(): Exception raised in class :"
					+ className + " InvalidLocatorException "
					+ e1.getMessageId());
		} else if (exception instanceof ServiceNotFoundException) {
			ServiceNotFoundException e1 = (ServiceNotFoundException) exception;
			TestLog.info(curentClassName
					+ " PrintException(): raised in class " + className
					+ " ServiceNotFoundException " + e1.getMessageId());
		} else if (exception instanceof GlobalSearchException) {
			GlobalSearchException e1 = (GlobalSearchException) exception;
			TestLog.info(curentClassName
					+ " PrintException(): raised in class : " + className
					+ " GlobalSearchException " + e1.getMessageId());
		} else if (exception instanceof IllegalArgumentException) {
			IllegalArgumentException e1 = (IllegalArgumentException) exception;
			TestLog.info(curentClassName
					+ " PrintException():raised in class : " + className
					+ " IllegalArgumentException " + e1.getMessage());
		} else if (exception instanceof StreamException) {
			StreamException e1 = (StreamException) exception;
			TestLog.info(curentClassName
					+ " PrintException():raised in class : " + className
					+ " StreamException " + e1.getMessageId());
		} else if (exception instanceof InvalidParameterException) {
			InvalidParameterException e1 = (InvalidParameterException) exception;
			TestLog.info(curentClassName
					+ " PrintException():raised in class :" + className
					+ "  InvalidParameterException " + e1.getMessageId());
		} else if (exception instanceof InvalidLocatorException) {
			InvalidLocatorException e1 = (InvalidLocatorException) exception;
			TestLog.info(curentClassName
					+ " PrintException():raised in class : " + className
					+ " InvalidLocatorException " + e1.getMessageId());
		} else if (exception instanceof PlannerException) {
			PlannerException e1 = (PlannerException) exception;
			TestLog.info(curentClassName
					+ " PrintException(): raised in class :" + className
					+ " PlannerException " + e1.getMessageId());
		} else if (exception instanceof IndexOutOfBoundsException) {
			IndexOutOfBoundsException e1 = (IndexOutOfBoundsException) exception;
			TestLog.info(curentClassName
					+ " PrintException(): raised in class :" + className
					+ " IndexOutOfBoundsException " + e1.getMessage());

		} else if (exception instanceof BookingException) {
			BookingException e1 = (BookingException) exception;
			TestLog.info(curentClassName
					+ " PrintException(): raised in class :" + className
					+ " 	BookingException " + e1.getMessage());

		} else if (exception instanceof Exception) {
			Exception e1 = (Exception) exception;
			TestLog.info(curentClassName
					+ " PrintException():raised in class :" + className
					+ "  Exception " + e1.getMessage());
		}

		TestLog.info(curentClassName + " PrintException() exit");
	}

	/**
	 * To get GloblaSearchFilter
	 * 
	 * 
	 * @param:sourceType : {@link #SourceType}.
	 * 
	 * @param:searchFiled : {@link #SearchFileds}.
	 * 
	 * 
	 * */
	public GlobalSearchFilter getGSFilter(int sourceType, int searchField,
			String languageCode) {
		TestLog.info(curentClassName + " getGSFilter() : source type "
				+ sourceType + " searchField " + searchField + " languageCode"
				+ languageCode);
		GlobalSearchFilter globalSearchFilter = null;
		globalSearchFilter = GlobalSearchFilter.getGlobalSearchFilter();
		globalSearchFilter.setSource(sourceType);
		// globalSearchFilter.setSearchField(searchField);
		globalSearchFilter.setMaxResults(PPMContantFields.MAX_GSA_RESULTS);
		// globalSearchFilter.setSearchLanguage(languageCode);
		globalSearchFilter.setThreshold(PPMContantFields.GSA_THRESHOLD_LIMIT);
		TestLog.info(curentClassName + " getGSFilter() : exit");
		return globalSearchFilter;

	}

	/**
	 * 
	 * To get GloabalSearchProvider
	 * 
	 * @param: globalsearchFilter : {@link #GlobalsearchFilter}.
	 * 
	 * @param: globalsearchListener : {@link #GlobalsearchListener}.
	 * */
	public GlobalSearchProvider getGSProvider(
			GlobalSearchFilter globalSearchFilter, GlobalSearchListener listener) {
		TestLog.info(curentClassName + " getGSProvider() : entry");
		GlobalSearchProvider globalSearchProvider = null;
		SortCriteria sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);
		GlobalSearchManager gsManger = GlobalSearchManager.getInstance();
		globalSearchProvider = gsManger.getGlobalSearchProvider(
				globalSearchFilter, sortCriteria, listener);
		TestLog.info(curentClassName + " getGSProvider() : exit");
		return globalSearchProvider;
	}

	/**
	 * Method to print Search Error compare SourceAndResultSame
	 * 
	 * @param status
	 *            :SearchStatus
	 */

	public static void printGlobalSearchStatus(int status,
			String callBackMethodname) {

		TestLog.info(curentClassName + " printGlobalSearchStatus() " + status
				+ " callBackMethodname " + callBackMethodname);
		switch (status) {
		case SearchStatus.FAILED:
			TestLog.info("onSearchError: Search FAILED");
			break;
		case SearchStatus.INTERRUPTED:
			TestLog.info("onSearchError: Search INTERRUPTED");
			break;
		case SearchStatus.TIMEDOUT:
			TestLog.info("onSearchError: Search TIMEDOUT");
			break;
		case SearchStatus.TIMEDOUT_STOP_FAILED:
			TestLog.info("onSearchError: Search TIMEDOUT_STOP_FAILED");
			break;
		case SearchStatus.DISPOSE_FAILED:
			TestLog.info("onSearchError: Search DISPOSE_FAILED");
			break;
		case SearchStatus.RETRIEVAL_FAILED:
			TestLog.info("onSearchError: Search RETRIEVAL_FAILED");
			break;
		case SearchStatus.RETRIEVAL_INSUFFICIENT:
			TestLog.info("onSearchError: Search RETRIEVAL_INSUFFICIENT");
			break;
		case SearchStatus.STOP_FAILED:
			TestLog.info("onSearchError: Search STOP_FAILED");
			break;
		case SearchStatus.EXPAND_RESULT_FAILED:
			TestLog.info("onSearchError: Search EXPAND_RESULT_FAILED");
			break;
		case SearchStatus.INITIATED:
			TestLog.info("onSearchError: Search INITIATED");
		}

		TestLog.info(curentClassName + " printGlobalSearchStatus() : exit");

	}

	/**
	 * 
	 * */
	public boolean getPage(int retrievalSize, int retrievalDirection,
			GlobalSearchProvider globalSearchProvider) {
		boolean retrieveInitiated = false;

		TestLog.info(curentClassName + " getPage()  retrievalDirection is "
				+ retrievalDirection);

		if (globalSearchProvider != null) {
			try {
				int totalResultCount = globalSearchProvider.getResultCount();
				TestLog.info(curentClassName
						+ " :getPage() :totalResultCount is :  "
						+ totalResultCount);

				RetrievalConfig retrievalConfig = new RetrievalConfig();

				retrievalConfig.setDirection(retrievalDirection);

				retrievalConfig.setSize(retrievalSize);

				globalSearchProvider.retrievePage(retrievalConfig);

				retrieveInitiated = true;
				TestLog.info(curentClassName + " : getPage() : retrive sucess "
						+ retrieveInitiated);
			} catch (GlobalSearchException e) {
				TestLog.info(curentClassName
						+ ": getPage() :  GlobalSearchException : while retrive page   "
						+ e.getMessageId());
			}
		} else {
			TestLog.info(curentClassName
					+ " getPage()  : Global search provider is null");
		}

		return retrieveInitiated;
	}

	/**
	 * Method to display the test results for the global search result items.
	 * 
	 * @param gsResult
	 *            Global Search result Item
	 */
	public void printGlobalSearchResult(SearchResultItem gsResult) {
		DVBEventLocator evtLoc = null;
		DVBServiceLocator svcLoc = null;
		XTVEventLocator xtvLoc = null;

		if (gsResult != null) {
			TestLog.info("Is Collapsed: " + gsResult.isCollapsed());
			TestLog.info("Result Attributes: " + gsResult.getAttributes());
			TestLog.info("Relevency Score: " + gsResult.getRelevancyScore());
			TestLog.info("Content: " + gsResult.getContent());

			Content content = gsResult.getContent();
			if ((content != null) && (gsResult.isCollapsed() != true)) {
				TestLog.info("Content Source: " + content.getSource());

				switch (content.getSource()) {
				case ContentSourceType.TYPE_BROADCAST:
					DVBEvent dvbEvent = (DVBEvent) content;

					TestLog.info("Name: " + dvbEvent.getEventName());
					TestLog.info("Rating: " + dvbEvent.getEventRating());
					TestLog.info("Content: " + dvbEvent.getEventContent());
					TestLog.info("Duration: " + dvbEvent.getEventDuration());
					TestLog.info("Start Time: " + dvbEvent.getEventStartTime());
					TestLog.info("Thumbnail URL: " + dvbEvent.getThumbnailURL());
					TestLog.info("Star Rating: " + dvbEvent.getStarRating());
					TestLog.info("Year Of Release: "
							+ dvbEvent.getYearOfRelease());

					evtLoc = (DVBEventLocator) dvbEvent.getEventLocator();
					try {
						if (evtLoc != null) {
							svcLoc = (DVBServiceLocator) evtLoc
									.getServiceLocator();
							TestLog.info("Svc Id: " + svcLoc.getServiceId()
									+ " TSID: " + svcLoc.getTransportStreamId()
									+ " ONID: " + svcLoc.getOriginalNetworkId());

						} else {
							TestLog.info("NULL dvbLocator");
						}
					} catch (InvalidLocatorException e) {
						TestLog.info("InvalidLocatorException is thrown while retrieving the svcLoc");

					}
					break;

				case ContentSourceType.TYPE_RECORDED:
					XTVEvent xtvEvent = (XTVEvent) content;
					TestLog.info("Name: " + xtvEvent.getName());
					TestLog.info("Rating: " + xtvEvent.getEventRating());
					TestLog.info("Content: " + xtvEvent.getEventContent());
					TestLog.info("Duration: " + xtvEvent.getEventDuration());
					TestLog.info("Start Time: " + xtvEvent.getEventStartTime());
					TestLog.info("Thumbnail URL: " + xtvEvent.getThumbnailURL());
					TestLog.info("Star Rating: " + xtvEvent.getStarRating());
					TestLog.info("Year Of Release: "
							+ xtvEvent.getYearOfRelease());
					xtvLoc = (XTVEventLocator) xtvEvent.getEventLocator();
					if (xtvLoc != null) {
						TestLog.info("XTV Prog Id: " + xtvLoc.getXTVEventId());
					} else {
						TestLog.info("NULL xtvLocator");
					}
					try {
						TestLog.info("Event Viewed Status: "
								+ xtvEvent.getEventViewedStatus());
					} catch (BookingException e) {
						TestLog.info("BookingException: " + e.getMessage());
					}
					TestLog.info("Event Booking Time: "
							+ xtvEvent.getEventBookingTime());
					break;

				case ContentSourceType.TYPE_PDL:
				case ContentSourceType.TYPE_VOD:
				case ContentSourceType.TYPE_RESTART_TV:
				case ContentSourceType.TYPE_CATCHUP_TV:
					IPEvent ipEvent = (IPEvent) content;
					String progIdStr = new String(Integer.toHexString(ipEvent
							.getEventProgramID()));
					TestLog.info("ProgId{in String}: " + progIdStr);
					TestLog.info("AssetTitle: " + ipEvent.getEventName());
					TestLog.info("AssetGroupId: " + ipEvent.getGroupProgramID());
					TestLog.info("AssetDuration: " + ipEvent.getEventDuration());
					TestLog.info("AssetRating: " + ipEvent.getEventRating());
					TestLog.info("AssetStartTime: "
							+ ipEvent.getEventStartTime());
					TestLog.info("AssetCatalogueId: "
							+ ipEvent.getEventCatalogID());
					TestLog.info("Thumbnail URL: " + ipEvent.getThumbnailURL());
					TestLog.info("Star Rating: " + ipEvent.getStarRating());
					TestLog.info("Year Of Release: "
							+ ipEvent.getYearOfRelease());

					break;

				case ContentSourceType.TYPE_GROUP:
					/*
					 * GroupContent grpContent = (GroupContent) content;
					 * TestLog.info("Group locator: " +
					 * grpContent.getLocator()); TestLog.info("Parent Locator: "
					 * + grpContent.getParentLocator()); TestLog.info("Title: "
					 * + grpContent.getTitle()); TestLog.info("GroupType: " +
					 * grpContent.getType()); TestLog.info("ContentBits: " +
					 * grpContent.getContentBits()); TestLog.info("StarRating: "
					 * + grpContent.getStarRating());
					 * TestLog.info("ParentalRating: " +
					 * grpContent.getParentalRating());
					 * TestLog.info("SeasonNumber: " +
					 * grpContent.getSeasonNumber());
					 * TestLog.info("NumberOfMembers: " +
					 * grpContent.getNumberOfMembers());
					 * TestLog.info("Thumbnail URL: " +
					 * grpContent.getThumbnailURL());
					 * TestLog.info("Year Of Release: " +
					 * grpContent.getYearOfRelease()); break;
					 */
				default:
					TestLog.info("Invalid content source type");
					break;
				}

			}
		} else {
			TestLog.info("NULL SearchResultItem");
		}
	}

	/**
	 * Method to display the test results for the global search result items.
	 * 
	 * @param gsResultList
	 *            Global Search result List
	 */
	public void printGlobalSearchResultList(GlobalSearchResultList gsResultList) {
		SearchResultItem gsResult = null;
		int size = 0;

		TestLog.info("");
		if (gsResultList != null) {
			TestLog.info("Result List size: " + gsResultList.size());
			while (size < gsResultList.size()) {
				TestLog.info("Result No " + gsResultList.getCurrentIndex());
				gsResult = (SearchResultItem) gsResultList.elementAt(size);
				TestLog.info("");

				printGlobalSearchResult(gsResult);
				size++;
			}
		}
	}

	/**
	 * Method to print the CollapsedInfo
	 * 
	 * @param collapsedInfo
	 *            :CollapsedInfo type
	 */
	public static void printCollapsedInfo(CollapsedInfo collapsedInfo) {
		if (collapsedInfo != null) {
			TestLog.info("Collapsed Title: "
					+ collapsedInfo.getCollapsedTitle());
			TestLog.info("Collapsed Id: " + collapsedInfo.getCollapseId());
		}
	}

	/**
	 * Method to destroy planner request.
	 * 
	 * <p>
	 * <strong>NOTE:</strong> This is a <i><b>mandatory</b></i> call to be made
	 * by application when <code>PlannerRequest</code> object is no longer in
	 * use. This call will ensure that the resources allocated for this object
	 * are flushed completely. <br>
	 * Once destroyed, application will not get any response, if it is in queue.
	 * <br>
	 * 
	 * @throws PlannerException
	 *             If any error occurred while destroying the request like
	 *             Unrecognized request object or request is already destroyed
	 *             etc.
	 */
	public boolean destroyPlannerRequest(PlannerRequest plannerRequest) {
		try {
			plannerRequest.destroy();
			return true;
		} catch (PlannerException e) {
			TestLog.info(curentClassName
					+ " destroyPlannerRequest()  :PlannerException "
					+ e.getMessageId());
			e.printStackTrace();
			return false;
		}
	}

	public PlannerRequest createPlannerRequestforRecord(
			EventLocator eventLocator, PlannerRequestListener planReqListener) {

		PlannerRequest plannerRequest = null;
		if (eventLocator != null && planReqListener != null) {
			reqTable.clear();
			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
					eventLocator);
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
					new Integer(PlannerParam.TargetType.LOCAL_PVR));
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
					new Integer(BookingStrategy.SCHEDULE));
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
					new Integer(BookingType.RECORD));
			plannerRequestInfo = getPlannerRequestInfo(PlannerRequestType.BOOK,
					reqTable);
			plannerRequest = getPlannerRequestInstance(planReqListener,
					plannerRequestInfo);
		} else {

			TestLog.info(" [PPMHelper1] [createPlannerRequestforRecord] eventLocator and planReqListener are NULL");
		}

		return plannerRequest;

	}

	public PlannerRequest createPlannerRequestforReminder(
			EventLocator eventLocator, PlannerRequestListener planReqListener,
			boolean autoTune) {

		PlannerRequest plannerRequest = null;
		if (eventLocator != null && planReqListener != null) {
			reqTable.clear();
			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
					eventLocator);
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
					new Integer(PlannerParam.TargetType.LOCAL_PVR));
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
					new Integer(BookingStrategy.SCHEDULE));
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
					new Integer(BookingType.REMIND));
			reqTable.put(new Integer(PlannerRequestParamType.AUTO_TUNE_OPTION),
					new Boolean(autoTune));
			plannerRequestInfo = getPlannerRequestInfo(PlannerRequestType.BOOK,
					reqTable);
			plannerRequest = getPlannerRequestInstance(planReqListener,
					plannerRequestInfo);
		} else {

			TestLog.info(" [PPMHelper1] [createPlannerRequestforRecord] eventLocator and planReqListener are NULL");
		}

		return plannerRequest;

	}

	public PlannerRequest createplannerRequestRecordToReminder(
			DVBEventLocator eventLocator, PlannerRequestListener planReqListener) {

		PlannerRequest plannerRequest = null;
		reqTable.clear();
		reqTable.put(new Integer(PlannerRequestParamType.LOCATOR), eventLocator);
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		reqTable.put(new Integer(PlannerRequestParamType.AUTO_TUNE_OPTION),
				new Boolean(false));
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_UPDATE_TYPE),
				new Integer(BookingUpdateType.UPDATE_RECORD_TO_REMINDER));
		plannerRequestInfo = getPlannerRequestInfo(PlannerRequestType.UPDATE,
				reqTable);
		plannerRequest = getPlannerRequestInstance(planReqListener,
				plannerRequestInfo);
		return plannerRequest;
	}

	public PlannerRequest createplannerRequestStopRecord(
			XTVEventLocator eventLocator, PlannerRequestListener planReqListener) {

		PlannerRequest plannerRequest = null;

		reqTable.clear();
		TestLog.info("new Hashtable()");
		reqTable.put(new Integer(PlannerRequestParamType.LOCATOR), eventLocator);
		TestLog.info("PlannerRequestParamType.LOCATOR");
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(TargetType.LOCAL_PVR));
		reqTable.put(new Integer(PlannerRequestParamType.CANCELLATION_TYPE),
				new Integer(BookingCancellationType.STOP_ITEM));
		plannerRequestInfo = getPlannerRequestInfo(
				PlannerRequestType.CANCEL_BOOKING, reqTable);
		plannerRequest = getPlannerRequestInstance(planReqListener,
				plannerRequestInfo);

		return plannerRequest;
	}

	public PlannerRequest createplannerRequestForDelete(
			XTVEventLocator eventLocator, PlannerRequestListener planReqListener) {

		PlannerRequest plannerRequest = null;
		if (eventLocator != null && planReqListener != null) {
			reqTable.clear();
			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
					eventLocator);
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
					new Integer(PlannerParam.TargetType.LOCAL_PVR));
			reqTable.put(
					new Integer(PlannerRequestParamType.CANCELLATION_TYPE),
					new Integer(BookingCancellationType.DELETE_ITEM));
			plannerRequestInfo = getPlannerRequestInfo(
					PlannerRequestType.CANCEL_BOOKING, reqTable);
			plannerRequest = getPlannerRequestInstance(planReqListener,
					plannerRequestInfo);
		} else {

			TestLog.info(" [PPMHelper1] [createPlannerRequestforRecord] eventLocator and planReqListener are NULL");
		}

		return plannerRequest;

	}

	public PlannerRequest createplannerRequestForDelete(
			IPEventLocator eventLocator, PlannerRequestListener planReqListener) {

		PlannerRequest plannerRequest = null;
		if (eventLocator != null && planReqListener != null) {
			reqTable.clear();
			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
					eventLocator);
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
					new Integer(PlannerParam.TargetType.LOCAL_PVR));
			reqTable.put(
					new Integer(PlannerRequestParamType.CANCELLATION_TYPE),
					new Integer(BookingCancellationType.DELETE_ITEM));
			plannerRequestInfo = getPlannerRequestInfo(
					PlannerRequestType.CANCEL_BOOKING, reqTable);
			plannerRequest = getPlannerRequestInstance(planReqListener,
					plannerRequestInfo);
		} else {

			TestLog.info(" [PPMHelper1] [createPlannerRequestforRecord] eventLocator and planReqListener are NULL");
		}

		return plannerRequest;

	}

	public PlannerRequest createplannerRequestForSeries(
			EventLocator eventLocator, PlannerRequestListener planReqListener) {

		PlannerRequest plannerRequest = null;
		reqTable.clear();
		reqTable.put(new Integer(PlannerRequestParamType.LOCATOR), eventLocator);
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(BookingStrategy.SCHEDULE));
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_RECURRENCE),
				new Integer(BookingRecurrence.MULTIPLE));
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Integer(BookingType.RECORD));
		plannerRequestInfo = getPlannerRequestInfo(PlannerRequestType.BOOK,
				reqTable);
		plannerRequest = getPlannerRequestInstance(planReqListener,
				plannerRequestInfo);

		return plannerRequest;

	}

	public PlannerRequest createplannerRequestForRecordToSeries(
			EventLocator eventLocator, PlannerRequestListener planReqListener) {

		PlannerRequest plannerRequest = null;
		reqTable.clear();
		reqTable.put(new Integer(PlannerRequestParamType.LOCATOR), eventLocator);
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_UPDATE_TYPE),
				new Integer(BookingUpdateType.UPDATE_RECORD_TO_SERIES));
		plannerRequestInfo = getPlannerRequestInfo(PlannerRequestType.UPDATE,
				reqTable);
		plannerRequest = getPlannerRequestInstance(planReqListener,
				plannerRequestInfo);

		return plannerRequest;

	}

	public PlannerRequest createplannerRequestForDeleteSeriesRetainRecord(
			XTVEventLocator eventLocator, PlannerRequestListener planReqListener) {

		PlannerRequest plannerRequest = null;

		reqTable.clear();
		reqTable.put(new Integer(PlannerRequestParamType.LOCATOR), eventLocator);
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(TargetType.LOCAL_PVR));
		reqTable.put(
				new Integer(PlannerRequestParamType.CANCELLATION_TYPE),
				new Integer(
						BookingCancellationType.DELETE_SERIES_RETAIN_ALL_RECORDINGS));

		plannerRequestInfo = getPlannerRequestInfo(
				PlannerRequestType.CANCEL_BOOKING, reqTable);

		plannerRequest = getPlannerRequestInstance(planReqListener,
				plannerRequestInfo);
		return plannerRequest;
	}

	public PlannerRequest createplannerRequestForDeleteSeries(
			XTVEventLocator eventLocator, PlannerRequestListener planReqListener) {

		PlannerRequest plannerRequest = null;

		reqTable.clear();
		reqTable.put(new Integer(PlannerRequestParamType.LOCATOR), eventLocator);
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(TargetType.LOCAL_PVR));
		reqTable.put(new Integer(PlannerRequestParamType.CANCELLATION_TYPE),
				new Integer(BookingCancellationType.DELETE_SERIES));

		plannerRequestInfo = getPlannerRequestInfo(
				PlannerRequestType.CANCEL_BOOKING, reqTable);

		plannerRequest = getPlannerRequestInstance(planReqListener,
				plannerRequestInfo);
		return plannerRequest;
	}

	public PlannerRequest createplannerRequestForLockUpdate(
			XTVEventLocator eventLocator, PlannerRequestListener planReqListener) {

		PlannerRequest plannerRequest = null;

		reqTable.clear();
		reqTable.put(new Integer(PlannerRequestParamType.LOCATOR), eventLocator);
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		reqTable.put(new Integer(PlannerRequestParamType.LOCK_OPTION),
				new Boolean(true));
		plannerRequestInfo = getPlannerRequestInfo(PlannerRequestType.UPDATE,
				reqTable);
		plannerRequest = getPlannerRequestInstance(planReqListener,
				plannerRequestInfo);

		return plannerRequest;

	}

	public PlannerRequest createplannerRequestForUnLockUpdate(
			XTVEventLocator eventLocator, PlannerRequestListener planReqListener) {

		PlannerRequest plannerRequest = null;

		reqTable.clear();
		reqTable.put(new Integer(PlannerRequestParamType.LOCATOR), eventLocator);
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		reqTable.put(new Integer(PlannerRequestParamType.LOCK_OPTION),
				new Boolean(false));
		plannerRequestInfo = getPlannerRequestInfo(PlannerRequestType.UPDATE,
				reqTable);
		plannerRequest = getPlannerRequestInstance(planReqListener,
				plannerRequestInfo);

		return plannerRequest;

	}

	public PlannerRequest createplannerRequestForTBRSingle(
			ServiceLocator serviceLocator, String title, int recordStartTime,
			int recordDuration, PlannerRequestListener planReqListener) {

		PlannerRequest plannerRequest = null;
		PlannerTBRInfo plannerTBRInfo = PlannerTBRInfo.getTBRInfo();

		plannerTBRInfo.setRecordDuration(recordDuration);
		plannerTBRInfo.setRecordStartTime(recordStartTime);
		plannerTBRInfo.setRecordTitle(title);

		if (serviceLocator != null && planReqListener != null) {
			reqTable.clear();

			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
					serviceLocator);
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
					new Integer(PlannerParam.TargetType.LOCAL_PVR));
			reqTable.put(new Integer(
					PlannerRequestParamType.TIME_BASED_RECORDING_INFO),
					plannerTBRInfo);
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
					new Integer(PlannerParam.BookingStrategy.TIMEBASE));
			reqTable.put(
					new Integer(PlannerRequestParamType.BOOKING_RECURRENCE),
					new Integer(PlannerParam.BookingRecurrence.SINGLE));
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
					new Integer(BookingType.RECORD));
			plannerRequestInfo = getPlannerRequestInfo(PlannerRequestType.BOOK,
					reqTable);
			plannerRequest = getPlannerRequestInstance(planReqListener,
					plannerRequestInfo);
		} else {

			TestLog.info(" [PPMHelper1] [createplannerRequestForTBRSingle] One of the arguments is NULL. CHECK");
		}

		return plannerRequest;

	}

	public PlannerRequest createplannerRequestForTBRMultiple(
			ServiceLocator serviceLocator, String title, int recordStartTime,
			int recordDuration, int frequency,
			PlannerRequestListener planReqListener) {

		PlannerRequest plannerRequest = null;
		PlannerTBRInfo plannerTBRInfo = PlannerTBRInfo.getTBRInfo();

		plannerTBRInfo.setRecordDuration(recordDuration);
		plannerTBRInfo.setRecordStartTime(recordStartTime);
		plannerTBRInfo.setRecordTitle(title);
		plannerTBRInfo.setRecordFrequency(frequency);

		if (serviceLocator != null && planReqListener != null) {
			reqTable.clear();

			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
					serviceLocator);
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
					new Integer(PlannerParam.TargetType.LOCAL_PVR));
			reqTable.put(new Integer(
					PlannerRequestParamType.TIME_BASED_RECORDING_INFO),
					plannerTBRInfo);
			reqTable.put(
					new Integer(PlannerRequestParamType.BOOKING_RECURRENCE),
					new Integer(PlannerParam.BookingRecurrence.MULTIPLE));
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
					new Integer(PlannerParam.BookingStrategy.TIMEBASE));
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
					new Integer(BookingType.RECORD));
			plannerRequestInfo = getPlannerRequestInfo(PlannerRequestType.BOOK,
					reqTable);
			plannerRequest = getPlannerRequestInstance(planReqListener,
					plannerRequestInfo);
		} else {

			TestLog.info(" [PPMHelper1] [createplannerRequestForTBRSingle] One of the arguments is NULL. CHECK");
		}

		return plannerRequest;

	}

	public PlannerRequest createplannerRequestForTBRwithMaxRecord(
			ServiceLocator serviceLocator, String title, int recordStartTime,
			int recordDuration, int frequency, int numberOfRecordings,
			PlannerRequestListener planReqListener) {

		PlannerRequest plannerRequest = null;
		PlannerTBRInfo plannerTBRInfo = PlannerTBRInfo.getTBRInfo();

		plannerTBRInfo.setRecordDuration(recordDuration);
		plannerTBRInfo.setRecordStartTime(recordStartTime);
		plannerTBRInfo.setRecordTitle(title);
		plannerTBRInfo.setNumberOfActiveRecordingsOnDisk(numberOfRecordings);
		if (frequency == TBRFrequency.DAILY) {
			plannerTBRInfo.setRecordFrequency(TBRFrequency.DAILY);
		} else if (frequency == TBRFrequency.WEEKLY) {
			plannerTBRInfo.setRecordFrequency(TBRFrequency.WEEKLY);
		} else if (frequency == TBRFrequency.MONDAY_TO_FRIDAY) {
			plannerTBRInfo.setRecordFrequency(TBRFrequency.MONDAY_TO_FRIDAY);
		} else if (frequency == TBRFrequency.SUNDAY_TO_THURSDAY) {
			plannerTBRInfo.setRecordFrequency(TBRFrequency.SUNDAY_TO_THURSDAY);
		} else if (frequency == TBRFrequency.WEEKEND) {
			plannerTBRInfo.setRecordFrequency(TBRFrequency.WEEKEND);
		}

		if (serviceLocator != null && planReqListener != null) {
			reqTable.clear();

			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
					serviceLocator);
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
					new Integer(PlannerParam.TargetType.LOCAL_PVR));
			reqTable.put(new Integer(
					PlannerRequestParamType.TIME_BASED_RECORDING_INFO),
					plannerTBRInfo);
			reqTable.put(
					new Integer(PlannerRequestParamType.BOOKING_RECURRENCE),
					new Integer(PlannerParam.BookingRecurrence.MULTIPLE));
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
					new Integer(PlannerParam.BookingStrategy.TIMEBASE));
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
					new Integer(BookingType.RECORD));
			plannerRequestInfo = getPlannerRequestInfo(PlannerRequestType.BOOK,
					reqTable);
			plannerRequest = getPlannerRequestInstance(planReqListener,
					plannerRequestInfo);
		} else {

			TestLog.info(" [PPMHelper1] [createplannerRequestForTBRSingle] One of the arguments is NULL. CHECK");
		}

		return plannerRequest;

	}

	public PlannerRequest createplannerRequestForTBRSelectedDays(
			ServiceLocator serviceLocator, String title, int recordStartTime,
			int recordDuration, int selectDays,
			PlannerRequestListener planReqListener) {

		PlannerRequest plannerRequest = null;
		PlannerTBRInfo plannerTBRInfo = PlannerTBRInfo.getTBRInfo();

		plannerTBRInfo.setRecordDuration(recordDuration);
		plannerTBRInfo.setRecordStartTime(recordStartTime);
		plannerTBRInfo.setRecordTitle(title);
		plannerTBRInfo.setRecordFrequency(TBRFrequency.SELECT_DAYS);
		plannerTBRInfo.setRecordSelectDays(selectDays);

		if (serviceLocator != null && planReqListener != null) {
			reqTable.clear();

			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
					serviceLocator);
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
					new Integer(PlannerParam.TargetType.LOCAL_PVR));
			reqTable.put(new Integer(
					PlannerRequestParamType.TIME_BASED_RECORDING_INFO),
					plannerTBRInfo);
			reqTable.put(
					new Integer(PlannerRequestParamType.BOOKING_RECURRENCE),
					new Integer(PlannerParam.BookingRecurrence.MULTIPLE));
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
					new Integer(PlannerParam.BookingStrategy.TIMEBASE));
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
					new Integer(BookingType.RECORD));
			plannerRequestInfo = getPlannerRequestInfo(PlannerRequestType.BOOK,
					reqTable);
			plannerRequest = getPlannerRequestInstance(planReqListener,
					plannerRequestInfo);
		} else {

			TestLog.info(" [PPMHelper1] [createplannerRequestForTBRSingle] One of the arguments is NULL. CHECK");
		}

		return plannerRequest;

	}

	public PlannerRequest createplannerRequestForTBRCollectionNameUpdate(
			Locator eventLocator, String newCollectionName,
			PlannerRequestListener planReqListener) {

		PlannerRequest plannerRequest = null;

		reqTable.put(new Integer(PlannerRequestParamType.LOCATOR), eventLocator);
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		reqTable.put(new Integer(PlannerRequestParamType.COLLECTION_TITLE),
				newCollectionName);
		plannerRequestInfo = getPlannerRequestInfo(PlannerRequestType.UPDATE,
				reqTable);
		plannerRequest = getPlannerRequestInstance(planReqListener,
				plannerRequestInfo);

		return plannerRequest;

	}

	public PlannerRequest createplannerRequestForPDL(
			PlannerSessionConfig sesConfig, IPEvent IPevent,
			PlannerRequestListener planReqListener) {

		PlannerRequest plannerRequest = null;

		reqTable.clear();
		reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
				IPevent.getEventLocator());
		reqTable.put(new Integer(PlannerRequestParamType.IP_EVENT_INFORMATION),
				IPevent);
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Integer(BookingType.CONTENT_DOWNLOAD));
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(PlannerParam.BookingStrategy.ON_DEMAND));
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_RECURRENCE),
				new Integer(PlannerParam.BookingRecurrence.SINGLE));
		reqTable.put(
				new Integer(PlannerRequestParamType.SESSION_CONFIGURATION),
				sesConfig);
		plannerRequestInfo = getPlannerRequestInfo(PlannerRequestType.BOOK,
				reqTable);
		plannerRequest = getPlannerRequestInstance(planReqListener,
				plannerRequestInfo);

		return plannerRequest;

	}

	public PlannerRequest createplannerRequestForPDLSessionControl(
			PlannerSessionControlData sesCntrlData,
			XTVEventLocator eventLocator, PlannerRequestListener planReqListener) {

		PlannerRequest plannerRequest = null;

		reqTable.clear();
		reqTable.put(new Integer(PlannerRequestParamType.LOCATOR), eventLocator);
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));

		reqTable.put(new Integer(PlannerRequestParamType.SESSION_CONTROL_DATA),
				sesCntrlData);
		plannerRequestInfo = getPlannerRequestInfo(
				PlannerRequestType.SESSION_CONTROL, reqTable);
		plannerRequest = getPlannerRequestInstance(planReqListener,
				plannerRequestInfo);

		return plannerRequest;

	}

	public PlannerRequest createplannerRequestForPDLDisableorEnable(
			PlannerSessionControlData sesCntrlData,
			PlannerRequestListener planReqListener) {

		PlannerRequest plannerRequest = null;

		reqTable.clear();
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));

		reqTable.put(new Integer(PlannerRequestParamType.SESSION_CONTROL_DATA),
				sesCntrlData);
		plannerRequestInfo = getPlannerRequestInfo(
				PlannerRequestType.SESSION_CONTROL, reqTable);
		plannerRequest = getPlannerRequestInstance(planReqListener,
				plannerRequestInfo);

		return plannerRequest;

	}
	
	/**
	 * 
	 * @param EventToBeBooked
	 *            Event which is being booked
	 * @return wait time(in milliseconds)
	 */
	public static int getEventStartWaitTime(Event EventToBeBooked) {
		int currentTime = EPGTime.getLocalCurrentTime();
		TestLog.info("current time : "+currentTime);
		int eventStartTime = EPGTime.convertUTCTimeToLocalTime(EventToBeBooked
				.getEventStartTime());
		TestLog.info("eventStartTime time : "+eventStartTime);
		int waitDuration = eventStartTime - currentTime;
		TestLog.info("waitDuration time : "+waitDuration);
		return (THOUSAND_VALUE_MASK * waitDuration);
	}

}
