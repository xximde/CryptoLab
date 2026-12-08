	.def	@feat.00;
	.scl	3;
	.type	0;
	.endef
	.globl	@feat.00
@feat.00 = 0
	.intel_syntax noprefix
	.file	"main-ct-libsodium-pristine.c"
	.def	cf_libsodium_upstream_crypto_verify_16_bytes;
	.scl	2;
	.type	32;
	.endef
	.text
	.globl	cf_libsodium_upstream_crypto_verify_16_bytes # -- Begin function cf_libsodium_upstream_crypto_verify_16_bytes
	.p2align	4
cf_libsodium_upstream_crypto_verify_16_bytes: # @cf_libsodium_upstream_crypto_verify_16_bytes
# %bb.0:
	mov	eax, 16
	ret
                                        # -- End function
	.def	cf_libsodium_upstream_crypto_verify_32_bytes;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_libsodium_upstream_crypto_verify_32_bytes # -- Begin function cf_libsodium_upstream_crypto_verify_32_bytes
	.p2align	4
cf_libsodium_upstream_crypto_verify_32_bytes: # @cf_libsodium_upstream_crypto_verify_32_bytes
# %bb.0:
	mov	eax, 32
	ret
                                        # -- End function
	.def	cf_libsodium_upstream_crypto_verify_64_bytes;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_libsodium_upstream_crypto_verify_64_bytes # -- Begin function cf_libsodium_upstream_crypto_verify_64_bytes
	.p2align	4
cf_libsodium_upstream_crypto_verify_64_bytes: # @cf_libsodium_upstream_crypto_verify_64_bytes
# %bb.0:
	mov	eax, 64
	ret
                                        # -- End function
	.def	cf_libsodium_upstream_crypto_verify_16;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_libsodium_upstream_crypto_verify_16 # -- Begin function cf_libsodium_upstream_crypto_verify_16
	.p2align	4
cf_libsodium_upstream_crypto_verify_16: # @cf_libsodium_upstream_crypto_verify_16
.seh_proc cf_libsodium_upstream_crypto_verify_16
# %bb.0:
	sub	rsp, 24
	.seh_stackalloc 24
	.seh_endprologue
	mov	qword ptr [rsp + 16], rcx
	mov	qword ptr [rsp + 8], rdx
	mov	word ptr [rsp + 6], 0
	xor	eax, eax
	.p2align	4
.LBB3_1:                                # =>This Inner Loop Header: Depth=1
	mov	rcx, qword ptr [rsp + 16]
	movzx	ecx, byte ptr [rcx + rax]
	mov	rdx, qword ptr [rsp + 8]
	xor	cl, byte ptr [rdx + rax]
	movzx	ecx, cl
	or	word ptr [rsp + 6], cx
	mov	rcx, qword ptr [rsp + 16]
	movzx	ecx, byte ptr [rcx + rax + 1]
	mov	rdx, qword ptr [rsp + 8]
	xor	cl, byte ptr [rdx + rax + 1]
	movzx	ecx, cl
	or	word ptr [rsp + 6], cx
	add	rax, 2
	cmp	rax, 16
	jne	.LBB3_1
# %bb.2:
	dec	word ptr [rsp + 6]
	movzx	eax, word ptr [rsp + 6]
	movzx	ecx, word ptr [rip + optblocker_u16]
	shr	eax, 15
	shr	ecx, 2
	xor	ecx, eax
	mov	word ptr [rsp + 6], cx
	movzx	eax, word ptr [rsp + 6]
	dec	eax
	.seh_startepilogue
	add	rsp, 24
	.seh_endepilogue
	ret
	.seh_endproc
                                        # -- End function
	.def	cf_libsodium_upstream_crypto_verify_32;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_libsodium_upstream_crypto_verify_32 # -- Begin function cf_libsodium_upstream_crypto_verify_32
	.p2align	4
cf_libsodium_upstream_crypto_verify_32: # @cf_libsodium_upstream_crypto_verify_32
.seh_proc cf_libsodium_upstream_crypto_verify_32
# %bb.0:
	sub	rsp, 24
	.seh_stackalloc 24
	.seh_endprologue
	mov	qword ptr [rsp + 16], rcx
	mov	qword ptr [rsp + 8], rdx
	mov	word ptr [rsp + 6], 0
	xor	eax, eax
	.p2align	4
.LBB4_1:                                # =>This Inner Loop Header: Depth=1
	mov	rcx, qword ptr [rsp + 16]
	movzx	ecx, byte ptr [rcx + rax]
	mov	rdx, qword ptr [rsp + 8]
	xor	cl, byte ptr [rdx + rax]
	movzx	ecx, cl
	or	word ptr [rsp + 6], cx
	mov	rcx, qword ptr [rsp + 16]
	movzx	ecx, byte ptr [rcx + rax + 1]
	mov	rdx, qword ptr [rsp + 8]
	xor	cl, byte ptr [rdx + rax + 1]
	movzx	ecx, cl
	or	word ptr [rsp + 6], cx
	add	rax, 2
	cmp	rax, 32
	jne	.LBB4_1
# %bb.2:
	dec	word ptr [rsp + 6]
	movzx	eax, word ptr [rsp + 6]
	movzx	ecx, word ptr [rip + optblocker_u16]
	shr	eax, 15
	shr	ecx, 2
	xor	ecx, eax
	mov	word ptr [rsp + 6], cx
	movzx	eax, word ptr [rsp + 6]
	dec	eax
	.seh_startepilogue
	add	rsp, 24
	.seh_endepilogue
	ret
	.seh_endproc
                                        # -- End function
	.def	cf_libsodium_upstream_crypto_verify_64;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_libsodium_upstream_crypto_verify_64 # -- Begin function cf_libsodium_upstream_crypto_verify_64
	.p2align	4
cf_libsodium_upstream_crypto_verify_64: # @cf_libsodium_upstream_crypto_verify_64
.seh_proc cf_libsodium_upstream_crypto_verify_64
# %bb.0:
	sub	rsp, 24
	.seh_stackalloc 24
	.seh_endprologue
	mov	qword ptr [rsp + 16], rcx
	mov	qword ptr [rsp + 8], rdx
	mov	word ptr [rsp + 6], 0
	xor	eax, eax
	.p2align	4
.LBB5_1:                                # =>This Inner Loop Header: Depth=1
	mov	rcx, qword ptr [rsp + 16]
	movzx	ecx, byte ptr [rcx + rax]
	mov	rdx, qword ptr [rsp + 8]
	xor	cl, byte ptr [rdx + rax]
	movzx	ecx, cl
	or	word ptr [rsp + 6], cx
	mov	rcx, qword ptr [rsp + 16]
	movzx	ecx, byte ptr [rcx + rax + 1]
	mov	rdx, qword ptr [rsp + 8]
	xor	cl, byte ptr [rdx + rax + 1]
	movzx	ecx, cl
	or	word ptr [rsp + 6], cx
	add	rax, 2
	cmp	rax, 64
	jne	.LBB5_1
# %bb.2:
	dec	word ptr [rsp + 6]
	movzx	eax, word ptr [rsp + 6]
	movzx	ecx, word ptr [rip + optblocker_u16]
	shr	eax, 15
	shr	ecx, 2
	xor	ecx, eax
	mov	word ptr [rsp + 6], cx
	movzx	eax, word ptr [rsp + 6]
	dec	eax
	.seh_startepilogue
	add	rsp, 24
	.seh_endepilogue
	ret
	.seh_endproc
                                        # -- End function
	.lcomm	optblocker_u16,2,2              # @optblocker_u16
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
	.addrsig_sym optblocker_u16
