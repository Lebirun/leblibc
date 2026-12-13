.global memmove
.hidden __memcpy_fwd
.type memmove,@function
memmove:
	mov %rdi,%rax
	mov %rdi,%rcx
	sub %rsi,%rcx
	jz 3f
	cmp %rdx,%rcx
	jae __memcpy_fwd
1:	sub $8,%rdx
	jc 2f
	mov (%rsi,%rdx),%rcx
	mov %rcx,(%rax,%rdx)
	jmp 1b
2:	add $8,%rdx
	jz 3f
1:	dec %rdx
	mov (%rsi,%rdx),%cl
	mov %cl,(%rax,%rdx)
	jnz 1b
3:	ret
