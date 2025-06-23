//[FEATURE_IP_SUPPORT_START]//
/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.ip										*
 *  File Name           :  IPProvisionInfoImpl.java                     		*
 *  Author              :  Dipankar Dey                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with IP provisioning 				*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.ip;

import com.nds.epg.appbase.JNI;

/**
 * @see com.nds.core.ip.IPProvisionInfo for more information
 * 
 */
class IPProvisionInfoImpl implements IPProvisionInfo {
	private static final int LIST_TYPE_MULTICAST_SI = 3;

	private static final int LIST_TYPE_MULTICAST_CA = 4;

	private static final int LIST_TYPE_MULTICAST_SW_DOWNLOAD = 5;

	private String resPath;

	private byte[] operatorId;

	private int regionId;

	public IPProvisionInfoImpl() throws IPException {
		final int ret = natGetIPProvisionInfo();
		if (JNI.ERROR == ret) {
			throw new IPException(
					IPException.UNABLE_TO_RETRIVE_IPPROVISIONING_INFORMATION);
		}
	}

	public byte[] getOperatorId() throws IPException {
		if (null == this.operatorId) {
			throw new IPException(IPException.OPERATOR_ID_UNAVAILABLE);
		}
		return this.operatorId;
	}

	public int getRegionId() throws IPException {
		return this.regionId;
	}

	public String getResourcePath() throws IPException {
		return this.resPath;
	}

	public ServerInfoList getServerInfoList(ServerInfoFilter filter)
			throws IPException {
		if (filter == null) {
			throw new IllegalArgumentException("NULL_FILTER_OBJECT");
		}
		return new ServerInfoListImpl(filter);
	}

	public ExtendedServerInfoList getIPAddressList(ServerInfoFilter filter)
			throws IPException {
		int listType;
		switch (filter.getServerInfoType()) {
		case ServerInfoType.SI_IP_GROUP_TAG_INFO:
			listType = LIST_TYPE_MULTICAST_SI;
			break;
		case ServerInfoType.CA_IP_GROUP_TAG_INFO:
			listType = LIST_TYPE_MULTICAST_CA;
			break;
		case ServerInfoType.SW_DOWNLOAD_MULTICAST_ADDRESS:
			listType = LIST_TYPE_MULTICAST_SW_DOWNLOAD;
			break;
		default:
			throw new IPException(0,
					"Unsupported server info type for this method");
		}
		return new ExtendedServerInfoListImpl(listType);
	}

	private native int natGetIPProvisionInfo();
}
//[FEATURE_IP_SUPPORT_END]//
