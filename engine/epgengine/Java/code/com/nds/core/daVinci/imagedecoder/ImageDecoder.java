/* *****************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ********************************************************************************
 *
 *  Project Name         :  Krakatoa 2
 *  Task/Module Name     :  com.nds.core.daVinci.imagedecoder.ImageDecoder object
 *                          implementation
 *  File Name            :  ImageDecoder.java
 *  Author               :  Isha Dave
 *  Originated           :
 *
 ********************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *-------------------------------------------------------------------------------
 *  $Revision:   1.0
 *
 *******************************************************************************/

package com.nds.core.daVinci.imagedecoder;

import java.util.Hashtable;

import com.nds.core.EngineManagerRepository;
import com.nds.core.FeatureNotSupportedException;
import com.nds.core.IEngineManager;
import com.nds.core.daVinci.Canvas;
import com.nds.core.daVinci.imagedecoder.internal.ImageDecodeRequestImpl;

/**
 * <p>
 * Low level ImageDecoder access class.
 * </p>
 * 
 * <p>
 * This class describes the methods to decode an image asynchronously. Note that
 * ony ten requests can be handled at a time
 * </p>
 */

public class ImageDecoder implements IEngineManager{
	/**
	 * Instance of ImageDecoder class
	 */
	private static ImageDecoder imageDeocderInstance = null;

	/**
	 * Table that maintains the list of listeners and corresponding requestId.
	 */
	private Hashtable requestMapTable = null;

	/**
	 * Table that maintains the list of 'ImageDecodeRequest' objects and
	 * corresponding requestId.
	 */
	private Hashtable imageDecodeRequestMapTable = null;
    

	private imageDecoderEventHandler imageEvent = null;

	//[FEATURE_IFCC_START]//
	/**
	 * A constant used to define max request id.
	 */
	private static final int MAX_REQUEST_ID = 0x7FFFFFFF;
	
	/**
	 * Request Id for each decode request made by application
	 */
	private static int requestId = 0;

	private static native void imageDecode(byte[] data, int requestId);

	private static native void imageDecode(com.nds.core.CoreFile cf,
			int requestId);

	private static native void imageDecodePrio(com.nds.core.CoreFile cf,
			int priority, int requestId);

	private static native void imageDecode(byte[] data, int w, int h,
			int requestId);

	private static native void imageDecode(com.nds.core.CoreFile cf, int w,
			int h, int requestId);

	private static native void imageDecode(int resourcePoolID,
			int resourceSchemaID, int resourceId, int requestId);

	private static native Canvas imageDecode(
			ImageDecodeRequestInfo requestInfo, int requestId, String name,
			Integer status);
	//[FEATURE_IFCC_END]//
	
	private static native void setCallback(imageDecoderEventHandler e);

	private static native int imageDecode(byte[] data);

	private static native int imageDecode(com.nds.core.CoreFile cf);

	private static native int imageDecodePriority(com.nds.core.CoreFile cf, int priority);

	private static native int imageDecode(byte[] data, int w, int h);

	private static native int imageDecode(com.nds.core.CoreFile cf, int w, int h);

	private static native int imageDecode(int resourcePoolID,
			int resourceSchemaID, int resourceId);

	/**
	 * When an image decoding operation that was being monitored has completed,
	 * this method is invoked.
	 * 
	 * @param code
	 *            If decoding is success returns 0 otherwise non zero.
	 * @param canvas
	 *            The canvas on which decoding has been done
	 * @param requestId
	 *            Unique identifier for the request
	 */
	private class imageDecoderEventHandler {
		private ImageDecoderListener theListener = null;

		void event(int code, Canvas canvas, int requestId) {
			ImageDecodeRequestImpl requestIdObj = null;
			Integer key = new Integer(requestId);
            
			/* check whether this key is available in map table */
			if (requestMapTable.containsKey(key)) {
				//[FEATURE_IFCC_START]//
				if (FeatureNotSupportedException.featureEnabled) {
					if (ImageDecoderListener.PENDING == code) {
						/*
						 * if pending get the listener from map
						 */
						theListener = (ImageDecoderListener) requestMapTable
								.get(key);                       
					} else {
						/*
						 * if success/failure get the listener by removing entry
						 * from map
						 */
						theListener = (ImageDecoderListener) requestMapTable
								.remove(key);
						requestIdObj = (ImageDecodeRequestImpl) imageDecodeRequestMapTable
								.remove(key);                        
					}
				} else
				//[FEATURE_IFCC_END]//
				{
					/* if yes get the listener by removing entry from map */
					theListener = (ImageDecoderListener) requestMapTable
							.remove(key);
					requestIdObj = (ImageDecodeRequestImpl) imageDecodeRequestMapTable
							.remove(key);                  
				}
				if (requestIdObj != null) {
					requestIdObj.setStatus(code);
				}

				/* notify */
				theListener.decodeStatus(code, canvas, requestId);
        
			} else {
				if (canvas != null && code == ImageDecoderListener.SUCCESS) {
					canvas.dispose();
				}
			}
			theListener = null;
		}

		protected imageDecoderEventHandler() {
			/* Default Constructor */
		}
	}

    /**
     * This constructor creates an instance of the Image Decoder and add the
     * instance to engine repository which is required for cleanup during EPG -
     * iTV transistions scenarios.
     * 
     */
    private ImageDecoder() {
        EngineManagerRepository.getInstance().add(this);
    }

	//[FEATURE_IFCC_START]//
	/**
	 * This method is used to generate request id for each request and pass the
	 * same to native layer
	 * 
	 * @return requestId
	 */
	private int generateRequestId() {
		if ((requestId >= 0) && (requestId < MAX_REQUEST_ID)) {
			requestId++;
		} else {
			requestId = 1;
		}
		return requestId;
	}
	//[FEATURE_IFCC_END]//
	
    /**
     * This method is used to initialise all variables when initialise of all
     * variables is not done.
     * 
     */
    private void intialize() {
        if (imageEvent == null) {
            requestMapTable = new Hashtable();
            imageDecodeRequestMapTable = new Hashtable();
            imageEvent = new imageDecoderEventHandler();
            setCallback(imageEvent);
        }
    }
    
    /**
     * This method creates an instance of the Image Decoder.Next call will give
     * the same instance
     * 
     * @return An Instance of the Image Decoder - subsequent calls to this
     *         method will return the same instance
     */
    public static ImageDecoder getInstance() {
        if (imageDeocderInstance == null) {
            imageDeocderInstance = new ImageDecoder();
        }
        return imageDeocderInstance;
    }

    /**
     * This method is used to get the request map table
     * 
     */
    public Hashtable getRequestMapTable() {
        return requestMapTable;
    }

    /**
     * This method is used to get the Image decode request map table
     * 
     */
    public Hashtable getImageDecodeRequestMapTable() {
        return imageDecodeRequestMapTable;
    }
	
	/**
	 * Attempt to render an Image file onto the dynamic canvas
	 * 
	 * @param data
	 *            The image data.
	 * @param listener
	 *            Event handler to receive status events. If this parameter is
	 *            null then notification will not be sent.
	 * @return instance returns an instance of the ImageDecodeRequest class. See
	 *         {@link com.nds.core.daVinci.ImageDecodeRequest}<br>
	 */
	public synchronized ImageDecodeRequest decode(byte[] data,
			ImageDecoderListener listener) {
		int requestId = -1;
		ImageDecodeRequestImpl requestIdObj = null;

		if ((null == data) || (listener == null)) {
			throw new IllegalArgumentException(
					"Illegal argument to a the method.");
		}
		intialize();
		//[FEATURE_IFCC_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			requestId = generateRequestId();
			imageDecode(data, requestId);
		} else
		//[FEATURE_IFCC_END]//
		{
			requestId = imageDecode(data);
		}
		requestMapTable.put(new Integer(requestId), listener);
		requestIdObj = new ImageDecodeRequestImpl(requestId);
		imageDecodeRequestMapTable.put(new Integer(requestId), requestIdObj);
        
		return requestIdObj;
	}

	/**
	 * Attempt to render an Image file onto the dynamic canvas
	 * 
	 * @param cf
	 *            {@link com.nds.core.CoreFile} containing the image .
	 * @param listener
	 *            Event handler to receive status events. If this parameter is
	 *            null then notification will not be sent.
	 * @return instance returns an instance of the ImageDecodeRequest class. See
	 *         {@link com.nds.core.daVinci.ImageDecodeRequest}<br>
	 */
	public synchronized ImageDecodeRequest decode(com.nds.core.CoreFile cf,
			ImageDecoderListener listener) {
		int requestId = -1;
		ImageDecodeRequestImpl requestIdObj = null;

		if ((null == cf) || (listener == null)) {
			throw new IllegalArgumentException(
					"Illegal argument to a the method.");
		}
		intialize();
		//[FEATURE_IFCC_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			requestId = generateRequestId();
			imageDecode(cf, requestId);
		} else
		//[FEATURE_IFCC_END]//
		{
			requestId = imageDecode(cf);
		}
		requestMapTable.put(new Integer(requestId), listener);
		requestIdObj = new ImageDecodeRequestImpl(requestId);
		imageDecodeRequestMapTable.put(new Integer(requestId), requestIdObj);
        
		return requestIdObj;
	}

	/**
	 * Attempt to render an Image file onto the dynamic canvas
	 * 
	 * @param cf
	 *            {@link com.nds.core.CoreFile} containing the image .
	 * @param listener
	 *            Event handler to receive status events. If this parameter is
	 *            null then notification will not be sent.
	 * @return instance returns an instance of the ImageDecodeRequest class. See
	 *         {@link com.nds.core.daVinci.ImageDecodeRequest}<br>
	 */
	public synchronized ImageDecodeRequest decode(com.nds.core.CoreFile cf,
			ImageDecoderListener listener, int priority) {
		int requestId = -1;
		ImageDecodeRequestImpl requestIdObj = null;

		if ((null == cf) || (listener == null) || (priority < 0)) {
			throw new IllegalArgumentException(
					"Illegal argument to a the method.");
		}
		intialize();
		//[FEATURE_IFCC_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			requestId = generateRequestId();
			imageDecodePrio(cf, priority, requestId);
		} else
		//[FEATURE_IFCC_END]//
		{
			requestId = imageDecodePriority(cf, priority);
		}
		requestMapTable.put(new Integer(requestId), listener);
		requestIdObj = new ImageDecodeRequestImpl(requestId);
		imageDecodeRequestMapTable.put(new Integer(requestId), requestIdObj);
        
		return requestIdObj;
	}

	/**
	 * Attempt to render an Image file onto the dynamic canvas of the given
	 * width and height.
	 * 
	 * @param data
	 *            The image data.
	 * @param w
	 *            Width of the scaled image.
	 * @param h
	 *            Height of the scaled image.
	 * @param listener
	 *            Event handler to receive status events. If this parameter is
	 *            null then notification will not be sent.
	 * @return instance returns an instance of the ImageDecodeRequest class. See
	 *         {@link com.nds.core.daVinci.ImageDecodeRequest}<br>
	 */
	public synchronized ImageDecodeRequest decode(byte[] data, int w, int h,
			ImageDecoderListener listener) {
		int requestId = -1;
		ImageDecodeRequestImpl requestIdObj = null;

		if ((null == data) || (w <= 0) || (h <= 0) || (listener == null)) {
			throw new IllegalArgumentException(
					"Illegal argument to a the method.");
		}
		intialize();
		//[FEATURE_IFCC_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			requestId = generateRequestId();
			imageDecode(data, w, h, requestId);
		} else
		//[FEATURE_IFCC_END]//
		{
			requestId = imageDecode(data, w, h);
		}
		requestMapTable.put(new Integer(requestId), listener);
		requestIdObj = new ImageDecodeRequestImpl(requestId);
		imageDecodeRequestMapTable.put(new Integer(requestId), requestIdObj);
        
		return requestIdObj;
	}

	/**
	 * Attempt to render an Image file onto the dynamic canvas of the given
	 * width and height.
	 * 
	 * @param cf
	 *            {@link com.nds.core.CoreFile} containing the image .
	 * @param w
	 *            Width of the scaled image.
	 * @param h
	 *            Height of the scaled image.
	 * @param listener
	 *            Event handler to receive status events. If this parameter is
	 *            null then notification will not be sent.
	 * @return instance returns an instance of the ImageDecodeRequest class. See
	 *         {@link com.nds.core.daVinci.ImageDecodeRequest}<br>
	 */
	public synchronized ImageDecodeRequest decode(com.nds.core.CoreFile cf,
			int w, int h, ImageDecoderListener listener) {
		int requestId = -1;
		ImageDecodeRequestImpl requestIdObj = null;

		if ((null == cf) || (w <= 0) || (h <= 0) || (listener == null)) {
			throw new IllegalArgumentException(
					"Illegal argument to a the method.");
		}
		intialize();
		//[FEATURE_IFCC_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			requestId = generateRequestId();
			imageDecode(cf, w, h, requestId);
		} else
		//[FEATURE_IFCC_END]//
		{
			requestId = imageDecode(cf, w, h);
		}
		requestMapTable.put(new Integer(requestId), listener);
		requestIdObj = new ImageDecodeRequestImpl(requestId);
		imageDecodeRequestMapTable.put(new Integer(requestId), requestIdObj);

		return requestIdObj;
	}

	/**
	 * Attempt to render an Image file with the given resourceId. If an image
	 * with the given resourceId is cached, then the decode request will result
	 * in an immediate callback with the decoded canvas
	 * 
	 * @param resourcePoolID
	 *            identifier of resource pool. Pass the constant
	 *            <code>ResourcePoolConstants.
	 *                           RESOURCE_POOL_ID_1_0</code> when using older
	 *            GIRGIT_1_0 resource pool.
	 * @param resourceSchemaID
	 *            resource schema identifier.
	 * @param resourceID
	 *            identifier of the resource in resourcepool.
	 * @param listener
	 *            Event handler to receive status events. If this parameter is
	 *            null then notification will not be sent.
	 * @return instance returns an instance of the ImageDecodeRequest class.
	 */
	public synchronized ImageDecodeRequest decode(int resourcePoolID,
			int resourceSchemaID, int resourceID, ImageDecoderListener listener) {
		int requestId = -1;
		ImageDecodeRequestImpl requestIdObj = null;

		if (listener == null) {
			throw new IllegalArgumentException(
					"Illegal argument to a the method.");
		}
		intialize();
		//[FEATURE_IFCC_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			requestId = generateRequestId();
			imageDecode(resourcePoolID, resourceSchemaID, resourceID, requestId);
		} else
		//[FEATURE_IFCC_END]//
		{
			requestId = imageDecode(resourcePoolID, resourceSchemaID,
					resourceID);			
		}
		requestMapTable.put(new Integer(requestId), listener);
		requestIdObj = new ImageDecodeRequestImpl(requestId);
		imageDecodeRequestMapTable.put(new Integer(requestId), requestIdObj);

		return requestIdObj;
	}

	//[FEATURE_IFCC_START]//
	/**
	 * Attempts to serve a decoded Image as a dynamic canvas based on the given
	 * request information object{@link ImageDecodeRequestInfo}. <br>
	 * Case 1: If canvas is available in Cache or if the image is available
	 * locally, the canvas is served immediately by invoking the application
	 * listener with the Status as SUCCESS in the same context. <br>
	 * Case 2: If canvas is not available in Cache and image too is not
	 * available locally, <br>
	 * a. The native layer requests MDM to acquire the data in ASYNC mode and
	 * the PENDING status is informed to the Application through the listener <br>
	 * b. Once the image is acquired and decoded, the listener will be invoked
	 * with SUCCESS status along with a valid Canvas object. <br>
	 * In case of a failure to acquire/decode an image, the listener will be
	 * invoked with FAILURE status along with a NULL Canvas object.
	 * 
	 * @param requestInfo
	 *            {@link ImageDecodeRequestInfo} containing the
	 *            data(url/corefile and other required information) .
	 * 
	 * @param listener
	 *            Event handler to receive status events. If this parameter is
	 *            null then notification will not be sent.
	 * 
	 * @return instance returns an instance of the ImageDecodeRequest class. See
	 *         {@link com.nds.core.daVinci.ImageDecodeRequest}<br>
	 */
	public synchronized ImageDecodeRequest decode(
			ImageDecodeRequestInfo requestInfo, ImageDecoderListener listener) {
		int requestId = -1;
		Integer status = new Integer(-1);
		ImageDecodeRequestImpl requestIdObj = null;
		Canvas canvas = null;

		if ((listener == null) || (requestInfo == null)) {
			throw new IllegalArgumentException(
					"Illegal argument to a the method.");
		}
		intialize();
		requestId = generateRequestId();
        
		requestMapTable.put(new Integer(requestId), listener);
		if (requestInfo.getData() instanceof com.nds.core.CoreFile) {
			canvas = imageDecode(requestInfo, requestId,
					((com.nds.core.CoreFile) requestInfo.getData()).getURL()
							.toExternalForm(), status);
		} else {
			canvas = imageDecode(requestInfo, requestId, null, status);
		}

		requestIdObj = new ImageDecodeRequestImpl(requestId, status.intValue());
		if (status.intValue() == ImageDecoderListener.PENDING) {
			imageDecodeRequestMapTable
					.put(new Integer(requestId), requestIdObj);
		}
        
		imageEvent.event(status.intValue(), canvas, requestId);

		return requestIdObj;
	}
	//[FEATURE_IFCC_END]//

    /**
     * This method is used to cleanup all static variables and instances when
     * clean up is called from engine repository.
     * 
     */
    public void clean() {
        setCallback(null);
        requestMapTable = null;
        imageDecodeRequestMapTable = null;
        imageEvent = null;
        //[FEATURE_IFCC_START]//
        requestId = 0;
        //[FEATURE_IFCC_END]//
    }
}
