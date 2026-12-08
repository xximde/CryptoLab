	.def	@feat.00;
	.scl	3;
	.type	0;
	.endef
	.globl	@feat.00
@feat.00 = 0
	.intel_syntax noprefix
	.file	"aes_ct64.c"
	.def	br_aes_ct64_bitslice_Sbox;
	.scl	2;
	.type	32;
	.endef
	.text
	.globl	br_aes_ct64_bitslice_Sbox       # -- Begin function br_aes_ct64_bitslice_Sbox
	.p2align	4
br_aes_ct64_bitslice_Sbox:              # @br_aes_ct64_bitslice_Sbox
.seh_proc br_aes_ct64_bitslice_Sbox
# %bb.0:
	push	r15
	.seh_pushreg r15
	push	r14
	.seh_pushreg r14
	push	r13
	.seh_pushreg r13
	push	r12
	.seh_pushreg r12
	push	rsi
	.seh_pushreg rsi
	push	rdi
	.seh_pushreg rdi
	push	rbp
	.seh_pushreg rbp
	push	rbx
	.seh_pushreg rbx
	sub	rsp, 128
	.seh_stackalloc 128
	.seh_endprologue
	mov	rdx, qword ptr [rcx + 56]
	mov	qword ptr [rsp + 48], rdx       # 8-byte Spill
	mov	rax, qword ptr [rcx + 48]
	mov	r9, qword ptr [rcx + 32]
	mov	rbx, qword ptr [rcx + 16]
	mov	r8, qword ptr [rcx]
	mov	qword ptr [rsp + 40], r8        # 8-byte Spill
	mov	r13, qword ptr [rcx + 8]
	mov	r10, rcx
	mov	rcx, rbx
	xor	rcx, r9
	mov	rsi, rcx
	mov	rcx, r13
	xor	rcx, rdx
	mov	r11, rcx
	mov	qword ptr [rsp + 8], rcx        # 8-byte Spill
	mov	rcx, rbx
	xor	rcx, rdx
	mov	r15, rcx
	mov	r12, qword ptr [r10 + 40]
	mov	rdi, r10
	mov	qword ptr [rsp + 120], r10      # 8-byte Spill
	xor	r12, rax
	mov	r10, r8
	xor	r10, r12
	mov	r8, r10
	mov	qword ptr [rsp], r10            # 8-byte Spill
	xor	r8, r9
	mov	qword ptr [rsp + 24], r8        # 8-byte Spill
	xor	r9, rdx
	mov	r8, r11
	xor	r8, rsi
	mov	qword ptr [rsp + 112], rsi      # 8-byte Spill
	mov	rcx, qword ptr [rdi + 24]
	xor	rcx, r8
	mov	rdi, r8
	mov	qword ptr [rsp + 72], r8        # 8-byte Spill
	xor	rbx, rcx
	xor	rcx, rax
	mov	rbp, rbx
	xor	rbp, r12
	mov	r14, rcx
	xor	r14, r9
	mov	qword ptr [rsp + 104], r9       # 8-byte Spill
	mov	rax, rbp
	xor	rax, r14
	mov	r8, rax
	mov	qword ptr [rsp + 96], rax       # 8-byte Spill
	mov	rax, r14
	and	rax, r9
	mov	r9, r8
	and	r9, rsi
	xor	r9, rax
	mov	r8, rbp
	mov	rdx, r15
	and	r8, r15
	xor	r8, rax
	mov	r11, r13
	xor	r11, r10
	mov	qword ptr [rsp + 64], r11       # 8-byte Spill
	mov	r13, r11
	xor	r13, r15
	mov	qword ptr [rsp + 80], r13       # 8-byte Spill
	mov	qword ptr [rsp + 88], r15       # 8-byte Spill
	mov	rax, rbx
	mov	qword ptr [rsp + 16], rbx       # 8-byte Spill
	mov	r15, rbx
	mov	rsi, qword ptr [rsp + 40]       # 8-byte Reload
	xor	r15, rsi
	mov	qword ptr [rsp + 32], r15       # 8-byte Spill
	and	rax, rdi
	mov	r10, r15
	and	r10, r13
	xor	rcx, rax
	xor	rcx, r10
	mov	r13, qword ptr [rsp + 24]       # 8-byte Reload
	and	r13, rsi
	xor	r13, rdx
	xor	r13, rbp
	xor	r13, rax
	xor	r12, r14
	mov	r10, r12
	mov	rdx, qword ptr [rsp + 8]        # 8-byte Reload
	and	r10, rdx
	mov	rax, r11
	mov	rdi, qword ptr [rsp]            # 8-byte Reload
	and	rax, rdi
	xor	rcx, r9
	xor	rax, r12
	xor	rax, r10
	xor	rax, rdx
	xor	rax, r9
	mov	r9, rdi
	mov	rdx, qword ptr [rsp + 48]       # 8-byte Reload
	xor	r9, rdx
	mov	qword ptr [rsp + 56], r9        # 8-byte Spill
	xor	r10, rdx
	mov	r15, r14
	xor	r15, rsi
	mov	rdx, r15
	and	rdx, r9
	xor	rdx, r12
	xor	r10, rdx
	xor	r13, r8
	xor	r10, r8
	mov	rdx, rcx
	xor	rdx, r13
	and	rcx, rax
	mov	r8, r10
	xor	r8, rcx
	mov	r9, r8
	and	r9, rdx
	xor	r9, r13
	mov	r11, r10
	xor	r11, rax
	xor	r13, rcx
	and	r13, r11
	mov	rbx, r13
	xor	r13, rcx
	xor	rbx, r10
	and	r13, r10
	xor	rax, r13
	xor	r13, r8
	and	r13, r9
	xor	r13, rdx
	and	qword ptr [rsp + 16], rax       # 8-byte Folded Spill
	mov	r11, rax
	and	rax, qword ptr [rsp + 72]       # 8-byte Folded Reload
	xor	r11, rbx
	mov	rcx, r13
	xor	rcx, r11
	and	qword ptr [rsp + 32], r11       # 8-byte Folded Spill
	and	r11, qword ptr [rsp + 80]       # 8-byte Folded Reload
	mov	r8, r9
	xor	r8, rbx
	mov	rdx, rsi
	and	rdx, rbx
	and	rbx, qword ptr [rsp + 24]       # 8-byte Folded Reload
	mov	r10, r13
	xor	r10, r9
	and	r12, r10
	and	r10, qword ptr [rsp + 8]        # 8-byte Folded Reload
	and	rdi, r13
	mov	qword ptr [rsp], rdi            # 8-byte Spill
	and	r13, qword ptr [rsp + 64]       # 8-byte Folded Reload
	and	r15, r9
	and	r9, qword ptr [rsp + 56]        # 8-byte Folded Reload
	mov	rsi, rcx
	xor	rsi, r8
	and	r14, r8
	and	r8, qword ptr [rsp + 104]       # 8-byte Folded Reload
	mov	rdi, qword ptr [rsp + 96]       # 8-byte Reload
	and	rdi, rsi
	and	rsi, qword ptr [rsp + 112]      # 8-byte Folded Reload
	and	rbp, rcx
	and	rcx, qword ptr [rsp + 88]       # 8-byte Folded Reload
	xor	rbx, r11
	xor	r11, rax
	xor	r13, r15
	mov	rax, r10
	xor	rax, rdx
	xor	r15, rdx
	mov	rdx, qword ptr [rsp + 16]       # 8-byte Reload
	xor	rdx, r12
	xor	r14, r12
	xor	rbp, rdi
	xor	r14, rdi
	xor	r8, rsi
	xor	rax, rdx
	mov	r12, rdx
	xor	r9, rax
	xor	rax, r13
	xor	rax, r8
	mov	rdi, qword ptr [rsp]            # 8-byte Reload
	xor	r8, rdi
	xor	rbp, r8
	xor	r8, r11
	xor	rdi, r14
	mov	rdx, rdi
	mov	rdi, qword ptr [rsp + 32]       # 8-byte Reload
	xor	rdi, r8
	xor	r8, r14
	xor	r10, r13
	xor	r9, rbp
	xor	r10, rbp
	xor	r12, rdi
	xor	rdi, r15
	xor	rcx, rsi
	xor	rbx, r9
	xor	rcx, rdx
	xor	rcx, r9
	mov	r9, qword ptr [rsp + 120]       # 8-byte Reload
	mov	qword ptr [r9 + 56], r8
	mov	r8, rdx
	xor	r8, r12
	not	r8
	mov	qword ptr [r9 + 48], r8
	not	rcx
	mov	qword ptr [r9 + 40], rcx
	mov	qword ptr [r9 + 32], r12
	mov	qword ptr [r9 + 24], rdi
	mov	qword ptr [r9 + 16], rbx
	not	r10
	mov	qword ptr [r9 + 8], r10
	not	rax
	mov	qword ptr [r9], rax
	.seh_startepilogue
	add	rsp, 128
	pop	rbx
	pop	rbp
	pop	rdi
	pop	rsi
	pop	r12
	pop	r13
	pop	r14
	pop	r15
	.seh_endepilogue
	ret
	.seh_endproc
                                        # -- End function
	.def	br_aes_ct64_ortho;
	.scl	2;
	.type	32;
	.endef
	.globl	br_aes_ct64_ortho               # -- Begin function br_aes_ct64_ortho
	.p2align	4
br_aes_ct64_ortho:                      # @br_aes_ct64_ortho
.seh_proc br_aes_ct64_ortho
# %bb.0:
	push	r15
	.seh_pushreg r15
	push	r14
	.seh_pushreg r14
	push	r13
	.seh_pushreg r13
	push	r12
	.seh_pushreg r12
	push	rsi
	.seh_pushreg rsi
	push	rdi
	.seh_pushreg rdi
	push	rbx
	.seh_pushreg rbx
	.seh_endprologue
	mov	rax, qword ptr [rcx]
	mov	r10, qword ptr [rcx + 8]
	movabs	rdi, 6148914691236517205
	mov	rdx, rax
	and	rdx, rdi
	movabs	r9, -3074457345618258603
	mov	r8, r10
	and	r8, r9
	lea	rsi, [rdx + 2*r8]
	shr	rax
	and	rax, rdi
	movabs	r14, -6148914691236517206
	and	r10, r14
	or	r10, rax
	mov	r8, qword ptr [rcx + 16]
	mov	rax, qword ptr [rcx + 24]
	mov	rdx, r8
	and	rdx, rdi
	mov	r11, rax
	and	r11, r9
	lea	rdx, [rdx + 2*r11]
	shr	r8
	and	r8, rdi
	and	rax, r14
	or	rax, r8
	mov	r8, qword ptr [rcx + 32]
	mov	r11, qword ptr [rcx + 40]
	mov	rbx, r8
	and	rbx, rdi
	mov	r15, r11
	and	r15, r9
	lea	rbx, [rbx + 2*r15]
	shr	r8
	and	r8, rdi
	and	r11, r14
	or	r11, r8
	mov	r15, qword ptr [rcx + 48]
	mov	r8, qword ptr [rcx + 56]
	mov	r12, r15
	and	r12, rdi
	and	r9, r8
	lea	r9, [r12 + 2*r9]
	shr	r15
	and	r15, rdi
	and	r8, r14
	or	r8, r15
	movabs	r14, 3689348814741910323
	mov	rdi, rsi
	and	rdi, r14
	movabs	r15, -922337203685477581
	mov	r12, rdx
	and	r12, r15
	lea	rdi, [rdi + 4*r12]
	shr	rsi, 2
	and	rsi, r14
	movabs	r12, -3689348814741910324
	and	rdx, r12
	or	rdx, rsi
	mov	rsi, r10
	and	rsi, r14
	mov	r13, rax
	and	r13, r15
	lea	rsi, [rsi + 4*r13]
	shr	r10, 2
	and	r10, r14
	and	rax, r12
	or	rax, r10
	mov	r10, rbx
	and	r10, r14
	mov	r13, r9
	and	r13, r15
	lea	r13, [r10 + 4*r13]
	shr	rbx, 2
	and	rbx, r14
	and	r9, r12
	or	r9, rbx
	mov	r10, r11
	and	r10, r14
	and	r15, r8
	lea	rbx, [r10 + 4*r15]
	shr	r11, 2
	and	r11, r14
	and	r8, r12
	or	r8, r11
	movabs	r10, 1085102592571150095
	mov	r14, rdi
	and	r14, r10
	mov	r15, r13
	shl	r15, 4
	movabs	r11, -1085102592571150096
	and	r15, r11
	or	r15, r14
	mov	qword ptr [rcx], r15
	shr	rdi, 4
	and	rdi, r10
	and	r13, r11
	or	r13, rdi
	mov	qword ptr [rcx + 32], r13
	mov	rdi, rsi
	and	rdi, r10
	mov	r14, rbx
	shl	r14, 4
	and	r14, r11
	or	r14, rdi
	mov	qword ptr [rcx + 8], r14
	shr	rsi, 4
	and	rsi, r10
	and	rbx, r11
	or	rbx, rsi
	mov	qword ptr [rcx + 40], rbx
	mov	rsi, rdx
	and	rsi, r10
	mov	rdi, r9
	shl	rdi, 4
	and	rdi, r11
	or	rdi, rsi
	mov	qword ptr [rcx + 16], rdi
	shr	rdx, 4
	and	rdx, r10
	and	r9, r11
	or	r9, rdx
	mov	qword ptr [rcx + 48], r9
	mov	rdx, rax
	and	rdx, r10
	mov	r9, r8
	shl	r9, 4
	and	r9, r11
	or	r9, rdx
	mov	qword ptr [rcx + 24], r9
	shr	rax, 4
	and	rax, r10
	and	r8, r11
	or	r8, rax
	mov	qword ptr [rcx + 56], r8
	.seh_startepilogue
	pop	rbx
	pop	rdi
	pop	rsi
	pop	r12
	pop	r13
	pop	r14
	pop	r15
	.seh_endepilogue
	ret
	.seh_endproc
                                        # -- End function
	.def	br_aes_ct64_interleave_in;
	.scl	2;
	.type	32;
	.endef
	.section	.rdata,"dr"
	.p2align	4, 0x0                          # -- Begin function br_aes_ct64_interleave_in
.LCPI2_0:
	.short	65535                           # 0xffff
	.short	0                               # 0x0
	.short	65535                           # 0xffff
	.short	0                               # 0x0
	.short	65535                           # 0xffff
	.short	0                               # 0x0
	.short	65535                           # 0xffff
	.short	0                               # 0x0
.LCPI2_1:
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.text
	.globl	br_aes_ct64_interleave_in
	.p2align	4
br_aes_ct64_interleave_in:              # @br_aes_ct64_interleave_in
# %bb.0:
	movq	xmm0, qword ptr [r8]            # xmm0 = mem[0],zero
	pxor	xmm1, xmm1
	punpckldq	xmm0, xmm1              # xmm0 = xmm0[0],xmm1[0],xmm0[1],xmm1[1]
	movq	xmm2, qword ptr [r8 + 8]        # xmm2 = mem[0],zero
	punpckldq	xmm2, xmm1              # xmm2 = xmm2[0],xmm1[0],xmm2[1],xmm1[1]
	movdqa	xmm1, xmm0
	psllq	xmm1, 16
	por	xmm1, xmm0
	movdqa	xmm0, xmm2
	psllq	xmm0, 16
	por	xmm0, xmm2
	movdqa	xmm2, xmmword ptr [rip + .LCPI2_0] # xmm2 = [65535,0,65535,0,65535,0,65535,0]
	pand	xmm1, xmm2
	pand	xmm2, xmm0
	movdqa	xmm3, xmm1
	psllq	xmm3, 8
	por	xmm3, xmm1
	pslld	xmm0, 16
	psllq	xmm2, 8
	por	xmm2, xmm0
	movdqa	xmm0, xmmword ptr [rip + .LCPI2_1] # xmm0 = [255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0]
	pand	xmm3, xmm0
	pandn	xmm0, xmm2
	por	xmm0, xmm3
	movq	qword ptr [rcx], xmm0
	pshufd	xmm0, xmm0, 238                 # xmm0 = xmm0[2,3,2,3]
	movq	qword ptr [rdx], xmm0
	ret
                                        # -- End function
	.def	br_aes_ct64_interleave_out;
	.scl	2;
	.type	32;
	.endef
	.section	.rdata,"dr"
	.p2align	4, 0x0                          # -- Begin function br_aes_ct64_interleave_out
.LCPI3_0:
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	0                               # 0x0
.LCPI3_1:
	.short	65535                           # 0xffff
	.short	0                               # 0x0
	.short	65535                           # 0xffff
	.short	0                               # 0x0
	.short	65535                           # 0xffff
	.short	0                               # 0x0
	.short	65535                           # 0xffff
	.short	0                               # 0x0
	.text
	.globl	br_aes_ct64_interleave_out
	.p2align	4
br_aes_ct64_interleave_out:             # @br_aes_ct64_interleave_out
# %bb.0:
	movq	xmm0, r8
	movq	xmm1, rdx
	punpcklqdq	xmm1, xmm0              # xmm1 = xmm1[0],xmm0[0]
	movdqa	xmm0, xmmword ptr [rip + .LCPI3_0] # xmm0 = [255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0]
	pand	xmm0, xmm1
	psrlw	xmm1, 8
	movdqa	xmm2, xmm1
	psrlq	xmm2, 8
	movdqa	xmm3, xmm0
	psrlq	xmm3, 8
	por	xmm3, xmm0
	por	xmm2, xmm1
	movdqa	xmm0, xmmword ptr [rip + .LCPI3_1] # xmm0 = [65535,0,65535,0,65535,0,65535,0]
	pand	xmm2, xmm0
	pand	xmm3, xmm0
	movdqa	xmm0, xmm3
	psrlq	xmm0, 16
	movdqa	xmm1, xmm2
	psrlq	xmm1, 16
	por	xmm1, xmm2
	por	xmm0, xmm3
	shufps	xmm0, xmm1, 136                 # xmm0 = xmm0[0,2],xmm1[0,2]
	movups	xmmword ptr [rcx], xmm0
	ret
                                        # -- End function
	.def	br_aes_ct64_keysched;
	.scl	2;
	.type	32;
	.endef
	.section	.rdata,"dr"
	.p2align	4, 0x0                          # -- Begin function br_aes_ct64_keysched
.LCPI4_0:
	.short	65535                           # 0xffff
	.short	0                               # 0x0
	.short	65535                           # 0xffff
	.short	0                               # 0x0
	.short	65535                           # 0xffff
	.short	0                               # 0x0
	.short	65535                           # 0xffff
	.short	0                               # 0x0
.LCPI4_1:
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	0                               # 0x0
.LCPI4_2:
	.zero	16,17
.LCPI4_3:
	.zero	16,34
.LCPI4_4:
	.zero	16,68
.LCPI4_5:
	.zero	16,136
	.text
	.globl	br_aes_ct64_keysched
	.p2align	4
br_aes_ct64_keysched:                   # @br_aes_ct64_keysched
.seh_proc br_aes_ct64_keysched
# %bb.0:
	push	r15
	.seh_pushreg r15
	push	r14
	.seh_pushreg r14
	push	r13
	.seh_pushreg r13
	push	r12
	.seh_pushreg r12
	push	rsi
	.seh_pushreg rsi
	push	rdi
	.seh_pushreg rdi
	push	rbp
	.seh_pushreg rbp
	push	rbx
	.seh_pushreg rbx
	sub	rsp, 488
	.seh_stackalloc 488
	movaps	xmmword ptr [rsp + 464], xmm12  # 16-byte Spill
	.seh_savexmm xmm12, 464
	movaps	xmmword ptr [rsp + 448], xmm11  # 16-byte Spill
	.seh_savexmm xmm11, 448
	movaps	xmmword ptr [rsp + 432], xmm10  # 16-byte Spill
	.seh_savexmm xmm10, 432
	movaps	xmmword ptr [rsp + 416], xmm9   # 16-byte Spill
	.seh_savexmm xmm9, 416
	movdqa	xmmword ptr [rsp + 400], xmm8   # 16-byte Spill
	.seh_savexmm xmm8, 400
	movdqa	xmmword ptr [rsp + 384], xmm7   # 16-byte Spill
	.seh_savexmm xmm7, 384
	movdqa	xmmword ptr [rsp + 368], xmm6   # 16-byte Spill
	.seh_savexmm xmm6, 368
	.seh_endprologue
	mov	rbx, r8
	mov	r8, rdx
	cmp	rbx, 16
	je	.LBB4_1
# %bb.2:
	cmp	rbx, 32
	je	.LBB4_5
# %bb.3:
	xor	eax, eax
	cmp	rbx, 24
	jne	.LBB4_16
# %bb.4:
	mov	qword ptr [rsp + 40], rcx       # 8-byte Spill
	mov	eax, 12
	jmp	.LBB4_6
.LBB4_5:
	mov	qword ptr [rsp + 40], rcx       # 8-byte Spill
	mov	eax, 14
	jmp	.LBB4_6
.LBB4_1:
	mov	qword ptr [rsp + 40], rcx       # 8-byte Spill
	mov	eax, 10
.LBB4_6:
	mov	r14, rbx
	shr	r14, 2
	mov	qword ptr [rsp + 120], rax      # 8-byte Spill
	lea	ebp, [4*rax]
	lea	rcx, [rsp + 128]
	mov	rdx, r14
	call	br_range_dec32le
	mov	rax, rbx
	and	rax, -4
	lea	r13, [rsp + rax]
	add	r13, 128
	mov	eax, dword ptr [rsp + rax + 124]
	mov	qword ptr [rsp + 112], rbp      # 8-byte Spill
	sub	rbp, r14
	add	rbp, 4
	pxor	xmm6, xmm6
	lea	r15, [rsp + 48]
	xor	r12d, r12d
	xor	esi, esi
	xor	edi, edi
	jmp	.LBB4_7
	.p2align	4
.LBB4_8:                                #   in Loop: Header=BB4_7 Depth=1
	rol	eax, 24
	movdqa	xmmword ptr [rsp + 48], xmm6
	movdqa	xmmword ptr [rsp + 96], xmm6
	movdqa	xmmword ptr [rsp + 80], xmm6
	movdqa	xmmword ptr [rsp + 64], xmm6
	mov	qword ptr [rsp + 48], rax
	mov	rcx, r15
	call	br_aes_ct64_ortho
	mov	rcx, r15
	call	br_aes_ct64_bitslice_Sbox
	mov	rcx, r15
	call	br_aes_ct64_ortho
	mov	eax, esi
	lea	rcx, [rip + Rcon]
	movzx	eax, byte ptr [rax + rcx]
	xor	eax, dword ptr [rsp + 48]
.LBB4_12:                               #   in Loop: Header=BB4_7 Depth=1
	xor	eax, dword ptr [rsp + 4*r12 + 128]
	mov	dword ptr [r13 + 4*r12], eax
	inc	edi
	xor	ecx, ecx
	cmp	edi, r14d
	mov	edx, 0
	cmove	edi, edx
	sete	cl
	add	esi, ecx
	inc	r12
	cmp	rbp, r12
	je	.LBB4_13
.LBB4_7:                                # =>This Inner Loop Header: Depth=1
	test	edi, edi
	je	.LBB4_8
# %bb.9:                                #   in Loop: Header=BB4_7 Depth=1
	cmp	rbx, 28
	jb	.LBB4_12
# %bb.10:                               #   in Loop: Header=BB4_7 Depth=1
	cmp	edi, 4
	jne	.LBB4_12
# %bb.11:                               #   in Loop: Header=BB4_7 Depth=1
	movdqa	xmmword ptr [rsp + 48], xmm6
	movdqa	xmmword ptr [rsp + 96], xmm6
	movdqa	xmmword ptr [rsp + 80], xmm6
	movdqa	xmmword ptr [rsp + 64], xmm6
	mov	eax, eax
	mov	qword ptr [rsp + 48], rax
	mov	rcx, r15
	call	br_aes_ct64_ortho
	mov	rcx, r15
	call	br_aes_ct64_bitslice_Sbox
	mov	rcx, r15
	call	br_aes_ct64_ortho
	mov	eax, dword ptr [rsp + 48]
	jmp	.LBB4_12
.LBB4_13:
	mov	esi, dword ptr [rsp + 112]      # 4-byte Reload
	mov	rdi, -4
	pxor	xmm6, xmm6
	movdqa	xmm7, xmmword ptr [rip + .LCPI4_0] # xmm7 = [65535,0,65535,0,65535,0,65535,0]
	movdqa	xmm8, xmmword ptr [rip + .LCPI4_1] # xmm8 = [255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0]
	lea	rbx, [rsp + 48]
	movaps	xmm9, xmmword ptr [rip + .LCPI4_2] # xmm9 = [1229782938247303441,1229782938247303441]
	movaps	xmm10, xmmword ptr [rip + .LCPI4_3] # xmm10 = [2459565876494606882,2459565876494606882]
	movaps	xmm11, xmmword ptr [rip + .LCPI4_4] # xmm11 = [4919131752989213764,4919131752989213764]
	movaps	xmm12, xmmword ptr [rip + .LCPI4_5] # xmm12 = [9838263505978427528,9838263505978427528]
	mov	r14, qword ptr [rsp + 40]       # 8-byte Reload
	.p2align	4
.LBB4_14:                               # =>This Inner Loop Header: Depth=1
	movq	xmm0, qword ptr [rsp + 4*rdi + 144] # xmm0 = mem[0],zero
	punpckldq	xmm0, xmm6              # xmm0 = xmm0[0],xmm6[0],xmm0[1],xmm6[1]
	movq	xmm1, qword ptr [rsp + 4*rdi + 152] # xmm1 = mem[0],zero
	punpckldq	xmm1, xmm6              # xmm1 = xmm1[0],xmm6[0],xmm1[1],xmm6[1]
	movdqa	xmm2, xmm0
	psllq	xmm2, 16
	por	xmm2, xmm0
	movdqa	xmm0, xmm1
	psllq	xmm0, 16
	por	xmm0, xmm1
	pand	xmm2, xmm7
	movdqa	xmm1, xmm0
	pand	xmm1, xmm7
	movdqa	xmm3, xmm2
	psllq	xmm3, 8
	por	xmm3, xmm2
	pslld	xmm0, 16
	psllq	xmm1, 8
	por	xmm1, xmm0
	movdqa	xmm0, xmm8
	pandn	xmm0, xmm1
	pand	xmm3, xmm8
	por	xmm3, xmm0
	pshufd	xmm0, xmm3, 68                  # xmm0 = xmm3[0,1,0,1]
	movdqa	xmmword ptr [rsp + 48], xmm0
	movq	qword ptr [rsp + 64], xmm3
	movdqu	xmmword ptr [rsp + 72], xmm3
	pshufd	xmm0, xmm3, 238                 # xmm0 = xmm3[2,3,2,3]
	movdqu	xmmword ptr [rsp + 88], xmm0
	movq	qword ptr [rsp + 104], xmm0
	mov	rcx, rbx
	call	br_aes_ct64_ortho
	movaps	xmm0, xmmword ptr [rsp + 48]
	movaps	xmm1, xmmword ptr [rsp + 64]
	movaps	xmm2, xmmword ptr [rsp + 80]
	movaps	xmm3, xmmword ptr [rsp + 96]
	movaps	xmm4, xmm0
	movlhps	xmm4, xmm2                      # xmm4 = xmm4[0],xmm2[0]
	andps	xmm4, xmm9
	unpckhpd	xmm0, xmm2                      # xmm0 = xmm0[1],xmm2[1]
	andps	xmm0, xmm10
	orps	xmm0, xmm4
	movaps	xmm2, xmm1
	movlhps	xmm2, xmm3                      # xmm2 = xmm2[0],xmm3[0]
	andps	xmm2, xmm11
	unpckhpd	xmm1, xmm3                      # xmm1 = xmm1[1],xmm3[1]
	andps	xmm1, xmm12
	orps	xmm1, xmm2
	orps	xmm1, xmm0
	movups	xmmword ptr [r14 + 4*rdi + 16], xmm1
	add	rdi, 4
	cmp	rdi, rsi
	jb	.LBB4_14
# %bb.15:
	mov	rax, qword ptr [rsp + 120]      # 8-byte Reload
.LBB4_16:
                                        # kill: def $eax killed $eax killed $rax
	movaps	xmm6, xmmword ptr [rsp + 368]   # 16-byte Reload
	movaps	xmm7, xmmword ptr [rsp + 384]   # 16-byte Reload
	movaps	xmm8, xmmword ptr [rsp + 400]   # 16-byte Reload
	movaps	xmm9, xmmword ptr [rsp + 416]   # 16-byte Reload
	movaps	xmm10, xmmword ptr [rsp + 432]  # 16-byte Reload
	movaps	xmm11, xmmword ptr [rsp + 448]  # 16-byte Reload
	movaps	xmm12, xmmword ptr [rsp + 464]  # 16-byte Reload
	.seh_startepilogue
	add	rsp, 488
	pop	rbx
	pop	rbp
	pop	rdi
	pop	rsi
	pop	r12
	pop	r13
	pop	r14
	pop	r15
	.seh_endepilogue
	ret
	.seh_endproc
                                        # -- End function
	.def	br_aes_ct64_skey_expand;
	.scl	2;
	.type	32;
	.endef
	.globl	br_aes_ct64_skey_expand         # -- Begin function br_aes_ct64_skey_expand
	.p2align	4
br_aes_ct64_skey_expand:                # @br_aes_ct64_skey_expand
.seh_proc br_aes_ct64_skey_expand
# %bb.0:
	push	rsi
	.seh_pushreg rsi
	push	rdi
	.seh_pushreg rdi
	push	rbx
	.seh_pushreg rbx
	.seh_endprologue
	add	edx, edx
	add	edx, 2
	je	.LBB5_3
# %bb.1:
	movabs	rax, 1229782938247303441
	mov	edx, edx
	shl	rdx, 2
	xor	r9d, r9d
	.p2align	4
.LBB5_2:                                # =>This Inner Loop Header: Depth=1
	mov	r10, qword ptr [r8 + 2*r9]
	mov	r11, r10
	and	r11, rax
	mov	rsi, r10
	shr	rsi
	and	rsi, rax
	mov	rdi, r10
	shr	rdi, 2
	and	rdi, rax
	shr	r10, 3
	and	r10, rax
	lea	r11, [r11 + 4*r11]
	lea	r11, [r11 + 2*r11]
	mov	ebx, r9d
	mov	qword ptr [rcx + 8*rbx], r11
	lea	r11, [rsi + 4*rsi]
	lea	r11, [r11 + 2*r11]
	lea	esi, [r9 + 1]
	mov	qword ptr [rcx + 8*rsi], r11
	lea	r11, [rdi + 4*rdi]
	lea	r11, [r11 + 2*r11]
	lea	esi, [r9 + 2]
	mov	qword ptr [rcx + 8*rsi], r11
	lea	r10, [r10 + 4*r10]
	lea	r10, [r10 + 2*r10]
	lea	r11d, [r9 + 3]
	mov	qword ptr [rcx + 8*r11], r10
	add	r9, 4
	cmp	rdx, r9
	jne	.LBB5_2
.LBB5_3:
	.seh_startepilogue
	pop	rbx
	pop	rdi
	pop	rsi
	.seh_endepilogue
	ret
	.seh_endproc
                                        # -- End function
	.section	.rdata,"dr"
Rcon:                                   # @Rcon
	.ascii	"\001\002\004\b\020 @\200\0336"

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
