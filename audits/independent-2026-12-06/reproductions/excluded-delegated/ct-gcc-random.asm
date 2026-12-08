
H:\code\Projects\CryptoLab\audits\independent-2026-12-06\reproductions\ct-gcc-random.obj:     file format pe-x86-64


Disassembly of section .text:

0000000000000000 <crypto_randombytes>:
   0:	56                   	push   %rsi
   1:	53                   	push   %rbx
   2:	48 83 ec 28          	sub    $0x28,%rsp
   6:	48 89 ce             	mov    %rcx,%rsi
   9:	48 89 d3             	mov    %rdx,%rbx
   c:	48 85 d2             	test   %rdx,%rdx
   f:	74 25                	je     36 <crypto_randombytes+0x36>
  11:	48 85 c9             	test   %rcx,%rcx
  14:	74 5a                	je     70 <crypto_randombytes+0x70>
  16:	48 89 d0             	mov    %rdx,%rax
  19:	48 c1 e8 20          	shr    $0x20,%rax
  1d:	75 51                	jne    70 <crypto_randombytes+0x70>
  1f:	41 89 d0             	mov    %edx,%r8d
  22:	41 b9 02 00 00 00    	mov    $0x2,%r9d
  28:	48 89 ca             	mov    %rcx,%rdx
  2b:	31 c9                	xor    %ecx,%ecx
  2d:	e8 00 00 00 00       	call   32 <crypto_randombytes+0x32>
			2e: IMAGE_REL_AMD64_REL32	BCryptGenRandom
  32:	85 c0                	test   %eax,%eax
  34:	78 09                	js     3f <crypto_randombytes+0x3f>
  36:	31 c0                	xor    %eax,%eax
  38:	48 83 c4 28          	add    $0x28,%rsp
  3c:	5b                   	pop    %rbx
  3d:	5e                   	pop    %rsi
  3e:	c3                   	ret
  3f:	48 8d 04 1e          	lea    (%rsi,%rbx,1),%rax
  43:	83 e3 01             	and    $0x1,%ebx
  46:	74 18                	je     60 <crypto_randombytes+0x60>
  48:	c6 06 00             	movb   $0x0,(%rsi)
  4b:	48 83 c6 01          	add    $0x1,%rsi
  4f:	48 39 c6             	cmp    %rax,%rsi
  52:	74 1c                	je     70 <crypto_randombytes+0x70>
  54:	90                   	nop
  55:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
  5c:	00 00 00 00 
  60:	c6 06 00             	movb   $0x0,(%rsi)
  63:	48 83 c6 02          	add    $0x2,%rsi
  67:	c6 46 ff 00          	movb   $0x0,-0x1(%rsi)
  6b:	48 39 c6             	cmp    %rax,%rsi
  6e:	75 f0                	jne    60 <crypto_randombytes+0x60>
  70:	b8 ff ff ff ff       	mov    $0xffffffff,%eax
  75:	eb c1                	jmp    38 <crypto_randombytes+0x38>
  77:	90                   	nop
  78:	90                   	nop
  79:	90                   	nop
  7a:	90                   	nop
  7b:	90                   	nop
  7c:	90                   	nop
  7d:	90                   	nop
  7e:	90                   	nop
  7f:	90                   	nop
