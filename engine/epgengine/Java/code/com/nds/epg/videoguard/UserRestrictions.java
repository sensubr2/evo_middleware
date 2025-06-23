package com.nds.epg.videoguard;

/**
 * The <code>UserRestrictions</code> represents the various user restrictions
 * that can be overridden. Generally override is always temporary and could be
 * re-enabled under certain conditions like timeout.
 * 
 * @see com.nds.epg.videoguard.VideoGuardManager#overrideUserRestrictions(int)
 * 
 */
public interface UserRestrictions {
	/**
	 * Override Restrictions options - for overriding blocked services
	 */
	public static final int BLOCKED_SERVICE_MASK = 0x01;

	/**
	 * This mask overrides current Parental rating and spending limit user
	 * restrictions
	 */
	public static final int PARENTAL_SPENDING_LIMIT_MASK = 0x02;

	/**
	 * This mask overrides current Time based AV block restrictions
	 *  <b>NOTE:</b>
	 * Time based block is system based event , not the context based. 
	 * So it is not supported through Player context interface
	 * { @link  PlayerContext#overrideUserRestrictions(int)}
	 */
	public static final int TIME_BASED_BLOCK_MASK = 0x04;

}
