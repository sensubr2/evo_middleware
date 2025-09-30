To put the service on to RDK based STB: 
1. Install ".so" libraries into RDK "/usr/lib".
2. "TestAppSeqInstalledServicePid/manifest.json" to "/usr/ouxf/cmaf/packages/"

Example recipe addition for TestAppSeqInstalledService:

DEPENDS += "cmaf"
inherit qmake5

OE_QMAKE_PATH_HEADERS = "${OE_QMAKE_PATH_QT_HEADERS}"
export YOCTO_BUILD="1"

FILES_${PN} += "\
    ${exec_prefix}/ouxf/ \
    ${exec_prefix}/ouxf/cmaf/ \
    ${exec_prefix}/ouxf/cmaf/packages/*/*.json \
"

do_install_append() {
    install -d ${D}/usr/ouxf/cmaf/packages
    install -d ${D}/usr/ouxf/cmaf/packages/TestAppSeqInstalledServicePid
    cp -r ${S}/TestAppSeqInstalledServicePid/manifest.json ${D}/usr/ouxf/cmaf/packages/TestAppSeqInstalledServicePid
}


