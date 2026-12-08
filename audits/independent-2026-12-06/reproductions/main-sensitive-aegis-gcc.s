	.file	"aegis256.c"
	.intel_syntax noprefix
	.text
	.p2align 4
	.def	"unpack";	.scl	3;	.type	32;	.endef
	.seh_proc	"unpack"
"unpack":
	sub	rsp, 72
	.seh_stackalloc	72
	movaps	XMMWORD PTR [rsp], xmm6
	.seh_savexmm	xmm6, 0
	movaps	XMMWORD PTR 16[rsp], xmm7
	.seh_savexmm	xmm7, 16
	movaps	XMMWORD PTR 32[rsp], xmm8
	.seh_savexmm	xmm8, 32
	movaps	XMMWORD PTR 48[rsp], xmm9
	.seh_savexmm	xmm9, 48
	.seh_endprologue
	mov	eax, 1431655765
	movd	xmm4, eax
	mov	eax, 858993459
	movdqa	xmm1, XMMWORD PTR 16[rcx]
	movdqa	xmm8, XMMWORD PTR [rcx]
	pshufd	xmm4, xmm4, 0
	movdqa	xmm5, XMMWORD PTR 32[rcx]
	movdqa	xmm2, XMMWORD PTR 80[rcx]
	movdqa	xmm0, xmm1
	movdqa	xmm9, XMMWORD PTR 64[rcx]
	movdqa	xmm7, XMMWORD PTR 112[rcx]
	psrld	xmm0, 1
	movdqa	xmm6, XMMWORD PTR 96[rcx]
	pxor	xmm0, xmm8
	mov	rdx, rcx
	lea	r9, 128[rcx]
	pand	xmm0, xmm4
	pxor	xmm8, xmm0
	pslld	xmm0, 1
	pxor	xmm0, xmm1
	movdqa	xmm1, XMMWORD PTR 48[rcx]
	movdqa	xmm3, xmm1
	psrld	xmm3, 1
	pxor	xmm3, xmm5
	pand	xmm3, xmm4
	pxor	xmm5, xmm3
	pslld	xmm3, 1
	pxor	xmm3, xmm1
	movdqa	xmm1, xmm2
	psrld	xmm1, 1
	pxor	xmm1, xmm9
	pand	xmm1, xmm4
	pxor	xmm9, xmm1
	pslld	xmm1, 1
	pxor	xmm1, xmm2
	movdqa	xmm2, xmm7
	psrld	xmm2, 1
	pxor	xmm2, xmm6
	pand	xmm2, xmm4
	movdqa	xmm4, xmm5
	pxor	xmm6, xmm2
	psrld	xmm4, 2
	pslld	xmm2, 1
	pxor	xmm4, xmm8
	pxor	xmm2, xmm7
	movd	xmm7, eax
	mov	eax, 252645135
	pshufd	xmm7, xmm7, 0
	pand	xmm4, xmm7
	pxor	xmm8, xmm4
	pslld	xmm4, 2
	pxor	xmm4, xmm5
	movdqa	xmm5, xmm3
	psrld	xmm5, 2
	pxor	xmm5, xmm0
	pand	xmm5, xmm7
	pxor	xmm0, xmm5
	pslld	xmm5, 2
	pxor	xmm3, xmm5
	movdqa	xmm5, xmm6
	psrld	xmm5, 2
	pxor	xmm5, xmm9
	pand	xmm5, xmm7
	pxor	xmm9, xmm5
	pslld	xmm5, 2
	pxor	xmm5, xmm6
	movdqa	xmm6, xmm2
	psrld	xmm6, 2
	pxor	xmm6, xmm1
	pand	xmm6, xmm7
	movd	xmm7, eax
	pxor	xmm1, xmm6
	pslld	xmm6, 2
	pshufd	xmm7, xmm7, 0
	pxor	xmm2, xmm6
	movdqa	xmm6, xmm9
	psrld	xmm6, 4
	pxor	xmm6, xmm8
	pand	xmm6, xmm7
	pxor	xmm8, xmm6
	pslld	xmm6, 4
	pxor	xmm6, xmm9
	movaps	XMMWORD PTR [rcx], xmm8
	movaps	XMMWORD PTR 64[rcx], xmm6
	movdqa	xmm6, xmm1
	psrld	xmm6, 4
	pxor	xmm6, xmm0
	pand	xmm6, xmm7
	pxor	xmm0, xmm6
	pslld	xmm6, 4
	movaps	XMMWORD PTR 16[rcx], xmm0
	movdqa	xmm0, xmm5
	pxor	xmm6, xmm1
	psrld	xmm0, 4
	movaps	XMMWORD PTR 80[rcx], xmm6
	pxor	xmm0, xmm4
	pand	xmm0, xmm7
	pxor	xmm4, xmm0
	pslld	xmm0, 4
	pxor	xmm0, xmm5
	movaps	XMMWORD PTR 32[rcx], xmm4
	movaps	XMMWORD PTR 96[rcx], xmm0
	movdqa	xmm0, xmm2
	psrld	xmm0, 4
	pxor	xmm0, xmm3
	pand	xmm0, xmm7
	pxor	xmm3, xmm0
	pslld	xmm0, 4
	pxor	xmm0, xmm2
	movaps	XMMWORD PTR 48[rcx], xmm3
	movaps	XMMWORD PTR 112[rcx], xmm0
	.p2align 4
	.p2align 3
.L2:
	mov	eax, DWORD PTR [rdx]
	mov	r10d, DWORD PTR 8[rdx]
	add	rdx, 16
	mov	r8d, DWORD PTR -12[rdx]
	mov	r11d, DWORD PTR -4[rdx]
	mov	ecx, eax
	shr	ecx, 16
	xor	ecx, r10d
	movzx	ecx, cx
	xor	r10d, ecx
	sal	ecx, 16
	xor	ecx, eax
	mov	eax, r8d
	shr	eax, 16
	xor	eax, r11d
	movzx	eax, ax
	xor	r11d, eax
	sal	eax, 16
	xor	eax, r8d
	mov	r8d, ecx
	shr	r8d, 8
	xor	r8d, eax
	and	r8d, 16711935
	xor	eax, r8d
	sal	r8d, 8
	mov	DWORD PTR -12[rdx], eax
	mov	eax, r10d
	xor	r8d, ecx
	shr	eax, 8
	mov	DWORD PTR -16[rdx], r8d
	xor	eax, r11d
	and	eax, 16711935
	xor	r11d, eax
	sal	eax, 8
	xor	eax, r10d
	mov	DWORD PTR -4[rdx], r11d
	mov	DWORD PTR -8[rdx], eax
	cmp	rdx, r9
	jne	.L2
	movaps	xmm6, XMMWORD PTR [rsp]
	movaps	xmm7, XMMWORD PTR 16[rsp]
	movaps	xmm8, XMMWORD PTR 32[rsp]
	movaps	xmm9, XMMWORD PTR 48[rsp]
	add	rsp, 72
	ret
	.seh_endproc
	.p2align 4
	.def	"pack04_6";	.scl	3;	.type	32;	.endef
	.seh_proc	"pack04_6"
"pack04_6":
	.seh_endprologue
	mov	edx, DWORD PTR [rcx]
	mov	r9d, DWORD PTR 4[rcx]
	mov	rax, rcx
	mov	ecx, edx
	shr	ecx, 8
	mov	r8d, DWORD PTR 8[rax]
	mov	r10d, DWORD PTR 12[rax]
	xor	ecx, r9d
	movdqa	xmm2, XMMWORD PTR 16[rax]
	movdqa	xmm4, XMMWORD PTR 48[rax]
	and	ecx, 16711935
	xor	r9d, ecx
	sal	ecx, 8
	movdqa	xmm0, xmm2
	xor	ecx, edx
	psrld	xmm0, 1
	mov	edx, r8d
	shr	edx, 8
	xor	edx, r10d
	and	edx, 16711935
	xor	r10d, edx
	sal	edx, 8
	xor	edx, r8d
	mov	r8d, ecx
	shr	r8d, 16
	xor	r8d, edx
	movzx	r8d, r8w
	xor	edx, r8d
	sal	r8d, 16
	mov	DWORD PTR 8[rax], edx
	mov	edx, r9d
	xor	r8d, ecx
	mov	ecx, 1431655765
	shr	edx, 16
	mov	DWORD PTR [rax], r8d
	movd	xmm1, ecx
	mov	ecx, 858993459
	xor	edx, r10d
	pshufd	xmm1, xmm1, 0
	movd	xmm3, ecx
	mov	ecx, 252645135
	movzx	edx, dx
	pshufd	xmm3, xmm3, 0
	xor	r10d, edx
	sal	edx, 16
	xor	edx, r9d
	mov	DWORD PTR 12[rax], r10d
	mov	DWORD PTR 4[rax], edx
	movdqa	xmm5, XMMWORD PTR [rax]
	pxor	xmm0, xmm5
	pand	xmm0, xmm1
	movdqa	xmm1, XMMWORD PTR 32[rax]
	pxor	xmm5, xmm0
	pslld	xmm0, 1
	pxor	xmm0, xmm2
	movdqa	xmm2, xmm1
	psrld	xmm2, 2
	pxor	xmm2, xmm5
	pand	xmm2, xmm3
	pxor	xmm5, xmm2
	pslld	xmm2, 2
	pxor	xmm2, xmm1
	movdqa	xmm1, xmm4
	psrld	xmm1, 2
	pxor	xmm1, xmm0
	pand	xmm1, xmm3
	movdqa	xmm3, XMMWORD PTR 64[rax]
	pxor	xmm0, xmm1
	pslld	xmm1, 2
	psrld	xmm3, 4
	pxor	xmm1, xmm4
	movd	xmm4, ecx
	pxor	xmm3, xmm5
	pshufd	xmm4, xmm4, 0
	pand	xmm3, xmm4
	pxor	xmm5, xmm3
	pslld	xmm3, 4
	pxor	xmm3, XMMWORD PTR 64[rax]
	movaps	XMMWORD PTR [rax], xmm5
	movdqa	xmm5, XMMWORD PTR 80[rax]
	movaps	XMMWORD PTR 64[rax], xmm3
	movdqa	xmm3, xmm5
	psrld	xmm3, 4
	pxor	xmm3, xmm0
	pand	xmm3, xmm4
	pxor	xmm0, xmm3
	pslld	xmm3, 4
	pxor	xmm3, xmm5
	movaps	XMMWORD PTR 16[rax], xmm0
	movaps	XMMWORD PTR 80[rax], xmm3
	movdqa	xmm3, XMMWORD PTR 96[rax]
	movdqa	xmm0, xmm3
	psrld	xmm0, 4
	pxor	xmm0, xmm2
	pand	xmm0, xmm4
	pxor	xmm2, xmm0
	pslld	xmm0, 4
	movaps	XMMWORD PTR 32[rax], xmm2
	movdqa	xmm2, XMMWORD PTR 112[rax]
	pxor	xmm0, xmm3
	movaps	XMMWORD PTR 96[rax], xmm0
	movdqa	xmm0, xmm2
	psrld	xmm0, 4
	pxor	xmm0, xmm1
	pand	xmm0, xmm4
	pxor	xmm1, xmm0
	pslld	xmm0, 4
	pxor	xmm0, xmm2
	movaps	XMMWORD PTR 48[rax], xmm1
	movaps	XMMWORD PTR 112[rax], xmm0
	ret
	.seh_endproc
	.p2align 4
	.def	"aegis256_keystream_packed";	.scl	3;	.type	32;	.endef
	.seh_proc	"aegis256_keystream_packed"
"aegis256_keystream_packed":
	sub	rsp, 152
	.seh_stackalloc	152
	.seh_endprologue
	mov	r11d, -2139062144
	movd	xmm3, r11d
	pshufd	xmm3, xmm3, 0
	mov	r9, rcx
	lea	rcx, 31[rsp]
	lea	r8, 128[rdx]
	and	rcx, -32
	mov	rax, rcx
	.p2align 4
	.p2align 3
.L7:
	movdqa	xmm1, XMMWORD PTR [rdx]
	add	rdx, 16
	add	rax, 16
	movdqa	xmm0, xmm1
	movdqa	xmm2, xmm1
	pslld	xmm2, 3
	pslld	xmm0, 2
	pand	xmm0, xmm2
	movdqa	xmm2, xmm1
	pslld	xmm2, 1
	pxor	xmm0, xmm2
	movdqa	xmm2, xmm1
	pslld	xmm2, 4
	pslld	xmm1, 5
	pxor	xmm1, xmm2
	pxor	xmm0, xmm1
	pand	xmm0, xmm3
	movaps	XMMWORD PTR -16[rax], xmm0
	cmp	rdx, r8
	jne	.L7
	movdqa	xmm2, XMMWORD PTR 80[rcx]
	movdqa	xmm0, XMMWORD PTR 16[rcx]
	mov	eax, 252645135
	movd	xmm4, eax
	movdqa	xmm1, XMMWORD PTR [rcx]
	movdqa	xmm5, XMMWORD PTR 32[rcx]
	mov	eax, 858993459
	psrld	xmm2, 4
	pshufd	xmm4, xmm4, 0
	movdqa	xmm3, XMMWORD PTR 48[rcx]
	pxor	xmm2, xmm0
	pand	xmm2, xmm4
	pxor	xmm2, xmm0
	movdqa	xmm0, XMMWORD PTR 64[rcx]
	psrld	xmm0, 4
	pxor	xmm0, xmm1
	pand	xmm0, xmm4
	pxor	xmm0, xmm1
	movdqa	xmm1, XMMWORD PTR 96[rcx]
	psrld	xmm1, 4
	pxor	xmm1, xmm5
	pand	xmm1, xmm4
	pxor	xmm1, xmm5
	movd	xmm5, eax
	mov	eax, 1431655765
	psrld	xmm1, 2
	pshufd	xmm5, xmm5, 0
	pxor	xmm1, xmm0
	pand	xmm1, xmm5
	pxor	xmm1, xmm0
	movdqa	xmm0, XMMWORD PTR 112[rcx]
	psrld	xmm0, 4
	pxor	xmm0, xmm3
	pand	xmm0, xmm4
	pxor	xmm0, xmm3
	psrld	xmm0, 2
	pxor	xmm0, xmm2
	pand	xmm0, xmm5
	pxor	xmm0, xmm2
	movd	xmm2, eax
	psrld	xmm0, 1
	pshufd	xmm2, xmm2, 0
	pxor	xmm0, xmm1
	pand	xmm0, xmm2
	pxor	xmm0, xmm1
	pshufd	xmm1, xmm0, 255
	movd	r10d, xmm1
	pshufd	xmm1, xmm0, 85
	movd	eax, xmm1
	movdqa	xmm1, xmm0
	mov	edx, eax
	punpckhdq	xmm1, xmm0
	shr	edx, 16
	movd	r11d, xmm1
	xor	edx, r10d
	movzx	edx, dx
	xor	r10d, edx
	sal	edx, 16
	xor	edx, eax
	movd	eax, xmm0
	mov	r8d, eax
	shr	r8d, 16
	xor	r8d, r11d
	movzx	r8d, r8w
	xor	r11d, r8d
	sal	r8d, 16
	xor	eax, r8d
	mov	r8d, r11d
	shr	r8d, 8
	xor	r8d, r10d
	and	r8d, 16711935
	xor	r10d, r8d
	sal	r8d, 8
	xor	r8d, r11d
	mov	DWORD PTR 12[rcx], r10d
	mov	DWORD PTR 8[rcx], r8d
	mov	r8d, eax
	shr	r8d, 8
	xor	r8d, edx
	and	r8d, 16711935
	xor	edx, r8d
	sal	r8d, 8
	xor	r8d, eax
	mov	DWORD PTR 4[rcx], edx
	mov	DWORD PTR [rcx], r8d
	movdqa	xmm0, XMMWORD PTR [rcx]
	movaps	XMMWORD PTR [r9], xmm0
	add	rsp, 152
	ret
	.seh_endproc
	.p2align 4
	.def	"aegis_round_packed";	.scl	3;	.type	32;	.endef
	.seh_proc	"aegis_round_packed"
"aegis_round_packed":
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
	sub	rsp, 520
	.seh_stackalloc	520
	movaps	XMMWORD PTR 352[rsp], xmm6
	.seh_savexmm	xmm6, 352
	movaps	XMMWORD PTR 368[rsp], xmm7
	.seh_savexmm	xmm7, 368
	movaps	XMMWORD PTR 384[rsp], xmm8
	.seh_savexmm	xmm8, 384
	movaps	XMMWORD PTR 400[rsp], xmm9
	.seh_savexmm	xmm9, 400
	movaps	XMMWORD PTR 416[rsp], xmm10
	.seh_savexmm	xmm10, 416
	movaps	XMMWORD PTR 432[rsp], xmm11
	.seh_savexmm	xmm11, 432
	movaps	XMMWORD PTR 448[rsp], xmm12
	.seh_savexmm	xmm12, 448
	movaps	XMMWORD PTR 464[rsp], xmm13
	.seh_savexmm	xmm13, 464
	movaps	XMMWORD PTR 480[rsp], xmm14
	.seh_savexmm	xmm14, 480
	movaps	XMMWORD PTR 496[rsp], xmm15
	.seh_savexmm	xmm15, 496
	.seh_endprologue
	movdqa	xmm5, XMMWORD PTR 16[rcx]
	movdqa	xmm10, XMMWORD PTR 64[rcx]
	movdqa	xmm9, XMMWORD PTR 48[rcx]
	movdqa	xmm1, XMMWORD PTR 112[rcx]
	pxor	xmm10, xmm5
	movdqa	xmm2, XMMWORD PTR 80[rcx]
	movdqa	xmm3, XMMWORD PTR 32[rcx]
	movdqa	xmm13, xmm5
	movdqa	xmm11, xmm10
	movdqa	xmm7, xmm1
	movdqa	xmm4, XMMWORD PTR [rcx]
	movdqa	xmm0, XMMWORD PTR 96[rcx]
	pxor	xmm11, xmm9
	pxor	xmm2, xmm1
	pxor	xmm7, xmm5
	mov	QWORD PTR 600[rsp], rdx
	movdqa	xmm6, xmm11
	movaps	XMMWORD PTR [rsp], xmm7
	movdqa	xmm8, xmm3
	pxor	xmm13, xmm2
	pxor	xmm6, xmm2
	pxor	xmm8, xmm4
	pxor	xmm2, xmm3
	movdqa	xmm7, xmm6
	movdqa	xmm14, xmm11
	movdqa	xmm6, xmm3
	movdqa	xmm15, xmm7
	pxor	xmm11, xmm2
	pxor	xmm14, xmm1
	pxor	xmm6, xmm9
	pxor	xmm15, xmm8
	pxor	xmm1, xmm8
	pxor	xmm2, xmm0
	pxor	xmm0, xmm10
	movdqa	xmm12, xmm1
	movaps	XMMWORD PTR 16[rsp], xmm15
	pxor	xmm8, xmm0
	movdqa	xmm15, xmm13
	pxor	xmm3, xmm0
	movaps	XMMWORD PTR 96[rsp], xmm2
	pxor	xmm0, xmm9
	movdqa	xmm5, xmm6
	movdqa	xmm9, xmm4
	movaps	XMMWORD PTR 144[rsp], xmm15
	pxor	xmm9, xmm0
	pand	xmm5, xmm14
	pand	xmm2, xmm15
	movaps	XMMWORD PTR 176[rsp], xmm0
	movdqa	xmm15, xmm3
	movdqa	xmm10, xmm12
	movdqa	xmm3, xmm11
	movaps	XMMWORD PTR 80[rsp], xmm9
	pxor	xmm3, xmm8
	pand	xmm0, xmm7
	por	xmm10, xmm9
	movaps	XMMWORD PTR 160[rsp], xmm12
	movdqa	xmm4, xmm5
	movaps	XMMWORD PTR 112[rsp], xmm3
	pxor	xmm10, xmm0
	movdqa	xmm3, xmm12
	pxor	xmm4, xmm2
	pand	xmm3, xmm9
	pxor	xmm1, xmm7
	movdqa	xmm9, XMMWORD PTR 16[rsp]
	pxor	xmm10, xmm4
	movdqa	xmm4, XMMWORD PTR 80[rcx]
	pxor	xmm13, xmm12
	movaps	XMMWORD PTR 128[rsp], xmm1
	por	xmm9, xmm13
	movaps	XMMWORD PTR 32[rsp], xmm13
	movdqa	xmm1, xmm13
	pcmpeqd	xmm12, xmm12
	pand	xmm4, xmm15
	movdqa	xmm13, xmm9
	pxor	xmm1, xmm14
	movdqa	xmm0, xmm4
	pxor	xmm13, xmm3
	movdqa	xmm4, XMMWORD PTR 16[rsp]
	pand	xmm4, XMMWORD PTR 32[rsp]
	pxor	xmm0, xmm5
	lea	rax, 239[rsp]
	pxor	xmm13, xmm0
	and	rax, -32
	movdqa	xmm5, xmm13
	mov	r8, rax
	lea	r9, 128[rax]
	mov	r10, rax
	pxor	xmm5, xmm12
	movdqa	xmm0, xmm5
	movdqa	xmm5, XMMWORD PTR [rsp]
	por	xmm5, xmm11
	movdqa	xmm9, xmm5
	movdqa	xmm5, xmm4
	movdqa	xmm4, xmm0
	pxor	xmm9, xmm2
	movdqa	xmm2, XMMWORD PTR 112[rsp]
	pand	xmm2, xmm1
	pxor	xmm2, xmm3
	pxor	xmm9, xmm2
	movdqa	xmm2, XMMWORD PTR 128[rsp]
	pand	xmm0, xmm9
	por	xmm2, xmm8
	pxor	xmm5, xmm2
	movdqa	xmm2, XMMWORD PTR [rsp]
	pand	xmm2, xmm11
	pxor	xmm2, xmm3
	pxor	xmm5, xmm2
	pand	xmm4, xmm5
	pxor	xmm0, xmm5
	movdqa	xmm3, xmm4
	pand	xmm0, xmm10
	pxor	xmm3, xmm9
	pandn	xmm3, xmm10
	pxor	xmm3, xmm13
	pand	xmm1, xmm3
	movaps	XMMWORD PTR 64[rsp], xmm1
	movdqa	xmm1, xmm5
	pxor	xmm1, xmm12
	movdqa	xmm2, xmm1
	pand	xmm1, xmm13
	pand	xmm2, xmm10
	pxor	xmm0, xmm1
	pxor	xmm1, xmm10
	pxor	xmm2, xmm13
	pand	xmm8, xmm0
	pandn	xmm1, xmm9
	pand	xmm2, xmm9
	pxor	xmm1, xmm5
	pxor	xmm2, xmm4
	movdqa	xmm4, xmm3
	pand	xmm15, xmm1
	pand	xmm6, xmm2
	pxor	xmm4, xmm0
	pand	xmm14, xmm1
	pand	xmm11, xmm4
	pxor	xmm8, xmm6
	movaps	XMMWORD PTR 48[rsp], xmm4
	pand	xmm7, xmm2
	movaps	XMMWORD PTR 192[rsp], xmm11
	movdqa	xmm4, xmm8
	movdqa	xmm11, XMMWORD PTR 80[rsp]
	movdqa	xmm8, xmm0
	pxor	xmm8, xmm2
	pxor	xmm2, xmm1
	pand	xmm11, xmm8
	movaps	XMMWORD PTR 80[rsp], xmm11
	movdqa	xmm9, XMMWORD PTR 112[rsp]
	movdqa	xmm5, XMMWORD PTR 16[rsp]
	pand	xmm0, XMMWORD PTR 128[rsp]
	pxor	xmm0, XMMWORD PTR 64[rsp]
	movaps	XMMWORD PTR 16[rsp], xmm4
	pand	xmm9, xmm3
	pxor	xmm3, xmm1
	movdqa	xmm1, XMMWORD PTR 80[rsp]
	pand	xmm5, xmm3
	movdqa	xmm10, xmm3
	pxor	xmm9, xmm15
	pxor	xmm5, xmm6
	pxor	xmm10, xmm8
	pand	xmm3, XMMWORD PTR 32[rsp]
	movdqa	xmm6, XMMWORD PTR 144[rsp]
	pxor	xmm0, xmm14
	movdqa	xmm11, xmm5
	pand	xmm8, XMMWORD PTR 160[rsp]
	pand	xmm6, xmm10
	pand	xmm10, XMMWORD PTR 96[rsp]
	pxor	xmm7, xmm0
	pxor	xmm6, xmm4
	movdqa	xmm4, XMMWORD PTR 48[rsp]
	pand	xmm4, XMMWORD PTR [rsp]
	pxor	xmm11, xmm7
	pxor	xmm10, xmm15
	pxor	xmm7, xmm12
	movdqa	xmm13, xmm11
	movdqa	xmm15, XMMWORD PTR 176[rsp]
	movaps	XMMWORD PTR 32[rax], xmm7
	pxor	xmm13, xmm9
	pxor	xmm11, xmm10
	movdqa	xmm7, XMMWORD PTR 192[rsp]
	pand	xmm15, xmm2
	pand	xmm2, XMMWORD PTR 80[rcx]
	pxor	xmm9, xmm6
	pxor	xmm1, xmm15
	pxor	xmm6, xmm14
	pxor	xmm11, xmm12
	pxor	xmm0, xmm1
	pxor	xmm2, xmm10
	pxor	xmm5, xmm1
	movaps	XMMWORD PTR 112[rax], xmm11
	pxor	xmm0, xmm3
	movdqa	xmm3, XMMWORD PTR 64[rsp]
	pxor	xmm5, xmm12
	pxor	xmm2, xmm0
	movaps	XMMWORD PTR 96[rax], xmm5
	pxor	xmm3, xmm4
	movdqa	xmm4, XMMWORD PTR 80[rsp]
	pxor	xmm8, xmm2
	pxor	xmm3, xmm2
	pxor	xmm8, xmm12
	pxor	xmm4, xmm7
	pxor	xmm7, XMMWORD PTR 16[rsp]
	pxor	xmm3, xmm9
	movaps	XMMWORD PTR 16[rax], xmm8
	pxor	xmm4, xmm13
	pxor	xmm13, xmm0
	movaps	XMMWORD PTR [rax], xmm3
	movdqa	xmm0, xmm7
	pxor	xmm6, xmm13
	movaps	XMMWORD PTR 48[rax], xmm4
	pxor	xmm0, xmm15
	movaps	XMMWORD PTR 64[rax], xmm6
	movaps	XMMWORD PTR 80[rax], xmm0
	.p2align 5
	.p2align 4
	.p2align 3
.L10:
	ror	DWORD PTR 4[r10], 8
	rol	DWORD PTR 8[r10], 16
	rol	DWORD PTR 12[r10], 8
	add	r10, 16
	cmp	r10, r9
	jne	.L10
	mov	ebp, DWORD PTR 4[rax]
	mov	r14d, DWORD PTR 120[rax]
	mov	QWORD PTR 144[rsp], r9
	mov	r15d, DWORD PTR [rax]
	mov	r9d, DWORD PTR 8[rax]
	mov	QWORD PTR 600[rsp], rdx
	mov	r12d, DWORD PTR 124[rax]
	mov	esi, ebp
	mov	edx, r14d
	mov	r11d, DWORD PTR 116[rax]
	xor	esi, r9d
	mov	ebx, r15d
	mov	DWORD PTR 80[rsp], ebp
	mov	edi, DWORD PTR 12[rax]
	xor	edx, r12d
	xor	ebx, ebp
	mov	ebp, esi
	mov	r10d, DWORD PTR 112[rax]
	mov	DWORD PTR [rsp], ebx
	mov	r13d, ebp
	xor	ebx, edx
	mov	esi, DWORD PTR 12[rax]
	xor	ebx, r11d
	xor	r13d, edx
	xor	edi, r9d
	mov	DWORD PTR 96[rsp], r9d
	mov	DWORD PTR 112[rax], ebx
	mov	ebx, r13d
	mov	r9d, edi
	xor	esi, r15d
	xor	ebx, r10d
	mov	edi, r10d
	mov	DWORD PTR 32[rsp], ebp
	mov	r13d, DWORD PTR 96[rax]
	xor	edi, r11d
	mov	DWORD PTR 116[rax], ebx
	mov	ebx, r9d
	xor	r11d, r14d
	mov	QWORD PTR 128[rsp], r8
	mov	r8d, esi
	xor	ebx, edi
	mov	esi, edx
	mov	ebp, r8d
	xor	ebx, r12d
	mov	edx, DWORD PTR 108[rax]
	xor	r11d, r13d
	xor	ebp, edi
	mov	DWORD PTR 120[rax], ebx
	xor	edi, DWORD PTR [rsp]
	xor	r10d, r12d
	mov	ebx, ebp
	mov	ebp, DWORD PTR 104[rax]
	xor	r11d, DWORD PTR 32[rsp]
	mov	DWORD PTR 64[rsp], r15d
	xor	ebx, r14d
	mov	r15d, r13d
	mov	DWORD PTR 16[rsp], r9d
	mov	r9d, DWORD PTR 108[rax]
	mov	DWORD PTR 124[rax], ebx
	mov	ebx, DWORD PTR 100[rax]
	xor	edx, ebp
	xor	r10d, ebp
	xor	r11d, edx
	xor	r9d, r13d
	xor	r10d, r8d
	xor	edi, ebx
	xor	r15d, ebx
	mov	DWORD PTR 100[rax], r11d
	xor	edi, edx
	mov	DWORD PTR 112[rsp], r15d
	mov	r15d, edx
	mov	DWORD PTR 96[rax], edi
	xor	esi, DWORD PTR 16[rsp]
	xor	esi, ebx
	mov	r14d, DWORD PTR 112[rsp]
	mov	r12d, DWORD PTR 80[rax]
	mov	DWORD PTR 48[rsp], r8d
	xor	esi, r9d
	mov	edi, DWORD PTR 84[rax]
	mov	r13d, DWORD PTR 92[rax]
	mov	DWORD PTR 104[rax], esi
	mov	esi, DWORD PTR 88[rax]
	xor	r10d, r14d
	mov	r11d, r12d
	mov	DWORD PTR 108[rax], r10d
	mov	r10d, edi
	xor	r11d, edi
	mov	r8d, esi
	xor	r10d, esi
	xor	ebx, ebp
	xor	r8d, r13d
	xor	ebx, r12d
	xor	r14d, r10d
	xor	r10d, DWORD PTR 32[rsp]
	mov	DWORD PTR 112[rsp], r8d
	xor	ebx, DWORD PTR 112[rsp]
	mov	r8d, r12d
	xor	r14d, r13d
	mov	DWORD PTR 84[rax], ebx
	mov	ebx, r9d
	xor	r8d, r13d
	mov	r13d, DWORD PTR 76[rax]
	xor	ebx, r11d
	xor	r15d, r8d
	mov	r9d, DWORD PTR [rsp]
	xor	r8d, DWORD PTR 48[rsp]
	xor	ebx, esi
	mov	esi, DWORD PTR 68[rax]
	xor	r15d, edi
	mov	edi, DWORD PTR 64[rax]
	mov	DWORD PTR 92[rax], ebx
	mov	ebx, DWORD PTR 72[rax]
	xor	r11d, r9d
	mov	edx, esi
	xor	r10d, edi
	mov	DWORD PTR 88[rax], r15d
	mov	r15d, edi
	xor	edx, ebx
	xor	r15d, r13d
	xor	r11d, r13d
	mov	r12d, edi
	mov	ebp, edx
	mov	edx, ebx
	xor	r12d, esi
	mov	DWORD PTR 80[rax], r14d
	xor	edx, r13d
	xor	r11d, ebp
	mov	r13d, DWORD PTR 48[rax]
	xor	r10d, edx
	mov	DWORD PTR 64[rax], r11d
	mov	r11d, DWORD PTR 52[rax]
	mov	r14d, edx
	mov	DWORD PTR 68[rax], r10d
	mov	r10d, DWORD PTR 112[rsp]
	mov	edx, r13d
	xor	r10d, DWORD PTR 16[rsp]
	xor	edx, r11d
	mov	DWORD PTR 112[rsp], r15d
	xor	r10d, esi
	mov	edi, edx
	mov	edx, r11d
	xor	r10d, r15d
	mov	DWORD PTR 72[rax], r10d
	mov	r10d, r8d
	xor	r10d, ebx
	xor	r10d, r12d
	mov	DWORD PTR 76[rax], r10d
	mov	r10d, DWORD PTR 56[rax]
	mov	ebx, DWORD PTR 60[rax]
	xor	edx, r10d
	mov	esi, edx
	mov	edx, DWORD PTR 60[rax]
	xor	ebx, r10d
	xor	edx, r13d
	xor	r12d, r9d
	mov	r9d, DWORD PTR 32[rsp]
	xor	r12d, DWORD PTR 60[rax]
	xor	r12d, esi
	xor	r14d, DWORD PTR 16[rsp]
	mov	r15d, edx
	xor	ebp, r9d
	mov	DWORD PTR 48[rax], r12d
	mov	r12d, DWORD PTR 36[rax]
	xor	r14d, r11d
	xor	ebp, r13d
	xor	r14d, edx
	mov	r13d, DWORD PTR 32[rax]
	mov	r11d, DWORD PTR 112[rsp]
	xor	ebp, ebx
	mov	edx, r12d
	xor	r11d, DWORD PTR 48[rsp]
	mov	DWORD PTR 56[rax], r14d
	mov	DWORD PTR 52[rax], ebp
	mov	ebp, DWORD PTR 40[rax]
	xor	r11d, r10d
	mov	r14d, DWORD PTR 44[rax]
	xor	r11d, edi
	xor	edx, ebp
	mov	r8d, ebp
	mov	DWORD PTR 60[rax], r11d
	mov	r11d, r13d
	mov	r10d, edx
	mov	edx, r13d
	xor	r8d, r14d
	xor	r11d, r12d
	xor	edx, r14d
	xor	edi, r10d
	xor	esi, r8d
	xor	ebx, edx
	xor	edi, r14d
	xor	esi, r13d
	xor	ebx, r12d
	mov	DWORD PTR 32[rax], edi
	mov	edi, DWORD PTR 16[rax]
	mov	DWORD PTR 40[rax], ebx
	mov	ebx, r15d
	xor	ebx, r11d
	mov	DWORD PTR 36[rax], esi
	mov	esi, DWORD PTR 20[rax]
	mov	r12d, edi
	xor	ebx, ebp
	mov	ebp, DWORD PTR 28[rax]
	mov	DWORD PTR 44[rax], ebx
	mov	ebx, DWORD PTR 24[rax]
	xor	r12d, esi
	mov	r14d, esi
	mov	r15d, r12d
	mov	r12d, ebx
	xor	r14d, ebx
	xor	r12d, ebp
	xor	r11d, r14d
	mov	r13d, r12d
	mov	r12d, edi
	xor	r11d, ebp
	xor	r12d, ebp
	xor	r10d, r13d
	mov	DWORD PTR 16[rax], r11d
	xor	r10d, edi
	xor	r8d, r12d
	xor	edx, r15d
	mov	edi, r9d
	mov	DWORD PTR 20[rax], r10d
	mov	r10d, r8d
	xor	edi, r15d
	xor	r10d, esi
	mov	esi, -2139062144
	mov	DWORD PTR 24[rax], r10d
	mov	r10d, edx
	movd	xmm3, esi
	mov	esi, 2088533116
	xor	r10d, ebx
	mov	ebx, DWORD PTR 16[rsp]
	movd	xmm2, esi
	pshufd	xmm3, xmm3, 0
	mov	DWORD PTR 28[rax], r10d
	mov	r10d, DWORD PTR 12[rax]
	pshufd	xmm2, xmm2, 0
	xor	ebx, r14d
	xor	r10d, edi
	mov	DWORD PTR [rax], r10d
	mov	r10d, DWORD PTR 64[rsp]
	xor	r10d, ebx
	mov	DWORD PTR 4[rax], r10d
	mov	r10d, DWORD PTR 48[rsp]
	mov	ebp, DWORD PTR 80[rsp]
	mov	r8, QWORD PTR 128[rsp]
	xor	r10d, r13d
	mov	r9, QWORD PTR 144[rsp]
	mov	rdx, QWORD PTR 600[rsp]
	xor	r10d, ebp
	mov	DWORD PTR 8[rax], r10d
	mov	r10d, DWORD PTR [rsp]
	xor	r10d, r12d
	xor	r10d, DWORD PTR 96[rsp]
	mov	DWORD PTR 12[rax], r10d
	.p2align 6
	.p2align 4
	.p2align 3
.L11:
	movdqa	xmm0, XMMWORD PTR [rax]
	add	rax, 16
	movdqa	xmm1, xmm0
	psrld	xmm0, 1
	pslld	xmm1, 5
	pand	xmm0, xmm2
	pand	xmm1, xmm3
	por	xmm0, xmm1
	movaps	XMMWORD PTR -16[rax], xmm0
	cmp	r9, rax
	jne	.L11
	mov	QWORD PTR 600[rsp], rdx
	mov	rax, rcx
	lea	r9, 128[rcx]
	.p2align 5
	.p2align 4
	.p2align 3
.L12:
	movdqa	xmm0, XMMWORD PTR [rax]
	pxor	xmm0, XMMWORD PTR [r8]
	add	rax, 16
	add	r8, 16
	movaps	XMMWORD PTR -16[rax], xmm0
	cmp	rax, r9
	jne	.L12
	mov	QWORD PTR 600[rsp], rdx
	xor	eax, eax
	.p2align 5
	.p2align 4
	.p2align 3
.L13:
	mov	r8d, DWORD PTR [rdx+rax*4]
	xor	DWORD PTR [rcx+rax*4], r8d
	add	rax, 1
	cmp	rax, 32
	jne	.L13
	movaps	xmm6, XMMWORD PTR 352[rsp]
	movaps	xmm7, XMMWORD PTR 368[rsp]
	movaps	xmm8, XMMWORD PTR 384[rsp]
	movaps	xmm9, XMMWORD PTR 400[rsp]
	movaps	xmm10, XMMWORD PTR 416[rsp]
	movaps	xmm11, XMMWORD PTR 432[rsp]
	movaps	xmm12, XMMWORD PTR 448[rsp]
	movaps	xmm13, XMMWORD PTR 464[rsp]
	movaps	xmm14, XMMWORD PTR 480[rsp]
	movaps	xmm15, XMMWORD PTR 496[rsp]
	add	rsp, 520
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
	.def	"aegis256_mac";	.scl	3;	.type	32;	.endef
	.seh_proc	"aegis256_mac"
"aegis256_mac":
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
	sub	rsp, 312
	.seh_stackalloc	312
	.seh_endprologue
	mov	rdi, QWORD PTR 400[rsp]
	movdqa	xmm0, XMMWORD PTR [rdi]
	lea	rbx, 63[rsp]
	mov	r13, r8
	mov	rsi, r9
	mov	r12, rcx
	and	rbx, -32
	mov	rbp, rdx
	movaps	XMMWORD PTR 128[rbx], xmm0
	movdqa	xmm0, XMMWORD PTR 16[rdi]
	lea	rcx, 128[rbx]
	movaps	XMMWORD PTR 144[rbx], xmm0
	movdqa	xmm0, XMMWORD PTR 32[rdi]
	movaps	XMMWORD PTR 160[rbx], xmm0
	movdqa	xmm0, XMMWORD PTR 48[rdi]
	movaps	XMMWORD PTR 176[rbx], xmm0
	movdqa	xmm0, XMMWORD PTR 64[rdi]
	movaps	XMMWORD PTR 192[rbx], xmm0
	movdqa	xmm0, XMMWORD PTR 80[rdi]
	movaps	XMMWORD PTR 208[rbx], xmm0
	movdqa	xmm0, XMMWORD PTR 96[rdi]
	movaps	XMMWORD PTR 224[rbx], xmm0
	movdqa	xmm0, XMMWORD PTR 112[rdi]
	movaps	XMMWORD PTR 240[rbx], xmm0
	call	"unpack"
	pxor	xmm0, xmm0
	lea	edx, 0[0+r13*8]
	mov	rcx, rbx
	xor	edx, DWORD PTR 176[rbx]
	lea	eax, 0[0+rsi*8]
	shr	r13, 29
	movaps	XMMWORD PTR 16[rbx], xmm0
	xor	r13d, DWORD PTR 180[rbx]
	xor	eax, DWORD PTR 184[rbx]
	shr	rsi, 29
	mov	DWORD PTR [rbx], edx
	xor	esi, DWORD PTR 188[rbx]
	mov	DWORD PTR 4[rbx], r13d
	mov	DWORD PTR 12[rbx], esi
	mov	esi, 7
	mov	DWORD PTR 8[rbx], eax
	movaps	XMMWORD PTR 32[rbx], xmm0
	movaps	XMMWORD PTR 48[rbx], xmm0
	movaps	XMMWORD PTR 64[rbx], xmm0
	movaps	XMMWORD PTR 80[rbx], xmm0
	movaps	XMMWORD PTR 96[rbx], xmm0
	movaps	XMMWORD PTR 112[rbx], xmm0
	call	"pack04_6"
	.p2align 4
	.p2align 3
.L19:
	mov	rdx, rbx
	mov	rcx, rdi
	call	"aegis_round_packed"
	sub	rsi, 1
	jne	.L19
	call	"unpack"
	cmp	rbp, 16
	je	.L24
	cmp	rbp, 32
	jne	.L22
	movdqa	xmm0, XMMWORD PTR 32[rdi]
	pxor	xmm0, XMMWORD PTR 16[rdi]
	pxor	xmm0, XMMWORD PTR [rdi]
	movups	XMMWORD PTR [r12], xmm0
	movdqa	xmm0, XMMWORD PTR 64[rdi]
	pxor	xmm0, XMMWORD PTR 48[rdi]
	pxor	xmm0, XMMWORD PTR 80[rdi]
	movups	XMMWORD PTR 16[r12], xmm0
	add	rsp, 312
	pop	rbx
	pop	rsi
	pop	rdi
	pop	rbp
	pop	r12
	pop	r13
	ret
	.p2align 4,,10
	.p2align 3
.L22:
	mov	r8, rbp
	xor	edx, edx
	mov	rcx, r12
	add	rsp, 312
	pop	rbx
	pop	rsi
	pop	rdi
	pop	rbp
	pop	r12
	pop	r13
	jmp	"memset"
	.p2align 4,,10
	.p2align 3
.L24:
	movdqa	xmm0, XMMWORD PTR 32[rdi]
	movdqa	xmm1, XMMWORD PTR 64[rdi]
	pxor	xmm0, XMMWORD PTR 16[rdi]
	pxor	xmm1, XMMWORD PTR 48[rdi]
	pxor	xmm0, XMMWORD PTR [rdi]
	pxor	xmm1, XMMWORD PTR 80[rdi]
	pxor	xmm0, xmm1
	movups	XMMWORD PTR [r12], xmm0
	add	rsp, 312
	pop	rbx
	pop	rsi
	pop	rdi
	pop	rbp
	pop	r12
	pop	r13
	ret
	.seh_endproc
	.p2align 4
	.def	"aegis256_dec";	.scl	3;	.type	32;	.endef
	.seh_proc	"aegis256_dec"
"aegis256_dec":
	push	rdi
	.seh_pushreg	rdi
	push	rsi
	.seh_pushreg	rsi
	push	rbx
	.seh_pushreg	rbx
	sub	rsp, 208
	.seh_stackalloc	208
	movaps	XMMWORD PTR 192[rsp], xmm6
	.seh_savexmm	xmm6, 192
	.seh_endprologue
	movdqu	xmm6, XMMWORD PTR [rdx]
	mov	rdi, rcx
	mov	rdx, r8
	lea	rcx, 32[rsp]
	mov	rsi, r8
	call	"aegis256_keystream_packed"
	lea	rbx, 79[rsp]
	pxor	xmm6, XMMWORD PTR 32[rsp]
	pxor	xmm0, xmm0
	and	rbx, -32
	mov	rcx, rbx
	movaps	XMMWORD PTR 16[rbx], xmm0
	movaps	XMMWORD PTR 32[rbx], xmm0
	movaps	XMMWORD PTR 48[rbx], xmm0
	movaps	XMMWORD PTR 64[rbx], xmm0
	movaps	XMMWORD PTR 80[rbx], xmm0
	movaps	XMMWORD PTR 96[rbx], xmm0
	movaps	XMMWORD PTR 112[rbx], xmm0
	movaps	XMMWORD PTR [rbx], xmm6
	call	"pack04_6"
	mov	rdx, rbx
	mov	rcx, rsi
	call	"aegis_round_packed"
	movups	XMMWORD PTR [rdi], xmm6
	movaps	xmm6, XMMWORD PTR 192[rsp]
	add	rsp, 208
	pop	rbx
	pop	rsi
	pop	rdi
	ret
	.seh_endproc
	.p2align 4
	.def	"aegis256_enc";	.scl	3;	.type	32;	.endef
	.seh_proc	"aegis256_enc"
"aegis256_enc":
	push	rbp
	.seh_pushreg	rbp
	push	rdi
	.seh_pushreg	rdi
	push	rsi
	.seh_pushreg	rsi
	push	rbx
	.seh_pushreg	rbx
	sub	rsp, 216
	.seh_stackalloc	216
	movaps	XMMWORD PTR 192[rsp], xmm6
	.seh_savexmm	xmm6, 192
	.seh_endprologue
	mov	rdi, rcx
	mov	rbp, rdx
	lea	rcx, 32[rsp]
	mov	rdx, r8
	lea	rbx, 79[rsp]
	mov	rsi, r8
	call	"aegis256_keystream_packed"
	and	rbx, -32
	movdqu	xmm6, XMMWORD PTR 0[rbp]
	pxor	xmm0, xmm0
	mov	rcx, rbx
	movaps	XMMWORD PTR 16[rbx], xmm0
	movaps	XMMWORD PTR 32[rbx], xmm0
	movaps	XMMWORD PTR 48[rbx], xmm0
	movaps	XMMWORD PTR 64[rbx], xmm0
	movaps	XMMWORD PTR 80[rbx], xmm0
	movaps	XMMWORD PTR 96[rbx], xmm0
	movaps	XMMWORD PTR 112[rbx], xmm0
	movaps	XMMWORD PTR [rbx], xmm6
	call	"pack04_6"
	mov	rdx, rbx
	mov	rcx, rsi
	call	"aegis_round_packed"
	pxor	xmm6, XMMWORD PTR 32[rsp]
	movups	XMMWORD PTR [rdi], xmm6
	movaps	xmm6, XMMWORD PTR 192[rsp]
	add	rsp, 216
	pop	rbx
	pop	rsi
	pop	rdi
	pop	rbp
	ret
	.seh_endproc
	.p2align 4
	.def	"aegis256_declast";	.scl	3;	.type	32;	.endef
	.seh_proc	"aegis256_declast"
"aegis256_declast":
	push	rsi
	.seh_pushreg	rsi
	push	rbx
	.seh_pushreg	rbx
	sub	rsp, 232
	.seh_stackalloc	232
	.seh_endprologue
	pxor	xmm1, xmm1
	mov	rsi, r9
	lea	rbx, 111[rsp]
	mov	r9d, r8d
	mov	r10, rcx
	and	rbx, -32
	movaps	XMMWORD PTR 48[rsp], xmm1
	and	r9d, 63
	je	.L29
	xor	eax, eax
.L28:
	mov	ecx, eax
	add	eax, 1
	movzx	r11d, BYTE PTR [rdx+rcx]
	mov	BYTE PTR 48[rsp+rcx], r11b
	cmp	eax, r9d
	jb	.L28
.L29:
	movdqa	xmm1, XMMWORD PTR 48[rsp]
	mov	rdx, rsi
	lea	rcx, 64[rsp]
	mov	QWORD PTR 272[rsp], r8
	mov	QWORD PTR 256[rsp], r10
	movaps	XMMWORD PTR 32[rsp], xmm1
	call	"aegis256_keystream_packed"
	mov	eax, 16
	movdqa	xmm1, XMMWORD PTR 32[rsp]
	mov	r8, QWORD PTR 272[rsp]
	pxor	xmm1, XMMWORD PTR 64[rsp]
	pxor	xmm0, xmm0
	mov	r10, QWORD PTR 256[rsp]
	sub	rax, r8
	lea	rdx, 48[rsp+r8]
	cmp	eax, 64
	movaps	XMMWORD PTR 48[rsp], xmm1
	movdqa	xmm1, xmm0
	jnb	.L30
	test	al, 32
	jne	.L60
	test	al, 16
	jne	.L61
	test	al, 8
	jne	.L62
	test	al, 4
	jne	.L63
	test	eax, eax
	je	.L31
	mov	BYTE PTR [rdx], 0
	test	al, 2
	jne	.L64
.L31:
	cmp	r8d, 64
	jnb	.L39
	test	r8b, 32
	jne	.L65
	test	r8b, 16
	jne	.L66
	test	r8b, 8
	jne	.L67
	test	r8b, 4
	jne	.L68
	test	r8d, r8d
	je	.L40
	movzx	eax, BYTE PTR 48[rsp]
	mov	BYTE PTR [r10], al
	test	r8b, 2
	je	.L40
	mov	r8d, r8d
	movzx	eax, WORD PTR 46[rsp+r8]
	mov	WORD PTR -2[r10+r8], ax
.L40:
	movaps	XMMWORD PTR 16[rbx], xmm0
	mov	rcx, rbx
	movaps	XMMWORD PTR 32[rbx], xmm0
	movaps	XMMWORD PTR 48[rbx], xmm0
	movaps	XMMWORD PTR 64[rbx], xmm0
	movaps	XMMWORD PTR 80[rbx], xmm0
	movaps	XMMWORD PTR 96[rbx], xmm0
	movaps	XMMWORD PTR 112[rbx], xmm0
	movdqa	xmm0, XMMWORD PTR 48[rsp]
	movaps	XMMWORD PTR [rbx], xmm0
	call	"pack04_6"
	mov	rdx, rbx
	mov	rcx, rsi
	call	"aegis_round_packed"
	nop
	add	rsp, 232
	pop	rbx
	pop	rsi
	ret
	.p2align 4,,10
	.p2align 3
.L30:
	mov	ecx, eax
	sub	eax, 1
	movups	XMMWORD PTR -64[rdx+rcx], xmm0
	movups	XMMWORD PTR -48[rdx+rcx], xmm0
	movups	XMMWORD PTR -32[rdx+rcx], xmm0
	movups	XMMWORD PTR -16[rdx+rcx], xmm0
	cmp	eax, 64
	jb	.L31
	and	eax, -64
	xor	ecx, ecx
.L37:
	mov	r9d, ecx
	add	ecx, 64
	movups	XMMWORD PTR [rdx+r9], xmm1
	movups	XMMWORD PTR 16[rdx+r9], xmm1
	movups	XMMWORD PTR 32[rdx+r9], xmm1
	movups	XMMWORD PTR 48[rdx+r9], xmm1
	cmp	ecx, eax
	jb	.L37
	jmp	.L31
	.p2align 4,,10
	.p2align 3
.L39:
	mov	edx, r8d
	sub	r8d, 1
	lea	rax, [r10+rdx]
	lea	rdx, 48[rsp+rdx]
	movdqu	xmm1, XMMWORD PTR -64[rdx]
	movups	XMMWORD PTR -64[rax], xmm1
	movdqu	xmm1, XMMWORD PTR -48[rdx]
	movups	XMMWORD PTR -48[rax], xmm1
	movdqu	xmm1, XMMWORD PTR -32[rdx]
	movups	XMMWORD PTR -32[rax], xmm1
	movdqu	xmm1, XMMWORD PTR -16[rdx]
	movups	XMMWORD PTR -16[rax], xmm1
	cmp	r8d, 64
	jb	.L40
	and	r8d, -64
	xor	edx, edx
.L46:
	mov	eax, edx
	add	edx, 64
	movdqu	xmm4, XMMWORD PTR 48[rsp+rax]
	movdqu	xmm3, XMMWORD PTR 64[rsp+rax]
	movdqu	xmm2, XMMWORD PTR 80[rsp+rax]
	movdqu	xmm1, XMMWORD PTR 96[rsp+rax]
	movups	XMMWORD PTR [r10+rax], xmm4
	movups	XMMWORD PTR 16[r10+rax], xmm3
	movups	XMMWORD PTR 32[r10+rax], xmm2
	movups	XMMWORD PTR 48[r10+rax], xmm1
	cmp	edx, r8d
	jb	.L46
	jmp	.L40
.L64:
	mov	eax, eax
	xor	ecx, ecx
	mov	WORD PTR -2[rdx+rax], cx
	jmp	.L31
	.p2align 4,,10
	.p2align 3
.L60:
	mov	eax, eax
	movups	XMMWORD PTR [rdx], xmm0
	movups	XMMWORD PTR 16[rdx], xmm0
	movups	XMMWORD PTR -32[rax+rdx], xmm0
	movups	XMMWORD PTR -16[rax+rdx], xmm0
	jmp	.L31
	.p2align 4,,10
	.p2align 3
.L61:
	mov	eax, eax
	movups	XMMWORD PTR [rdx], xmm0
	movups	XMMWORD PTR -16[rdx+rax], xmm0
	jmp	.L31
	.p2align 4,,10
	.p2align 3
.L62:
	mov	eax, eax
	mov	QWORD PTR [rdx], 0
	mov	QWORD PTR -8[rdx+rax], 0
	jmp	.L31
	.p2align 4,,10
	.p2align 3
.L63:
	mov	eax, eax
	mov	DWORD PTR [rdx], 0
	mov	DWORD PTR -4[rdx+rax], 0
	jmp	.L31
	.p2align 4,,10
	.p2align 3
.L65:
	movdqu	xmm1, XMMWORD PTR 48[rsp]
	mov	r8d, r8d
	lea	rdx, 80[rsp+r8]
	movups	XMMWORD PTR [r10], xmm1
	movdqu	xmm1, XMMWORD PTR 64[rsp]
	movups	XMMWORD PTR 16[r10], xmm1
	movdqu	xmm1, XMMWORD PTR -64[rdx]
	movups	XMMWORD PTR -32[r10+r8], xmm1
	movdqu	xmm1, XMMWORD PTR -48[rdx]
	movups	XMMWORD PTR -16[r10+r8], xmm1
	jmp	.L40
.L66:
	movdqu	xmm1, XMMWORD PTR 48[rsp]
	mov	r8d, r8d
	movups	XMMWORD PTR [r10], xmm1
	movdqu	xmm1, XMMWORD PTR 32[rsp+r8]
	movups	XMMWORD PTR -16[r10+r8], xmm1
	jmp	.L40
.L67:
	mov	rax, QWORD PTR 48[rsp]
	mov	r8d, r8d
	mov	QWORD PTR [r10], rax
	mov	rax, QWORD PTR 40[rsp+r8]
	mov	QWORD PTR -8[r10+r8], rax
	jmp	.L40
.L68:
	mov	eax, DWORD PTR 48[rsp]
	mov	r8d, r8d
	mov	DWORD PTR [r10], eax
	mov	eax, DWORD PTR 44[rsp+r8]
	mov	DWORD PTR -4[r10+r8], eax
	jmp	.L40
	.seh_endproc
	.p2align 4
	.def	"aegis256_init";	.scl	3;	.type	32;	.endef
	.seh_proc	"aegis256_init"
"aegis256_init":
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
	sub	rsp, 632
	.seh_stackalloc	632
	movaps	XMMWORD PTR 560[rsp], xmm6
	.seh_savexmm	xmm6, 560
	movaps	XMMWORD PTR 576[rsp], xmm7
	.seh_savexmm	xmm7, 576
	movaps	XMMWORD PTR 592[rsp], xmm8
	.seh_savexmm	xmm8, 592
	movaps	XMMWORD PTR 608[rsp], xmm9
	.seh_savexmm	xmm9, 608
	.seh_endprologue
	movdqa	xmm0, XMMWORD PTR .LC5[rip]
	movdqa	xmm1, XMMWORD PTR .LC6[rip]
	pxor	xmm6, xmm6
	movdqu	xmm2, XMMWORD PTR [rcx]
	movdqu	xmm9, XMMWORD PTR 16[rcx]
	movdqu	xmm8, XMMWORD PTR [rdx]
	movdqu	xmm7, XMMWORD PTR 16[rdx]
	pxor	xmm8, xmm2
	pxor	xmm7, xmm9
	lea	r12, 63[rsp]
	movaps	XMMWORD PTR 32[r8], xmm0
	pxor	xmm0, xmm9
	mov	rbp, r8
	and	r12, -32
	movaps	XMMWORD PTR 48[r8], xmm1
	pxor	xmm1, xmm2
	lea	rdi, 384[r12]
	movaps	XMMWORD PTR [r8], xmm8
	lea	rbx, 256[r12]
	movups	XMMWORD PTR 96[r8], xmm6
	mov	rcx, rdi
	lea	rsi, 128[r12]
	movups	XMMWORD PTR 112[r8], xmm6
	movaps	XMMWORD PTR 16[r8], xmm7
	movaps	XMMWORD PTR 64[r8], xmm1
	movaps	XMMWORD PTR 80[r8], xmm0
	movaps	XMMWORD PTR 384[r12], xmm2
	movaps	XMMWORD PTR 400[r12], xmm6
	movaps	XMMWORD PTR 416[r12], xmm6
	movaps	XMMWORD PTR 432[r12], xmm6
	movaps	XMMWORD PTR 448[r12], xmm6
	movaps	XMMWORD PTR 464[r12], xmm6
	movaps	XMMWORD PTR 480[r12], xmm6
	movaps	XMMWORD PTR 496[r12], xmm6
	call	"pack04_6"
	mov	rcx, rbx
	movaps	XMMWORD PTR 272[r12], xmm6
	movaps	XMMWORD PTR 288[r12], xmm6
	movaps	XMMWORD PTR 304[r12], xmm6
	movaps	XMMWORD PTR 320[r12], xmm6
	movaps	XMMWORD PTR 336[r12], xmm6
	movaps	XMMWORD PTR 352[r12], xmm6
	movaps	XMMWORD PTR 368[r12], xmm6
	movaps	XMMWORD PTR 256[r12], xmm9
	call	"pack04_6"
	mov	rcx, rsi
	movaps	XMMWORD PTR 144[r12], xmm6
	movaps	XMMWORD PTR 160[r12], xmm6
	movaps	XMMWORD PTR 176[r12], xmm6
	movaps	XMMWORD PTR 192[r12], xmm6
	movaps	XMMWORD PTR 208[r12], xmm6
	movaps	XMMWORD PTR 224[r12], xmm6
	movaps	XMMWORD PTR 240[r12], xmm6
	movaps	XMMWORD PTR 128[r12], xmm8
	call	"pack04_6"
	mov	rcx, r12
	movaps	XMMWORD PTR [r12], xmm7
	movaps	XMMWORD PTR 16[r12], xmm6
	movaps	XMMWORD PTR 32[r12], xmm6
	movaps	XMMWORD PTR 48[r12], xmm6
	movaps	XMMWORD PTR 64[r12], xmm6
	movaps	XMMWORD PTR 80[r12], xmm6
	movaps	XMMWORD PTR 96[r12], xmm6
	movaps	XMMWORD PTR 112[r12], xmm6
	call	"pack04_6"
	mov	rcx, rbp
	lea	r9, 128[rbp]
	.p2align 4
	.p2align 3
.L70:
	mov	eax, DWORD PTR [rcx]
	mov	r8d, DWORD PTR 4[rcx]
	add	rcx, 16
	mov	r11d, DWORD PTR -8[rcx]
	mov	r10d, DWORD PTR -4[rcx]
	mov	edx, eax
	shr	edx, 8
	xor	edx, r8d
	and	edx, 16711935
	xor	r8d, edx
	sal	edx, 8
	xor	edx, eax
	mov	eax, r11d
	shr	eax, 8
	xor	eax, r10d
	and	eax, 16711935
	xor	r10d, eax
	sal	eax, 8
	xor	eax, r11d
	mov	r11d, edx
	shr	r11d, 16
	xor	r11d, eax
	movzx	r11d, r11w
	xor	eax, r11d
	sal	r11d, 16
	mov	DWORD PTR -8[rcx], eax
	mov	eax, r8d
	xor	r11d, edx
	shr	eax, 16
	mov	DWORD PTR -16[rcx], r11d
	xor	eax, r10d
	movzx	eax, ax
	xor	r10d, eax
	sal	eax, 16
	xor	eax, r8d
	mov	DWORD PTR -4[rcx], r10d
	mov	DWORD PTR -12[rcx], eax
	cmp	r9, rcx
	jne	.L70
	movdqa	xmm1, XMMWORD PTR 16[rbp]
	movdqa	xmm8, XMMWORD PTR 0[rbp]
	mov	eax, 1431655765
	mov	r13d, 4
	movd	xmm4, eax
	movdqa	xmm5, XMMWORD PTR 32[rbp]
	movdqa	xmm2, XMMWORD PTR 80[rbp]
	mov	eax, 858993459
	movdqa	xmm0, xmm1
	pshufd	xmm4, xmm4, 0
	movdqa	xmm9, XMMWORD PTR 64[rbp]
	movdqa	xmm7, XMMWORD PTR 112[rbp]
	psrld	xmm0, 1
	movdqa	xmm6, XMMWORD PTR 96[rbp]
	pxor	xmm0, xmm8
	pand	xmm0, xmm4
	pxor	xmm8, xmm0
	pslld	xmm0, 1
	pxor	xmm0, xmm1
	movdqa	xmm1, XMMWORD PTR 48[rbp]
	movdqa	xmm3, xmm1
	psrld	xmm3, 1
	pxor	xmm3, xmm5
	pand	xmm3, xmm4
	pxor	xmm5, xmm3
	pslld	xmm3, 1
	pxor	xmm3, xmm1
	movdqa	xmm1, xmm2
	psrld	xmm1, 1
	pxor	xmm1, xmm9
	pand	xmm1, xmm4
	pxor	xmm9, xmm1
	pslld	xmm1, 1
	pxor	xmm1, xmm2
	movdqa	xmm2, xmm7
	psrld	xmm2, 1
	pxor	xmm2, xmm6
	pand	xmm2, xmm4
	movdqa	xmm4, xmm5
	pxor	xmm6, xmm2
	psrld	xmm4, 2
	pslld	xmm2, 1
	pxor	xmm4, xmm8
	pxor	xmm2, xmm7
	movd	xmm7, eax
	mov	eax, 252645135
	pshufd	xmm7, xmm7, 0
	pand	xmm4, xmm7
	pxor	xmm8, xmm4
	pslld	xmm4, 2
	pxor	xmm4, xmm5
	movdqa	xmm5, xmm3
	psrld	xmm5, 2
	pxor	xmm5, xmm0
	pand	xmm5, xmm7
	pxor	xmm0, xmm5
	pslld	xmm5, 2
	pxor	xmm3, xmm5
	movdqa	xmm5, xmm6
	psrld	xmm5, 2
	pxor	xmm5, xmm9
	pand	xmm5, xmm7
	pxor	xmm9, xmm5
	pslld	xmm5, 2
	pxor	xmm5, xmm6
	movdqa	xmm6, xmm2
	psrld	xmm6, 2
	pxor	xmm6, xmm1
	pand	xmm6, xmm7
	movd	xmm7, eax
	pxor	xmm1, xmm6
	pslld	xmm6, 2
	pshufd	xmm7, xmm7, 0
	pxor	xmm2, xmm6
	movdqa	xmm6, xmm9
	psrld	xmm6, 4
	pxor	xmm6, xmm8
	pand	xmm6, xmm7
	pxor	xmm8, xmm6
	pslld	xmm6, 4
	pxor	xmm6, xmm9
	movaps	XMMWORD PTR 0[rbp], xmm8
	movaps	XMMWORD PTR 64[rbp], xmm6
	movdqa	xmm6, xmm1
	psrld	xmm6, 4
	pxor	xmm6, xmm0
	pand	xmm6, xmm7
	pxor	xmm0, xmm6
	pslld	xmm6, 4
	movaps	XMMWORD PTR 16[rbp], xmm0
	movdqa	xmm0, xmm5
	pxor	xmm6, xmm1
	psrld	xmm0, 4
	movaps	XMMWORD PTR 80[rbp], xmm6
	pxor	xmm0, xmm4
	pand	xmm0, xmm7
	pxor	xmm4, xmm0
	pslld	xmm0, 4
	pxor	xmm0, xmm5
	movaps	XMMWORD PTR 32[rbp], xmm4
	movaps	XMMWORD PTR 96[rbp], xmm0
	movdqa	xmm0, xmm2
	psrld	xmm0, 4
	pxor	xmm0, xmm3
	pand	xmm0, xmm7
	pxor	xmm3, xmm0
	pslld	xmm0, 4
	pxor	xmm0, xmm2
	movaps	XMMWORD PTR 48[rbp], xmm3
	movaps	XMMWORD PTR 112[rbp], xmm0
.L71:
	mov	rcx, rbp
	mov	rdx, rdi
	call	"aegis_round_packed"
	mov	rdx, rbx
	call	"aegis_round_packed"
	mov	rdx, rsi
	call	"aegis_round_packed"
	mov	rdx, r12
	call	"aegis_round_packed"
	sub	r13d, 1
	jne	.L71
	movaps	xmm6, XMMWORD PTR 560[rsp]
	movaps	xmm7, XMMWORD PTR 576[rsp]
	movaps	xmm8, XMMWORD PTR 592[rsp]
	movaps	xmm9, XMMWORD PTR 608[rsp]
	add	rsp, 632
	pop	rbx
	pop	rsi
	pop	rdi
	pop	rbp
	pop	r12
	pop	r13
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_aegis_upstream_keybytes"
	.def	"cf_aegis_upstream_keybytes";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_aegis_upstream_keybytes"
"cf_aegis_upstream_keybytes":
	.seh_endprologue
	mov	eax, 32
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_aegis_upstream_npubbytes"
	.def	"cf_aegis_upstream_npubbytes";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_aegis_upstream_npubbytes"
"cf_aegis_upstream_npubbytes":
	.seh_endprologue
	mov	eax, 32
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_aegis_upstream_abytes_min"
	.def	"cf_aegis_upstream_abytes_min";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_aegis_upstream_abytes_min"
"cf_aegis_upstream_abytes_min":
	.seh_endprologue
	mov	eax, 16
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_aegis_upstream_abytes_max"
	.def	"cf_aegis_upstream_abytes_max";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_aegis_upstream_abytes_max"
"cf_aegis_upstream_abytes_max":
	.seh_endprologue
	mov	eax, 32
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_aegis_upstream_encrypt_detached"
	.def	"cf_aegis_upstream_encrypt_detached";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_aegis_upstream_encrypt_detached"
"cf_aegis_upstream_encrypt_detached":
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
	sub	rsp, 408
	.seh_stackalloc	408
	movaps	XMMWORD PTR 368[rsp], xmm6
	.seh_savexmm	xmm6, 368
	movaps	XMMWORD PTR 384[rsp], xmm7
	.seh_savexmm	xmm7, 384
	.seh_endprologue
	pxor	xmm7, xmm7
	mov	rdi, QWORD PTR 528[rsp]
	mov	rbp, QWORD PTR 512[rsp]
	mov	r12, QWORD PTR 520[rsp]
	lea	rbx, 127[rsp]
	mov	QWORD PTR 480[rsp], rcx
	mov	r13, r9
	mov	rcx, QWORD PTR 544[rsp]
	and	rbx, -32
	mov	QWORD PTR 488[rsp], rdx
	mov	rdx, QWORD PTR 536[rsp]
	lea	rsi, 128[rbx]
	mov	QWORD PTR 496[rsp], r8
	mov	r8, rsi
	call	"aegis256_init"
	cmp	rdi, 15
	jbe	.L98
	mov	r14d, 16
	lea	r15, 16[rbx]
	.p2align 4
	.p2align 3
.L80:
	movdqu	xmm0, XMMWORD PTR -16[r12+r14]
	movaps	XMMWORD PTR [r15], xmm7
	mov	rcx, rbx
	movaps	XMMWORD PTR 16[r15], xmm7
	movaps	XMMWORD PTR 32[r15], xmm7
	movaps	XMMWORD PTR 48[r15], xmm7
	movaps	XMMWORD PTR 64[r15], xmm7
	movaps	XMMWORD PTR 80[r15], xmm7
	movaps	XMMWORD PTR 96[r15], xmm7
	movaps	XMMWORD PTR [rbx], xmm0
	call	"pack04_6"
	mov	rdx, rbx
	mov	rcx, rsi
	call	"aegis_round_packed"
	mov	rdx, r14
	add	r14, 16
	cmp	rdi, r14
	jnb	.L80
.L79:
	mov	rax, rdi
	and	eax, 15
	jne	.L120
	cmp	rbp, 15
	jbe	.L99
.L122:
	mov	rax, QWORD PTR 480[rsp]
	mov	r15d, 16
	lea	r12, -16[r13]
	lea	rbx, -16[rax]
	.p2align 4
	.p2align 3
.L85:
	lea	rdx, [r12+r15]
	lea	rcx, [rbx+r15]
	mov	r8, rsi
	call	"aegis256_enc"
	mov	r9, r15
	add	r15, 16
	cmp	rbp, r15
	jnb	.L85
	mov	rbx, rbp
	and	ebx, 15
	jne	.L121
.L86:
	mov	QWORD PTR 32[rsp], rsi
	mov	rdx, QWORD PTR 496[rsp]
	mov	r9, rbp
	mov	r8, rdi
	mov	rcx, QWORD PTR 488[rsp]
	call	"aegis256_mac"
	nop
	movaps	xmm6, XMMWORD PTR 368[rsp]
	movaps	xmm7, XMMWORD PTR 384[rsp]
	xor	eax, eax
	add	rsp, 408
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
.L120:
	movaps	XMMWORD PTR 64[rsp], xmm7
	add	r12, rdx
	and	eax, 63
	je	.L83
	xor	edx, edx
.L82:
	mov	ecx, edx
	add	edx, 1
	movzx	r8d, BYTE PTR [r12+rcx]
	mov	BYTE PTR 64[rsp+rcx], r8b
	cmp	edx, eax
	jb	.L82
.L83:
	movdqa	xmm0, XMMWORD PTR 64[rsp]
	mov	rcx, rbx
	movaps	XMMWORD PTR 16[rbx], xmm7
	movaps	XMMWORD PTR 32[rbx], xmm7
	movaps	XMMWORD PTR 48[rbx], xmm7
	movaps	XMMWORD PTR 64[rbx], xmm7
	movaps	XMMWORD PTR 80[rbx], xmm7
	movaps	XMMWORD PTR 96[rbx], xmm7
	movaps	XMMWORD PTR 112[rbx], xmm7
	movaps	XMMWORD PTR [rbx], xmm0
	call	"pack04_6"
	mov	rdx, rbx
	mov	rcx, rsi
	call	"aegis_round_packed"
	cmp	rbp, 15
	ja	.L122
	.p2align 4
	.p2align 3
.L99:
	mov	rbx, rbp
	xor	r9d, r9d
	and	ebx, 15
	je	.L86
	.p2align 4
	.p2align 3
.L121:
	mov	r8d, ebx
	lea	rdx, 64[rsp]
	movaps	XMMWORD PTR 64[rsp], xmm7
	add	r13, r9
	and	r8d, 63
	je	.L88
	xor	eax, eax
.L87:
	mov	ecx, eax
	add	eax, 1
	movzx	r10d, BYTE PTR 0[r13+rcx]
	mov	BYTE PTR [rdx+rcx], r10b
	cmp	eax, r8d
	jb	.L87
.L88:
	mov	r8, rsi
	lea	rcx, 80[rsp]
	mov	QWORD PTR 56[rsp], r9
	call	"aegis256_enc"
	mov	r9, QWORD PTR 56[rsp]
	add	r9, QWORD PTR 480[rsp]
	test	bl, 8
	jne	.L123
	test	bl, 4
	jne	.L124
	test	ebx, ebx
	je	.L86
	movzx	eax, BYTE PTR 80[rsp]
	mov	BYTE PTR [r9], al
	test	bl, 2
	je	.L86
	movzx	eax, WORD PTR 78[rsp+rbx]
	mov	WORD PTR -2[rbx+r9], ax
	jmp	.L86
	.p2align 4,,10
	.p2align 3
.L98:
	xor	edx, edx
	jmp	.L79
.L124:
	mov	eax, DWORD PTR 80[rsp]
	mov	DWORD PTR [r9], eax
	mov	eax, DWORD PTR 76[rsp+rbx]
	mov	DWORD PTR -4[rbx+r9], eax
	jmp	.L86
.L123:
	mov	rax, QWORD PTR 80[rsp]
	mov	QWORD PTR [r9], rax
	mov	rax, QWORD PTR 72[rsp+rbx]
	mov	QWORD PTR -8[rbx+r9], rax
	jmp	.L86
	.seh_endproc
	.p2align 4
	.globl	"cf_aegis_upstream_encrypt"
	.def	"cf_aegis_upstream_encrypt";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_aegis_upstream_encrypt"
"cf_aegis_upstream_encrypt":
	sub	rsp, 88
	.seh_stackalloc	88
	.seh_endprologue
	mov	r10, QWORD PTR 152[rsp]
	mov	QWORD PTR 64[rsp], r10
	mov	r10, QWORD PTR 144[rsp]
	mov	rax, rdx
	lea	rdx, [rcx+r9]
	mov	QWORD PTR 32[rsp], r9
	mov	r9, r8
	mov	r8, rax
	mov	QWORD PTR 56[rsp], r10
	mov	r10, QWORD PTR 136[rsp]
	mov	QWORD PTR 48[rsp], r10
	mov	r10, QWORD PTR 128[rsp]
	mov	QWORD PTR 40[rsp], r10
	call	"cf_aegis_upstream_encrypt_detached"
	xor	eax, eax
	add	rsp, 88
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_aegis_upstream_decrypt_detached"
	.def	"cf_aegis_upstream_decrypt_detached";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_aegis_upstream_decrypt_detached"
"cf_aegis_upstream_decrypt_detached":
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
	sub	rsp, 424
	.seh_stackalloc	424
	movaps	XMMWORD PTR 384[rsp], xmm6
	.seh_savexmm	xmm6, 384
	movaps	XMMWORD PTR 400[rsp], xmm7
	.seh_savexmm	xmm7, 400
	.seh_endprologue
	pxor	xmm7, xmm7
	mov	rdi, QWORD PTR 544[rsp]
	mov	r13, QWORD PTR 536[rsp]
	lea	rbp, 143[rsp]
	mov	QWORD PTR 504[rsp], rdx
	mov	r12, rcx
	mov	rdx, QWORD PTR 552[rsp]
	and	rbp, -32
	mov	rcx, QWORD PTR 560[rsp]
	mov	rsi, r8
	mov	QWORD PTR 520[rsp], r9
	lea	rbx, 128[rbp]
	mov	r8, rbx
	call	"aegis256_init"
	cmp	rdi, 15
	jbe	.L145
	mov	r14d, 16
	lea	r15, 16[rbp]
	.p2align 4
	.p2align 3
.L128:
	movdqu	xmm0, XMMWORD PTR -16[r13+r14]
	movaps	XMMWORD PTR [r15], xmm7
	mov	rcx, rbp
	movaps	XMMWORD PTR 16[r15], xmm7
	movaps	XMMWORD PTR 32[r15], xmm7
	movaps	XMMWORD PTR 48[r15], xmm7
	movaps	XMMWORD PTR 64[r15], xmm7
	movaps	XMMWORD PTR 80[r15], xmm7
	movaps	XMMWORD PTR 96[r15], xmm7
	movaps	XMMWORD PTR 0[rbp], xmm0
	call	"pack04_6"
	mov	rdx, rbp
	mov	rcx, rbx
	call	"aegis_round_packed"
	mov	rdx, r14
	add	r14, 16
	cmp	rdi, r14
	jnb	.L128
.L127:
	mov	rax, rdi
	and	eax, 15
	jne	.L171
	mov	r14, rsi
	and	r14d, 15
	test	r12, r12
	je	.L172
.L132:
	mov	rax, QWORD PTR 504[rsp]
	mov	r15d, 16
	lea	r13, -16[r12]
	lea	rbp, -16[rax]
	cmp	rsi, 15
	jbe	.L173
	.p2align 4
	.p2align 3
.L136:
	lea	rcx, 0[r13+r15]
	lea	rdx, 0[rbp+r15]
	mov	r8, rbx
	call	"aegis256_dec"
	mov	rcx, r15
	add	r15, 16
	cmp	rsi, r15
	jnb	.L136
	test	r14, r14
	jne	.L174
.L135:
	mov	QWORD PTR 32[rsp], rbx
	mov	r9, rsi
	mov	r8, rdi
	lea	rcx, 80[rsp]
	mov	rdx, QWORD PTR 528[rsp]
	call	"aegis256_mac"
	cmp	QWORD PTR 528[rsp], 16
	je	.L175
	cmp	QWORD PTR 528[rsp], 32
	jne	.L149
	mov	rdx, QWORD PTR 520[rsp]
	lea	rcx, 80[rsp]
	call	"cf_aegis_upstream_verify_32"
	test	eax, eax
	mov	ebx, eax
	setne	al
.L141:
	test	r12, r12
	je	.L126
	test	al, al
	jne	.L176
.L126:
	movaps	xmm6, XMMWORD PTR 384[rsp]
	movaps	xmm7, XMMWORD PTR 400[rsp]
	mov	eax, ebx
	add	rsp, 424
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
.L176:
	mov	r8, rsi
	xor	edx, edx
	mov	rcx, r12
	call	"memset"
	jmp	.L126
	.p2align 4,,10
	.p2align 3
.L174:
	add	QWORD PTR 504[rsp], rcx
	add	rcx, r12
.L137:
	mov	rdx, QWORD PTR 504[rsp]
	mov	r9, rbx
	mov	r8, r14
	call	"aegis256_declast"
	jmp	.L135
	.p2align 4,,10
	.p2align 3
.L171:
	movaps	XMMWORD PTR 48[rsp], xmm7
	add	r13, rdx
	and	eax, 63
	je	.L131
	xor	edx, edx
.L130:
	mov	ecx, edx
	add	edx, 1
	movzx	r8d, BYTE PTR 0[r13+rcx]
	mov	BYTE PTR 48[rsp+rcx], r8b
	cmp	edx, eax
	jb	.L130
.L131:
	movdqa	xmm0, XMMWORD PTR 48[rsp]
	mov	rcx, rbp
	movaps	XMMWORD PTR 16[rbp], xmm7
	mov	r14, rsi
	movaps	XMMWORD PTR 32[rbp], xmm7
	and	r14d, 15
	movaps	XMMWORD PTR 0[rbp], xmm0
	movaps	XMMWORD PTR 48[rbp], xmm7
	movaps	XMMWORD PTR 64[rbp], xmm7
	movaps	XMMWORD PTR 80[rbp], xmm7
	movaps	XMMWORD PTR 96[rbp], xmm7
	movaps	XMMWORD PTR 112[rbp], xmm7
	call	"pack04_6"
	mov	rdx, rbp
	mov	rcx, rbx
	call	"aegis_round_packed"
	test	r12, r12
	jne	.L132
	.p2align 4
	.p2align 3
.L172:
	mov	rax, QWORD PTR 504[rsp]
	mov	r13d, 16
	lea	rbp, -16[rax]
	cmp	rsi, 15
	jbe	.L177
	.p2align 4
	.p2align 3
.L133:
	lea	rdx, 0[rbp+r13]
	mov	r8, rbx
	lea	rcx, 64[rsp]
	call	"aegis256_dec"
	mov	rax, r13
	add	r13, 16
	cmp	rsi, r13
	jnb	.L133
	test	r14, r14
	je	.L135
	add	QWORD PTR 504[rsp], rax
.L134:
	mov	rdx, QWORD PTR 504[rsp]
	mov	r9, rbx
	mov	r8, r14
	lea	rcx, 64[rsp]
	call	"aegis256_declast"
	jmp	.L135
	.p2align 4,,10
	.p2align 3
.L175:
	mov	rdx, QWORD PTR 520[rsp]
	lea	rcx, 80[rsp]
	call	"cf_aegis_upstream_verify_16"
	test	eax, eax
	mov	ebx, eax
	setne	al
	jmp	.L141
	.p2align 4,,10
	.p2align 3
.L145:
	xor	edx, edx
	jmp	.L127
.L173:
	test	r14, r14
	je	.L135
	mov	rcx, r12
	jmp	.L137
.L149:
	mov	eax, 1
	mov	ebx, -1
	jmp	.L141
.L177:
	test	r14, r14
	jne	.L134
	jmp	.L135
	.seh_endproc
	.p2align 4
	.globl	"cf_aegis_upstream_decrypt"
	.def	"cf_aegis_upstream_decrypt";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_aegis_upstream_decrypt"
"cf_aegis_upstream_decrypt":
	sub	rsp, 88
	.seh_stackalloc	88
	.seh_endprologue
	cmp	r8, r9
	jb	.L180
	mov	rax, QWORD PTR 152[rsp]
	mov	QWORD PTR 32[rsp], r9
	sub	r8, r9
	lea	r9, [rdx+r8]
	mov	QWORD PTR 64[rsp], rax
	mov	rax, QWORD PTR 144[rsp]
	mov	QWORD PTR 56[rsp], rax
	mov	rax, QWORD PTR 136[rsp]
	mov	QWORD PTR 48[rsp], rax
	mov	rax, QWORD PTR 128[rsp]
	mov	QWORD PTR 40[rsp], rax
	call	"cf_aegis_upstream_decrypt_detached"
.L178:
	add	rsp, 88
	ret
	.p2align 4,,10
	.p2align 3
.L180:
	mov	eax, -1
	jmp	.L178
	.seh_endproc
	.section .rdata,"dr"
	.align 16
.LC5:
	.long	1427652059
	.long	-248528275
	.long	1110511904
	.long	-584534669
	.align 16
.LC6:
	.long	33620224
	.long	218629379
	.long	1496785429
	.long	1652156816
	.ident	"GCC: (MinGW-W64 x86_64-ucrt-posix-seh, built by Brecht Sanders, r1) 16.2.0"
	.def	"memset";	.scl	2;	.type	32;	.endef
	.def	"cf_aegis_upstream_verify_32";	.scl	2;	.type	32;	.endef
	.def	"cf_aegis_upstream_verify_16";	.scl	2;	.type	32;	.endef
