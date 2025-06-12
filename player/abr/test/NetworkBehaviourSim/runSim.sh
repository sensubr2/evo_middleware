#!/bin/bash

../../buildroot/default_opts/test/NetworkBehaviourSim/NetworkBehaviourSim  Sim.ini sim1.log
if [ $? != 0 ]; then
    exit $?
fi

pushd ../LogParser/
    if [ -z sim1.page.html ]; then
        rm sim1.page.html
    fi
    python logFileToHtmlPlot.py --type=Tester_Async --log=../NetworkBehaviourSim/sim1.log --startTime=20150101T0800 --output=sim1 2> ../NetworkBehaviourSim/simParse.log
popd
