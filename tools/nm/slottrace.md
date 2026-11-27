# slottrace.py: trace cc1 stack-slot allocation (gcc 2.7.2 assign_stack_temp)

Prints every temp-slot allocation (size, block level, frame offset; sp offset = off + 0x10),
plus PUSH/POP of temp-slot levels, for a preprocessed TU:

    (printf '#line 1 "src/main/animate.c"\n'; cat src/main/animate.c) | cpp -P -undef -D__GNUC__=2 \
      -Dmips -D__psx__ -DINCLUDE_ASM_USE_MACRO_INC=1 -DNON_MATCHING -Iinclude -Isrc > /tmp/in.i
    gdb -batch -ex 'set pagination off' \
      -ex 'set args -quiet -O2 -G8 -mgas -mgpOPT -mgpopt -msoft-float -fno-builtin -funsigned-char -o /dev/null /tmp/in.i' \
      -x tools/nm/slottrace.py tools/compilers/gcc-2.7.2-psx/cc1

Output lines: `ALLOC size=N keep=K lvl=L off=O fo=F` (off is the slot's frame offset; add 0x10 for the
sp offset), `PUSH lvl=N`, `POP lvl=N`. Scalars made addressable later (put_var_into_stack) go through
assign_stack_local and are not shown. The lvl printed on PUSH/POP is the level before the call.
