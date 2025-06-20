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
 *  Task/Module Name    :  java.net.URL object implementation
 *  File Name           :  URL.java
 *  Author              :  Steve Coul
 *  Originated          :  Steve Coul
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.7  $$Author:   waglet  $$Date:   Sep 15 2005 16:39:36  $
 *   Modified by Shiv in order to support URL list for IP providing Info
 *
 ******************************************************************************/

package java.net;

/**
 * Class <code>URL</code> represents a Uniform Resource Locator, a pointer to
 * a "resource" on the World Wide Web.
 * 
 * <p>
 * Use the {@link com.nds.CoreFile()} class to load a web-page (rather than the
 * more usual J2SE URLConnection class).
 * </p>
 * 
 * A resource can be something as simple as a file or a directory, or it can be
 * a reference to a more complicated object, such as a query to a database or to
 * a search engine. More information on the types of URLs and their formats can
 * be found at: <blockquote>
 * 
 * <pre>
 *     http://www.ncsa.uiuc.edu/demoweb/url-primer.html
 * </pre>
 * 
 * </blockquote>
 * <p>
 * In general, a URL can be broken into several parts. The previous example of a
 * URL indicates that the protocol to use is <code>http</code> (HyperText
 * Transfer Protocol) and that the information resides on a host machine named
 * <code>www.ncsa.uiuc.edu</code>. The information on that host machine is
 * named <code>/demoweb/url-primer.html</code>. The exact meaning of this
 * name on the host machine is both protocol dependent and host dependent. The
 * information normally resides in a file, but it could be generated on the fly.
 * This component of the URL is called the <i>path</i> component.
 * <p>
 * A URL can optionally specify a "port", which is the port number to which the
 * TCP connection is made on the remote host machine. If the port is not
 * specified, the default port for the protocol is used instead. For example,
 * the default port for <code>http</code> is <code>80</code>. An
 * alternative port could be specified as: <blockquote>
 * 
 * <pre>
 *     http://www.ncsa.uiuc.edu:8080/demoweb/url-primer.html
 * </pre>
 * 
 * </blockquote>
 * <p>
 * A URL may have appended to it a "fragment", also known as a "ref" or a
 * "reference". The fragment is indicated by the sharp sign character "#"
 * followed by more characters. For example, <blockquote>
 * 
 * <pre>
 *     http://java.sun.com/index.html#chapter1
 * </pre>
 * 
 * </blockquote>
 * <p>
 * This fragment is not technically part of the URL. Rather, it indicates that
 * after the specified resource is retrieved, the application is specifically
 * interested in that part of the document that has the tag
 * <code>chapter1</code> attached to it. The meaning of a tag is resource
 * specific.
 * <p>
 * An application can also specify a "relative URL", which contains only enough
 * information to reach the resource relative to another URL. Relative URLs are
 * frequently used within HTML pages. For example, if the contents of the URL:
 * <blockquote>
 * 
 * <pre>
 *     http://java.sun.com/index.html
 * </pre>
 * 
 * </blockquote> contained within it the relative URL: <blockquote>
 * 
 * <pre>
 * FAQ.html
 * </pre>
 * 
 * </blockquote> it would be a shorthand for: <blockquote>
 * 
 * <pre>
 *     http://java.sun.com/FAQ.html
 * </pre>
 * 
 * </blockquote>
 * <p>
 * The relative URL need not specify all the components of a URL. If the
 * protocol, host name, or port number is missing, the value is inherited from
 * the fully specified URL. The file component must be specified. The optional
 * fragment is not inherited.
 * 
 * <h3>GENERAL DIFFERENCES</h3>
 * 
 * <p>
 * This class is heavily stripped and doesn't use URL factories
 * </p>
 * 
 * <h3>Interfaces not implemented</h3>
 * 
 * <li><code>java.io.Serializable</code></li>
 * 
 * <h3>SuperClasses not implemented</h3>
 * 
 * <p>
 * none
 * </p>
 * 
 * <h3>Local Methods not implemented</h3>
 * 
 * <p>
 * various
 * </p>
 * 
 * <h3>NDS Specific Methods Added</h3>
 * 
 * <p>
 * none
 * </p>
 * See the {@link com.nds.CoreFile()} class to load a web-page.
 * 
 */
public final class URL {
	private static boolean equalsIgnoreCase(String s1, String s2) {
		return (s2 != null) && (s2.length() == s1.length())
				&& s1.regionMatches(true, 0, s2, 0, s1.length());
	}

	private boolean isLetter(char c) {
		return Character.isLowerCase(c) | Character.isUpperCase(c);
	}

	private boolean isLetterOrDigit(char c) {
		return isLetter(c) | Character.isDigit(c);
	}

	/**
	 * The protocol to use (ftp, http, nntp, ... etc.) .
	 */
	private String protocol;

	/**
	 * The host name in which to connect to.
	 */
	private String host;

	/**
	 * The protocol port to connect to.
	 */
	private int port = -1;

	/**
	 * The specified file name on that host.
	 */
	private String file;

	/**
	 * The query part of this URL.
	 */
	private transient String query;

	/**
	 * The authority part of this URL.
	 */
	private String authority;

	/**
	 * The path part of this URL.
	 */
	private transient String path;

	/**
	 * The userinfo part of this URL.
	 */
	private transient String userInfo;

	/**
	 * # reference.
	 */
	private String ref;

	/**
	 * The URLStreamHandler for this URL.
	 */
	transient URLStreamHandler handler;

	/* Our hash code. */
	private int hashCode = -1;

	/**
	 * Creates a <code>URL</code> object from the specified
	 * <code>protocol</code>, <code>host</code>, <code>port</code>
	 * number, and <code>file</code>. Specifying a <code>port</code> number
	 * of <code>-1</code> indicates that the URL should use the default port
	 * for the protocol.
	 * <p>
	 * If this is the first URL object being created with the specified
	 * protocol, a <i>stream protocol handler</i> object, an instance of class
	 * <code>URLStreamHandler</code>, is created for that protocol:
	 * <ol>
	 * <blockquote>
	 * 
	 * <pre>
	 * java.protocol.handler.pkgs
	 * </pre>
	 * 
	 * </blockquote> If the value of that system property is not
	 * <code>null</code>, it is interpreted as a list of packages separated
	 * by a vertical slash character '<code>|</code>'. The constructor tries
	 * to load the class named: <blockquote>
	 * 
	 * <pre>
	 *         &lt;&lt;i&gt;package&lt;/i&gt;&gt;.&lt;&lt;i&gt;protocol&lt;/i&gt;&gt;.Handler
	 * </pre>
	 * 
	 * </blockquote> where &lt;<i>package</i>&gt; is replaced by the name of
	 * the package and &lt;<i>protocol</i>&gt; is replaced by the name of the
	 * protocol. If this class does not exist, or if the class exists but it is
	 * not a subclass of <code>URLStreamHandler</code>, then the next package
	 * in the list is tried.
	 * <li>If the previous step fails to find a protocol handler, then the
	 * constructor tries to load the class named: <blockquote>
	 * 
	 * <pre>
	 *         sun.net.www.protocol.&lt;&lt;i&gt;protocol&lt;/i&gt;&gt;.Handler
	 * </pre>
	 * 
	 * </blockquote> If this class does not exist, or if the class exists but it
	 * is not a subclass of <code>URLStreamHandler</code>, then a
	 * <code>MalformedURLException</code> is thrown.
	 * </ol>
	 * 
	 * @param protocol
	 *            the name of the protocol to use.
	 * @param host
	 *            the name of the host.
	 * @param port
	 *            the port number on the host.
	 * @param file
	 *            the file on the host
	 * @exception MalformedURLException
	 *                if an unknown protocol is specified.
	 * @see java.lang.System#getProperty(java.lang.String)
	 * @see java.net.URLStreamHandler
	 */
	public URL(String protocol, String host, int port, String file)
			throws MalformedURLException {
		this(protocol, host, port, file, null);
	}

	/**
	 * Creates a URL from the specified <code>protocol</code> name,
	 * <code>host</code> name, and <code>file</code> name. The default port
	 * for the specified protocol is used.
	 * <p>
	 * This method is equivalent to calling the four-argument constructor with
	 * the arguments being <code>protocol</code>, <code>host</code>,
	 * <code>-1</code>, and <code>file</code>.
	 * 
	 * @param protocol
	 *            the name of the protocol to use.
	 * @param host
	 *            the name of the host.
	 * @param file
	 *            the file on the host.
	 * @exception MalformedURLException
	 *                if an unknown protocol is specified.
	 * @see java.net.URL#URL(java.lang.String, java.lang.String, int,
	 *      java.lang.String)
	 */
	public URL(String protocol, String host, String file)
			throws MalformedURLException {
		this(protocol, host, -1, file);
	}

	/**
	 * Creates a <code>URL</code> object from the specified
	 * <code>protocol</code>, <code>host</code>, <code>port</code>
	 * number, <code>file</code>, and <code>handler</code>. Specifying a
	 * <code>port</code> number of <code>-1</code> indicates that the URL
	 * should use the default port for the protocol. Specifying a
	 * <code>handler</code> of <code>null</code> indicates that the URL
	 * should use a default stream handler for the protocol, as outlined for:
	 * java.net.URL#URL(java.lang.String, java.lang.String, int,
	 * java.lang.String)
	 * 
	 * @param protocol
	 *            the name of the protocol to use.
	 * @param host
	 *            the name of the host.
	 * @param port
	 *            the port number on the host.
	 * @param file
	 *            the file on the host
	 * @param handler
	 *            the stream handler for the URL.
	 * @exception MalformedURLException
	 *                if an unknown protocol is specified.
	 * @see java.lang.System#getProperty(java.lang.String)
	 * @see java.net.URLStreamHandler
	 */
	public URL(String protocol, String host, int port, String file,
			URLStreamHandler handler) throws MalformedURLException {
		this.protocol = protocol;
		this.host = host;
		int ind = file.indexOf('#');
		this.file = ind < 0 ? file : file.substring(0, ind);
		this.ref = ind < 0 ? null : file.substring(ind + 1);
		int q = file.lastIndexOf('?');
		if (q != -1) {
			query = file.substring(q + 1);
			path = file.substring(0, q);
		} else
			path = file;
		// Note: we don't do validation of the URL here. Too risky to change
		// right now, but worth considering for future reference. -br
		if (handler == null
				&& (handler = getURLStreamHandler(protocol)) == null) {
			throw new MalformedURLException("unknown protocol: " + protocol);
		}
		this.handler = handler;
		this.port = port;
		if (host != null && host.length() > 0) {
			authority = (port == -1) ? host : host + ":" + port;
		}

	}

	/**
	 * Creates a <code>URL</code> object from the <code>String</code>
	 * representation.
	 * <p>
	 * This constructor is equivalent to a call to the two-argument constructor
	 * with a <code>null</code> first argument.
	 * 
	 * @param spec
	 *            the <code>String</code> to parse as a URL.
	 * @exception MalformedURLException
	 *                If the string specifies an unknown protocol.
	 * @see java.net.URL#URL(java.net.URL, java.lang.String)
	 */
	public URL(String spec) throws MalformedURLException {
		this(null, spec);
	}

	/**
	 * Creates a URL by parsing the given spec within a specified context.
	 * 
	 * The new URL is created from the given context URL and the spec argument
	 * as described in RFC2396 &quot;Uniform Resource Identifiers : Generic
	 * Syntax&quot; : <blockquote>
	 * 
	 * <pre>
	 *          &lt;scheme&gt;://&lt;authority&gt;&lt;path&gt;?&lt;query&gt;#&lt;fragment&gt;
	 * </pre>
	 * 
	 * </blockquote> The reference is parsed into the scheme, authority, path,
	 * query and fragment parts. If the path component is empty and the scheme,
	 * authority, and query components are undefined, then the new URL is a
	 * reference to the current document. Otherwise the any fragment and query
	 * parts present in the spec are used in the new URL.
	 * 
	 * If the scheme component is defined in the given spec and does not match
	 * the scheme of the context, then the new URL is created as an absolute URL
	 * based on the spec alone. Otherwise the scheme component is inherited from
	 * the context URL.
	 * 
	 * If the authority component is present in the spec then the spec is
	 * treated as absolute and the spec authority and path will replace the
	 * context authority and path. If the authority component is absent in the
	 * spec then the authority of the new URL will be inherited from the
	 * context.
	 * 
	 * If the spec's path component begins with a slash character &quot;/&quot;
	 * then the path is treated as absolute and the spec path replaces the
	 * context path. Otherwise the path is treated as a relative path and is
	 * appended to the context path. The path is canonicalized through the
	 * removal of directory changes made by occurrences of &quot;..&quot; and
	 * &quot;.&quot;.
	 * 
	 * For a more detailed description of URL parsing, refer to RFC2396.
	 * 
	 * @param context
	 *            the context in which to parse the specification.
	 * @param spec
	 *            the <code>String</code> to parse as a URL.
	 * @exception MalformedURLException
	 *                if no protocol is specified, or an unknown protocol is
	 *                found.
	 * @see java.net.URL#URL(java.lang.String, java.lang.String, int,
	 *      java.lang.String)
	 * @see java.net.URLStreamHandler
	 * @see java.net.URLStreamHandler#parseURL(java.net.URL, java.lang.String,
	 *      int, int)
	 */
	public URL(URL context, String spec) throws MalformedURLException {
		this(context, spec, null);
	}

	/**
	 * Creates a URL by parsing the given spec with the specified handler within
	 * a specified context. If the handler is null, the parsing occurs as with
	 * the two argument constructor.
	 * 
	 * @param context
	 *            the context in which to parse the specification.
	 * @param spec
	 *            the <code>String</code> to parse as a URL.
	 * @param handler
	 *            the stream handler for the URL.
	 * @exception MalformedURLException
	 *                if no protocol is specified, or an unknown protocol is
	 *                found.
	 * @see java.net.URL#URL(java.lang.String, java.lang.String, int,
	 *      java.lang.String)
	 * @see java.net.URLStreamHandler
	 * @see java.net.URLStreamHandler#parseURL(java.net.URL, java.lang.String,
	 *      int, int)
	 */
	public URL(URL context, String spec, URLStreamHandler handler)
			throws MalformedURLException {

		/*
		 * special case :-( , if the spec is a flash absolute file name IE,
		 * file:/path drop the context. Otherwise we'll end up using the
		 * authority of the context, not the spec, and the final path will
		 * probably turn into a "windows" path.
		 */

		if (spec != null) {
			if (spec.length() > 6) {
				if (equalsIgnoreCase(spec.substring(0, 5), "file:")) {
					if (spec.charAt(6) != '/') {
						context = null;
					}
				}
			}
		}

		/* The "normal" constructor code follows ----- */

		String original = spec;
		int i, limit, c;
		int start = 0;
		String newProtocol = null;
		boolean aRef = false;

		try {
			limit = spec.length();

			while ((limit > 0) && (spec.charAt(limit - 1) <= ' ')) {
				limit--; // eliminate trailing whitespace
			}

			while ((start < limit) && (spec.charAt(start) <= ' ')) {
				start++; // eliminate leading whitespace
			}

			if (spec.regionMatches(true, start, "url:", 0, 4)) {
				start += 4;
			}

			if (start < spec.length() && spec.charAt(start) == '#') {
				aRef = true;
			}

			for (i = start; !aRef && (i < limit)
					&& ((c = spec.charAt(i)) != '/'); i++) {
				if (c == ':') {
					String s = spec.substring(start, i).toLowerCase();
					if (isValidProtocol(s)) {
						newProtocol = s;
						start = i + 1;
					}
					break;
				}
			}

			protocol = newProtocol;

			if ((context != null)
					&& ((newProtocol == null) || equalsIgnoreCase(newProtocol,
							context.protocol))) {
				if (handler == null) {
					handler = context.handler;
				}

				if (context.path != null && context.path.startsWith("/"))
					newProtocol = null;

				if (newProtocol == null) {
					protocol = context.protocol;
					authority = context.authority;
					userInfo = context.userInfo;
					host = context.host;
					port = context.port;
					file = context.file;
				}
			}

			if (protocol == null) {
				throw new MalformedURLException("no protocol: " + original);
			}

			if (handler == null
					&& (handler = getURLStreamHandler(protocol)) == null) {
				throw new MalformedURLException("unknown protocol: " + protocol);
			}

			this.handler = handler;

			i = spec.indexOf('#', start);

			if (i >= 0) {
				ref = spec.substring(i + 1, limit);
				limit = i;
			}

			handler.parseURL(this, spec, start, limit);

		} catch (MalformedURLException e) {
			throw e;
		} catch (Exception e) {
			throw new MalformedURLException(e.toString());
		}
	}

	/*
	 * Returns true if specified string is a valid protocol name.
	 */
	private boolean isValidProtocol(String protocol) {
		int len = protocol.length();
		if (len < 1)
			return false;
		char c = protocol.charAt(0);
		if (!isLetter(c))
			return false;
		for (int i = 1; i < len; i++) {
			c = protocol.charAt(i);
			if (!isLetterOrDigit(c) && c != '.' && c != '+' && c != '-') {
				return false;
			}
		}
		return true;
	}

	/**
	 * Sets the fields of the URL. This is not a public method so that only
	 * URLStreamHandlers can modify URL fields. URLs are otherwise constant.
	 * 
	 * @param protocol
	 *            the name of the protocol to use
	 * @param host
	 *            the name of the host
	 * @param port
	 *            the port number on the host
	 * @param file
	 *            the file on the host
	 * @param ref
	 *            the internal reference in the URL
	 */
	protected void set(String protocol, String host, int port, String file,
			String ref) {
		synchronized (this) {
			this.protocol = protocol;
			this.host = host;
			authority = port == -1 ? host : host + ":" + port;
			this.port = port;
			this.file = file;
			this.ref = ref;
			/*
			 * This is very important. We must recompute this after the URL has
			 * been changed.
			 */
			hashCode = -1;
			int q = file.lastIndexOf('?');
			if (q != -1) {
				query = file.substring(q + 1);
				path = file.substring(0, q);
			} else
				path = file;
		}
	}

	/**
	 * Sets the specified 8 fields of the URL. This is not a public method so
	 * that only URLStreamHandlers can modify URL fields. URLs are otherwise
	 * constant.
	 * 
	 * @param protocol
	 *            the name of the protocol to use
	 * @param host
	 *            the name of the host
	 * @param port
	 *            the port number on the host
	 * @param authority
	 *            the authority part for the url
	 * @param userInfo
	 *            the username and password
	 * @param path
	 *            the file on the host
	 * @param ref
	 *            the internal reference in the URL
	 * @param query
	 *            the query part of this URL
	 */
	protected void set(String protocol, String host, int port,
			String authority, String userInfo, String path, String query,
			String ref) {
		synchronized (this) {
			this.protocol = protocol;
			this.host = host;
			this.port = port;
			this.file = query == null ? path : path + "?" + query;
			this.userInfo = userInfo;
			this.path = path;
			this.ref = ref;
			/*
			 * This is very important. We must recompute this after the URL has
			 * been changed.
			 */
			hashCode = -1;
			this.query = query;
			this.authority = authority;
		}
	}

	/**
	 * Returns the query part of this <code>URL</code>.
	 * 
	 * @return the query part of this <code>URL</code>.
	 */
	public String getQuery() {
		return query;
	}

	/**
	 * Returns the path part of this <code>URL</code>.
	 * 
	 * @return the path part of this <code>URL</code>.
	 */
	public String getPath() {
		return path;
	}

	/**
	 * Returns the userInfo part of this <code>URL</code>.
	 * 
	 * @return the userInfo part of this <code>URL</code>.
	 */
	public String getUserInfo() {
		return userInfo;
	}

	/**
	 * Returns the authority part of this <code>URL</code>.
	 * 
	 * @return the authority part of this <code>URL</code>.
	 */
	public String getAuthority() {
		return authority;
	}

	/**
	 * Returns the port number of this <code>URL</code>. Returns -1 if the
	 * port is not set.
	 * 
	 * @return the port number
	 */
	public int getPort() {
		return port;
	}

	/**
	 * Returns the protocol name of this <code>URL</code>.
	 * 
	 * @return the protocol of this <code>URL</code>.
	 */
	public String getProtocol() {
		return protocol;
	}

	/**
	 * Returns the host name of this <code>URL</code>, if applicable.
	 * 
	 * @return the host name of this <code>URL</code>.
	 */
	public String getHost() {
		return host;
	}

	/**
	 * Returns the file name of this <code>URL</code>.
	 * 
	 * @return the file name of this <code>URL</code>.
	 */
	public String getFile() {
		return file;
	}

	/**
	 * Returns the anchor (also known as the "reference") of this
	 * <code>URL</code>.
	 * 
	 * @return the anchor (also known as the "reference") of this
	 *         <code>URL</code>.
	 */
	public String getRef() {
		return ref;
	}

	/**
	 * Compares two URLs. The result is <code>true</code> if and only if the
	 * argument is not <code>null</code> and is a <code>URL</code> object
	 * that represents the same <code>URL</code> as this object. Two URL
	 * objects are equal if they have the same protocol and reference the same
	 * host, the same port number on the host, and the same file and anchor on
	 * the host.
	 * 
	 * @param obj
	 *            the URL to compare against.
	 * @return <code>true</code> if the objects are the same;
	 *         <code>false</code> otherwise.
	 */
	public boolean equals(Object obj) {
		if (!(obj instanceof URL))
			return false;
		URL u2 = (URL) obj;

		return handler.equals(this, u2);
	}

	/**
	 * Creates an integer suitable for hash table indexing.
	 * 
	 * @return a hash code for this <code>URL</code>.
	 */
	public synchronized int hashCode() {
		if (hashCode != -1)
			return hashCode;

		hashCode = handler.hashCode(this);
		return hashCode;
	}

	/**
	 * Compares two URLs, excluding the "ref" fields. Returns <code>true</code>
	 * if this <code>URL</code> and the <code>other</code> argument both
	 * refer to the same resource. The two <code>URL</code>s might not both
	 * contain the same anchor.
	 * 
	 * @param other
	 *            the <code>URL</code> to compare against.
	 * @return <code>true</code> if they reference the same remote object;
	 *         <code>false</code> otherwise.
	 */
	public boolean sameFile(URL other) {
		return handler.sameFile(this, other);
	}

	/**
	 * Constructs a string representation of this <code>URL</code>. The
	 * string is created by calling the <code>toExternalForm</code> method of
	 * the stream protocol handler for this object.
	 * 
	 * @return a string representation of this object.
	 * @see java.net.URL#URL(java.lang.String, java.lang.String, int,
	 *      java.lang.String)
	 * @see java.net.URLStreamHandler#toExternalForm(java.net.URL)
	 */
	public String toString() {
		return toExternalForm();
	}

	/**
	 * Constructs a string representation of this <code>URL</code>. The
	 * string is created by calling the <code>toExternalForm</code> method of
	 * the stream protocol handler for this object.
	 * 
	 * @return a string representation of this object.
	 * @see java.net.URL#URL(java.lang.String, java.lang.String, int,
	 *      java.lang.String)
	 * @see java.net.URLStreamHandler#toExternalForm(java.net.URL)
	 */
	public String toExternalForm() {
		return handler.toExternalForm(this);
	}

	/**
	 * Returns the Stream Handler.
	 * 
	 * @param protocol
	 *            the protocol to use
	 */
	static URLStreamHandler getURLStreamHandler(String protocol) {
		if (equalsIgnoreCase(protocol, "file"))
			return new URLStreamHandler_FILE();
		if (equalsIgnoreCase(protocol, "dsmcc"))
			return new URLStreamHandler_DSMCC();
		if (equalsIgnoreCase(protocol, "http"))
			return new URLStreamHandler_HTTP();
		if (equalsIgnoreCase(protocol, "https"))
			return new URLStreamHandler_HTTPS();
		if (equalsIgnoreCase(protocol, "dvb"))
			return new URLStreamHandler_DVB();
		if (equalsIgnoreCase(protocol, "oqtp"))
			return new URLStreamHandler_OQTP();
		if (equalsIgnoreCase(protocol, "rtsp"))
			return new URLStreamHandler_RTSP();
		if (equalsIgnoreCase(protocol, "tftp"))
			return new URLStreamHandler_TFTP();
		if (equalsIgnoreCase(protocol, "archive"))
			return new URLStreamHandler_ARCHIVE();
		if (equalsIgnoreCase(protocol, "bfs"))
			return new URLStreamHandler_BFS();
		if (equalsIgnoreCase(protocol, "ffs"))
			return new URLStreamHandler_FFS();
		if (equalsIgnoreCase(protocol, "hdd"))
			return new URLStreamHandler_HDD();
		if (equalsIgnoreCase(protocol, "mhcarousel"))
			return new URLStreamHandler_MHCAROUSEL();
		if (equalsIgnoreCase(protocol, "linuxfs")) {
			return new URLStreamHandler_LINUXFS();
		}

		/* Here is an unknown protocol */
		return null;
	}
} 



class URLStreamHandler_FILE extends URLStreamHandler
{
    protected 
	String toExternalForm(URL u) 
	{
		StringBuffer result = new StringBuffer(u.getProtocol());
        result.append(":");

		if ( u.getAuthority() != null )
		{
			/* We don't actually have authority for file URLs, but a null Auth string
			   ( Ie file:///path/name ) means windows local not flash */
	        result.append("//");
		}

        if (u.getFile() != null) {
            result.append(u.getFile());
        }
		if (u.getRef() != null) {
			result.append("#");
            result.append(u.getRef());
		}
		return result.toString();
    }
}
class URLStreamHandler_MHCAROUSEL extends URLStreamHandler {
}

class URLStreamHandler_DSMCC extends URLStreamHandler
{
}

class URLStreamHandler_HTTP extends URLStreamHandler
{
}

class URLStreamHandler_HTTPS extends URLStreamHandler
{
}

class URLStreamHandler_DVB extends URLStreamHandler
{
}
class URLStreamHandler_OQTP extends URLStreamHandler
{
}
class URLStreamHandler_TFTP extends URLStreamHandler
{
}
class URLStreamHandler_RTSP extends URLStreamHandler
{
}
class URLStreamHandler_ARCHIVE extends URLStreamHandler
{
}
class URLStreamHandler_BFS extends URLStreamHandler
{
}
class URLStreamHandler_FFS extends URLStreamHandler
{
}
class URLStreamHandler_HDD extends URLStreamHandler
{
}
class URLStreamHandler_LINUXFS extends URLStreamHandler
{
	protected 
	String toExternalForm(URL u) 
	{
		StringBuffer result = new StringBuffer(u.getProtocol());
		result.append(":");

		if ( u.getAuthority() != null )
		{
			/* We don't actually have authority for file URLs, but a null Auth string
			   ( Ie file:///path/name ) means windows local not flash */
			result.append("//");
		}

		if (u.getFile() != null) {
			result.append(u.getFile());
		}
		if (u.getRef() != null) {
			result.append("#");
			result.append(u.getRef());
		}
		return result.toString();
	}
}



