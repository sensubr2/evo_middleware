#! /bin/bash
# create doxygen xml and convert it to swig .i file
./doxygen msl_services.doxygen 
cd doc/xml 
xsltproc combine.xslt index.xml >all.xml 
cp all.xml ../.. 
cd -
python doxy2swig.py all.xml ./src/interface/msl_service_doc.i
rm -f all.xml

