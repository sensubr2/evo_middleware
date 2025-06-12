echo "generating libabr.so"
g++ -o libabr.so -shared ../src/*.o  ../HttpClient/src/*.o  ../SSPK_Wrapper/src/*.o ../SSPK_Wrapper/src/libsspkwrapper.a  ../Mocks/Vgcdrm/vgcdrm_mock.o -lcurl
echo "done."
echo "generating the wrapper"
ctypesgen.py  -o abr.py -l libabr.so defines.h  ../inc/ABR.h
echo "done."
echo "moving libabr.so abr.py to ../AbrPlayer/abr/"
mv libabr.so abr.py ../AbrPlayer/abr/
echo "done."

