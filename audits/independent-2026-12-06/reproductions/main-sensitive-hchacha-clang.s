	.def	@feat.00;
	.scl	3;
	.type	0;
	.endef
	.globl	@feat.00
@feat.00 = 0
	.intel_syntax noprefix
	.file	"core_hchacha20.c"
	.def	cf_libsodium_upstream_crypto_core_hchacha20;
	.scl	2;
	.type	32;
	.endef
	.text
	.globl	cf_libsodium_upstream_crypto_core_hchacha20 # -- Begin function cf_libsodium_upstream_crypto_core_hchacha20
	.p2align	4
cf_libsodium_upstream_crypto_core_hchacha20: # @cf_libsodium_upstream_crypto_core_hchacha20
.seh_proc cf_libsodium_upstream_crypto_core_hchacha20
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
	sub	rsp, 24
	.seh_stackalloc 24
	.seh_endprologue
	mov	qword ptr [rsp + 16], rcx       # 8-byte Spill
	test	r9, r9
	je	.LBB0_1
# %bb.2:
	mov	r12d, dword ptr [r9]
	mov	esi, dword ptr [r9 + 4]
	mov	r11d, dword ptr [r9 + 8]
	mov	r10d, dword ptr [r9 + 12]
	jmp	.LBB0_3
.LBB0_1:
	mov	r10d, 1797285236
	mov	r11d, 2036477234
	mov	esi, 857760878
	mov	r12d, 1634760805
.LBB0_3:
	mov	r9d, dword ptr [r8]
	mov	edi, dword ptr [r8 + 4]
	mov	ebx, dword ptr [r8 + 8]
	mov	r15d, dword ptr [r8 + 12]
	mov	eax, dword ptr [r8 + 16]
	mov	dword ptr [rsp], eax            # 4-byte Spill
	mov	r13d, dword ptr [r8 + 20]
	mov	eax, dword ptr [r8 + 24]
	mov	ecx, dword ptr [r8 + 28]
	mov	r14d, dword ptr [rdx]
	mov	ebp, dword ptr [rdx + 4]
	mov	r8d, dword ptr [rdx + 8]
	mov	edx, dword ptr [rdx + 12]
	mov	dword ptr [rsp + 4], 10         # 4-byte Folded Spill
	.p2align	4
.LBB0_4:                                # =>This Inner Loop Header: Depth=1
	mov	dword ptr [rsp + 8], eax        # 4-byte Spill
	add	r12d, r9d
	xor	r14d, r12d
	rol	r14d, 16
	mov	eax, dword ptr [rsp]            # 4-byte Reload
	add	eax, r14d
	xor	r9d, eax
	rol	r9d, 12
	add	r12d, r9d
	xor	r14d, r12d
	rol	r14d, 8
	add	eax, r14d
	mov	dword ptr [rsp], eax            # 4-byte Spill
	xor	r9d, eax
	mov	eax, dword ptr [rsp + 8]        # 4-byte Reload
	rol	r9d, 7
	add	esi, edi
	xor	ebp, esi
	rol	ebp, 16
	add	r13d, ebp
	xor	edi, r13d
	rol	edi, 12
	add	esi, edi
	xor	ebp, esi
	rol	ebp, 8
	add	r13d, ebp
	mov	dword ptr [rsp + 12], r13d      # 4-byte Spill
	xor	edi, r13d
	rol	edi, 7
	add	r11d, ebx
	xor	r8d, r11d
	rol	r8d, 16
	add	eax, r8d
	xor	ebx, eax
	rol	ebx, 12
	add	r11d, ebx
	xor	r8d, r11d
	rol	r8d, 8
	add	eax, r8d
	xor	ebx, eax
	rol	ebx, 7
	add	r10d, r15d
	xor	edx, r10d
	rol	edx, 16
	add	ecx, edx
	xor	r15d, ecx
	rol	r15d, 12
	add	r10d, r15d
	xor	edx, r10d
	rol	edx, 8
	add	ecx, edx
	xor	r15d, ecx
	rol	r15d, 7
	add	r12d, edi
	xor	edx, r12d
	rol	edx, 16
	add	eax, edx
	xor	edi, eax
	rol	edi, 12
	add	r12d, edi
	xor	edx, r12d
	rol	edx, 8
	add	eax, edx
	xor	edi, eax
	rol	edi, 7
	add	esi, ebx
	xor	r14d, esi
	rol	r14d, 16
	add	ecx, r14d
	xor	ebx, ecx
	rol	ebx, 12
	add	esi, ebx
	xor	r14d, esi
	rol	r14d, 8
	add	ecx, r14d
	xor	ebx, ecx
	rol	ebx, 7
	add	r11d, r15d
	xor	ebp, r11d
	rol	ebp, 16
	mov	r13d, dword ptr [rsp]           # 4-byte Reload
	add	r13d, ebp
	xor	r15d, r13d
	rol	r15d, 12
	add	r11d, r15d
	xor	ebp, r11d
	rol	ebp, 8
	add	r13d, ebp
	mov	dword ptr [rsp], r13d           # 4-byte Spill
	xor	r15d, r13d
	mov	r13d, dword ptr [rsp + 12]      # 4-byte Reload
	rol	r15d, 7
	add	r10d, r9d
	xor	r8d, r10d
	rol	r8d, 16
	add	r13d, r8d
	xor	r9d, r13d
	rol	r9d, 12
	add	r10d, r9d
	xor	r8d, r10d
	rol	r8d, 8
	add	r13d, r8d
	xor	r9d, r13d
	rol	r9d, 7
	dec	dword ptr [rsp + 4]             # 4-byte Folded Spill
	jne	.LBB0_4
# %bb.5:
	mov	rax, qword ptr [rsp + 16]       # 8-byte Reload
	mov	dword ptr [rax], r12d
	mov	dword ptr [rax + 4], esi
	mov	dword ptr [rax + 8], r11d
	mov	dword ptr [rax + 12], r10d
	mov	dword ptr [rax + 16], r14d
	mov	dword ptr [rax + 20], ebp
	mov	dword ptr [rax + 24], r8d
	mov	dword ptr [rax + 28], edx
	xor	eax, eax
	.seh_startepilogue
	add	rsp, 24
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
	.def	cf_libsodium_upstream_crypto_core_hchacha20_outputbytes;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_libsodium_upstream_crypto_core_hchacha20_outputbytes # -- Begin function cf_libsodium_upstream_crypto_core_hchacha20_outputbytes
	.p2align	4
cf_libsodium_upstream_crypto_core_hchacha20_outputbytes: # @cf_libsodium_upstream_crypto_core_hchacha20_outputbytes
# %bb.0:
	mov	eax, 32
	ret
                                        # -- End function
	.def	cf_libsodium_upstream_crypto_core_hchacha20_inputbytes;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_libsodium_upstream_crypto_core_hchacha20_inputbytes # -- Begin function cf_libsodium_upstream_crypto_core_hchacha20_inputbytes
	.p2align	4
cf_libsodium_upstream_crypto_core_hchacha20_inputbytes: # @cf_libsodium_upstream_crypto_core_hchacha20_inputbytes
# %bb.0:
	mov	eax, 16
	ret
                                        # -- End function
	.def	cf_libsodium_upstream_crypto_core_hchacha20_keybytes;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_libsodium_upstream_crypto_core_hchacha20_keybytes # -- Begin function cf_libsodium_upstream_crypto_core_hchacha20_keybytes
	.p2align	4
cf_libsodium_upstream_crypto_core_hchacha20_keybytes: # @cf_libsodium_upstream_crypto_core_hchacha20_keybytes
# %bb.0:
	mov	eax, 32
	ret
                                        # -- End function
	.def	cf_libsodium_upstream_crypto_core_hchacha20_constbytes;
	.scl	2;
	.type	32;
	.endef
	.globl	cf_libsodium_upstream_crypto_core_hchacha20_constbytes # -- Begin function cf_libsodium_upstream_crypto_core_hchacha20_constbytes
	.p2align	4
cf_libsodium_upstream_crypto_core_hchacha20_constbytes: # @cf_libsodium_upstream_crypto_core_hchacha20_constbytes
# %bb.0:
	mov	eax, 16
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
