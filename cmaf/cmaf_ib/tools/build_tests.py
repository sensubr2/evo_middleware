#!/usr/bin/python

import sys
import os
import glob
import json

# usage
def usage():
    os.system("echo Usage:\n")
    os.system("echo Clone CMAF from repo before build: default does not clone\n")
    os.system("echo         build_test.py -c or --clone \n")
    os.system("echo Build CMAF from master: default builds from develop branch\n")
    os.system("echo         build_test.py -m or --master \n")
    os.system("echo Do not run CMAF unit test: default runs all unit tests\n")
    os.system("echo         build_test.py -n or --no_test \n")


#clone from repo
def clone(branch_name):
    os.system("sudo apt-get install git -y")
    os.system("echo Cloning...\n")
    os.system("git clone http://stash.fr.nds.com/scm/tn/cmaf.git")
    os.chdir("cmaf")
    os.system("git submodule init")
    os.system("git submodule update")
    if (branch_name == "develop"):
        os.system("echo Checking out develop branch...\n")
#       os.system("git checkout -b mydev remotes/origin/develop")
        os.system("git checkout -b develop remotes/origin/develop")
    else:
	if (branch_name == "master"):
            os.system("echo Checking out master branch...\n")
#           os.system("git checkout -b mymaster remotes/origin/master")
            os.system("git checkout -b master remotes/origin/master")

#Pull from repo
def pull(branch_name):
    if (branch_name == "develop"):
        os.system("echo Checking out develop branch...\n")
#       os.system("git checkout mydev")
        os.system("git checkout develop")
    else:
        if(branch_name == "master"):
	    os.system("echo Checking out master branch...\n")
#           os.system("git checkout mymaster")
            os.system("git checkout master")
    os.system("git reset --hard HEAD")
    os.system("git clean -f -d")
    os.system("echo Pulling the recent changes...\n")
    os.system("git pull")
    os.system("git status")

# install build dependencies and build, log to Adk_build.log
def build():
    print "getting dependencies..."
    os.system("sudo apt-get install libqt4-dev -y")
    os.system("sudo apt-get install g++ -y");
    # build cmaf
    print "Building CMAF... Please see ./log/cmaf_build.log for more info\n"
    if not os.path.exists("log"):
        os.makedirs("log")

    os.system("qmake -r CONFIG+=debug CONFIG+=ENABLE_UNIT_TEST_BUILD cmaf.pro | tee log/cmaf_build.log")
    os.system("make clean")
    os.system("make")

def run_test():
    output = glob.glob("_output/*")
    if (len(output) == 0):
        os.system("echo Error: Build error!")
    else :
        os.system("echo Running unit tests...\n")

    os.chdir("_output")
    os.system("export LD_LIBRARY_PATH=.")
    os.system("./cmaf_tests >> ../log/tests.log 2>&1");
    os.chdir("..")
#   os.system("tests/run_tests.py");

def main():
    args = sys.argv[1:]
    if "-h" in args or "--help" in args:
        usage()
    else:
        if ("-c" in args or "--clone" in args or "-m" in args or "--master" in args or "-n" in args or "--no_test" in args):
            if ( os.path.exists("cmaf") and os.path.exists("./cmaf/.git")):
		    os.chdir("cmaf")
		    if ("-m" in args or "--master" in args):
                       pull("master")
                    else:
                       pull("develop")
	    else:
	        # clone: default will checkout develop branch
                if ("-c" in args or "--clone" in args):
                    if ("-m" in args or "--master" in args):
                       clone("master")
                    else:
                       clone("develop")

            #Cleanup the old packages before starting the build.
	    os.system("echo Cleaning up the binaries...\n")
#           os.system("rm -f ../output")
	    os.system("rm -f ./_output")
	    #Build a nd run unit tests
            build()
	    if (not ("-n" in args or "--no_test" in args)):
            	run_test()

        else:
	    if(len(args) == 0):
		os.chdir("cmaf")
		#Cleanup the old packages before starting the build.
	        os.system("echo Cleaning up the binaries...\n")
#               os.system("rm -f ../output")
	        os.system("rm -f ./_output")
		#Build and run unit tests
		build()
                run_test()
	    else:
	        os.system("echo Wrong command: ")
        	os.system("echo Please use \"build.py -h or build.py --help\" for more info")


    sys.exit(2)

if __name__ == "__main__":
   main()
