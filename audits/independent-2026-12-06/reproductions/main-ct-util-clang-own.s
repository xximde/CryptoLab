	.def	@feat.00;
	.scl	3;
	.type	0;
	.endef
	.globl	@feat.00
@feat.00 = 0
	.intel_syntax noprefix
	.file	"cf_util.c"
	.def	cf_scrub;
	.scl	2;
	.type	32;
	.endef
	.text
	.globl	cf_scrub                        # -- Begin function cf_scrub
	.p2align	4
cf_scrub:                               # @cf_scrub
# %bb.0:
	test	rcx, rcx
	sete	al
	test	rdx, rdx
	sete	r8b
	or	r8b, al
	jne	.LBB0_8
# %bb.1:
	mov	eax, edx
	and	eax, 7
	cmp	rdx, 8
	jae	.LBB0_3
# %bb.2:
	xor	r8d, r8d
	jmp	.LBB0_6
.LBB0_3:
	and	rdx, -8
	xor	r8d, r8d
	.p2align	4
.LBB0_4:                                # =>This Inner Loop Header: Depth=1
	mov	byte ptr [rcx + r8], 0
	mov	byte ptr [rcx + r8 + 1], 0
	mov	byte ptr [rcx + r8 + 2], 0
	mov	byte ptr [rcx + r8 + 3], 0
	mov	byte ptr [rcx + r8 + 4], 0
	mov	byte ptr [rcx + r8 + 5], 0
	mov	byte ptr [rcx + r8 + 6], 0
	mov	byte ptr [rcx + r8 + 7], 0
	add	r8, 8
	cmp	rdx, r8
	jne	.LBB0_4
# %bb.5:
	test	rax, rax
	je	.LBB0_8
.LBB0_6:
	add	rcx, r8
	xor	edx, edx
	.p2align	4
.LBB0_7:                                # =>This Inner Loop Header: Depth=1
	mov	byte ptr [rcx + rdx], 0
	inc	rdx
	cmp	rax, rdx
	jne	.LBB0_7
.LBB0_8:
	ret
                                        # -- End function
	.def	cf_ct_eq;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_ct_eq                        # -- Begin function cf_ct_eq
	.p2align	4
cf_ct_eq:                               # @cf_ct_eq
# %bb.0:
	xor	eax, eax
	test	rcx, rcx
	je	.LBB1_12
# %bb.1:
	test	rdx, rdx
	je	.LBB1_12
# %bb.2:
	test	r8, r8
	je	.LBB1_3
# %bb.4:
	cmp	r8, 8
	jae	.LBB1_7
# %bb.5:
	xor	r9d, r9d
	xor	eax, eax
	jmp	.LBB1_6
.LBB1_3:
	mov	eax, 1
	ret
.LBB1_7:
	mov	r9, r8
	and	r9, -8
	pxor	xmm1, xmm1
	xor	eax, eax
	pxor	xmm2, xmm2
	pxor	xmm0, xmm0
	.p2align	4
.LBB1_8:                                # =>This Inner Loop Header: Depth=1
	mov	r10d, dword ptr [rdx + rax]
	mov	r11d, dword ptr [rdx + rax + 4]
	xor	r10d, dword ptr [rcx + rax]
	movd	xmm3, r10d
	xor	r11d, dword ptr [rcx + rax + 4]
	movd	xmm4, r11d
	punpcklbw	xmm3, xmm1              # xmm3 = xmm3[0],xmm1[0],xmm3[1],xmm1[1],xmm3[2],xmm1[2],xmm3[3],xmm1[3],xmm3[4],xmm1[4],xmm3[5],xmm1[5],xmm3[6],xmm1[6],xmm3[7],xmm1[7]
	punpcklwd	xmm3, xmm1              # xmm3 = xmm3[0],xmm1[0],xmm3[1],xmm1[1],xmm3[2],xmm1[2],xmm3[3],xmm1[3]
	por	xmm2, xmm3
	punpcklbw	xmm4, xmm1              # xmm4 = xmm4[0],xmm1[0],xmm4[1],xmm1[1],xmm4[2],xmm1[2],xmm4[3],xmm1[3],xmm4[4],xmm1[4],xmm4[5],xmm1[5],xmm4[6],xmm1[6],xmm4[7],xmm1[7]
	punpcklwd	xmm4, xmm1              # xmm4 = xmm4[0],xmm1[0],xmm4[1],xmm1[1],xmm4[2],xmm1[2],xmm4[3],xmm1[3]
	por	xmm0, xmm4
	add	rax, 8
	cmp	r9, rax
	jne	.LBB1_8
# %bb.9:
	por	xmm0, xmm2
	pshufd	xmm1, xmm0, 238                 # xmm1 = xmm0[2,3,2,3]
	por	xmm1, xmm0
	pshufd	xmm0, xmm1, 85                  # xmm0 = xmm1[1,1,1,1]
	por	xmm0, xmm1
	movd	eax, xmm0
	jmp	.LBB1_10
.LBB1_6:
	movzx	r10d, byte ptr [rdx + r9]
	xor	r10b, byte ptr [rcx + r9]
	movzx	r10d, r10b
	or	eax, r10d
	inc	r9
.LBB1_10:
	cmp	r8, r9
	jne	.LBB1_6
# %bb.11:
	dec	eax
	shr	eax, 31
.LBB1_12:
	ret
                                        # -- End function
	.def	cf_ct_cpy;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_ct_cpy                       # -- Begin function cf_ct_cpy
	.p2align	4
cf_ct_cpy:                              # @cf_ct_cpy
.seh_proc cf_ct_cpy
# %bb.0:
	push	rsi
	.seh_pushreg rsi
	push	rdi
	.seh_pushreg rdi
	push	rbx
	.seh_pushreg rbx
	.seh_endprologue
	test	rcx, rcx
	sete	al
	test	rdx, rdx
	sete	r10b
	or	r10b, al
	test	r8, r8
	sete	al
	or	al, r10b
	jne	.LBB2_18
# %bb.1:
	mov	eax, r9d
	not	al
	cmp	r8, 4
	jb	.LBB2_2
# %bb.3:
	lea	r10, [rcx + r8]
	lea	r11, [rdx + r8]
	cmp	rcx, r11
	setb	r11b
	cmp	rdx, r10
	setb	r10b
	test	r11b, r10b
	je	.LBB2_5
.LBB2_2:
	xor	r10d, r10d
.LBB2_14:
	lea	r11, [r10 + 1]
	test	r8b, 1
	je	.LBB2_16
# %bb.15:
	movzx	ebx, byte ptr [rcx + r10]
	and	bl, al
	movzx	esi, byte ptr [rdx + r10]
	and	sil, r9b
	or	sil, bl
	mov	byte ptr [rcx + r10], sil
	mov	r10, r11
.LBB2_16:
	cmp	r8, r11
	je	.LBB2_18
	.p2align	4
.LBB2_17:                               # =>This Inner Loop Header: Depth=1
	movzx	r11d, byte ptr [rcx + r10]
	and	r11b, al
	movzx	ebx, byte ptr [rdx + r10]
	and	bl, r9b
	or	bl, r11b
	mov	byte ptr [rcx + r10], bl
	movzx	r11d, byte ptr [rcx + r10 + 1]
	and	r11b, al
	movzx	ebx, byte ptr [rdx + r10 + 1]
	and	bl, r9b
	or	bl, r11b
	mov	byte ptr [rcx + r10 + 1], bl
	add	r10, 2
	cmp	r8, r10
	jne	.LBB2_17
.LBB2_18:
	.seh_startepilogue
	pop	rbx
	pop	rdi
	pop	rsi
	.seh_endepilogue
	ret
.LBB2_5:
	movzx	r11d, r9b
	cmp	r8, 32
	jae	.LBB2_7
# %bb.6:
	xor	r10d, r10d
	jmp	.LBB2_11
.LBB2_7:
	mov	r10, r8
	and	r10, -32
	movd	xmm0, r11d
	punpcklbw	xmm0, xmm0              # xmm0 = xmm0[0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7]
	pshuflw	xmm0, xmm0, 0                   # xmm0 = xmm0[0,0,0,0,4,5,6,7]
	pshufd	xmm0, xmm0, 68                  # xmm0 = xmm0[0,1,0,1]
	xor	esi, esi
	movzx	edi, al
	movd	xmm1, edi
	punpcklbw	xmm1, xmm1              # xmm1 = xmm1[0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7]
	pshuflw	xmm1, xmm1, 0                   # xmm1 = xmm1[0,0,0,0,4,5,6,7]
	pshufd	xmm1, xmm1, 68                  # xmm1 = xmm1[0,1,0,1]
	.p2align	4
.LBB2_8:                                # =>This Inner Loop Header: Depth=1
	movdqu	xmm2, xmmword ptr [rcx + rsi]
	movdqu	xmm3, xmmword ptr [rcx + rsi + 16]
	pand	xmm2, xmm1
	pand	xmm3, xmm1
	movdqu	xmm4, xmmword ptr [rdx + rsi]
	movdqu	xmm5, xmmword ptr [rdx + rsi + 16]
	pand	xmm4, xmm0
	por	xmm4, xmm2
	pand	xmm5, xmm0
	por	xmm5, xmm3
	movdqu	xmmword ptr [rcx + rsi], xmm4
	movdqu	xmmword ptr [rcx + rsi + 16], xmm5
	add	rsi, 32
	cmp	r10, rsi
	jne	.LBB2_8
# %bb.9:
	cmp	r8, r10
	je	.LBB2_18
# %bb.10:
	test	r8b, 28
	je	.LBB2_14
.LBB2_11:
	mov	rsi, r10
	mov	r10, r8
	and	r10, -4
	movd	xmm0, r11d
	punpcklbw	xmm0, xmm0              # xmm0 = xmm0[0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7]
	pshuflw	xmm0, xmm0, 0                   # xmm0 = xmm0[0,0,0,0,4,5,6,7]
	movzx	r11d, al
	movd	xmm1, r11d
	punpcklbw	xmm1, xmm1              # xmm1 = xmm1[0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7]
	pshuflw	xmm1, xmm1, 0                   # xmm1 = xmm1[0,0,0,0,4,5,6,7]
	.p2align	4
.LBB2_12:                               # =>This Inner Loop Header: Depth=1
	movd	xmm2, dword ptr [rcx + rsi]     # xmm2 = mem[0],zero,zero,zero
	pand	xmm2, xmm1
	movd	xmm3, dword ptr [rdx + rsi]     # xmm3 = mem[0],zero,zero,zero
	pand	xmm3, xmm0
	por	xmm3, xmm2
	movd	dword ptr [rcx + rsi], xmm3
	add	rsi, 4
	cmp	r10, rsi
	jne	.LBB2_12
# %bb.13:
	cmp	r8, r10
	je	.LBB2_18
	jmp	.LBB2_14
	.seh_endproc
                                        # -- End function
	.def	cf_load16_le;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_load16_le                    # -- Begin function cf_load16_le
	.p2align	4
cf_load16_le:                           # @cf_load16_le
# %bb.0:
	movzx	eax, word ptr [rcx]
	ret
                                        # -- End function
	.def	cf_load32_le;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_load32_le                    # -- Begin function cf_load32_le
	.p2align	4
cf_load32_le:                           # @cf_load32_le
# %bb.0:
	mov	eax, dword ptr [rcx]
	ret
                                        # -- End function
	.def	cf_load64_le;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_load64_le                    # -- Begin function cf_load64_le
	.p2align	4
cf_load64_le:                           # @cf_load64_le
# %bb.0:
	mov	rax, qword ptr [rcx]
	ret
                                        # -- End function
	.def	cf_load16_be;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_load16_be                    # -- Begin function cf_load16_be
	.p2align	4
cf_load16_be:                           # @cf_load16_be
# %bb.0:
	movzx	eax, word ptr [rcx]
	rol	ax, 8
	ret
                                        # -- End function
	.def	cf_load32_be;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_load32_be                    # -- Begin function cf_load32_be
	.p2align	4
cf_load32_be:                           # @cf_load32_be
# %bb.0:
	mov	eax, dword ptr [rcx]
	bswap	eax
	ret
                                        # -- End function
	.def	cf_load64_be;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_load64_be                    # -- Begin function cf_load64_be
	.p2align	4
cf_load64_be:                           # @cf_load64_be
# %bb.0:
	mov	rax, qword ptr [rcx]
	bswap	rax
	ret
                                        # -- End function
	.def	cf_store16_le;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_store16_le                   # -- Begin function cf_store16_le
	.p2align	4
cf_store16_le:                          # @cf_store16_le
# %bb.0:
	mov	word ptr [rcx], dx
	ret
                                        # -- End function
	.def	cf_store32_le;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_store32_le                   # -- Begin function cf_store32_le
	.p2align	4
cf_store32_le:                          # @cf_store32_le
# %bb.0:
	mov	dword ptr [rcx], edx
	ret
                                        # -- End function
	.def	cf_store64_le;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_store64_le                   # -- Begin function cf_store64_le
	.p2align	4
cf_store64_le:                          # @cf_store64_le
# %bb.0:
	mov	qword ptr [rcx], rdx
	ret
                                        # -- End function
	.def	cf_store16_be;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_store16_be                   # -- Begin function cf_store16_be
	.p2align	4
cf_store16_be:                          # @cf_store16_be
# %bb.0:
	rol	dx, 8
	mov	word ptr [rcx], dx
	ret
                                        # -- End function
	.def	cf_store32_be;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_store32_be                   # -- Begin function cf_store32_be
	.p2align	4
cf_store32_be:                          # @cf_store32_be
# %bb.0:
	bswap	edx
	mov	dword ptr [rcx], edx
	ret
                                        # -- End function
	.def	cf_store64_be;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_store64_be                   # -- Begin function cf_store64_be
	.p2align	4
cf_store64_be:                          # @cf_store64_be
# %bb.0:
	bswap	rdx
	mov	qword ptr [rcx], rdx
	ret
                                        # -- End function
	.def	cf_add_overflow_u64;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_add_overflow_u64             # -- Begin function cf_add_overflow_u64
	.p2align	4
cf_add_overflow_u64:                    # @cf_add_overflow_u64
# %bb.0:
	mov	eax, 1
	add	rcx, rdx
	jb	.LBB15_3
# %bb.1:
	xor	eax, eax
	test	r8, r8
	je	.LBB15_3
# %bb.2:
	mov	qword ptr [r8], rcx
.LBB15_3:
	ret
                                        # -- End function
	.def	cf_mul_overflow_u64;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_mul_overflow_u64             # -- Begin function cf_mul_overflow_u64
	.p2align	4
cf_mul_overflow_u64:                    # @cf_mul_overflow_u64
# %bb.0:
	mov	r9, rdx
	test	rcx, rcx
	je	.LBB16_2
# %bb.1:
	mov	rax, rcx
	mul	r9
	mov	eax, 1
	jo	.LBB16_4
.LBB16_2:
	xor	eax, eax
	test	r8, r8
	je	.LBB16_4
# %bb.3:
	imul	r9, rcx
	mov	qword ptr [r8], r9
.LBB16_4:
	ret
                                        # -- End function
	.def	cf_size_to_u32;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_size_to_u32                  # -- Begin function cf_size_to_u32
	.p2align	4
cf_size_to_u32:                         # @cf_size_to_u32
# %bb.0:
	mov	rax, rcx
	shr	rax, 32
	mov	eax, 1
	jne	.LBB17_3
# %bb.1:
	xor	eax, eax
	test	rdx, rdx
	je	.LBB17_3
# %bb.2:
	mov	dword ptr [rdx], ecx
.LBB17_3:
	ret
                                        # -- End function
	.def	cf_spans_overlap;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_spans_overlap                # -- Begin function cf_spans_overlap
	.p2align	4
cf_spans_overlap:                       # @cf_spans_overlap
# %bb.0:
	xor	eax, eax
	test	rcx, rcx
	je	.LBB18_5
# %bb.1:
	test	r8, r8
	je	.LBB18_5
# %bb.2:
	test	rdx, rdx
	je	.LBB18_5
# %bb.3:
	test	r9, r9
	je	.LBB18_5
# %bb.4:
	mov	rax, rcx
	sub	rax, r8
	mov	r10, rax
	neg	r10
	xor	r11d, r11d
	cmp	r10, rdx
	setb	r11b
	xor	edx, edx
	cmp	rax, r9
	setb	dl
	cmp	rcx, r8
	cmovae	r11d, edx
	movzx	eax, r11b
.LBB18_5:
	ret
                                        # -- End function
	.def	cf_check_input;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_check_input                  # -- Begin function cf_check_input
	.p2align	4
cf_check_input:                         # @cf_check_input
# %bb.0:
	test	rdx, rdx
	setne	al
	test	rcx, rcx
	sete	cl
	and	cl, al
	movzx	eax, cl
	neg	eax
	ret
                                        # -- End function
	.def	cf_check_bounds;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_check_bounds                 # -- Begin function cf_check_bounds
	.p2align	4
cf_check_bounds:                        # @cf_check_bounds
# %bb.0:
	cmp	rcx, rdx
	setb	al
	cmp	rcx, r8
	seta	cl
	or	cl, al
	movzx	eax, cl
	neg	eax
	ret
                                        # -- End function
	.section	.debug$S,"dr"
	.p2align	2, 0x0
	.long	4                               # Debug section magic
	.long	241
	.long	.Ltmp1-.Ltmp0                   # Subsection size
.Ltmp0:
	.short	.Ltmp3-.Ltmp2                   # Record length
.Ltmp2:
	.short	4353                            # Record kind: S_OBJNAME
	.long	0                               # Signature
	.byte	0                               # Object name
	.p2align	2, 0x0
.Ltmp3:
	.short	.Ltmp5-.Ltmp4                   # Record length
.Ltmp4:
	.short	4412                            # Record kind: S_COMPILE3
	.long	0                               # Flags and language
	.short	208                             # CPUType
	.short	23                              # Frontend version
	.short	1
	.short	5
	.short	0
	.short	23015                           # Backend version
	.short	0
	.short	0
	.short	0
	.asciz	"clang version 23.1.5 (https://github.com/llvm/llvm-project 392dfff97d29b59d77e5cac6d4b6ef2585fe7117)" # Null-terminated compiler version string
	.p2align	2, 0x0
.Ltmp5:
.Ltmp1:
	.p2align	2, 0x0
	.addrsig
