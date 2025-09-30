echo ""; echo "===========CHL_makefile STARTED.==========="; echo ""
rm -fr mdm.e*
rm -fr objects/*
cp Makefiles/CHL_makefile makefile
make
if [ -f mdm.exe ];
then
echo ""; echo "CHL_makefile compilation SUCCESS."; echo ""
else
echo ""; echo "CHL_makefile compilation FAILED."; echo ""
exit
fi

echo ""; echo "===========MRDVR_makefile STARTED.==========="; echo ""
rm -fr mdm.e*
rm -fr objects/*
cp Makefiles/MRDVR_makefile makefile
make
if [ -f mdm.exe ];
then
echo ""; echo "MRDVR_makefile compilation SUCCESS."; echo ""
else
echo ""; echo "MRDVR_makefile compilation FAILED."; echo ""
exit
fi

echo ""; echo "===========TNL_makefile STARTED.==========="; echo ""
rm -fr mdm.e*
rm -fr objects/*
cp Makefiles/TNL_makefile makefile
make
if [ -f mdm.exe ];
then
echo ""; echo "TNL_makefile compilation SUCCESS."; echo ""
else
echo ""; echo "TNL_makefile compilation FAILED."; echo ""
exit
fi

echo ""; echo "===========RICHUI_makefile STARTED.==========="; echo ""
rm -fr mdm.e*
rm -fr objects/*
cp Makefiles/RICHUI_makefile makefile
make
if [ -f mdm.exe ];
then
echo ""; echo "RICHUI_makefile compilation SUCCESS."; echo ""
else
echo ""; echo "RICHUI_makefile compilation FAILED."; echo ""
exit
fi

echo ""; echo "===========PCDB_makefile STARTED.==========="; echo ""
rm -fr mdm.e*
rm -fr objects/*
cp Makefiles/PCDB_makefile makefile
make
if [ -f mdm.exe ];
then
echo ""; echo "PCDB_makefile compilation SUCCESS."; echo ""
else
echo ""; echo "PCDB_makefile compilation FAILED."; echo ""
exit
fi

echo ""; echo "===========ALL_ENABLED_makefile STARTED.==========="; echo ""
rm -fr mdm.e*
rm -fr objects/*
cp Makefiles/ALL_ENABLED_makefile makefile
make
if [ -f mdm.exe ];
then
echo ""; echo "ALL_ENABLED_makefile compilation SUCCESS."; echo ""
else
echo ""; echo "ALL_ENABLED_makefile compilation FAILED."; echo ""
exit
fi

echo ""; echo "===========ALL_DISABLED_makefile STARTED.==========="; echo ""
rm -fr mdm.e*
rm -fr objects/*
cp Makefiles/ALL_DISABLED_makefile makefile
make
if [ -f mdm.exe ];
then
echo ""; echo "ALL_DISABLED_makefile compilation SUCCESS."; echo ""
else
echo ""; echo "ALL_DISABLED_makefile compilation FAILED."; echo ""
exit
fi
