# !/bin/bash

# Author : Shrinivas kamath M
# Date   : 22nd Nov 2013

set_java_home() {
    javacompiler=`which javac | grep -m 1 'jdk' `
    javadir=${javacompiler%/bin/*}

    if [ -z ${javadir} ]
    then
            echo "JAVA is not installed..!!"
            exit 0
    else
            export JAVA_HOME="$javadir"
    fi
}

# on morbuild2 there is a problem with JAVA_HOME settings, it always points to incorrect location "/usr/lib/jvm/java-1.6.0-openjdk-1.6.0.0.x86_64"
# unset JAVA_HOME and learn the path dynamically..!!
unset JAVA_HOME

if [ -z ${JAVA_HOME} ]
then
       set_java_home
fi

if [ -a ${JAVA_HOME} ]
then
        echo "Using JAVA jdk from this path - $JAVA_HOME"
else
        echo "JAVA install error..!!"
        exit 0
fi

export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:/vobs/MHC_BUILD/MHC_BuildTree/build_test_engine/enpab2/epg/debug/components/
export ANT_HOME=/vobs/MHC_TOOLS/apache_ant/apache-ant-1.9.2

/vobs/MHC_TOOLS/apache_ant/apache-ant-1.9.2/bin/ant -file run_test.xml $*
