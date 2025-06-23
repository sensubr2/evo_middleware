package com.nds.epg.girgit;

import com.nds.buildconfig.BuildConfig;



/**
 * GirgitException is raised if application tries to get service reference
 * when update is not available.
 */
public class GirgitException extends Exception {

    /**
	 * Exception ID
	 */
    private int exceptionID;

    /**
	 * GirgitException raised when update is not available.
	 */
    public static final int NO_UPDATE_AVAILABLE = 1;    

    /**
	 * Constructs a GirgitException object
	 */
    public GirgitException() {
		super();
	}
    
    public GirgitException(final int exceptionId, final String message) {
        super(message);
		this.exceptionID = exceptionId;
	}

   	public GirgitException(final int exceptionId) {
		this.exceptionID = exceptionId;
	}

    /**
	 * Gets the Exception Id of the exception that was thrown
	 *
	 * @return int identifier
	 */
    public int getExceptionId() {
		return this.exceptionID;
	}

    /**
	 * Gets the error message of the id specified
	 *
	 * @param exceptionID
	 *            exception identifier
	 *
	 * @return String message
	 */
    public static String getMessage(final int exceptionID) {

		String ErrMsg = null;

		
		if (BuildConfig.IS_DEBUG_BUILD){
			switch (exceptionID) {
			case NO_UPDATE_AVAILABLE:
				ErrMsg = "NO_UPDATE_AVAILABLE";
				break;

			default:
				ErrMsg = "Incorrect Exception ID";
				break;
			}
		}

		return ErrMsg;
	}
    
}
