.. _s15_t3_favouriteservicecases:

S15_T3_FavouriteServiceCases
============================

Test Scope
----------

This test case focuses on verifying advanced favourite service list operations for both super user and non-super user scenarios. It covers:

*   Setting a favourite service in a slot for non-super user and handling InvalidFilterException.
*   Reordering favourite services for super user and non-super user.
*   Setting a favourite service for non-super user with LIST_TYPE_FAVOURITE_UNIQUE and handling InvalidFilterException.
*   Error handling for insufficient services.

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
   *   - **TestCase 11: Non-Super User Set Favourite Service in Slot**
       -   - Retrieve non-super user.
           - Get service list for digital TV services.
           - Set first service as favourite.
           - Attempt to set second service as favourite in a slot using LIST_TYPE_FAVOURITE.
       - InvalidFilterException is thrown.
       - Verifies that non-super user cannot set favourite service in a slot using LIST_TYPE_FAVOURITE.
   *   - **TestCase 12: Super User Reorder Favourite Services**
       -   - Retrieve super user.
           - Get service list for digital TV services.
           - Set three services as favourites.
           - Reorder favourite services by setting the first service in a different slot.
       - Favourite services are reordered as expected.
       - Confirms that super user can reorder favourite services using slot-based API.
   *   - **TestCase 13: Non-Super User Reorder Favourite Services**
       -   - Retrieve non-super user.
           - Get service list for digital TV services.
           - Set three services as favourites.
           - Reorder favourite services by setting the first service in a different slot.
       - Favourite services are reordered as expected.
       - Validates that non-super user can reorder favourite services using slot-based API.
   *   - **TestCase 14: Non-Super User Set Favourite Service with Unique Filter**
       -   - Retrieve non-super user.
           - Get service list for digital TV services.
           - Attempt to set a service as favourite using LIST_TYPE_FAVOURITE_UNIQUE.
       - InvalidFilterException is thrown.
       - Ensures that non-super user cannot set favourite service using LIST_TYPE_FAVOURITE_UNIQUE.
   *   - **Error Handling: Insufficient Services**
       -   - If there are not enough services available in the service list.
       - Test result is marked as ERROR.
       - Validates that the test case correctly identifies and handles scenarios where there are insufficient services to perform the test.
   *   - **Uninitialization**
       -   - Remove all favourite services for all users.
       -
       - Cleans up by removing all favourite services to restore the system to