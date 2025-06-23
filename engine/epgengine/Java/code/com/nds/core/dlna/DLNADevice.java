/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG ENgine
 *  Task/Module Name    :  com.nds.core.dlna
 *  File Name           :  DLNADevice.java
 *  Author              :  Vijay Prakash
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  
 ******************************************************************************/
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

/**
 * <p>
 * <code>DLNADevice</code> represents the DLNA (Digital Living Network
 * Alliances) device features. It gives the device information like ID and name
 * to identify the device and control URL which is used for browsing the media
 * content in the device.
 * 
 */

public class DLNADevice {

    /**
     * The device is authentication successful
     */
    public static final int DEVICE_AUTHENTICATED = 0;

    /**
     * Authentication failed for this device 
     */
    public static final int DEVICE_UNAUTHENTICATED = 1;

    /*
     * Friendly name of the device, to be displayed on the screen.
     */
    private String friendlyName = null;

    /*
     * Type of the device that indicates which DLNA Device class this device
     * belongs to. <p> Standard device types are denoted by
     * urn:schemas-upnp-org:device: followed by a unique name assigned by a UPnP
     * Forum working committee. One-to-one relationship with UPnP Device
     * Templates. UPnP vendors may specify additional device types; these are
     * denoted by urn:domain-name:device: followed by a unique name assigned by
     * the vendor, where domainname is a Vendor Domain Name. </p>
     */
    private String deviceType = null;

    /*
     * control url of the Device specific service. CDS control url incase of DMS
     * device, which is used for browing the content.
     */
    private String controlURL = null;

    /*
     * optional (but recommended) String class typed property holding the model
     * number of the device.
     */
    private String modelNumber = null;

    /*
     * Universal Device Name, This is used for identifying a device uniquely.
     */
    private String udn = null;

    /*
     * FeatureSet , This is used for identifying the list of feature supported by STB as a server.
     */
    private String stbFeatureSet = null;

    /*
     * Device ID.
     */
    private int deviceID = 0;

    /*
     * Device Authentication Status.
     */
    private int deviceAuthStatus = DEVICE_UNAUTHENTICATED;

    /*
     * Device Authentication Error Status.
     */
    private int deviceAuthErrorCode = DLNADeviceAuthErrorCode.DLNA_DEVICE_STATUS_UNKNOWN_ERROR;
    
    /*
     * Default constructor for DLNADevice.
     */
    protected DLNADevice() {
        this.deviceID = DLNAConstants.INVALID_ID;
    }

    /*
     * Constructs a DLNADevice object with given given Device ID.
     */
    protected DLNADevice(int deviceID) throws DLNAException {
        this.deviceID = deviceID;
        if (natGetDevice() != DLNAConstants.OK) {
            throw new DLNAException(DLNAException.DLNA_DEVICE_NOT_AVAILABLE);
        }
    }

    /**
     * Method that returns ID of the DLNA device.
     * 
     * @return int that indicates device ID.
     */
    public int getDeviceID() {
        return this.deviceID;
    }

    /**
     * Method that returns device type of the DLNA device.
     * 
     * @return String that indicates device type.
     */
    public String getDeviceType() {
        return this.deviceType;
    }

    /**
     * Method that returns Control URL of the DLNA device. This URL is for
     * browsing the device for media content.
     * 
     * @return String that indicates the Control URL.
     */
    public String getControlURL() {
        return this.controlURL;
    }

    /**
     * Method that returns Friendly Name of the DLNA device.
     * 
     * @return String that indicates the Friendly Name.
     */
    public String getFriendlyName() {
        return this.friendlyName;
    }

    /**
     * Method returns String property holding the model number of the device. It
     * shall be specified by UPnP vendor.
     * 
     * @return String .
     */
    public String getModelNumber() {
        return this.modelNumber;
    }

    /**
     * Method returns String property holding the Universal Device Name
     * of the device.
     *
     * @return String that indicates UDN of the device.
     */
    public String getUDN() {
        return this.udn;
    }

    /**
     * Method returns String property holding the Feature set
     * of the device.
     *
     * @return String that indicates Feature set of the device.
     */
    public String getSTBFeatureSet() {
        return this.stbFeatureSet;
    }

    /**
     * Method returns device authentication status.
     *
     * @return int. possible values are
     *      {@link DEVICE_AUTHENTICATED},
     *      {@link DEVICE_UNAUTHENTICATED}
     */
    public int getDeviceAuthenticationStatus() {
        return this.deviceAuthStatus;
    }

    /**
     * Method returns exact device authentication error reason .
     *
     * @return int. possible values are
     * DLNADeviceAuthErrorCode
     */
    public int getDeviceAuthenticationErrorCode() {
        return this.deviceAuthErrorCode;
    }
    /* Native methods. */

    private native int natGetDevice();
}
//[FEATURE_MEDIA_EXTENDER_END]//
