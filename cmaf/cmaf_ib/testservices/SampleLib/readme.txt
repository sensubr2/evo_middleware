To put the service on to RDK based STB: 
1. Install ".so" libraries into RDK "/usr/lib".
2. "SampleLibPid/manifest.json" to "/usr/ouxf/cmaf/packages/"

Example recipe:
do_install {
    install -d ${D}${libdir}
    cp -d ${S}/_output/lib*  ${D}${libdir}
    install -d ${D}/usr/ouxf/cmaf/packages
    cp -r ${S}/_output/packages/* ${D}/usr/ouxf/cmaf/packages/
}


