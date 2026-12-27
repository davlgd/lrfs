; Witness for hex1.hex0: assembling this file must give the very same bytes.
; It is NOT part of the build chain, only of the tests.
;
; hex1 OUTPUT INPUT
; Like the seed, plus labels:
;   :name   defines a label here
;   %name   4 bytes: distance from the end of these 4 bytes to the label
;   &name   4 bytes: address of the label in memory
;   ~name   4 bytes: offset of the label in the file
; Unlike the seed, it stops with status 1 on anything it does not understand,
; such as a label defined twice, or an input of 256 KB or more.

bits 64
org 0x400000

; A word takes at least 2 characters, gives at most 4 bytes, and a label needs 16
; bytes in the table: with less than 256 KB of input, nothing can overflow.
INPUT  equ 0x500000    ; the input text, 256 KB
OUTPUT equ 0x540000    ; the output bytes, 512 KB are enough
TABLE  equ 0x600000    ; labels: pointer to the name, offset in the output; 2 MB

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
  dq 0x400000         ; size in memory: 4 MB, the extra part is zeroed
  dq 0x1000           ; alignment

start:
  pop rax             ; argc, ignored
  pop rax             ; argv[0], ignored
  pop r15             ; r15 = output path
  pop rdi             ; input path
  xor esi,esi         ; O_RDONLY
  mov eax,2           ; system call 2: open
  syscall
  mov ebx,eax         ; ebx = input file
  mov esi,INPUT
read:
  mov edi,ebx
  mov edx,OUTPUT-1    ; room left, minus the final zero
  sub edx,esi
  jz fail             ; too big
  xor eax,eax         ; system call 0: read
  syscall
  test eax,eax
  js fail
  jz ready
  add rsi,rax
  jmp read

ready:
  mov r14,rsi         ; r14 = end of the input
  mov r13d,TABLE      ; r13 = end of the label table
  xor r12d,r12d       ; r12 = 0 in the first pass, 1 in the second
pass:
  mov esi,INPUT          ; rsi = next character
  mov edi,OUTPUT         ; rdi = next output byte
next:
  xor eax,eax
  lodsb
  test al,al
  jz end_of_pass
  cmp al,' '
  jbe next
  cmp al,'#'
  je comment
  cmp al,':'
  je label
  cmp al,'%'
  je reference
  cmp al,'&'
  je reference
  cmp al,'~'
  je reference
  call nibble         ; first hexadecimal digit
  mov edx,eax
  shl edx,4
  lodsb
  call nibble         ; second one
  or eax,edx
  stosb
  jmp next

comment:
  lodsb
  test al,al
  jz end_of_pass
  cmp al,10           ; end of line?
  jne comment
  jmp next

label:
  test r12d,r12d
  jnz label_done      ; already recorded by the first pass
  call find
  test rcx,rcx
  jnz fail            ; defined twice
  mov [r13],rsi       ; name
  mov eax,edi
  sub eax,OUTPUT
  mov [r13+8],rax     ; offset
  add r13,16
label_done:
  call skip
  jmp next

reference:
  mov ebx,eax         ; ebx = kind of reference
  xor eax,eax
  test r12d,r12d
  jz emit             ; the first pass only counts bytes
  call find
  test rcx,rcx
  jz fail             ; unknown label
  mov eax,[rcx+8]
  cmp bl,'~'
  je emit
  add eax,elf
  cmp bl,'&'
  je emit
  sub eax,elf-OUTPUT+4   ; relative to the end of the 4 bytes
  sub eax,edi
emit:
  stosd
  call skip
  jmp next

find:                 ; rcx = entry of the label named at rsi, or 0
  mov ecx,TABLE
find_entry:
  cmp rcx,r13
  jae find_none
  mov r8,rsi
  mov r9,[rcx]
find_char:
  mov al,[r8]
  mov dl,[r9]
  cmp al,' '
  jbe find_end
  cmp al,dl
  jne find_next
  inc r8
  inc r9
  jmp find_char
find_end:
  cmp dl,' '          ; both names must end together
  jbe find_done
find_next:
  add rcx,16
  jmp find_entry
find_none:
  xor ecx,ecx
find_done:
  ret

skip:                 ; moves rsi to the end of the word
  cmp byte [rsi],' '
  jbe skipped
  inc rsi
  jmp skip
skipped:
  ret

nibble:               ; al = value of the hexadecimal digit in al
  sub al,'0'
  cmp al,10
  jb nibble_done
  or al,0x20          ; same value for upper and lower case
  sub al,'a'-'0'
  cmp al,6
  jae fail
  add al,10
nibble_done:
  ret

end_of_pass:
  dec rsi
  cmp rsi,r14
  jne fail            ; a zero, but not the final one
  inc r12d
  cmp r12d,2
  jb pass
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
  je exit
fail:
  mov edi,1           ; status 1
exit:
  mov eax,60          ; system call 60: exit
  syscall
end:
