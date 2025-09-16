#!/bin/sh
FolderName="config_files"

GenerateConfigFile()
{
    ChangesFile=$1
    OutputFile=$2
    FileSection=$3
    
    echo $FileSection > $OutputFile

    cat $FolderName/BASE.CFG | while read line; do 
	echo $line >> $OutputFile
    done

    echo "Generating config file, change file : " $ChangesFile ". Output file : " $OutputFile " .... "
    
    cat $ChangesFile | while read line; do 
	if [ -z "`echo $line | grep -e '^ *#.*$'`" ] ; then
            # if the line is not only a comment
	    var=`echo $line | cut -d '=' -f 1 | tr -d " "`
	    if [ ! -z "$var" ] ; then
		#echo $var
		#echo $line
		cat $OutputFile | grep -e "^.*$var\w*=.*$"
		sed -i "s|^[ \t]*$var[ \t]*=.*$|$line|g" $OutputFile	    
	    fi
	fi
    done

    echo "remove remarks"
    sed -i "s|\([^#]*\)#.*$|\1|g" $OutputFile
    echo "remove empty lines"
    sed -i "/^$/d" $OutputFile
    echo "done"
}

# Find all CAHNGES_xx.CFG files in directory config_file.
# For each file, create the name of changes file, the output
# config file name and the section name, and generate the config
# file.
i=0
#for file in `dir config_files/ -I MS.CFG.* -I BASE.CFG` ; do
for file in `find $FolderName/ -follow -type f -name "*_CHANGES_*.CFG"` ; do
    ChangesFiles=$file
    # cut file to be the name of the project:
    # cutting the pattern: config_file/yyy_CAHNGES_xxx.CFG
    # building: MS.CFG.xxx
    project=`echo $file | cut -d '_' -f 4- | cut -d '.' -f 1 `
    OutputFiles=$FolderName/MS.CFG.$project

    # calculate the section name. 
    # Since config_mgr_port_ms.c doesn't know to handle Fusion-like
    # section name (i.e. [xxx]), create an empty line for every 
    # config file that is not Fusion. 
    # For Fusion projects, the config file pattern will be FUSION_CHANGES_xxx 
    # create Fusion section name as mentioned in config_mgr_port_fusion.c.
    if [ -z "`echo $file | grep -e 'FUSION'`" ] ; then
	FileSection=#
    else
	FileSection=[MS_SYSTEMCONFIG_SECTION]
    fi

    echo "File $i: changes=$ChangesFiles, output=$OutputFiles, section=$FileSection"
    # call the generate function with the params that were built before. 
    GenerateConfigFile $ChangesFiles $OutputFiles $FileSection
    i=$(($i+1))
done


echo "Generating ms_master_config.xml ..."  
./gen_fusion_xml.sh > $FolderName/ms_master_config.xml
