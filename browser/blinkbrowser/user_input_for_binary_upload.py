#!/usr/bin/python
import os
import sys
import re
import subprocess
import shlex

binary_upload_config_file = '/auto/spvss-evo-general/bin_conf/copy_config'
user = os.environ['USER']
usage_str = '''
            This script will take input from user for the source and destination location of the binary to be copied to NFS and write into a config file.
            Another script -running periodically- will read the config file and copy the binaries.

                It will ask you to provide the source path and the destination path of the binary
                Also, note that you can not overwrite an existing binary, you will be allowed to place a newer version of the binary only

                If you are copying a folder, provide the parent folder name as the source
                    eg. if you have the source available under /auto/spvss-<>/user/<yourid>/KERN_<>
                            and you want to keep contents of this folder under /auto/spvss-evo-bin1/Published/code/KERN_<>/02 provide,
                                source location as :/auto/spvss-<>/user/<yourid>/KERN_<>/
                                destination location as :/auto/spvss-evo-bin1/Published/code/KERN_<>/02
                If you are copying a file provide,
                                source location as :/path/to/file/file_name
                                destination location as:/auto/spvss-evo-bin1/Published/code/KERN_<>/v1/parent/file'''
#print(usage_str+'\n\n')
src_location = str(sys.argv[1])
if not (os.path.isdir(src_location) or os.path.isfile(src_location)):
    print('Path '+ src_location +' is not accessible')
    sys.exit(1)
dest_location = str(sys.argv[2])
if (os.path.isdir(dest_location) or os.path.isfile(dest_location)):
    print('Destination location given already exists.. You can not re-write the existing file or folder')
    sys.exit(1)

if not(re.match(r'^/auto/spvss-evo-bin1/Published/code', dest_location)):
    print('Destination location should be in the binary partition /auto/spvss-evo-bin1/Published/code !!!')
    sys.exit(1)

write_line = src_location +' '+dest_location+' '+user+'\n'
try:
    f=open(binary_upload_config_file,'a')
    f.write(write_line)
    f.close
    print('This config file will be read once every 15 minutes and the source you have mentioned will be copied to the destination mentioned during next run...')

except Exception as e:
    print (str(e))
    print ('Config file will be read-only while a binary copy process is running... Please try again after some time !!!')
