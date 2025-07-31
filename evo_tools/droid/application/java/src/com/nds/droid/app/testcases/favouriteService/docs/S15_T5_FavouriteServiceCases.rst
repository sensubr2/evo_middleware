.. _s15_t5_favouriteservicecases:

S15_T5_FavouriteServiceCases
============================

Test Scope
----------

This test case focuses on verifying favourite service removal operations for both super user and non-super user scenarios. It covers:

*   Removing a favourite service for super user using LIST_TYPE_ALL.
*   Removing a favourite service for non-super user using LIST_TYPE_ALL.
*   Removing a favourite service for non-super user using LIST_TYPE_FAVOURITE.
*   Removing a favourite service for super user using LIST_TYPE_FAVOURITE.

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
   *   - **TestCase 20: Super User Remove Favourite Service (LIST_TYPE_ALL)**
       -   - Retrieve super user and a non-super user.
           - Get service list for digital TV services.
           - Set service as favourite for both users using LIST_TYPE_FAVOURITE.
           - Remove service from super user's favourite list using LIST_TYPE_ALL.
       - Service is not favourite for super user or non-super user.
       - Verifies that removing a favourite service for super user using LIST_TYPE_ALL removes it for both users.
   *   - **TestCase 21: Non-Super User Remove Favourite Service (LIST_TYPE_ALL)**
       -   - Retrieve two non-super users.
           - Get service list for digital TV services.
           - Set service as favourite for both users using LIST_TYPE_FAVOURITE.
           - Remove service from first user's favourite list using LIST_TYPE_ALL.
       - Service is not favourite for first user, but remains favourite for second user.
       - Ensures that removing a favourite service for a non-super user using LIST_TYPE_ALL only affects that user.
   *   - **TestCase 22: Non-Super User Remove Favourite Service (LIST_TYPE_FAVOURITE)**
       -   - Retrieve two non-super users.
           - Get service list for digital TV services.
           - Set service as favourite for both users using LIST_TYPE_FAVOURITE.
           - Remove service from first user's favourite list using LIST_TYPE_FAVOURITE.
       - Service is not favourite for first user, but remains favourite for second user.
       - Validates that removing a favourite service for a non-super user using LIST_TYPE_FAVOURITE only affects that user.
   *   - **TestCase 23: Super User Remove Favourite Service (LIST_TYPE_FAVOURITE)**
       -   - Retrieve super user and a non-super user.
           - Get service list for digital TV services.
           - Set service as favourite for both users using LIST_TYPE_FAVOURITE.
           - Remove service from super user's favourite list using LIST_TYPE_FAVOURITE.
       - Service is not favourite for super user, but remains favourite for non-super user.
       - Confirms that removing a favourite service for super user using LIST_TYPE_FAVOURITE only affects the super user.
   *   - **Uninitialization**
       -   - Remove all favourite services for all users.
       -
       - Cleans up by removing all favourite services to restore the system to