
H:\code\Projects\CryptoLab\audits\independent-2026-12-06\reproductions\ct-clang-aes.obj:     file format pe-x86-64


Disassembly of section .text:

0000000000000000 <br_aes_ct64_bitslice_Sbox>:
   0:	41 57                	push   %r15
   2:	41 56                	push   %r14
   4:	41 55                	push   %r13
   6:	41 54                	push   %r12
   8:	56                   	push   %rsi
   9:	57                   	push   %rdi
   a:	55                   	push   %rbp
   b:	53                   	push   %rbx
   c:	48 81 ec 80 00 00 00 	sub    $0x80,%rsp
  13:	48 8b 51 38          	mov    0x38(%rcx),%rdx
  17:	48 89 54 24 30       	mov    %rdx,0x30(%rsp)
  1c:	48 8b 41 30          	mov    0x30(%rcx),%rax
  20:	4c 8b 49 20          	mov    0x20(%rcx),%r9
  24:	48 8b 59 10          	mov    0x10(%rcx),%rbx
  28:	4c 8b 01             	mov    (%rcx),%r8
  2b:	4c 89 44 24 28       	mov    %r8,0x28(%rsp)
  30:	4c 8b 69 08          	mov    0x8(%rcx),%r13
  34:	49 89 ca             	mov    %rcx,%r10
  37:	48 89 d9             	mov    %rbx,%rcx
  3a:	4c 31 c9             	xor    %r9,%rcx
  3d:	48 89 ce             	mov    %rcx,%rsi
  40:	4c 89 e9             	mov    %r13,%rcx
  43:	48 31 d1             	xor    %rdx,%rcx
  46:	49 89 cb             	mov    %rcx,%r11
  49:	48 89 4c 24 08       	mov    %rcx,0x8(%rsp)
  4e:	48 89 d9             	mov    %rbx,%rcx
  51:	48 31 d1             	xor    %rdx,%rcx
  54:	49 89 cf             	mov    %rcx,%r15
  57:	4d 8b 62 28          	mov    0x28(%r10),%r12
  5b:	4c 89 d7             	mov    %r10,%rdi
  5e:	4c 89 54 24 78       	mov    %r10,0x78(%rsp)
  63:	49 31 c4             	xor    %rax,%r12
  66:	4d 89 c2             	mov    %r8,%r10
  69:	4d 31 e2             	xor    %r12,%r10
  6c:	4d 89 d0             	mov    %r10,%r8
  6f:	4c 89 14 24          	mov    %r10,(%rsp)
  73:	4d 31 c8             	xor    %r9,%r8
  76:	4c 89 44 24 18       	mov    %r8,0x18(%rsp)
  7b:	49 31 d1             	xor    %rdx,%r9
  7e:	4d 89 d8             	mov    %r11,%r8
  81:	49 31 f0             	xor    %rsi,%r8
  84:	48 89 74 24 70       	mov    %rsi,0x70(%rsp)
  89:	48 8b 4f 18          	mov    0x18(%rdi),%rcx
  8d:	4c 31 c1             	xor    %r8,%rcx
  90:	4c 89 c7             	mov    %r8,%rdi
  93:	4c 89 44 24 48       	mov    %r8,0x48(%rsp)
  98:	48 31 cb             	xor    %rcx,%rbx
  9b:	48 31 c1             	xor    %rax,%rcx
  9e:	48 89 dd             	mov    %rbx,%rbp
  a1:	4c 31 e5             	xor    %r12,%rbp
  a4:	49 89 ce             	mov    %rcx,%r14
  a7:	4d 31 ce             	xor    %r9,%r14
  aa:	4c 89 4c 24 68       	mov    %r9,0x68(%rsp)
  af:	48 89 e8             	mov    %rbp,%rax
  b2:	4c 31 f0             	xor    %r14,%rax
  b5:	49 89 c0             	mov    %rax,%r8
  b8:	48 89 44 24 60       	mov    %rax,0x60(%rsp)
  bd:	4c 89 f0             	mov    %r14,%rax
  c0:	4c 21 c8             	and    %r9,%rax
  c3:	4d 89 c1             	mov    %r8,%r9
  c6:	49 21 f1             	and    %rsi,%r9
  c9:	49 31 c1             	xor    %rax,%r9
  cc:	49 89 e8             	mov    %rbp,%r8
  cf:	4c 89 fa             	mov    %r15,%rdx
  d2:	4d 21 f8             	and    %r15,%r8
  d5:	49 31 c0             	xor    %rax,%r8
  d8:	4d 89 eb             	mov    %r13,%r11
  db:	4d 31 d3             	xor    %r10,%r11
  de:	4c 89 5c 24 40       	mov    %r11,0x40(%rsp)
  e3:	4d 89 dd             	mov    %r11,%r13
  e6:	4d 31 fd             	xor    %r15,%r13
  e9:	4c 89 6c 24 50       	mov    %r13,0x50(%rsp)
  ee:	4c 89 7c 24 58       	mov    %r15,0x58(%rsp)
  f3:	48 89 d8             	mov    %rbx,%rax
  f6:	48 89 5c 24 10       	mov    %rbx,0x10(%rsp)
  fb:	49 89 df             	mov    %rbx,%r15
  fe:	48 8b 74 24 28       	mov    0x28(%rsp),%rsi
 103:	49 31 f7             	xor    %rsi,%r15
 106:	4c 89 7c 24 20       	mov    %r15,0x20(%rsp)
 10b:	48 21 f8             	and    %rdi,%rax
 10e:	4d 89 fa             	mov    %r15,%r10
 111:	4d 21 ea             	and    %r13,%r10
 114:	48 31 c1             	xor    %rax,%rcx
 117:	4c 31 d1             	xor    %r10,%rcx
 11a:	4c 8b 6c 24 18       	mov    0x18(%rsp),%r13
 11f:	49 21 f5             	and    %rsi,%r13
 122:	49 31 d5             	xor    %rdx,%r13
 125:	49 31 ed             	xor    %rbp,%r13
 128:	49 31 c5             	xor    %rax,%r13
 12b:	4d 31 f4             	xor    %r14,%r12
 12e:	4d 89 e2             	mov    %r12,%r10
 131:	48 8b 54 24 08       	mov    0x8(%rsp),%rdx
 136:	49 21 d2             	and    %rdx,%r10
 139:	4c 89 d8             	mov    %r11,%rax
 13c:	48 8b 3c 24          	mov    (%rsp),%rdi
 140:	48 21 f8             	and    %rdi,%rax
 143:	4c 31 c9             	xor    %r9,%rcx
 146:	4c 31 e0             	xor    %r12,%rax
 149:	4c 31 d0             	xor    %r10,%rax
 14c:	48 31 d0             	xor    %rdx,%rax
 14f:	4c 31 c8             	xor    %r9,%rax
 152:	49 89 f9             	mov    %rdi,%r9
 155:	48 8b 54 24 30       	mov    0x30(%rsp),%rdx
 15a:	49 31 d1             	xor    %rdx,%r9
 15d:	4c 89 4c 24 38       	mov    %r9,0x38(%rsp)
 162:	49 31 d2             	xor    %rdx,%r10
 165:	4d 89 f7             	mov    %r14,%r15
 168:	49 31 f7             	xor    %rsi,%r15
 16b:	4c 89 fa             	mov    %r15,%rdx
 16e:	4c 21 ca             	and    %r9,%rdx
 171:	4c 31 e2             	xor    %r12,%rdx
 174:	49 31 d2             	xor    %rdx,%r10
 177:	4d 31 c5             	xor    %r8,%r13
 17a:	4d 31 c2             	xor    %r8,%r10
 17d:	48 89 ca             	mov    %rcx,%rdx
 180:	4c 31 ea             	xor    %r13,%rdx
 183:	48 21 c1             	and    %rax,%rcx
 186:	4d 89 d0             	mov    %r10,%r8
 189:	49 31 c8             	xor    %rcx,%r8
 18c:	4d 89 c1             	mov    %r8,%r9
 18f:	49 21 d1             	and    %rdx,%r9
 192:	4d 31 e9             	xor    %r13,%r9
 195:	4d 89 d3             	mov    %r10,%r11
 198:	49 31 c3             	xor    %rax,%r11
 19b:	49 31 cd             	xor    %rcx,%r13
 19e:	4d 21 dd             	and    %r11,%r13
 1a1:	4c 89 eb             	mov    %r13,%rbx
 1a4:	49 31 cd             	xor    %rcx,%r13
 1a7:	4c 31 d3             	xor    %r10,%rbx
 1aa:	4d 21 d5             	and    %r10,%r13
 1ad:	4c 31 e8             	xor    %r13,%rax
 1b0:	4d 31 c5             	xor    %r8,%r13
 1b3:	4d 21 cd             	and    %r9,%r13
 1b6:	49 31 d5             	xor    %rdx,%r13
 1b9:	48 21 44 24 10       	and    %rax,0x10(%rsp)
 1be:	49 89 c3             	mov    %rax,%r11
 1c1:	48 23 44 24 48       	and    0x48(%rsp),%rax
 1c6:	49 31 db             	xor    %rbx,%r11
 1c9:	4c 89 e9             	mov    %r13,%rcx
 1cc:	4c 31 d9             	xor    %r11,%rcx
 1cf:	4c 21 5c 24 20       	and    %r11,0x20(%rsp)
 1d4:	4c 23 5c 24 50       	and    0x50(%rsp),%r11
 1d9:	4d 89 c8             	mov    %r9,%r8
 1dc:	49 31 d8             	xor    %rbx,%r8
 1df:	48 89 f2             	mov    %rsi,%rdx
 1e2:	48 21 da             	and    %rbx,%rdx
 1e5:	48 23 5c 24 18       	and    0x18(%rsp),%rbx
 1ea:	4d 89 ea             	mov    %r13,%r10
 1ed:	4d 31 ca             	xor    %r9,%r10
 1f0:	4d 21 d4             	and    %r10,%r12
 1f3:	4c 23 54 24 08       	and    0x8(%rsp),%r10
 1f8:	4c 21 ef             	and    %r13,%rdi
 1fb:	48 89 3c 24          	mov    %rdi,(%rsp)
 1ff:	4c 23 6c 24 40       	and    0x40(%rsp),%r13
 204:	4d 21 cf             	and    %r9,%r15
 207:	4c 23 4c 24 38       	and    0x38(%rsp),%r9
 20c:	48 89 ce             	mov    %rcx,%rsi
 20f:	4c 31 c6             	xor    %r8,%rsi
 212:	4d 21 c6             	and    %r8,%r14
 215:	4c 23 44 24 68       	and    0x68(%rsp),%r8
 21a:	48 8b 7c 24 60       	mov    0x60(%rsp),%rdi
 21f:	48 21 f7             	and    %rsi,%rdi
 222:	48 23 74 24 70       	and    0x70(%rsp),%rsi
 227:	48 21 cd             	and    %rcx,%rbp
 22a:	48 23 4c 24 58       	and    0x58(%rsp),%rcx
 22f:	4c 31 db             	xor    %r11,%rbx
 232:	49 31 c3             	xor    %rax,%r11
 235:	4d 31 fd             	xor    %r15,%r13
 238:	4c 89 d0             	mov    %r10,%rax
 23b:	48 31 d0             	xor    %rdx,%rax
 23e:	49 31 d7             	xor    %rdx,%r15
 241:	48 8b 54 24 10       	mov    0x10(%rsp),%rdx
 246:	4c 31 e2             	xor    %r12,%rdx
 249:	4d 31 e6             	xor    %r12,%r14
 24c:	48 31 fd             	xor    %rdi,%rbp
 24f:	49 31 fe             	xor    %rdi,%r14
 252:	49 31 f0             	xor    %rsi,%r8
 255:	48 31 d0             	xor    %rdx,%rax
 258:	49 89 d4             	mov    %rdx,%r12
 25b:	49 31 c1             	xor    %rax,%r9
 25e:	4c 31 e8             	xor    %r13,%rax
 261:	4c 31 c0             	xor    %r8,%rax
 264:	48 8b 3c 24          	mov    (%rsp),%rdi
 268:	49 31 f8             	xor    %rdi,%r8
 26b:	4c 31 c5             	xor    %r8,%rbp
 26e:	4d 31 d8             	xor    %r11,%r8
 271:	4c 31 f7             	xor    %r14,%rdi
 274:	48 89 fa             	mov    %rdi,%rdx
 277:	48 8b 7c 24 20       	mov    0x20(%rsp),%rdi
 27c:	4c 31 c7             	xor    %r8,%rdi
 27f:	4d 31 f0             	xor    %r14,%r8
 282:	4d 31 ea             	xor    %r13,%r10
 285:	49 31 e9             	xor    %rbp,%r9
 288:	49 31 ea             	xor    %rbp,%r10
 28b:	49 31 fc             	xor    %rdi,%r12
 28e:	4c 31 ff             	xor    %r15,%rdi
 291:	48 31 f1             	xor    %rsi,%rcx
 294:	4c 31 cb             	xor    %r9,%rbx
 297:	48 31 d1             	xor    %rdx,%rcx
 29a:	4c 31 c9             	xor    %r9,%rcx
 29d:	4c 8b 4c 24 78       	mov    0x78(%rsp),%r9
 2a2:	4d 89 41 38          	mov    %r8,0x38(%r9)
 2a6:	49 89 d0             	mov    %rdx,%r8
 2a9:	4d 31 e0             	xor    %r12,%r8
 2ac:	49 f7 d0             	not    %r8
 2af:	4d 89 41 30          	mov    %r8,0x30(%r9)
 2b3:	48 f7 d1             	not    %rcx
 2b6:	49 89 49 28          	mov    %rcx,0x28(%r9)
 2ba:	4d 89 61 20          	mov    %r12,0x20(%r9)
 2be:	49 89 79 18          	mov    %rdi,0x18(%r9)
 2c2:	49 89 59 10          	mov    %rbx,0x10(%r9)
 2c6:	49 f7 d2             	not    %r10
 2c9:	4d 89 51 08          	mov    %r10,0x8(%r9)
 2cd:	48 f7 d0             	not    %rax
 2d0:	49 89 01             	mov    %rax,(%r9)
 2d3:	48 81 c4 80 00 00 00 	add    $0x80,%rsp
 2da:	5b                   	pop    %rbx
 2db:	5d                   	pop    %rbp
 2dc:	5f                   	pop    %rdi
 2dd:	5e                   	pop    %rsi
 2de:	41 5c                	pop    %r12
 2e0:	41 5d                	pop    %r13
 2e2:	41 5e                	pop    %r14
 2e4:	41 5f                	pop    %r15
 2e6:	c3                   	ret
 2e7:	66 0f 1f 84 00 00 00 	nopw   0x0(%rax,%rax,1)
 2ee:	00 00 

00000000000002f0 <br_aes_ct64_ortho>:
 2f0:	41 57                	push   %r15
 2f2:	41 56                	push   %r14
 2f4:	41 55                	push   %r13
 2f6:	41 54                	push   %r12
 2f8:	56                   	push   %rsi
 2f9:	57                   	push   %rdi
 2fa:	53                   	push   %rbx
 2fb:	48 8b 01             	mov    (%rcx),%rax
 2fe:	4c 8b 51 08          	mov    0x8(%rcx),%r10
 302:	48 bf 55 55 55 55 55 	movabs $0x5555555555555555,%rdi
 309:	55 55 55 
 30c:	48 89 c2             	mov    %rax,%rdx
 30f:	48 21 fa             	and    %rdi,%rdx
 312:	49 b9 55 55 55 55 55 	movabs $0xd555555555555555,%r9
 319:	55 55 d5 
 31c:	4d 89 d0             	mov    %r10,%r8
 31f:	4d 21 c8             	and    %r9,%r8
 322:	4a 8d 34 42          	lea    (%rdx,%r8,2),%rsi
 326:	48 d1 e8             	shr    $1,%rax
 329:	48 21 f8             	and    %rdi,%rax
 32c:	49 be aa aa aa aa aa 	movabs $0xaaaaaaaaaaaaaaaa,%r14
 333:	aa aa aa 
 336:	4d 21 f2             	and    %r14,%r10
 339:	49 09 c2             	or     %rax,%r10
 33c:	4c 8b 41 10          	mov    0x10(%rcx),%r8
 340:	48 8b 41 18          	mov    0x18(%rcx),%rax
 344:	4c 89 c2             	mov    %r8,%rdx
 347:	48 21 fa             	and    %rdi,%rdx
 34a:	49 89 c3             	mov    %rax,%r11
 34d:	4d 21 cb             	and    %r9,%r11
 350:	4a 8d 14 5a          	lea    (%rdx,%r11,2),%rdx
 354:	49 d1 e8             	shr    $1,%r8
 357:	49 21 f8             	and    %rdi,%r8
 35a:	4c 21 f0             	and    %r14,%rax
 35d:	4c 09 c0             	or     %r8,%rax
 360:	4c 8b 41 20          	mov    0x20(%rcx),%r8
 364:	4c 8b 59 28          	mov    0x28(%rcx),%r11
 368:	4c 89 c3             	mov    %r8,%rbx
 36b:	48 21 fb             	and    %rdi,%rbx
 36e:	4d 89 df             	mov    %r11,%r15
 371:	4d 21 cf             	and    %r9,%r15
 374:	4a 8d 1c 7b          	lea    (%rbx,%r15,2),%rbx
 378:	49 d1 e8             	shr    $1,%r8
 37b:	49 21 f8             	and    %rdi,%r8
 37e:	4d 21 f3             	and    %r14,%r11
 381:	4d 09 c3             	or     %r8,%r11
 384:	4c 8b 79 30          	mov    0x30(%rcx),%r15
 388:	4c 8b 41 38          	mov    0x38(%rcx),%r8
 38c:	4d 89 fc             	mov    %r15,%r12
 38f:	49 21 fc             	and    %rdi,%r12
 392:	4d 21 c1             	and    %r8,%r9
 395:	4f 8d 0c 4c          	lea    (%r12,%r9,2),%r9
 399:	49 d1 ef             	shr    $1,%r15
 39c:	49 21 ff             	and    %rdi,%r15
 39f:	4d 21 f0             	and    %r14,%r8
 3a2:	4d 09 f8             	or     %r15,%r8
 3a5:	49 be 33 33 33 33 33 	movabs $0x3333333333333333,%r14
 3ac:	33 33 33 
 3af:	48 89 f7             	mov    %rsi,%rdi
 3b2:	4c 21 f7             	and    %r14,%rdi
 3b5:	49 bf 33 33 33 33 33 	movabs $0xf333333333333333,%r15
 3bc:	33 33 f3 
 3bf:	49 89 d4             	mov    %rdx,%r12
 3c2:	4d 21 fc             	and    %r15,%r12
 3c5:	4a 8d 3c a7          	lea    (%rdi,%r12,4),%rdi
 3c9:	48 c1 ee 02          	shr    $0x2,%rsi
 3cd:	4c 21 f6             	and    %r14,%rsi
 3d0:	49 bc cc cc cc cc cc 	movabs $0xcccccccccccccccc,%r12
 3d7:	cc cc cc 
 3da:	4c 21 e2             	and    %r12,%rdx
 3dd:	48 09 f2             	or     %rsi,%rdx
 3e0:	4c 89 d6             	mov    %r10,%rsi
 3e3:	4c 21 f6             	and    %r14,%rsi
 3e6:	49 89 c5             	mov    %rax,%r13
 3e9:	4d 21 fd             	and    %r15,%r13
 3ec:	4a 8d 34 ae          	lea    (%rsi,%r13,4),%rsi
 3f0:	49 c1 ea 02          	shr    $0x2,%r10
 3f4:	4d 21 f2             	and    %r14,%r10
 3f7:	4c 21 e0             	and    %r12,%rax
 3fa:	4c 09 d0             	or     %r10,%rax
 3fd:	49 89 da             	mov    %rbx,%r10
 400:	4d 21 f2             	and    %r14,%r10
 403:	4d 89 cd             	mov    %r9,%r13
 406:	4d 21 fd             	and    %r15,%r13
 409:	4f 8d 2c aa          	lea    (%r10,%r13,4),%r13
 40d:	48 c1 eb 02          	shr    $0x2,%rbx
 411:	4c 21 f3             	and    %r14,%rbx
 414:	4d 21 e1             	and    %r12,%r9
 417:	49 09 d9             	or     %rbx,%r9
 41a:	4d 89 da             	mov    %r11,%r10
 41d:	4d 21 f2             	and    %r14,%r10
 420:	4d 21 c7             	and    %r8,%r15
 423:	4b 8d 1c ba          	lea    (%r10,%r15,4),%rbx
 427:	49 c1 eb 02          	shr    $0x2,%r11
 42b:	4d 21 f3             	and    %r14,%r11
 42e:	4d 21 e0             	and    %r12,%r8
 431:	4d 09 d8             	or     %r11,%r8
 434:	49 ba 0f 0f 0f 0f 0f 	movabs $0xf0f0f0f0f0f0f0f,%r10
 43b:	0f 0f 0f 
 43e:	49 89 fe             	mov    %rdi,%r14
 441:	4d 21 d6             	and    %r10,%r14
 444:	4d 89 ef             	mov    %r13,%r15
 447:	49 c1 e7 04          	shl    $0x4,%r15
 44b:	49 bb f0 f0 f0 f0 f0 	movabs $0xf0f0f0f0f0f0f0f0,%r11
 452:	f0 f0 f0 
 455:	4d 21 df             	and    %r11,%r15
 458:	4d 09 f7             	or     %r14,%r15
 45b:	4c 89 39             	mov    %r15,(%rcx)
 45e:	48 c1 ef 04          	shr    $0x4,%rdi
 462:	4c 21 d7             	and    %r10,%rdi
 465:	4d 21 dd             	and    %r11,%r13
 468:	49 09 fd             	or     %rdi,%r13
 46b:	4c 89 69 20          	mov    %r13,0x20(%rcx)
 46f:	48 89 f7             	mov    %rsi,%rdi
 472:	4c 21 d7             	and    %r10,%rdi
 475:	49 89 de             	mov    %rbx,%r14
 478:	49 c1 e6 04          	shl    $0x4,%r14
 47c:	4d 21 de             	and    %r11,%r14
 47f:	49 09 fe             	or     %rdi,%r14
 482:	4c 89 71 08          	mov    %r14,0x8(%rcx)
 486:	48 c1 ee 04          	shr    $0x4,%rsi
 48a:	4c 21 d6             	and    %r10,%rsi
 48d:	4c 21 db             	and    %r11,%rbx
 490:	48 09 f3             	or     %rsi,%rbx
 493:	48 89 59 28          	mov    %rbx,0x28(%rcx)
 497:	48 89 d6             	mov    %rdx,%rsi
 49a:	4c 21 d6             	and    %r10,%rsi
 49d:	4c 89 cf             	mov    %r9,%rdi
 4a0:	48 c1 e7 04          	shl    $0x4,%rdi
 4a4:	4c 21 df             	and    %r11,%rdi
 4a7:	48 09 f7             	or     %rsi,%rdi
 4aa:	48 89 79 10          	mov    %rdi,0x10(%rcx)
 4ae:	48 c1 ea 04          	shr    $0x4,%rdx
 4b2:	4c 21 d2             	and    %r10,%rdx
 4b5:	4d 21 d9             	and    %r11,%r9
 4b8:	49 09 d1             	or     %rdx,%r9
 4bb:	4c 89 49 30          	mov    %r9,0x30(%rcx)
 4bf:	48 89 c2             	mov    %rax,%rdx
 4c2:	4c 21 d2             	and    %r10,%rdx
 4c5:	4d 89 c1             	mov    %r8,%r9
 4c8:	49 c1 e1 04          	shl    $0x4,%r9
 4cc:	4d 21 d9             	and    %r11,%r9
 4cf:	49 09 d1             	or     %rdx,%r9
 4d2:	4c 89 49 18          	mov    %r9,0x18(%rcx)
 4d6:	48 c1 e8 04          	shr    $0x4,%rax
 4da:	4c 21 d0             	and    %r10,%rax
 4dd:	4d 21 d8             	and    %r11,%r8
 4e0:	49 09 c0             	or     %rax,%r8
 4e3:	4c 89 41 38          	mov    %r8,0x38(%rcx)
 4e7:	5b                   	pop    %rbx
 4e8:	5f                   	pop    %rdi
 4e9:	5e                   	pop    %rsi
 4ea:	41 5c                	pop    %r12
 4ec:	41 5d                	pop    %r13
 4ee:	41 5e                	pop    %r14
 4f0:	41 5f                	pop    %r15
 4f2:	c3                   	ret
 4f3:	66 66 66 66 2e 0f 1f 	data16 data16 data16 cs nopw 0x0(%rax,%rax,1)
 4fa:	84 00 00 00 00 00 

0000000000000500 <br_aes_ct64_interleave_in>:
 500:	f3 41 0f 7e 00       	movq   (%r8),%xmm0
 505:	66 0f ef c9          	pxor   %xmm1,%xmm1
 509:	66 0f 62 c1          	punpckldq %xmm1,%xmm0
 50d:	f3 41 0f 7e 50 08    	movq   0x8(%r8),%xmm2
 513:	66 0f 62 d1          	punpckldq %xmm1,%xmm2
 517:	66 0f 6f c8          	movdqa %xmm0,%xmm1
 51b:	66 0f 73 f1 10       	psllq  $0x10,%xmm1
 520:	66 0f eb c8          	por    %xmm0,%xmm1
 524:	66 0f 6f c2          	movdqa %xmm2,%xmm0
 528:	66 0f 73 f0 10       	psllq  $0x10,%xmm0
 52d:	66 0f eb c2          	por    %xmm2,%xmm0
 531:	66 0f 6f 15 00 00 00 	movdqa 0x0(%rip),%xmm2        # 539 <br_aes_ct64_interleave_in+0x39>
 538:	00 
			535: IMAGE_REL_AMD64_REL32	__xmm@0000ffff0000ffff0000ffff0000ffff
 539:	66 0f db ca          	pand   %xmm2,%xmm1
 53d:	66 0f db d0          	pand   %xmm0,%xmm2
 541:	66 0f 6f d9          	movdqa %xmm1,%xmm3
 545:	66 0f 73 f3 08       	psllq  $0x8,%xmm3
 54a:	66 0f eb d9          	por    %xmm1,%xmm3
 54e:	66 0f 72 f0 10       	pslld  $0x10,%xmm0
 553:	66 0f 73 f2 08       	psllq  $0x8,%xmm2
 558:	66 0f eb d0          	por    %xmm0,%xmm2
 55c:	66 0f 6f 05 00 00 00 	movdqa 0x0(%rip),%xmm0        # 564 <br_aes_ct64_interleave_in+0x64>
 563:	00 
			560: IMAGE_REL_AMD64_REL32	__xmm@00ff00ff00ff00ff00ff00ff00ff00ff
 564:	66 0f db d8          	pand   %xmm0,%xmm3
 568:	66 0f df c2          	pandn  %xmm2,%xmm0
 56c:	66 0f eb c3          	por    %xmm3,%xmm0
 570:	66 0f d6 01          	movq   %xmm0,(%rcx)
 574:	66 0f 70 c0 ee       	pshufd $0xee,%xmm0,%xmm0
 579:	66 0f d6 02          	movq   %xmm0,(%rdx)
 57d:	c3                   	ret
 57e:	66 90                	xchg   %ax,%ax

0000000000000580 <br_aes_ct64_interleave_out>:
 580:	66 49 0f 6e c0       	movq   %r8,%xmm0
 585:	66 48 0f 6e ca       	movq   %rdx,%xmm1
 58a:	66 0f 6c c8          	punpcklqdq %xmm0,%xmm1
 58e:	66 0f 6f 05 00 00 00 	movdqa 0x0(%rip),%xmm0        # 596 <br_aes_ct64_interleave_out+0x16>
 595:	00 
			592: IMAGE_REL_AMD64_REL32	__xmm@00ff00ff00ff00ff00ff00ff00ff00ff
 596:	66 0f db c1          	pand   %xmm1,%xmm0
 59a:	66 0f 71 d1 08       	psrlw  $0x8,%xmm1
 59f:	66 0f 6f d1          	movdqa %xmm1,%xmm2
 5a3:	66 0f 73 d2 08       	psrlq  $0x8,%xmm2
 5a8:	66 0f 6f d8          	movdqa %xmm0,%xmm3
 5ac:	66 0f 73 d3 08       	psrlq  $0x8,%xmm3
 5b1:	66 0f eb d8          	por    %xmm0,%xmm3
 5b5:	66 0f eb d1          	por    %xmm1,%xmm2
 5b9:	66 0f 6f 05 00 00 00 	movdqa 0x0(%rip),%xmm0        # 5c1 <br_aes_ct64_interleave_out+0x41>
 5c0:	00 
			5bd: IMAGE_REL_AMD64_REL32	__xmm@0000ffff0000ffff0000ffff0000ffff
 5c1:	66 0f db d0          	pand   %xmm0,%xmm2
 5c5:	66 0f db d8          	pand   %xmm0,%xmm3
 5c9:	66 0f 6f c3          	movdqa %xmm3,%xmm0
 5cd:	66 0f 73 d0 10       	psrlq  $0x10,%xmm0
 5d2:	66 0f 6f ca          	movdqa %xmm2,%xmm1
 5d6:	66 0f 73 d1 10       	psrlq  $0x10,%xmm1
 5db:	66 0f eb ca          	por    %xmm2,%xmm1
 5df:	66 0f eb c3          	por    %xmm3,%xmm0
 5e3:	0f c6 c1 88          	shufps $0x88,%xmm1,%xmm0
 5e7:	0f 11 01             	movups %xmm0,(%rcx)
 5ea:	c3                   	ret
 5eb:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)

00000000000005f0 <br_aes_ct64_keysched>:
 5f0:	41 57                	push   %r15
 5f2:	41 56                	push   %r14
 5f4:	41 55                	push   %r13
 5f6:	41 54                	push   %r12
 5f8:	56                   	push   %rsi
 5f9:	57                   	push   %rdi
 5fa:	55                   	push   %rbp
 5fb:	53                   	push   %rbx
 5fc:	48 81 ec e8 01 00 00 	sub    $0x1e8,%rsp
 603:	44 0f 29 a4 24 d0 01 	movaps %xmm12,0x1d0(%rsp)
 60a:	00 00 
 60c:	44 0f 29 9c 24 c0 01 	movaps %xmm11,0x1c0(%rsp)
 613:	00 00 
 615:	44 0f 29 94 24 b0 01 	movaps %xmm10,0x1b0(%rsp)
 61c:	00 00 
 61e:	44 0f 29 8c 24 a0 01 	movaps %xmm9,0x1a0(%rsp)
 625:	00 00 
 627:	66 44 0f 7f 84 24 90 	movdqa %xmm8,0x190(%rsp)
 62e:	01 00 00 
 631:	66 0f 7f bc 24 80 01 	movdqa %xmm7,0x180(%rsp)
 638:	00 00 
 63a:	66 0f 7f b4 24 70 01 	movdqa %xmm6,0x170(%rsp)
 641:	00 00 
 643:	4c 89 c7             	mov    %r8,%rdi
 646:	49 89 d0             	mov    %rdx,%r8
 649:	48 83 ff 10          	cmp    $0x10,%rdi
 64d:	74 2a                	je     679 <br_aes_ct64_keysched+0x89>
 64f:	48 83 ff 20          	cmp    $0x20,%rdi
 653:	74 18                	je     66d <br_aes_ct64_keysched+0x7d>
 655:	31 c0                	xor    %eax,%eax
 657:	48 83 ff 18          	cmp    $0x18,%rdi
 65b:	0f 85 a5 02 00 00    	jne    906 <br_aes_ct64_keysched+0x316>
 661:	48 89 4c 24 20       	mov    %rcx,0x20(%rsp)
 666:	b8 0c 00 00 00       	mov    $0xc,%eax
 66b:	eb 16                	jmp    683 <br_aes_ct64_keysched+0x93>
 66d:	48 89 4c 24 20       	mov    %rcx,0x20(%rsp)
 672:	b8 0e 00 00 00       	mov    $0xe,%eax
 677:	eb 0a                	jmp    683 <br_aes_ct64_keysched+0x93>
 679:	48 89 4c 24 20       	mov    %rcx,0x20(%rsp)
 67e:	b8 0a 00 00 00       	mov    $0xa,%eax
 683:	48 89 fb             	mov    %rdi,%rbx
 686:	48 c1 eb 02          	shr    $0x2,%rbx
 68a:	48 89 44 24 30       	mov    %rax,0x30(%rsp)
 68f:	8d 34 85 00 00 00 00 	lea    0x0(,%rax,4),%esi
 696:	48 8d 8c 24 80 00 00 	lea    0x80(%rsp),%rcx
 69d:	00 
 69e:	48 89 da             	mov    %rbx,%rdx
 6a1:	e8 00 00 00 00       	call   6a6 <br_aes_ct64_keysched+0xb6>
			6a2: IMAGE_REL_AMD64_REL32	br_range_dec32le
 6a6:	48 89 f8             	mov    %rdi,%rax
 6a9:	48 83 e0 fc          	and    $0xfffffffffffffffc,%rax
 6ad:	8b 44 04 7c          	mov    0x7c(%rsp,%rax,1),%eax
 6b1:	4c 8d 6c 24 48       	lea    0x48(%rsp),%r13
 6b6:	48 89 74 24 28       	mov    %rsi,0x28(%rsp)
 6bb:	48 8d 4e 04          	lea    0x4(%rsi),%rcx
 6bf:	48 89 4c 24 38       	mov    %rcx,0x38(%rsp)
 6c4:	66 0f ef f6          	pxor   %xmm6,%xmm6
 6c8:	4c 8d 7c 24 40       	lea    0x40(%rsp),%r15
 6cd:	31 ed                	xor    %ebp,%ebp
 6cf:	49 89 de             	mov    %rbx,%r14
 6d2:	31 f6                	xor    %esi,%esi
 6d4:	45 31 e4             	xor    %r12d,%r12d
 6d7:	e9 93 00 00 00       	jmp    76f <br_aes_ct64_keysched+0x17f>
 6dc:	0f 1f 40 00          	nopl   0x0(%rax)
 6e0:	c1 c0 18             	rol    $0x18,%eax
 6e3:	f3 41 0f 7f 75 20    	movdqu %xmm6,0x20(%r13)
 6e9:	f3 41 0f 7f 75 10    	movdqu %xmm6,0x10(%r13)
 6ef:	f3 41 0f 7f 75 00    	movdqu %xmm6,0x0(%r13)
 6f5:	49 c7 45 30 00 00 00 	movq   $0x0,0x30(%r13)
 6fc:	00 
 6fd:	48 89 44 24 40       	mov    %rax,0x40(%rsp)
 702:	4c 89 f9             	mov    %r15,%rcx
 705:	e8 00 00 00 00       	call   70a <br_aes_ct64_keysched+0x11a>
			706: IMAGE_REL_AMD64_REL32	br_aes_ct64_ortho
 70a:	4c 89 f9             	mov    %r15,%rcx
 70d:	e8 00 00 00 00       	call   712 <br_aes_ct64_keysched+0x122>
			70e: IMAGE_REL_AMD64_REL32	br_aes_ct64_bitslice_Sbox
 712:	4c 89 f9             	mov    %r15,%rcx
 715:	e8 00 00 00 00       	call   71a <br_aes_ct64_keysched+0x12a>
			716: IMAGE_REL_AMD64_REL32	br_aes_ct64_ortho
 71a:	48 63 c6             	movslq %esi,%rax
 71d:	48 8d 0d 00 00 00 00 	lea    0x0(%rip),%rcx        # 724 <br_aes_ct64_keysched+0x134>
			720: IMAGE_REL_AMD64_REL32	Rcon
 724:	0f b6 04 08          	movzbl (%rax,%rcx,1),%eax
 728:	33 44 24 40          	xor    0x40(%rsp),%eax
 72c:	48 89 e9             	mov    %rbp,%rcx
 72f:	48 c1 f9 1e          	sar    $0x1e,%rcx
 733:	33 84 0c 80 00 00 00 	xor    0x80(%rsp,%rcx,1),%eax
 73a:	42 89 84 b4 80 00 00 	mov    %eax,0x80(%rsp,%r14,4)
 741:	00 
 742:	41 ff c4             	inc    %r12d
 745:	31 c9                	xor    %ecx,%ecx
 747:	41 39 dc             	cmp    %ebx,%r12d
 74a:	0f 94 c1             	sete   %cl
 74d:	ba 00 00 00 00       	mov    $0x0,%edx
 752:	44 0f 44 e2          	cmove  %edx,%r12d
 756:	01 ce                	add    %ecx,%esi
 758:	49 ff c6             	inc    %r14
 75b:	48 b9 00 00 00 00 01 	movabs $0x100000000,%rcx
 762:	00 00 00 
 765:	48 01 cd             	add    %rcx,%rbp
 768:	4c 39 74 24 38       	cmp    %r14,0x38(%rsp)
 76d:	74 57                	je     7c6 <br_aes_ct64_keysched+0x1d6>
 76f:	45 85 e4             	test   %r12d,%r12d
 772:	0f 84 68 ff ff ff    	je     6e0 <br_aes_ct64_keysched+0xf0>
 778:	48 83 ff 1c          	cmp    $0x1c,%rdi
 77c:	72 ae                	jb     72c <br_aes_ct64_keysched+0x13c>
 77e:	41 83 fc 04          	cmp    $0x4,%r12d
 782:	75 a8                	jne    72c <br_aes_ct64_keysched+0x13c>
 784:	f3 41 0f 7f 75 20    	movdqu %xmm6,0x20(%r13)
 78a:	f3 41 0f 7f 75 10    	movdqu %xmm6,0x10(%r13)
 790:	f3 41 0f 7f 75 00    	movdqu %xmm6,0x0(%r13)
 796:	49 c7 45 30 00 00 00 	movq   $0x0,0x30(%r13)
 79d:	00 
 79e:	89 c0                	mov    %eax,%eax
 7a0:	48 89 44 24 40       	mov    %rax,0x40(%rsp)
 7a5:	4c 89 f9             	mov    %r15,%rcx
 7a8:	e8 00 00 00 00       	call   7ad <br_aes_ct64_keysched+0x1bd>
			7a9: IMAGE_REL_AMD64_REL32	br_aes_ct64_ortho
 7ad:	4c 89 f9             	mov    %r15,%rcx
 7b0:	e8 00 00 00 00       	call   7b5 <br_aes_ct64_keysched+0x1c5>
			7b1: IMAGE_REL_AMD64_REL32	br_aes_ct64_bitslice_Sbox
 7b5:	4c 89 f9             	mov    %r15,%rcx
 7b8:	e8 00 00 00 00       	call   7bd <br_aes_ct64_keysched+0x1cd>
			7b9: IMAGE_REL_AMD64_REL32	br_aes_ct64_ortho
 7bd:	8b 44 24 40          	mov    0x40(%rsp),%eax
 7c1:	e9 66 ff ff ff       	jmp    72c <br_aes_ct64_keysched+0x13c>
 7c6:	8b 74 24 28          	mov    0x28(%rsp),%esi
 7ca:	48 c7 c7 fc ff ff ff 	mov    $0xfffffffffffffffc,%rdi
 7d1:	66 0f ef f6          	pxor   %xmm6,%xmm6
 7d5:	66 0f 6f 3d 00 00 00 	movdqa 0x0(%rip),%xmm7        # 7dd <br_aes_ct64_keysched+0x1ed>
 7dc:	00 
			7d9: IMAGE_REL_AMD64_REL32	__xmm@0000ffff0000ffff0000ffff0000ffff
 7dd:	66 44 0f 6f 05 00 00 	movdqa 0x0(%rip),%xmm8        # 7e6 <br_aes_ct64_keysched+0x1f6>
 7e4:	00 00 
			7e2: IMAGE_REL_AMD64_REL32	__xmm@00ff00ff00ff00ff00ff00ff00ff00ff
 7e6:	48 8d 5c 24 40       	lea    0x40(%rsp),%rbx
 7eb:	44 0f 28 0d 00 00 00 	movaps 0x0(%rip),%xmm9        # 7f3 <br_aes_ct64_keysched+0x203>
 7f2:	00 
			7ef: IMAGE_REL_AMD64_REL32	__xmm@11111111111111111111111111111111
 7f3:	44 0f 28 15 00 00 00 	movaps 0x0(%rip),%xmm10        # 7fb <br_aes_ct64_keysched+0x20b>
 7fa:	00 
			7f7: IMAGE_REL_AMD64_REL32	__xmm@22222222222222222222222222222222
 7fb:	44 0f 28 1d 00 00 00 	movaps 0x0(%rip),%xmm11        # 803 <br_aes_ct64_keysched+0x213>
 802:	00 
			7ff: IMAGE_REL_AMD64_REL32	__xmm@44444444444444444444444444444444
 803:	44 0f 28 25 00 00 00 	movaps 0x0(%rip),%xmm12        # 80b <br_aes_ct64_keysched+0x21b>
 80a:	00 
			807: IMAGE_REL_AMD64_REL32	__xmm@88888888888888888888888888888888
 80b:	4c 8b 74 24 20       	mov    0x20(%rsp),%r14
 810:	f3 0f 7e 84 bc 90 00 	movq   0x90(%rsp,%rdi,4),%xmm0
 817:	00 00 
 819:	66 0f 62 c6          	punpckldq %xmm6,%xmm0
 81d:	f3 0f 7e 8c bc 98 00 	movq   0x98(%rsp,%rdi,4),%xmm1
 824:	00 00 
 826:	66 0f 62 ce          	punpckldq %xmm6,%xmm1
 82a:	66 0f 6f d0          	movdqa %xmm0,%xmm2
 82e:	66 0f 73 f2 10       	psllq  $0x10,%xmm2
 833:	66 0f eb d0          	por    %xmm0,%xmm2
 837:	66 0f 6f c1          	movdqa %xmm1,%xmm0
 83b:	66 0f 73 f0 10       	psllq  $0x10,%xmm0
 840:	66 0f eb c1          	por    %xmm1,%xmm0
 844:	66 0f db d7          	pand   %xmm7,%xmm2
 848:	66 0f 6f c8          	movdqa %xmm0,%xmm1
 84c:	66 0f db cf          	pand   %xmm7,%xmm1
 850:	66 0f 6f da          	movdqa %xmm2,%xmm3
 854:	66 0f 73 f3 08       	psllq  $0x8,%xmm3
 859:	66 0f eb da          	por    %xmm2,%xmm3
 85d:	66 0f 72 f0 10       	pslld  $0x10,%xmm0
 862:	66 0f 73 f1 08       	psllq  $0x8,%xmm1
 867:	66 0f eb c8          	por    %xmm0,%xmm1
 86b:	66 41 0f 6f c0       	movdqa %xmm8,%xmm0
 870:	66 0f df c1          	pandn  %xmm1,%xmm0
 874:	66 41 0f db d8       	pand   %xmm8,%xmm3
 879:	66 0f eb d8          	por    %xmm0,%xmm3
 87d:	66 0f 70 c3 44       	pshufd $0x44,%xmm3,%xmm0
 882:	f3 0f 7f 44 24 40    	movdqu %xmm0,0x40(%rsp)
 888:	66 0f d6 5c 24 50    	movq   %xmm3,0x50(%rsp)
 88e:	f3 0f 7f 5c 24 58    	movdqu %xmm3,0x58(%rsp)
 894:	66 0f 70 c3 ee       	pshufd $0xee,%xmm3,%xmm0
 899:	f3 0f 7f 44 24 68    	movdqu %xmm0,0x68(%rsp)
 89f:	66 0f d6 44 24 78    	movq   %xmm0,0x78(%rsp)
 8a5:	48 89 d9             	mov    %rbx,%rcx
 8a8:	e8 00 00 00 00       	call   8ad <br_aes_ct64_keysched+0x2bd>
			8a9: IMAGE_REL_AMD64_REL32	br_aes_ct64_ortho
 8ad:	0f 10 44 24 40       	movups 0x40(%rsp),%xmm0
 8b2:	0f 10 4c 24 50       	movups 0x50(%rsp),%xmm1
 8b7:	0f 10 54 24 60       	movups 0x60(%rsp),%xmm2
 8bc:	0f 10 5c 24 70       	movups 0x70(%rsp),%xmm3
 8c1:	0f 28 e0             	movaps %xmm0,%xmm4
 8c4:	0f 16 e2             	movlhps %xmm2,%xmm4
 8c7:	41 0f 54 e1          	andps  %xmm9,%xmm4
 8cb:	66 0f 15 c2          	unpckhpd %xmm2,%xmm0
 8cf:	41 0f 54 c2          	andps  %xmm10,%xmm0
 8d3:	0f 56 c4             	orps   %xmm4,%xmm0
 8d6:	0f 28 d1             	movaps %xmm1,%xmm2
 8d9:	0f 16 d3             	movlhps %xmm3,%xmm2
 8dc:	41 0f 54 d3          	andps  %xmm11,%xmm2
 8e0:	66 0f 15 cb          	unpckhpd %xmm3,%xmm1
 8e4:	41 0f 54 cc          	andps  %xmm12,%xmm1
 8e8:	0f 56 ca             	orps   %xmm2,%xmm1
 8eb:	0f 56 c8             	orps   %xmm0,%xmm1
 8ee:	41 0f 11 4c be 10    	movups %xmm1,0x10(%r14,%rdi,4)
 8f4:	48 83 c7 04          	add    $0x4,%rdi
 8f8:	48 39 f7             	cmp    %rsi,%rdi
 8fb:	0f 82 0f ff ff ff    	jb     810 <br_aes_ct64_keysched+0x220>
 901:	48 8b 44 24 30       	mov    0x30(%rsp),%rax
 906:	0f 28 b4 24 70 01 00 	movaps 0x170(%rsp),%xmm6
 90d:	00 
 90e:	0f 28 bc 24 80 01 00 	movaps 0x180(%rsp),%xmm7
 915:	00 
 916:	44 0f 28 84 24 90 01 	movaps 0x190(%rsp),%xmm8
 91d:	00 00 
 91f:	44 0f 28 8c 24 a0 01 	movaps 0x1a0(%rsp),%xmm9
 926:	00 00 
 928:	44 0f 28 94 24 b0 01 	movaps 0x1b0(%rsp),%xmm10
 92f:	00 00 
 931:	44 0f 28 9c 24 c0 01 	movaps 0x1c0(%rsp),%xmm11
 938:	00 00 
 93a:	44 0f 28 a4 24 d0 01 	movaps 0x1d0(%rsp),%xmm12
 941:	00 00 
 943:	48 81 c4 e8 01 00 00 	add    $0x1e8,%rsp
 94a:	5b                   	pop    %rbx
 94b:	5d                   	pop    %rbp
 94c:	5f                   	pop    %rdi
 94d:	5e                   	pop    %rsi
 94e:	41 5c                	pop    %r12
 950:	41 5d                	pop    %r13
 952:	41 5e                	pop    %r14
 954:	41 5f                	pop    %r15
 956:	c3                   	ret
 957:	66 0f 1f 84 00 00 00 	nopw   0x0(%rax,%rax,1)
 95e:	00 00 

0000000000000960 <br_aes_ct64_skey_expand>:
 960:	56                   	push   %rsi
 961:	57                   	push   %rdi
 962:	53                   	push   %rbx
 963:	01 d2                	add    %edx,%edx
 965:	83 c2 02             	add    $0x2,%edx
 968:	0f 84 8e 00 00 00    	je     9fc <br_aes_ct64_skey_expand+0x9c>
 96e:	48 b8 11 11 11 11 11 	movabs $0x1111111111111111,%rax
 975:	11 11 11 
 978:	89 d2                	mov    %edx,%edx
 97a:	48 c1 e2 02          	shl    $0x2,%rdx
 97e:	45 31 c9             	xor    %r9d,%r9d
 981:	66 66 66 66 66 66 2e 	data16 data16 data16 data16 data16 cs nopw 0x0(%rax,%rax,1)
 988:	0f 1f 84 00 00 00 00 
 98f:	00 
 990:	4f 8b 14 48          	mov    (%r8,%r9,2),%r10
 994:	4d 89 d3             	mov    %r10,%r11
 997:	49 21 c3             	and    %rax,%r11
 99a:	4c 89 d6             	mov    %r10,%rsi
 99d:	48 d1 ee             	shr    $1,%rsi
 9a0:	48 21 c6             	and    %rax,%rsi
 9a3:	4c 89 d7             	mov    %r10,%rdi
 9a6:	48 c1 ef 02          	shr    $0x2,%rdi
 9aa:	48 21 c7             	and    %rax,%rdi
 9ad:	49 c1 ea 03          	shr    $0x3,%r10
 9b1:	49 21 c2             	and    %rax,%r10
 9b4:	4f 8d 1c 9b          	lea    (%r11,%r11,4),%r11
 9b8:	4f 8d 1c 5b          	lea    (%r11,%r11,2),%r11
 9bc:	44 89 cb             	mov    %r9d,%ebx
 9bf:	4c 89 1c d9          	mov    %r11,(%rcx,%rbx,8)
 9c3:	4c 8d 1c b6          	lea    (%rsi,%rsi,4),%r11
 9c7:	4f 8d 1c 5b          	lea    (%r11,%r11,2),%r11
 9cb:	41 8d 71 01          	lea    0x1(%r9),%esi
 9cf:	4c 89 1c f1          	mov    %r11,(%rcx,%rsi,8)
 9d3:	4c 8d 1c bf          	lea    (%rdi,%rdi,4),%r11
 9d7:	4f 8d 1c 5b          	lea    (%r11,%r11,2),%r11
 9db:	41 8d 71 02          	lea    0x2(%r9),%esi
 9df:	4c 89 1c f1          	mov    %r11,(%rcx,%rsi,8)
 9e3:	4f 8d 14 92          	lea    (%r10,%r10,4),%r10
 9e7:	4f 8d 14 52          	lea    (%r10,%r10,2),%r10
 9eb:	45 8d 59 03          	lea    0x3(%r9),%r11d
 9ef:	4e 89 14 d9          	mov    %r10,(%rcx,%r11,8)
 9f3:	49 83 c1 04          	add    $0x4,%r9
 9f7:	4c 39 ca             	cmp    %r9,%rdx
 9fa:	75 94                	jne    990 <br_aes_ct64_skey_expand+0x30>
 9fc:	5b                   	pop    %rbx
 9fd:	5f                   	pop    %rdi
 9fe:	5e                   	pop    %rsi
 9ff:	c3                   	ret
