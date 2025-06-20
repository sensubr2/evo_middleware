//[FEATURE_IP_PDL_START]//
package com.nds.core.epg.session;

import java.util.NoSuchElementException;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.session.Session;
import com.nds.epg.session.SessionException;
import com.nds.epg.session.SessionFilter;
import com.nds.epg.session.SessionList;

/**
 * <P>
 * The <CODE>SessionList</CODE> class represents the List that would be made
 * after filtering the sessions through SessionFilter
 * 
 * </P>
 */

public class SessionListImpl extends ListIteratorImpl implements SessionList {

	/**
	 * Constructor.
	 * 
	 * @param sessionFilter
	 */
	public SessionListImpl(final SessionFilter sessionFilter)
			throws InvalidParameterException, SessionException {

		if (sessionFilter == null) {
			throw new InvalidParameterException(0,
					"Session Filter cannot be null");
		}
		final int size = natCreateSessionList(sessionFilter);
		int isListCreated = size;

		if (size > 0) {
			for (int i = 0; i < size; i++) {
				this.add(new Integer(0));
			}
			isListCreated = natGetSessionList(sessionFilter, super.elementData,
					0, size);
			this.setCurrentIndex(0);
		}

		natDestroySessionList(sessionFilter);

		if (isListCreated < JNI.OK) {
			throw new SessionException(
					SessionException.UNABLE_TO_CREATE_SESSION_LIST);
		}
	}

	public Object previous() throws NoSuchElementException {
		return getSession(((Integer) super.previous()).intValue());
	}

	public Object next() throws NoSuchElementException {
		return getSession(((Integer) super.next()).intValue());
	}

	public Object elementAt(final int idx) throws NoSuchElementException {
		return getSession(((Integer) super.elementAt(idx)).intValue());
	}

	public Object getCurrentElement() throws NoSuchElementException {
		return getSession(((Integer) super.getCurrentElement()).intValue());
	}

	/**
	 * Get the session object from the list, at the specified index.
	 * 
	 * @param index
	 * @return
	 * @throws NoSuchElementException
	 */
	private Session getSession(final int index) throws NoSuchElementException {
		Session session = null;

		try {
			session = new SessionImpl(index);
		} catch (InvalidParameterException e) {
			throw new NoSuchElementException();
		}
		return session;
	}

	private static native int natCreateSessionList(SessionFilter sessionFilter);

	private static native int natGetSessionList(SessionFilter filter,
			Object[] objArray, int start, int length);

	private static native int natDestroySessionList(SessionFilter filter);

}
//[FEATURE_IP_PDL_END]//
