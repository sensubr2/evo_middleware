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
 *  File Name           :  SessionFilter.java
 *  Author              :  Jharana Vasavada
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sushovans  $$Date:   Nov 09 2005 13:46:30  $
 *
 ******************************************************************************/

package com.nds.epg.session;

import com.nds.core.epg.session.SessionFilterImpl;
import com.nds.epg.appbase.InvalidParameterException;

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
public abstract class SessionFilter {

	/**
	 * Session filter type: All sessions.
	 */
	public static final int SESSION_FILTER_TYPE_ALL_SESSIONS = 0x0001;

	/**
	 * Session filter type: Active downloading sessions.
	 */
	public static final int SESSION_FILTER_TYPE_ACTIVE_SESSIONS = 0x0002;

	/**
	 * Session filter type: Suspended sessions.
	 */
	public static final int SESSION_FILTER_TYPE_SUSPENDED_SESSIONS = 0x0003;

	/**
	 * Session filter type: Regular sessions - It filters out marketing, trailer
	 * & help videos.
	 */
	public static final int SESSION_FILTER_TYPE_REGULAR_SESSIONS = 0x0004;

	/**
	 * Session sort order: None.
	 */
	public static final int SESSION_SORT_NONE = 0x0000;

	/**
	 * Session sort order: Sort by list position.
	 */
	public static final int SESSION_SORT_LIST_POSITION = 0x0001;

	/**
	 * Session sort order: Sort by Active session on top.
	 */
	public static final int SESSION_SORT_ACTIVE_ON_TOP = 0x0002;

	/**
	 * Session sort order: Sort events in the order active, queued , paused
	 * and suspended.
	 */
	public static final int SESSION_SORT_ACTIVE_QUEUED_PAUSED_SUSPENDED = 0x0003;

	/**
	 * Get the instance of a Session Filter. This session filter can be used to
	 * get the list of sessions based on some filtering criteria. The filtering
	 * criteria supported are session type and sorting order. This API gives
	 * default filter with session type SESSION_FILTER_TYPE_ALL_SESSIONS and
	 * sort order SESSION_SORT_NONE. The user should set the filter type using
	 * {@link SessionFilter#setSessionFilterType(int)} and sort order using
	 * {@link SessionFilter#setSessionSortOrder(int)} as required. After setting
	 * the filter type and sort type, this filter can be used to get the session
	 * list using {@link SessionManager#getSessionList(SessionFilter)}.
	 * 
	 * @return SessionFilter - instance of session filter object with default
	 *         values of filter(session) type SESSION_FILTER_TYPE_ALL_SESSIONS
	 *         and sort order SESSION_SORT_NONE.
	 * 
	 * @see SessionManager#getSessionList(SessionFilter)
	 */
	public static SessionFilter getFilter() {
		return new SessionFilterImpl();
	}

	/**
	 * Get the instance of a Session Filter. This session filter can be used to
	 * get the list of sessions based on some filtering criteria. The filtering
	 * criteria supported are session type and sorting order. This API gives a
	 * filter with session type and sort order specified by its parameters. If
	 * required the user can later modify the filter type using
	 * {@link SessionFilter#setSessionFilterType(int)} and sort order using
	 * {@link SessionFilter#setSessionSortOrder(int)} as required. This filter
	 * can be used to get the session list using
	 * {@link SessionManager#getSessionList(SessionFilter)}.
	 * 
	 * @param sessionFilterType
	 *            - The filter type to be set for this session filter.
	 *            SESSION_FILTER_TYPE_ALL_SESSIONS,
	 *            SESSION_FILTER_TYPE_ACTIVE_SESSIONS,
	 *            SESSION_FILTER_TYPE_SUSPENDED_SESSIONS or
	 *            SESSION_FILTER_TYPE_REGULAR_SESSIONS.
	 * 
	 * @param sessionSortOrder
	 *            - The sort order to be set for this session filter.
	 *            SESSION_SORT_NONE, SESSION_SORT_LIST_POSITION or
	 *            SESSION_SORT_ACTIVE_ON_TOP or
	 *            SESSION_SORT_ACTIVE_QUEUED_PAUSED_SUSPENDED
	 *
	 * @return SessionFilter - instance of session filter object with values of
	 *         filter(session) type and sort order as specified by arguments.
	 * 
	 * @throws InvalidParameterException
	 *             - if the values of filter type or sort order are invalid.
	 * 
	 * @see SessionManager#getSessionList(SessionFilter)
	 */
	public static SessionFilter getFilter(int sessionFilterType,
			int sessionSortOrder) throws InvalidParameterException {
		return new SessionFilterImpl(sessionFilterType, sessionSortOrder);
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
	 *             - if the the filter type passed is invalid.
	 */
	public abstract void setSessionFilterType(int filterType)
			throws InvalidParameterException;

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
	public abstract int getSessionFilterType();

	/**
	 * Set the session sort order. SESSION_SORT_NONE, SESSION_SORT_LIST_POSITION
	 * or SESSION_SORT_ACTIVE_ON_TOP,SESSION_SORT_ACTIVE_QUEUED_PAUSED_SUSPENDED.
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
	public abstract void setSessionSortOrder(int sortOrder)
			throws InvalidParameterException;

	/**
	 * Get the session sort order. SESSION_SORT_NONE, SESSION_SORT_LIST_POSITION
	 * or SESSION_SORT_ACTIVE_ON_TOP, SESSION_SORT_ACTIVE_QUEUED_PAUSED_SUSPENDED.
	 * 
	 * @return int - sort order for this session filter. SESSION_SORT_NONE,
	 *         SESSION_SORT_LIST_POSITION or SESSION_SORT_ACTIVE_ON_TOP or
	 *         SESSION_SORT_ACTIVE_QUEUED_PAUSED_SUSPENDED.
	 */
	public abstract int getSessionSortOrder();

}

//[FEATURE_IP_PDL_END]//

