	.file	"aead.c"
	.intel_syntax noprefix
	.text
	.p2align 4
	.def	"P8";	.scl	3;	.type	32;	.endef
	.seh_proc	"P8"
"P8":
	push	rdi
	.seh_pushreg	rdi
	push	rsi
	.seh_pushreg	rsi
	push	rbx
	.seh_pushreg	rbx
	.seh_endprologue
	mov	rbx, QWORD PTR 24[rcx]
	mov	rdi, QWORD PTR 32[rcx]
	mov	r11, QWORD PTR 16[rcx]
	mov	rsi, QWORD PTR [rcx]
	mov	r10, rbx
	xor	rsi, rdi
	xor	r11b, -76
	not	r10
	mov	rax, rcx
	mov	r8, r11
	and	r10, rdi
	mov	rcx, rdi
	mov	rdx, QWORD PTR 8[rax]
	xor	rcx, rbx
	mov	r9, rdx
	xor	r8, rdx
	not	r9
	xor	r10, r8
	not	r8
	and	r9, r11
	mov	r11, rsi
	and	r8, rbx
	not	r11
	xor	r9, rsi
	and	r11, rdx
	xor	rdx, r9
	xor	r11, rcx
	not	rcx
	xor	r8, rdx
	mov	rdx, rcx
	mov	rcx, r10
	mov	rdi, r11
	xor	r9, r11
	and	rdx, rsi
	not	rcx
	ror	rdi, 7
	xor	rdx, r10
	mov	r10, r8
	xor	rdx, rbx
	mov	rbx, r8
	rol	r10, 3
	rol	rbx, 25
	xor	r10, rbx
	mov	rbx, rdx
	xor	r10, r8
	mov	r8, rdx
	ror	rbx, 10
	ror	r8, 17
	mov	rsi, r10
	xor	rbx, r8
	mov	r8, rcx
	not	rsi
	xor	rbx, rdx
	mov	rdx, r11
	ror	r8
	rol	rdx, 23
	xor	rdi, rdx
	mov	rdx, rcx
	ror	rdx, 6
	xor	rdi, r11
	mov	r11, r9
	xor	r8, rdx
	mov	rdx, r9
	xor	r8, rcx
	ror	rdx, 28
	ror	r11, 19
	xor	r8b, -91
	xor	r11, rdx
	and	rsi, r8
	mov	rcx, r8
	mov	rdx, rbx
	xor	r11, r9
	mov	r9, rbx
	xor	rcx, r10
	xor	rdx, rdi
	xor	r11, rdi
	not	r9
	mov	r8, r11
	and	r9, rdi
	xor	rsi, r11
	not	r8
	xor	r9, rcx
	not	rcx
	and	r8, r10
	and	rcx, rbx
	xor	r8, rdx
	not	rdx
	xor	rcx, rsi
	and	rdx, r11
	xor	rcx, r10
	xor	rsi, r8
	mov	r11, r8
	xor	rdx, r9
	mov	r10, rsi
	mov	rsi, r9
	mov	r9, rcx
	rol	r9, 25
	xor	rdx, rbx
	mov	rbx, rcx
	ror	r11, 7
	rol	rbx, 3
	not	rsi
	xor	rbx, r9
	mov	r9, rdx
	xor	rbx, rcx
	mov	rcx, rdx
	ror	r9, 10
	ror	rcx, 17
	xor	r9, rcx
	xor	r9, rdx
	mov	rdx, r8
	rol	rdx, 23
	xor	r11, rdx
	mov	rdx, rsi
	xor	r11, r8
	mov	r8, rsi
	ror	rdx, 6
	ror	r8
	xor	r8, rdx
	mov	rdx, r10
	xor	r8, rsi
	mov	rsi, r10
	ror	rdx, 28
	ror	rsi, 19
	xor	r8b, -106
	xor	rsi, rdx
	mov	rcx, r8
	mov	rdx, r9
	xor	rsi, r10
	mov	r10, rbx
	xor	rdx, r11
	xor	rcx, rbx
	not	r10
	xor	rsi, r11
	and	r10, r8
	mov	r8, r9
	not	r8
	xor	r10, rsi
	and	r11, r8
	mov	r8, rsi
	not	r8
	xor	r11, rcx
	not	rcx
	and	r8, rbx
	and	rcx, r9
	xor	r8, rdx
	not	rdx
	xor	rcx, r10
	and	rdx, rsi
	xor	rcx, rbx
	xor	r10, r8
	mov	rsi, r11
	xor	rdx, r11
	mov	rbx, rcx
	mov	r11, r8
	not	rsi
	xor	rdx, r9
	mov	r9, rcx
	rol	rbx, 3
	rol	r9, 25
	xor	rbx, r9
	mov	r9, rdx
	xor	rbx, rcx
	mov	rcx, rdx
	ror	r9, 10
	ror	rcx, 17
	ror	r11, 7
	xor	r9, rcx
	xor	r9, rdx
	mov	rdx, r8
	rol	rdx, 23
	xor	r11, rdx
	mov	rdx, rsi
	xor	r11, r8
	mov	r8, rsi
	ror	rdx, 6
	ror	r8
	xor	r8, rdx
	mov	rdx, r10
	xor	r8, rsi
	mov	rsi, r10
	ror	rdx, 28
	ror	rsi, 19
	xor	r8b, -121
	xor	rsi, rdx
	mov	rcx, r8
	mov	rdx, r9
	xor	rsi, r10
	mov	r10, rbx
	xor	rdx, r11
	xor	rcx, rbx
	not	r10
	xor	rsi, r11
	and	r10, r8
	mov	r8, r9
	not	r8
	xor	r10, rsi
	and	r11, r8
	mov	r8, rsi
	not	r8
	xor	r11, rcx
	not	rcx
	and	r8, rbx
	and	rcx, r9
	xor	r8, rdx
	not	rdx
	xor	rcx, r10
	and	rdx, rsi
	xor	rcx, rbx
	xor	r10, r8
	mov	rsi, r11
	xor	rdx, r11
	mov	rbx, rcx
	mov	r11, r8
	not	rsi
	xor	rdx, r9
	mov	r9, rcx
	rol	rbx, 3
	rol	r9, 25
	ror	r11, 7
	xor	rbx, r9
	mov	r9, rdx
	xor	rbx, rcx
	mov	rcx, rdx
	ror	r9, 10
	ror	rcx, 17
	xor	r9, rcx
	xor	r9, rdx
	mov	rdx, r8
	rol	rdx, 23
	xor	r11, rdx
	mov	rdx, rsi
	xor	r11, r8
	mov	r8, rsi
	ror	rdx, 6
	ror	r8
	xor	r8, rdx
	mov	rdx, r10
	xor	r8, rsi
	mov	rsi, r10
	ror	rdx, 28
	ror	rsi, 19
	xor	r8, 120
	xor	rsi, rdx
	mov	rcx, r8
	mov	rdx, r9
	xor	rsi, r10
	mov	r10, rbx
	xor	rdx, r11
	xor	rcx, rbx
	not	r10
	xor	rsi, r11
	and	r10, r8
	mov	r8, r9
	not	r8
	xor	r10, rsi
	and	r11, r8
	mov	r8, rsi
	xor	r11, rcx
	not	r8
	not	rcx
	and	r8, rbx
	and	rcx, r9
	xor	r8, rdx
	xor	rcx, r10
	not	rdx
	xor	rcx, rbx
	and	rdx, rsi
	mov	rsi, r11
	xor	r10, r8
	xor	rdx, r11
	mov	rbx, rcx
	mov	r11, r8
	not	rsi
	rol	rbx, 3
	xor	rdx, r9
	mov	r9, rcx
	ror	r11, 7
	rol	r9, 25
	xor	rbx, r9
	mov	r9, rdx
	xor	rbx, rcx
	mov	rcx, rdx
	ror	r9, 10
	ror	rcx, 17
	xor	r9, rcx
	xor	r9, rdx
	mov	rdx, r8
	rol	rdx, 23
	xor	r11, rdx
	mov	rdx, rsi
	xor	r11, r8
	mov	r8, rsi
	ror	rdx, 6
	ror	r8
	xor	r8, rdx
	mov	rdx, r10
	xor	r8, rsi
	mov	rsi, r10
	ror	rdx, 28
	ror	rsi, 19
	xor	r8, 105
	xor	rsi, rdx
	mov	rcx, r8
	mov	rdx, r9
	xor	rsi, r10
	mov	r10, rbx
	xor	rdx, r11
	xor	rcx, rbx
	not	r10
	xor	rsi, r11
	and	r8, r10
	mov	r10, r9
	not	r10
	xor	r8, rsi
	and	r11, r10
	mov	r10, rsi
	not	r10
	xor	r11, rcx
	not	rcx
	and	r10, rbx
	and	rcx, r9
	xor	r10, rdx
	not	rdx
	xor	rcx, r8
	and	rdx, rsi
	xor	rcx, rbx
	xor	r8, r10
	xor	rdx, r11
	mov	rbx, rcx
	not	r11
	mov	rsi, r8
	rol	rbx, 3
	xor	rdx, r9
	mov	r9, rcx
	ror	rsi, 19
	rol	r9, 25
	xor	rbx, r9
	mov	r9, rdx
	xor	rbx, rcx
	mov	rcx, rdx
	ror	r9, 10
	ror	rcx, 17
	xor	r9, rcx
	mov	rcx, r10
	xor	r9, rdx
	mov	rdx, r10
	rol	rcx, 23
	ror	rdx, 7
	xor	rdx, rcx
	mov	rcx, r11
	xor	r10, rdx
	mov	rdx, r11
	ror	rcx, 6
	ror	rdx
	xor	rdx, rcx
	mov	rcx, r8
	ror	rcx, 28
	xor	rdx, r11
	mov	r11, rbx
	xor	rsi, rcx
	xor	rdx, 90
	mov	rcx, r9
	not	r11
	xor	rsi, r8
	mov	r8, rdx
	xor	rsi, r10
	xor	rcx, r10
	and	rdx, r11
	mov	r11, r9
	not	r11
	xor	r8, rbx
	xor	rdx, rsi
	and	r11, r10
	mov	r10, rsi
	not	r10
	xor	r11, r8
	not	r8
	and	r10, rbx
	and	r8, r9
	xor	r10, rcx
	not	rcx
	xor	r8, rdx
	and	rcx, rsi
	xor	r8, rbx
	mov	rdi, r10
	xor	rdx, r10
	xor	rcx, r11
	mov	rbx, r8
	not	r11
	ror	rdi, 7
	xor	rcx, r9
	mov	r9, r8
	rol	rbx, 3
	rol	r9, 25
	xor	rbx, r9
	mov	r9, rcx
	xor	rbx, r8
	mov	r8, rcx
	ror	r9, 10
	ror	r8, 17
	xor	r9, r8
	mov	r8, r11
	xor	r9, rcx
	mov	rcx, r10
	ror	r8
	rol	rcx, 23
	xor	rdi, rcx
	mov	rcx, r11
	ror	rcx, 6
	xor	rdi, r10
	mov	r10, rdx
	xor	r8, rcx
	mov	rcx, rdx
	xor	r8, r11
	mov	r11, rbx
	xor	r8, 75
	ror	rcx, 19
	not	r11
	ror	r10, 28
	and	r11, r8
	xor	rcx, r10
	mov	r10, r9
	xor	rdx, rcx
	mov	rcx, r8
	not	r10
	mov	rsi, rdx
	mov	rdx, r9
	xor	rcx, rbx
	and	r10, rdi
	xor	rsi, rdi
	xor	rdx, rdi
	xor	r10, rcx
	not	rcx
	mov	r8, rsi
	xor	r11, rsi
	and	rcx, r9
	not	r8
	xor	rcx, r11
	and	r8, rbx
	xor	rcx, rbx
	xor	r8, rdx
	not	rdx
	and	rdx, rsi
	xor	r11, r8
	xor	rdx, r10
	mov	rbx, r11
	not	r10
	xor	rdx, r9
	mov	r9, r11
	ror	rbx, 28
	ror	r9, 19
	xor	r9, rbx
	xor	r9, r11
	mov	r11, rcx
	mov	QWORD PTR [rax], r9
	mov	r9, rcx
	rol	r11, 25
	rol	r9, 3
	xor	r9, r11
	xor	rcx, r9
	mov	r9, r10
	mov	QWORD PTR 8[rax], rcx
	mov	rcx, r10
	ror	r9, 6
	ror	rcx
	xor	rcx, r9
	mov	r9, rdx
	xor	rcx, r10
	mov	QWORD PTR 16[rax], rcx
	mov	rcx, rdx
	ror	rcx, 10
	ror	r9, 17
	xor	rcx, r9
	xor	rdx, rcx
	mov	rcx, r8
	mov	QWORD PTR 24[rax], rdx
	mov	rdx, r8
	rol	rcx, 23
	ror	rdx, 7
	xor	rdx, rcx
	xor	rdx, r8
	mov	QWORD PTR 32[rax], rdx
	pop	rbx
	pop	rsi
	pop	rdi
	ret
	.seh_endproc
	.p2align 4
	.def	"P12";	.scl	3;	.type	32;	.endef
	.seh_proc	"P12"
"P12":
	push	rdi
	.seh_pushreg	rdi
	push	rsi
	.seh_pushreg	rsi
	push	rbx
	.seh_pushreg	rbx
	.seh_endprologue
	mov	rbx, QWORD PTR 24[rcx]
	mov	rdi, QWORD PTR 32[rcx]
	mov	r11, QWORD PTR 16[rcx]
	mov	rsi, QWORD PTR [rcx]
	mov	r10, rbx
	xor	rsi, rdi
	xor	r11b, -16
	not	r10
	mov	rax, rcx
	mov	r8, r11
	and	r10, rdi
	mov	rcx, rdi
	mov	rdx, QWORD PTR 8[rax]
	xor	rcx, rbx
	mov	r9, rdx
	xor	r8, rdx
	not	r9
	xor	r10, r8
	not	r8
	and	r9, r11
	mov	r11, rsi
	and	r8, rbx
	not	r11
	xor	r9, rsi
	and	r11, rdx
	xor	rdx, r9
	xor	r11, rcx
	not	rcx
	xor	r8, rdx
	mov	rdx, rcx
	mov	rcx, r10
	mov	rdi, r11
	xor	r9, r11
	and	rdx, rsi
	not	rcx
	ror	rdi, 7
	xor	rdx, r10
	mov	r10, r8
	xor	rdx, rbx
	mov	rbx, r8
	rol	r10, 3
	rol	rbx, 25
	xor	r10, rbx
	mov	rbx, rdx
	xor	r10, r8
	mov	r8, rdx
	ror	rbx, 10
	ror	r8, 17
	mov	rsi, r10
	xor	rbx, r8
	mov	r8, rcx
	not	rsi
	xor	rbx, rdx
	mov	rdx, r11
	ror	r8
	rol	rdx, 23
	xor	rdi, rdx
	mov	rdx, rcx
	ror	rdx, 6
	xor	rdi, r11
	mov	r11, r9
	xor	r8, rdx
	mov	rdx, r9
	xor	r8, rcx
	ror	rdx, 28
	ror	r11, 19
	xor	r8b, -31
	xor	r11, rdx
	and	rsi, r8
	mov	rcx, r8
	mov	rdx, rbx
	xor	r11, r9
	mov	r9, rbx
	xor	rcx, r10
	xor	rdx, rdi
	xor	r11, rdi
	not	r9
	mov	r8, r11
	and	r9, rdi
	xor	rsi, r11
	not	r8
	xor	r9, rcx
	not	rcx
	and	r8, r10
	and	rcx, rbx
	xor	r8, rdx
	not	rdx
	xor	rcx, rsi
	and	rdx, r11
	xor	rcx, r10
	xor	rsi, r8
	mov	r11, r8
	xor	rdx, r9
	mov	r10, rsi
	mov	rsi, r9
	mov	r9, rcx
	rol	r9, 25
	xor	rdx, rbx
	mov	rbx, rcx
	ror	r11, 7
	rol	rbx, 3
	not	rsi
	xor	rbx, r9
	mov	r9, rdx
	xor	rbx, rcx
	mov	rcx, rdx
	ror	r9, 10
	ror	rcx, 17
	xor	r9, rcx
	xor	r9, rdx
	mov	rdx, r8
	rol	rdx, 23
	xor	r11, rdx
	mov	rdx, rsi
	xor	r11, r8
	mov	r8, rsi
	ror	rdx, 6
	ror	r8
	xor	r8, rdx
	mov	rdx, r10
	xor	r8, rsi
	mov	rsi, r10
	ror	rdx, 28
	ror	rsi, 19
	xor	r8b, -46
	xor	rsi, rdx
	mov	rcx, r8
	mov	rdx, r9
	xor	rsi, r10
	mov	r10, rbx
	xor	rdx, r11
	xor	rcx, rbx
	not	r10
	xor	rsi, r11
	and	r10, r8
	mov	r8, r9
	not	r8
	xor	r10, rsi
	and	r11, r8
	mov	r8, rsi
	not	r8
	xor	r11, rcx
	not	rcx
	and	r8, rbx
	and	rcx, r9
	xor	r8, rdx
	not	rdx
	xor	rcx, r10
	and	rdx, rsi
	xor	rcx, rbx
	xor	r10, r8
	mov	rsi, r11
	xor	rdx, r11
	mov	rbx, rcx
	mov	r11, r8
	not	rsi
	xor	rdx, r9
	mov	r9, rcx
	rol	rbx, 3
	rol	r9, 25
	xor	rbx, r9
	mov	r9, rdx
	xor	rbx, rcx
	mov	rcx, rdx
	ror	r9, 10
	ror	rcx, 17
	ror	r11, 7
	xor	r9, rcx
	xor	r9, rdx
	mov	rdx, r8
	rol	rdx, 23
	xor	r11, rdx
	mov	rdx, rsi
	xor	r11, r8
	mov	r8, rsi
	ror	rdx, 6
	ror	r8
	xor	r8, rdx
	mov	rdx, r10
	xor	r8, rsi
	mov	rsi, r10
	ror	rdx, 28
	ror	rsi, 19
	xor	r8b, -61
	xor	rsi, rdx
	mov	rcx, r8
	mov	rdx, r9
	xor	rsi, r10
	mov	r10, rbx
	xor	rdx, r11
	xor	rcx, rbx
	not	r10
	xor	rsi, r11
	and	r10, r8
	mov	r8, r9
	not	r8
	xor	r10, rsi
	and	r11, r8
	mov	r8, rsi
	not	r8
	xor	r11, rcx
	not	rcx
	and	r8, rbx
	and	rcx, r9
	xor	r8, rdx
	not	rdx
	xor	rcx, r10
	and	rdx, rsi
	xor	rcx, rbx
	xor	r10, r8
	mov	rsi, r11
	xor	rdx, r11
	mov	rbx, rcx
	mov	r11, r8
	not	rsi
	xor	rdx, r9
	mov	r9, rcx
	rol	rbx, 3
	rol	r9, 25
	ror	r11, 7
	xor	rbx, r9
	mov	r9, rdx
	xor	rbx, rcx
	mov	rcx, rdx
	ror	r9, 10
	ror	rcx, 17
	xor	r9, rcx
	xor	r9, rdx
	mov	rdx, r8
	rol	rdx, 23
	xor	r11, rdx
	mov	rdx, rsi
	xor	r11, r8
	mov	r8, rsi
	ror	rdx, 6
	ror	r8
	xor	r8, rdx
	mov	rdx, r10
	xor	r8, rsi
	mov	rsi, r10
	ror	rdx, 28
	ror	rsi, 19
	xor	r8b, -76
	xor	rsi, rdx
	mov	rcx, r8
	mov	rdx, r9
	xor	rsi, r10
	mov	r10, rbx
	xor	rdx, r11
	xor	rcx, rbx
	not	r10
	xor	rsi, r11
	and	r10, r8
	mov	r8, r9
	not	r8
	xor	r10, rsi
	and	r11, r8
	mov	r8, rsi
	xor	r11, rcx
	not	r8
	not	rcx
	and	r8, rbx
	and	rcx, r9
	xor	r8, rdx
	xor	rcx, r10
	not	rdx
	xor	rcx, rbx
	and	rdx, rsi
	mov	rsi, r11
	xor	r10, r8
	xor	rdx, r11
	mov	rbx, rcx
	mov	r11, r8
	not	rsi
	rol	rbx, 3
	xor	rdx, r9
	mov	r9, rcx
	ror	r11, 7
	rol	r9, 25
	xor	rbx, r9
	mov	r9, rdx
	xor	rbx, rcx
	mov	rcx, rdx
	ror	r9, 10
	ror	rcx, 17
	xor	r9, rcx
	xor	r9, rdx
	mov	rdx, r8
	rol	rdx, 23
	xor	r11, rdx
	mov	rdx, rsi
	xor	r11, r8
	mov	r8, rsi
	ror	rdx, 6
	ror	r8
	xor	r8, rdx
	mov	rdx, r10
	xor	r8, rsi
	mov	rsi, r10
	ror	rdx, 28
	ror	rsi, 19
	xor	r8b, -91
	xor	rsi, rdx
	mov	rcx, r8
	mov	rdx, r9
	xor	rsi, r10
	mov	r10, rbx
	xor	rdx, r11
	xor	rcx, rbx
	not	r10
	xor	rsi, r11
	and	r10, r8
	mov	r8, r9
	not	r8
	xor	r10, rsi
	and	r11, r8
	mov	r8, rsi
	not	r8
	xor	r11, rcx
	not	rcx
	and	r8, rbx
	and	rcx, r9
	xor	r8, rdx
	not	rdx
	xor	rcx, r10
	and	rdx, rsi
	xor	rcx, rbx
	mov	rsi, r11
	xor	r10, r8
	xor	rdx, r11
	mov	rbx, rcx
	mov	r11, r8
	not	rsi
	rol	rbx, 3
	xor	rdx, r9
	mov	r9, rcx
	ror	r11, 7
	rol	r9, 25
	xor	rbx, r9
	mov	r9, rdx
	xor	rbx, rcx
	mov	rcx, rdx
	ror	r9, 10
	ror	rcx, 17
	xor	r9, rcx
	xor	r9, rdx
	mov	rdx, r8
	rol	rdx, 23
	xor	r11, rdx
	mov	rdx, rsi
	xor	r11, r8
	mov	r8, rsi
	ror	rdx, 6
	ror	r8
	xor	r8, rdx
	mov	rdx, r10
	xor	r8, rsi
	mov	rsi, r10
	ror	rdx, 28
	ror	rsi, 19
	xor	r8b, -106
	xor	rsi, rdx
	mov	rdx, r9
	mov	rcx, r8
	xor	rsi, r10
	mov	r10, rbx
	not	r10
	xor	rsi, r11
	xor	rdx, r11
	xor	rcx, rbx
	and	r10, r8
	mov	r8, r9
	not	r8
	xor	r10, rsi
	and	r11, r8
	mov	r8, rsi
	not	r8
	xor	r11, rcx
	not	rcx
	and	r8, rbx
	and	rcx, r9
	xor	r8, rdx
	not	rdx
	xor	rcx, r10
	and	rdx, rsi
	xor	rcx, rbx
	mov	rsi, r11
	xor	r10, r8
	xor	rdx, r11
	mov	rbx, rcx
	mov	r11, r8
	not	rsi
	rol	rbx, 3
	xor	rdx, r9
	mov	r9, rcx
	ror	r11, 7
	rol	r9, 25
	xor	rbx, r9
	mov	r9, rdx
	xor	rbx, rcx
	mov	rcx, rdx
	ror	r9, 10
	ror	rcx, 17
	xor	r9, rcx
	xor	r9, rdx
	mov	rdx, r8
	rol	rdx, 23
	xor	r11, rdx
	mov	rdx, rsi
	xor	r11, r8
	mov	r8, rsi
	ror	rdx, 6
	ror	r8
	xor	r8, rdx
	mov	rdx, r10
	xor	r8, rsi
	mov	rsi, r10
	xor	r8b, -121
	ror	rsi, 19
	ror	rdx, 28
	mov	rcx, r8
	xor	rsi, rdx
	mov	rdx, r9
	xor	rcx, rbx
	xor	rsi, r10
	mov	r10, rbx
	xor	rdx, r11
	not	r10
	xor	rsi, r11
	and	r10, r8
	mov	r8, r9
	not	r8
	xor	r10, rsi
	and	r11, r8
	mov	r8, rsi
	not	r8
	xor	r11, rcx
	not	rcx
	and	r8, rbx
	and	rcx, r9
	xor	r8, rdx
	not	rdx
	xor	rcx, r10
	and	rdx, rsi
	xor	rcx, rbx
	mov	rsi, r11
	xor	r10, r8
	xor	rdx, r11
	mov	rbx, rcx
	mov	r11, r8
	not	rsi
	rol	rbx, 3
	xor	rdx, r9
	mov	r9, rcx
	ror	r11, 7
	rol	r9, 25
	xor	rbx, r9
	mov	r9, rdx
	xor	rbx, rcx
	mov	rcx, rdx
	ror	r9, 10
	ror	rcx, 17
	xor	r9, rcx
	xor	r9, rdx
	mov	rdx, r8
	rol	rdx, 23
	xor	r11, rdx
	mov	rdx, rsi
	xor	r11, r8
	mov	r8, rsi
	ror	r8
	ror	rdx, 6
	xor	r8, rdx
	mov	rdx, r10
	xor	r8, rsi
	mov	rsi, r10
	ror	rdx, 28
	ror	rsi, 19
	xor	r8, 120
	xor	rsi, rdx
	mov	rcx, r8
	mov	rdx, r9
	xor	rsi, r10
	mov	r10, rbx
	xor	rdx, r11
	xor	rcx, rbx
	not	r10
	xor	rsi, r11
	and	r10, r8
	mov	r8, r9
	not	r8
	xor	r10, rsi
	and	r11, r8
	mov	r8, rsi
	not	r8
	xor	r11, rcx
	not	rcx
	and	r8, rbx
	and	rcx, r9
	xor	r8, rdx
	not	rdx
	xor	rcx, r10
	and	rdx, rsi
	xor	rcx, rbx
	xor	r10, r8
	mov	rsi, r11
	xor	rdx, r11
	mov	rbx, rcx
	mov	r11, r8
	not	rsi
	xor	rdx, r9
	mov	r9, rcx
	rol	rbx, 3
	rol	r9, 25
	xor	rbx, r9
	mov	r9, rdx
	xor	rbx, rcx
	mov	rcx, rdx
	ror	r9, 10
	ror	rcx, 17
	xor	r9, rcx
	xor	r9, rdx
	mov	rdx, r8
	ror	r11, 7
	rol	rdx, 23
	xor	r11, rdx
	mov	rdx, rsi
	xor	r11, r8
	mov	r8, rsi
	ror	rdx, 6
	ror	r8
	xor	r8, rdx
	mov	rdx, r10
	xor	r8, rsi
	mov	rsi, r10
	ror	rdx, 28
	ror	rsi, 19
	xor	r8, 105
	xor	rsi, rdx
	mov	rcx, r8
	mov	rdx, r9
	xor	rsi, r10
	mov	r10, rbx
	xor	rdx, r11
	xor	rcx, rbx
	not	r10
	xor	rsi, r11
	and	r8, r10
	mov	r10, r9
	not	r10
	xor	r8, rsi
	and	r11, r10
	mov	r10, rsi
	not	r10
	xor	r11, rcx
	not	rcx
	and	r10, rbx
	and	rcx, r9
	xor	r10, rdx
	not	rdx
	xor	rcx, r8
	and	rdx, rsi
	xor	rcx, rbx
	xor	r8, r10
	xor	rdx, r11
	mov	rbx, rcx
	not	r11
	mov	rsi, r8
	xor	rdx, r9
	mov	r9, rcx
	rol	rbx, 3
	rol	r9, 25
	xor	rbx, r9
	mov	r9, rdx
	ror	rsi, 19
	xor	rbx, rcx
	mov	rcx, rdx
	ror	r9, 10
	ror	rcx, 17
	xor	r9, rcx
	mov	rcx, r10
	xor	r9, rdx
	mov	rdx, r10
	rol	rcx, 23
	ror	rdx, 7
	xor	rdx, rcx
	mov	rcx, r11
	xor	r10, rdx
	mov	rdx, r11
	ror	rcx, 6
	ror	rdx
	xor	rdx, rcx
	mov	rcx, r8
	xor	rdx, r11
	ror	rcx, 28
	mov	r11, rbx
	xor	rdx, 90
	xor	rsi, rcx
	not	r11
	mov	rcx, r9
	xor	rsi, r8
	mov	r8, rdx
	and	rdx, r11
	mov	r11, r9
	xor	rsi, r10
	not	r11
	xor	rcx, r10
	xor	r8, rbx
	and	r11, r10
	mov	r10, rsi
	xor	rdx, rsi
	xor	r11, r8
	not	r10
	not	r8
	and	r10, rbx
	and	r8, r9
	xor	r10, rcx
	xor	r8, rdx
	not	rcx
	xor	r8, rbx
	xor	rdx, r10
	and	rcx, rsi
	mov	rdi, r10
	xor	rcx, r11
	mov	rbx, r8
	not	r11
	ror	rdi, 7
	xor	rcx, r9
	mov	r9, r8
	rol	rbx, 3
	rol	r9, 25
	xor	rbx, r9
	mov	r9, rcx
	xor	rbx, r8
	mov	r8, rcx
	ror	r9, 10
	ror	r8, 17
	xor	r9, r8
	mov	r8, r11
	xor	r9, rcx
	mov	rcx, r10
	ror	r8
	rol	rcx, 23
	xor	rdi, rcx
	mov	rcx, r11
	ror	rcx, 6
	xor	rdi, r10
	mov	r10, rdx
	xor	r8, rcx
	mov	rcx, rdx
	ror	r10, 28
	ror	rcx, 19
	xor	r8, r11
	mov	r11, rbx
	xor	rcx, r10
	xor	r8, 75
	not	r11
	mov	r10, r9
	xor	rdx, rcx
	and	r11, r8
	mov	rcx, r8
	not	r10
	mov	rsi, rdx
	mov	rdx, r9
	xor	rcx, rbx
	and	r10, rdi
	xor	rsi, rdi
	xor	rdx, rdi
	xor	r10, rcx
	not	rcx
	mov	r8, rsi
	xor	r11, rsi
	not	r8
	and	r8, rbx
	xor	r8, rdx
	not	rdx
	and	rcx, r9
	and	rdx, rsi
	xor	rcx, r11
	xor	r11, r8
	xor	rdx, r10
	xor	rcx, rbx
	mov	rbx, r11
	not	r10
	xor	rdx, r9
	mov	r9, r11
	ror	rbx, 28
	ror	r9, 19
	xor	r9, rbx
	xor	r9, r11
	mov	r11, rcx
	mov	QWORD PTR [rax], r9
	mov	r9, rcx
	rol	r11, 25
	rol	r9, 3
	xor	r9, r11
	xor	rcx, r9
	mov	r9, r10
	mov	QWORD PTR 8[rax], rcx
	mov	rcx, r10
	ror	r9, 6
	ror	rcx
	xor	rcx, r9
	mov	r9, rdx
	xor	rcx, r10
	ror	r9, 17
	mov	QWORD PTR 16[rax], rcx
	mov	rcx, rdx
	ror	rcx, 10
	xor	rcx, r9
	xor	rdx, rcx
	mov	rcx, r8
	mov	QWORD PTR 24[rax], rdx
	mov	rdx, r8
	rol	rcx, 23
	ror	rdx, 7
	xor	rdx, rcx
	xor	rdx, r8
	mov	QWORD PTR 32[rax], rdx
	pop	rbx
	pop	rsi
	pop	rdi
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_ascon_aead128_encrypt"
	.def	"cf_ascon_aead128_encrypt";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_ascon_aead128_encrypt"
"cf_ascon_aead128_encrypt":
	push	r15
	.seh_pushreg	r15
	push	r14
	.seh_pushreg	r14
	push	r13
	.seh_pushreg	r13
	push	r12
	.seh_pushreg	r12
	push	rbp
	.seh_pushreg	rbp
	push	rdi
	.seh_pushreg	rdi
	push	rsi
	.seh_pushreg	rsi
	push	rbx
	.seh_pushreg	rbx
	sub	rsp, 104
	.seh_stackalloc	104
	.seh_endprologue
	xor	r14d, r14d
	mov	QWORD PTR 200[rsp], r9
	mov	r13, r8
	mov	rbp, rcx
	mov	rax, QWORD PTR 200[rsp]
	mov	r8, QWORD PTR 232[rsp]
	mov	r9, QWORD PTR 240[rsp]
	add	rax, 16
	mov	QWORD PTR [rdx], rax
	xor	eax, eax
	.p2align 5
	.p2align 4
	.p2align 3
.L5:
	movzx	edx, BYTE PTR [r9+rax]
	lea	ecx, 0[0+rax*8]
	add	rax, 1
	sal	rdx, cl
	or	r14, rdx
	cmp	rax, 8
	jne	.L5
	xor	eax, eax
	xor	r12d, r12d
	.p2align 5
	.p2align 4
	.p2align 3
.L6:
	movzx	edx, BYTE PTR 8[r9+rax]
	lea	ecx, 0[0+rax*8]
	add	rax, 1
	sal	rdx, cl
	or	r12, rdx
	cmp	rax, 8
	jne	.L6
	xor	eax, eax
	xor	r9d, r9d
	.p2align 5
	.p2align 4
	.p2align 3
.L7:
	movzx	edx, BYTE PTR [r8+rax]
	lea	ecx, 0[0+rax*8]
	add	rax, 1
	sal	rdx, cl
	or	r9, rdx
	cmp	rax, 8
	jne	.L7
	xor	eax, eax
	xor	r10d, r10d
	.p2align 5
	.p2align 4
	.p2align 3
.L8:
	movzx	edx, BYTE PTR 8[r8+rax]
	lea	ecx, 0[0+rax*8]
	add	rax, 1
	sal	rdx, cl
	or	r10, rdx
	cmp	rax, 8
	jne	.L8
	movabs	rax, 17594342703105
	lea	rcx, 48[rsp]
	mov	QWORD PTR 72[rsp], r9
	mov	QWORD PTR 48[rsp], rax
	mov	QWORD PTR 56[rsp], r14
	mov	QWORD PTR 64[rsp], r12
	mov	QWORD PTR 80[rsp], r10
	call	"P12"
	mov	r11, QWORD PTR 72[rsp]
	mov	r8, QWORD PTR 80[rsp]
	mov	r9, QWORD PTR 48[rsp]
	mov	rax, QWORD PTR 56[rsp]
	mov	rdi, QWORD PTR 64[rsp]
	xor	r11, r14
	xor	r8, r12
	cmp	QWORD PTR 216[rsp], 0
	je	.L9
	cmp	QWORD PTR 216[rsp], 15
	jbe	.L10
	mov	rdx, QWORD PTR 216[rsp]
	mov	r15, QWORD PTR 208[rsp]
	mov	QWORD PTR 40[rsp], r12
	shr	rdx, 4
	lea	rbx, -1[rdx]
	sal	rdx, 4
	mov	QWORD PTR 32[rsp], rbx
	mov	rbx, QWORD PTR 208[rsp]
	add	rbx, rdx
	mov	r12, rbx
	.p2align 4
	.p2align 3
.L11:
	xor	edx, edx
	xor	ebx, ebx
	.p2align 5
	.p2align 4
	.p2align 3
.L14:
	movzx	r10d, BYTE PTR [r15+rdx]
	lea	ecx, 0[0+rdx*8]
	add	rdx, 1
	sal	r10, cl
	or	rbx, r10
	cmp	rdx, 8
	jne	.L14
	xor	r9, r8
	xor	edx, edx
	xor	esi, esi
	.p2align 5
	.p2align 4
	.p2align 3
.L15:
	movzx	r10d, BYTE PTR 8[r15+rdx]
	lea	ecx, 0[0+rdx*8]
	add	rdx, 1
	sal	r10, cl
	or	rsi, r10
	cmp	rdx, 8
	jne	.L15
	xor	rbx, r9
	mov	r9, r11
	xor	rax, rsi
	xor	dil, -76
	not	r9
	mov	rcx, r8
	mov	rsi, rax
	mov	r10, rax
	and	r9, r8
	mov	r8, rbx
	xor	rsi, rdi
	not	r10
	not	r8
	xor	rcx, r11
	xor	r9, rsi
	and	r10, rdi
	and	r8, rax
	not	rsi
	xor	r10, rbx
	xor	r8, rcx
	and	rsi, r11
	not	rcx
	xor	rsi, r10
	mov	rdx, rcx
	xor	r10, r8
	xor	rsi, rax
	and	rdx, rbx
	xor	rdx, r11
	mov	rax, rsi
	mov	rcx, rsi
	mov	r11, r10
	rol	rcx, 25
	xor	rdx, r9
	rol	rax, 3
	not	r9
	xor	rax, rcx
	mov	rbx, rdx
	mov	rcx, rdx
	ror	rcx, 17
	ror	rbx, 10
	xor	rax, rsi
	mov	rsi, r8
	xor	rbx, rcx
	ror	rsi, 7
	mov	rcx, r9
	xor	rbx, rdx
	mov	rdx, r8
	ror	rcx
	rol	rdx, 23
	xor	rsi, rdx
	mov	rdx, r9
	ror	rdx, 6
	xor	rsi, r8
	mov	r8, rbx
	xor	rcx, rdx
	mov	rdx, r10
	ror	r11, 19
	not	r8
	xor	rcx, r9
	ror	rdx, 28
	mov	r9, rax
	and	r8, rsi
	xor	cl, -91
	xor	r11, rdx
	not	r9
	mov	rdx, rbx
	xor	r11, r10
	mov	r10, rcx
	and	r9, rcx
	xor	rdx, rsi
	xor	r10, rax
	xor	r11, rsi
	xor	r8, r10
	not	r10
	xor	r9, r11
	mov	rcx, r11
	and	r10, rbx
	not	rcx
	xor	r10, r9
	and	rcx, rax
	xor	r10, rax
	mov	rax, rdx
	xor	rcx, rdx
	not	rax
	mov	rsi, r10
	mov	rdx, r10
	mov	rdi, rcx
	rol	rdx, 25
	and	rax, r11
	rol	rsi, 3
	xor	r9, rcx
	xor	rax, rbx
	xor	rsi, rdx
	ror	rdi, 7
	mov	r11, r9
	xor	rax, r8
	xor	rsi, r10
	not	r8
	mov	rbx, rax
	mov	rdx, rax
	ror	rdx, 17
	ror	rbx, 10
	xor	rbx, rdx
	mov	rdx, r8
	xor	rbx, rax
	mov	rax, rcx
	rol	rax, 23
	ror	rdx, 6
	xor	rdi, rax
	mov	rax, r8
	ror	r11, 19
	ror	rax
	xor	rdi, rcx
	mov	rcx, rbx
	xor	rax, rdx
	mov	rdx, r9
	not	rcx
	xor	rax, r8
	ror	rdx, 28
	mov	r8, rsi
	and	rcx, rdi
	xor	al, -106
	xor	r11, rdx
	not	r8
	mov	rdx, rbx
	mov	r10, rax
	xor	r11, r9
	xor	rdx, rdi
	and	r8, rax
	xor	r10, rsi
	xor	r11, rdi
	mov	rax, rdx
	xor	rcx, r10
	not	r10
	xor	r8, r11
	mov	r9, r11
	and	r10, rbx
	not	r9
	not	rax
	xor	r10, r8
	and	r9, rsi
	and	rax, r11
	xor	r10, rsi
	xor	r9, rdx
	xor	rax, rbx
	mov	rsi, r10
	mov	rdx, r10
	xor	rax, rcx
	xor	r8, r9
	rol	rdx, 25
	rol	rsi, 3
	mov	rbx, rax
	mov	rdi, r9
	xor	rsi, rdx
	mov	rdx, rax
	not	rcx
	mov	r11, r8
	xor	rsi, r10
	ror	rbx, 10
	ror	rdx, 17
	ror	rdi, 7
	xor	rbx, rdx
	mov	rdx, rcx
	ror	r11, 19
	xor	rbx, rax
	mov	rax, r9
	ror	rdx, 6
	rol	rax, 23
	xor	rdi, rax
	mov	rax, rcx
	ror	rax
	xor	rdi, r9
	mov	r9, rbx
	xor	rax, rdx
	mov	rdx, r8
	not	r9
	xor	rax, rcx
	ror	rdx, 28
	mov	rcx, rsi
	and	r9, rdi
	xor	al, -121
	xor	r11, rdx
	not	rcx
	mov	rdx, rbx
	mov	r10, rax
	xor	r11, r8
	xor	rdx, rdi
	and	rcx, rax
	xor	r10, rsi
	xor	r11, rdi
	mov	rax, rdx
	xor	r9, r10
	not	r10
	xor	rcx, r11
	mov	r8, r11
	and	r10, rbx
	not	r8
	not	rax
	xor	r10, rcx
	and	r8, rsi
	and	rax, r11
	xor	r10, rsi
	xor	r8, rdx
	xor	rax, rbx
	mov	rsi, r10
	mov	rdx, r10
	xor	rcx, r8
	xor	rax, r9
	rol	rdx, 25
	rol	rsi, 3
	mov	rbx, rax
	mov	rdi, r8
	xor	rsi, rdx
	mov	rdx, rax
	ror	rbx, 10
	not	r9
	ror	rdx, 17
	ror	rdi, 7
	mov	r11, rcx
	xor	rsi, r10
	xor	rbx, rdx
	mov	rdx, r9
	ror	r11, 19
	xor	rbx, rax
	mov	rax, r8
	ror	rdx, 6
	rol	rax, 23
	xor	rdi, rax
	mov	rax, r9
	ror	rax
	xor	rdi, r8
	mov	r8, rbx
	xor	rax, rdx
	mov	rdx, rcx
	not	r8
	ror	rdx, 28
	xor	rax, r9
	mov	r9, rsi
	and	r8, rdi
	xor	r11, rdx
	xor	rax, 120
	mov	rdx, rbx
	not	r9
	xor	r11, rcx
	mov	r10, rax
	xor	rdx, rdi
	and	r9, rax
	xor	r11, rdi
	xor	r10, rsi
	mov	rax, rdx
	mov	rcx, r11
	xor	r8, r10
	not	r10
	xor	r9, r11
	not	rcx
	and	r10, rbx
	not	rax
	and	rcx, rsi
	xor	rcx, rdx
	xor	r10, r9
	and	rax, r11
	xor	r10, rsi
	xor	rax, rbx
	mov	rdi, rcx
	xor	r9, rcx
	mov	rsi, r10
	mov	rdx, r10
	xor	rax, r8
	ror	rdi, 7
	rol	rdx, 25
	rol	rsi, 3
	mov	rbx, rax
	not	r8
	xor	rsi, rdx
	mov	rdx, rax
	ror	rbx, 10
	mov	r11, r9
	ror	rdx, 17
	xor	rsi, r10
	ror	r11, 19
	xor	rbx, rdx
	mov	rdx, r8
	xor	rbx, rax
	mov	rax, rcx
	ror	rdx, 6
	rol	rax, 23
	xor	rdi, rax
	mov	rax, r8
	ror	rax
	xor	rdi, rcx
	mov	rcx, rbx
	xor	rax, rdx
	mov	rdx, r9
	not	rcx
	ror	rdx, 28
	xor	rax, r8
	mov	r8, rsi
	xor	r11, rdx
	xor	rax, 105
	not	r8
	mov	rdx, rbx
	xor	r11, r9
	and	r8, rax
	mov	r10, rax
	xor	rdx, rdi
	xor	r11, rdi
	xor	r10, rsi
	mov	rax, rdx
	xor	r8, r11
	and	rcx, rdi
	mov	r9, r11
	not	rax
	xor	rcx, r10
	not	r10
	not	r9
	and	rax, r11
	and	r10, rbx
	and	r9, rsi
	xor	rax, rbx
	xor	r10, r8
	xor	r9, rdx
	xor	rax, rcx
	not	rcx
	xor	r10, rsi
	mov	rbx, rax
	mov	rdi, r9
	xor	r8, r9
	mov	rsi, r10
	mov	rdx, r10
	ror	rbx, 10
	mov	r11, r8
	rol	rdx, 25
	rol	rsi, 3
	ror	rdi, 7
	xor	rsi, rdx
	mov	rdx, rax
	ror	r11, 19
	ror	rdx, 17
	xor	rsi, r10
	xor	rbx, rdx
	mov	rdx, rcx
	xor	rbx, rax
	mov	rax, r9
	ror	rdx, 6
	rol	rax, 23
	mov	r10, rbx
	xor	rdi, rax
	mov	rax, rcx
	not	r10
	ror	rax
	xor	rdi, r9
	xor	rax, rdx
	mov	rdx, r8
	xor	rax, rcx
	ror	rdx, 28
	mov	rcx, rsi
	xor	rax, 90
	xor	r11, rdx
	not	rcx
	mov	rdx, rbx
	xor	r11, r8
	mov	r9, rax
	xor	r11, rdi
	xor	r9, rsi
	and	r10, rdi
	and	rcx, rax
	xor	r10, r9
	not	r9
	xor	rdx, rdi
	xor	rcx, r11
	and	r9, rbx
	mov	r8, r11
	mov	rax, rdx
	xor	r9, rcx
	not	r8
	not	rax
	xor	r9, rsi
	and	r8, rsi
	and	rax, r11
	xor	r8, rdx
	mov	r11, r9
	mov	rdx, r9
	xor	rax, rbx
	rol	r11, 25
	rol	rdx, 3
	xor	rax, r10
	mov	rdi, r8
	xor	rdx, r11
	mov	rbx, rax
	not	r10
	ror	rdi, 7
	xor	rdx, r9
	mov	r9, rax
	ror	rbx, 10
	mov	rsi, r10
	ror	r9, 17
	ror	rsi
	xor	rcx, r8
	xor	rbx, r9
	mov	r11, rcx
	xor	rbx, rax
	mov	rax, r8
	rol	rax, 23
	mov	r9, rbx
	xor	rdi, rax
	mov	rax, r10
	not	r9
	ror	rax, 6
	xor	rdi, r8
	xor	rsi, rax
	mov	rax, rcx
	xor	rsi, r10
	mov	r10, rdx
	xor	rsi, 75
	ror	rax, 28
	and	r9, rdi
	not	r10
	ror	r11, 19
	mov	r8, rsi
	and	r10, rsi
	xor	r11, rax
	xor	r8, rdx
	mov	rax, rbx
	xor	r11, rcx
	xor	r9, r8
	not	r8
	xor	rax, rdi
	xor	r11, rdi
	and	r8, rbx
	mov	rcx, r11
	xor	r10, r11
	not	rcx
	xor	r8, r10
	and	rcx, rdx
	xor	r8, rdx
	xor	rcx, rax
	not	rax
	mov	rdx, rax
	xor	r10, rcx
	and	rdx, r11
	mov	rax, r10
	mov	r11, r9
	xor	rdx, rbx
	ror	rax, 28
	not	r11
	xor	rdx, r9
	mov	r9, r10
	mov	rdi, r11
	ror	r9, 19
	ror	rdi
	xor	r9, rax
	mov	rax, r8
	xor	r9, r10
	mov	r10, r8
	rol	rax, 3
	rol	r10, 25
	xor	rax, r10
	xor	rax, r8
	mov	r8, r11
	ror	r8, 6
	xor	rdi, r8
	mov	r8, rdx
	xor	rdi, r11
	mov	r11, rdx
	ror	r8, 17
	add	r15, 16
	ror	r11, 10
	xor	r11, r8
	mov	r8, rcx
	xor	r11, rdx
	mov	rdx, rcx
	ror	r8, 7
	rol	rdx, 23
	xor	r8, rdx
	xor	r8, rcx
	cmp	r15, r12
	jne	.L11
	mov	rdx, QWORD PTR 32[rsp]
	mov	rsi, QWORD PTR 208[rsp]
	mov	rbx, QWORD PTR 216[rsp]
	mov	r12, QWORD PTR 40[rsp]
	sal	rdx, 4
	lea	rsi, 16[rsi+rdx]
	and	ebx, 15
	mov	QWORD PTR 208[rsp], rsi
	test	BYTE PTR 216[rsp], 8
	jne	.L12
	test	rbx, rbx
	je	.L22
	mov	r15d, ebx
.L13:
	mov	QWORD PTR 32[rsp], r8
	mov	r10, QWORD PTR 208[rsp]
	xor	edx, edx
	xor	esi, esi
	.p2align 5
	.p2align 4
	.p2align 3
.L23:
	movzx	r8d, BYTE PTR [r10+rdx]
	lea	ecx, 0[0+rdx*8]
	add	rdx, 1
	sal	r8, cl
	or	rsi, r8
	cmp	rdx, r15
	jne	.L23
	mov	r8, QWORD PTR 32[rsp]
	xor	r9, rsi
.L22:
	sal	ebx, 3
	btc	r9, rbx
	mov	r10, r9
.L21:
	lea	rcx, 48[rsp]
	mov	QWORD PTR 56[rsp], rax
	mov	QWORD PTR 64[rsp], rdi
	mov	QWORD PTR 72[rsp], r11
	mov	QWORD PTR 80[rsp], r8
	mov	QWORD PTR 48[rsp], r10
	call	"P8"
	mov	r9, QWORD PTR 48[rsp]
	mov	rax, QWORD PTR 56[rsp]
	mov	rdi, QWORD PTR 64[rsp]
	mov	r11, QWORD PTR 72[rsp]
	mov	r8, QWORD PTR 80[rsp]
.L9:
	btc	r8, 63
	cmp	QWORD PTR 200[rsp], 15
	jbe	.L24
	mov	rdx, QWORD PTR 200[rsp]
	mov	QWORD PTR 40[rsp], r12
	mov	rsi, r13
	shr	rdx, 4
	lea	rbx, -1[rdx]
	sal	rdx, 4
	mov	QWORD PTR 32[rsp], rbx
	lea	r12, 0[rbp+rdx]
	mov	rbx, rbp
	.p2align 4
	.p2align 3
.L25:
	xor	edx, edx
	xor	r15d, r15d
	.p2align 5
	.p2align 4
	.p2align 3
.L26:
	movzx	r10d, BYTE PTR [rsi+rdx]
	lea	ecx, 0[0+rdx*8]
	add	rdx, 1
	sal	r10, cl
	or	r15, r10
	cmp	rdx, 8
	jne	.L26
	xor	r15, r9
	xor	edx, edx
	xor	r9d, r9d
	.p2align 5
	.p2align 4
	.p2align 3
.L27:
	movzx	r10d, BYTE PTR 8[rsi+rdx]
	lea	ecx, 0[0+rdx*8]
	add	rdx, 1
	sal	r10, cl
	or	r9, r10
	cmp	rdx, 8
	jne	.L27
	xor	r9, rax
	xor	eax, eax
	.p2align 5
	.p2align 4
	.p2align 3
.L28:
	lea	ecx, 0[0+rax*8]
	mov	rdx, r15
	shr	rdx, cl
	mov	BYTE PTR [rbx+rax], dl
	add	rax, 1
	cmp	rax, 8
	jne	.L28
	xor	eax, eax
	.p2align 5
	.p2align 4
	.p2align 3
.L29:
	lea	ecx, 0[0+rax*8]
	mov	rdx, r9
	shr	rdx, cl
	mov	BYTE PTR 8[rbx+rax], dl
	add	rax, 1
	cmp	rax, 8
	jne	.L29
	xor	dil, -76
	mov	rdx, r9
	xor	r15, r8
	mov	rax, r11
	mov	rcx, rdi
	mov	rdi, r9
	xor	rax, r8
	not	rdi
	xor	rdx, rcx
	and	rdi, rcx
	mov	rcx, r11
	not	rcx
	xor	rdi, r15
	and	rcx, r8
	mov	r8, r15
	not	r8
	xor	rcx, rdx
	not	rdx
	and	r8, r9
	and	rdx, r11
	xor	r8, rax
	not	rax
	xor	rdx, rdi
	and	rax, r15
	xor	rdx, r9
	xor	rdi, r8
	xor	rax, r11
	mov	r15, rdx
	xor	rax, rcx
	not	rcx
	rol	r15, 3
	mov	r9, rcx
	mov	rcx, rdx
	mov	r11, rax
	rol	rcx, 25
	ror	r11, 10
	xor	r15, rcx
	mov	rcx, r9
	xor	r15, rdx
	mov	rdx, rax
	ror	rcx
	ror	rdx, 17
	mov	r10, r15
	xor	r11, rdx
	mov	rdx, r8
	not	r10
	xor	r11, rax
	mov	rax, r8
	rol	rdx, 23
	ror	rax, 7
	xor	rax, rdx
	mov	rdx, r9
	ror	rdx, 6
	xor	rax, r8
	mov	r8, rdi
	xor	rcx, rdx
	mov	rdx, rdi
	xor	rcx, r9
	ror	r8, 28
	ror	rdx, 19
	xor	cl, -91
	xor	rdx, r8
	mov	r8, r11
	mov	r9, rcx
	and	r10, rcx
	not	r8
	xor	r9, r15
	xor	rdi, rdx
	mov	rdx, r11
	and	r8, rax
	xor	rdi, rax
	xor	rdx, rax
	xor	r8, r9
	not	r9
	xor	r10, rdi
	mov	rcx, rdi
	and	r9, r11
	mov	rax, rdx
	not	rcx
	xor	r9, r10
	not	rax
	and	rcx, r15
	xor	r9, r15
	and	rax, rdi
	xor	rcx, rdx
	xor	rax, r11
	mov	r15, r9
	mov	rdx, r9
	xor	r10, rcx
	rol	rdx, 25
	xor	rax, r8
	rol	r15, 3
	not	r8
	xor	r15, rdx
	mov	r11, rax
	mov	rdx, rax
	mov	rdi, r10
	ror	rdx, 17
	ror	r11, 10
	xor	r15, r9
	xor	r11, rdx
	mov	rdx, rcx
	xor	r11, rax
	mov	rax, rcx
	rol	rdx, 23
	ror	rax, 7
	xor	rax, rdx
	mov	rdx, r8
	ror	rdi, 19
	xor	rax, rcx
	mov	rcx, r8
	ror	rdx, 6
	ror	rcx
	xor	rcx, rdx
	mov	rdx, r10
	xor	rcx, r8
	ror	rdx, 28
	mov	r8, r15
	xor	cl, -106
	xor	rdi, rdx
	not	r8
	mov	rdx, r11
	xor	rdi, r10
	and	r8, rcx
	mov	r10, rcx
	mov	rcx, r11
	not	rcx
	xor	r10, r15
	xor	rdi, rax
	xor	rdx, rax
	and	rcx, rax
	xor	r8, rdi
	mov	r9, rdi
	mov	rax, rdx
	xor	rcx, r10
	not	r10
	not	r9
	not	rax
	and	r10, r11
	and	r9, r15
	and	rax, rdi
	xor	r10, r8
	xor	r9, rdx
	xor	rax, r11
	xor	r10, r15
	xor	rax, rcx
	xor	r8, r9
	not	rcx
	mov	r15, r10
	mov	rdx, r10
	mov	r11, rax
	mov	rdi, r8
	rol	rdx, 25
	rol	r15, 3
	xor	r15, rdx
	mov	rdx, rax
	ror	r11, 10
	xor	r15, r10
	ror	rdx, 17
	xor	r11, rdx
	mov	rdx, r9
	ror	rdi, 19
	xor	r11, rax
	mov	rax, r9
	rol	rdx, 23
	ror	rax, 7
	xor	rax, rdx
	mov	rdx, rcx
	xor	rax, r9
	mov	r9, rcx
	ror	rdx, 6
	ror	r9
	xor	r9, rdx
	mov	rdx, r8
	xor	r9, rcx
	mov	rcx, r15
	ror	rdx, 28
	xor	r9b, -121
	not	rcx
	xor	rdi, rdx
	mov	rdx, r11
	and	rcx, r9
	mov	r10, r9
	mov	r9, r11
	xor	rdi, r8
	not	r9
	xor	r10, r15
	xor	rdi, rax
	xor	rdx, rax
	and	r9, rax
	xor	rcx, rdi
	mov	r8, rdi
	mov	rax, rdx
	xor	r9, r10
	not	r10
	not	r8
	not	rax
	and	r10, r11
	and	r8, r15
	and	rax, rdi
	xor	r10, rcx
	xor	r8, rdx
	xor	rax, r11
	xor	r10, r15
	xor	rcx, r8
	xor	rax, r9
	not	r9
	mov	r15, r10
	mov	rdx, r10
	mov	r11, rax
	mov	rdi, rcx
	rol	r15, 3
	rol	rdx, 25
	ror	r11, 10
	xor	r15, rdx
	mov	rdx, rax
	ror	rdi, 19
	ror	rdx, 17
	xor	r15, r10
	xor	r11, rdx
	mov	rdx, r8
	xor	r11, rax
	mov	rax, r8
	rol	rdx, 23
	ror	rax, 7
	xor	rax, rdx
	mov	rdx, r9
	xor	rax, r8
	mov	r8, r9
	ror	rdx, 6
	ror	r8
	xor	r8, rdx
	mov	rdx, rcx
	xor	r8, r9
	mov	r9, r15
	ror	rdx, 28
	xor	r8, 120
	not	r9
	xor	rdi, rdx
	mov	rdx, r11
	and	r9, r8
	mov	r10, r8
	mov	r8, r11
	xor	rdi, rcx
	not	r8
	xor	rdi, rax
	xor	r10, r15
	xor	rdx, rax
	and	r8, rax
	mov	rcx, rdi
	xor	r9, rdi
	mov	rax, rdx
	xor	r8, r10
	not	r10
	not	rcx
	not	rax
	and	r10, r11
	and	rcx, r15
	xor	r10, r9
	xor	rcx, rdx
	xor	r10, r15
	and	rax, rdi
	xor	r9, rcx
	xor	rax, r11
	mov	r15, r10
	mov	rdx, r10
	mov	rdi, r9
	rol	rdx, 25
	xor	rax, r8
	rol	r15, 3
	not	r8
	xor	r15, rdx
	mov	r11, rax
	mov	rdx, rax
	ror	rdi, 19
	ror	rdx, 17
	ror	r11, 10
	xor	r15, r10
	xor	r11, rdx
	mov	rdx, rcx
	xor	r11, rax
	mov	rax, rcx
	rol	rdx, 23
	ror	rax, 7
	xor	rax, rdx
	mov	rdx, r8
	xor	rax, rcx
	mov	rcx, r8
	ror	rdx, 6
	ror	rcx
	xor	rcx, rdx
	mov	rdx, r9
	xor	rcx, r8
	mov	r8, r15
	ror	rdx, 28
	xor	rcx, 105
	not	r8
	xor	rdi, rdx
	mov	rdx, r11
	and	r8, rcx
	mov	r10, rcx
	mov	rcx, r11
	xor	rdi, r9
	not	rcx
	xor	rdi, rax
	xor	r10, r15
	xor	rdx, rax
	and	rcx, rax
	xor	r8, rdi
	mov	r9, rdi
	mov	rax, rdx
	xor	rcx, r10
	not	r10
	not	r9
	not	rax
	and	r10, r11
	and	r9, r15
	and	rax, rdi
	xor	r10, r8
	xor	r9, rdx
	xor	rax, r11
	xor	r10, r15
	xor	rax, rcx
	not	rcx
	xor	r8, r9
	mov	r15, r10
	mov	rdx, r10
	mov	r11, rax
	mov	rdi, r8
	rol	rdx, 25
	rol	r15, 3
	ror	r11, 10
	xor	r15, rdx
	mov	rdx, rax
	ror	rdi, 19
	ror	rdx, 17
	xor	r15, r10
	mov	r10, rcx
	xor	r11, rdx
	mov	rdx, r9
	ror	r10
	xor	r11, rax
	mov	rax, r9
	rol	rdx, 23
	ror	rax, 7
	xor	rax, rdx
	mov	rdx, rcx
	ror	rdx, 6
	xor	rax, r9
	xor	r10, rdx
	mov	rdx, r8
	ror	rdx, 28
	xor	r10, rcx
	mov	rcx, r15
	xor	rdi, rdx
	xor	r10, 90
	mov	rdx, r11
	not	rcx
	xor	rdi, r8
	mov	r9, r10
	xor	rdi, rax
	xor	rdx, rax
	and	rcx, r10
	mov	r10, r11
	not	r10
	xor	r9, r15
	xor	rcx, rdi
	mov	r8, rdi
	and	r10, rax
	mov	rax, rdx
	not	r8
	xor	r10, r9
	not	r9
	not	rax
	and	r8, r15
	and	r9, r11
	and	rax, rdi
	xor	r8, rdx
	xor	r9, rcx
	xor	rax, r11
	xor	rcx, r8
	xor	r9, r15
	xor	rax, r10
	mov	r15, r8
	not	r10
	mov	rdx, r9
	mov	r11, r9
	ror	r15, 7
	mov	rdi, rcx
	rol	r11, 25
	rol	rdx, 3
	xor	rdx, r11
	mov	r11, rax
	xor	rdx, r9
	mov	r9, rax
	ror	r11, 10
	ror	r9, 17
	xor	r11, r9
	mov	r9, r10
	xor	r11, rax
	mov	rax, r8
	ror	r9
	rol	rax, 23
	xor	r15, rax
	mov	rax, r10
	ror	rax, 6
	xor	r15, r8
	xor	r9, rax
	mov	rax, rcx
	xor	r9, r10
	mov	r10, rdx
	xor	r9, 75
	ror	rdi, 19
	not	r10
	ror	rax, 28
	and	r10, r9
	mov	r8, r9
	mov	r9, r11
	xor	rdi, rax
	not	r9
	xor	r8, rdx
	mov	rax, r11
	xor	rdi, rcx
	and	r9, r15
	xor	rax, r15
	xor	rdi, r15
	xor	r9, r8
	not	r8
	mov	rcx, rdi
	xor	r10, rdi
	and	r8, r11
	not	rcx
	xor	r8, r10
	and	rcx, rdx
	xor	r8, rdx
	xor	rcx, rax
	not	rax
	mov	rdx, rax
	xor	r10, rcx
	and	rdx, rdi
	mov	rax, r10
	xor	rdx, r11
	mov	r11, r9
	ror	rax, 28
	xor	rdx, r9
	mov	r9, r10
	not	r11
	ror	r9, 19
	mov	rdi, r11
	xor	r9, rax
	mov	rax, r8
	ror	rdi
	xor	r9, r10
	mov	r10, r8
	rol	rax, 3
	rol	r10, 25
	xor	rax, r10
	xor	rax, r8
	mov	r8, r11
	ror	r8, 6
	xor	rdi, r8
	mov	r8, rdx
	xor	rdi, r11
	mov	r11, rdx
	ror	r11, 10
	ror	r8, 17
	add	rbx, 16
	add	rsi, 16
	xor	r11, r8
	mov	r8, rcx
	xor	r11, rdx
	mov	rdx, rcx
	ror	r8, 7
	rol	rdx, 23
	xor	r8, rdx
	xor	r8, rcx
	cmp	rbx, r12
	jne	.L25
	mov	rdx, QWORD PTR 32[rsp]
	mov	r12, QWORD PTR 40[rsp]
	and	QWORD PTR 200[rsp], 15
	sal	rdx, 4
	lea	rbp, 16[rbp+rdx]
	lea	r13, 16[r13+rdx]
.L24:
	cmp	QWORD PTR 200[rsp], 7
	jbe	.L30
	xor	edx, edx
	xor	ebx, ebx
	.p2align 5
	.p2align 4
	.p2align 3
.L31:
	movzx	r10d, BYTE PTR 0[r13+rdx]
	lea	ecx, 0[0+rdx*8]
	add	rdx, 1
	sal	r10, cl
	or	rbx, r10
	cmp	rdx, 8
	jne	.L31
	mov	r10d, DWORD PTR 200[rsp]
	xor	r9, rbx
	sub	r10d, 8
	je	.L32
	xor	edx, edx
	xor	esi, esi
	.p2align 5
	.p2align 4
	.p2align 3
.L33:
	movzx	ebx, BYTE PTR 8[r13+rdx]
	lea	ecx, 0[0+rdx*8]
	add	rdx, 1
	sal	rbx, cl
	or	rsi, rbx
	cmp	r10d, edx
	jg	.L33
	xor	rax, rsi
.L32:
	xor	edx, edx
	.p2align 5
	.p2align 4
	.p2align 3
.L34:
	lea	ecx, 0[0+rdx*8]
	mov	rbx, r9
	shr	rbx, cl
	mov	BYTE PTR 0[rbp+rdx], bl
	add	rdx, 1
	cmp	rdx, 8
	jne	.L34
	test	r10d, r10d
	je	.L35
	xor	edx, edx
	.p2align 5
	.p2align 4
	.p2align 3
.L36:
	lea	ecx, 0[0+rdx*8]
	mov	rsi, rax
	shr	rsi, cl
	mov	BYTE PTR 8[rbp+rdx], sil
	add	rdx, 1
	cmp	r10d, edx
	jg	.L36
.L35:
	mov	rbx, QWORD PTR 200[rsp]
	lea	edx, -64[0+rbx*8]
	btc	rax, rdx
.L37:
	xor	r11, r12
	xor	rdi, r14
	lea	rcx, 48[rsp]
	mov	QWORD PTR 56[rsp], rax
	mov	QWORD PTR 48[rsp], r9
	add	rbp, QWORD PTR 200[rsp]
	mov	QWORD PTR 64[rsp], rdi
	mov	QWORD PTR 72[rsp], r11
	mov	QWORD PTR 80[rsp], r8
	call	"P12"
	xor	r14, QWORD PTR 72[rsp]
	xor	r12, QWORD PTR 80[rsp]
	xor	eax, eax
	.p2align 5
	.p2align 4
	.p2align 3
.L41:
	lea	ecx, 0[0+rax*8]
	mov	rdx, r14
	shr	rdx, cl
	mov	BYTE PTR 0[rbp+rax], dl
	add	rax, 1
	cmp	rax, 8
	jne	.L41
	xor	eax, eax
	.p2align 5
	.p2align 4
	.p2align 3
.L42:
	lea	ecx, 0[0+rax*8]
	mov	rdx, r12
	shr	rdx, cl
	mov	BYTE PTR 8[rbp+rax], dl
	add	rax, 1
	cmp	rax, 8
	jne	.L42
	xor	eax, eax
	add	rsp, 104
	pop	rbx
	pop	rsi
	pop	rdi
	pop	rbp
	pop	r12
	pop	r13
	pop	r14
	pop	r15
	ret
.L30:
	cmp	QWORD PTR 200[rsp], 0
	je	.L38
	mov	ebx, DWORD PTR 200[rsp]
	xor	edx, edx
	xor	esi, esi
	.p2align 5
	.p2align 4
	.p2align 3
.L39:
	movzx	r10d, BYTE PTR 0[r13+rdx]
	lea	ecx, 0[0+rdx*8]
	add	rdx, 1
	sal	r10, cl
	or	rsi, r10
	cmp	ebx, edx
	jg	.L39
	xor	r9, rsi
	xor	edx, edx
	.p2align 5
	.p2align 4
	.p2align 3
.L40:
	lea	ecx, 0[0+rdx*8]
	mov	rsi, r9
	shr	rsi, cl
	mov	BYTE PTR 0[rbp+rdx], sil
	add	rdx, 1
	cmp	ebx, edx
	jg	.L40
.L38:
	mov	ebx, DWORD PTR 200[rsp]
	lea	edx, 0[0+rbx*8]
	btc	r9, rdx
	jmp	.L37
.L10:
	cmp	QWORD PTR 216[rsp], 7
	jbe	.L82
	mov	rbx, QWORD PTR 216[rsp]
.L12:
	mov	r15, QWORD PTR 208[rsp]
	xor	edx, edx
	xor	r10d, r10d
	.p2align 5
	.p2align 4
	.p2align 3
.L18:
	movzx	esi, BYTE PTR [r15+rdx]
	lea	ecx, 0[0+rdx*8]
	add	rdx, 1
	sal	rsi, cl
	or	r10, rsi
	cmp	rdx, 8
	jne	.L18
	mov	r15d, ebx
	xor	r10, r9
	sub	r15d, 8
	je	.L44
	mov	QWORD PTR 32[rsp], r8
	mov	r9, QWORD PTR 208[rsp]
	xor	edx, edx
	xor	esi, esi
	.p2align 5
	.p2align 4
	.p2align 3
.L20:
	movzx	r8d, BYTE PTR 8[r9+rdx]
	lea	ecx, 0[0+rdx*8]
	add	rdx, 1
	sal	r8, cl
	or	rsi, r8
	cmp	r15d, edx
	jg	.L20
	mov	r8, QWORD PTR 32[rsp]
.L19:
	lea	edx, -64[0+rbx*8]
	btc	rax, rdx
	xor	rax, rsi
	jmp	.L21
.L82:
	mov	r15d, DWORD PTR 216[rsp]
	mov	rbx, QWORD PTR 216[rsp]
	jmp	.L13
.L44:
	xor	esi, esi
	jmp	.L19
	.seh_endproc
	.p2align 4
	.globl	"cf_ascon_aead128_decrypt"
	.def	"cf_ascon_aead128_decrypt";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_ascon_aead128_decrypt"
"cf_ascon_aead128_decrypt":
	push	r15
	.seh_pushreg	r15
	push	r14
	.seh_pushreg	r14
	push	r13
	.seh_pushreg	r13
	push	r12
	.seh_pushreg	r12
	push	rbp
	.seh_pushreg	rbp
	push	rdi
	.seh_pushreg	rdi
	push	rsi
	.seh_pushreg	rsi
	push	rbx
	.seh_pushreg	rbx
	sub	rsp, 136
	.seh_stackalloc	136
	.seh_endprologue
	mov	r8, QWORD PTR 264[rsp]
	mov	r14, r9
	mov	r15, rcx
	mov	r9, QWORD PTR 272[rsp]
	cmp	QWORD PTR 240[rsp], 15
	jbe	.L125
	mov	rax, QWORD PTR 240[rsp]
	xor	r13d, r13d
	sub	rax, 16
	mov	QWORD PTR 32[rsp], rax
	mov	QWORD PTR [rdx], rax
	xor	eax, eax
	.p2align 5
	.p2align 4
	.p2align 3
.L85:
	movzx	edx, BYTE PTR [r9+rax]
	lea	ecx, 0[0+rax*8]
	add	rax, 1
	sal	rdx, cl
	or	r13, rdx
	cmp	rax, 8
	jne	.L85
	xor	eax, eax
	xor	esi, esi
	.p2align 5
	.p2align 4
	.p2align 3
.L86:
	movzx	edx, BYTE PTR 8[r9+rax]
	lea	ecx, 0[0+rax*8]
	add	rax, 1
	sal	rdx, cl
	or	rsi, rdx
	cmp	rax, 8
	jne	.L86
	xor	eax, eax
	xor	r9d, r9d
	.p2align 5
	.p2align 4
	.p2align 3
.L87:
	movzx	edx, BYTE PTR [r8+rax]
	lea	ecx, 0[0+rax*8]
	add	rax, 1
	sal	rdx, cl
	or	r9, rdx
	cmp	rax, 8
	jne	.L87
	xor	eax, eax
	xor	r10d, r10d
	.p2align 5
	.p2align 4
	.p2align 3
.L88:
	movzx	edx, BYTE PTR 8[r8+rax]
	lea	ecx, 0[0+rax*8]
	add	rax, 1
	sal	rdx, cl
	or	r10, rdx
	cmp	rax, 8
	jne	.L88
	movabs	rax, 17594342703105
	lea	rcx, 80[rsp]
	mov	QWORD PTR 104[rsp], r9
	mov	QWORD PTR 112[rsp], r10
	mov	QWORD PTR 80[rsp], rax
	mov	QWORD PTR 88[rsp], r13
	mov	QWORD PTR 96[rsp], rsi
	call	"P12"
	mov	rdx, QWORD PTR 104[rsp]
	mov	r11, QWORD PTR 112[rsp]
	mov	r9, QWORD PTR 80[rsp]
	mov	r10, QWORD PTR 88[rsp]
	mov	r12, QWORD PTR 96[rsp]
	xor	rdx, r13
	xor	r11, rsi
	cmp	QWORD PTR 256[rsp], 0
	je	.L89
	cmp	QWORD PTR 256[rsp], 15
	jbe	.L90
	mov	rcx, QWORD PTR 256[rsp]
	mov	rbx, QWORD PTR 248[rsp]
	mov	QWORD PTR 40[rsp], rsi
	mov	rdi, QWORD PTR 248[rsp]
	mov	QWORD PTR 48[rsp], r13
	shr	rcx, 4
	lea	rax, -1[rcx]
	sal	rcx, 4
	add	rbx, rcx
	mov	r13, rbx
	.p2align 4
	.p2align 3
.L91:
	xor	r8d, r8d
	xor	esi, esi
	.p2align 5
	.p2align 4
	.p2align 3
.L94:
	movzx	ebx, BYTE PTR [rdi+r8]
	lea	ecx, 0[0+r8*8]
	add	r8, 1
	sal	rbx, cl
	or	rsi, rbx
	cmp	r8, 8
	jne	.L94
	xor	r9, r11
	xor	r8d, r8d
	xor	ebp, ebp
	.p2align 5
	.p2align 4
	.p2align 3
.L95:
	movzx	ebx, BYTE PTR 8[rdi+r8]
	lea	ecx, 0[0+r8*8]
	add	r8, 1
	sal	rbx, cl
	or	rbp, rbx
	cmp	r8, 8
	jne	.L95
	xor	r10, rbp
	xor	rsi, r9
	xor	r12b, -76
	mov	rcx, r11
	mov	r9, r10
	mov	r8, r10
	xor	rcx, rdx
	not	r9
	xor	r8, r12
	and	r12, r9
	mov	r9, rdx
	not	r9
	xor	r12, rsi
	and	r9, r11
	mov	r11, rsi
	not	r11
	xor	r9, r8
	not	r8
	and	r11, r10
	and	r8, rdx
	xor	r11, rcx
	not	rcx
	xor	r8, r12
	and	rcx, rsi
	xor	r8, r10
	mov	r10, r9
	xor	r12, r11
	xor	rcx, rdx
	mov	rdx, r8
	not	r10
	mov	rsi, r12
	xor	rcx, r9
	mov	r9, r8
	rol	rdx, 3
	rol	r9, 25
	mov	rbx, rcx
	xor	rdx, r9
	ror	rbx, 10
	mov	r9, r10
	xor	rdx, r8
	mov	r8, rcx
	ror	r9
	ror	r8, 17
	xor	rbx, r8
	mov	r8, r11
	xor	rbx, rcx
	mov	rcx, r11
	ror	r8, 7
	rol	rcx, 23
	xor	r8, rcx
	mov	rcx, r10
	ror	rcx, 6
	xor	r8, r11
	mov	r11, rdx
	xor	r9, rcx
	not	r11
	mov	rcx, r12
	ror	rsi, 19
	xor	r9, r10
	ror	rcx, 28
	xor	r9b, -91
	xor	rsi, rcx
	mov	rcx, rbx
	and	r11, r9
	mov	r10, r9
	mov	r9, rbx
	xor	rsi, r12
	not	r9
	xor	r10, rdx
	xor	rsi, r8
	xor	rcx, r8
	and	r9, r8
	xor	r11, rsi
	mov	r8, rsi
	xor	r9, r10
	not	r10
	not	r8
	and	r10, rbx
	and	r8, rdx
	xor	r10, r11
	xor	r8, rcx
	xor	r10, rdx
	mov	rdx, rcx
	xor	r11, r8
	not	rdx
	mov	rbp, r10
	mov	rcx, r10
	rol	rcx, 25
	and	rdx, rsi
	rol	rbp, 3
	mov	rsi, r11
	xor	rdx, rbx
	xor	rbp, rcx
	xor	rdx, r9
	xor	rbp, r10
	not	r9
	mov	rbx, rdx
	mov	rcx, rdx
	ror	rcx, 17
	ror	rbx, 10
	xor	rbx, rcx
	mov	rcx, r8
	xor	rbx, rdx
	mov	rdx, r8
	ror	rdx, 7
	rol	rcx, 23
	xor	rdx, rcx
	mov	rcx, r9
	ror	rsi, 19
	xor	rdx, r8
	mov	r8, r9
	ror	rcx, 6
	ror	r8
	xor	r8, rcx
	mov	rcx, r11
	xor	r8, r9
	ror	rcx, 28
	mov	r9, rbp
	xor	r8b, -106
	xor	rsi, rcx
	not	r9
	mov	rcx, rbx
	xor	rsi, r11
	and	r9, r8
	mov	r11, r8
	mov	r8, rbx
	not	r8
	xor	r11, rbp
	xor	rsi, rdx
	xor	rcx, rdx
	and	r8, rdx
	xor	r9, rsi
	mov	r10, rsi
	mov	rdx, rcx
	xor	r8, r11
	not	r11
	not	r10
	not	rdx
	and	r11, rbx
	and	r10, rbp
	and	rdx, rsi
	xor	r11, r9
	xor	r10, rcx
	xor	rdx, rbx
	xor	r11, rbp
	xor	rdx, r8
	xor	r9, r10
	not	r8
	mov	rbp, r11
	mov	rcx, r11
	mov	rbx, rdx
	mov	rsi, r9
	rol	rcx, 25
	rol	rbp, 3
	xor	rbp, rcx
	mov	rcx, rdx
	xor	rbp, r11
	ror	rbx, 10
	ror	rcx, 17
	ror	rsi, 19
	xor	rbx, rcx
	mov	rcx, r10
	xor	rbx, rdx
	mov	rdx, r10
	rol	rcx, 23
	ror	rdx, 7
	xor	rdx, rcx
	mov	rcx, r8
	xor	rdx, r10
	mov	r10, r8
	ror	rcx, 6
	ror	r10
	xor	r10, rcx
	mov	rcx, r9
	xor	r10, r8
	mov	r8, rbp
	ror	rcx, 28
	xor	r10b, -121
	not	r8
	xor	rsi, rcx
	mov	rcx, rbx
	and	r8, r10
	mov	r11, r10
	mov	r10, rbx
	xor	rsi, r9
	not	r10
	xor	r11, rbp
	xor	rsi, rdx
	xor	rcx, rdx
	and	r10, rdx
	xor	r8, rsi
	mov	r9, rsi
	mov	rdx, rcx
	xor	r10, r11
	not	r11
	not	r9
	not	rdx
	and	r11, rbx
	and	r9, rbp
	and	rdx, rsi
	xor	r11, r8
	xor	r9, rcx
	xor	rdx, rbx
	xor	r11, rbp
	xor	r8, r9
	xor	rdx, r10
	not	r10
	mov	rbp, r11
	mov	rcx, r11
	mov	rbx, rdx
	mov	rsi, r8
	rol	rcx, 25
	rol	rbp, 3
	ror	rbx, 10
	xor	rbp, rcx
	mov	rcx, rdx
	ror	rsi, 19
	ror	rcx, 17
	xor	rbp, r11
	xor	rbx, rcx
	mov	rcx, r9
	xor	rbx, rdx
	mov	rdx, r9
	rol	rcx, 23
	ror	rdx, 7
	xor	rdx, rcx
	mov	rcx, r10
	xor	rdx, r9
	mov	r9, r10
	ror	rcx, 6
	ror	r9
	xor	r9, rcx
	mov	rcx, r8
	xor	r9, r10
	ror	rcx, 28
	mov	r10, rbp
	xor	r9, 120
	xor	rsi, rcx
	not	r10
	mov	rcx, rbx
	xor	rsi, r8
	and	r10, r9
	mov	r11, r9
	mov	r9, rbx
	xor	rsi, rdx
	not	r9
	xor	r11, rbp
	xor	rcx, rdx
	and	r9, rdx
	mov	r8, rsi
	xor	r10, rsi
	mov	rdx, rcx
	xor	r9, r11
	not	r8
	not	r11
	not	rdx
	and	r8, rbp
	and	r11, rbx
	xor	r8, rcx
	xor	r11, r10
	and	rdx, rsi
	xor	r11, rbp
	xor	rdx, rbx
	xor	r10, r8
	mov	rbp, r11
	mov	rcx, r11
	xor	rdx, r9
	not	r9
	rol	rcx, 25
	rol	rbp, 3
	mov	rbx, rdx
	mov	rsi, r10
	ror	rbx, 10
	xor	rbp, rcx
	mov	rcx, rdx
	ror	rsi, 19
	ror	rcx, 17
	xor	rbp, r11
	xor	rbx, rcx
	mov	rcx, r8
	xor	rbx, rdx
	mov	rdx, r8
	rol	rcx, 23
	ror	rdx, 7
	xor	rdx, rcx
	mov	rcx, r9
	xor	rdx, r8
	mov	r8, r9
	ror	rcx, 6
	ror	r8
	xor	r8, rcx
	mov	rcx, r10
	xor	r8, r9
	ror	rcx, 28
	mov	r9, rbp
	xor	r8, 105
	xor	rsi, rcx
	not	r9
	mov	rcx, rbx
	xor	rsi, r10
	and	r9, r8
	mov	r11, r8
	mov	r8, rbx
	xor	rsi, rdx
	not	r8
	xor	rcx, rdx
	xor	r11, rbp
	xor	r9, rsi
	and	r8, rdx
	mov	r10, rsi
	mov	rdx, rcx
	xor	r8, r11
	not	r11
	not	r10
	not	rdx
	and	r11, rbx
	and	r10, rbp
	and	rdx, rsi
	xor	r11, r9
	xor	r10, rcx
	xor	rdx, rbx
	xor	r11, rbp
	xor	rdx, r8
	not	r8
	xor	r9, r10
	mov	rbp, r11
	mov	rcx, r11
	mov	rbx, rdx
	mov	rsi, r9
	rol	rcx, 25
	rol	rbp, 3
	ror	rbx, 10
	xor	rbp, rcx
	mov	rcx, rdx
	ror	rsi, 19
	ror	rcx, 17
	xor	rbp, r11
	xor	rbx, rcx
	mov	rcx, r10
	xor	rbx, rdx
	mov	rdx, r10
	rol	rcx, 23
	ror	rdx, 7
	xor	rdx, rcx
	mov	rcx, r8
	xor	rdx, r10
	mov	r10, r8
	ror	rcx, 6
	ror	r10
	xor	r10, rcx
	mov	rcx, r9
	ror	rcx, 28
	xor	r10, r8
	mov	r8, rbp
	xor	rsi, rcx
	xor	r10, 90
	not	r8
	mov	rcx, rbx
	xor	rsi, r9
	mov	r11, r10
	xor	rsi, rdx
	and	r8, r10
	mov	r10, rbx
	xor	r11, rbp
	not	r10
	xor	rcx, rdx
	xor	r8, rsi
	mov	r9, rsi
	and	r10, rdx
	mov	rdx, rcx
	not	r9
	xor	r10, r11
	not	r11
	not	rdx
	and	r9, rbp
	and	r11, rbx
	and	rdx, rsi
	xor	r9, rcx
	xor	r11, r8
	xor	rdx, rbx
	xor	r8, r9
	xor	r11, rbp
	xor	rdx, r10
	mov	rbp, r9
	not	r10
	mov	rcx, r11
	mov	rbx, r11
	ror	rbp, 7
	mov	rsi, r8
	rol	rbx, 25
	rol	rcx, 3
	xor	rcx, rbx
	mov	rbx, rdx
	xor	rcx, r11
	mov	r11, rdx
	ror	rbx, 10
	ror	r11, 17
	xor	rbx, r11
	xor	rbx, rdx
	mov	rdx, r9
	rol	rdx, 23
	xor	rbp, rdx
	mov	rdx, r10
	xor	rbp, r9
	mov	r9, r10
	ror	rdx, 6
	ror	r9
	xor	r9, rdx
	mov	rdx, r8
	xor	r9, r10
	mov	r10, rcx
	xor	r9, 75
	ror	rdx, 28
	not	r10
	ror	rsi, 19
	and	r10, r9
	mov	r11, r9
	mov	r9, rbx
	xor	rsi, rdx
	not	r9
	xor	r11, rcx
	mov	rdx, rbx
	xor	rsi, r8
	and	r9, rbp
	xor	rdx, rbp
	xor	rsi, rbp
	xor	r9, r11
	not	r11
	mov	r8, rsi
	xor	r10, rsi
	and	r11, rbx
	not	r8
	xor	r11, r10
	and	r8, rcx
	xor	r11, rcx
	xor	r8, rdx
	not	rdx
	mov	rcx, rdx
	xor	r10, r8
	mov	rdx, r9
	and	rcx, rsi
	not	rdx
	xor	rcx, rbx
	mov	rbx, r10
	mov	r12, rdx
	ror	rbx, 28
	xor	rcx, r9
	mov	r9, r10
	ror	r12
	ror	r9, 19
	xor	r9, rbx
	mov	rbx, r11
	xor	r9, r10
	mov	r10, r11
	rol	rbx, 25
	rol	r10, 3
	xor	r10, rbx
	xor	r10, r11
	mov	r11, rdx
	ror	r11, 6
	xor	r12, r11
	mov	r11, rcx
	xor	r12, rdx
	mov	rdx, rcx
	ror	r11, 17
	add	rdi, 16
	ror	rdx, 10
	xor	rdx, r11
	mov	r11, r8
	xor	rdx, rcx
	mov	rcx, r8
	ror	r11, 7
	rol	rcx, 23
	xor	r11, rcx
	xor	r11, r8
	cmp	rdi, r13
	jne	.L91
	sal	rax, 4
	mov	rsi, QWORD PTR 40[rsp]
	mov	r13, QWORD PTR 48[rsp]
	mov	rdi, QWORD PTR 248[rsp]
	mov	rbx, QWORD PTR 256[rsp]
	lea	rax, 16[rdi+rax]
	and	ebx, 15
	mov	QWORD PTR 248[rsp], rax
	test	BYTE PTR 256[rsp], 8
	jne	.L92
	test	rbx, rbx
	je	.L102
	mov	ebp, ebx
.L93:
	mov	QWORD PTR 40[rsp], rdx
	mov	r8, QWORD PTR 248[rsp]
	xor	eax, eax
	xor	edi, edi
	.p2align 5
	.p2align 4
	.p2align 3
.L103:
	movzx	edx, BYTE PTR [r8+rax]
	lea	ecx, 0[0+rax*8]
	add	rax, 1
	sal	rdx, cl
	or	rdi, rdx
	cmp	rax, rbp
	jne	.L103
	mov	rdx, QWORD PTR 40[rsp]
	xor	r9, rdi
.L102:
	sal	ebx, 3
	btc	r9, rbx
.L101:
	lea	rcx, 80[rsp]
	mov	QWORD PTR 80[rsp], r9
	mov	QWORD PTR 88[rsp], r10
	mov	QWORD PTR 96[rsp], r12
	mov	QWORD PTR 104[rsp], rdx
	mov	QWORD PTR 112[rsp], r11
	call	"P8"
	mov	r9, QWORD PTR 80[rsp]
	mov	r10, QWORD PTR 88[rsp]
	mov	r12, QWORD PTR 96[rsp]
	mov	rdx, QWORD PTR 104[rsp]
	mov	r11, QWORD PTR 112[rsp]
.L89:
	btc	r11, 63
	cmp	QWORD PTR 32[rsp], 15
	jbe	.L104
	mov	rax, QWORD PTR 240[rsp]
	mov	QWORD PTR 48[rsp], rsi
	mov	rbp, r14
	mov	rdi, r15
	mov	QWORD PTR 56[rsp], r13
	sub	rax, 32
	mov	QWORD PTR 32[rsp], rax
	shr	rax, 4
	mov	QWORD PTR 40[rsp], rax
	add	rax, 1
	sal	rax, 4
	lea	r13, [r15+rax]
	.p2align 4
	.p2align 3
.L105:
	xor	eax, eax
	xor	ebx, ebx
	.p2align 5
	.p2align 4
	.p2align 3
.L106:
	movzx	r8d, BYTE PTR 0[rbp+rax]
	lea	ecx, 0[0+rax*8]
	add	rax, 1
	sal	r8, cl
	or	rbx, r8
	cmp	rax, 8
	jne	.L106
	xor	eax, eax
	xor	esi, esi
	.p2align 5
	.p2align 4
	.p2align 3
.L107:
	movzx	r8d, BYTE PTR 8[rbp+rax]
	lea	ecx, 0[0+rax*8]
	add	rax, 1
	sal	r8, cl
	or	rsi, r8
	cmp	rax, 8
	jne	.L107
	xor	r9, rbx
	xor	eax, eax
	.p2align 5
	.p2align 4
	.p2align 3
.L108:
	lea	ecx, 0[0+rax*8]
	mov	r8, r9
	shr	r8, cl
	mov	BYTE PTR [rdi+rax], r8b
	add	rax, 1
	cmp	rax, 8
	jne	.L108
	xor	r10, rsi
	xor	eax, eax
	.p2align 5
	.p2align 4
	.p2align 3
.L109:
	lea	ecx, 0[0+rax*8]
	mov	r9, r10
	shr	r9, cl
	mov	BYTE PTR 8[rdi+rax], r9b
	add	rax, 1
	cmp	rax, 8
	jne	.L109
	mov	r8, r12
	mov	r12, rsi
	mov	rcx, rsi
	xor	rbx, r11
	xor	r8b, -76
	not	r12
	mov	r9, rbx
	mov	rax, r11
	xor	rcx, r8
	and	r12, r8
	mov	r8, rdx
	not	r9
	not	r8
	xor	rax, rdx
	and	r9, rsi
	xor	r12, rbx
	and	r8, r11
	xor	r9, rax
	not	rax
	xor	r8, rcx
	not	rcx
	and	rax, rbx
	and	rcx, rdx
	xor	rax, rdx
	mov	rdx, r8
	xor	rcx, r12
	xor	rax, r8
	not	rdx
	xor	r12, r9
	xor	rcx, rsi
	mov	r11, rax
	mov	rsi, r12
	mov	rbx, rcx
	mov	r8, rcx
	ror	r11, 10
	rol	r8, 25
	rol	rbx, 3
	xor	rbx, r8
	mov	r8, rdx
	xor	rbx, rcx
	mov	rcx, rax
	ror	r8
	ror	rcx, 17
	mov	r10, rbx
	xor	r11, rcx
	mov	rcx, r9
	not	r10
	xor	r11, rax
	mov	rax, r9
	rol	rcx, 23
	ror	rax, 7
	xor	rax, rcx
	mov	rcx, rdx
	ror	rcx, 6
	xor	rax, r9
	xor	r8, rcx
	xor	r8, rdx
	mov	rdx, r12
	ror	rsi, 19
	xor	r8b, -91
	ror	rdx, 28
	and	r10, r8
	mov	r9, r8
	mov	r8, r11
	xor	rsi, rdx
	not	r8
	xor	r9, rbx
	xor	rsi, r12
	mov	rdx, r11
	and	r8, rax
	xor	rsi, rax
	xor	rdx, rax
	xor	r8, r9
	not	r9
	xor	r10, rsi
	mov	rcx, rsi
	and	r9, r11
	mov	rax, rdx
	not	rcx
	xor	r9, r10
	not	rax
	and	rcx, rbx
	xor	r9, rbx
	and	rax, rsi
	xor	rcx, rdx
	xor	rax, r11
	mov	rsi, r9
	mov	rdx, r9
	xor	r10, rcx
	rol	rdx, 25
	xor	rax, r8
	rol	rsi, 3
	not	r8
	xor	rsi, rdx
	mov	r11, rax
	mov	rdx, rax
	mov	rbx, r10
	ror	rdx, 17
	ror	r11, 10
	xor	rsi, r9
	xor	r11, rdx
	mov	rdx, rcx
	xor	r11, rax
	mov	rax, rcx
	rol	rdx, 23
	ror	rax, 7
	xor	rax, rdx
	mov	rdx, r8
	ror	rbx, 19
	xor	rax, rcx
	mov	rcx, r8
	ror	rdx, 6
	ror	rcx
	xor	rcx, rdx
	mov	rdx, r10
	xor	rcx, r8
	ror	rdx, 28
	mov	r8, rsi
	xor	cl, -106
	xor	rbx, rdx
	not	r8
	mov	rdx, r11
	xor	rbx, r10
	and	r8, rcx
	mov	r10, rcx
	mov	rcx, r11
	not	rcx
	xor	r10, rsi
	xor	rbx, rax
	xor	rdx, rax
	and	rcx, rax
	xor	r8, rbx
	mov	r9, rbx
	mov	rax, rdx
	xor	rcx, r10
	not	r10
	not	r9
	not	rax
	and	r10, r11
	and	r9, rsi
	and	rax, rbx
	xor	r10, r8
	xor	r9, rdx
	xor	rax, r11
	xor	r10, rsi
	xor	rax, rcx
	xor	r8, r9
	not	rcx
	mov	rsi, r10
	mov	rdx, r10
	mov	r11, rax
	mov	rbx, r8
	rol	rdx, 25
	rol	rsi, 3
	xor	rsi, rdx
	mov	rdx, rax
	ror	r11, 10
	xor	rsi, r10
	ror	rdx, 17
	xor	r11, rdx
	mov	rdx, r9
	ror	rbx, 19
	xor	r11, rax
	mov	rax, r9
	rol	rdx, 23
	ror	rax, 7
	xor	rax, rdx
	mov	rdx, rcx
	xor	rax, r9
	mov	r9, rcx
	ror	rdx, 6
	ror	r9
	xor	r9, rdx
	mov	rdx, r8
	xor	r9, rcx
	mov	rcx, rsi
	ror	rdx, 28
	xor	r9b, -121
	not	rcx
	xor	rbx, rdx
	mov	rdx, r11
	and	rcx, r9
	mov	r10, r9
	mov	r9, r11
	xor	rbx, r8
	not	r9
	xor	r10, rsi
	xor	rbx, rax
	xor	rdx, rax
	and	r9, rax
	xor	rcx, rbx
	mov	r8, rbx
	mov	rax, rdx
	xor	r9, r10
	not	r10
	not	r8
	not	rax
	and	r10, r11
	and	r8, rsi
	and	rax, rbx
	xor	r10, rcx
	xor	r8, rdx
	xor	rax, r11
	xor	r10, rsi
	xor	rcx, r8
	xor	rax, r9
	not	r9
	mov	rsi, r10
	mov	rdx, r10
	mov	r11, rax
	mov	rbx, rcx
	rol	rsi, 3
	rol	rdx, 25
	ror	r11, 10
	xor	rsi, rdx
	mov	rdx, rax
	ror	rbx, 19
	ror	rdx, 17
	xor	rsi, r10
	xor	r11, rdx
	mov	rdx, r8
	xor	r11, rax
	mov	rax, r8
	rol	rdx, 23
	ror	rax, 7
	xor	rax, rdx
	mov	rdx, r9
	xor	rax, r8
	mov	r8, r9
	ror	rdx, 6
	ror	r8
	xor	r8, rdx
	mov	rdx, rcx
	xor	r8, r9
	mov	r9, rsi
	ror	rdx, 28
	xor	r8, 120
	not	r9
	xor	rbx, rdx
	mov	rdx, r11
	and	r9, r8
	mov	r10, r8
	mov	r8, r11
	xor	rbx, rcx
	not	r8
	xor	rbx, rax
	xor	r10, rsi
	xor	rdx, rax
	and	r8, rax
	mov	rcx, rbx
	xor	r9, rbx
	mov	rax, rdx
	xor	r8, r10
	not	r10
	not	rcx
	not	rax
	and	r10, r11
	and	rcx, rsi
	xor	r10, r9
	xor	rcx, rdx
	xor	r10, rsi
	and	rax, rbx
	xor	r9, rcx
	xor	rax, r11
	mov	rsi, r10
	mov	rdx, r10
	mov	rbx, r9
	rol	rdx, 25
	xor	rax, r8
	rol	rsi, 3
	not	r8
	xor	rsi, rdx
	mov	r11, rax
	mov	rdx, rax
	ror	rbx, 19
	ror	rdx, 17
	ror	r11, 10
	xor	rsi, r10
	xor	r11, rdx
	mov	rdx, rcx
	xor	r11, rax
	mov	rax, rcx
	rol	rdx, 23
	ror	rax, 7
	xor	rax, rdx
	mov	rdx, r8
	xor	rax, rcx
	mov	rcx, r8
	ror	rdx, 6
	ror	rcx
	xor	rcx, rdx
	mov	rdx, r9
	xor	rcx, r8
	mov	r8, rsi
	ror	rdx, 28
	xor	rcx, 105
	not	r8
	xor	rbx, rdx
	mov	rdx, r11
	and	r8, rcx
	mov	r10, rcx
	mov	rcx, r11
	xor	rbx, r9
	not	rcx
	xor	rbx, rax
	xor	r10, rsi
	xor	rdx, rax
	and	rcx, rax
	xor	r8, rbx
	mov	r9, rbx
	mov	rax, rdx
	xor	rcx, r10
	not	r10
	not	r9
	not	rax
	and	r10, r11
	and	r9, rsi
	and	rax, rbx
	xor	r10, r8
	xor	r9, rdx
	xor	rax, r11
	xor	r10, rsi
	xor	rax, rcx
	not	rcx
	xor	r8, r9
	mov	rsi, r10
	mov	rdx, r10
	mov	r11, rax
	mov	rbx, r8
	rol	rdx, 25
	rol	rsi, 3
	ror	r11, 10
	xor	rsi, rdx
	mov	rdx, rax
	ror	rbx, 19
	ror	rdx, 17
	xor	rsi, r10
	mov	r10, rcx
	xor	r11, rdx
	mov	rdx, r9
	ror	r10
	xor	r11, rax
	mov	rax, r9
	rol	rdx, 23
	ror	rax, 7
	xor	rax, rdx
	mov	rdx, rcx
	ror	rdx, 6
	xor	rax, r9
	xor	r10, rdx
	mov	rdx, r8
	ror	rdx, 28
	xor	r10, rcx
	mov	rcx, rsi
	xor	rbx, rdx
	xor	r10, 90
	mov	rdx, r11
	not	rcx
	xor	rbx, r8
	mov	r9, r10
	xor	rbx, rax
	xor	rdx, rax
	and	rcx, r10
	mov	r10, r11
	not	r10
	xor	r9, rsi
	xor	rcx, rbx
	mov	r8, rbx
	and	r10, rax
	mov	rax, rdx
	not	r8
	xor	r10, r9
	not	r9
	not	rax
	and	r8, rsi
	and	r9, r11
	and	rax, rbx
	xor	r8, rdx
	xor	r9, rcx
	xor	rax, r11
	xor	rcx, r8
	xor	r9, rsi
	xor	rax, r10
	not	r10
	mov	rbx, rcx
	mov	rsi, r9
	mov	rdx, r9
	mov	r11, rax
	rol	rdx, 25
	rol	rsi, 3
	xor	rsi, rdx
	mov	rdx, rax
	ror	r11, 10
	ror	rdx, 17
	xor	rsi, r9
	mov	r9, r10
	xor	r11, rdx
	mov	rdx, r8
	ror	r9
	xor	r11, rax
	mov	rax, r8
	rol	rdx, 23
	ror	rax, 7
	xor	rax, rdx
	mov	rdx, r10
	ror	rdx, 6
	xor	rax, r8
	xor	r9, rdx
	mov	rdx, rcx
	xor	r9, r10
	mov	r10, rsi
	xor	r9, 75
	ror	rbx, 19
	not	r10
	ror	rdx, 28
	and	r10, r9
	mov	r8, r9
	mov	r9, r11
	xor	rbx, rdx
	mov	rdx, r11
	not	r9
	xor	r8, rsi
	xor	rbx, rcx
	xor	rdx, rax
	and	r9, rax
	xor	rbx, rax
	mov	rax, rdx
	xor	r9, r8
	not	r8
	mov	rcx, rbx
	not	rax
	xor	r10, rbx
	and	r8, r11
	not	rcx
	and	rax, rbx
	xor	r8, r10
	and	rcx, rsi
	xor	rax, r11
	xor	r8, rsi
	xor	rcx, rdx
	xor	rax, r9
	mov	rdx, r9
	xor	r10, rcx
	not	rdx
	mov	r9, r10
	mov	r11, r10
	mov	r12, rdx
	ror	r11, 28
	ror	r9, 19
	xor	r9, r11
	mov	r11, r8
	ror	r12
	xor	r9, r10
	mov	r10, r8
	rol	r11, 25
	rol	r10, 3
	xor	r10, r11
	mov	r11, rcx
	xor	r10, r8
	mov	r8, rdx
	ror	r8, 6
	xor	r12, r8
	mov	r8, rax
	xor	r12, rdx
	mov	rdx, rax
	ror	rdx, 10
	ror	r8, 17
	add	rdi, 16
	add	rbp, 16
	xor	rdx, r8
	ror	r11, 7
	xor	rdx, rax
	mov	rax, rcx
	rol	rax, 23
	xor	r11, rax
	xor	r11, rcx
	cmp	rdi, r13
	jne	.L105
	mov	rax, QWORD PTR 40[rsp]
	mov	rdi, QWORD PTR 32[rsp]
	lea	rcx, 16[r15]
	add	r14, 16
	mov	rsi, QWORD PTR 48[rsp]
	mov	r13, QWORD PTR 56[rsp]
	neg	rax
	sal	rax, 4
	add	rdi, rax
	sub	rcx, rax
	sub	r14, rax
	mov	QWORD PTR 32[rsp], rdi
	mov	r15, rcx
.L104:
	cmp	QWORD PTR 32[rsp], 7
	ja	.L165
	xor	edi, edi
	cmp	QWORD PTR 32[rsp], 0
	je	.L119
	mov	ebx, DWORD PTR 32[rsp]
	xor	eax, eax
	xor	r8d, r8d
	.p2align 5
	.p2align 4
	.p2align 3
.L120:
	movzx	edi, BYTE PTR [r14+rax]
	lea	ecx, 0[0+rax*8]
	add	rax, 1
	sal	rdi, cl
	or	r8, rdi
	cmp	ebx, eax
	jg	.L120
	mov	rdi, r8
	xor	eax, eax
	xor	rdi, r9
	.p2align 5
	.p2align 4
	.p2align 3
.L121:
	lea	ecx, 0[0+rax*8]
	mov	rbp, rdi
	shr	rbp, cl
	mov	BYTE PTR [r15+rax], bpl
	add	rax, 1
	cmp	ebx, eax
	jg	.L121
	mov	eax, DWORD PTR 32[rsp]
	xor	ecx, ecx
	lea	edi, 0[0+rax*8]
	.p2align 5
	.p2align 4
	.p2align 3
.L122:
	mov	eax, 255
	sal	rax, cl
	add	ecx, 8
	not	rax
	and	r9, rax
	cmp	ecx, edi
	jne	.L122
	or	r9, r8
.L119:
	mov	rbx, r9
	btc	rbx, rdi
.L118:
	xor	rdx, rsi
	xor	r12, r13
	lea	rcx, 80[rsp]
	mov	QWORD PTR 80[rsp], rbx
	mov	QWORD PTR 88[rsp], r10
	mov	QWORD PTR 96[rsp], r12
	mov	QWORD PTR 104[rsp], rdx
	mov	QWORD PTR 112[rsp], r11
	call	"P12"
	xor	r13, QWORD PTR 104[rsp]
	xor	rsi, QWORD PTR 112[rsp]
	xor	ecx, ecx
	lea	rax, 64[rsp]
	.p2align 5
	.p2align 4
	.p2align 3
.L123:
	mov	rdx, r13
	add	rax, 1
	shr	rdx, cl
	add	ecx, 8
	mov	BYTE PTR -1[rax], dl
	cmp	ecx, 64
	jne	.L123
	lea	rax, 72[rsp]
	xor	ecx, ecx
	.p2align 5
	.p2align 4
	.p2align 3
.L124:
	mov	rdx, rsi
	add	rax, 1
	shr	rdx, cl
	add	ecx, 8
	mov	BYTE PTR -1[rax], dl
	cmp	ecx, 64
	jne	.L124
	mov	rax, QWORD PTR 32[rsp]
	pxor	xmm3, xmm3
	movdqu	xmm2, XMMWORD PTR [r14+rax]
	pxor	xmm2, XMMWORD PTR 64[rsp]
	movdqa	xmm1, xmm2
	punpckhbw	xmm2, xmm3
	punpcklbw	xmm1, xmm3
	movdqa	xmm4, xmm1
	movdqa	xmm0, xmm1
	movdqa	xmm1, xmm2
	punpckhwd	xmm1, xmm3
	punpckhwd	xmm4, xmm3
	punpcklwd	xmm0, xmm3
	punpcklwd	xmm2, xmm3
	por	xmm0, xmm4
	por	xmm2, xmm1
	por	xmm0, xmm2
	movdqa	xmm1, xmm0
	psrldq	xmm1, 8
	por	xmm0, xmm1
	movdqa	xmm1, xmm0
	psrldq	xmm1, 4
	por	xmm0, xmm1
	movd	eax, xmm0
	sub	eax, 1
	sar	eax, 8
	and	eax, 1
	sub	eax, 1
.L83:
	add	rsp, 136
	pop	rbx
	pop	rsi
	pop	rdi
	pop	rbp
	pop	r12
	pop	r13
	pop	r14
	pop	r15
	ret
.L165:
	xor	eax, eax
	xor	ebx, ebx
	.p2align 5
	.p2align 4
	.p2align 3
.L111:
	movzx	r8d, BYTE PTR [r14+rax]
	lea	ecx, 0[0+rax*8]
	add	rax, 1
	sal	r8, cl
	or	rbx, r8
	cmp	rax, 8
	jne	.L111
	mov	r8d, DWORD PTR 32[rsp]
	sub	r8d, 8
	je	.L128
	xor	eax, eax
	xor	edi, edi
	.p2align 5
	.p2align 4
	.p2align 3
.L113:
	movzx	ebp, BYTE PTR 8[r14+rax]
	lea	ecx, 0[0+rax*8]
	add	rax, 1
	sal	rbp, cl
	or	rdi, rbp
	cmp	r8d, eax
	jg	.L113
	mov	rbp, rdi
	xor	rbp, r10
.L112:
	mov	QWORD PTR 40[rsp], rdx
	xor	r9, rbx
	xor	eax, eax
	.p2align 5
	.p2align 4
	.p2align 3
.L114:
	lea	ecx, 0[0+rax*8]
	mov	rdx, r9
	shr	rdx, cl
	mov	BYTE PTR [r15+rax], dl
	add	rax, 1
	cmp	rax, 8
	jne	.L114
	mov	rdx, QWORD PTR 40[rsp]
	test	r8d, r8d
	je	.L115
	xor	eax, eax
	.p2align 5
	.p2align 4
	.p2align 3
.L116:
	lea	ecx, 0[0+rax*8]
	mov	r9, rbp
	shr	r9, cl
	mov	BYTE PTR 8[r15+rax], r9b
	add	rax, 1
	cmp	r8d, eax
	jg	.L116
	sal	r8d, 3
	xor	ecx, ecx
	.p2align 5
	.p2align 4
	.p2align 3
.L117:
	mov	eax, 255
	sal	rax, cl
	add	ecx, 8
	not	rax
	and	r10, rax
	cmp	ecx, r8d
	jne	.L117
.L115:
	mov	rax, QWORD PTR 32[rsp]
	or	rdi, r10
	lea	eax, -64[0+rax*8]
	btc	rdi, rax
	mov	r10, rdi
	jmp	.L118
.L90:
	cmp	QWORD PTR 256[rsp], 7
	jbe	.L166
	mov	rbx, QWORD PTR 256[rsp]
.L92:
	mov	rbp, QWORD PTR 248[rsp]
	xor	eax, eax
	xor	edi, edi
	.p2align 5
	.p2align 4
	.p2align 3
.L98:
	movzx	r8d, BYTE PTR 0[rbp+rax]
	lea	ecx, 0[0+rax*8]
	add	rax, 1
	sal	r8, cl
	or	rdi, r8
	cmp	rax, 8
	jne	.L98
	mov	ebp, ebx
	xor	r9, rdi
	sub	ebp, 8
	je	.L127
	mov	QWORD PTR 40[rsp], rdx
	mov	r8, QWORD PTR 248[rsp]
	xor	eax, eax
	xor	edi, edi
	.p2align 5
	.p2align 4
	.p2align 3
.L100:
	movzx	edx, BYTE PTR 8[r8+rax]
	lea	ecx, 0[0+rax*8]
	add	rax, 1
	sal	rdx, cl
	or	rdi, rdx
	cmp	ebp, eax
	jg	.L100
	mov	rdx, QWORD PTR 40[rsp]
.L99:
	lea	eax, -64[0+rbx*8]
	btc	r10, rax
	xor	r10, rdi
	jmp	.L101
.L128:
	mov	rbp, r10
	xor	edi, edi
	jmp	.L112
.L166:
	mov	ebp, DWORD PTR 256[rsp]
	mov	rbx, QWORD PTR 256[rsp]
	jmp	.L93
.L127:
	xor	edi, edi
	jmp	.L99
.L125:
	mov	eax, -1
	jmp	.L83
	.seh_endproc
	.ident	"GCC: (MinGW-W64 x86_64-ucrt-posix-seh, built by Brecht Sanders, r1) 16.2.0"
