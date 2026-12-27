.text
.global vfork
.type vfork,@function
.hidden __syscall_ret
vfork:
	pop %rdx
	mov $193 | 0x80000000,%eax
	int $0x80
	push %rdx
	mov %rax,%rdi
	jmp __syscall_ret
.section .note.GNU-stack,"",@progbits
