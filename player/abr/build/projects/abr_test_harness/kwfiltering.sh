# Filtering kw results
echo "Filtering Klocwork results"
if [ -d ../../buildroot/fupd-pac0302/FUSION_PACE865_BCM7335_LNUX_01/KW/klocwork ]; then
	cd ../../buildroot/fupd-pac0302/FUSION_PACE865_BCM7335_LNUX_01/KW/klocwork
fi
if [ -f kwresults.txt ]; then
	awk -F';' '/\/ABR\/src\/.*\.cpp/' kwresults.txt > src.kwresults_with_pugixml.txt
	awk -F';' '/\/ABR\/src\/.*\.h/' kwresults.txt >> src.kwresults_with_pugixml.txt
	awk -F';' '/\/ABR\/src\/.*\.c/' kwresults.txt >> src.kwresults_with_pugixml.txt
	awk -F';' '/\/ABR\/src\/.*\.hpp/' kwresults.txt >> src.kwresults_with_pugixml.txt
	awk -F';' '/\/ABR\/UnitTests\/.*\.cpp/' kwresults.txt > test.kwresults.txt
	awk -F';' '/\/ABR\/ComponentTests\/.*\.cpp/' kwresults.txt >> test.kwresults.txt
	awk -F';' '/\/ABR\/AcceptanceTests\/.*\.cpp/' kwresults.txt >> test.kwresults.txt
	awk -F';' '/\/ABR\/MockTests\/.*\.cpp/' kwresults.txt >> test.kwresults.txt
fi

if [ -f src.kwresults_with_pugixml.txt ]; then
	sed '/pugixml/d' src.kwresults_with_pugixml.txt > src.kwresults.txt
fi

if [ -f src.kwresults_with_pugixml.txt ]; then
	rm src.kwresults_with_pugixml.txt
fi
