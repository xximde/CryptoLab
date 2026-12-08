
H:\code\Projects\CryptoLab\audits\independent-2026-12-06\reproductions\ct-gcc-ghash.obj:     file format pe-x86-64


Disassembly of section .text:

0000000000000000 <br_ghash_ctmul>:
   0:	41 57                	push   %r15
   2:	41 56                	push   %r14
   4:	41 55                	push   %r13
   6:	41 54                	push   %r12
   8:	55                   	push   %rbp
   9:	57                   	push   %rdi
   a:	56                   	push   %rsi
   b:	53                   	push   %rbx
   c:	48 81 ec c8 00 00 00 	sub    $0xc8,%rsp
  13:	48 89 cb             	mov    %rcx,%rbx
  16:	4c 89 84 24 20 01 00 	mov    %r8,0x120(%rsp)
  1d:	00 
  1e:	8b 09                	mov    (%rcx),%ecx
  20:	49 89 d2             	mov    %rdx,%r10
  23:	8b 43 04             	mov    0x4(%rbx),%eax
  26:	44 8b 43 08          	mov    0x8(%rbx),%r8d
  2a:	4d 89 cf             	mov    %r9,%r15
  2d:	8b 53 0c             	mov    0xc(%rbx),%edx
  30:	0f c9                	bswap  %ecx
  32:	0f c8                	bswap  %eax
  34:	41 0f c8             	bswap  %r8d
  37:	0f ca                	bswap  %edx
  39:	4d 85 c9             	test   %r9,%r9
  3c:	0f 84 4a 04 00 00    	je     48c <br_ghash_ctmul+0x48c>
  42:	45 8b 4a 04          	mov    0x4(%r10),%r9d
  46:	45 8b 72 0c          	mov    0xc(%r10),%r14d
  4a:	48 89 9c 24 10 01 00 	mov    %rbx,0x110(%rsp)
  51:	00 
  52:	41 8b 3a             	mov    (%r10),%edi
  55:	41 0f c9             	bswap  %r9d
  58:	45 89 cb             	mov    %r9d,%r11d
  5b:	44 89 4c 24 14       	mov    %r9d,0x14(%rsp)
  60:	45 8b 4a 08          	mov    0x8(%r10),%r9d
  64:	41 0f ce             	bswap  %r14d
  67:	0f cf                	bswap  %edi
  69:	89 7c 24 0c          	mov    %edi,0xc(%rsp)
  6d:	41 0f c9             	bswap  %r9d
  70:	44 89 ce             	mov    %r9d,%esi
  73:	44 89 74 24 18       	mov    %r14d,0x18(%rsp)
  78:	44 31 f6             	xor    %r14d,%esi
  7b:	44 89 4c 24 10       	mov    %r9d,0x10(%rsp)
  80:	45 31 de             	xor    %r11d,%r14d
  83:	89 74 24 1c          	mov    %esi,0x1c(%rsp)
  87:	89 fe                	mov    %edi,%esi
  89:	44 31 cf             	xor    %r9d,%edi
  8c:	44 31 de             	xor    %r11d,%esi
  8f:	89 7c 24 28          	mov    %edi,0x28(%rsp)
  93:	89 74 24 20          	mov    %esi,0x20(%rsp)
  97:	44 89 74 24 24       	mov    %r14d,0x24(%rsp)
  9c:	41 31 fe             	xor    %edi,%r14d
  9f:	44 89 74 24 2c       	mov    %r14d,0x2c(%rsp)
  a4:	49 be 11 11 11 11 11 	movabs $0x1111111111111111,%r14
  ab:	11 11 11 
  ae:	66 90                	xchg   %ax,%ax
  b0:	49 83 ff 0f          	cmp    $0xf,%r15
  b4:	0f 86 fe 03 00 00    	jbe    4b8 <br_ghash_ctmul+0x4b8>
  ba:	4c 8b 8c 24 20 01 00 	mov    0x120(%rsp),%r9
  c1:	00 
  c2:	49 83 ef 10          	sub    $0x10,%r15
  c6:	49 8d 79 10          	lea    0x10(%r9),%rdi
  ca:	48 89 bc 24 20 01 00 	mov    %rdi,0x120(%rsp)
  d1:	00 
  d2:	45 8b 11             	mov    (%r9),%r10d
  d5:	8b 7c 24 18          	mov    0x18(%rsp),%edi
  d9:	4c 89 bc 24 28 01 00 	mov    %r15,0x128(%rsp)
  e0:	00 
  e1:	4c 8d ac 24 90 00 00 	lea    0x90(%rsp),%r13
  e8:	00 
  e9:	41 0f ca             	bswap  %r10d
  ec:	44 31 d1             	xor    %r10d,%ecx
  ef:	45 8b 51 04          	mov    0x4(%r9),%r10d
  f3:	89 bc 24 90 00 00 00 	mov    %edi,0x90(%rsp)
  fa:	8b 7c 24 10          	mov    0x10(%rsp),%edi
  fe:	89 4c 24 70          	mov    %ecx,0x70(%rsp)
 102:	41 0f ca             	bswap  %r10d
 105:	44 31 d0             	xor    %r10d,%eax
 108:	45 8b 51 08          	mov    0x8(%r9),%r10d
 10c:	89 bc 24 94 00 00 00 	mov    %edi,0x94(%rsp)
 113:	8b 7c 24 1c          	mov    0x1c(%rsp),%edi
 117:	41 0f ca             	bswap  %r10d
 11a:	45 31 c2             	xor    %r8d,%r10d
 11d:	45 8b 41 0c          	mov    0xc(%r9),%r8d
 121:	89 44 24 6c          	mov    %eax,0x6c(%rsp)
 125:	89 bc 24 98 00 00 00 	mov    %edi,0x98(%rsp)
 12c:	8b 7c 24 14          	mov    0x14(%rsp),%edi
 130:	41 0f c8             	bswap  %r8d
 133:	44 31 c2             	xor    %r8d,%edx
 136:	45 89 d0             	mov    %r10d,%r8d
 139:	44 89 54 24 64       	mov    %r10d,0x64(%rsp)
 13e:	41 31 d0             	xor    %edx,%r8d
 141:	89 bc 24 9c 00 00 00 	mov    %edi,0x9c(%rsp)
 148:	8b 7c 24 0c          	mov    0xc(%rsp),%edi
 14c:	44 89 44 24 68       	mov    %r8d,0x68(%rsp)
 151:	41 89 c8             	mov    %ecx,%r8d
 154:	44 31 d1             	xor    %r10d,%ecx
 157:	41 31 c0             	xor    %eax,%r8d
 15a:	89 bc 24 a0 00 00 00 	mov    %edi,0xa0(%rsp)
 161:	31 d0                	xor    %edx,%eax
 163:	8b 7c 24 20          	mov    0x20(%rsp),%edi
 167:	89 44 24 78          	mov    %eax,0x78(%rsp)
 16b:	31 c8                	xor    %ecx,%eax
 16d:	89 bc 24 a4 00 00 00 	mov    %edi,0xa4(%rsp)
 174:	8b 7c 24 24          	mov    0x24(%rsp),%edi
 178:	89 84 24 80 00 00 00 	mov    %eax,0x80(%rsp)
 17f:	8b 44 24 2c          	mov    0x2c(%rsp),%eax
 183:	89 bc 24 a8 00 00 00 	mov    %edi,0xa8(%rsp)
 18a:	8b 7c 24 28          	mov    0x28(%rsp),%edi
 18e:	89 54 24 60          	mov    %edx,0x60(%rsp)
 192:	44 89 44 24 74       	mov    %r8d,0x74(%rsp)
 197:	89 4c 24 7c          	mov    %ecx,0x7c(%rsp)
 19b:	89 84 24 b0 00 00 00 	mov    %eax,0xb0(%rsp)
 1a2:	89 bc 24 ac 00 00 00 	mov    %edi,0xac(%rsp)
 1a9:	48 8d 7c 24 60       	lea    0x60(%rsp),%rdi
 1ae:	66 90                	xchg   %ax,%ax
 1b0:	45 8b 45 00          	mov    0x0(%r13),%r8d
 1b4:	44 8b 0f             	mov    (%rdi),%r9d
 1b7:	44 89 c2             	mov    %r8d,%edx
 1ba:	44 89 c3             	mov    %r8d,%ebx
 1bd:	45 89 ca             	mov    %r9d,%r10d
 1c0:	45 89 cc             	mov    %r9d,%r12d
 1c3:	81 e2 11 11 11 11    	and    $0x11111111,%edx
 1c9:	81 e3 22 22 22 22    	and    $0x22222222,%ebx
 1cf:	45 89 c3             	mov    %r8d,%r11d
 1d2:	44 89 cd             	mov    %r9d,%ebp
 1d5:	41 81 e2 11 11 11 11 	and    $0x11111111,%r10d
 1dc:	48 89 d0             	mov    %rdx,%rax
 1df:	48 89 d9             	mov    %rbx,%rcx
 1e2:	49 89 d7             	mov    %rdx,%r15
 1e5:	41 81 e4 88 88 88 88 	and    $0x88888888,%r12d
 1ec:	49 0f af c2          	imul   %r10,%rax
 1f0:	4c 89 d6             	mov    %r10,%rsi
 1f3:	41 81 e3 44 44 44 44 	and    $0x44444444,%r11d
 1fa:	49 0f af cc          	imul   %r12,%rcx
 1fe:	81 e5 44 44 44 44    	and    $0x44444444,%ebp
 204:	41 81 e0 88 88 88 88 	and    $0x88888888,%r8d
 20b:	41 81 e1 22 22 22 22 	and    $0x22222222,%r9d
 212:	48 0f af f3          	imul   %rbx,%rsi
 216:	4c 0f af fd          	imul   %rbp,%r15
 21a:	48 31 c8             	xor    %rcx,%rax
 21d:	4c 89 d9             	mov    %r11,%rcx
 220:	48 0f af cd          	imul   %rbp,%rcx
 224:	48 31 c8             	xor    %rcx,%rax
 227:	4c 89 c1             	mov    %r8,%rcx
 22a:	49 0f af c9          	imul   %r9,%rcx
 22e:	48 31 c8             	xor    %rcx,%rax
 231:	48 89 d1             	mov    %rdx,%rcx
 234:	49 0f af c9          	imul   %r9,%rcx
 238:	49 0f af d4          	imul   %r12,%rdx
 23c:	48 31 f1             	xor    %rsi,%rcx
 23f:	4c 89 e6             	mov    %r12,%rsi
 242:	49 0f af f3          	imul   %r11,%rsi
 246:	48 31 f1             	xor    %rsi,%rcx
 249:	48 89 ee             	mov    %rbp,%rsi
 24c:	49 0f af f0          	imul   %r8,%rsi
 250:	48 31 f1             	xor    %rsi,%rcx
 253:	48 89 de             	mov    %rbx,%rsi
 256:	49 0f af f1          	imul   %r9,%rsi
 25a:	48 0f af dd          	imul   %rbp,%rbx
 25e:	4c 31 fe             	xor    %r15,%rsi
 261:	4d 89 d7             	mov    %r10,%r15
 264:	4d 0f af fb          	imul   %r11,%r15
 268:	48 31 da             	xor    %rbx,%rdx
 26b:	48 bb 22 22 22 22 22 	movabs $0x2222222222222222,%rbx
 272:	22 22 22 
 275:	49 31 f7             	xor    %rsi,%r15
 278:	4c 89 e6             	mov    %r12,%rsi
 27b:	49 0f af f0          	imul   %r8,%rsi
 27f:	4c 31 fe             	xor    %r15,%rsi
 282:	4d 0f af d9          	imul   %r9,%r11
 286:	48 21 d9             	and    %rbx,%rcx
 289:	4c 21 f0             	and    %r14,%rax
 28c:	4d 0f af d0          	imul   %r8,%r10
 290:	48 09 c8             	or     %rcx,%rax
 293:	48 83 c7 04          	add    $0x4,%rdi
 297:	49 83 c5 04          	add    $0x4,%r13
 29b:	48 bb 44 44 44 44 44 	movabs $0x4444444444444444,%rbx
 2a2:	44 44 44 
 2a5:	4c 31 da             	xor    %r11,%rdx
 2a8:	48 21 de             	and    %rbx,%rsi
 2ab:	48 09 c6             	or     %rax,%rsi
 2ae:	49 31 d2             	xor    %rdx,%r10
 2b1:	48 b8 88 88 88 88 88 	movabs $0x8888888888888888,%rax
 2b8:	88 88 88 
 2bb:	49 21 c2             	and    %rax,%r10
 2be:	48 8d 84 24 84 00 00 	lea    0x84(%rsp),%rax
 2c5:	00 
 2c6:	4c 09 d6             	or     %r10,%rsi
 2c9:	89 77 fc             	mov    %esi,-0x4(%rdi)
 2cc:	48 c1 ee 20          	shr    $0x20,%rsi
 2d0:	41 89 75 fc          	mov    %esi,-0x4(%r13)
 2d4:	48 39 f8             	cmp    %rdi,%rax
 2d7:	0f 85 d3 fe ff ff    	jne    1b0 <br_ghash_ctmul+0x1b0>
 2dd:	44 8b 9c 24 90 00 00 	mov    0x90(%rsp),%r11d
 2e4:	00 
 2e5:	8b 5c 24 60          	mov    0x60(%rsp),%ebx
 2e9:	8b 44 24 64          	mov    0x64(%rsp),%eax
 2ed:	8b 8c 24 9c 00 00 00 	mov    0x9c(%rsp),%ecx
 2f4:	45 89 da             	mov    %r11d,%r10d
 2f7:	44 8b 4c 24 6c       	mov    0x6c(%rsp),%r9d
 2fc:	44 8b ac 24 a8 00 00 	mov    0xa8(%rsp),%r13d
 303:	00 
 304:	41 31 da             	xor    %ebx,%r10d
 307:	44 33 54 24 68       	xor    0x68(%rsp),%r10d
 30c:	41 31 c3             	xor    %eax,%r11d
 30f:	89 ce                	mov    %ecx,%esi
 311:	41 31 c2             	xor    %eax,%r10d
 314:	8b 44 24 70          	mov    0x70(%rsp),%eax
 318:	44 31 ce             	xor    %r9d,%esi
 31b:	33 74 24 74          	xor    0x74(%rsp),%esi
 31f:	44 8b 84 24 94 00 00 	mov    0x94(%rsp),%r8d
 326:	00 
 327:	44 89 ea             	mov    %r13d,%edx
 32a:	44 8b 64 24 7c       	mov    0x7c(%rsp),%r12d
 32f:	31 c6                	xor    %eax,%esi
 331:	31 c1                	xor    %eax,%ecx
 333:	8b 44 24 78          	mov    0x78(%rsp),%eax
 337:	44 31 ca             	xor    %r9d,%edx
 33a:	41 31 d9             	xor    %ebx,%r9d
 33d:	8b bc 24 a0 00 00 00 	mov    0xa0(%rsp),%edi
 344:	44 31 e2             	xor    %r12d,%edx
 347:	8b ac 24 ac 00 00 00 	mov    0xac(%rsp),%ebp
 34e:	41 31 c1             	xor    %eax,%r9d
 351:	44 31 c0             	xor    %r8d,%eax
 354:	44 33 9c 24 98 00 00 	xor    0x98(%rsp),%r11d
 35b:	00 
 35c:	33 94 24 b0 00 00 00 	xor    0xb0(%rsp),%edx
 363:	44 31 e8             	xor    %r13d,%eax
 366:	33 84 24 80 00 00 00 	xor    0x80(%rsp),%eax
 36d:	45 31 c3             	xor    %r8d,%r11d
 370:	31 ea                	xor    %ebp,%edx
 372:	33 8c 24 a4 00 00 00 	xor    0xa4(%rsp),%ecx
 379:	44 31 e0             	xor    %r12d,%eax
 37c:	41 31 f8             	xor    %edi,%r8d
 37f:	44 31 da             	xor    %r11d,%edx
 382:	31 f9                	xor    %edi,%ecx
 384:	44 31 d0             	xor    %r10d,%eax
 387:	41 31 e8             	xor    %ebp,%r8d
 38a:	45 31 d9             	xor    %r11d,%r9d
 38d:	31 ca                	xor    %ecx,%edx
 38f:	41 31 f0             	xor    %esi,%r8d
 392:	31 f0                	xor    %esi,%eax
 394:	4c 8b bc 24 28 01 00 	mov    0x128(%rsp),%r15
 39b:	00 
 39c:	44 8d 1c 1b          	lea    (%rbx,%rbx,1),%r11d
 3a0:	44 0f ac d3 1f       	shrd   $0x1f,%r10d,%ebx
 3a5:	45 0f ac ca 1f       	shrd   $0x1f,%r9d,%r10d
 3aa:	41 0f ac c1 1f       	shrd   $0x1f,%eax,%r9d
 3af:	0f ac d0 1f          	shrd   $0x1f,%edx,%eax
 3b3:	44 89 5c 24 40       	mov    %r11d,0x40(%rsp)
 3b8:	44 0f ac c2 1f       	shrd   $0x1f,%r8d,%edx
 3bd:	41 0f ac c8 1f       	shrd   $0x1f,%ecx,%r8d
 3c2:	89 5c 24 44          	mov    %ebx,0x44(%rsp)
 3c6:	0f ac f9 1f          	shrd   $0x1f,%edi,%ecx
 3ca:	44 89 54 24 48       	mov    %r10d,0x48(%rsp)
 3cf:	44 89 4c 24 4c       	mov    %r9d,0x4c(%rsp)
 3d4:	89 54 24 54          	mov    %edx,0x54(%rsp)
 3d8:	44 89 44 24 58       	mov    %r8d,0x58(%rsp)
 3dd:	89 4c 24 5c          	mov    %ecx,0x5c(%rsp)
 3e1:	89 44 24 50          	mov    %eax,0x50(%rsp)
 3e5:	48 8d 44 24 40       	lea    0x40(%rsp),%rax
 3ea:	f3 0f 7e 00          	movq   (%rax),%xmm0
 3ee:	f3 0f 7e 48 10       	movq   0x10(%rax),%xmm1
 3f3:	48 8d 7c 24 50       	lea    0x50(%rsp),%rdi
 3f8:	48 83 c0 08          	add    $0x8,%rax
 3fc:	66 0f 6f d0          	movdqa %xmm0,%xmm2
 400:	66 0f ef c8          	pxor   %xmm0,%xmm1
 404:	66 0f 6f d8          	movdqa %xmm0,%xmm3
 408:	66 0f 72 d2 07       	psrld  $0x7,%xmm2
 40d:	66 0f 72 d3 01       	psrld  $0x1,%xmm3
 412:	66 0f ef ca          	pxor   %xmm2,%xmm1
 416:	66 0f 6f d0          	movdqa %xmm0,%xmm2
 41a:	66 0f 72 d2 02       	psrld  $0x2,%xmm2
 41f:	66 0f ef d3          	pxor   %xmm3,%xmm2
 423:	66 0f ef ca          	pxor   %xmm2,%xmm1
 427:	66 0f 6f d0          	movdqa %xmm0,%xmm2
 42b:	66 0f d6 48 08       	movq   %xmm1,0x8(%rax)
 430:	66 0f 6f c8          	movdqa %xmm0,%xmm1
 434:	66 0f 72 f2 1e       	pslld  $0x1e,%xmm2
 439:	66 0f 72 f1 1f       	pslld  $0x1f,%xmm1
 43e:	66 0f 72 f0 19       	pslld  $0x19,%xmm0
 443:	66 0f ef ca          	pxor   %xmm2,%xmm1
 447:	f3 0f 7e 50 04       	movq   0x4(%rax),%xmm2
 44c:	66 0f ef c2          	pxor   %xmm2,%xmm0
 450:	66 0f ef c8          	pxor   %xmm0,%xmm1
 454:	66 0f d6 48 04       	movq   %xmm1,0x4(%rax)
 459:	48 39 f8             	cmp    %rdi,%rax
 45c:	75 8c                	jne    3ea <br_ghash_ctmul+0x3ea>
 45e:	48 8b 44 24 58       	mov    0x58(%rsp),%rax
 463:	48 8b 54 24 50       	mov    0x50(%rsp),%rdx
 468:	48 89 c7             	mov    %rax,%rdi
 46b:	48 c1 ef 20          	shr    $0x20,%rdi
 46f:	89 f9                	mov    %edi,%ecx
 471:	48 89 d7             	mov    %rdx,%rdi
 474:	48 c1 ef 20          	shr    $0x20,%rdi
 478:	41 89 f8             	mov    %edi,%r8d
 47b:	4d 85 ff             	test   %r15,%r15
 47e:	0f 85 2c fc ff ff    	jne    b0 <br_ghash_ctmul+0xb0>
 484:	48 8b 9c 24 10 01 00 	mov    0x110(%rsp),%rbx
 48b:	00 
 48c:	0f c9                	bswap  %ecx
 48e:	0f c8                	bswap  %eax
 490:	41 0f c8             	bswap  %r8d
 493:	0f ca                	bswap  %edx
 495:	89 0b                	mov    %ecx,(%rbx)
 497:	89 43 04             	mov    %eax,0x4(%rbx)
 49a:	44 89 43 08          	mov    %r8d,0x8(%rbx)
 49e:	89 53 0c             	mov    %edx,0xc(%rbx)
 4a1:	48 81 c4 c8 00 00 00 	add    $0xc8,%rsp
 4a8:	5b                   	pop    %rbx
 4a9:	5e                   	pop    %rsi
 4aa:	5f                   	pop    %rdi
 4ab:	5d                   	pop    %rbp
 4ac:	41 5c                	pop    %r12
 4ae:	41 5d                	pop    %r13
 4b0:	41 5e                	pop    %r14
 4b2:	41 5f                	pop    %r15
 4b4:	c3                   	ret
 4b5:	0f 1f 00             	nopl   (%rax)
 4b8:	45 89 fb             	mov    %r15d,%r11d
 4bb:	41 83 e3 3f          	and    $0x3f,%r11d
 4bf:	74 21                	je     4e2 <br_ghash_ctmul+0x4e2>
 4c1:	48 8b b4 24 20 01 00 	mov    0x120(%rsp),%rsi
 4c8:	00 
 4c9:	45 31 c9             	xor    %r9d,%r9d
 4cc:	45 89 ca             	mov    %r9d,%r10d
 4cf:	41 83 c1 01          	add    $0x1,%r9d
 4d3:	42 0f b6 1c 16       	movzbl (%rsi,%r10,1),%ebx
 4d8:	42 88 5c 14 30       	mov    %bl,0x30(%rsp,%r10,1)
 4dd:	45 39 d9             	cmp    %r11d,%r9d
 4e0:	72 ea                	jb     4cc <br_ghash_ctmul+0x4cc>
 4e2:	41 b9 10 00 00 00    	mov    $0x10,%r9d
 4e8:	4e 8d 54 3c 30       	lea    0x30(%rsp,%r15,1),%r10
 4ed:	66 0f ef c0          	pxor   %xmm0,%xmm0
 4f1:	4d 29 f9             	sub    %r15,%r9
 4f4:	41 83 f9 40          	cmp    $0x40,%r9d
 4f8:	73 3a                	jae    534 <br_ghash_ctmul+0x534>
 4fa:	41 f6 c1 20          	test   $0x20,%r9b
 4fe:	0f 85 99 00 00 00    	jne    59d <br_ghash_ctmul+0x59d>
 504:	41 f6 c1 10          	test   $0x10,%r9b
 508:	0f 85 ac 00 00 00    	jne    5ba <br_ghash_ctmul+0x5ba>
 50e:	41 f6 c1 08          	test   $0x8,%r9b
 512:	0f 85 b4 00 00 00    	jne    5cc <br_ghash_ctmul+0x5cc>
 518:	41 f6 c1 04          	test   $0x4,%r9b
 51c:	0f 85 c2 00 00 00    	jne    5e4 <br_ghash_ctmul+0x5e4>
 522:	45 85 c9             	test   %r9d,%r9d
 525:	75 5e                	jne    585 <br_ghash_ctmul+0x585>
 527:	4c 8d 4c 24 30       	lea    0x30(%rsp),%r9
 52c:	45 31 ff             	xor    %r15d,%r15d
 52f:	e9 9e fb ff ff       	jmp    d2 <br_ghash_ctmul+0xd2>
 534:	45 89 cb             	mov    %r9d,%r11d
 537:	41 83 e9 01          	sub    $0x1,%r9d
 53b:	43 0f 11 44 1a c0    	movups %xmm0,-0x40(%r10,%r11,1)
 541:	43 0f 11 44 1a d0    	movups %xmm0,-0x30(%r10,%r11,1)
 547:	43 0f 11 44 1a e0    	movups %xmm0,-0x20(%r10,%r11,1)
 54d:	43 0f 11 44 1a f0    	movups %xmm0,-0x10(%r10,%r11,1)
 553:	41 83 f9 40          	cmp    $0x40,%r9d
 557:	72 ce                	jb     527 <br_ghash_ctmul+0x527>
 559:	41 83 e1 c0          	and    $0xffffffc0,%r9d
 55d:	45 31 db             	xor    %r11d,%r11d
 560:	44 89 db             	mov    %r11d,%ebx
 563:	41 83 c3 40          	add    $0x40,%r11d
 567:	41 0f 11 04 1a       	movups %xmm0,(%r10,%rbx,1)
 56c:	41 0f 11 44 1a 10    	movups %xmm0,0x10(%r10,%rbx,1)
 572:	41 0f 11 44 1a 20    	movups %xmm0,0x20(%r10,%rbx,1)
 578:	41 0f 11 44 1a 30    	movups %xmm0,0x30(%r10,%rbx,1)
 57e:	45 39 cb             	cmp    %r9d,%r11d
 581:	72 dd                	jb     560 <br_ghash_ctmul+0x560>
 583:	eb a2                	jmp    527 <br_ghash_ctmul+0x527>
 585:	41 c6 02 00          	movb   $0x0,(%r10)
 589:	41 f6 c1 02          	test   $0x2,%r9b
 58d:	74 98                	je     527 <br_ghash_ctmul+0x527>
 58f:	45 89 c9             	mov    %r9d,%r9d
 592:	45 31 db             	xor    %r11d,%r11d
 595:	66 47 89 5c 0a fe    	mov    %r11w,-0x2(%r10,%r9,1)
 59b:	eb 8a                	jmp    527 <br_ghash_ctmul+0x527>
 59d:	45 89 c9             	mov    %r9d,%r9d
 5a0:	41 0f 11 02          	movups %xmm0,(%r10)
 5a4:	41 0f 11 42 10       	movups %xmm0,0x10(%r10)
 5a9:	43 0f 11 44 11 e0    	movups %xmm0,-0x20(%r9,%r10,1)
 5af:	43 0f 11 44 11 f0    	movups %xmm0,-0x10(%r9,%r10,1)
 5b5:	e9 6d ff ff ff       	jmp    527 <br_ghash_ctmul+0x527>
 5ba:	45 89 c9             	mov    %r9d,%r9d
 5bd:	41 0f 11 02          	movups %xmm0,(%r10)
 5c1:	43 0f 11 44 0a f0    	movups %xmm0,-0x10(%r10,%r9,1)
 5c7:	e9 5b ff ff ff       	jmp    527 <br_ghash_ctmul+0x527>
 5cc:	45 89 c9             	mov    %r9d,%r9d
 5cf:	49 c7 02 00 00 00 00 	movq   $0x0,(%r10)
 5d6:	4b c7 44 0a f8 00 00 	movq   $0x0,-0x8(%r10,%r9,1)
 5dd:	00 00 
 5df:	e9 43 ff ff ff       	jmp    527 <br_ghash_ctmul+0x527>
 5e4:	45 89 c9             	mov    %r9d,%r9d
 5e7:	41 c7 02 00 00 00 00 	movl   $0x0,(%r10)
 5ee:	43 c7 44 0a fc 00 00 	movl   $0x0,-0x4(%r10,%r9,1)
 5f5:	00 00 
 5f7:	e9 2b ff ff ff       	jmp    527 <br_ghash_ctmul+0x527>
 5fc:	90                   	nop
 5fd:	90                   	nop
 5fe:	90                   	nop
 5ff:	90                   	nop
