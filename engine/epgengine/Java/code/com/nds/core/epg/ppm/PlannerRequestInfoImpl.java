/****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.ppm
 *  File Name           :  PlannerRequestInfoImpl.java
 *  Author              :  ShrinivasK
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.ppm;

import java.util.Enumeration;
import java.util.Hashtable;

import com.nds.core.epg.videoguard.PurchaseImpl;
import com.nds.epg.appbase.Locator;
import com.nds.epg.ppm.PlannerParam.BookingCancellationType;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.ppm.PlannerParam.BookingUpdateType;
import com.nds.epg.ppm.PlannerParam.DiskPartitionType;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestParamType;
import com.nds.epg.ppm.PlannerDownloadSessionConfig;
import com.nds.epg.ppm.PlannerSessionControlData;
import com.nds.epg.ppm.PlannerTBRInfo;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.videoguard.Purchase;
import com.nds.epg.videoguard.PurchaseAuxiliaryData;
import com.nds.epg.videoguard.PurchaseOption;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.xtvsi.IPEvent;

public class PlannerRequestInfoImpl implements PlannerRequestInfo {
	private Hashtable[] reqDataTable;
	private RequestData[] reqData;
	private int reqType;

	protected PlannerRequestInfoImpl() {
		// default constructor
	}

	protected PlannerRequestInfoImpl(final int reqType) {
		this.reqType = reqType;
		this.reqDataTable = null;
		this.reqData = null;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.ppm.PlannerRequestInfo#setRequestParams(java.util.Hashtable
	 * [])
	 */
	public void setRequestParams(final Hashtable[] reqDataTableArray) {

		if (reqDataTableArray == null) {
			throw new IllegalArgumentException();
		}

		final int hashTableLength = reqDataTableArray.length;

		if (hashTableLength == 0) {
			throw new IllegalArgumentException();
		}

		reqData = new RequestData[hashTableLength];

		for (int i = 0; i < hashTableLength; i++) {

			if ((null == reqDataTableArray[i])
					|| (reqDataTableArray[i].size() == 0)) {
				throw new IllegalArgumentException();
			}

			final boolean isParamPPVTypeSet = reqDataTableArray[i]
					.containsKey(new Integer(PlannerRequestParamType.PPV_TYPE));

			if (reqDataTableArray[i].containsKey(new Integer(
					PlannerRequestParamType.PURCHASE_OPTIONS)) == isParamPPVTypeSet) {
				/* PPV_TYPE, PURCHASE_OPTIONS are either set OR not set */
				if (isParamPPVTypeSet) {
					final Object ppvType = reqDataTableArray[i]
							.get(new Integer(PlannerRequestParamType.PPV_TYPE));
					final Object purchaseOption = reqDataTableArray[i]
							.get(new Integer(
									PlannerRequestParamType.PURCHASE_OPTIONS));

					if ((ppvType instanceof Integer)
							&& (purchaseOption instanceof PurchaseOption)) {
						final PurchaseImpl purchase = new PurchaseImpl();
						purchase.setPPVInfoFromPurchaseOption(
								((Integer) ppvType).intValue(),
								(PurchaseOption) purchaseOption);

						reqDataTableArray[i].put(new Integer(
								PlannerRequestParamType.PURCHASE_INFO),
								purchase);

						reqDataTableArray[i].remove(new Integer(
								PlannerRequestParamType.PURCHASE_OPTIONS));
						reqDataTableArray[i].remove(new Integer(
								PlannerRequestParamType.PPV_TYPE));

					} else {
						throw new IllegalArgumentException();
					}
				}
			} else {
				/* PPV_TYPE, PURCHASE_OPTIONS should be both set together */
				throw new IllegalArgumentException();
			}

			final int size = reqDataTableArray[i].size();

			this.reqData[i] = new RequestData(size);

			int count = 0;
			final Enumeration keySet = reqDataTableArray[i].keys();

			while (keySet.hasMoreElements()) {
				final Object obj = keySet.nextElement();
				if (obj instanceof Integer) {
					final Integer key = (Integer) obj;

					final Object value = reqDataTableArray[i].get(key);

					if ((value != null)
							&& (validateHashValue(key.intValue(), value) == true)) {
						this.reqData[i].reqParamType[count] = key.intValue();
						this.reqData[i].requestParamData[count] = value;
						count++;
					} else {
						throw new IllegalArgumentException();
					}
				} else {
					throw new IllegalArgumentException();
				}
			}
		}
		this.reqDataTable = reqDataTableArray;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.ppm.PlannerRequestInfo#setRequestParams(java.util.Hashtable)
	 */
	public void setRequestParams(final Hashtable reqDataTable) {
		if (reqDataTable == null) {
			throw new IllegalArgumentException();
		}

		Hashtable[] reqDataTableArray = new Hashtable[1];
		reqDataTableArray[0] = reqDataTable;

		this.setRequestParams(reqDataTableArray);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerRequestInfo#getRequestType()
	 */
	public int getRequestType() {
		return this.reqType;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerRequestInfo#getRequestData()
	 */
	public Hashtable[] getRequestParams() {
		return this.reqDataTable;
	}

	/*
	 * Validate hash values
	 */
	private boolean validateHashValue(final int key, final Object value) {
		boolean retVal = false;

		switch (key) {
		/* locator */
		case PlannerRequestParamType.LOCATOR:
			if (value instanceof Locator) {
				retVal = true;
			}
			break;
		/* String */
		case PlannerRequestParamType.TARGET_NAME:
			if (value instanceof String) {
				retVal = true;
			}
			break;
		/* TBRInfo */
		case PlannerRequestParamType.TIME_BASED_RECORDING_INFO:
			if (value instanceof PlannerTBRInfo) {
				retVal = true;
			}
			break;
		case PlannerRequestParamType.DVB_EVENT_INFORMATION:
			if (value instanceof DVBEvent) {
				retVal = true;
			}
			break;
			/* boolean */
		case PlannerRequestParamType.LOCK_OPTION:
		case PlannerRequestParamType.KEEP_OPTION:
		case PlannerRequestParamType.COPY_FLAG:
		case PlannerRequestParamType.AUTO_DELETE_OPTION:
		case PlannerRequestParamType.SAVE_FROM_RB_OPTION:
		case PlannerRequestParamType.IGNORE_CONFLICT:
		case PlannerRequestParamType.IS_VIEWED:
		case PlannerRequestParamType.PROGRESSIVE_PLAYBACK_OPTION:
		case PlannerRequestParamType.AUTO_TUNE_OPTION:
		case PlannerRequestParamType.REMINDER_ACCEPTED:
			if (value instanceof Boolean) {
				retVal = true;
			}
			break;
		/* long */
		case PlannerRequestParamType.GROUP_ID:
		case PlannerRequestParamType.FINAL_EXPIRY_DATE:
			if (value instanceof Long) {
				retVal = true;
			}
			break;
		/* purchase */
		case PlannerRequestParamType.PURCHASE_INFO:
			if (value instanceof Purchase) {
				retVal = true;
			}
			break;
		case PlannerRequestParamType.PURCHASE_AUX_DATA:
			if (value instanceof PurchaseAuxiliaryData) {
				retVal = true;
			}
			break;
		case PlannerRequestParamType.IP_EVENT_INFORMATION:
			if (value instanceof IPEvent) {
				retVal = true;
			}
			break;
		/* integer */
		case PlannerRequestParamType.TARGET_TYPE:
		case PlannerRequestParamType.BOOKING_TYPE:
		case PlannerRequestParamType.BOOKING_PRIORITY:
		case PlannerRequestParamType.BOOKING_UPDATE_TYPE:
		case PlannerRequestParamType.CANCELLATION_TYPE:
		case PlannerRequestParamType.LAST_VIEWED_POSITION:
		case PlannerRequestParamType.BOOKING_STRATEGY:
		case PlannerRequestParamType.BOOKING_RECURRENCE:
		case PlannerRequestParamType.DISK_PARTITION_TYPE:
		case PlannerRequestParamType.FETCH_DATA_TYPE:
			if (value instanceof Integer) {
				retVal = validateRangeForIntProp(key,
						((Integer) value).intValue());
			}
			break;
		case PlannerRequestParamType.SESSION_CONFIGURATION:
			if (value instanceof PlannerDownloadSessionConfig) {
				retVal = true;
			}
			break;
		case PlannerRequestParamType.SESSION_CONTROL_DATA:
			if (value instanceof PlannerSessionControlData) {
				retVal = true;
			}
			break;
		default:
			break;
		}

		return retVal;
	}

	private boolean validateRangeForIntProp(final int key, final int value) {
		boolean retVal = true;
		switch (key) {
		case PlannerRequestParamType.TARGET_TYPE:
			if (value < PlannerParam.TargetType.ANY
					|| value > PlannerParam.TargetType.HOME_NETWORK_PVR) {
				retVal = false;
			}
			break;
		case PlannerRequestParamType.BOOKING_TYPE:
			if (value < BookingType.RECORD || value > BookingType.TRANSCODE) {
				retVal = false;
			}
			break;
		case PlannerRequestParamType.BOOKING_UPDATE_TYPE:
			if (value < BookingUpdateType.UPDATE_RECORD_TO_SERIES
					|| value > BookingUpdateType.UPDATE_XPUSH_TO_PDL) {
				retVal = false;
			}
			break;
		case PlannerRequestParamType.CANCELLATION_TYPE:
			if ((value < BookingCancellationType.STOP_ITEM)
					|| (value > BookingCancellationType.DELETE_PLANNER)) {
				retVal = false;
			}
			break;
		case PlannerRequestParamType.BOOKING_STRATEGY:
			if ((value < PlannerParam.BookingStrategy.SCHEDULE)
					|| (value > PlannerParam.BookingStrategy.ON_DEMAND)) {
				retVal = false;
			}
			break;
		case PlannerRequestParamType.BOOKING_RECURRENCE:
			if ((value < PlannerParam.BookingRecurrence.SINGLE)
					|| (value > PlannerParam.BookingRecurrence.MULTIPLE)) {
				retVal = false;
			}
			break;
		case PlannerRequestParamType.COLLECTION_MAX_RECORDED_EVENTS:
			if (value < 1) {
				retVal = false;
			}
			break;
		case PlannerRequestParamType.LAST_VIEWED_POSITION:
			if (value < 0) {
				retVal = false;
			}
			break;
		case PlannerRequestParamType.DISK_PARTITION_TYPE:
			if (value < DiskPartitionType.USER || value > DiskPartitionType.MASTER) {
				retVal = false;
			}
			break;
		case PlannerRequestParamType.FETCH_DATA_TYPE:
			if (value < PlannerParam.FetchDataType.DISK_SPACE_DURATION) {
				retVal = false;
			}
			break;
		default:
			retVal = false;
			break;
		}

		return retVal;
	}

	private class RequestData {
		Object[] requestParamData;
		int[] reqParamType;

		protected RequestData(final int size) {
			this.requestParamData = new Object[size];
			this.reqParamType = new int[size];
		}
	}
}