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
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  iVideoGuard access (CA Status)
*  File Name           :  IVGCaStatus.java
*  Author              :  Will Gibson
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.8  $$Author:   sreenathr  $$Date:   Jun 11 2007 23:54:58  $
*
******************************************************************************/

package com.nds.core.iVideoGuard;
//[FEATURE_IVG_START]//
import com.nds.core.util.Base64;

/**
 * <P>
 * The <CODE>IVGCaStatus</CODE> object provides the ability for an interactive
 * application to enquire about the CA status of encrypted components (video,
 * audio, DSMCC) on the current TV service and respond to CA exceptions.
 * </P>
 * 
 * <P>
 * A <CODE>IVGCaStatus</CODE> object is created using the request handle
 * supplied when a change in the CA status of a particular component on the
 * current service occurs. Please see the
 * {@link com.nds.core.iVideoGuard.IVGCaStatusListener} for more information.
 * </P>
 */
public final class IVGCaStatus {
	/*
	 * IMPORTANT: DO NOT CHANGE THE ORDER OF THESE STATIC CLASS FIELDS AS THE
	 * NATIVE CODE RELIES ON THIS TO ACCESS THE FIELDS NAMED RETURN*. STATIC
	 * CLASS OBJECT FIELDS WILL ALWAYS APPEAR BEFORE ANY OTHER STATIC CLASS
	 * FIELD TYPES IN THE ACCESS STRUCTURE USED BY NATIVE CODE REGARDLESS OF THE
	 * ORDERING OF FIELDS HERE. HOWEVER THE ORDERING HERE REFLECTS THE ACTUAL
	 * LAYOUT IN THE NATIVE STRUCTURE.
	 */
	private static IVGCaStatusListener eventListener = null;
	private static EventHandler handler = null;

	/* These static class fields are set by native */
	private static String returnString;
	private static int returnInt;
	private static boolean returnBool;

	/* Class fields */

	/**
	 * Video stream type
	 */
	public static final int STREAM_TYPE_VIDEO = 0;

	/**
	 * Audio stream type
	 */
	public static final int STREAM_TYPE_AUDIO = 1;

	/**
	 * DSMCC stream type
	 */
	public static final int STREAM_TYPE_DSMCC = 2;

	/**
	 * Private data stream type
	 */
	public static final int STREAM_TYPE_PRIVATE = 3;

	/**
	 * Subtitle stream type
	 */
	public static final int STREAM_TYPE_SUBTITLE = 4;

	/**
	 * <I>Access Allowed</I> access status. Access to the component is allowed;
	 * there are no CA exceptions that need to be overcome.
	 */
	public static final int ACCESS_STATUS_ALLOWED = 0;

	/**
	 * <I>Access Not Allowed</I> access status. Access to the component is not
	 * allowed and never will be.
	 */
	public static final int ACCESS_STATUS_NOT_ALLOWED = 1;

	/**
	 * <I>Access Not Authorised</I> access status. Access to the component is
	 * not authorised; please call SMS.
	 */
	public static final int ACCESS_STATUS_NOT_AUTHORISED = 2;

	/**
	 * <I>Access Negotiable</I> access status. Access to the component is
	 * negotiable; there are CA exceptions that can be overcome such as a
	 * parental rating limit or spending limit problem.
	 */
	public static final int ACCESS_STATUS_NEGOTIABLE = 3;

	/**
	 * <I>Card OK</I> card status. No problem.
	 */
	public static final int CARD_STATUS_OK = 0;

	/**
	 * <I>Card Removed</I> card status
	 */
	public static final int CARD_STATUS_REMOVED = 1;

	/**
	 * <I>Card Initialising</I> card status
	 */
	public static final int CARD_STATUS_INITIALISING = 2;

	/**
	 * <I>Wrong Card</I> card status
	 */
	public static final int CARD_STATUS_WRONG_CARD = 3;

	/**
	 * <I>Card Failed</I> card status
	 */
	public static final int CARD_STATUS_FAILED = 4;

	/**
	 * <I>Live Playback</I> stream operation
	 */
	public static final int OP_PLAY_LIVE = 0;

	public static final int OP_RECORD = 1;

	/**
	 * <I>Playback</I> stream operation
	 */
	public static final int OP_PLAYBACK = 2;

	public static final int OP_PREPARE_PLAY_LIVE = 3;

	/* Internal information identifiers */
	private static final int INFO_DVB_URL = 0;
	private static final int INFO_STREAM_TYPE = 1;
	private static final int INFO_NUM_PURCHASE_OPTIONS = 2;
	private static final int INFO_ACCESS_STATUS = 3;
	private static final int INFO_CARD_STATUS = 4;
	private static final int INFO_IS_PARENTAL_RATING_EXCEEDED = 5;
	private static final int INFO_IS_PARENTAL_RATING_PIN_REQUIRED = 6;
	private static final int INFO_CA_OSD_NUMBER = 7;
	private static final int INFO_STREAM_OPERATION = 8;

	/* Internal status codes */
	private static final int CS_STATUS_OK = 0;
	private static final int CS_STATUS_ACTION_FAILED = 1;
	private static final int CS_STATUS_INVALID_PIN = 2;
	private static final int CS_STATUS_AMBIGUOUS_URI = 3;
	private static final int CS_STATUS_DATA_NOT_FOUND = 4;
	private static final int CS_STATUS_EXCEEDED_MAX_QUERIES = 5;

	/* Instance fields */
	private int eventHandle;

	/* Native methods */
	private static native void setCallback(EventHandler e);

	private static native void setEventHandlerReturn(boolean handled);

	private static native int getCAInfo(int eventHandle, int infoId);

	private static native int overrideRestrictions(String pin, boolean override);

	private static native int getAllActiveEvents();

	private static native int queryCACondition(String uri);

	private static native int queryCAConditionWithFECM(byte[] FECM);

	private static native int uriVersion(String uri);

	private static native int uriLength(String uri, Integer dataLen);

	private static native int uriData(String uri, byte[] data, int len);

	public static native void natIvgCaStatusListenerFinalizer(EventHandler e);

	/**********************************************/
	/**** Start of CA status handler mechanism ****/
	/**********************************************/
	static class EventHandler {
		/*
		 * The caStatusEvent() method must be the first method in this class to
		 * enable the event handling mechanism to work. DO NOT CHANGE - or
		 * suffer the consequences!
		 */
		void caStatusEvent(int event_handle) {
			boolean handled = false;

			/* Use the CA status listener that has been installed */
			if (eventListener != null) {
				handled = eventListener.iVGCaStatusChanged(event_handle);
			}
			setEventHandlerReturn(handled);
		}

		/*
		 * Empty constructor just to keep the magic event handling mechanism
		 * working - otherwise we cannot invoke the method above from native
		 */
		EventHandler() {
			/* Default Constructor */
		}

		protected void finalize() {
			natIvgCaStatusListenerFinalizer(this);
		}
	}

	/**
	 * Register a listener for iVG CA Status events
	 * 
	 * @param listener
	 *            Event listener to register
	 * 
	 * @return <CODE>true</CODE> if this listener replaces a previously
	 *         installed listener
	 */
	public static boolean installCaStatusEventHandler(
			IVGCaStatusListener listener) {
		boolean rc = false;

		if (listener == null) {
			/* Remove the Handler from Native */
			setCallback(null);
			handler = null;
		} else {
			/* Register the Handler in Native */
			if (handler == null) {
				handler = new EventHandler();
				setCallback(handler);
			}
		}

		if (eventListener != null) {
			rc = true;
		}
		eventListener = listener;

		return rc;
	}

	/********************************************/
	/**** End of CA status handler mechanism ****/
	/********************************************/

	private static void throwException(int status) {
		switch (status) {
		case CS_STATUS_ACTION_FAILED:
			throw new IVGActionFailedException();

		case CS_STATUS_INVALID_PIN:
			throw new IVGInvalidPinException();

		case CS_STATUS_AMBIGUOUS_URI:
			throw new IVGAmbiguousUriException();

		case CS_STATUS_DATA_NOT_FOUND:
			throw new IVGDataNotFoundException();

		case CS_STATUS_EXCEEDED_MAX_QUERIES:
			throw new IVGExceededMaxQueriesException();

		default:
			break;
		}
	}

	/**
	 * Override any user limits that have been set such as the parental rating
	 * limit or spending limit. A successful override will cause the iVerifier
	 * to send a new CA status event for each encrypted component on the current
	 * TV service that had a user limit problem indicated.
	 * 
	 * <P>
	 * <I>Example:</I>
	 * </P>
	 * 
	 * <PRE>
	 * try {
	 * 	if (IVGCaStatus.overrideLimits(&quot;1234&quot;, true)) {
	 * 		// User limits successfuly overridden
	 * 	}
	 * } catch (IVGInvalidPinException e) {
	 * 	// Invalid PIN provided
	 * } catch (IVGActionFailedException e) {
	 * 	// Internal error
	 * }
	 * </PRE>
	 * 
	 * @param pin
	 *            A string containing the PIN number to use
	 * @param override
	 *            A boolean flag indicating whether to override limits. This
	 *            should be set to <CODE>true</CODE> to override limits
	 * 
	 * @return <CODE>true</CODE> if the user limits were successfully overriden
	 * 
	 * @throws IVGActionFailedException
	 *             if an error occurred
	 * @throws IVGInvalidPinException
	 *             if the supplied PIN is not valid
	 */
	public static boolean overrideLimits(String pin, boolean override)
			throws IVGInvalidPinException, IVGActionFailedException {
		boolean b_overriden = false;
		final int status = overrideRestrictions(pin, override);

		if (status == CS_STATUS_OK) {
			b_overriden = override;
		} else {
			throwException(status);
		}
		return b_overriden;
	}

	/**
	 * Get the number of active CA status events and request that the iVerifier
	 * re-sends them
	 * 
	 * @return The number of active CA status events that will be re-sent
	 * 
	 * @throws IVGActionFailedException
	 *             if an error occurred
	 */
	public static int getActiveCaStatusEvents() throws IVGActionFailedException {
		final int status = getAllActiveEvents();

		throwException(status);

		return returnInt;
	}

	/**
	 * Get a DVB URL for the TV service that the CA status event relates to
	 * 
	 * @return A string containing the DVB URL
	 * 
	 * @throws IVGActionFailedException
	 *             if an error occurred
	 */
	public String getDvbUrl() throws IVGActionFailedException {
		final int status = getCAInfo(eventHandle, INFO_DVB_URL);

		throwException(status);

		return returnString;
	}

	/**
	 * Get the associated stream type (component)
	 * 
	 * @return A stream type constant. The following values are supported:
	 *         {@link #STREAM_TYPE_VIDEO}, {@link #STREAM_TYPE_AUDIO},
	 *         {@link #STREAM_TYPE_DSMCC}, {@link #STREAM_TYPE_PRIVATE},
	 *         {@link #STREAM_TYPE_SUBTITLE}
	 * 
	 * @throws IVGActionFailedException
	 *             if an error occurred
	 */
	public int getStreamType() throws IVGActionFailedException {
		final int status = getCAInfo(eventHandle, INFO_STREAM_TYPE);

		throwException(status);

		return returnInt;
	}

	/**
	 * Get the number of purchase options
	 * 
	 * @return The number of purchase options
	 * 
	 * @throws IVGActionFailedException
	 *             if an error occurred
	 */
	public int getNumPurchaseOptions() throws IVGActionFailedException {
		final int status = getCAInfo(eventHandle, INFO_NUM_PURCHASE_OPTIONS);

		throwException(status);

		return returnInt;
	}

	/**
	 * Get the access status
	 * 
	 * @return An access status constant. The following values are supported:
	 *         {@link #ACCESS_STATUS_ALLOWED},
	 *         {@link #ACCESS_STATUS_NOT_ALLOWED},
	 *         {@link #ACCESS_STATUS_NOT_AUTHORISED},
	 *         {@link #ACCESS_STATUS_NEGOTIABLE}
	 * 
	 * @throws IVGActionFailedException
	 *             if an error occurred
	 */
	public int getAccessStatus() throws IVGActionFailedException {
		final int status = getCAInfo(eventHandle, INFO_ACCESS_STATUS);

		throwException(status);

		return returnInt;
	}

	/**
	 * Get the card status
	 * 
	 * @return A card status constant. The following values are supported:
	 *         {@link #CARD_STATUS_OK}, {@link #CARD_STATUS_REMOVED},
	 *         {@link #CARD_STATUS_INITIALISING},
	 *         {@link #CARD_STATUS_WRONG_CARD}, {@link #CARD_STATUS_FAILED}
	 * 
	 * @throws IVGActionFailedException
	 *             if an error occurred
	 */
	public int getCardStatus() throws IVGActionFailedException {
		final int status = getCAInfo(eventHandle, INFO_CARD_STATUS);

		throwException(status);

		return returnInt;
	}

	/**
	 * Determine whether the parental rating limit has been exceeded
	 * 
	 * @return <CODE>true</CODE> if the limit has been exceeded
	 * 
	 * @throws IVGActionFailedException
	 *             if an error occurred
	 */
	public boolean isParentalRatingExceeded() throws IVGActionFailedException {
		final int status = getCAInfo(eventHandle,
				INFO_IS_PARENTAL_RATING_EXCEEDED);

		throwException(status);

		return returnBool;
	}

	/**
	 * Determine whether a parental rating limit exception needs to be handled
	 * by prompting the user for a PIN and using {@link #overrideLimits}. If a
	 * PIN is not required then the EPG will disable user restrictions in the
	 * background. This will be the case if the user is within a particular
	 * period of time (controlled by the EPG) since they last entered a PIN to
	 * override a similar exception.
	 * 
	 * @return <CODE>true</CODE> if the user needs to be prompted for a PIN.
	 */
	public static boolean isParentalLockPinRequired() {
		getCAInfo(-1, INFO_IS_PARENTAL_RATING_PIN_REQUIRED);

		return returnBool;
	}

	/**
	 * Get an indexed purchase option from the group of associated options. See
	 * {@link #getNumPurchaseOptions} for how to get the number of purchase
	 * options.
	 * 
	 * @param index
	 *            An option index
	 * 
	 * @return An IVGPurchaseOption object
	 * 
	 * @throws IVGActionFailedException
	 *             if an error occurred
	 */
	public IVGPurchaseOption getPurchaseOption(int index)
			throws IVGActionFailedException {
		final int numOptions = getNumPurchaseOptions();
		IVGPurchaseOption option;

		/* Check that we have a valid index */
		if (index < numOptions) {
			/* Get the purchase option object */
			option = new IVGPurchaseOption(eventHandle, index);
		} else {
			throw new IVGActionFailedException();
		}
		return option;
	}

	/**
	 * Get the CA OSD number. This can be used to provide a more detailed
	 * description of a problem when CA access is not allowed.
	 * 
	 * @return A CA OSD message code value. The following values are supported:
	 *         <P>
	 *         <TABLE BORDER="1" CELLPADDING="0" CELLSPACING="0">
	 *         <COLGROUP> <COL STYLE="text-align: center"> <COL
	 *         STYLE="text-align: left"> </COLGROUP>
	 *         <TR>
	 *         <TD><B>Code Value</B></TD>
	 *         <TD><B>Description</B></TD>
	 *         </TR>
	 *         <TR>
	 *         <TD>0</TD>
	 *         <TD>(clear screen)</TD>
	 *         </TR>
	 *         <TR>
	 *         <TD>1</TD>
	 *         <TD>Please insert your card.</TD>
	 *         </TR>
	 *         <TR>
	 *         <TD>2</TD>
	 *         <TD>Card communication failure.</TD>
	 *         </TR>
	 *         <TR>
	 *         <TD>4</TD>
	 *         <TD>This service is not authorised.</TD>
	 *         </TR>
	 *         <TR>
	 *         <TD>5</TD>
	 *         <TD>Invalid packet.</TD>
	 *         </TR>
	 *         <TR>
	 *         <TD>6</TD>
	 *         <TD>This card is not authorised.</TD>
	 *         </TR>
	 *         <TR>
	 *         <TD>9</TD>
	 *         <TD>This service is blacked out.</TD>
	 *         </TR>
	 *         <TR>
	 *         <TD>11</TD>
	 *         <TD>Please call (security problem).</TD>
	 *         </TR>
	 *         <TR>
	 *         <TD>12</TD>
	 *         <TD>No empty IPPV slots.</TD>
	 *         </TR>
	 *         <TR>
	 *         <TD>13</TD>
	 *         <TD>Insufficient credit on card.</TD>
	 *         </TR>
	 *         <TR>
	 *         <TD>14</TD>
	 *         <TD>This is the wrong card for this IRD (pairing error).</TD>
	 *         </TR>
	 *         <TR>
	 *         <TD>15</TD>
	 *         <TD>Purchase not permitted without callback ability.</TD>
	 *         </TR>
	 *         <TR>
	 *         <TD>16</TD>
	 *         <TD>Use new card (old card already chained).</TD>
	 *         </TR>
	 *         <TR>
	 *         <TD>17</TD>
	 *         <TD>End of purchase window.</TD>
	 *         </TR>
	 *         <TR>
	 *         <TD>21</TD>
	 *         <TD>Purchase Failed (bad IPPV packet). Please call.</TD>
	 *         </TR>
	 *         <TR>
	 *         <TD>22</TD>
	 *         <TD><QUOTE>Special<QUOTE> reason bit set. Please call.</TD>
	 *         </TR>
	 *         <TR>
	 *         <TD>25</TD>
	 *         <TD>Inserted card is not a TV viewing card.</TD>
	 *         </TR>
	 *         <TR>
	 *         <TD>26</TD>
	 *         <TD>Preparation of the new card in progress. Please wait.</TD>
	 *         </TR>
	 *         <TR>
	 *         <TD>27</TD>
	 *         <TD>This VOD service isn't addressed to your viewing card.</TD>
	 *         </TR>
	 *         <TR>
	 *         <TD>28</TD>
	 *         <TD>Inserted card is being initialised. Please wait.</TD>
	 *         </TR>
	 *         <TR>
	 *         <TD>29</TD>
	 *         <TD>Unviewable service. Waiting for approval.</TD>
	 *         </TR>
	 *         <TR>
	 *         <TD>255</TD>
	 *         <TD>Undefined OSD. Unable to resolve CA OSD.</TD>
	 *         </TR>
	 *         </TABLE>
	 *         </P>
	 *         <P>
	 *         <I> The exact wording of the OSDs may be determined by the
	 *         broadcaster in accordance with the descriptions listed above.
	 *         </I>
	 *         </P>
	 * 
	 * @throws IVGActionFailedException
	 *             if an error occurred
	 */
	public int getCaOsdNumber() throws IVGActionFailedException {
		final int status = getCAInfo(eventHandle, INFO_CA_OSD_NUMBER);

		throwException(status);

		return returnInt;
	}

	/**
	 * Get the stream operation
	 * 
	 * @return A stream operation constant. The following values are supported:
	 *         {@link #OP_PLAY_LIVE}, {@link #OP_PLAYBACK},
	 * 
	 * @throws IVGActionFailedException
	 *             if an error occurred
	 */
	public int getStreamOperation() throws IVGActionFailedException {
		final int status = getCAInfo(eventHandle, INFO_STREAM_OPERATION);

		throwException(status);

		return returnInt;
	}

	/**
	 * Queries the CA status of a particular CA package. This package must be
	 * known by the currently loaded iCO and could provide access to a
	 * combination of audio/video/data components for a TV service or provide
	 * access to part of an interactive application.
	 * 
	 * <P>
	 * Each query will involve the use of a CA query URI that references data
	 * for a particular CA package within the iCO. The iVerifier will interpret
	 * this data based on information stored on the subscriber's smart card and
	 * send a response in the form of a single CA status event that should be
	 * handled by the interactive application. The request handle that will
	 * accompany this event will match the request handle returned by this
	 * method.
	 * </P>
	 * 
	 * A CA package may be made up of a number of arbitrary components; these
	 * components are not necessarily audio/video/data components that may exist
	 * for a TV service. This method must be called for each component of the CA
	 * package using a parameterised query URI string.
	 * 
	 * @param uri
	 *            A parameterised CA query URI string that references the data
	 *            for a particular CA package within the currently loaded iCO.
	 *            The format of this string must be as follows:
	 *            <P>
	 *            &lt;URI path&gt;[?component_id=&lt;component_id&gt;]
	 *            </P>
	 *            Where &lt;URI path&gt; identifies the CA package and
	 *            &lt;component_id&gt; identifies the component. Example:
	 *            <P>
	 *            iVG:/broadcaster.com/interactiveServices/InteractiveNews?
	 *            component_id=1
	 *            </P>
	 * 
	 * @return An integer that is the request handle associated with the query.
	 *         This request handle will be associated with any subsequent CA
	 *         status event sent by the iVerifier.
	 * 
	 * @throws IVGActionFailedException
	 *             if an error occurred
	 * @throws IVGAmbiguousUriException
	 *             if the URI supplied is ambiguous i.e. a component ID must be
	 *             specified
	 * @throws IVGExceededMaxQueriesException
	 *             if the maximum number of permitted simultaneous CA queries
	 *             has been exceeded
	 * @throws IVGDataNotFoundException
	 *             if the supplied CA query URI string is not known by the
	 *             verifier
	 */
	public static int queryCaStatus(String uri) throws IVGActionFailedException {

		/**************************************************************************
		 * This method is modified to accomodate the VOD2 Scenario. Now with new
		 * implemenation, uri also has the FECM data. As FECM is a base64
		 * encoded the FECM need to be decoded and send it to native layer.
		 **************************************************************************/

		int status = -1;

		final int fecmIndex = uri.indexOf("?fecm=");

		if (fecmIndex != -1) {

			// Say the string is "oig:abcd?FECM=123ab"
			// now, read the uri, that is, "oig:abcd"
			uri.substring(0, fecmIndex);

			// next, read the fecm part without "?fecm=", that is, "123ab"
			// this fecm is base64 encoded. Need to decode to get original fecm
			final String FECM = uri.substring(fecmIndex + "?fecm=".length());

			// get the FECM
			byte[] byteArrayFECM;

			byteArrayFECM = Base64.decode(FECM.getBytes());

			status = queryCAConditionWithFECM(byteArrayFECM);

		} else {
			status = queryCACondition(uri);
		}

		throwException(status);

		return returnInt;
	}

	/**
	 * Creates a new IVGCaStatus object using the request handle passed to
	 * {@link com.nds.core.iVideoGuard.IVGCaStatusListener#iVGCaStatusChanged}.
	 * 
	 * @param requestHandle
	 *            A request handle received from the iVerifier
	 */
	public IVGCaStatus(int requestHandle) {
		eventHandle = requestHandle;
	}

	/**
	 * Gets the application data that is associated with a given URI.
	 * 
	 * <P>
	 * This can be used to determine the version of a given CA package component
	 * by taking the query URI string that identifies the component and adding a
	 * URI parameter named "version" to the string. The updated URI string can
	 * then be passed into this method to get the version.
	 * </P>
	 * 
	 * @param uri
	 *            the source of the application data.
	 * 
	 * @return a string containg the URI application data.
	 * 
	 * @throws IVGActionFailedException
	 *             if an error occurred
	 * @throws IVGAmbiguousUriException
	 *             if the URI supplied is ambiguous i.e. a component ID must be
	 *             specified
	 */
	public static byte[] getUriData(String uri) throws IVGActionFailedException {
		final Integer uriLength = new Integer(0);
		int status = uriLength(uri, uriLength);
		throwException(status);
		final int len = uriLength.intValue();
		final byte[] data = new byte[len];

		status = uriData(uri, data, len);
		throwException(status);
		return data;
	}

	/**
	 * Gets the version that is associated with a given CA package component
	 * that is known by the currently loaded iCO ie within the current CA
	 * configuration..
	 * 
	 * @param uri
	 *            the URI to query for the version.
	 * 
	 * @return an int containg the URI version data.
	 * 
	 * @throws IVGActionFailedException
	 *             if an error occurred
	 * @throws IVGAmbiguousUriException
	 *             if the URI supplied is ambiguous i.e. a component ID must be
	 *             specified
	 */
	public static int getUriVersion(String uri) throws IVGActionFailedException {
		final int status = uriVersion(uri);

		throwException(status);

		return returnInt;
	}
}
//[FEATURE_IVG_END]//