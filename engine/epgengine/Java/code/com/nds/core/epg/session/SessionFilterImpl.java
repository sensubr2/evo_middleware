//[FEATURE_IP_PDL_START]//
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
 *  Project Name        :  IP Progressive Download
 *  Task/Module Name    :  Session
 *  File Name           :  SessionFilterImpl.java
 *  Author              :  Jharana Vasavada
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sushovans  $$Date:   Nov 09 2005 13:46:30  $
 *
 ******************************************************************************/

package com.nds.core.epg.session;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.session.SessionFilter;
import com.nds.epg.session.SessionManager;

/**
 * <P>
 * The <CODE>SessionFilter</CODE> class represents the filtering criteria for
 * getting a list of sessions. This session filter can be used to get the list
 * of sessions based on some filtering criteria. The filtering criteria
 * supported are session type and sorting order.
 * </P>
 * <P>
 * An instance of session filter can be created using
 * {@link SessionFilter#getFilter()} or
 * {@link SessionFilter#getFilter(int, int)}. The session filter type can be set
 * using {@link SessionFilter#setSessionFilterType(int)}. The session sort order
 * can be set using {@link SessionFilter#setSessionSortOrder(int)}
 * </P>
 * <P>
 * An initialized (sesion filter type and sort order) SessionFilter can be used
 * to get a list of sessions using
 * {@link SessionManager#getSessionList(SessionFilter)}
 * </P>
 */
public class SessionFilterImpl extends SessionFilter {

	/**
	 * Session filter type.
	 */
	private int sessionFilterType;

	/**
	 * Session sort order.
	 */
	private int sessionSortOrder;

	/**
	 * Default Constructor.
	 * 
	 */
	public SessionFilterImpl() {
		sessionFilterType = SESSION_FILTER_TYPE_ALL_SESSIONS;
		sessionSortOrder = SESSION_SORT_NONE;
	}

	/**
	 * Constructor that takes the filter type and sort order.
	 * 
	 * @param filterType
	 *            - The filter type to be set for this session filter.
	 *            SESSION_FILTER_TYPE_ALL_SESSIONS,
	 *            SESSION_FILTER_TYPE_ACTIVE_SESSIONS,
	 *            SESSION_FILTER_TYPE_SUSPENDED_SESSIONS or
	 *            SESSION_FILTER_TYPE_REGULAR_SESSIONS.
	 * 
	 * @param sortOrder
	 *            - The sort order to be set for this session filter.
	 *            SESSION_SORT_NONE, SESSION_SORT_LIST_POSITION or
	 *            SESSION_SORT_ACTIVE_ON_TOP or
	 *            SESSION_SORT_ACTIVE_QUEUED_PAUSED_SUSPENDED.
	 * 
	 * @throws InvalidParameterException
	 *             if the values of filter type or sort order are invalid.
	 */
	public SessionFilterImpl(final int filterType, final int sortOrder)
			throws InvalidParameterException {
		if (filterType < SESSION_FILTER_TYPE_ALL_SESSIONS
				|| filterType > SESSION_FILTER_TYPE_REGULAR_SESSIONS) {
			throw new InvalidParameterException(0, "Invalid filter type value");
		}
		if (sortOrder < SESSION_SORT_NONE
				|| sortOrder > SESSION_SORT_ACTIVE_QUEUED_PAUSED_SUSPENDED) {
			throw new InvalidParameterException(0, "Invalid session sort order");
		}

		sessionFilterType = filterType;
		sessionSortOrder = sortOrder;
	}

	/**
	 * Set the session filter type. SESSION_FILTER_TYPE_ALL_SESSIONS,
	 * SESSION_FILTER_TYPE_ACTIVE_SESSIONS,
	 * SESSION_FILTER_TYPE_SUSPENDED_SESSIONS or
	 * SESSION_FILTER_TYPE_REGULAR_SESSIONS.
	 * 
	 * @param filterType
	 *            - The filter type to be set for this session filter.
	 *            SESSION_FILTER_TYPE_ALL_SESSIONS,
	 *            SESSION_FILTER_TYPE_ACTIVE_SESSIONS,
	 *            SESSION_FILTER_TYPE_SUSPENDED_SESSIONS or
	 *            SESSION_FILTER_TYPE_REGULAR_SESSIONS.
	 * 
	 * @throws InvalidParameterException
	 *             - if the filter type passed is invalid.
	 */
	public void setSessionFilterType(final int filterType)
			throws InvalidParameterException {
		if (filterType < SESSION_FILTER_TYPE_ALL_SESSIONS
				|| filterType > SESSION_FILTER_TYPE_REGULAR_SESSIONS) {
			throw new InvalidParameterException(0, "Invalid filter type value");
		}
		sessionFilterType = filterType;
	}

	/**
	 * Get the session filter type. SESSION_FILTER_TYPE_ALL_SESSIONS,
	 * SESSION_FILTER_TYPE_ACTIVE_SESSIONS,
	 * SESSION_FILTER_TYPE_SUSPENDED_SESSIONS or
	 * SESSION_FILTER_TYPE_REGULAR_SESSIONS.
	 * 
	 * @return int - session filter type of this filter.
	 *         SESSION_FILTER_TYPE_ALL_SESSIONS,
	 *         SESSION_FILTER_TYPE_ACTIVE_SESSIONS,
	 *         SESSION_FILTER_TYPE_SUSPENDED_SESSIONS or
	 *         SESSION_FILTER_TYPE_REGULAR_SESSIONS.
	 */
	public int getSessionFilterType() {
		return sessionFilterType;
	}

	/**
	 * Set the session sort order. SESSION_SORT_NONE, SESSION_SORT_LIST_POSITION,
	 * SESSION_SORT_ACTIVE_ON_TOP or SESSION_SORT_ACTIVE_QUEUED_PAUSED_SUSPENDED
	 * 
	 * @param sortOrder
	 *            - The sort order to be set for this session filter.
	 *            SESSION_SORT_NONE, SESSION_SORT_LIST_POSITION or
	 *            SESSION_SORT_ACTIVE_ON_TOP or
	 *            SESSION_SORT_ACTIVE_QUEUED_PAUSED_SUSPENDED
	 * 
	 * @throws InvalidParameterException
	 *             - if invalid sort order value is passed.
	 */
	public void setSessionSortOrder(final int sortOrder)
			throws InvalidParameterException {

		if (sortOrder < SESSION_SORT_NONE
				|| sortOrder > SESSION_SORT_ACTIVE_QUEUED_PAUSED_SUSPENDED) {
			throw new InvalidParameterException(0, "Invalid session sort order");
		}
		sessionSortOrder = sortOrder;
	}

	/**
	 * Get the session sort order. SESSION_SORT_NONE, SESSION_SORT_LIST_POSITION,
	 * SESSION_SORT_ACTIVE_ON_TOP, SESSION_SORT_ACTIVE_QUEUED_PAUSED_SUSPENDED.
	 * 
	 * @return int - sort order for this session filter. SESSION_SORT_NONE,
	 *         SESSION_SORT_LIST_POSITION or SESSION_SORT_ACTIVE_ON_TOP or
	 *         SESSION_SORT_ACTIVE_QUEUED_PAUSED_SUSPENDED.
	 */
	public int getSessionSortOrder() {
		return sessionSortOrder;
	}

}

//[FEATURE_IP_PDL_END]//
