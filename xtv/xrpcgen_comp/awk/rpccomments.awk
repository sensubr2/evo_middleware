# Version 2.1

BEGIN {
# Records are semicolon to semicolon Tokens are whitespace delimited
RS="\;($|[[:space:]]*/\*[^*]*\*+([^*][^\*]*\*+)*/)"
FS="[\t ]*"
rpccheck = 1
proj = ENVIRON["PROJNAME"]
}

{
# AWK Works by looping over each "line" In our case, that means from the end of one statement to the end of the
# next

outline = ""
printme = 1
typedefFound = 0
for (i=1; i<= NF; i++) # For each field (whitespace separated)
{
#  print "\tGot |" $i "|"
  addme = 1 # Will we use this token
#  printme = 1 # Will this token be printed regularly or specially
  varField = i								# Where is the variable to which this token refers
  rpcadd = ""								# What we'll append
  exitloop = 0								# Are we at the end

  # cint can't handle the inline keyword
  if ($i ~ /inline/) {
    continue
  }

  # cint can't handle the extern keyword, but we have to allow extern "C"
  if ($i ~ /extern/ && ($(i+1) !~ /\"C\"/)) {
    continue
  }

  if ( ($i ~ /\/\*/ ) && ($(i+1) ~ /\\XRPC_OFF/) && ($(i+2) ~ /\*\//) )  {
    if ($(i+1) ~ /\\XRPC_OFF\(.*\)/) {
      pOpen = index($(i+1),"(")
      pClose = index($(i+1),")")
      proj2test = substr($(i+1),pOpen+1,pClose-pOpen-1)
      if (proj2test != proj) {
        i=i+2
        continue
      }
    }
    toprint = substr($i,1,index($i,"/*")-1)
    outline = outline " " toprint
    rpccheck = 0
    i=i+2
    continue
  }
  if ( ($i ~ /\/\*\\XRPC_OFF/ ) && ($(i+1) ~ /\*\//) )    {
     if ($(i) ~ /\\XRPC_OFF\(.*\)/) {
      pOpen = index($(i),"(")
      pClose = index($(i),")")
      proj2test = substr($(i),pOpen+1,pClose-pOpen-1)
      if (proj2test != proj) {
        i=i+1
        continue
      }
    }
    toprint = substr($i,1,index($i,"/*")-1)
    outline = outline " " toprint
    rpccheck = 0
    i=i+1
    continue
  }
  if ($i ~ /\/\*\\XRPC_OFF\*\//)  {
       if ($(i) ~ /\\XRPC_OFF\(.*\)/) {
      pOpen = index($(i),"(")
      pClose = index($(i),")")
      proj2test = substr($(i),pOpen+1,pClose-pOpen-1)
      if (proj2test != proj) {
        continue
      }
    }
  toprint = substr($i,1,index($i,"/*")-1)
    outline = outline " " toprint
    rpccheck = 0
    continue
  }
  if ( ($i ~ /\/\*/ ) && ($(i+1) ~ /\\XRPC_ON/) && ($(i+2) ~ /\*\//) )  {
    if ($(i+1) ~ /\\XRPC_ON\(.*\)/) {
      pOpen = index($(i+1),"(")
      pClose = index($(i+1),")")
      proj2test = substr($(i+1),pOpen+1,pClose-pOpen-1)
      if (proj2test != proj) {
        i=i+2
        continue
      }
    }
    toprint = substr($(i+2),index($(i+2),"*/")+2);
    outline = outline " " toprint
    rpccheck = 1
    i=i+2
    continue
  }
  if ( ($i ~ /\/\*\\XRPC_ON/ ) && ($(i+1) ~ /\*\//) )  {
    if ($(i) ~ /\\XRPC_ON\(.*\)/) {
      pOpen = index($(i),"(")
      pClose = index($(i),")")
      proj2test = substr($(i),pOpen+1,pClose-pOpen-1)
      if (proj2test != proj) {
        i=i+1
        continue
      }
    }
    toprint = substr($(i+1),index($(i+1),"*/")+2);
    outline = outline " " toprint
    rpccheck = 1
    i=i+1
    continue
  }
  if ($i ~ /\/\*\\XRPC_ON\*\//)  {
    if ($(i) ~ /\\XRPC_ON\(.*\)/) {
      pOpen = index($(i),"(")
      pClose = index($(i),")")
      proj2test = substr($(i),pOpen+1,pClose-pOpen-1)
      if (proj2test != proj) {
          continue
      }
    }
    toprint = substr($i,index($i,"*/")+2);
    outline = outline " " toprint
    rpccheck = 1
    continue
  }

  if (!rpccheck)
    continue

  # First check for RPC without a type def
  # AKA a variable
  if (((($(i+1) == "/*") && ($(i+2) == "\\XRPC")) || ($(i+1)=="/*\\XRPC"))  && rpccheck ) # && !typedefFound
  {                                                  		   	# Start Variable processing
    if ($(i+1) == "/*\\XRPC")
      i--
    rpcadd = SUBSEP "^"                                        		# RPC strings begin with ^
    j = i+3								# Next record
    do {
      curToken = $j							# We want to edit it without changing the original
      if (curToken ~ /\*\//)						# Ends with */
      {
        curIndex = index(curToken,"*/")
        if (curToken ~ /\*\/\/\*/)					# If it has *//*
          $(j+1) = " /* " $(j+1)					# Change the next argument to begin with /*
        curToken = substr(curToken,1,curIndex-1)			# Strip away the */
        exitloop = 1
      }
      if (substr(curToken,1,1) == "(" && substr(curToken,length(curToken),1) == ")")	# Parentheses
        curToken = substr(curToken,2,length(curToken)-2)

      if (curToken ~ /[A-Za-z_]+\([A-Za-z0-9_]+\)/) {
         pOpen = index(curToken,"(")
         pClose = index(curToken,")")
         part1 = substr(curToken,1,pOpen-1)
         part2 = substr(curToken,pOpen+1,pClose-pOpen-1)
         curToken = part1 "_" part2
      }
      if (curToken)
        rpcadd = rpcadd curToken "^" 					# Add it to the list with an _ afterwards
    } while (j++<=NF && !exitloop)

  rpcadd = rpcadd "^"
  i = j-1								# Because we stepped over the edge
  }                             					# End Variable processing

  # Now we'll check if it's for a real typedef
  else if ((($(i+1) == "/*") && ($(i+2) == "\\XRPC_T")) || $(i+1) == "/*\\XRPC_T"  && rpccheck)
  {   									# Start (Real) Typedef processing
    if ($(i+1) == "/*\\XRPC_T")
      i--
    rpcadd = SUBSEP "_"                                        		# RPC strings begin with ^

    j = i+3								# Next record
    do {
      curToken = $j							# We want to edit it without changing the original
      if (curToken ~ /\*\//)						# Ends with */
      {
        curIndex = index(curToken,"*/")
        if (curToken ~ /\*\/\/\*/)					# If it has *//*
          $(j+1) = " /* " $(j+1)					# Change the next argument to begin with /*
        curToken = substr(curToken,1,curIndex)				# Strip away the */
        exitloop = 1
        if (curToken ~ /\*\/\/\*/)
          outline = outline " /* "

      }
      if (substr(curToken,1,1) == "(" && substr(curToken,length(curToken),1) == ")")	# Parentheses
        curToken = substr(curToken,2,length(curToken)-2)
      if (curToken == "*")
        curToken = ""
      if (curToken)
        rpcadd = rpcadd curToken "_"                         		# Add it to the list with an _ afterwards
    } while (j++<=NF && !exitloop)

  # We don't add a caret here
  i = j-1								# Because we stepped over the edge


  # Output for a typedef is as follows:
  # First we print the original input
  printf
  print ";"
  # Then we print typedef void _param1_param2_NAME [no caret, and always type void]
   k=1
   while (substr($varField,k,1) == "*")
     k++
  $varField=substr($varField,k)

  print "typedef void " rpcadd $varField ";"
  # We no longer need the regular printing routine
  printme = 0
  }     		# End typedef processing

  # Finally, we check for a RPC with a typedef earlier
  # AKA a callback function
  else if (((($(i+1) == "/*") && ($(i+2) == "\\XRPC_CB")) || ($(i+1) == "/*\\XRPC_CB") ) && rpccheck)# We're beginning an RPC typedef comment block
  {                                    			# Start Callback processing

  # The function name is either in the form (*funcname), (funcname), or funcname.
    if (substr($i,1,1) == "("  )
      if (substr($i,2,1) == "*")
        funcname = substr($i,3,length($i)-3)
      else
        funcname = substr($i,2,length($i)-2)
    else
       funcname = $i

    if ($(i+1) == "/*\\XRPC_CB")
      j = i + 2
    else
      j = i + 3

    syncadd = ""

    do {
    # Note that for a callback, the only thing meaningful is CALLBACK, and A?SYNC
    # Because of this, we don't check for ANYTHING (except ASYNC or SYNC)
      curToken = $j							# We want to edit it without changing the original
      if (substr(curToken,length(curToken)-1) == "*/")			# Ends with */
      {
        if (curToken ~ /\*\/\/\*/)					# If it has *//*
          $(j+1) = " /* " $(j+1)					# Change the next argument to begin with /*
        curToken = substr(curToken,1,length(curToken)-2)		# Strip away the */
        exitloop = 1
      }

      if (substr(curToken,1,1) == "(" && substr(curToken,length(curToken),1) == ")")    # Parentheses
        curToken = substr(curToken,2,length(curToken)-2)

      if (curToken == "SYNC")                               		# Check for SYNC
        syncadd = "_SYNC_"
      else if (curToken == "ASYNC") 					# Check for ASYNC, too
        syncadd = "_ASYNC_"

       # We don't use rpcadd
       rpcadd = rpcadd curToken "^"                    			# Add it to the list with an _ afterwards
    } while (j++<=NF && !exitloop)

    # Output for a callback is as follows:
    # First we print the original input
    printf $0
    print ";"

    # Then we print the sync typedef
    # in the form "typedef void _A?SYNC_funcname"
    if (syncadd != "")
      print "typedef void " syncadd funcname ";"

    # Finally, we print the function in the form
    # return_type funcname_CBFUNC (var1, var2)
    # Where var1 and var2 are tagged according to the above rules
    # This sets up the beginning (return_type funcname_CBFUNC)
    outline = $(i-1) " " funcname "_CBFUNC "

    # We'll concatenate the normal printing
    printme = 1
    # We don't add this to the variable array
    addme = 0
    # After this point, we need to reset and get ready to process /* RPC */ variables
    typedefFound = 0
    i = j-1
   }			                                       		# End Callback processing

  # Build our output string [well, add this iteration to the existing string, usually]
  if (addme == 1) {
    if (rpcadd == "")							# Nothing to append
      outline = outline " " $i                        			# Just the input
    else {
      k = 1								# We remove all *'s from the variable name. This is only for native types, which indent attaches. Typedefs and defines are already seperate
        while (substr($varField,k,1) == "*")
          k++
        for (l=1; l<k; l++)
          outline = outline " * "
        outline = outline " " rpcadd substr($varField,l)		# Remove the *, and replace it at the beginning
    }
  }
}                                                      			# Loop over each field

#print "Outline = |" outline "|"
if (printme == 1 && outline !~ /^[ \t\n]*(\/\*([^*]|[\r\n]|(\*+([^*\/]|[\r\n])))*\*+\/)?[ \t\n]*$/ ) {
   printf "%s", outline
   printf ";"
  if (substr($i,length($i)) ~ /\n/)
    printf "\n"
}

}                                                      			# Loop over the file

END {
}
