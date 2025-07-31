.. _s15_t8_multiuser_favouriteservicecases:

S15_T8_MultiUser_FavouriteServiceCases
======================================

Test Scope
----------

This test case focuses on verifying multi-user favourite service assignment and error handling. It covers:

*   Assigning a favourite service from one non-super user to another non-super user.
*   Assigning a favourite service from super user to non-super user.
*   Assigning a favourite service from super user to a non-super user who already has the service.
*   Assigning a favourite service from super user to a non-super user whose favourite list is full.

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
   *   - **Scenario 1: Assign from Non-Super User to Another Non-Super User**
       -   - Retrieve two non-super users.
           - Set a service as favourite for user1.
           - Attempt to assign the favourite service from user1 to user2.
       - UserException is thrown.
       - Verifies that assigning a favourite service from one non-super user to another is not allowed.
   *   - **Scenario 2: Assign from Super User to Non-Super User**
       -   - Retrieve super user and a non-super user.
           - Set a service as favourite for super user.
           - Assign the favourite service from super user to non-super user.
       - Service is assigned successfully; non-super user has the service as favourite.
       - Confirms that super user can assign a favourite service to a non-super user.
   *   - **Scenario 3: Assign from Super User to Non-Super User Who Already Has the Service**
       -   - Retrieve super user and a non-super user.
           - Set a service as favourite for both users.
           - Attempt to assign the favourite service from super user to non-super user.
       - PersistentStoreException is thrown.
       - Ensures that assigning a favourite service to a user who already has it results in an error.
   *   - **Scenario 4: Assign from Super User to Non-Super User Whose Favourite List is Full**
       -   - Retrieve super user and a non-super user.
           - Fill non-super user's favourite list to maximum capacity.
           - Attempt to assign a favourite service from super user to non-super user.
       - IndexOutOfBoundsException is thrown.
       - Validates that assigning a favourite service to a full favourite list is not allowed.
   *   - **Uninitialization**
       -   - Remove all favourite services for all users.
       -
       - Cleans up by removing all favourite services to restore the system to