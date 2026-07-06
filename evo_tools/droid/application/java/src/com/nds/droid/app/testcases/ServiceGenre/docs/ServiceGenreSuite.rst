.. _servicegenresuite:

ServiceGenreSuite
=================

Test Scope
----------

This suite manages configuration and constants for ServiceGenre test cases, including genre category indices and EPG filter masks.

Related Test Case Documents
---------------------------

- `S18_T1_ServiceGenre.rst <S18_T1_ServiceGenre.rst>`_
- `S18_T2_ServiceSubGenre.rst <S18_T2_ServiceSubGenre.rst>`_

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
       -   - Load configuration using DroidConfig.
           - Extract genre category constants (EMPTY_SERIVCE_GENRE, VALID_SERIVCE_GENRE).
       - Constants are loaded and logged.
       - Ensures correct configuration for all genre-based test cases.
   *   - **Suite Uninitialization**
       -   - Log suite uninitialization.
       - Suite uninitialization is logged.
       - Ensures clean shutdown and logging.

Implementation Notes
--------------------

- Loads constants from configuration file using `DroidConfig`.
- Provides static fields for genre category indices and filter masks.
- Waits 20 seconds after initialization to ensure environment readiness.
