/****************************************************************************
** Meta object code from reading C++ file 'ConvivaLoggingProxy.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.4.1)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "ConvivaLoggingProxy.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'ConvivaLoggingProxy.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.4.1. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
struct qt_meta_stringdata_ConvivaLoggingProxy_t {
    QByteArrayData data[21];
    char stringdata[361];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_ConvivaLoggingProxy_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_ConvivaLoggingProxy_t qt_meta_stringdata_ConvivaLoggingProxy = {
    {
QT_MOC_LITERAL(0, 0, 19),   // "ConvivaLoggingProxy"
QT_MOC_LITERAL(1, 20, 34),  // "parseAdditionalContentMetadataSlot"
QT_MOC_LITERAL(2, 55, 0),   // ""
QT_MOC_LITERAL(3, 56, 25),  // "parseVodAssetMetadataSlot"
QT_MOC_LITERAL(4, 82, 38),  // "parseHDMISmartcardIdAndNetworkInfoSlot"
QT_MOC_LITERAL(5, 121, 28), // "parseExtendedNetworkInfoSlot"
QT_MOC_LITERAL(6, 150, 21), // "processDeviceInfoJson"
QT_MOC_LITERAL(7, 172, 14), // "deviceInfoJson"
QT_MOC_LITERAL(8, 187, 25), // "onConnectionStatusChanged"
QT_MOC_LITERAL(9, 213, 20), // "nwStatusChangedEvent"
QT_MOC_LITERAL(10, 234, 15), // "logReceivedSlot"
QT_MOC_LITERAL(11, 250, 8),  // "category"
QT_MOC_LITERAL(12, 259, 5),  // "event"
QT_MOC_LITERAL(13, 265, 5),  // "level"
QT_MOC_LITERAL(14, 271, 3),  // "msg"
QT_MOC_LITERAL(15, 275, 10), // "setDepMode"
QT_MOC_LITERAL(16, 286, 7),  // "depMode"
QT_MOC_LITERAL(17, 294, 16), // "notifyDeviceInfo"
QT_MOC_LITERAL(18, 311, 7),  // "payload"
QT_MOC_LITERAL(19, 319, 16), // "handleCrashEvent"
QT_MOC_LITERAL(20, 336, 24)  // "onCrashEventTimerExpired"

    },
    "ConvivaLoggingProxy\0parseAdditionalContentMetadataSlot\0"
    "\0parseVodAssetMetadataSlot\0"
    "parseHDMISmartcardIdAndNetworkInfoSlot\0"
    "parseExtendedNetworkInfoSlot\0"
    "processDeviceInfoJson\0deviceInfoJson\0"
    "onConnectionStatusChanged\0nwStatusChangedEvent\0"
    "logReceivedSlot\0category\0event\0level\0msg\0"
    "setDepMode\0depMode\0notifyDeviceInfo\0payload\0"
    "handleCrashEvent\0onCrashEventTimerExpired"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_ConvivaLoggingProxy[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
      11,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

 // slots: name, argc, parameters, tag, flags
       1,    0,   69,    2, 0x0a /* Public */,
       3,    0,   70,    2, 0x0a /* Public */,
       4,    0,   71,    2, 0x0a /* Public */,
       5,    0,   72,    2, 0x0a /* Public */,
       6,    1,   73,    2, 0x0a /* Public */,
       8,    1,   76,    2, 0x0a /* Public */,
      10,    4,   79,    2, 0x0a /* Public */,
      15,    1,   88,    2, 0x0a /* Public */,
      17,    1,   91,    2, 0x0a /* Public */,
      19,    0,   94,    2, 0x0a /* Public */,
      20,    0,   95,    2, 0x0a /* Public */,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QByteArray,    7,
    QMetaType::Void, QMetaType::QString,    9,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,
        QMetaType::Int, QMetaType::QString,   11,   12,   13,   14,
    QMetaType::Void, QMetaType::QString,   16,
    QMetaType::Void, QMetaType::QString,   18,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void ConvivaLoggingProxy::qt_static_metacall(QObject *_o,
    QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        ConvivaLoggingProxy *_t = static_cast<ConvivaLoggingProxy *>(_o);
        switch (_id) {
        case 0: _t->parseAdditionalContentMetadataSlot(); break;
        case 1: _t->parseVodAssetMetadataSlot(); break;
        case 2: _t->parseHDMISmartcardIdAndNetworkInfoSlot(); break;
        case 3: _t->parseExtendedNetworkInfoSlot(); break;
        case 4: _t->processDeviceInfoJson(
            (*reinterpret_cast< const QByteArray(*)>(_a[1]))); break;
        case 5: _t->onConnectionStatusChanged(
            (*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 6: _t->logReceivedSlot(
            (*reinterpret_cast< const QString(*)>(_a[1])),
            (*reinterpret_cast< const QString(*)>(_a[2])),
            (*reinterpret_cast< const qint32(*)>(_a[3])),
            (*reinterpret_cast< const QString(*)>(_a[4]))); break;
        case 7: _t->setDepMode(
            (*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 8: _t->notifyDeviceInfo(
            (*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 9: _t->handleCrashEvent(); break;
        case 10: _t->onCrashEventTimerExpired(); break;
        default: ;
        }
    }
}

const QMetaObject ConvivaLoggingProxy::staticMetaObject = {
    { &QObject::staticMetaObject,
      qt_meta_stringdata_ConvivaLoggingProxy.data,
      qt_meta_data_ConvivaLoggingProxy,
      qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *ConvivaLoggingProxy::metaObject() const
{
    return QObject::d_ptr->metaObject
        ? QObject::d_ptr->dynamicMetaObject()
        : &staticMetaObject;
}

void *ConvivaLoggingProxy::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname,
        qt_meta_stringdata_ConvivaLoggingProxy.stringdata))
        return static_cast<void*>(const_cast< ConvivaLoggingProxy*>(this));
    return QObject::qt_metacast(_clname);
}

int ConvivaLoggingProxy::qt_metacall(QMetaObject::Call _c,
    int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 11)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 11;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 11)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 11;
    }
    return _id;
}
QT_END_MOC_NAMESPACE
