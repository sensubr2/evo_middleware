/****************************************************************************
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
 *  Task/Module Name    :  com.nds.core.AudioClipStatusChangeListener interface
 *  File Name           :  AudioClipStatusChangeListener.java
 *  Author              :  Amitava Mudi
 *  Originated          :  Amitava Mudi
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.1  $$Author:   vinodm  $$Date:   Aug 09 2006 18:06:38  $
 *
 ******************************************************************************/

package com.nds.core;

/**
 * <p>
 * Listener interface for handling changes in the loading status of an audio
 * clip. This interface must be installed using
 * {@link com.nds.core.CoreAudio#installAudioFileStatusListener}.
 * </p>
 * 
 * <pre>
 * 
 *  The following is a sample code that uses AudioFileStatusListener.
 * 
 * import java.awt.*;
 * import com.nds.core.*;
 * 
 * public class AudioClipExample extends CoreApp implements AudioFileStatusListener
 * {
 *     private Graphics g = getOnScreenGraphicsArea(0, 0, 500, 450);
 *     private CoreAudio audioClip = null;
 * 
 *     public void start()
 *     {
 *         g.setColor(Color.white);
 *         g.setFont(new Font("Star", Font.PLAIN, 24));
 *         g.drawString("This application Plays a sound clip.", 100, 100);
 * 
 *         try
 *         {
 *             CoreAudio.installAudioFileStatusListener(this);
 *             audioClip = new CoreAudio("open.mp2");
 * 
 *             System.out.println("No error: trying to load the sound clip.");
 *         }
 *         catch(Exception e)
 *         {
 *             System.out.println("ERROR: Could not open sound clip");
 *         }
 *     }
 * 
 *     public void stop(){}
 * 
 *     public void audioFileStatusChanged(CoreAudio audioClip, int status)
 *     {
 *         switch(status)
 *         {
 *         case AudioFileStatusListener.FILE_ACQUIRED:
 *             g.drawString("Loading successful.", 100, 150);
 *             g.drawString("Playing the audio clip.....", 100, 200);
 *             audioClip.play();
 *             break;
 *         case AudioFileStatusListener.FILE_NOT_ACQUIRED:
 *             g.drawString("Failed to load sound clip", 100, 150);
 *             break;
 *         case AudioFileStatusListener.PLAY_COMPLETED:
 *             g.drawString("Complete.", 355, 200);
 *             break;
 *         case AudioFileStatusListener.PLAY_STOPPED:
 *             g.drawString("Stopped.", 355, 200);
 *             break;
 *         }
 *     }
 * }
 * </pre>
 */
public interface AudioFileStatusListener {
	/** Acquired an audio file. */
	public static final int FILE_ACQUIRED = 0;

	/** Could not acquire audio file. */
	public static final int FILE_NOT_ACQUIRED = 1;

	/** Completed playing of an audio file. */
	public static final int PLAY_COMPLETED = 2;

	/**
	 * Stopped playing of an audio file. This will be sent whenever the audio
	 * file play stopped internally.
	 */
	public static final int PLAY_STOPPED = 3;

	/**
	 * Invoked when there is a change in status of the Audio File.
	 * 
	 * @param file
	 *            The CoreAudio object for which status changed.
	 * 
	 * @param status
	 *            The status of audio file loading. <br> {@link #FILE_ACQUIRED}
	 *            Audio file is acquired successfully.<br>
	 *            {@link #FILE_NOT_ACQUIRED} Failed to acquire audio file.<br>
	 *            {@link #PLAY_COMPLETED} The audio file played is completed.<br>
	 *            {@link #PLAY_STOPPED} The audio file played is stopped.
	 */
	public void audioFileStatusChanged(CoreAudio file, int status);
}
