#! /bin/sh

echo "================================================="
echo "Generating test erroneous config files"
echo "================================================="

SRC_PATH=$1/../../../evo_middleware/system/COMMON_MIDDLEWARE/ATMlib/src/atmlib_mgr
DEST=$2/config_err

mkdir -pv ${DEST}

for i in $(seq 1 45)
do
${SRC_PATH}/atm_config_gen_err.sh -o ${DEST} -n atmlib_err$i.cfg -d CONFIG_ERR_$i
done
