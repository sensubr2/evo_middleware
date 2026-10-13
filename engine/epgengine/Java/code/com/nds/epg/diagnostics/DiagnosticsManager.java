/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.diagnostics
 *  File Name           :  DiagnosticsManager.java
 *  Author              :  LatishG
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.diagnostics;

import com.nds.core.epg.diagnostics.BootLoaderDiagnostics;
import com.nds.core.epg.diagnostics.DiagnosticsManagerImpl;
import com.nds.epg.appbase.InvalidParameterException;
//[FEATURE_MOCA_SUPPORT_START]//
import com.nds.epg.moca.diagnostics.MoCADiagnostics;
//[FEATURE_MOCA_SUPPORT_END]//
//[FEATURE_CHANNEL_SEGMENTATION_START]//
import com.nds.epg.diagnostics.ChannelSegmentationDiagnosticsInfo;
//[FEATURE_CHANNEL_SEGMENTATION_END]//
//[FEATURE_HDMI_CEC_SUPPORT_START]//
import com.nds.epg.diagnostics.HDMICecDiagnosticsInfo;
//[FEATURE_HDMI_CEC_SUPPORT_END]//
//[FEATURE_FP_MONITORING_START]//
import com.nds.epg.diagnostics.FPMonitoringDiagnosticsInfo;
//[FEATURE_FP_MONITORING_END]//

/**
 * The <code>DiagnosticsManager</code> abstract class represents the mechanism
 * that an application uses to manage the several diagnostics information
 * available. This class is available as a singleton, to ensure a single point
 * of control for all the diagnostics.
 */
public abstract class DiagnosticsManager {
	/**
	 * Feature ID Undefined. 
	 */
	public static final int FEATURE_ID_UNDEFINED = 0;
	
	/**
	 * Feature ID for Diagnostic info related to Thumb nail. 
	 */
	public static final int FEATURE_ID_THUMBNAIL = 1;

	/**
	 * Feature ID for Diagnostic info related to Disk like Last Spin Down Time/
	 * Last HDD Format time.
	 */
	public static final int FEATURE_ID_DISK = 2;

	/**
	 * Feature ID for diagnostic info related to EIT(CMDC-SI) cached time.
	 */
	public static final int FEATURE_ID_CAL = 3;

	/**
	 * Feature ID for diagnostic info related to HTTP like Last request/response
	 * time.
	 */
	public static final int FEATURE_ID_HTTP = 4;

	/**
	 * Feature ID for diagnostic info related to AMS like last AMS call back
	 * status.
	 */
	public static final int FEATURE_ID_AMS = 5;
	
	/**
	 * Feature ID for diagnostic info related to Catalog.
	 */
	public static final int FEATURE_ID_CATALOG = 6;

	/**
	 * Feature ID for diagnostic info related to service tune.
	 */
	public static final int FEATURE_ID_SERVICETUNE_INFO = 7;

	/**
	 * Feature ID for diagnostic info related to Signups(series/push).
	 */
	public static final int FEATURE_ID_SIGNUP_INFO = 8;

	/**
	 * Feature ID for diagnostic info related to Suppression DB.
	 */
	public static final int FEATURE_ID_SUPPRESSION_DB = 9;

	/**
	 * Feature ID for media info.
	 */
	public static final int FEATURE_ID_MEDIA_CONN_INFO = 10;
	
	/**
	 * Feature ID for Hybrid info.
	 */
	public static final int FEATURE_ID_HYBRID_INFO = 11;
	
	/**
	 * Feature ID for EIT info.
	 */
	public static final int FEATURE_ID_EIT_INFO = 12;

	/**
	 * Feature ID for diagnostic info related to DSMCC service information.
	 */
	public static final int FEATURE_ID_DSMCC = 13;
	
	/**
	 * Feature ID for the interface statistics related to 
	 * Network Layer2 and Layer3 which returns packets data.
	 */
	public static final int FEATURE_ID_IFACE_STATISTICS = 14;
	
	/**
	 * Feature ID for AV output information.
	 */
	public static final int FEATURE_ID_AV_OUTPUT_INFO = 15;

	/**
	 * Feature ID for AppStore info.
	 */
	public static final int FEATURE_ID_APPSTORE_INFO = 16;

	/**
	 * Feature ID for MoCA info.
	 */
	public static final int FEATURE_ID_MoCA_INFO = 17;

	/**
	 * MHSI Diagnostics info.
	 */
	public static final int FEATURE_ID_MHSI_INFO = 18;

	/**
	 * Feature ID for RCU Config info.
	 */
	public static final int FEATURE_ID_RCUCONFIG_INFO = 19;
	
	/**
	 * Feature ID for Channel subscription DB Info.
	 */
	public static final int FEATURE_ID_CHANNEL_SUBSCRIPTION = 20;

	/**
	 * Feature ID for Fallback TS scan Diagnostics info.
	 */
	public static final int FEATURE_ID_FALLBACK_TS_SCAN = 21;

	/**
	 * Feature ID max value used for validation.
	 */
	public static final int FEATURE_ID_MAX_VALUE = 22;

	/*
	 * An instance of the Diagnostics Manager
	 */
	private static DiagnosticsManager _Instance;

	/**
	 * Protected constructor for singleton class
	 */
	protected DiagnosticsManager() {
		/* Default constructor */
	}

	/**
	 * Singleton access to the one-and-only <code>DiagnosticsManager</code>
	 * implementation.
	 *
	 * @return the one-and-only DiagnosticsManager instance.
	 */
	public static DiagnosticsManager getInstance() {
		if (_Instance == null) {
			_Instance = new DiagnosticsManagerImpl();
		}

		return (_Instance);
	}

	/**
	 * Gets the Hardware dignostics information through the
	 * <code>HardwareDiagnostics</code> interface
	 *
	 * @return HardwareDiagnostics object
	 * @throws DiagnosticsException
	 *             when the HardwareDiagnostics object was not succesfully
	 *             retrieved
	 */
	public abstract HardwareDiagnostics getHardwareDiagnostics()
			throws DiagnosticsException;

	/**
	 * Gets the driver dignostics information through the
	 * <code>DriverDiagnostics</code> interface
	 *
	 * @return DriverDiagnostics object
	 * @throws DiagnosticsException
	 *             when the DriverDiagnostics object was not succesfully
	 *             retrieved
	 */
	public abstract DriverDiagnostics getDriverDiagnostics()
			throws DiagnosticsException;

	/**
	 * Gets the software dignostics information through the
	 * <code>SoftwareDiagnostics</code> class
	 *
	 * @param ComponentID
	 *            an identifier that determines the
	 *            <code>SoftwareDiagnostics</code> software component
	 * @see com.nds.epg.diagnostics.DiagnosticComponents
	 * @return The <code>SoftwareDiagnostics</code> for the software
	 *         component, like AppEngine or iEngine or VMEngine based on the
	 *         parameter passed
	 * @throws DiagnosticsException
	 *             When the software diagnostics component object was not
	 *             succesfully retrieved
	 * @throws InvalidParameterException
	 *             If an invalid component ID is passed to retrieve the
	 *             SoftwareDiagnostics
	 */
	public abstract SoftwareDiagnostics getSoftwareDiagnostics(byte componentID)
			throws DiagnosticsException, InvalidParameterException;

	/**
	 * Gets the status related dignostics information through the
	 * <code>StatusDiagnostics</code> interface. Currently gives information
	 * about tuning status.
	 *
	 * @return StatusDiagnostics object
	 * @throws DiagnosticsException
	 *             when the StatusDiagnostics object was not succesfully
	 *             retrieved
	 */
	public abstract StatusDiagnostics getStatusDiagnostics()
			throws DiagnosticsException;

	/**
	 * Gets the Conditional Access related dignostics information through the
	 * <code>VideoGuardDiagnostics</code> interface.
	 *
	 * @return VideoGuardDiagnostics object
	 * @throws DiagnosticsException
	 *             when the VideoGuardDiagnostics object was not succesfully
	 *             retrieved
	 */
	public abstract VideoGuardDiagnostics getVideoGuardDiagnostics()
			throws DiagnosticsException;

	//[FEATURE_REPORT_STB_PUBLIC_IP_START]//
	 /**
	  * Returns the last subscriber-management network report diagnostics.
	  *
	  * @return a snapshot of the report timestamp, outcome and HTTP status code
	  * @throws DiagnosticsException if retrieval fails or returned data is invalid
	  */
	public abstract SubscriberMgmtNWStatus getSubscriberMgmtNWStatus()
					 throws DiagnosticsException;
	//[FEATURE_REPORT_STB_PUBLIC_IP_END]//

	/**
	 * @deprecated. New method is {@link #getSoftwareDownloadDiagnostics(byte downloadSoftwareID)}
	 * Gets the software download related dignostics information through the
	 * <code>SoftwareDownloadDiagnostics</code> interface
	 *
	 * @return SoftwareDownloadDiagnstics object
	 * @throws DiagnosticsException
	 *             when the SoftwareDownloadDiagnostics object was not
	 *             succesfully retrieved
	 */
	public abstract SoftwareDownloadDiagnostics getSoftwareDownloadDiagnostics()
			throws DiagnosticsException;

	/**
	 * Gets the software down load related diagnostics information through the
	 * <code>SoftwareDownloadDiagnostics</code> interface
	 *
	 * @param downloadSoftwareID
	 * 		- {@link SoftwareDownloadDiagnostics.MRS_ID}
	 * 		- {@link SoftwareDownloadDiagnostics.BL_ID}
	 *
	 * @return SoftwareDownloadDiagnstics object
	 * @throws DiagnosticsException
	 *             when the SoftwareDownloadDiagnostics information was not
	 *             successfully retrieved
	 */
	public abstract SoftwareDownloadDiagnostics getSoftwareDownloadDiagnostics(byte downloadSoftwareID)
			throws DiagnosticsException;

	/**
	 * Get the release number for the software image flashed to the box.
	 *
	 * @return a long value denoting the original release number
	 * @throws DiagnosticsException
	 *             when invalid release number is obtained
	 */
	public abstract long getOriginalReleaseNumber() throws DiagnosticsException;

	/**
	 * Gets the SI related dignostics information through the
	 * <code>SIDiagnostics</code> interface. Currently gives information about
	 * Numbet of TS in NIT/BAT.
	 *
	 * @return SIDiagnostics object
	 */
	public abstract SIDiagnostics getSIDiagnostics();

	/**
	 * Gets the Modem related dignostics information through the
	 * <code>ModemDiagnostics</code> interface. Currently gives the DOCSIS
	 * modem upstream and down stream information
	 *
	 * @return ModemDiagnostics object
	 *         {@link com.nds.epg.diagnostics.ModemDiagnostics}
	 * @throws DiagnosticsException
	 *             when the ModemDiagnostics object was not succesfully
	 *             retrieved
	 */
	public abstract ModemDiagnostics getModemDiagnostics();
	/**
	 * Gets the PersistentStore related dignostics information through the
	 * <code>PersistentStoreDiagnostics</code> interface. Currently gives the
	 *  PersistentStore recovered items information.
	 *
	 * @return PersistentStoreDiagnostics object
	 *		   {@link com.nds.epg.diagnostics.PersistentStoreDiagnostics}
	 * @throws DiagnosticsException
	 *			   when the PersistentStoreDiagnostics object was not succesfully
	 *			   retrieved
	 */
	public abstract PersistentStoreDiagnostics getPersistentStoreDiagnostics() throws DiagnosticsException;

	/**
	 * Gets the DU diagnostics through the DUDiagnostics interface.
	 * DUDiagnostics object contains the EMM configuration parameters
	 * for the DU currently loaded by EPG. DuControl object obtained
	 * using getDuControl() of com.nds.epg.girgit.GirgitManager and
	 * DUDiagnostics object will have the same configuration values if
	 * the DU corresponding to the EMM in NVRAM has been loaded by EPG.
	 *
	 * @return DUDiagnostics object
	 *         {@link com.nds.epg.diagnostics.DUDiagnostics}
	 * @throws DiagnosticsException
	 *             when the DUDiagnostics object was not succesfully
	 *             retrieved
	 */
	public abstract DUDiagnostics getDUDiagnostics() throws DiagnosticsException;

	/**
	 * Gets the EDID releatede diagnostics information through the
	 * <code>EDIDDiagnostics</code> interface.
	 *
	 * @return EDIDDiagnostics object
	 *		   {@link com.nds.epg.diagnostics.EDIDDiagnostics}
	 * @throws DiagnosticsException
	 *			   when the EDIDDiagnostics object was not succesfully
	 *			   retrieved
	 */
	public abstract EDIDDiagnostics getEDIDDiagnostics() throws DiagnosticsException;

	/**
	 * Get the status of the HDMI service is authorized or not.
	 * If Card is removed or Not Readable Status will be True.
	 *
	 * @return a Boolean value denoting the Status of the HDMI service is authorized or not.
	 * @throws DiagnosticsException
	 *             when boolean object was not successfully
	 *             retrieved
	 */
	public abstract boolean IsHDMIServiceAuthorised() throws DiagnosticsException;

	/**
	 * Gets the Boot Loader dignostics information through the
	 * <code>BootLoaderDiagnostics</code>
	 *
	 * @return BootLoaderDiagnostics object
	 */
	public abstract BootLoaderDiagnostics getBootLoaderDiagnostics();


    /**
     * Get the AMS(Audience Management System) version number.
     * The return value gives Major and Minor version.
     *
     * @return a String value denoting the AMS component version number in the
     *         format "Major.Minor.0"
     * @throws DiagnosticsException
     *         When not able to retrive the AMS version number.
     */
    public abstract String getAMSVersion() throws DiagnosticsException;

    /**
	 * Get the diagnostics information about the AMS.
	 * 
	 * @return an object of type AMSDiagnosticsInfo which contains the required
	 *         AMS diagnostics information.
	 * 
	 * @throws DiagnosticsException
	 *             When not able to retrieve the AMS diagnostics informations.
	 */
	public abstract AMSDiagnosticsInfo getAMSDiagnosticsInfo()
			throws DiagnosticsException;

	/**
	 * Get the network device information.
	 * 
	 * @return an object of type NetworkDeviceInfo which contains the network
	 *         device information.
	 * 
	 * @throws DiagnosticsException
	 *             When not able to retrive the network device informations. Ex
	 *             : When network device is not available.
	 */
	public abstract NetworkDeviceInfo getNetworkDeviceInfo()
			throws DiagnosticsException;

	
	/**
	 * Get the front end type information.
	 * 
	 * @return an object of type FrontEndDiagnostics which contains the network
	 *         device information.
	 * 
	 * @throws DiagnosticsException
	 *             When not able to retrive the FrontEndDiagnostics. 
	 *             
	 */
	public abstract FrontEndDiagnostics getFrontEndDiagnostics()
			throws DiagnosticsException;
	
	/**
	 * Get the Last Successful DCSS Reprogramming version info.
	 * 
	 * @return an object of type DcssReprogramDiagnostics which contains the Last Successful 
	 *         DCSS Reprogramming version information.
	 * 
	 * @throws DiagnosticsException
	 *             When not able to retrieve the DcssReprogramDiagnostics object
	 *            
	 */
//[FEATURE_DCSS_REPROGRAMMING_START]//
	public abstract DcssReprogramDiagnostics getDcssReprogramDiagnostics()
			throws DiagnosticsException;
	
//[FEATURE_DCSS_REPROGRAMMING_END]//

	/**
	 * Gets the ABR(Adaptive BitRate) Streaming related diagnostics information
	 * through the <code>ABRStreamingDiagnostics</code> interface.
	 *
	 * @return ABRStreamingDiagnostics object
	 */
	public abstract ABRStreamingDiagnostics getABRStreamingDiagnostics();

	/**
	 * Gets the girgit diagnostics information through the
	 * <code>GirgitDiagnostics</code>
	 *
	 * @return GirgitDiagnostics object
	 */
	public abstract GirgitDiagnostics getGirgitDiagnostics() throws DiagnosticsException;

//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_START]// || //[FEATURE_MR_DVR_SERVER_START]//
	/**
	 * Gets the media server diagnostics information.
	 * 
	 * @return MediaServerDiagnostics object
	 */
	public abstract MediaServerDiagnostics getMediaServerDiagnostics();
//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_END]// || //[FEATURE_MR_DVR_SERVER_END]//
	/**
	 * Gets the DRM(Digital Rights Managements) dignostics information through
	 * the <code>DRMDiagnostics</code>
	 * 
	 * @throws DiagnosticsException
	 *             When not able to retrive DRMDiagnostics.
	 * @return DRMDiagnostics object
	 */
	public abstract DRMDiagnostics getDRMDiagnostics()
			throws DiagnosticsException;
	
//[FEATURE_DEBUG_DIAGNOSTICS_START]//
	/**
	 * Method to get the feature diagnostic info based on feature Id.
	 * 
	 * @param featureId
	 *            feature Id can be anyone from below <br>
	 *            {@link #FEATURE_ID_THUMBNAIL}<br> {@link #FEATURE_ID_DISK} <br>
	 *            {@link #FEATURE_ID_CAL}<br> {@link #FEATURE_ID_HTTP} <br>
	 *            {@link #FEATURE_ID_AMS}<br> {@link #FEATURE_ID_CATALOG} <br>
	 *            {@link #FEATURE_ID_SERVICETUNE_INFO}
	 * 
	 * @throws IllegalArgumentException
	 *             If feature Id provided is not valid.
	 * @return Diagnostic info as a string<br>
	 * 
	 *         <b>NOTE:</b>String returned will be formatted by components.
	 */
	public abstract String getFeatureDiagnosticInfo(final int featureId);
//[FEATURE_DEBUG_DIAGNOSTICS_END]//

	/**
	 * Gets the Tuner diagnostics information through the
	 * {@link com.nds.epg.diagnostics.TunerDiagnostics}
	 * 
	 * @throws IllegalArgumentException
	 *             When invalid frontend type
	 *             {@link com.nds.epg.system.transportstream.frontEndType} or
	 *             the tunerID
	 *             {@link com.nds.epg.transportstream.TransportStreamManager}is
	 *             passed.
	 * @return TunerDiagnostics object
	 */
	public abstract TunerDiagnostics getTunerDiagnostic(
			final byte frontEndType, final byte tunerID)
			throws IllegalArgumentException;

//[FEATURE_PERSIST_CRITICAL_ERROR_START]//
	/**
	 * Gets the Critical error information from NVRAM or other storage medium (as configured for the Project).
	 * The critical errors typically stored are: crash, unhandled exceptions, memory allocation failure and others.
	 * If the storage medium is configured as NVRAM, the order of the messages in the string array
	 * cannot be determined. But since the maximum number of errors in NVRAM is expected to be
	 * low, so the order can be visually determined by the time-stamp - which is part of the string.
	 * 
	 * If the storage medium is XTVFS or FFS, then large number of error message can be configured
	 * to be stored. In this case the order of messages will be ascending (i.e. oldest first)
	 * 
	 * @throws DiagnosticsException
	 *             When not able to retrive Critical Error
	 * @return String - Critical error message
	 */
	public abstract String[] getCriticalErrors() throws DiagnosticsException;
//[FEATURE_PERSIST_CRITICAL_ERROR_END]//

//[FEATURE_MEDIA_GATEWAY_START]//
	/**
	 * Gets the media gateway diagnostics information through the
	 * {@link com.nds.epg.diagnostics.MediaGatewayDiagnostics}
	 * 
	 * @return MediaGatewayDiagnostics object
	 */
	public abstract MediaGatewayDiagnostics getMediaGatewayDiagnostics()
			throws DiagnosticsException;
	//[FEATURE_MEDIA_GATEWAY_END]//

//[FEATURE_SWM_SUPPORT_START]//
	/**
	 * Get SWM(Single Wire Multiswitch) diagnostics information.
	 * 
	 * @return SWMDiagnostics object
	 * @throws DiagnosticsException
	 * 		When not able to retrieve SWM diagnostics information.
	 */
	public abstract SWMDiagnostics getSWMDiagnostics()
			throws DiagnosticsException;
//[FEATURE_SWM_SUPPORT_END]//

//[FEATURE_NETFLIX_APP_START]//
	/**
	 * Gets the Netflix diagnostics information.
	 * {@link com.nds.epg.diagnostics.NetflixDiagnostics}
	 * 
	 * @return NetflixDiagnostics object
	 */
	public abstract NetflixDiagnostics getNetflixDiagnostics()
			throws DiagnosticsException;
//[FEATURE_NETFLIX_APP_END]//

	/**
	 * Gets the Server diagnostics information through 
	 * {@link com.nds.epg.diagnostics.ServerDiagnostics}
	 *
	 * @param serverType
	 * 
	 * @return ServerDiagnostics object
	 * @throws IllegalArgumentException
	 * 			If the requested serverType is not supported.
	 */
	public abstract ServerDiagnostics getServerDiagnostics(int serverType);

	
//[FEATURE_MOCA_SUPPORT_START]//
	/**
	 * Gets the MoCA Diagnostics information.
	 * {@link com.nds.epg.moca.MoCADiagnostics}
	 * 
	 * @return MoCADiagnostics object
	 */
	public abstract MoCADiagnostics getMoCADiagnostics();
//[FEATURE_MOCA_SUPPORT_END]//

//[FEATURE_REMOTE_QUICKSET_START]//
	/**
	 * Gets the RCU Diagnostics information.
	 * {@link com.nds.epg.rcuconfig.RCUConfigDiagnostics}
	 * 
	 * @return RCUConfigDiagnostics object
	 */
	public abstract RCUConfigDiagnostics getRCUConfigDiagnostics();
//[FEATURE_REMOTE_QUICKSET_END]//

//[FEATURE_CHANNEL_SEGMENTATION_START]//
	/**
	 * Gets the Channel segmentation Diagnostics information.
	 * {@link com.nds.epg.ChannelSegmentation.ChannelSegmentationDiagnosticsInfo}
	 *
	 * @return ChannelSegmentationDiagnosticsInfo object
	 * @throws DiagnosticsException
	 * 		When not able to retrieve cs diagnostics information.
	 */
	public abstract ChannelSegmentationDiagnosticsInfo getChannelSegmentationDiagnosticsInfo()
			throws DiagnosticsException;
//[FEATURE_CHANNEL_SEGMENTATION_END]//

//[FEATURE_HDMI_CEC_SUPPORT_START]//
	/**
	 * Gets the HDMI CEC Diagnostics information.
	 * {@link com.nds.epg.diagnostics.HDMICecDiagnosticsInfo}
	 *
	 * @return HDMICecDiagnosticsInfo object
	 * @throws DiagnosticsException When not able to retrieve HDMI CEC
	 *                              diagnostics information.
	 */
	public abstract HDMICecDiagnosticsInfo getHDMICECDiagnosticsInfo()
			throws DiagnosticsException;
//[FEATURE_HDMI_CEC_SUPPORT_END]//

//[FEATURE_FP_MONITORING_START]//
	/**
	 * Gets the FP monitoring diagnostics information.
	 * {@link com.nds.epg.diagnostics.FPMonitoringDiagnosticsInfo}
	 *
	 * @return FPMonitoringDiagnosticsInfo object
	 * @throws DiagnosticsException When not able to retrieve FP monitoring
	 *                              diagnostics information.
	 */
	public abstract FPMonitoringDiagnosticsInfo getFPMonitoringDiagnosticsInfo()
			throws DiagnosticsException;
//[FEATURE_FP_MONITORING_END]//
}
