.. _serviceinformationsuite:

ServiceInformationSuite
=======================

Test Scope
----------

This suite manages configuration and constants for ServiceInformation test cases, including service identifiers, persistence keys and EPG-related masks used by ServiceInformation operations.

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
           - Initialize service identifiers and persistence keys.
       - Constants and configuration are loaded and available.
       - Ensures correct configuration and readiness for ServiceInformation tests.
   *   - **Configuration Validation**
       -   - Validate configuration values and default fallbacks.
       - All critical configuration values are valid.
       - Prevents test failures due to misconfiguration.
   *   - **Suite Uninitialization**
       -   - Log suite uninitialization and release resources.
       - Suite uninitialization is logged and resources released.
       - Ensures clean shutdown and logging.

Implementation Notes
--------------------

- Loads constants from configuration using `DroidConfig`.
- Exposes static fields for service identifiers and persistence keys required by tests.
- Ensures any persistent state is reset during initialization to avoid cross-test interference.
- Waits a short stabilization period after initialization if required by the environment.
