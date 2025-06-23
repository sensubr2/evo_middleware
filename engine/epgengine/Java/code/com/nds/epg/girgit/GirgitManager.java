package com.nds.epg.girgit;
//[FEATURE_GIRGIT_1_0_START]//
import com.nds.core.epg.girgit.GirgitManagerImpl;
//[FEATURE_GIRGIT_1_0_END]//
import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * GirgitManager is the singleton class for getting
 * the DUcontrol,ADcontrol and Logocontrol instances.
 */
public abstract class GirgitManager {

     /**
	 * Private static instance of the GirgitManager.
	 */
    private static GirgitManager _Instance = null;

    public static final boolean featureEnabled = true;

    /**
     * Method returns Singleton GirgitManager handle for the application.
	 * Application can get DUcontrol,ADcontrol and Logocontrol
	 * objects using this.
	 *
	 * @return an Instance of the GirgitManagerr.
	 */
    public static GirgitManager getInstance() {
//[FEATURE_GIRGIT_1_0_START]//
		if(featureEnabled)
		{
			if (_Instance == null)
			{
				_Instance = new GirgitManagerImpl();
			}
			return _Instance;
		} else
//[FEATURE_GIRGIT_1_0_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_GIRGIT_1_0);			
		}
	}

    /**
	 * Method returns the DUcontrol object.
	 *
	 * @param
	 * @return a DUcontrol object.
	 * @throws 
	 */
    public abstract DuControl getDuControl() throws GirgitException;
     
	/**
  	 * Gets the ThemeInfo object from the persistent store
	 *
	 * @ return ThemeInfo object
	 *
	 * @throws PersistentStoreException
	 *			   if the object was unable to be retrieved from the persistent
	 *			   store
	 *
	 */
	public abstract ThemeInfo getThemeInfo() throws PersistentStoreException;
}

