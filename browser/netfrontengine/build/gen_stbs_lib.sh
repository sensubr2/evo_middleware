#/bin/sh

echo ""
echo ""
echo "Generating the splitted libraries..."
echo $1
echo $2

libstr=
libstr1=
libstr2=
libstr3=
libstr4=
libstr5=
mainlibstr=
count=1
libnum=1

output_file=$1
ar="$2"
echo $ar

until [ "$*" = "" ]
do
  libstr=$libstr" "$3
  if [ $count -eq 200 ]
  then
	  if [ $libnum -eq 1 ]; then
		  libstr1=$libstr1""$libstr
      elif [ $libnum -eq 2 ]; then
		  libstr2=$libstr2""$libstr
	  elif [ $libnum -eq 3 ]; then
		  libstr3=$libstr3""$libstr
      elif [ $libnum -eq 4 ]; then
		  libstr4=$libstr4""$libstr	
		  
      fi		  
	  libnum=`expr $libnum + 1`	  
	  libstr=
	  count=0
  fi	  
  shift
  count=`expr $count + 1`
done
echo $count 
echo "Number of Splitted Libraries : $libnum"

if [ $libnum -eq 1 ]; then
    libstr1=$libstr1""$libstr
	"$ar" /nologo /out:$output_file""1.lib $libstr1
	mainlibstr=$output_file""1.lib
elif [ $libnum -eq 2 ]; then
    libstr2=$libstr2""$libstr
	"$ar" /nologo /out:$output_file""1.lib $libstr1
	"$ar" /nologo /out:$output_file""2.lib $libstr2
	mainlibstr=$output_file""1.lib" "$output_file""2.lib
elif [ $libnum -eq 3 ]; then
    libstr3=$libstr3""$libstr
	"$ar" /nologo /out:$output_file""1.lib $libstr1
	"$ar" /nologo /out:$output_file""2.lib $libstr2
	"$ar" /nologo /out:$output_file""3.lib $libstr3
	mainlibstr=$output_file""1.lib" "$output_file""2.lib" "$output_file""3.lib
elif [ $libnum -eq 4 ]; then
    libstr4=$libstr4""$libstr
    "$ar" /nologo /out:$output_file""1.lib $libstr1
	"$ar" /nologo /out:$output_file""2.lib $libstr2
	"$ar" /nologo /out:$output_file""3.lib $libstr3
    "$ar" /nologo /out:$output_file""4.lib $libstr4
	mainlibstr=$output_file""1.lib" "$output_file""2.lib" "$output_file""3.lib" "$output_file""4.lib
elif [ $libnum -eq 5 ]; then
    libstr5=$libstr5""$libstr
	"$ar" /nologo /out:$output_file""1.lib $libstr1
	"$ar" /nologo /out:$output_file""2.lib $libstr2
	"$ar" /nologo /out:$output_file""3.lib $libstr3
    "$ar" /nologo /out:$output_file""4.lib $libstr4
    "$ar" /nologo /out:$output_file""5.lib $libstr5
    mainlibstr=$output_file""1.lib" "$output_file""2.lib" "$output_file""3.lib" "$output_file""4.lib" "$output_file""5.lib	
fi	

echo "Generating Main Library..."

"$ar" /nologo /out:$output_file"".lib $mainlibstr