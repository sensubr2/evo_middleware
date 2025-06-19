package com.nds.core.epg.girgitmanager;

/**
 * HouseKeepingLoader object used for handling hpousekeeping activities{@link com.nds.core.epg.girgitmanager.HouseKeepingActivity}.
 *
 */
public class HouseKeepingLoader extends GirgitLoader{

	private HouseKeepingLoaderStatusHandler houseKeepingLoaderStatusHandler = null;

	private HouseKeepingActivity activity;

	HouseKeepingLoader() {
		super();
		this.type = LOADER_TYPE_HOUSE_KEEPING;
	}

	/**
	 * Constructor to create housekeeping loader.
	 *
	 * @param activity
	 * @see com.nds.core.epg.girgitmanager.HouseKeepingActivity
	 *
	 * @throws IllegalArgumentException if activity is null
	 */
	public HouseKeepingLoader(final HouseKeepingActivity activity) throws IllegalArgumentException {
		super();
		if(activity != null) {
			this.type 			= LOADER_TYPE_HOUSE_KEEPING;
			this.activity 		= activity;
			this.loaderHandle  	= this.createHandle();
//[FEATURE_GIRGIT_MANAGER_START]//
			this.tunerRequired 	= natIsTunerRequiredForActivity(this.activity);
//[FEATURE_GIRGIT_MANAGER_END]//

		}else {
			throw new IllegalArgumentException("");
		}
	}

	private class HouseKeepingLoaderStatusHandler {

		private HouseKeepingLoaderStatusListener houseKeepingLoaderStatusListener;

		private HouseKeepingLoader hLoader;

		private boolean listenerRegistered = false;

		public void loaderStatusEvent(final int status) {
			final HouseKeepingLoaderEvent houseKeepingLoaderEvent = new HouseKeepingLoaderEvent(hLoader,status);
			houseKeepingLoaderStatusListener.notifyHouseKeepingLoaderStatus(houseKeepingLoaderEvent);
		}

		/**
		 * Default constructor.
		 */
		public HouseKeepingLoaderStatusHandler(final HouseKeepingLoader loader,final HouseKeepingLoaderStatusListener listener) {
			hLoader = loader;
			houseKeepingLoaderStatusListener = listener;
		}

		/*
		 * Method to register SkinLoader Status Listener.
		 */
		private void registerLoaderStatusListener() {
			/* Add listener only once for this object. */
			if (listenerRegistered)
				return;
			listenerRegistered = true;
//[FEATURE_GIRGIT_MANAGER_START]//
			natRegisterHouseKeepingLoaderStatusListener(this);
//[FEATURE_GIRGIT_MANAGER_END]//
		}

		/*
		 * Method to de-register SkinLoader Status Listener.
		 */
		private void deRegisterLoaderStatusListener() {
//[FEATURE_GIRGIT_MANAGER_START]//
			natDeregisterHouseKeepingLoaderStatusListener(this);
//[FEATURE_GIRGIT_MANAGER_END]//

			listenerRegistered = false;
		}
	}

	/**
	 * Register to listen housekeeping loader status notification.
	 *
	 * @param listener
	 * @see com.nds.core.epg.girgitmanager.HouseKeepingLoaderStatusListener
	 *
	 *  @throws IllegalArgumentException
	 * 				throws if listener is Null or when try to register more than one listener
	 */
	public void registerHouseKeepingLoaderStatusListener(final HouseKeepingLoaderStatusListener listener)
																				throws GirgitException {
		if ((listener == null) || (houseKeepingLoaderStatusHandler != null)) {
			throw new IllegalArgumentException("Null listener Object");
		}

		houseKeepingLoaderStatusHandler = new HouseKeepingLoaderStatusHandler(this,listener);
		houseKeepingLoaderStatusHandler.registerLoaderStatusListener();
	}

	/**
	 * De-Register the listener for housekepping loader status.
	 *
	 * @param listener
	 * @see com.nds.core.epg.girgitmanager.HouseKeepingLoaderStatusListener
	 *
	 *  @throws IllegalArgumentException
	 * 				throws if listener is Null
	 */
	public void deRegisterHouseKeepingLoaderStatusListener(final HouseKeepingLoaderStatusListener listener)
																				throws GirgitException {
		if (listener == null) {
			throw new IllegalArgumentException("Null listener Object");
		}

		if (houseKeepingLoaderStatusHandler != null) {

			if (houseKeepingLoaderStatusHandler.houseKeepingLoaderStatusListener == listener) {

				houseKeepingLoaderStatusHandler.deRegisterLoaderStatusListener();
				houseKeepingLoaderStatusHandler = null;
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
		natHandleHouseKeepingActivity(this,status);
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
		throw new GirgitException(GirgitException.OPERATION_NOT_SUPPORTED);
	}

	/**
	 * Gets the HouseKeeping activity from the loader
	 *
	 * @return HouseKeepingActivity {link com.nds.core.epg.girgitmanager.HouseKeepingActivity}
	 */
	HouseKeepingActivity getHouseKeepingActivity() {
		return this.activity;
	}

//[FEATURE_GIRGIT_MANAGER_START]//
	private native void natRegisterHouseKeepingLoaderStatusListener(
			HouseKeepingLoaderStatusHandler handler);

	private static native void natDeregisterHouseKeepingLoaderStatusListener(
			HouseKeepingLoaderStatusHandler handler);

	private static native boolean natIsTunerRequiredForActivity(HouseKeepingActivity activity);

	private static native void natHandleHouseKeepingActivity(HouseKeepingLoader loader,Integer status);
//[FEATURE_GIRGIT_MANAGER_END]//
}

