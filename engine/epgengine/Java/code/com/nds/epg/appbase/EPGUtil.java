/* ***************************************************************************
 *  Copyright (c) 2006  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.AppBase
 *  File Name           :  EPGUtil.java
 *  Author              :  Senapathy T
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.appbase;

import java.util.NoSuchElementException;
import java.util.StringTokenizer;

import com.nds.core.epg.si.event.IPEventLocatorImpl;
import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.core.epg.si.event.DVBEventLocatorImpl;
import com.nds.epg.si.event.EventLocator;

//[FEATURE_IP_OIG_CLIENT_START]//
import com.nds.core.oig.asset.PurchaseInitialisationStatus;
//[FEATURE_IP_OIG_CLIENT_END]//

/**
 * The <code>EPGUtil</code> provides utility methods, that the application can
 * use to get the Locator objects.
 *
 */

public abstract class EPGUtil {

	private static final int MIN_URI_LENGTH = 6; //minimum dvb uri length
	private static final int RADIX_HEX = 16;

	//[FEATURE_IP_OIG_CLIENT_START]//
	private static native byte[] natGetFecmData(
			PurchaseInitialisationStatus purchaseInitStatus);
	//[FEATURE_IP_OIG_CLIENT_END]//

	private static native byte[] natGetShuffleIds( int shuffleID, int length);

	/**
	 * A helper function in to get the IP Event Locator from Asset Program ID
	 * and Asset Catalog ID
	 *
	 * @param AssetProgramId
	 * @param AssetCatalogId
	 * @return
	 * @throws InvalidParameterException
	 */
	public static EventLocator getIPLocator(final int AssetProgramId,
			final int AssetCatalogId) throws InvalidParameterException {

		final EventLocator EvnLoc = new IPEventLocatorImpl(AssetCatalogId,
				AssetProgramId);

		return EvnLoc;

	}

	/**
	 * Converts a DVB uri into a Service/Event Locator.
	 * 
	 * @param uri
	 *            a string object that has the details of DVB URI. For DVB URI
	 *            format,Say the string is "dvb://A1.0.3E9.1234" where <b>A1</b>
	 *            represents Network id, <b>0</b> represents TS Id, <b>3E9</b>
	 *            represents Service Id and <b>1234</b> represents event Id.
	 *            Based on the uri either Service/Event object will be created
	 *            if the uri is Service/Event uri format string.
	 * 
	 * @return Locator a Service/Event Locator object(if uri is Service/Event
	 *         uri format string) or Null object (if the uri length is less than
	 *         6 or if uri is other than Service/Event uri format string)
	 * @throws IllegalArgumentException
	 *             if the uri is null.
	 * 
	 */
	public static Locator getLocatorFromDVBUri(final String dVBUri) {
		Locator locObj = null;
		boolean isService = false;
		if (dVBUri == null) {
			throw new IllegalArgumentException();
		}

		if (dVBUri.length() < MIN_URI_LENGTH) {
			return null;
		}

		/* Say the string is "dvb://A1.0.3E9.1234" */

		// Split on the string "//"
		final StringTokenizer slash = new StringTokenizer(dVBUri, "//");

		// get the protocol...
		String protocol = null;
		try {
			protocol = new String(slash.nextToken());
		} catch (NoSuchElementException e) {
			return null;
		}

		if (protocol.equals("dvb:") != true) {
			return null;
		}

		// get the quadruplet, in our example, it's -- "A1.0.3E9.1234"
		String triplet = null;
		try {
			triplet = new String(slash.nextToken());
		} catch (NoSuchElementException e) {
			return null;
		}

		// tokenize the string with the delimiter as "."
		final StringTokenizer brokenTriplet = new StringTokenizer(triplet, ".");

		int serviceID = 0, transpID = 0, onNwID = 0, evtId = 0;

		// get the three tokens, "A1", "0", "3E9"
		try {
			onNwID = Integer.valueOf(new String(brokenTriplet.nextToken()),
					RADIX_HEX).intValue();
			transpID = Integer.valueOf(new String(brokenTriplet.nextToken()),
					RADIX_HEX).intValue();
			serviceID = Integer.valueOf(new String(brokenTriplet.nextToken()),
					RADIX_HEX).intValue();
		} catch (NoSuchElementException e) {
			return null;
		} catch(NumberFormatException e){
			return null;
		}

		// get the fourth token, "1234"
		try {
			evtId = Integer.valueOf(new String(brokenTriplet.nextToken()),
					RADIX_HEX).intValue();
			isService = false;
		} catch (NoSuchElementException e) {
			isService = true;
		} catch(NumberFormatException e){
			return null;
		}
		
		if (isService) {
			try {
				locObj = new DVBServiceLocatorImpl(
						Locator.LOCATOR_TYPE_DVB_SERVICE, serviceID, transpID,
						onNwID);
			} catch (InvalidLocatorException e) {
			}
		} else {
			try {
				locObj = new DVBEventLocatorImpl(
						Locator.LOCATOR_TYPE_DVB_EVENT, evtId, serviceID,
						transpID, onNwID);
			} catch (InvalidLocatorException e) {
			}
		}
		return locObj;
	}

	/**
	 * Converts a DVBurl into a DVB service Locator
	 *
	 * @param url
	 *            a string object that has the details of DVB URL. For DVB URL
	 *            format, refer to {@link com.nds.core.ServiceSelection} class
	 *
	 * @return Locator a Locator object.
	 * @throws InvalidParameterException
	 *
	 */
	public static Locator DVBurlToDVBServiceLocator(String url)
			throws InvalidParameterException {

		DVBServiceLocatorImpl locObj = null;

		if (url == null) {
			throw new InvalidParameterException(0);
		}

		if (url.length() < 6) {
			throw new InvalidParameterException(0);
		}

		/* Say the string is "dvb://A1.0.3E9" */

		// Split on the string "//"
		final StringTokenizer slash = new StringTokenizer(url, "//");

		// get the protocol...
		String protocol = null;
		try {
			protocol = new String(slash.nextToken());
		} catch (NoSuchElementException e) {
			throw new InvalidParameterException(0);
		}

		if (protocol.equals("dvb:") != true) {
			throw new InvalidParameterException(0);
		}

		// get the triplet, in our example, it's -- "A1.0.3E9"
		String triplet = null;
		try {
			triplet = new String(slash.nextToken());
		} catch (NoSuchElementException e) {
			throw new InvalidParameterException(0);
		}

		// tokenize the string with the delimiter as "."
		final StringTokenizer brokenTriplet = new StringTokenizer(triplet, ".");

		int ServiceID, TranspID, OnNwID;

		// get the first token, "A1"
		try {
        OnNwID = Integer.valueOf(new String(brokenTriplet.nextToken()), 16).intValue();
		} catch (NoSuchElementException e) {
			throw new InvalidParameterException(0);
		}

		// get the second token, "0"
		try {
        TranspID = Integer.valueOf(new String(brokenTriplet.nextToken()), 16).intValue();
		} catch (NoSuchElementException e) {
			throw new InvalidParameterException(0);
		}

		// get the third token, "3E9"
		try {
        ServiceID = Integer.valueOf(new String(brokenTriplet.nextToken()), 16).intValue();
		} catch (NoSuchElementException e) {
			throw new InvalidParameterException(0);
		}

		try {
			locObj = new DVBServiceLocatorImpl(
					Locator.LOCATOR_TYPE_DVB_SERVICE, ServiceID, TranspID,
					OnNwID);
		} catch (InvalidLocatorException e) {
			// System.out.println(" Invalid Locator Exception ");
		}

		return locObj;
	}

//[FEATURE_IP_OIG_CLIENT_START]//
	/**
	 * A helper function for NDS-EPG to read the FECM from
	 * PurchaseInitialisationStatus object.
	 *
	 * @param PurchaseInitialisationStatus
	 * @return byte[] that represents the FECM data
	 * @throws InvalidParameterException
	 */
	public static byte[] getFecmData(
			final PurchaseInitialisationStatus purchaseInitStatus)
			throws InvalidParameterException {

		byte[] fecm;

		if (purchaseInitStatus == null) {
			throw new InvalidParameterException(0, "PurchaseInitialisationStatus is null");
		}

		fecm = natGetFecmData(purchaseInitStatus);

		if (fecm == null) {
			throw new InvalidParameterException(0, "no FECM data in PurchaseInitialisationStatus object");
		}

		return fecm;
	}
//[FEATURE_IP_OIG_CLIENT_END]//

    /**
     * This method can be used to create the shuffle indexes to shuffle a string.
     * The indexes generated are unique for a given input data like string length
     * and Shuffle Id <br>
     *
     *
     * @param shuffleID
     *            an random generated value to be provided be caller.
     * @param length
     *            the data length for shuffling.
     *
     * @return Byte Array of Shuffle IDs. <b>
     * The size of Byte Array is same as Data length
     *
     */
    public static byte[] getShuffleIds(int shuffleID, int length) {

            return natGetShuffleIds(shuffleID, length);
    }

	/**
	 * Converts Modified Julian Date (MJD) to UTC format
	 *
	 * @param int that is Date in MJD
	 * @return int that represents UTC time in Seconds
	 */
	public static int convertMJDToUTC(
			final int mjd) {

		return natConvertMJDToUTC(mjd);
	}

	/**
	 * This method compares the given two homogeneous locators and return
	 * whether both the locators are equal or not.<br>
	 * 
	 * <b>NOTE:</b>This method has the support to compare the Locators with only
	 * below Locator types:<br> {@link Locator#LOCATOR_TYPE_DVB_EVENT}<br>
	 * {@link Locator#LOCATOR_TYPE_DVB_REF_EVENT}<br>
	 * {@link Locator#LOCATOR_TYPE_DVB_SERVICE}<br>
	 * {@link Locator#LOCATOR_TYPE_DVB_REF_SERVICE}<br>
	 * {@link Locator#LOCATOR_TYPE_IP_EVENT}<br>
	 * {@link Locator#LOCATOR_TYPE_XTV_EVENT}<br>
	 * {@link Locator#LOCATOR_TYPE_GROUP_CONTENT}<br>
	 * 
	 * @param loc1
	 *            the first locator to compare.
	 * @param loc2
	 *            the second locator to compare.
	 * 
	 * @return boolean <b>true</b> if both locator are equal, <b>false</b>
	 *         otherwise.
	 * 
	 * @throws IllegalArgumentException
	 *             if any of the Locators passed is Null
	 * @throws com.nds.epg.appbase.InvalidLocatorException
	 *             if Locator type of both the locators are not same.
	 */
	public static boolean compareLocators(final Locator loc1, final Locator loc2)
			throws InvalidLocatorException {
		/*
		 * Temporarily throwing InvalidLocatorException, instead of
		 * IllegalArgumentException. Once EPG changes are ready will throw
		 * IllegalArgumentException, if any of the locators is null.
		 */
		if ((loc1 == null) || (loc2 == null)) {
			throw new InvalidLocatorException(0, "Null Locator object.");
		}

		if (loc1.getType() != loc2.getType()) {
			throw new InvalidLocatorException(0, "Invalid Locator type.");
		}
		return natCompareLocators(loc1, loc2);
	}

	/*
	 * Native Methods
	 */
	private static native int natConvertMJDToUTC(int mjd);

	private static native boolean natCompareLocators(Locator locOne,
			Locator locTwo);

}
