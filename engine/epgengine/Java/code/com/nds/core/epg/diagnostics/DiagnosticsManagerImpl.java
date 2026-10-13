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
 *  Project Name        :  NDS Core EPG Engine - Implementation
 *  Task/Module Name    :  com.nds.core.epg.diagnostics
 *  File Name           :  DiagnosticsManagerImpl.java
 *  Author              :  LatishG
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.epg.diagnostics;

import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.diagnostics.ABRStreamingDiagnostics;
import com.nds.epg.diagnostics.DRMDiagnostics;
import com.nds.epg.diagnostics.DUDiagnostics;
//[FEATURE_DCSS_REPROGRAMMING_START]//
import com.nds.epg.diagnostics.DcssReprogramDiagnostics;
//[FEATURE_DCSS_REPROGRAMMING_END]//
import com.nds.epg.diagnostics.DiagnosticComponents;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.DiagnosticsManager;
//[FEATURE_REPORT_STB_PUBLIC_IP_START]//
import com.nds.epg.diagnostics.SubscriberMgmtNWStatus;
//[FEATURE_REPORT_STB_PUBLIC_IP_END]//
import com.nds.epg.diagnostics.DriverDiagnostics;
import com.nds.epg.diagnostics.EDIDDiagnostics;
import com.nds.epg.diagnostics.FrontEndDiagnostics;
import com.nds.epg.diagnostics.GirgitDiagnostics;
import com.nds.epg.diagnostics.HardwareDiagnostics;
import com.nds.epg.diagnostics.MediaGatewayDiagnostics;
//[FEATURE_SWM_SUPPORT_START]//
import com.nds.epg.diagnostics.SWMDiagnostics;
//[FEATURE_SWM_SUPPORT_END]//
import com.nds.epg.diagnostics.TunerDiagnostics;

//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_START]// || //[FEATURE_MR_DVR_SERVER_START]//
import com.nds.epg.diagnostics.MediaServerDiagnostics;
//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_END]// || //[FEATURE_MR_DVR_SERVER_END]//

import com.nds.epg.diagnostics.ModemDiagnostics;
import com.nds.epg.diagnostics.PersistentStoreDiagnostics;
//[FEATURE_REMOTE_QUICKSET_START]//
import com.nds.epg.diagnostics.RCUConfigDiagnostics;
//[FEATURE_REMOTE_QUICKSET_END]//
import com.nds.epg.diagnostics.SIDiagnostics;
import com.nds.epg.diagnostics.SoftwareDiagnostics;
import com.nds.epg.diagnostics.SoftwareDownloadDiagnostics;
import com.nds.epg.diagnostics.StatusDiagnostics;
import com.nds.epg.diagnostics.VideoGuardDiagnostics;
//[FEATURE_MOCA_SUPPORT_START]//
import com.nds.epg.moca.diagnostics.MoCADiagnostics;
import com.nds.core.epg.moca.diagnostics.MoCADiagnosticsImpl;
//[FEATURE_MOCA_SUPPORT_END]//
import com.nds.epg.system.transportstream.FrontEndType;
import com.nds.epg.system.transportstream.TransportStreamManager;

import com.nds.epg.diagnostics.NetflixDiagnostics;

import com.nds.epg.diagnostics.AMSDiagnosticsInfo;
import com.nds.epg.diagnostics.NetworkDeviceInfo;

import com.nds.epg.diagnostics.ServerDiagnostics;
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
 * The implementation of <code>DiagnosticsManager</code> abstract class.
 */

public final class DiagnosticsManagerImpl extends DiagnosticsManager {

	public static final boolean featureEnabled = true;

	/**
	 * Gets the hardware diagnostics information through the
	 * <code>HardwareDiagnostics</code> interface
	 *
	 * @see com.nds.epg.diagnostics.DiagnosticsManager#getHardwareDiagnostics()
	 */
	public HardwareDiagnostics getHardwareDiagnostics()
			throws DiagnosticsException {
		return new HardwareDiagnosticsImpl();
	}

	/**
	 * Gets the driver diagnostics information through the
	 * <code>DriverDiagnostics</code> interface
	 *
	 * @see com.nds.epg.diagnostics.DiagnosticsManager#getDriverDiagnostics()
	 */
	public DriverDiagnostics getDriverDiagnostics() throws DiagnosticsException {
		return new DriverDiagnosticsImpl();
	}

	/**
	 * Gets the software diagnostics information of the component whose ID is
	 * given in the parameter For Possible values see
	 * <code>com.nds.epg.diagnostics.DiagnosticsComponent</code> interface
	 * 
	 * @see com.nds.epg.diagnostics.DiagnosticsManager#getSoftwareDiagnostics(byte)
	 */

	public SoftwareDiagnostics getSoftwareDiagnostics(final byte componentID)
			throws DiagnosticsException, InvalidParameterException {
		SoftwareDiagnostics objDiag = null;
		switch (componentID) {
		case DiagnosticComponents.IENGINE:
			objDiag = new IEngineDiagnostics();
			break;
		case DiagnosticComponents.VMENGINE:
			objDiag = new VMEngineDiagnostics();
			break;
		case DiagnosticComponents.HTMLENGINE:
			objDiag = new HTMLEngineDiagnostics();
			break;
		case DiagnosticComponents.APPENGINE:
			objDiag = new AppEngineDiagnostics();
			break;
		case DiagnosticComponents.APPLICATION:
			objDiag = new ApplicationDiagnostics();
			break;
		case DiagnosticComponents.APPMGR:
			objDiag = new AppMgrDiagnostics();
			break;
		case DiagnosticComponents.CASM:
			objDiag = new CASMDiagnostics();
			break;
		case DiagnosticComponents.MIDDLEWARE:
			objDiag = new MiddleWareDiagnostics();
			break;
		case DiagnosticComponents.RECVSOFTWARE:
			objDiag = new RecvSoftwareDiagnostics();
			break;
		case DiagnosticComponents.HDI2CDISHIM:
			objDiag = new Hdi2CdiShimDiagnostics();
			break;
		case DiagnosticComponents.GRAPHICS:
			objDiag = new GraphicsDiagnostics();
			break;
		case DiagnosticComponents.VERIFIER_GLUE:
			objDiag = new VerifierGlueDiagnostics();
			break;
		case DiagnosticComponents.XTV:
			objDiag = new XTVDiagnostics();
			break;
		case DiagnosticComponents.EPGENGINE:
			objDiag = new EPGEngineDiagnostics();
			break;
		case DiagnosticComponents.NETFRONT_BROWSER:
			//[FEATURE_NETFRONT_BROWSER_START]//
			if (featureEnabled) {
				objDiag = new NetFrontBrowserDiagnostics();
				break;
			} else
			//[FEATURE_NETFRONT_BROWSER_END]//
			{
				throw new InvalidParameterException(
						InvalidParameterException.FEATURE_NOT_SUPPORTED,
						"Netfront Feature Not supported");
			}

	case DiagnosticComponents.ACM:
//[FEATURE_APPSTORE_START]//
            if(featureEnabled)
            {
                objDiag = new ACMDiagnostics();
					break;
            }
            else
//[FEATURE_APPSTORE_END]//
            {
                throw new InvalidParameterException(
                InvalidParameterException.FEATURE_NOT_SUPPORTED,
                "Appstore Feature Not supported");
            }

		default:
			throw (new InvalidParameterException(0,
					"getSoftwareDiagnostics: Invalid Argument " + componentID));
		}
		if (objDiag == null) {
			throw new DiagnosticsException(0);
		} else {
			if (natGetSoftwareDiagnostics(objDiag, componentID) != JNI.OK) {
				throw new DiagnosticsException(0,
						"getSoftwareDiagnostics: Invalid SoftwareDiagnostics object");
			}
			return objDiag;
		}
	}

	/**
	 * Get access to the status related dignostics information through the
	 * <code>StatusDiagnostics</code> interface
	 *
	 * @see com.nds.epg.diagnostics.DiagnosticsManager#getStatusDiagnostics()
	 */
	public StatusDiagnostics getStatusDiagnostics() throws DiagnosticsException {
		return new StatusDiagnosticsImpl();
	}

	/**
	 * Get access to the CA related dignostics information through the
	 * <code>CADiagnostics</code> interface
	 *
	 * @see com.nds.epg.diagnostics.DiagnosticsManager#getVideoGuardDiagnostics()
	 */
	public VideoGuardDiagnostics getVideoGuardDiagnostics()
			throws DiagnosticsException {
		return new VideoGuardDiagnosticsImpl();
	}

//[FEATURE_REPORT_STB_PUBLIC_IP_START]//
	public SubscriberMgmtNWStatus getSubscriberMgmtNWStatus()
			throws DiagnosticsException {
		return new SubscriberMgmtNWStatusImpl();
	}
//[FEATURE_REPORT_STB_PUBLIC_IP_END]//

	/**
	 * Get access to the software download related dignostics information
	 * through the <code>SoftwareDownloadDiagnstics</code> interface
	 *
	 * @deprecated. New method is {@link #getSoftwareDownloadDiagnostics(byte downloadSoftwareID)}
	 *
	 * @see com.nds.epg.diagnostics.DiagnosticsManager#getSoftwareDownloadDiagnostics()
	 */
	public SoftwareDownloadDiagnostics getSoftwareDownloadDiagnostics()
			throws DiagnosticsException {
		return new SoftwareDownloadDiagnosticsImpl();
	}

	/**
	 * Get access to the software download related dignostics information
	 * through the <code>SoftwareDownloadDiagnstics</code> interface
	 *
	 * @see com.nds.epg.diagnostics.DiagnosticsManager#getSoftwareDownloadDiagnostics(byte downloadSoftwareID)
	 */
	public SoftwareDownloadDiagnostics getSoftwareDownloadDiagnostics(final byte downloadSoftwareID)
			throws DiagnosticsException {
		return new SoftwareDownloadDiagnosticsImpl(downloadSoftwareID);
	}

	/**
	 * Get the release number.
	 * 
	 * @return a long value denoting the original release number
	 */
	public long getOriginalReleaseNumber() throws DiagnosticsException {

		final long originalReleaseNumber = natGetOriginalReleaseNumber();
		if (originalReleaseNumber < 0) {
			throw new DiagnosticsException(0,
					"getOriginalReleaseNumber: Invalid Original Release Number");
		} else {
			return originalReleaseNumber;
		}
	}

	/**
	 * Gets the SI related dignostics information through the
	 * <code>SIDiagnostics</code> interface. Currently gives information about
	 * Numbet of TS in NIT/BAT.
	 * 
	 * @return SIDiagnostics object{@link com.nds.epg.diagnostics.SIDiagnostics}
	 */
	public SIDiagnostics getSIDiagnostics() {
		return new SIDiagnosticsImpl();
	}

	/**
	 * Gets the Modem related dignostics information through the
	 * <code>ModemDiagnostics</code> interface. Currently gives the DOCSIS modem
	 * upstream and down stream information
	 * 
	 * @return ModemDiagnostics object
	 *         {@link com.nds.epg.diagnostics.ModemDiagnostics}
	 * @throws DiagnosticsException
	 *             when the ModemDiagnostics object was not succesfully
	 *             retrieved
	 */
	public ModemDiagnostics getModemDiagnostics() {
		return new ModemDiagnosticsImpl();
	}

	/**
	 * Gets the PersistentStore related dignostics information through the
	 * <code>PersistentStoreDiagnostics</code> interface. Currently gives the
	 * PersistentStore recovered items information.
	 * 
	 * @return PersistentStoreDiagnostics object
	 *         {@link com.nds.epg.diagnostics.PersistentStoreDiagnostics}
	 * @throws DiagnosticsException
	 *             when the PersistentStoreDiagnostics object was not
	 *             succesfully retrieved
	 */
	public PersistentStoreDiagnostics getPersistentStoreDiagnostics() {
		return new PersistentStoreDiagnosticsImpl();
	}

	public DUDiagnostics getDUDiagnostics() throws DiagnosticsException {
		//[FEATURE_DU_TARGETING_START]//
		if (featureEnabled) {
			final DUDiagnostics duDiag = new DUDiagnosticsImpl();
			if (natGetDUDiagnostics(duDiag) == JNI.ERROR) {
				throw new DiagnosticsException(0,
						"Unable to get DU diagnostics");
			}
			return duDiag;
		} else
		//[FEATURE_DU_TARGETING_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_DU_TARGETING);
		}
	}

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
	public EDIDDiagnostics getEDIDDiagnostics() throws DiagnosticsException {
	//[FEATURE_HDSUPPORT_START]//
		if(featureEnabled)
		{
			return new EDIDDiagnosticsImpl();
		}
		else
	//[FEATURE_HDSUPPORT_END]//
		{
		 	throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_HDSUPPORT);
		}
	}

	/**
	 * Get the status of the HDMI service is authorized or not.
	 * If Card is removed or Not Readable Status will be True.
	 *
	 * @return a Boolean value denoting the Status of the HDMI service is authorized or not.
	 * @throws DiagnosticsException
	 *             when boolean object was not succesfully
	 *             retrieved
	 */
	public boolean IsHDMIServiceAuthorised() throws DiagnosticsException {
	//[FEATURE_HDMI_ENABLER_START]//
		if(featureEnabled)
		{
			boolean is_hdmi_service_authorised = true;
			is_hdmi_service_authorised = natIsHDMIServiceAuthorised();
			return is_hdmi_service_authorised;
		}
		else
	//[FEATURE_HDMI_ENABLER_END]//
		{
		 	throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_HDMI_ENABLER);
		}
	}

	/**
	 * Gets the Boot Loader diagnostics information through the
	 * <code>BootLoaderDiagnostics</code>
	 *
	 * @see com.nds.epg.diagnostics.DiagnosticsManager#getBootLoaderDiagnostics()
	 */
	public BootLoaderDiagnostics getBootLoaderDiagnostics(){
		return new BootLoaderDiagnostics();
	}

    /**
         * Get the AMS(Audience Management System) version number.
         * The return value gives Major and Minor version.
         *
         * @return a String value denoting the AMS component version number in the
         *         format "Major.Minor.0"
         * @throws DiagnosticsException
         *         When not able to retrive the AMS version number.
         */
        public String getAMSVersion() throws DiagnosticsException {
//[FEATURE_AMS_START]//
            if(featureEnabled){
            	final String amsVersion = natGetAMSVersion();

                if (amsVersion == null){
                    throw new DiagnosticsException(0);
                }
                return amsVersion;
            } else
//[FEATURE_AMS_END]//
            {
                throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_AMS);
            }
        }

        	/**
	 * Get the diagnostics information about the AMS.
	 * 
	 * @return an object of type AMSDiagnosticsInfo which contains the required
	 *         AMS diagnostics informations.
	 * 
	 * @throws DiagnosticsException
	 *             When not able to retrive the AMS diagnostics informations.
	 */
	public AMSDiagnosticsInfo getAMSDiagnosticsInfo()
			throws DiagnosticsException {
//[FEATURE_AMS_START]//
		if (featureEnabled) {
			return new AMSDiagnosticsInfoImpl();
		} else
//[FEATURE_AMS_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_AMS);
		}
	}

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
	public NetworkDeviceInfo getNetworkDeviceInfo() throws DiagnosticsException {
		return new NetworkDeviceInfoImpl();
	}
	
	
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
	public DcssReprogramDiagnostics getDcssReprogramDiagnostics() throws DiagnosticsException {
		
		//[FEATURE_DCSS_REPROGRAMMING_START]//
		if(featureEnabled){
			return new DcssReprogramDiagnosticsimpl();
		}	else
		//[FEATURE_DCSS_REPROGRAMMING_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_DCSS_REPROGRAMMING);
		}
		
	}
//[FEATURE_DCSS_REPROGRAMMING_END]//
	/**
	 * Get the front end information.
	 * 
	 * @return an object of type FrontEndDiagnostics which contains the network
	 *         device information.
	 * 
	 * @throws DiagnosticsException
	 *             When not able to retrive the FrontEndDiagnostics object
	 *            
	 */
	
	public FrontEndDiagnostics getFrontEndDiagnostics() throws DiagnosticsException {
		
		//[FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST_START]//
		if(featureEnabled){
			return new FrontEndDiagnosticsImpl();
		}	else
		//[FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST);
		}
		
	}

	public ABRStreamingDiagnostics getABRStreamingDiagnostics(){
		return new ABRStreamingDiagnosticsImpl();
	}

	public GirgitDiagnostics getGirgitDiagnostics() throws DiagnosticsException {
//[FEATURE_GIRGIT_MANAGER_START]//
			if(featureEnabled)
			{
				return new GirgitDiagnosticsImpl();
			}
			else
//[FEATURE_GIRGIT_MANAGER_END]//
			{
				throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_GIRGIT_MANAGER);
			}

	}

//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_START]// || //[FEATURE_MR_DVR_SERVER_START]//
	public MediaServerDiagnostics getMediaServerDiagnostics() {
			return new MediaServerDiagnosticsImpl();
	}
//[FEATURE_EPGE_UPNP_DEVICE_SETTINGS_END]// || //[FEATURE_MR_DVR_SERVER_END]//

	public DRMDiagnostics getDRMDiagnostics() throws DiagnosticsException {
//[FEATURE_DRM_SUPPORT_START]//
		if (featureEnabled) {
			return new DRMDiagnosticsImpl();
		} else
//[FEATURE_DRM_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_DRM_SUPPORT);
		}
	}
//[FEATURE_DEBUG_DIAGNOSTICS_START]//
	public String getFeatureDiagnosticInfo(final int featureId) {
		if ((featureId <= FEATURE_ID_UNDEFINED)
				|| (featureId >= FEATURE_ID_MAX_VALUE)) {
			throw new IllegalArgumentException();
		}
		String diagInfo = null;
		diagInfo = natGetFeatureDiagnosticInfo(featureId);
		return diagInfo;
	}
//[FEATURE_DEBUG_DIAGNOSTICS_END]//

	public TunerDiagnostics getTunerDiagnostic(final byte frontEndType,
			final byte tunerID) throws IllegalArgumentException {

		if ((frontEndType < FrontEndType.SATELLITE || frontEndType > FrontEndType.TERRESTRIAL)
				|| (tunerID < TransportStreamManager.TUNER_1 || tunerID > TransportStreamManager.MAX_TUNERS)) {
			throw new IllegalArgumentException();
		}

		return new TunerDiagnosticsImpl(frontEndType, tunerID);
	}

	public String[] getCriticalErrors() throws DiagnosticsException {
	//[FEATURE_PERSIST_CRITICAL_ERROR_START]//
		if(featureEnabled){
			int num = natGetNumCriticalErrors();
			if (num == JNI.ERROR){
				throw new DiagnosticsException(0);
			}
			final String criticalErrors[] = new String[num];

			int ret = natGetCriticalErrors(criticalErrors);

			if (ret == JNI.ERROR){
				throw new DiagnosticsException(0);
			}
			return criticalErrors;
		} else
	//[FEATURE_PERSIST_CRITICAL_ERROR_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_PERSIST_CRITICAL_ERROR);
		}
	}
	
	
	public MediaGatewayDiagnostics getMediaGatewayDiagnostics()
			throws DiagnosticsException {
//[FEATURE_MEDIA_GATEWAY_START]//
		if (featureEnabled) {
			return new MediaGatewayDiagnosticsImpl();
		} else 
//[FEATURE_MEDIA_GATEWAY_END]//		
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_MEDIA_GATEWAY);
		}

	}

	public NetflixDiagnostics getNetflixDiagnostics()
			throws DiagnosticsException {
//[FEATURE_NETFLIX_APP_START]//
		if (featureEnabled) {
			return new NetflixDiagnosticsImpl();
		} else 
//[FEATURE_NETFLIX_APP_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_NETFLIX_APP);
		}

	}

//[FEATURE_SWM_SUPPORT_START]//
	public SWMDiagnostics getSWMDiagnostics()
			throws DiagnosticsException{
		return new SWMDiagnosticsImpl();
	}
//[FEATURE_SWM_SUPPORT_END]//

	public ServerDiagnostics getServerDiagnostics(int serverType) {
		ServerDiagnostics serverDiagnostics = null;
		if ((serverType < ServerDiagnostics.SERVER_TYPE_CMDC) || 
			(serverType > ServerDiagnostics.SERVER_TYPE_CMDC)) {
			throw new IllegalArgumentException();
		}
		
		if(serverType == ServerDiagnostics.SERVER_TYPE_CMDC) {
//[FEATURE_IP_CMDC_CLIENT_START]//
			if (FeatureNotSupportedException.featureEnabled) {
				serverDiagnostics = new CMDCServerDiagnosticsImpl();
			} else 
//[FEATURE_IP_CMDC_CLIENT_END]//
			{
				throw new FeatureNotSupportedException(
						FeatureNotSupportedException.FEATURE_IP_CMDC_CLIENT);
			}
		}
		return serverDiagnostics;
	}

//[FEATURE_MOCA_SUPPORT_START]//
	public MoCADiagnostics getMoCADiagnostics() {
		return new MoCADiagnosticsImpl();
	}
//[FEATURE_MOCA_SUPPORT_END]//

//[FEATURE_REMOTE_QUICKSET_START]//	
	public RCUConfigDiagnostics getRCUConfigDiagnostics() {
		return new RCUConfigDiagnosticsImpl();
	}
//[FEATURE_REMOTE_QUICKSET_END]//	

//[FEATURE_CHANNEL_SEGMENTATION_START]//
	public ChannelSegmentationDiagnosticsInfo getChannelSegmentationDiagnosticsInfo() 
			throws DiagnosticsException {
		return new ChannelSegmentationDiagnosticsInfoImpl();
	}
//[FEATURE_CHANNEL_SEGMENTATION_END]//

//[FEATURE_HDMI_CEC_SUPPORT_START]//
	public HDMICecDiagnosticsInfo getHDMICECDiagnosticsInfo()
			throws DiagnosticsException {
		return new HDMICecDiagnosticsInfoImpl();
	} 
//[FEATURE_HDMI_CEC_SUPPORT_END]//

//[FEATURE_FP_MONITORING_START]//
	public FPMonitoringDiagnosticsInfo getFPMonitoringDiagnosticsInfo()
			throws DiagnosticsException {
		return new FPMonitoringDiagnosticsInfoImpl();
	}
//[FEATURE_FP_MONITORING_END]//

	/* Native Functions */
	/**
	 * This native method that populates the <code>SoftwareDiagnostics</code>
	 * object with the <code>componentID</code> whose details are in
	 * <code>Data</code>
	 *
	 * @param Data
	 *            <code>SoftwareDiagnostics</code> Object
	 * @param componentID
	 *            Software component Identifier. For Possible values
	 * @see com.nds.epg.diagnostics.DiagnosticsComponent
	 * @return status code of the exection of the native method
	 */
	private static native int natGetSoftwareDiagnostics(
			SoftwareDiagnostics Data, byte componentID);

	/**
	 * This native method that returns the original release number of the STB
	 *
	 * @return original release number of the STB
	 */
	private static native long natGetOriginalReleaseNumber();
	//[FEATURE_DU_TARGETING_START]//
	private static native int natGetDUDiagnostics(DUDiagnostics duDiag);
	//[FEATURE_DU_TARGETING_END]//
	/**
	 * This native method that returns the status of the HDMI service
	 *
	 * @return status of the HDMI service
	 */
	//[FEATURE_HDMI_ENABLER_START]//
	private static native boolean natIsHDMIServiceAuthorised();
	//[FEATURE_HDMI_ENABLER_END]//

    //[FEATURE_AMS_START]//
        private static native String natGetAMSVersion();
    //[FEATURE_AMS_END]//
    //[FEATURE_DEBUG_DIAGNOSTICS_START]//
        private static native String natGetFeatureDiagnosticInfo(int featureId);
    //[FEATURE_DEBUG_DIAGNOSTICS_END]//

	
	//[FEATURE_PERSIST_CRITICAL_ERROR_START]//
		private static native int natGetCriticalErrors(String[] errors);

		private static native int natGetNumCriticalErrors();
	//[FEATURE_PERSIST_CRITICAL_ERROR_END]//
}
