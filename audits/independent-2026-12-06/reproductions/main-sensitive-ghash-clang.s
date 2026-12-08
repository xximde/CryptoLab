	.def	@feat.00;
	.scl	3;
	.type	0;
	.endef
	.globl	@feat.00
@feat.00 = 0
	.intel_syntax noprefix
	.file	"ghash_ctmul.c"
	.def	br_ghash_ctmul;
	.scl	2;
	.type	32;
	.endef
	.text
	.globl	br_ghash_ctmul                  # -- Begin function br_ghash_ctmul
	.p2align	4
br_ghash_ctmul:                         # @br_ghash_ctmul
.seh_proc br_ghash_ctmul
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
	sub	rsp, 216
	.seh_stackalloc 216
	.seh_endprologue
	mov	qword ptr [rsp + 128], r8       # 8-byte Spill
	mov	ebx, dword ptr [rcx]
	mov	r12d, dword ptr [rcx + 4]
	bswap	ebx
	bswap	r12d
	mov	r14d, dword ptr [rcx + 8]
	bswap	r14d
	mov	qword ptr [rsp + 184], rcx      # 8-byte Spill
	mov	ebp, dword ptr [rcx + 12]
	bswap	ebp
	test	r9, r9
	je	.LBB0_8
# %bb.1:
	mov	r15, r9
	mov	eax, dword ptr [rdx]
	mov	ecx, dword ptr [rdx + 4]
	bswap	eax
	bswap	ecx
	mov	r8d, dword ptr [rdx + 8]
	bswap	r8d
	mov	edx, dword ptr [rdx + 12]
	bswap	edx
	mov	r9d, edx
	xor	r9d, r8d
	mov	dword ptr [rsp + 156], r9d      # 4-byte Spill
	mov	r9d, ecx
	xor	r9d, eax
	mov	dword ptr [rsp + 152], r9d      # 4-byte Spill
	mov	dword ptr [rsp + 160], edx      # 4-byte Spill
	mov	dword ptr [rsp + 168], ecx      # 4-byte Spill
	xor	edx, ecx
	mov	dword ptr [rsp + 164], r8d      # 4-byte Spill
	mov	dword ptr [rsp + 172], eax      # 4-byte Spill
	xor	r8d, eax
	mov	dword ptr [rsp + 148], edx      # 4-byte Spill
	mov	dword ptr [rsp + 144], r8d      # 4-byte Spill
	xor	edx, r8d
	mov	dword ptr [rsp + 140], edx      # 4-byte Spill
	.p2align	4
.LBB0_2:                                # =>This Loop Header: Depth=1
                                        #     Child Loop BB0_6 Depth 2
	cmp	r15, 16
	jb	.LBB0_4
# %bb.3:                                #   in Loop: Header=BB0_2 Depth=1
	mov	rax, qword ptr [rsp + 128]      # 8-byte Reload
	mov	rsi, rax
	lea	rdi, [rax + 16]
	add	r15, -16
	mov	qword ptr [rsp + 176], r15      # 8-byte Spill
	mov	qword ptr [rsp + 128], rdi      # 8-byte Spill
	jmp	.LBB0_5
	.p2align	4
.LBB0_4:                                #   in Loop: Header=BB0_2 Depth=1
	lea	rsi, [rsp + 192]
	mov	rcx, rsi
	mov	rdx, qword ptr [rsp + 128]      # 8-byte Reload
	mov	r8, r15
	call	memcpy
	lea	rcx, [rsp + r15]
	add	rcx, 192
	mov	r8d, 16
	sub	r8, r15
	xor	edx, edx
	call	memset
	mov	qword ptr [rsp + 176], 0        # 8-byte Folded Spill
.LBB0_5:                                #   in Loop: Header=BB0_2 Depth=1
	mov	ecx, dword ptr [rsi]
	bswap	ecx
	xor	ecx, ebx
	mov	edx, dword ptr [rsi + 4]
	bswap	edx
	xor	edx, r12d
	mov	eax, dword ptr [rsi + 8]
	bswap	eax
	xor	eax, r14d
	mov	r8d, dword ptr [rsi + 12]
	bswap	r8d
	xor	r8d, ebp
	mov	dword ptr [rsp + 80], r8d
	mov	dword ptr [rsp + 84], eax
	mov	r9d, r8d
	xor	r9d, eax
	mov	dword ptr [rsp + 88], r9d
	mov	dword ptr [rsp + 92], edx
	mov	dword ptr [rsp + 96], ecx
	xor	r8d, edx
	xor	edx, ecx
	mov	dword ptr [rsp + 100], edx
	xor	eax, ecx
	mov	dword ptr [rsp + 104], r8d
	mov	dword ptr [rsp + 108], eax
	xor	eax, r8d
	mov	ecx, dword ptr [rsp + 160]      # 4-byte Reload
	mov	dword ptr [rsp + 32], ecx
	mov	ecx, dword ptr [rsp + 164]      # 4-byte Reload
	mov	dword ptr [rsp + 36], ecx
	mov	ecx, dword ptr [rsp + 156]      # 4-byte Reload
	mov	dword ptr [rsp + 40], ecx
	mov	ecx, dword ptr [rsp + 168]      # 4-byte Reload
	mov	dword ptr [rsp + 44], ecx
	mov	ecx, dword ptr [rsp + 172]      # 4-byte Reload
	mov	dword ptr [rsp + 48], ecx
	mov	ecx, dword ptr [rsp + 152]      # 4-byte Reload
	mov	dword ptr [rsp + 52], ecx
	mov	ecx, dword ptr [rsp + 148]      # 4-byte Reload
	mov	dword ptr [rsp + 56], ecx
	mov	ecx, dword ptr [rsp + 144]      # 4-byte Reload
	mov	dword ptr [rsp + 60], ecx
	mov	dword ptr [rsp + 112], eax
	mov	eax, dword ptr [rsp + 140]      # 4-byte Reload
	mov	dword ptr [rsp + 64], eax
	xor	eax, eax
	movabs	r14, 4919131752989213764
	movabs	rsi, 614891469123651720
	.p2align	4
.LBB0_6:                                #   Parent Loop BB0_2 Depth=1
                                        # =>  This Inner Loop Header: Depth=2
	mov	ecx, dword ptr [rsp + 4*rax + 32]
	mov	ebp, dword ptr [rsp + 4*rax + 80]
	mov	r9d, ecx
	and	r9d, 286331153
	mov	r11d, ecx
	and	r11d, 572662306
	mov	r10d, ecx
	and	r10d, 1145324612
	and	ecx, -2004318072
	mov	edx, ebp
	and	edx, 286331153
	mov	r15d, ebp
	and	r15d, 572662306
	mov	r13d, ebp
	and	r13d, 1145324612
	and	ebp, -2004318072
	mov	rdi, rdx
	imul	rdi, r9
	mov	rbx, rbp
	imul	rbx, r11
	xor	rbx, rdi
	mov	rdi, r13
	imul	rdi, r10
	mov	r12, r15
	imul	r12, rcx
	xor	r12, rdi
	xor	r12, rbx
	movabs	r8, 1229782938247303441
	and	r12, r8
	mov	rdi, r15
	imul	rdi, r9
	mov	rbx, rdx
	imul	rbx, r11
	xor	rbx, rdi
	mov	rdi, rbp
	imul	rdi, r10
	mov	r8, r13
	imul	r8, rcx
	xor	r8, rdi
	xor	r8, rbx
	movabs	rdi, 2459565876494606882
	and	r8, rdi
	or	r8, r12
	mov	rdi, r13
	imul	rdi, r9
	mov	rbx, r15
	imul	rbx, r11
	xor	rbx, rdi
	mov	rdi, rdx
	imul	rdi, r10
	mov	r12, rbp
	imul	r12, rcx
	xor	r12, rdi
	xor	r12, rbx
	and	r12, r14
	or	r12, r8
	imul	rbp, r9
	imul	r13, r11
	xor	r13, rbp
	imul	r15, r10
	imul	rdx, rcx
	xor	rdx, r15
	xor	rdx, r13
	and	rdx, rsi
	or	rdx, r12
	mov	dword ptr [rsp + 4*rax + 80], edx
	shr	rdx, 32
	mov	dword ptr [rsp + 4*rax + 32], edx
	inc	rax
	cmp	rax, 9
	jne	.LBB0_6
# %bb.7:                                #   in Loop: Header=BB0_2 Depth=1
	mov	eax, dword ptr [rsp + 80]
	mov	r10d, dword ptr [rsp + 84]
	mov	ecx, dword ptr [rsp + 32]
	mov	r8d, dword ptr [rsp + 36]
	mov	edx, dword ptr [rsp + 88]
	xor	edx, ecx
	mov	esi, r10d
	xor	esi, eax
	xor	esi, edx
	xor	ecx, dword ptr [rsp + 40]
	xor	r10d, r8d
	xor	r10d, ecx
	mov	ebx, dword ptr [rsp + 92]
	mov	r9d, dword ptr [rsp + 44]
	mov	edx, dword ptr [rsp + 96]
	mov	ecx, dword ptr [rsp + 100]
	xor	ecx, r9d
	mov	r11d, edx
	xor	r11d, ebx
	xor	r11d, ecx
	mov	ecx, dword ptr [rsp + 48]
	xor	r9d, dword ptr [rsp + 52]
	xor	edx, ecx
	xor	edx, r9d
	mov	edi, dword ptr [rsp + 104]
	mov	r15d, dword ptr [rsp + 56]
	mov	r9d, dword ptr [rsp + 108]
	mov	r13d, dword ptr [rsp + 60]
	mov	r14d, ebx
	xor	r14d, eax
	xor	r14d, edi
	xor	r14d, r10d
	mov	ebp, dword ptr [rsp + 112]
	xor	ebp, r8d
	xor	ebp, r11d
	xor	edi, esi
	xor	edi, ebp
	mov	ebp, edx
	xor	ebp, r15d
	xor	r15d, r9d
	xor	r15d, edi
	xor	ebx, dword ptr [rsp + 64]
	xor	ebx, r10d
	xor	ebx, ebp
	xor	r9d, r13d
	xor	r9d, ebx
	xor	r8d, ecx
	xor	r8d, r13d
	xor	r8d, r11d
	lea	r11d, [rax + rax]
	shld	ecx, edx, 1
	shld	edx, r8d, 1
	shld	r8d, r9d, 1
	shld	r9d, r15d, 1
	shld	r15d, r14d, 1
	shld	r14d, esi, 1
	shld	esi, eax, 1
	mov	r10d, eax
	and	r10d, 2147483647
	mov	edi, r11d
	shr	edi, 2
	xor	edi, r10d
	mov	r10d, r11d
	shr	r10d, 7
	xor	r10d, edi
	xor	r10d, r11d
	xor	r10d, r9d
	mov	r9d, eax
	shl	r9d, 31
	shl	eax, 26
	xor	eax, r9d
	xor	eax, r15d
	mov	r9d, esi
	shr	r9d
	mov	r11d, esi
	shr	r11d, 2
	xor	r11d, r9d
	mov	r9d, esi
	shr	r9d, 7
	xor	r9d, r11d
	xor	r9d, r8d
	xor	r9d, esi
	mov	r8d, esi
	shl	r8d, 31
	mov	r11d, esi
	shl	r11d, 30
	xor	r11d, r8d
	shl	esi, 25
	xor	esi, r11d
	xor	esi, r10d
	mov	ebp, esi
	mov	r8d, r14d
	shr	r8d
	mov	r10d, r14d
	shr	r10d, 2
	xor	r10d, r8d
	mov	r8d, r14d
	shr	r8d, 7
	xor	r8d, edx
	xor	r8d, r10d
	xor	r8d, r14d
	mov	edx, r14d
	shl	edx, 31
	mov	r10d, r14d
	shl	r10d, 30
	xor	r10d, edx
	shl	r14d, 25
	xor	r14d, r10d
	xor	r14d, r9d
	mov	edx, eax
	shr	edx
	mov	r9d, eax
	shr	r9d, 2
	xor	r9d, edx
	mov	ebx, eax
	shr	ebx, 7
	xor	ebx, ecx
	xor	ebx, r9d
	xor	ebx, eax
	mov	eax, r15d
	shl	eax, 31
	mov	ecx, r15d
	shl	ecx, 30
	xor	ecx, eax
	shl	r15d, 25
	xor	r15d, ecx
	xor	r15d, r8d
	mov	r12d, r15d
	mov	r15, qword ptr [rsp + 176]      # 8-byte Reload
	test	r15, r15
	jne	.LBB0_2
.LBB0_8:
	mov	eax, ebx
	shr	eax, 24
	mov	rcx, qword ptr [rsp + 184]      # 8-byte Reload
	mov	byte ptr [rcx], al
	mov	eax, ebx
	shr	eax, 16
	mov	byte ptr [rcx + 1], al
	mov	byte ptr [rcx + 2], bh
	mov	byte ptr [rcx + 3], bl
	mov	edx, r12d
	mov	eax, r12d
	shr	eax, 24
	mov	byte ptr [rcx + 4], al
	mov	eax, r12d
	shr	eax, 16
	mov	byte ptr [rcx + 5], al
	mov	byte ptr [rcx + 6], dh
	mov	byte ptr [rcx + 7], dl
	mov	edx, r14d
	mov	eax, r14d
	shr	eax, 24
	mov	byte ptr [rcx + 8], al
	mov	eax, r14d
	shr	eax, 16
	mov	byte ptr [rcx + 9], al
	mov	byte ptr [rcx + 10], dh
	mov	byte ptr [rcx + 11], dl
	mov	edx, ebp
	mov	eax, ebp
	shr	eax, 24
	mov	byte ptr [rcx + 12], al
	mov	eax, ebp
	shr	eax, 16
	mov	byte ptr [rcx + 13], al
	mov	byte ptr [rcx + 14], dh
	mov	byte ptr [rcx + 15], dl
	.seh_startepilogue
	add	rsp, 216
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
