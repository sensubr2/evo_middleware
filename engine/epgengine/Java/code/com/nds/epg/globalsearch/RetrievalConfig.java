//[FEATURE_GLOBAL_SEARCH_START]//
/****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  RetrievalConfig.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

/**
 * <code>RetrievalConfig</code> provides an interface to the application to
 * specify the configuration required while retrieving the global search result
 * sets.<br>
 * Using <code>RetrievalConfig</code> EPG can retrieve the results in the
 * following possible modes:
 * <ol>
 * <li>EPG can retrieve the results from the last returned index with the
 * provided retrieval size using {@link #setSize(int)} and the direction to
 * retrieve from i.e. from current index, EPG can retrieve first/next/previous
 * page.</li>
 * <li>EPG can retrieve the results from the last returned index with the
 * provided retrieval size using {@link #setSize(int)} and the direction to
 * retrieve from i.e. from current index, EPG can retrieve first/next/previous
 * page after skipping some results using {@link #setSkipCount(int)} .</li>
 * </ol>
 * 
 * <p>
 * <strong>Sample usage of <i>RetrievalConfig</i> for handling scenario
 * 1</strong>
 * 
 * <pre>
 *     If EPG are presently at 8/100 page and user want to navigate to the next page,
 *     then EPG can provide RetrievalConfig as follows(Assuming page size as 10 and all
 *     results are available):
 *     
 *     //Creating the retrieval config object.
 *     RetrievalConfig retrievalConfig = new RetrievalConfig();
 *     
 *     //Setting the retrieval size as 10.
 *     retrievalConfig.setSize(10);
 *     
 *     //Setting the values in the created retrieval config object.
 *     retrievalConfig.setDirection(RetrievalDirection.NEXT_PAGE);
 *     
 *     //Retrieve the results now.
 *     gsProvider.retrievePage(retrievalConfig);
 * </pre>
 * 
 * </p>
 * 
 * <p>
 * <strong>Sample usage of <i>RetrievalConfig</i> for handling scenario
 * 2</strong>
 * 
 * <pre>
 *     If EPG are presently at 8/100 page and user want to navigate to the last page,
 *     then EPG can provide RetrievalConfig as follows(Assuming page size as 10 and all
 *     results are available):
 *     
 *     //Creating the retrieval config object.
 *     RetrievalConfig retrievalConfig = new RetrievalConfig();
 *     
 *     //Setting the retrieval size as 10.
 *     retrievalConfig.setSize(10);
 *     
 *     //Setting the values in the created retrieval config object.
 *     retrievalConfig.setDirection(RetrievalDirection.NEXT_PAGE);
 *     retrievalConfig.setSkipCount(810);
 *     
 *     //Retrieve the results now.
 *     gsProvider.retrievePage(retrievalConfig);
 * </pre>
 * 
 * </p>
 * 
 * <p>
 * <strong>Sample usage of <i>RetrievalConfig</i> for handling scenario 2 with
 * retrieval in backward direction</strong>
 * 
 * <pre>
 *     If EPG are presently at 8/100 page and user want to navigate to the 5th page,
 *     then EPG can provide RetrievalConfig as follows(Assuming page size as 10 and all
 *     results are available):
 *     
 *     //Creating the retrieval config object.
 *     RetrievalConfig retrievalConfig = new RetrievalConfig();
 *     
 *     //Setting the retrieval size as 10.
 *     retrievalConfig.setSize(10);
 *     
 *     //Setting the values in the created retrieval config object.
 *     retrievalConfig.setDirection(RetrievalDirection.PREVIOUS_PAGE);
 *     //As the current page index which is maintained is 71(start of current page),
 *     //hence items to be skipped are 20 (70 - 50)
 *     retrievalConfig.setSkipCount(-20);
 *     
 *     //Retrieve the results now.
 *     gsProvider.retrievePage(retrievalConfig);
 * </pre>
 * 
 * </p>
 * 
 * @see GlobalSearchProvider
 * @see RetrievalDirection
 */
public class RetrievalConfig {

	/**
	 * Constant to indicate the default retrieval size.
	 */
	public static final int DEFAULT_RETRIEVAL_SIZE = 6;

	/*
	 * Member to hold the skip count.
	 */
	private int skipCount;

	/*
	 * Member to hold the retrieval direction i.e. in which direction to
	 * retrieve the results from.
	 */
	private int retrievalDirection;

	/*
	 * Retrieval size
	 */
	private int retrievalSize;

	/**
	 * Instantiates a new retrieval config object.
	 */
	public RetrievalConfig() {
		skipCount = 0;
		retrievalDirection = RetrievalDirection.FIRST_PAGE;
		retrievalSize = DEFAULT_RETRIEVAL_SIZE;
	}

	/**
	 * Method to set the skip count.
	 * 
	 * <p>
	 * <code>skipCount</code> will be applied on the index of last returned
	 * elements i.e. if current index is 8 and skip count is 10, then the
	 * results will be returned from 8 + 10 i.e. 18th index.
	 * </p>
	 * 
	 * <p>
	 * <strong>NOTE:</strong> Maximum value of <code>skipCount</code> varies
	 * across projects and hence is a configurable value. If application sets a
	 * value greater than the configured value,
	 * {@link GlobalSearchProvider#retrievePage(RetrievalConfig)} will result in
	 * failure and appropriate exception will be thrown.
	 * </p>
	 * 
	 * @param skipCount
	 *            the skip count to set
	 */
	public void setSkipCount(int skipCount) {
		this.skipCount = skipCount;
	}

	/**
	 * Method to set the retrieval direction.
	 *
	 * @param retrievalDirection
	 *            Direction values should be any from
	 *            {@link RetrievalDirection#NEXT_PAGE} or
	 *            {@link RetrievalDirection#PREVIOUS_PAGE} or
	 *            {@link RetrievalDirection#FIRST_PAGE} or
	 *            {@link RetrievalDirection#JUMP_LOCATOR_PAGE}
	 *
	 *            <p>
	 *            <B>NOTE:</B> {@link RetrievalDirection#JUMP_LOCATOR_PAGE}
	 *            should be set only when
	 *            {@link GlobalSearchFilter#setJumpLocator} is set during
	 *            search.And also currently this is supported only when EMD and
	 *            PPVR is on.
	 *            </p>
	 * 
	 * @throws IllegalArgumentException
	 *             If retrieval direction is not valid.
	 */
	public void setDirection(int retrievalDirection)
			throws IllegalArgumentException {
		if ((retrievalDirection < RetrievalDirection.FIRST_PAGE)
				|| (retrievalDirection > RetrievalDirection.JUMP_LOCATOR_PAGE)) {
			throw new IllegalArgumentException();
		}

		this.retrievalDirection = retrievalDirection;
	}

	/**
	 * Method to set the retrieval size i.e. by setting this method application
	 * indicate that these many results required to be retrieved from the STB
	 * cache.
	 * 
	 * <p>
	 * <strong>Note:</strong> By default retrieval size would be
	 * {@link #DEFAULT_RETRIEVAL_SIZE} if application doesn't call this method.
	 * </p>
	 * 
	 * @param retrievalSize
	 *            the number of results to be retrieved.
	 * 
	 * @throws IllegalArgumentException
	 *             if passed page size is less than or equal to 0.
	 */
	public void setSize(int retrievalSize) throws IllegalArgumentException {
		if (retrievalSize <= 0) {
			throw new IllegalArgumentException();
		}

		this.retrievalSize = retrievalSize;
	}

	/**
	 * Method to get the skip count.
	 * 
	 * @return the skipCount
	 */
	public int getSkipCount() {
		return skipCount;
	}

	/**
	 * Method to get the retrieval direction.
	 * 
	 * @return the retrievalDirection
	 */
	public int getDirection() {
		return retrievalDirection;
	}

	/**
	 * Method to return retrieval size currently set using {@link #setSize(int)}
	 * method.
	 * 
	 * @return the current page size.
	 */
	public int getSize() {
		return this.retrievalSize;
	}
}
//[FEATURE_GLOBAL_SEARCH_END]//
