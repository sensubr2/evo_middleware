package com.nds.core.epg.girgitmanager;


/**
 * LanguagePackCatalogLoader to fetch Language Pack catalog
 *
 */
public class LanguagePackCatalogLoader extends GirgitLoader {

    public static final boolean featureEnabled = true;

    private LanguagePackCatalogLoaderStatusHandler languagePackCatalogLoaderStatusHandler = null;

    /**
     * Constructor to create LanguagePack catalog loader.Location to fetch LanguagePack catalog is
     * available with update manager.
     *
     * @throws GirgitException if unable to create LanguagePack catalog loader
     */
    public LanguagePackCatalogLoader() {
        super();
        this.type = LOADER_TYPE_LANGUAGE_PACK_CATALOG;
        this.loaderHandle = this.createHandle();
//[FEATURE_GIRGIT_MANAGER_START]//
        this.tunerRequired = natIsTunerRequiredForLanguagePackCatalogFetch();
//[FEATURE_GIRGIT_MANAGER_END]//
    }

	private class LanguagePackCatalogLoaderStatusHandler {

		private LanguagePackCatalogLoaderStatusListener languagePackCatalogLoaderStatusListener;

		private LanguagePackCatalogLoader lpLoader;

		private boolean listenerRegistered = false;

		public void loaderStatusEvent(final int action,final int loaderStatus,final int numOfLanguagePacks) {
			int status = UpdateManager.STATUS_FAILURE;
			LanguagePackCatalog catalog = null;

			if((loaderStatus != UpdateManager.STATUS_FAILURE) && (action == GirgitLoaderEvent.ACTION_LOAD)) {
				try {
					if(numOfLanguagePacks > 0) {
						catalog  = new LanguagePackCatalog(numOfLanguagePacks);
						status = loaderStatus;
					}
				} catch (GirgitException e) {}
			}else {
				status = loaderStatus;
			}

			final LanguagePackCatalogLoaderEvent languagePackCatalogLoaderEvent = new LanguagePackCatalogLoaderEvent(lpLoader,action,status,catalog);
			languagePackCatalogLoaderStatusListener.notifyLanguagePackCatalogLoaderStatus(languagePackCatalogLoaderEvent);
		}

		/**
		 * Default constructor.
		 */
		public LanguagePackCatalogLoaderStatusHandler(final LanguagePackCatalogLoader loader,
				final LanguagePackCatalogLoaderStatusListener listener) {
			lpLoader = loader;
			languagePackCatalogLoaderStatusListener = listener;
		}

		/*
		 * Method to register LanguagePackCatalogLoader Status Listener.
		 */
		private void registerLoaderStatusListener() {
			/* Add listener only once for this object. */
			if (listenerRegistered){
				return;
				}
			listenerRegistered = true;
//[FEATURE_GIRGIT_MANAGER_START]//
			natRegisterLanguagePackCatalogLoaderStatusListener(this);
//[FEATURE_GIRGIT_MANAGER_END]//

		}

		/*
		 * Method to de-register LanguagePackCatalogLoader Status Listener.
		 */
		private void deRegisterLoaderStatusListener() {
//[FEATURE_GIRGIT_MANAGER_START]//
			natDeregisterLanguagePackCatalogLoaderStatusListener(this);
//[FEATURE_GIRGIT_MANAGER_END]//
			listenerRegistered = false;
		}
	}

    /**
     * Register to listen LanguagePack catalog loader status notification.
     *
     * @param listener
     * @see com.nds.core.epg.girgitmanager.LanguagePackCatalogLoaderStatusListener
     *
     *  @throws IllegalArgumentException
     *              throws if listener is Null or when try to register more than one listener
     */
    public void registerLanguagePackCatalogLoaderStatusListener(final LanguagePackCatalogLoaderStatusListener listener)
                                                                                throws GirgitException {
        if ((listener == null) || (languagePackCatalogLoaderStatusHandler != null)) {
            throw new IllegalArgumentException("Null listener Object");
        }

        languagePackCatalogLoaderStatusHandler = new LanguagePackCatalogLoaderStatusHandler(this,listener);
        languagePackCatalogLoaderStatusHandler.registerLoaderStatusListener();
    }

    /**
     * De-Register the listener for LanguagePack catalog loader status.
     *
     * @param listener
     * @see com.nds.core.epg.girgitmanager.LanguagePackCatalogLoaderStatusListener
     *
     *  @throws IllegalArgumentException
     *              throws if listener is Null
     */
    public void deRegisterLanguagePackCatalogLoaderStatusListener(final LanguagePackCatalogLoaderStatusListener listener)
                                                                                throws GirgitException {
        if (listener == null) {
            throw new IllegalArgumentException("Null listener Object");
        }

        if (languagePackCatalogLoaderStatusHandler != null) {

            if (languagePackCatalogLoaderStatusHandler.languagePackCatalogLoaderStatusListener == listener) {

                languagePackCatalogLoaderStatusHandler.deRegisterLoaderStatusListener();
                languagePackCatalogLoaderStatusHandler = null;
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
        natLoadLanguagePackCatalog(this.loaderHandle,status);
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
         natUnloadLanguagePackCatalog(this.loaderHandle,status);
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
    natLanguagePackCatalogLoaderFinalizer();
//[FEATURE_GIRGIT_MANAGER_END]//
    }

//[FEATURE_GIRGIT_MANAGER_START]//
    private native void natRegisterLanguagePackCatalogLoaderStatusListener(
            LanguagePackCatalogLoaderStatusHandler handler);

    private static native void natDeregisterLanguagePackCatalogLoaderStatusListener(
            LanguagePackCatalogLoaderStatusHandler handler);

    private static native boolean natIsTunerRequiredForLanguagePackCatalogFetch();

    private static native void natLoadLanguagePackCatalog(int loaderHandle,Integer status);

    private static native void natUnloadLanguagePackCatalog(int loaderHandle,Integer status);

    /** natLanguagePackCatalogLoaderFinalizer. */
    private native void natLanguagePackCatalogLoaderFinalizer();
//[FEATURE_GIRGIT_MANAGER_END]//
}

