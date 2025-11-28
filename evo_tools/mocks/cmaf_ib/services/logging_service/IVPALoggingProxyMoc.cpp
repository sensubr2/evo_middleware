/****************************************************************************
** Meta object code from reading C++ file 'IVPALoggingProxy.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.4.1)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "IVPALoggingProxy.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'IVPALoggingProxy.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.4.1. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
struct qt_meta_stringdata_IVPALoggingProxy_t {
    QByteArrayData data[21];
    char stringdata[307];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_IVPALoggingProxy_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_IVPALoggingProxy_t qt_meta_stringdata_IVPALoggingProxy = {
    {
QT_MOC_LITERAL(0, 0, 16), // "IVPALoggingProxy"
QT_MOC_LITERAL(1, 17, 21), // "processDeviceInfoJson"
QT_MOC_LITERAL(2, 39, 0), // ""
QT_MOC_LITERAL(3, 40, 14), // "deviceInfoJson"
QT_MOC_LITERAL(4, 55, 25), // "onConnectionStatusChanged"
QT_MOC_LITERAL(5, 81, 20), // "nwStatusChangedEvent"
QT_MOC_LITERAL(6, 102, 15), // "logReceivedSlot"
QT_MOC_LITERAL(7, 118, 8), // "category"
QT_MOC_LITERAL(8, 127, 5), // "event"
QT_MOC_LITERAL(9, 133, 5), // "level"
QT_MOC_LITERAL(10, 139, 3), // "msg"
QT_MOC_LITERAL(11, 143, 10), // "setDepMode"
QT_MOC_LITERAL(12, 154, 4), // "mode"
QT_MOC_LITERAL(13, 159, 20), // "raiseUploadEventSlot"
QT_MOC_LITERAL(14, 180, 23), // "raiseHeartbeatEventSlot"
QT_MOC_LITERAL(15, 204, 19), // "onCERConfigReceived"
QT_MOC_LITERAL(16, 224, 20), // "onJSONUploadFinished"
QT_MOC_LITERAL(17, 245, 24), // "onSettingsUploadFinished"
QT_MOC_LITERAL(18, 270, 16), // "notifyDeviceInfo"
QT_MOC_LITERAL(19, 287, 7), // "payload"
QT_MOC_LITERAL(20, 295, 11) // "eventLogged"

    },
    "IVPALoggingProxy\0processDeviceInfoJson\0"
    "\0deviceInfoJson\0onConnectionStatusChanged\0"
    "nwStatusChangedEvent\0logReceivedSlot\0"
    "category\0event\0level\0msg\0setDepMode\0"
    "mode\0raiseUploadEventSlot\0"
    "raiseHeartbeatEventSlot\0onCERConfigReceived\0"
    "onJSONUploadFinished\0onSettingsUploadFinished\0"
    "notifyDeviceInfo\0payload\0eventLogged"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_IVPALoggingProxy[] = {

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
       1,    1,   69,    2, 0x0a /* Public */,
       4,    1,   72,    2, 0x0a /* Public */,
       6,    4,   75,    2, 0x0a /* Public */,
      11,    1,   84,    2, 0x0a /* Public */,
      13,    0,   87,    2, 0x0a /* Public */,
      14,    0,   88,    2, 0x0a /* Public */,
      15,    0,   89,    2, 0x0a /* Public */,
      16,    0,   90,    2, 0x0a /* Public */,
      17,    0,   91,    2, 0x0a /* Public */,
      18,    1,   92,    2, 0x0a /* Public */,
      20,    1,   95,    2, 0x0a /* Public */,

 // slots: parameters
    QMetaType::Void, QMetaType::QByteArray,    3,
    QMetaType::Void, QMetaType::QString,    5,
    QMetaType::Void, QMetaType::QString, QMetaType::QString, QMetaType::Int, QMetaType::QString,    7,    8,    9,   10,
    QMetaType::Void, QMetaType::QString,   12,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,   19,
    QMetaType::Void, QMetaType::QString,   19,

       0        // eod
};

void IVPALoggingProxy::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        IVPALoggingProxy *_t = static_cast<IVPALoggingProxy *>(_o);
        switch (_id) {
        case 0: _t->processDeviceInfoJson((*reinterpret_cast< const QByteArray(*)>(_a[1]))); break;
        case 1: _t->onConnectionStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 2: _t->logReceivedSlot((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2])),(*reinterpret_cast< const qint32(*)>(_a[3])),(*reinterpret_cast< const QString(*)>(_a[4]))); break;
        case 3: _t->setDepMode((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 4: _t->raiseUploadEventSlot(); break;
        case 5: _t->raiseHeartbeatEventSlot(); break;
        case 6: _t->onCERConfigReceived(); break;
        case 7: _t->onJSONUploadFinished(); break;
        case 8: _t->onSettingsUploadFinished(); break;
        case 9: _t->notifyDeviceInfo((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 10: _t->eventLogged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    }
}

const QMetaObject IVPALoggingProxy::staticMetaObject = {
    { &QObject::staticMetaObject, qt_meta_stringdata_IVPALoggingProxy.data,
      qt_meta_data_IVPALoggingProxy,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *IVPALoggingProxy::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *IVPALoggingProxy::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_IVPALoggingProxy.stringdata))
        return static_cast<void*>(const_cast< IVPALoggingProxy*>(this));
    return QObject::qt_metacast(_clname);
}

int IVPALoggingProxy::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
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
