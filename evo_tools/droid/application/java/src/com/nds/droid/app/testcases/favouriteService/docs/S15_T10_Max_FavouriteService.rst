.. _s15_t10_max_favouriteservice:

S15_T10_Max_FavouriteService
============================

**Project Name:** Synamedia Core EPG Engine  
**Module Name:** favouriteService  
**Author:** kprathyusha  
**Test Case:** S15_T10_Max_FavouriteService  
**File:** S15_T10_Max_FavouriteService.java

Overview
--------

Support for multi-user favourites. This test case validates the maximum number of favourite services that can be added and managed for multiple users.

Objectives
----------

- To ensure each user can add, remove, and navigate favourite services up to the maximum allowed per user.
- To verify correct behavior when exceeding the maximum allowed favourites.
- To check restoration and navigation functionalities within the favourites list.

Test Steps
----------

1. **Initialization**  
   - Remove all favourite services.
   - Set up user manager, user list, service list, and client's configured max users/services.

2. **Add First Favourite**  
   - Add one favourite service for a user.
   - Validate it is set correctly.

3. **Remove First Favourite**  
   - Remove the first favourite service and validate the list.

4. **Add Up To Max Favourites**  
   - Add favourites up to the user's maximum.
   - Validate correct order and count.

5. **Overflow Favourite Addition**  
   - Attempt to add a favourite beyond the max allowed.
   - Verify excess addition is handled (failure or exception).

6. **Remove First Favourite When Multiple Present**  
   - Remove the first favourite when more than one is present.
   - Validate order and list integrity.

7. **Restore First Favourite**  
   - Restore a previously removed favourite to the user.

8. **Navigation In Favourites List**  
   - Check navigation through the user's favourites (next/previous item).

Expected Results
----------------

- All steps pass for each configured user.
- Overflow and restoration scenarios are properly managed.
- Favourites list navigation works as intended.

References
----------

- Classes: `UserManager`, `FavouriteServiceList`, `ServiceList`, `DVBService`, `FavouriteServicesRemover`, `ServiceSelector`, `CFGDataHelper`
- Methods: `SetFavouriteService`, `remove`, `commit`, `getFavouriteServiceList`, etc.

.. note:: Synamedia PROPRIETARY and CONFIDENTIAL. Unauthorized use/proliferation strictly prohibited.