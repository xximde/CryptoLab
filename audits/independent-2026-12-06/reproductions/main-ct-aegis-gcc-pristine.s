	.file	"main-ct-aegis-pristine.c"
	.intel_syntax noprefix
	.text
	.p2align 4
	.globl	"cf_aegis_upstream_verify_16"
	.def	"cf_aegis_upstream_verify_16";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_aegis_upstream_verify_16"
"cf_aegis_upstream_verify_16":
	sub	rsp, 40
	.seh_stackalloc	40
	.seh_endprologue
	xor	eax, eax
	mov	QWORD PTR 16[rsp], rcx
	mov	QWORD PTR 24[rsp], rdx
	xor	edx, edx
	mov	WORD PTR 14[rsp], ax
	.p2align 6
	.p2align 4
	.p2align 3
.L2:
	mov	rax, QWORD PTR 16[rsp]
	add	rax, rdx
	movzx	eax, BYTE PTR [rax]
	mov	rcx, QWORD PTR 24[rsp]
	add	rcx, rdx
	add	rdx, 1
	movzx	ecx, BYTE PTR [rcx]
	xor	eax, ecx
	movzx	eax, al
	or	WORD PTR 14[rsp], ax
	cmp	rdx, 16
	jne	.L2
	movzx	eax, WORD PTR 14[rsp]
	mov	WORD PTR 14[rsp], ax
	sub	WORD PTR 14[rsp], 1
	movzx	eax, WORD PTR 14[rsp]
	shr	ax, 13
	xor	ax, WORD PTR "optblocker_u16"[rip]
	shr	ax, 2
	mov	WORD PTR 14[rsp], ax
	movzx	eax, WORD PTR 14[rsp]
	sub	eax, 1
	add	rsp, 40
	ret
	.seh_endproc
	.p2align 4
	.globl	"cf_aegis_upstream_verify_32"
	.def	"cf_aegis_upstream_verify_32";	.scl	2;	.type	32;	.endef
	.seh_proc	"cf_aegis_upstream_verify_32"
"cf_aegis_upstream_verify_32":
	sub	rsp, 40
	.seh_stackalloc	40
	.seh_endprologue
	xor	eax, eax
	mov	QWORD PTR 16[rsp], rcx
	mov	QWORD PTR 24[rsp], rdx
	xor	edx, edx
	mov	WORD PTR 14[rsp], ax
	.p2align 6
	.p2align 4
	.p2align 3
.L6:
	mov	rax, QWORD PTR 16[rsp]
	add	rax, rdx
	movzx	eax, BYTE PTR [rax]
	mov	rcx, QWORD PTR 24[rsp]
	add	rcx, rdx
	add	rdx, 1
	movzx	ecx, BYTE PTR [rcx]
	xor	eax, ecx
	movzx	eax, al
	or	WORD PTR 14[rsp], ax
	cmp	rdx, 32
	jne	.L6
	movzx	eax, WORD PTR 14[rsp]
	mov	WORD PTR 14[rsp], ax
	sub	WORD PTR 14[rsp], 1
	movzx	eax, WORD PTR 14[rsp]
	shr	ax, 13
	xor	ax, WORD PTR "optblocker_u16"[rip]
	shr	ax, 2
	mov	WORD PTR 14[rsp], ax
	movzx	eax, WORD PTR 14[rsp]
	sub	eax, 1
	add	rsp, 40
	ret
	.seh_endproc
.lcomm "optblocker_u16",2,2
	.ident	"GCC: (MinGW-W64 x86_64-ucrt-posix-seh, built by Brecht Sanders, r1) 16.2.0"
