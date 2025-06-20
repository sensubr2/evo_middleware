/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.epg.user
 *  File Name           :  WishList.java
 *  Author              :  SunilKumar R
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.user;

import com.nds.core.util.List;
import com.nds.epg.appbase.Locator;

/**
 * <code>WishList </code> interface is used to maintain the List of
 * <code>WishListItem</code> that are wished by an user where
 * <code>WishListItem</code> is a list of {@link Locator}.
 * <code> WishList </code> provides the operations like: <br>
 * <ol>
 * <li>Adding a new Locator to the existing WishList.</li>
 * <li>Removing all WishListItem from the list.</li>
 * <li>Removing specific WishListItem from list.</li>
 * </ol>
 * 
 * <p>
 * <code>WishList</code> is associated with each user and hence to get the
 * WishList, Application shall first get the {@link UserList}.
 * </p>
 * 
 * <p>
 * After getting the <code>UserList</code>, application shall follow the below
 * steps: <br>
 * 
 * <ol>
 * <li>Application shall call {@link User#getWishList()}.</li>
 * <li>Once <code>WishList</code> is available, application can iterate through
 * the list, can add or remove any entry from the list using
 * {@link #add(Object)}/{@link #add(int, Object)}/{@link #remove(int)}/
 * {@link #remove(Object)}/{@link #removeAll()} calls.</li>
 * <li>On adding/removing the contents to the <code>WishList</code>, application
 * has to call {@link User#commit()} to persist the list contents.</li>
 * </ol>
 * </p>
 * 
 * <p>
 * <B>Code Snippet:</B>
 * 
 * <pre>
 * // UserManager userManager = UserManager.getInstance();
 * //
 * // try {
 * //	UserListImpl UserList = (UserListImpl)userManager.getUserList();
 * // } catch (PersistentStoreException e) {
 * //	e.printStackTrace();
 * // }
 * // User user = (User)UserList.elementAt(0);
 * // try {
 * //	WishList wishList = user.getWishList();
 * // } catch (WishListException e) {
 * //	e.printStackTrace();
 * // }
 * // From GlobalSearchResultList get the SearchResultItem and from SearchResultItem get the EventLocator
 * // Locator EventLoc =  (Locator) ((IPEvent)searchResultItem.getContent()).getEventLocator();
 * // WishListItem wlItem = new WishListItemImpl(EventLoc);
 * // boolean isAdded = wishList.add(wlItem);
 * // try {
 * // 	user.setWishList(wishList);
 * // 	user.commit();
 * // } catch (NullPointerException e) {
 * // 	e.printStackTrace();
 * // } catch (InvalidParameterException e) {
 * // 	e.printStackTrace();
 * // } catch (PersistentStoreException e) {
 * // 	e.printStackTrace();
 * // }
 * // similarly user can remove the wishListItems from WishList or removeAll the wishListItems from WishList.
 * // On doing any changes in WishList, commit method has to be called.
 * </pre>
 * 
 * </p>
 */
public interface WishList extends List {

	/**
	 * Method to get the <code>userId</code> of <code>User</code> associated with this
	 * <code>WishList</code> 
	 * 
	 * @return the userId.
	 */
	public int getUserId();
}