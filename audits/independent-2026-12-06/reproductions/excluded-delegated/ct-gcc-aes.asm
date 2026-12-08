
H:\code\Projects\CryptoLab\audits\independent-2026-12-06\reproductions\ct-gcc-aes.obj:     file format pe-x86-64


Disassembly of section .text:

0000000000000000 <br_aes_ct64_bitslice_Sbox>:
   0:	41 57                	push   %r15
   2:	41 56                	push   %r14
   4:	41 55                	push   %r13
   6:	41 54                	push   %r12
   8:	55                   	push   %rbp
   9:	57                   	push   %rdi
   a:	56                   	push   %rsi
   b:	53                   	push   %rbx
   c:	48 83 ec 78          	sub    $0x78,%rsp
  10:	4c 8b 41 30          	mov    0x30(%rcx),%r8
  14:	4c 8b 51 38          	mov    0x38(%rcx),%r10
  18:	4c 8b 59 20          	mov    0x20(%rcx),%r11
  1c:	4c 89 d6             	mov    %r10,%rsi
  1f:	4c 89 d7             	mov    %r10,%rdi
  22:	4d 89 d5             	mov    %r10,%r13
  25:	4c 89 d5             	mov    %r10,%rbp
  28:	4c 89 db             	mov    %r11,%rbx
  2b:	4d 31 dd             	xor    %r11,%r13
  2e:	48 89 c8             	mov    %rcx,%rax
  31:	48 8b 49 10          	mov    0x10(%rcx),%rcx
  35:	4c 8b 30             	mov    (%rax),%r14
  38:	4c 8b 78 28          	mov    0x28(%rax),%r15
  3c:	48 8b 50 08          	mov    0x8(%rax),%rdx
  40:	48 31 cb             	xor    %rcx,%rbx
  43:	49 89 cc             	mov    %rcx,%r12
  46:	48 31 cd             	xor    %rcx,%rbp
  49:	4d 31 c7             	xor    %r8,%r15
  4c:	4d 89 f1             	mov    %r14,%r9
  4f:	48 89 5c 24 08       	mov    %rbx,0x8(%rsp)
  54:	4c 89 e9             	mov    %r13,%rcx
  57:	4d 31 f9             	xor    %r15,%r9
  5a:	48 31 d7             	xor    %rdx,%rdi
  5d:	48 89 4c 24 20       	mov    %rcx,0x20(%rsp)
  62:	4c 31 ce             	xor    %r9,%rsi
  65:	48 31 fb             	xor    %rdi,%rbx
  68:	4d 31 cb             	xor    %r9,%r11
  6b:	48 89 74 24 38       	mov    %rsi,0x38(%rsp)
  70:	48 89 d6             	mov    %rdx,%rsi
  73:	48 8b 50 18          	mov    0x18(%rax),%rdx
  77:	4c 31 ce             	xor    %r9,%rsi
  7a:	4c 89 5c 24 28       	mov    %r11,0x28(%rsp)
  7f:	49 89 eb             	mov    %rbp,%r11
  82:	48 31 da             	xor    %rbx,%rdx
  85:	48 31 f5             	xor    %rsi,%rbp
  88:	48 89 74 24 18       	mov    %rsi,0x18(%rsp)
  8d:	4c 89 fe             	mov    %r15,%rsi
  90:	49 31 d4             	xor    %rdx,%r12
  93:	49 31 d0             	xor    %rdx,%r8
  96:	4c 89 f2             	mov    %r14,%rdx
  99:	4c 89 5c 24 10       	mov    %r11,0x10(%rsp)
  9e:	4c 31 e2             	xor    %r12,%rdx
  a1:	4d 31 c5             	xor    %r8,%r13
  a4:	4c 31 e6             	xor    %r12,%rsi
  a7:	48 89 6c 24 40       	mov    %rbp,0x40(%rsp)
  ac:	48 89 54 24 48       	mov    %rdx,0x48(%rsp)
  b1:	4c 89 f2             	mov    %r14,%rdx
  b4:	4d 31 ef             	xor    %r13,%r15
  b7:	4c 31 ea             	xor    %r13,%rdx
  ba:	48 89 34 24          	mov    %rsi,(%rsp)
  be:	4c 23 1c 24          	and    (%rsp),%r11
  c2:	48 89 54 24 50       	mov    %rdx,0x50(%rsp)
  c7:	48 89 f2             	mov    %rsi,%rdx
  ca:	48 89 ce             	mov    %rcx,%rsi
  cd:	48 8b 4c 24 08       	mov    0x8(%rsp),%rcx
  d2:	4c 31 ea             	xor    %r13,%rdx
  d5:	4c 21 ee             	and    %r13,%rsi
  d8:	48 89 5c 24 30       	mov    %rbx,0x30(%rsp)
  dd:	48 89 54 24 58       	mov    %rdx,0x58(%rsp)
  e2:	48 23 4c 24 58       	and    0x58(%rsp),%rcx
  e7:	49 31 f3             	xor    %rsi,%r11
  ea:	48 89 da             	mov    %rbx,%rdx
  ed:	48 31 f1             	xor    %rsi,%rcx
  f0:	48 8b 74 24 48       	mov    0x48(%rsp),%rsi
  f5:	4c 21 e2             	and    %r12,%rdx
  f8:	48 89 fb             	mov    %rdi,%rbx
  fb:	49 31 d0             	xor    %rdx,%r8
  fe:	4c 21 fb             	and    %r15,%rbx
 101:	48 21 ee             	and    %rbp,%rsi
 104:	48 8b 6c 24 10       	mov    0x10(%rsp),%rbp
 109:	4c 31 c6             	xor    %r8,%rsi
 10c:	4c 8b 44 24 28       	mov    0x28(%rsp),%r8
 111:	48 31 ce             	xor    %rcx,%rsi
 114:	4d 21 f0             	and    %r14,%r8
 117:	49 31 e8             	xor    %rbp,%r8
 11a:	48 8b 2c 24          	mov    (%rsp),%rbp
 11e:	4d 31 fa             	xor    %r15,%r10
 121:	49 31 da             	xor    %rbx,%r10
 124:	49 31 e8             	xor    %rbp,%r8
 127:	49 31 d0             	xor    %rdx,%r8
 12a:	48 8b 54 24 18       	mov    0x18(%rsp),%rdx
 12f:	4d 31 d8             	xor    %r11,%r8
 132:	4c 21 ca             	and    %r9,%rdx
 135:	48 31 fa             	xor    %rdi,%rdx
 138:	4c 31 fa             	xor    %r15,%rdx
 13b:	48 31 da             	xor    %rbx,%rdx
 13e:	48 31 ca             	xor    %rcx,%rdx
 141:	48 8b 4c 24 38       	mov    0x38(%rsp),%rcx
 146:	48 23 4c 24 50       	and    0x50(%rsp),%rcx
 14b:	49 31 ca             	xor    %rcx,%r10
 14e:	48 89 d3             	mov    %rdx,%rbx
 151:	4d 31 da             	xor    %r11,%r10
 154:	4c 89 d1             	mov    %r10,%rcx
 157:	49 89 f2             	mov    %rsi,%r10
 15a:	48 21 d6             	and    %rdx,%rsi
 15d:	4d 31 c2             	xor    %r8,%r10
 160:	48 31 cb             	xor    %rcx,%rbx
 163:	4c 89 d5             	mov    %r10,%rbp
 166:	49 89 ca             	mov    %rcx,%r10
 169:	49 31 f2             	xor    %rsi,%r10
 16c:	49 89 eb             	mov    %rbp,%r11
 16f:	4d 21 d3             	and    %r10,%r11
 172:	4d 31 c3             	xor    %r8,%r11
 175:	49 31 f0             	xor    %rsi,%r8
 178:	49 21 d8             	and    %rbx,%r8
 17b:	48 89 cb             	mov    %rcx,%rbx
 17e:	4c 31 c6             	xor    %r8,%rsi
 181:	4c 31 c3             	xor    %r8,%rbx
 184:	48 21 ce             	and    %rcx,%rsi
 187:	48 31 da             	xor    %rbx,%rdx
 18a:	4c 89 d9             	mov    %r11,%rcx
 18d:	49 31 f2             	xor    %rsi,%r10
 190:	48 31 f2             	xor    %rsi,%rdx
 193:	48 89 de             	mov    %rbx,%rsi
 196:	4d 21 da             	and    %r11,%r10
 199:	49 89 d0             	mov    %rdx,%r8
 19c:	49 31 ea             	xor    %rbp,%r10
 19f:	4d 31 d0             	xor    %r10,%r8
 1a2:	4c 89 c5             	mov    %r8,%rbp
 1a5:	4d 89 d8             	mov    %r11,%r8
 1a8:	49 31 d8             	xor    %rbx,%r8
 1ab:	4c 31 d1             	xor    %r10,%rcx
 1ae:	48 31 d6             	xor    %rdx,%rsi
 1b1:	4d 21 d1             	and    %r10,%r9
 1b4:	48 89 74 24 60       	mov    %rsi,0x60(%rsp)
 1b9:	49 21 cf             	and    %rcx,%r15
 1bc:	48 21 cf             	and    %rcx,%rdi
 1bf:	48 89 ee             	mov    %rbp,%rsi
 1c2:	4c 89 4c 24 68       	mov    %r9,0x68(%rsp)
 1c7:	4c 8b 4c 24 50       	mov    0x50(%rsp),%r9
 1cc:	4c 31 c6             	xor    %r8,%rsi
 1cf:	49 21 de             	and    %rbx,%r14
 1d2:	48 8b 4c 24 20       	mov    0x20(%rsp),%rcx
 1d7:	4c 23 64 24 60       	and    0x60(%rsp),%r12
 1dc:	4d 21 d9             	and    %r11,%r9
 1df:	4c 23 5c 24 38       	and    0x38(%rsp),%r11
 1e4:	4c 23 54 24 18       	and    0x18(%rsp),%r10
 1e9:	4c 89 4c 24 50       	mov    %r9,0x50(%rsp)
 1ee:	4c 8b 4c 24 58       	mov    0x58(%rsp),%r9
 1f3:	4c 21 c1             	and    %r8,%rcx
 1f6:	4d 21 e8             	and    %r13,%r8
 1f9:	4d 31 f8             	xor    %r15,%r8
 1fc:	4c 33 54 24 50       	xor    0x50(%rsp),%r10
 201:	49 21 f1             	and    %rsi,%r9
 204:	48 23 74 24 08       	and    0x8(%rsp),%rsi
 209:	48 89 7c 24 08       	mov    %rdi,0x8(%rsp)
 20e:	4c 31 f7             	xor    %r14,%rdi
 211:	48 31 f1             	xor    %rsi,%rcx
 214:	4c 89 4c 24 58       	mov    %r9,0x58(%rsp)
 219:	4c 8b 4c 24 40       	mov    0x40(%rsp),%r9
 21e:	48 89 4c 24 20       	mov    %rcx,0x20(%rsp)
 223:	4c 89 e1             	mov    %r12,%rcx
 226:	4c 8b 6c 24 58       	mov    0x58(%rsp),%r13
 22b:	4c 31 f9             	xor    %r15,%rcx
 22e:	4c 8b 3c 24          	mov    (%rsp),%r15
 232:	49 21 d1             	and    %rdx,%r9
 235:	4c 8b 64 24 20       	mov    0x20(%rsp),%r12
 23a:	4c 89 4c 24 40       	mov    %r9,0x40(%rsp)
 23f:	48 31 cf             	xor    %rcx,%rdi
 242:	4c 33 64 24 68       	xor    0x68(%rsp),%r12
 247:	4d 31 e8             	xor    %r13,%r8
 24a:	49 21 ef             	and    %rbp,%r15
 24d:	4c 8b 4c 24 68       	mov    0x68(%rsp),%r9
 252:	49 31 fb             	xor    %rdi,%r11
 255:	4d 31 ef             	xor    %r13,%r15
 258:	4c 8b 6c 24 30       	mov    0x30(%rsp),%r13
 25d:	4c 23 6c 24 60       	and    0x60(%rsp),%r13
 262:	4d 31 e7             	xor    %r12,%r15
 265:	4c 33 6c 24 40       	xor    0x40(%rsp),%r13
 26a:	4d 31 c1             	xor    %r8,%r9
 26d:	4d 31 e5             	xor    %r12,%r13
 270:	4d 31 fb             	xor    %r15,%r11
 273:	48 23 54 24 48       	and    0x48(%rsp),%rdx
 278:	4c 31 ea             	xor    %r13,%rdx
 27b:	4d 31 e8             	xor    %r13,%r8
 27e:	48 31 d1             	xor    %rdx,%rcx
 281:	4c 89 40 38          	mov    %r8,0x38(%rax)
 285:	4d 89 c8             	mov    %r9,%r8
 288:	49 31 c8             	xor    %rcx,%r8
 28b:	48 89 48 20          	mov    %rcx,0x20(%rax)
 28f:	48 8b 4c 24 50       	mov    0x50(%rsp),%rcx
 294:	49 f7 d0             	not    %r8
 297:	4c 89 40 30          	mov    %r8,0x30(%rax)
 29b:	4c 8b 44 24 10       	mov    0x10(%rsp),%r8
 2a0:	4c 31 f1             	xor    %r14,%rcx
 2a3:	48 31 ca             	xor    %rcx,%rdx
 2a6:	49 21 e8             	and    %rbp,%r8
 2a9:	48 89 50 18          	mov    %rdx,0x18(%rax)
 2ad:	48 8b 54 24 28       	mov    0x28(%rsp),%rdx
 2b2:	49 31 f0             	xor    %rsi,%r8
 2b5:	4d 31 c8             	xor    %r9,%r8
 2b8:	48 21 da             	and    %rbx,%rdx
 2bb:	48 33 54 24 40       	xor    0x40(%rsp),%rdx
 2c0:	4d 31 d8             	xor    %r11,%r8
 2c3:	4c 31 da             	xor    %r11,%rdx
 2c6:	49 f7 d0             	not    %r8
 2c9:	4c 89 40 28          	mov    %r8,0x28(%rax)
 2cd:	48 89 50 10          	mov    %rdx,0x10(%rax)
 2d1:	48 8b 54 24 08       	mov    0x8(%rsp),%rdx
 2d6:	4c 31 d2             	xor    %r10,%rdx
 2d9:	4c 31 fa             	xor    %r15,%rdx
 2dc:	48 f7 d2             	not    %rdx
 2df:	48 89 50 08          	mov    %rdx,0x8(%rax)
 2e3:	48 8b 54 24 20       	mov    0x20(%rsp),%rdx
 2e8:	48 31 fa             	xor    %rdi,%rdx
 2eb:	4c 31 d2             	xor    %r10,%rdx
 2ee:	48 f7 d2             	not    %rdx
 2f1:	48 89 10             	mov    %rdx,(%rax)
 2f4:	48 83 c4 78          	add    $0x78,%rsp
 2f8:	5b                   	pop    %rbx
 2f9:	5e                   	pop    %rsi
 2fa:	5f                   	pop    %rdi
 2fb:	5d                   	pop    %rbp
 2fc:	41 5c                	pop    %r12
 2fe:	41 5d                	pop    %r13
 300:	41 5e                	pop    %r14
 302:	41 5f                	pop    %r15
 304:	c3                   	ret
 305:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
 30c:	00 00 00 00 

0000000000000310 <br_aes_ct64_ortho>:
 310:	41 55                	push   %r13
 312:	41 54                	push   %r12
 314:	55                   	push   %rbp
 315:	57                   	push   %rdi
 316:	56                   	push   %rsi
 317:	53                   	push   %rbx
 318:	49 bb aa aa aa aa aa 	movabs $0xaaaaaaaaaaaaaaaa,%r11
 31f:	aa aa aa 
 322:	48 be 55 55 55 55 55 	movabs $0x5555555555555555,%rsi
 329:	55 55 55 
 32c:	48 8b 01             	mov    (%rcx),%rax
 32f:	49 89 c0             	mov    %rax,%r8
 332:	48 d1 e8             	shr    $1,%rax
 335:	48 21 f0             	and    %rsi,%rax
 338:	49 21 f0             	and    %rsi,%r8
 33b:	48 89 cb             	mov    %rcx,%rbx
 33e:	48 8b 49 08          	mov    0x8(%rcx),%rcx
 342:	4c 8b 53 10          	mov    0x10(%rbx),%r10
 346:	4c 8b 4b 28          	mov    0x28(%rbx),%r9
 34a:	48 8d 14 09          	lea    (%rcx,%rcx,1),%rdx
 34e:	4c 21 d9             	and    %r11,%rcx
 351:	48 09 c8             	or     %rcx,%rax
 354:	4c 21 da             	and    %r11,%rdx
 357:	48 8b 4b 18          	mov    0x18(%rbx),%rcx
 35b:	4c 09 c2             	or     %r8,%rdx
 35e:	4d 89 d0             	mov    %r10,%r8
 361:	49 d1 ea             	shr    $1,%r10
 364:	49 21 f2             	and    %rsi,%r10
 367:	48 8d 3c 09          	lea    (%rcx,%rcx,1),%rdi
 36b:	4c 21 d9             	and    %r11,%rcx
 36e:	49 21 f0             	and    %rsi,%r8
 371:	49 09 ca             	or     %rcx,%r10
 374:	48 8b 4b 20          	mov    0x20(%rbx),%rcx
 378:	4c 21 df             	and    %r11,%rdi
 37b:	4c 09 c7             	or     %r8,%rdi
 37e:	4f 8d 04 09          	lea    (%r9,%r9,1),%r8
 382:	4d 21 d9             	and    %r11,%r9
 385:	48 89 cd             	mov    %rcx,%rbp
 388:	48 d1 e9             	shr    $1,%rcx
 38b:	4d 21 d8             	and    %r11,%r8
 38e:	48 21 f5             	and    %rsi,%rbp
 391:	48 21 f1             	and    %rsi,%rcx
 394:	49 09 e8             	or     %rbp,%r8
 397:	4c 09 c9             	or     %r9,%rcx
 39a:	48 8b 6b 38          	mov    0x38(%rbx),%rbp
 39e:	4c 8b 4b 30          	mov    0x30(%rbx),%r9
 3a2:	4c 8d 6c 2d 00       	lea    0x0(%rbp,%rbp,1),%r13
 3a7:	4d 89 cc             	mov    %r9,%r12
 3aa:	49 d1 e9             	shr    $1,%r9
 3ad:	4c 21 dd             	and    %r11,%rbp
 3b0:	49 21 f4             	and    %rsi,%r12
 3b3:	4d 21 dd             	and    %r11,%r13
 3b6:	49 21 f1             	and    %rsi,%r9
 3b9:	49 89 d3             	mov    %rdx,%r11
 3bc:	4d 09 e5             	or     %r12,%r13
 3bf:	49 09 e9             	or     %rbp,%r9
 3c2:	48 8d 34 bd 00 00 00 	lea    0x0(,%rdi,4),%rsi
 3c9:	00 
 3ca:	48 c1 ea 02          	shr    $0x2,%rdx
 3ce:	48 bd cc cc cc cc cc 	movabs $0xcccccccccccccccc,%rbp
 3d5:	cc cc cc 
 3d8:	49 bc 33 33 33 33 33 	movabs $0x3333333333333333,%r12
 3df:	33 33 33 
 3e2:	4d 21 e3             	and    %r12,%r11
 3e5:	48 21 ee             	and    %rbp,%rsi
 3e8:	4c 09 de             	or     %r11,%rsi
 3eb:	4c 21 e2             	and    %r12,%rdx
 3ee:	48 21 ef             	and    %rbp,%rdi
 3f1:	48 09 fa             	or     %rdi,%rdx
 3f4:	4e 8d 1c 95 00 00 00 	lea    0x0(,%r10,4),%r11
 3fb:	00 
 3fc:	48 89 c7             	mov    %rax,%rdi
 3ff:	48 c1 e8 02          	shr    $0x2,%rax
 403:	4c 21 e7             	and    %r12,%rdi
 406:	49 21 ea             	and    %rbp,%r10
 409:	49 21 eb             	and    %rbp,%r11
 40c:	4c 21 e0             	and    %r12,%rax
 40f:	49 09 fb             	or     %rdi,%r11
 412:	4c 09 d0             	or     %r10,%rax
 415:	4a 8d 3c ad 00 00 00 	lea    0x0(,%r13,4),%rdi
 41c:	00 
 41d:	4d 89 c2             	mov    %r8,%r10
 420:	49 c1 e8 02          	shr    $0x2,%r8
 424:	4d 21 e2             	and    %r12,%r10
 427:	49 21 ed             	and    %rbp,%r13
 42a:	48 21 ef             	and    %rbp,%rdi
 42d:	4d 21 e0             	and    %r12,%r8
 430:	4c 09 d7             	or     %r10,%rdi
 433:	49 89 ca             	mov    %rcx,%r10
 436:	48 c1 e9 02          	shr    $0x2,%rcx
 43a:	4d 09 e8             	or     %r13,%r8
 43d:	4e 8d 2c 8d 00 00 00 	lea    0x0(,%r9,4),%r13
 444:	00 
 445:	4d 21 e2             	and    %r12,%r10
 448:	49 21 e9             	and    %rbp,%r9
 44b:	49 21 ed             	and    %rbp,%r13
 44e:	4c 21 e1             	and    %r12,%rcx
 451:	49 89 f4             	mov    %rsi,%r12
 454:	48 c1 ee 04          	shr    $0x4,%rsi
 458:	4d 09 d5             	or     %r10,%r13
 45b:	4c 09 c9             	or     %r9,%rcx
 45e:	48 89 fd             	mov    %rdi,%rbp
 461:	49 ba f0 f0 f0 f0 f0 	movabs $0xf0f0f0f0f0f0f0f0,%r10
 468:	f0 f0 f0 
 46b:	49 b9 0f 0f 0f 0f 0f 	movabs $0xf0f0f0f0f0f0f0f,%r9
 472:	0f 0f 0f 
 475:	4c 21 d7             	and    %r10,%rdi
 478:	48 c1 e5 04          	shl    $0x4,%rbp
 47c:	4c 21 ce             	and    %r9,%rsi
 47f:	4c 21 d5             	and    %r10,%rbp
 482:	4d 21 cc             	and    %r9,%r12
 485:	48 09 fe             	or     %rdi,%rsi
 488:	4c 09 e5             	or     %r12,%rbp
 48b:	4c 89 df             	mov    %r11,%rdi
 48e:	48 89 73 20          	mov    %rsi,0x20(%rbx)
 492:	4c 89 ee             	mov    %r13,%rsi
 495:	48 c1 e6 04          	shl    $0x4,%rsi
 499:	4c 21 cf             	and    %r9,%rdi
 49c:	49 c1 eb 04          	shr    $0x4,%r11
 4a0:	4d 21 d5             	and    %r10,%r13
 4a3:	4c 21 d6             	and    %r10,%rsi
 4a6:	4d 21 cb             	and    %r9,%r11
 4a9:	48 89 2b             	mov    %rbp,(%rbx)
 4ac:	48 09 fe             	or     %rdi,%rsi
 4af:	4d 09 eb             	or     %r13,%r11
 4b2:	48 89 73 08          	mov    %rsi,0x8(%rbx)
 4b6:	48 89 d6             	mov    %rdx,%rsi
 4b9:	48 c1 ea 04          	shr    $0x4,%rdx
 4bd:	4c 89 5b 28          	mov    %r11,0x28(%rbx)
 4c1:	4c 21 ca             	and    %r9,%rdx
 4c4:	4d 89 c3             	mov    %r8,%r11
 4c7:	4d 21 d0             	and    %r10,%r8
 4ca:	4c 09 c2             	or     %r8,%rdx
 4cd:	49 c1 e3 04          	shl    $0x4,%r11
 4d1:	49 89 c0             	mov    %rax,%r8
 4d4:	4c 21 ce             	and    %r9,%rsi
 4d7:	48 89 53 30          	mov    %rdx,0x30(%rbx)
 4db:	48 89 ca             	mov    %rcx,%rdx
 4de:	48 c1 e8 04          	shr    $0x4,%rax
 4e2:	4d 21 d3             	and    %r10,%r11
 4e5:	48 c1 e2 04          	shl    $0x4,%rdx
 4e9:	4d 21 c8             	and    %r9,%r8
 4ec:	4c 21 c8             	and    %r9,%rax
 4ef:	4c 21 d1             	and    %r10,%rcx
 4f2:	4c 21 d2             	and    %r10,%rdx
 4f5:	49 09 f3             	or     %rsi,%r11
 4f8:	48 09 c1             	or     %rax,%rcx
 4fb:	4c 09 c2             	or     %r8,%rdx
 4fe:	4c 89 5b 10          	mov    %r11,0x10(%rbx)
 502:	48 89 53 18          	mov    %rdx,0x18(%rbx)
 506:	48 89 4b 38          	mov    %rcx,0x38(%rbx)
 50a:	5b                   	pop    %rbx
 50b:	5e                   	pop    %rsi
 50c:	5f                   	pop    %rdi
 50d:	5d                   	pop    %rbp
 50e:	41 5c                	pop    %r12
 510:	41 5d                	pop    %r13
 512:	c3                   	ret
 513:	66 90                	xchg   %ax,%ax
 515:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
 51c:	00 00 00 00 

0000000000000520 <br_aes_ct64_interleave_in>:
 520:	57                   	push   %rdi
 521:	56                   	push   %rsi
 522:	53                   	push   %rbx
 523:	48 bf 00 ff 00 ff 00 	movabs $0xff00ff00ff00ff00,%rdi
 52a:	ff 00 ff 
 52d:	48 be ff 00 ff 00 ff 	movabs $0xff00ff00ff00ff,%rsi
 534:	00 ff 00 
 537:	41 8b 00             	mov    (%r8),%eax
 53a:	41 8b 58 04          	mov    0x4(%r8),%ebx
 53e:	45 8b 58 0c          	mov    0xc(%r8),%r11d
 542:	49 89 ca             	mov    %rcx,%r10
 545:	41 8b 48 08          	mov    0x8(%r8),%ecx
 549:	49 89 d1             	mov    %rdx,%r9
 54c:	48 89 c2             	mov    %rax,%rdx
 54f:	48 c1 e2 10          	shl    $0x10,%rdx
 553:	49 89 c8             	mov    %rcx,%r8
 556:	48 09 c2             	or     %rax,%rdx
 559:	48 89 d8             	mov    %rbx,%rax
 55c:	49 c1 e0 10          	shl    $0x10,%r8
 560:	48 c1 e0 10          	shl    $0x10,%rax
 564:	49 09 c8             	or     %rcx,%r8
 567:	4c 89 d9             	mov    %r11,%rcx
 56a:	48 09 d8             	or     %rbx,%rax
 56d:	48 c1 e1 10          	shl    $0x10,%rcx
 571:	4c 09 d9             	or     %r11,%rcx
 574:	49 bb ff ff 00 00 ff 	movabs $0xffff0000ffff,%r11
 57b:	ff 00 00 
 57e:	4c 21 da             	and    %r11,%rdx
 581:	4c 21 d8             	and    %r11,%rax
 584:	4d 21 d8             	and    %r11,%r8
 587:	4c 21 d9             	and    %r11,%rcx
 58a:	48 89 d3             	mov    %rdx,%rbx
 58d:	49 89 c3             	mov    %rax,%r11
 590:	48 c1 e3 08          	shl    $0x8,%rbx
 594:	49 c1 e3 08          	shl    $0x8,%r11
 598:	48 09 d3             	or     %rdx,%rbx
 59b:	49 09 c3             	or     %rax,%r11
 59e:	4c 89 c2             	mov    %r8,%rdx
 5a1:	48 89 c8             	mov    %rcx,%rax
 5a4:	48 c1 e2 08          	shl    $0x8,%rdx
 5a8:	48 c1 e0 08          	shl    $0x8,%rax
 5ac:	48 21 f3             	and    %rsi,%rbx
 5af:	49 21 f3             	and    %rsi,%r11
 5b2:	4c 09 c2             	or     %r8,%rdx
 5b5:	48 09 c8             	or     %rcx,%rax
 5b8:	48 c1 e2 08          	shl    $0x8,%rdx
 5bc:	48 c1 e0 08          	shl    $0x8,%rax
 5c0:	48 21 fa             	and    %rdi,%rdx
 5c3:	48 21 f8             	and    %rdi,%rax
 5c6:	48 09 da             	or     %rbx,%rdx
 5c9:	4c 09 d8             	or     %r11,%rax
 5cc:	49 89 12             	mov    %rdx,(%r10)
 5cf:	49 89 01             	mov    %rax,(%r9)
 5d2:	5b                   	pop    %rbx
 5d3:	5e                   	pop    %rsi
 5d4:	5f                   	pop    %rdi
 5d5:	c3                   	ret
 5d6:	66 2e 0f 1f 84 00 00 	cs nopw 0x0(%rax,%rax,1)
 5dd:	00 00 00 

00000000000005e0 <br_aes_ct64_interleave_out>:
 5e0:	66 0f 76 d2          	pcmpeqd %xmm2,%xmm2
 5e4:	66 0f 6f ca          	movdqa %xmm2,%xmm1
 5e8:	66 0f 72 d2 10       	psrld  $0x10,%xmm2
 5ed:	66 0f 71 d1 08       	psrlw  $0x8,%xmm1
 5f2:	66 49 0f 6e e0       	movq   %r8,%xmm4
 5f7:	66 48 0f 6e da       	movq   %rdx,%xmm3
 5fc:	49 c1 e8 08          	shr    $0x8,%r8
 600:	48 c1 ea 08          	shr    $0x8,%rdx
 604:	66 0f 6c dc          	punpcklqdq %xmm4,%xmm3
 608:	66 49 0f 6e e8       	movq   %r8,%xmm5
 60d:	66 48 0f 6e c2       	movq   %rdx,%xmm0
 612:	66 0f db d9          	pand   %xmm1,%xmm3
 616:	66 0f 6c c5          	punpcklqdq %xmm5,%xmm0
 61a:	66 0f db c1          	pand   %xmm1,%xmm0
 61e:	66 0f 6f cb          	movdqa %xmm3,%xmm1
 622:	66 0f 73 d1 08       	psrlq  $0x8,%xmm1
 627:	66 0f eb cb          	por    %xmm3,%xmm1
 62b:	66 0f 6f d8          	movdqa %xmm0,%xmm3
 62f:	66 0f 73 d3 08       	psrlq  $0x8,%xmm3
 634:	66 0f db ca          	pand   %xmm2,%xmm1
 638:	66 0f eb c3          	por    %xmm3,%xmm0
 63c:	66 0f db c2          	pand   %xmm2,%xmm0
 640:	66 0f 6f d1          	movdqa %xmm1,%xmm2
 644:	66 0f 6f d8          	movdqa %xmm0,%xmm3
 648:	66 0f 73 d2 10       	psrlq  $0x10,%xmm2
 64d:	0f c6 c8 88          	shufps $0x88,%xmm0,%xmm1
 651:	66 0f 73 d3 10       	psrlq  $0x10,%xmm3
 656:	0f c6 d3 88          	shufps $0x88,%xmm3,%xmm2
 65a:	66 0f 6f c2          	movdqa %xmm2,%xmm0
 65e:	66 0f eb c1          	por    %xmm1,%xmm0
 662:	0f 11 01             	movups %xmm0,(%rcx)
 665:	c3                   	ret
 666:	66 2e 0f 1f 84 00 00 	cs nopw 0x0(%rax,%rax,1)
 66d:	00 00 00 

0000000000000670 <br_aes_ct64_keysched>:
 670:	41 57                	push   %r15
 672:	41 56                	push   %r14
 674:	41 55                	push   %r13
 676:	41 54                	push   %r12
 678:	55                   	push   %rbp
 679:	57                   	push   %rdi
 67a:	56                   	push   %rsi
 67b:	53                   	push   %rbx
 67c:	48 81 ec 78 01 00 00 	sub    $0x178,%rsp
 683:	0f 29 b4 24 60 01 00 	movaps %xmm6,0x160(%rsp)
 68a:	00 
 68b:	48 89 8c 24 c0 01 00 	mov    %rcx,0x1c0(%rsp)
 692:	00 
 693:	4d 89 c1             	mov    %r8,%r9
 696:	49 83 f8 18          	cmp    $0x18,%r8
 69a:	0f 84 c8 02 00 00    	je     968 <br_aes_ct64_keysched+0x2f8>
 6a0:	49 83 f8 20          	cmp    $0x20,%r8
 6a4:	0f 84 a6 02 00 00    	je     950 <br_aes_ct64_keysched+0x2e0>
 6aa:	c7 44 24 28 00 00 00 	movl   $0x0,0x28(%rsp)
 6b1:	00 
 6b2:	49 83 f8 10          	cmp    $0x10,%r8
 6b6:	0f 85 6d 02 00 00    	jne    929 <br_aes_ct64_keysched+0x2b9>
 6bc:	c7 44 24 28 0a 00 00 	movl   $0xa,0x28(%rsp)
 6c3:	00 
 6c4:	bf 2c 00 00 00       	mov    $0x2c,%edi
 6c9:	4c 89 cb             	mov    %r9,%rbx
 6cc:	48 8d 4c 24 70       	lea    0x70(%rsp),%rcx
 6d1:	4c 8d 7c 24 70       	lea    0x70(%rsp),%r15
 6d6:	49 89 d0             	mov    %rdx,%r8
 6d9:	48 c1 eb 02          	shr    $0x2,%rbx
 6dd:	4c 89 fd             	mov    %r15,%rbp
 6e0:	4c 8d 35 00 00 00 00 	lea    0x0(%rip),%r14        # 6e7 <br_aes_ct64_keysched+0x77>
			6e3: IMAGE_REL_AMD64_REL32	.rdata
 6e7:	48 89 da             	mov    %rbx,%rdx
 6ea:	44 8d 6b f8          	lea    -0x8(%rbx),%r13d
 6ee:	e8 00 00 00 00       	call   6f3 <br_aes_ct64_keysched+0x83>
			6ef: IMAGE_REL_AMD64_REL32	br_range_dec32le
 6f3:	48 83 fb 06          	cmp    $0x6,%rbx
 6f7:	89 fa                	mov    %edi,%edx
 6f9:	8b 44 9c 6c          	mov    0x6c(%rsp,%rbx,4),%eax
 6fd:	0f 97 44 24 2f       	seta   0x2f(%rsp)
 702:	29 da                	sub    %ebx,%edx
 704:	45 31 e4             	xor    %r12d,%r12d
 707:	31 c9                	xor    %ecx,%ecx
 709:	48 8d 74 94 70       	lea    0x70(%rsp,%rdx,4),%rsi
 70e:	4d 63 ed             	movslq %r13d,%r13
 711:	85 c9                	test   %ecx,%ecx
 713:	0f 84 8c 00 00 00    	je     7a5 <br_aes_ct64_keysched+0x135>
 719:	83 f9 04             	cmp    $0x4,%ecx
 71c:	75 66                	jne    784 <br_aes_ct64_keysched+0x114>
 71e:	80 7c 24 2f 00       	cmpb   $0x0,0x2f(%rsp)
 723:	74 5f                	je     784 <br_aes_ct64_keysched+0x114>
 725:	66 0f ef c0          	pxor   %xmm0,%xmm0
 729:	48 8d 4c 24 30       	lea    0x30(%rsp),%rcx
 72e:	48 89 44 24 30       	mov    %rax,0x30(%rsp)
 733:	48 c7 44 24 68 00 00 	movq   $0x0,0x68(%rsp)
 73a:	00 00 
 73c:	0f 11 44 24 38       	movups %xmm0,0x38(%rsp)
 741:	0f 11 44 24 48       	movups %xmm0,0x48(%rsp)
 746:	0f 11 44 24 58       	movups %xmm0,0x58(%rsp)
 74b:	e8 c0 fb ff ff       	call   310 <br_aes_ct64_ortho>
 750:	48 8d 4c 24 30       	lea    0x30(%rsp),%rcx
 755:	e8 a6 f8 ff ff       	call   0 <br_aes_ct64_bitslice_Sbox>
 75a:	48 8d 4c 24 30       	lea    0x30(%rsp),%rcx
 75f:	e8 ac fb ff ff       	call   310 <br_aes_ct64_ortho>
 764:	48 8b 44 24 30       	mov    0x30(%rsp),%rax
 769:	42 33 44 ad 00       	xor    0x0(%rbp,%r13,4),%eax
 76e:	89 44 9d 00          	mov    %eax,0x0(%rbp,%rbx,4)
 772:	48 83 c5 04          	add    $0x4,%rbp
 776:	48 39 f5             	cmp    %rsi,%rbp
 779:	0f 84 a1 00 00 00    	je     820 <br_aes_ct64_keysched+0x1b0>
 77f:	b9 05 00 00 00       	mov    $0x5,%ecx
 784:	83 c1 01             	add    $0x1,%ecx
 787:	33 45 00             	xor    0x0(%rbp),%eax
 78a:	39 cb                	cmp    %ecx,%ebx
 78c:	75 7d                	jne    80b <br_aes_ct64_keysched+0x19b>
 78e:	89 d9                	mov    %ebx,%ecx
 790:	89 44 8d 00          	mov    %eax,0x0(%rbp,%rcx,4)
 794:	48 83 c5 04          	add    $0x4,%rbp
 798:	48 39 ee             	cmp    %rbp,%rsi
 79b:	0f 84 7f 00 00 00    	je     820 <br_aes_ct64_keysched+0x1b0>
 7a1:	41 83 c4 01          	add    $0x1,%r12d
 7a5:	c1 c8 08             	ror    $0x8,%eax
 7a8:	66 0f ef c0          	pxor   %xmm0,%xmm0
 7ac:	48 8d 4c 24 30       	lea    0x30(%rsp),%rcx
 7b1:	48 c7 44 24 68 00 00 	movq   $0x0,0x68(%rsp)
 7b8:	00 00 
 7ba:	48 89 44 24 30       	mov    %rax,0x30(%rsp)
 7bf:	0f 11 44 24 38       	movups %xmm0,0x38(%rsp)
 7c4:	0f 11 44 24 48       	movups %xmm0,0x48(%rsp)
 7c9:	0f 11 44 24 58       	movups %xmm0,0x58(%rsp)
 7ce:	e8 3d fb ff ff       	call   310 <br_aes_ct64_ortho>
 7d3:	48 8d 4c 24 30       	lea    0x30(%rsp),%rcx
 7d8:	e8 23 f8 ff ff       	call   0 <br_aes_ct64_bitslice_Sbox>
 7dd:	48 8d 4c 24 30       	lea    0x30(%rsp),%rcx
 7e2:	e8 29 fb ff ff       	call   310 <br_aes_ct64_ortho>
 7e7:	44 89 e0             	mov    %r12d,%eax
 7ea:	41 0f b6 04 06       	movzbl (%r14,%rax,1),%eax
 7ef:	33 45 00             	xor    0x0(%rbp),%eax
 7f2:	33 44 24 30          	xor    0x30(%rsp),%eax
 7f6:	89 44 9d 00          	mov    %eax,0x0(%rbp,%rbx,4)
 7fa:	48 83 c5 04          	add    $0x4,%rbp
 7fe:	48 39 f5             	cmp    %rsi,%rbp
 801:	74 1d                	je     820 <br_aes_ct64_keysched+0x1b0>
 803:	33 45 00             	xor    0x0(%rbp),%eax
 806:	b9 02 00 00 00       	mov    $0x2,%ecx
 80b:	89 44 9d 00          	mov    %eax,0x0(%rbp,%rbx,4)
 80f:	48 83 c5 04          	add    $0x4,%rbp
 813:	48 39 f5             	cmp    %rsi,%rbp
 816:	0f 85 f5 fe ff ff    	jne    711 <br_aes_ct64_keysched+0xa1>
 81c:	0f 1f 40 00          	nopl   0x0(%rax)
 820:	83 ef 01             	sub    $0x1,%edi
 823:	48 8b 84 24 c0 01 00 	mov    0x1c0(%rsp),%rax
 82a:	00 
 82b:	49 be 11 11 11 11 11 	movabs $0x1111111111111111,%r14
 832:	11 11 11 
 835:	49 bd 22 22 22 22 22 	movabs $0x2222222222222222,%r13
 83c:	22 22 22 
 83f:	49 bc 44 44 44 44 44 	movabs $0x4444444444444444,%r12
 846:	44 44 44 
 849:	c1 ef 02             	shr    $0x2,%edi
 84c:	48 c1 e7 04          	shl    $0x4,%rdi
 850:	48 8d 58 08          	lea    0x8(%rax),%rbx
 854:	48 8d b4 3c 80 00 00 	lea    0x80(%rsp,%rdi,1),%rsi
 85b:	00 
 85c:	48 bf 88 88 88 88 88 	movabs $0x8888888888888888,%rdi
 863:	88 88 88 
 866:	66 2e 0f 1f 84 00 00 	cs nopw 0x0(%rax,%rax,1)
 86d:	00 00 00 
 870:	4d 89 f8             	mov    %r15,%r8
 873:	48 8d 54 24 50       	lea    0x50(%rsp),%rdx
 878:	49 83 c7 10          	add    $0x10,%r15
 87c:	48 83 c3 10          	add    $0x10,%rbx
 880:	48 8d 4c 24 30       	lea    0x30(%rsp),%rcx
 885:	e8 96 fc ff ff       	call   520 <br_aes_ct64_interleave_in>
 88a:	f3 0f 7e 4c 24 30    	movq   0x30(%rsp),%xmm1
 890:	48 8d 4c 24 30       	lea    0x30(%rsp),%rcx
 895:	f3 0f 7e 44 24 50    	movq   0x50(%rsp),%xmm0
 89b:	66 0f 6f d1          	movdqa %xmm1,%xmm2
 89f:	66 0f d6 4c 24 48    	movq   %xmm1,0x48(%rsp)
 8a5:	66 0f 6f c8          	movdqa %xmm0,%xmm1
 8a9:	66 0f 6c d2          	punpcklqdq %xmm2,%xmm2
 8ad:	66 0f 6c c9          	punpcklqdq %xmm1,%xmm1
 8b1:	66 0f d6 44 24 68    	movq   %xmm0,0x68(%rsp)
 8b7:	0f 11 54 24 38       	movups %xmm2,0x38(%rsp)
 8bc:	0f 11 4c 24 58       	movups %xmm1,0x58(%rsp)
 8c1:	e8 4a fa ff ff       	call   310 <br_aes_ct64_ortho>
 8c6:	48 8b 44 24 30       	mov    0x30(%rsp),%rax
 8cb:	48 8b 54 24 38       	mov    0x38(%rsp),%rdx
 8d0:	4c 21 f0             	and    %r14,%rax
 8d3:	4c 21 ea             	and    %r13,%rdx
 8d6:	48 09 d0             	or     %rdx,%rax
 8d9:	48 8b 54 24 40       	mov    0x40(%rsp),%rdx
 8de:	4c 21 e2             	and    %r12,%rdx
 8e1:	48 09 d0             	or     %rdx,%rax
 8e4:	48 8b 54 24 48       	mov    0x48(%rsp),%rdx
 8e9:	48 21 fa             	and    %rdi,%rdx
 8ec:	48 09 d0             	or     %rdx,%rax
 8ef:	48 8b 54 24 58       	mov    0x58(%rsp),%rdx
 8f4:	48 89 43 e8          	mov    %rax,-0x18(%rbx)
 8f8:	48 8b 44 24 50       	mov    0x50(%rsp),%rax
 8fd:	4c 21 ea             	and    %r13,%rdx
 900:	4c 21 f0             	and    %r14,%rax
 903:	48 09 d0             	or     %rdx,%rax
 906:	48 8b 54 24 60       	mov    0x60(%rsp),%rdx
 90b:	4c 21 e2             	and    %r12,%rdx
 90e:	48 09 d0             	or     %rdx,%rax
 911:	48 8b 54 24 68       	mov    0x68(%rsp),%rdx
 916:	48 21 fa             	and    %rdi,%rdx
 919:	48 09 d0             	or     %rdx,%rax
 91c:	48 89 43 f0          	mov    %rax,-0x10(%rbx)
 920:	49 39 f7             	cmp    %rsi,%r15
 923:	0f 85 47 ff ff ff    	jne    870 <br_aes_ct64_keysched+0x200>
 929:	8b 44 24 28          	mov    0x28(%rsp),%eax
 92d:	0f 28 b4 24 60 01 00 	movaps 0x160(%rsp),%xmm6
 934:	00 
 935:	48 81 c4 78 01 00 00 	add    $0x178,%rsp
 93c:	5b                   	pop    %rbx
 93d:	5e                   	pop    %rsi
 93e:	5f                   	pop    %rdi
 93f:	5d                   	pop    %rbp
 940:	41 5c                	pop    %r12
 942:	41 5d                	pop    %r13
 944:	41 5e                	pop    %r14
 946:	41 5f                	pop    %r15
 948:	c3                   	ret
 949:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
 950:	c7 44 24 28 0e 00 00 	movl   $0xe,0x28(%rsp)
 957:	00 
 958:	bf 3c 00 00 00       	mov    $0x3c,%edi
 95d:	e9 67 fd ff ff       	jmp    6c9 <br_aes_ct64_keysched+0x59>
 962:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
 968:	c7 44 24 28 0c 00 00 	movl   $0xc,0x28(%rsp)
 96f:	00 
 970:	bf 34 00 00 00       	mov    $0x34,%edi
 975:	e9 4f fd ff ff       	jmp    6c9 <br_aes_ct64_keysched+0x59>
 97a:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)

0000000000000980 <br_aes_ct64_skey_expand>:
 980:	55                   	push   %rbp
 981:	57                   	push   %rdi
 982:	56                   	push   %rsi
 983:	53                   	push   %rbx
 984:	8d 44 12 02          	lea    0x2(%rdx,%rdx,1),%eax
 988:	49 89 ca             	mov    %rcx,%r10
 98b:	85 c0                	test   %eax,%eax
 98d:	0f 84 90 00 00 00    	je     a23 <br_aes_ct64_skey_expand+0xa3>
 993:	49 bb 11 11 11 11 11 	movabs $0x1111111111111111,%r11
 99a:	11 11 11 
 99d:	49 8d 34 c0          	lea    (%r8,%rax,8),%rsi
 9a1:	31 d2                	xor    %edx,%edx
 9a3:	66 90                	xchg   %ax,%ax
 9a5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
 9ac:	00 00 00 00 
 9b0:	49 8b 00             	mov    (%r8),%rax
 9b3:	89 d5                	mov    %edx,%ebp
 9b5:	49 83 c0 08          	add    $0x8,%r8
 9b9:	48 89 c7             	mov    %rax,%rdi
 9bc:	49 89 c1             	mov    %rax,%r9
 9bf:	48 89 c1             	mov    %rax,%rcx
 9c2:	48 c1 e8 03          	shr    $0x3,%rax
 9c6:	49 d1 e9             	shr    $1,%r9
 9c9:	4c 21 df             	and    %r11,%rdi
 9cc:	48 c1 e9 02          	shr    $0x2,%rcx
 9d0:	4c 21 d8             	and    %r11,%rax
 9d3:	48 89 fb             	mov    %rdi,%rbx
 9d6:	4d 21 d9             	and    %r11,%r9
 9d9:	4c 21 d9             	and    %r11,%rcx
 9dc:	48 c1 e3 04          	shl    $0x4,%rbx
 9e0:	48 29 fb             	sub    %rdi,%rbx
 9e3:	8d 7a 01             	lea    0x1(%rdx),%edi
 9e6:	49 89 1c ea          	mov    %rbx,(%r10,%rbp,8)
 9ea:	4c 89 cb             	mov    %r9,%rbx
 9ed:	48 c1 e3 04          	shl    $0x4,%rbx
 9f1:	4c 29 cb             	sub    %r9,%rbx
 9f4:	49 89 c9             	mov    %rcx,%r9
 9f7:	49 c1 e1 04          	shl    $0x4,%r9
 9fb:	49 89 1c fa          	mov    %rbx,(%r10,%rdi,8)
 9ff:	8d 5a 02             	lea    0x2(%rdx),%ebx
 a02:	49 29 c9             	sub    %rcx,%r9
 a05:	48 89 c1             	mov    %rax,%rcx
 a08:	48 c1 e1 04          	shl    $0x4,%rcx
 a0c:	4d 89 0c da          	mov    %r9,(%r10,%rbx,8)
 a10:	44 8d 4a 03          	lea    0x3(%rdx),%r9d
 a14:	83 c2 04             	add    $0x4,%edx
 a17:	48 29 c1             	sub    %rax,%rcx
 a1a:	4b 89 0c ca          	mov    %rcx,(%r10,%r9,8)
 a1e:	4c 39 c6             	cmp    %r8,%rsi
 a21:	75 8d                	jne    9b0 <br_aes_ct64_skey_expand+0x30>
 a23:	5b                   	pop    %rbx
 a24:	5e                   	pop    %rsi
 a25:	5f                   	pop    %rdi
 a26:	5d                   	pop    %rbp
 a27:	c3                   	ret
 a28:	90                   	nop
 a29:	90                   	nop
 a2a:	90                   	nop
 a2b:	90                   	nop
 a2c:	90                   	nop
 a2d:	90                   	nop
 a2e:	90                   	nop
 a2f:	90                   	nop
