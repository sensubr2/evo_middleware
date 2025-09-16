# Version 2.0
BEGIN {
# Records are semicolon to semicolon
# Tokens are whitespace delimited
RS="\;($|[[:space:]]*/\*[^*]*\*+([^*][^\*]*\*+)*/)"
FS="[\t ]*"
inrpc = 0
}

{
# AWK Works by looping over each "line"
# In our case, that means from the end of one statement to the end of the next

for (i=1; i<= NF; i++)                                   		# For each field (whitespace separated)
{
#print "(" inrpc ") Got|" $i "|DoneGot"

if (inrpc == 1) {
  if ($i ~ /\*\//)
     inrpc = 0
  }
else {
  if            ( $i ~ /\/\*/ && $(i+1) ~ /\\XRPC/  ) {
    inrpc = 1
    i++
  }
  else if       ( $i ~ /\/\*\\XRPC_O((FF)|N)\*\//)
    doNothing++
  else if       ( $i ~ /\/\*\\XRPC/)
    inrpc = 1
  else
    printf("%s ",$i)
}
}
print ";"
}                                                      			# Loop over the file

END {
}
