Qt 5.4 which is the current version in IVP stack is not compatible with openssl 1.1
Compilation is fixed in Qt 5.10.0 alpha release - https://bugreports.qt.io/browse/QTBUG-52905
And the patch  is not at all back portable.
To avoid this we have to keep both the versions of openssl. MW and VR will use 1_1_1c
and Qt will use 1_0_1p
