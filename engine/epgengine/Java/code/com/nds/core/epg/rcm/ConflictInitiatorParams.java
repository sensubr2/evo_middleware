/* **************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  RCM
 *  Task/Module Name    :  com.nds.epg.rcm
 *  File Name           :  ConflictInitiatorParams.java
 *  Author              :  CHINNU SAMY
 *  Originated          :  Conflict Initiator class to map Initiator Hashtable 
 *  					   with Native implementation.
 ******************************************************************************/
package com.nds.core.epg.rcm;

import java.util.Enumeration;
import java.util.Hashtable;

import com.nds.core.epg.appbase.LocatorImpl;
import com.nds.core.epg.si.event.DVBEventLocatorImpl;
import com.nds.core.epg.si.event.IPEventLocatorImpl;
import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.core.epg.xtvsi.XTVEventLocatorImpl;
import com.nds.epg.appbase.Locator;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.rcm.ConflictParam;
import com.nds.epg.rcm.ConflictParamType;
import com.nds.epg.system.DiskPartitionType;

public class ConflictInitiatorParams {
	private Object[] paramValue;
	private int[] paramType;

	/*
	 * Usecase - run time conflicts only
	 *
	 * System generated conflict events, internally ConflictEvent makes to
	 * create native initiator parameters
	 */
	ConflictInitiatorParams(final int[] paramTypes, final int locType) {
		this.paramType = paramTypes;
		this.paramValue = new Object[paramTypes.length];
		createParamValueForParamType(locType);
	}

	/*
	 * Usecase - Booking conflicts, run time conflicts
	 *
	 * Application makes to create conflict initiator object by passing
	 * Hashtable
	 */
	protected ConflictInitiatorParams(final Hashtable initiatorHash) {
		setNativeInitiatorParams(initiatorHash);
	}

	/* Method to create the respective object for given parameter type */
	private void createParamValueForParamType(final int locType) {

		for (int idx = 0; idx < this.paramType.length; idx++) {
			switch (paramType[idx]) {

			case ConflictParamType.LOCATOR:
				createLocatorObject(locType, idx);
				break;

			case ConflictParamType.TARGET_TYPE:
				this.paramValue[idx] = new Integer(0);
				break;

			case ConflictParamType.CONFLICT_ITEM_TYPE:
				this.paramValue[idx] = new Integer(0);
				break;

			case ConflictParamType.DISK_PARTITION_TYPE:
				this.paramValue[idx] = new Integer(0);
				break;

            case ConflictParamType.TBR_START_TIME:
				this.paramValue[idx] = new Integer(0);
                break;

            case ConflictParamType.TBR_DURATION:
				this.paramValue[idx] = new Integer(0);
                break;

			case ConflictParamType.TARGET_NAME:
				this.paramValue[idx] = null;/*
											 * String object , created from
											 * native
											 */
				break;

			default:
				break;
			}
		}
	}

	protected int[] getParamTypeArray() {
		return this.paramType;
	}

	private void createLocatorObject(final int locType, final int paramArrIndex) {
		if (Locator.LOCATOR_TYPE_XTV_EVENT == locType) {
			this.paramValue[paramArrIndex] = new XTVEventLocatorImpl();
		} else if (Locator.LOCATOR_TYPE_DVB_SERVICE == locType) {
			this.paramValue[paramArrIndex] = new DVBServiceLocatorImpl();
		} else if (Locator.LOCATOR_TYPE_DVB_EVENT == locType) {
			this.paramValue[paramArrIndex] = new DVBEventLocatorImpl();
		} else if (Locator.LOCATOR_TYPE_IP_EVENT == locType) {
			this.paramValue[paramArrIndex] = new IPEventLocatorImpl();
		}		
	}
	/*
	 * Method to de-serialize the application given hash to an inner class. Sets
	 * the application's initiator params(in form of hashtable) to
	 * 'ConflictInitiatorParams'
	 */
	private void setNativeInitiatorParams(final Hashtable initiatorHash) {
		final int size = initiatorHash.size();

		this.paramType = new int[size];
		this.paramValue = new Object[size];
		int count = 0;

		final Enumeration keySet = initiatorHash.keys();

		while (keySet.hasMoreElements()) {
			final Object obj = keySet.nextElement();
			if (obj instanceof Integer) {
				final Integer key = (Integer) obj;
				final Object value = initiatorHash.get(key);

				if (null == value) {
					throw new IllegalArgumentException();
				}
				
				if (true == validateHashValue(key.intValue(), value)) {

					this.paramType[count] = key.intValue();
					this.paramValue[count] = value;
					count++;
				} else {
					throw new IllegalArgumentException();
				}
			} else {
				throw new IllegalArgumentException();
			}
		}
	}

	/* Method to validate the hash value for given key */
	private boolean validateHashValue(final int key, final Object value) {
		boolean retVal = false;

		switch (key) {
		case ConflictParamType.LOCATOR:
			retVal = validateLocatorInstance(value);
			break;

		case ConflictParamType.TARGET_TYPE:
			retVal = validateTargetType(value);
			break;

		case ConflictParamType.CONFLICT_ITEM_TYPE:
			retVal = validateConflictItemType(value);
			break;

		case ConflictParamType.DISK_PARTITION_TYPE:
			retVal = validateDiskPartitionType(value);
			break;

		case ConflictParamType.TBR_START_TIME:
		case ConflictParamType.TBR_DURATION:
			retVal = validateIntegerInstance(value);
			break;

		case ConflictParamType.TARGET_NAME:
			retVal = validateStringInstance(value);
			break;
		default:
			break;
		}
		return retVal;
	}

	/* Method to validate the locator instance */
	private boolean validateLocatorInstance(final Object value) {
		boolean retVal = false;
		
		if ((value instanceof DVBEventLocatorImpl)
				|| (value instanceof XTVEventLocatorImpl)
				|| (value instanceof DVBServiceLocatorImpl)
				|| (value instanceof IPEventLocatorImpl)
				|| (value instanceof LocatorImpl)) {
			retVal = true;
		}
		
		return retVal;
	}
	
	/* Method to validate integer instance */
	private boolean validateIntegerInstance(final Object value) {
		boolean retVal = false;
		
		if (value instanceof Integer) {
			retVal = true;
		}		
		return retVal;		
	}
	/* Method to validate the target type values */
	private boolean validateTargetType(final Object value) {
		boolean retVal = false;
		
		if (value instanceof Integer) {
			final int targetType = ((Integer) value).intValue();
			if ((PlannerParam.TargetType.ANY <= targetType)
					&& (PlannerParam.TargetType.HOME_NETWORK_PVR >= targetType)) {
				retVal = true;
			}
		}	
		return retVal;		
	}
	
	/* Method to validate disk partition type values */	
	private boolean validateDiskPartitionType(final Object value) {
		boolean retVal = false;
		
		if (value instanceof Integer) {
			final int diskPartitionType = ((Integer) value).intValue();
			if ((DiskPartitionType.USER <= diskPartitionType)
					&& (DiskPartitionType.MASTER >= diskPartitionType)) {
				retVal = true;
			}
		}	
		return retVal;		
	}
	
	/* Method to validate conflict type values from application */	
	private boolean validateConflictItemType(final Object value) {
		boolean retVal = false;
		
		if (value instanceof Integer) {
			final int conflictItemType = ((Integer) value).intValue();
			if ((ConflictParam.ConflictItemType.LIVE <= conflictItemType)
					&& (ConflictParam.ConflictItemType.QUOTA_TRANSFER >= conflictItemType)) {
				retVal = true;
			}
		}	
		return retVal;		
	}
	
	/* Method to validate the String instance */	
	private boolean validateStringInstance(final Object value) {
		boolean retVal = false;

		if (value instanceof String) {
			retVal = true;
		}
		
		return retVal;		
	}
	
	/* Method to create a hash table from serialized inner class */
	protected Hashtable getConflictInitiatorHash() {
		Hashtable initiatorHash = null;
		final int size = this.paramType.length;

		if (0 < size) {
			initiatorHash = new Hashtable();
			int count = 0;

			while (count < size) {
				if ((ConflictParamType.LOCATOR <= this.paramType[count])
						&& (ConflictParamType.DISK_PARTITION_TYPE >= this.paramType[count])) {

					initiatorHash.put(new Integer(this.paramType[count]),
							this.paramValue[count]);
				}

				count++;
			}
		}
		return initiatorHash;
	}
}
