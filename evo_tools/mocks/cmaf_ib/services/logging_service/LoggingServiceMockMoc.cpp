/****************************************************************************
** Meta object code from reading C++ file 'LoggingService.h'
**
** Created by: The Qt Meta Object Compiler version 5.4.0 (Qt 5.4.0)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "LoggingService.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'LoggingService.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.4.0. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
struct qt_meta_stringdata_LoggingService_t {
    QByteArrayData data[7];
    char stringdata0[108];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_LoggingService_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_LoggingService_t qt_meta_stringdata_LoggingService = {
    {
QT_MOC_LITERAL(0, 0, 14), // "LoggingService"
QT_MOC_LITERAL(1, 15, 25), // "deviceInfoJsonConstructed"
QT_MOC_LITERAL(2, 41, 0),  // ""
QT_MOC_LITERAL(3, 42, 20), // "networkStatusChanged"
QT_MOC_LITERAL(4, 63, 11), // "logReceived"
QT_MOC_LITERAL(5, 75, 21), // "deploymentModeChanged"
QT_MOC_LITERAL(6, 97, 10)  // "crashEvent"
    },
    "LoggingService\0deviceInfoJsonConstructed\0\0networkStatusChanged\0logReceived\0deploymentModeChanged\0crashEvent"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_LoggingService[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       5,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       5,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   39,    2, 0x06 /* Public */,
       3,    1,   42,    2, 0x06 /* Public */,
       4,    4,   45,    2, 0x06 /* Public */,
       5,    1,   54,    2, 0x06 /* Public */,
       6,    0,   57,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QByteArray,    2,
    QMetaType::Void, QMetaType::QString,       2,
    QMetaType::Void, QMetaType::QString, QMetaType::QString, QMetaType::Int, QMetaType::QString,    2,    2,    2,    2,
    QMetaType::Void, QMetaType::QString,       2,
    QMetaType::Void,

       0        // eod
};

void LoggingService::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        LoggingService *_t = static_cast<LoggingService *>(_o);
        switch (_id) {
        case 0: _t->deviceInfoJsonConstructed((*reinterpret_cast< const QByteArray(*)>(_a[1]))); break;
        case 1: _t->networkStatusChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 2: _t->logReceived((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2])),(*reinterpret_cast< const qint32(*)>(_a[3])),(*reinterpret_cast< const QString(*)>(_a[4]))); break;
        case 3: _t->deploymentModeChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 4: _t->crashEvent(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        void **func = reinterpret_cast<void **>(_a[1]);
        {
            typedef void (LoggingService::*_t)(const QByteArray & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&LoggingService::deviceInfoJsonConstructed)) {
                *result = 0;
            }
        }
        {
            typedef void (LoggingService::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&LoggingService::networkStatusChanged)) {
                *result = 1;
            }
        }
        {
            typedef void (LoggingService::*_t)(const QString & , const QString & , const qint32 & , const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&LoggingService::logReceived)) {
                *result = 2;
            }
        }
        {
            typedef void (LoggingService::*_t)(const QString & );
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&LoggingService::deploymentModeChanged)) {
                *result = 3;
            }
        }
        {
            typedef void (LoggingService::*_t)();
            if (*reinterpret_cast<_t *>(func) == static_cast<_t>(&LoggingService::crashEvent)) {
                *result = 4;
            }
        }
    }
}

const QMetaObject LoggingService::staticMetaObject = {
    { &QObject::staticMetaObject, qt_meta_stringdata_LoggingService.data,
      qt_meta_data_LoggingService, qt_static_metacall, 0, 0}
};


const QMetaObject *LoggingService::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *LoggingService::qt_metacast(const char *_clname)
{
    if (!_clname) return 0;
    if (!strcmp(_clname, qt_meta_stringdata_LoggingService.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int LoggingService::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 5)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 5;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 5)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 5;
    }
    return _id;
}

// SIGNAL 0
void LoggingService::deviceInfoJsonConstructed(const QByteArray & _t1)
{
    void *_a[] = { 0, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void LoggingService::networkStatusChanged(const QString & _t1)
{
    void *_a[] = { 0, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void LoggingService::logReceived(const QString & _t1, const QString & _t2, const qint32 & _t3, const QString & _t4)
{
    void *_a[] = { 0, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)), const_cast<void*>(reinterpret_cast<const void*>(&_t3)), const_cast<void*>(reinterpret_cast<const void*>(&_t4)) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void LoggingService::deploymentModeChanged(const QString & _t1)
{
    void *_a[] = { 0, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void LoggingService::crashEvent()
{
    QMetaObject::activate(this, &staticMetaObject, 4, 0);
}

QT_END_MOC_NAMESPACE
