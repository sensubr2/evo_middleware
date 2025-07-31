.. _s15_t6_favouriteservicecases:

S15_T6_FavouriteServiceCases
============================

Test Scope
----------

This test case focuses on verifying slot-based removal operations from favourite service lists for both super user and non-super user scenarios. It covers:

*   Removing a favourite service by slot number for super user using LIST_TYPE_FAVOURITE_UNIQUE.
*   Removing a favourite service by slot number for super user using LIST_TYPE_FAVOURITE.
*   Removing a favourite service by slot number for super user using LIST_TYPE_ALL.
*   Removing a favourite service by slot number for non-super user using LIST_TYPE_FAVOURITE.

Test Steps and Expected Results
-------------------------------

.. list-table::
   :widths: 10 20 20 50
   :header-rows: 1

   *   - Use Case
       - Steps
       - Expected Result
       - Description
   *   - **Initialization**
       -   - Remove all favourite services for all users.
       -
       - Ensures a clean test environment by clearing all favourite services before starting the test cases.
   *   - **TestCase 25: Super User Remove Favourite Service by Slot (Unique Filter)**
       -   - Retrieve super user.
           - Get service list for digital TV services.
           - Set service as favourite using LIST_TYPE_FAVOURITE.
           - Attempt to remove favourite service by slot using LIST_TYPE_FAVOURITE_UNIQUE.
       - InvalidFilterException is thrown.
       - Verifies that super user cannot remove favourite service by slot using LIST_TYPE_FAVOURITE_UNIQUE.
   *   - **TestCase 26: Super User Remove Favourite Service by Slot (Favourite Filter)**
       -   - Retrieve super user.
           - Get service list for digital TV services.
           - Set service as favourite using LIST_TYPE_FAVOURITE.
           - Remove favourite service by slot using LIST_TYPE_FAVOURITE.
       - Service is removed from favourite list.
       - Confirms that super user can remove favourite service by slot using LIST_TYPE_FAVOURITE.
   *   - **TestCase 27: Super User Remove Favourite Service by Slot (All Filter)**
       -   - Retrieve super user and a non-super user.
           - Get service list for digital TV services.
           - Set service as favourite for non-super user using LIST_TYPE_FAVOURITE.
           - Remove favourite service by slot for super user using LIST_TYPE_ALL.
       - Service is removed from favourite list for both users.
       - Validates that removing by slot using LIST_TYPE_ALL affects both super user and non-super user.
   *   - **TestCase 28: Non-Super User Remove Favourite Service by Slot (Favourite Filter)**
       -   - Retrieve non-super user.
           - Get service list for digital TV services.
           - Set service as favourite using LIST_TYPE_FAVOURITE.
           - Remove favourite service by slot using LIST_TYPE_FAVOURITE.
       - Service is removed from favourite list.
       - Ensures that non-super user can remove favourite service by slot using LIST_TYPE_FAVOURITE.
   *   - **Uninitialization**
       -   - Remove all favourite services for all users.
       -
       - Cleans up by removing all favourite services to restore the system to its