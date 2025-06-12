#!/bin/bash

if [ $# -lt 1 ]; then
    echo "Usage: $0 <Num Clients>";
    exit
fi

NUM_CLIENTS=$1

../../buildroot/default_opts/test/NetworkBehaviourSim/NetworkBehaviourSim  Sim.ini sim${NUM_CLIENTS}.log ${NUM_CLIENTS}
if [ $? != 0 ]; then
    exit $?
fi

pushd ../LogParser/
i=0
while [ $i -lt ${NUM_CLIENTS} ]
do
    if [ -z sim${NUM_CLIENTS}.${i}.page.html ]; then
        rm sim${NUM_CLIENTS}.${i}.page.html
    fi

    python logFileToHtmlPlot.py --type=Tester_Async --log=../NetworkBehaviourSim/sim${NUM_CLIENTS}.log --startTime=20150101T0800 --session=0x10${i} --output=sim${NUM_CLIENTS}.${i} 2> ../NetworkBehaviourSim/simParse${NUM_CLIENTS}.${i}.log

    let "i+=1"
done
popd
