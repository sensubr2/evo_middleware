path for compilation 
cd code/moca_manager/testapp

run below command
export PATH=$PATH:/auto/spvss-evo-bin1/Published/code/compilers/brcm_gcc_eglibc_arm_linux_02/bin/
arm-linux-gcc TestApp.c -o TestAppexe -I /auto/spvss-evo-dbs/<username>/<project>/code/moca_manager/src/inc/ -L /auto/spvss-evo-dbs/<username>/<project>/code/BLD_DBS_UECDHR9803_BCM7449_LNUX_01/platform_cfg/linux/lib/moca/ -lxmoca -pthread