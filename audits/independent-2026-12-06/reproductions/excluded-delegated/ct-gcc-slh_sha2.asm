
H:\code\Projects\CryptoLab\audits\independent-2026-12-06\reproductions\ct-gcc-slh_sha2.obj:     file format pe-x86-64


Disassembly of section .text:

0000000000000000 <sha2_256_prf_msg>:
       0:	41 54                	push   %r12
       2:	55                   	push   %rbp
       3:	57                   	push   %rdi
       4:	56                   	push   %rsi
       5:	53                   	push   %rbx
       6:	48 81 ec 10 01 00 00 	sub    $0x110,%rsp
       d:	48 8b 01             	mov    (%rcx),%rax
      10:	8b 58 08             	mov    0x8(%rax),%ebx
      13:	48 89 d6             	mov    %rdx,%rsi
      16:	4c 89 c5             	mov    %r8,%rbp
      19:	48 8d 51 28          	lea    0x28(%rcx),%rdx
      1d:	49 89 d8             	mov    %rbx,%r8
      20:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
      25:	4c 89 cf             	mov    %r9,%rdi
      28:	49 89 dc             	mov    %rbx,%r12
      2b:	e8 00 00 00 00       	call   30 <sha2_256_prf_msg+0x30>
			2c: IMAGE_REL_AMD64_REL32	memcpy
      30:	85 db                	test   %ebx,%ebx
      32:	0f 84 fa 00 00 00    	je     132 <sha2_256_prf_msg+0x132>
      38:	8d 43 ff             	lea    -0x1(%rbx),%eax
      3b:	83 f8 0e             	cmp    $0xe,%eax
      3e:	0f 86 2a 03 00 00    	jbe    36e <sha2_256_prf_msg+0x36e>
      44:	66 0f 6f 4c 24 40    	movdqa 0x40(%rsp),%xmm1
      4a:	b9 36 36 36 36       	mov    $0x36363636,%ecx
      4f:	89 d8                	mov    %ebx,%eax
      51:	66 0f 6e c1          	movd   %ecx,%xmm0
      55:	c1 e8 04             	shr    $0x4,%eax
      58:	66 0f 70 c0 00       	pshufd $0x0,%xmm0,%xmm0
      5d:	66 0f ef c8          	pxor   %xmm0,%xmm1
      61:	0f 29 4c 24 40       	movaps %xmm1,0x40(%rsp)
      66:	83 f8 01             	cmp    $0x1,%eax
      69:	74 33                	je     9e <sha2_256_prf_msg+0x9e>
      6b:	66 0f 6f 4c 24 50    	movdqa 0x50(%rsp),%xmm1
      71:	66 0f ef c8          	pxor   %xmm0,%xmm1
      75:	0f 29 4c 24 50       	movaps %xmm1,0x50(%rsp)
      7a:	83 f8 02             	cmp    $0x2,%eax
      7d:	74 1f                	je     9e <sha2_256_prf_msg+0x9e>
      7f:	66 0f 6f 4c 24 60    	movdqa 0x60(%rsp),%xmm1
      85:	66 0f ef c8          	pxor   %xmm0,%xmm1
      89:	0f 29 4c 24 60       	movaps %xmm1,0x60(%rsp)
      8e:	83 f8 03             	cmp    $0x3,%eax
      91:	74 0b                	je     9e <sha2_256_prf_msg+0x9e>
      93:	66 0f ef 44 24 70    	pxor   0x70(%rsp),%xmm0
      99:	0f 29 44 24 70       	movaps %xmm0,0x70(%rsp)
      9e:	c1 e0 04             	shl    $0x4,%eax
      a1:	41 39 c4             	cmp    %eax,%r12d
      a4:	0f 84 88 00 00 00    	je     132 <sha2_256_prf_msg+0x132>
      aa:	44 89 e1             	mov    %r12d,%ecx
      ad:	29 c1                	sub    %eax,%ecx
      af:	8d 51 ff             	lea    -0x1(%rcx),%edx
      b2:	83 fa 06             	cmp    $0x6,%edx
      b5:	76 26                	jbe    dd <sha2_256_prf_msg+0xdd>
      b7:	f3 0f 7e 0d b8 03 00 	movq   0x3b8(%rip),%xmm1        # 477 <sha2_256_h_msg+0xc7>
      be:	00 
			bb: IMAGE_REL_AMD64_REL32	.rdata
      bf:	89 c2                	mov    %eax,%edx
      c1:	f3 0f 7e 44 14 40    	movq   0x40(%rsp,%rdx,1),%xmm0
      c7:	66 0f ef c1          	pxor   %xmm1,%xmm0
      cb:	66 0f d6 44 14 40    	movq   %xmm0,0x40(%rsp,%rdx,1)
      d1:	89 ca                	mov    %ecx,%edx
      d3:	83 e2 f8             	and    $0xfffffff8,%edx
      d6:	83 e1 07             	and    $0x7,%ecx
      d9:	74 57                	je     132 <sha2_256_prf_msg+0x132>
      db:	01 d0                	add    %edx,%eax
      dd:	89 c2                	mov    %eax,%edx
      df:	80 74 14 40 36       	xorb   $0x36,0x40(%rsp,%rdx,1)
      e4:	8d 50 01             	lea    0x1(%rax),%edx
      e7:	44 39 e2             	cmp    %r12d,%edx
      ea:	73 46                	jae    132 <sha2_256_prf_msg+0x132>
      ec:	80 74 14 40 36       	xorb   $0x36,0x40(%rsp,%rdx,1)
      f1:	8d 50 02             	lea    0x2(%rax),%edx
      f4:	44 39 e2             	cmp    %r12d,%edx
      f7:	73 39                	jae    132 <sha2_256_prf_msg+0x132>
      f9:	80 74 14 40 36       	xorb   $0x36,0x40(%rsp,%rdx,1)
      fe:	8d 50 03             	lea    0x3(%rax),%edx
     101:	44 39 e2             	cmp    %r12d,%edx
     104:	73 2c                	jae    132 <sha2_256_prf_msg+0x132>
     106:	80 74 14 40 36       	xorb   $0x36,0x40(%rsp,%rdx,1)
     10b:	8d 50 04             	lea    0x4(%rax),%edx
     10e:	44 39 e2             	cmp    %r12d,%edx
     111:	73 1f                	jae    132 <sha2_256_prf_msg+0x132>
     113:	80 74 14 40 36       	xorb   $0x36,0x40(%rsp,%rdx,1)
     118:	8d 50 05             	lea    0x5(%rax),%edx
     11b:	44 39 e2             	cmp    %r12d,%edx
     11e:	73 12                	jae    132 <sha2_256_prf_msg+0x132>
     120:	83 c0 06             	add    $0x6,%eax
     123:	80 74 14 40 36       	xorb   $0x36,0x40(%rsp,%rdx,1)
     128:	44 39 e0             	cmp    %r12d,%eax
     12b:	73 05                	jae    132 <sha2_256_prf_msg+0x132>
     12d:	80 74 04 40 36       	xorb   $0x36,0x40(%rsp,%rax,1)
     132:	b8 40 00 00 00       	mov    $0x40,%eax
     137:	48 8d 54 1c 40       	lea    0x40(%rsp,%rbx,1),%rdx
     13c:	48 b9 36 36 36 36 36 	movabs $0x3636363636363636,%rcx
     143:	36 36 36 
     146:	66 48 0f 6e c1       	movq   %rcx,%xmm0
     14b:	48 29 d8             	sub    %rbx,%rax
     14e:	66 0f 6c c0          	punpcklqdq %xmm0,%xmm0
     152:	83 f8 40             	cmp    $0x40,%eax
     155:	0f 83 47 01 00 00    	jae    2a2 <sha2_256_prf_msg+0x2a2>
     15b:	a8 20                	test   $0x20,%al
     15d:	0f 85 f3 01 00 00    	jne    356 <sha2_256_prf_msg+0x356>
     163:	a8 10                	test   $0x10,%al
     165:	0f 85 0a 02 00 00    	jne    375 <sha2_256_prf_msg+0x375>
     16b:	a8 08                	test   $0x8,%al
     16d:	0f 85 11 02 00 00    	jne    384 <sha2_256_prf_msg+0x384>
     173:	a8 04                	test   $0x4,%al
     175:	0f 85 18 02 00 00    	jne    393 <sha2_256_prf_msg+0x393>
     17b:	85 c0                	test   %eax,%eax
     17d:	0f 85 b7 01 00 00    	jne    33a <sha2_256_prf_msg+0x33a>
     183:	48 8d 8c 24 80 00 00 	lea    0x80(%rsp),%rcx
     18a:	00 
     18b:	e8 00 00 00 00       	call   190 <sha2_256_prf_msg+0x190>
			18c: IMAGE_REL_AMD64_REL32	sha2_256_init
     190:	41 b8 40 00 00 00    	mov    $0x40,%r8d
     196:	48 8d 54 24 40       	lea    0x40(%rsp),%rdx
     19b:	48 8d 8c 24 80 00 00 	lea    0x80(%rsp),%rcx
     1a2:	00 
     1a3:	e8 00 00 00 00       	call   1a8 <sha2_256_prf_msg+0x1a8>
			1a4: IMAGE_REL_AMD64_REL32	sha2_256_update
     1a8:	49 89 d8             	mov    %rbx,%r8
     1ab:	48 89 ea             	mov    %rbp,%rdx
     1ae:	48 8d 8c 24 80 00 00 	lea    0x80(%rsp),%rcx
     1b5:	00 
     1b6:	e8 00 00 00 00       	call   1bb <sha2_256_prf_msg+0x1bb>
			1b7: IMAGE_REL_AMD64_REL32	sha2_256_update
     1bb:	48 81 bc 24 70 01 00 	cmpq   $0x100,0x170(%rsp)
     1c2:	00 00 01 00 00 
     1c7:	0f 85 22 01 00 00    	jne    2ef <sha2_256_prf_msg+0x2ef>
     1cd:	4c 8b 84 24 60 01 00 	mov    0x160(%rsp),%r8
     1d4:	00 
     1d5:	48 89 fa             	mov    %rdi,%rdx
     1d8:	48 8d 8c 24 80 00 00 	lea    0x80(%rsp),%rcx
     1df:	00 
     1e0:	e8 00 00 00 00       	call   1e5 <sha2_256_prf_msg+0x1e5>
			1e1: IMAGE_REL_AMD64_REL32	sha2_256_update
     1e5:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
     1ea:	41 b8 20 00 00 00    	mov    $0x20,%r8d
     1f0:	48 8d 8c 24 80 00 00 	lea    0x80(%rsp),%rcx
     1f7:	00 
     1f8:	e8 00 00 00 00       	call   1fd <sha2_256_prf_msg+0x1fd>
			1f9: IMAGE_REL_AMD64_REL32	sha2_256_final_len
     1fd:	b8 6a 6a 6a 6a       	mov    $0x6a6a6a6a,%eax
     202:	66 0f 6f 4c 24 40    	movdqa 0x40(%rsp),%xmm1
     208:	48 8d 8c 24 80 00 00 	lea    0x80(%rsp),%rcx
     20f:	00 
     210:	66 0f 6e c0          	movd   %eax,%xmm0
     214:	66 0f 70 c0 00       	pshufd $0x0,%xmm0,%xmm0
     219:	66 0f ef c8          	pxor   %xmm0,%xmm1
     21d:	0f 29 4c 24 40       	movaps %xmm1,0x40(%rsp)
     222:	66 0f 6f 4c 24 50    	movdqa 0x50(%rsp),%xmm1
     228:	66 0f ef c8          	pxor   %xmm0,%xmm1
     22c:	0f 29 4c 24 50       	movaps %xmm1,0x50(%rsp)
     231:	66 0f 6f 4c 24 60    	movdqa 0x60(%rsp),%xmm1
     237:	66 0f ef c8          	pxor   %xmm0,%xmm1
     23b:	66 0f ef 44 24 70    	pxor   0x70(%rsp),%xmm0
     241:	0f 29 4c 24 60       	movaps %xmm1,0x60(%rsp)
     246:	0f 29 44 24 70       	movaps %xmm0,0x70(%rsp)
     24b:	e8 00 00 00 00       	call   250 <sha2_256_prf_msg+0x250>
			24c: IMAGE_REL_AMD64_REL32	sha2_256_init
     250:	48 8d 54 24 40       	lea    0x40(%rsp),%rdx
     255:	48 8d 8c 24 80 00 00 	lea    0x80(%rsp),%rcx
     25c:	00 
     25d:	41 b8 40 00 00 00    	mov    $0x40,%r8d
     263:	e8 00 00 00 00       	call   268 <sha2_256_prf_msg+0x268>
			264: IMAGE_REL_AMD64_REL32	sha2_256_update
     268:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
     26d:	48 8d 8c 24 80 00 00 	lea    0x80(%rsp),%rcx
     274:	00 
     275:	41 b8 20 00 00 00    	mov    $0x20,%r8d
     27b:	e8 00 00 00 00       	call   280 <sha2_256_prf_msg+0x280>
			27c: IMAGE_REL_AMD64_REL32	sha2_256_update
     280:	49 89 d8             	mov    %rbx,%r8
     283:	48 89 f2             	mov    %rsi,%rdx
     286:	48 8d 8c 24 80 00 00 	lea    0x80(%rsp),%rcx
     28d:	00 
     28e:	e8 00 00 00 00       	call   293 <sha2_256_prf_msg+0x293>
			28f: IMAGE_REL_AMD64_REL32	sha2_256_final_len
     293:	90                   	nop
     294:	48 81 c4 10 01 00 00 	add    $0x110,%rsp
     29b:	5b                   	pop    %rbx
     29c:	5e                   	pop    %rsi
     29d:	5f                   	pop    %rdi
     29e:	5d                   	pop    %rbp
     29f:	41 5c                	pop    %r12
     2a1:	c3                   	ret
     2a2:	89 c1                	mov    %eax,%ecx
     2a4:	83 e8 01             	sub    $0x1,%eax
     2a7:	0f 11 44 0a c0       	movups %xmm0,-0x40(%rdx,%rcx,1)
     2ac:	0f 11 44 0a d0       	movups %xmm0,-0x30(%rdx,%rcx,1)
     2b1:	0f 11 44 0a e0       	movups %xmm0,-0x20(%rdx,%rcx,1)
     2b6:	0f 11 44 0a f0       	movups %xmm0,-0x10(%rdx,%rcx,1)
     2bb:	83 f8 40             	cmp    $0x40,%eax
     2be:	0f 82 bf fe ff ff    	jb     183 <sha2_256_prf_msg+0x183>
     2c4:	83 e0 c0             	and    $0xffffffc0,%eax
     2c7:	31 c9                	xor    %ecx,%ecx
     2c9:	41 89 c8             	mov    %ecx,%r8d
     2cc:	83 c1 40             	add    $0x40,%ecx
     2cf:	42 0f 11 04 02       	movups %xmm0,(%rdx,%r8,1)
     2d4:	42 0f 11 44 02 10    	movups %xmm0,0x10(%rdx,%r8,1)
     2da:	42 0f 11 44 02 20    	movups %xmm0,0x20(%rdx,%r8,1)
     2e0:	42 0f 11 44 02 30    	movups %xmm0,0x30(%rdx,%r8,1)
     2e6:	39 c1                	cmp    %eax,%ecx
     2e8:	72 df                	jb     2c9 <sha2_256_prf_msg+0x2c9>
     2ea:	e9 94 fe ff ff       	jmp    183 <sha2_256_prf_msg+0x183>
     2ef:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
     2f4:	0f b6 84 24 70 01 00 	movzbl 0x170(%rsp),%eax
     2fb:	00 
     2fc:	c6 44 24 20 00       	movb   $0x0,0x20(%rsp)
     301:	48 8d 8c 24 80 00 00 	lea    0x80(%rsp),%rcx
     308:	00 
     309:	41 b8 02 00 00 00    	mov    $0x2,%r8d
     30f:	88 44 24 21          	mov    %al,0x21(%rsp)
     313:	e8 00 00 00 00       	call   318 <sha2_256_prf_msg+0x318>
			314: IMAGE_REL_AMD64_REL32	sha2_256_update
     318:	4c 8b 84 24 70 01 00 	mov    0x170(%rsp),%r8
     31f:	00 
     320:	48 8b 94 24 68 01 00 	mov    0x168(%rsp),%rdx
     327:	00 
     328:	48 8d 8c 24 80 00 00 	lea    0x80(%rsp),%rcx
     32f:	00 
     330:	e8 00 00 00 00       	call   335 <sha2_256_prf_msg+0x335>
			331: IMAGE_REL_AMD64_REL32	sha2_256_update
     335:	e9 93 fe ff ff       	jmp    1cd <sha2_256_prf_msg+0x1cd>
     33a:	c6 02 36             	movb   $0x36,(%rdx)
     33d:	a8 02                	test   $0x2,%al
     33f:	0f 84 3e fe ff ff    	je     183 <sha2_256_prf_msg+0x183>
     345:	89 c0                	mov    %eax,%eax
     347:	b9 36 36 00 00       	mov    $0x3636,%ecx
     34c:	66 89 4c 02 fe       	mov    %cx,-0x2(%rdx,%rax,1)
     351:	e9 2d fe ff ff       	jmp    183 <sha2_256_prf_msg+0x183>
     356:	89 c0                	mov    %eax,%eax
     358:	0f 11 02             	movups %xmm0,(%rdx)
     35b:	0f 11 42 10          	movups %xmm0,0x10(%rdx)
     35f:	0f 11 44 10 e0       	movups %xmm0,-0x20(%rax,%rdx,1)
     364:	0f 11 44 10 f0       	movups %xmm0,-0x10(%rax,%rdx,1)
     369:	e9 15 fe ff ff       	jmp    183 <sha2_256_prf_msg+0x183>
     36e:	31 c0                	xor    %eax,%eax
     370:	e9 35 fd ff ff       	jmp    aa <sha2_256_prf_msg+0xaa>
     375:	89 c0                	mov    %eax,%eax
     377:	0f 11 02             	movups %xmm0,(%rdx)
     37a:	0f 11 44 02 f0       	movups %xmm0,-0x10(%rdx,%rax,1)
     37f:	e9 ff fd ff ff       	jmp    183 <sha2_256_prf_msg+0x183>
     384:	89 c0                	mov    %eax,%eax
     386:	48 89 0a             	mov    %rcx,(%rdx)
     389:	48 89 4c 02 f8       	mov    %rcx,-0x8(%rdx,%rax,1)
     38e:	e9 f0 fd ff ff       	jmp    183 <sha2_256_prf_msg+0x183>
     393:	89 c0                	mov    %eax,%eax
     395:	c7 02 36 36 36 36    	movl   $0x36363636,(%rdx)
     39b:	c7 44 02 fc 36 36 36 	movl   $0x36363636,-0x4(%rdx,%rax,1)
     3a2:	36 
     3a3:	e9 db fd ff ff       	jmp    183 <sha2_256_prf_msg+0x183>
     3a8:	0f 1f 84 00 00 00 00 	nopl   0x0(%rax,%rax,1)
     3af:	00 

00000000000003b0 <sha2_256_h_msg>:
     3b0:	41 56                	push   %r14
     3b2:	41 55                	push   %r13
     3b4:	41 54                	push   %r12
     3b6:	55                   	push   %rbp
     3b7:	57                   	push   %rdi
     3b8:	56                   	push   %rsi
     3b9:	53                   	push   %rbx
     3ba:	48 81 ec 00 01 00 00 	sub    $0x100,%rsp
     3c1:	48 8b 01             	mov    (%rcx),%rax
     3c4:	4c 8b ac 24 70 01 00 	mov    0x170(%rsp),%r13
     3cb:	00 
     3cc:	8b 58 08             	mov    0x8(%rax),%ebx
     3cf:	48 89 ce             	mov    %rcx,%rsi
     3d2:	4c 89 c5             	mov    %r8,%rbp
     3d5:	48 8d 4c 24 70       	lea    0x70(%rsp),%rcx
     3da:	4d 89 cc             	mov    %r9,%r12
     3dd:	48 89 d7             	mov    %rdx,%rdi
     3e0:	e8 00 00 00 00       	call   3e5 <sha2_256_h_msg+0x35>
			3e1: IMAGE_REL_AMD64_REL32	sha2_256_init
     3e5:	49 89 d8             	mov    %rbx,%r8
     3e8:	48 89 ea             	mov    %rbp,%rdx
     3eb:	48 8d 4c 24 70       	lea    0x70(%rsp),%rcx
     3f0:	e8 00 00 00 00       	call   3f5 <sha2_256_h_msg+0x45>
			3f1: IMAGE_REL_AMD64_REL32	sha2_256_update
     3f5:	49 89 d8             	mov    %rbx,%r8
     3f8:	48 8d 56 48          	lea    0x48(%rsi),%rdx
     3fc:	48 8d 4c 24 70       	lea    0x70(%rsp),%rcx
     401:	e8 00 00 00 00       	call   406 <sha2_256_h_msg+0x56>
			402: IMAGE_REL_AMD64_REL32	sha2_256_update
     406:	48 8d 56 68          	lea    0x68(%rsi),%rdx
     40a:	49 89 d8             	mov    %rbx,%r8
     40d:	48 8d 4c 24 70       	lea    0x70(%rsp),%rcx
     412:	e8 00 00 00 00       	call   417 <sha2_256_h_msg+0x67>
			413: IMAGE_REL_AMD64_REL32	sha2_256_update
     417:	49 81 fd 00 01 00 00 	cmp    $0x100,%r13
     41e:	74 34                	je     454 <sha2_256_h_msg+0xa4>
     420:	41 b8 02 00 00 00    	mov    $0x2,%r8d
     426:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
     42b:	48 8d 4c 24 70       	lea    0x70(%rsp),%rcx
     430:	c6 44 24 20 00       	movb   $0x0,0x20(%rsp)
     435:	44 88 6c 24 21       	mov    %r13b,0x21(%rsp)
     43a:	e8 00 00 00 00       	call   43f <sha2_256_h_msg+0x8f>
			43b: IMAGE_REL_AMD64_REL32	sha2_256_update
     43f:	48 8b 94 24 68 01 00 	mov    0x168(%rsp),%rdx
     446:	00 
     447:	4d 89 e8             	mov    %r13,%r8
     44a:	48 8d 4c 24 70       	lea    0x70(%rsp),%rcx
     44f:	e8 00 00 00 00       	call   454 <sha2_256_h_msg+0xa4>
			450: IMAGE_REL_AMD64_REL32	sha2_256_update
     454:	4c 8b 84 24 60 01 00 	mov    0x160(%rsp),%r8
     45b:	00 
     45c:	4c 89 e2             	mov    %r12,%rdx
     45f:	48 8d 4c 24 70       	lea    0x70(%rsp),%rcx
     464:	4c 8d 2c 1b          	lea    (%rbx,%rbx,1),%r13
     468:	e8 00 00 00 00       	call   46d <sha2_256_h_msg+0xbd>
			469: IMAGE_REL_AMD64_REL32	sha2_256_update
     46d:	4a 8d 54 2c 20       	lea    0x20(%rsp,%r13,1),%rdx
     472:	41 b8 20 00 00 00    	mov    $0x20,%r8d
     478:	48 8d 4c 24 70       	lea    0x70(%rsp),%rcx
     47d:	e8 00 00 00 00       	call   482 <sha2_256_h_msg+0xd2>
			47e: IMAGE_REL_AMD64_REL32	sha2_256_final_len
     482:	49 89 d8             	mov    %rbx,%r8
     485:	48 89 ea             	mov    %rbp,%rdx
     488:	48 8d 4c 24 20       	lea    0x20(%rsp),%rcx
     48d:	e8 00 00 00 00       	call   492 <sha2_256_h_msg+0xe2>
			48e: IMAGE_REL_AMD64_REL32	memcpy
     492:	48 8d 4c 1c 20       	lea    0x20(%rsp,%rbx,1),%rcx
     497:	49 89 d8             	mov    %rbx,%r8
     49a:	48 8d 56 48          	lea    0x48(%rsi),%rdx
     49e:	e8 00 00 00 00       	call   4a3 <sha2_256_h_msg+0xf3>
			49f: IMAGE_REL_AMD64_REL32	memcpy
     4a3:	48 8b 06             	mov    (%rsi),%rax
     4a6:	8b 40 24             	mov    0x24(%rax),%eax
     4a9:	85 c0                	test   %eax,%eax
     4ab:	0f 84 9f 00 00 00    	je     550 <sha2_256_h_msg+0x1a0>
     4b1:	4d 8d 65 24          	lea    0x24(%r13),%r12
     4b5:	4a 8d 6c 2c 40       	lea    0x40(%rsp,%r13,1),%rbp
     4ba:	31 db                	xor    %ebx,%ebx
     4bc:	eb 1f                	jmp    4dd <sha2_256_h_msg+0x12d>
     4be:	66 90                	xchg   %ax,%ax
     4c0:	48 8d 14 1f          	lea    (%rdi,%rbx,1),%rdx
     4c4:	48 8d 4c 24 70       	lea    0x70(%rsp),%rcx
     4c9:	48 83 c3 20          	add    $0x20,%rbx
     4cd:	e8 00 00 00 00       	call   4d2 <sha2_256_h_msg+0x122>
			4ce: IMAGE_REL_AMD64_REL32	sha2_256_final_len
     4d2:	48 8b 06             	mov    (%rsi),%rax
     4d5:	8b 40 24             	mov    0x24(%rax),%eax
     4d8:	48 39 c3             	cmp    %rax,%rbx
     4db:	73 73                	jae    550 <sha2_256_h_msg+0x1a0>
     4dd:	48 89 d8             	mov    %rbx,%rax
     4e0:	48 8d 4c 24 70       	lea    0x70(%rsp),%rcx
     4e5:	48 c1 e8 05          	shr    $0x5,%rax
     4e9:	0f c8                	bswap  %eax
     4eb:	89 45 00             	mov    %eax,0x0(%rbp)
     4ee:	e8 00 00 00 00       	call   4f3 <sha2_256_h_msg+0x143>
			4ef: IMAGE_REL_AMD64_REL32	sha2_256_init
     4f3:	4d 89 e0             	mov    %r12,%r8
     4f6:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
     4fb:	48 8d 4c 24 70       	lea    0x70(%rsp),%rcx
     500:	e8 00 00 00 00       	call   505 <sha2_256_h_msg+0x155>
			501: IMAGE_REL_AMD64_REL32	sha2_256_update
     505:	48 8b 06             	mov    (%rsi),%rax
     508:	41 b8 20 00 00 00    	mov    $0x20,%r8d
     50e:	8b 40 24             	mov    0x24(%rax),%eax
     511:	48 29 d8             	sub    %rbx,%rax
     514:	48 83 f8 1f          	cmp    $0x1f,%rax
     518:	77 a6                	ja     4c0 <sha2_256_h_msg+0x110>
     51a:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
     51f:	48 8d 4c 24 70       	lea    0x70(%rsp),%rcx
     524:	e8 00 00 00 00       	call   529 <sha2_256_h_msg+0x179>
			525: IMAGE_REL_AMD64_REL32	sha2_256_final_len
     529:	48 8b 06             	mov    (%rsi),%rax
     52c:	48 8d 0c 1f          	lea    (%rdi,%rbx,1),%rcx
     530:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
     535:	44 8b 40 24          	mov    0x24(%rax),%r8d
     539:	49 29 d8             	sub    %rbx,%r8
     53c:	48 83 c3 20          	add    $0x20,%rbx
     540:	e8 00 00 00 00       	call   545 <sha2_256_h_msg+0x195>
			541: IMAGE_REL_AMD64_REL32	memcpy
     545:	48 8b 06             	mov    (%rsi),%rax
     548:	8b 40 24             	mov    0x24(%rax),%eax
     54b:	48 39 c3             	cmp    %rax,%rbx
     54e:	72 8d                	jb     4dd <sha2_256_h_msg+0x12d>
     550:	48 81 c4 00 01 00 00 	add    $0x100,%rsp
     557:	5b                   	pop    %rbx
     558:	5e                   	pop    %rsi
     559:	5f                   	pop    %rdi
     55a:	5d                   	pop    %rbp
     55b:	41 5c                	pop    %r12
     55d:	41 5d                	pop    %r13
     55f:	41 5e                	pop    %r14
     561:	c3                   	ret
     562:	0f 1f 00             	nopl   (%rax)
     565:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     56c:	00 00 00 00 

0000000000000570 <sha2_256_chain>:
     570:	41 57                	push   %r15
     572:	41 56                	push   %r14
     574:	41 55                	push   %r13
     576:	41 54                	push   %r12
     578:	55                   	push   %rbp
     579:	57                   	push   %rdi
     57a:	56                   	push   %rsi
     57b:	53                   	push   %rbx
     57c:	48 81 ec 58 01 00 00 	sub    $0x158,%rsp
     583:	48 8b 01             	mov    (%rcx),%rax
     586:	44 8b a4 24 c0 01 00 	mov    0x1c0(%rsp),%r12d
     58d:	00 
     58e:	8b 68 08             	mov    0x8(%rax),%ebp
     591:	48 89 54 24 38       	mov    %rdx,0x38(%rsp)
     596:	48 89 cb             	mov    %rcx,%rbx
     599:	4c 89 c7             	mov    %r8,%rdi
     59c:	44 89 ce             	mov    %r9d,%esi
     59f:	45 85 e4             	test   %r12d,%r12d
     5a2:	0f 84 b5 02 00 00    	je     85d <sha2_256_chain+0x2ed>
     5a8:	48 8b 91 88 00 00 00 	mov    0x88(%rcx),%rdx
     5af:	44 89 c8             	mov    %r9d,%eax
     5b2:	0f c8                	bswap  %eax
     5b4:	89 42 1c             	mov    %eax,0x1c(%rdx)
     5b7:	48 8d 91 b0 00 00 00 	lea    0xb0(%rcx),%rdx
     5be:	48 8d 8c 24 c0 00 00 	lea    0xc0(%rsp),%rcx
     5c5:	00 
     5c6:	e8 00 00 00 00       	call   5cb <sha2_256_chain+0x5b>
			5c7: IMAGE_REL_AMD64_REL32	sha2_256_copy
     5cb:	48 8b 83 88 00 00 00 	mov    0x88(%rbx),%rax
     5d2:	41 b8 16 00 00 00    	mov    $0x16,%r8d
     5d8:	0f b6 50 03          	movzbl 0x3(%rax),%edx
     5dc:	88 54 24 40          	mov    %dl,0x40(%rsp)
     5e0:	48 8b 48 08          	mov    0x8(%rax),%rcx
     5e4:	48 89 4c 24 41       	mov    %rcx,0x41(%rsp)
     5e9:	48 8b 50 13          	mov    0x13(%rax),%rdx
     5ed:	48 8d 8c 24 c0 00 00 	lea    0xc0(%rsp),%rcx
     5f4:	00 
     5f5:	48 89 54 24 49       	mov    %rdx,0x49(%rsp)
     5fa:	8b 50 1b             	mov    0x1b(%rax),%edx
     5fd:	89 54 24 51          	mov    %edx,0x51(%rsp)
     601:	0f b6 40 1f          	movzbl 0x1f(%rax),%eax
     605:	48 8d 54 24 40       	lea    0x40(%rsp),%rdx
     60a:	88 44 24 55          	mov    %al,0x55(%rsp)
     60e:	e8 00 00 00 00       	call   613 <sha2_256_chain+0xa3>
			60f: IMAGE_REL_AMD64_REL32	sha2_256_update
     613:	49 89 e8             	mov    %rbp,%r8
     616:	48 89 fa             	mov    %rdi,%rdx
     619:	48 8d 8c 24 c0 00 00 	lea    0xc0(%rsp),%rcx
     620:	00 
     621:	e8 00 00 00 00       	call   626 <sha2_256_chain+0xb6>
			622: IMAGE_REL_AMD64_REL32	sha2_256_update
     626:	41 83 fc 01          	cmp    $0x1,%r12d
     62a:	0f 84 ca 02 00 00    	je     8fa <sha2_256_chain+0x38a>
     630:	48 8d 8c 24 c0 00 00 	lea    0xc0(%rsp),%rcx
     637:	00 
     638:	bb 2a 00 00 00       	mov    $0x2a,%ebx
     63d:	4c 8d 74 2c 76       	lea    0x76(%rsp,%rbp,1),%r14
     642:	83 c6 01             	add    $0x1,%esi
     645:	e8 00 00 00 00       	call   64a <sha2_256_chain+0xda>
			646: IMAGE_REL_AMD64_REL32	sha2_256_final_pad
     64a:	48 29 eb             	sub    %rbp,%rbx
     64d:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
     652:	66 0f 6f 84 24 c0 00 	movdqa 0xc0(%rsp),%xmm0
     659:	00 00 
     65b:	4c 8d ac 2c f6 00 00 	lea    0xf6(%rsp,%rbp,1),%r13
     662:	00 
     663:	bf 01 00 00 00       	mov    $0x1,%edi
     668:	0f 29 44 24 40       	movaps %xmm0,0x40(%rsp)
     66d:	66 0f 6f 84 24 d0 00 	movdqa 0xd0(%rsp),%xmm0
     674:	00 00 
     676:	0f 29 44 24 50       	movaps %xmm0,0x50(%rsp)
     67b:	66 0f 6f 84 24 e0 00 	movdqa 0xe0(%rsp),%xmm0
     682:	00 00 
     684:	0f 29 44 24 60       	movaps %xmm0,0x60(%rsp)
     689:	66 0f 6f 84 24 f0 00 	movdqa 0xf0(%rsp),%xmm0
     690:	00 00 
     692:	0f 29 44 24 70       	movaps %xmm0,0x70(%rsp)
     697:	66 0f 6f 84 24 00 01 	movdqa 0x100(%rsp),%xmm0
     69e:	00 00 
     6a0:	0f 29 84 24 80 00 00 	movaps %xmm0,0x80(%rsp)
     6a7:	00 
     6a8:	66 0f 6f 84 24 10 01 	movdqa 0x110(%rsp),%xmm0
     6af:	00 00 
     6b1:	0f 29 84 24 90 00 00 	movaps %xmm0,0x90(%rsp)
     6b8:	00 
     6b9:	66 0f 6f 84 24 20 01 	movdqa 0x120(%rsp),%xmm0
     6c0:	00 00 
     6c2:	0f 29 84 24 a0 00 00 	movaps %xmm0,0xa0(%rsp)
     6c9:	00 
     6ca:	66 0f 6f 84 24 30 01 	movdqa 0x130(%rsp),%xmm0
     6d1:	00 00 
     6d3:	0f 29 84 24 b0 00 00 	movaps %xmm0,0xb0(%rsp)
     6da:	00 
     6db:	e8 00 00 00 00       	call   6e0 <sha2_256_chain+0x170>
			6dc: IMAGE_REL_AMD64_REL32	sha2_256_compress
     6e0:	48 8d 43 ff          	lea    -0x1(%rbx),%rax
     6e4:	48 89 44 24 28       	mov    %rax,0x28(%rsp)
     6e9:	48 83 e0 c0          	and    $0xffffffffffffffc0,%rax
     6ed:	48 89 44 24 30       	mov    %rax,0x30(%rsp)
     6f2:	0f 1f 00             	nopl   (%rax)
     6f5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     6fc:	00 00 00 00 
     700:	49 89 e8             	mov    %rbp,%r8
     703:	48 8d 54 24 40       	lea    0x40(%rsp),%rdx
     708:	48 8d 4c 24 76       	lea    0x76(%rsp),%rcx
     70d:	e8 00 00 00 00       	call   712 <sha2_256_chain+0x1a2>
			70e: IMAGE_REL_AMD64_REL32	memcpy
     712:	89 f0                	mov    %esi,%eax
     714:	66 0f 6f 84 24 c0 00 	movdqa 0xc0(%rsp),%xmm0
     71b:	00 00 
     71d:	0f c8                	bswap  %eax
     71f:	89 44 24 72          	mov    %eax,0x72(%rsp)
     723:	0f b7 84 24 f0 00 00 	movzwl 0xf0(%rsp),%eax
     72a:	00 
     72b:	0f 29 44 24 40       	movaps %xmm0,0x40(%rsp)
     730:	66 0f 6f 84 24 d0 00 	movdqa 0xd0(%rsp),%xmm0
     737:	00 00 
     739:	66 89 44 24 70       	mov    %ax,0x70(%rsp)
     73e:	0f 29 44 24 50       	movaps %xmm0,0x50(%rsp)
     743:	66 0f 6f 84 24 e0 00 	movdqa 0xe0(%rsp),%xmm0
     74a:	00 00 
     74c:	0f 29 44 24 60       	movaps %xmm0,0x60(%rsp)
     751:	48 83 fb 40          	cmp    $0x40,%rbx
     755:	0f 83 7d 00 00 00    	jae    7d8 <sha2_256_chain+0x268>
     75b:	f6 c3 20             	test   $0x20,%bl
     75e:	0f 85 1a 01 00 00    	jne    87e <sha2_256_chain+0x30e>
     764:	f6 c3 10             	test   $0x10,%bl
     767:	0f 85 45 01 00 00    	jne    8b2 <sha2_256_chain+0x342>
     76d:	f6 c3 08             	test   $0x8,%bl
     770:	0f 85 58 01 00 00    	jne    8ce <sha2_256_chain+0x35e>
     776:	f6 c3 04             	test   $0x4,%bl
     779:	0f 85 65 01 00 00    	jne    8e4 <sha2_256_chain+0x374>
     77f:	48 85 db             	test   %rbx,%rbx
     782:	74 11                	je     795 <sha2_256_chain+0x225>
     784:	41 0f b6 45 00       	movzbl 0x0(%r13),%eax
     789:	41 88 06             	mov    %al,(%r14)
     78c:	f6 c3 02             	test   $0x2,%bl
     78f:	0f 85 7f 01 00 00    	jne    914 <sha2_256_chain+0x3a4>
     795:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
     79a:	83 c7 01             	add    $0x1,%edi
     79d:	83 c6 01             	add    $0x1,%esi
     7a0:	e8 00 00 00 00       	call   7a5 <sha2_256_chain+0x235>
			7a1: IMAGE_REL_AMD64_REL32	sha2_256_compress
     7a5:	44 39 e7             	cmp    %r12d,%edi
     7a8:	0f 82 52 ff ff ff    	jb     700 <sha2_256_chain+0x190>
     7ae:	48 8b 4c 24 38       	mov    0x38(%rsp),%rcx
     7b3:	49 89 e8             	mov    %rbp,%r8
     7b6:	48 8d 54 24 40       	lea    0x40(%rsp),%rdx
     7bb:	e8 00 00 00 00       	call   7c0 <sha2_256_chain+0x250>
			7bc: IMAGE_REL_AMD64_REL32	memcpy
     7c0:	90                   	nop
     7c1:	48 81 c4 58 01 00 00 	add    $0x158,%rsp
     7c8:	5b                   	pop    %rbx
     7c9:	5e                   	pop    %rsi
     7ca:	5f                   	pop    %rdi
     7cb:	5d                   	pop    %rbp
     7cc:	41 5c                	pop    %r12
     7ce:	41 5d                	pop    %r13
     7d0:	41 5e                	pop    %r14
     7d2:	41 5f                	pop    %r15
     7d4:	c3                   	ret
     7d5:	0f 1f 00             	nopl   (%rax)
     7d8:	f3 41 0f 6f 44 1d c0 	movdqu -0x40(%r13,%rbx,1),%xmm0
     7df:	41 0f 11 44 1e c0    	movups %xmm0,-0x40(%r14,%rbx,1)
     7e5:	f3 41 0f 6f 44 1d d0 	movdqu -0x30(%r13,%rbx,1),%xmm0
     7ec:	41 0f 11 44 1e d0    	movups %xmm0,-0x30(%r14,%rbx,1)
     7f2:	f3 41 0f 6f 44 1d e0 	movdqu -0x20(%r13,%rbx,1),%xmm0
     7f9:	41 0f 11 44 1e e0    	movups %xmm0,-0x20(%r14,%rbx,1)
     7ff:	f3 41 0f 6f 44 1d f0 	movdqu -0x10(%r13,%rbx,1),%xmm0
     806:	41 0f 11 44 1e f0    	movups %xmm0,-0x10(%r14,%rbx,1)
     80c:	48 83 7c 24 28 40    	cmpq   $0x40,0x28(%rsp)
     812:	0f 82 7d ff ff ff    	jb     795 <sha2_256_chain+0x225>
     818:	31 c0                	xor    %eax,%eax
     81a:	f3 41 0f 6f 5c 05 00 	movdqu 0x0(%r13,%rax,1),%xmm3
     821:	f3 41 0f 6f 54 05 10 	movdqu 0x10(%r13,%rax,1),%xmm2
     828:	f3 41 0f 6f 4c 05 20 	movdqu 0x20(%r13,%rax,1),%xmm1
     82f:	f3 41 0f 6f 44 05 30 	movdqu 0x30(%r13,%rax,1),%xmm0
     836:	41 0f 11 1c 06       	movups %xmm3,(%r14,%rax,1)
     83b:	41 0f 11 54 06 10    	movups %xmm2,0x10(%r14,%rax,1)
     841:	41 0f 11 4c 06 20    	movups %xmm1,0x20(%r14,%rax,1)
     847:	41 0f 11 44 06 30    	movups %xmm0,0x30(%r14,%rax,1)
     84d:	48 83 c0 40          	add    $0x40,%rax
     851:	48 3b 44 24 30       	cmp    0x30(%rsp),%rax
     856:	72 c2                	jb     81a <sha2_256_chain+0x2aa>
     858:	e9 38 ff ff ff       	jmp    795 <sha2_256_chain+0x225>
     85d:	48 89 d1             	mov    %rdx,%rcx
     860:	49 89 e8             	mov    %rbp,%r8
     863:	48 89 fa             	mov    %rdi,%rdx
     866:	48 81 c4 58 01 00 00 	add    $0x158,%rsp
     86d:	5b                   	pop    %rbx
     86e:	5e                   	pop    %rsi
     86f:	5f                   	pop    %rdi
     870:	5d                   	pop    %rbp
     871:	41 5c                	pop    %r12
     873:	41 5d                	pop    %r13
     875:	41 5e                	pop    %r14
     877:	41 5f                	pop    %r15
     879:	e9 00 00 00 00       	jmp    87e <sha2_256_chain+0x30e>
			87a: IMAGE_REL_AMD64_REL32	memmove
     87e:	f3 41 0f 6f 45 00    	movdqu 0x0(%r13),%xmm0
     884:	41 0f 11 06          	movups %xmm0,(%r14)
     888:	f3 41 0f 6f 45 10    	movdqu 0x10(%r13),%xmm0
     88e:	41 0f 11 46 10       	movups %xmm0,0x10(%r14)
     893:	f3 41 0f 6f 44 1d e0 	movdqu -0x20(%r13,%rbx,1),%xmm0
     89a:	41 0f 11 44 1e e0    	movups %xmm0,-0x20(%r14,%rbx,1)
     8a0:	f3 41 0f 6f 44 1d f0 	movdqu -0x10(%r13,%rbx,1),%xmm0
     8a7:	41 0f 11 44 1e f0    	movups %xmm0,-0x10(%r14,%rbx,1)
     8ad:	e9 e3 fe ff ff       	jmp    795 <sha2_256_chain+0x225>
     8b2:	f3 41 0f 6f 45 00    	movdqu 0x0(%r13),%xmm0
     8b8:	41 0f 11 06          	movups %xmm0,(%r14)
     8bc:	f3 41 0f 6f 44 1d f0 	movdqu -0x10(%r13,%rbx,1),%xmm0
     8c3:	41 0f 11 44 1e f0    	movups %xmm0,-0x10(%r14,%rbx,1)
     8c9:	e9 c7 fe ff ff       	jmp    795 <sha2_256_chain+0x225>
     8ce:	49 8b 45 00          	mov    0x0(%r13),%rax
     8d2:	49 89 06             	mov    %rax,(%r14)
     8d5:	49 8b 44 1d f8       	mov    -0x8(%r13,%rbx,1),%rax
     8da:	49 89 44 1e f8       	mov    %rax,-0x8(%r14,%rbx,1)
     8df:	e9 b1 fe ff ff       	jmp    795 <sha2_256_chain+0x225>
     8e4:	41 8b 45 00          	mov    0x0(%r13),%eax
     8e8:	41 89 06             	mov    %eax,(%r14)
     8eb:	41 8b 44 1d fc       	mov    -0x4(%r13,%rbx,1),%eax
     8f0:	41 89 44 1e fc       	mov    %eax,-0x4(%r14,%rbx,1)
     8f5:	e9 9b fe ff ff       	jmp    795 <sha2_256_chain+0x225>
     8fa:	48 8b 54 24 38       	mov    0x38(%rsp),%rdx
     8ff:	49 89 e8             	mov    %rbp,%r8
     902:	48 8d 8c 24 c0 00 00 	lea    0xc0(%rsp),%rcx
     909:	00 
     90a:	e8 00 00 00 00       	call   90f <sha2_256_chain+0x39f>
			90b: IMAGE_REL_AMD64_REL32	sha2_256_final_len
     90f:	e9 ad fe ff ff       	jmp    7c1 <sha2_256_chain+0x251>
     914:	41 0f b7 44 1d fe    	movzwl -0x2(%r13,%rbx,1),%eax
     91a:	66 41 89 44 1e fe    	mov    %ax,-0x2(%r14,%rbx,1)
     920:	e9 70 fe ff ff       	jmp    795 <sha2_256_chain+0x225>
     925:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     92c:	00 00 00 00 

0000000000000930 <sha2_mk_var>:
     930:	55                   	push   %rbp
     931:	57                   	push   %rdi
     932:	56                   	push   %rsi
     933:	53                   	push   %rbx
     934:	48 81 ec 98 00 00 00 	sub    $0x98,%rsp
     93b:	41 8b 71 08          	mov    0x8(%r9),%esi
     93f:	48 89 cb             	mov    %rcx,%rbx
     942:	4c 89 09             	mov    %r9,(%rcx)
     945:	48 89 d5             	mov    %rdx,%rbp
     948:	4d 89 c2             	mov    %r8,%r10
     94b:	4d 85 c0             	test   %r8,%r8
     94e:	0f 84 dc 00 00 00    	je     a30 <sha2_mk_var+0x100>
     954:	4c 89 d2             	mov    %r10,%rdx
     957:	48 8d 49 08          	lea    0x8(%rcx),%rcx
     95b:	49 89 f0             	mov    %rsi,%r8
     95e:	4c 89 94 24 d0 00 00 	mov    %r10,0xd0(%rsp)
     965:	00 
     966:	e8 00 00 00 00       	call   96b <sha2_mk_var+0x3b>
			967: IMAGE_REL_AMD64_REL32	memcpy
     96b:	4c 8b 94 24 d0 00 00 	mov    0xd0(%rsp),%r10
     972:	00 
     973:	48 8d 4b 28          	lea    0x28(%rbx),%rcx
     977:	49 89 f0             	mov    %rsi,%r8
     97a:	49 8d 2c 32          	lea    (%r10,%rsi,1),%rbp
     97e:	48 89 ea             	mov    %rbp,%rdx
     981:	48 01 f5             	add    %rsi,%rbp
     984:	e8 00 00 00 00       	call   989 <sha2_mk_var+0x59>
			985: IMAGE_REL_AMD64_REL32	memcpy
     989:	49 89 f0             	mov    %rsi,%r8
     98c:	48 89 ea             	mov    %rbp,%rdx
     98f:	48 8d 4b 48          	lea    0x48(%rbx),%rcx
     993:	e8 00 00 00 00       	call   998 <sha2_mk_var+0x68>
			994: IMAGE_REL_AMD64_REL32	memcpy
     998:	48 8d 4b 68          	lea    0x68(%rbx),%rcx
     99c:	48 8d 54 35 00       	lea    0x0(%rbp,%rsi,1),%rdx
     9a1:	49 89 f0             	mov    %rsi,%r8
     9a4:	e8 00 00 00 00       	call   9a9 <sha2_mk_var+0x79>
			9a5: IMAGE_REL_AMD64_REL32	memcpy
     9a9:	48 8d ab b0 00 00 00 	lea    0xb0(%rbx),%rbp
     9b0:	66 0f ef c0          	pxor   %xmm0,%xmm0
     9b4:	48 c7 84 24 80 00 00 	movq   $0x0,0x80(%rsp)
     9bb:	00 00 00 00 00 
     9c0:	48 89 e9             	mov    %rbp,%rcx
     9c3:	0f 29 44 24 20       	movaps %xmm0,0x20(%rsp)
     9c8:	0f 29 44 24 30       	movaps %xmm0,0x30(%rsp)
     9cd:	0f 29 44 24 40       	movaps %xmm0,0x40(%rsp)
     9d2:	0f 29 44 24 50       	movaps %xmm0,0x50(%rsp)
     9d7:	0f 29 44 24 60       	movaps %xmm0,0x60(%rsp)
     9dc:	0f 29 44 24 70       	movaps %xmm0,0x70(%rsp)
     9e1:	e8 00 00 00 00       	call   9e6 <sha2_mk_var+0xb6>
			9e2: IMAGE_REL_AMD64_REL32	sha2_256_init
     9e6:	49 89 f0             	mov    %rsi,%r8
     9e9:	48 8d 53 48          	lea    0x48(%rbx),%rdx
     9ed:	48 89 e9             	mov    %rbp,%rcx
     9f0:	e8 00 00 00 00       	call   9f5 <sha2_mk_var+0xc5>
			9f1: IMAGE_REL_AMD64_REL32	sha2_256_update
     9f5:	41 b8 40 00 00 00    	mov    $0x40,%r8d
     9fb:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
     a00:	48 89 e9             	mov    %rbp,%rcx
     a03:	49 29 f0             	sub    %rsi,%r8
     a06:	e8 00 00 00 00       	call   a0b <sha2_mk_var+0xdb>
			a07: IMAGE_REL_AMD64_REL32	sha2_256_update
     a0b:	48 83 fe 10          	cmp    $0x10,%rsi
     a0f:	77 2f                	ja     a40 <sha2_mk_var+0x110>
     a11:	48 8d 83 90 00 00 00 	lea    0x90(%rbx),%rax
     a18:	48 89 83 88 00 00 00 	mov    %rax,0x88(%rbx)
     a1f:	48 81 c4 98 00 00 00 	add    $0x98,%rsp
     a26:	5b                   	pop    %rbx
     a27:	5e                   	pop    %rsi
     a28:	5f                   	pop    %rdi
     a29:	5d                   	pop    %rbp
     a2a:	c3                   	ret
     a2b:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
     a30:	48 85 d2             	test   %rdx,%rdx
     a33:	0f 85 50 ff ff ff    	jne    989 <sha2_mk_var+0x59>
     a39:	e9 6b ff ff ff       	jmp    9a9 <sha2_mk_var+0x79>
     a3e:	66 90                	xchg   %ax,%ax
     a40:	48 8d ab 40 01 00 00 	lea    0x140(%rbx),%rbp
     a47:	48 89 e9             	mov    %rbp,%rcx
     a4a:	e8 00 00 00 00       	call   a4f <sha2_mk_var+0x11f>
			a4b: IMAGE_REL_AMD64_REL32	sha2_512_init
     a4f:	49 89 f0             	mov    %rsi,%r8
     a52:	48 8d 53 48          	lea    0x48(%rbx),%rdx
     a56:	48 89 e9             	mov    %rbp,%rcx
     a59:	e8 00 00 00 00       	call   a5e <sha2_mk_var+0x12e>
			a5a: IMAGE_REL_AMD64_REL32	sha2_512_update
     a5e:	41 b8 80 00 00 00    	mov    $0x80,%r8d
     a64:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
     a69:	48 89 e9             	mov    %rbp,%rcx
     a6c:	49 29 f0             	sub    %rsi,%r8
     a6f:	e8 00 00 00 00       	call   a74 <sha2_mk_var+0x144>
			a70: IMAGE_REL_AMD64_REL32	sha2_512_update
     a74:	eb 9b                	jmp    a11 <sha2_mk_var+0xe1>
     a76:	66 2e 0f 1f 84 00 00 	cs nopw 0x0(%rax,%rax,1)
     a7d:	00 00 00 

0000000000000a80 <sha2_512_prf_msg>:
     a80:	41 54                	push   %r12
     a82:	55                   	push   %rbp
     a83:	57                   	push   %rdi
     a84:	56                   	push   %rsi
     a85:	53                   	push   %rbx
     a86:	48 81 ec f0 01 00 00 	sub    $0x1f0,%rsp
     a8d:	48 8b 01             	mov    (%rcx),%rax
     a90:	8b 58 08             	mov    0x8(%rax),%ebx
     a93:	48 89 d6             	mov    %rdx,%rsi
     a96:	4c 89 c5             	mov    %r8,%rbp
     a99:	48 8d 51 28          	lea    0x28(%rcx),%rdx
     a9d:	49 89 d8             	mov    %rbx,%r8
     aa0:	48 8d 4c 24 60       	lea    0x60(%rsp),%rcx
     aa5:	4c 89 cf             	mov    %r9,%rdi
     aa8:	49 89 dc             	mov    %rbx,%r12
     aab:	e8 00 00 00 00       	call   ab0 <sha2_512_prf_msg+0x30>
			aac: IMAGE_REL_AMD64_REL32	memcpy
     ab0:	85 db                	test   %ebx,%ebx
     ab2:	0f 84 76 01 00 00    	je     c2e <sha2_512_prf_msg+0x1ae>
     ab8:	8d 43 ff             	lea    -0x1(%rbx),%eax
     abb:	83 f8 0e             	cmp    $0xe,%eax
     abe:	0f 86 06 04 00 00    	jbe    eca <sha2_512_prf_msg+0x44a>
     ac4:	66 0f 6f 4c 24 60    	movdqa 0x60(%rsp),%xmm1
     aca:	b9 36 36 36 36       	mov    $0x36363636,%ecx
     acf:	89 d8                	mov    %ebx,%eax
     ad1:	66 0f 6e c1          	movd   %ecx,%xmm0
     ad5:	c1 e8 04             	shr    $0x4,%eax
     ad8:	66 0f 70 c0 00       	pshufd $0x0,%xmm0,%xmm0
     add:	66 0f ef c8          	pxor   %xmm0,%xmm1
     ae1:	0f 29 4c 24 60       	movaps %xmm1,0x60(%rsp)
     ae6:	83 f8 01             	cmp    $0x1,%eax
     ae9:	0f 84 ab 00 00 00    	je     b9a <sha2_512_prf_msg+0x11a>
     aef:	66 0f 6f 4c 24 70    	movdqa 0x70(%rsp),%xmm1
     af5:	66 0f ef c8          	pxor   %xmm0,%xmm1
     af9:	0f 29 4c 24 70       	movaps %xmm1,0x70(%rsp)
     afe:	83 f8 02             	cmp    $0x2,%eax
     b01:	0f 84 93 00 00 00    	je     b9a <sha2_512_prf_msg+0x11a>
     b07:	66 0f 6f 8c 24 80 00 	movdqa 0x80(%rsp),%xmm1
     b0e:	00 00 
     b10:	66 0f ef c8          	pxor   %xmm0,%xmm1
     b14:	0f 29 8c 24 80 00 00 	movaps %xmm1,0x80(%rsp)
     b1b:	00 
     b1c:	83 f8 03             	cmp    $0x3,%eax
     b1f:	74 79                	je     b9a <sha2_512_prf_msg+0x11a>
     b21:	66 0f 6f 8c 24 90 00 	movdqa 0x90(%rsp),%xmm1
     b28:	00 00 
     b2a:	66 0f ef c8          	pxor   %xmm0,%xmm1
     b2e:	0f 29 8c 24 90 00 00 	movaps %xmm1,0x90(%rsp)
     b35:	00 
     b36:	83 f8 04             	cmp    $0x4,%eax
     b39:	74 5f                	je     b9a <sha2_512_prf_msg+0x11a>
     b3b:	66 0f 6f 8c 24 a0 00 	movdqa 0xa0(%rsp),%xmm1
     b42:	00 00 
     b44:	66 0f ef c8          	pxor   %xmm0,%xmm1
     b48:	0f 29 8c 24 a0 00 00 	movaps %xmm1,0xa0(%rsp)
     b4f:	00 
     b50:	83 f8 05             	cmp    $0x5,%eax
     b53:	74 45                	je     b9a <sha2_512_prf_msg+0x11a>
     b55:	66 0f 6f 8c 24 b0 00 	movdqa 0xb0(%rsp),%xmm1
     b5c:	00 00 
     b5e:	66 0f ef c8          	pxor   %xmm0,%xmm1
     b62:	0f 29 8c 24 b0 00 00 	movaps %xmm1,0xb0(%rsp)
     b69:	00 
     b6a:	83 f8 06             	cmp    $0x6,%eax
     b6d:	74 2b                	je     b9a <sha2_512_prf_msg+0x11a>
     b6f:	66 0f 6f 8c 24 c0 00 	movdqa 0xc0(%rsp),%xmm1
     b76:	00 00 
     b78:	66 0f ef c8          	pxor   %xmm0,%xmm1
     b7c:	0f 29 8c 24 c0 00 00 	movaps %xmm1,0xc0(%rsp)
     b83:	00 
     b84:	83 f8 07             	cmp    $0x7,%eax
     b87:	74 11                	je     b9a <sha2_512_prf_msg+0x11a>
     b89:	66 0f ef 84 24 d0 00 	pxor   0xd0(%rsp),%xmm0
     b90:	00 00 
     b92:	0f 29 84 24 d0 00 00 	movaps %xmm0,0xd0(%rsp)
     b99:	00 
     b9a:	c1 e0 04             	shl    $0x4,%eax
     b9d:	41 39 c4             	cmp    %eax,%r12d
     ba0:	0f 84 88 00 00 00    	je     c2e <sha2_512_prf_msg+0x1ae>
     ba6:	44 89 e1             	mov    %r12d,%ecx
     ba9:	29 c1                	sub    %eax,%ecx
     bab:	8d 51 ff             	lea    -0x1(%rcx),%edx
     bae:	83 fa 06             	cmp    $0x6,%edx
     bb1:	76 26                	jbe    bd9 <sha2_512_prf_msg+0x159>
     bb3:	f3 0f 7e 0d b8 03 00 	movq   0x3b8(%rip),%xmm1        # f73 <sha2_512_h_msg+0x63>
     bba:	00 
			bb7: IMAGE_REL_AMD64_REL32	.rdata
     bbb:	89 c2                	mov    %eax,%edx
     bbd:	f3 0f 7e 44 14 60    	movq   0x60(%rsp,%rdx,1),%xmm0
     bc3:	66 0f ef c1          	pxor   %xmm1,%xmm0
     bc7:	66 0f d6 44 14 60    	movq   %xmm0,0x60(%rsp,%rdx,1)
     bcd:	89 ca                	mov    %ecx,%edx
     bcf:	83 e2 f8             	and    $0xfffffff8,%edx
     bd2:	83 e1 07             	and    $0x7,%ecx
     bd5:	74 57                	je     c2e <sha2_512_prf_msg+0x1ae>
     bd7:	01 d0                	add    %edx,%eax
     bd9:	89 c2                	mov    %eax,%edx
     bdb:	80 74 14 60 36       	xorb   $0x36,0x60(%rsp,%rdx,1)
     be0:	8d 50 01             	lea    0x1(%rax),%edx
     be3:	44 39 e2             	cmp    %r12d,%edx
     be6:	73 46                	jae    c2e <sha2_512_prf_msg+0x1ae>
     be8:	80 74 14 60 36       	xorb   $0x36,0x60(%rsp,%rdx,1)
     bed:	8d 50 02             	lea    0x2(%rax),%edx
     bf0:	44 39 e2             	cmp    %r12d,%edx
     bf3:	73 39                	jae    c2e <sha2_512_prf_msg+0x1ae>
     bf5:	80 74 14 60 36       	xorb   $0x36,0x60(%rsp,%rdx,1)
     bfa:	8d 50 03             	lea    0x3(%rax),%edx
     bfd:	44 39 e2             	cmp    %r12d,%edx
     c00:	73 2c                	jae    c2e <sha2_512_prf_msg+0x1ae>
     c02:	80 74 14 60 36       	xorb   $0x36,0x60(%rsp,%rdx,1)
     c07:	8d 50 04             	lea    0x4(%rax),%edx
     c0a:	44 39 e2             	cmp    %r12d,%edx
     c0d:	73 1f                	jae    c2e <sha2_512_prf_msg+0x1ae>
     c0f:	80 74 14 60 36       	xorb   $0x36,0x60(%rsp,%rdx,1)
     c14:	8d 50 05             	lea    0x5(%rax),%edx
     c17:	44 39 e2             	cmp    %r12d,%edx
     c1a:	73 12                	jae    c2e <sha2_512_prf_msg+0x1ae>
     c1c:	83 c0 06             	add    $0x6,%eax
     c1f:	80 74 14 60 36       	xorb   $0x36,0x60(%rsp,%rdx,1)
     c24:	44 39 e0             	cmp    %r12d,%eax
     c27:	73 05                	jae    c2e <sha2_512_prf_msg+0x1ae>
     c29:	80 74 04 60 36       	xorb   $0x36,0x60(%rsp,%rax,1)
     c2e:	b8 80 00 00 00       	mov    $0x80,%eax
     c33:	48 8d 54 1c 60       	lea    0x60(%rsp,%rbx,1),%rdx
     c38:	48 b9 36 36 36 36 36 	movabs $0x3636363636363636,%rcx
     c3f:	36 36 36 
     c42:	66 48 0f 6e c1       	movq   %rcx,%xmm0
     c47:	48 29 d8             	sub    %rbx,%rax
     c4a:	66 0f 6c c0          	punpcklqdq %xmm0,%xmm0
     c4e:	83 f8 40             	cmp    $0x40,%eax
     c51:	0f 83 a7 01 00 00    	jae    dfe <sha2_512_prf_msg+0x37e>
     c57:	a8 20                	test   $0x20,%al
     c59:	0f 85 53 02 00 00    	jne    eb2 <sha2_512_prf_msg+0x432>
     c5f:	a8 10                	test   $0x10,%al
     c61:	0f 85 6a 02 00 00    	jne    ed1 <sha2_512_prf_msg+0x451>
     c67:	a8 08                	test   $0x8,%al
     c69:	0f 85 71 02 00 00    	jne    ee0 <sha2_512_prf_msg+0x460>
     c6f:	a8 04                	test   $0x4,%al
     c71:	0f 85 78 02 00 00    	jne    eef <sha2_512_prf_msg+0x46f>
     c77:	85 c0                	test   %eax,%eax
     c79:	0f 85 17 02 00 00    	jne    e96 <sha2_512_prf_msg+0x416>
     c7f:	48 8d 8c 24 e0 00 00 	lea    0xe0(%rsp),%rcx
     c86:	00 
     c87:	e8 00 00 00 00       	call   c8c <sha2_512_prf_msg+0x20c>
			c88: IMAGE_REL_AMD64_REL32	sha2_512_init
     c8c:	41 b8 80 00 00 00    	mov    $0x80,%r8d
     c92:	48 8d 54 24 60       	lea    0x60(%rsp),%rdx
     c97:	48 8d 8c 24 e0 00 00 	lea    0xe0(%rsp),%rcx
     c9e:	00 
     c9f:	e8 00 00 00 00       	call   ca4 <sha2_512_prf_msg+0x224>
			ca0: IMAGE_REL_AMD64_REL32	sha2_512_update
     ca4:	49 89 d8             	mov    %rbx,%r8
     ca7:	48 89 ea             	mov    %rbp,%rdx
     caa:	48 8d 8c 24 e0 00 00 	lea    0xe0(%rsp),%rcx
     cb1:	00 
     cb2:	e8 00 00 00 00       	call   cb7 <sha2_512_prf_msg+0x237>
			cb3: IMAGE_REL_AMD64_REL32	sha2_512_update
     cb7:	48 81 bc 24 50 02 00 	cmpq   $0x100,0x250(%rsp)
     cbe:	00 00 01 00 00 
     cc3:	0f 85 82 01 00 00    	jne    e4b <sha2_512_prf_msg+0x3cb>
     cc9:	4c 8b 84 24 40 02 00 	mov    0x240(%rsp),%r8
     cd0:	00 
     cd1:	48 89 fa             	mov    %rdi,%rdx
     cd4:	48 8d 8c 24 e0 00 00 	lea    0xe0(%rsp),%rcx
     cdb:	00 
     cdc:	e8 00 00 00 00       	call   ce1 <sha2_512_prf_msg+0x261>
			cdd: IMAGE_REL_AMD64_REL32	sha2_512_update
     ce1:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
     ce6:	41 b8 40 00 00 00    	mov    $0x40,%r8d
     cec:	48 8d 8c 24 e0 00 00 	lea    0xe0(%rsp),%rcx
     cf3:	00 
     cf4:	e8 00 00 00 00       	call   cf9 <sha2_512_prf_msg+0x279>
			cf5: IMAGE_REL_AMD64_REL32	sha2_512_final_len
     cf9:	b8 6a 6a 6a 6a       	mov    $0x6a6a6a6a,%eax
     cfe:	66 0f 6f 4c 24 60    	movdqa 0x60(%rsp),%xmm1
     d04:	48 8d 8c 24 e0 00 00 	lea    0xe0(%rsp),%rcx
     d0b:	00 
     d0c:	66 0f 6e c0          	movd   %eax,%xmm0
     d10:	66 0f 70 c0 00       	pshufd $0x0,%xmm0,%xmm0
     d15:	66 0f ef c8          	pxor   %xmm0,%xmm1
     d19:	0f 29 4c 24 60       	movaps %xmm1,0x60(%rsp)
     d1e:	66 0f 6f 4c 24 70    	movdqa 0x70(%rsp),%xmm1
     d24:	66 0f ef c8          	pxor   %xmm0,%xmm1
     d28:	0f 29 4c 24 70       	movaps %xmm1,0x70(%rsp)
     d2d:	66 0f 6f 8c 24 80 00 	movdqa 0x80(%rsp),%xmm1
     d34:	00 00 
     d36:	66 0f ef c8          	pxor   %xmm0,%xmm1
     d3a:	0f 29 8c 24 80 00 00 	movaps %xmm1,0x80(%rsp)
     d41:	00 
     d42:	66 0f 6f 8c 24 90 00 	movdqa 0x90(%rsp),%xmm1
     d49:	00 00 
     d4b:	66 0f ef c8          	pxor   %xmm0,%xmm1
     d4f:	0f 29 8c 24 90 00 00 	movaps %xmm1,0x90(%rsp)
     d56:	00 
     d57:	66 0f 6f 8c 24 a0 00 	movdqa 0xa0(%rsp),%xmm1
     d5e:	00 00 
     d60:	66 0f ef c8          	pxor   %xmm0,%xmm1
     d64:	0f 29 8c 24 a0 00 00 	movaps %xmm1,0xa0(%rsp)
     d6b:	00 
     d6c:	66 0f 6f 8c 24 b0 00 	movdqa 0xb0(%rsp),%xmm1
     d73:	00 00 
     d75:	66 0f ef c8          	pxor   %xmm0,%xmm1
     d79:	0f 29 8c 24 b0 00 00 	movaps %xmm1,0xb0(%rsp)
     d80:	00 
     d81:	66 0f 6f 8c 24 c0 00 	movdqa 0xc0(%rsp),%xmm1
     d88:	00 00 
     d8a:	66 0f ef c8          	pxor   %xmm0,%xmm1
     d8e:	66 0f ef 84 24 d0 00 	pxor   0xd0(%rsp),%xmm0
     d95:	00 00 
     d97:	0f 29 8c 24 c0 00 00 	movaps %xmm1,0xc0(%rsp)
     d9e:	00 
     d9f:	0f 29 84 24 d0 00 00 	movaps %xmm0,0xd0(%rsp)
     da6:	00 
     da7:	e8 00 00 00 00       	call   dac <sha2_512_prf_msg+0x32c>
			da8: IMAGE_REL_AMD64_REL32	sha2_512_init
     dac:	48 8d 54 24 60       	lea    0x60(%rsp),%rdx
     db1:	48 8d 8c 24 e0 00 00 	lea    0xe0(%rsp),%rcx
     db8:	00 
     db9:	41 b8 80 00 00 00    	mov    $0x80,%r8d
     dbf:	e8 00 00 00 00       	call   dc4 <sha2_512_prf_msg+0x344>
			dc0: IMAGE_REL_AMD64_REL32	sha2_512_update
     dc4:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
     dc9:	48 8d 8c 24 e0 00 00 	lea    0xe0(%rsp),%rcx
     dd0:	00 
     dd1:	41 b8 40 00 00 00    	mov    $0x40,%r8d
     dd7:	e8 00 00 00 00       	call   ddc <sha2_512_prf_msg+0x35c>
			dd8: IMAGE_REL_AMD64_REL32	sha2_512_update
     ddc:	49 89 d8             	mov    %rbx,%r8
     ddf:	48 89 f2             	mov    %rsi,%rdx
     de2:	48 8d 8c 24 e0 00 00 	lea    0xe0(%rsp),%rcx
     de9:	00 
     dea:	e8 00 00 00 00       	call   def <sha2_512_prf_msg+0x36f>
			deb: IMAGE_REL_AMD64_REL32	sha2_512_final_len
     def:	90                   	nop
     df0:	48 81 c4 f0 01 00 00 	add    $0x1f0,%rsp
     df7:	5b                   	pop    %rbx
     df8:	5e                   	pop    %rsi
     df9:	5f                   	pop    %rdi
     dfa:	5d                   	pop    %rbp
     dfb:	41 5c                	pop    %r12
     dfd:	c3                   	ret
     dfe:	89 c1                	mov    %eax,%ecx
     e00:	83 e8 01             	sub    $0x1,%eax
     e03:	0f 11 44 0a c0       	movups %xmm0,-0x40(%rdx,%rcx,1)
     e08:	0f 11 44 0a d0       	movups %xmm0,-0x30(%rdx,%rcx,1)
     e0d:	0f 11 44 0a e0       	movups %xmm0,-0x20(%rdx,%rcx,1)
     e12:	0f 11 44 0a f0       	movups %xmm0,-0x10(%rdx,%rcx,1)
     e17:	83 f8 40             	cmp    $0x40,%eax
     e1a:	0f 82 5f fe ff ff    	jb     c7f <sha2_512_prf_msg+0x1ff>
     e20:	83 e0 c0             	and    $0xffffffc0,%eax
     e23:	31 c9                	xor    %ecx,%ecx
     e25:	41 89 c8             	mov    %ecx,%r8d
     e28:	83 c1 40             	add    $0x40,%ecx
     e2b:	42 0f 11 04 02       	movups %xmm0,(%rdx,%r8,1)
     e30:	42 0f 11 44 02 10    	movups %xmm0,0x10(%rdx,%r8,1)
     e36:	42 0f 11 44 02 20    	movups %xmm0,0x20(%rdx,%r8,1)
     e3c:	42 0f 11 44 02 30    	movups %xmm0,0x30(%rdx,%r8,1)
     e42:	39 c1                	cmp    %eax,%ecx
     e44:	72 df                	jb     e25 <sha2_512_prf_msg+0x3a5>
     e46:	e9 34 fe ff ff       	jmp    c7f <sha2_512_prf_msg+0x1ff>
     e4b:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
     e50:	0f b6 84 24 50 02 00 	movzbl 0x250(%rsp),%eax
     e57:	00 
     e58:	c6 44 24 20 00       	movb   $0x0,0x20(%rsp)
     e5d:	48 8d 8c 24 e0 00 00 	lea    0xe0(%rsp),%rcx
     e64:	00 
     e65:	41 b8 02 00 00 00    	mov    $0x2,%r8d
     e6b:	88 44 24 21          	mov    %al,0x21(%rsp)
     e6f:	e8 00 00 00 00       	call   e74 <sha2_512_prf_msg+0x3f4>
			e70: IMAGE_REL_AMD64_REL32	sha2_512_update
     e74:	4c 8b 84 24 50 02 00 	mov    0x250(%rsp),%r8
     e7b:	00 
     e7c:	48 8b 94 24 48 02 00 	mov    0x248(%rsp),%rdx
     e83:	00 
     e84:	48 8d 8c 24 e0 00 00 	lea    0xe0(%rsp),%rcx
     e8b:	00 
     e8c:	e8 00 00 00 00       	call   e91 <sha2_512_prf_msg+0x411>
			e8d: IMAGE_REL_AMD64_REL32	sha2_512_update
     e91:	e9 33 fe ff ff       	jmp    cc9 <sha2_512_prf_msg+0x249>
     e96:	c6 02 36             	movb   $0x36,(%rdx)
     e99:	a8 02                	test   $0x2,%al
     e9b:	0f 84 de fd ff ff    	je     c7f <sha2_512_prf_msg+0x1ff>
     ea1:	89 c0                	mov    %eax,%eax
     ea3:	b9 36 36 00 00       	mov    $0x3636,%ecx
     ea8:	66 89 4c 02 fe       	mov    %cx,-0x2(%rdx,%rax,1)
     ead:	e9 cd fd ff ff       	jmp    c7f <sha2_512_prf_msg+0x1ff>
     eb2:	89 c0                	mov    %eax,%eax
     eb4:	0f 11 02             	movups %xmm0,(%rdx)
     eb7:	0f 11 42 10          	movups %xmm0,0x10(%rdx)
     ebb:	0f 11 44 10 e0       	movups %xmm0,-0x20(%rax,%rdx,1)
     ec0:	0f 11 44 10 f0       	movups %xmm0,-0x10(%rax,%rdx,1)
     ec5:	e9 b5 fd ff ff       	jmp    c7f <sha2_512_prf_msg+0x1ff>
     eca:	31 c0                	xor    %eax,%eax
     ecc:	e9 d5 fc ff ff       	jmp    ba6 <sha2_512_prf_msg+0x126>
     ed1:	89 c0                	mov    %eax,%eax
     ed3:	0f 11 02             	movups %xmm0,(%rdx)
     ed6:	0f 11 44 02 f0       	movups %xmm0,-0x10(%rdx,%rax,1)
     edb:	e9 9f fd ff ff       	jmp    c7f <sha2_512_prf_msg+0x1ff>
     ee0:	89 c0                	mov    %eax,%eax
     ee2:	48 89 0a             	mov    %rcx,(%rdx)
     ee5:	48 89 4c 02 f8       	mov    %rcx,-0x8(%rdx,%rax,1)
     eea:	e9 90 fd ff ff       	jmp    c7f <sha2_512_prf_msg+0x1ff>
     eef:	89 c0                	mov    %eax,%eax
     ef1:	c7 02 36 36 36 36    	movl   $0x36363636,(%rdx)
     ef7:	c7 44 02 fc 36 36 36 	movl   $0x36363636,-0x4(%rdx,%rax,1)
     efe:	36 
     eff:	e9 7b fd ff ff       	jmp    c7f <sha2_512_prf_msg+0x1ff>
     f04:	90                   	nop
     f05:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     f0c:	00 00 00 00 

0000000000000f10 <sha2_512_h_msg>:
     f10:	41 56                	push   %r14
     f12:	41 55                	push   %r13
     f14:	41 54                	push   %r12
     f16:	55                   	push   %rbp
     f17:	57                   	push   %rdi
     f18:	56                   	push   %rsi
     f19:	53                   	push   %rbx
     f1a:	48 81 ec c0 01 00 00 	sub    $0x1c0,%rsp
     f21:	48 8b 01             	mov    (%rcx),%rax
     f24:	4c 8b ac 24 30 02 00 	mov    0x230(%rsp),%r13
     f2b:	00 
     f2c:	8b 58 08             	mov    0x8(%rax),%ebx
     f2f:	48 89 ce             	mov    %rcx,%rsi
     f32:	4c 89 c5             	mov    %r8,%rbp
     f35:	4d 89 cc             	mov    %r9,%r12
     f38:	48 89 d7             	mov    %rdx,%rdi
     f3b:	48 8d 8c 24 b0 00 00 	lea    0xb0(%rsp),%rcx
     f42:	00 
     f43:	e8 00 00 00 00       	call   f48 <sha2_512_h_msg+0x38>
			f44: IMAGE_REL_AMD64_REL32	sha2_512_init
     f48:	49 89 d8             	mov    %rbx,%r8
     f4b:	48 89 ea             	mov    %rbp,%rdx
     f4e:	48 8d 8c 24 b0 00 00 	lea    0xb0(%rsp),%rcx
     f55:	00 
     f56:	e8 00 00 00 00       	call   f5b <sha2_512_h_msg+0x4b>
			f57: IMAGE_REL_AMD64_REL32	sha2_512_update
     f5b:	49 89 d8             	mov    %rbx,%r8
     f5e:	48 8d 56 48          	lea    0x48(%rsi),%rdx
     f62:	48 8d 8c 24 b0 00 00 	lea    0xb0(%rsp),%rcx
     f69:	00 
     f6a:	e8 00 00 00 00       	call   f6f <sha2_512_h_msg+0x5f>
			f6b: IMAGE_REL_AMD64_REL32	sha2_512_update
     f6f:	48 8d 56 68          	lea    0x68(%rsi),%rdx
     f73:	49 89 d8             	mov    %rbx,%r8
     f76:	48 8d 8c 24 b0 00 00 	lea    0xb0(%rsp),%rcx
     f7d:	00 
     f7e:	e8 00 00 00 00       	call   f83 <sha2_512_h_msg+0x73>
			f7f: IMAGE_REL_AMD64_REL32	sha2_512_update
     f83:	49 81 fd 00 01 00 00 	cmp    $0x100,%r13
     f8a:	74 3a                	je     fc6 <sha2_512_h_msg+0xb6>
     f8c:	41 b8 02 00 00 00    	mov    $0x2,%r8d
     f92:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
     f97:	c6 44 24 20 00       	movb   $0x0,0x20(%rsp)
     f9c:	48 8d 8c 24 b0 00 00 	lea    0xb0(%rsp),%rcx
     fa3:	00 
     fa4:	44 88 6c 24 21       	mov    %r13b,0x21(%rsp)
     fa9:	e8 00 00 00 00       	call   fae <sha2_512_h_msg+0x9e>
			faa: IMAGE_REL_AMD64_REL32	sha2_512_update
     fae:	48 8b 94 24 28 02 00 	mov    0x228(%rsp),%rdx
     fb5:	00 
     fb6:	4d 89 e8             	mov    %r13,%r8
     fb9:	48 8d 8c 24 b0 00 00 	lea    0xb0(%rsp),%rcx
     fc0:	00 
     fc1:	e8 00 00 00 00       	call   fc6 <sha2_512_h_msg+0xb6>
			fc2: IMAGE_REL_AMD64_REL32	sha2_512_update
     fc6:	4c 8b 84 24 20 02 00 	mov    0x220(%rsp),%r8
     fcd:	00 
     fce:	4c 89 e2             	mov    %r12,%rdx
     fd1:	48 8d 8c 24 b0 00 00 	lea    0xb0(%rsp),%rcx
     fd8:	00 
     fd9:	4c 8d 2c 1b          	lea    (%rbx,%rbx,1),%r13
     fdd:	e8 00 00 00 00       	call   fe2 <sha2_512_h_msg+0xd2>
			fde: IMAGE_REL_AMD64_REL32	sha2_512_update
     fe2:	4a 8d 54 2c 20       	lea    0x20(%rsp,%r13,1),%rdx
     fe7:	41 b8 40 00 00 00    	mov    $0x40,%r8d
     fed:	48 8d 8c 24 b0 00 00 	lea    0xb0(%rsp),%rcx
     ff4:	00 
     ff5:	e8 00 00 00 00       	call   ffa <sha2_512_h_msg+0xea>
			ff6: IMAGE_REL_AMD64_REL32	sha2_512_final_len
     ffa:	49 89 d8             	mov    %rbx,%r8
     ffd:	48 89 ea             	mov    %rbp,%rdx
    1000:	48 8d 4c 24 20       	lea    0x20(%rsp),%rcx
    1005:	e8 00 00 00 00       	call   100a <sha2_512_h_msg+0xfa>
			1006: IMAGE_REL_AMD64_REL32	memcpy
    100a:	48 8d 4c 1c 20       	lea    0x20(%rsp,%rbx,1),%rcx
    100f:	49 89 d8             	mov    %rbx,%r8
    1012:	48 8d 56 48          	lea    0x48(%rsi),%rdx
    1016:	e8 00 00 00 00       	call   101b <sha2_512_h_msg+0x10b>
			1017: IMAGE_REL_AMD64_REL32	memcpy
    101b:	48 8b 06             	mov    (%rsi),%rax
    101e:	8b 40 24             	mov    0x24(%rax),%eax
    1021:	85 c0                	test   %eax,%eax
    1023:	0f 84 b3 00 00 00    	je     10dc <sha2_512_h_msg+0x1cc>
    1029:	4d 8d 65 44          	lea    0x44(%r13),%r12
    102d:	4a 8d 6c 2c 60       	lea    0x60(%rsp,%r13,1),%rbp
    1032:	31 db                	xor    %ebx,%ebx
    1034:	eb 2a                	jmp    1060 <sha2_512_h_msg+0x150>
    1036:	66 2e 0f 1f 84 00 00 	cs nopw 0x0(%rax,%rax,1)
    103d:	00 00 00 
    1040:	48 8d 14 1f          	lea    (%rdi,%rbx,1),%rdx
    1044:	48 8d 8c 24 b0 00 00 	lea    0xb0(%rsp),%rcx
    104b:	00 
    104c:	48 83 c3 40          	add    $0x40,%rbx
    1050:	e8 00 00 00 00       	call   1055 <sha2_512_h_msg+0x145>
			1051: IMAGE_REL_AMD64_REL32	sha2_512_final_len
    1055:	48 8b 06             	mov    (%rsi),%rax
    1058:	8b 40 24             	mov    0x24(%rax),%eax
    105b:	48 39 c3             	cmp    %rax,%rbx
    105e:	73 7c                	jae    10dc <sha2_512_h_msg+0x1cc>
    1060:	48 89 d8             	mov    %rbx,%rax
    1063:	48 8d 8c 24 b0 00 00 	lea    0xb0(%rsp),%rcx
    106a:	00 
    106b:	48 c1 e8 06          	shr    $0x6,%rax
    106f:	0f c8                	bswap  %eax
    1071:	89 45 00             	mov    %eax,0x0(%rbp)
    1074:	e8 00 00 00 00       	call   1079 <sha2_512_h_msg+0x169>
			1075: IMAGE_REL_AMD64_REL32	sha2_512_init
    1079:	4d 89 e0             	mov    %r12,%r8
    107c:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
    1081:	48 8d 8c 24 b0 00 00 	lea    0xb0(%rsp),%rcx
    1088:	00 
    1089:	e8 00 00 00 00       	call   108e <sha2_512_h_msg+0x17e>
			108a: IMAGE_REL_AMD64_REL32	sha2_512_update
    108e:	48 8b 06             	mov    (%rsi),%rax
    1091:	41 b8 40 00 00 00    	mov    $0x40,%r8d
    1097:	8b 40 24             	mov    0x24(%rax),%eax
    109a:	48 29 d8             	sub    %rbx,%rax
    109d:	48 83 f8 3f          	cmp    $0x3f,%rax
    10a1:	77 9d                	ja     1040 <sha2_512_h_msg+0x130>
    10a3:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
    10a8:	48 8d 8c 24 b0 00 00 	lea    0xb0(%rsp),%rcx
    10af:	00 
    10b0:	e8 00 00 00 00       	call   10b5 <sha2_512_h_msg+0x1a5>
			10b1: IMAGE_REL_AMD64_REL32	sha2_512_final_len
    10b5:	48 8b 06             	mov    (%rsi),%rax
    10b8:	48 8d 0c 1f          	lea    (%rdi,%rbx,1),%rcx
    10bc:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
    10c1:	44 8b 40 24          	mov    0x24(%rax),%r8d
    10c5:	49 29 d8             	sub    %rbx,%r8
    10c8:	48 83 c3 40          	add    $0x40,%rbx
    10cc:	e8 00 00 00 00       	call   10d1 <sha2_512_h_msg+0x1c1>
			10cd: IMAGE_REL_AMD64_REL32	memcpy
    10d1:	48 8b 06             	mov    (%rsi),%rax
    10d4:	8b 40 24             	mov    0x24(%rax),%eax
    10d7:	48 39 c3             	cmp    %rax,%rbx
    10da:	72 84                	jb     1060 <sha2_512_h_msg+0x150>
    10dc:	48 81 c4 c0 01 00 00 	add    $0x1c0,%rsp
    10e3:	5b                   	pop    %rbx
    10e4:	5e                   	pop    %rsi
    10e5:	5f                   	pop    %rdi
    10e6:	5d                   	pop    %rbp
    10e7:	41 5c                	pop    %r12
    10e9:	41 5d                	pop    %r13
    10eb:	41 5e                	pop    %r14
    10ed:	c3                   	ret
    10ee:	66 90                	xchg   %ax,%ax

00000000000010f0 <sha2_256_tl>:
    10f0:	41 54                	push   %r12
    10f2:	55                   	push   %rbp
    10f3:	57                   	push   %rdi
    10f4:	56                   	push   %rsi
    10f5:	53                   	push   %rbx
    10f6:	48 81 ec d0 00 00 00 	sub    $0xd0,%rsp
    10fd:	48 8b 01             	mov    (%rcx),%rax
    1100:	44 8b 60 08          	mov    0x8(%rax),%r12d
    1104:	48 89 cb             	mov    %rcx,%rbx
    1107:	48 89 d6             	mov    %rdx,%rsi
    110a:	48 8d 91 b0 00 00 00 	lea    0xb0(%rcx),%rdx
    1111:	4c 89 cd             	mov    %r9,%rbp
    1114:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    1119:	4c 89 c7             	mov    %r8,%rdi
    111c:	e8 00 00 00 00       	call   1121 <sha2_256_tl+0x31>
			111d: IMAGE_REL_AMD64_REL32	sha2_256_copy
    1121:	48 8b 83 88 00 00 00 	mov    0x88(%rbx),%rax
    1128:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    112d:	0f b6 50 03          	movzbl 0x3(%rax),%edx
    1131:	4c 8b 40 08          	mov    0x8(%rax),%r8
    1135:	88 54 24 20          	mov    %dl,0x20(%rsp)
    1139:	48 8b 50 13          	mov    0x13(%rax),%rdx
    113d:	4c 89 44 24 21       	mov    %r8,0x21(%rsp)
    1142:	41 b8 16 00 00 00    	mov    $0x16,%r8d
    1148:	48 89 54 24 29       	mov    %rdx,0x29(%rsp)
    114d:	8b 50 1b             	mov    0x1b(%rax),%edx
    1150:	0f b6 40 1f          	movzbl 0x1f(%rax),%eax
    1154:	89 54 24 31          	mov    %edx,0x31(%rsp)
    1158:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
    115d:	88 44 24 35          	mov    %al,0x35(%rsp)
    1161:	e8 00 00 00 00       	call   1166 <sha2_256_tl+0x76>
			1162: IMAGE_REL_AMD64_REL32	sha2_256_update
    1166:	49 89 e8             	mov    %rbp,%r8
    1169:	48 89 fa             	mov    %rdi,%rdx
    116c:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    1171:	e8 00 00 00 00       	call   1176 <sha2_256_tl+0x86>
			1172: IMAGE_REL_AMD64_REL32	sha2_256_update
    1176:	4d 89 e0             	mov    %r12,%r8
    1179:	48 89 f2             	mov    %rsi,%rdx
    117c:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    1181:	e8 00 00 00 00       	call   1186 <sha2_256_tl+0x96>
			1182: IMAGE_REL_AMD64_REL32	sha2_256_final_len
    1186:	90                   	nop
    1187:	48 81 c4 d0 00 00 00 	add    $0xd0,%rsp
    118e:	5b                   	pop    %rbx
    118f:	5e                   	pop    %rsi
    1190:	5f                   	pop    %rdi
    1191:	5d                   	pop    %rbp
    1192:	41 5c                	pop    %r12
    1194:	c3                   	ret
    1195:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
    119c:	00 00 00 00 

00000000000011a0 <sha2_512_tl>:
    11a0:	41 54                	push   %r12
    11a2:	55                   	push   %rbp
    11a3:	57                   	push   %rdi
    11a4:	56                   	push   %rsi
    11a5:	53                   	push   %rbx
    11a6:	48 81 ec 50 01 00 00 	sub    $0x150,%rsp
    11ad:	48 8b 01             	mov    (%rcx),%rax
    11b0:	44 8b 60 08          	mov    0x8(%rax),%r12d
    11b4:	48 89 cb             	mov    %rcx,%rbx
    11b7:	48 89 d6             	mov    %rdx,%rsi
    11ba:	48 8d 91 40 01 00 00 	lea    0x140(%rcx),%rdx
    11c1:	4c 89 cd             	mov    %r9,%rbp
    11c4:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    11c9:	4c 89 c7             	mov    %r8,%rdi
    11cc:	e8 00 00 00 00       	call   11d1 <sha2_512_tl+0x31>
			11cd: IMAGE_REL_AMD64_REL32	sha2_512_copy
    11d1:	48 8b 83 88 00 00 00 	mov    0x88(%rbx),%rax
    11d8:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    11dd:	0f b6 50 03          	movzbl 0x3(%rax),%edx
    11e1:	4c 8b 40 08          	mov    0x8(%rax),%r8
    11e5:	88 54 24 20          	mov    %dl,0x20(%rsp)
    11e9:	48 8b 50 13          	mov    0x13(%rax),%rdx
    11ed:	4c 89 44 24 21       	mov    %r8,0x21(%rsp)
    11f2:	41 b8 16 00 00 00    	mov    $0x16,%r8d
    11f8:	48 89 54 24 29       	mov    %rdx,0x29(%rsp)
    11fd:	8b 50 1b             	mov    0x1b(%rax),%edx
    1200:	0f b6 40 1f          	movzbl 0x1f(%rax),%eax
    1204:	89 54 24 31          	mov    %edx,0x31(%rsp)
    1208:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
    120d:	88 44 24 35          	mov    %al,0x35(%rsp)
    1211:	e8 00 00 00 00       	call   1216 <sha2_512_tl+0x76>
			1212: IMAGE_REL_AMD64_REL32	sha2_512_update
    1216:	49 89 e8             	mov    %rbp,%r8
    1219:	48 89 fa             	mov    %rdi,%rdx
    121c:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    1221:	e8 00 00 00 00       	call   1226 <sha2_512_tl+0x86>
			1222: IMAGE_REL_AMD64_REL32	sha2_512_update
    1226:	4d 89 e0             	mov    %r12,%r8
    1229:	48 89 f2             	mov    %rsi,%rdx
    122c:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    1231:	e8 00 00 00 00       	call   1236 <sha2_512_tl+0x96>
			1232: IMAGE_REL_AMD64_REL32	sha2_512_final_len
    1236:	90                   	nop
    1237:	48 81 c4 50 01 00 00 	add    $0x150,%rsp
    123e:	5b                   	pop    %rbx
    123f:	5e                   	pop    %rsi
    1240:	5f                   	pop    %rdi
    1241:	5d                   	pop    %rbp
    1242:	41 5c                	pop    %r12
    1244:	c3                   	ret
    1245:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
    124c:	00 00 00 00 

0000000000001250 <sha2_256_f>:
    1250:	55                   	push   %rbp
    1251:	57                   	push   %rdi
    1252:	56                   	push   %rsi
    1253:	53                   	push   %rbx
    1254:	48 81 ec d8 00 00 00 	sub    $0xd8,%rsp
    125b:	48 8b 01             	mov    (%rcx),%rax
    125e:	8b 68 08             	mov    0x8(%rax),%ebp
    1261:	48 89 cb             	mov    %rcx,%rbx
    1264:	48 89 d6             	mov    %rdx,%rsi
    1267:	48 8d 91 b0 00 00 00 	lea    0xb0(%rcx),%rdx
    126e:	4c 89 c7             	mov    %r8,%rdi
    1271:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    1276:	e8 00 00 00 00       	call   127b <sha2_256_f+0x2b>
			1277: IMAGE_REL_AMD64_REL32	sha2_256_copy
    127b:	48 8b 83 88 00 00 00 	mov    0x88(%rbx),%rax
    1282:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    1287:	0f b6 50 03          	movzbl 0x3(%rax),%edx
    128b:	4c 8b 40 08          	mov    0x8(%rax),%r8
    128f:	88 54 24 20          	mov    %dl,0x20(%rsp)
    1293:	48 8b 50 13          	mov    0x13(%rax),%rdx
    1297:	4c 89 44 24 21       	mov    %r8,0x21(%rsp)
    129c:	41 b8 16 00 00 00    	mov    $0x16,%r8d
    12a2:	48 89 54 24 29       	mov    %rdx,0x29(%rsp)
    12a7:	8b 50 1b             	mov    0x1b(%rax),%edx
    12aa:	0f b6 40 1f          	movzbl 0x1f(%rax),%eax
    12ae:	89 54 24 31          	mov    %edx,0x31(%rsp)
    12b2:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
    12b7:	88 44 24 35          	mov    %al,0x35(%rsp)
    12bb:	e8 00 00 00 00       	call   12c0 <sha2_256_f+0x70>
			12bc: IMAGE_REL_AMD64_REL32	sha2_256_update
    12c0:	49 89 e8             	mov    %rbp,%r8
    12c3:	48 89 fa             	mov    %rdi,%rdx
    12c6:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    12cb:	e8 00 00 00 00       	call   12d0 <sha2_256_f+0x80>
			12cc: IMAGE_REL_AMD64_REL32	sha2_256_update
    12d0:	49 89 e8             	mov    %rbp,%r8
    12d3:	48 89 f2             	mov    %rsi,%rdx
    12d6:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    12db:	e8 00 00 00 00       	call   12e0 <sha2_256_f+0x90>
			12dc: IMAGE_REL_AMD64_REL32	sha2_256_final_len
    12e0:	90                   	nop
    12e1:	48 81 c4 d8 00 00 00 	add    $0xd8,%rsp
    12e8:	5b                   	pop    %rbx
    12e9:	5e                   	pop    %rsi
    12ea:	5f                   	pop    %rdi
    12eb:	5d                   	pop    %rbp
    12ec:	c3                   	ret
    12ed:	0f 1f 00             	nopl   (%rax)

00000000000012f0 <sha2_256_h>:
    12f0:	41 54                	push   %r12
    12f2:	55                   	push   %rbp
    12f3:	57                   	push   %rdi
    12f4:	56                   	push   %rsi
    12f5:	53                   	push   %rbx
    12f6:	48 81 ec d0 00 00 00 	sub    $0xd0,%rsp
    12fd:	48 8b 01             	mov    (%rcx),%rax
    1300:	8b 78 08             	mov    0x8(%rax),%edi
    1303:	48 89 cb             	mov    %rcx,%rbx
    1306:	48 89 d6             	mov    %rdx,%rsi
    1309:	48 8d 91 b0 00 00 00 	lea    0xb0(%rcx),%rdx
    1310:	4c 89 cd             	mov    %r9,%rbp
    1313:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    1318:	4d 89 c4             	mov    %r8,%r12
    131b:	e8 00 00 00 00       	call   1320 <sha2_256_h+0x30>
			131c: IMAGE_REL_AMD64_REL32	sha2_256_copy
    1320:	48 8b 83 88 00 00 00 	mov    0x88(%rbx),%rax
    1327:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    132c:	0f b6 50 03          	movzbl 0x3(%rax),%edx
    1330:	4c 8b 40 08          	mov    0x8(%rax),%r8
    1334:	88 54 24 20          	mov    %dl,0x20(%rsp)
    1338:	48 8b 50 13          	mov    0x13(%rax),%rdx
    133c:	4c 89 44 24 21       	mov    %r8,0x21(%rsp)
    1341:	41 b8 16 00 00 00    	mov    $0x16,%r8d
    1347:	48 89 54 24 29       	mov    %rdx,0x29(%rsp)
    134c:	8b 50 1b             	mov    0x1b(%rax),%edx
    134f:	0f b6 40 1f          	movzbl 0x1f(%rax),%eax
    1353:	89 54 24 31          	mov    %edx,0x31(%rsp)
    1357:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
    135c:	88 44 24 35          	mov    %al,0x35(%rsp)
    1360:	e8 00 00 00 00       	call   1365 <sha2_256_h+0x75>
			1361: IMAGE_REL_AMD64_REL32	sha2_256_update
    1365:	49 89 f8             	mov    %rdi,%r8
    1368:	4c 89 e2             	mov    %r12,%rdx
    136b:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    1370:	e8 00 00 00 00       	call   1375 <sha2_256_h+0x85>
			1371: IMAGE_REL_AMD64_REL32	sha2_256_update
    1375:	49 89 f8             	mov    %rdi,%r8
    1378:	48 89 ea             	mov    %rbp,%rdx
    137b:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    1380:	e8 00 00 00 00       	call   1385 <sha2_256_h+0x95>
			1381: IMAGE_REL_AMD64_REL32	sha2_256_update
    1385:	49 89 f8             	mov    %rdi,%r8
    1388:	48 89 f2             	mov    %rsi,%rdx
    138b:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    1390:	e8 00 00 00 00       	call   1395 <sha2_256_h+0xa5>
			1391: IMAGE_REL_AMD64_REL32	sha2_256_final_len
    1395:	90                   	nop
    1396:	48 81 c4 d0 00 00 00 	add    $0xd0,%rsp
    139d:	5b                   	pop    %rbx
    139e:	5e                   	pop    %rsi
    139f:	5f                   	pop    %rdi
    13a0:	5d                   	pop    %rbp
    13a1:	41 5c                	pop    %r12
    13a3:	c3                   	ret
    13a4:	90                   	nop
    13a5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
    13ac:	00 00 00 00 

00000000000013b0 <sha2_256_prf>:
    13b0:	57                   	push   %rdi
    13b1:	56                   	push   %rsi
    13b2:	53                   	push   %rbx
    13b3:	48 81 ec d0 00 00 00 	sub    $0xd0,%rsp
    13ba:	48 8b 01             	mov    (%rcx),%rax
    13bd:	8b 78 08             	mov    0x8(%rax),%edi
    13c0:	48 89 cb             	mov    %rcx,%rbx
    13c3:	48 89 d6             	mov    %rdx,%rsi
    13c6:	48 8d 91 b0 00 00 00 	lea    0xb0(%rcx),%rdx
    13cd:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    13d2:	e8 00 00 00 00       	call   13d7 <sha2_256_prf+0x27>
			13d3: IMAGE_REL_AMD64_REL32	sha2_256_copy
    13d7:	48 8b 83 88 00 00 00 	mov    0x88(%rbx),%rax
    13de:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    13e3:	0f b6 50 03          	movzbl 0x3(%rax),%edx
    13e7:	4c 8b 40 08          	mov    0x8(%rax),%r8
    13eb:	88 54 24 20          	mov    %dl,0x20(%rsp)
    13ef:	48 8b 50 13          	mov    0x13(%rax),%rdx
    13f3:	4c 89 44 24 21       	mov    %r8,0x21(%rsp)
    13f8:	41 b8 16 00 00 00    	mov    $0x16,%r8d
    13fe:	48 89 54 24 29       	mov    %rdx,0x29(%rsp)
    1403:	8b 50 1b             	mov    0x1b(%rax),%edx
    1406:	0f b6 40 1f          	movzbl 0x1f(%rax),%eax
    140a:	89 54 24 31          	mov    %edx,0x31(%rsp)
    140e:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
    1413:	88 44 24 35          	mov    %al,0x35(%rsp)
    1417:	e8 00 00 00 00       	call   141c <sha2_256_prf+0x6c>
			1418: IMAGE_REL_AMD64_REL32	sha2_256_update
    141c:	48 8d 53 08          	lea    0x8(%rbx),%rdx
    1420:	49 89 f8             	mov    %rdi,%r8
    1423:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    1428:	e8 00 00 00 00       	call   142d <sha2_256_prf+0x7d>
			1429: IMAGE_REL_AMD64_REL32	sha2_256_update
    142d:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    1432:	e8 00 00 00 00       	call   1437 <sha2_256_prf+0x87>
			1433: IMAGE_REL_AMD64_REL32	sha2_256_final_pad
    1437:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    143c:	e8 00 00 00 00       	call   1441 <sha2_256_prf+0x91>
			143d: IMAGE_REL_AMD64_REL32	sha2_256_compress
    1441:	49 89 f8             	mov    %rdi,%r8
    1444:	48 8d 54 24 40       	lea    0x40(%rsp),%rdx
    1449:	48 89 f1             	mov    %rsi,%rcx
    144c:	e8 00 00 00 00       	call   1451 <sha2_256_prf+0xa1>
			144d: IMAGE_REL_AMD64_REL32	memcpy
    1451:	90                   	nop
    1452:	48 81 c4 d0 00 00 00 	add    $0xd0,%rsp
    1459:	5b                   	pop    %rbx
    145a:	5e                   	pop    %rsi
    145b:	5f                   	pop    %rdi
    145c:	c3                   	ret
    145d:	0f 1f 00             	nopl   (%rax)

0000000000001460 <sha2_256_fors_hash>:
    1460:	57                   	push   %rdi
    1461:	56                   	push   %rsi
    1462:	53                   	push   %rbx
    1463:	48 83 ec 20          	sub    $0x20,%rsp
    1467:	48 8b 81 88 00 00 00 	mov    0x88(%rcx),%rax
    146e:	c7 40 10 00 00 00 06 	movl   $0x6000000,0x10(%rax)
    1475:	c7 40 18 00 00 00 00 	movl   $0x0,0x18(%rax)
    147c:	44 89 c7             	mov    %r8d,%edi
    147f:	48 89 cb             	mov    %rcx,%rbx
    1482:	48 89 d6             	mov    %rdx,%rsi
    1485:	e8 26 ff ff ff       	call   13b0 <sha2_256_prf>
    148a:	83 ff 01             	cmp    $0x1,%edi
    148d:	74 11                	je     14a0 <sha2_256_fors_hash+0x40>
    148f:	48 83 c4 20          	add    $0x20,%rsp
    1493:	5b                   	pop    %rbx
    1494:	5e                   	pop    %rsi
    1495:	5f                   	pop    %rdi
    1496:	c3                   	ret
    1497:	66 0f 1f 84 00 00 00 	nopw   0x0(%rax,%rax,1)
    149e:	00 00 
    14a0:	48 8b 83 88 00 00 00 	mov    0x88(%rbx),%rax
    14a7:	49 89 f0             	mov    %rsi,%r8
    14aa:	48 89 f2             	mov    %rsi,%rdx
    14ad:	48 89 d9             	mov    %rbx,%rcx
    14b0:	c7 40 10 00 00 00 03 	movl   $0x3000000,0x10(%rax)
    14b7:	48 8b 03             	mov    (%rbx),%rax
    14ba:	44 8b 48 08          	mov    0x8(%rax),%r9d
    14be:	48 83 c4 20          	add    $0x20,%rsp
    14c2:	5b                   	pop    %rbx
    14c3:	5e                   	pop    %rsi
    14c4:	5f                   	pop    %rdi
    14c5:	e9 26 fc ff ff       	jmp    10f0 <sha2_256_tl>
    14ca:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)

00000000000014d0 <sha2_256_wots_chain>:
    14d0:	57                   	push   %rdi
    14d1:	56                   	push   %rsi
    14d2:	53                   	push   %rbx
    14d3:	48 83 ec 30          	sub    $0x30,%rsp
    14d7:	48 8b 81 88 00 00 00 	mov    0x88(%rcx),%rax
    14de:	c7 40 10 00 00 00 05 	movl   $0x5000000,0x10(%rax)
    14e5:	c7 40 1c 00 00 00 00 	movl   $0x0,0x1c(%rax)
    14ec:	48 89 cb             	mov    %rcx,%rbx
    14ef:	48 89 d6             	mov    %rdx,%rsi
    14f2:	44 89 c7             	mov    %r8d,%edi
    14f5:	e8 b6 fe ff ff       	call   13b0 <sha2_256_prf>
    14fa:	45 31 c9             	xor    %r9d,%r9d
    14fd:	49 89 f0             	mov    %rsi,%r8
    1500:	48 89 f2             	mov    %rsi,%rdx
    1503:	48 8b 83 88 00 00 00 	mov    0x88(%rbx),%rax
    150a:	48 89 d9             	mov    %rbx,%rcx
    150d:	c7 40 10 00 00 00 00 	movl   $0x0,0x10(%rax)
    1514:	c7 40 1c 00 00 00 00 	movl   $0x0,0x1c(%rax)
    151b:	89 7c 24 20          	mov    %edi,0x20(%rsp)
    151f:	e8 4c f0 ff ff       	call   570 <sha2_256_chain>
    1524:	90                   	nop
    1525:	48 83 c4 30          	add    $0x30,%rsp
    1529:	5b                   	pop    %rbx
    152a:	5e                   	pop    %rsi
    152b:	5f                   	pop    %rdi
    152c:	c3                   	ret
    152d:	0f 1f 00             	nopl   (%rax)

0000000000001530 <sha2_512_h>:
    1530:	41 54                	push   %r12
    1532:	55                   	push   %rbp
    1533:	57                   	push   %rdi
    1534:	56                   	push   %rsi
    1535:	53                   	push   %rbx
    1536:	48 81 ec 50 01 00 00 	sub    $0x150,%rsp
    153d:	48 8b 01             	mov    (%rcx),%rax
    1540:	8b 78 08             	mov    0x8(%rax),%edi
    1543:	48 89 cb             	mov    %rcx,%rbx
    1546:	48 89 d6             	mov    %rdx,%rsi
    1549:	48 8d 91 40 01 00 00 	lea    0x140(%rcx),%rdx
    1550:	4c 89 cd             	mov    %r9,%rbp
    1553:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    1558:	4d 89 c4             	mov    %r8,%r12
    155b:	e8 00 00 00 00       	call   1560 <sha2_512_h+0x30>
			155c: IMAGE_REL_AMD64_REL32	sha2_512_copy
    1560:	48 8b 83 88 00 00 00 	mov    0x88(%rbx),%rax
    1567:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    156c:	0f b6 50 03          	movzbl 0x3(%rax),%edx
    1570:	4c 8b 40 08          	mov    0x8(%rax),%r8
    1574:	88 54 24 20          	mov    %dl,0x20(%rsp)
    1578:	48 8b 50 13          	mov    0x13(%rax),%rdx
    157c:	4c 89 44 24 21       	mov    %r8,0x21(%rsp)
    1581:	41 b8 16 00 00 00    	mov    $0x16,%r8d
    1587:	48 89 54 24 29       	mov    %rdx,0x29(%rsp)
    158c:	8b 50 1b             	mov    0x1b(%rax),%edx
    158f:	0f b6 40 1f          	movzbl 0x1f(%rax),%eax
    1593:	89 54 24 31          	mov    %edx,0x31(%rsp)
    1597:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
    159c:	88 44 24 35          	mov    %al,0x35(%rsp)
    15a0:	e8 00 00 00 00       	call   15a5 <sha2_512_h+0x75>
			15a1: IMAGE_REL_AMD64_REL32	sha2_512_update
    15a5:	49 89 f8             	mov    %rdi,%r8
    15a8:	4c 89 e2             	mov    %r12,%rdx
    15ab:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    15b0:	e8 00 00 00 00       	call   15b5 <sha2_512_h+0x85>
			15b1: IMAGE_REL_AMD64_REL32	sha2_512_update
    15b5:	49 89 f8             	mov    %rdi,%r8
    15b8:	48 89 ea             	mov    %rbp,%rdx
    15bb:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    15c0:	e8 00 00 00 00       	call   15c5 <sha2_512_h+0x95>
			15c1: IMAGE_REL_AMD64_REL32	sha2_512_update
    15c5:	49 89 f8             	mov    %rdi,%r8
    15c8:	48 89 f2             	mov    %rsi,%rdx
    15cb:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    15d0:	e8 00 00 00 00       	call   15d5 <sha2_512_h+0xa5>
			15d1: IMAGE_REL_AMD64_REL32	sha2_512_final_len
    15d5:	90                   	nop
    15d6:	48 81 c4 50 01 00 00 	add    $0x150,%rsp
    15dd:	5b                   	pop    %rbx
    15de:	5e                   	pop    %rsi
    15df:	5f                   	pop    %rdi
    15e0:	5d                   	pop    %rbp
    15e1:	41 5c                	pop    %r12
    15e3:	c3                   	ret
    15e4:	90                   	nop
    15e5:	90                   	nop
    15e6:	90                   	nop
    15e7:	90                   	nop
    15e8:	90                   	nop
    15e9:	90                   	nop
    15ea:	90                   	nop
    15eb:	90                   	nop
    15ec:	90                   	nop
    15ed:	90                   	nop
    15ee:	90                   	nop
    15ef:	90                   	nop
