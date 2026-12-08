
H:\code\Projects\CryptoLab\audits\independent-2026-12-06\reproductions\ct-clang-ghash.obj:     file format pe-x86-64


Disassembly of section .text:

0000000000000000 <br_ghash_ctmul>:
   0:	41 57                	push   %r15
   2:	41 56                	push   %r14
   4:	41 55                	push   %r13
   6:	41 54                	push   %r12
   8:	56                   	push   %rsi
   9:	57                   	push   %rdi
   a:	55                   	push   %rbp
   b:	53                   	push   %rbx
   c:	48 81 ec b8 00 00 00 	sub    $0xb8,%rsp
  13:	4c 89 44 24 68       	mov    %r8,0x68(%rsp)
  18:	8b 19                	mov    (%rcx),%ebx
  1a:	44 8b 69 04          	mov    0x4(%rcx),%r13d
  1e:	0f cb                	bswap  %ebx
  20:	41 0f cd             	bswap  %r13d
  23:	44 8b 71 08          	mov    0x8(%rcx),%r14d
  27:	41 0f ce             	bswap  %r14d
  2a:	48 89 8c 24 a0 00 00 	mov    %rcx,0xa0(%rsp)
  31:	00 
  32:	8b 69 0c             	mov    0xc(%rcx),%ebp
  35:	0f cd                	bswap  %ebp
  37:	4d 85 c9             	test   %r9,%r9
  3a:	0f 84 79 04 00 00    	je     4b9 <br_ghash_ctmul+0x4b9>
  40:	4d 89 cf             	mov    %r9,%r15
  43:	8b 02                	mov    (%rdx),%eax
  45:	8b 4a 04             	mov    0x4(%rdx),%ecx
  48:	0f c8                	bswap  %eax
  4a:	0f c9                	bswap  %ecx
  4c:	44 8b 42 08          	mov    0x8(%rdx),%r8d
  50:	41 0f c8             	bswap  %r8d
  53:	8b 52 0c             	mov    0xc(%rdx),%edx
  56:	0f ca                	bswap  %edx
  58:	41 89 d1             	mov    %edx,%r9d
  5b:	45 31 c1             	xor    %r8d,%r9d
  5e:	44 89 8c 24 84 00 00 	mov    %r9d,0x84(%rsp)
  65:	00 
  66:	41 89 c9             	mov    %ecx,%r9d
  69:	41 31 c1             	xor    %eax,%r9d
  6c:	44 89 8c 24 80 00 00 	mov    %r9d,0x80(%rsp)
  73:	00 
  74:	89 94 24 88 00 00 00 	mov    %edx,0x88(%rsp)
  7b:	89 8c 24 90 00 00 00 	mov    %ecx,0x90(%rsp)
  82:	31 ca                	xor    %ecx,%edx
  84:	44 89 84 24 8c 00 00 	mov    %r8d,0x8c(%rsp)
  8b:	00 
  8c:	89 84 24 94 00 00 00 	mov    %eax,0x94(%rsp)
  93:	41 31 c0             	xor    %eax,%r8d
  96:	89 54 24 7c          	mov    %edx,0x7c(%rsp)
  9a:	44 89 44 24 78       	mov    %r8d,0x78(%rsp)
  9f:	44 31 c2             	xor    %r8d,%edx
  a2:	89 54 24 74          	mov    %edx,0x74(%rsp)
  a6:	49 bc 88 88 88 88 88 	movabs $0x888888888888888,%r12
  ad:	88 88 08 
  b0:	49 83 ff 10          	cmp    $0x10,%r15
  b4:	72 2a                	jb     e0 <br_ghash_ctmul+0xe0>
  b6:	48 8b 44 24 68       	mov    0x68(%rsp),%rax
  bb:	48 89 c6             	mov    %rax,%rsi
  be:	48 8d 78 10          	lea    0x10(%rax),%rdi
  c2:	49 83 c7 f0          	add    $0xfffffffffffffff0,%r15
  c6:	4c 89 bc 24 98 00 00 	mov    %r15,0x98(%rsp)
  cd:	00 
  ce:	48 89 7c 24 68       	mov    %rdi,0x68(%rsp)
  d3:	eb 4a                	jmp    11f <br_ghash_ctmul+0x11f>
  d5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
  dc:	00 00 00 00 
  e0:	48 8d b4 24 a8 00 00 	lea    0xa8(%rsp),%rsi
  e7:	00 
  e8:	48 89 f1             	mov    %rsi,%rcx
  eb:	48 8b 54 24 68       	mov    0x68(%rsp),%rdx
  f0:	4d 89 f8             	mov    %r15,%r8
  f3:	e8 00 00 00 00       	call   f8 <br_ghash_ctmul+0xf8>
			f4: IMAGE_REL_AMD64_REL32	memcpy
  f8:	4a 8d 0c 3c          	lea    (%rsp,%r15,1),%rcx
  fc:	48 81 c1 a8 00 00 00 	add    $0xa8,%rcx
 103:	41 b8 10 00 00 00    	mov    $0x10,%r8d
 109:	4d 29 f8             	sub    %r15,%r8
 10c:	31 d2                	xor    %edx,%edx
 10e:	e8 00 00 00 00       	call   113 <br_ghash_ctmul+0x113>
			10f: IMAGE_REL_AMD64_REL32	memset
 113:	48 c7 84 24 98 00 00 	movq   $0x0,0x98(%rsp)
 11a:	00 00 00 00 00 
 11f:	8b 0e                	mov    (%rsi),%ecx
 121:	0f c9                	bswap  %ecx
 123:	31 d9                	xor    %ebx,%ecx
 125:	8b 56 04             	mov    0x4(%rsi),%edx
 128:	0f ca                	bswap  %edx
 12a:	44 31 ea             	xor    %r13d,%edx
 12d:	8b 46 08             	mov    0x8(%rsi),%eax
 130:	0f c8                	bswap  %eax
 132:	44 31 f0             	xor    %r14d,%eax
 135:	44 8b 46 0c          	mov    0xc(%rsi),%r8d
 139:	41 0f c8             	bswap  %r8d
 13c:	41 31 e8             	xor    %ebp,%r8d
 13f:	44 89 44 24 44       	mov    %r8d,0x44(%rsp)
 144:	89 44 24 48          	mov    %eax,0x48(%rsp)
 148:	45 89 c1             	mov    %r8d,%r9d
 14b:	41 31 c1             	xor    %eax,%r9d
 14e:	44 89 4c 24 4c       	mov    %r9d,0x4c(%rsp)
 153:	89 54 24 50          	mov    %edx,0x50(%rsp)
 157:	89 4c 24 54          	mov    %ecx,0x54(%rsp)
 15b:	41 31 d0             	xor    %edx,%r8d
 15e:	31 ca                	xor    %ecx,%edx
 160:	89 54 24 58          	mov    %edx,0x58(%rsp)
 164:	31 c8                	xor    %ecx,%eax
 166:	44 89 44 24 5c       	mov    %r8d,0x5c(%rsp)
 16b:	89 44 24 60          	mov    %eax,0x60(%rsp)
 16f:	44 31 c0             	xor    %r8d,%eax
 172:	8b 8c 24 88 00 00 00 	mov    0x88(%rsp),%ecx
 179:	89 4c 24 20          	mov    %ecx,0x20(%rsp)
 17d:	8b 8c 24 8c 00 00 00 	mov    0x8c(%rsp),%ecx
 184:	89 4c 24 24          	mov    %ecx,0x24(%rsp)
 188:	8b 8c 24 84 00 00 00 	mov    0x84(%rsp),%ecx
 18f:	89 4c 24 28          	mov    %ecx,0x28(%rsp)
 193:	8b 8c 24 90 00 00 00 	mov    0x90(%rsp),%ecx
 19a:	89 4c 24 2c          	mov    %ecx,0x2c(%rsp)
 19e:	8b 8c 24 94 00 00 00 	mov    0x94(%rsp),%ecx
 1a5:	89 4c 24 30          	mov    %ecx,0x30(%rsp)
 1a9:	8b 8c 24 80 00 00 00 	mov    0x80(%rsp),%ecx
 1b0:	89 4c 24 34          	mov    %ecx,0x34(%rsp)
 1b4:	8b 4c 24 7c          	mov    0x7c(%rsp),%ecx
 1b8:	89 4c 24 38          	mov    %ecx,0x38(%rsp)
 1bc:	8b 4c 24 78          	mov    0x78(%rsp),%ecx
 1c0:	89 4c 24 3c          	mov    %ecx,0x3c(%rsp)
 1c4:	89 44 24 64          	mov    %eax,0x64(%rsp)
 1c8:	8b 44 24 74          	mov    0x74(%rsp),%eax
 1cc:	89 44 24 40          	mov    %eax,0x40(%rsp)
 1d0:	31 c0                	xor    %eax,%eax
 1d2:	49 be 44 44 44 44 44 	movabs $0x4444444444444444,%r14
 1d9:	44 44 44 
 1dc:	0f 1f 40 00          	nopl   0x0(%rax)
 1e0:	44 8b 44 84 44       	mov    0x44(%rsp,%rax,4),%r8d
 1e5:	8b 6c 84 20          	mov    0x20(%rsp,%rax,4),%ebp
 1e9:	41 89 ef             	mov    %ebp,%r15d
 1ec:	41 81 e7 11 11 11 11 	and    $0x11111111,%r15d
 1f3:	4c 89 e6             	mov    %r12,%rsi
 1f6:	41 89 ec             	mov    %ebp,%r12d
 1f9:	41 81 e4 22 22 22 22 	and    $0x22222222,%r12d
 200:	41 89 ea             	mov    %ebp,%r10d
 203:	41 81 e2 44 44 44 44 	and    $0x44444444,%r10d
 20a:	81 e5 88 88 88 88    	and    $0x88888888,%ebp
 210:	45 89 c3             	mov    %r8d,%r11d
 213:	41 81 e3 11 11 11 11 	and    $0x11111111,%r11d
 21a:	44 89 c3             	mov    %r8d,%ebx
 21d:	81 e3 22 22 22 22    	and    $0x22222222,%ebx
 223:	45 89 c5             	mov    %r8d,%r13d
 226:	41 81 e5 44 44 44 44 	and    $0x44444444,%r13d
 22d:	41 81 e0 88 88 88 88 	and    $0x88888888,%r8d
 234:	4d 89 f9             	mov    %r15,%r9
 237:	4d 0f af cb          	imul   %r11,%r9
 23b:	4c 89 e2             	mov    %r12,%rdx
 23e:	49 0f af d0          	imul   %r8,%rdx
 242:	4c 31 ca             	xor    %r9,%rdx
 245:	4d 89 d1             	mov    %r10,%r9
 248:	4d 0f af cd          	imul   %r13,%r9
 24c:	48 89 e9             	mov    %rbp,%rcx
 24f:	48 0f af cb          	imul   %rbx,%rcx
 253:	4c 31 c9             	xor    %r9,%rcx
 256:	48 31 d1             	xor    %rdx,%rcx
 259:	48 ba 11 11 11 11 11 	movabs $0x1111111111111111,%rdx
 260:	11 11 11 
 263:	48 21 d1             	and    %rdx,%rcx
 266:	4c 89 fa             	mov    %r15,%rdx
 269:	48 0f af d3          	imul   %rbx,%rdx
 26d:	4d 89 e1             	mov    %r12,%r9
 270:	4d 0f af cb          	imul   %r11,%r9
 274:	49 31 d1             	xor    %rdx,%r9
 277:	4c 89 d2             	mov    %r10,%rdx
 27a:	49 0f af d0          	imul   %r8,%rdx
 27e:	48 89 ef             	mov    %rbp,%rdi
 281:	49 0f af fd          	imul   %r13,%rdi
 285:	48 31 d7             	xor    %rdx,%rdi
 288:	4c 31 cf             	xor    %r9,%rdi
 28b:	48 ba 22 22 22 22 22 	movabs $0x2222222222222222,%rdx
 292:	22 22 22 
 295:	48 21 d7             	and    %rdx,%rdi
 298:	48 09 cf             	or     %rcx,%rdi
 29b:	4c 89 f9             	mov    %r15,%rcx
 29e:	49 0f af cd          	imul   %r13,%rcx
 2a2:	4c 89 e2             	mov    %r12,%rdx
 2a5:	48 0f af d3          	imul   %rbx,%rdx
 2a9:	48 31 ca             	xor    %rcx,%rdx
 2ac:	4c 89 d1             	mov    %r10,%rcx
 2af:	49 0f af cb          	imul   %r11,%rcx
 2b3:	49 89 e9             	mov    %rbp,%r9
 2b6:	4d 0f af c8          	imul   %r8,%r9
 2ba:	49 31 c9             	xor    %rcx,%r9
 2bd:	49 31 d1             	xor    %rdx,%r9
 2c0:	4d 21 f1             	and    %r14,%r9
 2c3:	49 09 f9             	or     %rdi,%r9
 2c6:	4d 0f af f8          	imul   %r8,%r15
 2ca:	4d 0f af e5          	imul   %r13,%r12
 2ce:	4d 31 fc             	xor    %r15,%r12
 2d1:	4c 0f af d3          	imul   %rbx,%r10
 2d5:	49 0f af eb          	imul   %r11,%rbp
 2d9:	4c 31 d5             	xor    %r10,%rbp
 2dc:	4c 31 e5             	xor    %r12,%rbp
 2df:	49 89 f4             	mov    %rsi,%r12
 2e2:	48 21 f5             	and    %rsi,%rbp
 2e5:	4c 09 cd             	or     %r9,%rbp
 2e8:	89 6c 84 44          	mov    %ebp,0x44(%rsp,%rax,4)
 2ec:	48 c1 ed 20          	shr    $0x20,%rbp
 2f0:	89 6c 84 20          	mov    %ebp,0x20(%rsp,%rax,4)
 2f4:	48 ff c0             	inc    %rax
 2f7:	48 83 f8 09          	cmp    $0x9,%rax
 2fb:	0f 85 df fe ff ff    	jne    1e0 <br_ghash_ctmul+0x1e0>
 301:	8b 44 24 44          	mov    0x44(%rsp),%eax
 305:	44 8b 54 24 48       	mov    0x48(%rsp),%r10d
 30a:	8b 4c 24 20          	mov    0x20(%rsp),%ecx
 30e:	44 8b 44 24 24       	mov    0x24(%rsp),%r8d
 313:	8b 54 24 4c          	mov    0x4c(%rsp),%edx
 317:	31 ca                	xor    %ecx,%edx
 319:	44 89 d6             	mov    %r10d,%esi
 31c:	31 c6                	xor    %eax,%esi
 31e:	31 d6                	xor    %edx,%esi
 320:	33 4c 24 28          	xor    0x28(%rsp),%ecx
 324:	45 31 c2             	xor    %r8d,%r10d
 327:	41 31 ca             	xor    %ecx,%r10d
 32a:	8b 5c 24 50          	mov    0x50(%rsp),%ebx
 32e:	44 8b 4c 24 2c       	mov    0x2c(%rsp),%r9d
 333:	8b 54 24 54          	mov    0x54(%rsp),%edx
 337:	8b 4c 24 58          	mov    0x58(%rsp),%ecx
 33b:	44 31 c9             	xor    %r9d,%ecx
 33e:	41 89 d3             	mov    %edx,%r11d
 341:	41 31 db             	xor    %ebx,%r11d
 344:	41 31 cb             	xor    %ecx,%r11d
 347:	8b 4c 24 30          	mov    0x30(%rsp),%ecx
 34b:	44 33 4c 24 34       	xor    0x34(%rsp),%r9d
 350:	31 ca                	xor    %ecx,%edx
 352:	44 31 ca             	xor    %r9d,%edx
 355:	8b 7c 24 5c          	mov    0x5c(%rsp),%edi
 359:	44 8b 7c 24 38       	mov    0x38(%rsp),%r15d
 35e:	44 8b 4c 24 60       	mov    0x60(%rsp),%r9d
 363:	44 8b 6c 24 3c       	mov    0x3c(%rsp),%r13d
 368:	41 89 de             	mov    %ebx,%r14d
 36b:	41 31 c6             	xor    %eax,%r14d
 36e:	41 31 fe             	xor    %edi,%r14d
 371:	45 31 d6             	xor    %r10d,%r14d
 374:	8b 6c 24 64          	mov    0x64(%rsp),%ebp
 378:	44 31 c5             	xor    %r8d,%ebp
 37b:	44 31 dd             	xor    %r11d,%ebp
 37e:	31 f7                	xor    %esi,%edi
 380:	31 ef                	xor    %ebp,%edi
 382:	89 d5                	mov    %edx,%ebp
 384:	44 31 fd             	xor    %r15d,%ebp
 387:	45 31 cf             	xor    %r9d,%r15d
 38a:	41 31 ff             	xor    %edi,%r15d
 38d:	33 5c 24 40          	xor    0x40(%rsp),%ebx
 391:	44 31 d3             	xor    %r10d,%ebx
 394:	31 eb                	xor    %ebp,%ebx
 396:	45 31 e9             	xor    %r13d,%r9d
 399:	41 31 d9             	xor    %ebx,%r9d
 39c:	41 31 c8             	xor    %ecx,%r8d
 39f:	45 31 e8             	xor    %r13d,%r8d
 3a2:	45 31 d8             	xor    %r11d,%r8d
 3a5:	44 8d 1c 00          	lea    (%rax,%rax,1),%r11d
 3a9:	0f a4 d1 01          	shld   $0x1,%edx,%ecx
 3ad:	44 0f a4 c2 01       	shld   $0x1,%r8d,%edx
 3b2:	45 0f a4 c8 01       	shld   $0x1,%r9d,%r8d
 3b7:	45 0f a4 f9 01       	shld   $0x1,%r15d,%r9d
 3bc:	45 0f a4 f7 01       	shld   $0x1,%r14d,%r15d
 3c1:	41 0f a4 f6 01       	shld   $0x1,%esi,%r14d
 3c6:	0f a4 c6 01          	shld   $0x1,%eax,%esi
 3ca:	41 89 c2             	mov    %eax,%r10d
 3cd:	41 81 e2 ff ff ff 7f 	and    $0x7fffffff,%r10d
 3d4:	44 89 df             	mov    %r11d,%edi
 3d7:	c1 ef 02             	shr    $0x2,%edi
 3da:	44 31 d7             	xor    %r10d,%edi
 3dd:	45 89 da             	mov    %r11d,%r10d
 3e0:	41 c1 ea 07          	shr    $0x7,%r10d
 3e4:	41 31 fa             	xor    %edi,%r10d
 3e7:	45 31 da             	xor    %r11d,%r10d
 3ea:	45 31 ca             	xor    %r9d,%r10d
 3ed:	41 89 c1             	mov    %eax,%r9d
 3f0:	41 c1 e1 1f          	shl    $0x1f,%r9d
 3f4:	c1 e0 1a             	shl    $0x1a,%eax
 3f7:	44 31 c8             	xor    %r9d,%eax
 3fa:	44 31 f8             	xor    %r15d,%eax
 3fd:	41 89 f1             	mov    %esi,%r9d
 400:	41 d1 e9             	shr    $1,%r9d
 403:	41 89 f3             	mov    %esi,%r11d
 406:	41 c1 eb 02          	shr    $0x2,%r11d
 40a:	45 31 cb             	xor    %r9d,%r11d
 40d:	41 89 f1             	mov    %esi,%r9d
 410:	41 c1 e9 07          	shr    $0x7,%r9d
 414:	45 31 d9             	xor    %r11d,%r9d
 417:	45 31 c1             	xor    %r8d,%r9d
 41a:	41 31 f1             	xor    %esi,%r9d
 41d:	41 89 f0             	mov    %esi,%r8d
 420:	41 c1 e0 1f          	shl    $0x1f,%r8d
 424:	41 89 f3             	mov    %esi,%r11d
 427:	41 c1 e3 1e          	shl    $0x1e,%r11d
 42b:	45 31 c3             	xor    %r8d,%r11d
 42e:	c1 e6 19             	shl    $0x19,%esi
 431:	44 31 de             	xor    %r11d,%esi
 434:	44 31 d6             	xor    %r10d,%esi
 437:	89 f5                	mov    %esi,%ebp
 439:	45 89 f0             	mov    %r14d,%r8d
 43c:	41 d1 e8             	shr    $1,%r8d
 43f:	45 89 f2             	mov    %r14d,%r10d
 442:	41 c1 ea 02          	shr    $0x2,%r10d
 446:	45 31 c2             	xor    %r8d,%r10d
 449:	45 89 f0             	mov    %r14d,%r8d
 44c:	41 c1 e8 07          	shr    $0x7,%r8d
 450:	41 31 d0             	xor    %edx,%r8d
 453:	45 31 d0             	xor    %r10d,%r8d
 456:	45 31 f0             	xor    %r14d,%r8d
 459:	44 89 f2             	mov    %r14d,%edx
 45c:	c1 e2 1f             	shl    $0x1f,%edx
 45f:	45 89 f2             	mov    %r14d,%r10d
 462:	41 c1 e2 1e          	shl    $0x1e,%r10d
 466:	41 31 d2             	xor    %edx,%r10d
 469:	41 c1 e6 19          	shl    $0x19,%r14d
 46d:	45 31 d6             	xor    %r10d,%r14d
 470:	45 31 ce             	xor    %r9d,%r14d
 473:	89 c2                	mov    %eax,%edx
 475:	d1 ea                	shr    $1,%edx
 477:	41 89 c1             	mov    %eax,%r9d
 47a:	41 c1 e9 02          	shr    $0x2,%r9d
 47e:	41 31 d1             	xor    %edx,%r9d
 481:	89 c3                	mov    %eax,%ebx
 483:	c1 eb 07             	shr    $0x7,%ebx
 486:	31 cb                	xor    %ecx,%ebx
 488:	44 31 cb             	xor    %r9d,%ebx
 48b:	31 c3                	xor    %eax,%ebx
 48d:	44 89 f8             	mov    %r15d,%eax
 490:	c1 e0 1f             	shl    $0x1f,%eax
 493:	44 89 f9             	mov    %r15d,%ecx
 496:	c1 e1 1e             	shl    $0x1e,%ecx
 499:	31 c1                	xor    %eax,%ecx
 49b:	41 c1 e7 19          	shl    $0x19,%r15d
 49f:	41 31 cf             	xor    %ecx,%r15d
 4a2:	45 31 c7             	xor    %r8d,%r15d
 4a5:	45 89 fd             	mov    %r15d,%r13d
 4a8:	4c 8b bc 24 98 00 00 	mov    0x98(%rsp),%r15
 4af:	00 
 4b0:	4d 85 ff             	test   %r15,%r15
 4b3:	0f 85 f7 fb ff ff    	jne    b0 <br_ghash_ctmul+0xb0>
 4b9:	89 d8                	mov    %ebx,%eax
 4bb:	c1 e8 18             	shr    $0x18,%eax
 4be:	48 8b 8c 24 a0 00 00 	mov    0xa0(%rsp),%rcx
 4c5:	00 
 4c6:	88 01                	mov    %al,(%rcx)
 4c8:	89 d8                	mov    %ebx,%eax
 4ca:	c1 e8 10             	shr    $0x10,%eax
 4cd:	88 41 01             	mov    %al,0x1(%rcx)
 4d0:	88 79 02             	mov    %bh,0x2(%rcx)
 4d3:	88 59 03             	mov    %bl,0x3(%rcx)
 4d6:	44 89 ea             	mov    %r13d,%edx
 4d9:	44 89 e8             	mov    %r13d,%eax
 4dc:	c1 e8 18             	shr    $0x18,%eax
 4df:	88 41 04             	mov    %al,0x4(%rcx)
 4e2:	44 89 e8             	mov    %r13d,%eax
 4e5:	c1 e8 10             	shr    $0x10,%eax
 4e8:	88 41 05             	mov    %al,0x5(%rcx)
 4eb:	88 71 06             	mov    %dh,0x6(%rcx)
 4ee:	88 51 07             	mov    %dl,0x7(%rcx)
 4f1:	44 89 f2             	mov    %r14d,%edx
 4f4:	44 89 f0             	mov    %r14d,%eax
 4f7:	c1 e8 18             	shr    $0x18,%eax
 4fa:	88 41 08             	mov    %al,0x8(%rcx)
 4fd:	44 89 f0             	mov    %r14d,%eax
 500:	c1 e8 10             	shr    $0x10,%eax
 503:	88 41 09             	mov    %al,0x9(%rcx)
 506:	88 71 0a             	mov    %dh,0xa(%rcx)
 509:	88 51 0b             	mov    %dl,0xb(%rcx)
 50c:	89 ea                	mov    %ebp,%edx
 50e:	89 e8                	mov    %ebp,%eax
 510:	c1 e8 18             	shr    $0x18,%eax
 513:	88 41 0c             	mov    %al,0xc(%rcx)
 516:	89 e8                	mov    %ebp,%eax
 518:	c1 e8 10             	shr    $0x10,%eax
 51b:	88 41 0d             	mov    %al,0xd(%rcx)
 51e:	88 71 0e             	mov    %dh,0xe(%rcx)
 521:	88 51 0f             	mov    %dl,0xf(%rcx)
 524:	48 81 c4 b8 00 00 00 	add    $0xb8,%rsp
 52b:	5b                   	pop    %rbx
 52c:	5d                   	pop    %rbp
 52d:	5f                   	pop    %rdi
 52e:	5e                   	pop    %rsi
 52f:	41 5c                	pop    %r12
 531:	41 5d                	pop    %r13
 533:	41 5e                	pop    %r14
 535:	41 5f                	pop    %r15
 537:	c3                   	ret
