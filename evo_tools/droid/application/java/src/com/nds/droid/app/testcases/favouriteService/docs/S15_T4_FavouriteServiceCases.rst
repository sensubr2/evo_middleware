.. _s15_t4_favouriteservicecases:

S15_T4_FavouriteServiceCases
============================

Test Scope
----------

This test case focuses on verifying favourite service list operations using the LIST_TYPE_FAVOURITE_UNIQUE filter for both super user and non-super user scenarios. It covers:

*   Setting a favourite service in a slot for non-super user and super user.
*   Removing a favourite service for non-super user and super user.
*   Handling InvalidFilterException for unsupported operations.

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
   *   - **TestCase 16: Non-Super User Set Favourite Service in Slot (Unique Filter)**
       -   - Retrieve non-super user.
           - Get service list for digital TV services.
           - Set service as favourite using LIST_TYPE_FAVOURITE.
           - Attempt to set service as favourite in a slot using LIST_TYPE_FAVOURITE_UNIQUE.
       - InvalidFilterException is thrown.
       - Verifies that non-super user cannot set favourite service in a slot using LIST_TYPE_FAVOURITE_UNIQUE.
   *   - **TestCase 17: Super User Set Favourite Service in Slot (Unique Filter)**
       -   - Retrieve super user.
           - Get service list for digital TV services.
           - Set service as favourite using LIST_TYPE_FAVOURITE.
           - Attempt to set service as favourite in a slot using LIST_TYPE_FAVOURITE_UNIQUE.
       - InvalidFilterException is thrown.
       - Ensures that super user cannot set favourite service in a slot using LIST_TYPE_FAVOURITE_UNIQUE.
   *   - **TestCase 18: Non-Super User Remove Favourite Service (Unique Filter)**
       -   - Retrieve non-super user.
           - Get service list for digital TV services.
           - Set service as favourite using LIST_TYPE_FAVOURITE.
           - Attempt to remove service from favourite list using LIST_TYPE_FAVOURITE_UNIQUE.
       - InvalidFilterException is thrown.
       - Validates that non-super user cannot remove favourite service using LIST_TYPE_FAVOURITE_UNIQUE.
   *   - **TestCase 19: Super User Remove Favourite Service (Unique Filter)**
       -   - Retrieve super user.
           - Get service list for digital TV services.
           - Set service as favourite using LIST_TYPE_FAVOURITE.
           - Attempt to remove service from favourite list using LIST_TYPE_FAVOURITE_UNIQUE.
       - InvalidFilterException is thrown.
       - Ensures that super user cannot remove favourite service using LIST_TYPE_FAVOURITE_UNIQUE.
   *   - **Uninitialization**
       -   - Remove all favourite services for all users.
       -
       - Cleans up by removing all favourite services to restore the system to its initial