/* ***************************************************************************
 *  Created on Aug 9, 2009
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  DVRLiteLiveToPVR
 *  File Name           :  USBPlugginTestCase8.java
 *  Author              :  Anoop Samar
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.DVRLiteLiveToPVR;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.DeviceException;
import com.nds.core.pluggable.device.DeviceFilter;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.core.pluggable.device.DeviceMode;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.core.pluggable.device.StorageDevice;
import com.nds.core.pluggable.device.StorageDeviceFormator;
import com.nds.core.pluggable.device.StorageDeviceStatus;
import com.nds.core.pluggable.device.StorageDeviceStatusListener;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemState;
import com.nds.epg.system.SystemStateChangeListener;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.xtvsi.rcm.ConflictException;

/*TC Description - User sets the storage device mode as XTV, formats the device and then wait for change the system state to PVR.*/
public class USBPlugginTestCase8 extends TestCase {

	private TestCaseParam tcp = null;

	private StorageDevice storageDevice = null;

	private ServiceList serList = null;

	private Service service = null;

	private Event event = null;

	private DeviceList deviceList = null;

	private XTVEventList xEventList = null;

	private StorageDeviceStatusListenerImpl statusListener = new StorageDeviceStatusListenerImpl();

	private SystemStateChangeListenerImpl systemStatusListener = new SystemStateChangeListenerImpl();

	private DeviceFilter filter = new DeviceFilter();

	private boolean testCasePassed = false;

	private USBPlugginTestCase8 myTestCase = this;

	public boolean init(String Id, TestCaseParam param) {
		tcp = param;
		int bookingType = BookingType.NONE;
		int i = 0;
		boolean ret = true;

		try {
			ReminderOperartion.deleteAllReminders();
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			service = (Service) serList.elementAt(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			TestLog.debug(" Service name = " + service.getServiceName());

			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterMaxEvent(ParameterExtractor
					.getIntParamValue(tcp, "Max_Event"));
			DVBEventList eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			TestLog.debug(" Size of Event List is = " + eventList.size());

			for (i = 0; i < ParameterExtractor.getIntParamValue(tcp,
					"Max_Event"); i++) {
				event = (Event) eventList.elementAt(i);
				TestLog.debug("Event name" + event.getEventName());
				bookingType = BookingType.REMIND;
				ReminderOperartion.addXTVBooking(event, bookingType);
				TestLog.debug("Booked event no" + i);
				ReminderOperartion.commit();
			}

			filter.setBusType(BusType.USB);
			filter.setDeviceType(DeviceType.MASS_STORAGE);
			deviceList = DeviceManager.getInstance().getDeviceList(filter);
			TestLog.debug("Device List size is" + deviceList.size());

			if (deviceList.size() != 0) {
				storageDevice = (StorageDevice) deviceList
						.get(ParameterExtractor.getIntParamValue(tcp, "INDEX"));
				TestLog
						.debug(" Registering the storage device status listener ");
				storageDevice.addStatusListener(statusListener);
				TestLog.debug(" Registering the system state change listener ");
				SystemManager.getInstance().registerSystemStateChangeListener(
						systemStatusListener);
			} else {
				TestLog.debug(" MASS_STORAGE device is not connected ");
				ret = false;
			}

		} catch (ObjectNotCreatedException e) {
			TestLog
					.debug(" IllegalArgumentException thrown by addConnectionListener()");
			e.printStackTrace();
			ret = false;
		} catch (InvalidServiceException e) {
			TestLog
					.debug(" InvalidServiceException thrown by getServiceEventList()");
			ret = false;
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" InvalidParameterException thrown by addXTVBooking() or commit() or deleteAllReminders()");
		} catch (InvalidEventFilterException e) {
			TestLog
					.debug("InvalidEventFilterException thrown by getServiceEventList()");
			ret = false;
		} catch (BookingException e) {
			if (e.getMessageId() == BookingException.EXCEEDS_MAX_BOOKINGS) {
				TestLog
						.debug("BookingException thrown by addXTVBooking() because of EXCEEDS_MAX_BOOKINGS");
				ret = true;
			} else {
				TestLog
						.debug("BookingException thrown by addXTVBooking() or commit() or deleteAllReminders()");
				ret = false;
			}
		} catch (ConflictException e) {
			TestLog.debug("ConflictException thrown by addXTVBooking()");
			ret = false;
		} catch (IllegalArgumentException e) {
			TestLog
					.debug(" [init()] Exception IllegalArgumentException thrown by addStatusListener()");
			e.printStackTrace();
			ret = false;
		}		
		return ret;
	}

	public void execute() {
		try {
			storageDevice.setMode(DeviceMode.XTV, true);
			stall(30000);
		} catch (IllegalArgumentException e) {
			TestLog
					.debug(" [init()] Exception IllegalArgumentException thrown by setMode()");
			e.printStackTrace();
			testCasePassed = false;
		} catch (DeviceException e) {
			TestLog
					.debug(" [init()] Exception DeviceException thrown by setMode()");
			e.printStackTrace();
			testCasePassed = false;
		}

	}

	private class StorageDeviceStatusListenerImpl implements
			StorageDeviceStatusListener {
		public void storageDeviceStatusChanged(StorageDevice storageDev,
				int devStatus) {
			boolean rebootRequired = false;

			storageDevice = storageDev;
			TestLog.debug(" Got storage device status notification ");
			TestLog.debug(" Storage device status is " + devStatus);

			if ((devStatus == StorageDeviceStatus.STORAGE_DEVICE_MOUNTING_FAIL)) {
				try {
					StorageDeviceFormator formator = new StorageDeviceFormator(
							storageDevice);
					formator.start(rebootRequired);
					myTestCase.stall(30000);
				} catch (IllegalArgumentException e) {
					TestLog
							.debug(" [init()] Exception IllegalArgumentException thrown by formator()");
					e.printStackTrace();
					testCasePassed = false;
				} catch (DeviceException e) {
					TestLog
							.debug(" [init()] Exception DeviceException thrown by formator()");
					e.printStackTrace();
					testCasePassed = false;
				}
			} else if ((devStatus == StorageDeviceStatus.STORAGE_DEVICE_FORMAT_SUCCESS)
					|| (devStatus == StorageDeviceStatus.STORAGE_DEVICE_ACTIVATED)) {
				myTestCase.stall(30000);
			} else {
				testCasePassed = false;
			}
		}
	}

	private class SystemStateChangeListenerImpl implements
			SystemStateChangeListener {
		public void notifySystemStateChanged(int systemState) {
			int reminderListSize = 0;

			TestLog.debug(" Got system status change notification ");
			TestLog.debug(" Current system status is" + systemState);
			if (systemState == SystemState.PVR_MODE) {
				XTVEventFilter xEventFilter = (XTVEventFilter) XTVEventFilter
						.getXTVEventFilter();
				xEventFilter.setXTVFilterType(XTVFilterType.REMIND);
				try {
					xEventList = (XTVEventList) XTVManager.getInstance()
							.getXTVEventList(xEventFilter,
									XTVSortType.EVENT_START_TIME);
					reminderListSize = xEventList.size();
					TestLog.debug(" xEventList Size =  " + reminderListSize);

					if (reminderListSize == (ParameterExtractor
							.getIntParamValue(tcp, "Max_Event"))) {
						testCasePassed = true;
					}
				} catch (InvalidParameterException e) {
					TestLog
							.debug(" InvalidParameterException thrown by getXTVEventList()");
					e.printStackTrace();
					testCasePassed = false;
				} catch (BookingException e) {
					TestLog
							.debug(" BookingException thrown by getXTVEventList()");
					e.printStackTrace();
					testCasePassed = false;
				}
			}
		}
	}

	public void unInit() {

		try {
			TestLog.debug(" Deregistering the storage device status listener ");
			storageDevice.removeStatusListener(statusListener);
			TestLog.debug(" Deregistering the system state change listener ");
			SystemManager.getInstance().deregisterSystemStateChangeListener(
					systemStatusListener);
			ReminderOperartion.deleteAllReminders();
		} catch (IllegalArgumentException e) {
			TestLog
					.debug(" [unInit()] Exception IllegalArgumentException thrown by removeStatusListener()");
			e.printStackTrace();
			testCasePassed = false;
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" InvalidParameterException thrown by deleteAllReminders()");
		} catch (BookingException e) {
			TestLog.debug(" BookingException thrown by deleteAllReminders()");
		}
		if (testCasePassed == true) {
			TestLog.debug(" USBPlugginTestCase8 : PASSED ");
			setResult(PASS);
		} else {
			TestLog.debug(" USBPlugginTestCase8 : FAILED ");
			setResult(FAIL);
		}
	}
}
