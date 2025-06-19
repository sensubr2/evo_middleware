package com.nds.core;


/**
 * <p>
 * <code>VideoOutputGroup</code> class provides API's to get the settings
 * for the Video Output, such as Aspect Ratio and Display Format.
 * </p>
 */
   
public class VideoOutputGroup
{
	/**
	* The picture format is set to HORIZONTAL EXPANSION mode 
	*/
	public static final int HORIZ_EXPANSION 	=0;
	/**
	*The picture format is set to PILLARBOX mode 
	*/
    public static final int PILLARBOX			=1;
	/**
	*The picture format is set to VERTICAL PANEL SCAN mode. Not supported for Fusion.
	*/
    public static final int VERT_PAN_SCAN		=2;
	/**
	*The picture format is set to HORIZONTAL COMPRESSION mode. Not supported for Fusion.
	*/
    public static final int HORIZ_COMPRESSION	=3;
	/**
	*The picture format is set toLETTERBOX mode 
	*/
    public static final int LETTERBOX			=4;
	/**
	*The picture format is set to HORIZONTAL PANEL SCAN mode 
	*/
    public static final int HORIZ_PAN_SCAN		=5;
	
	/**
	*The Aspect Ratio is set to 4:3 mode 
	*/
	public static final int TV_4_3    	 	= 0;
    /**
    	* The Aspect Ratio is set to 16:9 mode
    	*/
    public static final int TV_16_9   		 = 1;
    /**
    	*The Aspect Ratio is set to TV_ALL_RATIOS mode. Not supported for Fusion.
    	*/
    public static final int TV_ALL_RATIOS    = 2;

	/**
	* The private class instance based on singleton class design pattern.
	*/
	private static VideoOutputGroup instance = null;
	private int currentAspectRatio = -1;
	private int currentDisplayFormat = -1;
	
	/**
	* Method to get the VideoOutputGroup instance.
	* 
	* @return VideoOutputGroup
	*				Returns the VideoOutputGroup instance
	*/
	public static VideoOutputGroup getInstance() {
	if (instance == null) {
		instance = new VideoOutputGroup();
			}
	return instance;
		}
	private VideoOutputGroup()
	{
	}
	/**
	 * Gets the currently set Video Aspect Ratio
	 * 
	 * @return aspect_ratio
	 * 			Gets an integer value indicating the aspect ratio for video output.
	 * 			Aspect ratio can be one of TV_* values.
	 *
	 * @throws NoInformationException if aspect ratio information could not be retrieved				
	 */		

	public int getCurrentAspectRatio() throws NoInformationException{
		currentAspectRatio = natGetCurrentAspectRatio();
		if(currentAspectRatio == -1)
		{
			throw new NoInformationException();
		}
		return currentAspectRatio;
	}
	/**
	 * Gets the currently set Video Display Format.
	 * 
	 * @return display_format
	 *			Gets an integer value indicating the display format for video output.
	 * 			
	 * @throws NoInformationException if display format information could not be retrieved
	 */		
	
	public int getCurrentDisplayFormat() throws NoInformationException{
		currentDisplayFormat = natGetCurrentDisplayFormat();
		if(currentDisplayFormat == -1)
		{
			throw new NoInformationException();
		}
		return currentDisplayFormat;
	}

	private native int natGetCurrentAspectRatio();
	private native int natGetCurrentDisplayFormat();


}


