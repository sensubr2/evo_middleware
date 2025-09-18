S18_T2_ServiceSubGenre
======================

Summary
-------

This test verifies the service sub-genre functionality for services returned by the service discovery APIs. It ensures that sub-genre values are parsed and displayed correctly.

Prerequisites
-------------

- Device/emulator with appropriate EPG data
- droid.cfg configured with SERVICE_GENRE / MAIN_GENRE / SUB_GENRE values if applicable

Test Steps
----------

1. Launch the application under test.
2. Navigate to the service listing for the targeted service.
3. Verify the service's sub-genre matches the expected value from configuration or EPG.

Expected Result
---------------

- The sub-genre displayed in the UI matches the expected value.

Notes
-----

- If configuration keys are present in droid.cfg, the test will use those values as expected references.
