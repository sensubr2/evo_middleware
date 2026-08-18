.. _statengine_watched_channel_index:

=================================================
EVP_L3 StatEngineWatchedChannel Test Plan
=================================================

.. toctree::
   :maxdepth: 2
   :caption: Contents:

   StatEngineWatchedChannelSuite

Overview
========

Welcome to the documentation for the EVP_L3 StatEngineWatchedChannel test plan.
This documentation now reflects the current executable L3 suite and its
shared precondition flow.

Current suite expectations:

* S26_T0 validates Java API reachability for watched-channel list queries.
* S26_T1 verifies that ACT_TS_HD_CLR_SERVICE is present in the requested most watched list.
* S26_T2 verifies that ACT_TS_HD_CLR_SERVICE is present in the requested recent watched list.
* S26_T3 validates no-data and backend-error contract handling.

Common precondition used by S26_T1 and S26_T2:

1. Tune to ACT_TS_HD_CLR_SERVICE.
2. Wait 6 minutes.
3. Tune to ACT_TS_SD_CLR_SERVICE.

The suite covers the complete integration path:

* ``MostViewedUserData.getChannels()`` – public Java API
* ``natGetChannelList()`` – JNI bridge
* ``ENGAPIStatisticsEngineGetChannelLcnList()`` – AppEngine
* ``SEQUERYAPI_GetList()`` / ``SEDBM_GetList()`` – StatEngine

.. note::
   This documentation is generated using Sphinx and reStructuredText (RST).
   The StatEngine watched-channel suite currently uses a focused L3 validation
   set with shared precondition setup rather than broad ranking/availability scenarios.
