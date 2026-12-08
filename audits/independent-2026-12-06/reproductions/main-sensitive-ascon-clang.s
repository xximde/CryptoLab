	.def	@feat.00;
	.scl	3;
	.type	0;
	.endef
	.globl	@feat.00
@feat.00 = 0
	.intel_syntax noprefix
	.file	"aead.c"
	.def	cf_ascon_aead128_encrypt;
	.scl	2;
	.type	32;
	.endef
	.text
	.globl	cf_ascon_aead128_encrypt        # -- Begin function cf_ascon_aead128_encrypt
	.p2align	4
cf_ascon_aead128_encrypt:               # @cf_ascon_aead128_encrypt
.seh_proc cf_ascon_aead128_encrypt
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
	sub	rsp, 72
	.seh_stackalloc 72
	.seh_endprologue
	mov	rbp, r9
	mov	rdi, r8
	mov	rsi, rcx
	mov	r14, qword ptr [rsp + 184]
	mov	rax, qword ptr [rsp + 208]
	mov	rcx, qword ptr [rsp + 200]
	lea	r8, [r9 + 16]
	mov	qword ptr [rdx], r8
	movups	xmm0, xmmword ptr [rcx]
	mov	r15, qword ptr [rax]
	mov	rbx, qword ptr [rax + 8]
	movabs	rax, 17594342703105
	mov	qword ptr [rsp + 32], rax
	mov	qword ptr [rsp + 40], r15
	mov	qword ptr [rsp + 48], rbx
	movups	xmmword ptr [rsp + 56], xmm0
	lea	rcx, [rsp + 32]
	call	P12
	mov	r13, r15
	xor	qword ptr [rsp + 56], r15
	mov	rax, qword ptr [rsp + 64]
	mov	r12, rbx
	xor	rax, rbx
	mov	qword ptr [rsp + 64], rax
	test	r14, r14
	je	.LBB0_26
# %bb.1:
	mov	r15, qword ptr [rsp + 176]
	cmp	r14, 16
	jb	.LBB0_4
# %bb.2:
	lea	rbx, [rsp + 32]
	.p2align	4
.LBB0_3:                                # =>This Inner Loop Header: Depth=1
	mov	rax, qword ptr [r15]
	xor	qword ptr [rsp + 32], rax
	mov	rax, qword ptr [r15 + 8]
	xor	qword ptr [rsp + 40], rax
	mov	rcx, rbx
	call	P8
	add	r15, 16
	add	r14, -16
	cmp	r14, 15
	ja	.LBB0_3
.LBB0_4:
	cmp	r14, 8
	jb	.LBB0_15
# %bb.5:
	mov	rax, qword ptr [r15]
	xor	qword ptr [rsp + 32], rax
	mov	r8, r14
	add	r8, -8
	je	.LBB0_6
# %bb.7:
	lea	rax, [r14 - 9]
	and	r14d, 3
	cmp	rax, 3
	jae	.LBB0_9
# %bb.8:
	xor	eax, eax
	xor	r9d, r9d
	jmp	.LBB0_12
.LBB0_15:
	test	r14, r14
	je	.LBB0_16
# %bb.17:
	movzx	eax, byte ptr [r15]
	cmp	r14, 1
	je	.LBB0_24
# %bb.18:
	movzx	ecx, byte ptr [r15 + 1]
	shl	ecx, 8
	or	rax, rcx
	cmp	r14, 2
	je	.LBB0_24
# %bb.19:
	movzx	ecx, byte ptr [r15 + 2]
	shl	ecx, 16
	or	rax, rcx
	cmp	r14, 3
	je	.LBB0_24
# %bb.20:
	movzx	ecx, byte ptr [r15 + 3]
	shl	ecx, 24
	or	rax, rcx
	cmp	r14, 4
	je	.LBB0_24
# %bb.21:
	movzx	ecx, byte ptr [r15 + 4]
	shl	rcx, 32
	or	rax, rcx
	cmp	r14, 5
	je	.LBB0_24
# %bb.22:
	movzx	ecx, byte ptr [r15 + 5]
	shl	rcx, 40
	or	rax, rcx
	cmp	r14, 6
	je	.LBB0_24
# %bb.23:
	movzx	ecx, byte ptr [r15 + 6]
	shl	rcx, 48
	or	rax, rcx
	jmp	.LBB0_24
.LBB0_6:
	xor	r9d, r9d
	jmp	.LBB0_14
.LBB0_16:
	xor	eax, eax
.LBB0_24:
	shl	r14d, 3
	btc	rax, r14
	xor	qword ptr [rsp + 32], rax
	jmp	.LBB0_25
.LBB0_9:
	mov	r10, r8
	and	r10, -4
	xor	edx, edx
	xor	eax, eax
	xor	r9d, r9d
	.p2align	4
.LBB0_10:                               # =>This Inner Loop Header: Depth=1
	movzx	r11d, byte ptr [r15 + rax + 8]
	mov	ecx, edx
	shl	r11, cl
	movzx	ebx, byte ptr [r15 + rax + 9]
	lea	ecx, [rdx + 8]
                                        # kill: def $cl killed $cl killed $ecx
	shl	rbx, cl
	or	r9, r11
	movzx	r11d, byte ptr [r15 + rax + 10]
	lea	ecx, [rdx + 16]
                                        # kill: def $cl killed $cl killed $ecx
	shl	r11, cl
	or	r11, rbx
	or	r11, r9
	movzx	r9d, byte ptr [r15 + rax + 11]
	lea	ecx, [rdx + 24]
                                        # kill: def $cl killed $cl killed $ecx
	shl	r9, cl
	or	r9, r11
	add	rax, 4
	add	rdx, 32
	cmp	r10, rax
	jne	.LBB0_10
# %bb.11:
	test	r14, r14
	je	.LBB0_14
.LBB0_12:
	lea	rdx, [rax + r15]
	add	rdx, 8
	shl	rax, 3
	xor	r10d, r10d
	.p2align	4
.LBB0_13:                               # =>This Inner Loop Header: Depth=1
	movzx	r11d, byte ptr [rdx + r10]
	mov	ecx, eax
	shl	r11, cl
	or	r9, r11
	inc	r10
	add	rax, 8
	cmp	r14, r10
	jne	.LBB0_13
.LBB0_14:
	shl	r8d, 3
	btc	r9, r8
	xor	qword ptr [rsp + 40], r9
.LBB0_25:
	lea	rcx, [rsp + 32]
	call	P8
	mov	rax, qword ptr [rsp + 64]
.LBB0_26:
	movabs	rcx, -9223372036854775808
	xor	rcx, rax
	mov	qword ptr [rsp + 64], rcx
	cmp	rbp, 16
	jb	.LBB0_29
# %bb.27:
	lea	rbx, [rsp + 32]
	.p2align	4
.LBB0_28:                               # =>This Inner Loop Header: Depth=1
	mov	rcx, qword ptr [rsp + 32]
	xor	rcx, qword ptr [rdi]
	mov	rax, qword ptr [rsp + 40]
	mov	qword ptr [rsp + 32], rcx
	xor	rax, qword ptr [rdi + 8]
	mov	qword ptr [rsp + 40], rax
	mov	byte ptr [rsi], cl
	mov	byte ptr [rsi + 1], ch
	mov	edx, ecx
	shr	edx, 16
	mov	byte ptr [rsi + 2], dl
	mov	edx, ecx
	shr	edx, 24
	mov	byte ptr [rsi + 3], dl
	mov	rdx, rcx
	shr	rdx, 32
	mov	byte ptr [rsi + 4], dl
	mov	rdx, rcx
	shr	rdx, 40
	mov	byte ptr [rsi + 5], dl
	mov	rdx, rcx
	shr	rdx, 48
	mov	byte ptr [rsi + 6], dl
	shr	rcx, 56
	mov	byte ptr [rsi + 7], cl
	mov	byte ptr [rsi + 8], al
	mov	byte ptr [rsi + 9], ah
	mov	ecx, eax
	shr	ecx, 16
	mov	byte ptr [rsi + 10], cl
	mov	ecx, eax
	shr	ecx, 24
	mov	byte ptr [rsi + 11], cl
	mov	rcx, rax
	shr	rcx, 32
	mov	byte ptr [rsi + 12], cl
	mov	rcx, rax
	shr	rcx, 40
	mov	byte ptr [rsi + 13], cl
	mov	rcx, rax
	shr	rcx, 48
	mov	byte ptr [rsi + 14], cl
	shr	rax, 56
	mov	byte ptr [rsi + 15], al
	mov	rcx, rbx
	call	P8
	add	rdi, 16
	add	rsi, 16
	add	rbp, -16
	cmp	rbp, 15
	ja	.LBB0_28
.LBB0_29:
	cmp	rbp, 8
	jb	.LBB0_48
# %bb.30:
	mov	r10, qword ptr [rsp + 32]
	xor	r10, qword ptr [rdi]
	mov	qword ptr [rsp + 32], r10
	mov	r8, rbp
	add	r8, -8
	je	.LBB0_31
# %bb.32:
	lea	rax, [rbp - 9]
	mov	r11d, ebp
	and	r11d, 3
	cmp	rax, 3
	jae	.LBB0_34
# %bb.33:
	xor	eax, eax
	xor	r9d, r9d
	jmp	.LBB0_37
.LBB0_48:
	test	rbp, rbp
	je	.LBB0_49
# %bb.50:
	movzx	r8d, byte ptr [rdi]
	cmp	rbp, 1
	je	.LBB0_57
# %bb.51:
	movzx	eax, byte ptr [rdi + 1]
	shl	eax, 8
	or	r8, rax
	cmp	rbp, 2
	je	.LBB0_57
# %bb.52:
	movzx	eax, byte ptr [rdi + 2]
	shl	eax, 16
	or	r8, rax
	cmp	rbp, 3
	je	.LBB0_57
# %bb.53:
	movzx	eax, byte ptr [rdi + 3]
	shl	eax, 24
	or	r8, rax
	cmp	rbp, 4
	je	.LBB0_57
# %bb.54:
	movzx	eax, byte ptr [rdi + 4]
	shl	rax, 32
	or	r8, rax
	cmp	rbp, 5
	je	.LBB0_57
# %bb.55:
	movzx	eax, byte ptr [rdi + 5]
	shl	rax, 40
	or	r8, rax
	cmp	rbp, 6
	je	.LBB0_57
# %bb.56:
	movzx	eax, byte ptr [rdi + 6]
	shl	rax, 48
	or	r8, rax
.LBB0_57:
	xor	r8, qword ptr [rsp + 32]
	mov	r9d, ebp
	and	r9d, 3
	cmp	rbp, 4
	jae	.LBB0_59
# %bb.58:
	xor	eax, eax
	jmp	.LBB0_62
.LBB0_31:
	xor	r9d, r9d
	jmp	.LBB0_39
.LBB0_49:
	mov	r8, qword ptr [rsp + 32]
	jmp	.LBB0_64
.LBB0_34:
	mov	rbx, r8
	and	rbx, -4
	xor	edx, edx
	xor	eax, eax
	xor	r9d, r9d
	.p2align	4
.LBB0_35:                               # =>This Inner Loop Header: Depth=1
	movzx	r14d, byte ptr [rdi + rax + 8]
	mov	ecx, edx
	shl	r14, cl
	movzx	r15d, byte ptr [rdi + rax + 9]
	lea	ecx, [rdx + 8]
                                        # kill: def $cl killed $cl killed $ecx
	shl	r15, cl
	or	r9, r14
	movzx	r14d, byte ptr [rdi + rax + 10]
	lea	ecx, [rdx + 16]
                                        # kill: def $cl killed $cl killed $ecx
	shl	r14, cl
	or	r14, r15
	or	r14, r9
	movzx	r9d, byte ptr [rdi + rax + 11]
	lea	ecx, [rdx + 24]
                                        # kill: def $cl killed $cl killed $ecx
	shl	r9, cl
	or	r9, r14
	add	rax, 4
	add	rdx, 32
	cmp	rbx, rax
	jne	.LBB0_35
# %bb.36:
	test	r11, r11
	je	.LBB0_39
.LBB0_37:
	lea	rdx, [rax + rdi]
	add	rdx, 8
	shl	rax, 3
	xor	edi, edi
	.p2align	4
.LBB0_38:                               # =>This Inner Loop Header: Depth=1
	movzx	ebx, byte ptr [rdx + rdi]
	mov	ecx, eax
	shl	rbx, cl
	or	r9, rbx
	inc	rdi
	add	rax, 8
	cmp	r11, rdi
	jne	.LBB0_38
.LBB0_39:
	xor	r9, qword ptr [rsp + 40]
	mov	qword ptr [rsi], r10
	test	r8, r8
	je	.LBB0_47
# %bb.40:
	lea	rax, [rbp - 9]
	mov	r10d, ebp
	and	r10d, 3
	cmp	rax, 3
	jae	.LBB0_42
# %bb.41:
	xor	eax, eax
	jmp	.LBB0_45
.LBB0_59:
	mov	r10d, ebp
	and	r10d, 4
	xor	edx, edx
	xor	eax, eax
	.p2align	4
.LBB0_60:                               # =>This Inner Loop Header: Depth=1
	mov	r11, r8
	mov	ecx, edx
	shr	r11, cl
	lea	ecx, [rdx + 8]
	mov	rdi, r8
                                        # kill: def $cl killed $cl killed $ecx
	shr	rdi, cl
	mov	byte ptr [rsi + rax], r11b
	lea	ecx, [rdx + 16]
	mov	r11, r8
                                        # kill: def $cl killed $cl killed $ecx
	shr	r11, cl
	mov	byte ptr [rsi + rax + 1], dil
	mov	byte ptr [rsi + rax + 2], r11b
	lea	ecx, [rdx + 24]
	mov	r11, r8
                                        # kill: def $cl killed $cl killed $ecx
	shr	r11, cl
	mov	byte ptr [rsi + rax + 3], r11b
	add	rax, 4
	add	rdx, 32
	cmp	r10, rax
	jne	.LBB0_60
# %bb.61:
	test	r9, r9
	je	.LBB0_64
.LBB0_62:
	lea	rdx, [rsi + rax]
	shl	rax, 3
	xor	r10d, r10d
	.p2align	4
.LBB0_63:                               # =>This Inner Loop Header: Depth=1
	mov	r11, r8
	mov	ecx, eax
	shr	r11, cl
	mov	byte ptr [rdx + r10], r11b
	inc	r10
	add	rax, 8
	cmp	r9, r10
	jne	.LBB0_63
.LBB0_64:
	lea	eax, [8*rbp]
	btc	r8, rax
	mov	qword ptr [rsp + 32], r8
	jmp	.LBB0_65
.LBB0_42:
	mov	rdi, r8
	and	rdi, -4
	xor	edx, edx
	xor	eax, eax
	.p2align	4
.LBB0_43:                               # =>This Inner Loop Header: Depth=1
	mov	r11, r9
	mov	ecx, edx
	shr	r11, cl
	lea	ecx, [rdx + 8]
	mov	rbx, r9
                                        # kill: def $cl killed $cl killed $ecx
	shr	rbx, cl
	mov	byte ptr [rsi + rax + 8], r11b
	lea	ecx, [rdx + 16]
	mov	r11, r9
                                        # kill: def $cl killed $cl killed $ecx
	shr	r11, cl
	mov	byte ptr [rsi + rax + 9], bl
	mov	byte ptr [rsi + rax + 10], r11b
	lea	ecx, [rdx + 24]
	mov	r11, r9
                                        # kill: def $cl killed $cl killed $ecx
	shr	r11, cl
	mov	byte ptr [rsi + rax + 11], r11b
	add	rax, 4
	add	rdx, 32
	cmp	rdi, rax
	jne	.LBB0_43
# %bb.44:
	test	r10, r10
	je	.LBB0_47
.LBB0_45:
	lea	rdx, [rax + rsi]
	add	rdx, 8
	shl	rax, 3
	xor	r11d, r11d
	.p2align	4
.LBB0_46:                               # =>This Inner Loop Header: Depth=1
	mov	rdi, r9
	mov	ecx, eax
	shr	rdi, cl
	mov	byte ptr [rdx + r11], dil
	inc	r11
	add	rax, 8
	cmp	r10, r11
	jne	.LBB0_46
.LBB0_47:
	shl	r8d, 3
	btc	r9, r8
	mov	qword ptr [rsp + 40], r9
.LBB0_65:
	mov	rbx, r13
	xor	qword ptr [rsp + 48], r13
	xor	qword ptr [rsp + 56], r12
	lea	rcx, [rsp + 32]
	call	P12
	xor	rbx, qword ptr [rsp + 56]
	xor	r12, qword ptr [rsp + 64]
	mov	byte ptr [rsi + rbp], bl
	mov	byte ptr [rsi + rbp + 1], bh
	mov	eax, ebx
	shr	eax, 16
	mov	byte ptr [rsi + rbp + 2], al
	mov	eax, ebx
	shr	eax, 24
	mov	byte ptr [rsi + rbp + 3], al
	mov	rax, rbx
	shr	rax, 32
	mov	byte ptr [rsi + rbp + 4], al
	mov	rax, rbx
	shr	rax, 40
	mov	byte ptr [rsi + rbp + 5], al
	mov	rax, rbx
	shr	rax, 48
	mov	byte ptr [rsi + rbp + 6], al
	shr	rbx, 56
	mov	byte ptr [rsi + rbp + 7], bl
	mov	rcx, r12
	mov	byte ptr [rsi + rbp + 8], cl
	mov	byte ptr [rsi + rbp + 9], ch
	mov	eax, ecx
	shr	eax, 16
	mov	byte ptr [rsi + rbp + 10], al
	mov	eax, ecx
	shr	eax, 24
	mov	byte ptr [rsi + rbp + 11], al
	mov	rax, r12
	shr	rax, 32
	mov	byte ptr [rsi + rbp + 12], al
	mov	rax, r12
	shr	rax, 40
	mov	byte ptr [rsi + rbp + 13], al
	mov	rax, r12
	shr	rax, 48
	mov	byte ptr [rsi + rbp + 14], al
	shr	rcx, 56
	mov	byte ptr [rsi + rbp + 15], cl
	xor	eax, eax
	.seh_startepilogue
	add	rsp, 72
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
	.def	P12;
	.scl	3;
	.type	32;
	.endef
	.p2align	4                               # -- Begin function P12
P12:                                    # @P12
.seh_proc P12
# %bb.0:
	push	rsi
	.seh_pushreg rsi
	push	rdi
	.seh_pushreg rdi
	push	rbx
	.seh_pushreg rbx
	.seh_endprologue
	mov	r10d, 240
	xor	r10, qword ptr [rcx + 16]
	mov	r11, qword ptr [rcx + 32]
	mov	rdx, qword ptr [rcx]
	xor	rdx, r11
	mov	r9, qword ptr [rcx + 8]
	mov	rsi, qword ptr [rcx + 24]
	mov	rax, rsi
	xor	rax, r11
	mov	rdi, r9
	xor	rdi, r10
	mov	r8, r9
	not	r8
	and	r8, r10
	xor	r8, rdx
	mov	r10, rsi
	not	r10
	and	r10, r11
	xor	r10, rdi
	not	rdi
	and	rdi, rsi
	mov	r11, rax
	not	r11
	and	r11, rdx
	xor	r11, rsi
	not	rdx
	and	rdx, r9
	xor	rdx, rax
	xor	r9, r8
	xor	r9, rdi
	xor	r8, rdx
	xor	r11, r10
	not	r10
	mov	rsi, r8
	rol	rsi, 45
	mov	rax, r8
	rol	rax, 36
	xor	rax, rsi
	xor	rax, r8
	mov	rsi, r9
	rol	rsi, 3
	mov	r8, r9
	rol	r8, 25
	xor	r8, rsi
	xor	r8, r9
	mov	rsi, r10
	ror	rsi
	mov	r9, r10
	rol	r9, 58
	xor	r9, rsi
	xor	r9, r10
	mov	r10, r11
	rol	r10, 54
	mov	rsi, r11
	rol	rsi, 47
	xor	rsi, r10
	xor	rsi, r11
	mov	r10, rdx
	rol	r10, 57
	mov	rdi, rdx
	rol	rdi, 23
	xor	rdi, r10
	xor	rdi, rdx
	xor	r9, 225
	xor	rax, rdi
	mov	rdx, rsi
	xor	rdx, rdi
	mov	r10, r8
	xor	r10, r9
	mov	r11, r8
	not	r11
	and	r11, r9
	xor	r11, rax
	mov	r9, rsi
	not	r9
	and	r9, rdi
	xor	r9, r10
	mov	rdi, r10
	not	rdi
	and	rdi, rsi
	xor	rdi, r8
	mov	r10, rdx
	not	r10
	and	r10, rax
	xor	r10, rsi
	not	rax
	and	rax, r8
	xor	rax, rdx
	xor	rdi, r11
	xor	r11, rax
	xor	r10, r9
	not	r9
	mov	r8, r11
	rol	r8, 45
	mov	rdx, r11
	rol	rdx, 36
	xor	rdx, r8
	xor	rdx, r11
	mov	r11, rdi
	rol	r11, 3
	mov	r8, rdi
	rol	r8, 25
	xor	r8, r11
	xor	r8, rdi
	mov	r11, r9
	ror	r11
	mov	rdi, r9
	rol	rdi, 58
	xor	rdi, r11
	xor	rdi, r9
	mov	r9, r10
	rol	r9, 54
	mov	rsi, r10
	rol	rsi, 47
	xor	rsi, r9
	xor	rsi, r10
	mov	r9, rax
	rol	r9, 57
	mov	r10, rax
	rol	r10, 23
	xor	r10, r9
	xor	r10, rax
	xor	rdi, 210
	xor	rdx, r10
	mov	rax, rsi
	xor	rax, r10
	mov	rbx, r8
	xor	rbx, rdi
	mov	r11, r8
	not	r11
	and	r11, rdi
	xor	r11, rdx
	mov	r9, rsi
	not	r9
	and	r9, r10
	xor	r9, rbx
	mov	rdi, rbx
	not	rdi
	and	rdi, rsi
	xor	rdi, r8
	mov	r10, rax
	not	r10
	and	r10, rdx
	xor	r10, rsi
	not	rdx
	and	rdx, r8
	xor	rdx, rax
	xor	rdi, r11
	xor	r11, rdx
	xor	r10, r9
	mov	r8, r11
	rol	r8, 45
	not	r9
	mov	rax, r11
	rol	rax, 36
	xor	rax, r8
	mov	rsi, rdi
	rol	rsi, 3
	xor	rax, r11
	mov	r8, rdi
	rol	r8, 25
	xor	r8, rsi
	mov	r11, r9
	ror	r11
	xor	r8, rdi
	mov	rdi, r9
	rol	rdi, 58
	xor	rdi, r11
	mov	r11, r10
	rol	r11, 54
	xor	rdi, r9
	mov	rsi, r10
	rol	rsi, 47
	xor	rsi, r11
	mov	r9, rdx
	rol	r9, 57
	xor	rsi, r10
	mov	r10, rdx
	rol	r10, 23
	xor	r10, r9
	xor	r10, rdx
	xor	rdi, 195
	xor	rax, r10
	mov	rdx, rsi
	xor	rdx, r10
	mov	rbx, r8
	xor	rbx, rdi
	mov	r11, r8
	not	r11
	and	r11, rdi
	xor	r11, rax
	mov	r9, rsi
	not	r9
	and	r9, r10
	xor	r9, rbx
	mov	rdi, rbx
	not	rdi
	and	rdi, rsi
	xor	rdi, r8
	mov	r10, rdx
	not	r10
	and	r10, rax
	xor	r10, rsi
	not	rax
	and	rax, r8
	xor	rax, rdx
	xor	rdi, r11
	xor	r11, rax
	mov	r8, r11
	rol	r8, 45
	xor	r10, r9
	mov	rdx, r11
	rol	rdx, 36
	not	r9
	mov	rsi, rdi
	rol	rsi, 3
	xor	rdx, r8
	mov	r8, rdi
	rol	r8, 25
	xor	rdx, r11
	mov	r11, r9
	ror	r11
	xor	r8, rsi
	mov	rbx, r9
	rol	rbx, 58
	xor	r8, rdi
	mov	rsi, r10
	rol	rsi, 54
	xor	rbx, r11
	mov	r11, r10
	rol	r11, 47
	xor	rbx, r9
	mov	r9, rax
	rol	r9, 57
	xor	r11, rsi
	mov	rdi, rax
	rol	rdi, 23
	xor	r11, r10
	xor	rdi, r9
	xor	rdi, rax
	xor	rbx, 180
	xor	rdx, rdi
	mov	rax, r11
	xor	rax, rdi
	mov	r10, r8
	xor	r10, rbx
	mov	rsi, r8
	not	rsi
	and	rsi, rbx
	xor	rsi, rdx
	mov	r9, r11
	not	r9
	and	r9, rdi
	xor	r9, r10
	mov	rdi, r10
	not	rdi
	and	rdi, r11
	xor	rdi, r8
	mov	r10, rax
	not	r10
	and	r10, rdx
	xor	r10, r11
	not	rdx
	and	rdx, r8
	xor	rdx, rax
	xor	rdi, rsi
	xor	rsi, rdx
	xor	r10, r9
	not	r9
	mov	r8, rsi
	rol	r8, 45
	mov	rax, rsi
	rol	rax, 36
	xor	rax, r8
	xor	rax, rsi
	mov	r11, rdi
	rol	r11, 3
	mov	r8, rdi
	rol	r8, 25
	xor	r8, r11
	xor	r8, rdi
	mov	r11, r9
	ror	r11
	mov	rdi, r9
	rol	rdi, 58
	xor	rdi, r11
	xor	rdi, r9
	mov	r9, r10
	rol	r9, 54
	mov	r11, r10
	rol	r11, 47
	xor	r11, r9
	xor	r11, r10
	mov	r9, rdx
	rol	r9, 57
	mov	r10, rdx
	rol	r10, 23
	xor	r10, r9
	xor	r10, rdx
	xor	rdi, 165
	xor	rax, r10
	mov	rdx, r11
	xor	rdx, r10
	mov	rbx, r8
	xor	rbx, rdi
	mov	rsi, r8
	not	rsi
	and	rsi, rdi
	xor	rsi, rax
	mov	r9, r11
	not	r9
	and	r9, r10
	xor	r9, rbx
	mov	rdi, rbx
	not	rdi
	and	rdi, r11
	xor	rdi, r8
	mov	r10, rdx
	not	r10
	and	r10, rax
	xor	r10, r11
	not	rax
	and	rax, r8
	xor	rax, rdx
	xor	rdi, rsi
	xor	rsi, rax
	xor	r10, r9
	not	r9
	mov	r8, rsi
	rol	r8, 45
	mov	rdx, rsi
	rol	rdx, 36
	xor	rdx, r8
	xor	rdx, rsi
	mov	r11, rdi
	rol	r11, 3
	mov	r8, rdi
	rol	r8, 25
	xor	r8, r11
	xor	r8, rdi
	mov	r11, r9
	ror	r11
	mov	rdi, r9
	rol	rdi, 58
	xor	rdi, r11
	xor	rdi, r9
	mov	r9, r10
	rol	r9, 54
	mov	rsi, r10
	rol	rsi, 47
	xor	rsi, r9
	xor	rsi, r10
	mov	r9, rax
	rol	r9, 57
	mov	r10, rax
	rol	r10, 23
	xor	r10, r9
	xor	r10, rax
	xor	rdi, 150
	xor	rdx, r10
	mov	rax, rsi
	xor	rax, r10
	mov	rbx, r8
	xor	rbx, rdi
	mov	r11, r8
	not	r11
	and	r11, rdi
	xor	r11, rdx
	mov	r9, rsi
	not	r9
	and	r9, r10
	xor	r9, rbx
	mov	rdi, rbx
	not	rdi
	and	rdi, rsi
	xor	rdi, r8
	mov	r10, rax
	not	r10
	and	r10, rdx
	xor	r10, rsi
	not	rdx
	and	rdx, r8
	xor	rdx, rax
	xor	rdi, r11
	xor	r11, rdx
	xor	r10, r9
	mov	r8, r11
	rol	r8, 45
	not	r9
	mov	rax, r11
	rol	rax, 36
	xor	rax, r8
	mov	rsi, rdi
	rol	rsi, 3
	xor	rax, r11
	mov	r8, rdi
	rol	r8, 25
	xor	r8, rsi
	mov	r11, r9
	ror	r11
	xor	r8, rdi
	mov	rdi, r9
	rol	rdi, 58
	xor	rdi, r11
	mov	r11, r10
	rol	r11, 54
	xor	rdi, r9
	mov	rsi, r10
	rol	rsi, 47
	xor	rsi, r11
	mov	r9, rdx
	rol	r9, 57
	xor	rsi, r10
	mov	r10, rdx
	rol	r10, 23
	xor	r10, r9
	xor	r10, rdx
	xor	rdi, 135
	xor	rax, r10
	mov	rdx, rsi
	xor	rdx, r10
	mov	rbx, r8
	xor	rbx, rdi
	mov	r11, r8
	not	r11
	and	r11, rdi
	xor	r11, rax
	mov	r9, rsi
	not	r9
	and	r9, r10
	xor	r9, rbx
	mov	rdi, rbx
	not	rdi
	and	rdi, rsi
	xor	rdi, r8
	mov	r10, rdx
	not	r10
	and	r10, rax
	xor	r10, rsi
	not	rax
	and	rax, r8
	xor	rax, rdx
	xor	rdi, r11
	xor	r11, rax
	mov	r8, r11
	rol	r8, 45
	xor	r10, r9
	mov	rdx, r11
	rol	rdx, 36
	not	r9
	mov	rsi, rdi
	rol	rsi, 3
	xor	rdx, r8
	mov	r8, rdi
	rol	r8, 25
	xor	rdx, r11
	mov	r11, r9
	ror	r11
	xor	r8, rsi
	mov	rbx, r9
	rol	rbx, 58
	xor	r8, rdi
	mov	rsi, r10
	rol	rsi, 54
	xor	rbx, r11
	mov	r11, r10
	rol	r11, 47
	xor	rbx, r9
	mov	r9, rax
	rol	r9, 57
	xor	r11, rsi
	mov	rdi, rax
	rol	rdi, 23
	xor	r11, r10
	xor	rdi, r9
	xor	rdi, rax
	xor	rbx, 120
	xor	rdx, rdi
	mov	rax, r11
	xor	rax, rdi
	mov	r10, r8
	xor	r10, rbx
	mov	rsi, r8
	not	rsi
	and	rsi, rbx
	xor	rsi, rdx
	mov	r9, r11
	not	r9
	and	r9, rdi
	xor	r9, r10
	mov	rdi, r10
	not	rdi
	and	rdi, r11
	xor	rdi, r8
	mov	r10, rax
	not	r10
	and	r10, rdx
	xor	r10, r11
	not	rdx
	and	rdx, r8
	xor	rdx, rax
	xor	rdi, rsi
	xor	rsi, rdx
	xor	r10, r9
	not	r9
	mov	r8, rsi
	rol	r8, 45
	mov	rax, rsi
	rol	rax, 36
	xor	rax, r8
	xor	rax, rsi
	mov	r11, rdi
	rol	r11, 3
	mov	r8, rdi
	rol	r8, 25
	xor	r8, r11
	xor	r8, rdi
	mov	r11, r9
	ror	r11
	mov	rdi, r9
	rol	rdi, 58
	xor	rdi, r11
	xor	rdi, r9
	mov	r9, r10
	rol	r9, 54
	mov	r11, r10
	rol	r11, 47
	xor	r11, r9
	xor	r11, r10
	mov	r9, rdx
	rol	r9, 57
	mov	r10, rdx
	rol	r10, 23
	xor	r10, r9
	xor	r10, rdx
	xor	rdi, 105
	xor	rax, r10
	mov	rdx, r11
	xor	rdx, r10
	mov	rbx, r8
	xor	rbx, rdi
	mov	rsi, r8
	not	rsi
	and	rsi, rdi
	xor	rsi, rax
	mov	r9, r11
	not	r9
	and	r9, r10
	xor	r9, rbx
	mov	rdi, rbx
	not	rdi
	and	rdi, r11
	xor	rdi, r8
	mov	r10, rdx
	not	r10
	and	r10, rax
	xor	r10, r11
	not	rax
	and	rax, r8
	xor	rax, rdx
	xor	rdi, rsi
	xor	rsi, rax
	xor	r10, r9
	not	r9
	mov	r8, rsi
	rol	r8, 45
	mov	rdx, rsi
	rol	rdx, 36
	xor	rdx, r8
	xor	rdx, rsi
	mov	r11, rdi
	rol	r11, 3
	mov	r8, rdi
	rol	r8, 25
	xor	r8, r11
	xor	r8, rdi
	mov	r11, r9
	ror	r11
	mov	rdi, r9
	rol	rdi, 58
	xor	rdi, r11
	xor	rdi, r9
	mov	r9, r10
	rol	r9, 54
	mov	rsi, r10
	rol	rsi, 47
	xor	rsi, r9
	xor	rsi, r10
	mov	r9, rax
	rol	r9, 57
	mov	r10, rax
	rol	r10, 23
	xor	r10, r9
	xor	r10, rax
	xor	rdi, 90
	xor	rdx, r10
	mov	rax, rsi
	xor	rax, r10
	mov	rbx, r8
	xor	rbx, rdi
	mov	r11, r8
	not	r11
	and	r11, rdi
	xor	r11, rdx
	mov	r9, rsi
	not	r9
	and	r9, r10
	xor	r9, rbx
	mov	rdi, rbx
	not	rdi
	and	rdi, rsi
	xor	rdi, r8
	mov	r10, rax
	not	r10
	and	r10, rdx
	xor	r10, rsi
	not	rdx
	and	rdx, r8
	xor	rdx, rax
	xor	rdi, r11
	xor	r11, rdx
	xor	r10, r9
	mov	r8, r11
	rol	r8, 45
	not	r9
	mov	rax, r11
	rol	rax, 36
	xor	rax, r8
	mov	rsi, rdi
	rol	rsi, 3
	xor	rax, r11
	mov	r8, rdi
	rol	r8, 25
	xor	r8, rsi
	mov	r11, r9
	ror	r11
	xor	r8, rdi
	mov	rsi, r9
	rol	rsi, 58
	xor	rsi, r11
	mov	rdi, r10
	rol	rdi, 54
	xor	rsi, r9
	mov	r11, r10
	rol	r11, 47
	xor	r11, rdi
	mov	r9, rdx
	rol	r9, 57
	xor	r11, r10
	mov	rbx, rdx
	rol	rbx, 23
	xor	rbx, r9
	xor	rbx, rdx
	xor	rsi, 75
	xor	rax, rbx
	mov	rdi, r11
	xor	rdi, rbx
	mov	rdx, r8
	xor	rdx, rsi
	mov	r10, r8
	not	r10
	and	r10, rsi
	xor	r10, rax
	mov	r9, r11
	not	r9
	and	r9, rbx
	xor	r9, rdx
	mov	rsi, rdx
	not	rsi
	and	rsi, r11
	xor	rsi, r8
	mov	rdx, rdi
	not	rdx
	and	rdx, rax
	xor	rdx, r11
	not	rax
	and	rax, r8
	xor	rax, rdi
	xor	rsi, r10
	xor	r10, rax
	mov	r8, r10
	rol	r8, 45
	xor	rdx, r9
	mov	r11, r10
	rol	r11, 36
	not	r9
	xor	r11, r8
	xor	r11, r10
	mov	qword ptr [rcx], r11
	mov	r8, rsi
	rol	r8, 3
	mov	r10, rsi
	rol	r10, 25
	xor	r10, r8
	xor	r10, rsi
	mov	qword ptr [rcx + 8], r10
	mov	r8, r9
	ror	r8
	mov	r10, r9
	rol	r10, 58
	xor	r10, r8
	xor	r10, r9
	mov	r8, rdx
	rol	r8, 54
	mov	qword ptr [rcx + 16], r10
	mov	r9, rdx
	rol	r9, 47
	xor	r9, r8
	mov	r8, rax
	rol	r8, 57
	xor	r9, rdx
	mov	rdx, rax
	rol	rdx, 23
	mov	qword ptr [rcx + 24], r9
	xor	rdx, r8
	xor	rdx, rax
	mov	qword ptr [rcx + 32], rdx
	.seh_startepilogue
	pop	rbx
	pop	rdi
	pop	rsi
	.seh_endepilogue
	ret
	.seh_endproc
                                        # -- End function
	.def	P8;
	.scl	3;
	.type	32;
	.endef
	.p2align	4                               # -- Begin function P8
P8:                                     # @P8
.seh_proc P8
# %bb.0:
	push	rsi
	.seh_pushreg rsi
	push	rdi
	.seh_pushreg rdi
	push	rbx
	.seh_pushreg rbx
	.seh_endprologue
	mov	r10d, 180
	xor	r10, qword ptr [rcx + 16]
	mov	r11, qword ptr [rcx + 32]
	mov	rdx, qword ptr [rcx]
	xor	rdx, r11
	mov	r9, qword ptr [rcx + 8]
	mov	rsi, qword ptr [rcx + 24]
	mov	rax, rsi
	xor	rax, r11
	mov	rdi, r9
	xor	rdi, r10
	mov	r8, r9
	not	r8
	and	r8, r10
	xor	r8, rdx
	mov	r10, rsi
	not	r10
	and	r10, r11
	xor	r10, rdi
	not	rdi
	and	rdi, rsi
	mov	r11, rax
	not	r11
	and	r11, rdx
	xor	r11, rsi
	not	rdx
	and	rdx, r9
	xor	rdx, rax
	xor	r9, r8
	xor	r9, rdi
	xor	r8, rdx
	xor	r11, r10
	not	r10
	mov	rsi, r8
	rol	rsi, 45
	mov	rax, r8
	rol	rax, 36
	xor	rax, rsi
	xor	rax, r8
	mov	rsi, r9
	rol	rsi, 3
	mov	r8, r9
	rol	r8, 25
	xor	r8, rsi
	xor	r8, r9
	mov	rsi, r10
	ror	rsi
	mov	r9, r10
	rol	r9, 58
	xor	r9, rsi
	xor	r9, r10
	mov	r10, r11
	rol	r10, 54
	mov	rsi, r11
	rol	rsi, 47
	xor	rsi, r10
	xor	rsi, r11
	mov	r10, rdx
	rol	r10, 57
	mov	rdi, rdx
	rol	rdi, 23
	xor	rdi, r10
	xor	rdi, rdx
	xor	r9, 165
	xor	rax, rdi
	mov	rdx, rsi
	xor	rdx, rdi
	mov	r10, r8
	xor	r10, r9
	mov	r11, r8
	not	r11
	and	r11, r9
	xor	r11, rax
	mov	r9, rsi
	not	r9
	and	r9, rdi
	xor	r9, r10
	mov	rdi, r10
	not	rdi
	and	rdi, rsi
	xor	rdi, r8
	mov	r10, rdx
	not	r10
	and	r10, rax
	xor	r10, rsi
	not	rax
	and	rax, r8
	xor	rax, rdx
	xor	rdi, r11
	xor	r11, rax
	xor	r10, r9
	not	r9
	mov	r8, r11
	rol	r8, 45
	mov	rdx, r11
	rol	rdx, 36
	xor	rdx, r8
	xor	rdx, r11
	mov	r11, rdi
	rol	r11, 3
	mov	r8, rdi
	rol	r8, 25
	xor	r8, r11
	xor	r8, rdi
	mov	r11, r9
	ror	r11
	mov	rdi, r9
	rol	rdi, 58
	xor	rdi, r11
	xor	rdi, r9
	mov	r9, r10
	rol	r9, 54
	mov	rsi, r10
	rol	rsi, 47
	xor	rsi, r9
	xor	rsi, r10
	mov	r9, rax
	rol	r9, 57
	mov	r10, rax
	rol	r10, 23
	xor	r10, r9
	xor	r10, rax
	xor	rdi, 150
	xor	rdx, r10
	mov	rax, rsi
	xor	rax, r10
	mov	rbx, r8
	xor	rbx, rdi
	mov	r11, r8
	not	r11
	and	r11, rdi
	xor	r11, rdx
	mov	r9, rsi
	not	r9
	and	r9, r10
	xor	r9, rbx
	mov	rdi, rbx
	not	rdi
	and	rdi, rsi
	xor	rdi, r8
	mov	r10, rax
	not	r10
	and	r10, rdx
	xor	r10, rsi
	not	rdx
	and	rdx, r8
	xor	rdx, rax
	xor	rdi, r11
	xor	r11, rdx
	xor	r10, r9
	mov	r8, r11
	rol	r8, 45
	not	r9
	mov	rax, r11
	rol	rax, 36
	xor	rax, r8
	mov	rsi, rdi
	rol	rsi, 3
	xor	rax, r11
	mov	r8, rdi
	rol	r8, 25
	xor	r8, rsi
	mov	r11, r9
	ror	r11
	xor	r8, rdi
	mov	rdi, r9
	rol	rdi, 58
	xor	rdi, r11
	mov	r11, r10
	rol	r11, 54
	xor	rdi, r9
	mov	rsi, r10
	rol	rsi, 47
	xor	rsi, r11
	mov	r9, rdx
	rol	r9, 57
	xor	rsi, r10
	mov	r10, rdx
	rol	r10, 23
	xor	r10, r9
	xor	r10, rdx
	xor	rdi, 135
	xor	rax, r10
	mov	rdx, rsi
	xor	rdx, r10
	mov	rbx, r8
	xor	rbx, rdi
	mov	r11, r8
	not	r11
	and	r11, rdi
	xor	r11, rax
	mov	r9, rsi
	not	r9
	and	r9, r10
	xor	r9, rbx
	mov	rdi, rbx
	not	rdi
	and	rdi, rsi
	xor	rdi, r8
	mov	r10, rdx
	not	r10
	and	r10, rax
	xor	r10, rsi
	not	rax
	and	rax, r8
	xor	rax, rdx
	xor	rdi, r11
	xor	r11, rax
	mov	r8, r11
	rol	r8, 45
	xor	r10, r9
	mov	rdx, r11
	rol	rdx, 36
	not	r9
	mov	rsi, rdi
	rol	rsi, 3
	xor	rdx, r8
	mov	r8, rdi
	rol	r8, 25
	xor	rdx, r11
	mov	r11, r9
	ror	r11
	xor	r8, rsi
	mov	rbx, r9
	rol	rbx, 58
	xor	r8, rdi
	mov	rsi, r10
	rol	rsi, 54
	xor	rbx, r11
	mov	r11, r10
	rol	r11, 47
	xor	rbx, r9
	mov	r9, rax
	rol	r9, 57
	xor	r11, rsi
	mov	rdi, rax
	rol	rdi, 23
	xor	r11, r10
	xor	rdi, r9
	xor	rdi, rax
	xor	rbx, 120
	xor	rdx, rdi
	mov	rax, r11
	xor	rax, rdi
	mov	r10, r8
	xor	r10, rbx
	mov	rsi, r8
	not	rsi
	and	rsi, rbx
	xor	rsi, rdx
	mov	r9, r11
	not	r9
	and	r9, rdi
	xor	r9, r10
	mov	rdi, r10
	not	rdi
	and	rdi, r11
	xor	rdi, r8
	mov	r10, rax
	not	r10
	and	r10, rdx
	xor	r10, r11
	not	rdx
	and	rdx, r8
	xor	rdx, rax
	xor	rdi, rsi
	xor	rsi, rdx
	xor	r10, r9
	not	r9
	mov	r8, rsi
	rol	r8, 45
	mov	rax, rsi
	rol	rax, 36
	xor	rax, r8
	xor	rax, rsi
	mov	r11, rdi
	rol	r11, 3
	mov	r8, rdi
	rol	r8, 25
	xor	r8, r11
	xor	r8, rdi
	mov	r11, r9
	ror	r11
	mov	rdi, r9
	rol	rdi, 58
	xor	rdi, r11
	xor	rdi, r9
	mov	r9, r10
	rol	r9, 54
	mov	r11, r10
	rol	r11, 47
	xor	r11, r9
	xor	r11, r10
	mov	r9, rdx
	rol	r9, 57
	mov	r10, rdx
	rol	r10, 23
	xor	r10, r9
	xor	r10, rdx
	xor	rdi, 105
	xor	rax, r10
	mov	rdx, r11
	xor	rdx, r10
	mov	rbx, r8
	xor	rbx, rdi
	mov	rsi, r8
	not	rsi
	and	rsi, rdi
	xor	rsi, rax
	mov	r9, r11
	not	r9
	and	r9, r10
	xor	r9, rbx
	mov	rdi, rbx
	not	rdi
	and	rdi, r11
	xor	rdi, r8
	mov	r10, rdx
	not	r10
	and	r10, rax
	xor	r10, r11
	not	rax
	and	rax, r8
	xor	rax, rdx
	xor	rdi, rsi
	xor	rsi, rax
	xor	r10, r9
	not	r9
	mov	r8, rsi
	rol	r8, 45
	mov	rdx, rsi
	rol	rdx, 36
	xor	rdx, r8
	xor	rdx, rsi
	mov	r11, rdi
	rol	r11, 3
	mov	r8, rdi
	rol	r8, 25
	xor	r8, r11
	xor	r8, rdi
	mov	r11, r9
	ror	r11
	mov	rdi, r9
	rol	rdi, 58
	xor	rdi, r11
	xor	rdi, r9
	mov	r9, r10
	rol	r9, 54
	mov	rsi, r10
	rol	rsi, 47
	xor	rsi, r9
	xor	rsi, r10
	mov	r9, rax
	rol	r9, 57
	mov	r10, rax
	rol	r10, 23
	xor	r10, r9
	xor	r10, rax
	xor	rdi, 90
	xor	rdx, r10
	mov	rax, rsi
	xor	rax, r10
	mov	rbx, r8
	xor	rbx, rdi
	mov	r11, r8
	not	r11
	and	r11, rdi
	xor	r11, rdx
	mov	r9, rsi
	not	r9
	and	r9, r10
	xor	r9, rbx
	mov	rdi, rbx
	not	rdi
	and	rdi, rsi
	xor	rdi, r8
	mov	r10, rax
	not	r10
	and	r10, rdx
	xor	r10, rsi
	not	rdx
	and	rdx, r8
	xor	rdx, rax
	xor	rdi, r11
	xor	r11, rdx
	xor	r10, r9
	mov	r8, r11
	rol	r8, 45
	not	r9
	mov	rax, r11
	rol	rax, 36
	xor	rax, r8
	mov	rsi, rdi
	rol	rsi, 3
	xor	rax, r11
	mov	r8, rdi
	rol	r8, 25
	xor	r8, rsi
	mov	r11, r9
	ror	r11
	xor	r8, rdi
	mov	rsi, r9
	rol	rsi, 58
	xor	rsi, r11
	mov	rdi, r10
	rol	rdi, 54
	xor	rsi, r9
	mov	r11, r10
	rol	r11, 47
	xor	r11, rdi
	mov	r9, rdx
	rol	r9, 57
	xor	r11, r10
	mov	rbx, rdx
	rol	rbx, 23
	xor	rbx, r9
	xor	rbx, rdx
	xor	rsi, 75
	xor	rax, rbx
	mov	rdi, r11
	xor	rdi, rbx
	mov	rdx, r8
	xor	rdx, rsi
	mov	r10, r8
	not	r10
	and	r10, rsi
	xor	r10, rax
	mov	r9, r11
	not	r9
	and	r9, rbx
	xor	r9, rdx
	mov	rsi, rdx
	not	rsi
	and	rsi, r11
	xor	rsi, r8
	mov	rdx, rdi
	not	rdx
	and	rdx, rax
	xor	rdx, r11
	not	rax
	and	rax, r8
	xor	rax, rdi
	xor	rsi, r10
	xor	r10, rax
	mov	r8, r10
	rol	r8, 45
	xor	rdx, r9
	mov	r11, r10
	rol	r11, 36
	not	r9
	xor	r11, r8
	xor	r11, r10
	mov	qword ptr [rcx], r11
	mov	r8, rsi
	rol	r8, 3
	mov	r10, rsi
	rol	r10, 25
	xor	r10, r8
	xor	r10, rsi
	mov	qword ptr [rcx + 8], r10
	mov	r8, r9
	ror	r8
	mov	r10, r9
	rol	r10, 58
	xor	r10, r8
	xor	r10, r9
	mov	r8, rdx
	rol	r8, 54
	mov	qword ptr [rcx + 16], r10
	mov	r9, rdx
	rol	r9, 47
	xor	r9, r8
	mov	r8, rax
	rol	r8, 57
	xor	r9, rdx
	mov	rdx, rax
	rol	rdx, 23
	mov	qword ptr [rcx + 24], r9
	xor	rdx, r8
	xor	rdx, rax
	mov	qword ptr [rcx + 32], rdx
	.seh_startepilogue
	pop	rbx
	pop	rdi
	pop	rsi
	.seh_endepilogue
	ret
	.seh_endproc
                                        # -- End function
	.def	cf_ascon_aead128_decrypt;
	.scl	2;
	.type	32;
	.endef
	.section	.rdata,"dr"
	.p2align	4, 0x0                          # -- Begin function cf_ascon_aead128_decrypt
.LCPI3_0:
	.zero	8
	.quad	-1                              # 0xffffffffffffffff
.LCPI3_1:
	.byte	0                               # 0x0
	.byte	0                               # 0x0
	.byte	0                               # 0x0
	.byte	0                               # 0x0
	.byte	0                               # 0x0
	.byte	0                               # 0x0
	.byte	0                               # 0x0
	.byte	0                               # 0x0
	.byte	1                               # 0x1
	.byte	0                               # 0x0
	.byte	0                               # 0x0
	.byte	0                               # 0x0
	.byte	0                               # 0x0
	.byte	0                               # 0x0
	.byte	0                               # 0x0
	.byte	0                               # 0x0
.LCPI3_2:
	.quad	16                              # 0x10
	.quad	16                              # 0x10
.LCPI3_3:
	.quad	255                             # 0xff
	.quad	255                             # 0xff
.LCPI3_4:
	.quad	4                               # 0x4
	.quad	4                               # 0x4
.LCPI3_5:
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
.LCPI3_6:
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
.LCPI3_7:
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
.LCPI3_8:
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	0                               # 0x0
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.byte	255                             # 0xff
	.text
	.globl	cf_ascon_aead128_decrypt
	.p2align	4
cf_ascon_aead128_decrypt:               # @cf_ascon_aead128_decrypt
.seh_proc cf_ascon_aead128_decrypt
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
	sub	rsp, 168
	.seh_stackalloc 168
	movdqa	xmmword ptr [rsp + 144], xmm9   # 16-byte Spill
	.seh_savexmm xmm9, 144
	movdqa	xmmword ptr [rsp + 128], xmm8   # 16-byte Spill
	.seh_savexmm xmm8, 128
	movapd	xmmword ptr [rsp + 112], xmm7   # 16-byte Spill
	.seh_savexmm xmm7, 112
	movapd	xmmword ptr [rsp + 96], xmm6    # 16-byte Spill
	.seh_savexmm xmm6, 96
	.seh_endprologue
	mov	r14, qword ptr [rsp + 272]
	mov	eax, -1
	cmp	r14, 16
	jb	.LBB3_83
# %bb.1:
	mov	rsi, r9
	mov	rdi, rcx
	mov	rax, qword ptr [rsp + 304]
	mov	rcx, qword ptr [rsp + 296]
	mov	r13, qword ptr [rsp + 288]
	add	r14, -16
	mov	qword ptr [rdx], r14
	movdqu	xmm0, xmmword ptr [rcx]
	mov	r15, qword ptr [rax]
	mov	r12, qword ptr [rax + 8]
	movabs	rax, 17594342703105
	mov	qword ptr [rsp + 40], rax
	mov	qword ptr [rsp + 48], r15
	mov	qword ptr [rsp + 56], r12
	movdqu	xmmword ptr [rsp + 64], xmm0
	lea	rcx, [rsp + 40]
	call	P12
	xor	qword ptr [rsp + 64], r15
	mov	rax, qword ptr [rsp + 72]
	xor	rax, r12
	mov	qword ptr [rsp + 72], rax
	test	r13, r13
	je	.LBB3_27
# %bb.2:
	mov	rbp, qword ptr [rsp + 280]
	cmp	r13, 16
	jb	.LBB3_5
# %bb.3:
	lea	rbx, [rsp + 40]
	.p2align	4
.LBB3_4:                                # =>This Inner Loop Header: Depth=1
	mov	rax, qword ptr [rbp]
	xor	qword ptr [rsp + 40], rax
	mov	rax, qword ptr [rbp + 8]
	xor	qword ptr [rsp + 48], rax
	mov	rcx, rbx
	call	P8
	add	rbp, 16
	add	r13, -16
	cmp	r13, 15
	ja	.LBB3_4
.LBB3_5:
	cmp	r13, 8
	jb	.LBB3_16
# %bb.6:
	mov	rax, qword ptr [rbp]
	xor	qword ptr [rsp + 40], rax
	mov	r8, r13
	add	r8, -8
	je	.LBB3_7
# %bb.8:
	lea	rax, [r13 - 9]
	and	r13d, 3
	cmp	rax, 3
	jae	.LBB3_10
# %bb.9:
	xor	eax, eax
	xor	r9d, r9d
	jmp	.LBB3_13
.LBB3_16:
	test	r13, r13
	je	.LBB3_17
# %bb.18:
	movzx	eax, byte ptr [rbp]
	cmp	r13, 1
	je	.LBB3_25
# %bb.19:
	movzx	ecx, byte ptr [rbp + 1]
	shl	ecx, 8
	or	rax, rcx
	cmp	r13, 2
	je	.LBB3_25
# %bb.20:
	movzx	ecx, byte ptr [rbp + 2]
	shl	ecx, 16
	or	rax, rcx
	cmp	r13, 3
	je	.LBB3_25
# %bb.21:
	movzx	ecx, byte ptr [rbp + 3]
	shl	ecx, 24
	or	rax, rcx
	cmp	r13, 4
	je	.LBB3_25
# %bb.22:
	movzx	ecx, byte ptr [rbp + 4]
	shl	rcx, 32
	or	rax, rcx
	cmp	r13, 5
	je	.LBB3_25
# %bb.23:
	movzx	ecx, byte ptr [rbp + 5]
	shl	rcx, 40
	or	rax, rcx
	cmp	r13, 6
	je	.LBB3_25
# %bb.24:
	movzx	ecx, byte ptr [rbp + 6]
	shl	rcx, 48
	or	rax, rcx
	jmp	.LBB3_25
.LBB3_7:
	xor	r9d, r9d
	jmp	.LBB3_15
.LBB3_17:
	xor	eax, eax
.LBB3_25:
	shl	r13d, 3
	btc	rax, r13
	xor	qword ptr [rsp + 40], rax
	jmp	.LBB3_26
.LBB3_10:
	mov	r10, r8
	and	r10, -4
	xor	edx, edx
	xor	eax, eax
	xor	r9d, r9d
	.p2align	4
.LBB3_11:                               # =>This Inner Loop Header: Depth=1
	movzx	r11d, byte ptr [rbp + rax + 8]
	mov	ecx, edx
	shl	r11, cl
	movzx	ebx, byte ptr [rbp + rax + 9]
	lea	ecx, [rdx + 8]
                                        # kill: def $cl killed $cl killed $ecx
	shl	rbx, cl
	or	r9, r11
	movzx	r11d, byte ptr [rbp + rax + 10]
	lea	ecx, [rdx + 16]
                                        # kill: def $cl killed $cl killed $ecx
	shl	r11, cl
	or	r11, rbx
	or	r11, r9
	movzx	r9d, byte ptr [rbp + rax + 11]
	lea	ecx, [rdx + 24]
                                        # kill: def $cl killed $cl killed $ecx
	shl	r9, cl
	or	r9, r11
	add	rax, 4
	add	rdx, 32
	cmp	r10, rax
	jne	.LBB3_11
# %bb.12:
	test	r13, r13
	je	.LBB3_15
.LBB3_13:
	lea	rdx, [rax + rbp]
	add	rdx, 8
	shl	rax, 3
	xor	r10d, r10d
	.p2align	4
.LBB3_14:                               # =>This Inner Loop Header: Depth=1
	movzx	r11d, byte ptr [rdx + r10]
	mov	ecx, eax
	shl	r11, cl
	or	r9, r11
	inc	r10
	add	rax, 8
	cmp	r13, r10
	jne	.LBB3_14
.LBB3_15:
	shl	r8d, 3
	btc	r9, r8
	xor	qword ptr [rsp + 48], r9
.LBB3_26:
	lea	rcx, [rsp + 40]
	call	P8
	mov	rax, qword ptr [rsp + 72]
.LBB3_27:
	movabs	rcx, -9223372036854775808
	xor	rcx, rax
	mov	qword ptr [rsp + 72], rcx
	cmp	r14, 16
	jb	.LBB3_30
# %bb.28:
	lea	rbx, [rsp + 40]
	.p2align	4
.LBB3_29:                               # =>This Inner Loop Header: Depth=1
	mov	rax, qword ptr [rsi]
	mov	rcx, qword ptr [rsi + 8]
	mov	rdx, qword ptr [rsp + 40]
	xor	rdx, rax
	mov	qword ptr [rdi], rdx
	mov	rdx, qword ptr [rsp + 48]
	xor	rdx, rcx
	mov	qword ptr [rdi + 8], rdx
	mov	qword ptr [rsp + 40], rax
	mov	qword ptr [rsp + 48], rcx
	mov	rcx, rbx
	call	P8
	add	rdi, 16
	add	rsi, 16
	add	r14, -16
	cmp	r14, 15
	ja	.LBB3_29
.LBB3_30:
	cmp	r14, 8
	jb	.LBB3_57
# %bb.31:
	mov	r10, qword ptr [rsi]
	mov	r8, r14
	add	r8, -8
	mov	qword ptr [rsp + 80], r12       # 8-byte Spill
	je	.LBB3_32
# %bb.33:
	lea	rax, [r14 - 9]
	mov	r11d, r14d
	and	r11d, 3
	cmp	rax, 3
	jae	.LBB3_35
# %bb.34:
	xor	eax, eax
	xor	r9d, r9d
	jmp	.LBB3_38
.LBB3_57:
	test	r14, r14
	je	.LBB3_58
# %bb.59:
	movzx	r8d, byte ptr [rsi]
	cmp	r14, 1
	je	.LBB3_66
# %bb.60:
	movzx	eax, byte ptr [rsi + 1]
	shl	eax, 8
	or	r8, rax
	cmp	r14, 2
	je	.LBB3_66
# %bb.61:
	movzx	eax, byte ptr [rsi + 2]
	shl	eax, 16
	or	r8, rax
	cmp	r14, 3
	je	.LBB3_66
# %bb.62:
	movzx	eax, byte ptr [rsi + 3]
	shl	eax, 24
	or	r8, rax
	cmp	r14, 4
	je	.LBB3_66
# %bb.63:
	movzx	eax, byte ptr [rsi + 4]
	shl	rax, 32
	or	r8, rax
	cmp	r14, 5
	je	.LBB3_66
# %bb.64:
	movzx	eax, byte ptr [rsi + 5]
	shl	rax, 40
	or	r8, rax
	cmp	r14, 6
	je	.LBB3_66
# %bb.65:
	movzx	eax, byte ptr [rsi + 6]
	shl	rax, 48
	or	r8, rax
.LBB3_66:
	mov	r9, qword ptr [rsp + 40]
	mov	r10, r9
	xor	r10, r8
	mov	r11d, r14d
	and	r11d, 3
	cmp	r14, 4
	jae	.LBB3_68
# %bb.67:
	xor	eax, eax
	jmp	.LBB3_71
.LBB3_32:
	xor	r9d, r9d
	jmp	.LBB3_40
.LBB3_58:
	mov	r9, qword ptr [rsp + 40]
	jmp	.LBB3_81
.LBB3_35:
	mov	rbx, r8
	and	rbx, -4
	xor	edx, edx
	xor	eax, eax
	xor	r9d, r9d
	.p2align	4
.LBB3_36:                               # =>This Inner Loop Header: Depth=1
	movzx	r13d, byte ptr [rsi + rax + 8]
	mov	ecx, edx
	shl	r13, cl
	movzx	ebp, byte ptr [rsi + rax + 9]
	lea	ecx, [rdx + 8]
                                        # kill: def $cl killed $cl killed $ecx
	shl	rbp, cl
	or	r9, r13
	movzx	r13d, byte ptr [rsi + rax + 10]
	lea	ecx, [rdx + 16]
                                        # kill: def $cl killed $cl killed $ecx
	shl	r13, cl
	or	r13, rbp
	or	r13, r9
	movzx	r9d, byte ptr [rsi + rax + 11]
	lea	ecx, [rdx + 24]
                                        # kill: def $cl killed $cl killed $ecx
	shl	r9, cl
	or	r9, r13
	add	rax, 4
	add	rdx, 32
	cmp	rbx, rax
	jne	.LBB3_36
# %bb.37:
	test	r11, r11
	je	.LBB3_40
.LBB3_38:
	lea	rdx, [rax + rsi]
	add	rdx, 8
	shl	rax, 3
	xor	ebx, ebx
	.p2align	4
.LBB3_39:                               # =>This Inner Loop Header: Depth=1
	movzx	r13d, byte ptr [rdx + rbx]
	mov	ecx, eax
	shl	r13, cl
	or	r9, r13
	inc	rbx
	add	rax, 8
	cmp	r11, rbx
	jne	.LBB3_39
.LBB3_40:
	mov	rax, qword ptr [rsp + 40]
	xor	rax, r10
	mov	qword ptr [rdi], rax
	mov	r11, qword ptr [rsp + 48]
	test	r8, r8
	je	.LBB3_43
# %bb.41:
	mov	qword ptr [rsp + 88], r10       # 8-byte Spill
	mov	r12, r11
	xor	r12, r9
	lea	rax, [r14 - 9]
	mov	r13d, r14d
	and	r13d, 3
	cmp	rax, 3
	jae	.LBB3_44
# %bb.42:
	xor	eax, eax
	jmp	.LBB3_47
.LBB3_43:
	mov	qword ptr [rsp + 40], r10
	mov	r12, qword ptr [rsp + 80]       # 8-byte Reload
	jmp	.LBB3_56
.LBB3_68:
	mov	rbp, r12
	mov	ebx, r14d
	and	ebx, 4
	xor	edx, edx
	xor	eax, eax
	.p2align	4
.LBB3_69:                               # =>This Inner Loop Header: Depth=1
	mov	r12, r10
	mov	ecx, edx
	shr	r12, cl
	lea	ecx, [rdx + 8]
	mov	r13, r10
                                        # kill: def $cl killed $cl killed $ecx
	shr	r13, cl
	mov	byte ptr [rdi + rax], r12b
	lea	ecx, [rdx + 16]
	mov	r12, r10
                                        # kill: def $cl killed $cl killed $ecx
	shr	r12, cl
	mov	byte ptr [rdi + rax + 1], r13b
	mov	byte ptr [rdi + rax + 2], r12b
	lea	ecx, [rdx + 24]
	mov	r12, r10
                                        # kill: def $cl killed $cl killed $ecx
	shr	r12, cl
	mov	byte ptr [rdi + rax + 3], r12b
	add	rax, 4
	add	rdx, 32
	cmp	rbx, rax
	jne	.LBB3_69
# %bb.70:
	test	r11, r11
	mov	r12, rbp
	je	.LBB3_73
.LBB3_71:
	add	rdi, rax
	shl	rax, 3
	xor	edx, edx
	.p2align	4
.LBB3_72:                               # =>This Inner Loop Header: Depth=1
	mov	rbx, r10
	mov	ecx, eax
	shr	rbx, cl
	mov	byte ptr [rdi + rdx], bl
	inc	rdx
	add	rax, 8
	cmp	r11, rdx
	jne	.LBB3_72
.LBB3_73:
	mov	edx, r14d
	and	edx, 3
	cmp	r14, 4
	jae	.LBB3_75
# %bb.74:
	xor	eax, eax
	jmp	.LBB3_78
.LBB3_44:
	mov	rbp, r8
	and	rbp, -4
	xor	edx, edx
	xor	eax, eax
	.p2align	4
.LBB3_45:                               # =>This Inner Loop Header: Depth=1
	mov	rbx, r12
	mov	ecx, edx
	shr	rbx, cl
	lea	ecx, [rdx + 8]
	mov	r10, r12
                                        # kill: def $cl killed $cl killed $ecx
	shr	r10, cl
	mov	byte ptr [rdi + rax + 8], bl
	lea	ecx, [rdx + 16]
	mov	rbx, r12
                                        # kill: def $cl killed $cl killed $ecx
	shr	rbx, cl
	mov	byte ptr [rdi + rax + 9], r10b
	mov	byte ptr [rdi + rax + 10], bl
	lea	ecx, [rdx + 24]
	mov	r10, r12
                                        # kill: def $cl killed $cl killed $ecx
	shr	r10, cl
	mov	byte ptr [rdi + rax + 11], r10b
	add	rax, 4
	add	rdx, 32
	cmp	rbp, rax
	jne	.LBB3_45
# %bb.46:
	test	r13, r13
	je	.LBB3_49
.LBB3_47:
	lea	rdx, [rax + rdi]
	add	rdx, 8
	shl	rax, 3
	xor	edi, edi
	.p2align	4
.LBB3_48:                               # =>This Inner Loop Header: Depth=1
	mov	r10, r12
	mov	ecx, eax
	shr	r10, cl
	mov	byte ptr [rdx + rdi], r10b
	inc	rdi
	add	rax, 8
	cmp	r13, rdi
	jne	.LBB3_48
.LBB3_49:
	mov	rax, qword ptr [rsp + 88]       # 8-byte Reload
	mov	qword ptr [rsp + 40], rax
	cmp	r8, 4
	jae	.LBB3_51
# %bb.50:
	xor	ecx, ecx
	mov	r12, qword ptr [rsp + 80]       # 8-byte Reload
	jmp	.LBB3_54
.LBB3_75:
	mov	r10d, r14d
	and	r10d, 4
	xor	ecx, ecx
	xor	eax, eax
	.p2align	4
.LBB3_76:                               # =>This Inner Loop Header: Depth=1
	mov	r11d, 4294967295
	shl	r11, cl
	not	r11
	and	r9, r11
	add	rax, 4
	add	rcx, 32
	cmp	r10, rax
	jne	.LBB3_76
# %bb.77:
	test	rdx, rdx
	je	.LBB3_80
.LBB3_78:
	shl	rax, 3
	.p2align	4
.LBB3_79:                               # =>This Inner Loop Header: Depth=1
	mov	r10d, 255
	mov	ecx, eax
	shl	r10, cl
	not	r10
	and	r9, r10
	add	rax, 8
	dec	rdx
	jne	.LBB3_79
.LBB3_80:
	or	r9, r8
.LBB3_81:
	lea	eax, [8*r14]
	btc	r9, rax
	mov	qword ptr [rsp + 40], r9
	jmp	.LBB3_82
.LBB3_51:
	mov	rcx, r8
	and	rcx, -4
	movq	xmm0, r11
	shufpd	xmm0, xmmword ptr [rip + .LCPI3_0], 2 # xmm0 = xmm0[0],mem[1]
	pcmpeqd	xmm5, xmm5
	movdqa	xmm1, xmmword ptr [rip + .LCPI3_1] # xmm1 = [0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0]
	movdqa	xmm2, xmmword ptr [rip + .LCPI3_2] # xmm2 = [16,16]
	movdqa	xmm3, xmmword ptr [rip + .LCPI3_3] # xmm3 = [255,255]
	movdqa	xmm4, xmmword ptr [rip + .LCPI3_4] # xmm4 = [4,4]
	mov	rax, rcx
	mov	r12, qword ptr [rsp + 80]       # 8-byte Reload
	.p2align	4
.LBB3_52:                               # =>This Inner Loop Header: Depth=1
	movdqa	xmm6, xmm5
	movdqa	xmm5, xmm1
	psllq	xmm5, 3
	movdqa	xmm7, xmm3
	psllq	xmm7, xmm5
	movapd	xmm8, xmm0
	pshufd	xmm9, xmm5, 238                 # xmm9 = xmm5[2,3,2,3]
	paddq	xmm5, xmm2
	movdqa	xmm0, xmm3
	psllq	xmm0, xmm9
	movsd	xmm0, xmm7                      # xmm0 = xmm7[0],xmm0[1]
	andnpd	xmm0, xmm8
	movdqa	xmm7, xmm3
	psllq	xmm7, xmm5
	pshufd	xmm8, xmm5, 238                 # xmm8 = xmm5[2,3,2,3]
	movdqa	xmm5, xmm3
	psllq	xmm5, xmm8
	movsd	xmm5, xmm7                      # xmm5 = xmm7[0],xmm5[1]
	andnpd	xmm5, xmm6
	paddq	xmm1, xmm4
	add	rax, -4
	jne	.LBB3_52
# %bb.53:
	pand	xmm5, xmm0
	pshufd	xmm0, xmm5, 238                 # xmm0 = xmm5[2,3,2,3]
	pand	xmm0, xmm5
	movq	r11, xmm0
	cmp	r8, rcx
	je	.LBB3_56
.LBB3_54:
	mov	rax, r14
	sub	rax, rcx
	add	rax, -8
	shl	rcx, 3
	.p2align	4
.LBB3_55:                               # =>This Inner Loop Header: Depth=1
	mov	edx, 255
	shl	rdx, cl
	not	rdx
	and	r11, rdx
	add	rcx, 8
	dec	rax
	jne	.LBB3_55
.LBB3_56:
	or	r11, r9
	shl	r8d, 3
	btc	r11, r8
	mov	qword ptr [rsp + 48], r11
.LBB3_82:
	xor	qword ptr [rsp + 56], r15
	xor	qword ptr [rsp + 64], r12
	lea	rcx, [rsp + 40]
	call	P12
	xor	r15, qword ptr [rsp + 64]
	mov	rax, r15
	shr	rax, 56
	mov	rcx, r15
	shr	rcx, 48
	mov	rdx, r15
	shr	rdx, 40
	xor	r12, qword ptr [rsp + 72]
	movq	xmm1, r12
	pshufd	xmm2, xmm1, 68                  # xmm2 = xmm1[0,1,0,1]
	movdqa	xmm0, xmm2
	psrlq	xmm0, 8
	movsd	xmm0, xmm1                      # xmm0 = xmm1[0],xmm0[1]
	movdqa	xmm3, xmm1
	psrlq	xmm3, 16
	movdqa	xmm4, xmm2
	psrlq	xmm4, 24
	movsd	xmm4, xmm3                      # xmm4 = xmm3[0],xmm4[1]
	movdqa	xmm3, xmm1
	psrlq	xmm3, 32
	movdqa	xmm5, xmm2
	psrlq	xmm5, 40
	movsd	xmm5, xmm3                      # xmm5 = xmm3[0],xmm5[1]
	psrlq	xmm1, 48
	psrlq	xmm2, 56
	movsd	xmm2, xmm1                      # xmm2 = xmm1[0],xmm2[1]
	movapd	xmm1, xmmword ptr [rip + .LCPI3_3] # xmm1 = [255,255]
	andpd	xmm2, xmm1
	andpd	xmm5, xmm1
	packuswb	xmm5, xmm2
	andpd	xmm4, xmm1
	andpd	xmm0, xmm1
	packuswb	xmm0, xmm4
	packuswb	xmm0, xmm5
	packuswb	xmm0, xmm0
	movq	xmm2, r15
	pshufd	xmm3, xmm2, 68                  # xmm3 = xmm2[0,1,0,1]
	movdqa	xmm4, xmm2
	psrlq	xmm4, 8
	movdqa	xmm5, xmm3
	psrlq	xmm5, 16
	movsd	xmm5, xmm4                      # xmm5 = xmm4[0],xmm5[1]
	psrlq	xmm2, 24
	psrlq	xmm3, 32
	movsd	xmm3, xmm2                      # xmm3 = xmm2[0],xmm3[1]
	andpd	xmm3, xmm1
	andpd	xmm5, xmm1
	packuswb	xmm5, xmm3
	packuswb	xmm5, xmm5
	packuswb	xmm5, xmm5
	movdqu	xmm1, xmmword ptr [rsi + r14]
	movd	xmm2, r15d
	psllq	xmm5, 8
	movdqa	xmm3, xmmword ptr [rip + .LCPI3_5] # xmm3 = [0,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255]
	pandn	xmm3, xmm2
	por	xmm3, xmm5
	movdqa	xmm2, xmmword ptr [rip + .LCPI3_6] # xmm2 = [255,255,255,255,255,0,255,255,255,255,255,255,255,255,255,255]
	pand	xmm3, xmm2
	movd	xmm4, edx
	psllq	xmm4, 40
	pandn	xmm2, xmm4
	por	xmm2, xmm3
	movdqa	xmm3, xmmword ptr [rip + .LCPI3_7] # xmm3 = [255,255,255,255,255,255,0,255,255,255,255,255,255,255,255,255]
	pand	xmm2, xmm3
	movd	xmm4, ecx
	psllq	xmm4, 48
	pandn	xmm3, xmm4
	por	xmm3, xmm2
	pand	xmm3, xmmword ptr [rip + .LCPI3_8]
	movd	xmm2, eax
	psllq	xmm2, 56
	por	xmm2, xmm3
	punpcklqdq	xmm2, xmm0              # xmm2 = xmm2[0],xmm0[0]
	pxor	xmm2, xmm1
	pshufd	xmm0, xmm2, 238                 # xmm0 = xmm2[2,3,2,3]
	por	xmm0, xmm2
	pshufd	xmm1, xmm0, 85                  # xmm1 = xmm0[1,1,1,1]
	por	xmm1, xmm0
	movdqa	xmm0, xmm1
	psrld	xmm0, 16
	por	xmm0, xmm1
	movdqa	xmm1, xmm0
	psrlw	xmm1, 8
	por	xmm1, xmm0
	movd	eax, xmm1
	movzx	ecx, al
	dec	ecx
	xor	eax, eax
	bt	ecx, 8
	adc	eax, -1
.LBB3_83:
	movaps	xmm6, xmmword ptr [rsp + 96]    # 16-byte Reload
	movaps	xmm7, xmmword ptr [rsp + 112]   # 16-byte Reload
	movaps	xmm8, xmmword ptr [rsp + 128]   # 16-byte Reload
	movaps	xmm9, xmmword ptr [rsp + 144]   # 16-byte Reload
	.seh_startepilogue
	add	rsp, 168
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
