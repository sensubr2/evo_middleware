/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  vod over Cable
 *  Task/Module Name    :  com.nds.core.vod.SessionParameters class
 *  File Name           :  SessionParameters.java
 *  Author              :  SHIV KEDIA
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.core.vod;

import com.nds.core.FeatureNotSupportedException;

/**
 * This <code>SessionParameters</code>class is used to hold the generic session
 * related parameter. Application can create either {@link CableSessionParam}or
 * {@link IPSessionParam}based on type of VOD session.
 *
 */
public abstract class SessionParameters {

	/**
	 * Denotes that the Conditional Access Mode for selected asset is ENCRYPTED
	 */
	public static final int CA_MODE_ENCRYPTED = 0;

	/**
	 * Denotes that the Conditional Access Mode for selected asset is CLEAR
	 */
	public static final int CA_MODE_CLEAR = 1;

	/**
	 * Represents the content is of type Movie
	 */
	public static final int CONTENT_TYPE_MOVIE = 0;

	/**
	 * Represents the content is of type Trailer
	 */
	public static final int CONTENT_TYPE_TRAILER = 2;

	/**
	 * Macro denotes the session creation is for default asset (such as: VOD)
	 */
	public static final int MODE_TYPE_NONE = 0;

	/**
	 * Macro denotes the session creation is required for TSTV asset
	 */
	public static final int MODE_TYPE_TSTV = 0x04;

	/**
	 * Macro denotes the session creation is required for RestartTV asset
	 */
	public static final int MODE_TYPE_RESTART_TV = 0x08;

	private static final int ERROR = -1;

	/**
	 * Macro denotes cable VOD vendor type where TANDBERG is VOD server provider
	 * and CISCO is SRM server provider.
	 */
	/* Used for GET Cable VOD */
	public static final int VENDOR_TYPE_CABLE_TANDBERG_CISCO = 0;

	/**
	 * Macro denotes cable VOD vendor type where CISCO is VOD server provider
	 * and TRAXIS is SRM server provider.
	 */
	/* Used for Aster */
	public static final int VENDOR_TYPE_CISCO_TRAXIS = 1;

	/**
	 * Macro denotes IP VOD vendor type where VOD and SRM server are provided
	 * from BITBAND.
	 */
	/* Used for DBS */
	public static final int VENDOR_TYPE_BITBAND = 2;

	/**
	 * Macro denotes IP VOD vendor type where VOD and SRM server are provided
	 * from XTEND.
	 */
	/* Used for xTend */
	public static final int VENDOR_TYPE_XTEND = 3;

	/**
	 * Macro denotes IP VOD vendor type where TANDBERG is VOD server provider
	 * and CISCO is SRM server provider.
	 */
	/* used for GET IP VOD */
	public static final int VENDOR_TYPE_IP_TANDBERG_CISCO = 4;

	/**
	 * Macro denotes cable VOD vendor type where HARMONIC is VOD server provider
	 * and EVENTIS is SRM server provider.
	 */
	/* Used for KBW VOD */
	public static final int VENDOR_TYPE_CABLE_HARMONIC_EVENTIS = 5;

	/**
	 * Macro denotes cable VOD vendor type where HUAWEI VOD is server provider
	 * and HUAWEI ACS is SRM server functionality provider.
	 */
	public static final int VENDOR_TYPE_HUAWEI = 6;
	/**
	 * Macro denotes VOD vendor type where SEACHANGE is VOD server provider and
	 * SRM server functionality provider.
	 */
	public static final int VENDOR_TYPE_SEACHANGE = 7;
	/**
	 * Macro denotes IP VOD vendor type where HUAWEI VOD is server provider
	 * and HUAWEI ACS is SRM server functionality provider.
	 */
	public static final int VENDOR_TYPE_IP_HUAWEI = 8;
	/**
	 * Vendor type invalid.
	 */
	public static final int VENDOR_TYPE_INVALID = 0xFFFFFFFF;

	/**
	 * Used to get the DVB URL.
	 */
	public final static int EVENT_REFERENCE = 1;

	/* Used to set the default network Id */
	public final static int DEFUALT_NETWORK_ID = 0xFFFFFFFF;

	/* Used to set the default transport stream ID */
	public final static int DEFUALT_TRANSPORTSTREAM_ID = 0xFFFFFFFF;

	/* Used to set the default service ID */
	public final static int DEFUALT_SERVICE_ID = 0xFFFFFFFF;

	/* Used to set the default event ID */
	public final static int DEFUALT_EVENT_ID = 0xFFFFFFFF;

	VendorInfo vendorInfo = null;

	String offeringID;

	String serviceName;

	byte[] FECM;

	/**
	 * VOD SERVICE GROUP ID Acquisation Source. The service group can be
	 * supplied to the STB by different mechanisms depending upon the head-end
	 * setup. </p> The various means available presently are </br> 1) DHCP
	 * private field </br> 2) VOD Barker TS. </br> </p> By means (1) the group
	 * id is sent via one of the DHCP private fields. So, the STB gets the group
	 * id when the STB acquires IP address via DHCP. Some broadcasters have
	 * their IP network and broadcast infrastructure separately maintained,
	 * mostly with greater possibility of IP networks maintained by third
	 * parties, which makes synchronisation difficult. So, option 2) comes into
	 * picture. </p> By means (2) the STB needs to tune to a specific TS called
	 * the VOD barker TS, filter the PAT & read the transport stream id, where
	 * the group id is signalled. The tuning parameters for the VOD barker TS
	 * are specified by a special descriptor in the Network Information Table
	 * (NIT). This mechanism has its disadvantages in that it requires a tuner
	 * for acquiring group id and is slower than the DHCP option. But, it
	 * addresses the problems with the DHCP option. The STB needs to acquire the
	 * group id by tuning to VOD barker TS once at boot up & then on failure
	 * cases, which means that whenever a VOD session fails because of invalid
	 * group id, which means that there is a change in group-id.
	 *
	 */
	long groupID;

	/**
	 * conditionalAccessMode (of values CA_MODE_ENCRYPTED = 0/ CA_MODE_CLEAR =
	 * 1), contentType (of values CONTENT_TYPE_MOVIE = 0 / CONTENT_TYPE_TRAILER
	 * = 2) and modeType (of values MODE_TYPE_NONE = 0 / MODE_TYPE_TSTV = 0x04 /
	 * MODE_TYPE_RESTART_TV = 0x08), all these fields would be set in to one
	 * variable as asset_flags while setting Player Parameters.
	 */
	int conditionalAccessMode;

	int contentType;

	int vendorType = VENDOR_TYPE_INVALID;
	/***************************************************************************
	 * ************************************************************************
	 * The playerID & sessionID are added due to :- 1. EPG needs the locator
	 * object for conflict handling. 2. To get the locator we need the tunning
	 * params from CORE. 3. To get the tunning params, we need playerID &
	 * sessionID. 4. Hence these properties were stored here.
	 **************************************************************************/
	int playerID;

	int sessionID;

	int modeType;

	/*
	 * This native call will decide whether VOD feature is enabled or not. The
	 * constructor will thro FeatureNotSupportedException if feature is not
	 * enabled.
	 */
	private static native boolean natIsFeatureEnabled();

	protected SessionParameters() {

		// check whether this feature is supported or not
		if (natIsFeatureEnabled() == false) {
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_VOD);
		}
		this.vendorInfo = null;
		this.FECM = null;
		this.contentType = SessionParameters.CONTENT_TYPE_MOVIE;
		this.conditionalAccessMode = SessionParameters.CA_MODE_ENCRYPTED;
		this.offeringID = null;
		this.serviceName = null;
		this.vendorType = VENDOR_TYPE_INVALID;
		this.modeType = SessionParameters.MODE_TYPE_NONE;
	}

	/**
	 * Sets the 'group ID' property for current asset. groupID represents which
	 * service group the STB belongs too.
	 *
	 * @param groupID
	 *            Value to set for property 'groupID'.
	 * @throws IllegalArgumentException
	 *             If passed groupID is in negative range.
	 */
	public void setGroupID(long groupID) throws IllegalArgumentException {

		if (groupID < 0) {
			throw new IllegalArgumentException();
		}
		this.groupID = groupID;
	}

	/**
	 * Sets the 'FECM' for current asset.
	 *
	 * @param FECM
	 *            shall be a valid 'FECM' as byte[].
	 */
	public void setFECM(byte[] FECM) {
		if (FECM == null) {
			throw new IllegalArgumentException();
		}
		this.FECM = FECM;
	}

	/**
	 * Sets the Conditional Access Mode property for current asset.
	 *
	 * @param conditionalAccessMode
	 *            Value to set for property 'CAmode'.
	 */
	public void setCAMode(int conditionalAccessMode) {
		switch (conditionalAccessMode) {
		case SessionParameters.CA_MODE_CLEAR:
		case SessionParameters.CA_MODE_ENCRYPTED:
			this.conditionalAccessMode = conditionalAccessMode;
			break;

		default:
			throw new IllegalArgumentException();
		}

	}

	/**
	 * Sets the content type property for current asset.
	 *
	 * @param contentType
	 *            Value as CONTENT_TYPE_TRAILER or CONTENT_TYPE_MOVIE
	 */
	public void setContentType(int contentType) {
		switch (contentType) {
		case SessionParameters.CONTENT_TYPE_TRAILER:
		case SessionParameters.CONTENT_TYPE_MOVIE:
			this.contentType = contentType;
			break;

		default:
			throw new IllegalArgumentException();
		}
	}

	/**
	 * @deprecated All vendor specific parameters should be set in defined
	 *             vendor info class. vendor info object should be set with
	 *             session parameters using
	 *             {@link SessionParameters#setVendorInfo(VendorInfo)}. Please
	 *             refer {@link TanbergCiscoIPVendorInfo#setOfferingID(String)}
	 *             to set the offering ID for IPVOD session creation and refer
	 *             {@link TanbergCiscoCableVendorInfo#setOfferingID(String)} for
	 *             cable VOD session creation
	 *
	 *             Sets the 'offeringId' for current asset.
	 *
	 * @param offeringID
	 *            valid 'offeringId' as string.
	 */
	public void setOfferingID(String offeringID) {
		if (offeringID == null) {
			throw new IllegalArgumentException();
		}

		this.offeringID = offeringID;
	}

	/**
	 * @deprecated All vendor specific parameters can be set in defined vendor
	 *             info class. vendor info object can be set with session
	 *             parameters using
	 *             {@link SessionParameters#setVendorInfo(VendorInfo)}. Please
	 *             refer {@link TanbergCiscoIPVendorInfo#setServiceName(String)}
	 *             to set the service name for IP VOD session creation and
	 *             {@link TanbergCiscoCableVendorInfo#setServiceName(String)}for
	 *             cable vod session creation.
	 *
	 *             Sets the 'serviceName' for current asset.
	 *
	 * @param serviceName
	 *            , a valid string object.
	 */
	public void setServiceName(String serviceName) {
		if (serviceName == null) {
			throw new IllegalArgumentException();
		}

		this.serviceName = serviceName;
	}

	/**
	 * Sets the vendor type property for current asset.
	 *
	 * @param vendorType
	 *            :- Vendor type should be one among
	 *            {@link #VENDOR_TYPE_CABLE_TANDBERG_CISCO}or
	 *            {@link #VENDOR_TYPE_CISCO_TRAXIS}or
	 *            {@link #VENDOR_TYPE_BITBAND}or {@link #VENDOR_TYPE_XTEND}or
	 *            {@link #VENDOR_TYPE_IP_TANDBERG_CISCO}or
	 *            {@link #VENDOR_TYPE_CABLE_HARMONIC_EVENTIS}or
	 *            {@link #VENDOR_TYPE_HUAWEI} or {@link #VENDOR_TYPE_SEACHANGE}
	 *            {@link #VENDOR_TYPE_IP_HUAWEI}
	 */
	public void setVendorType(int vendorType) {
		switch (vendorType) {
		case SessionParameters.VENDOR_TYPE_CABLE_TANDBERG_CISCO:
		case SessionParameters.VENDOR_TYPE_CISCO_TRAXIS:
		case SessionParameters.VENDOR_TYPE_BITBAND:
		case SessionParameters.VENDOR_TYPE_XTEND:
		case SessionParameters.VENDOR_TYPE_IP_TANDBERG_CISCO:
		case SessionParameters.VENDOR_TYPE_CABLE_HARMONIC_EVENTIS:
		case SessionParameters.VENDOR_TYPE_HUAWEI:
		case SessionParameters.VENDOR_TYPE_SEACHANGE:
		case SessionParameters.VENDOR_TYPE_IP_HUAWEI:	
			this.vendorType = vendorType;
			break;
		default:
			throw new IllegalArgumentException();
		}
	}

	/**
	 * Method is used to set the vendor specific parameters as a part of Cable
	 * or IP session paramerets.
	 *
	 * @param info
	 *            Vendor specific infomation object. It should be one among
	 *            {@link HarmonicEventisVendorInfo}or
	 *            {@link TanbergCiscoCableVendorInfo}or
	 *            {@link TanbergCiscoIPVendorInfo}or
	 *            {@link TraxisCiscoVendorInfo}or {@link HuaweiVendorInfo}.
	 * @throws IllegalArgumentException
	 *             :- If input vendor information is not supported or if it is
	 *             NULL object.
	 */
	public void setVendorInfo(VendorInfo info) throws IllegalArgumentException {
		if (info == null) {
			throw new IllegalArgumentException();
		}
		/* get the vendor type from passed vendor info object */
		this.vendorType = info.getType();
		this.vendorInfo = info;
	}

	/**
	 * @deprecated please use new method {@link #setModeType(int modeType)}
	 *             Method is used to set the TSTV[Time Shift TV viewing]asset
	 *             flag to enable the TSTV session creation.Application can
	 *             create the session for TSTV service, TSTV service can be
	 *             identified using TSTV service type.
	 * @param flag
	 *            true if the session creation is required for TSTV asset else
	 *            false.
	 */
	public void setTSTVAsset(boolean flag) {
		if (flag) {
			this.modeType = SessionParameters.MODE_TYPE_TSTV;
		} else {
			this.modeType = SessionParameters.MODE_TYPE_NONE;
		}
	}

	/**
	 * Method is used to set mode type to enable TSTV or RestartTV session
	 * creation. Application can create the session for TSTV service or
	 * RestartTV service, TSTV service can be identified using TSTV service
	 * type, RestartTV service can be identified using RestartTV service type.
	 * 
	 * @param modeType
	 *            mode type should be one among {@link #MODE_TYPE_NONE}or
	 *            {@link #MODE_TYPE_TSTV}or {@link #MODE_TYPE_RESTART_TV}
	 * 
	 * @throws IllegalArgumentException
	 *             If input mode type is not supported
	 * 
	 */
	public void setModeType(int modeType) {
		switch (modeType) {
		case SessionParameters.MODE_TYPE_NONE:
		case SessionParameters.MODE_TYPE_TSTV:
		case SessionParameters.MODE_TYPE_RESTART_TV:
			this.modeType = modeType;
			break;
		default:
			throw new IllegalArgumentException();
		}
	}


	/**
	 * Returns the asset URL as a string.
	 *
	 * @param paramType
	 *            EVENT_REFERENCE, to get the asset URL. See also
	 *            com.nds.core.ServiceSelection for URL format
	 * @return Object - a string object that has the details of asset URL.
	 *
	 */
	public Object getSessionParam(int paramType) throws VODException {
		String StrSessionParam = null;

		if (paramType != EVENT_REFERENCE) {
			throw new VODException(VODException.VOD_ERROR_UNKNOWN,
					"Error in setting parameter type");
		}
		StrSessionParam = natGetSessionParameters(this.playerID, this.sessionID);
		if (StrSessionParam == null) {
			throw new VODException(VODException.VOD_ERROR_UNKNOWN,
					"Error in getting session Parameters");
		}
		return StrSessionParam;
	}

	/* Native call to get the session parameters */
	private native String natGetSessionParameters(int playerID, int sessionID);
}
