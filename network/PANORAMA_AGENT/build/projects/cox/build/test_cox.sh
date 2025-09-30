HOST=27211-mm

cp atom_id_rsa tmp_atom_id_rsa
chmod 700 tmp_atom_id_rsa
VIEW=`echo $PWD | awk '{
						view = $0
						view = gsub(/\//,"_",view)
						n = split($0, tokens, "/")
						for (i = 1; i <= n; i++) {
							if (tokens[i] == "vobs") {
								view = tokens[i - 1]
								break
							}
						}
					}
					END {
						print view
					}'`
SRC_DIR=/Users/atom/SOURCE/$VIEW/vobs/STB_CONNECTIVITY/PANORAMA_AGENT/build
ssh -i tmp_atom_id_rsa atom@$HOST "rm -rf $SRC_DIR"
ssh -i tmp_atom_id_rsa atom@$HOST "mkdir -p $SRC_DIR"
scp -q -i tmp_atom_id_rsa * atom@$HOST:$SRC_DIR
scp -q -i tmp_atom_id_rsa -r projects components tools hosts scripts atom@$HOST:$SRC_DIR
ssh -i tmp_atom_id_rsa atom@$HOST "mkdir -p $SRC_DIR/../../../FUSIONOS_7/BLD_NDS_INTEL_X86_MAC_01"
[ -f ../../../FUSIONOS_7/BLD_NDS_INTEL_X86_MAC_01/platform_cfg/mac/MacOSX10.7.sdk_options.mk ] || cp ../../../FUSIONOS_7/BLD_NDS_INTEL_X86_MAC_01/platform_cfg/mac/MacOSX10.{6,7}.sdk_options.mk
scp -q -i tmp_atom_id_rsa -r ../../../FUSIONOS_7/BLD_NDS_INTEL_X86_MAC_01/* atom@$HOST:$SRC_DIR/../../../FUSIONOS_7/BLD_NDS_INTEL_X86_MAC_01/
ssh -i tmp_atom_id_rsa atom@$HOST "mkdir -p $SRC_DIR/../test/driver"
../../*
scp -q -i tmp_atom_id_rsa -r ../test/driver/* atom@$HOST:$SRC_DIR/../test/driver/
mkdir -p test_logs
BUILD_PATH=/Users/atom/BUILD/$VIEW/proc_bld/cox_upgw-nds0201_debug/NDS_INTEL_X86_MAC_01/LittleEndian
ssh -i tmp_atom_id_rsa atom@$HOST "cd $SRC_DIR && projects/cox/build/darwin.sh $VIEW ; ./unit_tests.sh -s cox -p \"cox*test*py\"" 
scp -q -i tmp_atom_id_rsa atom@$HOST:$BUILD_PATH/fs/NDS/bin/cox_panorama.log test_logs/cox_panorama.log
scp -q -i tmp_atom_id_rsa atom@$HOST:$BUILD_PATH/test/test_logs/* test_logs/
rm tmp_atom_id_rsa
COX_RES=`grep "Run Summary" test_logs/cox_unit2.log | awk '{
								split(($9 $10),tokens,",")
								split((tokens[1] tokens[2]),nospace)
								print nospace[1]
							}'`

if [ "$COX_RES" != "Failed:0" ]; then
	exit 1
fi

