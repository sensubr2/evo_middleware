.. _s15_t1_favouriteservicecases:

S15_T1_FavouriteServiceCases
============================

Test Scope
----------

This test case verifies the behaviour of favourite service list APIs for both super user and non-super user scenarios. It covers the following use cases:

*   Setting a favourite service for super user and verifying exclusivity.
*   Attempting to set a favourite service for non-super user with an invalid filter.
*   Setting a favourite service for super user using the favourite list filter.
*   Setting a favourite service for non-super user and verifying exclusivity.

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
   *   - **TestCase 1: Super User Set Favourite Service**
       -   - Retrieve super user and a non-super user.
           - Get service list for digital TV services.
           - Set a service as favourite for super user using LIST_TYPE_ALL.
       - Service is favourite for super user, not for other user.
       - Verifies that setting a favourite service for super user does not affect other users.
   *   - **TestCase 2: Non-Super User Set Favourite Service with Invalid Filter**
       -   - Retrieve a non-super user.
           - Get service list for digital TV services.
           - Attempt to set a service as favourite for non-super user using LIST_TYPE_ALL.
       - InvalidFilterException is thrown.
       - Ensures that non-super users cannot set favourite services using the LIST_TYPE_ALL filter.
   *   - **TestCase 3: Super User Set Favourite Service with Favourite Filter**
       -   - Retrieve super user and a non-super user.
           - Get service list for digital TV services.
           - Set a service as favourite for super user using LIST_TYPE_FAVOURITE.
       - Service is favourite for super user, not for other user.
       - Confirms that super user can set favourite services using the favourite filter, and the service remains exclusive to the super user.
   *   - **TestCase 4: Non-Super User Set Favourite Service with Favourite Filter**
       -   - Retrieve two non-super users.
           - Get service list for digital TV services.
           - Set a service as favourite for the first non-super user using LIST_TYPE_FAVOURITE.
       - Service is favourite for first user, not for second user.
       - Validates that a non-super user can set a favourite service using the favourite filter, and the service is not favourite for other users.
   *   - **Uninitialization**
       -   - Remove all favourite services for all users.
       -
       - Cleans up by removing all favourite services to restore the system