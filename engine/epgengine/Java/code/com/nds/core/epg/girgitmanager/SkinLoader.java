package com.nds.core.epg.girgitmanager;

import java.net.URL;
import com.nds.epg.appbase.JNI;

/**
 * SkinLoader object used for DU,Theme,ODU udaptes.
 *
 */
public class SkinLoader extends GirgitLoader {

    private SkinLoaderStatusHandler skinLoaderStatusHandler = null;

    SkinLoader() {
        super();
        this.type = LOADER_TYPE_SKIN;
    }

    SkinLoader(final int loaderHandle) {
        super();
        this.type = LOADER_TYPE_SKIN;
        this.loaderHandle = loaderHandle;
    }

    /**
     * Constructor to create skin loader for ODU
     *
     * @param url path to acquire odu
     *
     * @throws GirgitException if unable to create skin loader
     */
    public SkinLoader(final URL url) throws GirgitException,IllegalArgumentException {
        super();
        String urlPath = "";

        this.type = LOADER_TYPE_SKIN;

        if(url != null)
        {
            int ret = JNI.ERROR;
            urlPath = url.toExternalForm();

//[FEATURE_GIRGIT_MANAGER_START]//
            ret = natGetODUSkinLoader(this,urlPath);
//[FEATURE_GIRGIT_MANAGER_END]//

            if( ret != JNI.OK)
            {
                throw new GirgitException(GirgitException.GET_LOADER_FAILED);
            }
        }else
        {
            throw new IllegalArgumentException();
        }
    }

	private class SkinLoaderStatusHandler {

		private SkinLoaderStatusListener skinLoaderStatusListener;

		private SkinLoader sLoader;

		private boolean listenerRegistered = false;

		public void loaderStatusEvent(final int action,final int status) {
			final SkinLoaderEvent skinLoaderEvent = new SkinLoaderEvent(sLoader,action,status);
			skinLoaderStatusListener.notifySkinLoaderStatus(skinLoaderEvent);
		}

		/**
		 * Default constructor.
		 */
		public SkinLoaderStatusHandler(final SkinLoader loader,final SkinLoaderStatusListener listener) {
			sLoader = loader;
			skinLoaderStatusListener = listener;
		}

		/*
		 * Method to register SkinLoader Status Listener.
		 */
		private void registerLoaderStatusListener() {
			/* Add listener only once for this object. */
			if (listenerRegistered){
				return;
			}
			listenerRegistered = true;
//[FEATURE_GIRGIT_MANAGER_START]//
			natRegisterSkinLoaderStatusListener(this);
//[FEATURE_GIRGIT_MANAGER_END]//

		}

		/*
		 * Method to de-register SkinLoader Status Listener.
		 */
		private void deRegisterLoaderStatusListener() {
//[FEATURE_GIRGIT_MANAGER_START]//
			natDeregisterSkinLoaderStatusListener(this);
//[FEATURE_GIRGIT_MANAGER_END]//

			listenerRegistered = false;
		}
	}


    /**
     * Register to listen skin loader status notification.
     *
     * @param listener
     * @see com.nds.core.epg.girgitmanager.SkinLoaderStatusListener
     *
     *  @throws IllegalArgumentException
     *              throws if listener is Null or when try to register more than one listener
     */
    public void registerSkinLoaderStatusListener(final SkinLoaderStatusListener listener)
                                                                throws IllegalArgumentException {

        if ((listener == null) || (skinLoaderStatusHandler != null)) {
            throw new IllegalArgumentException("Null listener Object");
        }

        skinLoaderStatusHandler = new SkinLoaderStatusHandler(this,listener);
        skinLoaderStatusHandler.registerLoaderStatusListener();
    }

    /**
     * De-Register the listener for skin loader status.
     *
     * @param listener
     * @see com.nds.core.epg.girgitmanager.SkinLoaderStatusListener
     *
     *  @throws IllegalArgumentException
     *              throws if listener is Null
     */
    public void deRegisterSkinLoaderStatusListener(final SkinLoaderStatusListener listener)
                                                                throws IllegalArgumentException {

       if (listener == null) {
            throw new IllegalArgumentException("Null listener Object");
        }

        if (skinLoaderStatusHandler != null) {

            if (skinLoaderStatusHandler.skinLoaderStatusListener == listener) {

                skinLoaderStatusHandler.deRegisterLoaderStatusListener();
                skinLoaderStatusHandler = null;
            }
        }
    }

   /**
     * Finalize method.
     */
    protected void finalize() {
//[FEATURE_GIRGIT_MANAGER_START]//
    natSkinLoaderFinalizer();
//[FEATURE_GIRGIT_MANAGER_END]//
    }

//[FEATURE_GIRGIT_MANAGER_START]//
    private native void natRegisterSkinLoaderStatusListener(
            SkinLoaderStatusHandler handler);

    private static native void natDeregisterSkinLoaderStatusListener(
            SkinLoaderStatusHandler handler);

    /** natGetODUSkinLoader. */
    private static native int natGetODUSkinLoader(SkinLoader sLoader,String urlPath);

    /** NatSkinLoaderFinalizer. */
    private native void natSkinLoaderFinalizer();
//[FEATURE_GIRGIT_MANAGER_END]//
}

