include(../../../config.pri)

QT       += core
TEMPLATE = lib

TARGET = %LIBNAME%

DESTDIR = $$PROJ_DESTDIR

PREFIX=%CMAFHEADERS%
INCLUDEPATH += $$PROJ_ROOT/src \
               $$PREFIX/include/cmaf/

LIBS += -L$$DESTDIR

HEADERS += \
    src/RegisterMetaTypes.h \
    src/%ProjectName%.%CppHeaderSuffix%

SOURCES += \
    src/RegisterMetaTypes.cpp \
    src/%ProjectName%.%CppSourceSuffix%

unix {
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages/%PKGID%)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD} $$PROJ_ROOT/manifest.json $$DESTDIR/packages/%PKGID%/manifest.json)$$SEPARATOR
}

