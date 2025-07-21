.. _s2_t1_bookreminderdelsorttestcase_test_details:

S2_T1_BookReminderDelSortTestCase Test Case Details
====================================================

This document provides a comprehensive overview of the ``S2_T1_BookReminderDelSortTestCase`` test case, including its scope, test steps, and detailed descriptions.

Test Case: S2_T1_BookReminderDelSortTestCase
---------------------------------------------

Test Scope
----------

.. list-table::
   :widths: 25 75
   :header-rows: 1

   * - Attribute
     - Description
   * - Test Objectives
     - *   Verify the functionality of reminder booking for future events with different booking types (REMIND, AUTO_TUNE_REMIND).
       *   Verify the deletion of booked reminders.
       *   Verify the sorting of booked reminder lists based on different criteria (Event Start Time, Reverse Event Start Time, Event Name).
   * - Booking Types Covered
     - *   REMIND (``BookingType.REMIND``)
       *   AUTO_TUNE_REMIND (``BookingType.AUTO_TUNE_REMIND``)
   * - Sort Types Covered
     - *   Event Start Time (``SortType.EVENT_START_TIME``)
       *   Reverse Event Start Time (``SortType.EVENT_START_TIME_REVERSE``)
       *   Event Name (``SortType.EVENT_NAME``)
   * - Dependencies
     - *   ``XTVManager``
       *   ``ReminderOperartion``
       *   ``TestCaseParam``
       *   ``EventLocator``
       *   ``Event``
       *   ``XTVEventFilter``
       *   ``XTVEventList``
       *   ``XTVEvent``
       *   ``BookingType``
       *   ``SortType``
       *   ``XTVSortType``
       *   ``XTVFilterType``
       *   ``CancelOption``
       *   ``DVBEventFilter``
       *   ``DVBEventList``
       *   ``EventList``
   * - Assumptions
     - *   The system has access to XTVManager and related functionalities.
       *   Reminder operations (booking, deletion) are functional.
       *   Sorting of reminder lists is implemented correctly.
       *   There are at least 5 future events available for booking and sorting tests.
   * - Pass/Fail Criteria
     - *   **Pass:** All test steps are executed successfully without exceptions, and the expected outcomes are achieved (e.g., successful booking, deletion, correct sorting).
       *   **Fail:** Any test step encounters an exception, fails to achieve the expected outcome, or if there are not enough future events available.

Test Steps and Descriptions
---------------------------

.. list-table::
   :widths: 30 100
   :header-rows: 1

   * - Test Step
     - Description
   * - Initialization
     - 1. Initialize the ``XTVManager`` instance.
       2. Delete any existing reminders using ``ReminderOperartion.deleteAllReminders()``.
   * - Future Event Reminder Booking and Deletion (REMIND)
     - 1. Execute ``RemindBookingWithCommitAndDeletion`` with ``BookingType.REMIND``.
       2. Verify that a reminder is successfully booked for a future event.
       3. Verify that the booked reminder is successfully deleted.
   * - Future Event Reminder Booking and Deletion (AUTO_TUNE_REMIND)
     - 1. Execute ``RemindBookingWithCommitAndDeletion`` with ``BookingType.AUTO_TUNE_REMIND``.
       2. Verify that a reminder is successfully booked for a future event.
       3. Verify that the booked reminder is successfully deleted.
   * - Get Booked Reminder List (Event Start Time)
     - 1. Execute ``GetBookedReminderListBasedOnSortType`` with ``SortType.EVENT_START_TIME``.
       2. Verify that the booked reminder list is sorted in ascending order of event start time.
   * - Get Booked Reminder List (Reverse Event Start Time)
     - 1. Execute ``GetBookedReminderListBasedOnSortType`` with ``SortType.EVENT_START_TIME_REVERSE``.
       2. Verify that the booked reminder list is sorted in descending order of event start time.
   * - Get Booked Reminder List (Event Name)
     - 1. Execute ``GetBookedReminderListBasedOnSortType`` with ``SortType.EVENT_NAME``.
       2. Verify that the booked reminder list is sorted alphabetically by event name.
   * - Uninitialization
     - 1. Delete all reminders using ``ReminderOperartion.deleteAllReminders()``.

Detailed Descriptions of Methods
--------------------------------

*   **init(String id, TestCaseParam param)**

    This method initializes the test case environment.

    1.  Initializes the ``XTVManager`` instance.
    2.  Deletes any existing reminders using ``ReminderOperartion.deleteAllReminders()``.
    3.  Returns ``true`` if initialization is successful, otherwise returns ``false``.

*   **execute()**

    This method orchestrates the execution of the test steps.

    1.  Calls ``RemindBookingWithCommitAndDeletion`` with ``BookingType.REMIND``.
    2.  Calls ``RemindBookingWithCommitAndDeletion`` with ``BookingType.AUTO_TUNE_REMIND``.
    3.  Calls ``GetBookedReminderListBasedOnSortType`` with ``SortType.EVENT_START_TIME``.
    4.  Calls ``GetBookedReminderListBasedOnSortType`` with ``SortType.EVENT_START_TIME_REVERSE``.
    5.  Calls ``GetBookedReminderListBasedOnSortType`` with ``SortType.EVENT_NAME``.
    6.  Sets the overall test result to ``PASS`` if all sub-tests pass.
    7.  Catches any exceptions during execution and logs an error message.

*   **RemindBookingWithCommitAndDeletion(int bookingType)**

    This method books a reminder for a future event with the specified booking type, commits the booking, and then deletes it.

    1.  Retrieves a future event using ``ReminderOperartion.getFutureEventForBooking()``.
    2.  Adds a reminder booking for the event using ``ReminderOperartion.addXTVBooking()``.
    3.  Commits the booking using ``ReminderOperartion.commit()``.
    4.  Verifies that the event is booked by checking the booking status using ``xtvMgr.isEventBooked()``.
    5.  If the event is not booked with the correct type, the test result is set to ``FAIL``.
    6.  Deletes all reminders using ``ReminderOperartion.deleteAllReminders()``.
    7.  Retrieves the booked reminder list before and after deletion to verify the deletion.
    8.  If the reminder is not deleted successfully, the test result is set to ``FAIL``.

*   **GetBookedReminderListBasedOnSortType(int sortType)**

    This method retrieves the list of booked reminders and verifies that it is sorted according to the specified sort type.

    1.  Deletes any existing reminders to ensure a clean state.
    2.  Retrieves a list of future events and books reminders for the first 5 available events.
    3.  Retrieves the booked reminder list using ``xtvMgr.getXTVEventList()`` with the specified sort type.
    4.  Iterates through the list and compares adjacent elements to ensure they are in the correct order based on the sort type.
        *   For ``SortType.EVENT_NAME``, it compares event names alphabetically.
        *   For ``SortType.EVENT_START_TIME`` and ``SortType.EVENT_START_TIME_REVERSE``, it compares event start times in ascending or descending order, respectively.
    5.  If any elements are out of order, the test result is set to ``FAIL``.
    6.  If fewer than 5 future events are available, the test result is set to ``FAIL``.

*   **unInit()**

    This method performs cleanup operations after the test execution.

    1.  Deletes all reminders using ``ReminderOperartion.deleteAllReminders()``.


This documentation provides a detailed description of the test case, its objectives, steps, and the methods used. It should help in understanding the functionality being tested and the expected behavior.