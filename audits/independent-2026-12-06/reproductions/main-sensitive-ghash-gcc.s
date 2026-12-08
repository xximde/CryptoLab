	.file	"ghash_ctmul.c"
	.intel_syntax noprefix
	.text
	.p2align 4
	.globl	"br_ghash_ctmul"
	.def	"br_ghash_ctmul";	.scl	2;	.type	32;	.endef
	.seh_proc	"br_ghash_ctmul"
"br_ghash_ctmul":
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
	sub	rsp, 200
	.seh_stackalloc	200
	.seh_endprologue
	mov	rbx, rcx
	mov	QWORD PTR 288[rsp], r8
	mov	ecx, DWORD PTR [rcx]
	mov	r10, rdx
	mov	eax, DWORD PTR 4[rbx]
	mov	r8d, DWORD PTR 8[rbx]
	mov	r15, r9
	mov	edx, DWORD PTR 12[rbx]
	bswap	ecx
	bswap	eax
	bswap	r8d
	bswap	edx
	test	r9, r9
	je	.L2
	mov	r9d, DWORD PTR 4[r10]
	mov	r14d, DWORD PTR 12[r10]
	mov	QWORD PTR 272[rsp], rbx
	mov	edi, DWORD PTR [r10]
	bswap	r9d
	mov	r11d, r9d
	mov	DWORD PTR 20[rsp], r9d
	mov	r9d, DWORD PTR 8[r10]
	bswap	r14d
	bswap	edi
	mov	DWORD PTR 12[rsp], edi
	bswap	r9d
	mov	esi, r9d
	mov	DWORD PTR 24[rsp], r14d
	xor	esi, r14d
	mov	DWORD PTR 16[rsp], r9d
	xor	r14d, r11d
	mov	DWORD PTR 28[rsp], esi
	mov	esi, edi
	xor	edi, r9d
	xor	esi, r11d
	mov	DWORD PTR 40[rsp], edi
	mov	DWORD PTR 32[rsp], esi
	mov	DWORD PTR 36[rsp], r14d
	xor	r14d, edi
	mov	DWORD PTR 44[rsp], r14d
	movabs	r14, 1229782938247303441
	.p2align 4
	.p2align 3
.L18:
	cmp	r15, 15
	jbe	.L3
	mov	r9, QWORD PTR 288[rsp]
	sub	r15, 16
	lea	rdi, 16[r9]
	mov	QWORD PTR 288[rsp], rdi
.L4:
	mov	r10d, DWORD PTR [r9]
	mov	edi, DWORD PTR 24[rsp]
	mov	QWORD PTR 296[rsp], r15
	lea	r13, 144[rsp]
	bswap	r10d
	xor	ecx, r10d
	mov	r10d, DWORD PTR 4[r9]
	mov	DWORD PTR 144[rsp], edi
	mov	edi, DWORD PTR 16[rsp]
	mov	DWORD PTR 112[rsp], ecx
	bswap	r10d
	xor	eax, r10d
	mov	r10d, DWORD PTR 8[r9]
	mov	DWORD PTR 148[rsp], edi
	mov	edi, DWORD PTR 28[rsp]
	bswap	r10d
	xor	r10d, r8d
	mov	r8d, DWORD PTR 12[r9]
	mov	DWORD PTR 108[rsp], eax
	mov	DWORD PTR 152[rsp], edi
	mov	edi, DWORD PTR 20[rsp]
	bswap	r8d
	xor	edx, r8d
	mov	r8d, r10d
	mov	DWORD PTR 100[rsp], r10d
	xor	r8d, edx
	mov	DWORD PTR 156[rsp], edi
	mov	edi, DWORD PTR 12[rsp]
	mov	DWORD PTR 104[rsp], r8d
	mov	r8d, ecx
	xor	ecx, r10d
	xor	r8d, eax
	mov	DWORD PTR 160[rsp], edi
	xor	eax, edx
	mov	edi, DWORD PTR 32[rsp]
	mov	DWORD PTR 120[rsp], eax
	xor	eax, ecx
	mov	DWORD PTR 164[rsp], edi
	mov	edi, DWORD PTR 36[rsp]
	mov	DWORD PTR 128[rsp], eax
	mov	eax, DWORD PTR 44[rsp]
	mov	DWORD PTR 168[rsp], edi
	mov	edi, DWORD PTR 40[rsp]
	mov	DWORD PTR 96[rsp], edx
	mov	DWORD PTR 116[rsp], r8d
	mov	DWORD PTR 124[rsp], ecx
	mov	DWORD PTR 176[rsp], eax
	mov	DWORD PTR 172[rsp], edi
	lea	rdi, 96[rsp]
	.p2align 4
	.p2align 3
.L16:
	mov	r8d, DWORD PTR 0[r13]
	mov	r9d, DWORD PTR [rdi]
	mov	edx, r8d
	mov	ebx, r8d
	mov	r10d, r9d
	mov	r12d, r9d
	and	edx, 286331153
	and	ebx, 572662306
	mov	r11d, r8d
	mov	ebp, r9d
	and	r10d, 286331153
	mov	rax, rdx
	mov	rcx, rbx
	mov	r15, rdx
	and	r12d, -2004318072
	imul	rax, r10
	mov	rsi, r10
	and	r11d, 1145324612
	imul	rcx, r12
	and	ebp, 1145324612
	and	r8d, -2004318072
	and	r9d, 572662306
	imul	rsi, rbx
	imul	r15, rbp
	xor	rax, rcx
	mov	rcx, r11
	imul	rcx, rbp
	xor	rax, rcx
	mov	rcx, r8
	imul	rcx, r9
	xor	rax, rcx
	mov	rcx, rdx
	imul	rcx, r9
	imul	rdx, r12
	xor	rcx, rsi
	mov	rsi, r12
	imul	rsi, r11
	xor	rcx, rsi
	mov	rsi, rbp
	imul	rsi, r8
	xor	rcx, rsi
	mov	rsi, rbx
	imul	rsi, r9
	imul	rbx, rbp
	xor	rsi, r15
	mov	r15, r10
	imul	r15, r11
	xor	rdx, rbx
	movabs	rbx, 2459565876494606882
	xor	r15, rsi
	mov	rsi, r12
	imul	rsi, r8
	xor	rsi, r15
	imul	r11, r9
	and	rcx, rbx
	and	rax, r14
	imul	r10, r8
	or	rax, rcx
	add	rdi, 4
	add	r13, 4
	movabs	rbx, 4919131752989213764
	xor	rdx, r11
	and	rsi, rbx
	or	rsi, rax
	xor	r10, rdx
	movabs	rax, -8608480567731124088
	and	r10, rax
	lea	rax, 132[rsp]
	or	rsi, r10
	mov	DWORD PTR -4[rdi], esi
	shr	rsi, 32
	mov	DWORD PTR -4[r13], esi
	cmp	rax, rdi
	jne	.L16
	mov	r11d, DWORD PTR 144[rsp]
	mov	ebx, DWORD PTR 96[rsp]
	mov	eax, DWORD PTR 100[rsp]
	mov	ecx, DWORD PTR 156[rsp]
	mov	r10d, r11d
	mov	r9d, DWORD PTR 108[rsp]
	mov	r13d, DWORD PTR 168[rsp]
	xor	r10d, ebx
	xor	r10d, DWORD PTR 104[rsp]
	xor	r11d, eax
	mov	esi, ecx
	xor	r10d, eax
	mov	eax, DWORD PTR 112[rsp]
	xor	esi, r9d
	xor	esi, DWORD PTR 116[rsp]
	mov	r8d, DWORD PTR 148[rsp]
	mov	edx, r13d
	mov	r12d, DWORD PTR 124[rsp]
	xor	esi, eax
	xor	ecx, eax
	mov	eax, DWORD PTR 120[rsp]
	xor	edx, r9d
	xor	r9d, ebx
	mov	edi, DWORD PTR 160[rsp]
	xor	edx, r12d
	mov	ebp, DWORD PTR 172[rsp]
	xor	r9d, eax
	xor	eax, r8d
	xor	r11d, DWORD PTR 152[rsp]
	xor	edx, DWORD PTR 176[rsp]
	xor	eax, r13d
	xor	eax, DWORD PTR 128[rsp]
	xor	r11d, r8d
	xor	edx, ebp
	xor	ecx, DWORD PTR 164[rsp]
	xor	eax, r12d
	xor	r8d, edi
	xor	edx, r11d
	xor	ecx, edi
	xor	eax, r10d
	xor	r8d, ebp
	xor	r9d, r11d
	xor	edx, ecx
	xor	r8d, esi
	xor	eax, esi
	mov	r15, QWORD PTR 296[rsp]
	lea	r11d, [rbx+rbx]
	shrd	ebx, r10d, 31
	shrd	r10d, r9d, 31
	shrd	r9d, eax, 31
	shrd	eax, edx, 31
	mov	DWORD PTR 64[rsp], r11d
	shrd	edx, r8d, 31
	shrd	r8d, ecx, 31
	mov	DWORD PTR 68[rsp], ebx
	shrd	ecx, edi, 31
	mov	DWORD PTR 72[rsp], r10d
	mov	DWORD PTR 76[rsp], r9d
	mov	DWORD PTR 84[rsp], edx
	mov	DWORD PTR 88[rsp], r8d
	mov	DWORD PTR 92[rsp], ecx
	mov	DWORD PTR 80[rsp], eax
	lea	rax, 64[rsp]
.L17:
	movq	xmm0, QWORD PTR [rax]
	movq	xmm1, QWORD PTR 16[rax]
	lea	rdi, 80[rsp]
	add	rax, 8
	movdqa	xmm2, xmm0
	pxor	xmm1, xmm0
	movdqa	xmm3, xmm0
	psrld	xmm2, 7
	psrld	xmm3, 1
	pxor	xmm1, xmm2
	movdqa	xmm2, xmm0
	psrld	xmm2, 2
	pxor	xmm2, xmm3
	pxor	xmm1, xmm2
	movdqa	xmm2, xmm0
	movq	QWORD PTR 8[rax], xmm1
	movdqa	xmm1, xmm0
	pslld	xmm2, 30
	pslld	xmm1, 31
	pslld	xmm0, 25
	pxor	xmm1, xmm2
	movq	xmm2, QWORD PTR 4[rax]
	pxor	xmm0, xmm2
	pxor	xmm1, xmm0
	movq	QWORD PTR 4[rax], xmm1
	cmp	rax, rdi
	jne	.L17
	mov	rax, QWORD PTR 88[rsp]
	mov	rdx, QWORD PTR 80[rsp]
	mov	rdi, rax
	shr	rdi, 32
	mov	ecx, edi
	mov	rdi, rdx
	shr	rdi, 32
	mov	r8d, edi
	test	r15, r15
	jne	.L18
	mov	rbx, QWORD PTR 272[rsp]
.L2:
	bswap	ecx
	bswap	eax
	bswap	r8d
	bswap	edx
	mov	DWORD PTR [rbx], ecx
	mov	DWORD PTR 4[rbx], eax
	mov	DWORD PTR 8[rbx], r8d
	mov	DWORD PTR 12[rbx], edx
	add	rsp, 200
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
.L3:
	mov	r11d, r15d
	and	r11d, 63
	je	.L6
	mov	rsi, QWORD PTR 288[rsp]
	xor	r9d, r9d
.L5:
	mov	r10d, r9d
	add	r9d, 1
	movzx	ebx, BYTE PTR [rsi+r10]
	mov	BYTE PTR 48[rsp+r10], bl
	cmp	r9d, r11d
	jb	.L5
.L6:
	mov	r9d, 16
	lea	r10, 48[rsp+r15]
	pxor	xmm0, xmm0
	sub	r9, r15
	cmp	r9d, 64
	jnb	.L7
	test	r9b, 32
	jne	.L34
	test	r9b, 16
	jne	.L35
	test	r9b, 8
	jne	.L36
	test	r9b, 4
	jne	.L37
	test	r9d, r9d
	jne	.L38
.L8:
	lea	r9, 48[rsp]
	xor	r15d, r15d
	jmp	.L4
.L7:
	mov	r11d, r9d
	sub	r9d, 1
	movups	XMMWORD PTR -64[r10+r11], xmm0
	movups	XMMWORD PTR -48[r10+r11], xmm0
	movups	XMMWORD PTR -32[r10+r11], xmm0
	movups	XMMWORD PTR -16[r10+r11], xmm0
	cmp	r9d, 64
	jb	.L8
	and	r9d, -64
	xor	r11d, r11d
.L14:
	mov	ebx, r11d
	add	r11d, 64
	movups	XMMWORD PTR [r10+rbx], xmm0
	movups	XMMWORD PTR 16[r10+rbx], xmm0
	movups	XMMWORD PTR 32[r10+rbx], xmm0
	movups	XMMWORD PTR 48[r10+rbx], xmm0
	cmp	r11d, r9d
	jb	.L14
	jmp	.L8
.L38:
	mov	BYTE PTR [r10], 0
	test	r9b, 2
	je	.L8
	mov	r9d, r9d
	xor	r11d, r11d
	mov	WORD PTR -2[r10+r9], r11w
	jmp	.L8
.L34:
	mov	r9d, r9d
	movups	XMMWORD PTR [r10], xmm0
	movups	XMMWORD PTR 16[r10], xmm0
	movups	XMMWORD PTR -32[r9+r10], xmm0
	movups	XMMWORD PTR -16[r9+r10], xmm0
	jmp	.L8
.L35:
	mov	r9d, r9d
	movups	XMMWORD PTR [r10], xmm0
	movups	XMMWORD PTR -16[r10+r9], xmm0
	jmp	.L8
.L36:
	mov	r9d, r9d
	mov	QWORD PTR [r10], 0
	mov	QWORD PTR -8[r10+r9], 0
	jmp	.L8
.L37:
	mov	r9d, r9d
	mov	DWORD PTR [r10], 0
	mov	DWORD PTR -4[r10+r9], 0
	jmp	.L8
	.seh_endproc
	.ident	"GCC: (MinGW-W64 x86_64-ucrt-posix-seh, built by Brecht Sanders, r1) 16.2.0"
