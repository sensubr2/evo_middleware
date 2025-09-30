> kw_all.txt
for FLAG in misra critical secure
do
  BLD_PATH=lib_bld/fupd-pac0302_release_$FLAG
  mkdir -vp $BLD_PATH
  LOG=lib_bld/$FLAG.log
  ./makecomponent.sh --clean --platform fupd-pac0302 --buildtype release --buildroot $PWD/$BLD_PATH -k=$FLAG -kwf $PWD/kw.panorama.conf --extra 'LOCAL_COMPONENTS:=darwin_system_platform_components/panorama_agent/src/server LOCAL_COMPONENTS+=darwin_system_platform_components/panorama_agent/src/client' &> $LOG &

done

wait

for FLAG in misra critical secure
do
   if grep "error:" lib_bld/$FLAG.log; then
         echo Compilation error or kw script error, please check the log $LOG
         echo Compilation error or kw script error, please check the log $LOG > kw_all.txt
         exit 1
   fi
done


for FLAG in misra critical secure
do
  BLD_PATH=lib_bld/fupd-pac0302_release_$FLAG
  KW_RESULTS=lib_bld/fupd-pac0302_release_$FLAG/FUSION_PACE865_BCM7335_LNUX_01/KW/klocwork/src.kwresults.txt
  if [[ -s $KW_RESULTS ]] ; then
     echo "There are Klocwork $FLAG issues:" >> kw_all.txt
	 /users/softlib/LINUX/3rdparty/kw/kwuser/kw-9.6.3.9106/bin/kwcheck list --system --project-dir $PWD/$BLD_PATH/FUSION_PACE865_BCM7335_LNUX_01/KW/klocwork/.kwlp/ ../src | grep -v "Total" >> kw_all.txt
#     /users/softlib/LINUX/3rdparty/kw/user/bin/kwcheck list --system --project-dir $PWD/$BLD_PATH/FUSION_PACE865_BCM7335_LNUX_01/KW/klocwork/.kwlp/ ../src | grep -v "Total" >> kw_all.txt
     echo >> kw_all.txt
  fi 
done
  
cat kw_all.txt
