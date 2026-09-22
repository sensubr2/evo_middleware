/****************************************************************************
** Meta object code from reading C++ file 'notification_interface.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.4.1)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "notification_interface.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'notification_interface.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.4.1. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
struct qt_meta_stringdata_NotificationAFMSettingsNotifierInterface_t {
    QByteArrayData data[5];
    char stringdata[84];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationAFMSettingsNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationAFMSettingsNotifierInterface_t qt_meta_stringdata_NotificationAFMSettingsNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 40), // "NotificationAFMSettingsNotifi..."
QT_MOC_LITERAL(1, 41, 15), // "settingsChanged"
QT_MOC_LITERAL(2, 57, 0), // ""
QT_MOC_LITERAL(3, 58, 5), // "state"
QT_MOC_LITERAL(4, 64, 19) // "settingsInitialized"

    },
    "NotificationAFMSettingsNotifierInterface\0"
    "settingsChanged\0\0state\0settingsInitialized"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationAFMSettingsNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       2,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       2,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   24,    2, 0x06 /* Public */,
       4,    1,   27,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationAFMSettingsNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationAFMSettingsNotifierInterface *_t = static_cast<NotificationAFMSettingsNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->settingsChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 1: _t->settingsInitialized((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationAFMSettingsNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationAFMSettingsNotifierInterface::settingsChanged)) {
                *result = 0;
            }
        }
        {
            typedef void (NotificationAFMSettingsNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationAFMSettingsNotifierInterface::settingsInitialized)) {
                *result = 1;
            }
        }
    }
}

const QMetaObject NotificationAFMSettingsNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationAFMSettingsNotifierInterface.data,
      qt_meta_data_NotificationAFMSettingsNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationAFMSettingsNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationAFMSettingsNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationAFMSettingsNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationAFMSettingsNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationAFMSettingsNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 2)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 2;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 2)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 2;
    }
    return _id;
}

// SIGNAL 0
void NotificationAFMSettingsNotifierInterface::settingsChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void NotificationAFMSettingsNotifierInterface::settingsInitialized(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}
struct qt_meta_stringdata_NotificationAutoStandbyNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[73];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationAutoStandbyNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationAutoStandbyNotifierInterface_t qt_meta_stringdata_NotificationAutoStandbyNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 40), // "NotificationAutoStandbyNotifi..."
QT_MOC_LITERAL(1, 41, 24), // "autoStandbyStatusChanged"
QT_MOC_LITERAL(2, 66, 0), // ""
QT_MOC_LITERAL(3, 67, 5) // "state"

    },
    "NotificationAutoStandbyNotifierInterface\0"
    "autoStandbyStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationAutoStandbyNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationAutoStandbyNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationAutoStandbyNotifierInterface *_t = static_cast<NotificationAutoStandbyNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->autoStandbyStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationAutoStandbyNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationAutoStandbyNotifierInterface::autoStandbyStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationAutoStandbyNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationAutoStandbyNotifierInterface.data,
      qt_meta_data_NotificationAutoStandbyNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationAutoStandbyNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationAutoStandbyNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationAutoStandbyNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationAutoStandbyNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationAutoStandbyNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationAutoStandbyNotifierInterface::autoStandbyStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationBatteryStatusNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[72];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationBatteryStatusNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationBatteryStatusNotifierInterface_t qt_meta_stringdata_NotificationBatteryStatusNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 42), // "NotificationBatteryStatusNoti..."
QT_MOC_LITERAL(1, 43, 20), // "batteryStatusChanged"
QT_MOC_LITERAL(2, 64, 0), // ""
QT_MOC_LITERAL(3, 65, 6) // "status"

    },
    "NotificationBatteryStatusNotifierInterface\0"
    "batteryStatusChanged\0\0status"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationBatteryStatusNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationBatteryStatusNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationBatteryStatusNotifierInterface *_t = static_cast<NotificationBatteryStatusNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->batteryStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationBatteryStatusNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationBatteryStatusNotifierInterface::batteryStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationBatteryStatusNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationBatteryStatusNotifierInterface.data,
      qt_meta_data_NotificationBatteryStatusNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationBatteryStatusNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationBatteryStatusNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationBatteryStatusNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationBatteryStatusNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationBatteryStatusNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationBatteryStatusNotifierInterface::batteryStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationBluetoothNotifierInterface_t {
    QByteArrayData data[5];
    char stringdata[83];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationBluetoothNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationBluetoothNotifierInterface_t qt_meta_stringdata_NotificationBluetoothNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 38), // "NotificationBluetoothNotifier..."
QT_MOC_LITERAL(1, 39, 22), // "bluetoothStatusChanged"
QT_MOC_LITERAL(2, 62, 0), // ""
QT_MOC_LITERAL(3, 63, 5), // "state"
QT_MOC_LITERAL(4, 69, 13) // "bluetoothInfo"

    },
    "NotificationBluetoothNotifierInterface\0"
    "bluetoothStatusChanged\0\0state\0"
    "bluetoothInfo"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationBluetoothNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    3,    4,

       0        // eod
};

void NotificationBluetoothNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationBluetoothNotifierInterface *_t = static_cast<NotificationBluetoothNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->bluetoothStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationBluetoothNotifierInterface::*_t)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationBluetoothNotifierInterface::bluetoothStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationBluetoothNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationBluetoothNotifierInterface.data,
      qt_meta_data_NotificationBluetoothNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationBluetoothNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationBluetoothNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationBluetoothNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationBluetoothNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationBluetoothNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationBluetoothNotifierInterface::bluetoothStatusChanged(const QString & _t1, const QString & _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationBmailStatusNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[67];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationBmailStatusNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationBmailStatusNotifierInterface_t qt_meta_stringdata_NotificationBmailStatusNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 40), // "NotificationBmailStatusNotifi..."
QT_MOC_LITERAL(1, 41, 18), // "bmailStatusChanged"
QT_MOC_LITERAL(2, 60, 0), // ""
QT_MOC_LITERAL(3, 61, 5) // "state"

    },
    "NotificationBmailStatusNotifierInterface\0"
    "bmailStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationBmailStatusNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationBmailStatusNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationBmailStatusNotifierInterface *_t = static_cast<NotificationBmailStatusNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->bmailStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationBmailStatusNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationBmailStatusNotifierInterface::bmailStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationBmailStatusNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationBmailStatusNotifierInterface.data,
      qt_meta_data_NotificationBmailStatusNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationBmailStatusNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationBmailStatusNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationBmailStatusNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationBmailStatusNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationBmailStatusNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationBmailStatusNotifierInterface::bmailStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationBroadcastDataNotifierInterface_t {
    QByteArrayData data[5];
    char stringdata[76];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationBroadcastDataNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationBroadcastDataNotifierInterface_t qt_meta_stringdata_NotificationBroadcastDataNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 42), // "NotificationBroadcastDataNoti..."
QT_MOC_LITERAL(1, 43, 20), // "broadcastDataChanged"
QT_MOC_LITERAL(2, 64, 0), // ""
QT_MOC_LITERAL(3, 65, 4), // "type"
QT_MOC_LITERAL(4, 70, 5) // "state"

    },
    "NotificationBroadcastDataNotifierInterface\0"
    "broadcastDataChanged\0\0type\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationBroadcastDataNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    3,    4,

       0        // eod
};

void NotificationBroadcastDataNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationBroadcastDataNotifierInterface *_t = static_cast<NotificationBroadcastDataNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->broadcastDataChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationBroadcastDataNotifierInterface::*_t)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationBroadcastDataNotifierInterface::broadcastDataChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationBroadcastDataNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationBroadcastDataNotifierInterface.data,
      qt_meta_data_NotificationBroadcastDataNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationBroadcastDataNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationBroadcastDataNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationBroadcastDataNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationBroadcastDataNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationBroadcastDataNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationBroadcastDataNotifierInterface::broadcastDataChanged(const QString & _t1, const QString & _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationCANotifierInterface_t {
    QByteArrayData data[5];
    char stringdata[60];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationCANotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationCANotifierInterface_t qt_meta_stringdata_NotificationCANotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 31), // "NotificationCANotifierInterface"
QT_MOC_LITERAL(1, 32, 15), // "caStatusChanged"
QT_MOC_LITERAL(2, 48, 0), // ""
QT_MOC_LITERAL(3, 49, 4), // "type"
QT_MOC_LITERAL(4, 54, 5) // "state"

    },
    "NotificationCANotifierInterface\0"
    "caStatusChanged\0\0type\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationCANotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    3,    4,

       0        // eod
};

void NotificationCANotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationCANotifierInterface *_t = static_cast<NotificationCANotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->caStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationCANotifierInterface::*_t)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationCANotifierInterface::caStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationCANotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationCANotifierInterface.data,
      qt_meta_data_NotificationCANotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationCANotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationCANotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationCANotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationCANotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationCANotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationCANotifierInterface::caStatusChanged(const QString & _t1, const QString & _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationCASystemNotifierInterface_t {
    QByteArrayData data[6];
    char stringdata[78];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationCASystemNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationCASystemNotifierInterface_t qt_meta_stringdata_NotificationCASystemNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 37), // "NotificationCASystemNotifierI..."
QT_MOC_LITERAL(1, 38, 21), // "caSystemStatusChanged"
QT_MOC_LITERAL(2, 60, 0), // ""
QT_MOC_LITERAL(3, 61, 4), // "type"
QT_MOC_LITERAL(4, 66, 5), // "event"
QT_MOC_LITERAL(5, 72, 5) // "state"

    },
    "NotificationCASystemNotifierInterface\0"
    "caSystemStatusChanged\0\0type\0event\0"
    "state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationCASystemNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    3,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString, QMetaType::QString,    3,    4,    5,

       0        // eod
};

void NotificationCASystemNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationCASystemNotifierInterface *_t = static_cast<NotificationCASystemNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->caSystemStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationCASystemNotifierInterface::*_t)(const QString & , const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationCASystemNotifierInterface::caSystemStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationCASystemNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationCASystemNotifierInterface.data,
      qt_meta_data_NotificationCASystemNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationCASystemNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationCASystemNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationCASystemNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationCASystemNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationCASystemNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationCASystemNotifierInterface::caSystemStatusChanged(const QString & _t1, const QString & _t2, const QString & _t3)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)), const_cast<void*>(reinterpret_cast<const void*>(&_t3)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationCEScheduleRebootNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[83];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationCEScheduleRebootNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationCEScheduleRebootNotifierInterface_t qt_meta_stringdata_NotificationCEScheduleRebootNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 45), // "NotificationCEScheduleRebo..."
QT_MOC_LITERAL(1, 46, 29), // "ceScheduleRebootStatusChanged"
QT_MOC_LITERAL(2, 76, 0), // ""
QT_MOC_LITERAL(3, 77, 5) // "state"

    },
    "NotificationCEScheduleRebootNotifierInterface\0"
    "ceScheduleRebootStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationCEScheduleRebootNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationCEScheduleRebootNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationCEScheduleRebootNotifierInterface *_t = static_cast<NotificationCEScheduleRebootNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->ceScheduleRebootStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationCEScheduleRebootNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationCEScheduleRebootNotifierInterface::ceScheduleRebootStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationCEScheduleRebootNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationCEScheduleRebootNotifierInterface.data,
      qt_meta_data_NotificationCEScheduleRebootNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationCEScheduleRebootNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationCEScheduleRebootNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationCEScheduleRebootNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationCEScheduleRebootNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationCEScheduleRebootNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationCEScheduleRebootNotifierInterface::ceScheduleRebootStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationCommercialIconInfoInterface_t {
    QByteArrayData data[4];
    char stringdata[72];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationCommercialIconInfoInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationCommercialIconInfoInterface_t qt_meta_stringdata_NotificationCommercialIconInfoInterface = {
    {
QT_MOC_LITERAL(0, 0, 39), // "NotificationCommercialIconInf..."
QT_MOC_LITERAL(1, 40, 25), // "commercialIconInfoChanged"
QT_MOC_LITERAL(2, 66, 0), // ""
QT_MOC_LITERAL(3, 67, 4) // "info"

    },
    "NotificationCommercialIconInfoInterface\0"
    "commercialIconInfoChanged\0\0info"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationCommercialIconInfoInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationCommercialIconInfoInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationCommercialIconInfoInterface *_t = static_cast<NotificationCommercialIconInfoInterface *>(_o);
        switch (_id) {
        case 0: _t->commercialIconInfoChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationCommercialIconInfoInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationCommercialIconInfoInterface::commercialIconInfoChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationCommercialIconInfoInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationCommercialIconInfoInterface.data,
      qt_meta_data_NotificationCommercialIconInfoInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationCommercialIconInfoInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationCommercialIconInfoInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationCommercialIconInfoInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationCommercialIconInfoInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationCommercialIconInfoInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationCommercialIconInfoInterface::commercialIconInfoChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationConflictNotifierInterface_t {
    QByteArrayData data[5];
    char stringdata[66];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationConflictNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationConflictNotifierInterface_t qt_meta_stringdata_NotificationConflictNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 37), // "NotificationConflictNotifierI..."
QT_MOC_LITERAL(1, 38, 8), // "conflict"
QT_MOC_LITERAL(2, 47, 0), // ""
QT_MOC_LITERAL(3, 48, 4), // "type"
QT_MOC_LITERAL(4, 53, 12) // "conflictInfo"

    },
    "NotificationConflictNotifierInterface\0"
    "conflict\0\0type\0conflictInfo"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationConflictNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    3,    4,

       0        // eod
};

void NotificationConflictNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationConflictNotifierInterface *_t = static_cast<NotificationConflictNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->conflict((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationConflictNotifierInterface::*_t)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationConflictNotifierInterface::conflict)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationConflictNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationConflictNotifierInterface.data,
      qt_meta_data_NotificationConflictNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationConflictNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationConflictNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationConflictNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationConflictNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationConflictNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationConflictNotifierInterface::conflict(const QString & _t1, const QString & _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationCustomerInfoNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[76];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationCustomerInfoNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationCustomerInfoNotifierInterface_t qt_meta_stringdata_NotificationCustomerInfoNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 41), // "NotificationCustomerInfoNotif..."
QT_MOC_LITERAL(1, 42, 19), // "customerInfoChanged"
QT_MOC_LITERAL(2, 62, 0), // ""
QT_MOC_LITERAL(3, 63, 12) // "customerInfo"

    },
    "NotificationCustomerInfoNotifierInterface\0"
    "customerInfoChanged\0\0customerInfo"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationCustomerInfoNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationCustomerInfoNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationCustomerInfoNotifierInterface *_t = static_cast<NotificationCustomerInfoNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->customerInfoChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationCustomerInfoNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationCustomerInfoNotifierInterface::customerInfoChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationCustomerInfoNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationCustomerInfoNotifierInterface.data,
      qt_meta_data_NotificationCustomerInfoNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationCustomerInfoNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationCustomerInfoNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationCustomerInfoNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationCustomerInfoNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationCustomerInfoNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationCustomerInfoNotifierInterface::customerInfoChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationDcssReprogramStatusNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[83];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationDcssReprogramStatusNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationDcssReprogramStatusNotifierInterface_t qt_meta_stringdata_NotificationDcssReprogramStatusNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 48), // "NotificationDcssReprogramStat..."
QT_MOC_LITERAL(1, 49, 26), // "dcssReprogramStatusChanged"
QT_MOC_LITERAL(2, 76, 0), // ""
QT_MOC_LITERAL(3, 77, 5) // "state"

    },
    "NotificationDcssReprogramStatusNotifierInterface\0"
    "dcssReprogramStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationDcssReprogramStatusNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationDcssReprogramStatusNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationDcssReprogramStatusNotifierInterface *_t = static_cast<NotificationDcssReprogramStatusNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->dcssReprogramStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationDcssReprogramStatusNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationDcssReprogramStatusNotifierInterface::dcssReprogramStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationDcssReprogramStatusNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationDcssReprogramStatusNotifierInterface.data,
      qt_meta_data_NotificationDcssReprogramStatusNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationDcssReprogramStatusNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationDcssReprogramStatusNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationDcssReprogramStatusNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationDcssReprogramStatusNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationDcssReprogramStatusNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationDcssReprogramStatusNotifierInterface::dcssReprogramStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationDeviceConnectionStatusNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[89];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationDeviceConnectionStatusNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationDeviceConnectionStatusNotifierInterface_t qt_meta_stringdata_NotificationDeviceConnectionStatusNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 51), // "NotificationDeviceConnectionS..."
QT_MOC_LITERAL(1, 52, 29), // "deviceConnectionStatusChanged"
QT_MOC_LITERAL(2, 82, 0), // ""
QT_MOC_LITERAL(3, 83, 5) // "state"

    },
    "NotificationDeviceConnectionStatusNotifierInterface\0"
    "deviceConnectionStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationDeviceConnectionStatusNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationDeviceConnectionStatusNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationDeviceConnectionStatusNotifierInterface *_t = static_cast<NotificationDeviceConnectionStatusNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->deviceConnectionStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationDeviceConnectionStatusNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationDeviceConnectionStatusNotifierInterface::deviceConnectionStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationDeviceConnectionStatusNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationDeviceConnectionStatusNotifierInterface.data,
      qt_meta_data_NotificationDeviceConnectionStatusNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationDeviceConnectionStatusNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationDeviceConnectionStatusNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationDeviceConnectionStatusNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationDeviceConnectionStatusNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationDeviceConnectionStatusNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationDeviceConnectionStatusNotifierInterface::deviceConnectionStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationDeviceInfoNotifierInterface_t {
    QByteArrayData data[5];
    char stringdata[82];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationDeviceInfoNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationDeviceInfoNotifierInterface_t qt_meta_stringdata_NotificationDeviceInfoNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 39), // "NotificationDeviceInfoNotifie..."
QT_MOC_LITERAL(1, 40, 23), // "deviceInfoStatusChanged"
QT_MOC_LITERAL(2, 64, 0), // ""
QT_MOC_LITERAL(3, 65, 5), // "state"
QT_MOC_LITERAL(4, 71, 10) // "deviceInfo"

    },
    "NotificationDeviceInfoNotifierInterface\0"
    "deviceInfoStatusChanged\0\0state\0"
    "deviceInfo"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationDeviceInfoNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    3,    4,

       0        // eod
};

void NotificationDeviceInfoNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationDeviceInfoNotifierInterface *_t = static_cast<NotificationDeviceInfoNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->deviceInfoStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationDeviceInfoNotifierInterface::*_t)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationDeviceInfoNotifierInterface::deviceInfoStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationDeviceInfoNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationDeviceInfoNotifierInterface.data,
      qt_meta_data_NotificationDeviceInfoNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationDeviceInfoNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationDeviceInfoNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationDeviceInfoNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationDeviceInfoNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationDeviceInfoNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationDeviceInfoNotifierInterface::deviceInfoStatusChanged(const QString & _t1, const QString & _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationDeviceThermalStateNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[81];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationDeviceThermalStateNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationDeviceThermalStateNotifierInterface_t qt_meta_stringdata_NotificationDeviceThermalStateNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 47), // "NotificationDeviceThermalStat..."
QT_MOC_LITERAL(1, 48, 25), // "deviceThermalStateChanged"
QT_MOC_LITERAL(2, 74, 0), // ""
QT_MOC_LITERAL(3, 75, 5) // "state"

    },
    "NotificationDeviceThermalStateNotifierInterface\0"
    "deviceThermalStateChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationDeviceThermalStateNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationDeviceThermalStateNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationDeviceThermalStateNotifierInterface *_t = static_cast<NotificationDeviceThermalStateNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->deviceThermalStateChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationDeviceThermalStateNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationDeviceThermalStateNotifierInterface::deviceThermalStateChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationDeviceThermalStateNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationDeviceThermalStateNotifierInterface.data,
      qt_meta_data_NotificationDeviceThermalStateNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationDeviceThermalStateNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationDeviceThermalStateNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationDeviceThermalStateNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationDeviceThermalStateNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationDeviceThermalStateNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationDeviceThermalStateNotifierInterface::deviceThermalStateChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationDownloadSnoozeNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[79];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationDownloadSnoozeNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationDownloadSnoozeNotifierInterface_t qt_meta_stringdata_NotificationDownloadSnoozeNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 43), // "NotificationDownloadSnoozeNot..."
QT_MOC_LITERAL(1, 44, 27), // "downloadSnoozeStatusChanged"
QT_MOC_LITERAL(2, 72, 0), // ""
QT_MOC_LITERAL(3, 73, 5) // "state"

    },
    "NotificationDownloadSnoozeNotifierInterface\0"
    "downloadSnoozeStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationDownloadSnoozeNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationDownloadSnoozeNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationDownloadSnoozeNotifierInterface *_t = static_cast<NotificationDownloadSnoozeNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->downloadSnoozeStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationDownloadSnoozeNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationDownloadSnoozeNotifierInterface::downloadSnoozeStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationDownloadSnoozeNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationDownloadSnoozeNotifierInterface.data,
      qt_meta_data_NotificationDownloadSnoozeNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationDownloadSnoozeNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationDownloadSnoozeNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationDownloadSnoozeNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationDownloadSnoozeNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationDownloadSnoozeNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationDownloadSnoozeNotifierInterface::downloadSnoozeStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationInteractiveNotifierInterface_t {
    QByteArrayData data[5];
    char stringdata[88];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationInteractiveNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationInteractiveNotifierInterface_t qt_meta_stringdata_NotificationInteractiveNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 40), // "NotificationInteractiveNotifi..."
QT_MOC_LITERAL(1, 41, 24), // "interactiveStatusChanged"
QT_MOC_LITERAL(2, 66, 0), // ""
QT_MOC_LITERAL(3, 67, 4), // "type"
QT_MOC_LITERAL(4, 72, 15) // "interactiveInfo"

    },
    "NotificationInteractiveNotifierInterface\0"
    "interactiveStatusChanged\0\0type\0"
    "interactiveInfo"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationInteractiveNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    3,    4,

       0        // eod
};

void NotificationInteractiveNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationInteractiveNotifierInterface *_t = static_cast<NotificationInteractiveNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->interactiveStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationInteractiveNotifierInterface::*_t)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationInteractiveNotifierInterface::interactiveStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationInteractiveNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationInteractiveNotifierInterface.data,
      qt_meta_data_NotificationInteractiveNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationInteractiveNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationInteractiveNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationInteractiveNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationInteractiveNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationInteractiveNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationInteractiveNotifierInterface::interactiveStatusChanged(const QString & _t1, const QString & _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationMGWSysStateNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[67];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationMGWSysStateNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationMGWSysStateNotifierInterface_t qt_meta_stringdata_NotificationMGWSysStateNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 40), // "NotificationMGWSysStateNotifi..."
QT_MOC_LITERAL(1, 41, 18), // "mgwSysStateChanged"
QT_MOC_LITERAL(2, 60, 0), // ""
QT_MOC_LITERAL(3, 61, 5) // "state"

    },
    "NotificationMGWSysStateNotifierInterface\0"
    "mgwSysStateChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationMGWSysStateNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationMGWSysStateNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationMGWSysStateNotifierInterface *_t = static_cast<NotificationMGWSysStateNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->mgwSysStateChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationMGWSysStateNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationMGWSysStateNotifierInterface::mgwSysStateChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationMGWSysStateNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationMGWSysStateNotifierInterface.data,
      qt_meta_data_NotificationMGWSysStateNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationMGWSysStateNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationMGWSysStateNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationMGWSysStateNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationMGWSysStateNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationMGWSysStateNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationMGWSysStateNotifierInterface::mgwSysStateChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationMediaGatewayNotifierInterface_t {
    QByteArrayData data[5];
    char stringdata[89];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationMediaGatewayNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationMediaGatewayNotifierInterface_t qt_meta_stringdata_NotificationMediaGatewayNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 41), // "NotificationMediaGatewayNotif..."
QT_MOC_LITERAL(1, 42, 25), // "mediaGatewayStatusChanged"
QT_MOC_LITERAL(2, 68, 0), // ""
QT_MOC_LITERAL(3, 69, 5), // "state"
QT_MOC_LITERAL(4, 75, 13) // "mgwStatusInfo"

    },
    "NotificationMediaGatewayNotifierInterface\0"
    "mediaGatewayStatusChanged\0\0state\0"
    "mgwStatusInfo"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationMediaGatewayNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    3,    4,

       0        // eod
};

void NotificationMediaGatewayNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationMediaGatewayNotifierInterface *_t = static_cast<NotificationMediaGatewayNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->mediaGatewayStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationMediaGatewayNotifierInterface::*_t)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationMediaGatewayNotifierInterface::mediaGatewayStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationMediaGatewayNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationMediaGatewayNotifierInterface.data,
      qt_meta_data_NotificationMediaGatewayNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationMediaGatewayNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationMediaGatewayNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationMediaGatewayNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationMediaGatewayNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationMediaGatewayNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationMediaGatewayNotifierInterface::mediaGatewayStatusChanged(const QString & _t1, const QString & _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationNWMNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[57];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationNWMNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationNWMNotifierInterface_t qt_meta_stringdata_NotificationNWMNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 32), // "NotificationNWMNotifierInterface"
QT_MOC_LITERAL(1, 33, 16), // "nwmStatusChanged"
QT_MOC_LITERAL(2, 50, 0), // ""
QT_MOC_LITERAL(3, 51, 5) // "state"

    },
    "NotificationNWMNotifierInterface\0"
    "nwmStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationNWMNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationNWMNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationNWMNotifierInterface *_t = static_cast<NotificationNWMNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->nwmStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationNWMNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationNWMNotifierInterface::nwmStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationNWMNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationNWMNotifierInterface.data,
      qt_meta_data_NotificationNWMNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationNWMNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationNWMNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationNWMNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationNWMNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationNWMNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationNWMNotifierInterface::nwmStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationNetworkNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[65];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationNetworkNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationNetworkNotifierInterface_t qt_meta_stringdata_NotificationNetworkNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 36), // "NotificationNetworkNotifierIn..."
QT_MOC_LITERAL(1, 37, 20), // "networkStatusChanged"
QT_MOC_LITERAL(2, 58, 0), // ""
QT_MOC_LITERAL(3, 59, 5) // "state"

    },
    "NotificationNetworkNotifierInterface\0"
    "networkStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationNetworkNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationNetworkNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationNetworkNotifierInterface *_t = static_cast<NotificationNetworkNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->networkStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationNetworkNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationNetworkNotifierInterface::networkStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationNetworkNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationNetworkNotifierInterface.data,
      qt_meta_data_NotificationNetworkNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationNetworkNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationNetworkNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationNetworkNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationNetworkNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationNetworkNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationNetworkNotifierInterface::networkStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationNetworkScanStateNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[77];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationNetworkScanStateNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationNetworkScanStateNotifierInterface_t qt_meta_stringdata_NotificationNetworkScanStateNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 45), // "NotificationNetworkScanStateN..."
QT_MOC_LITERAL(1, 46, 23), // "networkScanStateChanged"
QT_MOC_LITERAL(2, 70, 0), // ""
QT_MOC_LITERAL(3, 71, 5) // "state"

    },
    "NotificationNetworkScanStateNotifierInterface\0"
    "networkScanStateChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationNetworkScanStateNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationNetworkScanStateNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationNetworkScanStateNotifierInterface *_t = static_cast<NotificationNetworkScanStateNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->networkScanStateChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationNetworkScanStateNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationNetworkScanStateNotifierInterface::networkScanStateChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationNetworkScanStateNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationNetworkScanStateNotifierInterface.data,
      qt_meta_data_NotificationNetworkScanStateNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationNetworkScanStateNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationNetworkScanStateNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationNetworkScanStateNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationNetworkScanStateNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationNetworkScanStateNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationNetworkScanStateNotifierInterface::networkScanStateChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationNewProgramEventNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[85];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationNewProgramEventNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationNewProgramEventNotifierInterface_t qt_meta_stringdata_NotificationNewProgramEventNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 44), // "NotificationNewProgramEventNo..."
QT_MOC_LITERAL(1, 45, 23), // "newProgramEventReceived"
QT_MOC_LITERAL(2, 69, 0), // ""
QT_MOC_LITERAL(3, 70, 14) // "serviceDetails"

    },
    "NotificationNewProgramEventNotifierInterface\0"
    "newProgramEventReceived\0\0serviceDetails"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationNewProgramEventNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationNewProgramEventNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationNewProgramEventNotifierInterface *_t = static_cast<NotificationNewProgramEventNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->newProgramEventReceived((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationNewProgramEventNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationNewProgramEventNotifierInterface::newProgramEventReceived)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationNewProgramEventNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationNewProgramEventNotifierInterface.data,
      qt_meta_data_NotificationNewProgramEventNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationNewProgramEventNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationNewProgramEventNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationNewProgramEventNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationNewProgramEventNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationNewProgramEventNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationNewProgramEventNotifierInterface::newProgramEventReceived(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationPingStatusNotifierInterface_t {
    QByteArrayData data[5];
    char stringdata[80];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationPingStatusNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationPingStatusNotifierInterface_t qt_meta_stringdata_NotificationPingStatusNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 39), // "NotificationPingStatusNotifie..."
QT_MOC_LITERAL(1, 40, 17), // "pingStatusChanged"
QT_MOC_LITERAL(2, 58, 0), // ""
QT_MOC_LITERAL(3, 59, 5), // "state"
QT_MOC_LITERAL(4, 65, 14) // "pingStatusInfo"

    },
    "NotificationPingStatusNotifierInterface\0"
    "pingStatusChanged\0\0state\0pingStatusInfo"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationPingStatusNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    3,    4,

       0        // eod
};

void NotificationPingStatusNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationPingStatusNotifierInterface *_t = static_cast<NotificationPingStatusNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->pingStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationPingStatusNotifierInterface::*_t)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationPingStatusNotifierInterface::pingStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationPingStatusNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationPingStatusNotifierInterface.data,
      qt_meta_data_NotificationPingStatusNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationPingStatusNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationPingStatusNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationPingStatusNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationPingStatusNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationPingStatusNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationPingStatusNotifierInterface::pingStatusChanged(const QString & _t1, const QString & _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationPresentationNotifierInterface_t {
    QByteArrayData data[5];
    char stringdata[86];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationPresentationNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationPresentationNotifierInterface_t qt_meta_stringdata_NotificationPresentationNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 41), // "NotificationPresentationNotif..."
QT_MOC_LITERAL(1, 42, 25), // "presentationStatusChanged"
QT_MOC_LITERAL(2, 68, 0), // ""
QT_MOC_LITERAL(3, 69, 5), // "state"
QT_MOC_LITERAL(4, 75, 10) // "statusInfo"

    },
    "NotificationPresentationNotifierInterface\0"
    "presentationStatusChanged\0\0state\0"
    "statusInfo"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationPresentationNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    3,    4,

       0        // eod
};

void NotificationPresentationNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationPresentationNotifierInterface *_t = static_cast<NotificationPresentationNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->presentationStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationPresentationNotifierInterface::*_t)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationPresentationNotifierInterface::presentationStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationPresentationNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationPresentationNotifierInterface.data,
      qt_meta_data_NotificationPresentationNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationPresentationNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationPresentationNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationPresentationNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationPresentationNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationPresentationNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationPresentationNotifierInterface::presentationStatusChanged(const QString & _t1, const QString & _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationProvisionStatusNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[84];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationProvisionStatusNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationProvisionStatusNotifierInterface_t qt_meta_stringdata_NotificationProvisionStatusNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 44), // "NotificationProvisionStatusNo..."
QT_MOC_LITERAL(1, 45, 22), // "provisionStatusChanged"
QT_MOC_LITERAL(2, 68, 0), // ""
QT_MOC_LITERAL(3, 69, 14) // "provStatusInfo"

    },
    "NotificationProvisionStatusNotifierInterface\0"
    "provisionStatusChanged\0\0provStatusInfo"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationProvisionStatusNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationProvisionStatusNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationProvisionStatusNotifierInterface *_t = static_cast<NotificationProvisionStatusNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->provisionStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationProvisionStatusNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationProvisionStatusNotifierInterface::provisionStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationProvisionStatusNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationProvisionStatusNotifierInterface.data,
      qt_meta_data_NotificationProvisionStatusNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationProvisionStatusNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationProvisionStatusNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationProvisionStatusNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationProvisionStatusNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationProvisionStatusNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationProvisionStatusNotifierInterface::provisionStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationQRCodeResponseNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[74];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationQRCodeResponseNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationQRCodeResponseNotifierInterface_t qt_meta_stringdata_NotificationQRCodeResponseNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 43), // "NotificationQRCodeResponseNot..."
QT_MOC_LITERAL(1, 44, 22), // "qrCodeResponseRecieved"
QT_MOC_LITERAL(2, 67, 0), // ""
QT_MOC_LITERAL(3, 68, 5) // "state"

    },
    "NotificationQRCodeResponseNotifierInterface\0"
    "qrCodeResponseRecieved\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationQRCodeResponseNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationQRCodeResponseNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationQRCodeResponseNotifierInterface *_t = static_cast<NotificationQRCodeResponseNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->qrCodeResponseRecieved((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationQRCodeResponseNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationQRCodeResponseNotifierInterface::qrCodeResponseRecieved)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationQRCodeResponseNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationQRCodeResponseNotifierInterface.data,
      qt_meta_data_NotificationQRCodeResponseNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationQRCodeResponseNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationQRCodeResponseNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationQRCodeResponseNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationQRCodeResponseNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationQRCodeResponseNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationQRCodeResponseNotifierInterface::qrCodeResponseRecieved(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationRCUOTAInfoNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[64];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationRCUOTAInfoNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationRCUOTAInfoNotifierInterface_t qt_meta_stringdata_NotificationRCUOTAInfoNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 39), // "NotificationRCUOTAInfoNotifie..."
QT_MOC_LITERAL(1, 40, 17), // "rcuOtaInfoChanged"
QT_MOC_LITERAL(2, 58, 0), // ""
QT_MOC_LITERAL(3, 59, 4) // "info"

    },
    "NotificationRCUOTAInfoNotifierInterface\0"
    "rcuOtaInfoChanged\0\0info"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationRCUOTAInfoNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationRCUOTAInfoNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationRCUOTAInfoNotifierInterface *_t = static_cast<NotificationRCUOTAInfoNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->rcuOtaInfoChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationRCUOTAInfoNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationRCUOTAInfoNotifierInterface::rcuOtaInfoChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationRCUOTAInfoNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationRCUOTAInfoNotifierInterface.data,
      qt_meta_data_NotificationRCUOTAInfoNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationRCUOTAInfoNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationRCUOTAInfoNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationRCUOTAInfoNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationRCUOTAInfoNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationRCUOTAInfoNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationRCUOTAInfoNotifierInterface::rcuOtaInfoChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationRecordStatusNotifierInterface_t {
    QByteArrayData data[6];
    char stringdata[85];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationRecordStatusNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationRecordStatusNotifierInterface_t qt_meta_stringdata_NotificationRecordStatusNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 41), // "NotificationRecordStatusNotif..."
QT_MOC_LITERAL(1, 42, 19), // "recordStatusChanged"
QT_MOC_LITERAL(2, 62, 0), // ""
QT_MOC_LITERAL(3, 63, 4), // "type"
QT_MOC_LITERAL(4, 68, 6), // "reason"
QT_MOC_LITERAL(5, 75, 9) // "contentId"

    },
    "NotificationRecordStatusNotifierInterface\0"
    "recordStatusChanged\0\0type\0reason\0"
    "contentId"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationRecordStatusNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    3,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString, QMetaType::QString,    3,    4,    5,

       0        // eod
};

void NotificationRecordStatusNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationRecordStatusNotifierInterface *_t = static_cast<NotificationRecordStatusNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->recordStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationRecordStatusNotifierInterface::*_t)(const QString & , const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationRecordStatusNotifierInterface::recordStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationRecordStatusNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationRecordStatusNotifierInterface.data,
      qt_meta_data_NotificationRecordStatusNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationRecordStatusNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationRecordStatusNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationRecordStatusNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationRecordStatusNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationRecordStatusNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationRecordStatusNotifierInterface::recordStatusChanged(const QString & _t1, const QString & _t2, const QString & _t3)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)), const_cast<void*>(reinterpret_cast<const void*>(&_t3)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationReminderEventNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[79];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationReminderEventNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationReminderEventNotifierInterface_t qt_meta_stringdata_NotificationReminderEventNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 42), // "NotificationReminderEventNoti..."
QT_MOC_LITERAL(1, 43, 21), // "reminderEventReceived"
QT_MOC_LITERAL(2, 65, 0), // ""
QT_MOC_LITERAL(3, 66, 12) // "eventDetails"

    },
    "NotificationReminderEventNotifierInterface\0"
    "reminderEventReceived\0\0eventDetails"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationReminderEventNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationReminderEventNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationReminderEventNotifierInterface *_t = static_cast<NotificationReminderEventNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->reminderEventReceived((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationReminderEventNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationReminderEventNotifierInterface::reminderEventReceived)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationReminderEventNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationReminderEventNotifierInterface.data,
      qt_meta_data_NotificationReminderEventNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationReminderEventNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationReminderEventNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationReminderEventNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationReminderEventNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationReminderEventNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationReminderEventNotifierInterface::reminderEventReceived(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationSignalQualityNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[77];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationSignalQualityNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationSignalQualityNotifierInterface_t qt_meta_stringdata_NotificationSignalQualityNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 42), // "NotificationSignalQualityNoti..."
QT_MOC_LITERAL(1, 43, 26), // "signalQualityStatusChanged"
QT_MOC_LITERAL(2, 70, 0), // ""
QT_MOC_LITERAL(3, 71, 5) // "state"

    },
    "NotificationSignalQualityNotifierInterface\0"
    "signalQualityStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationSignalQualityNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationSignalQualityNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationSignalQualityNotifierInterface *_t = static_cast<NotificationSignalQualityNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->signalQualityStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationSignalQualityNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationSignalQualityNotifierInterface::signalQualityStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationSignalQualityNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationSignalQualityNotifierInterface.data,
      qt_meta_data_NotificationSignalQualityNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationSignalQualityNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationSignalQualityNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationSignalQualityNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationSignalQualityNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationSignalQualityNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationSignalQualityNotifierInterface::signalQualityStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationSignalStatusNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[69];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationSignalStatusNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationSignalStatusNotifierInterface_t qt_meta_stringdata_NotificationSignalStatusNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 41), // "NotificationSignalStatusNotif..."
QT_MOC_LITERAL(1, 42, 19), // "signalStatusChanged"
QT_MOC_LITERAL(2, 62, 0), // ""
QT_MOC_LITERAL(3, 63, 5) // "state"

    },
    "NotificationSignalStatusNotifierInterface\0"
    "signalStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationSignalStatusNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationSignalStatusNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationSignalStatusNotifierInterface *_t = static_cast<NotificationSignalStatusNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->signalStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationSignalStatusNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationSignalStatusNotifierInterface::signalStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationSignalStatusNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationSignalStatusNotifierInterface.data,
      qt_meta_data_NotificationSignalStatusNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationSignalStatusNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationSignalStatusNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationSignalStatusNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationSignalStatusNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationSignalStatusNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationSignalStatusNotifierInterface::signalStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationStorageDeviceStatusNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[83];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationStorageDeviceStatusNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationStorageDeviceStatusNotifierInterface_t qt_meta_stringdata_NotificationStorageDeviceStatusNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 48), // "NotificationStorageDeviceStat..."
QT_MOC_LITERAL(1, 49, 26), // "storageDeviceStatusChanged"
QT_MOC_LITERAL(2, 76, 0), // ""
QT_MOC_LITERAL(3, 77, 5) // "state"

    },
    "NotificationStorageDeviceStatusNotifierInterface\0"
    "storageDeviceStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationStorageDeviceStatusNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationStorageDeviceStatusNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationStorageDeviceStatusNotifierInterface *_t = static_cast<NotificationStorageDeviceStatusNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->storageDeviceStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationStorageDeviceStatusNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationStorageDeviceStatusNotifierInterface::storageDeviceStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationStorageDeviceStatusNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationStorageDeviceStatusNotifierInterface.data,
      qt_meta_data_NotificationStorageDeviceStatusNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationStorageDeviceStatusNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationStorageDeviceStatusNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationStorageDeviceStatusNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationStorageDeviceStatusNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationStorageDeviceStatusNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationStorageDeviceStatusNotifierInterface::storageDeviceStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationSubscriptionExpiryStatusNotifierInterface_t {
    QByteArrayData data[5];
    char stringdata[106];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationSubscriptionExpiryStatusNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationSubscriptionExpiryStatusNotifierInterface_t qt_meta_stringdata_NotificationSubscriptionExpiryStatusNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 53), // "NotificationSubscriptionExpir..."
QT_MOC_LITERAL(1, 54, 31), // "subscriptionExpiryStatusChanged"
QT_MOC_LITERAL(2, 86, 0), // ""
QT_MOC_LITERAL(3, 87, 4), // "type"
QT_MOC_LITERAL(4, 92, 13) // "thresholdType"

    },
    "NotificationSubscriptionExpiryStatusNotifierInterface\0"
    "subscriptionExpiryStatusChanged\0\0type\0"
    "thresholdType"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationSubscriptionExpiryStatusNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    3,    4,

       0        // eod
};

void NotificationSubscriptionExpiryStatusNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationSubscriptionExpiryStatusNotifierInterface *_t = static_cast<NotificationSubscriptionExpiryStatusNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->subscriptionExpiryStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationSubscriptionExpiryStatusNotifierInterface::*_t)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationSubscriptionExpiryStatusNotifierInterface::subscriptionExpiryStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationSubscriptionExpiryStatusNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationSubscriptionExpiryStatusNotifierInterface.data,
      qt_meta_data_NotificationSubscriptionExpiryStatusNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationSubscriptionExpiryStatusNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationSubscriptionExpiryStatusNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationSubscriptionExpiryStatusNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationSubscriptionExpiryStatusNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationSubscriptionExpiryStatusNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationSubscriptionExpiryStatusNotifierInterface::subscriptionExpiryStatusChanged(const QString & _t1, const QString & _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationSystemStateNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[67];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationSystemStateNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationSystemStateNotifierInterface_t qt_meta_stringdata_NotificationSystemStateNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 40), // "NotificationSystemStateNotifi..."
QT_MOC_LITERAL(1, 41, 18), // "systemStateChanged"
QT_MOC_LITERAL(2, 60, 0), // ""
QT_MOC_LITERAL(3, 61, 5) // "state"

    },
    "NotificationSystemStateNotifierInterface\0"
    "systemStateChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationSystemStateNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationSystemStateNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationSystemStateNotifierInterface *_t = static_cast<NotificationSystemStateNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->systemStateChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationSystemStateNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationSystemStateNotifierInterface::systemStateChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationSystemStateNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationSystemStateNotifierInterface.data,
      qt_meta_data_NotificationSystemStateNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationSystemStateNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationSystemStateNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationSystemStateNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationSystemStateNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationSystemStateNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationSystemStateNotifierInterface::systemStateChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationTdtUpdateNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[57];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationTdtUpdateNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationTdtUpdateNotifierInterface_t qt_meta_stringdata_NotificationTdtUpdateNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 38), // "NotificationTdtUpdateNotifier..."
QT_MOC_LITERAL(1, 39, 10), // "tdtChanged"
QT_MOC_LITERAL(2, 50, 0), // ""
QT_MOC_LITERAL(3, 51, 5) // "state"

    },
    "NotificationTdtUpdateNotifierInterface\0"
    "tdtChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationTdtUpdateNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationTdtUpdateNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationTdtUpdateNotifierInterface *_t = static_cast<NotificationTdtUpdateNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->tdtChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationTdtUpdateNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationTdtUpdateNotifierInterface::tdtChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationTdtUpdateNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationTdtUpdateNotifierInterface.data,
      qt_meta_data_NotificationTdtUpdateNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationTdtUpdateNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationTdtUpdateNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationTdtUpdateNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationTdtUpdateNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationTdtUpdateNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationTdtUpdateNotifierInterface::tdtChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationTotUpdateNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[58];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationTotUpdateNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationTotUpdateNotifierInterface_t qt_meta_stringdata_NotificationTotUpdateNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 38), // "NotificationTotUpdateNotifier..."
QT_MOC_LITERAL(1, 39, 10), // "totChanged"
QT_MOC_LITERAL(2, 50, 0), // ""
QT_MOC_LITERAL(3, 51, 6) // "offset"

    },
    "NotificationTotUpdateNotifierInterface\0"
    "totChanged\0\0offset"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationTotUpdateNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::Int,    3,

       0        // eod
};

void NotificationTotUpdateNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationTotUpdateNotifierInterface *_t = static_cast<NotificationTotUpdateNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->totChanged((*reinterpret_cast< int(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationTotUpdateNotifierInterface::*_t)(int );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationTotUpdateNotifierInterface::totChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationTotUpdateNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationTotUpdateNotifierInterface.data,
      qt_meta_data_NotificationTotUpdateNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationTotUpdateNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationTotUpdateNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationTotUpdateNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationTotUpdateNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationTotUpdateNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationTotUpdateNotifierInterface::totChanged(int _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationTransientSignalStatusNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[87];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationTransientSignalStatusNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationTransientSignalStatusNotifierInterface_t qt_meta_stringdata_NotificationTransientSignalStatusNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 50), // "NotificationTransientSignalSt..."
QT_MOC_LITERAL(1, 51, 28), // "transientSignalStatusChanged"
QT_MOC_LITERAL(2, 80, 0), // ""
QT_MOC_LITERAL(3, 81, 5) // "state"

    },
    "NotificationTransientSignalStatusNotifierInterface\0"
    "transientSignalStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationTransientSignalStatusNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationTransientSignalStatusNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationTransientSignalStatusNotifierInterface *_t = static_cast<NotificationTransientSignalStatusNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->transientSignalStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationTransientSignalStatusNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationTransientSignalStatusNotifierInterface::transientSignalStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationTransientSignalStatusNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationTransientSignalStatusNotifierInterface.data,
      qt_meta_data_NotificationTransientSignalStatusNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationTransientSignalStatusNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationTransientSignalStatusNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationTransientSignalStatusNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationTransientSignalStatusNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationTransientSignalStatusNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationTransientSignalStatusNotifierInterface::transientSignalStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationTuneToBatNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[68];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationTuneToBatNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationTuneToBatNotifierInterface_t qt_meta_stringdata_NotificationTuneToBatNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 38), // "NotificationTuneToBatNotifier..."
QT_MOC_LITERAL(1, 39, 21), // "tuneToBatNotification"
QT_MOC_LITERAL(2, 61, 0), // ""
QT_MOC_LITERAL(3, 62, 5) // "state"

    },
    "NotificationTuneToBatNotifierInterface\0"
    "tuneToBatNotification\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationTuneToBatNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationTuneToBatNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationTuneToBatNotifierInterface *_t = static_cast<NotificationTuneToBatNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->tuneToBatNotification((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationTuneToBatNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationTuneToBatNotifierInterface::tuneToBatNotification)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationTuneToBatNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationTuneToBatNotifierInterface.data,
      qt_meta_data_NotificationTuneToBatNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationTuneToBatNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationTuneToBatNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationTuneToBatNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationTuneToBatNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationTuneToBatNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationTuneToBatNotifierInterface::tuneToBatNotification(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationVWSEventNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[62];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationVWSEventNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationVWSEventNotifierInterface_t qt_meta_stringdata_NotificationVWSEventNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 37), // "NotificationVWSEventNotifierI..."
QT_MOC_LITERAL(1, 38, 15), // "vwsEventChanged"
QT_MOC_LITERAL(2, 54, 0), // ""
QT_MOC_LITERAL(3, 55, 6) // "status"

    },
    "NotificationVWSEventNotifierInterface\0"
    "vwsEventChanged\0\0status"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationVWSEventNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationVWSEventNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationVWSEventNotifierInterface *_t = static_cast<NotificationVWSEventNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->vwsEventChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationVWSEventNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationVWSEventNotifierInterface::vwsEventChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationVWSEventNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationVWSEventNotifierInterface.data,
      qt_meta_data_NotificationVWSEventNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationVWSEventNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationVWSEventNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationVWSEventNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationVWSEventNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationVWSEventNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationVWSEventNotifierInterface::vwsEventChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationWatermarkEventNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[74];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationWatermarkEventNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationWatermarkEventNotifierInterface_t qt_meta_stringdata_NotificationWatermarkEventNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 43), // "NotificationWatermarkEventNot..."
QT_MOC_LITERAL(1, 44, 22), // "watermarkEventReceived"
QT_MOC_LITERAL(2, 67, 0), // ""
QT_MOC_LITERAL(3, 68, 5) // "event"

    },
    "NotificationWatermarkEventNotifierInterface\0"
    "watermarkEventReceived\0\0event"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationWatermarkEventNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationWatermarkEventNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationWatermarkEventNotifierInterface *_t = static_cast<NotificationWatermarkEventNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->watermarkEventReceived((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationWatermarkEventNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationWatermarkEventNotifierInterface::watermarkEventReceived)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationWatermarkEventNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationWatermarkEventNotifierInterface.data,
      qt_meta_data_NotificationWatermarkEventNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationWatermarkEventNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationWatermarkEventNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationWatermarkEventNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationWatermarkEventNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationWatermarkEventNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationWatermarkEventNotifierInterface::watermarkEventReceived(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationWifiNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[59];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationWifiNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationWifiNotifierInterface_t qt_meta_stringdata_NotificationWifiNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 33), // "NotificationWifiNotifierInter..."
QT_MOC_LITERAL(1, 34, 17), // "wifiStatusChanged"
QT_MOC_LITERAL(2, 52, 0), // ""
QT_MOC_LITERAL(3, 53, 5) // "state"

    },
    "NotificationWifiNotifierInterface\0"
    "wifiStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationWifiNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationWifiNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationWifiNotifierInterface *_t = static_cast<NotificationWifiNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->wifiStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationWifiNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationWifiNotifierInterface::wifiStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationWifiNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationWifiNotifierInterface.data,
      qt_meta_data_NotificationWifiNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationWifiNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationWifiNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationWifiNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationWifiNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationWifiNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationWifiNotifierInterface::wifiStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NotificationSubscriptionRenewalCodeResponseNotifierInterface_t {
    QByteArrayData data[4];
    char stringdata[110];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NotificationSubscriptionRenewalCodeResponseNotifierInterface_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NotificationSubscriptionRenewalCodeResponseNotifierInterface_t qt_meta_stringdata_NotificationSubscriptionRenewalCodeResponseNotifierInterface = {
    {
QT_MOC_LITERAL(0, 0, 68), // "NotificationSubscriptionRenewalCodeResponseNotifierInterface"
QT_MOC_LITERAL(1, 69, 34), // "subscriptionRenewalCodeResponseReceived"
QT_MOC_LITERAL(2, 104, 0), // ""
QT_MOC_LITERAL(3, 105, 5) // "state"

    },
    "NotificationSubscriptionRenewalCodeResponseNotifierInterface\0"
    "subscriptionRenewalCodeResponseReceived\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NotificationSubscriptionRenewalCodeResponseNotifierInterface[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,

       0        // eod
};

void NotificationSubscriptionRenewalCodeResponseNotifierInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NotificationSubscriptionRenewalCodeResponseNotifierInterface *_t = static_cast<NotificationSubscriptionRenewalCodeResponseNotifierInterface *>(_o);
        switch (_id) {
        case 0: _t->subscriptionRenewalCodeResponseReceived((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NotificationSubscriptionRenewalCodeResponseNotifierInterface::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NotificationSubscriptionRenewalCodeResponseNotifierInterface::subscriptionRenewalCodeResponseReceived)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NotificationSubscriptionRenewalCodeResponseNotifierInterface::staticMetaObject = {
    { &QDBusAbstractInterface::staticMetaObject, qt_meta_stringdata_NotificationSubscriptionRenewalCodeResponseNotifierInterface.data,
      qt_meta_data_NotificationSubscriptionRenewalCodeResponseNotifierInterface,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NotificationSubscriptionRenewalCodeResponseNotifierInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NotificationSubscriptionRenewalCodeResponseNotifierInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NotificationSubscriptionRenewalCodeResponseNotifierInterface.stringdata))
        return static_cast<void*>(const_cast< NotificationSubscriptionRenewalCodeResponseNotifierInterface*>(this));
    return QDBusAbstractInterface::qt_metacast(_clname);
}

int NotificationSubscriptionRenewalCodeResponseNotifierInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractInterface::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void NotificationSubscriptionRenewalCodeResponseNotifierInterface::subscriptionRenewalCodeResponseReceived(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
QT_END_MOC_NAMESPACE
