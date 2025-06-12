#!/bin/bash

./runSim.sh

MAX_CLIENTS=5
i=2

while [ $i -le $MAX_CLIENTS ]
do
    ./runSim_multi.sh $i
    let "i+=1"
done
