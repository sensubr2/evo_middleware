//[FEATURE_GLOBAL_SEARCH_START]//
package com.nds.droid.app.helper.gsa;
/**
 * Exception class for Global search query builder.
 * @author Subrata Saha
 *
 */
public class GlobalSearchQueryBuilderException extends RuntimeException {

	private static final long serialVersionUID = 1L;

	private String message = null;

	public GlobalSearchQueryBuilderException(String message) {
		super(message);
		this.message = message;
	}

	public String toString() {
		return message;
	}

	public String getMessage() {
		return message;
	}
}
//[FEATURE_GLOBAL_SEARCH_END]//
