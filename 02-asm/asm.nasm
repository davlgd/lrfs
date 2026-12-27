; Witness for asm.hex1: assembling this file must give the very same bytes.
; It is NOT part of the build chain, only of the tests.
;
; asm OUTPUT INPUT...
; The inputs are read one after the other, as a single text. Words:
;   # text      comment, up to the end of the line
;   =name HEX   names a sequence of bytes, usually an instruction
;   name        the bytes of that name, defined earlier
;   *HEX        these bytes
;   :name       defines a label here
;   %name       4 bytes: distance from the end of these 4 bytes to the label
;   &name       4 bytes: address of the label in memory
;   ~name       4 bytes: offset of the label in the file
;   $number     4 bytes: decimal number, from -2147483648 to 4294967295
;   .number     1 byte: decimal number, from -128 to 255
;   'c          1 byte: the character c
;   "text"      the characters of the text, on one line, without a final zero
; On error, prints the text around the problem and stops with status 1.

bits 64
org 0x400000

; The input is limited to 4 MB, and so is the output, before each word. A word
; gives less than 4 MB. A label takes at least 2 characters, a macro 4, and both
; need 16 bytes: nothing can overflow.
INPUT  equ 0x0800000  ; the input text, 4 MB
OUTPUT equ 0x0C00000  ; the output bytes, 8 MB
LIMIT  equ 0x1000000  ; the middle of the output
LABELS equ 0x1400000  ; pointer to the name, offset in the output; 32 MB
MACROS equ 0x3400000  ; pointer to the name, pointer to the digits; 16 MB

elf:
  db 0x7F,"ELF"       ; magic number
  db 2,1,1,0          ; 64-bit, little endian, version 1, System V ABI
  dq 0                ; padding
  dw 2,62             ; executable file, x86-64
  dd 1                ; version 1
  dq start            ; entry point
  dq 64               ; program header offset
  dq 0                ; no section headers
  dd 0                ; flags
  dw 64,56,1          ; ELF header size, program header size, one program header
  dw 0,0,0            ; no section headers
segment_header:
  dd 1,7              ; loadable segment, readable, writable and executable
  dq 0                ; offset in the file
  dq elf,elf          ; virtual and physical address
  dq end-elf          ; size in the file
  dq 0x4000000        ; size in memory: 64 MB, the extra part is zeroed
  dq 0x1000           ; alignment

start:
  pop rax             ; argc, ignored
  pop rax             ; argv[0], ignored
  pop r15             ; r15 = output path
  mov ebp,INPUT          ; rbp = where to read the next text
file:
  pop rdi             ; next input path
  test rdi,rdi
  jz near ready       ; no more inputs
  xor esi,esi         ; O_RDONLY
  mov eax,2           ; system call 2: open
  syscall
  mov ebx,eax         ; ebx = input file
read:
  mov edi,ebx
  mov rsi,rbp
  mov edx,OUTPUT-1       ; room left, minus the final zero
  sub edx,ebp
  jz near fail        ; too big
  xor eax,eax         ; system call 0: read
  syscall
  test eax,eax
  js near fail
  jz near file
  add rbp,rax
  jmp near read

ready:
  mov rsi,rbp         ; rbp = end of the input
  cmp ebp,INPUT
  je near fail        ; nothing to read
  mov r13d,LABELS     ; r13 = end of the labels
  mov r14d,MACROS     ; r14 = end of the macros
  xor r12d,r12d       ; r12 = 0 in the first pass, 1 in the second
pass:
  mov esi,INPUT          ; rsi = next character
  mov edi,OUTPUT         ; rdi = next output byte
next:
  cmp edi,LIMIT
  ja near fail        ; too big
  xor eax,eax
  lodsb
  test al,al
  jz near end_of_pass
  cmp al,' '
  jbe near next
  cmp al,'#'
  je near comment
  cmp al,'='
  je near define
  cmp al,'*'
  je near raw
  cmp al,':'
  je near label
  cmp al,'%'
  je near reference
  cmp al,'&'
  je near reference
  cmp al,'~'
  je near reference
  cmp al,'$'
  je near number4
  cmp al,'.'
  je near number1
  cmp al,"'"
  je near character
  cmp al,'"'
  je near string

macro:
  dec rsi             ; back to the first character of the name
  mov ecx,MACROS
  mov r10,r14
  call find
  test rcx,rcx
  jz near fail        ; unknown name
  mov rbx,[rcx+8]     ; rbx = its digits
  call skip
  push rsi
  mov rsi,rbx
  call bytes
  pop rsi
  jmp near next

raw:
  call bytes
  jmp near next

character:
  movsb
  jmp near next

string:
  lodsb
  test al,al
  jz near fail        ; no closing quote
  cmp al,10
  je near fail        ; the same, at the end of a line
  cmp al,'"'
  je near next
  stosb
  jmp near string

comment:
  lodsb
  test al,al
  jz near end_of_pass
  cmp al,10           ; end of line?
  jne near comment
  jmp near next

define:
  mov rbx,rsi         ; rbx = name
  call skip
define_space:
  lodsb
  cmp al,' '
  je near define_space
  dec rsi             ; rsi = digits
  test r12d,r12d
  jnz near define_done ; already recorded by the first pass
  push rsi
  mov rsi,rbx
  mov ecx,MACROS
  mov r10,r14
  call find
  test rcx,rcx
  jnz near fail       ; defined twice
  pop rsi
  mov [r14],rbx
  mov [r14+8],rsi
  add r14,16
define_done:
  push rdi
  call bytes          ; only checks the digits: the result is not kept
  pop rdi
  jmp near next

label:
  test r12d,r12d
  jnz near label_done ; already recorded by the first pass
  mov ecx,LABELS
  mov r10,r13
  call find
  test rcx,rcx
  jnz near fail       ; defined twice
  mov [r13],rsi       ; name
  mov eax,edi
  sub eax,OUTPUT
  mov [r13+8],rax     ; offset
  add r13,16
label_done:
  call skip
  jmp near next

reference:
  mov ebx,eax         ; ebx = kind of reference
  xor eax,eax
  test r12d,r12d
  jz near emit4       ; the first pass only counts bytes
  mov ecx,LABELS
  mov r10,r13
  call find
  test rcx,rcx
  jz near fail        ; unknown label
  mov eax,[rcx+8]
  cmp bl,'~'
  je near emit4
  add eax,elf
  cmp bl,'&'
  je near emit4
  sub eax,elf-OUTPUT+4   ; relative to the end of the 4 bytes
  sub eax,edi
emit4:
  stosd
  call skip
  jmp near next

number4:
  call number
  cmp rax,-0x80000000
  jl near fail        ; too small
  stosd
  jmp near next

number1:
  call number
  cmp rax,-128
  jl near fail        ; too small
  cmp rax,255
  jg near fail        ; too big
  stosb
  jmp near next

number:               ; rax = decimal number at rsi
  xor ecx,ecx         ; ecx = value
  xor ebx,ebx         ; ebx = 1 if negative
  cmp byte [rsi],'-'
  jne near number_digit
  inc ebx
  inc rsi
number_digit:
  xor eax,eax
  lodsb
  sub al,'0'
  cmp al,10
  jae near fail
  imul rcx,rcx,10
  add rcx,rax
  mov rdx,rcx
  shr rdx,32
  jnz near fail       ; more than 4 bytes
  cmp byte [rsi],' '
  ja near number_digit
  mov rax,rcx
  test ebx,ebx
  jz near number_done
  neg rax
number_done:
  ret

find:                 ; rcx = entry named at rsi between rcx and r10, or 0
  cmp rcx,r10
  jae near find_none
  mov r8,rsi
  mov r9,[rcx]
find_char:
  mov al,[r8]
  mov dl,[r9]
  cmp al,' '
  jbe near find_end
  cmp al,dl
  jne near find_next
  inc r8
  inc r9
  jmp near find_char
find_end:
  cmp dl,' '          ; both names must end together
  jbe near find_done
find_next:
  add rcx,16
  jmp near find
find_none:
  xor ecx,ecx
find_done:
  ret

skip:                 ; moves rsi to the end of the word
  cmp byte [rsi],' '
  jbe near skip_done
  inc rsi
  jmp near skip
skip_done:
  ret

bytes:                ; writes the bytes of the digits at rsi
  xor eax,eax
  lodsb
  call nibble
  mov edx,eax
  shl edx,4
  lodsb
  call nibble
  or eax,edx
  stosb
  cmp byte [rsi],' '
  ja near bytes
  ret

nibble:               ; al = value of the hexadecimal digit in al
  sub al,'0'
  cmp al,10
  jb near nibble_done
  or al,0x20          ; same value for upper and lower case
  sub al,'a'-'0'
  cmp al,6
  jae near fail
  add al,10
nibble_done:
  ret

end_of_pass:
  dec rsi
  cmp rsi,rbp
  jne near fail       ; a zero, but not the final one
  inc r12d
  cmp r12d,2
  jb near pass
  mov ebp,edi
  sub ebp,OUTPUT         ; ebp = output size
  mov rdi,r15         ; output path
  mov esi,0x241       ; O_WRONLY | O_CREAT | O_TRUNC
  mov edx,0x1ED       ; mode 0755
  mov eax,2           ; system call 2: open
  syscall
  mov edi,eax
  mov esi,OUTPUT
  mov edx,ebp
  mov eax,1           ; system call 1: write
  syscall
  xor edi,edi         ; status 0
  cmp eax,ebp
  je near exit
fail:
  mov edi,2           ; standard error
  mov edx,40          ; 40 characters around the problem
  mov eax,1           ; system call 1: write
  syscall
  mov edi,1           ; status 1
exit:
  mov eax,60          ; system call 60: exit
  syscall
end:
