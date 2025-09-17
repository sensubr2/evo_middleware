/****************************************************************************
** Meta object code from reading C++ file 'notification_adaptor.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.4.1)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "notification_adaptor.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'notification_adaptor.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.4.1. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
struct qt_meta_stringdata_SettingsNotifierAdaptor_t {
    QByteArrayData data[9];
    char stringdata[440];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_SettingsNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_SettingsNotifierAdaptor_t qt_meta_stringdata_SettingsNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 23), // "SettingsNotifierAdaptor"
QT_MOC_LITERAL(1, 24, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 40, 33), // "notification.AFM.SettingsNoti..."
QT_MOC_LITERAL(3, 74, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 94, 302), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 371, 15), // "settingsChanged"
QT_MOC_LITERAL(6, 387, 0), // ""
QT_MOC_LITERAL(7, 388, 5), // "state"
QT_MOC_LITERAL(8, 394, 19) // "settingsInitialized"

    },
    "SettingsNotifierAdaptor\0D-Bus Interface\0"
    "notification.AFM.SettingsNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.AFM.SettingsNotifier\">\n    <signal "
    "name=\"settingsChanged\">\n      <arg direction=\"out\" type=\"s\" nam"
    "e=\"state\"/>\n    </signal>\n    <signal name=\"settingsInitialized\""
    ">\n      <arg direction=\"out\" type=\"s\" name=\"state\"/>\n    </sig"
    "nal>\n  </interface>\n\0"
    "settingsChanged\0\0state\0settingsInitialized"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_SettingsNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       2,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       2,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   28,    6, 0x06 /* Public */,
       8,    1,   31,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void SettingsNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        SettingsNotifierAdaptor *_t = static_cast<SettingsNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->settingsChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 1: _t->settingsInitialized((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (SettingsNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&SettingsNotifierAdaptor::settingsChanged)) {
                *result = 0;
            }
        }
        {
            typedef void (SettingsNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&SettingsNotifierAdaptor::settingsInitialized)) {
                *result = 1;
            }
        }
    }
}

const QMetaObject SettingsNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_SettingsNotifierAdaptor.data,
      qt_meta_data_SettingsNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *SettingsNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *SettingsNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_SettingsNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< SettingsNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int SettingsNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void SettingsNotifierAdaptor::settingsChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void SettingsNotifierAdaptor::settingsInitialized(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}
struct qt_meta_stringdata_AutoStandbyNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[323];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_AutoStandbyNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_AutoStandbyNotifierAdaptor_t qt_meta_stringdata_AutoStandbyNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 26), // "AutoStandbyNotifierAdaptor"
QT_MOC_LITERAL(1, 27, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 43, 32), // "notification.AutoStandbyNotifier"
QT_MOC_LITERAL(3, 76, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 96, 194), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 276, 24), // "autoStandbyStatusChanged"
QT_MOC_LITERAL(6, 301, 0), // ""
QT_MOC_LITERAL(7, 302, 5) // "state"

    },
    "AutoStandbyNotifierAdaptor\0D-Bus Interface\0"
    "notification.AutoStandbyNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.AutoStandbyNotifier\">\n    <signal n"
    "ame=\"autoStandbyStatusChanged\">\n      <arg direction=\"out\" type=\""
    "s\" name=\"state\"/>\n    </signal>\n  </interface>\n\0"
    "autoStandbyStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_AutoStandbyNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void AutoStandbyNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        AutoStandbyNotifierAdaptor *_t = static_cast<AutoStandbyNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->autoStandbyStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (AutoStandbyNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&AutoStandbyNotifierAdaptor::autoStandbyStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject AutoStandbyNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_AutoStandbyNotifierAdaptor.data,
      qt_meta_data_AutoStandbyNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *AutoStandbyNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *AutoStandbyNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_AutoStandbyNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< AutoStandbyNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int AutoStandbyNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void AutoStandbyNotifierAdaptor::autoStandbyStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_BatteryStatusNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[323];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_BatteryStatusNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_BatteryStatusNotifierAdaptor_t qt_meta_stringdata_BatteryStatusNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 28), // "BatteryStatusNotifierAdaptor"
QT_MOC_LITERAL(1, 29, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 45, 34), // "notification.BatteryStatusNot..."
QT_MOC_LITERAL(3, 80, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 100, 193), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 279, 20), // "batteryStatusChanged"
QT_MOC_LITERAL(6, 300, 0), // ""
QT_MOC_LITERAL(7, 301, 6) // "status"

    },
    "BatteryStatusNotifierAdaptor\0"
    "D-Bus Interface\0notification.BatteryStatusNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.BatteryStatusNotifier\">\n    <signal"
    " name=\"batteryStatusChanged\">\n      <arg direction=\"out\" type=\"s"
    "\" name=\"status\"/>\n    </signal>\n  </interface>\n\0"
    "batteryStatusChanged\0\0status"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_BatteryStatusNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void BatteryStatusNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        BatteryStatusNotifierAdaptor *_t = static_cast<BatteryStatusNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->batteryStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (BatteryStatusNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&BatteryStatusNotifierAdaptor::batteryStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject BatteryStatusNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_BatteryStatusNotifierAdaptor.data,
      qt_meta_data_BatteryStatusNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *BatteryStatusNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *BatteryStatusNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_BatteryStatusNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< BatteryStatusNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int BatteryStatusNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void BatteryStatusNotifierAdaptor::batteryStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_BluetoothNotifierAdaptor_t {
    QByteArrayData data[9];
    char stringdata[393];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_BluetoothNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_BluetoothNotifierAdaptor_t qt_meta_stringdata_BluetoothNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 24), // "BluetoothNotifierAdaptor"
QT_MOC_LITERAL(1, 25, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 41, 30), // "notification.BluetoothNotifier"
QT_MOC_LITERAL(3, 72, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 92, 256), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 327, 22), // "bluetoothStatusChanged"
QT_MOC_LITERAL(6, 350, 0), // ""
QT_MOC_LITERAL(7, 351, 5), // "state"
QT_MOC_LITERAL(8, 357, 13) // "bluetoothInfo"

    },
    "BluetoothNotifierAdaptor\0D-Bus Interface\0"
    "notification.BluetoothNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.BluetoothNotifier\">\n    <signal nam"
    "e=\"bluetoothStatusChanged\">\n      <arg direction=\"out\" type=\"s\""
    " name=\"state\"/>\n      <arg direction=\"out\" type=\"s\" name=\"blue"
    "toothInfo\"/>\n    </signal>\n  </interface>\n\0"
    "bluetoothStatusChanged\0\0state\0"
    "bluetoothInfo"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_BluetoothNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    2,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    7,    8,

       0        // eod
};

void BluetoothNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        BluetoothNotifierAdaptor *_t = static_cast<BluetoothNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->bluetoothStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (BluetoothNotifierAdaptor::*_t)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&BluetoothNotifierAdaptor::bluetoothStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject BluetoothNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_BluetoothNotifierAdaptor.data,
      qt_meta_data_BluetoothNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *BluetoothNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *BluetoothNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_BluetoothNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< BluetoothNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int BluetoothNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void BluetoothNotifierAdaptor::bluetoothStatusChanged(const QString & _t1, const QString & _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_BmailStatusNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[311];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_BmailStatusNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_BmailStatusNotifierAdaptor_t qt_meta_stringdata_BmailStatusNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 26), // "BmailStatusNotifierAdaptor"
QT_MOC_LITERAL(1, 27, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 43, 32), // "notification.BmailStatusNotifier"
QT_MOC_LITERAL(3, 76, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 96, 188), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 270, 18), // "bmailStatusChanged"
QT_MOC_LITERAL(6, 289, 0), // ""
QT_MOC_LITERAL(7, 290, 5) // "state"

    },
    "BmailStatusNotifierAdaptor\0D-Bus Interface\0"
    "notification.BmailStatusNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.BmailStatusNotifier\">\n    <signal n"
    "ame=\"bmailStatusChanged\">\n      <arg direction=\"out\" type=\"s\" n"
    "ame=\"state\"/>\n    </signal>\n  </interface>\n\0"
    "bmailStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_BmailStatusNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void BmailStatusNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        BmailStatusNotifierAdaptor *_t = static_cast<BmailStatusNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->bmailStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (BmailStatusNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&BmailStatusNotifierAdaptor::bmailStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject BmailStatusNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_BmailStatusNotifierAdaptor.data,
      qt_meta_data_BmailStatusNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *BmailStatusNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *BmailStatusNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_BmailStatusNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< BmailStatusNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int BmailStatusNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void BmailStatusNotifierAdaptor::bmailStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_BroadcastDataNotifierAdaptor_t {
    QByteArrayData data[9];
    char stringdata[383];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_BroadcastDataNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_BroadcastDataNotifierAdaptor_t qt_meta_stringdata_BroadcastDataNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 28), // "BroadcastDataNotifierAdaptor"
QT_MOC_LITERAL(1, 29, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 45, 34), // "notification.BroadcastDataNot..."
QT_MOC_LITERAL(3, 80, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 100, 249), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 328, 20), // "broadcastDataChanged"
QT_MOC_LITERAL(6, 349, 0), // ""
QT_MOC_LITERAL(7, 350, 4), // "type"
QT_MOC_LITERAL(8, 355, 5) // "state"

    },
    "BroadcastDataNotifierAdaptor\0"
    "D-Bus Interface\0notification.BroadcastDataNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.BroadcastDataNotifier\">\n    <signal"
    " name=\"broadcastDataChanged\">\n      <arg direction=\"out\" type=\"s"
    "\" name=\"type\"/>\n      <arg direction=\"out\" type=\"s\" name=\"sta"
    "te\"/>\n    </signal>\n  </interface>\n\0"
    "broadcastDataChanged\0\0type\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_BroadcastDataNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    2,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    7,    8,

       0        // eod
};

void BroadcastDataNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        BroadcastDataNotifierAdaptor *_t = static_cast<BroadcastDataNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->broadcastDataChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (BroadcastDataNotifierAdaptor::*_t)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&BroadcastDataNotifierAdaptor::broadcastDataChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject BroadcastDataNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_BroadcastDataNotifierAdaptor.data,
      qt_meta_data_BroadcastDataNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *BroadcastDataNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *BroadcastDataNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_BroadcastDataNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< BroadcastDataNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int BroadcastDataNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void BroadcastDataNotifierAdaptor::broadcastDataChanged(const QString & _t1, const QString & _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_CANotifierAdaptor_t {
    QByteArrayData data[9];
    char stringdata[340];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_CANotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_CANotifierAdaptor_t qt_meta_stringdata_CANotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 17), // "CANotifierAdaptor"
QT_MOC_LITERAL(1, 18, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 34, 23), // "notification.CANotifier"
QT_MOC_LITERAL(3, 58, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 78, 233), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 290, 15), // "caStatusChanged"
QT_MOC_LITERAL(6, 306, 0), // ""
QT_MOC_LITERAL(7, 307, 4), // "type"
QT_MOC_LITERAL(8, 312, 5) // "state"

    },
    "CANotifierAdaptor\0D-Bus Interface\0"
    "notification.CANotifier\0D-Bus Introspection\0"
    "  <interface name=\"notification.CANotifier\">\n    <signal name=\"caS"
    "tatusChanged\">\n      <arg direction=\"out\" type=\"s\" name=\"type\""
    "/>\n      <arg direction=\"out\" type=\"s\" name=\"state\"/>\n    </si"
    "gnal>\n  </interface>\n\0"
    "caStatusChanged\0\0type\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_CANotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    2,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    7,    8,

       0        // eod
};

void CANotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        CANotifierAdaptor *_t = static_cast<CANotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->caStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (CANotifierAdaptor::*_t)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&CANotifierAdaptor::caStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject CANotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_CANotifierAdaptor.data,
      qt_meta_data_CANotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *CANotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *CANotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_CANotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< CANotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int CANotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void CANotifierAdaptor::caStatusChanged(const QString & _t1, const QString & _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_CASystemNotifierAdaptor_t {
    QByteArrayData data[10];
    char stringdata[434];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_CASystemNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_CASystemNotifierAdaptor_t qt_meta_stringdata_CASystemNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 23), // "CASystemNotifierAdaptor"
QT_MOC_LITERAL(1, 24, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 40, 29), // "notification.CASystemNotifier"
QT_MOC_LITERAL(3, 70, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 90, 303), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 365, 21), // "caSystemStatusChanged"
QT_MOC_LITERAL(6, 387, 0), // ""
QT_MOC_LITERAL(7, 388, 4), // "type"
QT_MOC_LITERAL(8, 393, 5), // "event"
QT_MOC_LITERAL(9, 399, 5) // "state"

    },
    "CASystemNotifierAdaptor\0D-Bus Interface\0"
    "notification.CASystemNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.CASystemNotifier\">\n    <signal name"
    "=\"caSystemStatusChanged\">\n      <arg direction=\"out\" type=\"s\" n"
    "ame=\"type\"/>\n      <arg direction=\"out\" type=\"s\" name=\"event\""
    "/>\n      <arg direction=\"out\" type=\"s\" name=\"state\"/>\n    </si"
    "gnal>\n  </interface>\n\0"
    "caSystemStatusChanged\0\0type\0event\0"
    "state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_CASystemNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    3,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString, QMetaType::QString,    7,    8,    9,

       0        // eod
};

void CASystemNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        CASystemNotifierAdaptor *_t = static_cast<CASystemNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->caSystemStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (CASystemNotifierAdaptor::*_t)(const QString & , const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&CASystemNotifierAdaptor::caSystemStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject CASystemNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_CASystemNotifierAdaptor.data,
      qt_meta_data_CASystemNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *CASystemNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *CASystemNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_CASystemNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< CASystemNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int CASystemNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void CASystemNotifierAdaptor::caSystemStatusChanged(const QString & _t1, const QString & _t2, const QString & _t3)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)), const_cast<void*>(reinterpret_cast<const void*>(&_t3)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_CommercialIconInfoAdaptor_t {
    QByteArrayData data[8];
    char stringdata[320];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_CommercialIconInfoAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_CommercialIconInfoAdaptor_t qt_meta_stringdata_CommercialIconInfoAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 25), // "CommercialIconInfoAdaptor"
QT_MOC_LITERAL(1, 26, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 42, 31), // "notification.CommercialIconInfo"
QT_MOC_LITERAL(3, 74, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 94, 193), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 273, 25), // "commercialIconInfoChanged"
QT_MOC_LITERAL(6, 299, 0), // ""
QT_MOC_LITERAL(7, 300, 4) // "info"

    },
    "CommercialIconInfoAdaptor\0D-Bus Interface\0"
    "notification.CommercialIconInfo\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.CommercialIconInfo\">\n    <signal na"
    "me=\"commercialIconInfoChanged\">\n      <arg direction=\"out\" type=\""
    "s\" name=\"info\"/>\n    </signal>\n  </interface>\n\0"
    "commercialIconInfoChanged\0\0info"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_CommercialIconInfoAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void CommercialIconInfoAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        CommercialIconInfoAdaptor *_t = static_cast<CommercialIconInfoAdaptor *>(_o);
        switch (_id) {
        case 0: _t->commercialIconInfoChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (CommercialIconInfoAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&CommercialIconInfoAdaptor::commercialIconInfoChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject CommercialIconInfoAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_CommercialIconInfoAdaptor.data,
      qt_meta_data_CommercialIconInfoAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *CommercialIconInfoAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *CommercialIconInfoAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_CommercialIconInfoAdaptor.stringdata))
        return static_cast<void*>(const_cast< CommercialIconInfoAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int CommercialIconInfoAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void CommercialIconInfoAdaptor::commercialIconInfoChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_ConflictNotifierAdaptor_t {
    QByteArrayData data[9];
    char stringdata[358];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_ConflictNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_ConflictNotifierAdaptor_t qt_meta_stringdata_ConflictNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 23), // "ConflictNotifierAdaptor"
QT_MOC_LITERAL(1, 24, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 40, 29), // "notification.ConflictNotifier"
QT_MOC_LITERAL(3, 70, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 90, 239), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 308, 8), // "conflict"
QT_MOC_LITERAL(6, 317, 0), // ""
QT_MOC_LITERAL(7, 318, 4), // "type"
QT_MOC_LITERAL(8, 323, 12) // "conflictInfo"

    },
    "ConflictNotifierAdaptor\0D-Bus Interface\0"
    "notification.ConflictNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.ConflictNotifier\">\n    <signal name"
    "=\"conflict\">\n      <arg direction=\"out\" type=\"s\" name=\"type\"/"
    ">\n      <arg direction=\"out\" type=\"s\" name=\"conflictInfo\"/>\n  "
    "  </signal>\n  </interface>\n\0"
    "conflict\0\0type\0conflictInfo"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_ConflictNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    2,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    7,    8,

       0        // eod
};

void ConflictNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        ConflictNotifierAdaptor *_t = static_cast<ConflictNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->conflict((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (ConflictNotifierAdaptor::*_t)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&ConflictNotifierAdaptor::conflict)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject ConflictNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_ConflictNotifierAdaptor.data,
      qt_meta_data_ConflictNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *ConflictNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *ConflictNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_ConflictNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< ConflictNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int ConflictNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void ConflictNotifierAdaptor::conflict(const QString & _t1, const QString & _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_CustomerInfoNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[330];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_CustomerInfoNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_CustomerInfoNotifierAdaptor_t qt_meta_stringdata_CustomerInfoNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 27), // "CustomerInfoNotifierAdaptor"
QT_MOC_LITERAL(1, 28, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 44, 33), // "notification.CustomerInfoNoti..."
QT_MOC_LITERAL(3, 78, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 98, 197), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 281, 19), // "customerInfoChanged"
QT_MOC_LITERAL(6, 301, 0), // ""
QT_MOC_LITERAL(7, 302, 12) // "customerInfo"

    },
    "CustomerInfoNotifierAdaptor\0D-Bus Interface\0"
    "notification.CustomerInfoNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.CustomerInfoNotifier\">\n    <signal "
    "name=\"customerInfoChanged\">\n      <arg direction=\"out\" type=\"s\""
    " name=\"customerInfo\"/>\n    </signal>\n  </interface>\n\0"
    "customerInfoChanged\0\0customerInfo"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_CustomerInfoNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void CustomerInfoNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        CustomerInfoNotifierAdaptor *_t = static_cast<CustomerInfoNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->customerInfoChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (CustomerInfoNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&CustomerInfoNotifierAdaptor::customerInfoChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject CustomerInfoNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_CustomerInfoNotifierAdaptor.data,
      qt_meta_data_CustomerInfoNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *CustomerInfoNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *CustomerInfoNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_CustomerInfoNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< CustomerInfoNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int CustomerInfoNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void CustomerInfoNotifierAdaptor::customerInfoChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_DcssReprogramStatusNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[351];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_DcssReprogramStatusNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_DcssReprogramStatusNotifierAdaptor_t qt_meta_stringdata_DcssReprogramStatusNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 34), // "DcssReprogramStatusNotifierAd..."
QT_MOC_LITERAL(1, 35, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 51, 40), // "notification.DcssReprogramSta..."
QT_MOC_LITERAL(3, 92, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 112, 204), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 302, 26), // "dcssReprogramStatusChanged"
QT_MOC_LITERAL(6, 329, 0), // ""
QT_MOC_LITERAL(7, 330, 5) // "state"

    },
    "DcssReprogramStatusNotifierAdaptor\0"
    "D-Bus Interface\0"
    "notification.DcssReprogramStatusNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.DcssReprogramStatusNotifier\">\n    <"
    "signal name=\"dcssReprogramStatusChanged\">\n      <arg direction=\"ou"
    "t\" type=\"s\" name=\"state\"/>\n    </signal>\n  </interface>\n\0"
    "dcssReprogramStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_DcssReprogramStatusNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void DcssReprogramStatusNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        DcssReprogramStatusNotifierAdaptor *_t = static_cast<DcssReprogramStatusNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->dcssReprogramStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (DcssReprogramStatusNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&DcssReprogramStatusNotifierAdaptor::dcssReprogramStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject DcssReprogramStatusNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_DcssReprogramStatusNotifierAdaptor.data,
      qt_meta_data_DcssReprogramStatusNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *DcssReprogramStatusNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *DcssReprogramStatusNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_DcssReprogramStatusNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< DcssReprogramStatusNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int DcssReprogramStatusNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void DcssReprogramStatusNotifierAdaptor::dcssReprogramStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_DeviceConnectionStatusNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[366];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_DeviceConnectionStatusNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_DeviceConnectionStatusNotifierAdaptor_t qt_meta_stringdata_DeviceConnectionStatusNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 37), // "DeviceConnectionStatusNotifie..."
QT_MOC_LITERAL(1, 38, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 54, 43), // "notification.DeviceConnection..."
QT_MOC_LITERAL(3, 98, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 118, 210), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 314, 29), // "deviceConnectionStatusChanged"
QT_MOC_LITERAL(6, 344, 0), // ""
QT_MOC_LITERAL(7, 345, 5) // "state"

    },
    "DeviceConnectionStatusNotifierAdaptor\0"
    "D-Bus Interface\0"
    "notification.DeviceConnectionStatusNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.DeviceConnectionStatusNotifier\">\n  "
    "  <signal name=\"deviceConnectionStatusChanged\">\n      <arg directio"
    "n=\"out\" type=\"s\" name=\"state\"/>\n    </signal>\n  </interface>\n\0"
    "deviceConnectionStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_DeviceConnectionStatusNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void DeviceConnectionStatusNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        DeviceConnectionStatusNotifierAdaptor *_t = static_cast<DeviceConnectionStatusNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->deviceConnectionStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (DeviceConnectionStatusNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&DeviceConnectionStatusNotifierAdaptor::deviceConnectionStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject DeviceConnectionStatusNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_DeviceConnectionStatusNotifierAdaptor.data,
      qt_meta_data_DeviceConnectionStatusNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *DeviceConnectionStatusNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *DeviceConnectionStatusNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_DeviceConnectionStatusNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< DeviceConnectionStatusNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int DeviceConnectionStatusNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void DeviceConnectionStatusNotifierAdaptor::deviceConnectionStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_DeviceInfoNotifierAdaptor_t {
    QByteArrayData data[9];
    char stringdata[392];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_DeviceInfoNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_DeviceInfoNotifierAdaptor_t qt_meta_stringdata_DeviceInfoNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 25), // "DeviceInfoNotifierAdaptor"
QT_MOC_LITERAL(1, 26, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 42, 31), // "notification.DeviceInfoNotifier"
QT_MOC_LITERAL(3, 74, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 94, 255), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 328, 23), // "deviceInfoStatusChanged"
QT_MOC_LITERAL(6, 352, 0), // ""
QT_MOC_LITERAL(7, 353, 5), // "state"
QT_MOC_LITERAL(8, 359, 10) // "deviceInfo"

    },
    "DeviceInfoNotifierAdaptor\0D-Bus Interface\0"
    "notification.DeviceInfoNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.DeviceInfoNotifier\">\n    <signal na"
    "me=\"deviceInfoStatusChanged\">\n      <arg direction=\"out\" type=\"s"
    "\" name=\"state\"/>\n      <arg direction=\"out\" type=\"s\" name=\"de"
    "viceInfo\"/>\n    </signal>\n  </interface>\n\0"
    "deviceInfoStatusChanged\0\0state\0"
    "deviceInfo"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_DeviceInfoNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    2,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    7,    8,

       0        // eod
};

void DeviceInfoNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        DeviceInfoNotifierAdaptor *_t = static_cast<DeviceInfoNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->deviceInfoStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (DeviceInfoNotifierAdaptor::*_t)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&DeviceInfoNotifierAdaptor::deviceInfoStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject DeviceInfoNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_DeviceInfoNotifierAdaptor.data,
      qt_meta_data_DeviceInfoNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *DeviceInfoNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *DeviceInfoNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_DeviceInfoNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< DeviceInfoNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int DeviceInfoNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void DeviceInfoNotifierAdaptor::deviceInfoStatusChanged(const QString & _t1, const QString & _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_DeviceThermalStateNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[346];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_DeviceThermalStateNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_DeviceThermalStateNotifierAdaptor_t qt_meta_stringdata_DeviceThermalStateNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 33), // "DeviceThermalStateNotifierAda..."
QT_MOC_LITERAL(1, 34, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 50, 39), // "notification.DeviceThermalSta..."
QT_MOC_LITERAL(3, 90, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 110, 202), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 298, 25), // "deviceThermalStateChanged"
QT_MOC_LITERAL(6, 324, 0), // ""
QT_MOC_LITERAL(7, 325, 5) // "state"

    },
    "DeviceThermalStateNotifierAdaptor\0"
    "D-Bus Interface\0notification.DeviceThermalStateNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.DeviceThermalStateNotifier\">\n    <s"
    "ignal name=\"deviceThermalStateChanged\">\n      <arg direction=\"out\""
    " type=\"s\" name=\"state\"/>\n    </signal>\n  </interface>\n\0"
    "deviceThermalStateChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_DeviceThermalStateNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void DeviceThermalStateNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        DeviceThermalStateNotifierAdaptor *_t = static_cast<DeviceThermalStateNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->deviceThermalStateChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (DeviceThermalStateNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&DeviceThermalStateNotifierAdaptor::deviceThermalStateChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject DeviceThermalStateNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_DeviceThermalStateNotifierAdaptor.data,
      qt_meta_data_DeviceThermalStateNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *DeviceThermalStateNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *DeviceThermalStateNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_DeviceThermalStateNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< DeviceThermalStateNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int DeviceThermalStateNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void DeviceThermalStateNotifierAdaptor::deviceThermalStateChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_DownloadSnoozeNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[338];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_DownloadSnoozeNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_DownloadSnoozeNotifierAdaptor_t qt_meta_stringdata_DownloadSnoozeNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 29), // "DownloadSnoozeNotifierAdaptor"
QT_MOC_LITERAL(1, 30, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 46, 35), // "notification.DownloadSnoozeNo..."
QT_MOC_LITERAL(3, 82, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 102, 200), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 288, 27), // "downloadSnoozeStatusChanged"
QT_MOC_LITERAL(6, 316, 0), // ""
QT_MOC_LITERAL(7, 317, 5) // "state"

    },
    "DownloadSnoozeNotifierAdaptor\0"
    "D-Bus Interface\0notification.DownloadSnoozeNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.DownloadSnoozeNotifier\">\n    <signa"
    "l name=\"downloadSnoozeStatusChanged\">\n      <arg direction=\"out\" "
    "type=\"s\" name=\"state\"/>\n    </signal>\n  </interface>\n\0"
    "downloadSnoozeStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_DownloadSnoozeNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void DownloadSnoozeNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        DownloadSnoozeNotifierAdaptor *_t = static_cast<DownloadSnoozeNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->downloadSnoozeStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (DownloadSnoozeNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&DownloadSnoozeNotifierAdaptor::downloadSnoozeStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject DownloadSnoozeNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_DownloadSnoozeNotifierAdaptor.data,
      qt_meta_data_DownloadSnoozeNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *DownloadSnoozeNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *DownloadSnoozeNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_DownloadSnoozeNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< DownloadSnoozeNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int DownloadSnoozeNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void DownloadSnoozeNotifierAdaptor::downloadSnoozeStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_InteractiveNotifierAdaptor_t {
    QByteArrayData data[9];
    char stringdata[405];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_InteractiveNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_InteractiveNotifierAdaptor_t qt_meta_stringdata_InteractiveNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 26), // "InteractiveNotifierAdaptor"
QT_MOC_LITERAL(1, 27, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 43, 32), // "notification.InteractiveNotifier"
QT_MOC_LITERAL(3, 76, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 96, 261), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 336, 24), // "interactiveStatusChanged"
QT_MOC_LITERAL(6, 361, 0), // ""
QT_MOC_LITERAL(7, 362, 4), // "type"
QT_MOC_LITERAL(8, 367, 15) // "interactiveInfo"

    },
    "InteractiveNotifierAdaptor\0D-Bus Interface\0"
    "notification.InteractiveNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.InteractiveNotifier\">\n    <signal n"
    "ame=\"interactiveStatusChanged\">\n      <arg direction=\"out\" type=\""
    "s\" name=\"type\"/>\n      <arg direction=\"out\" type=\"s\" name=\"in"
    "teractiveInfo\"/>\n    </signal>\n  </interface>\n\0"
    "interactiveStatusChanged\0\0type\0"
    "interactiveInfo"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_InteractiveNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    2,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    7,    8,

       0        // eod
};

void InteractiveNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        InteractiveNotifierAdaptor *_t = static_cast<InteractiveNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->interactiveStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (InteractiveNotifierAdaptor::*_t)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&InteractiveNotifierAdaptor::interactiveStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject InteractiveNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_InteractiveNotifierAdaptor.data,
      qt_meta_data_InteractiveNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *InteractiveNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *InteractiveNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_InteractiveNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< InteractiveNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int InteractiveNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void InteractiveNotifierAdaptor::interactiveStatusChanged(const QString & _t1, const QString & _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_MGWSysStateNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[311];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_MGWSysStateNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_MGWSysStateNotifierAdaptor_t qt_meta_stringdata_MGWSysStateNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 26), // "MGWSysStateNotifierAdaptor"
QT_MOC_LITERAL(1, 27, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 43, 32), // "notification.MGWSysStateNotifier"
QT_MOC_LITERAL(3, 76, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 96, 188), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 270, 18), // "mgwSysStateChanged"
QT_MOC_LITERAL(6, 289, 0), // ""
QT_MOC_LITERAL(7, 290, 5) // "state"

    },
    "MGWSysStateNotifierAdaptor\0D-Bus Interface\0"
    "notification.MGWSysStateNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.MGWSysStateNotifier\">\n    <signal n"
    "ame=\"mgwSysStateChanged\">\n      <arg direction=\"out\" type=\"s\" n"
    "ame=\"state\"/>\n    </signal>\n  </interface>\n\0"
    "mgwSysStateChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_MGWSysStateNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void MGWSysStateNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        MGWSysStateNotifierAdaptor *_t = static_cast<MGWSysStateNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->mgwSysStateChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (MGWSysStateNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&MGWSysStateNotifierAdaptor::mgwSysStateChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject MGWSysStateNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_MGWSysStateNotifierAdaptor.data,
      qt_meta_data_MGWSysStateNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *MGWSysStateNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *MGWSysStateNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_MGWSysStateNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< MGWSysStateNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int MGWSysStateNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void MGWSysStateNotifierAdaptor::mgwSysStateChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_MediaGatewayNotifierAdaptor_t {
    QByteArrayData data[9];
    char stringdata[408];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_MediaGatewayNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_MediaGatewayNotifierAdaptor_t qt_meta_stringdata_MediaGatewayNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 27), // "MediaGatewayNotifierAdaptor"
QT_MOC_LITERAL(1, 28, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 44, 33), // "notification.MediaGatewayNoti..."
QT_MOC_LITERAL(3, 78, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 98, 262), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 339, 25), // "mediaGatewayStatusChanged"
QT_MOC_LITERAL(6, 365, 0), // ""
QT_MOC_LITERAL(7, 366, 5), // "state"
QT_MOC_LITERAL(8, 372, 13) // "mgwStatusInfo"

    },
    "MediaGatewayNotifierAdaptor\0D-Bus Interface\0"
    "notification.MediaGatewayNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.MediaGatewayNotifier\">\n    <signal "
    "name=\"mediaGatewayStatusChanged\">\n      <arg direction=\"out\" type"
    "=\"s\" name=\"state\"/>\n      <arg direction=\"out\" type=\"s\" name="
    "\"mgwStatusInfo\"/>\n    </signal>\n  </interface>\n\0"
    "mediaGatewayStatusChanged\0\0state\0"
    "mgwStatusInfo"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_MediaGatewayNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    2,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    7,    8,

       0        // eod
};

void MediaGatewayNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        MediaGatewayNotifierAdaptor *_t = static_cast<MediaGatewayNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->mediaGatewayStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (MediaGatewayNotifierAdaptor::*_t)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&MediaGatewayNotifierAdaptor::mediaGatewayStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject MediaGatewayNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_MediaGatewayNotifierAdaptor.data,
      qt_meta_data_MediaGatewayNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *MediaGatewayNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *MediaGatewayNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_MediaGatewayNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< MediaGatewayNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int MediaGatewayNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void MediaGatewayNotifierAdaptor::mediaGatewayStatusChanged(const QString & _t1, const QString & _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NWMNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[283];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NWMNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NWMNotifierAdaptor_t qt_meta_stringdata_NWMNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 18), // "NWMNotifierAdaptor"
QT_MOC_LITERAL(1, 19, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 35, 24), // "notification.NWMNotifier"
QT_MOC_LITERAL(3, 60, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 80, 178), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 244, 16), // "nwmStatusChanged"
QT_MOC_LITERAL(6, 261, 0), // ""
QT_MOC_LITERAL(7, 262, 5) // "state"

    },
    "NWMNotifierAdaptor\0D-Bus Interface\0"
    "notification.NWMNotifier\0D-Bus Introspection\0"
    "  <interface name=\"notification.NWMNotifier\">\n    <signal name=\"nw"
    "mStatusChanged\">\n      <arg direction=\"out\" type=\"s\" name=\"stat"
    "e\"/>\n    </signal>\n  </interface>\n\0"
    "nwmStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NWMNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void NWMNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NWMNotifierAdaptor *_t = static_cast<NWMNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->nwmStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NWMNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NWMNotifierAdaptor::nwmStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NWMNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_NWMNotifierAdaptor.data,
      qt_meta_data_NWMNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NWMNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NWMNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NWMNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< NWMNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int NWMNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void NWMNotifierAdaptor::nwmStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NetworkNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[303];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NetworkNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NetworkNotifierAdaptor_t qt_meta_stringdata_NetworkNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 22), // "NetworkNotifierAdaptor"
QT_MOC_LITERAL(1, 23, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 39, 28), // "notification.NetworkNotifier"
QT_MOC_LITERAL(3, 68, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 88, 186), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 260, 20), // "networkStatusChanged"
QT_MOC_LITERAL(6, 281, 0), // ""
QT_MOC_LITERAL(7, 282, 5) // "state"

    },
    "NetworkNotifierAdaptor\0D-Bus Interface\0"
    "notification.NetworkNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.NetworkNotifier\">\n    <signal name="
    "\"networkStatusChanged\">\n      <arg direction=\"out\" type=\"s\" nam"
    "e=\"state\"/>\n    </signal>\n  </interface>\n\0"
    "networkStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NetworkNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void NetworkNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NetworkNotifierAdaptor *_t = static_cast<NetworkNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->networkStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NetworkNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NetworkNotifierAdaptor::networkStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NetworkNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_NetworkNotifierAdaptor.data,
      qt_meta_data_NetworkNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NetworkNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NetworkNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NetworkNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< NetworkNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int NetworkNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void NetworkNotifierAdaptor::networkStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NetworkScanStateNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[336];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NetworkScanStateNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NetworkScanStateNotifierAdaptor_t qt_meta_stringdata_NetworkScanStateNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 31), // "NetworkScanStateNotifierAdaptor"
QT_MOC_LITERAL(1, 32, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 48, 37), // "notification.NetworkScanState..."
QT_MOC_LITERAL(3, 86, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 106, 198), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 290, 23), // "networkScanStateChanged"
QT_MOC_LITERAL(6, 314, 0), // ""
QT_MOC_LITERAL(7, 315, 5) // "state"

    },
    "NetworkScanStateNotifierAdaptor\0"
    "D-Bus Interface\0notification.NetworkScanStateNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.NetworkScanStateNotifier\">\n    <sig"
    "nal name=\"networkScanStateChanged\">\n      <arg direction=\"out\" ty"
    "pe=\"s\" name=\"state\"/>\n    </signal>\n  </interface>\n\0"
    "networkScanStateChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NetworkScanStateNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void NetworkScanStateNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NetworkScanStateNotifierAdaptor *_t = static_cast<NetworkScanStateNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->networkScanStateChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NetworkScanStateNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NetworkScanStateNotifierAdaptor::networkScanStateChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NetworkScanStateNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_NetworkScanStateNotifierAdaptor.data,
      qt_meta_data_NetworkScanStateNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NetworkScanStateNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NetworkScanStateNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NetworkScanStateNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< NetworkScanStateNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int NetworkScanStateNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void NetworkScanStateNotifierAdaptor::networkScanStateChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_NewProgramEventNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[351];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_NewProgramEventNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_NewProgramEventNotifierAdaptor_t qt_meta_stringdata_NewProgramEventNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 30), // "NewProgramEventNotifierAdaptor"
QT_MOC_LITERAL(1, 31, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 47, 36), // "notification.NewProgramEventN..."
QT_MOC_LITERAL(3, 84, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 104, 206), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 296, 23), // "newProgramEventReceived"
QT_MOC_LITERAL(6, 320, 0), // ""
QT_MOC_LITERAL(7, 321, 14) // "serviceDetails"

    },
    "NewProgramEventNotifierAdaptor\0"
    "D-Bus Interface\0notification.NewProgramEventNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.NewProgramEventNotifier\">\n    <sign"
    "al name=\"newProgramEventReceived\">\n      <arg direction=\"out\" typ"
    "e=\"s\" name=\"serviceDetails\"/>\n    </signal>\n  </interface>\n\0"
    "newProgramEventReceived\0\0serviceDetails"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_NewProgramEventNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void NewProgramEventNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        NewProgramEventNotifierAdaptor *_t = static_cast<NewProgramEventNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->newProgramEventReceived((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (NewProgramEventNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&NewProgramEventNotifierAdaptor::newProgramEventReceived)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject NewProgramEventNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_NewProgramEventNotifierAdaptor.data,
      qt_meta_data_NewProgramEventNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *NewProgramEventNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *NewProgramEventNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_NewProgramEventNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< NewProgramEventNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int NewProgramEventNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void NewProgramEventNotifierAdaptor::newProgramEventReceived(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_PingStatusNotifierAdaptor_t {
    QByteArrayData data[9];
    char stringdata[388];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_PingStatusNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_PingStatusNotifierAdaptor_t qt_meta_stringdata_PingStatusNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 25), // "PingStatusNotifierAdaptor"
QT_MOC_LITERAL(1, 26, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 42, 31), // "notification.PingStatusNotifier"
QT_MOC_LITERAL(3, 74, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 94, 253), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 326, 17), // "pingStatusChanged"
QT_MOC_LITERAL(6, 344, 0), // ""
QT_MOC_LITERAL(7, 345, 5), // "state"
QT_MOC_LITERAL(8, 351, 14) // "pingStatusInfo"

    },
    "PingStatusNotifierAdaptor\0D-Bus Interface\0"
    "notification.PingStatusNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.PingStatusNotifier\">\n    <signal na"
    "me=\"pingStatusChanged\">\n      <arg direction=\"out\" type=\"s\" nam"
    "e=\"state\"/>\n      <arg direction=\"out\" type=\"s\" name=\"pingStat"
    "usInfo\"/>\n    </signal>\n  </interface>\n\0"
    "pingStatusChanged\0\0state\0pingStatusInfo"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_PingStatusNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    2,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    7,    8,

       0        // eod
};

void PingStatusNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        PingStatusNotifierAdaptor *_t = static_cast<PingStatusNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->pingStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (PingStatusNotifierAdaptor::*_t)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&PingStatusNotifierAdaptor::pingStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject PingStatusNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_PingStatusNotifierAdaptor.data,
      qt_meta_data_PingStatusNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *PingStatusNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *PingStatusNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_PingStatusNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< PingStatusNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int PingStatusNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void PingStatusNotifierAdaptor::pingStatusChanged(const QString & _t1, const QString & _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_PresentationNotifierAdaptor_t {
    QByteArrayData data[9];
    char stringdata[402];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_PresentationNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_PresentationNotifierAdaptor_t qt_meta_stringdata_PresentationNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 27), // "PresentationNotifierAdaptor"
QT_MOC_LITERAL(1, 28, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 44, 33), // "notification.PresentationNoti..."
QT_MOC_LITERAL(3, 78, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 98, 259), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 336, 25), // "presentationStatusChanged"
QT_MOC_LITERAL(6, 362, 0), // ""
QT_MOC_LITERAL(7, 363, 5), // "state"
QT_MOC_LITERAL(8, 369, 10) // "statusInfo"

    },
    "PresentationNotifierAdaptor\0D-Bus Interface\0"
    "notification.PresentationNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.PresentationNotifier\">\n    <signal "
    "name=\"presentationStatusChanged\">\n      <arg direction=\"out\" type"
    "=\"s\" name=\"state\"/>\n      <arg direction=\"out\" type=\"s\" name="
    "\"statusInfo\"/>\n    </signal>\n  </interface>\n\0"
    "presentationStatusChanged\0\0state\0"
    "statusInfo"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_PresentationNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    2,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    7,    8,

       0        // eod
};

void PresentationNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        PresentationNotifierAdaptor *_t = static_cast<PresentationNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->presentationStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (PresentationNotifierAdaptor::*_t)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&PresentationNotifierAdaptor::presentationStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject PresentationNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_PresentationNotifierAdaptor.data,
      qt_meta_data_PresentationNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *PresentationNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *PresentationNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_PresentationNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< PresentationNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int PresentationNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void PresentationNotifierAdaptor::presentationStatusChanged(const QString & _t1, const QString & _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_ProvisionStatusNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[349];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_ProvisionStatusNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_ProvisionStatusNotifierAdaptor_t qt_meta_stringdata_ProvisionStatusNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 30), // "ProvisionStatusNotifierAdaptor"
QT_MOC_LITERAL(1, 31, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 47, 36), // "notification.ProvisionStatusN..."
QT_MOC_LITERAL(3, 84, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 104, 205), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 295, 22), // "provisionStatusChanged"
QT_MOC_LITERAL(6, 318, 0), // ""
QT_MOC_LITERAL(7, 319, 14) // "provStatusInfo"

    },
    "ProvisionStatusNotifierAdaptor\0"
    "D-Bus Interface\0notification.ProvisionStatusNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.ProvisionStatusNotifier\">\n    <sign"
    "al name=\"provisionStatusChanged\">\n      <arg direction=\"out\" type"
    "=\"s\" name=\"provStatusInfo\"/>\n    </signal>\n  </interface>\n\0"
    "provisionStatusChanged\0\0provStatusInfo"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_ProvisionStatusNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void ProvisionStatusNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        ProvisionStatusNotifierAdaptor *_t = static_cast<ProvisionStatusNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->provisionStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (ProvisionStatusNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&ProvisionStatusNotifierAdaptor::provisionStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject ProvisionStatusNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_ProvisionStatusNotifierAdaptor.data,
      qt_meta_data_ProvisionStatusNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *ProvisionStatusNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *ProvisionStatusNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_ProvisionStatusNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< ProvisionStatusNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int ProvisionStatusNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void ProvisionStatusNotifierAdaptor::provisionStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_QRCodeResponseNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[328];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_QRCodeResponseNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_QRCodeResponseNotifierAdaptor_t qt_meta_stringdata_QRCodeResponseNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 29), // "QRCodeResponseNotifierAdaptor"
QT_MOC_LITERAL(1, 30, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 46, 35), // "notification.QRCodeResponseNo..."
QT_MOC_LITERAL(3, 82, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 102, 195), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 283, 22), // "qrCodeResponseRecieved"
QT_MOC_LITERAL(6, 306, 0), // ""
QT_MOC_LITERAL(7, 307, 5) // "state"

    },
    "QRCodeResponseNotifierAdaptor\0"
    "D-Bus Interface\0notification.QRCodeResponseNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.QRCodeResponseNotifier\">\n    <signa"
    "l name=\"qrCodeResponseRecieved\">\n      <arg direction=\"out\" type="
    "\"s\" name=\"state\"/>\n    </signal>\n  </interface>\n\0"
    "qrCodeResponseRecieved\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_QRCodeResponseNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void QRCodeResponseNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        QRCodeResponseNotifierAdaptor *_t = static_cast<QRCodeResponseNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->qrCodeResponseRecieved((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (QRCodeResponseNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&QRCodeResponseNotifierAdaptor::qrCodeResponseRecieved)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject QRCodeResponseNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_QRCodeResponseNotifierAdaptor.data,
      qt_meta_data_QRCodeResponseNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *QRCodeResponseNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *QRCodeResponseNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_QRCodeResponseNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< QRCodeResponseNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int QRCodeResponseNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void QRCodeResponseNotifierAdaptor::qrCodeResponseRecieved(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_RCUOTAInfoNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[304];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_RCUOTAInfoNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_RCUOTAInfoNotifierAdaptor_t qt_meta_stringdata_RCUOTAInfoNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 25), // "RCUOTAInfoNotifierAdaptor"
QT_MOC_LITERAL(1, 26, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 42, 31), // "notification.RCUOTAInfoNotifier"
QT_MOC_LITERAL(3, 74, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 94, 185), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 265, 17), // "rcuOtaInfoChanged"
QT_MOC_LITERAL(6, 283, 0), // ""
QT_MOC_LITERAL(7, 284, 4) // "info"

    },
    "RCUOTAInfoNotifierAdaptor\0D-Bus Interface\0"
    "notification.RCUOTAInfoNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.RCUOTAInfoNotifier\">\n    <signal na"
    "me=\"rcuOtaInfoChanged\">\n      <arg direction=\"out\" type=\"s\" nam"
    "e=\"info\"/>\n    </signal>\n  </interface>\n\0"
    "rcuOtaInfoChanged\0\0info"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_RCUOTAInfoNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void RCUOTAInfoNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        RCUOTAInfoNotifierAdaptor *_t = static_cast<RCUOTAInfoNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->rcuOtaInfoChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (RCUOTAInfoNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&RCUOTAInfoNotifierAdaptor::rcuOtaInfoChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject RCUOTAInfoNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_RCUOTAInfoNotifierAdaptor.data,
      qt_meta_data_RCUOTAInfoNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *RCUOTAInfoNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *RCUOTAInfoNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_RCUOTAInfoNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< RCUOTAInfoNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int RCUOTAInfoNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void RCUOTAInfoNotifierAdaptor::rcuOtaInfoChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_RecordStatusNotifierAdaptor_t {
    QByteArrayData data[10];
    char stringdata[452];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_RecordStatusNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_RecordStatusNotifierAdaptor_t qt_meta_stringdata_RecordStatusNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 27), // "RecordStatusNotifierAdaptor"
QT_MOC_LITERAL(1, 28, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 44, 33), // "notification.RecordStatusNoti..."
QT_MOC_LITERAL(3, 78, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 98, 310), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 380, 19), // "recordStatusChanged"
QT_MOC_LITERAL(6, 400, 0), // ""
QT_MOC_LITERAL(7, 401, 4), // "type"
QT_MOC_LITERAL(8, 406, 6), // "reason"
QT_MOC_LITERAL(9, 413, 9) // "contentId"

    },
    "RecordStatusNotifierAdaptor\0D-Bus Interface\0"
    "notification.RecordStatusNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.RecordStatusNotifier\">\n    <signal "
    "name=\"recordStatusChanged\">\n      <arg direction=\"out\" type=\"s\""
    " name=\"type\"/>\n      <arg direction=\"out\" type=\"s\" name=\"reaso"
    "n\"/>\n      <arg direction=\"out\" type=\"s\" name=\"contentId\"/>\n "
    "   </signal>\n  </interface>\n\0"
    "recordStatusChanged\0\0type\0reason\0"
    "contentId"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_RecordStatusNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    3,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString, QMetaType::QString,    7,    8,    9,

       0        // eod
};

void RecordStatusNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        RecordStatusNotifierAdaptor *_t = static_cast<RecordStatusNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->recordStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (RecordStatusNotifierAdaptor::*_t)(const QString & , const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&RecordStatusNotifierAdaptor::recordStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject RecordStatusNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_RecordStatusNotifierAdaptor.data,
      qt_meta_data_RecordStatusNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *RecordStatusNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *RecordStatusNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_RecordStatusNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< RecordStatusNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int RecordStatusNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void RecordStatusNotifierAdaptor::recordStatusChanged(const QString & _t1, const QString & _t2, const QString & _t3)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)), const_cast<void*>(reinterpret_cast<const void*>(&_t3)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_ReminderEventNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[337];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_ReminderEventNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_ReminderEventNotifierAdaptor_t qt_meta_stringdata_ReminderEventNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 28), // "ReminderEventNotifierAdaptor"
QT_MOC_LITERAL(1, 29, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 45, 34), // "notification.ReminderEventNot..."
QT_MOC_LITERAL(3, 80, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 100, 200), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 286, 21), // "reminderEventReceived"
QT_MOC_LITERAL(6, 308, 0), // ""
QT_MOC_LITERAL(7, 309, 12) // "eventDetails"

    },
    "ReminderEventNotifierAdaptor\0"
    "D-Bus Interface\0notification.ReminderEventNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.ReminderEventNotifier\">\n    <signal"
    " name=\"reminderEventReceived\">\n      <arg direction=\"out\" type=\""
    "s\" name=\"eventDetails\"/>\n    </signal>\n  </interface>\n\0"
    "reminderEventReceived\0\0eventDetails"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_ReminderEventNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void ReminderEventNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        ReminderEventNotifierAdaptor *_t = static_cast<ReminderEventNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->reminderEventReceived((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (ReminderEventNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&ReminderEventNotifierAdaptor::reminderEventReceived)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject ReminderEventNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_ReminderEventNotifierAdaptor.data,
      qt_meta_data_ReminderEventNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *ReminderEventNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *ReminderEventNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_ReminderEventNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< ReminderEventNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int ReminderEventNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void ReminderEventNotifierAdaptor::reminderEventReceived(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_SignalQualityNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[333];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_SignalQualityNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_SignalQualityNotifierAdaptor_t qt_meta_stringdata_SignalQualityNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 28), // "SignalQualityNotifierAdaptor"
QT_MOC_LITERAL(1, 29, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 45, 34), // "notification.SignalQualityNot..."
QT_MOC_LITERAL(3, 80, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 100, 198), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 284, 26), // "signalQualityStatusChanged"
QT_MOC_LITERAL(6, 311, 0), // ""
QT_MOC_LITERAL(7, 312, 5) // "state"

    },
    "SignalQualityNotifierAdaptor\0"
    "D-Bus Interface\0notification.SignalQualityNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.SignalQualityNotifier\">\n    <signal"
    " name=\"signalQualityStatusChanged\">\n      <arg direction=\"out\" ty"
    "pe=\"s\" name=\"state\"/>\n    </signal>\n  </interface>\n\0"
    "signalQualityStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_SignalQualityNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void SignalQualityNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        SignalQualityNotifierAdaptor *_t = static_cast<SignalQualityNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->signalQualityStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (SignalQualityNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&SignalQualityNotifierAdaptor::signalQualityStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject SignalQualityNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_SignalQualityNotifierAdaptor.data,
      qt_meta_data_SignalQualityNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *SignalQualityNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *SignalQualityNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_SignalQualityNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< SignalQualityNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int SignalQualityNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void SignalQualityNotifierAdaptor::signalQualityStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_SignalStatusNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[316];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_SignalStatusNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_SignalStatusNotifierAdaptor_t qt_meta_stringdata_SignalStatusNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 27), // "SignalStatusNotifierAdaptor"
QT_MOC_LITERAL(1, 28, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 44, 33), // "notification.SignalStatusNoti..."
QT_MOC_LITERAL(3, 78, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 98, 190), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 274, 19), // "signalStatusChanged"
QT_MOC_LITERAL(6, 294, 0), // ""
QT_MOC_LITERAL(7, 295, 5) // "state"

    },
    "SignalStatusNotifierAdaptor\0D-Bus Interface\0"
    "notification.SignalStatusNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.SignalStatusNotifier\">\n    <signal "
    "name=\"signalStatusChanged\">\n      <arg direction=\"out\" type=\"s\""
    " name=\"state\"/>\n    </signal>\n  </interface>\n\0"
    "signalStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_SignalStatusNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void SignalStatusNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        SignalStatusNotifierAdaptor *_t = static_cast<SignalStatusNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->signalStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (SignalStatusNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&SignalStatusNotifierAdaptor::signalStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject SignalStatusNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_SignalStatusNotifierAdaptor.data,
      qt_meta_data_SignalStatusNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *SignalStatusNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *SignalStatusNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_SignalStatusNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< SignalStatusNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int SignalStatusNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void SignalStatusNotifierAdaptor::signalStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_StorageDeviceStatusNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[351];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_StorageDeviceStatusNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_StorageDeviceStatusNotifierAdaptor_t qt_meta_stringdata_StorageDeviceStatusNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 34), // "StorageDeviceStatusNotifierAd..."
QT_MOC_LITERAL(1, 35, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 51, 40), // "notification.StorageDeviceSta..."
QT_MOC_LITERAL(3, 92, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 112, 204), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 302, 26), // "storageDeviceStatusChanged"
QT_MOC_LITERAL(6, 329, 0), // ""
QT_MOC_LITERAL(7, 330, 5) // "state"

    },
    "StorageDeviceStatusNotifierAdaptor\0"
    "D-Bus Interface\0"
    "notification.StorageDeviceStatusNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.StorageDeviceStatusNotifier\">\n    <"
    "signal name=\"storageDeviceStatusChanged\">\n      <arg direction=\"ou"
    "t\" type=\"s\" name=\"state\"/>\n    </signal>\n  </interface>\n\0"
    "storageDeviceStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_StorageDeviceStatusNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void StorageDeviceStatusNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        StorageDeviceStatusNotifierAdaptor *_t = static_cast<StorageDeviceStatusNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->storageDeviceStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (StorageDeviceStatusNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&StorageDeviceStatusNotifierAdaptor::storageDeviceStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject StorageDeviceStatusNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_StorageDeviceStatusNotifierAdaptor.data,
      qt_meta_data_StorageDeviceStatusNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *StorageDeviceStatusNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *StorageDeviceStatusNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_StorageDeviceStatusNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< StorageDeviceStatusNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int StorageDeviceStatusNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void StorageDeviceStatusNotifierAdaptor::storageDeviceStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_SubscriptionExpiryStatusNotifierAdaptor_t {
    QByteArrayData data[9];
    char stringdata[454];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_SubscriptionExpiryStatusNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_SubscriptionExpiryStatusNotifierAdaptor_t qt_meta_stringdata_SubscriptionExpiryStatusNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 39), // "SubscriptionExpiryStatusNotif..."
QT_MOC_LITERAL(1, 40, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 56, 45), // "notification.SubscriptionExpi..."
QT_MOC_LITERAL(3, 102, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 122, 279), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 380, 31), // "subscriptionExpiryStatusChanged"
QT_MOC_LITERAL(6, 412, 0), // ""
QT_MOC_LITERAL(7, 413, 4), // "type"
QT_MOC_LITERAL(8, 418, 13) // "thresholdType"

    },
    "SubscriptionExpiryStatusNotifierAdaptor\0"
    "D-Bus Interface\0"
    "notification.SubscriptionExpiryStatusNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.SubscriptionExpiryStatusNotifier\">\n"
    "    <signal name=\"subscriptionExpiryStatusChanged\">\n      <arg dire"
    "ction=\"out\" type=\"s\" name=\"type\"/>\n      <arg direction=\"out\""
    " type=\"s\" name=\"thresholdType\"/>\n    </signal>\n  </interface>\n\0"
    "subscriptionExpiryStatusChanged\0\0type\0"
    "thresholdType"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_SubscriptionExpiryStatusNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    2,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    7,    8,

       0        // eod
};

void SubscriptionExpiryStatusNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        SubscriptionExpiryStatusNotifierAdaptor *_t = static_cast<SubscriptionExpiryStatusNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->subscriptionExpiryStatusChanged((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (SubscriptionExpiryStatusNotifierAdaptor::*_t)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&SubscriptionExpiryStatusNotifierAdaptor::subscriptionExpiryStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject SubscriptionExpiryStatusNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_SubscriptionExpiryStatusNotifierAdaptor.data,
      qt_meta_data_SubscriptionExpiryStatusNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *SubscriptionExpiryStatusNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *SubscriptionExpiryStatusNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_SubscriptionExpiryStatusNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< SubscriptionExpiryStatusNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int SubscriptionExpiryStatusNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void SubscriptionExpiryStatusNotifierAdaptor::subscriptionExpiryStatusChanged(const QString & _t1, const QString & _t2)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_SystemStateNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[311];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_SystemStateNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_SystemStateNotifierAdaptor_t qt_meta_stringdata_SystemStateNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 26), // "SystemStateNotifierAdaptor"
QT_MOC_LITERAL(1, 27, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 43, 32), // "notification.SystemStateNotifier"
QT_MOC_LITERAL(3, 76, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 96, 188), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 270, 18), // "systemStateChanged"
QT_MOC_LITERAL(6, 289, 0), // ""
QT_MOC_LITERAL(7, 290, 5) // "state"

    },
    "SystemStateNotifierAdaptor\0D-Bus Interface\0"
    "notification.SystemStateNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.SystemStateNotifier\">\n    <signal n"
    "ame=\"systemStateChanged\">\n      <arg direction=\"out\" type=\"s\" n"
    "ame=\"state\"/>\n    </signal>\n  </interface>\n\0"
    "systemStateChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_SystemStateNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void SystemStateNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        SystemStateNotifierAdaptor *_t = static_cast<SystemStateNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->systemStateChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (SystemStateNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&SystemStateNotifierAdaptor::systemStateChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject SystemStateNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_SystemStateNotifierAdaptor.data,
      qt_meta_data_SystemStateNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *SystemStateNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *SystemStateNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_SystemStateNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< SystemStateNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int SystemStateNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void SystemStateNotifierAdaptor::systemStateChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_TdtUpdateNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[289];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_TdtUpdateNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_TdtUpdateNotifierAdaptor_t qt_meta_stringdata_TdtUpdateNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 24), // "TdtUpdateNotifierAdaptor"
QT_MOC_LITERAL(1, 25, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 41, 30), // "notification.TdtUpdateNotifier"
QT_MOC_LITERAL(3, 72, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 92, 178), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 256, 10), // "tdtChanged"
QT_MOC_LITERAL(6, 267, 0), // ""
QT_MOC_LITERAL(7, 268, 5) // "state"

    },
    "TdtUpdateNotifierAdaptor\0D-Bus Interface\0"
    "notification.TdtUpdateNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.TdtUpdateNotifier\">\n    <signal nam"
    "e=\"tdtChanged\">\n      <arg direction=\"out\" type=\"s\" name=\"stat"
    "e\"/>\n    </signal>\n  </interface>\n\0"
    "tdtChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_TdtUpdateNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void TdtUpdateNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        TdtUpdateNotifierAdaptor *_t = static_cast<TdtUpdateNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->tdtChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (TdtUpdateNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&TdtUpdateNotifierAdaptor::tdtChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject TdtUpdateNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_TdtUpdateNotifierAdaptor.data,
      qt_meta_data_TdtUpdateNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *TdtUpdateNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *TdtUpdateNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_TdtUpdateNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< TdtUpdateNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int TdtUpdateNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void TdtUpdateNotifierAdaptor::tdtChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_TotUpdateNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[291];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_TotUpdateNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_TotUpdateNotifierAdaptor_t qt_meta_stringdata_TotUpdateNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 24), // "TotUpdateNotifierAdaptor"
QT_MOC_LITERAL(1, 25, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 41, 30), // "notification.TotUpdateNotifier"
QT_MOC_LITERAL(3, 72, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 92, 179), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 257, 10), // "totChanged"
QT_MOC_LITERAL(6, 268, 0), // ""
QT_MOC_LITERAL(7, 269, 6) // "offset"

    },
    "TotUpdateNotifierAdaptor\0D-Bus Interface\0"
    "notification.TotUpdateNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.TotUpdateNotifier\">\n    <signal nam"
    "e=\"totChanged\">\n      <arg direction=\"out\" type=\"i\" name=\"offs"
    "et\"/>\n    </signal>\n  </interface>\n\0"
    "totChanged\0\0offset"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_TotUpdateNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::Int,    7,

       0        // eod
};

void TotUpdateNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        TotUpdateNotifierAdaptor *_t = static_cast<TotUpdateNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->totChanged((*reinterpret_cast< int(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (TotUpdateNotifierAdaptor::*_t)(int );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&TotUpdateNotifierAdaptor::totChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject TotUpdateNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_TotUpdateNotifierAdaptor.data,
      qt_meta_data_TotUpdateNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *TotUpdateNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *TotUpdateNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_TotUpdateNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< TotUpdateNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int TotUpdateNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void TotUpdateNotifierAdaptor::totChanged(int _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_TransientSignalStatusNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[361];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_TransientSignalStatusNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_TransientSignalStatusNotifierAdaptor_t qt_meta_stringdata_TransientSignalStatusNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 36), // "TransientSignalStatusNotifier..."
QT_MOC_LITERAL(1, 37, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 53, 42), // "notification.TransientSignalS..."
QT_MOC_LITERAL(3, 96, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 116, 208), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 310, 28), // "transientSignalStatusChanged"
QT_MOC_LITERAL(6, 339, 0), // ""
QT_MOC_LITERAL(7, 340, 5) // "state"

    },
    "TransientSignalStatusNotifierAdaptor\0"
    "D-Bus Interface\0"
    "notification.TransientSignalStatusNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.TransientSignalStatusNotifier\">\n   "
    " <signal name=\"transientSignalStatusChanged\">\n      <arg direction="
    "\"out\" type=\"s\" name=\"state\"/>\n    </signal>\n  </interface>\n\0"
    "transientSignalStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_TransientSignalStatusNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void TransientSignalStatusNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        TransientSignalStatusNotifierAdaptor *_t = static_cast<TransientSignalStatusNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->transientSignalStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (TransientSignalStatusNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&TransientSignalStatusNotifierAdaptor::transientSignalStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject TransientSignalStatusNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_TransientSignalStatusNotifierAdaptor.data,
      qt_meta_data_TransientSignalStatusNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *TransientSignalStatusNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *TransientSignalStatusNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_TransientSignalStatusNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< TransientSignalStatusNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int TransientSignalStatusNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void TransientSignalStatusNotifierAdaptor::transientSignalStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_TuneToBatNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[311];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_TuneToBatNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_TuneToBatNotifierAdaptor_t qt_meta_stringdata_TuneToBatNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 24), // "TuneToBatNotifierAdaptor"
QT_MOC_LITERAL(1, 25, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 41, 30), // "notification.TuneToBatNotifier"
QT_MOC_LITERAL(3, 72, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 92, 189), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 267, 21), // "tuneToBatNotification"
QT_MOC_LITERAL(6, 289, 0), // ""
QT_MOC_LITERAL(7, 290, 5) // "state"

    },
    "TuneToBatNotifierAdaptor\0D-Bus Interface\0"
    "notification.TuneToBatNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.TuneToBatNotifier\">\n    <signal nam"
    "e=\"tuneToBatNotification\">\n      <arg direction=\"out\" type=\"s\" "
    "name=\"state\"/>\n    </signal>\n  </interface>\n\0"
    "tuneToBatNotification\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_TuneToBatNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void TuneToBatNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        TuneToBatNotifierAdaptor *_t = static_cast<TuneToBatNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->tuneToBatNotification((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (TuneToBatNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&TuneToBatNotifierAdaptor::tuneToBatNotification)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject TuneToBatNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_TuneToBatNotifierAdaptor.data,
      qt_meta_data_TuneToBatNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *TuneToBatNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *TuneToBatNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_TuneToBatNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< TuneToBatNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int TuneToBatNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void TuneToBatNotifierAdaptor::tuneToBatNotification(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_VWSEventNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[298];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_VWSEventNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_VWSEventNotifierAdaptor_t qt_meta_stringdata_VWSEventNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 23), // "VWSEventNotifierAdaptor"
QT_MOC_LITERAL(1, 24, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 40, 29), // "notification.VWSEventNotifier"
QT_MOC_LITERAL(3, 70, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 90, 183), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 259, 15), // "vwsEventChanged"
QT_MOC_LITERAL(6, 275, 0), // ""
QT_MOC_LITERAL(7, 276, 6) // "status"

    },
    "VWSEventNotifierAdaptor\0D-Bus Interface\0"
    "notification.VWSEventNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.VWSEventNotifier\">\n    <signal name"
    "=\"vwsEventChanged\">\n      <arg direction=\"out\" type=\"s\" name=\""
    "status\"/>\n    </signal>\n  </interface>\n\0"
    "vwsEventChanged\0\0status"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_VWSEventNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void VWSEventNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        VWSEventNotifierAdaptor *_t = static_cast<VWSEventNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->vwsEventChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (VWSEventNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&VWSEventNotifierAdaptor::vwsEventChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject VWSEventNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_VWSEventNotifierAdaptor.data,
      qt_meta_data_VWSEventNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *VWSEventNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *VWSEventNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_VWSEventNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< VWSEventNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int VWSEventNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void VWSEventNotifierAdaptor::vwsEventChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_WatermarkEventNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[328];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_WatermarkEventNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_WatermarkEventNotifierAdaptor_t qt_meta_stringdata_WatermarkEventNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 29), // "WatermarkEventNotifierAdaptor"
QT_MOC_LITERAL(1, 30, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 46, 35), // "notification.WatermarkEventNo..."
QT_MOC_LITERAL(3, 82, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 102, 195), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 283, 22), // "watermarkEventReceived"
QT_MOC_LITERAL(6, 306, 0), // ""
QT_MOC_LITERAL(7, 307, 5) // "event"

    },
    "WatermarkEventNotifierAdaptor\0"
    "D-Bus Interface\0notification.WatermarkEventNotifier\0"
    "D-Bus Introspection\0"
    "  <interface name=\"notification.WatermarkEventNotifier\">\n    <signa"
    "l name=\"watermarkEventReceived\">\n      <arg direction=\"out\" type="
    "\"s\" name=\"event\"/>\n    </signal>\n  </interface>\n\0"
    "watermarkEventReceived\0\0event"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_WatermarkEventNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void WatermarkEventNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        WatermarkEventNotifierAdaptor *_t = static_cast<WatermarkEventNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->watermarkEventReceived((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (WatermarkEventNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&WatermarkEventNotifierAdaptor::watermarkEventReceived)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject WatermarkEventNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_WatermarkEventNotifierAdaptor.data,
      qt_meta_data_WatermarkEventNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *WatermarkEventNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *WatermarkEventNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_WatermarkEventNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< WatermarkEventNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int WatermarkEventNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void WatermarkEventNotifierAdaptor::watermarkEventReceived(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
struct qt_meta_stringdata_WifiNotifierAdaptor_t {
    QByteArrayData data[8];
    char stringdata[288];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_WifiNotifierAdaptor_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_WifiNotifierAdaptor_t qt_meta_stringdata_WifiNotifierAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 19), // "WifiNotifierAdaptor"
QT_MOC_LITERAL(1, 20, 15), // "D-Bus Interface"
QT_MOC_LITERAL(2, 36, 25), // "notification.WifiNotifier"
QT_MOC_LITERAL(3, 62, 19), // "D-Bus Introspection"
QT_MOC_LITERAL(4, 82, 180), // "  <interface name=\"notificat..."
QT_MOC_LITERAL(5, 248, 17), // "wifiStatusChanged"
QT_MOC_LITERAL(6, 266, 0), // ""
QT_MOC_LITERAL(7, 267, 5) // "state"

    },
    "WifiNotifierAdaptor\0D-Bus Interface\0"
    "notification.WifiNotifier\0D-Bus Introspection\0"
    "  <interface name=\"notification.WifiNotifier\">\n    <signal name=\"w"
    "ifiStatusChanged\">\n      <arg direction=\"out\" type=\"s\" name=\"st"
    "ate\"/>\n    </signal>\n  </interface>\n\0"
    "wifiStatusChanged\0\0state"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_WifiNotifierAdaptor[] = {

 // content:
       7,       // revision
       0,       // classname
       2,   14, // classinfo
       1,   18, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // classinfo: key, value
       1,    2,
       3,    4,

 // signals: name, argc, parameters, tag, flags
       5,    1,   23,    6, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    7,

       0        // eod
};

void WifiNotifierAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        WifiNotifierAdaptor *_t = static_cast<WifiNotifierAdaptor *>(_o);
        switch (_id) {
        case 0: _t->wifiStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (WifiNotifierAdaptor::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&WifiNotifierAdaptor::wifiStatusChanged)) {
                *result = 0;
            }
        }
    }
}

const QMetaObject WifiNotifierAdaptor::staticMetaObject = {
    { &QDBusAbstractAdaptor::staticMetaObject, qt_meta_stringdata_WifiNotifierAdaptor.data,
      qt_meta_data_WifiNotifierAdaptor,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *WifiNotifierAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *WifiNotifierAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_WifiNotifierAdaptor.stringdata))
        return static_cast<void*>(const_cast< WifiNotifierAdaptor*>(this));
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int WifiNotifierAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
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
void WifiNotifierAdaptor::wifiStatusChanged(const QString & _t1)
{
    void *_a[] = { Q_NULLPTR, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
QT_END_MOC_NAMESPACE
