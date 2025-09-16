Same as disk_imm_conf_user_del_sufficient_set_README.txt

The change here is that the EPG first cancels only one job (instead of the 2 offered in the sufficicent set)
and commits the resolution with only_if_resolved==XTRUE. The expected result is that 
the conflict is not resolved and no instruction is sent.
Then the EPG cancels the second job and calls commit again with only_if_resolved==XTRUE.
This time the conflict is resolved and an instruction iterator is issued with 2 instructions.
