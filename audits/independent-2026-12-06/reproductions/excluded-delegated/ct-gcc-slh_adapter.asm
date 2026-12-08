
H:\code\Projects\CryptoLab\audits\independent-2026-12-06\reproductions\ct-gcc-slh_adapter.obj:     file format pe-x86-64


Disassembly of section .text:

0000000000000000 <crypto_slh256f_rbg>:
   0:	e9 00 00 00 00       	jmp    5 <crypto_slh256f_rbg+0x5>
			1: IMAGE_REL_AMD64_REL32	crypto_randombytes
   5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
   c:	00 00 00 00 

0000000000000010 <crypto_slh256f_keygen>:
  10:	41 56                	push   %r14
  12:	57                   	push   %rdi
  13:	56                   	push   %rsi
  14:	53                   	push   %rbx
  15:	48 83 ec 28          	sub    $0x28,%rsp
  19:	48 89 cb             	mov    %rcx,%rbx
  1c:	48 89 d6             	mov    %rdx,%rsi
  1f:	48 85 c9             	test   %rcx,%rcx
  22:	74 5c                	je     80 <crypto_slh256f_keygen+0x70>
  24:	48 85 d2             	test   %rdx,%rdx
  27:	74 57                	je     80 <crypto_slh256f_keygen+0x70>
  29:	48 89 cf             	mov    %rcx,%rdi
  2c:	49 89 d6             	mov    %rdx,%r14
  2f:	48 39 d1             	cmp    %rdx,%rcx
  32:	72 3c                	jb     70 <crypto_slh256f_keygen+0x60>
  34:	48 89 c8             	mov    %rcx,%rax
  37:	48 29 d0             	sub    %rdx,%rax
  3a:	48 83 f8 7f          	cmp    $0x7f,%rax
  3e:	76 40                	jbe    80 <crypto_slh256f_keygen+0x70>
  40:	4c 8b 0d 00 00 00 00 	mov    0x0(%rip),%r9        # 47 <crypto_slh256f_keygen+0x37>
			43: IMAGE_REL_AMD64_REL32	.refptr.slh_dsa_sha2_256f
  47:	4c 8d 05 b2 ff ff ff 	lea    -0x4e(%rip),%r8        # 0 <crypto_slh256f_rbg>
  4e:	48 89 da             	mov    %rbx,%rdx
  51:	48 89 f1             	mov    %rsi,%rcx
  54:	e8 00 00 00 00       	call   59 <crypto_slh256f_keygen+0x49>
			55: IMAGE_REL_AMD64_REL32	slh_keygen
  59:	85 c0                	test   %eax,%eax
  5b:	75 33                	jne    90 <crypto_slh256f_keygen+0x80>
  5d:	48 83 c4 28          	add    $0x28,%rsp
  61:	5b                   	pop    %rbx
  62:	5e                   	pop    %rsi
  63:	5f                   	pop    %rdi
  64:	41 5e                	pop    %r14
  66:	c3                   	ret
  67:	66 0f 1f 84 00 00 00 	nopw   0x0(%rax,%rax,1)
  6e:	00 00 
  70:	48 89 d0             	mov    %rdx,%rax
  73:	48 29 c8             	sub    %rcx,%rax
  76:	48 83 f8 3f          	cmp    $0x3f,%rax
  7a:	77 c4                	ja     40 <crypto_slh256f_keygen+0x30>
  7c:	0f 1f 40 00          	nopl   0x0(%rax)
  80:	b8 ff ff ff ff       	mov    $0xffffffff,%eax
  85:	eb d6                	jmp    5d <crypto_slh256f_keygen+0x4d>
  87:	66 0f 1f 84 00 00 00 	nopw   0x0(%rax,%rax,1)
  8e:	00 00 
  90:	48 8d 43 40          	lea    0x40(%rbx),%rax
  94:	48 8d 57 02          	lea    0x2(%rdi),%rdx
  98:	c6 07 00             	movb   $0x0,(%rdi)
  9b:	c6 47 01 00          	movb   $0x0,0x1(%rdi)
  9f:	48 89 d7             	mov    %rdx,%rdi
  a2:	48 39 c2             	cmp    %rax,%rdx
  a5:	75 ed                	jne    94 <crypto_slh256f_keygen+0x84>
  a7:	48 8d 86 80 00 00 00 	lea    0x80(%rsi),%rax
  ae:	49 8d 4e 02          	lea    0x2(%r14),%rcx
  b2:	41 c6 06 00          	movb   $0x0,(%r14)
  b6:	41 c6 46 01 00       	movb   $0x0,0x1(%r14)
  bb:	49 89 ce             	mov    %rcx,%r14
  be:	48 39 c1             	cmp    %rax,%rcx
  c1:	75 eb                	jne    ae <crypto_slh256f_keygen+0x9e>
  c3:	b8 fe ff ff ff       	mov    $0xfffffffe,%eax
  c8:	eb 93                	jmp    5d <crypto_slh256f_keygen+0x4d>
  ca:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)

00000000000000d0 <crypto_slh256f_sign>:
  d0:	56                   	push   %rsi
  d1:	53                   	push   %rbx
  d2:	48 83 ec 38          	sub    $0x38,%rsp
  d6:	48 89 cb             	mov    %rcx,%rbx
  d9:	48 85 c9             	test   %rcx,%rcx
  dc:	0f 84 ae 00 00 00    	je     190 <crypto_slh256f_sign+0xc0>
  e2:	4d 85 c9             	test   %r9,%r9
  e5:	0f 84 a5 00 00 00    	je     190 <crypto_slh256f_sign+0xc0>
  eb:	48 85 d2             	test   %rdx,%rdx
  ee:	75 09                	jne    f9 <crypto_slh256f_sign+0x29>
  f0:	4d 85 c0             	test   %r8,%r8
  f3:	0f 85 97 00 00 00    	jne    190 <crypto_slh256f_sign+0xc0>
  f9:	48 89 de             	mov    %rbx,%rsi
  fc:	48 85 d2             	test   %rdx,%rdx
  ff:	74 15                	je     116 <crypto_slh256f_sign+0x46>
 101:	48 39 d3             	cmp    %rdx,%rbx
 104:	72 72                	jb     178 <crypto_slh256f_sign+0xa8>
 106:	48 89 d8             	mov    %rbx,%rax
 109:	48 29 d0             	sub    %rdx,%rax
 10c:	4c 39 c0             	cmp    %r8,%rax
 10f:	0f 92 c0             	setb   %al
 112:	84 c0                	test   %al,%al
 114:	75 7a                	jne    190 <crypto_slh256f_sign+0xc0>
 116:	4c 39 cb             	cmp    %r9,%rbx
 119:	72 45                	jb     160 <crypto_slh256f_sign+0x90>
 11b:	48 89 d8             	mov    %rbx,%rax
 11e:	4c 29 c8             	sub    %r9,%rax
 121:	48 83 f8 7f          	cmp    $0x7f,%rax
 125:	0f 96 c0             	setbe  %al
 128:	84 c0                	test   %al,%al
 12a:	75 64                	jne    190 <crypto_slh256f_sign+0xc0>
 12c:	48 8b 05 00 00 00 00 	mov    0x0(%rip),%rax        # 133 <crypto_slh256f_sign+0x63>
			12f: IMAGE_REL_AMD64_REL32	.refptr.slh_dsa_sha2_256f
 133:	48 89 d9             	mov    %rbx,%rcx
 136:	48 c7 44 24 20 00 00 	movq   $0x0,0x20(%rsp)
 13d:	00 00 
 13f:	48 89 44 24 28       	mov    %rax,0x28(%rsp)
 144:	e8 00 00 00 00       	call   149 <crypto_slh256f_sign+0x79>
			145: IMAGE_REL_AMD64_REL32	slh_sign_internal
 149:	48 3d c0 c2 00 00    	cmp    $0xc2c0,%rax
 14f:	75 4f                	jne    1a0 <crypto_slh256f_sign+0xd0>
 151:	31 c0                	xor    %eax,%eax
 153:	48 83 c4 38          	add    $0x38,%rsp
 157:	5b                   	pop    %rbx
 158:	5e                   	pop    %rsi
 159:	c3                   	ret
 15a:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
 160:	4c 89 c8             	mov    %r9,%rax
 163:	48 29 d8             	sub    %rbx,%rax
 166:	48 3d bf c2 00 00    	cmp    $0xc2bf,%rax
 16c:	0f 96 c0             	setbe  %al
 16f:	eb b7                	jmp    128 <crypto_slh256f_sign+0x58>
 171:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
 178:	48 89 d0             	mov    %rdx,%rax
 17b:	48 29 d8             	sub    %rbx,%rax
 17e:	48 3d bf c2 00 00    	cmp    $0xc2bf,%rax
 184:	0f 96 c0             	setbe  %al
 187:	eb 89                	jmp    112 <crypto_slh256f_sign+0x42>
 189:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
 190:	b8 ff ff ff ff       	mov    $0xffffffff,%eax
 195:	eb bc                	jmp    153 <crypto_slh256f_sign+0x83>
 197:	66 0f 1f 84 00 00 00 	nopw   0x0(%rax,%rax,1)
 19e:	00 00 
 1a0:	48 8d 83 c0 c2 00 00 	lea    0xc2c0(%rbx),%rax
 1a7:	c6 06 00             	movb   $0x0,(%rsi)
 1aa:	48 83 c6 02          	add    $0x2,%rsi
 1ae:	c6 46 ff 00          	movb   $0x0,-0x1(%rsi)
 1b2:	48 39 f0             	cmp    %rsi,%rax
 1b5:	75 f0                	jne    1a7 <crypto_slh256f_sign+0xd7>
 1b7:	b8 fc ff ff ff       	mov    $0xfffffffc,%eax
 1bc:	eb 95                	jmp    153 <crypto_slh256f_sign+0x83>
 1be:	66 90                	xchg   %ax,%ax

00000000000001c0 <crypto_slh256f_verify>:
 1c0:	48 83 ec 38          	sub    $0x38,%rsp
 1c4:	48 89 c8             	mov    %rcx,%rax
 1c7:	48 89 d1             	mov    %rdx,%rcx
 1ca:	4c 89 c2             	mov    %r8,%rdx
 1cd:	48 85 c0             	test   %rax,%rax
 1d0:	74 46                	je     218 <crypto_slh256f_verify+0x58>
 1d2:	4d 85 c9             	test   %r9,%r9
 1d5:	74 41                	je     218 <crypto_slh256f_verify+0x58>
 1d7:	48 85 c9             	test   %rcx,%rcx
 1da:	75 05                	jne    1e1 <crypto_slh256f_verify+0x21>
 1dc:	4d 85 c0             	test   %r8,%r8
 1df:	75 37                	jne    218 <crypto_slh256f_verify+0x58>
 1e1:	4c 8b 05 00 00 00 00 	mov    0x0(%rip),%r8        # 1e8 <crypto_slh256f_verify+0x28>
			1e4: IMAGE_REL_AMD64_REL32	.refptr.slh_dsa_sha2_256f
 1e8:	4c 89 4c 24 20       	mov    %r9,0x20(%rsp)
 1ed:	41 b9 c0 c2 00 00    	mov    $0xc2c0,%r9d
 1f3:	4c 89 44 24 28       	mov    %r8,0x28(%rsp)
 1f8:	49 89 c0             	mov    %rax,%r8
 1fb:	e8 00 00 00 00       	call   200 <crypto_slh256f_verify+0x40>
			1fc: IMAGE_REL_AMD64_REL32	slh_verify_internal
 200:	83 f8 01             	cmp    $0x1,%eax
 203:	0f 94 c0             	sete   %al
 206:	0f b6 c0             	movzbl %al,%eax
 209:	8d 44 40 fd          	lea    -0x3(%rax,%rax,2),%eax
 20d:	48 83 c4 38          	add    $0x38,%rsp
 211:	c3                   	ret
 212:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
 218:	b8 ff ff ff ff       	mov    $0xffffffff,%eax
 21d:	eb ee                	jmp    20d <crypto_slh256f_verify+0x4d>
 21f:	90                   	nop
