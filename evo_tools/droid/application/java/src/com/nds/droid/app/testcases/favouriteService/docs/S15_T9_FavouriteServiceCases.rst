.. _s15_t9_favouriteservicecases:

S15_T9_FavouriteServiceCases
============================

Test Scope
----------

This test case focuses on verifying favourite service list behaviour for super user and non-super user scenarios, including duplicate entries and invalid filter operations. It covers:

*   Preventing duplicate entries in the favourite service list for super user.
*   Handling InvalidFilterException when setting a favourite service with LIST_TYPE_FAVOURITE_UNIQUE.
*   Handling InvalidFilterException when removing all services from a favourite service list with LIST_TYPE_FAVOURITE_UNIQUE.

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
   *   - **Scenario 1: Super User Prevents Duplicate Favourite Entry**
       -   - Retrieve super user.
           - Get service list for digital TV services.
           - Set a service as favourite for super user using LIST_TYPE_FAVOURITE.
           - Attempt to set the same service again as favourite.
       - Favourite service list size remains unchanged.
       - Verifies that duplicate entries are not added to the favourite service list for super user.
   *   - **Scenario 2: Super User Set Favourite with Unique Filter**
       -   - Retrieve super user.
           - Get service list for digital TV services.
           - Attempt to set a service as favourite using LIST_TYPE_FAVOURITE_UNIQUE.
       - InvalidFilterException is thrown.
       - Ensures that setting a favourite service with LIST_TYPE_FAVOURITE_UNIQUE is not allowed for super user.
   *   - **Scenario 3: Remove All Services with Unique Filter**
       -   - Retrieve non-super user.
           - Attempt to remove all services from favourite service list using LIST_TYPE_FAVOURITE_UNIQUE.
       - InvalidFilterException or NoSuchElementException is thrown.
       - Validates that removing all services from a favourite service list with LIST_TYPE_FAVOURITE_UNIQUE is not allowed.
   *   - **Uninitialization**
       -   - Release resources and reset state.
       -
       - Cleans up by releasing resources and ensuring the system is left in a stable state after the