cd ..\..\test\cunit\src\interactive\msl\

cleartool co -nc soapStub.h soapH.h soapClient.c soapServer.c soapC.c  msl.nsmap ns.xsd

..\..\..\..\..\tools\msl_interactive\msl\gsoap\soapcpp2.exe -c -L -x msl.h 

move msl.wsdl \\leon\ird-kernels\MediaStreamer\wsdl\.

pause
