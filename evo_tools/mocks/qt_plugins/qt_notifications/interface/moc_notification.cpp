/****************************************************************************
** Meta object code from reading C++ file 'notification.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.4.1)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "notification.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'notification.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.4.1. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
struct qt_meta_stringdata_notification__Notification_t {
    QByteArrayData data[109];
    char stringdata[2209];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_notification__Notification_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_notification__Notification_t qt_meta_stringdata_notification__Notification = {
    {
QT_MOC_LITERAL(0, 0, 26), // "notification::Notification"
QT_MOC_LITERAL(1, 27, 25), // "presentationStatusChanged"
QT_MOC_LITERAL(2, 53, 0), // ""
QT_MOC_LITERAL(3, 54, 6), // "signal"
QT_MOC_LITERAL(4, 61, 10), // "statusInfo"
QT_MOC_LITERAL(5, 72, 20), // "broadcastDataChanged"
QT_MOC_LITERAL(6, 93, 4), // "type"
QT_MOC_LITERAL(7, 98, 6), // "status"
QT_MOC_LITERAL(8, 105, 10), // "tdtChanged"
QT_MOC_LITERAL(9, 116, 5), // "state"
QT_MOC_LITERAL(10, 122, 10), // "totChanged"
QT_MOC_LITERAL(11, 133, 6), // "offset"
QT_MOC_LITERAL(12, 140, 19), // "recordStatusChanged"
QT_MOC_LITERAL(13, 160, 6), // "reason"
QT_MOC_LITERAL(14, 167, 9), // "contentId"
QT_MOC_LITERAL(15, 177, 15), // "caStatusChanged"
QT_MOC_LITERAL(16, 193, 8), // "conflict"
QT_MOC_LITERAL(17, 202, 12), // "conflictInfo"
QT_MOC_LITERAL(18, 215, 24), // "interactiveStatusChanged"
QT_MOC_LITERAL(19, 240, 15), // "interactiveInfo"
QT_MOC_LITERAL(20, 256, 25), // "mediaGatewayStatusChanged"
QT_MOC_LITERAL(21, 282, 13), // "mgwStatusInfo"
QT_MOC_LITERAL(22, 296, 17), // "wifiStatusChanged"
QT_MOC_LITERAL(23, 314, 20), // "networkStatusChanged"
QT_MOC_LITERAL(24, 335, 16), // "nwmStatusChanged"
QT_MOC_LITERAL(25, 352, 23), // "deviceInfoStatusChanged"
QT_MOC_LITERAL(26, 376, 10), // "deviceInfo"
QT_MOC_LITERAL(27, 387, 17), // "pingStatusChanged"
QT_MOC_LITERAL(28, 405, 14), // "pingStatusInfo"
QT_MOC_LITERAL(29, 420, 24), // "autoStandbyStatusChanged"
QT_MOC_LITERAL(30, 445, 30), // "ceScheduleRebootStatusChanged"
QT_MOC_LITERAL(31, 476, 27), // "downloadSnoozeStatusChanged"
QT_MOC_LITERAL(32, 504, 26), // "signalQualityStatusChanged"
QT_MOC_LITERAL(33, 531, 19), // "signalStatusChanged"
QT_MOC_LITERAL(34, 551, 22), // "bluetoothStatusChanged"
QT_MOC_LITERAL(35, 574, 13), // "bluetoothInfo"
QT_MOC_LITERAL(36, 588, 18), // "mgwSysStateChanged"
QT_MOC_LITERAL(37, 607, 25), // "deviceThermalStateChanged"
QT_MOC_LITERAL(38, 633, 21), // "caSystemStatusChanged"
QT_MOC_LITERAL(39, 655, 5), // "event"
QT_MOC_LITERAL(40, 661, 18), // "systemStateChanged"
QT_MOC_LITERAL(41, 680, 26), // "storageDeviceStatusChanged"
QT_MOC_LITERAL(42, 707, 29), // "deviceConnectionStatusChanged"
QT_MOC_LITERAL(43, 737, 31), // "subscriptionExpiryStatusChanged"
QT_MOC_LITERAL(44, 769, 13), // "thresholdType"
QT_MOC_LITERAL(45, 783, 21), // "reminderEventReceived"
QT_MOC_LITERAL(46, 805, 12), // "eventDetails"
QT_MOC_LITERAL(47, 818, 18), // "bmailStatusChanged"
QT_MOC_LITERAL(48, 837, 26), // "dcssReprogramStatusChanged"
QT_MOC_LITERAL(49, 864, 23), // "networkScanStateChanged"
QT_MOC_LITERAL(50, 888, 23), // "newProgramEventReceived"
QT_MOC_LITERAL(51, 912, 14), // "serviceDetails"
QT_MOC_LITERAL(52, 927, 22), // "provisionStatusChanged"
QT_MOC_LITERAL(53, 950, 13), // "provisionInfo"
QT_MOC_LITERAL(54, 964, 19), // "customerInfoChanged"
QT_MOC_LITERAL(55, 984, 12), // "customerInfo"
QT_MOC_LITERAL(56, 997, 20), // "batteryStatusChanged"
QT_MOC_LITERAL(57, 1018, 17), // "rcuOtaInfoChanged"
QT_MOC_LITERAL(58, 1036, 4), // "info"
QT_MOC_LITERAL(59, 1041, 21), // "tuneToBatNotification"
QT_MOC_LITERAL(60, 1063, 22), // "qrCodeResponseRecieved"
QT_MOC_LITERAL(61, 1086, 8), // "respInfo"
QT_MOC_LITERAL(62, 1095, 22), // "watermarkEventReceived"
QT_MOC_LITERAL(63, 1118, 15), // "vwsEventChanged"
QT_MOC_LITERAL(64, 1134, 25), // "commercialIconInfoChanged"
QT_MOC_LITERAL(65, 1160, 28), // "transientSignalStatusChanged"
QT_MOC_LITERAL(66, 1189, 27), // "onPresentationStatusChanged"
QT_MOC_LITERAL(67, 1217, 22), // "onBroadcastDataChanged"
QT_MOC_LITERAL(68, 1240, 12), // "onTdtChanged"
QT_MOC_LITERAL(69, 1253, 12), // "onTotChanged"
QT_MOC_LITERAL(70, 1266, 21), // "onRecordStatusChanged"
QT_MOC_LITERAL(71, 1288, 17), // "onCAStatusChanged"
QT_MOC_LITERAL(72, 1306, 10), // "onConflict"
QT_MOC_LITERAL(73, 1317, 26), // "onInteractiveStatusChanged"
QT_MOC_LITERAL(74, 1344, 27), // "onMediaGatewayStatusChanged"
QT_MOC_LITERAL(75, 1372, 19), // "onWifiStatusChanged"
QT_MOC_LITERAL(76, 1392, 22), // "onNetworkStatusChanged"
QT_MOC_LITERAL(77, 1415, 18), // "onNWMStatusChanged"
QT_MOC_LITERAL(78, 1434, 25), // "onDeviceInfoStatusChanged"
QT_MOC_LITERAL(79, 1460, 19), // "onPingStatusChanged"
QT_MOC_LITERAL(80, 1480, 26), // "onAutoStandbyStatusChanged"
QT_MOC_LITERAL(81, 1507, 31), // "onCEScheduleRebootStatusChanged"
QT_MOC_LITERAL(82, 1539, 29), // "onDownloadSnoozeStatusChanged"
QT_MOC_LITERAL(83, 1569, 28), // "onSignalQualityStatusChanged"
QT_MOC_LITERAL(84, 1598, 21), // "onSignalStatusChanged"
QT_MOC_LITERAL(85, 1620, 24), // "onBluetoothStatusChanged"
QT_MOC_LITERAL(86, 1645, 20), // "onMGWSysStateChanged"
QT_MOC_LITERAL(87, 1666, 27), // "onDeviceThermalStateChanged"
QT_MOC_LITERAL(88, 1694, 23), // "onCASystemStatusChanged"
QT_MOC_LITERAL(89, 1718, 20), // "onSystemStateChanged"
QT_MOC_LITERAL(90, 1739, 28), // "onStorageDeviceStatusChanged"
QT_MOC_LITERAL(91, 1768, 31), // "onDeviceConnectionStatusChanged"
QT_MOC_LITERAL(92, 1800, 33), // "onSubscriptionExpiryStatusCha..."
QT_MOC_LITERAL(93, 1834, 23), // "onReminderEventReceived"
QT_MOC_LITERAL(94, 1858, 20), // "onBmailStatusChanged"
QT_MOC_LITERAL(95, 1879, 28), // "onDcssReprogramStatusChanged"
QT_MOC_LITERAL(96, 1908, 25), // "onNetworkScanStateChanged"
QT_MOC_LITERAL(97, 1934, 25), // "onNewProgramEventReceived"
QT_MOC_LITERAL(98, 1960, 24), // "onProvisionStatusChanged"
QT_MOC_LITERAL(99, 1985, 21), // "onCustomerInfoChanged"
QT_MOC_LITERAL(100, 2007, 22), // "onBatteryStatusChanged"
QT_MOC_LITERAL(101, 2030, 19), // "onRcuOtaInfoChanged"
QT_MOC_LITERAL(102, 2050, 23), // "onTuneToBatNotification"
QT_MOC_LITERAL(103, 2074, 24), // "onQRCodeResponseRecieved"
QT_MOC_LITERAL(104, 2099, 7), // "resInfo"
QT_MOC_LITERAL(105, 2107, 24), // "onWatermarkEventReceived"
QT_MOC_LITERAL(106, 2132, 17), // "onVWSEventChanged"
QT_MOC_LITERAL(107, 2150, 27), // "onCommercialIconInfoChanged"
QT_MOC_LITERAL(108, 2178, 30) // "onTransientSignalStatusChanged"

    },
    "notification::Notification\0"
    "presentationStatusChanged\0\0signal\0"
    "statusInfo\0broadcastDataChanged\0type\0"
    "status\0tdtChanged\0state\0totChanged\0"
    "offset\0recordStatusChanged\0reason\0"
    "contentId\0caStatusChanged\0conflict\0"
    "conflictInfo\0interactiveStatusChanged\0"
    "interactiveInfo\0mediaGatewayStatusChanged\0"
    "mgwStatusInfo\0wifiStatusChanged\0"
    "networkStatusChanged\0nwmStatusChanged\0"
    "deviceInfoStatusChanged\0deviceInfo\0"
    "pingStatusChanged\0pingStatusInfo\0"
    "autoStandbyStatusChanged\0"
    "ceScheduleRebootStatusChanged\0"
    "downloadSnoozeStatusChanged\0"
    "signalQualityStatusChanged\0"
    "signalStatusChanged\0bluetoothStatusChanged\0"
    "bluetoothInfo\0mgwSysStateChanged\0"
    "deviceThermalStateChanged\0"
    "caSystemStatusChanged\0event\0"
    "systemStateChanged\0storageDeviceStatusChanged\0"
    "deviceConnectionStatusChanged\0"
    "subscriptionExpiryStatusChanged\0"
    "thresholdType\0reminderEventReceived\0"
    "eventDetails\0bmailStatusChanged\0"
    "dcssReprogramStatusChanged\0"
    "networkScanStateChanged\0newProgramEventReceived\0"
    "serviceDetails\0provisionStatusChanged\0"
    "provisionInfo\0customerInfoChanged\0"
    "customerInfo\0batteryStatusChanged\0"
    "rcuOtaInfoChanged\0info\0tuneToBatNotification\0"
    "qrCodeResponseRecieved\0respInfo\0"
    "watermarkEventReceived\0vwsEventChanged\0"
    "commercialIconInfoChanged\0"
    "transientSignalStatusChanged\0"
    "onPresentationStatusChanged\0"
    "onBroadcastDataChanged\0onTdtChanged\0"
    "onTotChanged\0onRecordStatusChanged\0"
    "onCAStatusChanged\0onConflict\0"
    "onInteractiveStatusChanged\0"
    "onMediaGatewayStatusChanged\0"
    "onWifiStatusChanged\0onNetworkStatusChanged\0"
    "onNWMStatusChanged\0onDeviceInfoStatusChanged\0"
    "onPingStatusChanged\0onAutoStandbyStatusChanged\0"
    "onCEScheduleRebootStatusChanged\0"
    "onDownloadSnoozeStatusChanged\0"
    "onSignalQualityStatusChanged\0"
    "onSignalStatusChanged\0onBluetoothStatusChanged\0"
    "onMGWSysStateChanged\0onDeviceThermalStateChanged\0"
    "onCASystemStatusChanged\0onSystemStateChanged\0"
    "onStorageDeviceStatusChanged\0"
    "onDeviceConnectionStatusChanged\0"
    "onSubscriptionExpiryStatusChanged\0"
    "onReminderEventReceived\0onBmailStatusChanged\0"
    "onDcssReprogramStatusChanged\0"
    "onNetworkScanStateChanged\0"
    "onNewProgramEventReceived\0"
    "onProvisionStatusChanged\0onCustomerInfoChanged\0"
    "onBatteryStatusChanged\0onRcuOtaInfoChanged\0"
    "onTuneToBatNotification\0"
    "onQRCodeResponseRecieved\0resInfo\0"
    "onWatermarkEventReceived\0onVWSEventChanged\0"
    "onCommercialIconInfoChanged\0"
    "onTransientSignalStatusChanged"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_notification__Notification[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
      84,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
      42,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,  434,    2, 0x06 /* Public */,
       5,    2,  439,    2, 0x06 /* Public */,
       8,    1,  444,    2, 0x06 /* Public */,
      10,    1,  447,    2, 0x06 /* Public */,
      12,    3,  450,    2, 0x06 /* Public */,
      15,    2,  457,    2, 0x06 /* Public */,
      16,    2,  462,    2, 0x06 /* Public */,
      18,    2,  467,    2, 0x06 /* Public */,
      20,    2,  472,    2, 0x06 /* Public */,
      22,    1,  477,    2, 0x06 /* Public */,
      23,    1,  480,    2, 0x06 /* Public */,
      24,    1,  483,    2, 0x06 /* Public */,
      25,    2,  486,    2, 0x06 /* Public */,
      27,    2,  491,    2, 0x06 /* Public */,
      29,    1,  496,    2, 0x06 /* Public */,
      30,    1,  499,    2, 0x06 /* Public */,
      31,    1,  502,    2, 0x06 /* Public */,
      32,    1,  505,    2, 0x06 /* Public */,
      33,    1,  508,    2, 0x06 /* Public */,
      34,    2,  511,    2, 0x06 /* Public */,
      36,    1,  516,    2, 0x06 /* Public */,
      37,    1,  519,    2, 0x06 /* Public */,
      38,    3,  522,    2, 0x06 /* Public */,
      40,    1,  529,    2, 0x06 /* Public */,
      41,    1,  532,    2, 0x06 /* Public */,
      42,    1,  535,    2, 0x06 /* Public */,
      43,    2,  538,    2, 0x06 /* Public */,
      45,    1,  543,    2, 0x06 /* Public */,
      47,    1,  546,    2, 0x06 /* Public */,
      48,    1,  549,    2, 0x06 /* Public */,
      49,    1,  552,    2, 0x06 /* Public */,
      50,    1,  555,    2, 0x06 /* Public */,
      52,    1,  558,    2, 0x06 /* Public */,
      54,    1,  561,    2, 0x06 /* Public */,
      56,    1,  564,    2, 0x06 /* Public */,
      57,    1,  567,    2, 0x06 /* Public */,
      59,    1,  570,    2, 0x06 /* Public */,
      60,    1,  573,    2, 0x06 /* Public */,
      62,    1,  576,    2, 0x06 /* Public */,
      63,    1,  579,    2, 0x06 /* Public */,
      64,    1,  582,    2, 0x06 /* Public */,
      65,    1,  585,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      66,    2,  588,    2, 0x0a /* Public */,
      67,    2,  593,    2, 0x0a /* Public */,
      68,    1,  598,    2, 0x0a /* Public */,
      69,    1,  601,    2, 0x0a /* Public */,
      70,    3,  604,    2, 0x0a /* Public */,
      71,    2,  611,    2, 0x0a /* Public */,
      72,    2,  616,    2, 0x0a /* Public */,
      73,    2,  621,    2, 0x0a /* Public */,
      74,    2,  626,    2, 0x0a /* Public */,
      75,    1,  631,    2, 0x0a /* Public */,
      76,    1,  634,    2, 0x0a /* Public */,
      77,    1,  637,    2, 0x0a /* Public */,
      78,    2,  640,    2, 0x0a /* Public */,
      79,    2,  645,    2, 0x0a /* Public */,
      80,    1,  650,    2, 0x0a /* Public */,
      81,    1,  653,    2, 0x0a /* Public */,
      82,    1,  656,    2, 0x0a /* Public */,
      83,    1,  659,    2, 0x0a /* Public */,
      84,    1,  662,    2, 0x0a /* Public */,
      85,    2,  665,    2, 0x0a /* Public */,
      86,    1,  670,    2, 0x0a /* Public */,
      87,    1,  673,    2, 0x0a /* Public */,
      88,    3,  676,    2, 0x0a /* Public */,
      89,    1,  683,    2, 0x0a /* Public */,
      90,    1,  686,    2, 0x0a /* Public */,
      91,    1,  689,    2, 0x0a /* Public */,
      92,    2,  692,    2, 0x0a /* Public */,
      93,    1,  697,    2, 0x0a /* Public */,
      94,    1,  700,    2, 0x0a /* Public */,
      95,    1,  703,    2, 0x0a /* Public */,
      96,    1,  706,    2, 0x0a /* Public */,
      97,    1,  709,    2, 0x0a /* Public */,
      98,    1,  712,    2, 0x0a /* Public */,
      99,    1,  715,    2, 0x0a /* Public */,
     100,    1,  718,    2, 0x0a /* Public */,
     101,    1,  721,    2, 0x0a /* Public */,
     102,    1,  724,    2, 0x0a /* Public */,
     103,    1,  727,    2, 0x0a /* Public */,
     104,    1,  730,    2, 0x0a /* Public */,
     105,    1,  733,    2, 0x0a /* Public */,
     106,    1,  736,    2, 0x0a /* Public */,
     107,    1,  739,    2, 0x0a /* Public */,
     108,    1,  742,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    3,    4,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    6,    7,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::Int,   11,
    QMetaType::Void, QMetaType::QString, QMetaType::QString, QMetaType::QString,    6,   13,   14,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    6,    7,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    6,   17,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    6,   19,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    9,   21,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    9,   26,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    9,   28,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    9,   35,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString, QMetaType::QString, QMetaType::QString,    6,   39,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    6,   44,
    QMetaType::Void, QMetaType::QString,   46,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,   51,
    QMetaType::Void, QMetaType::QString,   53,
    QMetaType::Void, QMetaType::QString,   55,
    QMetaType::Void, QMetaType::QString,    7,
    QMetaType::Void, QMetaType::QString,   58,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,   61,
    QMetaType::Void, QMetaType::QString,   39,
    QMetaType::Void, QMetaType::QString,    7,
    QMetaType::Void, QMetaType::QString,   58,
    QMetaType::Void, QMetaType::QString,    9,

 // slots: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    3,    4,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    6,    7,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::Int,   11,
    QMetaType::Void, QMetaType::QString, QMetaType::QString, QMetaType::QString,    6,   13,   14,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    6,    7,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    6,   17,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    6,   19,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    9,   21,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    9,   26,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    9,   28,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    9,   35,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString, QMetaType::QString, QMetaType::QString,    6,   39,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    6,   44,
    QMetaType::Void, QMetaType::QString,   46,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,   51,
    QMetaType::Void, QMetaType::QString,   53,
    QMetaType::Void, QMetaType::QString,   54,
    QMetaType::Void, QMetaType::QString,    7,
    QMetaType::Void, QMetaType::QString,   57,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString,  102,
    QMetaType::Void, QMetaType::QString,   38,
    QMetaType::Void, QMetaType::QString,    7,
    QMetaType::Void, QMetaType::QString,   57,
    QMetaType::Void, QMetaType::QString,    9,

       0        // eod
};

void notification::Notification::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        Notification *_t = static_cast<Notification *>(_o);
        switch (_id) {
        case 0: _t->presentationStatusChanged((*reinterpret_cast< QString(*)>(_a[1])),(*reinterpret_cast< QString(*)>(_a[2]))); break;
        case 1: _t->broadcastDataChanged((*reinterpret_cast< QString(*)>(_a[1])),(*reinterpret_cast< QString(*)>(_a[2]))); break;
        case 2: _t->tdtChanged((*reinterpret_cast< QString(*)>(_a[1]))); break;
        case 3: _t->totChanged((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 4: _t->recordStatusChanged((*reinterpret_cast< QString(*)>(_a[1])),(*reinterpret_cast< QString(*)>(_a[2])),(*reinterpret_cast< QString(*)>(_a[3]))); break;
        case 5: _t->caStatusChanged((*reinterpret_cast< QString(*)>(_a[1])),(*reinterpret_cast< QString(*)>(_a[2]))); break;
        case 6: _t->conflict((*reinterpret_cast< QString(*)>(_a[1])),(*reinterpret_cast< QString(*)>(_a[2]))); break;
        case 7: _t->interactiveStatusChanged((*reinterpret_cast< QString(*)>(_a[1])),(*reinterpret_cast< QString(*)>(_a[2]))); break;
        case 8: _t->mediaGatewayStatusChanged((*reinterpret_cast< QString(*)>(_a[1])),(*reinterpret_cast< QString(*)>(_a[2]))); break;
        case 9: _t->wifiStatusChanged((*reinterpret_cast< QString(*)>(_a[1]))); break;
        case 10: _t->networkStatusChanged((*reinterpret_cast< QString(*)>(_a[1]))); break;
        case 11: _t->nwmStatusChanged((*reinterpret_cast< QString(*)>(_a[1]))); break;
        case 12: _t->deviceInfoStatusChanged((*reinterpret_cast< QString(*)>(_a[1])),(*reinterpret_cast< QString(*)>(_a[2]))); break;
        case 13: _t->pingStatusChanged((*reinterpret_cast< QString(*)>(_a[1])),(*reinterpret_cast< QString(*)>(_a[2]))); break;
        case 14: _t->autoStandbyStatusChanged((*reinterpret_cast< QString(*)>(_a[1]))); break;
        case 15: _t->ceScheduleRebootStatusChanged((*reinterpret_cast< QString(*)>(_a[1]))); break;
        case 16: _t->downloadSnoozeStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 17: _t->signalQualityStatusChanged((*reinterpret_cast< QString(*)>(_a[1]))); break;
        case 18: _t->signalStatusChanged((*reinterpret_cast< QString(*)>(_a[1]))); break;
        case 19: _t->bluetoothStatusChanged((*reinterpret_cast< QString(*)>(_a[1])),(*reinterpret_cast< QString(*)>(_a[2]))); break;
        case 20: _t->mgwSysStateChanged((*reinterpret_cast< QString(*)>(_a[1]))); break;
        case 21: _t->deviceThermalStateChanged((*reinterpret_cast< QString(*)>(_a[1]))); break;
        case 22: _t->caSystemStatusChanged((*reinterpret_cast< QString(*)>(_a[1])),(*reinterpret_cast< QString(*)>(_a[2])),(*reinterpret_cast< QString(*)>(_a[3]))); break;
        case 23: _t->systemStateChanged((*reinterpret_cast< QString(*)>(_a[1]))); break;
        case 24: _t->storageDeviceStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 25: _t->deviceConnectionStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 26: _t->subscriptionExpiryStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 27: _t->reminderEventReceived((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 28: _t->bmailStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 29: _t->dcssReprogramStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 30: _t->networkScanStateChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 31: _t->newProgramEventReceived((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 32: _t->provisionStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 33: _t->customerInfoChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 34: _t->batteryStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 35: _t->rcuOtaInfoChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 36: _t->tuneToBatNotification((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 37: _t->qrCodeResponseRecieved((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 38: _t->watermarkEventReceived((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 39: _t->vwsEventChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 40: _t->commercialIconInfoChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 41: _t->transientSignalStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 42: _t->onPresentationStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 43: _t->onBroadcastDataChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 44: _t->onTdtChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 45: _t->onTotChanged((*reinterpret_cast< const int(*)>(_a[1]))); break;
        case 46: _t->onRecordStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3]))); break;
        case 47: _t->onCAStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 48: _t->onConflict((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 49: _t->onInteractiveStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 50: _t->onMediaGatewayStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 51: _t->onWifiStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 52: _t->onNetworkStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 53: _t->onNWMStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 54: _t->onDeviceInfoStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 55: _t->onPingStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 56: _t->onAutoStandbyStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 57: _t->onCEScheduleRebootStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 58: _t->onDownloadSnoozeStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 59: _t->onSignalQualityStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 60: _t->onSignalStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 61: _t->onBluetoothStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 62: _t->onMGWSysStateChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 63: _t->onDeviceThermalStateChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 64: _t->onCASystemStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3]))); break;
        case 65: _t->onSystemStateChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 66: _t->onStorageDeviceStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 67: _t->onDeviceConnectionStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 68: _t->onSubscriptionExpiryStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 69: _t->onReminderEventReceived((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 70: _t->onBmailStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 71: _t->onDcssReprogramStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 72: _t->onNetworkScanStateChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 73: _t->onNewProgramEventReceived((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 74: _t->onProvisionStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 75: _t->onCustomerInfoChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 76: _t->onBatteryStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 77: _t->onRcuOtaInfoChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 78: _t->onTuneToBatNotification((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 79: _t->onQRCodeResponseRecieved((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 80: _t->onWatermarkEventReceived((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 81: _t->onVWSEventChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 82: _t->onCommercialIconInfoChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 83: _t->onTransientSignalStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (Notification::*_t)(QString , QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::presentationStatusChanged)) {
                *result = 0;
            }
        }
        {
            typedef void (Notification::*_t)(QString , QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::broadcastDataChanged)) {
                *result = 1;
            }
        }
        {
            typedef void (Notification::*_t)(QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::tdtChanged)) {
                *result = 2;
            }
        }
        {
            typedef void (Notification::*_t)(int );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::totChanged)) {
                *result = 3;
            }
        }
        {
            typedef void (Notification::*_t)(QString , QString , QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::recordStatusChanged)) {
                *result = 4;
            }
        }
        {
            typedef void (Notification::*_t)(QString , QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::caStatusChanged)) {
                *result = 5;
            }
        }
        {
            typedef void (Notification::*_t)(QString , QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::conflict)) {
                *result = 6;
            }
        }
        {
            typedef void (Notification::*_t)(QString , QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::interactiveStatusChanged)) {
                *result = 7;
            }
        }
        {
            typedef void (Notification::*_t)(QString , QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::mediaGatewayStatusChanged)) {
                *result = 8;
            }
        }
        {
            typedef void (Notification::*_t)(QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::wifiStatusChanged)) {
                *result = 9;
            }
        }
        {
            typedef void (Notification::*_t)(QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::networkStatusChanged)) {
                *result = 10;
            }
        }
        {
            typedef void (Notification::*_t)(QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::nwmStatusChanged)) {
                *result = 11;
            }
        }
        {
            typedef void (Notification::*_t)(QString , QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::deviceInfoStatusChanged)) {
                *result = 12;
            }
        }
        {
            typedef void (Notification::*_t)(QString , QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::pingStatusChanged)) {
                *result = 13;
            }
        }
        {
            typedef void (Notification::*_t)(QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::autoStandbyStatusChanged)) {
                *result = 14;
            }
        }
        {
            typedef void (Notification::*_t)(QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::ceScheduleRebootStatusChanged)) {
                *result = 15;
            }
        }
        {
            typedef void (Notification::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::downloadSnoozeStatusChanged)) {
                *result = 16;
            }
        }
        {
            typedef void (Notification::*_t)(QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::signalQualityStatusChanged)) {
                *result = 17;
            }
        }
        {
            typedef void (Notification::*_t)(QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::signalStatusChanged)) {
                *result = 18;
            }
        }
        {
            typedef void (Notification::*_t)(QString , QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::bluetoothStatusChanged)) {
                *result = 19;
            }
        }
        {
            typedef void (Notification::*_t)(QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::mgwSysStateChanged)) {
                *result = 20;
            }
        }
        {
            typedef void (Notification::*_t)(QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::deviceThermalStateChanged)) {
                *result = 21;
            }
        }
        {
            typedef void (Notification::*_t)(QString , QString , QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::caSystemStatusChanged)) {
                *result = 22;
            }
        }
        {
            typedef void (Notification::*_t)(QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::systemStateChanged)) {
                *result = 23;
            }
        }
        {
            typedef void (Notification::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::storageDeviceStatusChanged)) {
                *result = 24;
            }
        }
        {
            typedef void (Notification::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::deviceConnectionStatusChanged)) {
                *result = 25;
            }
        }
        {
            typedef void (Notification::*_t)(const QString & , const QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::subscriptionExpiryStatusChanged)) {
                *result = 26;
            }
        }
        {
            typedef void (Notification::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::reminderEventReceived)) {
                *result = 27;
            }
        }
        {
            typedef void (Notification::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::bmailStatusChanged)) {
                *result = 28;
            }
        }
        {
            typedef void (Notification::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::dcssReprogramStatusChanged)) {
                *result = 29;
            }
        }
        {
            typedef void (Notification::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::networkScanStateChanged)) {
                *result = 30;
            }
        }
        {
            typedef void (Notification::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::newProgramEventReceived)) {
                *result = 31;
            }
        }
        {
            typedef void (Notification::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::provisionStatusChanged)) {
                *result = 32;
            }
        }
        {
            typedef void (Notification::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::customerInfoChanged)) {
                *result = 33;
            }
        }
        {
            typedef void (Notification::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::batteryStatusChanged)) {
                *result = 34;
            }
        }
        {
            typedef void (Notification::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::rcuOtaInfoChanged)) {
                *result = 35;
            }
        }
        {
            typedef void (Notification::*_t)(const QString );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::tuneToBatNotification)) {
                *result = 36;
            }
        }
        {
            typedef void (Notification::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::qrCodeResponseRecieved)) {
                *result = 37;
            }
        }
        {
            typedef void (Notification::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::watermarkEventReceived)) {
                *result = 38;
            }
        }
        {
            typedef void (Notification::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::vwsEventChanged)) {
                *result = 39;
            }
        }
        {
            typedef void (Notification::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::commercialIconInfoChanged)) {
                *result = 40;
            }
        }
        {
            typedef void (Notification::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&Notification::transientSignalStatusChanged)) {
                *result = 41;
            }
        }
    }
}

const QMetaObject notification::Notification::staticMetaObject = {
    { &QObject::staticMetaObject, qt_meta_stringdata_notification__Notification.data,
      qt_meta_data_notification__Notification,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *notification::Notification::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *notification::Notification::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_notification__Notification.stringdata))
        return static_cast<void*>(const_cast< Notification*>(this));
    return QObject::qt_metacast(_clname);
}

int notification::Notification::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 84)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 84;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 84)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 84;
    }
    return _id;
}

// SIGNAL 0
void notification::Notification::presentationStatusChanged(QString _t1, QString _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void notification::Notification::broadcastDataChanged(QString _t1, QString _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void notification::Notification::tdtChanged(QString _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void notification::Notification::totChanged(int _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void notification::Notification::recordStatusChanged(QString _t1, QString _t2, QString _t3)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)), const_cast<void*>(reinterpret_cast<const void*>(&_t3)) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}

// SIGNAL 5
void notification::Notification::caStatusChanged(QString _t1, QString _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 5, _a);
}

// SIGNAL 6
void notification::Notification::conflict(QString _t1, QString _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 6, _a);
}

// SIGNAL 7
void notification::Notification::interactiveStatusChanged(QString _t1, QString _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 7, _a);
}

// SIGNAL 8
void notification::Notification::mediaGatewayStatusChanged(QString _t1, QString _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 8, _a);
}

// SIGNAL 9
void notification::Notification::wifiStatusChanged(QString _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 9, _a);
}

// SIGNAL 10
void notification::Notification::networkStatusChanged(QString _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 10, _a);
}

// SIGNAL 11
void notification::Notification::nwmStatusChanged(QString _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 11, _a);
}

// SIGNAL 12
void notification::Notification::deviceInfoStatusChanged(QString _t1, QString _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 12, _a);
}

// SIGNAL 13
void notification::Notification::pingStatusChanged(QString _t1, QString _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 13, _a);
}

// SIGNAL 14
void notification::Notification::autoStandbyStatusChanged(QString _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 14, _a);
}

// SIGNAL 15
void notification::Notification::ceScheduleRebootStatusChanged(QString _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 15, _a);
}

// SIGNAL 16
void notification::Notification::downloadSnoozeStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 16, _a);
}

// SIGNAL 17
void notification::Notification::signalQualityStatusChanged(QString _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 17, _a);
}

// SIGNAL 18
void notification::Notification::signalStatusChanged(QString _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 18, _a);
}

// SIGNAL 19
void notification::Notification::bluetoothStatusChanged(QString _t1, QString _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 19, _a);
}

// SIGNAL 20
void notification::Notification::mgwSysStateChanged(QString _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 20, _a);
}

// SIGNAL 21
void notification::Notification::deviceThermalStateChanged(QString _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 21, _a);
}

// SIGNAL 22
void notification::Notification::caSystemStatusChanged(QString _t1, QString _t2, QString _t3)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)), const_cast<void*>(reinterpret_cast<const void*>(&_t3)) };
    QMetaObject::activate(this, &staticMetaObject, 22, _a);
}

// SIGNAL 23
void notification::Notification::systemStateChanged(QString _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 23, _a);
}

// SIGNAL 24
void notification::Notification::storageDeviceStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 24, _a);
}

// SIGNAL 25
void notification::Notification::deviceConnectionStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 25, _a);
}

// SIGNAL 26
void notification::Notification::subscriptionExpiryStatusChanged(const QString & _t1, const QString _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 26, _a);
}

// SIGNAL 27
void notification::Notification::reminderEventReceived(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 27, _a);
}

// SIGNAL 28
void notification::Notification::bmailStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 28, _a);
}

// SIGNAL 29
void notification::Notification::dcssReprogramStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 29, _a);
}

// SIGNAL 30
void notification::Notification::networkScanStateChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 30, _a);
}

// SIGNAL 31
void notification::Notification::newProgramEventReceived(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 31, _a);
}

// SIGNAL 32
void notification::Notification::provisionStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 32, _a);
}

// SIGNAL 33
void notification::Notification::customerInfoChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 33, _a);
}

// SIGNAL 34
void notification::Notification::batteryStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 34, _a);
}

// SIGNAL 35
void notification::Notification::rcuOtaInfoChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 35, _a);
}

// SIGNAL 36
void notification::Notification::tuneToBatNotification(const QString _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 36, _a);
}

// SIGNAL 37
void notification::Notification::qrCodeResponseRecieved(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 37, _a);
}

// SIGNAL 38
void notification::Notification::watermarkEventReceived(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 38, _a);
}

// SIGNAL 39
void notification::Notification::vwsEventChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 39, _a);
}

// SIGNAL 40
void notification::Notification::commercialIconInfoChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 40, _a);
}

// SIGNAL 41
void notification::Notification::transientSignalStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 41, _a);
}

// SIGNAL 42
void notification::Notification::subscriptionRenewalCodeResponseReceived(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 41, _a);
}
QT_END_MOC_NAMESPACE
