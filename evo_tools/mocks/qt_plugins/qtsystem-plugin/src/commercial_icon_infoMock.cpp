/****************************************************************************
** Meta object code from reading C++ file 'commercial_icon_info.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.4.1)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "commercial_icon_info.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'commercial_icon_info.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.4.1. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif


QT_BEGIN_MOC_NAMESPACE
// Define a macro for the stringdata array size
#define QMETADATA_STRINGDATA_SIZE (53) // length of "stbsystem::CommercialIconInfo\0getCommercialIconInfo\0" with "\0" considered as 1unit = 52 + 1 for padding
#define MAX_BYTEARRAYDATA  (3) // qt_meta_stringdata_stbsystem__CommercialIconInfo array elements.

struct qt_meta_stringdata_stbsystem__CommercialIconInfo_t {
    QByteArrayData data[3];
    char stringdata[QMETADATA_STRINGDATA_SIZE];
};

// Define meaningful macros for the QT_MOC_LITERAL indices
#define COMMERCIALICONINFO_CLASSNAME_IDX 0
#define GETCOMMERCIALICONINFO_METHODNAME_IDX 1
#define EMPTY_STRING_IDX 2

// Define meaningful macros for the QT_MOC_LITERAL offsets
#define COMMERCIALICONINFO_CLASSNAME_OFFSET 0
#define GETCOMMERCIALICONINFO_METHODNAME_OFFSET 30
#define EMPTY_STRING_OFFSET 52

// Define meaningful macros for the QT_MOC_LITERAL lengths
#define COMMERCIALICONINFO_CLASSNAME_LEN 29
#define GETCOMMERCIALICONINFO_METHODNAME_LEN 21
#define EMPTY_STRING_LEN 0

// Define meaningful macros for qt_meta_data_stbsystem__CommercialIconInfo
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
#define QMETADATA_GETCOMMERCIALICONINFO_METHOD_INDEX GETCOMMERCIALICONINFO_METHODNAME_IDX
#define QMETADATA_GETCOMMERCIALICONINFO_METHOD_ARG_COUNT 0
#define QMETADATA_GETCOMMERCIALICONINFO_METHOD_PARAMETERS_OFFSET 19
#define QMETADATA_GETCOMMERCIALICONINFO_METHOD_TAG EMPTY_STRING_IDX
#define QMETADATA_GETCOMMERCIALICONINFO_METHOD_FLAGS 0x02000000

// Define a macro for the stringdata array size
#define QMETADATA_STRINGDATA_SIZE 53 // Replaced raw number with macro

#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_stbsystem__CommercialIconInfo_t, stringdata) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_stbsystem__CommercialIconInfo_t qt_meta_stringdata_stbsystem__CommercialIconInfo = {
    {
        QT_MOC_LITERAL(COMMERCIALICONINFO_CLASSNAME_IDX, COMMERCIALICONINFO_CLASSNAME_OFFSET, COMMERCIALICONINFO_CLASSNAME_LEN), // "stbsystem::CommercialIconInfo"
        QT_MOC_LITERAL(GETCOMMERCIALICONINFO_METHODNAME_IDX, GETCOMMERCIALICONINFO_METHODNAME_OFFSET, GETCOMMERCIALICONINFO_METHODNAME_LEN), // "getCommercialIconInfo"
        QT_MOC_LITERAL(EMPTY_STRING_IDX, EMPTY_STRING_OFFSET, EMPTY_STRING_LEN) // ""
    },
    "stbsystem::CommercialIconInfo\0"
    "getCommercialIconInfo\0"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_stbsystem__CommercialIconInfo[] = {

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
       QMETADATA_GETCOMMERCIALICONINFO_METHOD_INDEX,    QMETADATA_GETCOMMERCIALICONINFO_METHOD_ARG_COUNT,   QMETADATA_GETCOMMERCIALICONINFO_METHOD_PARAMETERS_OFFSET,    QMETADATA_GETCOMMERCIALICONINFO_METHOD_TAG, QMETADATA_GETCOMMERCIALICONINFO_METHOD_FLAGS,

 // methods: parameters
    QMetaType::QVariantMap,

       0        // eod
};

void stbsystem::CommercialIconInfo::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        CommercialIconInfo *_t = static_cast<CommercialIconInfo *>(_o);
        switch (_id) {
        case 0: { QVariantMap _r = _t->getCommercialIconInfo();
            if (_a[0]) *reinterpret_cast< QVariantMap*>(_a[0]) = _r; }  break;
        default: ;
        }
    }
}

const QMetaObject stbsystem::CommercialIconInfo::staticMetaObject = {
    { &QObject::staticMetaObject, qt_meta_stringdata_stbsystem__CommercialIconInfo.data,
      qt_meta_data_stbsystem__CommercialIconInfo,  qt_static_metacall, Q_NULLPTR, Q_NULLPTR}
};


const QMetaObject *stbsystem::CommercialIconInfo::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *stbsystem::CommercialIconInfo::qt_metacast(const char *_clname)
{
    if (!_clname) return Q_NULLPTR;
    if (!strcmp(_clname, qt_meta_stringdata_stbsystem__CommercialIconInfo.stringdata))
        return static_cast<void*>(const_cast< CommercialIconInfo*>(this));
    return QObject::qt_metacast(_clname);
}

int stbsystem::CommercialIconInfo::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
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
