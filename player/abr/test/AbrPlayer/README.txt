How to use the python wrapper.

Things that need to be installed:

For generating the wrapper:

 ctypesgen : https://code.google.com/p/ctypesgen/
    if you are in linux and have a standard instalation type in terminal
    easy_install ctypesgen
    if not try it frits if it doesn't recognize easy_install
    install firts setuptools : https://pypi.python.org/pypi/setuptools

    Note: some times comes with a bug:
    In ctypesgencore/parser/preprocessor.py
    Line 128:
    def parse(self, filename):
            """Parse a file and save its output"""
            cmd = self.options.cpp
            cmd += " -U __GNUC__ -dD"

    it has to be cmd += "  -dD", so remove -U __GNUC__



For QT ui
    install Qt4 and pyQt standard packages
        sudo apt-get install python-sip-dev pyqt4-dev-tools python-qt4-dev

    qcustomplot : https://github.com/mds5000/qcustomplot-python
        download, python configure, make, make install
        could also be necesarry to copy libqcustomplot.so.1 to <path to python instalation>/dist-packages/ usually /usr/lib/python2.7


For Gstreamer
    install standard package Gstreamer 1.0 (the plugin is only for 1.0 it will not work with 0.1 )
    e.g:
    sudo add-apt-repository ppa:gstreamer-developers/ppa
    sudo apt-get update
    sudo apt-get install gstreamer1.0*
    plug and pray :)


Generating the wrapper
    cd <local working path>/ABR/AbrPlayer && ./generate_wrapper.sh

cd <local working path>/ABR/AbrPlayer
export LD_LIBRARY_PATH=$PWD/abr:<path to python instalation>/dist-packages/ usually /usr/lib/python2.7


to run the AbrPlayer type python AbrPalyer.
  you can select an url or type a new one, play, pause and stop. not seeking at this monent
  will only work for TS delivery not ES.


any question alberto.casado.martin@cisco.com

**Note
    if you use other linux version distinct the debian or ubuntu, use the package manager that comes with it, if you have bad luck like me and Gstreamer dont work
    then, pray harder :)



