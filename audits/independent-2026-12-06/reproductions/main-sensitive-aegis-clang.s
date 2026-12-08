	.def	@feat.00;
	.scl	3;
	.type	0;
	.endef
	.globl	@feat.00
@feat.00 = 0
	.intel_syntax noprefix
	.file	"aegis256.c"
	.def	cf_aegis_upstream_keybytes;
	.scl	2;
	.type	32;
	.endef
	.text
	.globl	cf_aegis_upstream_keybytes      # -- Begin function cf_aegis_upstream_keybytes
	.p2align	4
cf_aegis_upstream_keybytes:             # @cf_aegis_upstream_keybytes
# %bb.0:
	mov	eax, 32
	ret
                                        # -- End function
	.def	cf_aegis_upstream_npubbytes;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_aegis_upstream_npubbytes     # -- Begin function cf_aegis_upstream_npubbytes
	.p2align	4
cf_aegis_upstream_npubbytes:            # @cf_aegis_upstream_npubbytes
# %bb.0:
	mov	eax, 32
	ret
                                        # -- End function
	.def	cf_aegis_upstream_abytes_min;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_aegis_upstream_abytes_min    # -- Begin function cf_aegis_upstream_abytes_min
	.p2align	4
cf_aegis_upstream_abytes_min:           # @cf_aegis_upstream_abytes_min
# %bb.0:
	mov	eax, 16
	ret
                                        # -- End function
	.def	cf_aegis_upstream_abytes_max;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_aegis_upstream_abytes_max    # -- Begin function cf_aegis_upstream_abytes_max
	.p2align	4
cf_aegis_upstream_abytes_max:           # @cf_aegis_upstream_abytes_max
# %bb.0:
	mov	eax, 32
	ret
                                        # -- End function
	.def	cf_aegis_upstream_encrypt_detached;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_aegis_upstream_encrypt_detached # -- Begin function cf_aegis_upstream_encrypt_detached
	.p2align	4
cf_aegis_upstream_encrypt_detached:     # @cf_aegis_upstream_encrypt_detached
.seh_proc cf_aegis_upstream_encrypt_detached
# %bb.0:
	push	rbp
	.seh_pushreg rbp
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
	sub	rsp, 408
	.seh_stackalloc 408
	lea	rbp, [rsp + 128]
	.seh_setframe rbp, 128
	movaps	xmmword ptr [rbp + 256], xmm6   # 16-byte Spill
	.seh_savexmm xmm6, 384
	.seh_endprologue
	and	rsp, -32
	mov	r12, r9
	mov	qword ptr [rsp + 104], r8       # 8-byte Spill
	mov	qword ptr [rsp + 96], rdx       # 8-byte Spill
	mov	qword ptr [rsp + 72], rcx       # 8-byte Spill
	mov	r13, qword ptr [rbp + 400]
	mov	r14, qword ptr [rbp + 392]
	mov	rcx, qword ptr [rbp + 416]
	mov	rdx, qword ptr [rbp + 408]
	lea	r8, [rsp + 128]
	call	aegis256_init
	cmp	r13, 16
	jae	.LBB4_2
# %bb.1:
	xor	eax, eax
	jmp	.LBB4_4
.LBB4_2:
	xor	r15d, r15d
	lea	rsi, [rsp + 256]
	lea	rdi, [rsp + 48]
	lea	rbx, [rsp + 128]
	.p2align	4
.LBB4_3:                                # =>This Inner Loop Header: Depth=1
	movups	xmm0, xmmword ptr [r14 + r15]
	movaps	xmmword ptr [rsp + 48], xmm0
	mov	rcx, rsi
	mov	rdx, rdi
	call	aegis_pack_constant_input
	mov	rcx, rbx
	mov	rdx, rsi
	call	aegis_round_packed
	lea	rax, [r15 + 16]
	add	r15, 32
	cmp	r15, r13
	mov	r15, rax
	jbe	.LBB4_3
.LBB4_4:
	mov	r9, qword ptr [rbp + 384]
	mov	rsi, r13
	and	rsi, 15
	je	.LBB4_6
# %bb.5:
	add	r14, rax
	mov	r8d, 16
	sub	r8, rsi
	lea	rcx, [rsp + rsi]
	add	rcx, 80
	xor	edx, edx
	call	memset
	lea	rdi, [rsp + 80]
	mov	rcx, rdi
	mov	rdx, r14
	mov	r8, rsi
	call	memcpy
	lea	rsi, [rsp + 256]
	mov	rcx, rsi
	mov	rdx, rdi
	call	aegis_pack_constant_input
	lea	rcx, [rsp + 128]
	mov	rdx, rsi
	call	aegis_round_packed
	mov	r9, qword ptr [rbp + 384]
.LBB4_6:
	mov	qword ptr [rsp + 64], r12       # 8-byte Spill
	cmp	r9, 16
	jae	.LBB4_8
# %bb.7:
	xor	r15d, r15d
	jmp	.LBB4_10
.LBB4_8:
	xor	r13d, r13d
	lea	rsi, [rsp + 128]
	lea	rdi, [rsp + 256]
	lea	rbx, [rsp + 48]
	mov	r12, qword ptr [rsp + 72]       # 8-byte Reload
	mov	r14, qword ptr [rsp + 64]       # 8-byte Reload
	.p2align	4
.LBB4_9:                                # =>This Inner Loop Header: Depth=1
	lea	rcx, [rsp + 112]
	mov	rdx, rsi
	call	aegis256_keystream_packed
	movups	xmm0, xmmword ptr [r14 + r13]
	movaps	xmmword ptr [rsp + 48], xmm0
	mov	rcx, rdi
	mov	rdx, rbx
	call	aegis_pack_constant_input
	mov	rcx, rsi
	mov	rdx, rdi
	call	aegis_round_packed
	mov	r9, qword ptr [rbp + 384]
	movaps	xmm0, xmmword ptr [rsp + 112]
	xorps	xmm0, xmmword ptr [rsp + 48]
	movups	xmmword ptr [r12 + r13], xmm0
	lea	r15, [r13 + 16]
	add	r13, 32
	cmp	r13, r9
	mov	r13, r15
	jbe	.LBB4_9
.LBB4_10:
	mov	r14, r9
	and	r14, 15
	je	.LBB4_12
# %bb.11:
	mov	rdi, qword ptr [rsp + 64]       # 8-byte Reload
	add	rdi, r15
	mov	r8d, 16
	sub	r8, r14
	lea	rcx, [rsp + r14]
	add	rcx, 80
	xor	edx, edx
	call	memset
	lea	rsi, [rsp + 80]
	mov	rcx, rsi
	mov	rdx, rdi
	mov	r8, r14
	call	memcpy
	lea	rcx, [rsp + 48]
	lea	rdi, [rsp + 128]
	mov	rdx, rdi
	call	aegis256_keystream_packed
	movaps	xmm6, xmmword ptr [rsp + 80]
	lea	rbx, [rsp + 256]
	mov	rcx, rbx
	mov	rdx, rsi
	call	aegis_pack_constant_input
	mov	rcx, rdi
	mov	rdx, rbx
	call	aegis_round_packed
	xorps	xmm6, xmmword ptr [rsp + 48]
	movaps	xmmword ptr [rsp + 256], xmm6
	mov	rcx, qword ptr [rsp + 72]       # 8-byte Reload
	add	rcx, r15
	lea	rdx, [rsp + 256]
	mov	r8, r14
	call	memcpy
	mov	r9, qword ptr [rbp + 384]
.LBB4_12:
	lea	rax, [rsp + 128]
	mov	qword ptr [rsp + 32], rax
	mov	rcx, qword ptr [rsp + 96]       # 8-byte Reload
	mov	rdx, qword ptr [rsp + 104]      # 8-byte Reload
	mov	r8, qword ptr [rbp + 400]
	call	aegis256_mac
	xor	eax, eax
	movaps	xmm6, xmmword ptr [rbp + 256]   # 16-byte Reload
	.seh_startepilogue
	lea	rsp, [rbp + 280]
	pop	rbx
	pop	rdi
	pop	rsi
	pop	r12
	pop	r13
	pop	r14
	pop	r15
	pop	rbp
	.seh_endepilogue
	ret
	.seh_endproc
                                        # -- End function
	.def	aegis256_init;
	.scl	3;
	.type	32;
	.endef
	.section	.rdata,"dr"
	.p2align	4, 0x0                          # -- Begin function aegis256_init
.LCPI5_0:
	.long	1427652059                      # 0x55183ddb
	.long	4046439021                      # 0xf12fc26d
	.long	1110511904                      # 0x42311120
	.long	3710432627                      # 0xdd28b573
.LCPI5_1:
	.long	33620224                        # 0x2010100
	.long	218629379                       # 0xd080503
	.long	1496785429                      # 0x59372215
	.long	1652156816                      # 0x6279e990
.LCPI5_2:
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
.LCPI5_3:
	.short	65535                           # 0xffff
	.short	0                               # 0x0
	.short	65535                           # 0xffff
	.short	0                               # 0x0
	.short	65535                           # 0xffff
	.short	0                               # 0x0
	.short	65535                           # 0xffff
	.short	0                               # 0x0
.LCPI5_4:
	.zero	16,85
.LCPI5_5:
	.zero	16,51
.LCPI5_6:
	.zero	16,15
	.text
	.p2align	4
aegis256_init:                          # @aegis256_init
.seh_proc aegis256_init
# %bb.0:
	push	rbp
	.seh_pushreg rbp
	push	r15
	.seh_pushreg r15
	push	r14
	.seh_pushreg r14
	push	rsi
	.seh_pushreg rsi
	push	rdi
	.seh_pushreg rdi
	push	rbx
	.seh_pushreg rbx
	sub	rsp, 712
	.seh_stackalloc 712
	lea	rbp, [rsp + 128]
	.seh_setframe rbp, 128
	movaps	xmmword ptr [rbp + 560], xmm10  # 16-byte Spill
	.seh_savexmm xmm10, 688
	movdqa	xmmword ptr [rbp + 544], xmm9   # 16-byte Spill
	.seh_savexmm xmm9, 672
	movdqa	xmmword ptr [rbp + 528], xmm8   # 16-byte Spill
	.seh_savexmm xmm8, 656
	movaps	xmmword ptr [rbp + 512], xmm7   # 16-byte Spill
	.seh_savexmm xmm7, 640
	movaps	xmmword ptr [rbp + 496], xmm6   # 16-byte Spill
	.seh_savexmm xmm6, 624
	.seh_endprologue
	and	rsp, -32
	mov	rsi, r8
	movups	xmm0, xmmword ptr [rcx]
	movaps	xmmword ptr [rsp + 48], xmm0
	movups	xmm0, xmmword ptr [rcx + 16]
	movaps	xmmword ptr [rsp + 32], xmm0
	movq	xmm1, qword ptr [rdx]           # xmm1 = mem[0],zero
	movq	xmm2, qword ptr [rdx + 8]       # xmm2 = mem[0],zero
	movq	xmm0, qword ptr [rdx + 16]      # xmm0 = mem[0],zero
	movq	xmm3, qword ptr [rdx + 24]      # xmm3 = mem[0],zero
	xorps	xmm4, xmm4
	movups	xmmword ptr [r8 + 112], xmm4
	movups	xmmword ptr [r8 + 96], xmm4
	movdqa	xmm4, xmmword ptr [rip + .LCPI5_0] # xmm4 = [1427652059,4046439021,1110511904,3710432627]
	movdqu	xmmword ptr [r8 + 32], xmm4
	movdqa	xmm5, xmmword ptr [rip + .LCPI5_1] # xmm5 = [33620224,218629379,1496785429,1652156816]
	movdqu	xmmword ptr [r8 + 48], xmm5
	movdqa	xmm6, xmmword ptr [rsp + 48]
	pxor	xmm1, xmm6
	pshufd	xmm7, xmm6, 238                 # xmm7 = xmm6[2,3,2,3]
	pxor	xmm7, xmm2
	punpcklqdq	xmm1, xmm7              # xmm1 = xmm1[0],xmm7[0]
	movdqa	xmmword ptr [rsp + 80], xmm1
	pxor	xmm6, xmm5
	movdqu	xmmword ptr [r8], xmm1
	movdqu	xmmword ptr [r8 + 64], xmm6
	movdqa	xmm1, xmmword ptr [rsp + 32]
	pxor	xmm0, xmm1
	pshufd	xmm2, xmm1, 238                 # xmm2 = xmm1[2,3,2,3]
	pxor	xmm2, xmm3
	punpcklqdq	xmm0, xmm2              # xmm0 = xmm0[0],xmm2[0]
	movdqa	xmmword ptr [rsp + 64], xmm0
	pxor	xmm1, xmm4
	movdqu	xmmword ptr [r8 + 16], xmm0
	movdqu	xmmword ptr [r8 + 80], xmm1
	lea	rcx, [rsp + 480]
	lea	rdx, [rsp + 48]
	call	aegis_pack_constant_input
	lea	rcx, [rsp + 352]
	lea	rdx, [rsp + 32]
	call	aegis_pack_constant_input
	lea	rcx, [rsp + 224]
	lea	rdx, [rsp + 80]
	call	aegis_pack_constant_input
	lea	rcx, [rsp + 96]
	lea	rdx, [rsp + 64]
	call	aegis_pack_constant_input
	xor	eax, eax
	movdqa	xmm0, xmmword ptr [rip + .LCPI5_2] # xmm0 = [255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0]
	movdqa	xmm1, xmmword ptr [rip + .LCPI5_3] # xmm1 = [65535,0,65535,0,65535,0,65535,0]
	.p2align	4
.LBB5_1:                                # =>This Inner Loop Header: Depth=1
	movd	xmm2, dword ptr [rsi + rax + 52] # xmm2 = mem[0],zero,zero,zero
	movd	xmm3, dword ptr [rsi + rax + 36] # xmm3 = mem[0],zero,zero,zero
	punpckldq	xmm3, xmm2              # xmm3 = xmm3[0],xmm2[0],xmm3[1],xmm2[1]
	movd	xmm2, dword ptr [rsi + rax + 20] # xmm2 = mem[0],zero,zero,zero
	movd	xmm4, dword ptr [rsi + rax + 4] # xmm4 = mem[0],zero,zero,zero
	punpckldq	xmm4, xmm2              # xmm4 = xmm4[0],xmm2[0],xmm4[1],xmm2[1]
	punpcklqdq	xmm4, xmm3              # xmm4 = xmm4[0],xmm3[0]
	movd	xmm2, dword ptr [rsi + rax + 48] # xmm2 = mem[0],zero,zero,zero
	movd	xmm3, dword ptr [rsi + rax + 32] # xmm3 = mem[0],zero,zero,zero
	punpckldq	xmm3, xmm2              # xmm3 = xmm3[0],xmm2[0],xmm3[1],xmm2[1]
	movd	xmm2, dword ptr [rsi + rax + 16] # xmm2 = mem[0],zero,zero,zero
	movd	xmm5, dword ptr [rsi + rax]     # xmm5 = mem[0],zero,zero,zero
	punpckldq	xmm5, xmm2              # xmm5 = xmm5[0],xmm2[0],xmm5[1],xmm2[1]
	punpcklqdq	xmm5, xmm3              # xmm5 = xmm5[0],xmm3[0]
	movdqa	xmm2, xmm5
	psrld	xmm2, 8
	pxor	xmm2, xmm4
	movdqa	xmm3, xmm2
	pand	xmm3, xmm0
	pxor	xmm3, xmm4
	psllw	xmm2, 8
	pxor	xmm2, xmm5
	movd	xmm4, dword ptr [rsi + rax + 60] # xmm4 = mem[0],zero,zero,zero
	movd	xmm5, dword ptr [rsi + rax + 44] # xmm5 = mem[0],zero,zero,zero
	punpckldq	xmm5, xmm4              # xmm5 = xmm5[0],xmm4[0],xmm5[1],xmm4[1]
	movd	xmm4, dword ptr [rsi + rax + 28] # xmm4 = mem[0],zero,zero,zero
	movd	xmm6, dword ptr [rsi + rax + 12] # xmm6 = mem[0],zero,zero,zero
	punpckldq	xmm6, xmm4              # xmm6 = xmm6[0],xmm4[0],xmm6[1],xmm4[1]
	punpcklqdq	xmm6, xmm5              # xmm6 = xmm6[0],xmm5[0]
	movd	xmm4, dword ptr [rsi + rax + 56] # xmm4 = mem[0],zero,zero,zero
	movd	xmm5, dword ptr [rsi + rax + 40] # xmm5 = mem[0],zero,zero,zero
	punpckldq	xmm5, xmm4              # xmm5 = xmm5[0],xmm4[0],xmm5[1],xmm4[1]
	movd	xmm4, dword ptr [rsi + rax + 24] # xmm4 = mem[0],zero,zero,zero
	movd	xmm7, dword ptr [rsi + rax + 8] # xmm7 = mem[0],zero,zero,zero
	punpckldq	xmm7, xmm4              # xmm7 = xmm7[0],xmm4[0],xmm7[1],xmm4[1]
	punpcklqdq	xmm7, xmm5              # xmm7 = xmm7[0],xmm5[0]
	movdqa	xmm5, xmm7
	psrld	xmm5, 8
	pxor	xmm5, xmm6
	movdqa	xmm8, xmm5
	pand	xmm8, xmm0
	pxor	xmm8, xmm6
	psllw	xmm5, 8
	pxor	xmm5, xmm7
	movdqa	xmm6, xmm2
	psrld	xmm6, 16
	movdqa	xmm4, xmm5
	pand	xmm4, xmm1
	pxor	xmm4, xmm6
	movdqa	xmm6, xmm3
	psrld	xmm6, 16
	movdqa	xmm7, xmm8
	pand	xmm7, xmm1
	pxor	xmm7, xmm6
	movdqa	xmm6, xmm4
	pslld	xmm6, 16
	movdqa	xmm9, xmm7
	pslld	xmm9, 16
	pxor	xmm9, xmm3
	pxor	xmm6, xmm2
	pxor	xmm4, xmm5
	pxor	xmm7, xmm8
	movdqa	xmm2, xmm4
	punpckldq	xmm2, xmm7              # xmm2 = xmm2[0],xmm7[0],xmm2[1],xmm7[1]
	movdqa	xmm3, xmm6
	punpckldq	xmm3, xmm9              # xmm3 = xmm3[0],xmm9[0],xmm3[1],xmm9[1]
	movdqa	xmm5, xmm3
	punpckhqdq	xmm5, xmm2              # xmm5 = xmm5[1],xmm2[1]
	punpcklqdq	xmm3, xmm2              # xmm3 = xmm3[0],xmm2[0]
	punpckhdq	xmm4, xmm7              # xmm4 = xmm4[2],xmm7[2],xmm4[3],xmm7[3]
	punpckhdq	xmm6, xmm9              # xmm6 = xmm6[2],xmm9[2],xmm6[3],xmm9[3]
	movdqa	xmm2, xmm6
	punpckhqdq	xmm2, xmm4              # xmm2 = xmm2[1],xmm4[1]
	punpcklqdq	xmm6, xmm4              # xmm6 = xmm6[0],xmm4[0]
	movdqu	xmmword ptr [rsi + rax + 32], xmm6
	movdqu	xmmword ptr [rsi + rax + 48], xmm2
	movdqu	xmmword ptr [rsi + rax], xmm3
	movdqu	xmmword ptr [rsi + rax + 16], xmm5
	add	rax, 64
	cmp	rax, 128
	jne	.LBB5_1
# %bb.2:
	movdqu	xmm1, xmmword ptr [rsi]
	movdqu	xmm2, xmmword ptr [rsi + 16]
	movdqu	xmm4, xmmword ptr [rsi + 32]
	movdqu	xmm3, xmmword ptr [rsi + 48]
	movdqa	xmm0, xmm2
	psrld	xmm0, 1
	pxor	xmm0, xmm1
	movdqa	xmm5, xmmword ptr [rip + .LCPI5_4] # xmm5 = [1431655765,1431655765,1431655765,1431655765]
	pand	xmm0, xmm5
	pxor	xmm1, xmm0
	paddd	xmm0, xmm0
	pxor	xmm0, xmm2
	movdqa	xmm6, xmm3
	psrld	xmm6, 1
	pxor	xmm6, xmm4
	pand	xmm6, xmm5
	pxor	xmm4, xmm6
	paddd	xmm6, xmm6
	pxor	xmm6, xmm3
	movdqu	xmm3, xmmword ptr [rsi + 64]
	movdqu	xmm7, xmmword ptr [rsi + 80]
	movdqa	xmm2, xmm7
	psrld	xmm2, 1
	pxor	xmm2, xmm3
	pand	xmm2, xmm5
	pxor	xmm3, xmm2
	paddd	xmm2, xmm2
	pxor	xmm2, xmm7
	movdqu	xmm9, xmmword ptr [rsi + 96]
	movdqu	xmm7, xmmword ptr [rsi + 112]
	movdqa	xmm8, xmm7
	psrld	xmm8, 1
	pxor	xmm8, xmm9
	pand	xmm8, xmm5
	pxor	xmm9, xmm8
	paddd	xmm8, xmm8
	pxor	xmm8, xmm7
	movdqa	xmm5, xmm4
	psrld	xmm5, 2
	pxor	xmm5, xmm1
	movdqa	xmm10, xmmword ptr [rip + .LCPI5_5] # xmm10 = [858993459,858993459,858993459,858993459]
	pand	xmm5, xmm10
	pxor	xmm1, xmm5
	pslld	xmm5, 2
	pxor	xmm5, xmm4
	movdqa	xmm4, xmm6
	psrld	xmm4, 2
	pxor	xmm4, xmm0
	pand	xmm4, xmm10
	pxor	xmm0, xmm4
	pslld	xmm4, 2
	pxor	xmm4, xmm6
	movdqa	xmm7, xmm9
	psrld	xmm7, 2
	pxor	xmm7, xmm3
	pand	xmm7, xmm10
	pxor	xmm3, xmm7
	pslld	xmm7, 2
	pxor	xmm7, xmm9
	movdqa	xmm6, xmm8
	psrld	xmm6, 2
	pxor	xmm6, xmm2
	pand	xmm6, xmm10
	pxor	xmm2, xmm6
	pslld	xmm6, 2
	pxor	xmm6, xmm8
	movdqa	xmm9, xmm3
	psrld	xmm9, 4
	pxor	xmm9, xmm1
	movdqa	xmm8, xmmword ptr [rip + .LCPI5_6] # xmm8 = [252645135,252645135,252645135,252645135]
	pand	xmm9, xmm8
	pxor	xmm1, xmm9
	movdqu	xmmword ptr [rsi], xmm1
	pslld	xmm9, 4
	pxor	xmm9, xmm3
	movdqu	xmmword ptr [rsi + 64], xmm9
	movdqa	xmm1, xmm2
	psrld	xmm1, 4
	pxor	xmm1, xmm0
	pand	xmm1, xmm8
	pxor	xmm0, xmm1
	movdqu	xmmword ptr [rsi + 16], xmm0
	pslld	xmm1, 4
	pxor	xmm1, xmm2
	movdqu	xmmword ptr [rsi + 80], xmm1
	movdqa	xmm0, xmm7
	psrld	xmm0, 4
	pxor	xmm0, xmm5
	pand	xmm0, xmm8
	pxor	xmm5, xmm0
	movdqu	xmmword ptr [rsi + 32], xmm5
	pslld	xmm0, 4
	pxor	xmm0, xmm7
	movdqu	xmmword ptr [rsi + 96], xmm0
	movdqa	xmm0, xmm6
	psrld	xmm0, 4
	pxor	xmm0, xmm4
	pand	xmm0, xmm8
	pxor	xmm4, xmm0
	movdqu	xmmword ptr [rsi + 48], xmm4
	pslld	xmm0, 4
	pxor	xmm0, xmm6
	movdqu	xmmword ptr [rsi + 112], xmm0
	lea	rdi, [rsp + 480]
	mov	rcx, rsi
	mov	rdx, rdi
	call	aegis_round_packed
	lea	rbx, [rsp + 352]
	mov	rcx, rsi
	mov	rdx, rbx
	call	aegis_round_packed
	lea	r14, [rsp + 224]
	mov	rcx, rsi
	mov	rdx, r14
	call	aegis_round_packed
	lea	r15, [rsp + 96]
	mov	rcx, rsi
	mov	rdx, r15
	call	aegis_round_packed
	mov	rcx, rsi
	mov	rdx, rdi
	call	aegis_round_packed
	mov	rcx, rsi
	mov	rdx, rbx
	call	aegis_round_packed
	mov	rcx, rsi
	mov	rdx, r14
	call	aegis_round_packed
	mov	rcx, rsi
	mov	rdx, r15
	call	aegis_round_packed
	mov	rcx, rsi
	mov	rdx, rdi
	call	aegis_round_packed
	mov	rcx, rsi
	mov	rdx, rbx
	call	aegis_round_packed
	mov	rcx, rsi
	mov	rdx, r14
	call	aegis_round_packed
	mov	rcx, rsi
	mov	rdx, r15
	call	aegis_round_packed
	mov	rcx, rsi
	mov	rdx, rdi
	call	aegis_round_packed
	mov	rcx, rsi
	mov	rdx, rbx
	call	aegis_round_packed
	mov	rcx, rsi
	mov	rdx, r14
	call	aegis_round_packed
	mov	rcx, rsi
	mov	rdx, r15
	call	aegis_round_packed
	movaps	xmm6, xmmword ptr [rbp + 496]   # 16-byte Reload
	movaps	xmm7, xmmword ptr [rbp + 512]   # 16-byte Reload
	movaps	xmm8, xmmword ptr [rbp + 528]   # 16-byte Reload
	movaps	xmm9, xmmword ptr [rbp + 544]   # 16-byte Reload
	movaps	xmm10, xmmword ptr [rbp + 560]  # 16-byte Reload
	.seh_startepilogue
	lea	rsp, [rbp + 584]
	pop	rbx
	pop	rdi
	pop	rsi
	pop	r14
	pop	r15
	pop	rbp
	.seh_endepilogue
	ret
	.seh_endproc
                                        # -- End function
	.def	aegis256_mac;
	.scl	3;
	.type	32;
	.endef
	.p2align	4                               # -- Begin function aegis256_mac
aegis256_mac:                           # @aegis256_mac
.seh_proc aegis256_mac
# %bb.0:
	push	rbp
	.seh_pushreg rbp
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
	sub	rsp, 344
	.seh_stackalloc 344
	lea	rbp, [rsp + 128]
	.seh_setframe rbp, 128
	.seh_endprologue
	and	rsp, -32
	mov	r15, r9
	mov	r14, r8
	mov	rbx, rdx
	mov	rsi, rcx
	mov	rdi, qword ptr [rbp + 320]
	mov	r12, r8
	shr	r12, 29
	mov	r13, r9
	shr	r13, 29
	movups	xmm0, xmmword ptr [rdi]
	movups	xmm1, xmmword ptr [rdi + 16]
	movups	xmm2, xmmword ptr [rdi + 32]
	movups	xmm3, xmmword ptr [rdi + 48]
	movaps	xmmword ptr [rsp + 64], xmm0
	movaps	xmmword ptr [rsp + 80], xmm1
	movaps	xmmword ptr [rsp + 96], xmm2
	movaps	xmmword ptr [rsp + 112], xmm3
	movups	xmm0, xmmword ptr [rdi + 64]
	movaps	xmmword ptr [rsp + 128], xmm0
	movups	xmm0, xmmword ptr [rdi + 80]
	movaps	xmmword ptr [rsp + 144], xmm0
	movups	xmm0, xmmword ptr [rdi + 96]
	movaps	xmmword ptr [rsp + 160], xmm0
	movups	xmm0, xmmword ptr [rdi + 112]
	movaps	xmmword ptr [rsp + 176], xmm0
	lea	rcx, [rsp + 64]
	call	unpack
	movd	xmm0, r13d
	movd	xmm1, r15d
	pslld	xmm1, 3
	punpckldq	xmm1, xmm0              # xmm1 = xmm1[0],xmm0[0],xmm1[1],xmm0[1]
	movd	xmm0, r12d
	movd	xmm2, r14d
	pslld	xmm2, 3
	punpckldq	xmm2, xmm0              # xmm2 = xmm2[0],xmm0[0],xmm2[1],xmm0[1]
	punpcklqdq	xmm2, xmm1              # xmm2 = xmm2[0],xmm1[0]
	pxor	xmm2, xmmword ptr [rsp + 112]
	movdqa	xmmword ptr [rsp + 48], xmm2
	lea	r14, [rsp + 192]
	lea	rdx, [rsp + 48]
	mov	rcx, r14
	call	aegis_pack_constant_input
	mov	rcx, rdi
	mov	rdx, r14
	call	aegis_round_packed
	mov	rcx, rdi
	mov	rdx, r14
	call	aegis_round_packed
	mov	rcx, rdi
	mov	rdx, r14
	call	aegis_round_packed
	mov	rcx, rdi
	mov	rdx, r14
	call	aegis_round_packed
	mov	rcx, rdi
	mov	rdx, r14
	call	aegis_round_packed
	mov	rcx, rdi
	mov	rdx, r14
	call	aegis_round_packed
	mov	rcx, rdi
	mov	rdx, r14
	call	aegis_round_packed
	mov	rcx, rdi
	call	unpack
	cmp	rbx, 16
	je	.LBB6_3
# %bb.1:
	cmp	rbx, 32
	jne	.LBB6_4
# %bb.2:
	movups	xmm0, xmmword ptr [rdi]
	movups	xmm1, xmmword ptr [rdi + 16]
	xorps	xmm1, xmm0
	movups	xmm0, xmmword ptr [rdi + 32]
	xorps	xmm0, xmm1
	movaps	xmmword ptr [rsp + 48], xmm0
	movups	xmmword ptr [rsi], xmm0
	movdqu	xmm0, xmmword ptr [rdi + 48]
	movdqu	xmm1, xmmword ptr [rdi + 64]
	pxor	xmm1, xmm0
	movdqu	xmm0, xmmword ptr [rdi + 80]
	pxor	xmm0, xmm1
	movdqa	xmmword ptr [rsp + 48], xmm0
	movdqu	xmmword ptr [rsi + 16], xmm0
	jmp	.LBB6_5
.LBB6_3:
	movdqu	xmm0, xmmword ptr [rdi]
	movdqu	xmm1, xmmword ptr [rdi + 16]
	pxor	xmm1, xmm0
	movdqu	xmm0, xmmword ptr [rdi + 32]
	movdqu	xmm2, xmmword ptr [rdi + 48]
	pxor	xmm2, xmm0
	pxor	xmm2, xmm1
	movdqu	xmm0, xmmword ptr [rdi + 64]
	movdqu	xmm1, xmmword ptr [rdi + 80]
	pxor	xmm1, xmm0
	pxor	xmm1, xmm2
	movdqa	xmmword ptr [rsp + 48], xmm1
	movdqu	xmmword ptr [rsi], xmm1
	jmp	.LBB6_5
.LBB6_4:
	mov	rcx, rsi
	xor	edx, edx
	mov	r8, rbx
	call	memset
	nop
.LBB6_5:
	.seh_startepilogue
	lea	rsp, [rbp + 216]
	pop	rbx
	pop	rdi
	pop	rsi
	pop	r12
	pop	r13
	pop	r14
	pop	r15
	pop	rbp
	.seh_endepilogue
	ret
	.seh_endproc
                                        # -- End function
	.def	cf_aegis_upstream_encrypt;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_aegis_upstream_encrypt       # -- Begin function cf_aegis_upstream_encrypt
	.p2align	4
cf_aegis_upstream_encrypt:              # @cf_aegis_upstream_encrypt
.seh_proc cf_aegis_upstream_encrypt
# %bb.0:
	sub	rsp, 72
	.seh_stackalloc 72
	.seh_endprologue
	mov	rax, r8
	mov	r8, rdx
	movaps	xmm0, xmmword ptr [rsp + 112]
	movaps	xmm1, xmmword ptr [rsp + 128]
	lea	rdx, [rcx + r9]
	movups	xmmword ptr [rsp + 56], xmm1
	movups	xmmword ptr [rsp + 40], xmm0
	mov	qword ptr [rsp + 32], r9
	mov	r9, rax
	call	cf_aegis_upstream_encrypt_detached
	xor	eax, eax
	.seh_startepilogue
	add	rsp, 72
	.seh_endepilogue
	ret
	.seh_endproc
                                        # -- End function
	.def	cf_aegis_upstream_decrypt_detached;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_aegis_upstream_decrypt_detached # -- Begin function cf_aegis_upstream_decrypt_detached
	.p2align	4
cf_aegis_upstream_decrypt_detached:     # @cf_aegis_upstream_decrypt_detached
.seh_proc cf_aegis_upstream_decrypt_detached
# %bb.0:
	push	rbp
	.seh_pushreg rbp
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
	sub	rsp, 408
	.seh_stackalloc 408
	lea	rbp, [rsp + 128]
	.seh_setframe rbp, 128
	.seh_endprologue
	and	rsp, -32
	mov	qword ptr [rsp + 104], r9       # 8-byte Spill
	mov	qword ptr [rsp + 72], r8        # 8-byte Spill
	mov	r12, rdx
	mov	qword ptr [rsp + 96], rcx       # 8-byte Spill
	mov	r15, qword ptr [rbp + 400]
	mov	rsi, qword ptr [rbp + 392]
	mov	rcx, qword ptr [rbp + 416]
	mov	rdx, qword ptr [rbp + 408]
	lea	r8, [rsp + 256]
	call	aegis256_init
	cmp	r15, 16
	jae	.LBB8_2
# %bb.1:
	xor	eax, eax
	jmp	.LBB8_4
.LBB8_2:
	xor	edi, edi
	lea	rbx, [rsp + 128]
	lea	r14, [rsp + 48]
	lea	r13, [rsp + 256]
	.p2align	4
.LBB8_3:                                # =>This Inner Loop Header: Depth=1
	movups	xmm0, xmmword ptr [rsi + rdi]
	movaps	xmmword ptr [rsp + 48], xmm0
	mov	rcx, rbx
	mov	rdx, r14
	call	aegis_pack_constant_input
	mov	rcx, r13
	mov	rdx, rbx
	call	aegis_round_packed
	lea	rax, [rdi + 16]
	add	rdi, 32
	cmp	rdi, r15
	mov	rdi, rax
	jbe	.LBB8_3
.LBB8_4:
	mov	rbx, r15
	and	rbx, 15
	je	.LBB8_6
# %bb.5:
	add	rsi, rax
	mov	r8d, 16
	sub	r8, rbx
	lea	rcx, [rsp + rbx]
	add	rcx, 112
	xor	edx, edx
	call	memset
	lea	r14, [rsp + 112]
	mov	rcx, r14
	mov	rdx, rsi
	mov	r8, rbx
	call	memcpy
	lea	rsi, [rsp + 128]
	mov	rcx, rsi
	mov	rdx, r14
	call	aegis_pack_constant_input
	lea	rcx, [rsp + 256]
	mov	rdx, rsi
	call	aegis_round_packed
.LBB8_6:
	cmp	qword ptr [rsp + 96], 0         # 8-byte Folded Reload
	mov	rax, qword ptr [rsp + 72]       # 8-byte Reload
	je	.LBB8_7
# %bb.9:
	cmp	rax, 16
	jb	.LBB8_8
# %bb.10:
	xor	edi, edi
	lea	r15, [rsp + 80]
	lea	rbx, [rsp + 256]
	lea	r13, [rsp + 128]
	lea	r14, [rsp + 48]
	mov	rsi, qword ptr [rsp + 72]       # 8-byte Reload
	.p2align	4
.LBB8_11:                               # =>This Inner Loop Header: Depth=1
	movups	xmm0, xmmword ptr [r12 + rdi]
	movaps	xmmword ptr [rsp + 48], xmm0
	mov	rcx, r15
	mov	rdx, rbx
	call	aegis256_keystream_packed
	movaps	xmm0, xmmword ptr [rsp + 80]
	xorps	xmm0, xmmword ptr [rsp + 48]
	movaps	xmmword ptr [rsp + 48], xmm0
	mov	rcx, r13
	mov	rdx, r14
	call	aegis_pack_constant_input
	mov	rcx, rbx
	mov	rdx, r13
	call	aegis_round_packed
	movaps	xmm0, xmmword ptr [rsp + 48]
	mov	rax, qword ptr [rsp + 96]       # 8-byte Reload
	movups	xmmword ptr [rax + rdi], xmm0
	lea	rax, [rdi + 16]
	add	rdi, 32
	cmp	rdi, rsi
	mov	rdi, rax
	jbe	.LBB8_11
	jmp	.LBB8_14
.LBB8_7:
	cmp	rax, 16
	jae	.LBB8_12
.LBB8_8:
	xor	eax, eax
	mov	rsi, qword ptr [rsp + 72]       # 8-byte Reload
	jmp	.LBB8_14
.LBB8_12:
	xor	edi, edi
	lea	r15, [rsp + 80]
	lea	rbx, [rsp + 256]
	lea	r13, [rsp + 128]
	lea	r14, [rsp + 48]
	mov	rsi, qword ptr [rsp + 72]       # 8-byte Reload
	.p2align	4
.LBB8_13:                               # =>This Inner Loop Header: Depth=1
	movups	xmm0, xmmword ptr [r12 + rdi]
	movaps	xmmword ptr [rsp + 48], xmm0
	mov	rcx, r15
	mov	rdx, rbx
	call	aegis256_keystream_packed
	movaps	xmm0, xmmword ptr [rsp + 80]
	xorps	xmm0, xmmword ptr [rsp + 48]
	movaps	xmmword ptr [rsp + 48], xmm0
	mov	rcx, r13
	mov	rdx, r14
	call	aegis_pack_constant_input
	mov	rcx, rbx
	mov	rdx, r13
	call	aegis_round_packed
	lea	rax, [rdi + 16]
	add	rdi, 32
	cmp	rdi, rsi
	mov	rdi, rax
	jbe	.LBB8_13
.LBB8_14:
	mov	rbx, qword ptr [rbp + 384]
	mov	rdi, rsi
	and	rdi, 15
	mov	r15, qword ptr [rsp + 96]       # 8-byte Reload
	je	.LBB8_19
# %bb.15:
	test	r15, r15
	je	.LBB8_17
# %bb.16:
	lea	rbx, [r15 + rax]
	add	r12, rax
	mov	r14d, 16
	sub	r14, rdi
	lea	rsi, [rsp + rdi]
	add	rsi, 48
	mov	rcx, rsi
	xor	edx, edx
	mov	r8, r14
	call	memset
	lea	r13, [rsp + 48]
	mov	rcx, r13
	mov	rdx, r12
	mov	r8, rdi
	call	memcpy
	lea	rcx, [rsp + 80]
	lea	r12, [rsp + 256]
	mov	rdx, r12
	call	aegis256_keystream_packed
	movaps	xmm0, xmmword ptr [rsp + 80]
	xorps	xmm0, xmmword ptr [rsp + 48]
	movaps	xmmword ptr [rsp + 48], xmm0
	mov	rcx, rsi
	xor	edx, edx
	mov	r8, r14
	call	memset
	mov	rcx, rbx
	mov	rdx, r13
	mov	r8, rdi
	call	memcpy
	lea	rsi, [rsp + 128]
	mov	rcx, rsi
	mov	rdx, r13
	call	aegis_pack_constant_input
	mov	rcx, r12
	mov	rdx, rsi
	jmp	.LBB8_18
.LBB8_17:
	add	r12, rax
	mov	ebx, 16
	sub	rbx, rdi
	lea	r14, [rsp + rdi]
	add	r14, 48
	mov	rcx, r14
	xor	edx, edx
	mov	r8, rbx
	call	memset
	lea	r13, [rsp + 48]
	mov	rcx, r13
	mov	rdx, r12
	mov	r8, rdi
	call	memcpy
	lea	rcx, [rsp + 80]
	lea	rsi, [rsp + 256]
	mov	rdx, rsi
	call	aegis256_keystream_packed
	movaps	xmm0, xmmword ptr [rsp + 80]
	xorps	xmm0, xmmword ptr [rsp + 48]
	movaps	xmmword ptr [rsp + 48], xmm0
	mov	rcx, r14
	xor	edx, edx
	mov	r8, rbx
	call	memset
	lea	rbx, [rsp + 128]
	mov	rcx, rbx
	mov	rdx, r13
	call	aegis_pack_constant_input
	mov	rcx, rsi
	mov	rdx, rbx
.LBB8_18:
	call	aegis_round_packed
	mov	rsi, qword ptr [rsp + 72]       # 8-byte Reload
	mov	rbx, qword ptr [rbp + 384]
.LBB8_19:
	lea	rax, [rsp + 256]
	mov	qword ptr [rsp + 32], rax
	lea	rcx, [rsp + 128]
	mov	rdx, rbx
	mov	r8, qword ptr [rbp + 400]
	mov	r9, rsi
	call	aegis256_mac
	cmp	rbx, 32
	je	.LBB8_22
# %bb.20:
	mov	eax, -1
	cmp	rbx, 16
	jne	.LBB8_23
# %bb.21:
	lea	rcx, [rsp + 128]
	mov	rdx, qword ptr [rsp + 104]      # 8-byte Reload
	call	cf_aegis_upstream_verify_16
	jmp	.LBB8_23
.LBB8_22:
	lea	rcx, [rsp + 128]
	mov	rdx, qword ptr [rsp + 104]      # 8-byte Reload
	call	cf_aegis_upstream_verify_32
.LBB8_23:
	test	r15, r15
	sete	cl
	test	eax, eax
	sete	dl
	or	dl, cl
	jne	.LBB8_25
# %bb.24:
	mov	rcx, r15
	xor	edx, edx
	mov	r8, rsi
	mov	esi, eax
	call	memset
	mov	eax, esi
.LBB8_25:
	.seh_startepilogue
	lea	rsp, [rbp + 280]
	pop	rbx
	pop	rdi
	pop	rsi
	pop	r12
	pop	r13
	pop	r14
	pop	r15
	pop	rbp
	.seh_endepilogue
	ret
	.seh_endproc
                                        # -- End function
	.def	cf_aegis_upstream_decrypt;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_aegis_upstream_decrypt       # -- Begin function cf_aegis_upstream_decrypt
	.p2align	4
cf_aegis_upstream_decrypt:              # @cf_aegis_upstream_decrypt
.seh_proc cf_aegis_upstream_decrypt
# %bb.0:
	push	rsi
	.seh_pushreg rsi
	push	rdi
	.seh_pushreg rdi
	sub	rsp, 72
	.seh_stackalloc 72
	.seh_endprologue
	mov	rax, r8
	sub	rax, r9
	jae	.LBB9_1
# %bb.2:
	mov	eax, -1
	jmp	.LBB9_3
.LBB9_1:
	mov	r10, qword ptr [rsp + 152]
	mov	r11, qword ptr [rsp + 144]
	mov	rsi, qword ptr [rsp + 136]
	mov	rdi, qword ptr [rsp + 128]
	add	r8, rdx
	sub	r8, r9
	mov	qword ptr [rsp + 64], r10
	mov	qword ptr [rsp + 56], r11
	mov	qword ptr [rsp + 48], rsi
	mov	qword ptr [rsp + 40], rdi
	mov	qword ptr [rsp + 32], r9
	mov	r9, r8
	mov	r8, rax
	call	cf_aegis_upstream_decrypt_detached
	nop
.LBB9_3:
	.seh_startepilogue
	add	rsp, 72
	pop	rdi
	pop	rsi
	.seh_endepilogue
	ret
	.seh_endproc
                                        # -- End function
	.def	aegis_pack_constant_input;
	.scl	3;
	.type	32;
	.endef
	.section	.rdata,"dr"
	.p2align	4, 0x0                          # -- Begin function aegis_pack_constant_input
.LCPI10_0:
	.zero	16,85
.LCPI10_1:
	.zero	16,51
.LCPI10_2:
	.zero	16,15
	.text
	.p2align	4
aegis_pack_constant_input:              # @aegis_pack_constant_input
# %bb.0:
	xorps	xmm0, xmm0
	movups	xmmword ptr [rcx + 112], xmm0
	movups	xmmword ptr [rcx + 96], xmm0
	movups	xmmword ptr [rcx + 80], xmm0
	movups	xmmword ptr [rcx + 64], xmm0
	movups	xmmword ptr [rcx + 48], xmm0
	movups	xmmword ptr [rcx + 32], xmm0
	movups	xmmword ptr [rcx + 16], xmm0
	movups	xmmword ptr [rcx], xmm0
	mov	eax, dword ptr [rdx]
	mov	dword ptr [rcx], eax
	mov	r8d, dword ptr [rdx + 4]
	mov	dword ptr [rcx + 4], r8d
	mov	r10d, dword ptr [rdx + 8]
	mov	dword ptr [rcx + 8], r10d
	mov	r11d, dword ptr [rdx + 12]
	mov	edx, eax
	shr	edx, 8
	xor	edx, r8d
	and	edx, 16711935
	mov	r9d, edx
	shl	r9d, 8
	xor	edx, r8d
	xor	r9d, eax
	mov	eax, r10d
	shr	eax, 8
	xor	eax, r11d
	and	eax, 16711935
	mov	r8d, eax
	shl	r8d, 8
	xor	eax, r11d
	xor	r8d, r10d
	movd	xmm0, edx
	shr	edx, 16
	movd	xmm1, r9d
	shr	r9d, 16
	movzx	r10d, ax
	xor	r10d, edx
	movzx	edx, r8w
	xor	edx, r9d
	movd	xmm2, r10d
	movd	xmm3, edx
	punpckldq	xmm3, xmm2              # xmm3 = xmm3[0],xmm2[0],xmm3[1],xmm2[1]
	movdqa	xmm2, xmm3
	pslld	xmm2, 16
	punpcklqdq	xmm2, xmm3              # xmm2 = xmm2[0],xmm3[0]
	punpckldq	xmm1, xmm0              # xmm1 = xmm1[0],xmm0[0],xmm1[1],xmm0[1]
	movd	xmm0, eax
	movd	xmm3, r8d
	punpckldq	xmm3, xmm0              # xmm3 = xmm3[0],xmm0[0],xmm3[1],xmm0[1]
	punpcklqdq	xmm1, xmm3              # xmm1 = xmm1[0],xmm3[0]
	pxor	xmm1, xmm2
	movdqa	xmm4, xmmword ptr [rip + .LCPI10_0] # xmm4 = [1431655765,1431655765,1431655765,1431655765]
	pand	xmm4, xmm1
	pxor	xmm1, xmm4
	paddd	xmm4, xmm4
	movdqa	xmm0, xmmword ptr [rip + .LCPI10_1] # xmm0 = [858993459,858993459,858993459,858993459]
	movdqa	xmm2, xmm1
	pand	xmm2, xmm0
	pxor	xmm1, xmm2
	pslld	xmm2, 2
	pand	xmm0, xmm4
	pxor	xmm4, xmm0
	pslld	xmm0, 2
	movdqa	xmm3, xmmword ptr [rip + .LCPI10_2] # xmm3 = [252645135,252645135,252645135,252645135]
	movdqa	xmm5, xmm1
	pand	xmm5, xmm3
	pxor	xmm1, xmm5
	movdqu	xmmword ptr [rcx], xmm1
	pslld	xmm5, 4
	movdqu	xmmword ptr [rcx + 64], xmm5
	movdqa	xmm1, xmm4
	pand	xmm1, xmm3
	pxor	xmm4, xmm1
	movdqu	xmmword ptr [rcx + 16], xmm4
	pslld	xmm1, 4
	movdqu	xmmword ptr [rcx + 80], xmm1
	movdqu	xmm1, xmmword ptr [rcx + 96]
	movdqa	xmm4, xmm1
	psrld	xmm4, 4
	pxor	xmm4, xmm2
	pand	xmm4, xmm3
	pxor	xmm2, xmm4
	movdqu	xmmword ptr [rcx + 32], xmm2
	pslld	xmm4, 4
	pxor	xmm4, xmm1
	movdqu	xmmword ptr [rcx + 96], xmm4
	movdqu	xmm1, xmmword ptr [rcx + 112]
	movdqa	xmm2, xmm1
	psrld	xmm2, 4
	pxor	xmm2, xmm0
	pand	xmm2, xmm3
	pxor	xmm0, xmm2
	movdqu	xmmword ptr [rcx + 48], xmm0
	pslld	xmm2, 4
	pxor	xmm2, xmm1
	movdqu	xmmword ptr [rcx + 112], xmm2
	ret
                                        # -- End function
	.def	aegis_round_packed;
	.scl	3;
	.type	32;
	.endef
	.section	.rdata,"dr"
	.p2align	4, 0x0                          # -- Begin function aegis_round_packed
.LCPI11_0:
	.zero	16,124
.LCPI11_1:
	.zero	16,128
	.text
	.p2align	4
aegis_round_packed:                     # @aegis_round_packed
.seh_proc aegis_round_packed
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
	sub	rsp, 552
	.seh_stackalloc 552
	movaps	xmmword ptr [rsp + 528], xmm15  # 16-byte Spill
	.seh_savexmm xmm15, 528
	movaps	xmmword ptr [rsp + 512], xmm14  # 16-byte Spill
	.seh_savexmm xmm14, 512
	movaps	xmmword ptr [rsp + 496], xmm13  # 16-byte Spill
	.seh_savexmm xmm13, 496
	movaps	xmmword ptr [rsp + 480], xmm12  # 16-byte Spill
	.seh_savexmm xmm12, 480
	movaps	xmmword ptr [rsp + 464], xmm11  # 16-byte Spill
	.seh_savexmm xmm11, 464
	movaps	xmmword ptr [rsp + 448], xmm10  # 16-byte Spill
	.seh_savexmm xmm10, 448
	movaps	xmmword ptr [rsp + 432], xmm9   # 16-byte Spill
	.seh_savexmm xmm9, 432
	movaps	xmmword ptr [rsp + 416], xmm8   # 16-byte Spill
	.seh_savexmm xmm8, 416
	movaps	xmmword ptr [rsp + 400], xmm7   # 16-byte Spill
	.seh_savexmm xmm7, 400
	movaps	xmmword ptr [rsp + 384], xmm6   # 16-byte Spill
	.seh_savexmm xmm6, 384
	.seh_endprologue
	movdqu	xmm1, xmmword ptr [rcx + 112]
	movdqu	xmm2, xmmword ptr [rcx + 80]
	movdqa	xmmword ptr [rsp + 192], xmm2   # 16-byte Spill
	movdqa	xmm0, xmm1
	movdqa	xmmword ptr [rsp + 352], xmm1   # 16-byte Spill
	pxor	xmm0, xmm2
	movdqu	xmm8, xmmword ptr [rcx]
	movdqa	xmmword ptr [rsp + 240], xmm8   # 16-byte Spill
	movdqu	xmm7, xmmword ptr [rcx + 16]
	movdqu	xmm10, xmmword ptr [rcx + 32]
	movdqu	xmm2, xmmword ptr [rcx + 48]
	movdqa	xmmword ptr [rsp + 224], xmm2   # 16-byte Spill
	movdqa	xmm13, xmm10
	pxor	xmm13, xmm0
	movdqu	xmm15, xmmword ptr [rcx + 64]
	movdqa	xmmword ptr [rsp + 368], xmm15  # 16-byte Spill
	pxor	xmm15, xmm7
	pxor	xmm2, xmm15
	movdqa	xmm12, xmm13
	pxor	xmm12, xmm2
	movdqa	xmm9, xmm2
	movdqa	xmm11, xmm1
	pxor	xmm11, xmm7
	movdqa	xmm2, xmm7
	movdqa	xmmword ptr [rsp + 320], xmm7   # 16-byte Spill
	movdqa	xmm7, xmm12
	por	xmm7, xmm11
	movdqa	xmm6, xmm10
	pxor	xmm6, xmm8
	movdqa	xmm8, xmm6
	pxor	xmm8, xmm1
	movdqa	xmmword ptr [rsp + 208], xmm8   # 16-byte Spill
	pxor	xmm1, xmm9
	pxor	xmm9, xmm0
	movdqa	xmm3, xmm0
	pxor	xmm3, xmm2
	movdqa	xmm0, xmm8
	pxor	xmm0, xmm3
	movdqa	xmmword ptr [rsp + 48], xmm3    # 16-byte Spill
	movdqa	xmm14, xmm0
	pxor	xmm14, xmm1
	movdqa	xmmword ptr [rsp + 32], xmm14   # 16-byte Spill
	movdqa	xmm4, xmm1
	movdqa	xmmword ptr [rsp + 176], xmm1   # 16-byte Spill
	movdqu	xmm1, xmmword ptr [rcx + 96]
	movdqa	xmmword ptr [rsp + 336], xmm1   # 16-byte Spill
	pxor	xmm15, xmm1
	movdqa	xmm5, xmm15
	pxor	xmm5, xmm6
	movdqa	xmm2, xmm5
	movdqa	xmmword ptr [rsp + 144], xmm5   # 16-byte Spill
	pxor	xmm2, xmm12
	movdqa	xmmword ptr [rsp + 16], xmm2    # 16-byte Spill
	movdqa	xmmword ptr [rsp + 288], xmm12  # 16-byte Spill
	pand	xmm14, xmm2
	movdqa	xmm2, xmm13
	pxor	xmm2, xmm1
	movdqa	xmmword ptr [rsp + 112], xmm2   # 16-byte Spill
	pand	xmm2, xmm3
	pxor	xmm7, xmm2
	pxor	xmm7, xmm14
	movdqa	xmm13, xmm6
	pxor	xmm13, xmm9
	movdqa	xmm3, xmm0
	movdqa	xmmword ptr [rsp + 128], xmm0   # 16-byte Spill
	por	xmm0, xmm13
	movdqa	xmmword ptr [rsp + 160], xmm13  # 16-byte Spill
	movdqa	xmm8, xmm15
	movdqa	xmmword ptr [rsp + 304], xmm10  # 16-byte Spill
	pxor	xmm15, xmm10
	movdqa	xmm1, xmm15
	pand	xmm1, xmmword ptr [rsp + 192]   # 16-byte Folded Reload
	movdqa	xmm14, xmmword ptr [rsp + 224]  # 16-byte Reload
	pxor	xmm10, xmm14
	movdqa	xmmword ptr [rsp + 64], xmm10   # 16-byte Spill
	pand	xmm10, xmm4
	pxor	xmm1, xmm10
	pxor	xmm1, xmm0
	movdqa	xmm0, xmmword ptr [rsp + 208]   # 16-byte Reload
	movdqa	xmm4, xmm0
	pxor	xmm4, xmm9
	por	xmm5, xmm4
	pand	xmm12, xmm11
	pxor	xmm12, xmm5
	pxor	xmm8, xmm14
	movdqa	xmm5, xmm8
	movdqa	xmmword ptr [rsp + 96], xmm8    # 16-byte Spill
	pxor	xmm5, xmmword ptr [rsp + 240]   # 16-byte Folded Reload
	movdqa	xmm14, xmm5
	movdqa	xmmword ptr [rsp + 80], xmm5    # 16-byte Spill
	pand	xmm14, xmm0
	pxor	xmm7, xmm14
	pxor	xmm1, xmm14
	movdqa	xmm6, xmm3
	pand	xmm6, xmm13
	pxor	xmm6, xmm14
	pxor	xmm6, xmm12
	movdqa	xmm14, xmm8
	pand	xmm14, xmm9
	movdqa	xmm8, xmm9
	pxor	xmm14, xmm10
	movdqa	xmm10, xmm5
	por	xmm10, xmm0
	pxor	xmm14, xmm10
	pxor	xmm14, xmm2
	movdqa	xmm12, xmm6
	pandn	xmm12, xmm1
	movdqa	xmm10, xmm6
	pandn	xmm10, xmm14
	pxor	xmm10, xmm1
	pand	xmm10, xmm7
	movdqa	xmm9, xmm1
	pandn	xmm9, xmm6
	pxor	xmm10, xmm9
	pxor	xmm9, xmm7
	pandn	xmm9, xmm14
	pxor	xmm9, xmm1
	pandn	xmm1, xmm7
	pxor	xmm1, xmm6
	pand	xmm1, xmm14
	pxor	xmm1, xmm12
	pxor	xmm12, xmm14
	pandn	xmm12, xmm7
	pxor	xmm12, xmm6
	movdqa	xmm2, xmm1
	pxor	xmm2, xmm10
	movdqa	xmm14, xmm9
	pxor	xmm14, xmm12
	pand	xmm15, xmm12
	movdqa	xmm0, xmmword ptr [rsp + 176]   # 16-byte Reload
	pand	xmm0, xmm12
	movdqa	xmmword ptr [rsp + 176], xmm0   # 16-byte Spill
	pand	xmm8, xmm10
	movdqa	xmm5, xmmword ptr [rsp + 64]    # 16-byte Reload
	pand	xmm5, xmm10
	pxor	xmm12, xmm10
	movdqa	xmm10, xmm2
	movdqa	xmmword ptr [rsp + 256], xmm2   # 16-byte Spill
	pxor	xmm10, xmm14
	movdqa	xmm13, xmmword ptr [rsp + 112]  # 16-byte Reload
	pand	xmm13, xmm10
	pxor	xmm13, xmm15
	pand	xmm4, xmm1
	pxor	xmm4, xmm0
	movdqa	xmm7, xmmword ptr [rsp + 32]    # 16-byte Reload
	pand	xmm7, xmm9
	pxor	xmm4, xmm7
	movdqa	xmm3, xmm8
	pxor	xmm3, xmm4
	movdqa	xmmword ptr [rsp + 64], xmm3    # 16-byte Spill
	movdqa	xmm0, xmmword ptr [rsp + 160]   # 16-byte Reload
	pand	xmm0, xmm14
	pxor	xmm0, xmm5
	movdqa	xmmword ptr [rsp + 160], xmm0   # 16-byte Spill
	movdqa	xmm8, xmm5
	movdqa	xmm6, xmm3
	pxor	xmm6, xmm0
	movdqa	xmmword ptr [rsp + 272], xmm6   # 16-byte Spill
	movdqa	xmm0, xmm12
	pand	xmm0, xmmword ptr [rsp + 192]   # 16-byte Folded Reload
	pxor	xmm0, xmm13
	movdqa	xmm5, xmm13
	pcmpeqd	xmm3, xmm3
	pxor	xmm5, xmm3
	pcmpeqd	xmm13, xmm13
	pxor	xmm5, xmm6
	pshufd	xmm6, xmm5, 255                 # xmm6 = xmm5[3,3,3,3]
	movd	r14d, xmm6
	pshufd	xmm6, xmm5, 238                 # xmm6 = xmm5[2,3,2,3]
	movd	r15d, xmm6
	pshufd	xmm6, xmm5, 85                  # xmm6 = xmm5[1,1,1,1]
	movd	ebp, xmm6
	movdqa	xmm6, xmm1
	pxor	xmm6, xmm9
	pand	xmm11, xmm6
	pxor	xmm11, xmm7
	pand	xmm9, xmmword ptr [rsp + 16]    # 16-byte Folded Reload
	pxor	xmm9, xmm15
	pand	xmm10, xmmword ptr [rsp + 48]   # 16-byte Folded Reload
	pand	xmm1, xmmword ptr [rsp + 144]   # 16-byte Folded Reload
	pxor	xmm1, xmm8
	pand	xmm12, xmmword ptr [rsp + 96]   # 16-byte Folded Reload
	pand	xmm14, xmmword ptr [rsp + 128]  # 16-byte Folded Reload
	movdqa	xmm7, xmmword ptr [rsp + 80]    # 16-byte Reload
	pand	xmm7, xmm2
	movdqa	xmm3, xmm7
	pxor	xmm3, xmm12
	pxor	xmm14, xmm3
	pxor	xmm14, xmm4
	pxor	xmm11, xmm9
	pxor	xmm10, xmm1
	pxor	xmm11, xmm10
	pxor	xmm0, xmm14
	movdqa	xmmword ptr [rsp + 80], xmm0    # 16-byte Spill
	pxor	xmm11, xmm0
	pshufd	xmm0, xmm11, 85                 # xmm0 = xmm11[1,1,1,1]
	movd	r11d, xmm0
	pshufd	xmm0, xmm11, 238                # xmm0 = xmm11[2,3,2,3]
	movd	r8d, xmm0
	movd	eax, xmm5
	movd	esi, xmm11
	mov	dword ptr [rsp + 144], esi      # 4-byte Spill
	pshufd	xmm0, xmm11, 255                # xmm0 = xmm11[3,3,3,3]
	movd	ebx, xmm0
	rol	r14d, 8
	rol	r15d, 16
	rol	ebp, 24
	rol	r8d, 16
	rol	ebx, 8
	mov	dword ptr [rsp + 128], ebx      # 4-byte Spill
	mov	r10d, ebx
	xor	r10d, r8d
	mov	dword ptr [rsp + 32], r10d      # 4-byte Spill
	mov	edi, r8d
	mov	dword ptr [rsp + 112], r8d      # 4-byte Spill
	mov	r8d, eax
	xor	r8d, ebp
	mov	r9d, r14d
	xor	r9d, r8d
	xor	r9d, r10d
	mov	r12d, esi
	xor	r12d, ebx
	mov	dword ptr [rsp + 16], r12d      # 4-byte Spill
	mov	r10d, r15d
	xor	r10d, r8d
	xor	r10d, r12d
	movd	xmm0, r10d
	movd	xmm5, r9d
	punpckldq	xmm5, xmm0              # xmm5 = xmm5[0],xmm0[0],xmm5[1],xmm0[1]
	mov	r9d, r14d
	xor	r9d, r15d
	mov	r10d, r9d
	xor	r10d, ebp
	rol	r11d, 24
	mov	dword ptr [rsp + 96], r11d      # 4-byte Spill
	xor	esi, r11d
	mov	dword ptr [rsp + 48], esi       # 4-byte Spill
	xor	r10d, esi
	mov	ebx, edi
	xor	ebx, r11d
	mov	r11d, r9d
	xor	r11d, eax
	xor	r11d, ebx
	mov	dword ptr [rsp + 12], ebx       # 4-byte Spill
	movd	xmm0, r11d
	movd	xmm11, r10d
	punpckldq	xmm11, xmm0             # xmm11 = xmm11[0],xmm0[0],xmm11[1],xmm0[1]
	punpcklqdq	xmm11, xmm5             # xmm11 = xmm11[0],xmm5[0]
	movdqa	xmm0, xmm11
	psrld	xmm0, 1
	movdqa	xmm8, xmmword ptr [rip + .LCPI11_0] # xmm8 = [2088533116,2088533116,2088533116,2088533116]
	pand	xmm0, xmm8
	pslld	xmm11, 5
	movdqa	xmm15, xmmword ptr [rip + .LCPI11_1] # xmm15 = [2155905152,2155905152,2155905152,2155905152]
	pand	xmm11, xmm15
	por	xmm11, xmm0
	pxor	xmm3, xmmword ptr [rsp + 160]   # 16-byte Folded Reload
	pxor	xmm3, xmm13
	pshufd	xmm0, xmm3, 255                 # xmm0 = xmm3[3,3,3,3]
	movd	r13d, xmm0
	pshufd	xmm0, xmm3, 238                 # xmm0 = xmm3[2,3,2,3]
	movd	r12d, xmm0
	pshufd	xmm0, xmm3, 85                  # xmm0 = xmm3[1,1,1,1]
	movd	r10d, xmm0
	movd	esi, xmm3
	rol	r13d, 8
	rol	r12d, 16
	mov	edi, r13d
	xor	edi, r12d
	xor	ebp, edi
	xor	ebp, r15d
	xor	eax, r12d
	xor	eax, r14d
	rol	r10d, 24
	xor	ebp, ebx
	xor	ebp, esi
	xor	r9d, r10d
	xor	r9d, dword ptr [rsp + 32]       # 4-byte Folded Reload
	xor	r13d, esi
	xor	r9d, r13d
	xor	esi, r10d
	xor	eax, esi
	xor	eax, dword ptr [rsp + 16]       # 4-byte Folded Reload
	movd	xmm0, eax
	movd	xmm3, r9d
	punpckldq	xmm3, xmm0              # xmm3 = xmm3[0],xmm0[0],xmm3[1],xmm0[1]
	mov	eax, edi
	xor	eax, r10d
	xor	eax, r8d
	mov	ebx, dword ptr [rsp + 48]       # 4-byte Reload
	xor	eax, ebx
	movd	xmm4, eax
	movd	xmm0, ebp
	punpckldq	xmm4, xmm0              # xmm4 = xmm4[0],xmm0[0],xmm4[1],xmm0[1]
	punpcklqdq	xmm4, xmm3              # xmm4 = xmm4[0],xmm3[0]
	movdqa	xmm0, xmm4
	psrld	xmm0, 1
	pand	xmm0, xmm8
	pslld	xmm4, 5
	pand	xmm4, xmm15
	por	xmm4, xmm0
	pand	xmm6, xmmword ptr [rsp + 288]   # 16-byte Folded Reload
	pxor	xmm12, xmm6
	pxor	xmm12, xmm1
	pshufd	xmm0, xmm12, 255                # xmm0 = xmm12[3,3,3,3]
	movd	r11d, xmm0
	pshufd	xmm0, xmm12, 238                # xmm0 = xmm12[2,3,2,3]
	movd	ebp, xmm0
	pshufd	xmm0, xmm12, 85                 # xmm0 = xmm12[1,1,1,1]
	movd	r14d, xmm0
	movd	eax, xmm12
	rol	r11d, 8
	rol	ebp, 16
	rol	r14d, 24
	mov	r9d, ebp
	xor	r9d, r14d
	xor	r12d, eax
	mov	r15d, r11d
	mov	r8d, r11d
	xor	r11d, eax
	xor	eax, r14d
	xor	r14d, r11d
	xor	r14d, edi
	xor	r8d, ebp
	xor	ebp, eax
	xor	ebp, r13d
	movd	xmm0, ebp
	movd	xmm3, r14d
	punpckldq	xmm3, xmm0              # xmm3 = xmm3[0],xmm0[0],xmm3[1],xmm0[1]
	xor	r15d, r9d
	xor	r15d, esi
	xor	r10d, r8d
	xor	r12d, r10d
	movd	xmm1, r15d
	movd	xmm0, r12d
	punpckldq	xmm1, xmm0              # xmm1 = xmm1[0],xmm0[0],xmm1[1],xmm0[1]
	punpcklqdq	xmm1, xmm3              # xmm1 = xmm1[0],xmm3[0]
	movdqa	xmm0, xmm1
	psrld	xmm0, 1
	pand	xmm0, xmm8
	pslld	xmm1, 5
	pand	xmm1, xmm15
	por	xmm1, xmm0
	pxor	xmm10, xmmword ptr [rsp + 176]  # 16-byte Folded Reload
	pxor	xmm10, xmm14
	pxor	xmm9, xmmword ptr [rsp + 272]   # 16-byte Folded Reload
	pxor	xmm10, xmm9
	pshufd	xmm0, xmm10, 255                # xmm0 = xmm10[3,3,3,3]
	movd	r14d, xmm0
	pshufd	xmm0, xmm10, 238                # xmm0 = xmm10[2,3,2,3]
	movd	esi, xmm0
	pshufd	xmm0, xmm10, 85                 # xmm0 = xmm10[1,1,1,1]
	movd	ebp, xmm0
	movd	edi, xmm10
	rol	r14d, 8
	rol	esi, 16
	mov	r10d, r14d
	xor	r10d, esi
	mov	r15d, esi
	xor	esi, r11d
	rol	ebp, 24
	xor	r15d, ebp
	xor	r8d, ebp
	mov	r12d, dword ptr [rsp + 32]      # 4-byte Reload
	xor	r8d, r12d
	mov	r11d, r14d
	xor	r14d, edi
	xor	r8d, r14d
	xor	esi, dword ptr [rsp + 16]       # 4-byte Folded Reload
	xor	ebp, edi
	xor	esi, ebp
	movd	xmm0, esi
	movd	xmm5, r8d
	punpckldq	xmm5, xmm0              # xmm5 = xmm5[0],xmm0[0],xmm5[1],xmm0[1]
	xor	r11d, r15d
	xor	eax, ebx
	xor	eax, r11d
	xor	r9d, edi
	mov	r8d, r10d
	mov	ebx, dword ptr [rsp + 12]       # 4-byte Reload
	xor	r8d, ebx
	xor	r9d, r8d
	movd	xmm0, r9d
	movd	xmm3, eax
	punpckldq	xmm3, xmm0              # xmm3 = xmm3[0],xmm0[0],xmm3[1],xmm0[1]
	punpcklqdq	xmm3, xmm5              # xmm3 = xmm3[0],xmm5[0]
	movdqa	xmm0, xmm3
	psrld	xmm0, 1
	pand	xmm0, xmm8
	pslld	xmm3, 5
	pand	xmm3, xmm15
	por	xmm3, xmm0
	pxor	xmm6, xmm7
	pxor	xmm6, xmm9
	pshufd	xmm0, xmm6, 255                 # xmm0 = xmm6[3,3,3,3]
	movd	eax, xmm0
	pshufd	xmm0, xmm6, 238                 # xmm0 = xmm6[2,3,2,3]
	movd	r9d, xmm0
	pshufd	xmm0, xmm6, 85                  # xmm0 = xmm6[1,1,1,1]
	movd	r8d, xmm0
	movd	r11d, xmm6
	rol	eax, 8
	rol	r8d, 24
	mov	esi, r8d
	xor	esi, r12d
	mov	r13d, eax
	mov	r12d, eax
	xor	eax, r11d
	xor	r10d, eax
	xor	r10d, esi
	rol	r9d, 16
	mov	edi, r9d
	xor	edi, r8d
	xor	r12d, r9d
	xor	r9d, dword ptr [rsp + 16]       # 4-byte Folded Reload
	xor	r8d, r11d
	xor	r14d, r8d
	xor	r14d, r9d
	movd	xmm0, r14d
	movd	xmm2, r10d
	punpckldq	xmm2, xmm0              # xmm2 = xmm2[0],xmm0[0],xmm2[1],xmm0[1]
	xor	r13d, edi
	xor	ebp, dword ptr [rsp + 48]       # 4-byte Folded Reload
	xor	ebp, r13d
	xor	r15d, r11d
	mov	r9d, r12d
	xor	r9d, ebx
	xor	r15d, r9d
	movd	xmm5, r15d
	movd	xmm0, ebp
	punpckldq	xmm0, xmm5              # xmm0 = xmm0[0],xmm5[0],xmm0[1],xmm5[1]
	punpcklqdq	xmm0, xmm2              # xmm0 = xmm0[0],xmm2[0]
	movdqa	xmm2, xmm0
	psrld	xmm2, 1
	pand	xmm2, xmm8
	pslld	xmm0, 5
	pand	xmm0, xmm15
	por	xmm0, xmm2
	movdqa	xmm5, xmmword ptr [rsp + 64]    # 16-byte Reload
	pcmpeqd	xmm7, xmm7
	pxor	xmm5, xmm7
	pshufd	xmm2, xmm5, 255                 # xmm2 = xmm5[3,3,3,3]
	movd	r9d, xmm2
	pshufd	xmm2, xmm5, 238                 # xmm2 = xmm5[2,3,2,3]
	movd	ebp, xmm2
	pshufd	xmm2, xmm5, 85                  # xmm2 = xmm5[1,1,1,1]
	movd	r14d, xmm2
	movd	r10d, xmm5
	rol	r9d, 8
	rol	ebp, 16
	rol	r14d, 24
	mov	r11d, ebp
	xor	r11d, r14d
	mov	esi, r9d
	xor	esi, ebp
	mov	r15d, esi
	xor	r15d, r10d
	mov	r13d, r9d
	xor	r9d, r10d
	xor	r10d, r14d
	xor	r14d, r9d
	xor	r14d, r12d
	xor	ebp, r10d
	xor	ebp, eax
	movd	xmm2, ebp
	movd	xmm5, r14d
	punpckldq	xmm5, xmm2              # xmm5 = xmm5[0],xmm2[0],xmm5[1],xmm2[1]
	xor	r13d, r11d
	xor	r13d, r8d
	xor	r15d, edi
	movd	xmm2, r13d
	movd	xmm6, r15d
	punpckldq	xmm2, xmm6              # xmm2 = xmm2[0],xmm6[0],xmm2[1],xmm6[1]
	punpcklqdq	xmm2, xmm5              # xmm2 = xmm2[0],xmm5[0]
	movdqa	xmm5, xmm2
	psrld	xmm5, 1
	pand	xmm5, xmm8
	pslld	xmm2, 5
	pand	xmm2, xmm15
	por	xmm2, xmm5
	movdqa	xmm14, xmmword ptr [rsp + 256]  # 16-byte Reload
	pand	xmm14, xmmword ptr [rsp + 208]  # 16-byte Folded Reload
	pxor	xmm14, xmm7
	pxor	xmm14, xmmword ptr [rsp + 80]   # 16-byte Folded Reload
	pshufd	xmm5, xmm14, 255                # xmm5 = xmm14[3,3,3,3]
	movd	eax, xmm5
	pshufd	xmm5, xmm14, 238                # xmm5 = xmm14[2,3,2,3]
	movd	r14d, xmm5
	pshufd	xmm5, xmm14, 85                 # xmm5 = xmm14[1,1,1,1]
	movd	r8d, xmm5
	rol	eax, 8
	rol	r14d, 16
	rol	r8d, 24
	movd	r15d, xmm14
	mov	ebp, eax
	xor	ebp, r14d
	mov	edi, r14d
	xor	r14d, r9d
	xor	edi, r8d
	xor	r10d, eax
	xor	esi, r8d
	xor	eax, r15d
	xor	esi, eax
	xor	r8d, r15d
	xor	r14d, r8d
	movd	xmm5, r14d
	movd	xmm6, esi
	punpckldq	xmm6, xmm5              # xmm6 = xmm6[0],xmm5[0],xmm6[1],xmm5[1]
	xor	r11d, r15d
	xor	r10d, edi
	xor	r11d, ebp
	movd	xmm7, r11d
	movd	xmm5, r10d
	punpckldq	xmm5, xmm7              # xmm5 = xmm5[0],xmm7[0],xmm5[1],xmm7[1]
	punpcklqdq	xmm5, xmm6              # xmm5 = xmm5[0],xmm6[0]
	movdqa	xmm6, xmm5
	psrld	xmm6, 1
	movdqa	xmm9, xmm8
	pand	xmm6, xmm8
	pslld	xmm5, 5
	pand	xmm5, xmm15
	por	xmm5, xmm6
	xor	ebp, dword ptr [rsp + 96]       # 4-byte Folded Reload
	xor	ebp, dword ptr [rsp + 16]       # 4-byte Folded Reload
	mov	r9d, dword ptr [rsp + 112]      # 4-byte Reload
	xor	r9d, dword ptr [rsp + 48]       # 4-byte Folded Reload
	xor	r9d, eax
	movd	xmm6, r9d
	movd	xmm7, ebp
	punpckldq	xmm7, xmm6              # xmm7 = xmm7[0],xmm6[0],xmm7[1],xmm6[1]
	xor	edi, dword ptr [rsp + 32]       # 4-byte Folded Reload
	xor	edi, dword ptr [rsp + 144]      # 4-byte Folded Reload
	mov	eax, dword ptr [rsp + 128]      # 4-byte Reload
	xor	eax, ebx
	xor	eax, r8d
	movd	xmm6, eax
	movd	xmm8, edi
	punpckldq	xmm6, xmm8              # xmm6 = xmm6[0],xmm8[0],xmm6[1],xmm8[1]
	punpcklqdq	xmm6, xmm7              # xmm6 = xmm6[0],xmm7[0]
	movdqa	xmm7, xmm6
	psrld	xmm7, 1
	pand	xmm7, xmm9
	pslld	xmm6, 5
	pand	xmm6, xmm15
	por	xmm6, xmm7
	pxor	xmm6, xmmword ptr [rsp + 240]   # 16-byte Folded Reload
	pxor	xmm5, xmmword ptr [rsp + 320]   # 16-byte Folded Reload
	movdqu	xmmword ptr [rcx], xmm6
	movdqu	xmmword ptr [rcx + 16], xmm5
	pxor	xmm2, xmmword ptr [rsp + 304]   # 16-byte Folded Reload
	pxor	xmm0, xmmword ptr [rsp + 224]   # 16-byte Folded Reload
	movdqu	xmmword ptr [rcx + 32], xmm2
	movdqu	xmmword ptr [rcx + 48], xmm0
	pxor	xmm3, xmmword ptr [rsp + 368]   # 16-byte Folded Reload
	pxor	xmm1, xmmword ptr [rsp + 192]   # 16-byte Folded Reload
	movdqu	xmmword ptr [rcx + 64], xmm3
	movdqu	xmmword ptr [rcx + 80], xmm1
	pxor	xmm4, xmmword ptr [rsp + 336]   # 16-byte Folded Reload
	pxor	xmm11, xmmword ptr [rsp + 352]  # 16-byte Folded Reload
	movdqu	xmmword ptr [rcx + 96], xmm4
	movdqu	xmmword ptr [rcx + 112], xmm11
	lea	rax, [rdx + 128]
	cmp	rcx, rax
	lea	rax, [rcx + 128]
	setae	r8b
	cmp	rdx, rax
	setae	al
	or	al, r8b
	jne	.LBB11_4
# %bb.1:
	xor	eax, eax
	.p2align	4
.LBB11_2:                               # =>This Inner Loop Header: Depth=1
	mov	r8d, dword ptr [rdx + 4*rax]
	xor	dword ptr [rcx + 4*rax], r8d
	mov	r8d, dword ptr [rdx + 4*rax + 4]
	xor	dword ptr [rcx + 4*rax + 4], r8d
	mov	r8d, dword ptr [rdx + 4*rax + 8]
	xor	dword ptr [rcx + 4*rax + 8], r8d
	mov	r8d, dword ptr [rdx + 4*rax + 12]
	xor	dword ptr [rcx + 4*rax + 12], r8d
	add	rax, 4
	cmp	rax, 32
	jne	.LBB11_2
	jmp	.LBB11_3
.LBB11_4:
	movups	xmm0, xmmword ptr [rdx]
	movups	xmm1, xmmword ptr [rdx + 16]
	movups	xmm2, xmmword ptr [rcx]
	xorps	xmm2, xmm0
	movups	xmm0, xmmword ptr [rcx + 16]
	xorps	xmm0, xmm1
	movups	xmm1, xmmword ptr [rcx + 32]
	movdqu	xmm3, xmmword ptr [rcx + 48]
	movups	xmmword ptr [rcx], xmm2
	movups	xmmword ptr [rcx + 16], xmm0
	movups	xmm0, xmmword ptr [rdx + 32]
	xorps	xmm0, xmm1
	movdqu	xmm1, xmmword ptr [rdx + 48]
	pxor	xmm1, xmm3
	movups	xmmword ptr [rcx + 32], xmm0
	movdqu	xmmword ptr [rcx + 48], xmm1
	movups	xmm0, xmmword ptr [rdx + 64]
	movups	xmm1, xmmword ptr [rdx + 80]
	movups	xmm2, xmmword ptr [rcx + 64]
	xorps	xmm2, xmm0
	movups	xmm0, xmmword ptr [rcx + 80]
	xorps	xmm0, xmm1
	movups	xmmword ptr [rcx + 64], xmm2
	movups	xmmword ptr [rcx + 80], xmm0
	movdqu	xmm0, xmmword ptr [rdx + 96]
	movdqu	xmm1, xmmword ptr [rdx + 112]
	movdqu	xmm2, xmmword ptr [rcx + 96]
	pxor	xmm2, xmm0
	movdqu	xmm0, xmmword ptr [rcx + 112]
	pxor	xmm0, xmm1
	movdqu	xmmword ptr [rcx + 96], xmm2
	movdqu	xmmword ptr [rcx + 112], xmm0
.LBB11_3:
	movaps	xmm6, xmmword ptr [rsp + 384]   # 16-byte Reload
	movaps	xmm7, xmmword ptr [rsp + 400]   # 16-byte Reload
	movaps	xmm8, xmmword ptr [rsp + 416]   # 16-byte Reload
	movaps	xmm9, xmmword ptr [rsp + 432]   # 16-byte Reload
	movaps	xmm10, xmmword ptr [rsp + 448]  # 16-byte Reload
	movaps	xmm11, xmmword ptr [rsp + 464]  # 16-byte Reload
	movaps	xmm12, xmmword ptr [rsp + 480]  # 16-byte Reload
	movaps	xmm13, xmmword ptr [rsp + 496]  # 16-byte Reload
	movaps	xmm14, xmmword ptr [rsp + 512]  # 16-byte Reload
	movaps	xmm15, xmmword ptr [rsp + 528]  # 16-byte Reload
	.seh_startepilogue
	add	rsp, 552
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
	.def	aegis256_keystream_packed;
	.scl	3;
	.type	32;
	.endef
	.section	.rdata,"dr"
	.p2align	4, 0x0                          # -- Begin function aegis256_keystream_packed
.LCPI12_0:
	.zero	16,128
	.text
	.p2align	4
aegis256_keystream_packed:              # @aegis256_keystream_packed
.seh_proc aegis256_keystream_packed
# %bb.0:
	sub	rsp, 120
	.seh_stackalloc 120
	movaps	xmmword ptr [rsp + 96], xmm12   # 16-byte Spill
	.seh_savexmm xmm12, 96
	movaps	xmmword ptr [rsp + 80], xmm11   # 16-byte Spill
	.seh_savexmm xmm11, 80
	movaps	xmmword ptr [rsp + 64], xmm10   # 16-byte Spill
	.seh_savexmm xmm10, 64
	movaps	xmmword ptr [rsp + 48], xmm9    # 16-byte Spill
	.seh_savexmm xmm9, 48
	movaps	xmmword ptr [rsp + 32], xmm8    # 16-byte Spill
	.seh_savexmm xmm8, 32
	movaps	xmmword ptr [rsp + 16], xmm7    # 16-byte Spill
	.seh_savexmm xmm7, 16
	movaps	xmmword ptr [rsp], xmm6         # 16-byte Spill
	.seh_savexmm xmm6, 0
	.seh_endprologue
	movdqu	xmm2, xmmword ptr [rdx]
	movdqu	xmm3, xmmword ptr [rdx + 16]
	movdqu	xmm1, xmmword ptr [rdx + 32]
	movdqu	xmm0, xmmword ptr [rdx + 48]
	movdqa	xmm4, xmm2
	paddd	xmm4, xmm4
	movdqa	xmm5, xmm3
	paddd	xmm5, xmm5
	movdqa	xmm6, xmm2
	pslld	xmm6, 4
	pxor	xmm6, xmm4
	movdqa	xmm4, xmm3
	pslld	xmm4, 4
	pxor	xmm4, xmm5
	movdqa	xmm5, xmm2
	pslld	xmm5, 5
	pxor	xmm5, xmm6
	movdqa	xmm6, xmm3
	pslld	xmm6, 5
	pxor	xmm6, xmm4
	movdqa	xmm4, xmmword ptr [rip + .LCPI12_0] # xmm4 = [2155905152,2155905152,2155905152,2155905152]
	movdqa	xmm7, xmm2
	pslld	xmm7, 2
	movdqa	xmm8, xmm3
	pslld	xmm8, 2
	pslld	xmm2, 3
	pand	xmm2, xmm7
	pxor	xmm2, xmm5
	pslld	xmm3, 3
	pand	xmm3, xmm8
	pxor	xmm3, xmm6
	pand	xmm2, xmm4
	pand	xmm3, xmm4
	movdqa	xmm5, xmm1
	paddd	xmm5, xmm5
	movdqa	xmm6, xmm0
	paddd	xmm6, xmm6
	movdqa	xmm7, xmm1
	pslld	xmm7, 4
	pxor	xmm7, xmm5
	movdqa	xmm5, xmm0
	pslld	xmm5, 4
	pxor	xmm5, xmm6
	movdqa	xmm6, xmm1
	pslld	xmm6, 5
	pxor	xmm6, xmm7
	movdqa	xmm7, xmm0
	pslld	xmm7, 5
	pxor	xmm7, xmm5
	movdqa	xmm5, xmm1
	pslld	xmm5, 2
	movdqa	xmm8, xmm0
	pslld	xmm8, 2
	pslld	xmm1, 3
	pand	xmm1, xmm5
	pxor	xmm1, xmm6
	pslld	xmm0, 3
	pand	xmm0, xmm8
	pxor	xmm0, xmm7
	pand	xmm1, xmm4
	pand	xmm0, xmm4
	movdqu	xmm5, xmmword ptr [rdx + 64]
	movdqu	xmm6, xmmword ptr [rdx + 80]
	movdqa	xmm7, xmm5
	paddd	xmm7, xmm7
	movdqa	xmm8, xmm6
	paddd	xmm8, xmm8
	movdqa	xmm9, xmm5
	pslld	xmm9, 4
	pxor	xmm9, xmm7
	movdqa	xmm7, xmm6
	pslld	xmm7, 4
	pxor	xmm7, xmm8
	movdqa	xmm8, xmm5
	pslld	xmm8, 5
	pxor	xmm8, xmm9
	movdqa	xmm9, xmm6
	pslld	xmm9, 5
	pxor	xmm9, xmm7
	movdqa	xmm7, xmm5
	pslld	xmm7, 2
	movdqa	xmm10, xmm6
	pslld	xmm10, 2
	pslld	xmm5, 3
	pand	xmm5, xmm7
	pxor	xmm5, xmm8
	pslld	xmm6, 3
	pand	xmm6, xmm10
	pxor	xmm6, xmm9
	pand	xmm5, xmm4
	pand	xmm6, xmm4
	movdqu	xmm7, xmmword ptr [rdx + 96]
	movdqu	xmm8, xmmword ptr [rdx + 112]
	movdqa	xmm9, xmm7
	paddd	xmm9, xmm9
	movdqa	xmm10, xmm8
	paddd	xmm10, xmm10
	movdqa	xmm11, xmm7
	pslld	xmm11, 4
	pxor	xmm11, xmm9
	movdqa	xmm9, xmm8
	pslld	xmm9, 4
	pxor	xmm9, xmm10
	movdqa	xmm10, xmm7
	pslld	xmm10, 5
	pxor	xmm10, xmm11
	movdqa	xmm11, xmm8
	pslld	xmm11, 5
	pxor	xmm11, xmm9
	movdqa	xmm9, xmm7
	pslld	xmm9, 2
	movdqa	xmm12, xmm8
	pslld	xmm12, 2
	pslld	xmm7, 3
	pand	xmm7, xmm9
	pxor	xmm7, xmm10
	pslld	xmm8, 3
	pand	xmm8, xmm12
	pxor	xmm8, xmm11
	pand	xmm7, xmm4
	pand	xmm8, xmm4
	psrld	xmm6, 4
	por	xmm6, xmm3
	psrld	xmm5, 4
	por	xmm5, xmm2
	psrld	xmm8, 6
	psrld	xmm0, 2
	por	xmm0, xmm8
	por	xmm0, xmm6
	psrld	xmm7, 6
	psrld	xmm1, 2
	por	xmm1, xmm7
	por	xmm1, xmm5
	psrld	xmm0, 1
	por	xmm0, xmm1
	pshufd	xmm1, xmm0, 255                 # xmm1 = xmm0[3,3,3,3]
	movd	eax, xmm1
	pshufd	xmm1, xmm0, 85                  # xmm1 = xmm0[1,1,1,1]
	movd	r8d, xmm1
	mov	r9d, r8d
	shr	r9d, 16
	movzx	edx, ax
	xor	edx, r9d
	xor	eax, edx
	shl	edx, 16
	xor	edx, r8d
	pshufd	xmm1, xmm0, 238                 # xmm1 = xmm0[2,3,2,3]
	movd	r9d, xmm1
	movd	r10d, xmm0
	mov	r11d, r10d
	shr	r11d, 16
	movzx	r8d, r9w
	xor	r8d, r11d
	xor	r9d, r8d
	shl	r8d, 16
	xor	r8d, r10d
	mov	r10d, r9d
	shr	r10d, 8
	xor	r10d, eax
	and	r10d, 16711935
	xor	eax, r10d
	shl	r10d, 8
	xor	r10d, r9d
	mov	r9d, r8d
	shr	r9d, 8
	xor	r9d, edx
	and	r9d, 16711935
	xor	edx, r9d
	shl	r9d, 8
	xor	r9d, r8d
	movd	xmm0, eax
	movd	xmm1, r10d
	punpckldq	xmm1, xmm0              # xmm1 = xmm1[0],xmm0[0],xmm1[1],xmm0[1]
	movd	xmm0, edx
	movd	xmm2, r9d
	punpckldq	xmm2, xmm0              # xmm2 = xmm2[0],xmm0[0],xmm2[1],xmm0[1]
	punpcklqdq	xmm2, xmm1              # xmm2 = xmm2[0],xmm1[0]
	movdqu	xmmword ptr [rcx], xmm2
	movaps	xmm6, xmmword ptr [rsp]         # 16-byte Reload
	movaps	xmm7, xmmword ptr [rsp + 16]    # 16-byte Reload
	movaps	xmm8, xmmword ptr [rsp + 32]    # 16-byte Reload
	movaps	xmm9, xmmword ptr [rsp + 48]    # 16-byte Reload
	movaps	xmm10, xmmword ptr [rsp + 64]   # 16-byte Reload
	movaps	xmm11, xmmword ptr [rsp + 80]   # 16-byte Reload
	movaps	xmm12, xmmword ptr [rsp + 96]   # 16-byte Reload
	.seh_startepilogue
	add	rsp, 120
	.seh_endepilogue
	ret
	.seh_endproc
                                        # -- End function
	.def	unpack;
	.scl	3;
	.type	32;
	.endef
	.section	.rdata,"dr"
	.p2align	4, 0x0                          # -- Begin function unpack
.LCPI13_0:
	.zero	16,85
.LCPI13_1:
	.zero	16,51
.LCPI13_2:
	.zero	16,15
.LCPI13_3:
	.short	65535                           # 0xffff
	.short	0                               # 0x0
	.short	65535                           # 0xffff
	.short	0                               # 0x0
	.short	65535                           # 0xffff
	.short	0                               # 0x0
	.short	65535                           # 0xffff
	.short	0                               # 0x0
.LCPI13_4:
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
	.p2align	4
unpack:                                 # @unpack
.seh_proc unpack
# %bb.0:
	sub	rsp, 88
	.seh_stackalloc 88
	movaps	xmmword ptr [rsp + 64], xmm10   # 16-byte Spill
	.seh_savexmm xmm10, 64
	movaps	xmmword ptr [rsp + 48], xmm9    # 16-byte Spill
	.seh_savexmm xmm9, 48
	movaps	xmmword ptr [rsp + 32], xmm8    # 16-byte Spill
	.seh_savexmm xmm8, 32
	movaps	xmmword ptr [rsp + 16], xmm7    # 16-byte Spill
	.seh_savexmm xmm7, 16
	movaps	xmmword ptr [rsp], xmm6         # 16-byte Spill
	.seh_savexmm xmm6, 0
	.seh_endprologue
	movdqu	xmm1, xmmword ptr [rcx]
	movdqu	xmm2, xmmword ptr [rcx + 16]
	movdqu	xmm4, xmmword ptr [rcx + 32]
	movdqu	xmm3, xmmword ptr [rcx + 48]
	movdqa	xmm0, xmm2
	psrld	xmm0, 1
	pxor	xmm0, xmm1
	movdqa	xmm5, xmmword ptr [rip + .LCPI13_0] # xmm5 = [1431655765,1431655765,1431655765,1431655765]
	pand	xmm0, xmm5
	pxor	xmm1, xmm0
	paddd	xmm0, xmm0
	pxor	xmm0, xmm2
	movdqa	xmm6, xmm3
	psrld	xmm6, 1
	pxor	xmm6, xmm4
	pand	xmm6, xmm5
	pxor	xmm4, xmm6
	paddd	xmm6, xmm6
	pxor	xmm6, xmm3
	movdqu	xmm3, xmmword ptr [rcx + 64]
	movdqu	xmm7, xmmword ptr [rcx + 80]
	movdqa	xmm2, xmm7
	psrld	xmm2, 1
	pxor	xmm2, xmm3
	pand	xmm2, xmm5
	pxor	xmm3, xmm2
	paddd	xmm2, xmm2
	pxor	xmm2, xmm7
	movdqu	xmm9, xmmword ptr [rcx + 96]
	movdqu	xmm7, xmmword ptr [rcx + 112]
	movdqa	xmm8, xmm7
	psrld	xmm8, 1
	pxor	xmm8, xmm9
	pand	xmm8, xmm5
	pxor	xmm9, xmm8
	paddd	xmm8, xmm8
	pxor	xmm8, xmm7
	movdqa	xmm5, xmm4
	psrld	xmm5, 2
	pxor	xmm5, xmm1
	movdqa	xmm10, xmmword ptr [rip + .LCPI13_1] # xmm10 = [858993459,858993459,858993459,858993459]
	pand	xmm5, xmm10
	pxor	xmm1, xmm5
	pslld	xmm5, 2
	pxor	xmm5, xmm4
	movdqa	xmm4, xmm6
	psrld	xmm4, 2
	pxor	xmm4, xmm0
	pand	xmm4, xmm10
	pxor	xmm0, xmm4
	pslld	xmm4, 2
	pxor	xmm4, xmm6
	movdqa	xmm7, xmm9
	psrld	xmm7, 2
	pxor	xmm7, xmm3
	pand	xmm7, xmm10
	pxor	xmm3, xmm7
	pslld	xmm7, 2
	pxor	xmm7, xmm9
	movdqa	xmm6, xmm8
	psrld	xmm6, 2
	pxor	xmm6, xmm2
	pand	xmm6, xmm10
	pxor	xmm2, xmm6
	pslld	xmm6, 2
	pxor	xmm6, xmm8
	movdqa	xmm9, xmm3
	psrld	xmm9, 4
	pxor	xmm9, xmm1
	movdqa	xmm8, xmmword ptr [rip + .LCPI13_2] # xmm8 = [252645135,252645135,252645135,252645135]
	pand	xmm9, xmm8
	pxor	xmm1, xmm9
	movdqu	xmmword ptr [rcx], xmm1
	pslld	xmm9, 4
	pxor	xmm9, xmm3
	movdqu	xmmword ptr [rcx + 64], xmm9
	movdqa	xmm1, xmm2
	psrld	xmm1, 4
	pxor	xmm1, xmm0
	pand	xmm1, xmm8
	pxor	xmm0, xmm1
	movdqu	xmmword ptr [rcx + 16], xmm0
	pslld	xmm1, 4
	pxor	xmm1, xmm2
	movdqu	xmmword ptr [rcx + 80], xmm1
	movdqa	xmm0, xmm7
	psrld	xmm0, 4
	pxor	xmm0, xmm5
	pand	xmm0, xmm8
	pxor	xmm5, xmm0
	movdqu	xmmword ptr [rcx + 32], xmm5
	pslld	xmm0, 4
	pxor	xmm0, xmm7
	movdqu	xmmword ptr [rcx + 96], xmm0
	movdqa	xmm0, xmm6
	psrld	xmm0, 4
	pxor	xmm0, xmm4
	pand	xmm0, xmm8
	pxor	xmm4, xmm0
	movdqu	xmmword ptr [rcx + 48], xmm4
	pslld	xmm0, 4
	pxor	xmm0, xmm6
	movdqu	xmmword ptr [rcx + 112], xmm0
	xor	eax, eax
	movdqa	xmm0, xmmword ptr [rip + .LCPI13_3] # xmm0 = [65535,0,65535,0,65535,0,65535,0]
	movdqa	xmm1, xmmword ptr [rip + .LCPI13_4] # xmm1 = [255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0]
	.p2align	4
.LBB13_1:                               # =>This Inner Loop Header: Depth=1
	movd	xmm2, dword ptr [rcx + rax + 56] # xmm2 = mem[0],zero,zero,zero
	movd	xmm3, dword ptr [rcx + rax + 40] # xmm3 = mem[0],zero,zero,zero
	punpckldq	xmm3, xmm2              # xmm3 = xmm3[0],xmm2[0],xmm3[1],xmm2[1]
	movd	xmm4, dword ptr [rcx + rax + 24] # xmm4 = mem[0],zero,zero,zero
	movd	xmm2, dword ptr [rcx + rax + 8] # xmm2 = mem[0],zero,zero,zero
	punpckldq	xmm2, xmm4              # xmm2 = xmm2[0],xmm4[0],xmm2[1],xmm4[1]
	punpcklqdq	xmm2, xmm3              # xmm2 = xmm2[0],xmm3[0]
	movd	xmm3, dword ptr [rcx + rax + 48] # xmm3 = mem[0],zero,zero,zero
	movd	xmm4, dword ptr [rcx + rax + 32] # xmm4 = mem[0],zero,zero,zero
	punpckldq	xmm4, xmm3              # xmm4 = xmm4[0],xmm3[0],xmm4[1],xmm3[1]
	movd	xmm3, dword ptr [rcx + rax + 16] # xmm3 = mem[0],zero,zero,zero
	movd	xmm5, dword ptr [rcx + rax]     # xmm5 = mem[0],zero,zero,zero
	punpckldq	xmm5, xmm3              # xmm5 = xmm5[0],xmm3[0],xmm5[1],xmm3[1]
	punpcklqdq	xmm5, xmm4              # xmm5 = xmm5[0],xmm4[0]
	movdqa	xmm4, xmm5
	psrld	xmm4, 16
	movdqa	xmm3, xmm2
	pand	xmm3, xmm0
	pxor	xmm3, xmm4
	pxor	xmm2, xmm3
	pslld	xmm3, 16
	pxor	xmm3, xmm5
	movd	xmm4, dword ptr [rcx + rax + 60] # xmm4 = mem[0],zero,zero,zero
	movd	xmm5, dword ptr [rcx + rax + 44] # xmm5 = mem[0],zero,zero,zero
	punpckldq	xmm5, xmm4              # xmm5 = xmm5[0],xmm4[0],xmm5[1],xmm4[1]
	movd	xmm6, dword ptr [rcx + rax + 28] # xmm6 = mem[0],zero,zero,zero
	movd	xmm4, dword ptr [rcx + rax + 12] # xmm4 = mem[0],zero,zero,zero
	punpckldq	xmm4, xmm6              # xmm4 = xmm4[0],xmm6[0],xmm4[1],xmm6[1]
	punpcklqdq	xmm4, xmm5              # xmm4 = xmm4[0],xmm5[0]
	movd	xmm5, dword ptr [rcx + rax + 52] # xmm5 = mem[0],zero,zero,zero
	movd	xmm6, dword ptr [rcx + rax + 36] # xmm6 = mem[0],zero,zero,zero
	punpckldq	xmm6, xmm5              # xmm6 = xmm6[0],xmm5[0],xmm6[1],xmm5[1]
	movd	xmm5, dword ptr [rcx + rax + 20] # xmm5 = mem[0],zero,zero,zero
	movd	xmm7, dword ptr [rcx + rax + 4] # xmm7 = mem[0],zero,zero,zero
	punpckldq	xmm7, xmm5              # xmm7 = xmm7[0],xmm5[0],xmm7[1],xmm5[1]
	punpcklqdq	xmm7, xmm6              # xmm7 = xmm7[0],xmm6[0]
	movdqa	xmm5, xmm7
	psrld	xmm5, 16
	movdqa	xmm6, xmm4
	pand	xmm6, xmm0
	pxor	xmm6, xmm5
	pxor	xmm4, xmm6
	pslld	xmm6, 16
	pxor	xmm6, xmm7
	movdqa	xmm5, xmm3
	psrld	xmm5, 8
	pxor	xmm5, xmm6
	movdqa	xmm7, xmm5
	pand	xmm7, xmm1
	psllw	xmm5, 8
	movdqa	xmm8, xmm2
	psrld	xmm8, 8
	pxor	xmm8, xmm4
	movdqa	xmm9, xmm8
	pand	xmm9, xmm1
	psllw	xmm8, 8
	pxor	xmm5, xmm3
	pxor	xmm7, xmm6
	pxor	xmm8, xmm2
	pxor	xmm9, xmm4
	movdqa	xmm2, xmm8
	punpckldq	xmm2, xmm9              # xmm2 = xmm2[0],xmm9[0],xmm2[1],xmm9[1]
	movdqa	xmm3, xmm5
	punpckldq	xmm3, xmm7              # xmm3 = xmm3[0],xmm7[0],xmm3[1],xmm7[1]
	movdqa	xmm4, xmm3
	punpckhqdq	xmm4, xmm2              # xmm4 = xmm4[1],xmm2[1]
	punpcklqdq	xmm3, xmm2              # xmm3 = xmm3[0],xmm2[0]
	punpckhdq	xmm8, xmm9              # xmm8 = xmm8[2],xmm9[2],xmm8[3],xmm9[3]
	punpckhdq	xmm5, xmm7              # xmm5 = xmm5[2],xmm7[2],xmm5[3],xmm7[3]
	movdqa	xmm2, xmm5
	punpckhqdq	xmm2, xmm8              # xmm2 = xmm2[1],xmm8[1]
	punpcklqdq	xmm5, xmm8              # xmm5 = xmm5[0],xmm8[0]
	movdqu	xmmword ptr [rcx + rax + 32], xmm5
	movdqu	xmmword ptr [rcx + rax + 48], xmm2
	movdqu	xmmword ptr [rcx + rax], xmm3
	movdqu	xmmword ptr [rcx + rax + 16], xmm4
	add	rax, 64
	cmp	rax, 128
	jne	.LBB13_1
# %bb.2:
	movaps	xmm6, xmmword ptr [rsp]         # 16-byte Reload
	movaps	xmm7, xmmword ptr [rsp + 16]    # 16-byte Reload
	movaps	xmm8, xmmword ptr [rsp + 32]    # 16-byte Reload
	movaps	xmm9, xmmword ptr [rsp + 48]    # 16-byte Reload
	movaps	xmm10, xmmword ptr [rsp + 64]   # 16-byte Reload
	.seh_startepilogue
	add	rsp, 88
	.seh_endepilogue
	ret
	.seh_endproc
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
