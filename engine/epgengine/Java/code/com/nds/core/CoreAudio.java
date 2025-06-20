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
 *  Task/Module Name    :  com.nds.core.CoreAudio object implementation
 *  File Name           :  CoreAudio.java
 *  Author              :  Steve Coul
 *  Originated          :  Steve Coul
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.7  $$Author:   amitavam  $$Date:   May 31 2006 20:38:30  $
 *
 ******************************************************************************/

package com.nds.core;

import java.io.*;

/**
 * Provides access to audio clip playback.
 * 
 * <p>
 * Audio clips are MPEG audio PES streams, using layer I or layer II encoding.
 * Only one audio clip can be active. If a clip is playing, and another started,
 * the current clip will be terminated. Once created, a <code>CoreAudio</code>
 * clip can be treated as a standard <code>java.applet.AudioClip</code>
 * instance.
 * </p>
 * 
 * <p>
 * The following application shows how to load and play an audio clip named
 * <code>open.mp2</code>.
 * </p>
 * 
 * <pre>
 * import java.awt.*;
 * import com.nds.core.*;
 * import java.io.IOException;
 * 
 * public class AudioClipExample extends CoreApp {
 * 	Graphics g = getOnScreenGraphicsArea(0, 0, 500, 150);
 * 	CoreAudio audioClip;
 * 
 * 	public void start() {
 * 		g.setColor(Color.white);
 * 		g.setFont(new Font(&quot;Star&quot;, Font.PLAIN, 24));
 * 		g.drawString(&quot;Press SELECT to play sound clip&quot;, 100, 50);
 * 
 * 		try {
 * 			audioClip = new CoreAudio(&quot;open.mp2&quot;);
 * 		} catch (IOException e) {
 * 			g.drawString(&quot;ERROR: Could not open sound clip&quot;, 100, 75);
 * 		}
 * 	}
 * 
 * 	public void stop() {
 * 	}
 * 
 * 	public boolean keyDown(Event ev, int code) {
 * 		switch (code) {
 * 		case STBEvent.SELECT:
 * 			if (audioClip.isReady()) {
 * 				audioClip.play();
 * 			}
 * 			break;
 * 
 * 		case STBEvent.CANCEL:
 * 			if (audioClip.isReady()) {
 *				audioClip.dispose();
 *			}
 * 			break;
 * 
 * 		default:
 * 			System.exit(0);
 * 			break;
 * 		}
 * 		return true;
 * 	}
 * }
 * </pre>
 */
public class CoreAudio implements java.applet.AudioClip {
	private CoreFile coreFile = null;

	private int dataHandle = 0;
	private int dataLength;
	private int audioPlayId = 0;

	private int playCount = 1;

	private boolean playOnLoad = false;

	private boolean failedToLoad = false;

	/* donot use, donot modify and donot delete these native function */
	/*
	 * these native function is kept to support compatibility for
	 * non-incremental fdrs built against vmengine 2.0.7A or earlier
	 */
	private static native void natPlayAudio(byte[] data, int dataLength);

	private static native void natStopAudio();

	/* donot use, donot modify and donot delete above native function */
	/*
	 * above native function is kept to support compatibility for
	 * non-incremental fdrs built against vmengine 2.0.7A or earlier
	 */

	private native void natPlayAudio_Ex(int audioType);

	private native void natStopAudio_Ex(int audioPlayId);

	private static native void natInstallAudioFileStatusListener(
			acl audioFileStatusListener);

	private static native void natUninstallAudioFileStatusListener();

	private native void nataudioFinalizer();

	/**
	 * Retrieve audio data from a CoreFile, and store it for later playback.
	 * Also set up a finalizer for this object, to clean up.
	 * 
	 * @param cf
	 *            CoreFile containing the data
	 * @param length
	 *            length of data in the CoreFile
	 * 
	 * @return handle to the audio data (which is actually a pointer cast to a
	 *         jint), or 0 if we couldn't get the data (or couldn't allocate
	 *         memory)
	 */
	private native int natGetData(CoreFile cf, int length);

	/**
	 * Free any existing audio data stored in this object. As the data is only
	 * ever loaded in the constructor, this ought never to happen -- but it's
	 * probably better to check to be sure, rather than risk a memory leak in
	 * the future if a separate open() method is added.
	 * 
	 * @param dataHandle
	 *            pointer to data to be removed
	 */
	private native void natFreeHandle(int dataHandle);

	private fsl listen = null;

	/** Audio is in MP1 format */
	public static final int MPEG1_PES = 0;

	/** Audio is in MP2 format */
	public static final int MPEG2_PES = 1;

	/** Audio is in PCM format */
	public static final int PCM_RAW_48KHZ_STEREO_16BIT_SIMSBF = 3; /*
																	 * numbering
																	 * needs to
																	 * match C
																	 * headers
																	 */

	/** Play in infinite loop */
	public static final int PLAY_INDEFINITELY = 0;

	/** Autodetect audio format (MP1 or MP2 only) */
	private static final int AUTODETECT_AUDIO = -1;

	/** Play audio in this format */
	private int audioType = AUTODETECT_AUDIO;

	/* Reference to native audio file status listener object. */
	private static acl natAudioFileStatusListener = null;

	/* Reference to the application audio file status listener. */
	private static AudioFileStatusListener audioFileStatusListener = null;

	/**
	 * Installs the listener that handles audio clip status change events.
	 * 
	 * @param ref
	 *            The listener that will handle the events
	 *            {@link com.nds.core.AudioFileStatusListener}
	 * 
	 */
	public static void installAudioFileStatusListener(
			AudioFileStatusListener ref) {
		if (natAudioFileStatusListener == null) {
			natAudioFileStatusListener = new acl();
			natInstallAudioFileStatusListener(natAudioFileStatusListener);
		}
		audioFileStatusListener = ref;
	}

	/**
	 * Uninstalls the listener that handles audio clip status change events.
	 * 
	 * @param ref
	 *            The listener that will handle the events
	 *            {@link com.nds.core.AudioFileStatusListener}
	 * 
	 */
	public static void uninstallAudioFileStatusListener() {
		natUninstallAudioFileStatusListener();
		natAudioFileStatusListener = null;
		audioFileStatusListener = null;
	}

	/* private class audio clip listener. */
	private static class acl {
		/* This method will be called when */
		public void audioFileStatusChanged(CoreAudio file, int status) {
			if (audioFileStatusListener != null) {
				audioFileStatusListener.audioFileStatusChanged(file,
						status);
			}
		}

		/*
		 * Empty constructor just to keep the magic event handling mechanism
		 * working - otherwise we cannot invoke the method above from native
		 */
		acl() {
			/* Default Constructor */
		}
	}

	private void notifyLoadingSuccess(int status) {
		if (audioFileStatusListener != null) {
			audioFileStatusListener.audioFileStatusChanged(this, status);
		}
	}

	class fsl implements FileListener {
		public void fileStateChanged(CoreFile file, int flags) {
			switch (flags) {
			case FILE_ACQUIRED:
				if (dataHandle != 0) {
					natFreeHandle(dataHandle);
				}
				dataLength = (int) coreFile.length();
				dataHandle = natGetData(coreFile, dataLength);
				failedToLoad = (dataHandle == 0);
				coreFile = null;
				notifyLoadingSuccess(audioFileStatusListener.FILE_ACQUIRED);
				break;

			case FILE_NOT_ACQUIRED:
				coreFile = null;
				failedToLoad = true;
				if (dataHandle != 0) {
					natFreeHandle(dataHandle);
				}
				dataHandle = 0;
				dataLength = 0;
				notifyLoadingSuccess(audioFileStatusListener.FILE_NOT_ACQUIRED);
				break;
			default:
				break;
			}

			/* CQ35194 WG : Always close the file object to free its data */
			try {
				file.close();
			} catch (IOException e) {
				e.printStackTrace();
			}
		}
	}

	/**
	 * Check to see if the file data for this audio clip is still being
	 * acquired.
	 * 
	 * @return <code>true</code> if the file load is still in progress,
	 *         otherwise <code>false</code>.
	 */
	public boolean isLoading() {
		return (coreFile != null);
	}

	/**
	 * Check to see if the file data for this audio clip is ready for playback.
	 * 
	 * @return <code>true</code> if the clip is ready, otherwise
	 *         <code>false</code>.
	 */
	public boolean isReady() {
		return (dataHandle != 0);
	}

	/**
	 * Check to see if the loading of file data for this audio clip has failed.
	 * 
	 * @return <code>true</code> if loading has failed or <code>false</code>
	 *         otherwise.
	 */
	public boolean loadFailed() {
		return failedToLoad;
	}

	/**
	 * Create an audio object.
	 * 
	 * @param base
	 *            The path of the audio clip file to open
	 * @param name
	 *            The name of the audio clip file to open
	 */
	public CoreAudio(String base, String name) throws IOException {
		playCount = 1;
		audioType = AUTODETECT_AUDIO;
		listen = new fsl();
		coreFile = new CoreFile(base, name, listen, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		if (coreFile == null) {
			failedToLoad = true;
		} else {
			coreFile.open();
		}
	}

	/**
	 * Create an audio object.
	 * 
	 * @param name
	 *            The name of the audio clip file to open
	 */
	public CoreAudio(String name) throws IOException {
		playCount = 1;
		audioType = AUTODETECT_AUDIO;
		listen = new fsl();
		coreFile = new CoreFile(name, listen, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		if (coreFile == null) {
			failedToLoad = true;
		} else {
			coreFile.open();
		}
	}

	/**
	 * Create an audio object with the given format.
	 * 
	 * @param base
	 *            The path of the audio clip file to open
	 * @param name
	 *            The name of the audio clip file to open
	 * @param format
	 *            Format of audio file ({@link #MPEG1_PES}, {@link #MPEG2_PES},
	 *            or {@link #PCM_RAW_48KHZ_STEREO_16BIT_SIMSBF} -- but note that
	 *            not all platforms support all these values)
	 */
	public CoreAudio(String base, String name, int format) throws IOException {
		playCount = 1;
		audioType = format;
		listen = new fsl();
		coreFile = new CoreFile(base, name, listen, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		if (coreFile == null) {
			failedToLoad = true;
		} else {
			coreFile.open();
		}
	}

	/**
	 * Create an audio object with the given format.
	 * 
	 * @param name
	 *            The name of the audio clip file to open
	 * @param format
	 *            Format of audio file ({@link #MPEG1_PES}, {@link #MPEG2_PES},
	 *            or {@link #PCM_RAW_48KHZ_STEREO_16BIT_SIMSBF} -- but note that
	 *            not all platforms support all these values)
	 */
	public CoreAudio(String name, int format) throws IOException {
		playCount = 1;
		audioType = format;
		listen = new fsl();
		coreFile = new CoreFile(name, listen, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		if (coreFile == null) {
			failedToLoad = true;
		} else {
			coreFile.open();
		}
	}

	/**
	 * Starts playing this audio clip. Each time this method is called, the clip
	 * is restarted from the beginning.
	 * <p>
	 * If the clip is still being loaded, it will begin on successful data
	 * acquisition.
	 * </p>
	 */
	public void play() {
		if (failedToLoad == false) {
			if (dataHandle != 0) {
				playCount = 1;
				natPlayAudio_Ex(audioType);
			} else {
				playOnLoad = true;
			}
		}
	}

	/**
	 * Starts playing this audio clip for the given play count. Each time this
	 * method is called, the clip is restarted from the beginning.
	 * <p>
	 * If the clip is still being loaded, it will begin on successful data
	 * acquisition.
	 * </p>
	 * <p>
	 * If play count is specified as PLAY_INDEFINITELY then the clip will be
	 * played indefinitely till stop is called.
	 * </p>
	 * <p>
	 * IllegalArgumentException is thrown if play count is negative value.
	 * </p>
	 */
	public void play(int playCount) throws IllegalArgumentException {
		if (playCount < PLAY_INDEFINITELY) {
			throw new IllegalArgumentException("");
		}

		if (failedToLoad == false) {
			if (dataHandle != 0) {
				this.playCount = playCount;
				natPlayAudio_Ex(audioType);
			} else {
				playOnLoad = true;
			}
		}
	}

	/**
	 * Stops playing this audio clip.
	 */
	public void stop() {
		natStopAudio_Ex(audioPlayId);
	}

	/**
	 * <p>
	 * The method <code>dispose</code> disposes the CoreAudio, so any internal
	 * memory associated with the CoreAudio will be freed immediately with out
	 * the intervention of garbage collector.
	 * </p>
	 * <p>
	 * Pre condition: None
	 * </p>
	 * <p>
	 * Post condition: All the references to the CoreAudio must be made null.
	 * This ensures that the disposed CoreAudio is not re-used.
	 * </p>
	 */
	public void dispose() {
		natFreeHandle(dataHandle);
	}

	protected void finalize() {
		nataudioFinalizer();
	}
}
