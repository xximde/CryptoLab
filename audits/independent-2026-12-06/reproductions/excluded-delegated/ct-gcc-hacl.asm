
H:\code\Projects\CryptoLab\audits\independent-2026-12-06\reproductions\ct-gcc-hacl.obj:     file format pe-x86-64


Disassembly of section .text:

0000000000000000 <FStar_UInt8_eq_mask>:
   0:	31 d1                	xor    %edx,%ecx
   2:	89 c8                	mov    %ecx,%eax
   4:	f7 d8                	neg    %eax
   6:	09 c8                	or     %ecx,%eax
   8:	c0 e8 07             	shr    $0x7,%al
   b:	83 e8 01             	sub    $0x1,%eax
   e:	c3                   	ret
   f:	90                   	nop

0000000000000010 <poly1305_padded_32>:
  10:	41 57                	push   %r15
  12:	41 56                	push   %r14
  14:	41 55                	push   %r13
  16:	41 54                	push   %r12
  18:	55                   	push   %rbp
  19:	57                   	push   %rdi
  1a:	56                   	push   %rsi
  1b:	53                   	push   %rbx
  1c:	48 83 ec 68          	sub    $0x68,%rsp
  20:	89 d0                	mov    %edx,%eax
  22:	48 89 ce             	mov    %rcx,%rsi
  25:	83 e0 f0             	and    $0xfffffff0,%eax
  28:	4d 8d 0c 00          	lea    (%r8,%rax,1),%r9
  2c:	89 d0                	mov    %edx,%eax
  2e:	c1 e8 04             	shr    $0x4,%eax
  31:	0f 84 7f 02 00 00    	je     2b6 <poly1305_padded_32+0x2a6>
  37:	48 8b 59 38          	mov    0x38(%rcx),%rbx
  3b:	89 c0                	mov    %eax,%eax
  3d:	4c 8b 59 20          	mov    0x20(%rcx),%r11
  41:	4c 89 4c 24 40       	mov    %r9,0x40(%rsp)
  46:	48 c1 e0 04          	shl    $0x4,%rax
  4a:	4c 8b 79 10          	mov    0x10(%rcx),%r15
  4e:	48 8b 79 18          	mov    0x18(%rcx),%rdi
  52:	89 54 24 4c          	mov    %edx,0x4c(%rsp)
  56:	48 89 5c 24 10       	mov    %rbx,0x10(%rsp)
  5b:	48 8b 59 40          	mov    0x40(%rcx),%rbx
  5f:	4c 01 c0             	add    %r8,%rax
  62:	4c 89 da             	mov    %r11,%rdx
  65:	4c 8b 61 28          	mov    0x28(%rcx),%r12
  69:	4c 8b 71 30          	mov    0x30(%rcx),%r14
  6d:	48 89 44 24 38       	mov    %rax,0x38(%rsp)
  72:	4c 89 c5             	mov    %r8,%rbp
  75:	48 89 5c 24 18       	mov    %rbx,0x18(%rsp)
  7a:	48 8b 59 48          	mov    0x48(%rcx),%rbx
  7e:	4d 89 fa             	mov    %r15,%r10
  81:	49 89 f9             	mov    %rdi,%r9
  84:	4c 8b 69 70          	mov    0x70(%rcx),%r13
  88:	48 89 5c 24 28       	mov    %rbx,0x28(%rsp)
  8d:	48 8b 59 58          	mov    0x58(%rcx),%rbx
  91:	48 89 5c 24 30       	mov    %rbx,0x30(%rsp)
  96:	48 8b 59 60          	mov    0x60(%rcx),%rbx
  9a:	48 89 5c 24 20       	mov    %rbx,0x20(%rsp)
  9f:	48 8b 59 68          	mov    0x68(%rcx),%rbx
  a3:	48 89 5c 24 08       	mov    %rbx,0x8(%rsp)
  a8:	48 8b 59 08          	mov    0x8(%rcx),%rbx
  ac:	48 8b 09             	mov    (%rcx),%rcx
  af:	49 89 cb             	mov    %rcx,%r11
  b2:	0f 1f 00             	nopl   (%rax)
  b5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
  bc:	00 00 00 00 
  c0:	48 8b 45 00          	mov    0x0(%rbp),%rax
  c4:	4c 8b 45 08          	mov    0x8(%rbp),%r8
  c8:	48 89 c1             	mov    %rax,%rcx
  cb:	4d 89 c7             	mov    %r8,%r15
  ce:	4c 89 c7             	mov    %r8,%rdi
  d1:	49 c1 e8 28          	shr    $0x28,%r8
  d5:	49 c1 e7 0c          	shl    $0xc,%r15
  d9:	81 e1 ff ff ff 03    	and    $0x3ffffff,%ecx
  df:	49 81 c8 00 00 00 01 	or     $0x1000000,%r8
  e6:	48 c1 ef 0e          	shr    $0xe,%rdi
  ea:	4c 01 d9             	add    %r11,%rcx
  ed:	49 89 c3             	mov    %rax,%r11
  f0:	41 81 e7 00 f0 ff 03 	and    $0x3fff000,%r15d
  f7:	48 c1 e8 34          	shr    $0x34,%rax
  fb:	49 c1 eb 1a          	shr    $0x1a,%r11
  ff:	81 e7 ff ff ff 03    	and    $0x3ffffff,%edi
 105:	49 09 c7             	or     %rax,%r15
 108:	4c 89 e8             	mov    %r13,%rax
 10b:	41 81 e3 ff ff ff 03 	and    $0x3ffffff,%r11d
 112:	4c 01 cf             	add    %r9,%rdi
 115:	4d 01 d7             	add    %r10,%r15
 118:	4c 8b 4c 24 18       	mov    0x18(%rsp),%r9
 11d:	4c 01 db             	add    %r11,%rbx
 120:	4d 8d 1c 10          	lea    (%r8,%rdx,1),%r11
 124:	48 8b 54 24 20       	mov    0x20(%rsp),%rdx
 129:	4c 8b 44 24 30       	mov    0x30(%rsp),%r8
 12e:	48 0f af c3          	imul   %rbx,%rax
 132:	4c 8b 54 24 18       	mov    0x18(%rsp),%r10
 137:	48 0f af d7          	imul   %rdi,%rdx
 13b:	4d 0f af c3          	imul   %r11,%r8
 13f:	4c 0f af c9          	imul   %rcx,%r9
 143:	48 01 c2             	add    %rax,%rdx
 146:	4c 89 e0             	mov    %r12,%rax
 149:	48 0f af c1          	imul   %rcx,%rax
 14d:	48 01 d0             	add    %rdx,%rax
 150:	48 8b 54 24 10       	mov    0x10(%rsp),%rdx
 155:	49 01 c0             	add    %rax,%r8
 158:	48 8b 44 24 08       	mov    0x8(%rsp),%rax
 15d:	48 0f af d3          	imul   %rbx,%rdx
 161:	49 0f af c7          	imul   %r15,%rax
 165:	49 01 c0             	add    %rax,%r8
 168:	4c 89 e0             	mov    %r12,%rax
 16b:	48 0f af c7          	imul   %rdi,%rax
 16f:	48 01 d0             	add    %rdx,%rax
 172:	49 8d 14 01          	lea    (%r9,%rax,1),%rdx
 176:	4c 89 e8             	mov    %r13,%rax
 179:	4d 89 f1             	mov    %r14,%r9
 17c:	49 0f af c3          	imul   %r11,%rax
 180:	4d 0f af cf          	imul   %r15,%r9
 184:	48 01 d0             	add    %rdx,%rax
 187:	48 8b 54 24 08       	mov    0x8(%rsp),%rdx
 18c:	4c 01 c8             	add    %r9,%rax
 18f:	4d 89 e1             	mov    %r12,%r9
 192:	4c 0f af cb          	imul   %rbx,%r9
 196:	48 0f af d7          	imul   %rdi,%rdx
 19a:	4c 0f af d3          	imul   %rbx,%r10
 19e:	49 0f af de          	imul   %r14,%rbx
 1a2:	4c 01 ca             	add    %r9,%rdx
 1a5:	4d 89 f1             	mov    %r14,%r9
 1a8:	4c 0f af c9          	imul   %rcx,%r9
 1ac:	49 01 d1             	add    %rdx,%r9
 1af:	48 8b 54 24 20       	mov    0x20(%rsp),%rdx
 1b4:	49 0f af d3          	imul   %r11,%rdx
 1b8:	4c 01 ca             	add    %r9,%rdx
 1bb:	4d 89 e9             	mov    %r13,%r9
 1be:	4d 0f af cf          	imul   %r15,%r9
 1c2:	49 01 d1             	add    %rdx,%r9
 1c5:	4c 89 c2             	mov    %r8,%rdx
 1c8:	48 c1 ea 1a          	shr    $0x1a,%rdx
 1cc:	49 01 d1             	add    %rdx,%r9
 1cf:	4c 89 f2             	mov    %r14,%rdx
 1d2:	48 0f af d7          	imul   %rdi,%rdx
 1d6:	49 0f af fd          	imul   %r13,%rdi
 1da:	4c 01 d2             	add    %r10,%rdx
 1dd:	4c 8b 54 24 28       	mov    0x28(%rsp),%r10
 1e2:	48 01 df             	add    %rbx,%rdi
 1e5:	4c 89 cb             	mov    %r9,%rbx
 1e8:	4c 0f af d1          	imul   %rcx,%r10
 1ec:	48 0f af 4c 24 10    	imul   0x10(%rsp),%rcx
 1f2:	49 01 d2             	add    %rdx,%r10
 1f5:	4c 89 e2             	mov    %r12,%rdx
 1f8:	49 0f af d3          	imul   %r11,%rdx
 1fc:	48 01 f9             	add    %rdi,%rcx
 1ff:	4c 0f af 5c 24 08    	imul   0x8(%rsp),%r11
 205:	4c 01 d2             	add    %r10,%rdx
 208:	4c 8b 54 24 10       	mov    0x10(%rsp),%r10
 20d:	49 01 cb             	add    %rcx,%r11
 210:	4c 89 c9             	mov    %r9,%rcx
 213:	4d 0f af d7          	imul   %r15,%r10
 217:	48 c1 e9 1a          	shr    $0x1a,%rcx
 21b:	4d 0f af fc          	imul   %r12,%r15
 21f:	49 01 d2             	add    %rdx,%r10
 222:	48 89 c2             	mov    %rax,%rdx
 225:	48 c1 ea 1a          	shr    $0x1a,%rdx
 229:	4d 01 df             	add    %r11,%r15
 22c:	4c 01 d2             	add    %r10,%rdx
 22f:	49 01 cf             	add    %rcx,%r15
 232:	25 ff ff ff 03       	and    $0x3ffffff,%eax
 237:	48 83 c5 10          	add    $0x10,%rbp
 23b:	48 89 d1             	mov    %rdx,%rcx
 23e:	4d 89 fa             	mov    %r15,%r10
 241:	49 c1 ef 1a          	shr    $0x1a,%r15
 245:	41 81 e0 ff ff ff 03 	and    $0x3ffffff,%r8d
 24c:	48 c1 e9 1a          	shr    $0x1a,%rcx
 250:	4c 01 f8             	add    %r15,%rax
 253:	81 e3 ff ff ff 03    	and    $0x3ffffff,%ebx
 259:	81 e2 ff ff ff 03    	and    $0x3ffffff,%edx
 25f:	48 8d 0c 89          	lea    (%rcx,%rcx,4),%rcx
 263:	49 89 c1             	mov    %rax,%r9
 266:	48 c1 e8 1a          	shr    $0x1a,%rax
 26a:	41 81 e2 ff ff ff 03 	and    $0x3ffffff,%r10d
 271:	49 01 c8             	add    %rcx,%r8
 274:	41 81 e1 ff ff ff 03 	and    $0x3ffffff,%r9d
 27b:	48 01 c2             	add    %rax,%rdx
 27e:	4c 89 56 10          	mov    %r10,0x10(%rsi)
 282:	4d 89 c3             	mov    %r8,%r11
 285:	49 c1 e8 1a          	shr    $0x1a,%r8
 289:	4c 89 4e 18          	mov    %r9,0x18(%rsi)
 28d:	41 81 e3 ff ff ff 03 	and    $0x3ffffff,%r11d
 294:	4c 01 c3             	add    %r8,%rbx
 297:	48 89 56 20          	mov    %rdx,0x20(%rsi)
 29b:	4c 89 1e             	mov    %r11,(%rsi)
 29e:	48 89 5e 08          	mov    %rbx,0x8(%rsi)
 2a2:	48 3b 6c 24 38       	cmp    0x38(%rsp),%rbp
 2a7:	0f 85 13 fe ff ff    	jne    c0 <poly1305_padded_32+0xb0>
 2ad:	4c 8b 4c 24 40       	mov    0x40(%rsp),%r9
 2b2:	8b 54 24 4c          	mov    0x4c(%rsp),%edx
 2b6:	66 0f ef c0          	pxor   %xmm0,%xmm0
 2ba:	41 89 d0             	mov    %edx,%r8d
 2bd:	0f 29 44 24 50       	movaps %xmm0,0x50(%rsp)
 2c2:	41 83 e0 0f          	and    $0xf,%r8d
 2c6:	74 1b                	je     2e3 <poly1305_padded_32+0x2d3>
 2c8:	31 c0                	xor    %eax,%eax
 2ca:	89 c1                	mov    %eax,%ecx
 2cc:	83 c0 01             	add    $0x1,%eax
 2cf:	45 0f b6 14 09       	movzbl (%r9,%rcx,1),%r10d
 2d4:	44 88 54 0c 50       	mov    %r10b,0x50(%rsp,%rcx,1)
 2d9:	44 39 c0             	cmp    %r8d,%eax
 2dc:	72 ec                	jb     2ca <poly1305_padded_32+0x2ba>
 2de:	83 e2 0f             	and    $0xf,%edx
 2e1:	75 15                	jne    2f8 <poly1305_padded_32+0x2e8>
 2e3:	48 83 c4 68          	add    $0x68,%rsp
 2e7:	5b                   	pop    %rbx
 2e8:	5e                   	pop    %rsi
 2e9:	5f                   	pop    %rdi
 2ea:	5d                   	pop    %rbp
 2eb:	41 5c                	pop    %r12
 2ed:	41 5d                	pop    %r13
 2ef:	41 5e                	pop    %r14
 2f1:	41 5f                	pop    %r15
 2f3:	c3                   	ret
 2f4:	0f 1f 40 00          	nopl   0x0(%rax)
 2f8:	4c 8b 44 24 58       	mov    0x58(%rsp),%r8
 2fd:	48 8b 54 24 50       	mov    0x50(%rsp),%rdx
 302:	48 8b 6e 28          	mov    0x28(%rsi),%rbp
 306:	4c 8b 6e 70          	mov    0x70(%rsi),%r13
 30a:	4d 89 c2             	mov    %r8,%r10
 30d:	48 89 d3             	mov    %rdx,%rbx
 310:	49 89 d4             	mov    %rdx,%r12
 313:	48 c1 ea 34          	shr    $0x34,%rdx
 317:	49 c1 e2 0c          	shl    $0xc,%r10
 31b:	48 c1 eb 1a          	shr    $0x1a,%rbx
 31f:	4d 89 e9             	mov    %r13,%r9
 322:	4c 8b 7e 60          	mov    0x60(%rsi),%r15
 326:	81 e3 ff ff ff 03    	and    $0x3ffffff,%ebx
 32c:	48 03 5e 08          	add    0x8(%rsi),%rbx
 330:	4d 89 c3             	mov    %r8,%r11
 333:	48 89 ef             	mov    %rbp,%rdi
 336:	4c 0f af cb          	imul   %rbx,%r9
 33a:	49 c1 eb 0e          	shr    $0xe,%r11
 33e:	49 c1 e8 28          	shr    $0x28,%r8
 342:	4c 8b 76 38          	mov    0x38(%rsi),%r14
 346:	41 81 e2 00 f0 ff 03 	and    $0x3fff000,%r10d
 34d:	41 81 e4 ff ff ff 03 	and    $0x3ffffff,%r12d
 354:	4c 03 26             	add    (%rsi),%r12
 357:	41 81 e3 ff ff ff 03 	and    $0x3ffffff,%r11d
 35e:	49 09 d2             	or     %rdx,%r10
 361:	48 89 ea             	mov    %rbp,%rdx
 364:	4c 03 56 10          	add    0x10(%rsi),%r10
 368:	4c 03 5e 18          	add    0x18(%rsi),%r11
 36c:	49 0f af d4          	imul   %r12,%rdx
 370:	49 81 c8 00 00 00 01 	or     $0x1000000,%r8
 377:	4c 03 46 20          	add    0x20(%rsi),%r8
 37b:	4c 89 f1             	mov    %r14,%rcx
 37e:	48 0f af cb          	imul   %rbx,%rcx
 382:	48 8b 46 30          	mov    0x30(%rsi),%rax
 386:	49 01 d1             	add    %rdx,%r9
 389:	48 8b 56 68          	mov    0x68(%rsi),%rdx
 38d:	49 0f af d2          	imul   %r10,%rdx
 391:	49 01 d1             	add    %rdx,%r9
 394:	4c 89 fa             	mov    %r15,%rdx
 397:	49 0f af d3          	imul   %r11,%rdx
 39b:	49 01 d1             	add    %rdx,%r9
 39e:	48 8b 56 58          	mov    0x58(%rsi),%rdx
 3a2:	49 0f af d0          	imul   %r8,%rdx
 3a6:	49 01 d1             	add    %rdx,%r9
 3a9:	48 8b 56 40          	mov    0x40(%rsi),%rdx
 3ad:	49 0f af d4          	imul   %r12,%rdx
 3b1:	48 01 ca             	add    %rcx,%rdx
 3b4:	48 89 c1             	mov    %rax,%rcx
 3b7:	49 0f af ca          	imul   %r10,%rcx
 3bb:	48 01 d1             	add    %rdx,%rcx
 3be:	48 89 ea             	mov    %rbp,%rdx
 3c1:	49 0f af d3          	imul   %r11,%rdx
 3c5:	48 01 ca             	add    %rcx,%rdx
 3c8:	4c 89 e9             	mov    %r13,%rcx
 3cb:	49 0f af c8          	imul   %r8,%rcx
 3cf:	48 0f af fb          	imul   %rbx,%rdi
 3d3:	4d 0f af f8          	imul   %r8,%r15
 3d7:	48 01 ca             	add    %rcx,%rdx
 3da:	48 89 c1             	mov    %rax,%rcx
 3dd:	49 0f af cc          	imul   %r12,%rcx
 3e1:	48 01 f9             	add    %rdi,%rcx
 3e4:	4c 89 ef             	mov    %r13,%rdi
 3e7:	49 0f af fa          	imul   %r10,%rdi
 3eb:	4d 0f af eb          	imul   %r11,%r13
 3ef:	48 01 cf             	add    %rcx,%rdi
 3f2:	48 8b 4e 68          	mov    0x68(%rsi),%rcx
 3f6:	49 0f af cb          	imul   %r11,%rcx
 3fa:	48 01 cf             	add    %rcx,%rdi
 3fd:	4a 8d 0c 3f          	lea    (%rdi,%r15,1),%rcx
 401:	4c 89 cf             	mov    %r9,%rdi
 404:	4c 8b 7e 48          	mov    0x48(%rsi),%r15
 408:	48 c1 ef 1a          	shr    $0x1a,%rdi
 40c:	48 01 f9             	add    %rdi,%rcx
 40f:	48 8b 7e 40          	mov    0x40(%rsi),%rdi
 413:	4d 0f af fc          	imul   %r12,%r15
 417:	48 0f af fb          	imul   %rbx,%rdi
 41b:	4c 01 ff             	add    %r15,%rdi
 41e:	4d 89 f7             	mov    %r14,%r15
 421:	4d 0f af fa          	imul   %r10,%r15
 425:	4d 0f af f4          	imul   %r12,%r14
 429:	49 01 ff             	add    %rdi,%r15
 42c:	48 89 c7             	mov    %rax,%rdi
 42f:	49 0f af fb          	imul   %r11,%rdi
 433:	48 0f af c3          	imul   %rbx,%rax
 437:	4c 01 ff             	add    %r15,%rdi
 43a:	49 89 ef             	mov    %rbp,%r15
 43d:	49 0f af ea          	imul   %r10,%rbp
 441:	4c 01 f0             	add    %r14,%rax
 444:	4d 0f af f8          	imul   %r8,%r15
 448:	4c 0f af 46 68       	imul   0x68(%rsi),%r8
 44d:	48 01 e8             	add    %rbp,%rax
 450:	49 01 ff             	add    %rdi,%r15
 453:	4c 01 e8             	add    %r13,%rax
 456:	48 89 d7             	mov    %rdx,%rdi
 459:	4c 01 c0             	add    %r8,%rax
 45c:	48 c1 ef 1a          	shr    $0x1a,%rdi
 460:	49 89 c8             	mov    %rcx,%r8
 463:	4c 01 ff             	add    %r15,%rdi
 466:	49 c1 e8 1a          	shr    $0x1a,%r8
 46a:	41 81 e1 ff ff ff 03 	and    $0x3ffffff,%r9d
 471:	81 e2 ff ff ff 03    	and    $0x3ffffff,%edx
 477:	4c 01 c0             	add    %r8,%rax
 47a:	49 89 f8             	mov    %rdi,%r8
 47d:	81 e1 ff ff ff 03    	and    $0x3ffffff,%ecx
 483:	81 e7 ff ff ff 03    	and    $0x3ffffff,%edi
 489:	49 c1 e8 1a          	shr    $0x1a,%r8
 48d:	4f 8d 04 80          	lea    (%r8,%r8,4),%r8
 491:	4d 01 c1             	add    %r8,%r9
 494:	49 89 c0             	mov    %rax,%r8
 497:	25 ff ff ff 03       	and    $0x3ffffff,%eax
 49c:	49 c1 e8 1a          	shr    $0x1a,%r8
 4a0:	48 89 46 10          	mov    %rax,0x10(%rsi)
 4a4:	4c 01 c2             	add    %r8,%rdx
 4a7:	4d 89 c8             	mov    %r9,%r8
 4aa:	49 c1 e9 1a          	shr    $0x1a,%r9
 4ae:	48 89 d0             	mov    %rdx,%rax
 4b1:	48 c1 ea 1a          	shr    $0x1a,%rdx
 4b5:	41 81 e0 ff ff ff 03 	and    $0x3ffffff,%r8d
 4bc:	4c 01 c9             	add    %r9,%rcx
 4bf:	25 ff ff ff 03       	and    $0x3ffffff,%eax
 4c4:	48 01 d7             	add    %rdx,%rdi
 4c7:	4c 89 06             	mov    %r8,(%rsi)
 4ca:	48 89 4e 08          	mov    %rcx,0x8(%rsi)
 4ce:	48 89 46 18          	mov    %rax,0x18(%rsi)
 4d2:	48 89 7e 20          	mov    %rdi,0x20(%rsi)
 4d6:	e9 08 fe ff ff       	jmp    2e3 <poly1305_padded_32+0x2d3>
 4db:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)

00000000000004e0 <poly1305_do_32>:
 4e0:	41 57                	push   %r15
 4e2:	41 56                	push   %r14
 4e4:	41 55                	push   %r13
 4e6:	41 54                	push   %r12
 4e8:	55                   	push   %rbp
 4e9:	57                   	push   %rdi
 4ea:	56                   	push   %rsi
 4eb:	53                   	push   %rbx
 4ec:	48 81 ec f8 00 00 00 	sub    $0xf8,%rsp
 4f3:	66 0f ef c0          	pxor   %xmm0,%xmm0
 4f7:	31 c0                	xor    %eax,%eax
 4f9:	48 89 8c 24 40 01 00 	mov    %rcx,0x140(%rsp)
 500:	00 
 501:	89 d3                	mov    %edx,%ebx
 503:	4c 89 c7             	mov    %r8,%rdi
 506:	44 89 ce             	mov    %r9d,%esi
 509:	89 c2                	mov    %eax,%edx
 50b:	83 c0 40             	add    $0x40,%eax
 50e:	0f 29 44 14 20       	movaps %xmm0,0x20(%rsp,%rdx,1)
 513:	0f 29 44 14 30       	movaps %xmm0,0x30(%rsp,%rdx,1)
 518:	0f 29 44 14 40       	movaps %xmm0,0x40(%rsp,%rdx,1)
 51d:	0f 29 44 14 50       	movaps %xmm0,0x50(%rsp,%rdx,1)
 522:	3d c0 00 00 00       	cmp    $0xc0,%eax
 527:	72 e0                	jb     509 <poly1305_do_32+0x29>
 529:	48 8b 94 24 40 01 00 	mov    0x140(%rsp),%rdx
 530:	00 
 531:	48 8d 4c 24 20       	lea    0x20(%rsp),%rcx
 536:	48 c7 44 04 20 00 00 	movq   $0x0,0x20(%rsp,%rax,1)
 53d:	00 00 
 53f:	e8 00 00 00 00       	call   544 <poly1305_do_32+0x64>
			540: IMAGE_REL_AMD64_REL32	cf_Hacl_MAC_Poly1305_poly1305_init
 544:	85 db                	test   %ebx,%ebx
 546:	74 0f                	je     557 <poly1305_do_32+0x77>
 548:	49 89 f8             	mov    %rdi,%r8
 54b:	89 da                	mov    %ebx,%edx
 54d:	48 8d 4c 24 20       	lea    0x20(%rsp),%rcx
 552:	e8 b9 fa ff ff       	call   10 <poly1305_padded_32>
 557:	85 f6                	test   %esi,%esi
 559:	0f 85 11 02 00 00    	jne    770 <poly1305_do_32+0x290>
 55f:	89 f2                	mov    %esi,%edx
 561:	4c 8b 94 24 80 00 00 	mov    0x80(%rsp),%r10
 568:	00 
 569:	89 de                	mov    %ebx,%esi
 56b:	89 d9                	mov    %ebx,%ecx
 56d:	48 8b 5c 24 40       	mov    0x40(%rsp),%rbx
 572:	4c 8b 4c 24 78       	mov    0x78(%rsp),%r9
 577:	49 89 d3             	mov    %rdx,%r11
 57a:	48 c1 ea 0e          	shr    $0xe,%rdx
 57e:	49 c1 e3 0c          	shl    $0xc,%r11
 582:	48 03 54 24 38       	add    0x38(%rsp),%rdx
 587:	4d 89 d0             	mov    %r10,%r8
 58a:	48 c1 e9 1a          	shr    $0x1a,%rcx
 58e:	4c 0f af c2          	imul   %rdx,%r8
 592:	48 8d ab 00 00 00 01 	lea    0x1000000(%rbx),%rbp
 599:	4c 8b bc 24 88 00 00 	mov    0x88(%rsp),%r15
 5a0:	00 
 5a1:	41 81 e3 00 f0 ff 03 	and    $0x3fff000,%r11d
 5a8:	4c 0f af cd          	imul   %rbp,%r9
 5ac:	4c 03 5c 24 30       	add    0x30(%rsp),%r11
 5b1:	48 8b 7c 24 48       	mov    0x48(%rsp),%rdi
 5b6:	81 e6 ff ff ff 03    	and    $0x3ffffff,%esi
 5bc:	48 03 74 24 20       	add    0x20(%rsp),%rsi
 5c1:	4c 8b 64 24 50       	mov    0x50(%rsp),%r12
 5c6:	4c 0f af d5          	imul   %rbp,%r10
 5ca:	48 8b 84 24 90 00 00 	mov    0x90(%rsp),%rax
 5d1:	00 
 5d2:	48 03 4c 24 28       	add    0x28(%rsp),%rcx
 5d7:	48 89 fb             	mov    %rdi,%rbx
 5da:	4d 01 c1             	add    %r8,%r9
 5dd:	4d 89 f8             	mov    %r15,%r8
 5e0:	4c 8b 74 24 58       	mov    0x58(%rsp),%r14
 5e5:	4d 89 e5             	mov    %r12,%r13
 5e8:	4d 0f af c3          	imul   %r11,%r8
 5ec:	48 0f af da          	imul   %rdx,%rbx
 5f0:	4d 01 c1             	add    %r8,%r9
 5f3:	49 89 f8             	mov    %rdi,%r8
 5f6:	4c 0f af c6          	imul   %rsi,%r8
 5fa:	4d 01 c1             	add    %r8,%r9
 5fd:	49 89 c0             	mov    %rax,%r8
 600:	4c 0f af c1          	imul   %rcx,%r8
 604:	4d 01 c1             	add    %r8,%r9
 607:	49 89 c0             	mov    %rax,%r8
 60a:	4c 0f af c5          	imul   %rbp,%r8
 60e:	49 01 d8             	add    %rbx,%r8
 611:	4c 89 e3             	mov    %r12,%rbx
 614:	49 0f af db          	imul   %r11,%rbx
 618:	4c 01 c3             	add    %r8,%rbx
 61b:	4c 8b 44 24 60       	mov    0x60(%rsp),%r8
 620:	4c 0f af c6          	imul   %rsi,%r8
 624:	49 01 d8             	add    %rbx,%r8
 627:	4c 89 f3             	mov    %r14,%rbx
 62a:	48 0f af d9          	imul   %rcx,%rbx
 62e:	49 01 d8             	add    %rbx,%r8
 631:	4c 89 fb             	mov    %r15,%rbx
 634:	48 0f af da          	imul   %rdx,%rbx
 638:	49 01 da             	add    %rbx,%r10
 63b:	48 89 c3             	mov    %rax,%rbx
 63e:	49 0f af db          	imul   %r11,%rbx
 642:	49 01 da             	add    %rbx,%r10
 645:	4c 89 e3             	mov    %r12,%rbx
 648:	48 0f af de          	imul   %rsi,%rbx
 64c:	4c 0f af ea          	imul   %rdx,%r13
 650:	48 0f af c2          	imul   %rdx,%rax
 654:	48 8b 94 24 40 01 00 	mov    0x140(%rsp),%rdx
 65b:	00 
 65c:	4c 01 d3             	add    %r10,%rbx
 65f:	4c 0f af fd          	imul   %rbp,%r15
 663:	49 89 fa             	mov    %rdi,%r10
 666:	4c 0f af d1          	imul   %rcx,%r10
 66a:	4c 0f af e1          	imul   %rcx,%r12
 66e:	4c 01 f8             	add    %r15,%rax
 671:	49 01 da             	add    %rbx,%r10
 674:	4c 89 cb             	mov    %r9,%rbx
 677:	41 81 e1 ff ff ff 03 	and    $0x3ffffff,%r9d
 67e:	48 c1 eb 1a          	shr    $0x1a,%rbx
 682:	49 01 da             	add    %rbx,%r10
 685:	48 89 fb             	mov    %rdi,%rbx
 688:	48 0f af dd          	imul   %rbp,%rbx
 68c:	49 0f af fb          	imul   %r11,%rdi
 690:	4c 01 eb             	add    %r13,%rbx
 693:	4d 89 f5             	mov    %r14,%r13
 696:	4d 0f af eb          	imul   %r11,%r13
 69a:	48 01 c7             	add    %rax,%rdi
 69d:	4c 89 d0             	mov    %r10,%rax
 6a0:	4c 0f af f6          	imul   %rsi,%r14
 6a4:	48 c1 e8 1a          	shr    $0x1a,%rax
 6a8:	49 01 dd             	add    %rbx,%r13
 6ab:	48 8b 5c 24 68       	mov    0x68(%rsp),%rbx
 6b0:	49 01 fe             	add    %rdi,%r14
 6b3:	48 0f af de          	imul   %rsi,%rbx
 6b7:	4d 01 f4             	add    %r14,%r12
 6ba:	49 01 c4             	add    %rax,%r12
 6bd:	4c 01 eb             	add    %r13,%rbx
 6c0:	4c 8b 6c 24 60       	mov    0x60(%rsp),%r13
 6c5:	4c 0f af e9          	imul   %rcx,%r13
 6c9:	48 8b 8c 24 68 01 00 	mov    0x168(%rsp),%rcx
 6d0:	00 
 6d1:	49 01 dd             	add    %rbx,%r13
 6d4:	4c 89 c3             	mov    %r8,%rbx
 6d7:	41 81 e0 ff ff ff 03 	and    $0x3ffffff,%r8d
 6de:	48 c1 eb 1a          	shr    $0x1a,%rbx
 6e2:	4c 01 eb             	add    %r13,%rbx
 6e5:	48 89 d8             	mov    %rbx,%rax
 6e8:	48 c1 e8 1a          	shr    $0x1a,%rax
 6ec:	48 8d 04 80          	lea    (%rax,%rax,4),%rax
 6f0:	49 01 c1             	add    %rax,%r9
 6f3:	4c 89 e0             	mov    %r12,%rax
 6f6:	48 c1 e8 1a          	shr    $0x1a,%rax
 6fa:	41 81 e2 ff ff ff 03 	and    $0x3ffffff,%r10d
 701:	81 e3 ff ff ff 03    	and    $0x3ffffff,%ebx
 707:	41 81 e4 ff ff ff 03 	and    $0x3ffffff,%r12d
 70e:	49 01 c0             	add    %rax,%r8
 711:	4c 89 c8             	mov    %r9,%rax
 714:	49 c1 e9 1a          	shr    $0x1a,%r9
 718:	4c 89 64 24 30       	mov    %r12,0x30(%rsp)
 71d:	25 ff ff ff 03       	and    $0x3ffffff,%eax
 722:	4d 01 ca             	add    %r9,%r10
 725:	48 89 44 24 20       	mov    %rax,0x20(%rsp)
 72a:	4c 89 c0             	mov    %r8,%rax
 72d:	49 c1 e8 1a          	shr    $0x1a,%r8
 731:	25 ff ff ff 03       	and    $0x3ffffff,%eax
 736:	4c 01 c3             	add    %r8,%rbx
 739:	4c 8d 44 24 20       	lea    0x20(%rsp),%r8
 73e:	4c 89 54 24 28       	mov    %r10,0x28(%rsp)
 743:	48 89 44 24 38       	mov    %rax,0x38(%rsp)
 748:	48 89 5c 24 40       	mov    %rbx,0x40(%rsp)
 74d:	e8 00 00 00 00       	call   752 <poly1305_do_32+0x272>
			74e: IMAGE_REL_AMD64_REL32	cf_Hacl_MAC_Poly1305_poly1305_finish
 752:	90                   	nop
 753:	48 81 c4 f8 00 00 00 	add    $0xf8,%rsp
 75a:	5b                   	pop    %rbx
 75b:	5e                   	pop    %rsi
 75c:	5f                   	pop    %rdi
 75d:	5d                   	pop    %rbp
 75e:	41 5c                	pop    %r12
 760:	41 5d                	pop    %r13
 762:	41 5e                	pop    %r14
 764:	41 5f                	pop    %r15
 766:	c3                   	ret
 767:	66 0f 1f 84 00 00 00 	nopw   0x0(%rax,%rax,1)
 76e:	00 00 
 770:	4c 8b 84 24 60 01 00 	mov    0x160(%rsp),%r8
 777:	00 
 778:	89 f2                	mov    %esi,%edx
 77a:	48 8d 4c 24 20       	lea    0x20(%rsp),%rcx
 77f:	e8 8c f8 ff ff       	call   10 <poly1305_padded_32>
 784:	e9 d6 fd ff ff       	jmp    55f <poly1305_do_32+0x7f>
 789:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)

0000000000000790 <cf_Hacl_AEAD_Chacha20Poly1305_encrypt>:
 790:	57                   	push   %rdi
 791:	56                   	push   %rsi
 792:	53                   	push   %rbx
 793:	48 83 ec 70          	sub    $0x70,%rsp
 797:	48 8b 84 24 c8 00 00 	mov    0xc8(%rsp),%rax
 79e:	00 
 79f:	48 89 44 24 20       	mov    %rax,0x20(%rsp)
 7a4:	44 89 cb             	mov    %r9d,%ebx
 7a7:	48 89 ce             	mov    %rcx,%rsi
 7aa:	48 89 d7             	mov    %rdx,%rdi
 7ad:	c7 44 24 28 01 00 00 	movl   $0x1,0x28(%rsp)
 7b4:	00 
 7b5:	4c 8b 8c 24 c0 00 00 	mov    0xc0(%rsp),%r9
 7bc:	00 
 7bd:	48 89 ca             	mov    %rcx,%rdx
 7c0:	89 d9                	mov    %ebx,%ecx
 7c2:	e8 00 00 00 00       	call   7c7 <cf_Hacl_AEAD_Chacha20Poly1305_encrypt+0x37>
			7c3: IMAGE_REL_AMD64_REL32	cf_Hacl_Chacha20_chacha20_encrypt
 7c7:	4c 8d 44 24 30       	lea    0x30(%rsp),%r8
 7cc:	48 8b 84 24 c8 00 00 	mov    0xc8(%rsp),%rax
 7d3:	00 
 7d4:	c7 44 24 28 00 00 00 	movl   $0x0,0x28(%rsp)
 7db:	00 
 7dc:	4c 8b 8c 24 c0 00 00 	mov    0xc0(%rsp),%r9
 7e3:	00 
 7e4:	66 0f ef c0          	pxor   %xmm0,%xmm0
 7e8:	4c 89 c2             	mov    %r8,%rdx
 7eb:	b9 40 00 00 00       	mov    $0x40,%ecx
 7f0:	48 89 44 24 20       	mov    %rax,0x20(%rsp)
 7f5:	0f 29 44 24 30       	movaps %xmm0,0x30(%rsp)
 7fa:	0f 29 44 24 40       	movaps %xmm0,0x40(%rsp)
 7ff:	0f 29 44 24 50       	movaps %xmm0,0x50(%rsp)
 804:	0f 29 44 24 60       	movaps %xmm0,0x60(%rsp)
 809:	e8 00 00 00 00       	call   80e <cf_Hacl_AEAD_Chacha20Poly1305_encrypt+0x7e>
			80a: IMAGE_REL_AMD64_REL32	cf_Hacl_Chacha20_chacha20_encrypt
 80e:	48 89 7c 24 28       	mov    %rdi,0x28(%rsp)
 813:	41 89 d9             	mov    %ebx,%r9d
 816:	4c 8b 84 24 b0 00 00 	mov    0xb0(%rsp),%r8
 81d:	00 
 81e:	48 89 74 24 20       	mov    %rsi,0x20(%rsp)
 823:	8b 94 24 b8 00 00 00 	mov    0xb8(%rsp),%edx
 82a:	48 8d 4c 24 30       	lea    0x30(%rsp),%rcx
 82f:	e8 ac fc ff ff       	call   4e0 <poly1305_do_32>
 834:	90                   	nop
 835:	48 83 c4 70          	add    $0x70,%rsp
 839:	5b                   	pop    %rbx
 83a:	5e                   	pop    %rsi
 83b:	5f                   	pop    %rdi
 83c:	c3                   	ret
 83d:	0f 1f 00             	nopl   (%rax)

0000000000000840 <cf_Hacl_AEAD_Chacha20Poly1305_decrypt>:
 840:	55                   	push   %rbp
 841:	57                   	push   %rdi
 842:	56                   	push   %rsi
 843:	53                   	push   %rbx
 844:	48 81 ec 88 00 00 00 	sub    $0x88,%rsp
 84b:	66 0f ef c0          	pxor   %xmm0,%xmm0
 84f:	48 8b 84 24 e0 00 00 	mov    0xe0(%rsp),%rax
 856:	00 
 857:	48 8b 9c 24 e8 00 00 	mov    0xe8(%rsp),%rbx
 85e:	00 
 85f:	48 89 44 24 20       	mov    %rax,0x20(%rsp)
 864:	44 89 c6             	mov    %r8d,%esi
 867:	4c 89 cd             	mov    %r9,%rbp
 86a:	4c 8d 44 24 40       	lea    0x40(%rsp),%r8
 86f:	4c 8b 8c 24 d8 00 00 	mov    0xd8(%rsp),%r9
 876:	00 
 877:	c7 44 24 28 00 00 00 	movl   $0x0,0x28(%rsp)
 87e:	00 
 87f:	48 89 d7             	mov    %rdx,%rdi
 882:	4c 89 c2             	mov    %r8,%rdx
 885:	48 89 8c 24 b0 00 00 	mov    %rcx,0xb0(%rsp)
 88c:	00 
 88d:	b9 40 00 00 00       	mov    $0x40,%ecx
 892:	0f 29 44 24 30       	movaps %xmm0,0x30(%rsp)
 897:	0f 29 44 24 40       	movaps %xmm0,0x40(%rsp)
 89c:	0f 29 44 24 50       	movaps %xmm0,0x50(%rsp)
 8a1:	0f 29 44 24 60       	movaps %xmm0,0x60(%rsp)
 8a6:	0f 29 44 24 70       	movaps %xmm0,0x70(%rsp)
 8ab:	e8 00 00 00 00       	call   8b0 <cf_Hacl_AEAD_Chacha20Poly1305_decrypt+0x70>
			8ac: IMAGE_REL_AMD64_REL32	cf_Hacl_Chacha20_chacha20_encrypt
 8b0:	48 8d 44 24 30       	lea    0x30(%rsp),%rax
 8b5:	41 89 f1             	mov    %esi,%r9d
 8b8:	49 89 e8             	mov    %rbp,%r8
 8bb:	48 89 44 24 28       	mov    %rax,0x28(%rsp)
 8c0:	8b 94 24 d0 00 00 00 	mov    0xd0(%rsp),%edx
 8c7:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
 8cc:	48 89 7c 24 20       	mov    %rdi,0x20(%rsp)
 8d1:	e8 0a fc ff ff       	call   4e0 <poly1305_do_32>
 8d6:	0f b6 13             	movzbl (%rbx),%edx
 8d9:	0f b6 4c 24 30       	movzbl 0x30(%rsp),%ecx
 8de:	e8 1d f7 ff ff       	call   0 <FStar_UInt8_eq_mask>
 8e3:	0f b6 53 01          	movzbl 0x1(%rbx),%edx
 8e7:	0f b6 4c 24 31       	movzbl 0x31(%rsp),%ecx
 8ec:	41 89 c2             	mov    %eax,%r10d
 8ef:	e8 0c f7 ff ff       	call   0 <FStar_UInt8_eq_mask>
 8f4:	0f b6 53 02          	movzbl 0x2(%rbx),%edx
 8f8:	0f b6 4c 24 32       	movzbl 0x32(%rsp),%ecx
 8fd:	41 21 c2             	and    %eax,%r10d
 900:	e8 fb f6 ff ff       	call   0 <FStar_UInt8_eq_mask>
 905:	0f b6 53 03          	movzbl 0x3(%rbx),%edx
 909:	0f b6 4c 24 33       	movzbl 0x33(%rsp),%ecx
 90e:	41 21 c2             	and    %eax,%r10d
 911:	e8 ea f6 ff ff       	call   0 <FStar_UInt8_eq_mask>
 916:	0f b6 53 04          	movzbl 0x4(%rbx),%edx
 91a:	0f b6 4c 24 34       	movzbl 0x34(%rsp),%ecx
 91f:	41 21 c2             	and    %eax,%r10d
 922:	e8 d9 f6 ff ff       	call   0 <FStar_UInt8_eq_mask>
 927:	0f b6 53 05          	movzbl 0x5(%rbx),%edx
 92b:	0f b6 4c 24 35       	movzbl 0x35(%rsp),%ecx
 930:	41 21 c2             	and    %eax,%r10d
 933:	e8 c8 f6 ff ff       	call   0 <FStar_UInt8_eq_mask>
 938:	0f b6 53 06          	movzbl 0x6(%rbx),%edx
 93c:	0f b6 4c 24 36       	movzbl 0x36(%rsp),%ecx
 941:	41 21 c2             	and    %eax,%r10d
 944:	e8 b7 f6 ff ff       	call   0 <FStar_UInt8_eq_mask>
 949:	0f b6 53 07          	movzbl 0x7(%rbx),%edx
 94d:	0f b6 4c 24 37       	movzbl 0x37(%rsp),%ecx
 952:	41 21 c2             	and    %eax,%r10d
 955:	e8 a6 f6 ff ff       	call   0 <FStar_UInt8_eq_mask>
 95a:	0f b6 53 08          	movzbl 0x8(%rbx),%edx
 95e:	0f b6 4c 24 38       	movzbl 0x38(%rsp),%ecx
 963:	41 21 c2             	and    %eax,%r10d
 966:	e8 95 f6 ff ff       	call   0 <FStar_UInt8_eq_mask>
 96b:	0f b6 53 09          	movzbl 0x9(%rbx),%edx
 96f:	0f b6 4c 24 39       	movzbl 0x39(%rsp),%ecx
 974:	41 21 c2             	and    %eax,%r10d
 977:	e8 84 f6 ff ff       	call   0 <FStar_UInt8_eq_mask>
 97c:	0f b6 53 0a          	movzbl 0xa(%rbx),%edx
 980:	0f b6 4c 24 3a       	movzbl 0x3a(%rsp),%ecx
 985:	41 21 c2             	and    %eax,%r10d
 988:	e8 73 f6 ff ff       	call   0 <FStar_UInt8_eq_mask>
 98d:	0f b6 53 0b          	movzbl 0xb(%rbx),%edx
 991:	0f b6 4c 24 3b       	movzbl 0x3b(%rsp),%ecx
 996:	41 21 c2             	and    %eax,%r10d
 999:	e8 62 f6 ff ff       	call   0 <FStar_UInt8_eq_mask>
 99e:	0f b6 53 0c          	movzbl 0xc(%rbx),%edx
 9a2:	0f b6 4c 24 3c       	movzbl 0x3c(%rsp),%ecx
 9a7:	41 21 c2             	and    %eax,%r10d
 9aa:	e8 51 f6 ff ff       	call   0 <FStar_UInt8_eq_mask>
 9af:	0f b6 53 0d          	movzbl 0xd(%rbx),%edx
 9b3:	0f b6 4c 24 3d       	movzbl 0x3d(%rsp),%ecx
 9b8:	41 21 c2             	and    %eax,%r10d
 9bb:	e8 40 f6 ff ff       	call   0 <FStar_UInt8_eq_mask>
 9c0:	0f b6 53 0e          	movzbl 0xe(%rbx),%edx
 9c4:	0f b6 4c 24 3e       	movzbl 0x3e(%rsp),%ecx
 9c9:	41 21 c2             	and    %eax,%r10d
 9cc:	e8 2f f6 ff ff       	call   0 <FStar_UInt8_eq_mask>
 9d1:	0f b6 53 0f          	movzbl 0xf(%rbx),%edx
 9d5:	0f b6 4c 24 3f       	movzbl 0x3f(%rsp),%ecx
 9da:	41 21 c2             	and    %eax,%r10d
 9dd:	e8 1e f6 ff ff       	call   0 <FStar_UInt8_eq_mask>
 9e2:	41 21 c2             	and    %eax,%r10d
 9e5:	b8 01 00 00 00       	mov    $0x1,%eax
 9ea:	41 80 fa ff          	cmp    $0xff,%r10b
 9ee:	74 10                	je     a00 <cf_Hacl_AEAD_Chacha20Poly1305_decrypt+0x1c0>
 9f0:	48 81 c4 88 00 00 00 	add    $0x88,%rsp
 9f7:	5b                   	pop    %rbx
 9f8:	5e                   	pop    %rsi
 9f9:	5f                   	pop    %rdi
 9fa:	5d                   	pop    %rbp
 9fb:	c3                   	ret
 9fc:	0f 1f 40 00          	nopl   0x0(%rax)
 a00:	48 8b 84 24 e0 00 00 	mov    0xe0(%rsp),%rax
 a07:	00 
 a08:	49 89 f8             	mov    %rdi,%r8
 a0b:	89 f1                	mov    %esi,%ecx
 a0d:	c7 44 24 28 01 00 00 	movl   $0x1,0x28(%rsp)
 a14:	00 
 a15:	4c 8b 8c 24 d8 00 00 	mov    0xd8(%rsp),%r9
 a1c:	00 
 a1d:	48 8b 94 24 b0 00 00 	mov    0xb0(%rsp),%rdx
 a24:	00 
 a25:	48 89 44 24 20       	mov    %rax,0x20(%rsp)
 a2a:	e8 00 00 00 00       	call   a2f <cf_Hacl_AEAD_Chacha20Poly1305_decrypt+0x1ef>
			a2b: IMAGE_REL_AMD64_REL32	cf_Hacl_Chacha20_chacha20_encrypt
 a2f:	31 c0                	xor    %eax,%eax
 a31:	48 81 c4 88 00 00 00 	add    $0x88,%rsp
 a38:	5b                   	pop    %rbx
 a39:	5e                   	pop    %rsi
 a3a:	5f                   	pop    %rdi
 a3b:	5d                   	pop    %rbp
 a3c:	c3                   	ret
 a3d:	90                   	nop
 a3e:	90                   	nop
 a3f:	90                   	nop
