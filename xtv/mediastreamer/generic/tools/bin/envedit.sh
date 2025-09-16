usage()
{
    cat << END_USAGE

Usage: $0 command [options]       


Commands:
========

--help                         print this help message

--create-env                       Creates an empty environment. An error will be raised if environment already exists.

    Usage: 

    --create-env [--draft ] [--empty | --from-current-view | --from-other-view <view> ]
    
    Options:

    --draft : creates an environment as private files. If not set, the environment will be added to clearcase.

    --empty: creates empty environment (no definitions)

    --from-current-view: Takes config spec, private files, eclipsed files and symbolic links from current view.

    --from-other-view <view>: Takes defintions from foreign view <view>.

    TBD: define what is taken from the stream. It is like today's ms_prepare_env.sh and appears in the HOWTO



--publish-env                  Adds environment that was created as a draft to source control

    Usage:
    --publish-env --env <environment name>


--coall                        Check out all of the relevant files composing the environment.
                               This is useful for batch operations

--ciall                        Check in all of the relevant files composing the environment

                               This is useful for batch operations


--add-private <file>           Add a private <file> - error if <file> already exists

    Usage:
    --add-private <file> --env <environment name> [--nocico]

--remove-private <file>        Remove a private <file> - error if <file> does not exist

    Usage:
    --remove-private <file> --env <environment name> [--nocico]

--replace-private <file>       Replace a private <file> - error if <file> does not exist
x
    Usage:
    --replace-private <file> --env <environment name> [--nocico]

--add-eclipse <file>           Add eclipsed <file> - error if <file> already exists

    Usage:
    --add-eclipse <file> --env <environment name> [--nocico]

--remove-eclipse <file>        Remove a eclipsed <file> - error if <file> does not exist

    Usage:
    --removee-eclipse <file> --env <environment name> [--nocico]

--replace-eclipse <file>       Replace a eclipsed <file> - error if <file> does not exist

    Usage:
    --replace-eclipse <file> --env <environment name> [--nocico]

--add-symlink <file>           Add symlinkd <file> - error if <file> already exists

    Usage:
    --add-symlink <file> --env <environment name> [--nocico]

--remove-symlink <file>        Remove a symlinkd <file> - error if <file> does not exist

    Usage:
    --add-symlink <file> --env <environment name> [--nocico]

--replace-symlink <file>       Replace a symlinkd <file> - error if <file> does not exist

    Usage:
    --replace-symlink <file> --env <environment name> [--nocico]

--create-cs-from-gm            Creates new config_spec_tpl file with recommended DMS and MSL versions if specified as parameters,
                               otherwise, use the versions specified in cs_input_file.
                               Also, overrides components' baselines if specified in cs_input_file
                               
    Usage:
    --create-cs-from-gm [--recommended-dms] [--recommended-msl] [--nocico]

--create-cs-from-evolution            Creates new config_spec_tpl file with recommended LLT and EVOLUTION versions if specified as parameters,
                               otherwise, use the versions specified in cs_input_file.
                               Also, overrides components' baselines if specified in cs_input_file

    Usage:
    --create-cs-from-evolution [--recommended-llt] [--nocico]


--set-default-env <env-name>   Sets the name of the environment to assume when --env is not explicitly specified

--get-default-env              Prints the name of the environment set by --set-default-env

--cview-env                    Use environment curently being used in the view. Replace the need to specify env using --env

--list-envs                    Lists the environments in the view

--list-files                   Prints all private files.



General Options:
===============

--env <environment>            Defines <environment> as the environment that we intend to create, change or query

--nocico                       When this flag is set, the script will assume that the files to update are already 
                               checked out and will also NOT check them in at the end of operation. 

                               This is useful for batch operations and for working on a draft environment



Examples:

  $ envutil.sh --env NEW_ENV --create-env --draft --from-current-view

  $ envutil.sh --env EXISTING_ENV --add-private ../../../../MSM/build/components/new_file

END_USAGE

}



# Creates new environment if the environment does not already exist.
# TARGET_ENV is used as the name of the target to create
# 
create_env()
{

    if [ -z $TARGET_ENV_DIR_PATH ]; then
	echo $0: Error: trying to create without specifying environment name. What exactly do you think you are doing ?
	exit 1
    fi

    
    if [ -d $TARGET_ENV_DIR_PATH ]; then
	echo $0: Error: Environment $TARGET_ENV already exists
	exit 1
    fi
    
    if [ $DRAFT == no ]; then
	assert_current_activity_exists
    fi
   
    if [ $EMPTY == no ]; then
	if [ -z $FROM_VIEW ]; then
	    echo $0: Error: reference view was not specified
	    exit 1
	fi
	source ms_prepare_env.sh create_only $FROM_VIEW
	mkdir $TARGET_ENV_DIR_PATH
	mv ./changes.tar.txt $TARGET_ENV_DIR_PATH
	mv ./eclipsed_files $TARGET_ENV_DIR_PATH
	mv ./config_spec_tpl $TARGET_ENV_DIR_PATH
	mv ./lsstream_output $TARGET_ENV_DIR_PATH
    fi

    if [ $DRAFT == no ]; then
	publish_env
    fi
}

assert_current_activity_exists()
{
    current_act=`cleartool lsact -short -cact`
    if [ -z $current_act ]; then
	echo $0: Error: this operation requires a clearcase activity to be set
	exit 1
    fi	
}

assert_nocico_file()
{
    if [ $DOCICO == no ]; then
	check_write_permissions=`stat -c %A $1 | cut -c3`
	if [ $check_write_permissions != w ]; then
	    echo "$0: Error: this operation requires that the file $1 will have write permissions!"
	    exit 1
	fi
    fi
}

publish_env()
{

    local is_published=`cleartool ls $TARGET_ENV_DIR_PATH | grep Rule | wc -l`

    if [ is_published != 0 ]; then
	echo $0: Error: $TARGET_ENV_DIR_PATH already published
	exit 1
    fi

    mv $TARGET_ENV_DIR_PATH ${TARGET_ENV_DIR_PATH}_temp

    cleartool co -nc $ENVS_DIR_PATH > /dev/null
    cleartool mkdir -nc $TARGET_ENV_DIR_PATH > /dev/null
    cp ${TARGET_ENV_DIR_PATH}_temp/* $TARGET_ENV_DIR_PATH
    cleartool mkelem -nc $ENV_TAR_FILE > /dev/null
    cleartool mkelem -nc $ENV_ECLIPSED_FILES_FILE > /dev/null
    cleartool mkelem -nc $ENV_CONFIG_SPEC_TPL_FILE > /dev/null
    cleartool mkelem -nc $ENV_LS_STREAM_FILE > /dev/null
    cleartool ci -nc $ENVS_DIR_PATH > /dev/null

    rm -rf ${TARGET_ENV_DIR_PATH}_temp

}

consistency_checks()
{
    for dir in `ls $ENVS_DIR_PATH` ; do
	if [ -d "$ENVS_DIR_PATH/$dir" ] ; then
	    env_in_config_spec_tpl=`grep /view/ $ENVS_DIR_PATH/$dir/config_spec_tpl | sed 's|.*/view/\(.*\)|\1|g'`
	    if [ "$dir" != "$env_in_config_spec_tpl" ] ; then
		echo "environment $dir inconsistency found: name in config_spec_tpl is $env_in_config_spec_tpl while it should be $dir"
		exit 1
	    fi
	fi
    done
}

finalize_variables()
{

    local slink_dir_part=""

# we assume that VOBS_DIR is already set

    ENVS_DIR_PATH=${VOBS_DIR}/CMS_MEDIA_SERVICES/Media_Streamer/generic/tools/config_envs
    ENV_EDITOR_SETTINGS_FILE=${VOBS_DIR}/CMS_MEDIA_SERVICES/Media_Streamer/generic/tools/bin/envedit.settings

    if [ ! -f $ENV_EDITOR_SETTINGS_FILE ]; then
	touch $ENV_EDITOR_SETTINGS_FILE
    fi

    # try default
    if [ -z $TARGET_ENV ]; then
	TARGET_ENV=`grep DEFAULT_ENV $ENV_EDITOR_SETTINGS_FILE | cut -d "=" -f 2`
    fi

    if [ ! -z $TARGET_ENV ]; then
	TARGET_ENV_DIR_PATH=$ENVS_DIR_PATH/${TARGET_ENV}
    fi

    if [ -z $TARGET_ENV ] && [ TARGET_REQUIRED == true ]; then
	echo $0: Error: environment not specified and default environment not set
	exit 1
    fi
 
    ENV_TAR_TEXT_FILE=${TARGET_ENV_DIR_PATH}/changes.tar.txt
    ENV_TAR_FILE=${TARGET_ENV_DIR_PATH}/changes_temp.tar
    ENV_ECLIPSED_FILES_FILE=${TARGET_ENV_DIR_PATH}/eclipsed_files
    ENV_CONFIG_SPEC_TPL_FILE=${TARGET_ENV_DIR_PATH}/config_spec_tpl
    ENV_LS_STREAM_FILE=${TARGET_ENV_DIR_PATH}/lsstream

    if [ $CICO_ECLIPSED_FILES == "true" ]; then      
	assert_nocico_file $ENV_ECLIPSED_FILES_FILE
	checkout_if_required $ENV_ECLIPSED_FILES_FILE
    fi
    
    if [ $CICO_CONFIG_SPEC_TPL == "true" ]; then      
	assert_nocico_file $ENV_CONFIG_SPEC_TPL_FILE
	checkout_if_required $ENV_CONFIG_SPEC_TPL_FILE
    fi

    if [ $CICO_CHANGES_TAR_TXT == "true" ]; then      
	assert_nocico_file $ENV_TAR_TEXT_FILE
    	checkout_if_required  $ENV_TAR_TEXT_FILE
    fi

    if [ $TARGET_REQUIRED == "true" ]; then
	tar_text_convertor.sh -text_to_tar $ENV_TAR_TEXT_FILE $ENV_TAR_FILE 
    fi

    if [ ! -z $FILE_FROM_FS ]; then
	if [ -h $FILE_FROM_FS ]; then
	    echo $0: Error: File $FILE_FROM_FS is a symbolic link. Not expected for command $CMD.
	    exit 1
	fi
	if [ -f $FILE_FROM_FS ] || [ -d $FILE_FROM_FS ]; then
	    REAL_FILE_FROM_FS=`realpath $FILE_FROM_FS`
	    FILE_NAME_IN_ENV=`realpath $FILE_FROM_FS | sed "s|.*vobs/||"`
	else
	    echo $0: Error: File $FILE_FROM_FS does not exist
	    exit 1
	fi
    fi

    if [ ! -z $SYMLINK_FILE_FROM_FS ]; then

	if [ ! -h $SYMLINK_FILE_FROM_FS ]; then
            echo $0: Error: File $SYMLINK_FILE_FROM_FS is expected to be a symbolic link for command $CMD.
            exit 1
        fi

	local has_slash=`echo $SYMLINK_FILE_FROM_FS | grep /`
	if [ -z $has_slash ]; then
	    SYMLINK_FILE_FROM_FS=./$SYMLINK_FILE_FROM_FS
	fi	    

	
	slink_dir_part=`echo $SYMLINK_FILE_FROM_FS | sed "s|\(.*\)/.*|\1|g"`
	slink_file_part=`echo $SYMLINK_FILE_FROM_FS | sed "s|.*/\(.*\)|\1|g"`
	dir_name_in_env=`realpath $slink_dir_part | sed "s|.*vobs/||"`
	real_dir_name=`realpath $slink_dir_part`
	SYMLINK_NAME_IN_ENV=${dir_name_in_env}/${slink_file_part}	
	REAL_SYMLINK_FROM_FS=${dir_name_in_env}/${slink_file_part}

    fi
	
}

finalize_checkin()
{

    if [ $CICO_ECLIPSED_FILES == "true" ]; then      
	checkin_if_required $ENV_ECLIPSED_FILES_FILE
    fi
    
    if [ $CICO_CONFIG_SPEC_TPL == "true" ]; then      
	checkin_if_required $ENV_CONFIG_SPEC_TPL_FILE
    fi

    if [ $CICO_CHANGES_TAR_TXT == "true" ]; then      
	tar_text_convertor.sh -tar_to_text $ENV_TAR_FILE $ENV_TAR_TEXT_FILE
    	checkin_if_required  $ENV_TAR_TEXT_FILE
    fi
}

# receives as parameter a "shortened" file name (from 'vobs' onwards)
# return 0 if file does not exist in environment's tar
# return 1 if file exists in environment's tar and is not symbolic link
# return 2 if file exists in environment's tar and is a symbolic link
file_exists_in_tar()
{
    local ret=0
    local file_name
    local link_sign
       
    tar -tvf $ENV_TAR_FILE > ~/temp_tar_file

    while read line; do
	file_name=`echo $line | sed "s/ \{1,\}/ /g" |  cut -d " " -f 6`
	link_sign=`echo $line | sed "s/ \{1,\}/ /g" |  cut -d " " -f 7`
	if [ $file_name == $1 ]; then
	    if [ ! -z $link_sign ]; then
		ret=2
		break;
	    else
		ret=1;
		break;
	    fi
	fi
    done < ~/temp_tar_file

    rm -f ~/temp_tar_file

    return $ret
}

# receives as parameter a "shortened" file name (from 'vobs' onwards)
# return 1 if file is already eclipsed in this environment
# return 0 if not
file_eclipsed()
{

    found=`grep $1 $ENV_ECLIPSED_FILES_FILE`
 
    if [ -z $found ]; then
	return 0
    else
	return 1
    fi
}

set_default_env()
{
    if [ ! -e $ENVS_DIR_PATH/$TARGET_ENV ] ; then
	echo $0: Error: Environment $TARGET_ENV does not exist.
    fi
    
    if [ ! -f $ENV_EDITOR_SETTINGS_FILE ]; then
	touch $ENV_EDITOR_SETTINGS_FILE
    fi

    sed -i "s|DEFAULT_ENV.*||" $ENV_EDITOR_SETTINGS_FILE
    sed '/^$/d' $ENV_EDITOR_SETTINGS_FILE > $ENV_EDITOR_SETTINGS_FILE.tmp
    mv $ENV_EDITOR_SETTINGS_FILE.tmp $ENV_EDITOR_SETTINGS_FILE

    echo DEFAULT_ENV=$TARGET_ENV >> $ENV_EDITOR_SETTINGS_FILE

}

get_default_env()
{
    if [ ! -f $ENV_EDITOR_SETTINGS_FILE ]; then
	echo "No default env set"
    fi

    cat $ENV_EDITOR_SETTINGS_FILE
}

list_files()
{
   local file_name
   local is_eclipsed
   local link_sign=""
   local link_file


#for i in `tar -tvf $ENV_TAR_FILE`; do
tar -tvf $ENV_TAR_FILE | while read line; do
    file_name=`echo $line | sed "s/ \{1,\}/ /g" |  cut -d " " -f 6`
    link_sign=`echo $line | sed "s/ \{1,\}/ /g" |  cut -d " " -f 7`
    link_file=""

    file_eclipsed $file_name
    if [ $? == 1 ]; then
	printf %s "ECLIPSED   "
    else
	if [ ! -z $link_sign ]; then
	    printf %s "SYMLINK    "
	    link_file=`echo $line | sed "s/ \{1,\}/ /g" |  cut -d " " -f 8`    
	else
	    printf %s "PRIVATE    "
	fi    
    fi
    printf "%s" $file_name
    printf " %s %s" $link_sign $link_file
    
    printf "\n"
done;
}

list_envs()
{
    echo "=========================="
    echo "|| LISTING ENVIRONMENTS ||"
    echo "=========================="
    
    for dir in `ls $ENVS_DIR_PATH`; do
      if [ -f $ENVS_DIR_PATH/$dir/changes.tar.txt ]; then
	  printf "%s\n" $dir
      fi
    done
	
}


checkout_if_required()
{
    if [ $DOCICO == yes ]; then
	cleartool co -nc $1 > /dev/null 2>error_file_temp
	ctresult=$?

	result=`grep "is already checked out" error_file_temp`
	rm -f error_file_temp	
		
	if [ $ctresult != 0 ] && [ -z "${result}" ]; then
	    echo "$0: Error: failed to check out file $1"
            exit 1 	    
	fi
    fi
}

checkin_if_required()
{
    if [ $DOCICO == yes ]; then
	cleartool ci -nc $1 > /dev/null 2>error_file_temp
	ctresult=$?
	result=`grep "Error: By default, won't create version with data identical to predecessor" error_file_temp`

	if [ $ctresult != 0 ] ; then
		if [ ! -z "${result}" ]; then
	    		cleartool unco -rm $1 > /dev/null
		else
		    echo "$0: Error: failed to check in file $1"
		    cat error_file_temp
		fi
	fi
	rm -f error_file_temp	
    fi
}

# Verifies that the state of file in the environment is as expected. 
# If not, print error message and exit
# $1: expected state string, one of the following:
#     NOT_IN_ENV - file is not part of the environment
#     ENV_PRIVATE - file exists in environment as a regular file or directory (not eclipsed)
#     ENV_ECLIPSED - file exists in environment as a regular file or directory which is eclipsed
#     ENV_SYMLINK - file exists in the environment and is a symlink
# $2: file name.
#     Short name (from '...vobs/') of the file. Also this should be the real path 
#     (i.e. links are resolevd except in the case of last element in path where the last element is a symbolic link)
verify_file_state_in_env()
{
    local actual_state=NOT_IN_ENV
    local is_env_private=0
    local is_env_symlink=0
    local is_env_eclipsed=0

    file_exists_in_tar $2
    file_type=$?

    if [ $file_type == 1 ]; then
	is_env_private=1
    else 
	if [ $file_type == 2 ]; then
	    is_env_symlink=1
	fi
    fi

    file_eclipsed $2
    if [ $? == 1 ]; then
	is_env_eclipsed=1
    fi

    if [ $is_env_eclipsed == 1 ] && [ $is_env_private != 1 ]; then
	echo "$0: FATAL: !!!  File $2 appears in eclipsed files list but not in changes tar file. This makes the environment inconsistant !!!"
	exit 1
    fi
    
    if [ $is_env_private == 1 ]; then
	if [ $is_env_eclipsed == 1 ]; then
	    actual_state=ENV_ECLIPSED
	else
	    actual_state=ENV_PRIVATE
	fi
    fi

    if [ $is_env_symlink == 1 ]; then
	actual_state=ENV_SYMLINK
    fi

    if [ $actual_state != $1 ]; then
	echo $0: Error: File $2 state is $actual_state. Command expects that status of file would be $1
	exit 1
    fi
    
}


# Verifies that the state of file in the file system is as expected. 
# If not, print error message and exit
# $1: expected state string, one of the following:
#     FS_REGULAR - file exists in FS as a regular file or directory but not a symlink
#     FS_SYMLINK - file exists in FS as a symbolic link
#     NOT_IN_FS - the file does not exist in the FS
# $2: file name.
#     Absolute or relative path to the file. Links do not have to be resolved.
verify_file_state_in_fs()
{
    local actual_state=none

    if [ -h $2 ]; then
	actual_state=FS_SYMLINK
    else
	if [ -f $2 ] || [ -d $2 ]; then 
	    actual_state=FS_REGULAR
	else
	    actual_state=NOT_IN_FS
	fi
    fi

    if [ $actual_state != $1 ]; then
	echo $0: Error: File $2 state is $actual_state. Command expects that status of file would be $1
	exit 1
    fi    

}

add_private()
{
    verify_file_state_in_fs FS_REGULAR $FILE_FROM_FS
    verify_file_state_in_env NOT_IN_ENV $FILE_NAME_IN_ENV
       
    pushd $VOBS_DIR > /dev/null
    tar -rf $ENV_TAR_FILE $FILE_NAME_IN_ENV
    popd > /dev/null
}

remove_private()
{
    verify_file_state_in_env ENV_PRIVATE $FILE_NAME_IN_ENV
       
    tar -f $ENV_TAR_FILE --delete $FILE_NAME_IN_ENV
}

replace_private()
{
    verify_file_state_in_fs FS_REGULAR $FILE_FROM_FS
    verify_file_state_in_env ENV_PRIVATE $FILE_NAME_IN_ENV
   
    remove_private
    add_private
}

add_eclipse()
{
    verify_file_state_in_fs FS_REGULAR $FILE_FROM_FS
    verify_file_state_in_env NOT_IN_ENV $FILE_NAME_IN_ENV

    # add_private has to be first because it checks for the state. 
    # If we add the file to eclipsed_files first, it would think that the file is eclipsed or inconsistant.
    add_private

    echo $FILE_NAME_IN_ENV >> $ENV_ECLIPSED_FILES_FILE

}

remove_eclipse()
{
    verify_file_state_in_env ENV_ECLIPSED $FILE_NAME_IN_ENV
    
    sed -i "s|$FILE_NAME_IN_ENV||" $ENV_ECLIPSED_FILES_FILE
    
    # remove_private has to be second because it checks for the state. 
    # If we remove the file when it is still in the eclipsed files, the state would not match
    remove_private
}

replace_eclipse()
{
    verify_file_state_in_env ENV_ECLIPSED $FILE_NAME_IN_ENV
    verify_file_state_in_fs FS_REGULAR $FILE_FROM_FS

    remove_eclipse
    add_eclipse
}

add_symlink()
{
    verify_file_state_in_env NOT_IN_ENV $SYMLINK_NAME_IN_ENV
    verify_file_state_in_fs FS_SYMLINK $SYMLINK_FILE_FROM_FS
       
    pushd $VOBS_DIR > /dev/null
    tar -rf $ENV_TAR_FILE $SYMLINK_NAME_IN_ENV
    popd > /dev/null
}

remove_symlink()
{
    verify_file_state_in_env ENV_SYMLINK $SYMLINK_NAME_IN_ENV

    tar -f $ENV_TAR_FILE --delete $SYMLINK_NAME_IN_ENV

}

replace_symlink()
{
    verify_file_state_in_env ENV_SYMLINK $SYMLINK_NAME_IN_ENV
    verify_file_state_in_fs FS_SYMLINK $SYMLINK_FILE_FROM_FS

    remove_symlink
    add_symlink
}

set_cmd_unique()
{   
    if [ -z $CMD ]; then
	CMD=$1
    else
	echo more than one command is not allowed
	exit 1
    fi
}

create_cs_from_gm()
{
    assert_current_activity_exists
    remove_empty_lines_from_eclipsed_files
    config_spec_temp=$TARGET_ENV_DIR_PATH/config_spec_temp
    config_spec_final=$TARGET_ENV_DIR_PATH/config_spec_final

    if [ $1 == "fusion" ]; then
	edit_config_spec_tpl_fusion $config_spec_temp $config_spec_final
    elif [ $1 == "mor" ]; then
	edit_config_spec_tpl_mor $config_spec_temp $config_spec_final
    fi
    # Now the config_spec_tpl is already updated. 
    # We do not check-in yet because we want to compare the previous and the current versions of the eclipsed files.
    echo before compare
#    compare_eclipsed_files_versions $config_spec_final
    echo after compare

    finalize_create_cs_from_gm $config_spec_temp $config_spec_final
    echo after finalize

}

remove_empty_lines_from_eclipsed_files()
{
    # delete empty lines from the file eclipsed_files
    sed -i '/^$/d' $TARGET_ENV_DIR_PATH/eclipsed_files
}

edit_config_spec_tpl_fusion()
{
    # check if the parameters USE_RECOMMENDED_MSL=true and USE_RECOMMENDED_DMS=true
    # else read the DMS and MSL versions from the file cs_input_file
    input_file=$TARGET_ENV_DIR_PATH/cs_input_file
    if [ $USE_RECOMMENDED_MSL == "true" ]; then 
	MSL_VERSION=`cleartool lsstream -fmt "%[rec_bls]Np" MSL_Integration_Int@/vobs/CMS_INTEGRATION_PROJECTS | grep MSL_BLD`
	if [ -z $MSL_VERSION ]; then
	    echo $0: Error: cleartool command failed to find recommended baseline for msl
	    exit 1
	fi
    else
	MSL_VERSION=`grep MSL_VERSION $input_file | egrep -v ^# | sed s/MSL_VERSION=//g`
	if [ -z $MSL_VERSION ]; then
	    echo $0: Error: cleartool command failed to find recommended baseline for msl
	    exit 1
	fi
    fi

    if [ $USE_RECOMMENDED_DMS == "true" ]; then
	DMS_VERSION=`cleartool lsstream -fmt "%[rec_bls]Np" DMS_MASTER_Integration_2_Int@/vobs/DARWIN_INTEGRATION_PROJECTS | grep darwin_middleware_services`
	if [ -z $DMS_VERSION ]; then
	    echo $0: Error: cleartool command failed to find recommended baseline for dms
	    exit 1
	fi
    else
	DMS_VERSION=`grep DMS_VERSION $input_file | egrep -v ^# | sed s/DMS_VERSION=//g`
    fi
    #take DUNASH version
    DUNASH_VERSION=`cleartool lsstream -fmt "%[rec_bls]Np" DUNASH_MAIN_Int@/vobs/TOOLS_UTILITIES_PROJECTS`
    if [ -z $DUNASH_VERSION ] ; then
	echo $0: Error: cleartool command failed to find recommended baseline for dunash
	exit 1
    fi

    config_spec_temp=$1
    # create the config_spec_tpl from the create_cs_from_msl_bld.sh script
    if [ -z $DMS_VERSION ]; then
	create_cs_from_msl_bld.sh -output $config_spec_temp -env $TARGET_ENV -msl-bl $MSL_VERSION -dunash-baseline $DUNASH_VERSION > /dev/null
    else
	create_cs_from_msl_bld.sh -output $config_spec_temp -env $TARGET_ENV -msl-bl $MSL_VERSION -dunash-baseline $DUNASH_VERSION -gm-baseline $DMS_VERSION > /dev/null
    fi
    
    config_spec_final=$2
    # edit the file - update notes about dms, msl and overrides versions as appear in the file cs_input_file
    echo "# NOTE: MSL VERSION=$MSL_VERSION" > $config_spec_final
    echo "# NOTE: DMS VERSION=$DMS_VERSION" >> $config_spec_final
    while read line
    do
      start_line=`echo "${line}" | awk -F= '{print $1}'`
      if [ "${start_line}" != "MSL_VERSION" ] && [ "${start_line}" != "DMS_VERSION" ]; then
	  first_chars=`echo "${line}" | cut -c1-2`
	  if [ "${first_chars}" != "##" ]; then
	      echo "# NOTE: ${line}" >> $config_spec_final
	  fi
      fi
    done < $input_file


    component_replacement $input_file $config_spec_temp $config_spec_final    

}

compare_eclipsed_files_versions()
{    
    SERVER_NAME=`uname -a | awk '{print $2}'`
    VIEW_NAME=ms_envedit_${SERVER_NAME}
    cleartool lsview $VIEW_NAME 2>/dev/null 1>/dev/null
    
    # if view does not exist, print error
    if [ "$?" != 0 ] ; then
	echo "$0: Error: The view ${VIEW_NAME} does not exist"
	exit 1
    fi

    # rebase ms_envedit
    cleartool rebase -view ${VIEW_NAME} -recommended -complete > /dev/null
    # definitions for ms_envedit
    ENVEDIT_VIEW_VOBS_PATH="/view/${VIEW_NAME}/vobs"
    ENVEDIT_VIEW_ENVS_PATH="CMS_MEDIA_SERVICES/Media_Streamer/generic/tools/config_envs"
    ENV=ENVEDIT_SANDBOX_Env
    ENVEDIT_ENV_PATH=$ENVEDIT_VIEW_VOBS_PATH/$ENVEDIT_VIEW_ENVS_PATH/$ENV

    # lock function
    semaphore=$ENVEDIT_VIEW_VOBS_PATH/CMS_MEDIA_SERVICES/Media_Streamer/generic/tools/bin/envedit.lock
    if [ -f $semaphore ]; then
	echo "Warning: The envedit.lock already exists, and will be stolen in 5 minutes."
    fi
    lockfile -l 300 $semaphore
    # copy the environment files to ms_envedit view to the env ENVEDIT_SANDBOX_Env
    rm -rf $ENVEDIT_ENV_PATH
    cp -r $TARGET_ENV_DIR_PATH $ENVEDIT_ENV_PATH
    
    # change view to ms_envedit and change env to ENVEDIT_SANDBOX_Env
    pushd $ENVEDIT_ENV_PATH > /dev/null
    export SILENT_CHANGE_ENV=y
    ms_change_cs.sh $ENV > /dev/null
    config_spec_final=$1
    while read line
    do
      # check if the file does not exist
      if [ ! -f $ENVEDIT_VIEW_VOBS_PATH/$line ]; then
	  echo "$0: Error: The file $line does not exist"
	  exit 1
      else
	  # save eclipsed file 
	  cp $ENVEDIT_VIEW_VOBS_PATH/$line $ENVEDIT_VIEW_VOBS_PATH/$line.bak

	  # remove eclipsed files
	  rm -f $ENVEDIT_VIEW_VOBS_PATH/$line.generated_by_copy_privates_script
	  rm -f $ENVEDIT_VIEW_VOBS_PATH/$line
	  
	  # find the component name
	  file=`cleartool ls -l $ENVEDIT_VIEW_VOBS_PATH/$line`
	  component=`echo "${file}" | awk '{print $5}' | awk -F] '{print $2}' | awk -F/ '{print $2}'`

	  # find the old and new baselines
	  old_baseline=`grep /$component/ config_spec_tpl | awk '{print $3}'`
	  new_baseline=`grep /$component/ $config_spec_final | awk '{print $3}'`

	  # check if the 2 files are different
	  diff $ENVEDIT_VIEW_VOBS_PATH/$line@@/$old_baseline $ENVEDIT_VIEW_VOBS_PATH/$line@@/$new_baseline > /dev/null 2> /dev/null
	  if [ $? -ne 0 ]; then
	      echo "Warning: The file $line was changed between its previous version in the config_spec_tpl file and its new version in the current config_spec_tpl file."
	      echo "IMPORTANT: You should manually update the eclipsed file to the new version !!!"
	      
	      #try to merge
	      merge -p $ENVEDIT_VIEW_VOBS_PATH/$line.bak $ENVEDIT_VIEW_VOBS_PATH/$line@@/$old_baseline $ENVEDIT_VIEW_VOBS_PATH/$line@@/$new_baseline > $ENVEDIT_VIEW_VOBS_PATH/$line.patch_proposel
	      
	      echo "a proposed eclipsed file is $ENVEDIT_VIEW_VOBS_PATH/$line.patch_proposel"
	  fi
          
          rm -rf $ENVEDIT_VIEW_VOBS_PATH/$line.bak
          rm -rf $ENVEDIT_VIEW_VOBS_PATH/$line.diff
      fi
    done < eclipsed_files
    popd > /dev/null
    rm -f $semaphore
}

finalize_create_cs_from_gm()
{
    config_spec_temp=$1
    config_spec_final=$2
    # update the config_spec_tpl and check-in
    cp $config_spec_final $TARGET_ENV_DIR_PATH/config_spec_tpl
    rm -f $config_spec_temp
    rm -f $config_spec_final
}
      
edit_config_spec_tpl_mor()
{
    # check if the parameters USE_RECOMMENDED_LLT=true
    # else read the LLT version from the file cs_input_file
    input_file=$TARGET_ENV_DIR_PATH/cs_input_file
    if [ $USE_RECOMMENDED_LLT == "true" ]; then
	LLT_VERSION=`cleartool lsstream -fmt "%[rec_bls]Np" LLT_Main_Int@/vobs/XTV_PVOB | grep LLT_BLD`
	if [ -z $LLT_VERSION ]; then
	    echo $0: Error: cleartool command failed to find recommended baseline for llt
	    exit 1
	fi
    else
	LLT_VERSION=`grep LLT_VERSION $input_file | egrep -v ^# | sed s/LLT_VERSION=//g`
	if [ -z $LLT_VERSION ]; then
	    echo $0: Error: --recommended-llt not defined and $input_file does not specify LLT_VERSION
	    exit 1
	fi
    fi

    config_spec_temp=$1
    # create the config_spec_tpl from the create_cs_from_evolution.sh script
    create_cs_from_evolution.sh -output $config_spec_temp -env $TARGET_ENV -llt-baseline $LLT_VERSION > /dev/null
    
    config_spec_final=$2
    # edit the file - update notes about llt and overrides versions as appear in the file cs_input_file
    echo "# NOTE: LLT VERSION=$LLT_VERSION" > $config_spec_final
    while read line
    do
      start_line=`echo "${line}" | awk -F= '{print $1}'`
      if [ "${start_line}" != "LLT_VERSION" ] ; then
	  first_chars=`echo "${line}" | cut -c1-2`
	  if [ "${first_chars}" != "##" ]; then
	      echo "# NOTE: ${line}" >> $config_spec_final
	  fi
      fi
    done < $input_file
    component_replacement $input_file $config_spec_temp $config_spec_final
}

component_replacement()
{
    input_file=$1
    config_spec_temp=$2
    config_spec_final=$3
    # update the components that appear at the cs_input_file to the correct versions in the config_spec_tpl
    while read line
    do
      start_line=`echo "${line}" | awk '{print $1}'`
      if [ "${start_line}" == "element" ]; then
	  component=`echo "${line}" | awk '{print $2}' | awk -F] '{print $2}' | awk -F/ '{print $2}'`
	  if [ ! -z $component ]; then
	      ans=`grep ${component}_VERSION= $input_file | egrep -v ^#`
	      if [ ! -z $ans ] ; then
		  new_version=`echo $ans | awk -F= '{print $2}'`
		  line=`echo "${line}" | sed "s|\(.*$component.*\"\) \([^ ]*\) \(.*\)|\1 $new_version \3|"`
	      fi
	  fi
      fi
      echo "${line}" >> "${config_spec_final}"
    done < $config_spec_temp
    
}


################################################
#         START OF SCRIPT MAIN                 #
################################################

# Environment on which we work
TARGET_ENV=""

# Default
TARGET_REQUIRED="true"

# Full path to the directory of the environment we are creating / changing / querying 
# and to the contained files
TARGET_ENV_DIR_PATH=""
ENV_TAR_FILE=""
ENV_ECLIPSED_FILES_FILE=""
ENV_CONFIG_SPEC_TPL_FILE=""
ENV_LS_STREAM_FILE=""

# Full path to config_envs directory in the current view
ENVS_DIR_PATH=""

# File appearing in the current view (FS) to add or replace.
# These variables are not suitable for 'removal' from the environment, since the removed element may not
# even exist in the view. 
FILE_FROM_FS=""
SYMLINK_FILE_FROM_FS=""

# The part of the file name after the vobs directory
# This may be either part of full path of file existing in the current view (FS)
# or a short name of the file (i.e. from 'vobs' as appearing in the files describing the environment)
FILE_NAME_IN_ENV=""

# View to use for creating a view (for --create-env command where --from-other-view or --from-current-view were specified)
FROM_VIEW=""

# Command name. Must be one for every run of the script
CMD=""

DRAFT=no

EMPTY=no

# Do check in and check out for operations that require it
DOCICO=yes

# flags for check-in and check-out
CICO_ECLIPSED_FILES="false"
CICO_CONFIG_SPEC_TPL="false"
CICO_CHANGES_TAR_TXT="false"

# default parameters for create-cs-from-gm
USE_RECOMMENDED_MSL="false"
USE_RECOMMENDED_DMS="false"

# default parameters for create-cs-from-evolution
USE_RECOMMENDED_LLT="false"

# if no arguments - print usage
if [ $# -eq 0 ]; then
    usage
    exit 1
fi

# set the vobs directory 
VOBS_DIR=`pwd | grep -o .*vobs`
if [ -z $VOBS_DIR ]; then
    echo must run from within a view and under the vobs directory
    exit 1
fi

# Start feeding command and options into approprate script variables
while [ $# -gt 0 ]; do
    case $1 in
        --help)
            usage
            exit 0
            ;;
	--create-env)
	    CMD="create_env"
	    shift
	    ;;
        --publish-env)
	    CMD="publish_env"
	    shift
	    ;;
	--create-cs-from-gm)
	    CMD="create_cs_from_gm fusion"
	    CICO_ECLIPSED_FILES="true"
	    CICO_CONFIG_SPEC_TPL="true"
	    shift
	    ;;
	--create-cs-from-evolution)
	    CMD="create_cs_from_gm mor"
	    CICO_ECLIPSED_FILES="true"
	    CICO_CONFIG_SPEC_TPL="true"
	    shift
	    ;;
	--nocico)
	    DOCICO=no
	    shift
	    ;;	
	--env)
	    TARGET_ENV=$2
	    shift 2
	    ;;
	--draft)
	    DRAFT=yes
	    shift
	    ;;
        --from-other-view)
	    FROM_VIEW=$2
	    shift 2
	    ;;
	--from-current-view)
	    FROM_VIEW=`cleartool lsview -cview -short 2>/dev/null`
	    shift
	    ;;
	--empty)
	    EMPTY=yes
	    shift
	    ;;
	--coall)
	    echo coall not implemented yet
	    shift
	    ;;
	--ciall)
	    echo ciall not implemented yet
	    shift
	    ;;
	--add-private)	    
	    set_cmd_unique add_private
	    FILE_FROM_FS=$2
	    CICO_CHANGES_TAR_TXT="true"
	    shift 2
	    ;;
	--remove-private)
	    set_cmd_unique remove_private
	    FILE_NAME_IN_ENV=$2
	    CICO_CHANGES_TAR_TXT="true"
	    shift 2
	    ;;
	--replace-private)
	    set_cmd_unique replace_private
	    FILE_FROM_FS=$2
	    CICO_CHANGES_TAR_TXT="true"
	    shift 2
	    ;;
	--add-eclipse)
	    set_cmd_unique add_eclipse
	    FILE_FROM_FS=$2
	    CICO_ECLIPSED_FILES="true"
	    CICO_CHANGES_TAR_TXT="true"
	    shift 2
	    ;;
	--remove-eclipse)
	    set_cmd_unique remove_eclipse
	    FILE_NAME_IN_ENV=$2
	    CICO_ECLIPSED_FILES="true"
	    CICO_CHANGES_TAR_TXT="true"
	    shift 2
	    ;;
	--replace-eclipse)
	    set_cmd_unique replace_eclipse
	    FILE_FROM_FS=$2
	    CICO_ECLIPSED_FILES="true"
	    CICO_CHANGES_TAR_TXT="true"
	    shift 2
	    ;;
	--add-symlink)
	    set_cmd_unique add_symlink
	    SYMLINK_FILE_FROM_FS=$2
	    CICO_CHANGES_TAR_TXT="true"
	    shift 2
	    ;;
	--remove-symlink)
	    set_cmd_unique remove_symlink
	    SYMLINK_NAME_IN_ENV=$2
	    CICO_CHANGES_TAR_TXT="true"
	    shift 2
	    ;;
	--replace-symlink)
	    set_cmd_unique replace_symlink
	    SYMLINK_FILE_FROM_FS=$2
	    CICO_CHANGES_TAR_TXT="true"
	    shift 2
	    ;;
	--set-default-env)
	    set_cmd_unique set_default_env
	    TARGET_ENV=$2
	    shift 2
	    ;;
	--get-default-env)
	    set_cmd_unique get_default_env
	    shift 
	    ;;
	--cview-env)
	    TARGET_ENV=`cleartool catcs | grep /view/ | sed 's|.*/view/\(.*\)|\1|g'`
	    if [ ! -z "$TARGET_ENV" ] ; then
		echo "Using environment $TARGET_ENV"
	    fi
	    shift
	    ;;
	--list-files)
	    set_cmd_unique list_files
	    shift
	    ;;
	--list-envs)
	    TARGET_REQUIRED="false"
	    set_cmd_unique list_envs
	    shift
	    ;;
	--recommended-msl)
	    USE_RECOMMENDED_MSL="true"
	    shift
	    ;;
	--recommended-dms)
	    USE_RECOMMENDED_DMS="true"
	    shift
	    ;;
	--recommended-llt)
	    USE_RECOMMENDED_LLT="true"
	    shift
	    ;;
        *)
            echo "Invalid option: $1" 1>&2
            exit 1
            ;;
    esac
done

finalize_variables

consistency_checks

eval $CMD

finalize_checkin

# WORKLOG:

# DONE:
# help - implemented
# create
# publish env

# TODO:

# coall
# ciall
