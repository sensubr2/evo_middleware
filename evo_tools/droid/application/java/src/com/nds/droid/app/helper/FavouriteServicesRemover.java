package com.nds.droid.app.helper;

import java.util.NoSuchElementException;

import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.user.FavouriteServiceList;
import com.nds.epg.user.FavouriteServiceListFilter;
import com.nds.epg.user.InvalidFilterException;
import com.nds.epg.user.SuperUser;
import com.nds.epg.user.UserManager;

/*
 * This helper class removes all favourite services. 
 */
public class FavouriteServicesRemover {

	public FavouriteServicesRemover() {

	}

	public boolean removeAllFavouriteServices()
			throws PersistentStoreException, InvalidParameterException,
			IllegalStateException, NoSuchElementException,
			InvalidFilterException {
		boolean status = false;
		int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
		/* list type should be Favourite or else list size will not be zero */
		FavouriteServiceList favServiceList = null;
		FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter
				.getFavouriteServiceListFilter();
		UserManager userManager = UserManager.getInstance();
		SuperUser superUser = null;

		TestLog.debug("Inside removeAllFavouriteServices helper");

		superUser = userManager.getSuperUser();
		favServiceFilter.setFilterType(favouriteListType);
		favServiceList = (FavouriteServiceList) superUser
				.getAllFavouriteServiceList(favServiceFilter);

		TestLog.debug("Favourite list size before removal:"
				+ favServiceList.size());

		if (favServiceList.size() > 0) {
			TestLog.debug("Removing all favourite services");
			favServiceList.removeAll();
			superUser.setFavouriteServiceList(favServiceList);
			superUser.commit();
			TestLog.debug("Favourite list size after removal:"
					+ favServiceList.size());
		}
		if (favServiceList.size() == 0) {/*
										 * only if favourite service list is
										 * zero, set the status to treu
										 */
			TestLog.debug("Favourite Service remover. status is true");
			status = true;
		} else {
			TestLog
					.debug("Favourite Service remover. status is false. size is not zero");
		}

		return status;
	}
}
