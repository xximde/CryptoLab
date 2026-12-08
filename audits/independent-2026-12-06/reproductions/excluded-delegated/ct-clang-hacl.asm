
H:\code\Projects\CryptoLab\audits\independent-2026-12-06\reproductions\ct-clang-hacl.obj:     file format pe-x86-64


Disassembly of section .text:

0000000000000000 <cf_Hacl_AEAD_Chacha20Poly1305_encrypt>:
   0:	41 57                	push   %r15
   2:	41 56                	push   %r14
   4:	41 55                	push   %r13
   6:	41 54                	push   %r12
   8:	56                   	push   %rsi
   9:	57                   	push   %rdi
   a:	53                   	push   %rbx
   b:	48 83 ec 70          	sub    $0x70,%rsp
   f:	44 89 ce             	mov    %r9d,%esi
  12:	49 89 d7             	mov    %rdx,%r15
  15:	49 89 ce             	mov    %rcx,%r14
  18:	8b bc 24 d8 00 00 00 	mov    0xd8(%rsp),%edi
  1f:	48 8b 9c 24 d0 00 00 	mov    0xd0(%rsp),%rbx
  26:	00 
  27:	4c 8b a4 24 e0 00 00 	mov    0xe0(%rsp),%r12
  2e:	00 
  2f:	4c 8b ac 24 e8 00 00 	mov    0xe8(%rsp),%r13
  36:	00 
  37:	4c 89 6c 24 20       	mov    %r13,0x20(%rsp)
  3c:	c7 44 24 28 01 00 00 	movl   $0x1,0x28(%rsp)
  43:	00 
  44:	44 89 c9             	mov    %r9d,%ecx
  47:	4c 89 f2             	mov    %r14,%rdx
  4a:	4d 89 e1             	mov    %r12,%r9
  4d:	e8 00 00 00 00       	call   52 <cf_Hacl_AEAD_Chacha20Poly1305_encrypt+0x52>
			4e: IMAGE_REL_AMD64_REL32	cf_Hacl_Chacha20_chacha20_encrypt
  52:	0f 57 c0             	xorps  %xmm0,%xmm0
  55:	0f 29 44 24 60       	movaps %xmm0,0x60(%rsp)
  5a:	0f 29 44 24 50       	movaps %xmm0,0x50(%rsp)
  5f:	0f 29 44 24 40       	movaps %xmm0,0x40(%rsp)
  64:	0f 29 44 24 30       	movaps %xmm0,0x30(%rsp)
  69:	4c 89 6c 24 20       	mov    %r13,0x20(%rsp)
  6e:	c7 44 24 28 00 00 00 	movl   $0x0,0x28(%rsp)
  75:	00 
  76:	4c 8d 6c 24 30       	lea    0x30(%rsp),%r13
  7b:	b9 40 00 00 00       	mov    $0x40,%ecx
  80:	4c 89 ea             	mov    %r13,%rdx
  83:	4d 89 e8             	mov    %r13,%r8
  86:	4d 89 e1             	mov    %r12,%r9
  89:	e8 00 00 00 00       	call   8e <cf_Hacl_AEAD_Chacha20Poly1305_encrypt+0x8e>
			8a: IMAGE_REL_AMD64_REL32	cf_Hacl_Chacha20_chacha20_encrypt
  8e:	4c 89 7c 24 28       	mov    %r15,0x28(%rsp)
  93:	4c 89 74 24 20       	mov    %r14,0x20(%rsp)
  98:	4c 89 e9             	mov    %r13,%rcx
  9b:	89 fa                	mov    %edi,%edx
  9d:	49 89 d8             	mov    %rbx,%r8
  a0:	41 89 f1             	mov    %esi,%r9d
  a3:	e8 00 00 00 00       	call   a8 <cf_Hacl_AEAD_Chacha20Poly1305_encrypt+0xa8>
			a4: IMAGE_REL_AMD64_REL32	poly1305_do_32
  a8:	90                   	nop
  a9:	48 83 c4 70          	add    $0x70,%rsp
  ad:	5b                   	pop    %rbx
  ae:	5f                   	pop    %rdi
  af:	5e                   	pop    %rsi
  b0:	41 5c                	pop    %r12
  b2:	41 5d                	pop    %r13
  b4:	41 5e                	pop    %r14
  b6:	41 5f                	pop    %r15
  b8:	c3                   	ret
  b9:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)

00000000000000c0 <poly1305_do_32>:
  c0:	41 57                	push   %r15
  c2:	41 56                	push   %r14
  c4:	41 55                	push   %r13
  c6:	41 54                	push   %r12
  c8:	56                   	push   %rsi
  c9:	57                   	push   %rdi
  ca:	55                   	push   %rbp
  cb:	53                   	push   %rbx
  cc:	48 81 ec 18 01 00 00 	sub    $0x118,%rsp
  d3:	44 89 cb             	mov    %r9d,%ebx
  d6:	4c 89 c6             	mov    %r8,%rsi
  d9:	89 d7                	mov    %edx,%edi
  db:	48 89 ca             	mov    %rcx,%rdx
  de:	0f 57 c0             	xorps  %xmm0,%xmm0
  e1:	0f 29 84 24 00 01 00 	movaps %xmm0,0x100(%rsp)
  e8:	00 
  e9:	0f 29 84 24 f0 00 00 	movaps %xmm0,0xf0(%rsp)
  f0:	00 
  f1:	0f 29 84 24 e0 00 00 	movaps %xmm0,0xe0(%rsp)
  f8:	00 
  f9:	0f 29 84 24 d0 00 00 	movaps %xmm0,0xd0(%rsp)
 100:	00 
 101:	0f 29 84 24 c0 00 00 	movaps %xmm0,0xc0(%rsp)
 108:	00 
 109:	0f 29 84 24 b0 00 00 	movaps %xmm0,0xb0(%rsp)
 110:	00 
 111:	0f 29 84 24 a0 00 00 	movaps %xmm0,0xa0(%rsp)
 118:	00 
 119:	0f 29 84 24 90 00 00 	movaps %xmm0,0x90(%rsp)
 120:	00 
 121:	0f 29 84 24 80 00 00 	movaps %xmm0,0x80(%rsp)
 128:	00 
 129:	0f 29 44 24 70       	movaps %xmm0,0x70(%rsp)
 12e:	0f 29 44 24 60       	movaps %xmm0,0x60(%rsp)
 133:	0f 29 44 24 50       	movaps %xmm0,0x50(%rsp)
 138:	48 c7 84 24 10 01 00 	movq   $0x0,0x110(%rsp)
 13f:	00 00 00 00 00 
 144:	48 8d 4c 24 50       	lea    0x50(%rsp),%rcx
 149:	48 89 54 24 48       	mov    %rdx,0x48(%rsp)
 14e:	e8 00 00 00 00       	call   153 <poly1305_do_32+0x93>
			14f: IMAGE_REL_AMD64_REL32	cf_Hacl_MAC_Poly1305_poly1305_init
 153:	85 ff                	test   %edi,%edi
 155:	74 0f                	je     166 <poly1305_do_32+0xa6>
 157:	48 8d 4c 24 50       	lea    0x50(%rsp),%rcx
 15c:	89 fa                	mov    %edi,%edx
 15e:	49 89 f0             	mov    %rsi,%r8
 161:	e8 00 00 00 00       	call   166 <poly1305_do_32+0xa6>
			162: IMAGE_REL_AMD64_REL32	poly1305_padded_32
 166:	85 db                	test   %ebx,%ebx
 168:	74 14                	je     17e <poly1305_do_32+0xbe>
 16a:	4c 8b 84 24 80 01 00 	mov    0x180(%rsp),%r8
 171:	00 
 172:	48 8d 4c 24 50       	lea    0x50(%rsp),%rcx
 177:	89 da                	mov    %ebx,%edx
 179:	e8 00 00 00 00       	call   17e <poly1305_do_32+0xbe>
			17a: IMAGE_REL_AMD64_REL32	poly1305_padded_32
 17e:	41 89 ff             	mov    %edi,%r15d
 181:	41 81 e7 ff ff ff 03 	and    $0x3ffffff,%r15d
 188:	c1 ef 1a             	shr    $0x1a,%edi
 18b:	89 d9                	mov    %ebx,%ecx
 18d:	c1 e1 0c             	shl    $0xc,%ecx
 190:	81 e1 00 f0 ff 03    	and    $0x3fff000,%ecx
 196:	c1 eb 0e             	shr    $0xe,%ebx
 199:	4c 8b 64 24 78       	mov    0x78(%rsp),%r12
 19e:	4c 89 64 24 30       	mov    %r12,0x30(%rsp)
 1a3:	4c 8b 94 24 80 00 00 	mov    0x80(%rsp),%r10
 1aa:	00 
 1ab:	4c 8b 9c 24 88 00 00 	mov    0x88(%rsp),%r11
 1b2:	00 
 1b3:	4c 8b 84 24 90 00 00 	mov    0x90(%rsp),%r8
 1ba:	00 
 1bb:	4c 89 44 24 28       	mov    %r8,0x28(%rsp)
 1c0:	48 8b 84 24 b0 00 00 	mov    0xb0(%rsp),%rax
 1c7:	00 
 1c8:	48 89 44 24 40       	mov    %rax,0x40(%rsp)
 1cd:	4c 03 7c 24 50       	add    0x50(%rsp),%r15
 1d2:	48 8b 94 24 c0 00 00 	mov    0xc0(%rsp),%rdx
 1d9:	00 
 1da:	48 03 7c 24 58       	add    0x58(%rsp),%rdi
 1df:	4d 89 f9             	mov    %r15,%r9
 1e2:	4d 0f af cc          	imul   %r12,%r9
 1e6:	4d 89 fd             	mov    %r15,%r13
 1e9:	4d 0f af ea          	imul   %r10,%r13
 1ed:	4c 89 fd             	mov    %r15,%rbp
 1f0:	49 0f af eb          	imul   %r11,%rbp
 1f4:	4c 89 f8             	mov    %r15,%rax
 1f7:	49 0f af c0          	imul   %r8,%rax
 1fb:	49 89 fe             	mov    %rdi,%r14
 1fe:	4c 0f af f2          	imul   %rdx,%r14
 202:	49 89 d0             	mov    %rdx,%r8
 205:	48 89 54 24 38       	mov    %rdx,0x38(%rsp)
 20a:	4d 01 ce             	add    %r9,%r14
 20d:	48 89 fe             	mov    %rdi,%rsi
 210:	49 0f af f4          	imul   %r12,%rsi
 214:	4c 01 ee             	add    %r13,%rsi
 217:	48 89 da             	mov    %rbx,%rdx
 21a:	48 89 fb             	mov    %rdi,%rbx
 21d:	49 0f af da          	imul   %r10,%rbx
 221:	48 01 eb             	add    %rbp,%rbx
 224:	49 89 fc             	mov    %rdi,%r12
 227:	4d 0f af e3          	imul   %r11,%r12
 22b:	49 01 c4             	add    %rax,%r12
 22e:	4c 8b 8c 24 b8 00 00 	mov    0xb8(%rsp),%r9
 235:	00 
 236:	48 03 4c 24 60       	add    0x60(%rsp),%rcx
 23b:	48 03 54 24 68       	add    0x68(%rsp),%rdx
 240:	4c 0f af bc 24 98 00 	imul   0x98(%rsp),%r15
 247:	00 00 
 249:	48 0f af 7c 24 28    	imul   0x28(%rsp),%rdi
 24f:	4c 01 ff             	add    %r15,%rdi
 252:	48 89 cd             	mov    %rcx,%rbp
 255:	49 0f af e9          	imul   %r9,%rbp
 259:	4c 01 f5             	add    %r14,%rbp
 25c:	49 89 cd             	mov    %rcx,%r13
 25f:	4d 0f af e8          	imul   %r8,%r13
 263:	49 01 f5             	add    %rsi,%r13
 266:	48 89 ce             	mov    %rcx,%rsi
 269:	4c 8b 44 24 30       	mov    0x30(%rsp),%r8
 26e:	49 0f af f0          	imul   %r8,%rsi
 272:	48 01 de             	add    %rbx,%rsi
 275:	49 89 cf             	mov    %rcx,%r15
 278:	4d 0f af fa          	imul   %r10,%r15
 27c:	4d 01 e7             	add    %r12,%r15
 27f:	49 0f af cb          	imul   %r11,%rcx
 283:	48 01 f9             	add    %rdi,%rcx
 286:	48 89 d0             	mov    %rdx,%rax
 289:	48 89 d7             	mov    %rdx,%rdi
 28c:	48 89 d3             	mov    %rdx,%rbx
 28f:	49 89 d6             	mov    %rdx,%r14
 292:	49 0f af d2          	imul   %r10,%rdx
 296:	41 bb 00 00 00 01    	mov    $0x1000000,%r11d
 29c:	4c 03 5c 24 70       	add    0x70(%rsp),%r11
 2a1:	4c 8b 64 24 40       	mov    0x40(%rsp),%r12
 2a6:	49 0f af c4          	imul   %r12,%rax
 2aa:	4c 8b 94 24 a8 00 00 	mov    0xa8(%rsp),%r10
 2b1:	00 
 2b2:	4d 0f af d3          	imul   %r11,%r10
 2b6:	49 01 c2             	add    %rax,%r10
 2b9:	49 01 ea             	add    %rbp,%r10
 2bc:	49 0f af f9          	imul   %r9,%rdi
 2c0:	4d 0f af e3          	imul   %r11,%r12
 2c4:	49 01 fc             	add    %rdi,%r12
 2c7:	4d 01 ec             	add    %r13,%r12
 2ca:	48 8b 44 24 38       	mov    0x38(%rsp),%rax
 2cf:	48 0f af d8          	imul   %rax,%rbx
 2d3:	4d 0f af cb          	imul   %r11,%r9
 2d7:	49 01 d9             	add    %rbx,%r9
 2da:	49 01 f1             	add    %rsi,%r9
 2dd:	4d 0f af f0          	imul   %r8,%r14
 2e1:	49 0f af c3          	imul   %r11,%rax
 2e5:	4c 01 f0             	add    %r14,%rax
 2e8:	4c 01 f8             	add    %r15,%rax
 2eb:	48 89 c6             	mov    %rax,%rsi
 2ee:	4d 0f af d8          	imul   %r8,%r11
 2f2:	49 01 d3             	add    %rdx,%r11
 2f5:	49 01 cb             	add    %rcx,%r11
 2f8:	4d 89 d0             	mov    %r10,%r8
 2fb:	49 c1 e8 1a          	shr    $0x1a,%r8
 2ff:	4d 01 e0             	add    %r12,%r8
 302:	48 89 c1             	mov    %rax,%rcx
 305:	48 c1 e9 1a          	shr    $0x1a,%rcx
 309:	4c 01 d9             	add    %r11,%rcx
 30c:	41 81 e2 ff ff ff 03 	and    $0x3ffffff,%r10d
 313:	81 e6 ff ff ff 03    	and    $0x3ffffff,%esi
 319:	4c 89 c2             	mov    %r8,%rdx
 31c:	48 c1 ea 1a          	shr    $0x1a,%rdx
 320:	4c 01 ca             	add    %r9,%rdx
 323:	48 89 c8             	mov    %rcx,%rax
 326:	48 c1 e8 1a          	shr    $0x1a,%rax
 32a:	4c 8d 0c 80          	lea    (%rax,%rax,4),%r9
 32e:	4d 01 d1             	add    %r10,%r9
 331:	41 81 e0 ff ff ff 03 	and    $0x3ffffff,%r8d
 338:	81 e1 ff ff ff 03    	and    $0x3ffffff,%ecx
 33e:	48 89 d0             	mov    %rdx,%rax
 341:	48 c1 e8 1a          	shr    $0x1a,%rax
 345:	48 01 f0             	add    %rsi,%rax
 348:	4d 89 ca             	mov    %r9,%r10
 34b:	49 c1 ea 1a          	shr    $0x1a,%r10
 34f:	4d 01 c2             	add    %r8,%r10
 352:	49 89 c0             	mov    %rax,%r8
 355:	49 c1 e8 1a          	shr    $0x1a,%r8
 359:	49 01 c8             	add    %rcx,%r8
 35c:	41 81 e1 ff ff ff 03 	and    $0x3ffffff,%r9d
 363:	4c 89 4c 24 50       	mov    %r9,0x50(%rsp)
 368:	4c 89 54 24 58       	mov    %r10,0x58(%rsp)
 36d:	81 e2 ff ff ff 03    	and    $0x3ffffff,%edx
 373:	48 89 54 24 60       	mov    %rdx,0x60(%rsp)
 378:	25 ff ff ff 03       	and    $0x3ffffff,%eax
 37d:	48 89 44 24 68       	mov    %rax,0x68(%rsp)
 382:	4c 89 44 24 70       	mov    %r8,0x70(%rsp)
 387:	4c 8d 44 24 50       	lea    0x50(%rsp),%r8
 38c:	48 8b 8c 24 88 01 00 	mov    0x188(%rsp),%rcx
 393:	00 
 394:	48 8b 54 24 48       	mov    0x48(%rsp),%rdx
 399:	e8 00 00 00 00       	call   39e <poly1305_do_32+0x2de>
			39a: IMAGE_REL_AMD64_REL32	cf_Hacl_MAC_Poly1305_poly1305_finish
 39e:	90                   	nop
 39f:	48 81 c4 18 01 00 00 	add    $0x118,%rsp
 3a6:	5b                   	pop    %rbx
 3a7:	5d                   	pop    %rbp
 3a8:	5f                   	pop    %rdi
 3a9:	5e                   	pop    %rsi
 3aa:	41 5c                	pop    %r12
 3ac:	41 5d                	pop    %r13
 3ae:	41 5e                	pop    %r14
 3b0:	41 5f                	pop    %r15
 3b2:	c3                   	ret
 3b3:	66 66 66 66 2e 0f 1f 	data16 data16 data16 cs nopw 0x0(%rax,%rax,1)
 3ba:	84 00 00 00 00 00 

00000000000003c0 <cf_Hacl_AEAD_Chacha20Poly1305_decrypt>:
 3c0:	41 57                	push   %r15
 3c2:	41 56                	push   %r14
 3c4:	41 55                	push   %r13
 3c6:	41 54                	push   %r12
 3c8:	56                   	push   %rsi
 3c9:	57                   	push   %rdi
 3ca:	55                   	push   %rbp
 3cb:	53                   	push   %rbx
 3cc:	48 81 ec 88 00 00 00 	sub    $0x88,%rsp
 3d3:	4d 89 cf             	mov    %r9,%r15
 3d6:	44 89 c7             	mov    %r8d,%edi
 3d9:	48 89 d6             	mov    %rdx,%rsi
 3dc:	48 89 cb             	mov    %rcx,%rbx
 3df:	48 8b 84 24 00 01 00 	mov    0x100(%rsp),%rax
 3e6:	00 
 3e7:	4c 8b 8c 24 f8 00 00 	mov    0xf8(%rsp),%r9
 3ee:	00 
 3ef:	4c 8b b4 24 08 01 00 	mov    0x108(%rsp),%r14
 3f6:	00 
 3f7:	8b ac 24 f0 00 00 00 	mov    0xf0(%rsp),%ebp
 3fe:	0f 57 c0             	xorps  %xmm0,%xmm0
 401:	0f 29 44 24 30       	movaps %xmm0,0x30(%rsp)
 406:	0f 29 44 24 70       	movaps %xmm0,0x70(%rsp)
 40b:	0f 29 44 24 60       	movaps %xmm0,0x60(%rsp)
 410:	0f 29 44 24 50       	movaps %xmm0,0x50(%rsp)
 415:	0f 29 44 24 40       	movaps %xmm0,0x40(%rsp)
 41a:	48 89 44 24 20       	mov    %rax,0x20(%rsp)
 41f:	c7 44 24 28 00 00 00 	movl   $0x0,0x28(%rsp)
 426:	00 
 427:	4c 8d 64 24 40       	lea    0x40(%rsp),%r12
 42c:	b9 40 00 00 00       	mov    $0x40,%ecx
 431:	4c 89 e2             	mov    %r12,%rdx
 434:	4d 89 e0             	mov    %r12,%r8
 437:	e8 00 00 00 00       	call   43c <cf_Hacl_AEAD_Chacha20Poly1305_decrypt+0x7c>
			438: IMAGE_REL_AMD64_REL32	cf_Hacl_Chacha20_chacha20_encrypt
 43c:	48 8d 44 24 30       	lea    0x30(%rsp),%rax
 441:	48 89 44 24 28       	mov    %rax,0x28(%rsp)
 446:	48 89 74 24 20       	mov    %rsi,0x20(%rsp)
 44b:	4c 89 e1             	mov    %r12,%rcx
 44e:	89 ea                	mov    %ebp,%edx
 450:	4d 89 f8             	mov    %r15,%r8
 453:	41 89 f9             	mov    %edi,%r9d
 456:	e8 00 00 00 00       	call   45b <cf_Hacl_AEAD_Chacha20Poly1305_decrypt+0x9b>
			457: IMAGE_REL_AMD64_REL32	poly1305_do_32
 45b:	41 0f b6 16          	movzbl (%r14),%edx
 45f:	0f b6 4c 24 30       	movzbl 0x30(%rsp),%ecx
 464:	e8 00 00 00 00       	call   469 <cf_Hacl_AEAD_Chacha20Poly1305_decrypt+0xa9>
			465: IMAGE_REL_AMD64_REL32	FStar_UInt8_eq_mask
 469:	89 c5                	mov    %eax,%ebp
 46b:	41 0f b6 56 01       	movzbl 0x1(%r14),%edx
 470:	0f b6 4c 24 31       	movzbl 0x31(%rsp),%ecx
 475:	e8 00 00 00 00       	call   47a <cf_Hacl_AEAD_Chacha20Poly1305_decrypt+0xba>
			476: IMAGE_REL_AMD64_REL32	FStar_UInt8_eq_mask
 47a:	41 89 c7             	mov    %eax,%r15d
 47d:	41 20 ef             	and    %bpl,%r15b
 480:	41 0f b6 56 02       	movzbl 0x2(%r14),%edx
 485:	0f b6 4c 24 32       	movzbl 0x32(%rsp),%ecx
 48a:	e8 00 00 00 00       	call   48f <cf_Hacl_AEAD_Chacha20Poly1305_decrypt+0xcf>
			48b: IMAGE_REL_AMD64_REL32	FStar_UInt8_eq_mask
 48f:	41 89 c4             	mov    %eax,%r12d
 492:	41 0f b6 56 03       	movzbl 0x3(%r14),%edx
 497:	0f b6 4c 24 33       	movzbl 0x33(%rsp),%ecx
 49c:	e8 00 00 00 00       	call   4a1 <cf_Hacl_AEAD_Chacha20Poly1305_decrypt+0xe1>
			49d: IMAGE_REL_AMD64_REL32	FStar_UInt8_eq_mask
 4a1:	89 c5                	mov    %eax,%ebp
 4a3:	44 20 e5             	and    %r12b,%bpl
 4a6:	44 20 fd             	and    %r15b,%bpl
 4a9:	41 0f b6 56 04       	movzbl 0x4(%r14),%edx
 4ae:	0f b6 4c 24 34       	movzbl 0x34(%rsp),%ecx
 4b3:	e8 00 00 00 00       	call   4b8 <cf_Hacl_AEAD_Chacha20Poly1305_decrypt+0xf8>
			4b4: IMAGE_REL_AMD64_REL32	FStar_UInt8_eq_mask
 4b8:	41 89 c7             	mov    %eax,%r15d
 4bb:	41 0f b6 56 05       	movzbl 0x5(%r14),%edx
 4c0:	0f b6 4c 24 35       	movzbl 0x35(%rsp),%ecx
 4c5:	e8 00 00 00 00       	call   4ca <cf_Hacl_AEAD_Chacha20Poly1305_decrypt+0x10a>
			4c6: IMAGE_REL_AMD64_REL32	FStar_UInt8_eq_mask
 4ca:	41 89 c4             	mov    %eax,%r12d
 4cd:	45 20 fc             	and    %r15b,%r12b
 4d0:	41 0f b6 56 06       	movzbl 0x6(%r14),%edx
 4d5:	0f b6 4c 24 36       	movzbl 0x36(%rsp),%ecx
 4da:	e8 00 00 00 00       	call   4df <cf_Hacl_AEAD_Chacha20Poly1305_decrypt+0x11f>
			4db: IMAGE_REL_AMD64_REL32	FStar_UInt8_eq_mask
 4df:	41 89 c7             	mov    %eax,%r15d
 4e2:	45 20 e7             	and    %r12b,%r15b
 4e5:	41 20 ef             	and    %bpl,%r15b
 4e8:	41 0f b6 56 07       	movzbl 0x7(%r14),%edx
 4ed:	0f b6 4c 24 37       	movzbl 0x37(%rsp),%ecx
 4f2:	e8 00 00 00 00       	call   4f7 <cf_Hacl_AEAD_Chacha20Poly1305_decrypt+0x137>
			4f3: IMAGE_REL_AMD64_REL32	FStar_UInt8_eq_mask
 4f7:	89 c5                	mov    %eax,%ebp
 4f9:	41 0f b6 56 08       	movzbl 0x8(%r14),%edx
 4fe:	0f b6 4c 24 38       	movzbl 0x38(%rsp),%ecx
 503:	e8 00 00 00 00       	call   508 <cf_Hacl_AEAD_Chacha20Poly1305_decrypt+0x148>
			504: IMAGE_REL_AMD64_REL32	FStar_UInt8_eq_mask
 508:	41 89 c4             	mov    %eax,%r12d
 50b:	41 20 ec             	and    %bpl,%r12b
 50e:	41 0f b6 56 09       	movzbl 0x9(%r14),%edx
 513:	0f b6 4c 24 39       	movzbl 0x39(%rsp),%ecx
 518:	e8 00 00 00 00       	call   51d <cf_Hacl_AEAD_Chacha20Poly1305_decrypt+0x15d>
			519: IMAGE_REL_AMD64_REL32	FStar_UInt8_eq_mask
 51d:	41 89 c5             	mov    %eax,%r13d
 520:	45 20 e5             	and    %r12b,%r13b
 523:	41 0f b6 56 0a       	movzbl 0xa(%r14),%edx
 528:	0f b6 4c 24 3a       	movzbl 0x3a(%rsp),%ecx
 52d:	e8 00 00 00 00       	call   532 <cf_Hacl_AEAD_Chacha20Poly1305_decrypt+0x172>
			52e: IMAGE_REL_AMD64_REL32	FStar_UInt8_eq_mask
 532:	89 c5                	mov    %eax,%ebp
 534:	44 20 ed             	and    %r13b,%bpl
 537:	44 20 fd             	and    %r15b,%bpl
 53a:	41 0f b6 56 0b       	movzbl 0xb(%r14),%edx
 53f:	0f b6 4c 24 3b       	movzbl 0x3b(%rsp),%ecx
 544:	e8 00 00 00 00       	call   549 <cf_Hacl_AEAD_Chacha20Poly1305_decrypt+0x189>
			545: IMAGE_REL_AMD64_REL32	FStar_UInt8_eq_mask
 549:	41 89 c7             	mov    %eax,%r15d
 54c:	41 0f b6 56 0c       	movzbl 0xc(%r14),%edx
 551:	0f b6 4c 24 3c       	movzbl 0x3c(%rsp),%ecx
 556:	e8 00 00 00 00       	call   55b <cf_Hacl_AEAD_Chacha20Poly1305_decrypt+0x19b>
			557: IMAGE_REL_AMD64_REL32	FStar_UInt8_eq_mask
 55b:	41 89 c4             	mov    %eax,%r12d
 55e:	45 20 fc             	and    %r15b,%r12b
 561:	41 0f b6 56 0d       	movzbl 0xd(%r14),%edx
 566:	0f b6 4c 24 3d       	movzbl 0x3d(%rsp),%ecx
 56b:	e8 00 00 00 00       	call   570 <cf_Hacl_AEAD_Chacha20Poly1305_decrypt+0x1b0>
			56c: IMAGE_REL_AMD64_REL32	FStar_UInt8_eq_mask
 570:	41 89 c7             	mov    %eax,%r15d
 573:	45 20 e7             	and    %r12b,%r15b
 576:	41 0f b6 56 0e       	movzbl 0xe(%r14),%edx
 57b:	0f b6 4c 24 3e       	movzbl 0x3e(%rsp),%ecx
 580:	e8 00 00 00 00       	call   585 <cf_Hacl_AEAD_Chacha20Poly1305_decrypt+0x1c5>
			581: IMAGE_REL_AMD64_REL32	FStar_UInt8_eq_mask
 585:	41 89 c4             	mov    %eax,%r12d
 588:	45 20 fc             	and    %r15b,%r12b
 58b:	41 0f b6 56 0f       	movzbl 0xf(%r14),%edx
 590:	0f b6 4c 24 3f       	movzbl 0x3f(%rsp),%ecx
 595:	e8 00 00 00 00       	call   59a <cf_Hacl_AEAD_Chacha20Poly1305_decrypt+0x1da>
			596: IMAGE_REL_AMD64_REL32	FStar_UInt8_eq_mask
 59a:	89 c1                	mov    %eax,%ecx
 59c:	44 20 e1             	and    %r12b,%cl
 59f:	40 20 e9             	and    %bpl,%cl
 5a2:	b8 01 00 00 00       	mov    $0x1,%eax
 5a7:	80 f9 ff             	cmp    $0xff,%cl
 5aa:	75 2c                	jne    5d8 <cf_Hacl_AEAD_Chacha20Poly1305_decrypt+0x218>
 5ac:	48 8b 84 24 00 01 00 	mov    0x100(%rsp),%rax
 5b3:	00 
 5b4:	48 89 44 24 20       	mov    %rax,0x20(%rsp)
 5b9:	c7 44 24 28 01 00 00 	movl   $0x1,0x28(%rsp)
 5c0:	00 
 5c1:	89 f9                	mov    %edi,%ecx
 5c3:	48 89 da             	mov    %rbx,%rdx
 5c6:	49 89 f0             	mov    %rsi,%r8
 5c9:	4c 8b 8c 24 f8 00 00 	mov    0xf8(%rsp),%r9
 5d0:	00 
 5d1:	e8 00 00 00 00       	call   5d6 <cf_Hacl_AEAD_Chacha20Poly1305_decrypt+0x216>
			5d2: IMAGE_REL_AMD64_REL32	cf_Hacl_Chacha20_chacha20_encrypt
 5d6:	31 c0                	xor    %eax,%eax
 5d8:	48 81 c4 88 00 00 00 	add    $0x88,%rsp
 5df:	5b                   	pop    %rbx
 5e0:	5d                   	pop    %rbp
 5e1:	5f                   	pop    %rdi
 5e2:	5e                   	pop    %rsi
 5e3:	41 5c                	pop    %r12
 5e5:	41 5d                	pop    %r13
 5e7:	41 5e                	pop    %r14
 5e9:	41 5f                	pop    %r15
 5eb:	c3                   	ret
 5ec:	0f 1f 40 00          	nopl   0x0(%rax)

00000000000005f0 <FStar_UInt8_eq_mask>:
 5f0:	38 d1                	cmp    %dl,%cl
 5f2:	0f 94 c0             	sete   %al
 5f5:	f6 d8                	neg    %al
 5f7:	c3                   	ret
 5f8:	0f 1f 84 00 00 00 00 	nopl   0x0(%rax,%rax,1)
 5ff:	00 

0000000000000600 <poly1305_padded_32>:
 600:	41 57                	push   %r15
 602:	41 56                	push   %r14
 604:	41 55                	push   %r13
 606:	41 54                	push   %r12
 608:	56                   	push   %rsi
 609:	57                   	push   %rdi
 60a:	55                   	push   %rbp
 60b:	53                   	push   %rbx
 60c:	48 81 ec a8 00 00 00 	sub    $0xa8,%rsp
 613:	48 89 cd             	mov    %rcx,%rbp
 616:	89 d1                	mov    %edx,%ecx
 618:	c1 e9 04             	shr    $0x4,%ecx
 61b:	89 d0                	mov    %edx,%eax
 61d:	83 e0 0f             	and    $0xf,%eax
 620:	89 44 24 44          	mov    %eax,0x44(%rsp)
 624:	83 e2 f0             	and    $0xfffffff0,%edx
 627:	4c 01 c2             	add    %r8,%rdx
 62a:	48 89 54 24 60       	mov    %rdx,0x60(%rsp)
 62f:	48 89 4c 24 38       	mov    %rcx,0x38(%rsp)
 634:	85 c9                	test   %ecx,%ecx
 636:	48 89 6c 24 48       	mov    %rbp,0x48(%rsp)
 63b:	0f 84 b9 02 00 00    	je     8fa <poly1305_padded_32+0x2fa>
 641:	48 8b 45 28          	mov    0x28(%rbp),%rax
 645:	48 89 84 24 98 00 00 	mov    %rax,0x98(%rsp)
 64c:	00 
 64d:	48 8b 45 30          	mov    0x30(%rbp),%rax
 651:	48 89 44 24 28       	mov    %rax,0x28(%rsp)
 656:	48 8b 45 38          	mov    0x38(%rbp),%rax
 65a:	48 89 84 24 90 00 00 	mov    %rax,0x90(%rsp)
 661:	00 
 662:	48 8b 45 40          	mov    0x40(%rbp),%rax
 666:	48 89 84 24 88 00 00 	mov    %rax,0x88(%rsp)
 66d:	00 
 66e:	48 8b 45 48          	mov    0x48(%rbp),%rax
 672:	48 89 84 24 80 00 00 	mov    %rax,0x80(%rsp)
 679:	00 
 67a:	48 8b 45 58          	mov    0x58(%rbp),%rax
 67e:	48 89 44 24 78       	mov    %rax,0x78(%rsp)
 683:	48 8b 45 60          	mov    0x60(%rbp),%rax
 687:	48 89 44 24 70       	mov    %rax,0x70(%rsp)
 68c:	48 8b 45 68          	mov    0x68(%rbp),%rax
 690:	48 89 44 24 68       	mov    %rax,0x68(%rsp)
 695:	48 8b 45 70          	mov    0x70(%rbp),%rax
 699:	48 89 44 24 20       	mov    %rax,0x20(%rsp)
 69e:	48 8b 45 00          	mov    0x0(%rbp),%rax
 6a2:	48 8b 7d 08          	mov    0x8(%rbp),%rdi
 6a6:	48 8b 5d 10          	mov    0x10(%rbp),%rbx
 6aa:	48 8b 55 18          	mov    0x18(%rbp),%rdx
 6ae:	4c 8b 75 20          	mov    0x20(%rbp),%r14
 6b2:	4c 8b 4c 24 38       	mov    0x38(%rsp),%r9
 6b7:	41 c1 e1 04          	shl    $0x4,%r9d
 6bb:	4c 89 4c 24 38       	mov    %r9,0x38(%rsp)
 6c0:	31 c9                	xor    %ecx,%ecx
 6c2:	4c 89 44 24 30       	mov    %r8,0x30(%rsp)
 6c7:	66 0f 1f 84 00 00 00 	nopw   0x0(%rax,%rax,1)
 6ce:	00 00 
 6d0:	48 89 8c 24 a0 00 00 	mov    %rcx,0xa0(%rsp)
 6d7:	00 
 6d8:	4d 8b 14 08          	mov    (%r8,%rcx,1),%r10
 6dc:	4c 8b 44 24 30       	mov    0x30(%rsp),%r8
 6e1:	4d 8b 44 08 08       	mov    0x8(%r8,%rcx,1),%r8
 6e6:	45 89 d3             	mov    %r10d,%r11d
 6e9:	41 81 e3 ff ff ff 03 	and    $0x3ffffff,%r11d
 6f0:	49 01 c3             	add    %rax,%r11
 6f3:	4c 89 d0             	mov    %r10,%rax
 6f6:	48 c1 e8 1a          	shr    $0x1a,%rax
 6fa:	25 ff ff ff 03       	and    $0x3ffffff,%eax
 6ff:	48 01 f8             	add    %rdi,%rax
 702:	49 c1 ea 34          	shr    $0x34,%r10
 706:	44 89 c7             	mov    %r8d,%edi
 709:	c1 e7 0c             	shl    $0xc,%edi
 70c:	81 e7 00 f0 ff 03    	and    $0x3fff000,%edi
 712:	4c 09 d7             	or     %r10,%rdi
 715:	48 01 df             	add    %rbx,%rdi
 718:	4c 89 c3             	mov    %r8,%rbx
 71b:	48 c1 eb 0e          	shr    $0xe,%rbx
 71f:	81 e3 ff ff ff 03    	and    $0x3ffffff,%ebx
 725:	48 01 d3             	add    %rdx,%rbx
 728:	49 c1 e8 28          	shr    $0x28,%r8
 72c:	4b 8d 14 06          	lea    (%r14,%r8,1),%rdx
 730:	48 81 c2 00 00 00 01 	add    $0x1000000,%rdx
 737:	4d 89 d8             	mov    %r11,%r8
 73a:	48 8b ac 24 98 00 00 	mov    0x98(%rsp),%rbp
 741:	00 
 742:	4c 0f af c5          	imul   %rbp,%r8
 746:	4d 89 da             	mov    %r11,%r10
 749:	4c 8b 4c 24 28       	mov    0x28(%rsp),%r9
 74e:	4d 0f af d1          	imul   %r9,%r10
 752:	4d 89 de             	mov    %r11,%r14
 755:	48 8b 8c 24 90 00 00 	mov    0x90(%rsp),%rcx
 75c:	00 
 75d:	4c 0f af f1          	imul   %rcx,%r14
 761:	4d 89 df             	mov    %r11,%r15
 764:	4c 8b ac 24 88 00 00 	mov    0x88(%rsp),%r13
 76b:	00 
 76c:	4d 0f af fd          	imul   %r13,%r15
 770:	49 89 c4             	mov    %rax,%r12
 773:	4c 0f af 64 24 20    	imul   0x20(%rsp),%r12
 779:	4d 01 c4             	add    %r8,%r12
 77c:	49 89 c0             	mov    %rax,%r8
 77f:	4c 0f af c5          	imul   %rbp,%r8
 783:	4d 01 d0             	add    %r10,%r8
 786:	48 89 c6             	mov    %rax,%rsi
 789:	49 0f af f1          	imul   %r9,%rsi
 78d:	4c 01 f6             	add    %r14,%rsi
 790:	49 89 c1             	mov    %rax,%r9
 793:	4c 0f af c9          	imul   %rcx,%r9
 797:	4d 01 f9             	add    %r15,%r9
 79a:	4c 0f af 9c 24 80 00 	imul   0x80(%rsp),%r11
 7a1:	00 00 
 7a3:	49 0f af c5          	imul   %r13,%rax
 7a7:	4c 01 d8             	add    %r11,%rax
 7aa:	49 89 fa             	mov    %rdi,%r10
 7ad:	4c 8b 6c 24 68       	mov    0x68(%rsp),%r13
 7b2:	4d 0f af d5          	imul   %r13,%r10
 7b6:	4d 01 e2             	add    %r12,%r10
 7b9:	49 89 ff             	mov    %rdi,%r15
 7bc:	4c 8b 64 24 20       	mov    0x20(%rsp),%r12
 7c1:	4d 0f af fc          	imul   %r12,%r15
 7c5:	4d 01 c7             	add    %r8,%r15
 7c8:	49 89 fe             	mov    %rdi,%r14
 7cb:	4c 0f af f5          	imul   %rbp,%r14
 7cf:	49 01 f6             	add    %rsi,%r14
 7d2:	48 8b 74 24 48       	mov    0x48(%rsp),%rsi
 7d7:	49 89 f8             	mov    %rdi,%r8
 7da:	4c 0f af 44 24 28    	imul   0x28(%rsp),%r8
 7e0:	4d 01 c8             	add    %r9,%r8
 7e3:	48 0f af f9          	imul   %rcx,%rdi
 7e7:	48 01 c7             	add    %rax,%rdi
 7ea:	48 89 d8             	mov    %rbx,%rax
 7ed:	48 8b 4c 24 70       	mov    0x70(%rsp),%rcx
 7f2:	48 0f af c1          	imul   %rcx,%rax
 7f6:	49 89 d3             	mov    %rdx,%r11
 7f9:	4c 0f af 5c 24 78    	imul   0x78(%rsp),%r11
 7ff:	49 01 c3             	add    %rax,%r11
 802:	48 89 d8             	mov    %rbx,%rax
 805:	49 0f af c5          	imul   %r13,%rax
 809:	4d 01 d3             	add    %r10,%r11
 80c:	49 89 d2             	mov    %rdx,%r10
 80f:	4c 0f af d1          	imul   %rcx,%r10
 813:	48 8b 8c 24 a0 00 00 	mov    0xa0(%rsp),%rcx
 81a:	00 
 81b:	49 01 c2             	add    %rax,%r10
 81e:	49 89 d9             	mov    %rbx,%r9
 821:	4d 0f af cc          	imul   %r12,%r9
 825:	4d 01 fa             	add    %r15,%r10
 828:	48 89 d0             	mov    %rdx,%rax
 82b:	49 0f af c5          	imul   %r13,%rax
 82f:	4c 01 c8             	add    %r9,%rax
 832:	49 89 d9             	mov    %rbx,%r9
 835:	4c 0f af cd          	imul   %rbp,%r9
 839:	4c 01 f0             	add    %r14,%rax
 83c:	49 89 d6             	mov    %rdx,%r14
 83f:	4d 0f af f4          	imul   %r12,%r14
 843:	4d 01 ce             	add    %r9,%r14
 846:	4d 01 c6             	add    %r8,%r14
 849:	48 0f af 5c 24 28    	imul   0x28(%rsp),%rbx
 84f:	48 0f af d5          	imul   %rbp,%rdx
 853:	48 01 da             	add    %rbx,%rdx
 856:	48 01 fa             	add    %rdi,%rdx
 859:	4d 89 df             	mov    %r11,%r15
 85c:	49 c1 ef 1a          	shr    $0x1a,%r15
 860:	4d 01 d7             	add    %r10,%r15
 863:	4d 89 f0             	mov    %r14,%r8
 866:	49 c1 e8 1a          	shr    $0x1a,%r8
 86a:	49 01 d0             	add    %rdx,%r8
 86d:	41 81 e3 ff ff ff 03 	and    $0x3ffffff,%r11d
 874:	41 81 e6 ff ff ff 03 	and    $0x3ffffff,%r14d
 87b:	4c 89 fb             	mov    %r15,%rbx
 87e:	48 c1 eb 1a          	shr    $0x1a,%rbx
 882:	48 01 c3             	add    %rax,%rbx
 885:	4c 89 c0             	mov    %r8,%rax
 888:	48 c1 e8 1a          	shr    $0x1a,%rax
 88c:	48 8d 04 80          	lea    (%rax,%rax,4),%rax
 890:	4c 01 d8             	add    %r11,%rax
 893:	41 81 e7 ff ff ff 03 	and    $0x3ffffff,%r15d
 89a:	41 81 e0 ff ff ff 03 	and    $0x3ffffff,%r8d
 8a1:	48 89 da             	mov    %rbx,%rdx
 8a4:	48 c1 ea 1a          	shr    $0x1a,%rdx
 8a8:	4c 01 f2             	add    %r14,%rdx
 8ab:	48 89 c7             	mov    %rax,%rdi
 8ae:	48 c1 ef 1a          	shr    $0x1a,%rdi
 8b2:	4c 01 ff             	add    %r15,%rdi
 8b5:	49 89 d6             	mov    %rdx,%r14
 8b8:	49 c1 ee 1a          	shr    $0x1a,%r14
 8bc:	4d 01 c6             	add    %r8,%r14
 8bf:	4c 8b 44 24 30       	mov    0x30(%rsp),%r8
 8c4:	81 e3 ff ff ff 03    	and    $0x3ffffff,%ebx
 8ca:	25 ff ff ff 03       	and    $0x3ffffff,%eax
 8cf:	81 e2 ff ff ff 03    	and    $0x3ffffff,%edx
 8d5:	48 89 06             	mov    %rax,(%rsi)
 8d8:	48 89 7e 08          	mov    %rdi,0x8(%rsi)
 8dc:	48 89 5e 10          	mov    %rbx,0x10(%rsi)
 8e0:	48 89 56 18          	mov    %rdx,0x18(%rsi)
 8e4:	48 89 f5             	mov    %rsi,%rbp
 8e7:	4c 89 76 20          	mov    %r14,0x20(%rsi)
 8eb:	48 83 c1 10          	add    $0x10,%rcx
 8ef:	48 39 4c 24 38       	cmp    %rcx,0x38(%rsp)
 8f4:	0f 85 d6 fd ff ff    	jne    6d0 <poly1305_padded_32+0xd0>
 8fa:	0f 57 c0             	xorps  %xmm0,%xmm0
 8fd:	0f 29 44 24 50       	movaps %xmm0,0x50(%rsp)
 902:	8b 7c 24 44          	mov    0x44(%rsp),%edi
 906:	41 89 f8             	mov    %edi,%r8d
 909:	48 8d 4c 24 50       	lea    0x50(%rsp),%rcx
 90e:	48 8b 54 24 60       	mov    0x60(%rsp),%rdx
 913:	e8 00 00 00 00       	call   918 <poly1305_padded_32+0x318>
			914: IMAGE_REL_AMD64_REL32	memcpy
 918:	85 ff                	test   %edi,%edi
 91a:	0f 84 0b 02 00 00    	je     b2b <poly1305_padded_32+0x52b>
 920:	48 8b 44 24 50       	mov    0x50(%rsp),%rax
 925:	4c 8b 54 24 58       	mov    0x58(%rsp),%r10
 92a:	89 c7                	mov    %eax,%edi
 92c:	81 e7 ff ff ff 03    	and    $0x3ffffff,%edi
 932:	48 89 c2             	mov    %rax,%rdx
 935:	48 c1 ea 1a          	shr    $0x1a,%rdx
 939:	81 e2 ff ff ff 03    	and    $0x3ffffff,%edx
 93f:	48 c1 e8 34          	shr    $0x34,%rax
 943:	45 89 d1             	mov    %r10d,%r9d
 946:	41 c1 e1 0c          	shl    $0xc,%r9d
 94a:	41 81 e1 00 f0 ff 03 	and    $0x3fff000,%r9d
 951:	49 09 c1             	or     %rax,%r9
 954:	4c 89 d1             	mov    %r10,%rcx
 957:	49 c1 ea 28          	shr    $0x28,%r10
 95b:	4c 8b 45 20          	mov    0x20(%rbp),%r8
 95f:	4c 8b 7d 28          	mov    0x28(%rbp),%r15
 963:	4c 8b 75 30          	mov    0x30(%rbp),%r14
 967:	48 8b 5d 38          	mov    0x38(%rbp),%rbx
 96b:	48 8b 45 40          	mov    0x40(%rbp),%rax
 96f:	48 89 44 24 20       	mov    %rax,0x20(%rsp)
 974:	4c 8b 5d 70          	mov    0x70(%rbp),%r11
 978:	48 03 7d 00          	add    0x0(%rbp),%rdi
 97c:	48 03 55 08          	add    0x8(%rbp),%rdx
 980:	4c 03 4d 10          	add    0x10(%rbp),%r9
 984:	4d 01 c2             	add    %r8,%r10
 987:	49 81 c2 00 00 00 01 	add    $0x1000000,%r10
 98e:	49 89 f8             	mov    %rdi,%r8
 991:	4d 0f af c7          	imul   %r15,%r8
 995:	4c 89 7c 24 30       	mov    %r15,0x30(%rsp)
 99a:	48 89 fe             	mov    %rdi,%rsi
 99d:	49 0f af f6          	imul   %r14,%rsi
 9a1:	4c 89 f0             	mov    %r14,%rax
 9a4:	4c 89 74 24 28       	mov    %r14,0x28(%rsp)
 9a9:	49 89 fe             	mov    %rdi,%r14
 9ac:	4c 0f af f3          	imul   %rbx,%r14
 9b0:	49 89 d5             	mov    %rdx,%r13
 9b3:	4d 0f af eb          	imul   %r11,%r13
 9b7:	4d 01 c5             	add    %r8,%r13
 9ba:	49 89 d4             	mov    %rdx,%r12
 9bd:	4d 0f af e7          	imul   %r15,%r12
 9c1:	49 01 f4             	add    %rsi,%r12
 9c4:	49 89 d7             	mov    %rdx,%r15
 9c7:	4c 0f af f8          	imul   %rax,%r15
 9cb:	4d 01 f7             	add    %r14,%r15
 9ce:	49 89 f8             	mov    %rdi,%r8
 9d1:	48 8b 44 24 20       	mov    0x20(%rsp),%rax
 9d6:	4c 0f af c0          	imul   %rax,%r8
 9da:	49 89 d6             	mov    %rdx,%r14
 9dd:	4c 0f af f3          	imul   %rbx,%r14
 9e1:	4d 01 c6             	add    %r8,%r14
 9e4:	48 0f af 7d 48       	imul   0x48(%rbp),%rdi
 9e9:	48 0f af d0          	imul   %rax,%rdx
 9ed:	48 01 fa             	add    %rdi,%rdx
 9f0:	4c 89 ce             	mov    %r9,%rsi
 9f3:	4c 89 c8             	mov    %r9,%rax
 9f6:	4d 89 c8             	mov    %r9,%r8
 9f9:	4c 89 4c 24 20       	mov    %r9,0x20(%rsp)
 9fe:	4c 0f af cb          	imul   %rbx,%r9
 a02:	48 c1 e9 0e          	shr    $0xe,%rcx
 a06:	81 e1 ff ff ff 03    	and    $0x3ffffff,%ecx
 a0c:	48 03 4d 18          	add    0x18(%rbp),%rcx
 a10:	48 8b 7d 68          	mov    0x68(%rbp),%rdi
 a14:	48 0f af f7          	imul   %rdi,%rsi
 a18:	48 8b 5d 60          	mov    0x60(%rbp),%rbx
 a1c:	48 89 cd             	mov    %rcx,%rbp
 a1f:	48 0f af eb          	imul   %rbx,%rbp
 a23:	48 01 f5             	add    %rsi,%rbp
 a26:	4c 01 ed             	add    %r13,%rbp
 a29:	49 0f af c3          	imul   %r11,%rax
 a2d:	49 89 cd             	mov    %rcx,%r13
 a30:	4c 0f af ef          	imul   %rdi,%r13
 a34:	49 01 c5             	add    %rax,%r13
 a37:	4d 01 e5             	add    %r12,%r13
 a3a:	48 8b 74 24 30       	mov    0x30(%rsp),%rsi
 a3f:	4c 0f af c6          	imul   %rsi,%r8
 a43:	49 89 cc             	mov    %rcx,%r12
 a46:	4d 0f af e3          	imul   %r11,%r12
 a4a:	4d 01 c4             	add    %r8,%r12
 a4d:	4d 01 fc             	add    %r15,%r12
 a50:	4c 8b 44 24 28       	mov    0x28(%rsp),%r8
 a55:	4c 8b 7c 24 20       	mov    0x20(%rsp),%r15
 a5a:	4d 0f af f8          	imul   %r8,%r15
 a5e:	48 89 c8             	mov    %rcx,%rax
 a61:	48 0f af c6          	imul   %rsi,%rax
 a65:	4c 01 f8             	add    %r15,%rax
 a68:	4c 01 f0             	add    %r14,%rax
 a6b:	49 0f af c8          	imul   %r8,%rcx
 a6f:	4c 01 c9             	add    %r9,%rcx
 a72:	48 01 d1             	add    %rdx,%rcx
 a75:	4c 8b 74 24 48       	mov    0x48(%rsp),%r14
 a7a:	49 8b 56 58          	mov    0x58(%r14),%rdx
 a7e:	49 0f af d2          	imul   %r10,%rdx
 a82:	48 01 ea             	add    %rbp,%rdx
 a85:	49 0f af da          	imul   %r10,%rbx
 a89:	4c 01 eb             	add    %r13,%rbx
 a8c:	49 0f af fa          	imul   %r10,%rdi
 a90:	4c 01 e7             	add    %r12,%rdi
 a93:	4d 0f af da          	imul   %r10,%r11
 a97:	49 01 c3             	add    %rax,%r11
 a9a:	4c 0f af d6          	imul   %rsi,%r10
 a9e:	49 01 ca             	add    %rcx,%r10
 aa1:	49 89 d1             	mov    %rdx,%r9
 aa4:	49 c1 e9 1a          	shr    $0x1a,%r9
 aa8:	49 01 d9             	add    %rbx,%r9
 aab:	4c 89 d9             	mov    %r11,%rcx
 aae:	48 c1 e9 1a          	shr    $0x1a,%rcx
 ab2:	4c 01 d1             	add    %r10,%rcx
 ab5:	81 e2 ff ff ff 03    	and    $0x3ffffff,%edx
 abb:	41 81 e3 ff ff ff 03 	and    $0x3ffffff,%r11d
 ac2:	4d 89 c8             	mov    %r9,%r8
 ac5:	49 c1 e8 1a          	shr    $0x1a,%r8
 ac9:	49 01 f8             	add    %rdi,%r8
 acc:	48 89 c8             	mov    %rcx,%rax
 acf:	48 c1 e8 1a          	shr    $0x1a,%rax
 ad3:	4c 8d 14 80          	lea    (%rax,%rax,4),%r10
 ad7:	49 01 d2             	add    %rdx,%r10
 ada:	41 81 e1 ff ff ff 03 	and    $0x3ffffff,%r9d
 ae1:	81 e1 ff ff ff 03    	and    $0x3ffffff,%ecx
 ae7:	4c 89 c0             	mov    %r8,%rax
 aea:	48 c1 e8 1a          	shr    $0x1a,%rax
 aee:	4c 01 d8             	add    %r11,%rax
 af1:	4c 89 d2             	mov    %r10,%rdx
 af4:	48 c1 ea 1a          	shr    $0x1a,%rdx
 af8:	4c 01 ca             	add    %r9,%rdx
 afb:	49 89 c1             	mov    %rax,%r9
 afe:	49 c1 e9 1a          	shr    $0x1a,%r9
 b02:	49 01 c9             	add    %rcx,%r9
 b05:	41 81 e2 ff ff ff 03 	and    $0x3ffffff,%r10d
 b0c:	4d 89 16             	mov    %r10,(%r14)
 b0f:	49 89 56 08          	mov    %rdx,0x8(%r14)
 b13:	41 81 e0 ff ff ff 03 	and    $0x3ffffff,%r8d
 b1a:	4d 89 46 10          	mov    %r8,0x10(%r14)
 b1e:	25 ff ff ff 03       	and    $0x3ffffff,%eax
 b23:	49 89 46 18          	mov    %rax,0x18(%r14)
 b27:	4d 89 4e 20          	mov    %r9,0x20(%r14)
 b2b:	48 81 c4 a8 00 00 00 	add    $0xa8,%rsp
 b32:	5b                   	pop    %rbx
 b33:	5d                   	pop    %rbp
 b34:	5f                   	pop    %rdi
 b35:	5e                   	pop    %rsi
 b36:	41 5c                	pop    %r12
 b38:	41 5d                	pop    %r13
 b3a:	41 5e                	pop    %r14
 b3c:	41 5f                	pop    %r15
 b3e:	c3                   	ret
