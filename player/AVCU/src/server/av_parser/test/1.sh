
mkdir -p output
rm output/*
valgrind --tool=massif --massif-out-file=/tmp/m_shim  ./parser.out $1 2> shim_2 > shim_1
valgrind --tool=massif --massif-out-file=/tmp/m_ff    ./parser_ff.out $1 2> ff_2 > ff_1
ms_print --x=100 /tmp/m_shim > m_shim
ms_print --x=100 /tmp/m_ff > m_ff
md5sum output/*

vim -d *_2
