package com.nds.core.epg.girgitmanager;


/**
 * ThemeCatalogLoader to fetch theme catalog
 *
 */
public class ThemeCatalogLoader extends GirgitLoader {

    public static final boolean featureEnabled = true;

    private ThemeCatalogLoaderStatusHandler themeCatalogLoaderStatusHandler = null;

    /**
     * Constructor to create theme catalog loader.Location to fetch theme catalog is
     * available with update manager.
     *
     * @throws GirgitException if unable to create theme catalog loader
     */
    public ThemeCatalogLoader() {
        super();
        this.type = LOADER_TYPE_THEME_CATALOG;
        this.loaderHandle = this.createHandle();
//[FEATURE_GIRGIT_MANAGER_START]//
        this.tunerRequired = natIsTunerRequiredForThemeCatalogFetch();
//[FEATURE_GIRGIT_MANAGER_END]//
    }

	private class ThemeCatalogLoaderStatusHandler {

		private ThemeCatalogLoaderStatusListener themeCatalogLoaderStatusListener;

		private ThemeCatalogLoader tLoader;

		private boolean listenerRegistered = false;

		public void loaderStatusEvent(final int action,final int loaderStatus,final int numOfThemes) {
			int status = UpdateManager.STATUS_FAILURE;
			ThemeCatalog catalog = null;

			if((loaderStatus != UpdateManager.STATUS_FAILURE) && (action == GirgitLoaderEvent.ACTION_LOAD)) {
				try {
					if(numOfThemes > 0) {
						catalog  = new ThemeCatalog(numOfThemes);
						status = loaderStatus;
					}
				} catch (GirgitException e) {}
			}else {
				status = loaderStatus;
			}

			final ThemeCatalogLoaderEvent themeCatalogLoaderEvent = new ThemeCatalogLoaderEvent(tLoader,action,status,catalog);
			themeCatalogLoaderStatusListener.notifyThemeCatalogLoaderStatus(themeCatalogLoaderEvent);
		}

		/**
		 * Default constructor.
		 */
		public ThemeCatalogLoaderStatusHandler(final ThemeCatalogLoader loader,
				final ThemeCatalogLoaderStatusListener listener) {
			tLoader = loader;
			themeCatalogLoaderStatusListener = listener;
		}

		/*
		 * Method to register ThemeCatalogLoader Status Listener.
		 */
		private void registerLoaderStatusListener() {
			/* Add listener only once for this object. */
			if (listenerRegistered){
				return;
				}
			listenerRegistered = true;
//[FEATURE_GIRGIT_MANAGER_START]//
			natRegisterThemeCatalogLoaderStatusListener(this);
//[FEATURE_GIRGIT_MANAGER_END]//

		}

		/*
		 * Method to de-register ThemeCatalogLoader Status Listener.
		 */
		private void deRegisterLoaderStatusListener() {
//[FEATURE_GIRGIT_MANAGER_START]//
			natDeregisterThemeCatalogLoaderStatusListener(this);
//[FEATURE_GIRGIT_MANAGER_END]//
			listenerRegistered = false;
		}
	}

    /**
     * Register to listen theme catalog loader status notification.
     *
     * @param listener
     * @see com.nds.core.epg.girgitmanager.ThemeCatalogLoaderStatusListener
     *
     *  @throws IllegalArgumentException
     *              throws if listener is Null or when try to register more than one listener
     */
    public void registerThemeCatalogLoaderStatusListener(final ThemeCatalogLoaderStatusListener listener)
                                                                                throws GirgitException {
        if ((listener == null) || (themeCatalogLoaderStatusHandler != null)) {
            throw new IllegalArgumentException("Null listener Object");
        }

        themeCatalogLoaderStatusHandler = new ThemeCatalogLoaderStatusHandler(this,listener);
        themeCatalogLoaderStatusHandler.registerLoaderStatusListener();
    }

    /**
     * De-Register the listener for theme catalog loader status.
     *
     * @param listener
     * @see com.nds.core.epg.girgitmanager.ThemeCatalogLoaderStatusListener
     *
     *  @throws IllegalArgumentException
     *              throws if listener is Null
     */
    public void deRegisterThemeCatalogLoaderStatusListener(final ThemeCatalogLoaderStatusListener listener)
                                                                                throws GirgitException {
        if (listener == null) {
            throw new IllegalArgumentException("Null listener Object");
        }

        if (themeCatalogLoaderStatusHandler != null) {

            if (themeCatalogLoaderStatusHandler.themeCatalogLoaderStatusListener == listener) {

                themeCatalogLoaderStatusHandler.deRegisterLoaderStatusListener();
                themeCatalogLoaderStatusHandler = null;
            }
        }
    }

    /**
     * Initiate load on a girgit entity
     *
     * @return status {@see com.nds.core.epg.girgitmanager.UpdateManager}
     *
     * @throws GirgitException if failed to initiate load on the current loader
     */
    public int load() throws GirgitException {

        final Integer status = new Integer(UpdateManager.STATUS_FAILURE);

//[FEATURE_GIRGIT_MANAGER_START]//
        natLoadThemeCatalog(this.loaderHandle,status);
//[FEATURE_GIRGIT_MANAGER_END]//

        if(status.intValue() == UpdateManager.STATUS_FAILURE)
        {
            throw new GirgitException(GirgitException.OPERATION_FAILED);
        }

        return status.intValue();
    }

     /**
     * Initiate unload on a girgit entity
     *
     * @return status {@see com.nds.core.epg.girgitmanager.UpdateManager}
     *
     * @throws GirgitException if failed to initiate unload on the current loader
     */
    public int unload() throws GirgitException {
        final Integer status = new Integer(UpdateManager.STATUS_FAILURE);
 
 //[FEATURE_GIRGIT_MANAGER_START]//
         natUnloadThemeCatalog(this.loaderHandle,status);
 //[FEATURE_GIRGIT_MANAGER_END]//
 
         if(status.intValue() == UpdateManager.STATUS_FAILURE)
         {
             throw new GirgitException(GirgitException.OPERATION_FAILED);
         }

         return status.intValue();
    }

    /** Finalize Method. */
    protected void finalize() {
//[FEATURE_GIRGIT_MANAGER_START]//
    natThemeCatalogLoaderFinalizer();
//[FEATURE_GIRGIT_MANAGER_END]//
    }

//[FEATURE_GIRGIT_MANAGER_START]//
    private native void natRegisterThemeCatalogLoaderStatusListener(
            ThemeCatalogLoaderStatusHandler handler);

    private static native void natDeregisterThemeCatalogLoaderStatusListener(
            ThemeCatalogLoaderStatusHandler handler);

    private static native boolean natIsTunerRequiredForThemeCatalogFetch();

    private static native void natLoadThemeCatalog(int loaderHandle,Integer status);

    private static native void natUnloadThemeCatalog(int loaderHandle,Integer status);
    
    /** natThemeCatalogLoaderFinalizer. */
    private native void natThemeCatalogLoaderFinalizer();
//[FEATURE_GIRGIT_MANAGER_END]//
}

