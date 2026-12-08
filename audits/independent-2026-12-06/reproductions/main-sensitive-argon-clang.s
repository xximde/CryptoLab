	.def	@feat.00;
	.scl	3;
	.type	0;
	.endef
	.globl	@feat.00
@feat.00 = 0
	.intel_syntax noprefix
	.file	"ref.c"
	.def	cf_argon2_fill_segment;
	.scl	2;
	.type	32;
	.endef
	.text
	.globl	cf_argon2_fill_segment          # -- Begin function cf_argon2_fill_segment
	.p2align	4
cf_argon2_fill_segment:                 # @cf_argon2_fill_segment
.seh_proc cf_argon2_fill_segment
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
	sub	rsp, 3128
	.seh_stackalloc 3128
	.seh_endprologue
	test	rcx, rcx
	je	.LBB0_31
# %bb.1:
	mov	rsi, rdx
	mov	rdi, rcx
	mov	eax, dword ptr [rcx + 36]
	cmp	eax, 1
	je	.LBB0_5
# %bb.2:
	cmp	eax, 2
	jne	.LBB0_6
# %bb.3:
	mov	dword ptr [rsp + 44], 0         # 4-byte Folded Spill
	cmp	dword ptr [rsi], 0
	mov	r13d, 0
	jne	.LBB0_12
# %bb.4:
	cmp	byte ptr [rsi + 8], 2
	jae	.LBB0_11
.LBB0_5:
	lea	rcx, [rsp + 1080]
	xor	edx, edx
	call	cf_argon2_init_block_value
	lea	rcx, [rsp + 56]
	xor	edx, edx
	call	cf_argon2_init_block_value
	mov	eax, dword ptr [rsi]
	mov	qword ptr [rsp + 56], rax
	mov	ecx, dword ptr [rsi + 4]
	mov	qword ptr [rsp + 64], rcx
	movzx	ecx, byte ptr [rsi + 8]
	mov	qword ptr [rsp + 72], rcx
	mov	ecx, dword ptr [rdi + 16]
	mov	qword ptr [rsp + 80], rcx
	mov	ecx, dword ptr [rdi + 12]
	mov	qword ptr [rsp + 88], rcx
	mov	ecx, dword ptr [rdi + 36]
	mov	qword ptr [rsp + 96], rcx
	mov	cl, 1
	mov	dword ptr [rsp + 44], ecx       # 4-byte Spill
	jmp	.LBB0_7
.LBB0_6:
	mov	eax, dword ptr [rsi]
	mov	dword ptr [rsp + 44], 0         # 4-byte Folded Spill
.LBB0_7:
	xor	r13d, r13d
	test	eax, eax
	jne	.LBB0_12
# %bb.8:
	xor	r13d, r13d
	cmp	byte ptr [rsi + 8], 0
	sete	al
	mov	ecx, dword ptr [rsp + 44]       # 4-byte Reload
                                        # kill: def $cl killed $cl killed $ecx
	and	cl, al
	cmp	cl, 1
	jne	.LBB0_10
# %bb.9:
	inc	qword ptr [rsp + 104]
	lea	rbx, [rsp + 1080]
	lea	rdx, [rsp + 56]
	lea	r14, [rsp + 2104]
	mov	rcx, rbx
	mov	r8, r14
	xor	r9d, r9d
	call	fill_block
	mov	rcx, rbx
	mov	rdx, r14
	mov	r8, r14
	xor	r9d, r9d
	call	fill_block
	mov	r13d, 2
	mov	al, 1
	mov	dword ptr [rsp + 44], eax       # 4-byte Spill
	jmp	.LBB0_12
.LBB0_10:
	mov	r13b, al
	add	r13d, r13d
	jmp	.LBB0_12
.LBB0_11:
	xor	r13d, r13d
	cmp	byte ptr [rsi + 8], 0
	sete	r13b
	add	r13d, r13d
	mov	dword ptr [rsp + 44], 0         # 4-byte Folded Spill
.LBB0_12:
	mov	eax, dword ptr [rdi + 20]
	cmp	r13d, eax
	jae	.LBB0_31
# %bb.13:
	mov	rdx, rax
	mov	r8d, dword ptr [rdi + 24]
	mov	eax, dword ptr [rsi + 4]
	imul	eax, r8d
	movzx	ecx, byte ptr [rsi + 8]
	imul	edx, ecx
	add	edx, eax
	mov	qword ptr [rsp + 48], rdx       # 8-byte Spill
	lea	ecx, [rdx + r13]
	xor	ebx, ebx
	mov	eax, ecx
	xor	edx, edx
	div	r8d
	dec	r8d
	neg	edx
	sbb	ebx, ebx
	or	ebx, r8d
	add	ebx, ecx
	jmp	.LBB0_17
	.p2align	4
.LBB0_14:                               #   in Loop: Header=BB0_17 Depth=1
	shl	r15, 10
	add	rcx, r15
.LBB0_15:                               #   in Loop: Header=BB0_17 Depth=1
	xor	r9d, r9d
.LBB0_16:                               #   in Loop: Header=BB0_17 Depth=1
	call	fill_block
	inc	r13d
	inc	ebx
	cmp	r13d, dword ptr [rdi + 20]
	jae	.LBB0_31
.LBB0_17:                               # =>This Inner Loop Header: Depth=1
	mov	rax, qword ptr [rsp + 48]       # 8-byte Reload
	lea	ebp, [rax + r13]
	mov	eax, ebp
	xor	edx, edx
	div	dword ptr [rdi + 24]
	cmp	edx, 1
	jne	.LBB0_19
# %bb.18:                               #   in Loop: Header=BB0_17 Depth=1
	mov	rax, qword ptr [rsp + 48]       # 8-byte Reload
	lea	ebx, [rax + r13]
	dec	ebx
.LBB0_19:                               #   in Loop: Header=BB0_17 Depth=1
	mov	r15d, ebx
	cmp	byte ptr [rsp + 44], 0          # 1-byte Folded Reload
	je	.LBB0_23
# %bb.20:                               #   in Loop: Header=BB0_17 Depth=1
	mov	r12d, r13d
	and	r12d, 127
	jne	.LBB0_22
# %bb.21:                               #   in Loop: Header=BB0_17 Depth=1
	inc	qword ptr [rsp + 104]
	lea	rcx, [rsp + 1080]
	lea	rdx, [rsp + 56]
	lea	r14, [rsp + 2104]
	mov	r8, r14
	xor	r9d, r9d
	call	fill_block
	lea	rcx, [rsp + 1080]
	mov	rdx, r14
	mov	r8, r14
	xor	r9d, r9d
	call	fill_block
.LBB0_22:                               #   in Loop: Header=BB0_17 Depth=1
	mov	eax, r12d
	lea	rax, [rsp + 8*rax]
	add	rax, 2104
	jmp	.LBB0_24
	.p2align	4
.LBB0_23:                               #   in Loop: Header=BB0_17 Depth=1
	mov	rax, r15
	shl	rax, 10
	add	rax, qword ptr [rdi]
.LBB0_24:                               #   in Loop: Header=BB0_17 Depth=1
	mov	r8, qword ptr [rax]
	mov	rax, r8
	shr	rax, 32
                                        # kill: def $eax killed $eax killed $rax
	xor	edx, edx
	div	dword ptr [rdi + 28]
	cmp	dword ptr [rsi], 0
	je	.LBB0_26
# %bb.25:                               #   in Loop: Header=BB0_17 Depth=1
	mov	eax, dword ptr [rsi + 4]
	jmp	.LBB0_27
	.p2align	4
.LBB0_26:                               #   in Loop: Header=BB0_17 Depth=1
	cmp	byte ptr [rsi + 8], 0
	mov	eax, dword ptr [rsi + 4]
	cmove	edx, eax
.LBB0_27:                               #   in Loop: Header=BB0_17 Depth=1
	mov	r12d, edx
	mov	dword ptr [rsi + 12], r13d
	xor	r9d, r9d
	cmp	edx, eax
	sete	r9b
	mov	rcx, rdi
	mov	rdx, rsi
                                        # kill: def $r8d killed $r8d killed $r8
	call	cf_argon2_index_alpha
	mov	edx, eax
	mov	rcx, qword ptr [rdi]
	mov	eax, dword ptr [rdi + 24]
	imul	rax, r12
	shl	rax, 10
	add	rax, rcx
	shl	rdx, 10
	add	rdx, rax
	mov	r8d, ebp
	shl	r8, 10
	add	r8, rcx
	cmp	dword ptr [rdi + 8], 16
	je	.LBB0_14
# %bb.28:                               #   in Loop: Header=BB0_17 Depth=1
	shl	r15, 10
	add	rcx, r15
	cmp	dword ptr [rsi], 0
	je	.LBB0_15
# %bb.29:                               #   in Loop: Header=BB0_17 Depth=1
	mov	r9d, 1
	jmp	.LBB0_16
.LBB0_31:
	.seh_startepilogue
	add	rsp, 3128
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
	.def	fill_block;
	.scl	3;
	.type	32;
	.endef
	.p2align	4                               # -- Begin function fill_block
fill_block:                             # @fill_block
.seh_proc fill_block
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
	sub	rsp, 2136
	.seh_stackalloc 2136
	.seh_endprologue
	mov	edi, r9d
	mov	rsi, r8
	mov	rbx, rcx
	lea	r14, [rsp + 88]
	mov	rcx, r14
	call	cf_argon2_copy_block
	mov	rcx, r14
	mov	rdx, rbx
	call	cf_argon2_xor_block
	lea	rcx, [rsp + 1112]
	mov	rdx, r14
	call	cf_argon2_copy_block
	test	edi, edi
	je	.LBB1_2
# %bb.1:
	lea	rcx, [rsp + 1112]
	mov	rdx, rsi
	call	cf_argon2_xor_block
.LBB1_2:
	mov	qword ptr [rsp + 80], rsi       # 8-byte Spill
	mov	r11d, 120
	movabs	rdx, 8589934590
	.p2align	4
.LBB1_3:                                # =>This Inner Loop Header: Depth=1
	mov	r8, qword ptr [rsp + r11]
	mov	eax, r8d
	mov	r12, qword ptr [rsp + r11 - 32]
	lea	rcx, [r8 + r12]
	mov	r9, r8
	add	r12, r12
	and	r12, rdx
	imul	r12, rax
	add	r12, rcx
	mov	rsi, qword ptr [rsp + r11 + 64]
	xor	rsi, r12
	rol	rsi, 32
	mov	r10, qword ptr [rsp + r11 - 24]
	mov	r8, qword ptr [rsp + r11 + 32]
	mov	eax, esi
	lea	rcx, [rsi + r8]
	add	r8, r8
	and	r8, rdx
	imul	r8, rax
	add	r8, rcx
	xor	r9, r8
	rol	r9, 40
	mov	eax, r9d
	mov	qword ptr [rsp + 72], r9        # 8-byte Spill
	lea	rcx, [r9 + r12]
	add	r12, r12
	and	r12, rdx
	imul	r12, rax
	add	r12, rcx
	xor	rsi, r12
	rol	rsi, 48
	mov	qword ptr [rsp + 48], rsi       # 8-byte Spill
	mov	ecx, esi
	lea	rax, [rsi + r8]
	add	r8, r8
	and	r8, rdx
	imul	r8, rcx
	mov	r13, qword ptr [rsp + r11 + 8]
	mov	ecx, r13d
	lea	rdx, [r10 + r13]
	add	r10, r10
	movabs	r9, 8589934590
	and	r10, r9
	imul	r10, rcx
	add	r10, rdx
	mov	rsi, qword ptr [rsp + r11 + 72]
	xor	rsi, r10
	rol	rsi, 32
	add	r8, rax
	mov	r9, qword ptr [rsp + r11 + 40]
	mov	eax, esi
	lea	rcx, [rsi + r9]
	add	r9, r9
	movabs	rdx, 8589934590
	and	r9, rdx
	imul	r9, rax
	add	r9, rcx
	xor	r13, r9
	rol	r13, 40
	mov	eax, r13d
	lea	rcx, [r10 + r13]
	add	r10, r10
	and	r10, rdx
	imul	r10, rax
	add	r10, rcx
	xor	rsi, r10
	rol	rsi, 48
	mov	qword ptr [rsp + 56], rsi       # 8-byte Spill
	mov	eax, esi
	lea	rcx, [rsi + r9]
	add	r9, r9
	and	r9, rdx
	mov	r15, qword ptr [rsp + r11 - 16]
	mov	rsi, qword ptr [rsp + r11 + 16]
	mov	edx, esi
	lea	r14, [rsi + r15]
	add	r15, r15
	movabs	rdi, 8589934590
	and	r15, rdi
	imul	r15, rdx
	add	r15, r14
	mov	rbx, qword ptr [rsp + r11 + 80]
	xor	rbx, r15
	rol	rbx, 32
	imul	r9, rax
	mov	rax, qword ptr [rsp + r11 + 48]
	mov	edx, ebx
	lea	r14, [rbx + rax]
	add	rax, rax
	and	rax, rdi
	imul	rax, rdx
	add	rax, r14
	xor	rsi, rax
	rol	rsi, 40
	mov	edx, esi
	lea	r14, [rsi + r15]
	add	r15, r15
	and	r15, rdi
	imul	r15, rdx
	add	r15, r14
	xor	rbx, r15
	rol	rbx, 48
	mov	qword ptr [rsp + 64], rbx       # 8-byte Spill
	add	r9, rcx
	mov	ecx, ebx
	lea	rdx, [rbx + rax]
	mov	qword ptr [rsp + 40], rdx       # 8-byte Spill
	add	rax, rax
	movabs	rdx, 8589934590
	and	rax, rdx
	imul	rax, rcx
	mov	r14, qword ptr [rsp + r11 - 8]
	mov	rbp, qword ptr [rsp + r11 + 24]
	lea	rcx, [r14 + rbp]
	add	r14, r14
	and	r14, rdx
	mov	edx, ebp
	imul	r14, rdx
	add	r14, rcx
	mov	rdx, qword ptr [rsp + r11 + 88]
	xor	rdx, r14
	rol	rdx, 32
	mov	rcx, qword ptr [rsp + r11 + 56]
	lea	rdi, [rdx + rcx]
	add	rcx, rcx
	movabs	rbx, 8589934590
	and	rcx, rbx
	mov	ebx, edx
	imul	rcx, rbx
	add	rcx, rdi
	xor	rbp, rcx
	rol	rbp, 40
	add	rax, qword ptr [rsp + 40]       # 8-byte Folded Reload
	lea	rdi, [r14 + rbp]
	add	r14, r14
	movabs	rbx, 8589934590
	and	r14, rbx
	mov	ebx, ebp
	imul	r14, rbx
	add	r14, rdi
	xor	rdx, r14
	rol	rdx, 48
	lea	rdi, [rdx + rcx]
	add	rcx, rcx
	movabs	rbx, 8589934590
	and	rcx, rbx
	mov	ebx, edx
	imul	rcx, rbx
	add	rcx, rdi
	xor	r13, r9
	rol	r13
	lea	rdi, [r12 + r13]
	add	r12, r12
	movabs	rbx, 8589934590
	and	r12, rbx
	mov	ebx, r13d
	imul	r12, rbx
	add	r12, rdi
	xor	rdx, r12
	rol	rdx, 32
	xor	rsi, rax
	lea	rdi, [rdx + rax]
	add	rax, rax
	movabs	rbx, 8589934590
	and	rax, rbx
	mov	ebx, edx
	imul	rax, rbx
	add	rax, rdi
	xor	r13, rax
	rol	r13, 40
	lea	rdi, [r12 + r13]
	add	r12, r12
	movabs	rbx, 8589934590
	and	r12, rbx
	mov	ebx, r13d
	imul	r12, rbx
	add	r12, rdi
	mov	qword ptr [rsp + r11 - 32], r12
	xor	r12, rdx
	rol	r12, 48
	mov	qword ptr [rsp + r11 + 88], r12
	mov	edx, r12d
	add	r12, rax
	add	rax, rax
	movabs	rdi, 8589934590
	and	rax, rdi
	imul	rax, rdx
	rol	rsi
	add	rax, r12
	lea	rdx, [rsi + r10]
	add	r10, r10
	and	r10, rdi
	mov	edi, esi
	imul	r10, rdi
	xor	rbp, rcx
	mov	qword ptr [rsp + r11 + 48], rax
	add	r10, rdx
	mov	rbx, qword ptr [rsp + 48]       # 8-byte Reload
	xor	rbx, r10
	rol	rbx, 32
	xor	rax, r13
	mov	edx, ebx
	lea	rdi, [rcx + rbx]
	mov	r12, rbx
	add	rcx, rcx
	movabs	rbx, 8589934590
	and	rcx, rbx
	imul	rcx, rdx
	rol	rax
	add	rcx, rdi
	xor	rsi, rcx
	rol	rsi, 40
	mov	qword ptr [rsp + r11 + 8], rax
	mov	eax, esi
	lea	rdx, [rsi + r10]
	add	r10, r10
	movabs	rdi, 8589934590
	and	r10, rdi
	imul	r10, rax
	add	r10, rdx
	movabs	rdx, 8589934590
	mov	qword ptr [rsp + r11 - 24], r10
	xor	r10, r12
	rol	r10, 48
	mov	qword ptr [rsp + r11 + 64], r10
	mov	eax, r10d
	add	r10, rcx
	add	rcx, rcx
	and	rcx, rdx
	imul	rcx, rax
	add	rcx, r10
	rol	rbp
	mov	qword ptr [rsp + r11 + 56], rcx
	xor	rcx, rsi
	rol	rcx
	mov	r10, qword ptr [rsp + 72]       # 8-byte Reload
	xor	r10, r8
	mov	qword ptr [rsp + r11 + 16], rcx
	mov	eax, ebp
	lea	rcx, [r15 + rbp]
	add	r15, r15
	and	r15, rdx
	imul	r15, rax
	add	r15, rcx
	mov	rsi, qword ptr [rsp + 56]       # 8-byte Reload
	xor	rsi, r15
	rol	rsi, 32
	mov	eax, esi
	lea	rcx, [rsi + r8]
	add	r8, r8
	and	r8, rdx
	imul	r8, rax
	add	r8, rcx
	xor	rbp, r8
	rol	rbp, 40
	mov	eax, ebp
	lea	rcx, [r15 + rbp]
	add	r15, r15
	and	r15, rdx
	imul	r15, rax
	add	r15, rcx
	mov	qword ptr [rsp + r11 - 16], r15
	xor	r15, rsi
	rol	r15, 48
	mov	qword ptr [rsp + r11 + 72], r15
	mov	eax, r15d
	add	r15, r8
	add	r8, r8
	and	r8, rdx
	imul	r8, rax
	rol	r10
	add	r8, r15
	mov	qword ptr [rsp + r11 + 32], r8
	xor	r8, rbp
	mov	eax, r10d
	lea	rcx, [r14 + r10]
	add	r14, r14
	and	r14, rdx
	imul	r14, rax
	rol	r8
	add	r14, rcx
	mov	rsi, qword ptr [rsp + 64]       # 8-byte Reload
	xor	rsi, r14
	rol	rsi, 32
	mov	qword ptr [rsp + r11 + 24], r8
	mov	eax, esi
	lea	rcx, [rsi + r9]
	add	r9, r9
	and	r9, rdx
	imul	r9, rax
	add	r9, rcx
	xor	r10, r9
	rol	r10, 40
	mov	eax, r10d
	lea	rcx, [r10 + r14]
	add	r14, r14
	and	r14, rdx
	imul	r14, rax
	add	r14, rcx
	mov	qword ptr [rsp + r11 - 8], r14
	xor	r14, rsi
	rol	r14, 48
	mov	qword ptr [rsp + r11 + 80], r14
	mov	eax, r14d
	add	r14, r9
	add	r9, r9
	and	r9, rdx
	imul	r9, rax
	add	r9, r14
	mov	qword ptr [rsp + r11 + 40], r9
	xor	r9, r10
	rol	r9
	mov	qword ptr [rsp + r11], r9
	sub	r11, -128
	cmp	r11, 1144
	jne	.LBB1_3
# %bb.4:
	mov	r11d, 904
	.p2align	4
.LBB1_5:                                # =>This Inner Loop Header: Depth=1
	mov	r8, qword ptr [rsp + r11 - 560]
	mov	eax, r8d
	mov	r12, qword ptr [rsp + r11 - 816]
	lea	rcx, [r8 + r12]
	mov	r9, r8
	add	r12, r12
	and	r12, rdx
	imul	r12, rax
	add	r12, rcx
	mov	rsi, qword ptr [rsp + r11 - 48]
	xor	rsi, r12
	rol	rsi, 32
	mov	r10, qword ptr [rsp + r11 - 808]
	mov	r8, qword ptr [rsp + r11 - 304]
	mov	eax, esi
	lea	rcx, [rsi + r8]
	add	r8, r8
	and	r8, rdx
	imul	r8, rax
	add	r8, rcx
	xor	r9, r8
	rol	r9, 40
	mov	eax, r9d
	mov	qword ptr [rsp + 72], r9        # 8-byte Spill
	lea	rcx, [r9 + r12]
	add	r12, r12
	and	r12, rdx
	imul	r12, rax
	add	r12, rcx
	xor	rsi, r12
	rol	rsi, 48
	mov	qword ptr [rsp + 48], rsi       # 8-byte Spill
	mov	ecx, esi
	lea	rax, [rsi + r8]
	add	r8, r8
	and	r8, rdx
	imul	r8, rcx
	mov	r13, qword ptr [rsp + r11 - 552]
	mov	ecx, r13d
	lea	rdx, [r10 + r13]
	add	r10, r10
	movabs	r9, 8589934590
	and	r10, r9
	imul	r10, rcx
	add	r10, rdx
	mov	rsi, qword ptr [rsp + r11 - 40]
	xor	rsi, r10
	rol	rsi, 32
	add	r8, rax
	mov	r9, qword ptr [rsp + r11 - 296]
	mov	eax, esi
	lea	rcx, [rsi + r9]
	add	r9, r9
	movabs	rdx, 8589934590
	and	r9, rdx
	imul	r9, rax
	add	r9, rcx
	xor	r13, r9
	rol	r13, 40
	mov	eax, r13d
	lea	rcx, [r10 + r13]
	add	r10, r10
	and	r10, rdx
	imul	r10, rax
	add	r10, rcx
	xor	rsi, r10
	rol	rsi, 48
	mov	qword ptr [rsp + 56], rsi       # 8-byte Spill
	mov	eax, esi
	lea	rcx, [rsi + r9]
	add	r9, r9
	and	r9, rdx
	mov	r15, qword ptr [rsp + r11 - 688]
	mov	rsi, qword ptr [rsp + r11 - 432]
	mov	edx, esi
	lea	r14, [rsi + r15]
	add	r15, r15
	movabs	rdi, 8589934590
	and	r15, rdi
	imul	r15, rdx
	add	r15, r14
	mov	rbx, qword ptr [rsp + r11 + 80]
	xor	rbx, r15
	rol	rbx, 32
	imul	r9, rax
	mov	rax, qword ptr [rsp + r11 - 176]
	mov	edx, ebx
	lea	r14, [rbx + rax]
	add	rax, rax
	and	rax, rdi
	imul	rax, rdx
	add	rax, r14
	xor	rsi, rax
	rol	rsi, 40
	mov	edx, esi
	lea	r14, [rsi + r15]
	add	r15, r15
	and	r15, rdi
	imul	r15, rdx
	add	r15, r14
	xor	rbx, r15
	rol	rbx, 48
	mov	qword ptr [rsp + 64], rbx       # 8-byte Spill
	add	r9, rcx
	mov	ecx, ebx
	lea	rdx, [rbx + rax]
	mov	qword ptr [rsp + 40], rdx       # 8-byte Spill
	add	rax, rax
	movabs	rdx, 8589934590
	and	rax, rdx
	imul	rax, rcx
	mov	r14, qword ptr [rsp + r11 - 680]
	mov	rbp, qword ptr [rsp + r11 - 424]
	lea	rcx, [r14 + rbp]
	add	r14, r14
	and	r14, rdx
	mov	edx, ebp
	imul	r14, rdx
	add	r14, rcx
	mov	rdx, qword ptr [rsp + r11 + 88]
	xor	rdx, r14
	rol	rdx, 32
	mov	rcx, qword ptr [rsp + r11 - 168]
	lea	rdi, [rdx + rcx]
	add	rcx, rcx
	movabs	rbx, 8589934590
	and	rcx, rbx
	mov	ebx, edx
	imul	rcx, rbx
	add	rcx, rdi
	xor	rbp, rcx
	rol	rbp, 40
	add	rax, qword ptr [rsp + 40]       # 8-byte Folded Reload
	lea	rdi, [r14 + rbp]
	add	r14, r14
	movabs	rbx, 8589934590
	and	r14, rbx
	mov	ebx, ebp
	imul	r14, rbx
	add	r14, rdi
	xor	rdx, r14
	rol	rdx, 48
	lea	rdi, [rdx + rcx]
	add	rcx, rcx
	movabs	rbx, 8589934590
	and	rcx, rbx
	mov	ebx, edx
	imul	rcx, rbx
	add	rcx, rdi
	xor	r13, r9
	rol	r13
	lea	rdi, [r12 + r13]
	add	r12, r12
	movabs	rbx, 8589934590
	and	r12, rbx
	mov	ebx, r13d
	imul	r12, rbx
	add	r12, rdi
	xor	rdx, r12
	rol	rdx, 32
	xor	rsi, rax
	lea	rdi, [rdx + rax]
	add	rax, rax
	movabs	rbx, 8589934590
	and	rax, rbx
	mov	ebx, edx
	imul	rax, rbx
	add	rax, rdi
	xor	r13, rax
	rol	r13, 40
	lea	rdi, [r12 + r13]
	add	r12, r12
	movabs	rbx, 8589934590
	and	r12, rbx
	mov	ebx, r13d
	imul	r12, rbx
	add	r12, rdi
	mov	qword ptr [rsp + r11 - 816], r12
	xor	r12, rdx
	rol	r12, 48
	mov	qword ptr [rsp + r11 + 88], r12
	mov	edx, r12d
	add	r12, rax
	add	rax, rax
	movabs	rdi, 8589934590
	and	rax, rdi
	imul	rax, rdx
	rol	rsi
	add	rax, r12
	lea	rdx, [rsi + r10]
	add	r10, r10
	and	r10, rdi
	mov	edi, esi
	imul	r10, rdi
	xor	rbp, rcx
	mov	qword ptr [rsp + r11 - 176], rax
	add	r10, rdx
	mov	rbx, qword ptr [rsp + 48]       # 8-byte Reload
	xor	rbx, r10
	rol	rbx, 32
	xor	rax, r13
	mov	edx, ebx
	lea	rdi, [rcx + rbx]
	mov	r12, rbx
	add	rcx, rcx
	movabs	rbx, 8589934590
	and	rcx, rbx
	imul	rcx, rdx
	rol	rax
	add	rcx, rdi
	xor	rsi, rcx
	rol	rsi, 40
	mov	qword ptr [rsp + r11 - 552], rax
	mov	eax, esi
	lea	rdx, [rsi + r10]
	add	r10, r10
	movabs	rdi, 8589934590
	and	r10, rdi
	imul	r10, rax
	add	r10, rdx
	movabs	rdx, 8589934590
	mov	qword ptr [rsp + r11 - 808], r10
	xor	r10, r12
	rol	r10, 48
	mov	qword ptr [rsp + r11 - 48], r10
	mov	eax, r10d
	add	r10, rcx
	add	rcx, rcx
	and	rcx, rdx
	imul	rcx, rax
	add	rcx, r10
	rol	rbp
	mov	qword ptr [rsp + r11 - 168], rcx
	xor	rcx, rsi
	rol	rcx
	mov	r10, qword ptr [rsp + 72]       # 8-byte Reload
	xor	r10, r8
	mov	qword ptr [rsp + r11 - 432], rcx
	mov	eax, ebp
	lea	rcx, [r15 + rbp]
	add	r15, r15
	and	r15, rdx
	imul	r15, rax
	add	r15, rcx
	mov	rsi, qword ptr [rsp + 56]       # 8-byte Reload
	xor	rsi, r15
	rol	rsi, 32
	mov	eax, esi
	lea	rcx, [rsi + r8]
	add	r8, r8
	and	r8, rdx
	imul	r8, rax
	add	r8, rcx
	xor	rbp, r8
	rol	rbp, 40
	mov	eax, ebp
	lea	rcx, [r15 + rbp]
	add	r15, r15
	and	r15, rdx
	imul	r15, rax
	add	r15, rcx
	mov	qword ptr [rsp + r11 - 688], r15
	xor	r15, rsi
	rol	r15, 48
	mov	qword ptr [rsp + r11 - 40], r15
	mov	eax, r15d
	add	r15, r8
	add	r8, r8
	and	r8, rdx
	imul	r8, rax
	rol	r10
	add	r8, r15
	mov	qword ptr [rsp + r11 - 304], r8
	xor	r8, rbp
	mov	eax, r10d
	lea	rcx, [r14 + r10]
	add	r14, r14
	and	r14, rdx
	imul	r14, rax
	rol	r8
	add	r14, rcx
	mov	rsi, qword ptr [rsp + 64]       # 8-byte Reload
	xor	rsi, r14
	rol	rsi, 32
	mov	qword ptr [rsp + r11 - 424], r8
	mov	eax, esi
	lea	rcx, [rsi + r9]
	add	r9, r9
	and	r9, rdx
	imul	r9, rax
	add	r9, rcx
	xor	r10, r9
	rol	r10, 40
	mov	eax, r10d
	lea	rcx, [r10 + r14]
	add	r14, r14
	and	r14, rdx
	imul	r14, rax
	add	r14, rcx
	mov	qword ptr [rsp + r11 - 680], r14
	xor	r14, rsi
	rol	r14, 48
	mov	qword ptr [rsp + r11 + 80], r14
	mov	eax, r14d
	add	r14, r9
	add	r9, r9
	and	r9, rdx
	imul	r9, rax
	add	r9, r14
	mov	qword ptr [rsp + r11 - 296], r9
	xor	r9, r10
	rol	r9
	mov	qword ptr [rsp + r11 - 560], r9
	add	r11, 16
	cmp	r11, 1032
	jne	.LBB1_5
# %bb.6:
	lea	rdx, [rsp + 1112]
	mov	rsi, qword ptr [rsp + 80]       # 8-byte Reload
	mov	rcx, rsi
	call	cf_argon2_copy_block
	lea	rdx, [rsp + 88]
	mov	rcx, rsi
	call	cf_argon2_xor_block
	nop
	.seh_startepilogue
	add	rsp, 2136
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
