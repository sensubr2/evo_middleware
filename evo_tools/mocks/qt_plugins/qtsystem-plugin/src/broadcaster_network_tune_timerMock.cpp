/****************************************************************************
** Meta object code from reading C++ file 'broadcaster_network_tune_timer.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.4.1)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "broadcaster_network_tune_timer.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'broadcaster_network_tune_timer.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.4.1. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif


QT_BEGIN_MOC_NAMESPACE
// Define a macro for the stringdata array size
#define QMETADATA_STRINGDATA_SIZE (61) // length of "stbsystem::BroadcasterNetworkTuneTimer\0clearTimer\0" with "\0" considered as 1unit = 60 + 1 for padding
#define MAX_BYTEARRAYDATA  (3) // qt_meta_stringdata_stbsystem__BroadcasterNetworkTuneTimer array elements.

struct qt_meta_stringdata_stbsystem__BroadcasterNetworkTuneTimer_t {
    QByteArrayData data[3];
    char stringdata[QMETADATA_STRINGDATA_SIZE];
};

// Define meaningful macros for the QT_MOC_LITERAL indices
#define BROADCASTERNETWORKTUNETIMER_CLASSNAME_IDX 0
#define CLEARTIMER_METHODNAME_IDX 1
#define EMPTY_STRING_IDX 2

// Define meaningful macros for the QT_MOC_LITERAL offsets
#define BROADCASTERNETWORKTUNETIMER_CLASSNAME_OFFSET 0
#define CLEARTIMER_METHODNAME_OFFSET 39
#define EMPTY_STRING_OFFSET 50

// Define meaningful macros for the QT_MOC_LITERAL lengths
#define BROADCASTERNETWORKTUNETIMER_CLASSNAME_LEN 38
#define CLEARTIMER_METHODNAME_LEN 10
#define EMPTY_STRING_LEN 0

// Define meaningful macros for qt_meta_data_stbsystem__BroadcasterNetworkTuneTimer
#define QMETADATA_REVISION 7
#define QMETADATA_CLASSNAME_INDEX 0
#define QMETADATA_CLASSINFO_COUNT 0
#define QMETADATA_METHODS_COUNT 1
#define QMETADATA_METHODS_OFFSET 14
#define QMETADATA_PROPERTIES_COUNT 0
#define QMETADATA_ENUMS_COUNT 0
#define QMETADATA_SPECIAL_CONSTRUCTORS_COUNT 0
#define QMETADATA_FLAGS 0
#define QMETADATA_SIGNAL_COUNT 0

// Define meaningful macros for methods
#define QMETADATA_CLEARTIMER_METHOD_INDEX CLEARTIMER_METHODNAME_IDX
#define QMETADATA_CLEARTIMER_METHOD_ARG_COUNT 0
#define QMETADATA_CLEARTIMER_METHOD_PARAMETERS_OFFSET 19
#define QMETADATA_CLEARTIMER_METHOD_TAG EMPTY_STRING_IDX
#define QMETADATA_CLEARTIMER_METHOD_FLAGS 0x02000000

#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_stbsystem__BroadcasterNetworkTuneTimer_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_stbsystem__BroadcasterNetworkTuneTimer_t qt_meta_stringdata_stbsystem__BroadcasterNetworkTuneTimer = {
    {
        QT_MOC_LITERAL(BROADCASTERNETWORKTUNETIMER_CLASSNAME_IDX, BROADCASTERNETWORKTUNETIMER_CLASSNAME_OFFSET, BROADCASTERNETWORKTUNETIMER_CLASSNAME_LEN), // "stbsystem::BroadcasterNetworkTuneTimer"
        QT_MOC_LITERAL(CLEARTIMER_METHODNAME_IDX, CLEARTIMER_METHODNAME_OFFSET, CLEARTIMER_METHODNAME_LEN), // "clearTimer"
        QT_MOC_LITERAL(EMPTY_STRING_IDX, EMPTY_STRING_OFFSET, EMPTY_STRING_LEN) // ""
    },
    "stbsystem::BroadcasterNetworkTuneTimer\0"
    "clearTimer\0"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_stbsystem__BroadcasterNetworkTuneTimer[] = {

 // content:
       QMETADATA_REVISION,       // revision
       QMETADATA_CLASSNAME_INDEX,       // classname
       QMETADATA_CLASSINFO_COUNT,    0, // classinfo
       QMETADATA_METHODS_COUNT,  QMETADATA_METHODS_OFFSET, // methods
       QMETADATA_PROPERTIES_COUNT,    0, // properties
       QMETADATA_ENUMS_COUNT,    0, // enums/sets
       QMETADATA_SPECIAL_CONSTRUCTORS_COUNT,    0, // constructors
       QMETADATA_FLAGS,       // flags
       QMETADATA_SIGNAL_COUNT,       // signalCount

 // methods: name, argc, parameters, tag, flags
       QMETADATA_CLEARTIMER_METHOD_INDEX,    QMETADATA_CLEARTIMER_METHOD_ARG_COUNT,   QMETADATA_CLEARTIMER_METHOD_PARAMETERS_OFFSET,    QMETADATA_CLEARTIMER_METHOD_TAG, QMETADATA_CLEARTIMER_METHOD_FLAGS,

 // methods: parameters
    QMetaType::Void,

       0        // eod
};

void stbsystem::BroadcasterNetworkTuneTimer::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        BroadcasterNetworkTuneTimer *_t = static_cast<BroadcasterNetworkTuneTimer *>(_o);
        switch (_id) {
        case 0: _t->clearTimer(); break;
        default: ;
        }
    }
    Q_UNUSED(_a);
}

const QMetaObject stbsystem::BroadcasterNetworkTuneTimer::staticMetaObject = {
    { &QObject::staticMetaObject, qt_meta_stringdata_stbsystem__BroadcasterNetworkTuneTimer.data,
      qt_meta_data_stbsystem__BroadcasterNetworkTuneTimer,  qt_static_metacall, 0, 0}
};


const QMetaObject *stbsystem::BroadcasterNetworkTuneTimer::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *stbsystem::BroadcasterNetworkTuneTimer::qt_metacast(const char *_clname)
{
    if (!_clname) return 0;
    if (!strcmp(_clname, qt_meta_stringdata_stbsystem__BroadcasterNetworkTuneTimer.stringdata))
        return static_cast<void*>(const_cast< BroadcasterNetworkTuneTimer*>(this));
    return QObject::qt_metacast(_clname);
}

int stbsystem::BroadcasterNetworkTuneTimer::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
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
QT_END_MOC_NAMESPACE
