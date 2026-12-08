	.file	"ref.c"
	.intel_syntax noprefix
	.text
	.p2align 4
	.def	"fill_block";	.scl	3;	.type	32;	.endef
	.seh_proc	"fill_block"
"fill_block":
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
	sub	rsp, 2136
	.seh_stackalloc	2136
	.seh_endprologue
	mov	rdi, rcx
	lea	rcx, 80[rsp]
	mov	esi, r9d
	mov	rbx, r8
	call	"cf_argon2_copy_block"
	mov	rdx, rdi
	lea	rcx, 80[rsp]
	call	"cf_argon2_xor_block"
	lea	rdx, 80[rsp]
	lea	rcx, 1104[rsp]
	call	"cf_argon2_copy_block"
	test	esi, esi
	jne	.L11
.L2:
	lea	r13, 80[rsp]
	mov	QWORD PTR 2224[rsp], rbx
	mov	QWORD PTR 72[rsp], r13
	mov	r14, r13
	.p2align 4
	.p2align 3
.L3:
	mov	rax, QWORD PTR 32[r14]
	mov	rdx, QWORD PTR [r14]
	mov	r8d, eax
	mov	ecx, edx
	add	rdx, rax
	imul	rcx, r8
	mov	r8, QWORD PTR 96[r14]
	lea	rcx, [rdx+rcx*2]
	mov	rdx, QWORD PTR 64[r14]
	xor	r8, rcx
	mov	r9d, edx
	mov	r10, r8
	shr	r8, 32
	imul	r8, r9
	rol	r10, 32
	add	rdx, r10
	lea	rdx, [rdx+r8*2]
	mov	r8d, ecx
	xor	rax, rdx
	ror	rax, 24
	mov	r9d, eax
	add	rcx, rax
	imul	r8, r9
	mov	r9, QWORD PTR 104[r14]
	lea	r12, [rcx+r8*2]
	mov	ecx, edx
	xor	r10, r12
	ror	r10, 16
	mov	r8d, r10d
	add	rdx, r10
	imul	rcx, r8
	lea	rdi, [rdx+rcx*2]
	mov	rdx, QWORD PTR 40[r14]
	xor	rax, rdi
	mov	QWORD PTR 56[rsp], rdi
	mov	rdi, QWORD PTR 88[r14]
	rol	rax
	mov	r8d, edx
	mov	QWORD PTR 64[rsp], rax
	mov	rax, QWORD PTR 8[r14]
	mov	ecx, eax
	add	rax, rdx
	imul	rcx, r8
	lea	rcx, [rax+rcx*2]
	mov	rax, QWORD PTR 72[r14]
	xor	r9, rcx
	mov	r11d, eax
	mov	r8, r9
	shr	r9, 32
	imul	r9, r11
	rol	r8, 32
	add	rax, r8
	lea	rax, [rax+r9*2]
	mov	r9d, ecx
	xor	rdx, rax
	ror	rdx, 24
	mov	r11d, edx
	add	rcx, rdx
	imul	r9, r11
	mov	r11, QWORD PTR 80[r14]
	lea	rbp, [rcx+r9*2]
	mov	ecx, eax
	xor	r8, rbp
	ror	r8, 16
	mov	rbx, r8
	mov	r8d, r8d
	imul	rcx, r8
	add	rax, rbx
	mov	r8, QWORD PTR 48[r14]
	mov	QWORD PTR 48[rsp], rbx
	mov	ebx, r11d
	mov	r9d, r8d
	lea	rcx, [rax+rcx*2]
	mov	rax, QWORD PTR 16[r14]
	xor	rdx, rcx
	mov	QWORD PTR 40[rsp], rcx
	mov	ecx, eax
	add	rax, r8
	rol	rdx
	imul	rcx, r9
	lea	rcx, [rax+rcx*2]
	mov	rax, QWORD PTR 112[r14]
	xor	rax, rcx
	mov	r9, rax
	shr	rax, 32
	imul	rax, rbx
	rol	r9, 32
	mov	ebx, ecx
	add	r11, r9
	lea	rax, [r11+rax*2]
	xor	r8, rax
	ror	r8, 24
	mov	r11d, r8d
	add	rcx, r8
	imul	r11, rbx
	lea	rsi, [rcx+r11*2]
	mov	r11d, eax
	xor	r9, rsi
	ror	r9, 16
	mov	ecx, r9d
	add	rax, r9
	imul	rcx, r11
	lea	r13, [rax+rcx*2]
	mov	rax, QWORD PTR 56[r14]
	mov	rcx, QWORD PTR 24[r14]
	xor	r8, r13
	mov	ebx, ecx
	mov	r11d, eax
	add	rcx, rax
	rol	r8
	imul	r11, rbx
	lea	rbx, [rcx+r11*2]
	mov	r11, QWORD PTR 120[r14]
	xor	r11, rbx
	mov	r15, r11
	shr	r11, 32
	rol	r15, 32
	mov	rcx, r15
	mov	r15d, edi
	imul	r11, r15
	add	rdi, rcx
	lea	r11, [rdi+r11*2]
	mov	edi, ebx
	xor	rax, r11
	ror	rax, 24
	mov	r15d, eax
	add	rbx, rax
	imul	rdi, r15
	lea	rbx, [rbx+rdi*2]
	mov	edi, r11d
	xor	rcx, rbx
	ror	rcx, 16
	mov	r15d, ecx
	imul	rdi, r15
	add	r11, rcx
	mov	r15d, edx
	lea	rdi, [r11+rdi*2]
	mov	r11d, r12d
	add	r12, rdx
	imul	r11, r15
	mov	r15d, r13d
	xor	rax, rdi
	rol	rax
	lea	r12, [r12+r11*2]
	xor	rcx, r12
	mov	r11, rcx
	shr	rcx, 32
	imul	r15, rcx
	rol	r11, 32
	add	r13, r11
	lea	rcx, 0[r13+r15*2]
	mov	r13d, r12d
	xor	rdx, rcx
	ror	rdx, 24
	mov	r15d, edx
	add	r12, rdx
	imul	r13, r15
	lea	r12, [r12+r13*2]
	mov	r13d, ecx
	xor	r11, r12
	mov	QWORD PTR [r14], r12
	ror	r11, 16
	mov	r12d, r11d
	add	rcx, r11
	mov	QWORD PTR 120[r14], r11
	mov	r11d, edi
	imul	r12, r13
	lea	rcx, [rcx+r12*2]
	xor	rdx, rcx
	mov	QWORD PTR 80[r14], rcx
	mov	ecx, r8d
	rol	rdx
	mov	QWORD PTR 40[r14], rdx
	mov	edx, ebp
	add	rbp, r8
	imul	rdx, rcx
	lea	rcx, 0[rbp+rdx*2]
	xor	r10, rcx
	mov	rdx, r10
	shr	r10, 32
	imul	r11, r10
	rol	rdx, 32
	add	rdi, rdx
	lea	r10, [rdi+r11*2]
	mov	r11d, ecx
	xor	r8, r10
	ror	r8, 24
	mov	edi, r8d
	add	rcx, r8
	imul	r11, rdi
	mov	rdi, QWORD PTR 56[rsp]
	lea	rcx, [rcx+r11*2]
	xor	rdx, rcx
	mov	QWORD PTR 8[r14], rcx
	mov	ecx, r10d
	ror	rdx, 16
	mov	r11d, edx
	mov	QWORD PTR 96[r14], rdx
	add	rdx, r10
	mov	r10d, edi
	imul	rcx, r11
	lea	rdx, [rdx+rcx*2]
	mov	ecx, esi
	add	rsi, rax
	mov	QWORD PTR 88[r14], rdx
	xor	rdx, r8
	rol	rdx
	mov	QWORD PTR 48[r14], rdx
	mov	edx, eax
	imul	rdx, rcx
	lea	rcx, [rsi+rdx*2]
	mov	rdx, QWORD PTR 48[rsp]
	mov	r11d, ecx
	xor	rdx, rcx
	mov	r8, rdx
	shr	rdx, 32
	imul	rdx, r10
	rol	r8, 32
	lea	r10, [r8+rdi]
	lea	r10, [r10+rdx*2]
	xor	rax, r10
	ror	rax, 24
	mov	edx, eax
	add	rcx, rax
	imul	rdx, r11
	lea	rdx, [rcx+rdx*2]
	mov	QWORD PTR 16[r14], rdx
	xor	rdx, r8
	mov	r8d, r10d
	ror	rdx, 16
	mov	ecx, edx
	add	r10, rdx
	mov	QWORD PTR 104[r14], rdx
	imul	rcx, r8
	lea	rdx, [r10+rcx*2]
	mov	QWORD PTR 64[r14], rdx
	xor	rax, rdx
	mov	rsi, QWORD PTR 64[rsp]
	mov	edx, ebx
	rol	rax
	mov	QWORD PTR 56[r14], rax
	mov	eax, esi
	add	rbx, rsi
	imul	rax, rdx
	lea	rcx, [rbx+rax*2]
	mov	rbx, QWORD PTR 40[rsp]
	xor	r9, rcx
	mov	r10d, ecx
	mov	rdx, r9
	mov	eax, ebx
	shr	r9, 32
	imul	r9, rax
	rol	rdx, 32
	lea	rax, [rdx+rbx]
	lea	r8, [rax+r9*2]
	mov	rax, rsi
	xor	rax, r8
	ror	rax, 24
	mov	r9d, eax
	add	rcx, rax
	imul	r9, r10
	lea	rcx, [rcx+r9*2]
	mov	r9d, r8d
	xor	rdx, rcx
	mov	QWORD PTR 24[r14], rcx
	sub	r14, -128
	ror	rdx, 16
	mov	ecx, edx
	mov	QWORD PTR -16[r14], rdx
	add	rdx, r8
	imul	rcx, r9
	lea	rdx, [rdx+rcx*2]
	xor	rax, rdx
	mov	QWORD PTR -56[r14], rdx
	rol	rax
	mov	QWORD PTR -96[r14], rax
	lea	rax, 1104[rsp]
	cmp	rax, r14
	jne	.L3
	lea	rax, 208[rsp]
	mov	r13, QWORD PTR 72[rsp]
	mov	QWORD PTR 72[rsp], rax
	.p2align 4
	.p2align 3
.L4:
	mov	rax, QWORD PTR 256[r13]
	mov	rdx, QWORD PTR 0[r13]
	mov	r8d, eax
	mov	ecx, edx
	add	rdx, rax
	imul	rcx, r8
	mov	r8, QWORD PTR 768[r13]
	lea	rcx, [rdx+rcx*2]
	mov	rdx, QWORD PTR 512[r13]
	xor	r8, rcx
	mov	r10d, edx
	mov	r9, r8
	shr	r8, 32
	imul	r8, r10
	rol	r9, 32
	add	rdx, r9
	lea	rdx, [rdx+r8*2]
	mov	r8d, ecx
	xor	rax, rdx
	ror	rax, 24
	mov	r10d, eax
	add	rcx, rax
	imul	r8, r10
	mov	r10, QWORD PTR 776[r13]
	lea	rbp, [rcx+r8*2]
	mov	ecx, edx
	xor	r9, rbp
	ror	r9, 16
	mov	r8d, r9d
	add	rdx, r9
	imul	rcx, r8
	mov	r8, QWORD PTR 264[r13]
	lea	rsi, [rdx+rcx*2]
	mov	ecx, r8d
	xor	rax, rsi
	mov	QWORD PTR 56[rsp], rsi
	rol	rax
	mov	QWORD PTR 64[rsp], rax
	mov	rax, QWORD PTR 8[r13]
	mov	edx, eax
	add	rax, r8
	imul	rdx, rcx
	lea	rdx, [rax+rdx*2]
	mov	rax, QWORD PTR 520[r13]
	xor	r10, rdx
	mov	r11d, eax
	mov	rcx, r10
	shr	r10, 32
	imul	r10, r11
	rol	rcx, 32
	add	rax, rcx
	lea	rax, [rax+r10*2]
	mov	r10d, edx
	xor	r8, rax
	ror	r8, 24
	mov	r11d, r8d
	add	rdx, r8
	imul	r10, r11
	mov	r11, QWORD PTR 640[r13]
	lea	rdi, [rdx+r10*2]
	mov	edx, eax
	xor	rcx, rdi
	ror	rcx, 16
	mov	rbx, rcx
	mov	ecx, ecx
	imul	rdx, rcx
	add	rax, rbx
	mov	QWORD PTR 48[rsp], rbx
	mov	ebx, r11d
	lea	rcx, [rax+rdx*2]
	mov	rax, QWORD PTR 128[r13]
	xor	r8, rcx
	mov	QWORD PTR 40[rsp], rcx
	mov	rcx, QWORD PTR 384[r13]
	mov	edx, eax
	rol	r8
	mov	r10d, ecx
	add	rax, rcx
	imul	rdx, r10
	lea	rdx, [rax+rdx*2]
	mov	rax, QWORD PTR 896[r13]
	xor	rax, rdx
	mov	r10, rax
	shr	rax, 32
	imul	rax, rbx
	rol	r10, 32
	mov	ebx, edx
	add	r11, r10
	lea	rax, [r11+rax*2]
	xor	rcx, rax
	ror	rcx, 24
	mov	r11d, ecx
	add	rdx, rcx
	imul	r11, rbx
	lea	rbx, [rdx+r11*2]
	mov	r11d, eax
	xor	r10, rbx
	ror	r10, 16
	mov	edx, r10d
	add	rax, r10
	imul	rdx, r11
	lea	r12, [rax+rdx*2]
	mov	rax, QWORD PTR 392[r13]
	mov	rdx, QWORD PTR 136[r13]
	xor	rcx, r12
	mov	esi, edx
	mov	r11d, eax
	add	rdx, rax
	rol	rcx
	imul	r11, rsi
	mov	rsi, QWORD PTR 648[r13]
	mov	r15d, esi
	lea	r14, [rdx+r11*2]
	mov	r11, QWORD PTR 904[r13]
	xor	r11, r14
	mov	rdx, r11
	shr	r11, 32
	imul	r11, r15
	rol	rdx, 32
	mov	r15d, r14d
	add	rsi, rdx
	lea	rsi, [rsi+r11*2]
	xor	rax, rsi
	ror	rax, 24
	mov	r11d, eax
	add	r14, rax
	imul	r11, r15
	mov	r15d, esi
	lea	r11, [r14+r11*2]
	xor	rdx, r11
	ror	rdx, 16
	mov	r14d, edx
	imul	r14, r15
	add	rsi, rdx
	mov	r15d, ebp
	add	rbp, r8
	lea	rsi, [rsi+r14*2]
	mov	r14d, r8d
	imul	r14, r15
	mov	r15d, r12d
	xor	rax, rsi
	rol	rax
	lea	rbp, 0[rbp+r14*2]
	xor	rdx, rbp
	mov	r14, rdx
	shr	rdx, 32
	imul	rdx, r15
	rol	r14, 32
	mov	r15d, ebp
	add	r12, r14
	lea	rdx, [r12+rdx*2]
	xor	r8, rdx
	ror	r8, 24
	mov	r12d, r8d
	add	rbp, r8
	imul	r12, r15
	lea	rbp, 0[rbp+r12*2]
	mov	r12d, edx
	mov	QWORD PTR 0[r13], rbp
	xor	rbp, r14
	ror	rbp, 16
	mov	r14d, ebp
	mov	QWORD PTR 904[r13], rbp
	add	rbp, rdx
	imul	r12, r14
	lea	rdx, 0[rbp+r12*2]
	mov	QWORD PTR 640[r13], rdx
	xor	rdx, r8
	mov	r8d, edi
	add	rdi, rcx
	rol	rdx
	mov	QWORD PTR 264[r13], rdx
	mov	edx, ecx
	imul	rdx, r8
	lea	rdx, [rdi+rdx*2]
	mov	edi, esi
	xor	r9, rdx
	mov	r8, r9
	shr	r9, 32
	imul	r9, rdi
	rol	r8, 32
	mov	edi, edx
	add	rsi, r8
	lea	r9, [rsi+r9*2]
	xor	rcx, r9
	ror	rcx, 24
	mov	esi, ecx
	add	rdx, rcx
	imul	rsi, rdi
	lea	rdx, [rdx+rsi*2]
	mov	esi, r9d
	mov	QWORD PTR 8[r13], rdx
	xor	rdx, r8
	ror	rdx, 16
	mov	r8d, edx
	mov	QWORD PTR 768[r13], rdx
	add	rdx, r9
	imul	r8, rsi
	mov	rsi, QWORD PTR 56[rsp]
	mov	r9d, esi
	lea	rdx, [rdx+r8*2]
	mov	QWORD PTR 648[r13], rdx
	xor	rdx, rcx
	mov	ecx, eax
	rol	rdx
	mov	QWORD PTR 384[r13], rdx
	mov	edx, ebx
	add	rbx, rax
	imul	rdx, rcx
	lea	rcx, [rbx+rdx*2]
	mov	rbx, QWORD PTR 48[rsp]
	xor	rbx, rcx
	mov	rdx, rbx
	mov	r8, rbx
	shr	rdx, 32
	rol	r8, 32
	imul	r9, rdx
	lea	rdx, [r8+rsi]
	lea	r9, [rdx+r9*2]
	mov	edx, ecx
	xor	rax, r9
	ror	rax, 24
	mov	ebx, eax
	add	rcx, rax
	imul	rdx, rbx
	lea	rdx, [rcx+rdx*2]
	mov	ecx, r9d
	mov	QWORD PTR 128[r13], rdx
	xor	rdx, r8
	ror	rdx, 16
	mov	r8d, edx
	mov	QWORD PTR 776[r13], rdx
	add	rdx, r9
	imul	rcx, r8
	lea	rdx, [rdx+rcx*2]
	mov	QWORD PTR 512[r13], rdx
	mov	rdi, QWORD PTR 64[rsp]
	xor	rdx, rax
	mov	eax, r11d
	rol	rdx
	mov	rsi, QWORD PTR 40[rsp]
	mov	QWORD PTR 392[r13], rdx
	mov	edx, edi
	add	r11, rdi
	imul	rax, rdx
	mov	r8d, esi
	lea	rax, [r11+rax*2]
	xor	r10, rax
	mov	r9d, eax
	mov	rbx, r10
	shr	r10, 32
	imul	r8, r10
	rol	rbx, 32
	lea	rdx, [rbx+rsi]
	lea	r8, [rdx+r8*2]
	xor	rdi, r8
	mov	ecx, r8d
	mov	rdx, rdi
	ror	rdx, 24
	mov	r10d, edx
	add	rax, rdx
	imul	r9, r10
	lea	rax, [rax+r9*2]
	mov	QWORD PTR 136[r13], rax
	xor	rax, rbx
	add	r13, 16
	ror	rax, 16
	mov	r9d, eax
	mov	QWORD PTR 880[r13], rax
	add	rax, r8
	imul	rcx, r9
	lea	rax, [rax+rcx*2]
	mov	QWORD PTR 504[r13], rax
	xor	rax, rdx
	rol	rax
	mov	QWORD PTR 240[r13], rax
	cmp	QWORD PTR 72[rsp], r13
	jne	.L4
	mov	rbx, QWORD PTR 2224[rsp]
	lea	rdx, 1104[rsp]
	mov	rcx, rbx
	call	"cf_argon2_copy_block"
	lea	rdx, 80[rsp]
	mov	rcx, rbx
	call	"cf_argon2_xor_block"
	nop
	add	rsp, 2136
	pop	rbx
	pop	rsi
	pop	rdi
	pop	rbp
	pop	r12
	pop	r13
	pop	r14
	pop	r15
	ret
	.p2align 4,,10
	.p2align 3
.L11:
	mov	rdx, rbx
	lea	rcx, 1104[rsp]
	call	"cf_argon2_xor_block"
	jmp	.L2
	.seh_endproc
	.p2align 4
	.globl	"cf_argon2_fill_segment"
	.def	"cf_argon2_fill_segment";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_argon2_fill_segment"
"cf_argon2_fill_segment":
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
	sub	rsp, 3120
	.seh_stackalloc	3120
	.seh_endprologue
	movdqu	xmm0, XMMWORD PTR [rdx]
	mov	r12, rcx
	movaps	XMMWORD PTR 32[rsp], xmm0
	test	rcx, rcx
	je	.L12
	mov	edx, DWORD PTR 36[rcx]
	cmp	edx, 1
	je	.L14
	mov	r13d, DWORD PTR 32[rsp]
	movzx	eax, BYTE PTR 40[rsp]
	cmp	edx, 2
	je	.L15
	mov	ebx, DWORD PTR 36[rsp]
	test	r13d, r13d
	jne	.L32
	xor	r13d, r13d
	test	al, al
	sete	r13b
	xor	ebp, ebp
	add	r13d, r13d
.L16:
	mov	ecx, DWORD PTR 24[r12]
	mov	r8d, DWORD PTR 20[r12]
	xor	edx, edx
	imul	ebx, ecx
	imul	eax, r8d
	add	ebx, r13d
	add	ebx, eax
	mov	eax, ebx
	lea	edi, -1[rbx]
	div	ecx
	lea	eax, -1[rbx+rcx]
	test	edx, edx
	cmove	edi, eax
	cmp	r13d, r8d
	jb	.L31
	jmp	.L12
	.p2align 4,,10
	.p2align 3
.L40:
	cmp	BYTE PTR 40[rsp], 0
	jne	.L26
	mov	r14, rcx
	mov	r9d, 1
.L27:
	lea	rdx, 32[rsp]
	mov	rcx, r12
	mov	DWORD PTR 44[rsp], r13d
	call	"cf_argon2_index_alpha"
	mov	edx, DWORD PTR 24[r12]
	mov	rcx, QWORD PTR [r12]
	mov	r8d, ebx
	mov	eax, eax
	sal	r8, 10
	imul	rdx, r14
	add	r8, rcx
	add	rdx, rax
	sal	rdx, 10
	add	rdx, rcx
	add	rcx, rsi
	cmp	DWORD PTR 8[r12], 16
	je	.L28
	mov	eax, DWORD PTR 32[rsp]
	test	eax, eax
	je	.L28
	mov	r9d, 1
	call	"fill_block"
.L30:
	add	r13d, 1
	cmp	r13d, DWORD PTR 20[r12]
	jnb	.L12
	mov	ecx, DWORD PTR 24[r12]
	add	ebx, 1
.L31:
	mov	eax, ebx
	xor	edx, edx
	div	ecx
	cmp	edx, 1
	je	.L21
	mov	esi, edi
	add	edi, 1
.L22:
	sal	rsi, 10
	test	ebp, ebp
	je	.L23
	mov	r14d, r13d
	and	r14d, 127
	je	.L39
.L24:
	mov	r14d, r14d
	mov	r8, QWORD PTR 48[rsp+r14*8]
.L25:
	mov	edx, DWORD PTR 32[rsp]
	mov	ecx, DWORD PTR 36[rsp]
	test	edx, edx
	je	.L40
.L26:
	mov	r10d, DWORD PTR 28[r12]
	mov	rax, r8
	xor	edx, edx
	xor	r9d, r9d
	shr	rax, 32
	div	r10
	cmp	rdx, rcx
	mov	r14, rdx
	sete	r9b
	jmp	.L27
	.p2align 4,,10
	.p2align 3
.L12:
	add	rsp, 3120
	pop	rbx
	pop	rsi
	pop	rdi
	pop	rbp
	pop	r12
	pop	r13
	pop	r14
	ret
	.p2align 4,,10
	.p2align 3
.L15:
	test	r13d, r13d
	jne	.L41
	cmp	al, 1
	jbe	.L14
	mov	ebx, DWORD PTR 36[rsp]
	xor	ebp, ebp
	jmp	.L16
	.p2align 4,,10
	.p2align 3
.L28:
	xor	r9d, r9d
	call	"fill_block"
	jmp	.L30
	.p2align 4,,10
	.p2align 3
.L23:
	mov	rax, QWORD PTR [r12]
	mov	r8, QWORD PTR [rax+rsi]
	jmp	.L25
	.p2align 4,,10
	.p2align 3
.L21:
	lea	esi, -1[rbx]
	mov	edi, ebx
	jmp	.L22
	.p2align 4,,10
	.p2align 3
.L39:
	xor	r9d, r9d
	lea	r8, 48[rsp]
	lea	rdx, 1072[rsp]
	add	QWORD PTR 1120[rsp], 1
	lea	rcx, 2096[rsp]
	call	"fill_block"
	lea	r8, 48[rsp]
	xor	r9d, r9d
	lea	rcx, 2096[rsp]
	mov	rdx, r8
	call	"fill_block"
	jmp	.L24
	.p2align 4,,10
	.p2align 3
.L32:
	xor	ebp, ebp
	xor	r13d, r13d
	jmp	.L16
	.p2align 4,,10
	.p2align 3
.L14:
	xor	edx, edx
	lea	rcx, 2096[rsp]
	mov	ebp, 1
	call	"cf_argon2_init_block_value"
	xor	edx, edx
	lea	rcx, 1072[rsp]
	call	"cf_argon2_init_block_value"
	movq	xmm0, QWORD PTR 32[rsp]
	pxor	xmm1, xmm1
	movd	xmm2, DWORD PTR 36[r12]
	movzx	edx, BYTE PTR 40[rsp]
	mov	edi, DWORD PTR 16[r12]
	movd	r13d, xmm0
	punpckldq	xmm0, xmm1
	mov	ebx, DWORD PTR 36[rsp]
	movaps	XMMWORD PTR 1072[rsp], xmm0
	movd	xmm0, DWORD PTR 12[r12]
	mov	rax, rdx
	mov	QWORD PTR 1088[rsp], rdx
	punpckldq	xmm0, xmm2
	mov	QWORD PTR 1096[rsp], rdi
	punpckldq	xmm0, xmm1
	movaps	XMMWORD PTR 1104[rsp], xmm0
	test	r13d, r13d
	jne	.L33
	test	dl, dl
	jne	.L16
	xor	r9d, r9d
	lea	r8, 48[rsp]
	lea	rdx, 1072[rsp]
	add	QWORD PTR 1120[rsp], 1
	lea	rcx, 2096[rsp]
	mov	r13d, 2
	call	"fill_block"
	lea	r8, 48[rsp]
	xor	r9d, r9d
	lea	rcx, 2096[rsp]
	mov	rdx, r8
	call	"fill_block"
	mov	ebx, DWORD PTR 36[rsp]
	movzx	eax, BYTE PTR 40[rsp]
	jmp	.L16
	.p2align 4,,10
	.p2align 3
.L41:
	mov	ebx, DWORD PTR 36[rsp]
	xor	ebp, ebp
	xor	r13d, r13d
	jmp	.L16
	.p2align 4,,10
	.p2align 3
.L33:
	xor	r13d, r13d
	jmp	.L16
	.seh_endproc
	.ident	"GCC: (MinGW-W64 x86_64-ucrt-posix-seh, built by Brecht Sanders, r1) 16.2.0"
	.def	"cf_argon2_copy_block";	.scl	2;	.type	32;	.endef
	.def	"cf_argon2_xor_block";	.scl	2;	.type	32;	.endef
	.def	"cf_argon2_index_alpha";	.scl	2;	.type	32;	.endef
	.def	"cf_argon2_init_block_value";	.scl	2;	.type	32;	.endef
