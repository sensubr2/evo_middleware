.. _s15_t7_favouriteservicecases:

S15_T7_FavouriteServiceCases
============================

Test Scope
----------

This test case focuses on verifying the behaviour of the `removeAll()` operation on favourite service lists for both super user and non-super user scenarios. It covers:

*   Removing all favourite services for a non-super user using LIST_TYPE_FAVOURITE.
*   Removing all favourite services for a super user using LIST_TYPE_FAVOURITE.
*   Removing all favourite services for a super user using LIST_TYPE_ALL and ensuring user lists are not impacted.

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
   *   - **TestCase 29: Non-Super User Remove All Favourite Services (Favourite Filter)**
       -   - Retrieve two non-super users.
           - Get service list for digital TV services.
           - Set two services as favourite for user1.
           - Set one service as favourite for user2.
           - Remove all favourite services for user1 using LIST_TYPE_FAVOURITE.
       - All favourite services removed for user1; user2's favourites remain.
       - Verifies that `removeAll()` only affects the targeted user's favourite list.
   *   - **TestCase 30: Super User Remove All Favourite Services (Favourite Filter)**
       -   - Retrieve super user.
           - Get service list for digital TV services.
           - Set two services as favourite for super user.
           - Remove all favourite services for super user using LIST_TYPE_FAVOURITE.
       - All favourite services removed for super user.
       - Confirms that `removeAll()` works for super user with the favourite filter.
   *   - **TestCase 31: Super User Remove All Favourite Services (All Filter), User List Not Impacted**
       -   - Retrieve super user and a non-super user.
           - Get service list for digital TV services.
           - Set one service as favourite for super user.
           - Set another service as favourite for user1.
           - Remove all favourite services for super user using LIST_TYPE_ALL.
       - All favourite services removed for super user; user1's favourites remain.
       - Ensures that `removeAll()` with LIST_TYPE_ALL does not impact other users' favourite lists.
   *   - **Uninitialization**
       -   - Remove all favourite services for all users.
       -
       - Cleans up by removing all favourite services to restore the system to its initial