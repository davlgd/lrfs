# cc OUTPUT INPUT
#
# A compiler for a small part of C, to static x86-64 Linux programs. See cc.c
# for the language, and for a readable version of this program: most functions
# have the same names, and both must give the same results, byte for byte.
#
# Written for asm, after x86.def, which names the instructions.
#
# Registers kept during the whole program:
#   rbx  tok, the current word
#   rbp  type of the last expression
#   r12  next output byte
#   r13  next input character (src)
#   r14  end of the symbols
#   r15  lval, 1 if the generated rax is the address of the value
# Functions may change all the other ones, unless they say what they keep.
#
# Three functions read data placed right after their call, and return after it:
#   call %emit .n *...    adds these n bytes to the generated program
#   call %expect '(       checks that the current word is this one, and skips it
#   call %fatal "..." .0  prints this message and stops: it does not return
#
# A symbol is made of six 8-byte numbers:
#   +0 name, its place in memory   +8 its length   +16 kind
#   +24 type   +32 value   +40 size of the arguments, for a function

# Places in memory, and sizes. Why the code and the symbols cannot overflow is
# explained in cc.c.
=INPUT 00008000            # 0x0800000
=INPUT_LAST FFFF8F00       # INPUT + 1048575
=OUTPUT 00000001           # 0x1000000
=OUTPUT_FILE_SIZE 60000001 # OUTPUT + 96, in the program header
=OUTPUT_MEM_SIZE 68000001  # OUTPUT + 104, in the program header
=SYMBOLS 00000003          # 0x3000000, up to 0x6000000

# In the generated program
=BASE 00004000             # 0x400000: its first byte
=DATA 00008001             # 0x1800000: the first global variable
=DATA_LIMIT 0000007F
=ADDRESS 000040FF          # BASE - OUTPUT: from output place to address
=PLACE 0000C000            # OUTPUT - BASE: from address to output place

# Words. Other ones are the character itself, or both: first + 256 * second.
=NUMBER 30                 # as the character 0
=WORD 61                   # as the character a
=STRING 22                 # as the character "
=IF 00000100
=ELSE 01000100
=WHILE 02000100
=RETURN 03000100
=ENUM 04000100
=VOID 05000100             # the last three are the types
=CHAR 06000100
=LAST_KEYWORD 07000100     # long

# Kinds of symbols
=NEW 00
=KEYWORD 01
=CONSTANT 02               # also an array: the address of its first element
=LOCAL 03
=GLOBAL 04
=DECLARED 05               # a function without a body yet
=FUNCTION 06

# This header is also the one of the generated programs, except for both sizes.
:elf
  *7F454C46 *02010100 *0000000000000000   # ELF, 64-bit
  *0200 *3E00 $1                          # executable, x86-64
  &start $0                               # entry point, after these 120 bytes
  $64 $0                                  # program header offset
  $0 $0
  $0 *4000 *3800 *0100 *0000 *0000 *0000  # header sizes
  $1 $7                                   # loadable, all rights
  $0 $0                                   # offset in the file
  &elf $0 &elf $0                         # address, twice
  ~end $0                                 # size in the file
  *0000C005 $0                            # size in memory, up to 0x6000000
  *00100000 $0                            # alignment

# ---- Program ----

:start
  pop_rax                                 # argc
  cmp_eax,imm8 .3
  jne %error_usage
  pop_rax                                 # argv[0], ignored
  pop_qword[abs] &output_path
  pop_rdi                                 # the input path
  xor_esi,esi                             # read only
  mov_eax,imm32 $2                        # open: if it fails, so will read
  syscall
  mov_ebx,eax                             # ebx = file
  mov_r13d,imm32 INPUT
:read_more
  mov_edi,ebx
  mov_rsi,r13
  mov_edx,imm32 INPUT_LAST
  sub_edx,r13d                            # room left, minus the final zero
  je %error_big
  xor_eax,eax                             # read
  syscall
  test_eax,eax
  js %error_input
  je %compile
  add_r13,rax
  jmp %read_more

:compile
  mov_qword[abs],r13 &input_end
  mov_esi,imm32 &elf
  mov_edi,imm32 OUTPUT
  mov_ecx,imm32 $120
  rep_movsb
  mov_r12,rdi
  call %emit .27                          # it starts here, then main has its slot:
    *488B0424                             #   mov rax, [rsp]
    *488D4C2408                           #   lea rcx, [rsp + 8]
    *50 *51                               #   push rax; push rcx
    *FF1425 *93004000                     #   call [BASE + 147]
    *89C7                                 #   mov edi, eax
    *B83C000000                           #   mov eax, 60: exit
    *0F05                                 #   syscall

  mov_r14d,imm32 SYMBOLS
  mov_r13d,imm32 &prelude
  mov_edx,imm32 IF
:next_keyword
  push_rdx
  call %next
  pop_rdx
  mov_edi,imm32 KEYWORD .0 .0 .0
  call %add
  inc_edx
  cmp_edx,imm32 LAST_KEYWORD
  jbe %next_keyword
  call %next
  call %declaration                       # main
  call %declaration                       # syscall, whose body is here:
  mov_byte[r14-32],imm8 FUNCTION          # the last symbol
  lea_rax,[r12+disp32] ADDRESS
  mov_dword[r12-8],eax                    # its slot
  call %emit .23
    *488B442420                           #   mov rax, [rsp + 32]
    *488B7C2418                           #   mov rdi, [rsp + 24]
    *488B742410                           #   mov rsi, [rsp + 16]
    *488B542408                           #   mov rdx, [rsp + 8]
    *0F05 *C3                             #   syscall; ret

  mov_r13d,imm32 INPUT
  call %next
:next_declaration
  test_ebx,ebx
  je %finish
  call %declaration
  jmp %next_declaration

:finish
  dec_r13
  cmp_r13,qword[abs] &input_end
  jne %error_word                         # a zero, but not the final one
  mov_eax,imm32 SYMBOLS
:check_symbol
  cmp_dword[rax+16],imm8 DECLARED
  je %error_body
  add_rax,imm8 .48
  cmp_rax,r14
  jb %check_symbol
  mov_rbx,r12
  sub_rbx,imm32 OUTPUT                    # rbx = size of the output
  mov_qword[abs],rbx OUTPUT_FILE_SIZE
  mov_rax,qword[abs] &data
  sub_rax,imm32 BASE
  mov_qword[abs],rax OUTPUT_MEM_SIZE
  mov_rdi,qword[abs] &output_path
  mov_esi,imm32 *41020000                 # write, create, truncate
  mov_edx,imm32 *ED010000                 # mode 0755
  mov_eax,imm32 $2                        # open: if it fails, so will write
  syscall
  mov_edi,eax
  mov_esi,imm32 OUTPUT
  mov_edx,ebx
  mov_eax,imm32 $1                        # write
  syscall
  cmp_eax,ebx
  jne %error_output
  xor_edi,edi                             # status 0
:exit
  mov_eax,imm32 $60                       # exit
  syscall

# ---- Errors ----

:error_usage      call %fatal "usage: cc OUTPUT INPUT" .10 .0
:error_input      call %fatal "cannot read the input" .10 .0
:error_output     call %fatal "cannot write the output" .10 .0
:error_big        call %fatal "too big" .10 .0
:error_quote      call %fatal "missing quote" .10 .0
:error_escape     call %fatal "unknown escape" .10 .0
:error_number     call %fatal "bad number" .10 .0
:error_word       call %fatal "unexpected word" .10 .0
:error_unknown    call %fatal "unknown name" .10 .0
:error_defined    call %fatal "already defined" .10 .0
:error_body       call %fatal "function without a body" .10 .0
:error_arguments  call %fatal "wrong number of arguments" .10 .0
:error_variable   call %fatal "not a variable" .10 .0
:error_pointer    call %fatal "bad use of a pointer" .10 .0

:fatal                                    # the message comes after the call
  mov_edi,imm32 &message_line
  call %print
  mov_eax,dword[abs] &line
  mov_edi,imm32 &digits_end
  mov_ecx,imm32 $10
:fatal_digit
  xor_edx,edx
  div_ecx
  add_dl,imm8 '0
  dec_rdi
  mov_byte[rdi],dl
  test_eax,eax
  jne %fatal_digit
  call %print                             # the digits, and what follows them
  pop_rdi
  call %print
  mov_edi,imm32 $1                        # status 1
  jmp %exit

:print                                    # rdi = text, ending with a zero
  mov_rsi,rdi
  xor_edx,edx
:print_length
  cmp_byte[rsi+rdx],imm8 .0
  je %print_write
  inc_edx
  jmp %print_length
:print_write
  mov_edi,imm32 $2                        # standard error
  mov_eax,imm32 $1                        # write
  syscall
:done
  ret

# ---- Output ----

:emit                                     # the length, then the code, come after
  pop_rsi                                 # the call; changes rcx, rsi and rdi
  call %copy_code
  push_rsi
  ret

:copy_code                                # rsi = length of the code, then the
  movzx_ecx,byte[rsi]                     # code; returns rsi after it
  inc_rsi
  mov_rdi,r12
  rep_movsb
  mov_r12,rdi
  ret

:emit_eax                                 # adds the 4 bytes of eax
  mov_dword[r12],eax
  add_r12,imm8 .4
  ret

:patch                                    # rdi = place after a jump, which must
  mov_rax,r12                             # land here
  sub_rax,rdi
  mov_dword[rdi-4],eax
  ret

# ---- Words ----

:is_letter                                # al = character; below if it is a
  mov_edx,eax                             # letter, a digit or _; keeps rax
  cmp_dl,imm8 '_
  jne %is_letter_case
  mov_dl,imm8 'a
:is_letter_case
  or_dl,imm8 .32                          # upper case to lower case
  sub_dl,imm8 'a
  cmp_dl,imm8 .26
  jb %done
:is_digit                                 # al = character; below if it is a
  mov_edx,eax                             # digit; keeps rax
  sub_dl,imm8 '0
  cmp_dl,imm8 .10
  ret

:character                                # returns al, from between quotes
  mov_al,byte[r13]
  test_al,al
  je %error_quote
  cmp_al,imm8 .10
  je %error_quote
  inc_r13
  cmp_al,imm8 '\
  jne %done
  mov_al,byte[r13]
  inc_r13
  mov_esi,imm32 &escapes
:character_escape
  mov_cl,byte[rsi]
  test_cl,cl
  je %error_escape
  add_rsi,imm8 .2
  cmp_cl,al
  jne %character_escape
  mov_al,byte[rsi-1]
  ret

:next_line
  inc_qword[abs] &line
:next_blank
  inc_r13
:next                                     # reads the next word
  movzx_eax,byte[r13]
  cmp_al,imm8 .32
  je %next_blank
  cmp_al,imm8 .10
  je %next_line
  cmp_word[r13],imm16 "//"
  je %next_comment
  cmp_dword[r13],imm32 "#inc"             # include
  je %next_comment
  call %is_digit
  jb %next_number
  call %is_letter
  jb %next_name
  inc_r13
  cmp_al,imm8 ''
  je %next_character
  mov_ebx,eax
  movzx_ecx,byte[r13]
  shl_ecx,imm8 .8
  je %done                                # the end of the input
  add_ebx,ecx                             # a word of two characters?
  call %precedence
  cmp_dword[rax],ebx
  je %next_pair
  movzx_ebx,bl                            # no: the string starts after its quote
  ret
:next_pair
  inc_r13
  ret

:next_comment
  inc_r13
  cmp_word[r13],imm16 '\ .10
  je %error_escape                        # in C, the comment would go on
  cmp_byte[r13],imm8 .10
  je %next
  cmp_byte[r13],imm8 .0
  jne %next_comment
  jmp %next

:next_character
  call %character
  movsx_rax,al
  mov_qword[abs],rax &num
  cmp_byte[r13],imm8 ''
  jne %error_quote
  inc_r13
  mov_ebx,imm32 NUMBER .0 .0 .0
  ret

:next_number                              # al = the first digit
  xor_edi,edi                             # rdi = value
  mov_ecx,imm32 $10                       # rcx = radix
  cmp_al,imm8 '0
  jne %next_digit
  mov_ecx,imm32 $1                        # only zeros: there are no octal numbers
  cmp_byte[r13+1],imm8 'x
  jne %next_digit
  mov_ecx,imm32 $16
  add_r13,imm8 .2
:next_digit
  movzx_eax,byte[r13]
  call %is_letter
  jae %next_number_end
  or_al,imm8 .32                          # changes only the letters
  sub_al,imm8 '0
  cmp_al,imm8 .10
  jb %next_digit_value
  sub_al,imm8 .39                         # a is 10
:next_digit_value
  cmp_eax,ecx
  jae %error_number
  imul_rdi,rcx
  add_rdi,rax
  inc_r13
  jmp %next_digit
:next_number_end
  cmp_byte[r13-1],imm8 'x
  je %error_number                        # 0x alone
  mov_qword[abs],rdi &num
  mov_ebx,imm32 NUMBER .0 .0 .0
  ret

:next_name
  mov_qword[abs],r13 &name
:next_letter
  inc_r13
  mov_al,byte[r13]
  call %is_letter
  jb %next_letter
  mov_rdx,r13
  sub_rdx,qword[abs] &name
  mov_qword[abs],rdx &len
  mov_ebx,imm32 WORD .0 .0 .0
  mov_rax,r14
:find                                     # sym = last symbol of this name, or 0
  sub_rax,imm8 .48
  cmp_rax,imm32 SYMBOLS
  jb %find_none
  cmp_qword[rax+8],rdx
  jne %find
  mov_rsi,qword[rax]
  mov_rdi,qword[abs] &name
  mov_ecx,edx
  repe_cmpsb
  jne %find
  mov_qword[abs],rax &sym
  cmp_dword[rax+16],imm8 KEYWORD
  jne %done
  mov_ebx,dword[rax+32]
  ret
:find_none
  mov_qword[abs],imm32 &sym $0
  ret

:expect                                   # the character comes after the call
  pop_rax
  movzx_ecx,byte[rax]
  inc_rax
  push_rax
  cmp_ebx,ecx
  jne %error_word
  jmp %next

# ---- Symbols ----

:add                                      # adds the current name; rdi = kind,
  mov_rax,r14                             # rcx = type, rdx = value: keeps them
  add_r14,imm8 .48
  mov_qword[abs],rax &sym
  mov_rsi,qword[abs] &name
  mov_qword[rax],rsi
  mov_rsi,qword[abs] &len
  mov_qword[rax+8],rsi
  mov_qword[rax+16],rdi
  mov_qword[rax+24],rcx
  mov_qword[rax+32],rdx
  ret

:type_and_name                            # returns rcx = type of the current name
  cmp_ebx,imm32 VOID
  jb %error_word
  sub_ebx,imm32 CHAR                      # void is -1, char 0, long 1
  push_rbx
:type_star
  call %next
  cmp_ebx,imm8 '*
  jne %type_name
  add_qword[rsp],imm8 .2
  jmp %type_star
:type_name
  pop_rcx
  cmp_ebx,imm8 WORD
  jne %error_word
  ret

# ---- Expressions ----

:rvalue                                   # keeps rax and rdx
  test_r15d,r15d
  je %done
  xor_r15d,r15d
  test_ebp,ebp
  je %rvalue_char
  call %emit .3 *488B00                   # mov rax, [rax]
  ret
:rvalue_char
  call %emit .4 *480FBE00                 # movsx rax, byte [rax]
  ret

:store                                    # the address is on the stack
  test_ebp,ebp
  je %store_char
  call %emit .4 *59 *488901               # pop rcx; mov [rcx], rax
  ret
:store_char
  call %emit .3 *59 *8801                 # pop rcx; mov [rcx], al
:sign_extend
  call %emit .4 *480FBEC0                 # movsx rax, al
  ret

:primary
  xor_r15d,r15d
  cmp_ebx,imm8 STRING
  je %primary_string
  mov_rax,qword[abs] &num
  mov_ebp,imm32 $1
  cmp_ebx,imm8 NUMBER
  je %primary_number
  cmp_ebx,imm8 WORD
  jne %error_word
  mov_rdx,qword[abs] &sym
  test_rdx,rdx
  je %error_unknown
  mov_ecx,dword[rdx+16]
  cmp_ecx,imm8 DECLARED
  jge %primary_call
  mov_ebp,dword[rdx+24]
  mov_rax,qword[rdx+32]
  cmp_ecx,imm8 CONSTANT
  je %primary_number
  inc_r15d                                # a variable: its address
  cmp_ecx,imm8 LOCAL
  je %primary_local
:primary_number
  call %emit .2 *48B8                     # mov rax, number
  mov_qword[r12],rax
  add_r12,imm8 .8
  jmp %next
:primary_local
  call %emit .3 *488D85                   # lea rax, [rbp + offset]
  call %emit_eax
  jmp %next

:primary_string
  call %emit .5 *E8 $0                    # call over the string
  push_r12
:string_character
  cmp_byte[r13],imm8 '"
  je %string_end
  call %character
  mov_byte[r12],al
  inc_r12
  jmp %string_character
:string_end
  inc_r13
  inc_r12                                 # the output is full of zeros
  pop_rdi
  call %patch
  call %emit .1 *58                       # pop rax
  mov_ebp,imm32 $2
  jmp %next

:primary_call                             # rdx = the function
  push_rdx
  push_imm8 .0                            # size of the arguments
  call %next
  call %expect '(
  cmp_ebx,imm8 ')
  je %call_end
:call_argument
  call %expression
  call %rvalue
  call %emit .1 *50                       # push rax
  add_qword[rsp],imm8 .8
  cmp_ebx,imm8 ',
  jne %call_end
  call %next
  jmp %call_argument
:call_end
  call %expect ')
  pop_rax
  pop_rdx
  cmp_eax,dword[rdx+40]
  jne %error_arguments
  push_rax
  call %emit .3 *FF1425                   # call [slot]
  mov_eax,dword[rdx+32]
  call %emit_eax
  call %emit .3 *4881C4                   # add rsp, size of the arguments
  pop_rax
  call %emit_eax
  mov_ebp,dword[rdx+24]
  test_ebp,ebp
  je %sign_extend
  ret

:unary
  cmp_ebx,imm8 '-
  je %unary_minus
  cmp_ebx,imm8 '!
  je %unary_zero
  cmp_ebx,imm8 '*
  je %unary_value
  cmp_ebx,imm8 '(
  je %unary_parenthesis
  call %primary
:postfix
  cmp_ebx,imm8 '[
  jne %done
  call %rvalue
  cmp_ebp,imm8 .2
  jl %error_pointer
  push_rbp
  call %emit .1 *50                       # push rax
  call %next
  call %expression
  call %rvalue
  call %expect ']
  pop_rbp
  sub_ebp,imm8 .2
  je %postfix_char
  call %emit .4 *48C1E003                 # shl rax, 3
:postfix_char
  call %emit .4 *59 *4801C8               # pop rcx; add rax, rcx
  mov_r15d,imm32 $1
  jmp %postfix
:unary_parenthesis
  call %next
  call %expression
  call %expect ')
  jmp %postfix
:unary_operand
  call %next
  call %unary
  jmp %rvalue
:unary_minus
  call %unary_operand
  call %emit .3 *48F7D8                   # neg rax
  mov_ebp,imm32 $1
  ret
:unary_zero
  call %unary_operand
  call %emit .10 *4885C0 *0F94C0 *480FB6C0      # test rax, rax; sete al; movzx
  mov_ebp,imm32 $1
  ret
:unary_value
  call %unary_operand
  sub_ebp,imm8 .2
  jl %error_pointer
  mov_r15d,imm32 $1
  ret

:precedence                               # returns rax = operator ebx in the
  mov_eax,imm32 &operators                # table, or its end, and ecx = its
:precedence_next                          # precedence
  movzx_ecx,byte[rax+4]
  cmp_dword[rax],ebx
  je %done
  cmp_dword[rax],imm8 .0
  je %done
  add_rax,imm8 .16
  jmp %precedence_next

:operate                                  # rdx = operator, its left side is on
  call %emit .4 *4889C1 *58               # the stack; mov rcx, rax; pop rax
:operator_code
  lea_rsi,[rdx+5]
  jmp %copy_code

:right_side                               # reads what is on the right of the
  movzx_edi,byte[rdx+4]                   # operator rdx, up to the next one that
  inc_edi                                 # is not stronger
  push_rdi
  call %next
  pop_rdi
  call %binary
  jmp %rvalue

:normalize                                # rax = 0 or 1; keeps the zero flag
  call %emit .10 *4885C0 *0F95C0 *480FB6C0      # test rax, rax; setne al; movzx
  ret

:binary                                   # edi = lowest precedence
  push_rdi
  call %unary
:binary_next
  call %precedence
  cmp_ecx,dword[rsp]
  jl %binary_end
  mov_rdx,rax
  call %rvalue                            # keeps rdx
  push_rdx                                # the operator
  cmp_byte[rdx+4],imm8 .2
  jle %binary_logical
  push_rbp                                # the type on the left
  call %emit .1 *50                       # push rax
  call %right_side
  pop_rax                                 # eax = type on the left
  pop_rdx                                 # rdx = operator
  cmp_byte[rdx+4],imm8 .9                 # + or -
  jne %binary_numbers
  cmp_ebp,imm8 .2
  jge %binary_difference
  cmp_eax,imm8 .2
  jl %binary_numbers
  push_rax                                # pointer + or - number
  je %binary_offset
  call %emit .4 *48C1E003                 # shl rax, 3
:binary_offset
  call %operate
  pop_rbp
  jmp %binary_next
:binary_difference                        # only char * - char *
  cmp_dword[rdx],imm8 '-
  jne %error_pointer
  cmp_eax,imm8 .2
  jne %error_pointer
  cmp_ebp,eax
  jne %error_pointer
:binary_numbers
  call %operate
:binary_long
  mov_ebp,imm32 $1
  jmp %binary_next
:binary_logical
  call %normalize
  call %operator_code                     # je or jne
  pop_rdx
  push_r12                                # the jump to patch
  call %right_side
  call %normalize
  pop_rdi
  call %patch
  jmp %binary_long
:binary_end
  pop_rdi
  ret

:expression
  mov_edi,imm32 $1
  call %binary
:assignment
  cmp_ebx,imm8 '=
  jne %done
  test_r15d,r15d
  je %error_variable
  push_rbp
  call %emit .1 *50                       # push rax
  call %next
  call %expression
  call %rvalue
  pop_rbp
  jmp %store

# ---- Statements ----

:block
  push_r14
  call %next
:block_next
  cmp_ebx,imm8 '}
  je %block_end
  call %statement
  jmp %block_next
:block_end
  pop_r14                                 # forgets the variables of the block
  jmp %next

:condition                                # ends with a jump to patch
  call %next
  call %expect '(
  call %expression
  call %rvalue
  call %expect ')
  call %emit .9 *4885C0 *0F84 $0          # test rax, rax; je
  ret

:if_statement
  call %condition
  push_r12
  call %statement
  cmp_ebx,imm32 ELSE
  jne %if_end
  call %emit .5 *E9 $0                    # jmp end
  pop_rdi
  call %patch
  push_r12
  call %next
  call %statement
:if_end
  pop_rdi
  jmp %patch

:while_statement
  push_r12                                # the start
  call %condition
  push_r12
  call %statement
  call %emit .5 *E9 $0                    # jmp start
  pop_rdi
  call %patch
  pop_rax
  sub_rax,r12
  mov_dword[r12-4],eax
  ret

:return_statement
  call %next
  cmp_ebx,imm8 ';
  je %return_empty
  call %expression
  call %rvalue
:return_empty
  call %emit .2 *C9 *C3                   # leave; ret
  jmp %semicolon

:local_variable                           # long x = 1; continues as x = 1;
  call %type_and_name
  sub_qword[abs],imm8 &frame .8           # frame counts down
  mov_rdx,qword[abs] &frame
  mov_edi,imm32 LOCAL .0 .0 .0
  call %add
  call %primary
  call %assignment
:semicolon
  call %expect ';
  ret

:statement
  cmp_ebx,imm8 '{
  je %block
  cmp_ebx,imm32 IF
  je %if_statement
  cmp_ebx,imm32 WHILE
  je %while_statement
  cmp_ebx,imm32 RETURN
  je %return_statement
  cmp_ebx,imm32 VOID
  jae %local_variable
  call %expression
  jmp %semicolon

# ---- Declarations ----

:enumeration
  call %next
  call %expect '{
  push_imm8 .0                            # the next value
:enumeration_next
  cmp_ebx,imm8 WORD
  jne %error_word
  cmp_qword[abs],imm8 &sym .0
  jne %error_defined
  mov_edi,imm32 CONSTANT .0 .0 .0
  mov_ecx,imm32 $1
  call %add
  call %next
  cmp_ebx,imm8 '=
  jne %enumeration_value
  call %next
  call %expect NUMBER
  pop_rax
  push_qword[abs] &num
:enumeration_value
  pop_rax
  mov_qword[r14-16],rax                   # the last symbol
  inc_rax
  push_rax
  cmp_ebx,imm8 ',
  jne %enumeration_end
  call %next
  jmp %enumeration_next
:enumeration_end
  pop_rax
  call %expect '}
  jmp %semicolon

:function                                 # rdi = symbol
  push_rdi
  push_r14                                # the first argument
  call %next
  cmp_ebx,imm8 ')
  je %function_arguments
:function_argument
  call %type_and_name
  mov_edi,imm32 LOCAL .0 .0 .0
  call %add
  call %next
  cmp_ebx,imm8 ',
  jne %function_arguments
  call %next
  jmp %function_argument
:function_arguments
  call %expect ')
  mov_rax,r14
  xor_ecx,ecx                             # rcx = size of the arguments
:function_offset                          # from the last one, at rbp + 16
  cmp_rax,qword[rsp]
  je %function_symbol
  sub_rax,imm8 .48
  lea_rdx,[rcx+16]
  mov_qword[rax+32],rdx
  add_rcx,imm8 .8
  jmp %function_offset
:function_symbol
  mov_rdi,qword[rsp+8]                    # rdi = symbol
  cmp_dword[rdi+16],imm8 NEW
  jne %function_known
  mov_byte[rdi+16],imm8 DECLARED
  lea_rax,[r12+disp32] ADDRESS
  mov_qword[rdi+32],rax
  mov_qword[rdi+40],rcx
  add_r12,imm8 .8                         # its slot, still zero
:function_known
  cmp_dword[rdi+16],imm8 DECLARED
  jne %error_defined
  cmp_dword[rdi+40],ecx
  jne %error_arguments
  cmp_ebx,imm8 ';
  je %function_prototype
  cmp_ebx,imm8 '{
  jne %error_word
  mov_byte[rdi+16],imm8 FUNCTION
  lea_rax,[r12+disp32] ADDRESS
  mov_rcx,qword[rdi+32]
  mov_dword[rcx+disp32],eax PLACE         # fills the slot
  call %emit .11 *55 *4889E5 *4881C4 $0   # push rbp; mov rbp, rsp; add rsp, frame
  push_r12
  mov_qword[abs],imm32 &frame $0
  call %block
  pop_rdi
  mov_rax,qword[abs] &frame
  mov_dword[rdi-4],eax
  call %emit .4 *31C0 *C9 *C3             # xor eax, eax; leave; ret
  pop_r14
  pop_rdi
  ret
:function_prototype
  pop_r14
  pop_rdi
  jmp %next

:declaration
  cmp_ebx,imm32 ENUM
  je %enumeration
  call %type_and_name
  cmp_qword[abs],imm8 &sym .0
  jne %declaration_known
  xor_edi,edi                             # NEW
  call %add
:declaration_known
  push_qword[abs] &sym
  call %next
  pop_rdi                                 # rdi = symbol
  cmp_ebx,imm8 '(
  je %function
  cmp_dword[rdi+16],imm8 NEW
  jne %error_defined
  mov_byte[rdi+16],imm8 GLOBAL
  mov_rax,qword[abs] &data
  mov_qword[rdi+32],rax
  mov_eax,imm32 $8                        # rax = its size
  cmp_ebx,imm8 '[
  jne %declaration_size
  mov_byte[rdi+16],imm8 CONSTANT          # an array
  add_qword[rdi+24],imm8 .2
  push_rdi
  call %next
  call %expect NUMBER
  call %expect ']
  pop_rdi
  mov_rax,qword[abs] &num
  cmp_rax,imm32 DATA_LIMIT
  ja %error_big
  cmp_dword[rdi+24],imm8 .2
  je %declaration_size                    # char
  shl_rax,imm8 .3
:declaration_size
  add_qword[abs],rax &data
  cmp_qword[abs],imm32 &data DATA_LIMIT
  ja %error_big
  jmp %semicolon

# ---- Tables ----

# word (4 bytes), precedence, size of the code, code (10 bytes)
:operators
  '| '| .0 .0  .1 .6  *0F85 $0 $0                      # jne end
  '& '& .0 .0  .2 .6  *0F84 $0 $0                      # je end
  '| .0 .0 .0  .3 .3  *4809C8 *00000000000000          # or rax, rcx
  '^ .0 .0 .0  .4 .3  *4831C8 *00000000000000          # xor rax, rcx
  '& .0 .0 .0  .5 .3  *4821C8 *00000000000000          # and rax, rcx
  '= '= .0 .0  .6 .10 *4839C8 *0F94C0 *480FB6C0        # cmp, sete, movzx
  '! '= .0 .0  .6 .10 *4839C8 *0F95C0 *480FB6C0        # cmp, setne, movzx
  '< .0 .0 .0  .7 .10 *4839C8 *0F9CC0 *480FB6C0        # cmp, setl, movzx
  '> .0 .0 .0  .7 .10 *4839C8 *0F9FC0 *480FB6C0        # cmp, setg, movzx
  '< '= .0 .0  .7 .10 *4839C8 *0F9EC0 *480FB6C0        # cmp, setle, movzx
  '> '= .0 .0  .7 .10 *4839C8 *0F9DC0 *480FB6C0        # cmp, setge, movzx
  '< '< .0 .0  .8 .3  *48D3E0 *00000000000000          # shl rax, cl
  '> '> .0 .0  .8 .3  *48D3F8 *00000000000000          # sar rax, cl
  '+ .0 .0 .0  .9 .3  *4801C8 *00000000000000          # add rax, rcx
  '- .0 .0 .0  .9 .3  *4829C8 *00000000000000          # sub rax, rcx
  '* .0 .0 .0  .10 .4 *480FAFC1 *000000000000          # imul rax, rcx
  '/ .0 .0 .0  .10 .5 *4899 *48F7F9 *0000000000        # cqo; idiv rcx
  '% .0 .0 .0  .10 .8 *4899 *48F7F9 *4889D0 *0000      # and mov rax, rdx
  '- '- .0 .0  .0 .0  *00000000000000000000            # refused, as C reads it as
  '/ '* .0 .0  .0 .0  *00000000000000000000            # one word: a--b, a/*b
  $0 .0

# after a backslash, then its value
:escapes  'n .10  't .9  'r .13  '\ '\  '' ''  '" '"  .0

# This text comes before the input.
:prelude
  "if else while return enum void char long "
  "long main(long argc, char **argv);"
  "long syscall(long number, long a, long b, long c);;"

:message_line "cc: line " .0

# ---- Variables ----

:line         $1 $0
:data         DATA $0
:output_path  $0 $0
:input_end    $0 $0
:num          $0 $0
:name         $0 $0
:len          $0 $0
:sym          $0 $0
:frame        $0 $0
              "0000000000"
:digits_end   ": " .0
:end
