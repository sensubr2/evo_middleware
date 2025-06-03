package com.nds.droid.app.testcases.EMD_Metadata;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.pluggable.device.*;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemState;
import com.nds.epg.system.SystemStateChangeListener;

/**
 * Created by prataps on 7/13/2015.
 */
public class StorageDeviceHeper implements SystemStateChangeListener {

    public static final int WAIT_TIME_FOR_VALIDATION = 10 * 60 * 1000;
    private DeviceFilter filter;
    private DeviceList deviceList;
    private Device device;
    private StorageDevice storageDevice;

    private TestCase testCase;


    void setupExternal() {

        TestLog.info("StreamState : inside setupExternal()");
        System.out.println("StreamState : inside setupExternal()");
        filter = new DeviceFilter();
        filter.setBusType(BusType.USB);
        filter.setDeviceType(DeviceType.MASS_STORAGE);

        try {
            /*
             * registering for System State Change using
			 * registerSystemStateChangeListener() API
			 */
            SystemManager.getInstance().registerSystemStateChangeListener(this);

            deviceList = DeviceManager.getInstance().getDeviceList(filter);

            TestLog.info("deviceList size is " + deviceList.size());
            System.out.println("deviceList size is " + deviceList.size());
            TestLog.info(" System State : "
                    + SystemManager.getInstance().getSystemState());
            System.out.println(" System State : "
                    + SystemManager.getInstance().getSystemState());

        } catch (IllegalArgumentException e) {
            TestLog.info("IllegalArgumentException in registerSystemStateChangeListener()"
                    + e.getMessage());
        } catch (ObjectNotCreatedException e) {

            TestLog.info("setupExternal ObjectNotFoundException thrown "
                    + e.getMessage());
        }

        device = (Device) deviceList.get(0);

        TestLog.info(" Device Name : " + device.getName() + " Type :"
                + device.getType());

        System.out.println(" Device Name : " + device.getName() + " Type :"
                + device.getType() + " Bus information "
                + device.getBusInformation().getType());

        if ((device.getBusInformation().getType() == BusType.USB)
                && (device.getType() == DeviceType.MASS_STORAGE)) {

            storageDevice = (StorageDevice) device;

			/*
             * Register to listen storage device validation notification using
			 * addValidationListener()API
			 */
            try {
                DeviceManager.getInstance().addDeviceValidationListener(new locDeviceValidationListener());

			/*
             * Register to listen storage device status notification using
			 * addStatusListener() API
			 */

                storageDevice.addStatusListener(new LocStorageDeviceStatusChangeListener());

                StorageDeviceValidator deviceValidator = new StorageDeviceValidator(
                        storageDevice);

			/*
             * initiate the device validation process using initiateValidation()
			 * API
			 */
                TestLog.info("StreamState Suite : Initaiting Device Validation");
                System.out
                        .println("StreamState Suite : Initaiting Device Validation");
                deviceValidator.initiateValidation();

            } catch (DeviceException e) {
                TestLog.info("DeviceException in initiateValidation()"
                        + e.getExceptionID());

            } catch (IllegalArgumentException e) {
                TestLog.info("IllegalArgumentException in addStatusListener()"
                        + e.getMessage());
            }
        }
    }

    public void notifySystemStateChanged(int state) {

        TestLog.info("BookingSuite  notifySystemStateChange");
        if (state == SystemState.PVR_MODE) {
            TestLog.info("StreamState notifySystemStateChanged() state is PVR_MODE");
        } else {
            TestLog.info("StreamState notifySystemStateChanged() state is not PVR_MODE");
        }

    }


    private class locDeviceValidationListener implements DeviceValidationListener {

        public void notifyDeviceValidation(DeviceValidationReport report) {
            try {
                storageDevice.setMode(StorageDeviceMode.PVR, true);
            } catch (DeviceException e) {
                e.printStackTrace();
            }
        }
    }

    private class LocStorageDeviceStatusChangeListener implements StorageDeviceStatusListener {

        public void storageDeviceStatusChanged(StorageDevice storageDevice, int storageDeviceStatus) {

            TestLog.info("BookingSuite storageDeviceStatusChanged() : device status is "
                    + storageDeviceStatus);
            System.out
                    .println("BookingSuite storageDeviceStatusChanged() : device status is "

                            + storageDeviceStatus);

            switch (storageDeviceStatus) {

                case StorageDeviceStatus.STORAGE_DEVICE_ACTIVATED:

                    TestLog.info("Storage device is Activated");
                    break;

                case StorageDeviceStatus.STORAGE_DEVICE_MOUNTING_SUCCESS:

                    TestLog.info("Storage device is Mounted Successfully");
                    break;
                case StorageDeviceStatus.STORAGE_DEVICE_FORMAT_SUCCESS:

                    TestLog.info("Storage device is Formatted Successfully");
                    break;

                default:
                    TestLog.info(" Storage device processing");
                    break;
            }
        }
    }
}
