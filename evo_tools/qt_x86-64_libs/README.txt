Step:1 Build ssl library
Download openssl-1.0.1j.tar.gz

QT_LIBS_PATH=/ws/<USER-ID>/qt_install/qt-5.4.1-x86-64-ssl/
OPEN_SSL_CONFIG_PATH=/ws/<USER-ID>/qt_install/qt-5.4.1-x86-64-ssl/ssl

tar xzf openssl-1.0.1j.tar.gz
cd openssl-1.0.1j
./config shared --prefix=${QT_LIBS_PATH} --openssldir=${OPEN_SSL_CONFIG_PATH}
make -j$(nproc)
make install

Step:2 Build Qt Library
Download qt-everywhere-opensource-src-5.4.1.tar.gz
export OPENSSL_LIBS='-L/ws/<USER-ID>/qt_install/qt-5.4.1-x86-64-ssl/lib -lssl -lcrypto'

tar xzf qt-everywhere-opensource-src-5.4.1.tar.gz
cd qt-everywhere-opensource-src-5.4.1
./configure \
    -openssl-linked \
    -shared \
    -prefix /ws/<USER-ID>/qt_install/qt-5.4.1-x86-64-ssl \
    -platform linux-g++ \
    -opensource \
    -confirm-license \
    -release \
    -nomake tools \
    -nomake examples \
    -nomake tests \
    -qt-zlib -qt-harfbuzz -qt-libjpeg -qt-libpng -qt-freetype -qt-pcre -no-opengl \
    -qt-xcb \
    -no-sql-sqlite -no-sql-mysql -no-sql-psql -no-sql-odbc -no-sql-tds -no-sql-ibase -no-sql-db2 -no-sql-oci

make -j$(nproc) 2>&1 | tee build.log
make install 2>&1 | tee install.log
