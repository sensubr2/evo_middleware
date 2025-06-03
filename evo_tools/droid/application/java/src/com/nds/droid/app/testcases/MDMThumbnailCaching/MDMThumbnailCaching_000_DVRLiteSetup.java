/* ***************************************************************************
 *  Copyright (c) 2014  : CISCO Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  MDMThumbnailCaching/Droid
 *  Task/Module Name    :  MDMThumbnailCaching
 *  File Name           :  MDMThumbnailCaching_DVRLiteSetup.java
 *  Author              :  Akshay R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.MDMThumbnailCaching;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.Device;
import com.nds.core.pluggable.device.DeviceException;
import com.nds.core.pluggable.device.DeviceFilter;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.core.pluggable.device.StorageDevice;
import com.nds.core.pluggable.device.StorageDeviceStatus;
import com.nds.core.pluggable.device.StorageDeviceStatusListener;
import com.nds.core.pluggable.device.StorageDeviceValidationListener;
import com.nds.core.pluggable.device.StorageDeviceValidationReport;
import com.nds.core.pluggable.device.StorageDeviceValidator;
import com.nds.core.pluggable.device.StorageDeviceFormator;
import com.nds.core.pluggable.device.StorageDeviceMode;
import com.nds.core.ObjectNotCreatedException;
    
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemState;
import com.nds.epg.system.SystemStateChangeListener;
import com.nds.epg.appbase.InvalidParameterException;

/**
 * This test-case initializes a DVR-Lite box by detecting a USB Mass Storage 
 * device and formatting it. It then sets-up the Storage Mode to PVR.
 * The test-cases passes if format was successful and System State is PVR.
 * @author akshayr
 *
 */
public class MDMThumbnailCaching_000_DVRLiteSetup extends TestCase implements 
                SystemStateChangeListener, StorageDeviceValidationListener, StorageDeviceStatusListener    {


private static final String TC = "MDMThumbnailCaching_000_DVRLiteSetup, ";

    private static final int MAX_EXECUTE_STALL_TIME             = (1*60*1000);

    private DeviceList deviceList = null;
    private Device device = null;
    private StorageDevice storageDevice = null;
    private DeviceFilter filter = null;
    private StorageDeviceFormator deviceFormator= null;
    private SystemManager sysManager = null;

    /* Test Variables */
    private boolean pvrModeSuccess = false;
    private boolean formatDone = false;


    public boolean init(String sequenceId, TestCaseParam param) {

        return true;
    }


    public void execute() {
        
        boolean status = false;
        status = setupExternalStorageDevice();
        
        if (status) {
            // If set-up is successful, stall for 1 minute to format the usb-disk and
            // set the STB mode to PVR.
            stall(MAX_EXECUTE_STALL_TIME);
        }
        else {
            // setupExternalStorageDevice has failed, fail test-case
            stall(0);
        }
    }
    
    public void unInit() {
    
        // De-register listeners
        if (storageDevice != null) {
            storageDevice.removeStatusListener(this);
            storageDevice.removeValidationListener(this);
        }
        if (sysManager != null) {
            sysManager.deregisterSystemStateChangeListener(this);
        }
        
        // Derefernce objects
        deviceList = null;
        device = null;
        storageDevice = null;
        filter = null;
        deviceFormator = null;

        // Decide Test passed if pvr mode is set and format is done
        if (pvrModeSuccess && formatDone) {
            TestLog.info(TC + " [unInit] Test case PASS");
            setResult(PASS);
        } else {
            TestLog.info(TC + " [unInit] Test case FAIL");
            setResult(FAIL);
        }
    }

    private boolean setupExternalStorageDevice ()   {
        
        TestLog.info(TC +  " [setupExternalStorageDevice] setupExternalStorageDevice entry");
        boolean status = false;
        filter = new DeviceFilter();
        filter.setBusType(BusType.USB);
        filter.setDeviceType(DeviceType.MASS_STORAGE);
    
        try {
            /*
             * registering for System State Change using
             * registerSystemStateChangeListener() API
             */
            sysManager = SystemManager.getInstance();
            sysManager.registerSystemStateChangeListener(this);
            deviceList = DeviceManager.getInstance().getDeviceList(filter);
    
            TestLog.info(TC + " [setupExternalStorageDevice] setupExternalStorageDevice deviceList size is " + deviceList.size());
            TestLog.info(TC + " [setupExternalStorageDevice] System State : "
                            + SystemManager.getInstance().getSystemState());
        } catch (IllegalArgumentException e) {
            TestLog.info(TC + " [setupExternalStorageDevice] IllegalArgumentException in registerSystemStateChangeListener()"
                            + e.getMessage());
        } catch (ObjectNotCreatedException e) {
    
            TestLog.info(TC + " [setupExternalStorageDevice] ObjectNotFoundException thrown "
                            + e.getMessage());
        }
    
        device = (Device) deviceList.get(0);
    
        TestLog.info(TC + " [setupExternalStorageDevice] Device Name : " + device.getName() + " Type :"
                        + device.getType());
    
        TestLog.info(TC + " [setupExternalStorageDevice] Device Name : " + device.getName() + " Type :"
                        + device.getType() + " Bus information "
                        + device.getBusInformation().getType());
    
        if ((device.getBusInformation().getType() == BusType.USB) &&
            (device.getType() == DeviceType.MASS_STORAGE)) {
    
            storageDevice = (StorageDevice) device;
    
            /*
             * Register to listen storage device validation notification using
             * addValidationListener()API
             */
            try {
                storageDevice.addValidationListener(this);
            } catch (IllegalArgumentException e) {
                TestLog.info(TC + " IllegalArgumentException in addValidationListener()"
                                       + e.getMessage());
            }
    
            /*
             * Register to listen storage device status notification using
             * addStatusListener() API
             */
            try {
                storageDevice.addStatusListener(this);
            } catch (IllegalArgumentException e) {
                TestLog.info(TC  + " IllegalArgumentException in addStatusListener()"
                                        + e.getMessage());
            }
    
            StorageDeviceValidator deviceValidator = new StorageDeviceValidator(
                    storageDevice);
    
            /*
             * initiate the device validation process using initiateValidation()
             * API
             */
            try {
                TestLog.info(TC + " [setupExternalStorageDevice] Initiaiting Device Validation");
                deviceValidator.initiateValidation();
            } catch (DeviceException e) {
                TestLog.info("DeviceException in initiateValidation()"
                        + e.getExceptionID());
            }
    
            status = true;
        }
        else {
            TestLog.info(TC + " [setupExternalStorageDevice] External Device is not USB Mass storage");
        }
    
        return status;
    }

    public void notifySystemStateChanged (int state) {
    
        TestLog.info(TC + " [notifySystemStateChanged]  notifySystemStateChange");
        if (state == SystemState.PVR_MODE) {
    
            TestLog.info(TC + " [notifySystemStateChanged] StreamState notifySystemStateChanged() state is PVR_MODE");
            pvrModeSuccess = true;
        } else {
            TestLog.info(TC + " [notifySystemStateChanged] StreamState notifySystemStateChanged() state is not PVR_MODE");
        }
    
    }

    public void storageDeviceStatusChanged(StorageDevice storageDevice,
            int storageDeviceStatus) {
        System.out.println(TC + " [storageDeviceStatusChanged] device status is "
                + storageDeviceStatus);
        
        boolean doFormat = false;
        
        switch (storageDeviceStatus) {
    
            case StorageDeviceStatus.STORAGE_DEVICE_ACTIVATED:
    
                TestLog.info(TC + " [storageDeviceStatusChanged] Storage device is Activated");
                if (formatDone == false) {
                    doFormat = true;
                }
                break;
    
            case StorageDeviceStatus.STORAGE_DEVICE_MOUNTING_SUCCESS:
    
                TestLog.info(TC + " [storageDeviceStatusChanged] Storage device is Mounted Successfully");
                
                break;
            case StorageDeviceStatus.STORAGE_DEVICE_FORMAT_SUCCESS:
    
                TestLog.info(TC + " [storageDeviceStatusChanged] Storage device is Formatted Successfully");
                break;
    
            case StorageDeviceStatus.STORAGE_DEVICE_MOUNTING_FAIL:
                
                if (formatDone == false) {
                    doFormat = true;
                }
                TestLog.info(TC + " [storageDeviceStatusChanged] formatting storageDevice complete.");
                break;
    
            default:
                TestLog.info(TC + " [storageDeviceStatusChanged] Storage device processing");
                break;
        }
        
        if (doFormat == true) {
            deviceFormator = new StorageDeviceFormator(storageDevice);
            TestLog.info(TC + " [storageDeviceStatusChanged] Formatting storageDevice without reboot");
            try {
                deviceFormator.start(false);
                formatDone = true;
            } catch (DeviceException e) {
                TestLog.info(TC + " [storageDeviceStatusChanged] formatting failed with exeception: " + e);
                e.printStackTrace();
            }
        }
    }

    public void notifyValidationReport(StorageDevice storageDevice,
            StorageDeviceValidationReport storageDeviceValidationReport) {
    
        int validationStatus = storageDeviceValidationReport.getValidationStatus();
        
        TestLog.info(TC + " [notifyValidationReport] storage device validation status: " + validationStatus);
        if (validationStatus != StorageDeviceValidationReport.FAIL) {
    
            try {
                /*
                 * setting device mode as PVR in storageDevice object using
                 * setMode() API
                 */
                storageDevice.setMode(StorageDeviceMode.PVR, true);
            } catch (IllegalArgumentException e) {
                TestLog.info(TC + " [notifyValidationReport] IllegalArgumentException in setMode()"
                        + e.getMessage());
            } catch (DeviceException e) {
                TestLog.info(TC + " [notifyValidationReport] DeviceException in setMode()" + e.getExceptionID());
            }
        }
        else {
            TestLog.info(TC + " [notifyValidationReport] Storage Validation failed");
        }
    }
}

