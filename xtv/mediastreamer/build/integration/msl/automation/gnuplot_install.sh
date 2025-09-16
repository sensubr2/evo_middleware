#!/bin/sh
set -e #stope on every error
set +x

NumOfArgs=3
if [ $# -ne $NumOfArgs ];then
	echo ""
    echo "Error: Invalid Argument Count ($# instead of $NumOfArgs): $@"
	echo "Usage: gnuplot_insatall.sh tar_dir out_dir log_dest_dir"
    echo ""
	exit 1
fi

TAR_DIR=$1
OUT_DIR=$2
LOG_DEST_DIR=$3
test -d $OUT_DIR || mkdir -p $OUT_DIR


echo "installing gnuplot:"
#Extracting
echo -e "\n\nExtracting:\n\n" > $LOG_DEST_DIR/gnuplot_install_log.txt
echo "Extracting..."
tar -xf $TAR_DIR/gnuplot-4.4.3.tar.gz -C $OUT_DIR > $LOG_DEST_DIR/gnuplot_install_log.txt

cd $OUT_DIR/gnuplot-4.4.3

#Configuring
echo -e "\n\nConfiguring:\n\n" >> $LOG_DEST_DIR/gnuplot_install_log.txt
echo "Configuring..."
./configure --prefix=`pwd` >> $LOG_DEST_DIR/gnuplot_install_log.txt 2>&1

#Make
echo -e "\n\nMake:\n\n" >> $LOG_DEST_DIR/gnuplot_install_log.txt
echo "Make..."
make >> $LOG_DEST_DIR/gnuplot_install_log.txt 2>&1

#Make install
echo -e "\n\nmake install:\n\n" >> $LOG_DEST_DIR/gnuplot_install_log.txt
echo "make install..."
make install >> $LOG_DEST_DIR/gnuplot_install_log.txt 2>&1

echo "Done."
