#! /usr/bin/python
import json
import os
import sys

# install test pkg and it's runtime dependencies
def install_pkgs() :
    if(os.path.isfile("debfile")): 
        os.remove("debfile")
    os.system("ls ../uhfdk-main*.deb > debfile")
    pkg_name = open("debfile", "r").read()
    print "pkgname:" 
    print pkg_name    
    path_pkg_name = pkg_name[0:len(pkg_name)-1]
    
    if (not os.path.isfile(path_pkg_name)):
        print("Error: Build error!")
        return 0
    else :
        print "Installing packages...\n" 
        os.system("sudo apt-get install libqt4-core")
        os.system("sudo apt-get install libqtgui4")
        os.system("sudo apt-get install libqt4-network")
        os.system("sudo apt-get install libqt4-webkit")
        main_pkg_name = path_pkg_name
        print "main_pkg_name:"
        print main_pkg_name

        test_pkg_name = main_pkg_name.replace("main", "tests")
        print "test_pkg_name:"
        print test_pkg_name
        command_to_install_main = "sudo dpkg -i " + main_pkg_name
        command_to_install_test = "sudo dpkg -i " + test_pkg_name
        os.system(command_to_install_main)
        os.system(command_to_install_test)
        return 1
# run each test app
def run_tests(test_apps) :
    for index in range(len(test_apps)):
        test_app_name = test_apps[index]["@name"]
        test_app_path = test_apps[index]["@path"]
        test_run = test_app_path + test_app_name
        print "Executing test cases for " + test_run + "\n"

        command = test_run + " >> log/tests.log 2>&1"
        os.system(command)

# run all unit tests    
def run_all_tests():   
    print "Running unit tests...\n" 
    js_file = "test/tests.json"
    log_file = "log/tests.log"

    if (not os.path.isfile(js_file)):
        print("Error: %s file not found" % js_file)
        exit_code = 1
    else :
        config = json.loads(open(js_file).read())

        # clean up test log
        if (os.path.isfile(log_file)):
            os.remove(log_file)

        # parse qt test apps
        qt_tests = config["test suite"]["qt test"]["tests"]
        run_tests(qt_tests)

        # parse js test apps
        js_tests = config["test suite"]["js test"]["tests"]
        run_tests(js_tests)

    print "Please see tests.log for test result\n"

def main():
    exit_code = 0
    if(install_pkgs()): 
        run_all_tests()
    else: 
        print "Build error, not able to run unit tests!"
        exit_code = 1

    sys.exit(exit_code)

if __name__ == "__main__":
   main()


