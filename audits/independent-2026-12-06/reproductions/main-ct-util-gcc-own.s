	.file	"cf_util.c"
	.intel_syntax noprefix
	.text
	.p2align 4
	.globl	"cf_scrub"
	.def	"cf_scrub";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_scrub"
"cf_scrub":
	.seh_endprologue
	test	rcx, rcx
	je	.L1
	test	rdx, rdx
	je	.L1
	lea	rax, [rcx+rdx]
	and	edx, 1
	je	.L3
	mov	BYTE PTR [rcx], 0
	add	rcx, 1
	cmp	rcx, rax
	je	.L1
	.p2align 4
	.p2align 4
	.p2align 3
.L3:
	mov	BYTE PTR [rcx], 0
	add	rcx, 2
	mov	BYTE PTR -1[rcx], 0
	cmp	rcx, rax
	jne	.L3
.L1:
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_ct_eq"
	.def	"cf_ct_eq";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_ct_eq"
"cf_ct_eq":
	sub	rsp, 24
	.seh_stackalloc	24
	.seh_endprologue
	mov	r9, rdx
	test	rcx, rcx
	je	.L23
	test	rdx, rdx
	je	.L23
	test	r8, r8
	je	.L24
	lea	rax, -1[r8]
	pxor	xmm1, xmm1
	cmp	rax, 14
	jbe	.L25
	mov	rdx, r8
	xor	eax, eax
	and	rdx, -16
	.p2align 5
	.p2align 4
	.p2align 3
.L20:
	movdqu	xmm0, XMMWORD PTR [r9+rax]
	movdqu	xmm3, XMMWORD PTR [rcx+rax]
	add	rax, 16
	pxor	xmm0, xmm3
	por	xmm1, xmm0
	cmp	rdx, rax
	jne	.L20
	movdqa	xmm0, xmm1
	psrldq	xmm0, 8
	por	xmm0, xmm1
	movdqa	xmm2, xmm0
	psrldq	xmm2, 4
	por	xmm0, xmm2
	movdqa	xmm2, xmm0
	psrldq	xmm2, 2
	por	xmm0, xmm2
	movdqa	xmm2, xmm0
	psrldq	xmm2, 1
	por	xmm0, xmm2
	movd	eax, xmm0
	cmp	r8, rdx
	je	.L21
	movdqa	xmm0, xmm1
	psrldq	xmm1, 8
	por	xmm1, xmm0
.L19:
	mov	r10, r8
	sub	r10, rdx
	lea	r11, -1[r10]
	cmp	r11, 6
	jbe	.L22
	movq	xmm0, QWORD PTR [rcx+rdx]
	movq	xmm2, QWORD PTR [r9+rdx]
	mov	r11, r10
	and	r11, -8
	and	r10d, 7
	pxor	xmm0, xmm2
	por	xmm1, xmm0
	movdqa	xmm0, xmm1
	psrlq	xmm0, 32
	por	xmm0, xmm1
	movdqa	xmm1, xmm0
	psrlq	xmm1, 16
	por	xmm1, xmm0
	movdqa	xmm0, xmm1
	psrlq	xmm0, 8
	por	xmm1, xmm0
	movq	rax, xmm1
	movq	QWORD PTR 8[rsp], xmm1
	je	.L21
	add	rdx, r11
.L22:
	movzx	r10d, BYTE PTR [rcx+rdx]
	xor	r10b, BYTE PTR [r9+rdx]
	or	eax, r10d
	lea	r10, 1[rdx]
	cmp	r10, r8
	jnb	.L21
	movzx	r10d, BYTE PTR 1[r9+rdx]
	xor	r10b, BYTE PTR 1[rcx+rdx]
	or	eax, r10d
	lea	r10, 2[rdx]
	cmp	r10, r8
	jnb	.L21
	movzx	r10d, BYTE PTR 2[rcx+rdx]
	xor	r10b, BYTE PTR 2[r9+rdx]
	or	eax, r10d
	lea	r10, 3[rdx]
	cmp	r10, r8
	jnb	.L21
	movzx	r10d, BYTE PTR 3[rcx+rdx]
	xor	r10b, BYTE PTR 3[r9+rdx]
	or	eax, r10d
	lea	r10, 4[rdx]
	cmp	r10, r8
	jnb	.L21
	movzx	r10d, BYTE PTR 4[rcx+rdx]
	xor	r10b, BYTE PTR 4[r9+rdx]
	or	eax, r10d
	lea	r10, 5[rdx]
	cmp	r10, r8
	jnb	.L21
	movzx	r10d, BYTE PTR 5[rcx+rdx]
	xor	r10b, BYTE PTR 5[r9+rdx]
	or	eax, r10d
	lea	r10, 6[rdx]
	cmp	r10, r8
	jnb	.L21
	movzx	ecx, BYTE PTR 6[rcx+rdx]
	xor	cl, BYTE PTR 6[r9+rdx]
	or	eax, ecx
.L21:
	movzx	eax, al
	sub	eax, 1
	shr	eax, 31
.L17:
	add	rsp, 24
	ret
	.p2align 4,,10
	.p2align 3
.L23:
	xor	eax, eax
	add	rsp, 24
	ret
	.p2align 4,,10
	.p2align 3
.L24:
	mov	eax, 1
	jmp	.L17
.L25:
	xor	edx, edx
	xor	eax, eax
	jmp	.L19
	.seh_endproc
	.p2align 4
	.globl	"cf_ct_cpy"
	.def	"cf_ct_cpy";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_ct_cpy"
"cf_ct_cpy":
	push	rbx
	.seh_pushreg	rbx
	.seh_endprologue
	test	rcx, rcx
	je	.L27
	test	rdx, rdx
	je	.L27
	test	r8, r8
	je	.L27
	lea	r10, -1[r8]
	cmp	r10, 6
	jbe	.L35
	mov	rax, rcx
	sub	rax, rdx
	sub	rax, 1
	cmp	rax, 14
	jbe	.L35
	cmp	r10, 14
	jbe	.L36
	movd	xmm2, r9d
	mov	r10, r8
	xor	eax, eax
	punpcklbw	xmm2, xmm2
	and	r10, -16
	punpcklwd	xmm2, xmm2
	pshufd	xmm2, xmm2, 0
	.p2align 6
	.p2align 4
	.p2align 3
.L31:
	movdqu	xmm1, XMMWORD PTR [rcx+rax]
	movdqu	xmm0, XMMWORD PTR [rdx+rax]
	pxor	xmm0, xmm1
	pand	xmm0, xmm2
	pxor	xmm0, xmm1
	movups	XMMWORD PTR [rcx+rax], xmm0
	add	rax, 16
	cmp	rax, r10
	jne	.L31
	cmp	r8, r10
	je	.L27
	mov	r11, r8
	sub	r11, r10
	lea	rax, -1[r11]
	cmp	rax, 6
	jbe	.L32
.L30:
	movzx	eax, r9b
	movq	xmm2, QWORD PTR [rcx+r10]
	movq	xmm0, QWORD PTR [rdx+r10]
	mov	ah, al
	movd	xmm3, eax
	pxor	xmm0, xmm2
	mov	rax, r11
	pshuflw	xmm1, xmm3, 0
	and	rax, -8
	and	r11d, 7
	pand	xmm0, xmm1
	pxor	xmm0, xmm2
	movq	QWORD PTR [rcx+r10], xmm0
	je	.L27
	add	r10, rax
.L32:
	movzx	ebx, BYTE PTR [rcx+r10]
	movzx	eax, BYTE PTR [rdx+r10]
	xor	eax, ebx
	and	eax, r9d
	xor	eax, ebx
	mov	BYTE PTR [rcx+r10], al
	lea	rax, 1[r10]
	cmp	rax, r8
	jnb	.L27
	movzx	ebx, BYTE PTR [rcx+rax]
	movzx	r11d, BYTE PTR 1[rdx+r10]
	xor	r11d, ebx
	and	r11d, r9d
	xor	r11d, ebx
	mov	BYTE PTR [rcx+rax], r11b
	lea	rax, 2[r10]
	cmp	rax, r8
	jnb	.L27
	movzx	ebx, BYTE PTR [rcx+rax]
	movzx	r11d, BYTE PTR 2[rdx+r10]
	xor	r11d, ebx
	and	r11d, r9d
	xor	r11d, ebx
	mov	BYTE PTR [rcx+rax], r11b
	lea	rax, 3[r10]
	cmp	rax, r8
	jnb	.L27
	movzx	ebx, BYTE PTR [rcx+rax]
	movzx	r11d, BYTE PTR 3[rdx+r10]
	xor	r11d, ebx
	and	r11d, r9d
	xor	r11d, ebx
	mov	BYTE PTR [rcx+rax], r11b
	lea	rax, 4[r10]
	cmp	rax, r8
	jnb	.L27
	movzx	ebx, BYTE PTR [rcx+rax]
	movzx	r11d, BYTE PTR 4[rdx+r10]
	xor	r11d, ebx
	and	r11d, r9d
	xor	r11d, ebx
	mov	BYTE PTR [rcx+rax], r11b
	lea	rax, 5[r10]
	cmp	rax, r8
	jnb	.L27
	movzx	ebx, BYTE PTR [rcx+rax]
	movzx	r11d, BYTE PTR 5[rdx+r10]
	xor	r11d, ebx
	and	r11d, r9d
	xor	r11d, ebx
	mov	BYTE PTR [rcx+rax], r11b
	lea	rax, 6[r10]
	cmp	rax, r8
	jnb	.L27
	add	rax, rcx
	movzx	ebx, BYTE PTR 6[rdx+r10]
	movzx	ecx, BYTE PTR [rax]
	xor	ebx, ecx
	mov	edx, ebx
	and	edx, r9d
	xor	edx, ecx
	mov	BYTE PTR [rax], dl
.L27:
	pop	rbx
	ret
	.p2align 4,,10
	.p2align 3
.L35:
	xor	eax, eax
	.p2align 5
	.p2align 4
	.p2align 3
.L33:
	movzx	r11d, BYTE PTR [rcx+rax]
	movzx	r10d, BYTE PTR [rdx+rax]
	xor	r10d, r11d
	and	r10d, r9d
	xor	r10d, r11d
	mov	BYTE PTR [rcx+rax], r10b
	add	rax, 1
	cmp	r8, rax
	jne	.L33
	pop	rbx
	ret
.L36:
	mov	r11, r8
	xor	r10d, r10d
	jmp	.L30
	.seh_endproc
	.p2align 4
	.globl	"cf_load16_le"
	.def	"cf_load16_le";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_load16_le"
"cf_load16_le":
	.seh_endprologue
	movzx	eax, WORD PTR [rcx]
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_load32_le"
	.def	"cf_load32_le";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_load32_le"
"cf_load32_le":
	.seh_endprologue
	mov	eax, DWORD PTR [rcx]
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_load64_le"
	.def	"cf_load64_le";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_load64_le"
"cf_load64_le":
	.seh_endprologue
	mov	rax, QWORD PTR [rcx]
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_load16_be"
	.def	"cf_load16_be";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_load16_be"
"cf_load16_be":
	.seh_endprologue
	movzx	eax, WORD PTR [rcx]
	rol	ax, 8
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_load32_be"
	.def	"cf_load32_be";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_load32_be"
"cf_load32_be":
	.seh_endprologue
	mov	eax, DWORD PTR [rcx]
	bswap	eax
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_load64_be"
	.def	"cf_load64_be";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_load64_be"
"cf_load64_be":
	.seh_endprologue
	mov	rax, QWORD PTR [rcx]
	bswap	rax
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_store16_le"
	.def	"cf_store16_le";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_store16_le"
"cf_store16_le":
	.seh_endprologue
	mov	WORD PTR [rcx], dx
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_store32_le"
	.def	"cf_store32_le";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_store32_le"
"cf_store32_le":
	.seh_endprologue
	mov	DWORD PTR [rcx], edx
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_store64_le"
	.def	"cf_store64_le";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_store64_le"
"cf_store64_le":
	.seh_endprologue
	mov	QWORD PTR [rcx], rdx
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_store16_be"
	.def	"cf_store16_be";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_store16_be"
"cf_store16_be":
	.seh_endprologue
	rol	dx, 8
	mov	WORD PTR [rcx], dx
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_store32_be"
	.def	"cf_store32_be";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_store32_be"
"cf_store32_be":
	.seh_endprologue
	bswap	edx
	mov	DWORD PTR [rcx], edx
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_store64_be"
	.def	"cf_store64_be";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_store64_be"
"cf_store64_be":
	.seh_endprologue
	bswap	rdx
	mov	QWORD PTR [rcx], rdx
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_add_overflow_u64"
	.def	"cf_add_overflow_u64";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_add_overflow_u64"
"cf_add_overflow_u64":
	.seh_endprologue
	add	rdx, rcx
	jc	.L56
	test	r8, r8
	je	.L58
	mov	QWORD PTR [r8], rdx
.L58:
	xor	eax, eax
	ret
.L56:
	mov	eax, 1
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_mul_overflow_u64"
	.def	"cf_mul_overflow_u64";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_mul_overflow_u64"
"cf_mul_overflow_u64":
	.seh_endprologue
	mov	r9, rdx
	test	rcx, rcx
	je	.L65
	mov	rax, rcx
	mul	r9
	jo	.L77
.L65:
	test	r8, r8
	je	.L69
	imul	rcx, r9
	mov	QWORD PTR [r8], rcx
.L69:
	xor	eax, eax
	ret
.L77:
	mov	eax, 1
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_size_to_u32"
	.def	"cf_size_to_u32";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_size_to_u32"
"cf_size_to_u32":
	.seh_endprologue
	mov	eax, 1
	mov	r8, rcx
	shr	r8, 32
	jne	.L78
	test	rdx, rdx
	je	.L80
	mov	DWORD PTR [rdx], ecx
.L80:
	xor	eax, eax
.L78:
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_spans_overlap"
	.def	"cf_spans_overlap";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_spans_overlap"
"cf_spans_overlap":
	.seh_endprologue
	test	rcx, rcx
	je	.L89
	test	r8, r8
	je	.L89
	test	rdx, rdx
	je	.L89
	test	r9, r9
	je	.L89
	cmp	rcx, r8
	jnb	.L90
	sub	r8, rcx
	xor	eax, eax
	cmp	r8, rdx
	setb	al
	ret
	.p2align 4,,10
	.p2align 3
.L89:
	xor	eax, eax
	ret
	.p2align 4,,10
	.p2align 3
.L90:
	sub	rcx, r8
	xor	eax, eax
	cmp	rcx, r9
	setb	al
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_check_input"
	.def	"cf_check_input";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_check_input"
"cf_check_input":
	.seh_endprologue
	test	rcx, rcx
	setne	al
	test	rdx, rdx
	sete	dl
	or	eax, edx
	movzx	eax, al
	sub	eax, 1
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_check_bounds"
	.def	"cf_check_bounds";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_check_bounds"
"cf_check_bounds":
	.seh_endprologue
	cmp	rcx, rdx
	setb	al
	cmp	r8, rcx
	setb	dl
	or	eax, edx
	movzx	eax, al
	neg	eax
	ret
	.seh_endproc
	.ident	"GCC: (MinGW-W64 x86_64-ucrt-posix-seh, built by Brecht Sanders, r1) 16.2.0"
