To compile this component please add the project/define.mk and make the value as used
-------------------------------------------------------------------------------------
FEATURE_PRE_INTEGRATED_OTT_APPS:=used

Description about this component:
---------------------------------
Application Framework Manager(AFM), acts as an Application Controller for the Pre-Integrated OTT Applications.
With the help of xAppHelper, it manages launching, suspending or exiting of Pre-Integrated OTT
Applications.

List of Pre-Integrated:
   1.Netflix
   2.YouTube
   3.Amazon Prime

AFM also notifies Keys, System Settings to the Pre-Integrated OTT Applications.
AFM achieves these functionalities using below interfaces/modules.
    1. AFM User Interface
    2. AFM View
    3. App Key Interface
    4. Settings & System Status Interface
    5. AFM D-Bus Server
    6. AFM RPC Client
    7. App Diagnostics Interface
    8. App Reset Interface
    9. xAppHelper Interface

Entry Usecases:
    1. Launch using Hot Key
    2. Launch from UI/UX Menu
    3. Launch via DIAL

Exit Usecases:
    1. Exit using Hot Key
    2. Exit using Pre-Integrated OTT App Menu
    3. Exit on Critical System Notification
    4. Exit using DIAL

