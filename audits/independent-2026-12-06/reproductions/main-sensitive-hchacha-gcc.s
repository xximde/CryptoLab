	.file	"core_hchacha20.c"
	.intel_syntax noprefix
	.text
	.p2align 4
	.globl	"cf_libsodium_upstream_crypto_core_hchacha20"
	.def	"cf_libsodium_upstream_crypto_core_hchacha20";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_libsodium_upstream_crypto_core_hchacha20"
"cf_libsodium_upstream_crypto_core_hchacha20":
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
	sub	rsp, 40
	.seh_stackalloc	40
	.seh_endprologue
	mov	QWORD PTR 112[rsp], rcx
	mov	rbx, rdx
	mov	rax, r8
	test	r9, r9
	je	.L4
	mov	ecx, DWORD PTR 4[r9]
	mov	r13d, DWORD PTR [r9]
	mov	r8d, DWORD PTR 8[r9]
	mov	DWORD PTR 4[rsp], ecx
	mov	ecx, DWORD PTR 12[r9]
.L2:
	mov	esi, DWORD PTR 8[rax]
	mov	ebp, DWORD PTR 4[rbx]
	mov	DWORD PTR 28[rsp], 10
	mov	r14d, DWORD PTR 12[rbx]
	mov	r12d, DWORD PTR [rax]
	mov	edi, DWORD PTR 4[rax]
	mov	r15d, DWORD PTR 12[rax]
	mov	DWORD PTR 20[rsp], esi
	mov	esi, DWORD PTR 24[rax]
	mov	r11d, DWORD PTR 16[rax]
	mov	DWORD PTR 8[rsp], ebp
	mov	ebp, r14d
	mov	r10d, DWORD PTR 20[rax]
	mov	eax, DWORD PTR 28[rax]
	mov	edx, DWORD PTR 8[rbx]
	mov	r14d, DWORD PTR 4[rsp]
	mov	DWORD PTR 12[rsp], esi
	mov	DWORD PTR 16[rsp], eax
	mov	eax, DWORD PTR [rbx]
	.p2align 4
	.p2align 3
.L3:
	mov	esi, DWORD PTR 8[rsp]
	add	r14d, edi
	add	r13d, r12d
	mov	ebx, edx
	xor	eax, r13d
	mov	edx, DWORD PTR 16[rsp]
	xor	esi, r14d
	mov	r9d, eax
	rol	esi, 16
	rol	r9d, 16
	add	r10d, esi
	add	r11d, r9d
	xor	edi, r10d
	xor	r12d, r11d
	rol	edi, 12
	rol	r12d, 12
	add	r14d, edi
	add	r13d, r12d
	xor	esi, r14d
	xor	r9d, r13d
	rol	esi, 8
	rol	r9d, 8
	lea	eax, [r10+rsi]
	mov	r10d, DWORD PTR 12[rsp]
	add	r11d, r9d
	xor	edi, eax
	mov	DWORD PTR 4[rsp], eax
	mov	eax, DWORD PTR 20[rsp]
	xor	r12d, r11d
	rol	r12d, 7
	rol	edi, 7
	add	r8d, eax
	xor	ebx, r8d
	rol	ebx, 16
	add	r10d, ebx
	xor	eax, r10d
	rol	eax, 12
	add	r8d, eax
	xor	ebx, r8d
	rol	ebx, 8
	add	r10d, ebx
	add	ecx, r15d
	add	r13d, edi
	xor	ebp, ecx
	xor	eax, r10d
	rol	ebp, 16
	rol	eax, 7
	add	edx, ebp
	add	r14d, eax
	xor	r15d, edx
	xor	r9d, r14d
	rol	r15d, 12
	rol	r9d, 16
	add	ecx, r15d
	xor	ebp, ecx
	rol	ebp, 8
	add	edx, ebp
	xor	ebp, r13d
	rol	ebp, 16
	xor	r15d, edx
	add	edx, r9d
	add	r10d, ebp
	xor	eax, edx
	rol	r15d, 7
	xor	edi, r10d
	rol	edi, 12
	add	r13d, edi
	xor	ebp, r13d
	mov	DWORD PTR 24[rsp], ebp
	rol	ebp, 8
	add	r10d, ebp
	xor	edi, r10d
	mov	DWORD PTR 12[rsp], r10d
	mov	r10d, eax
	rol	edi, 7
	rol	r10d, 12
	add	r8d, r15d
	add	ecx, r12d
	xor	esi, r8d
	add	r14d, r10d
	xor	ebx, ecx
	rol	esi, 16
	xor	r9d, r14d
	rol	ebx, 16
	add	r11d, esi
	mov	eax, r9d
	xor	r15d, r11d
	rol	eax, 8
	rol	r15d, 12
	add	edx, eax
	add	r8d, r15d
	xor	r10d, edx
	mov	DWORD PTR 16[rsp], edx
	xor	esi, r8d
	rol	r10d, 7
	mov	edx, esi
	mov	DWORD PTR 20[rsp], r10d
	rol	edx, 8
	add	r11d, edx
	mov	DWORD PTR 8[rsp], edx
	mov	edx, DWORD PTR 4[rsp]
	xor	r15d, r11d
	lea	r10d, [rdx+rbx]
	rol	r15d, 7
	xor	r12d, r10d
	rol	r12d, 12
	add	ecx, r12d
	xor	ebx, ecx
	mov	edx, ebx
	rol	edx, 8
	add	r10d, edx
	xor	r12d, r10d
	rol	r12d, 7
	sub	DWORD PTR 28[rsp], 1
	jne	.L3
	mov	rdi, QWORD PTR 112[rsp]
	mov	r11d, r14d
	mov	r14d, ebp
	mov	ebp, DWORD PTR 8[rsp]
	mov	BYTE PTR 16[rdi], al
	shr	eax, 24
	mov	BYTE PTR 19[rdi], al
	mov	eax, r14d
	shr	eax, 24
	mov	DWORD PTR 12[rdi], ecx
	movzx	ecx, WORD PTR 24[rsp]
	mov	BYTE PTR 20[rdi], bpl
	shr	ebp, 24
	mov	BYTE PTR 24[rdi], dl
	shr	edx, 24
	mov	BYTE PTR 31[rdi], al
	xor	eax, eax
	mov	DWORD PTR [rdi], r13d
	mov	DWORD PTR 4[rdi], r11d
	mov	DWORD PTR 8[rdi], r8d
	mov	WORD PTR 17[rdi], r9w
	mov	WORD PTR 21[rdi], si
	mov	BYTE PTR 23[rdi], bpl
	mov	WORD PTR 25[rdi], bx
	mov	BYTE PTR 27[rdi], dl
	mov	BYTE PTR 28[rdi], r14b
	mov	WORD PTR 29[rdi], cx
	add	rsp, 40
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
.L4:
	mov	DWORD PTR 4[rsp], 857760878
	mov	ecx, 1797285236
	mov	r8d, 2036477234
	mov	r13d, 1634760805
	jmp	.L2
	.seh_endproc
	.p2align 4
	.globl	"cf_libsodium_upstream_crypto_core_hchacha20_outputbytes"
	.def	"cf_libsodium_upstream_crypto_core_hchacha20_outputbytes";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_libsodium_upstream_crypto_core_hchacha20_outputbytes"
"cf_libsodium_upstream_crypto_core_hchacha20_outputbytes":
	.seh_endprologue
	mov	eax, 32
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_libsodium_upstream_crypto_core_hchacha20_inputbytes"
	.def	"cf_libsodium_upstream_crypto_core_hchacha20_inputbytes";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_libsodium_upstream_crypto_core_hchacha20_inputbytes"
"cf_libsodium_upstream_crypto_core_hchacha20_inputbytes":
	.seh_endprologue
	mov	eax, 16
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_libsodium_upstream_crypto_core_hchacha20_keybytes"
	.def	"cf_libsodium_upstream_crypto_core_hchacha20_keybytes";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_libsodium_upstream_crypto_core_hchacha20_keybytes"
"cf_libsodium_upstream_crypto_core_hchacha20_keybytes":
	.seh_endprologue
	mov	eax, 32
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_libsodium_upstream_crypto_core_hchacha20_constbytes"
	.def	"cf_libsodium_upstream_crypto_core_hchacha20_constbytes";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_libsodium_upstream_crypto_core_hchacha20_constbytes"
"cf_libsodium_upstream_crypto_core_hchacha20_constbytes":
	.seh_endprologue
	mov	eax, 16
	ret
	.seh_endproc
	.ident	"GCC: (MinGW-W64 x86_64-ucrt-posix-seh, built by Brecht Sanders, r1) 16.2.0"
