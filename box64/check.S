# Freestanding x86-64 ELF. Exercise x86 compatibility mode and direct
# addresses with a nonzero high half and several low displacements.
.global _start
.text
.code64
_start:
    mov %rsp,%r15
    pushq $0x23
    pushq $compat
    lretq
.code32
compat:
    movl $stacktop,%esp
    movl $50000,%ecx
    xorl %ebx,%ebx
1:
    movl key,%edx
    movl %edx,outword
    cmpl outword,%edx
    jne 2f
    movzwl key,%esi
    cmpl $0x4567,%esi
    jne 2f
    movzbl key+1,%edi
    cmpl $0x45,%edi
    jne 2f
    addl %edx,%ebx
    decl %ecx
    jnz 1b
    cmpl $((0x1234567 * 50000) & 0xffffffff),%ebx
    jne 2f
    xorl %edi,%edi
    jmp 3f
2:  movl $1,%edi
3:  pushl $0x33
    pushl $done
    lret
.code64
done:
    mov %r15,%rsp
    mov $60,%eax
    syscall
.data
.space 0x300
key: .long 0x1234567
outword: .long 0
.bss
.balign 16
.space 8192
stacktop:
