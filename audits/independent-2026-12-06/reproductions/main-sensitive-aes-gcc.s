	.file	"aes_ct64.c"
	.intel_syntax noprefix
	.text
	.p2align 4
	.globl	"br_aes_ct64_bitslice_Sbox"
	.def	"br_aes_ct64_bitslice_Sbox";	.scl	2;	.type	32;	.endef
	.seh_proc	"br_aes_ct64_bitslice_Sbox"
"br_aes_ct64_bitslice_Sbox":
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
	sub	rsp, 120
	.seh_stackalloc	120
	.seh_endprologue
	mov	r8, QWORD PTR 48[rcx]
	mov	r10, QWORD PTR 56[rcx]
	mov	r11, QWORD PTR 32[rcx]
	mov	rsi, r10
	mov	rdi, r10
	mov	r13, r10
	mov	rbp, r10
	mov	rbx, r11
	xor	r13, r11
	mov	rax, rcx
	mov	rcx, QWORD PTR 16[rcx]
	mov	r14, QWORD PTR [rax]
	mov	r15, QWORD PTR 40[rax]
	mov	rdx, QWORD PTR 8[rax]
	xor	rbx, rcx
	mov	r12, rcx
	xor	rbp, rcx
	xor	r15, r8
	mov	r9, r14
	mov	QWORD PTR 8[rsp], rbx
	mov	rcx, r13
	xor	r9, r15
	xor	rdi, rdx
	mov	QWORD PTR 32[rsp], rcx
	xor	rsi, r9
	xor	rbx, rdi
	xor	r11, r9
	mov	QWORD PTR 56[rsp], rsi
	mov	rsi, rdx
	mov	rdx, QWORD PTR 24[rax]
	xor	rsi, r9
	mov	QWORD PTR 40[rsp], r11
	mov	r11, rbp
	xor	rdx, rbx
	xor	rbp, rsi
	mov	QWORD PTR 24[rsp], rsi
	mov	rsi, r15
	xor	r12, rdx
	xor	r8, rdx
	mov	rdx, r14
	mov	QWORD PTR 16[rsp], r11
	xor	rdx, r12
	xor	r13, r8
	xor	rsi, r12
	mov	QWORD PTR 64[rsp], rbp
	mov	QWORD PTR 72[rsp], rdx
	mov	rdx, r14
	xor	r15, r13
	xor	rdx, r13
	mov	QWORD PTR [rsp], rsi
	and	r11, QWORD PTR [rsp]
	mov	QWORD PTR 80[rsp], rdx
	mov	rdx, rsi
	mov	rsi, rcx
	mov	rcx, QWORD PTR 8[rsp]
	xor	rdx, r13
	and	rsi, r13
	mov	QWORD PTR 48[rsp], rbx
	mov	QWORD PTR 88[rsp], rdx
	and	rcx, QWORD PTR 88[rsp]
	xor	r11, rsi
	mov	rdx, rbx
	xor	rcx, rsi
	mov	rsi, QWORD PTR 72[rsp]
	and	rdx, r12
	mov	rbx, rdi
	xor	r8, rdx
	and	rbx, r15
	and	rsi, rbp
	mov	rbp, QWORD PTR 16[rsp]
	xor	rsi, r8
	mov	r8, QWORD PTR 40[rsp]
	xor	rsi, rcx
	and	r8, r14
	xor	r8, rbp
	mov	rbp, QWORD PTR [rsp]
	xor	r10, r15
	xor	r10, rbx
	xor	r8, rbp
	xor	r8, rdx
	mov	rdx, QWORD PTR 24[rsp]
	xor	r8, r11
	and	rdx, r9
	xor	rdx, rdi
	xor	rdx, r15
	xor	rdx, rbx
	xor	rdx, rcx
	mov	rcx, QWORD PTR 56[rsp]
	and	rcx, QWORD PTR 80[rsp]
	xor	r10, rcx
	mov	rbx, rdx
	xor	r10, r11
	mov	rcx, r10
	mov	r10, rsi
	and	rsi, rdx
	xor	r10, r8
	xor	rbx, rcx
	mov	rbp, r10
	mov	r10, rcx
	xor	r10, rsi
	mov	r11, rbp
	and	r11, r10
	xor	r11, r8
	xor	r8, rsi
	and	r8, rbx
	mov	rbx, rcx
	xor	rsi, r8
	xor	rbx, r8
	and	rsi, rcx
	xor	rdx, rbx
	mov	rcx, r11
	xor	r10, rsi
	xor	rdx, rsi
	mov	rsi, rbx
	and	r10, r11
	mov	r8, rdx
	xor	r10, rbp
	xor	r8, r10
	mov	rbp, r8
	mov	r8, r11
	xor	r8, rbx
	xor	rcx, r10
	xor	rsi, rdx
	and	r9, r10
	mov	QWORD PTR 96[rsp], rsi
	and	r15, rcx
	and	rdi, rcx
	mov	rsi, rbp
	mov	QWORD PTR 104[rsp], r9
	mov	r9, QWORD PTR 80[rsp]
	xor	rsi, r8
	and	r14, rbx
	mov	rcx, QWORD PTR 32[rsp]
	and	r12, QWORD PTR 96[rsp]
	and	r9, r11
	and	r11, QWORD PTR 56[rsp]
	and	r10, QWORD PTR 24[rsp]
	mov	QWORD PTR 80[rsp], r9
	mov	r9, QWORD PTR 88[rsp]
	and	rcx, r8
	and	r8, r13
	xor	r8, r15
	xor	r10, QWORD PTR 80[rsp]
	and	r9, rsi
	and	rsi, QWORD PTR 8[rsp]
	mov	QWORD PTR 8[rsp], rdi
	xor	rdi, r14
	xor	rcx, rsi
	mov	QWORD PTR 88[rsp], r9
	mov	r9, QWORD PTR 64[rsp]
	mov	QWORD PTR 32[rsp], rcx
	mov	rcx, r12
	mov	r13, QWORD PTR 88[rsp]
	xor	rcx, r15
	mov	r15, QWORD PTR [rsp]
	and	r9, rdx
	mov	r12, QWORD PTR 32[rsp]
	mov	QWORD PTR 64[rsp], r9
	xor	rdi, rcx
	xor	r12, QWORD PTR 104[rsp]
	xor	r8, r13
	and	r15, rbp
	mov	r9, QWORD PTR 104[rsp]
	xor	r11, rdi
	xor	r15, r13
	mov	r13, QWORD PTR 48[rsp]
	and	r13, QWORD PTR 96[rsp]
	xor	r15, r12
	xor	r13, QWORD PTR 64[rsp]
	xor	r9, r8
	xor	r13, r12
	xor	r11, r15
	and	rdx, QWORD PTR 72[rsp]
	xor	rdx, r13
	xor	r8, r13
	xor	rcx, rdx
	mov	QWORD PTR 56[rax], r8
	mov	r8, r9
	xor	r8, rcx
	mov	QWORD PTR 32[rax], rcx
	mov	rcx, QWORD PTR 80[rsp]
	not	r8
	mov	QWORD PTR 48[rax], r8
	mov	r8, QWORD PTR 16[rsp]
	xor	rcx, r14
	xor	rdx, rcx
	and	r8, rbp
	mov	QWORD PTR 24[rax], rdx
	mov	rdx, QWORD PTR 40[rsp]
	xor	r8, rsi
	xor	r8, r9
	and	rdx, rbx
	xor	rdx, QWORD PTR 64[rsp]
	xor	r8, r11
	xor	rdx, r11
	not	r8
	mov	QWORD PTR 40[rax], r8
	mov	QWORD PTR 16[rax], rdx
	mov	rdx, QWORD PTR 8[rsp]
	xor	rdx, r10
	xor	rdx, r15
	not	rdx
	mov	QWORD PTR 8[rax], rdx
	mov	rdx, QWORD PTR 32[rsp]
	xor	rdx, rdi
	xor	rdx, r10
	not	rdx
	mov	QWORD PTR [rax], rdx
	add	rsp, 120
	pop	rbx
	pop	rsi
	pop	rdi
	pop	rbp
	pop	r12
	pop	r13
	pop	r14
	pop	r15
	ret
	.seh_endproc
	.p2align 4
	.globl	"br_aes_ct64_ortho"
	.def	"br_aes_ct64_ortho";	.scl	2;	.type	32;	.endef
	.seh_proc	"br_aes_ct64_ortho"
"br_aes_ct64_ortho":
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
	.seh_endprologue
	movabs	r11, -6148914691236517206
	movabs	rsi, 6148914691236517205
	mov	rax, QWORD PTR [rcx]
	mov	r8, rax
	shr	rax
	and	rax, rsi
	and	r8, rsi
	mov	rbx, rcx
	mov	rcx, QWORD PTR 8[rcx]
	mov	r10, QWORD PTR 16[rbx]
	mov	r9, QWORD PTR 40[rbx]
	lea	rdx, [rcx+rcx]
	and	rcx, r11
	or	rax, rcx
	and	rdx, r11
	mov	rcx, QWORD PTR 24[rbx]
	or	rdx, r8
	mov	r8, r10
	shr	r10
	and	r10, rsi
	lea	rdi, [rcx+rcx]
	and	rcx, r11
	and	r8, rsi
	or	r10, rcx
	mov	rcx, QWORD PTR 32[rbx]
	and	rdi, r11
	or	rdi, r8
	lea	r8, [r9+r9]
	and	r9, r11
	mov	rbp, rcx
	shr	rcx
	and	r8, r11
	and	rbp, rsi
	and	rcx, rsi
	or	r8, rbp
	or	rcx, r9
	mov	rbp, QWORD PTR 56[rbx]
	mov	r9, QWORD PTR 48[rbx]
	lea	r13, [rbp+rbp]
	mov	r12, r9
	shr	r9
	and	rbp, r11
	and	r12, rsi
	and	r13, r11
	and	r9, rsi
	mov	r11, rdx
	or	r13, r12
	or	r9, rbp
	lea	rsi, 0[0+rdi*4]
	shr	rdx, 2
	movabs	rbp, -3689348814741910324
	movabs	r12, 3689348814741910323
	and	r11, r12
	and	rsi, rbp
	or	rsi, r11
	and	rdx, r12
	and	rdi, rbp
	or	rdx, rdi
	lea	r11, 0[0+r10*4]
	mov	rdi, rax
	shr	rax, 2
	and	rdi, r12
	and	r10, rbp
	and	r11, rbp
	and	rax, r12
	or	r11, rdi
	or	rax, r10
	lea	rdi, 0[0+r13*4]
	mov	r10, r8
	shr	r8, 2
	and	r10, r12
	and	r13, rbp
	and	rdi, rbp
	and	r8, r12
	or	rdi, r10
	mov	r10, rcx
	shr	rcx, 2
	or	r8, r13
	lea	r13, 0[0+r9*4]
	and	r10, r12
	and	r9, rbp
	and	r13, rbp
	and	rcx, r12
	mov	r12, rsi
	shr	rsi, 4
	or	r13, r10
	or	rcx, r9
	mov	rbp, rdi
	movabs	r10, -1085102592571150096
	movabs	r9, 1085102592571150095
	and	rdi, r10
	sal	rbp, 4
	and	rsi, r9
	and	rbp, r10
	and	r12, r9
	or	rsi, rdi
	or	rbp, r12
	mov	rdi, r11
	mov	QWORD PTR 32[rbx], rsi
	mov	rsi, r13
	sal	rsi, 4
	and	rdi, r9
	shr	r11, 4
	and	r13, r10
	and	rsi, r10
	and	r11, r9
	mov	QWORD PTR [rbx], rbp
	or	rsi, rdi
	or	r11, r13
	mov	QWORD PTR 8[rbx], rsi
	mov	rsi, rdx
	shr	rdx, 4
	mov	QWORD PTR 40[rbx], r11
	and	rdx, r9
	mov	r11, r8
	and	r8, r10
	or	rdx, r8
	sal	r11, 4
	mov	r8, rax
	and	rsi, r9
	mov	QWORD PTR 48[rbx], rdx
	mov	rdx, rcx
	shr	rax, 4
	and	r11, r10
	sal	rdx, 4
	and	r8, r9
	and	rax, r9
	and	rcx, r10
	and	rdx, r10
	or	r11, rsi
	or	rcx, rax
	or	rdx, r8
	mov	QWORD PTR 16[rbx], r11
	mov	QWORD PTR 24[rbx], rdx
	mov	QWORD PTR 56[rbx], rcx
	pop	rbx
	pop	rsi
	pop	rdi
	pop	rbp
	pop	r12
	pop	r13
	ret
	.seh_endproc
	.p2align 4
	.globl	"br_aes_ct64_interleave_in"
	.def	"br_aes_ct64_interleave_in";	.scl	2;	.type	32;	.endef
	.seh_proc	"br_aes_ct64_interleave_in"
"br_aes_ct64_interleave_in":
	push	rdi
	.seh_pushreg	rdi
	push	rsi
	.seh_pushreg	rsi
	push	rbx
	.seh_pushreg	rbx
	.seh_endprologue
	movabs	rdi, -71777214294589696
	movabs	rsi, 71777214294589695
	mov	eax, DWORD PTR [r8]
	mov	ebx, DWORD PTR 4[r8]
	mov	r11d, DWORD PTR 12[r8]
	mov	r10, rcx
	mov	ecx, DWORD PTR 8[r8]
	mov	r9, rdx
	mov	rdx, rax
	sal	rdx, 16
	mov	r8, rcx
	or	rdx, rax
	mov	rax, rbx
	sal	r8, 16
	sal	rax, 16
	or	r8, rcx
	mov	rcx, r11
	or	rax, rbx
	sal	rcx, 16
	or	rcx, r11
	movabs	r11, 281470681808895
	and	rdx, r11
	and	rax, r11
	and	r8, r11
	and	rcx, r11
	mov	rbx, rdx
	mov	r11, rax
	sal	rbx, 8
	sal	r11, 8
	or	rbx, rdx
	or	r11, rax
	mov	rdx, r8
	mov	rax, rcx
	sal	rdx, 8
	sal	rax, 8
	and	rbx, rsi
	and	r11, rsi
	or	rdx, r8
	or	rax, rcx
	sal	rdx, 8
	sal	rax, 8
	and	rdx, rdi
	and	rax, rdi
	or	rdx, rbx
	or	rax, r11
	mov	QWORD PTR [r10], rdx
	mov	QWORD PTR [r9], rax
	pop	rbx
	pop	rsi
	pop	rdi
	ret
	.seh_endproc
	.p2align 4
	.globl	"br_aes_ct64_interleave_out"
	.def	"br_aes_ct64_interleave_out";	.scl	2;	.type	32;	.endef
	.seh_proc	"br_aes_ct64_interleave_out"
"br_aes_ct64_interleave_out":
	.seh_endprologue
	pcmpeqd	xmm2, xmm2
	movdqa	xmm1, xmm2
	psrld	xmm2, 16
	psrlw	xmm1, 8
	movq	xmm4, r8
	movq	xmm3, rdx
	shr	r8, 8
	shr	rdx, 8
	punpcklqdq	xmm3, xmm4
	movq	xmm5, r8
	movq	xmm0, rdx
	pand	xmm3, xmm1
	punpcklqdq	xmm0, xmm5
	pand	xmm0, xmm1
	movdqa	xmm1, xmm3
	psrlq	xmm1, 8
	por	xmm1, xmm3
	movdqa	xmm3, xmm0
	psrlq	xmm3, 8
	pand	xmm1, xmm2
	por	xmm0, xmm3
	pand	xmm0, xmm2
	movdqa	xmm2, xmm1
	movdqa	xmm3, xmm0
	psrlq	xmm2, 16
	shufps	xmm1, xmm0, 136
	psrlq	xmm3, 16
	shufps	xmm2, xmm3, 136
	movdqa	xmm0, xmm2
	por	xmm0, xmm1
	movups	XMMWORD PTR [rcx], xmm0
	ret
	.seh_endproc
	.p2align 4
	.globl	"br_aes_ct64_keysched"
	.def	"br_aes_ct64_keysched";	.scl	2;	.type	32;	.endef
	.seh_proc	"br_aes_ct64_keysched"
"br_aes_ct64_keysched":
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
	sub	rsp, 376
	.seh_stackalloc	376
	movaps	XMMWORD PTR 352[rsp], xmm6
	.seh_savexmm	xmm6, 352
	.seh_endprologue
	mov	QWORD PTR 448[rsp], rcx
	mov	r9, r8
	cmp	r8, 24
	je	.L17
	cmp	r8, 32
	je	.L18
	mov	DWORD PTR 40[rsp], 0
	cmp	r8, 16
	jne	.L6
	mov	DWORD PTR 40[rsp], 10
	mov	edi, 44
.L7:
	mov	rbx, r9
	lea	rcx, 112[rsp]
	lea	r15, 112[rsp]
	mov	r8, rdx
	shr	rbx, 2
	mov	rbp, r15
	lea	r14, "Rcon"[rip]
	mov	rdx, rbx
	lea	r13d, -8[rbx]
	call	"br_range_dec32le"
	cmp	rbx, 6
	mov	edx, edi
	mov	eax, DWORD PTR 108[rsp+rbx*4]
	seta	BYTE PTR 47[rsp]
	sub	edx, ebx
	xor	r12d, r12d
	xor	ecx, ecx
	lea	rsi, 112[rsp+rdx*4]
	movsxd	r13, r13d
.L15:
	test	ecx, ecx
	je	.L14
	cmp	ecx, 4
	jne	.L12
	cmp	BYTE PTR 47[rsp], 0
	je	.L12
	pxor	xmm0, xmm0
	lea	rcx, 48[rsp]
	mov	QWORD PTR 48[rsp], rax
	mov	QWORD PTR 104[rsp], 0
	movups	XMMWORD PTR 56[rsp], xmm0
	movups	XMMWORD PTR 72[rsp], xmm0
	movups	XMMWORD PTR 88[rsp], xmm0
	call	"br_aes_ct64_ortho"
	lea	rcx, 48[rsp]
	call	"br_aes_ct64_bitslice_Sbox"
	lea	rcx, 48[rsp]
	call	"br_aes_ct64_ortho"
	mov	rax, QWORD PTR 48[rsp]
	xor	eax, DWORD PTR 0[rbp+r13*4]
	mov	DWORD PTR 0[rbp+rbx*4], eax
	add	rbp, 4
	cmp	rbp, rsi
	je	.L11
	mov	ecx, 5
.L12:
	add	ecx, 1
	xor	eax, DWORD PTR 0[rbp]
	cmp	ebx, ecx
	jne	.L13
	mov	ecx, ebx
	mov	DWORD PTR 0[rbp+rcx*4], eax
	add	rbp, 4
	cmp	rsi, rbp
	je	.L11
	add	r12d, 1
.L14:
	ror	eax, 8
	pxor	xmm0, xmm0
	lea	rcx, 48[rsp]
	mov	QWORD PTR 104[rsp], 0
	mov	QWORD PTR 48[rsp], rax
	movups	XMMWORD PTR 56[rsp], xmm0
	movups	XMMWORD PTR 72[rsp], xmm0
	movups	XMMWORD PTR 88[rsp], xmm0
	call	"br_aes_ct64_ortho"
	lea	rcx, 48[rsp]
	call	"br_aes_ct64_bitslice_Sbox"
	lea	rcx, 48[rsp]
	call	"br_aes_ct64_ortho"
	mov	eax, r12d
	movzx	eax, BYTE PTR [r14+rax]
	xor	eax, DWORD PTR 0[rbp]
	xor	eax, DWORD PTR 48[rsp]
	mov	DWORD PTR 0[rbp+rbx*4], eax
	add	rbp, 4
	cmp	rbp, rsi
	je	.L11
	xor	eax, DWORD PTR 0[rbp]
	mov	ecx, 2
.L13:
	mov	DWORD PTR 0[rbp+rbx*4], eax
	add	rbp, 4
	cmp	rbp, rsi
	jne	.L15
	.p2align 4
	.p2align 3
.L11:
	sub	edi, 1
	mov	rax, QWORD PTR 448[rsp]
	movabs	r14, 1229782938247303441
	movabs	r13, 2459565876494606882
	movabs	r12, 4919131752989213764
	shr	edi, 2
	sal	rdi, 4
	lea	rbx, 8[rax]
	lea	rsi, 128[rsp+rdi]
	movabs	rdi, -8608480567731124088
	.p2align 4
	.p2align 3
.L16:
	mov	r8, r15
	lea	rdx, 80[rsp]
	add	r15, 16
	add	rbx, 16
	lea	rcx, 48[rsp]
	call	"br_aes_ct64_interleave_in"
	movq	xmm1, QWORD PTR 48[rsp]
	lea	rcx, 48[rsp]
	movq	xmm0, QWORD PTR 80[rsp]
	movdqa	xmm2, xmm1
	movq	QWORD PTR 72[rsp], xmm1
	movdqa	xmm1, xmm0
	punpcklqdq	xmm2, xmm2
	punpcklqdq	xmm1, xmm1
	movq	QWORD PTR 104[rsp], xmm0
	movups	XMMWORD PTR 56[rsp], xmm2
	movups	XMMWORD PTR 88[rsp], xmm1
	call	"br_aes_ct64_ortho"
	mov	rax, QWORD PTR 48[rsp]
	mov	rdx, QWORD PTR 56[rsp]
	and	rax, r14
	and	rdx, r13
	or	rax, rdx
	mov	rdx, QWORD PTR 64[rsp]
	and	rdx, r12
	or	rax, rdx
	mov	rdx, QWORD PTR 72[rsp]
	and	rdx, rdi
	or	rax, rdx
	mov	rdx, QWORD PTR 88[rsp]
	mov	QWORD PTR -24[rbx], rax
	mov	rax, QWORD PTR 80[rsp]
	and	rdx, r13
	and	rax, r14
	or	rax, rdx
	mov	rdx, QWORD PTR 96[rsp]
	and	rdx, r12
	or	rax, rdx
	mov	rdx, QWORD PTR 104[rsp]
	and	rdx, rdi
	or	rax, rdx
	mov	QWORD PTR -16[rbx], rax
	cmp	r15, rsi
	jne	.L16
.L6:
	mov	eax, DWORD PTR 40[rsp]
	movaps	xmm6, XMMWORD PTR 352[rsp]
	add	rsp, 376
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
.L18:
	mov	DWORD PTR 40[rsp], 14
	mov	edi, 60
	jmp	.L7
	.p2align 4,,10
	.p2align 3
.L17:
	mov	DWORD PTR 40[rsp], 12
	mov	edi, 52
	jmp	.L7
	.seh_endproc
	.p2align 4
	.globl	"br_aes_ct64_skey_expand"
	.def	"br_aes_ct64_skey_expand";	.scl	2;	.type	32;	.endef
	.seh_proc	"br_aes_ct64_skey_expand"
"br_aes_ct64_skey_expand":
	push	rbp
	.seh_pushreg	rbp
	push	rdi
	.seh_pushreg	rdi
	push	rsi
	.seh_pushreg	rsi
	push	rbx
	.seh_pushreg	rbx
	.seh_endprologue
	lea	eax, 2[rdx+rdx]
	mov	r10, rcx
	test	eax, eax
	je	.L28
	movabs	r11, 1229782938247303441
	lea	rsi, [r8+rax*8]
	xor	edx, edx
	.p2align 4
	.p2align 3
.L30:
	mov	rax, QWORD PTR [r8]
	mov	ebp, edx
	add	r8, 8
	mov	rdi, rax
	mov	r9, rax
	mov	rcx, rax
	shr	rax, 3
	shr	r9
	and	rdi, r11
	shr	rcx, 2
	and	rax, r11
	mov	rbx, rdi
	and	r9, r11
	and	rcx, r11
	sal	rbx, 4
	sub	rbx, rdi
	lea	edi, 1[rdx]
	mov	QWORD PTR [r10+rbp*8], rbx
	mov	rbx, r9
	sal	rbx, 4
	sub	rbx, r9
	mov	r9, rcx
	sal	r9, 4
	mov	QWORD PTR [r10+rdi*8], rbx
	lea	ebx, 2[rdx]
	sub	r9, rcx
	mov	rcx, rax
	sal	rcx, 4
	mov	QWORD PTR [r10+rbx*8], r9
	lea	r9d, 3[rdx]
	add	edx, 4
	sub	rcx, rax
	mov	QWORD PTR [r10+r9*8], rcx
	cmp	rsi, r8
	jne	.L30
.L28:
	pop	rbx
	pop	rsi
	pop	rdi
	pop	rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
	.align 8
"Rcon":
	.ascii "\1\2\4\10\20 @\200\33"
	.ascii "6"
	.ident	"GCC: (MinGW-W64 x86_64-ucrt-posix-seh, built by Brecht Sanders, r1) 16.2.0"
	.def	"br_range_dec32le";	.scl	2;	.type	32;	.endef
