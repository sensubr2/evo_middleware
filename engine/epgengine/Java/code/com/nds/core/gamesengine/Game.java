//[FEATURE_GAMESENGINE_START]//

package com.nds.core.gamesengine;

/**
 * Controls the single Game object and provides related functionality
 * 
 * @author joelj
 * 
 */
public final class Game {
	private static Game gameObject = null;
	private Runnable runnableObject = null;

	/**
	 * Listener object and associated functionality
	 * 
	 * @author joelj
	 * 
	 */
	private class GameListener {
		/**
		 * Runs the Runnable instance.
		 */
		private void StartGameLoop() {
			if (runnableObject != null) {
				runnableObject.run();
			}
		}

		protected GameListener() {
			/* Default Constructor */
		}
	}

	/**
	 * Native constructor for the game.
	 */
	private native void constructor();

	/**
	 * Used to set a listener for the game singleton.
	 * 
	 * @param GL
	 *            listener that the game instance uses.
	 */
	private native void natSetListener(GameListener GL);

	/**
	 * Starts the continuous game update loop. The game update loop consists of
	 * the following in the specified order:<br>
	 * 1. Run the functionality specified in the run function.<br>
	 * 2. Update the asynchronous animations.<br>
	 * 3. Run the asynchronous collision checks.<br>
	 * 4. Display all updated elements on screen.
	 */
	public native void start();

	/**
	 * Stops the continuous game update loop, if it is running. All the below
	 * operations gets stopped on calling this API:<br>
	 * 1. Run function functionality.<br>
	 * 2. Asynchronous animations updates.<br>
	 * 3. Asynchronous collision detection checks.<br>
	 * 4. Display all updated elements on screen.
	 */
	public native void stop();

	/**
	 * Can be used to synchronously force an additional game update. Calling
	 * this function will run the update for displaying on screen objects. It
	 * will not run the animation or collision update.
	 */
	public native void update();

	/**
	 * Used to set the frame per second (FPS) for execution. The frame rate that
	 * is set is converted into ticks that will be set to the system. Each tick
	 * is 10 ms. On conversion, there could be slight modification in frame rate
	 * due to loss in precision while converting to ticks. The default FPS is
	 * 25.
	 * 
	 * @param FPS
	 *            The frames per second at which the game should update
	 * @throws GamesEngineException
	 *             if native call fails.
	 */
	public native void setFPS(int FPS) throws GamesEngineException;

	/**
	 * Gets the frames per second.
	 * 
	 * @return the current FPS
	 * @throws GamesEngineException
	 *             if native call fails.
	 */
	public native int getFPS() throws GamesEngineException;

	/**
	 * Enables system logs for debugging
	 */
	// public native void enableLog();

	/**
	 * Disables system logs for debugging
	 */
	// public native void disableLog();

	/**
	 * The Game constructor
	 */
	private Game() {
		constructor();
	}

	/**
	 * Returns the game singleton object.
	 * 
	 * @return the game's singleton object
	 */
	public static Game getInstance() {
		if (gameObject == null) {
			gameObject = new Game();
		}
		return gameObject;
	}

	/**
	 * Sets the listener for the game object for it to run continuously. The
	 * run() of runnable interface will be called whenever the game is started
	 * using the start() function.
	 * 
	 * @param r
	 *            The runnable object that is set as the listener.
	 */
	public void setListener(Runnable r) {
		runnableObject = r;
		natSetListener(new GameListener());
	}
}

//[FEATURE_GAMESENGINE_END]//

