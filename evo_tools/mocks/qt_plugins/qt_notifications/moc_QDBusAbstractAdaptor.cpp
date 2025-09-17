/****************************************************************************
** Meta object code from reading C++ file 'QDBusAbstractAdaptor.h'
**
** Created by: The Qt Meta Object Compiler (Manual Mock Implementation)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "QDBusAbstractAdaptor.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#include <QtCore/qobject.h>
#include <cstring>

QT_BEGIN_MOC_NAMESPACE

// Compatible string data structure for Qt 5.x versions
struct qt_meta_stringdata_QDBusAbstractAdaptor_t {
    QByteArrayData data[1];
    char stringdata0[22];
};

#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_QDBusAbstractAdaptor_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )

static const qt_meta_stringdata_QDBusAbstractAdaptor_t qt_meta_stringdata_QDBusAbstractAdaptor = {
    {
QT_MOC_LITERAL(0, 0, 21) // "QDBusAbstractAdaptor"
    },
    "QDBusAbstractAdaptor"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_QDBusAbstractAdaptor[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       0,    0, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

       0        // eod
};

void QDBusAbstractAdaptor::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    Q_UNUSED(_o);
    Q_UNUSED(_id);
    Q_UNUSED(_c);
    Q_UNUSED(_a);
}

const QMetaObject QDBusAbstractAdaptor::staticMetaObject = { {
    &QObject::staticMetaObject,
    qt_meta_stringdata_QDBusAbstractAdaptor.data,
    qt_meta_data_QDBusAbstractAdaptor,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *QDBusAbstractAdaptor::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *QDBusAbstractAdaptor::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_QDBusAbstractAdaptor.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int QDBusAbstractAdaptor::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    return _id;
}

// QDBusAbstractInterface Meta-Object System Data
struct qt_meta_stringdata_QDBusAbstractInterface_t {
    QByteArrayData data[1];
    char stringdata0[24];
};

#define QT_MOC_LITERAL_INTERFACE(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_QDBusAbstractInterface_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )

static const qt_meta_stringdata_QDBusAbstractInterface_t qt_meta_stringdata_QDBusAbstractInterface = {
    {
QT_MOC_LITERAL_INTERFACE(0, 0, 23) // "QDBusAbstractInterface"
    },
    "QDBusAbstractInterface"
};
#undef QT_MOC_LITERAL_INTERFACE

static const uint qt_meta_data_QDBusAbstractInterface[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       0,    0, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

       0        // eod
};

void QDBusAbstractInterface::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    Q_UNUSED(_o);
    Q_UNUSED(_id);
    Q_UNUSED(_c);
    Q_UNUSED(_a);
}

const QMetaObject QDBusAbstractInterface::staticMetaObject = { {
    &QDBusAbstractAdaptor::staticMetaObject,
    qt_meta_stringdata_QDBusAbstractInterface.data,
    qt_meta_data_QDBusAbstractInterface,
    qt_static_metacall,
    nullptr,
    nullptr
} };

const QMetaObject *QDBusAbstractInterface::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *QDBusAbstractInterface::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_QDBusAbstractInterface.stringdata0))
        return static_cast<void*>(this);
    return QDBusAbstractAdaptor::qt_metacast(_clname);
}

int QDBusAbstractInterface::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDBusAbstractAdaptor::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    return _id;
}

QT_END_MOC_NAMESPACE