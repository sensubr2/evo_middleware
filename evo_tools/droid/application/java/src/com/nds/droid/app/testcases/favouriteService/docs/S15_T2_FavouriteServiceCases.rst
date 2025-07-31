.. _s15_t2_favouriteservicecases:

S15_T2_FavouriteServiceCases
============================

Test Scope
----------

This test case focuses on verifying the behaviour of favourite service list APIs for the super user, specifically handling slot-based favourite service operations and error scenarios. It covers:

*   Setting a favourite service in a specific slot for the super user using LIST_TYPE_ALL.
*   Handling InvalidFilterException when setting a favourite service in a slot using LIST_TYPE_FAVOURITE.
*   Error handling when there are insufficient services available for the test.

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
   *   - **TestCase 8: Super User Set Favourite Service in Slot**
       -   - Retrieve super user.
           - Get service list for digital TV services.
           - Set a service as favourite for super user in a specific slot using LIST_TYPE_ALL.
       - Service is set as favourite for super user in the specified slot.
       - Verifies that the super user can set a favourite service in a slot using the LIST_TYPE_ALL filter.
   *   - **TestCase 10: Super User Set Favourite Service in Slot with Favourite Filter**
       -   - Retrieve super user.
           - Get service list for digital TV services.
           - Add first service as favourite using LIST_TYPE_FAVOURITE.
           - Attempt to set second service as favourite in a slot using LIST_TYPE_FAVOURITE.
       - InvalidFilterException is thrown.
       - Ensures that setting a favourite service in a slot using LIST_TYPE_FAVOURITE throws InvalidFilterException for the super user.
   *   - **Error Handling: Insufficient Services**
       -   - If there are not enough services available in the service list.
       - Test result is marked as ERROR.
       - Validates that the test case correctly identifies and handles scenarios where there are insufficient services to perform the test.
   *   - **Uninitialization**
       -   - Remove all favourite services for all users.
       -
       - Cleans up by removing all favourite services to restore the system