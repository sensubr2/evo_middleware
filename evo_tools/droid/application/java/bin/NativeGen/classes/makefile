
JDK_BIN	=	$(JAVA_HOME)\bin

.SUFFIXES : 
.SUFFIXES : .java .class 

.java.class:
	for %i in ($(FOLDERS)) DO "$(JDK_BIN)\javac" -target 1.1 -bootclasspath java\lang;. -classpath java\lang;. %i\*.java

ALL: ..\classes.fdr ..\..\doc\index.html ..\..\..\iengine\Mchai\code\nat.h

include "sources.inc"

..\classes.zip: $(CLASSES)
	attrib -r -a -s -h ..\classes.zip
	echo PK > ..\classes.zip
	for %i in ($(FOLDERS)) DO "$(JDK_BIN)\jar" ufM0 ..\classes.zip %i\*.class

..\classes.fdr: ..\classes.zip
	cd ..
	attrib -r -a -s -h classes.zip
	attrib -r -a -s -h classes.fdr
	attrib -r -a -s -h classes.fdn
	attrib -r -a -s -h \iengine\Mchai\code\basefdr.h
	attrib -r -a -s -h \iengine\Mchai\code\basefdr_with_names.h
#specify the hidden -base option to FDCON to ignore the absence of a -b option.
	..\bin\fdcon12 -N -buildbase -le -h \iengine\Mchai\code\basefdr.h classes.zip
	..\bin\fdcon12 -buildbase -le -h \iengine\Mchai\code\basefdr_with_names.h classes.zip
	cd src

..\..\doc\index.html: ..\classes.zip
	if NOT EXIST ..\..\doc mkdir ..\..\doc
	"$(JDK_BIN)\javadoc" -overview ..\..\lib\src\overview.html -d ..\..\doc -nodeprecated -nohelp -version -use -splitindex -windowtitle "NDS Core iADK Java Platform" $(PACKAGES)

..\..\..\iengine\Mchai\code\nat.h: ..\classes.fdr
	attrib -r -a -s -h \iengine\Mchai\code\nat.h
	attrib -r -a -s -h \iengine\Mchai\code\nat_intf.c
	cd ..\..\..\iengine\Mchai\code
	"$(JDK_BIN)\javac" \VMEngine\build\NativeGen\*.java
	"$(JDK_BIN)\java" -classpath \VMEngine\build\NativeGen NativeGen -o nat \VMEngine\lib\classes.zip
	cd ..\..\..\VMEngine\lib\src

