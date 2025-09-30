set -x
python ../../../thulium-gen/thulium-gen.py -x ../dm/evo/ -t ./evo_dm.tag -o gen
set +x
echo "make sure to override local files with artifacts genereted into ./gen"

