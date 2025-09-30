cd /NDS/bin
if [[ $# == 1 ]] 
then
    ./panorama_test_process $1
else
    ./panorama_test_process 4444
    mkdir -p /cruisecontrol/output/dump
    cp * /cruisecontrol/output/dump
fi
