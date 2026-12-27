; Witness for seed.hex0: assembling this file must give the very same bytes.
; It is NOT part of the build chain, only of the tests.
;
; seed OUTPUT INPUT
; Turns pairs of hexadecimal digits into bytes. '#' starts a comment.
; Anything that is neither a digit nor a comment is ignored, and so is a single
; digit left at the end.

bits 64
org 0x400000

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
  dd 1,5              ; loadable segment, readable and executable
  dq 0                ; offset in the file
  dq elf,elf          ; virtual and physical address
  dq end-elf          ; size in the file
  dq end-elf          ; size in memory
  dq 0x1000           ; alignment

start:
  pop rax             ; argc, ignored
  pop rax             ; argv[0], ignored
  pop rdi             ; argv[1]: output path
  mov esi,0x241       ; O_WRONLY | O_CREAT | O_TRUNC
  mov edx,0x1ED       ; mode 0755
  push 2
  pop rax             ; system call 2: open
  syscall
  mov ebx,eax         ; ebx = output file
  pop rdi             ; argv[2]: input path
  xor esi,esi         ; O_RDONLY
  push 2
  pop rax             ; system call 2: open
  syscall
  mov ebp,eax         ; ebp = input file

new_byte:
  push 1
  pop r12             ; r12 = digits read so far, below a marker bit

digit:
  call getc
  cmp al,'#'
  je comment
  sub al,'0'
  cmp al,10
  jb add_digit        ; '0' to '9'
  or al,0x20          ; same value for upper and lower case
  sub al,'a'-'0'
  cmp al,6
  jae digit           ; not a digit: ignore it
  add al,10           ; 'A' to 'F'
add_digit:
  shl r12d,4
  or r12d,eax
  bt r12d,8           ; has the marker moved up by two digits?
  jnc digit
  push r12
  mov edi,ebx         ; output file
  mov rsi,rsp         ; the byte is on the stack
  push 1
  pop rdx             ; one byte
  mov eax,edx         ; system call 1: write
  syscall
  cmp eax,edx         ; was it written?
  jne exit
  pop r12
  jmp new_byte

comment:
  call getc
  cmp al,10           ; end of line?
  jne comment
  jmp digit

getc:                 ; eax = next character; ends the program at end of file
  push rax            ; room for one character
  mov edi,ebp         ; input file
  mov rsi,rsp
  push 1
  pop rdx             ; one byte
  xor eax,eax         ; system call 0: read
  syscall
  test eax,eax
  jle exit
  pop rax
  movzx eax,al
  ret

exit:                 ; eax = 0 at end of file, negative if a call failed
  mov edi,eax         ; status: 0 only at end of file
  mov eax,60          ; system call 60: exit
  syscall
end:
