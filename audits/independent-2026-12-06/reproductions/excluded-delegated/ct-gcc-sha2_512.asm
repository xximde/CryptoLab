
H:\code\Projects\CryptoLab\audits\independent-2026-12-06\reproductions\ct-gcc-sha2_512.obj:     file format pe-x86-64


Disassembly of section .text:

0000000000000000 <sha2_512_compress>:
       0:	41 57                	push   %r15
       2:	41 56                	push   %r14
       4:	41 55                	push   %r13
       6:	41 54                	push   %r12
       8:	55                   	push   %rbp
       9:	57                   	push   %rdi
       a:	56                   	push   %rsi
       b:	53                   	push   %rbx
       c:	48 81 ec 58 03 00 00 	sub    $0x358,%rsp
      13:	41 b8 80 02 00 00    	mov    $0x280,%r8d
      19:	48 8d 15 00 00 00 00 	lea    0x0(%rip),%rdx        # 20 <sha2_512_compress+0x20>
			1c: IMAGE_REL_AMD64_REL32	.data
      20:	48 89 cf             	mov    %rcx,%rdi
      23:	48 8d 8c 24 d0 00 00 	lea    0xd0(%rsp),%rcx
      2a:	00 
      2b:	e8 00 00 00 00       	call   30 <sha2_512_compress+0x30>
			2c: IMAGE_REL_AMD64_REL32	memcpy
      30:	48 8b 07             	mov    (%rdi),%rax
      33:	48 0f c8             	bswap  %rax
      36:	49 89 c5             	mov    %rax,%r13
      39:	48 8b 47 08          	mov    0x8(%rdi),%rax
      3d:	4c 89 ee             	mov    %r13,%rsi
      40:	48 0f c8             	bswap  %rax
      43:	49 89 c6             	mov    %rax,%r14
      46:	48 8b 47 10          	mov    0x10(%rdi),%rax
      4a:	4d 89 f3             	mov    %r14,%r11
      4d:	48 0f c8             	bswap  %rax
      50:	49 89 c7             	mov    %rax,%r15
      53:	48 8b 47 18          	mov    0x18(%rdi),%rax
      57:	4d 89 fa             	mov    %r15,%r10
      5a:	48 0f c8             	bswap  %rax
      5d:	48 89 84 24 b0 00 00 	mov    %rax,0xb0(%rsp)
      64:	00 
      65:	49 89 c1             	mov    %rax,%r9
      68:	48 8b 47 20          	mov    0x20(%rdi),%rax
      6c:	48 0f c8             	bswap  %rax
      6f:	48 89 84 24 a8 00 00 	mov    %rax,0xa8(%rsp)
      76:	00 
      77:	49 89 c0             	mov    %rax,%r8
      7a:	48 8b 47 28          	mov    0x28(%rdi),%rax
      7e:	48 0f c8             	bswap  %rax
      81:	48 89 84 24 a0 00 00 	mov    %rax,0xa0(%rsp)
      88:	00 
      89:	48 89 c1             	mov    %rax,%rcx
      8c:	48 8b 47 30          	mov    0x30(%rdi),%rax
      90:	48 0f c8             	bswap  %rax
      93:	48 89 84 24 98 00 00 	mov    %rax,0x98(%rsp)
      9a:	00 
      9b:	48 89 c2             	mov    %rax,%rdx
      9e:	48 8b 47 38          	mov    0x38(%rdi),%rax
      a2:	48 0f c8             	bswap  %rax
      a5:	48 89 c3             	mov    %rax,%rbx
      a8:	48 89 84 24 90 00 00 	mov    %rax,0x90(%rsp)
      af:	00 
      b0:	48 8b 47 40          	mov    0x40(%rdi),%rax
      b4:	48 0f c8             	bswap  %rax
      b7:	48 89 44 24 70       	mov    %rax,0x70(%rsp)
      bc:	48 8b 47 48          	mov    0x48(%rdi),%rax
      c0:	48 0f c8             	bswap  %rax
      c3:	48 89 44 24 20       	mov    %rax,0x20(%rsp)
      c8:	48 8b 47 50          	mov    0x50(%rdi),%rax
      cc:	48 0f c8             	bswap  %rax
      cf:	48 89 44 24 28       	mov    %rax,0x28(%rsp)
      d4:	48 8b 47 58          	mov    0x58(%rdi),%rax
      d8:	48 0f c8             	bswap  %rax
      db:	48 89 44 24 30       	mov    %rax,0x30(%rsp)
      e0:	48 8b 47 60          	mov    0x60(%rdi),%rax
      e4:	48 0f c8             	bswap  %rax
      e7:	48 89 44 24 38       	mov    %rax,0x38(%rsp)
      ec:	48 8b 47 68          	mov    0x68(%rdi),%rax
      f0:	48 0f c8             	bswap  %rax
      f3:	48 89 44 24 40       	mov    %rax,0x40(%rsp)
      f8:	48 8b 47 70          	mov    0x70(%rdi),%rax
      fc:	48 0f c8             	bswap  %rax
      ff:	48 89 44 24 48       	mov    %rax,0x48(%rsp)
     104:	48 8b 47 78          	mov    0x78(%rdi),%rax
     108:	48 0f c8             	bswap  %rax
     10b:	48 89 44 24 50       	mov    %rax,0x50(%rsp)
     110:	48 8b 87 80 00 00 00 	mov    0x80(%rdi),%rax
     117:	48 0f c8             	bswap  %rax
     11a:	48 89 44 24 68       	mov    %rax,0x68(%rsp)
     11f:	48 8b 87 88 00 00 00 	mov    0x88(%rdi),%rax
     126:	48 0f c8             	bswap  %rax
     129:	48 89 44 24 58       	mov    %rax,0x58(%rsp)
     12e:	48 8b 87 90 00 00 00 	mov    0x90(%rdi),%rax
     135:	4c 89 bc 24 b8 00 00 	mov    %r15,0xb8(%rsp)
     13c:	00 
     13d:	48 0f c8             	bswap  %rax
     140:	48 89 c5             	mov    %rax,%rbp
     143:	48 8b 87 98 00 00 00 	mov    0x98(%rdi),%rax
     14a:	4c 89 b4 24 c0 00 00 	mov    %r14,0xc0(%rsp)
     151:	00 
     152:	4c 89 ac 24 c8 00 00 	mov    %r13,0xc8(%rsp)
     159:	00 
     15a:	48 0f c8             	bswap  %rax
     15d:	49 89 c4             	mov    %rax,%r12
     160:	48 8b 87 a0 00 00 00 	mov    0xa0(%rdi),%rax
     167:	48 89 bc 24 a0 03 00 	mov    %rdi,0x3a0(%rsp)
     16e:	00 
     16f:	48 0f c8             	bswap  %rax
     172:	48 89 84 24 80 00 00 	mov    %rax,0x80(%rsp)
     179:	00 
     17a:	48 8b 87 a8 00 00 00 	mov    0xa8(%rdi),%rax
     181:	48 0f c8             	bswap  %rax
     184:	48 89 44 24 78       	mov    %rax,0x78(%rsp)
     189:	48 8b 87 b0 00 00 00 	mov    0xb0(%rdi),%rax
     190:	48 0f c8             	bswap  %rax
     193:	48 89 44 24 60       	mov    %rax,0x60(%rsp)
     198:	48 8b 87 b8 00 00 00 	mov    0xb8(%rdi),%rax
     19f:	48 0f c8             	bswap  %rax
     1a2:	48 89 84 24 88 00 00 	mov    %rax,0x88(%rsp)
     1a9:	00 
     1aa:	48 89 d8             	mov    %rbx,%rax
     1ad:	48 8b bc 24 88 00 00 	mov    0x88(%rsp),%rdi
     1b4:	00 
     1b5:	48 8d 9c 24 d0 00 00 	lea    0xd0(%rsp),%rbx
     1bc:	00 
     1bd:	49 89 cd             	mov    %rcx,%r13
     1c0:	4c 8b 74 24 70       	mov    0x70(%rsp),%r14
     1c5:	4c 03 33             	add    (%rbx),%r14
     1c8:	4d 89 c7             	mov    %r8,%r15
     1cb:	49 31 d5             	xor    %rdx,%r13
     1ce:	49 c1 cf 0e          	ror    $0xe,%r15
     1d2:	4d 21 c5             	and    %r8,%r13
     1d5:	49 31 d5             	xor    %rdx,%r13
     1d8:	48 03 54 24 20       	add    0x20(%rsp),%rdx
     1dd:	48 03 53 08          	add    0x8(%rbx),%rdx
     1e1:	4d 01 f5             	add    %r14,%r13
     1e4:	4d 89 c6             	mov    %r8,%r14
     1e7:	49 c1 ce 12          	ror    $0x12,%r14
     1eb:	4d 31 fe             	xor    %r15,%r14
     1ee:	4d 89 c7             	mov    %r8,%r15
     1f1:	49 c1 c7 17          	rol    $0x17,%r15
     1f5:	4d 31 fe             	xor    %r15,%r14
     1f8:	49 89 f7             	mov    %rsi,%r15
     1fb:	4d 01 f5             	add    %r14,%r13
     1fe:	49 c1 c7 19          	rol    $0x19,%r15
     202:	49 01 c5             	add    %rax,%r13
     205:	48 89 f0             	mov    %rsi,%rax
     208:	48 c1 c8 1c          	ror    $0x1c,%rax
     20c:	4d 01 e9             	add    %r13,%r9
     20f:	49 89 c6             	mov    %rax,%r14
     212:	48 89 f0             	mov    %rsi,%rax
     215:	48 c1 c0 1e          	rol    $0x1e,%rax
     219:	4c 31 f0             	xor    %r14,%rax
     21c:	4c 31 f8             	xor    %r15,%rax
     21f:	49 89 f7             	mov    %rsi,%r15
     222:	4d 09 d7             	or     %r10,%r15
     225:	4d 89 fe             	mov    %r15,%r14
     228:	49 89 f7             	mov    %rsi,%r15
     22b:	4d 21 d7             	and    %r10,%r15
     22e:	4d 21 de             	and    %r11,%r14
     231:	4d 09 fe             	or     %r15,%r14
     234:	4d 89 df             	mov    %r11,%r15
     237:	4c 01 f0             	add    %r14,%rax
     23a:	4c 01 e8             	add    %r13,%rax
     23d:	4d 89 c5             	mov    %r8,%r13
     240:	49 31 cd             	xor    %rcx,%r13
     243:	4d 21 cd             	and    %r9,%r13
     246:	49 31 cd             	xor    %rcx,%r13
     249:	4c 01 ea             	add    %r13,%rdx
     24c:	4d 89 cd             	mov    %r9,%r13
     24f:	49 c1 cd 0e          	ror    $0xe,%r13
     253:	4d 89 ee             	mov    %r13,%r14
     256:	4d 89 cd             	mov    %r9,%r13
     259:	49 c1 cd 12          	ror    $0x12,%r13
     25d:	4d 31 f5             	xor    %r14,%r13
     260:	4d 89 ce             	mov    %r9,%r14
     263:	49 21 c7             	and    %rax,%r15
     266:	48 03 4c 24 28       	add    0x28(%rsp),%rcx
     26b:	49 c1 c6 17          	rol    $0x17,%r14
     26f:	48 03 4b 10          	add    0x10(%rbx),%rcx
     273:	4d 31 f5             	xor    %r14,%r13
     276:	49 01 d5             	add    %rdx,%r13
     279:	48 89 c2             	mov    %rax,%rdx
     27c:	48 c1 ca 1c          	ror    $0x1c,%rdx
     280:	4d 01 ea             	add    %r13,%r10
     283:	49 89 d6             	mov    %rdx,%r14
     286:	48 89 c2             	mov    %rax,%rdx
     289:	48 c1 c2 1e          	rol    $0x1e,%rdx
     28d:	4c 31 f2             	xor    %r14,%rdx
     290:	49 89 c6             	mov    %rax,%r14
     293:	49 c1 c6 19          	rol    $0x19,%r14
     297:	4c 31 f2             	xor    %r14,%rdx
     29a:	4d 89 de             	mov    %r11,%r14
     29d:	49 09 c6             	or     %rax,%r14
     2a0:	49 21 f6             	and    %rsi,%r14
     2a3:	4d 09 fe             	or     %r15,%r14
     2a6:	4d 89 d7             	mov    %r10,%r15
     2a9:	4c 01 f2             	add    %r14,%rdx
     2ac:	49 c1 c7 17          	rol    $0x17,%r15
     2b0:	4c 01 ea             	add    %r13,%rdx
     2b3:	4d 89 c5             	mov    %r8,%r13
     2b6:	4d 31 cd             	xor    %r9,%r13
     2b9:	4d 21 d5             	and    %r10,%r13
     2bc:	4d 31 c5             	xor    %r8,%r13
     2bf:	4c 01 e9             	add    %r13,%rcx
     2c2:	4d 89 d5             	mov    %r10,%r13
     2c5:	49 c1 cd 0e          	ror    $0xe,%r13
     2c9:	4d 89 ee             	mov    %r13,%r14
     2cc:	4d 89 d5             	mov    %r10,%r13
     2cf:	49 c1 cd 12          	ror    $0x12,%r13
     2d3:	4d 31 f5             	xor    %r14,%r13
     2d6:	4d 31 fd             	xor    %r15,%r13
     2d9:	49 89 d7             	mov    %rdx,%r15
     2dc:	49 01 cd             	add    %rcx,%r13
     2df:	48 89 d1             	mov    %rdx,%rcx
     2e2:	48 c1 c9 1c          	ror    $0x1c,%rcx
     2e6:	4d 01 eb             	add    %r13,%r11
     2e9:	49 89 ce             	mov    %rcx,%r14
     2ec:	48 89 d1             	mov    %rdx,%rcx
     2ef:	48 c1 c1 1e          	rol    $0x1e,%rcx
     2f3:	4c 31 f1             	xor    %r14,%rcx
     2f6:	49 c1 c7 19          	rol    $0x19,%r15
     2fa:	4c 03 44 24 30       	add    0x30(%rsp),%r8
     2ff:	4c 03 43 18          	add    0x18(%rbx),%r8
     303:	4c 31 f9             	xor    %r15,%rcx
     306:	49 89 f7             	mov    %rsi,%r15
     309:	49 09 d7             	or     %rdx,%r15
     30c:	4d 89 fe             	mov    %r15,%r14
     30f:	49 89 f7             	mov    %rsi,%r15
     312:	49 21 d7             	and    %rdx,%r15
     315:	49 21 c6             	and    %rax,%r14
     318:	4d 09 fe             	or     %r15,%r14
     31b:	4d 89 df             	mov    %r11,%r15
     31e:	4c 01 f1             	add    %r14,%rcx
     321:	49 c1 c7 17          	rol    $0x17,%r15
     325:	4c 01 e9             	add    %r13,%rcx
     328:	4d 89 cd             	mov    %r9,%r13
     32b:	4d 31 d5             	xor    %r10,%r13
     32e:	4d 21 dd             	and    %r11,%r13
     331:	4d 31 cd             	xor    %r9,%r13
     334:	4d 01 e8             	add    %r13,%r8
     337:	4d 89 dd             	mov    %r11,%r13
     33a:	49 c1 cd 0e          	ror    $0xe,%r13
     33e:	4d 89 ee             	mov    %r13,%r14
     341:	4d 89 dd             	mov    %r11,%r13
     344:	49 c1 cd 12          	ror    $0x12,%r13
     348:	4d 31 f5             	xor    %r14,%r13
     34b:	4d 31 fd             	xor    %r15,%r13
     34e:	49 89 cf             	mov    %rcx,%r15
     351:	4d 01 c5             	add    %r8,%r13
     354:	49 89 c8             	mov    %rcx,%r8
     357:	49 c1 c7 19          	rol    $0x19,%r15
     35b:	49 c1 c8 1c          	ror    $0x1c,%r8
     35f:	4c 01 ee             	add    %r13,%rsi
     362:	4d 89 c6             	mov    %r8,%r14
     365:	49 89 c8             	mov    %rcx,%r8
     368:	49 c1 c0 1e          	rol    $0x1e,%r8
     36c:	4d 31 f0             	xor    %r14,%r8
     36f:	4d 31 f8             	xor    %r15,%r8
     372:	49 89 c7             	mov    %rax,%r15
     375:	49 09 cf             	or     %rcx,%r15
     378:	4d 89 fe             	mov    %r15,%r14
     37b:	49 89 c7             	mov    %rax,%r15
     37e:	49 21 cf             	and    %rcx,%r15
     381:	49 21 d6             	and    %rdx,%r14
     384:	4d 09 fe             	or     %r15,%r14
     387:	49 89 f7             	mov    %rsi,%r15
     38a:	4d 01 f0             	add    %r14,%r8
     38d:	4c 8b 74 24 38       	mov    0x38(%rsp),%r14
     392:	4d 01 e8             	add    %r13,%r8
     395:	4d 89 d5             	mov    %r10,%r13
     398:	4d 31 dd             	xor    %r11,%r13
     39b:	4c 03 73 20          	add    0x20(%rbx),%r14
     39f:	49 c1 c7 17          	rol    $0x17,%r15
     3a3:	49 21 f5             	and    %rsi,%r13
     3a6:	4d 01 ce             	add    %r9,%r14
     3a9:	4d 31 d5             	xor    %r10,%r13
     3ac:	4f 8d 4c 35 00       	lea    0x0(%r13,%r14,1),%r9
     3b1:	49 89 f5             	mov    %rsi,%r13
     3b4:	49 c1 cd 0e          	ror    $0xe,%r13
     3b8:	4d 89 ee             	mov    %r13,%r14
     3bb:	49 89 f5             	mov    %rsi,%r13
     3be:	49 c1 cd 12          	ror    $0x12,%r13
     3c2:	4d 31 f5             	xor    %r14,%r13
     3c5:	4d 31 fd             	xor    %r15,%r13
     3c8:	4d 89 c7             	mov    %r8,%r15
     3cb:	4d 01 cd             	add    %r9,%r13
     3ce:	49 c1 c7 19          	rol    $0x19,%r15
     3d2:	4e 8d 0c 28          	lea    (%rax,%r13,1),%r9
     3d6:	4c 89 c0             	mov    %r8,%rax
     3d9:	48 c1 c8 1c          	ror    $0x1c,%rax
     3dd:	49 89 c6             	mov    %rax,%r14
     3e0:	4c 89 c0             	mov    %r8,%rax
     3e3:	48 c1 c0 1e          	rol    $0x1e,%rax
     3e7:	4c 31 f0             	xor    %r14,%rax
     3ea:	4c 31 f8             	xor    %r15,%rax
     3ed:	49 89 d7             	mov    %rdx,%r15
     3f0:	4d 09 c7             	or     %r8,%r15
     3f3:	4d 89 fe             	mov    %r15,%r14
     3f6:	49 89 d7             	mov    %rdx,%r15
     3f9:	4d 21 c7             	and    %r8,%r15
     3fc:	49 21 ce             	and    %rcx,%r14
     3ff:	4d 09 fe             	or     %r15,%r14
     402:	4c 8b 7c 24 40       	mov    0x40(%rsp),%r15
     407:	4c 03 7b 28          	add    0x28(%rbx),%r15
     40b:	4c 01 f0             	add    %r14,%rax
     40e:	4f 8d 34 17          	lea    (%r15,%r10,1),%r14
     412:	4d 89 cf             	mov    %r9,%r15
     415:	4c 01 e8             	add    %r13,%rax
     418:	4d 89 dd             	mov    %r11,%r13
     41b:	49 c1 c7 17          	rol    $0x17,%r15
     41f:	49 31 f5             	xor    %rsi,%r13
     422:	4d 21 cd             	and    %r9,%r13
     425:	4d 31 dd             	xor    %r11,%r13
     428:	4f 8d 54 35 00       	lea    0x0(%r13,%r14,1),%r10
     42d:	4d 89 cd             	mov    %r9,%r13
     430:	49 c1 cd 0e          	ror    $0xe,%r13
     434:	4d 89 ee             	mov    %r13,%r14
     437:	4d 89 cd             	mov    %r9,%r13
     43a:	49 c1 cd 12          	ror    $0x12,%r13
     43e:	4d 31 f5             	xor    %r14,%r13
     441:	4d 31 fd             	xor    %r15,%r13
     444:	49 89 c7             	mov    %rax,%r15
     447:	4d 01 d5             	add    %r10,%r13
     44a:	4e 8d 14 2a          	lea    (%rdx,%r13,1),%r10
     44e:	48 89 c2             	mov    %rax,%rdx
     451:	48 c1 ca 1c          	ror    $0x1c,%rdx
     455:	49 c1 c7 19          	rol    $0x19,%r15
     459:	49 89 d6             	mov    %rdx,%r14
     45c:	48 89 c2             	mov    %rax,%rdx
     45f:	48 c1 c2 1e          	rol    $0x1e,%rdx
     463:	4c 31 f2             	xor    %r14,%rdx
     466:	4c 31 fa             	xor    %r15,%rdx
     469:	49 89 cf             	mov    %rcx,%r15
     46c:	49 09 c7             	or     %rax,%r15
     46f:	4d 89 fe             	mov    %r15,%r14
     472:	49 89 cf             	mov    %rcx,%r15
     475:	49 21 c7             	and    %rax,%r15
     478:	4d 21 c6             	and    %r8,%r14
     47b:	4d 09 fe             	or     %r15,%r14
     47e:	4d 89 d7             	mov    %r10,%r15
     481:	4c 01 f2             	add    %r14,%rdx
     484:	4c 8b 74 24 48       	mov    0x48(%rsp),%r14
     489:	4c 03 73 30          	add    0x30(%rbx),%r14
     48d:	49 c1 c7 17          	rol    $0x17,%r15
     491:	4c 01 ea             	add    %r13,%rdx
     494:	49 89 f5             	mov    %rsi,%r13
     497:	4d 01 de             	add    %r11,%r14
     49a:	4d 31 cd             	xor    %r9,%r13
     49d:	4d 21 d5             	and    %r10,%r13
     4a0:	49 31 f5             	xor    %rsi,%r13
     4a3:	4f 8d 5c 35 00       	lea    0x0(%r13,%r14,1),%r11
     4a8:	4d 89 d5             	mov    %r10,%r13
     4ab:	49 c1 cd 0e          	ror    $0xe,%r13
     4af:	4d 89 ee             	mov    %r13,%r14
     4b2:	4d 89 d5             	mov    %r10,%r13
     4b5:	49 c1 cd 12          	ror    $0x12,%r13
     4b9:	4d 31 f5             	xor    %r14,%r13
     4bc:	4d 31 fd             	xor    %r15,%r13
     4bf:	49 89 d7             	mov    %rdx,%r15
     4c2:	4d 01 dd             	add    %r11,%r13
     4c5:	49 c1 c7 19          	rol    $0x19,%r15
     4c9:	4e 8d 1c 29          	lea    (%rcx,%r13,1),%r11
     4cd:	48 89 d1             	mov    %rdx,%rcx
     4d0:	48 c1 c9 1c          	ror    $0x1c,%rcx
     4d4:	49 89 ce             	mov    %rcx,%r14
     4d7:	48 89 d1             	mov    %rdx,%rcx
     4da:	48 c1 c1 1e          	rol    $0x1e,%rcx
     4de:	4c 31 f1             	xor    %r14,%rcx
     4e1:	4c 31 f9             	xor    %r15,%rcx
     4e4:	4d 89 c7             	mov    %r8,%r15
     4e7:	49 09 d7             	or     %rdx,%r15
     4ea:	4d 89 fe             	mov    %r15,%r14
     4ed:	4d 89 c7             	mov    %r8,%r15
     4f0:	49 21 d7             	and    %rdx,%r15
     4f3:	49 21 c6             	and    %rax,%r14
     4f6:	4d 09 fe             	or     %r15,%r14
     4f9:	4c 8b 7c 24 50       	mov    0x50(%rsp),%r15
     4fe:	4c 01 f1             	add    %r14,%rcx
     501:	4c 01 e9             	add    %r13,%rcx
     504:	4d 89 cd             	mov    %r9,%r13
     507:	4c 03 7b 38          	add    0x38(%rbx),%r15
     50b:	4d 31 d5             	xor    %r10,%r13
     50e:	4d 8d 34 37          	lea    (%r15,%rsi,1),%r14
     512:	4d 89 df             	mov    %r11,%r15
     515:	4d 21 dd             	and    %r11,%r13
     518:	49 c1 c7 17          	rol    $0x17,%r15
     51c:	4d 31 cd             	xor    %r9,%r13
     51f:	4b 8d 74 35 00       	lea    0x0(%r13,%r14,1),%rsi
     524:	4d 89 dd             	mov    %r11,%r13
     527:	49 c1 cd 0e          	ror    $0xe,%r13
     52b:	4d 89 ee             	mov    %r13,%r14
     52e:	4d 89 dd             	mov    %r11,%r13
     531:	49 c1 cd 12          	ror    $0x12,%r13
     535:	4d 31 f5             	xor    %r14,%r13
     538:	4d 31 fd             	xor    %r15,%r13
     53b:	49 89 cf             	mov    %rcx,%r15
     53e:	49 01 f5             	add    %rsi,%r13
     541:	49 c1 c7 19          	rol    $0x19,%r15
     545:	4b 8d 34 28          	lea    (%r8,%r13,1),%rsi
     549:	49 89 c8             	mov    %rcx,%r8
     54c:	49 c1 c8 1c          	ror    $0x1c,%r8
     550:	4d 89 c6             	mov    %r8,%r14
     553:	49 89 c8             	mov    %rcx,%r8
     556:	49 c1 c0 1e          	rol    $0x1e,%r8
     55a:	4d 31 f0             	xor    %r14,%r8
     55d:	4d 31 f8             	xor    %r15,%r8
     560:	49 89 c7             	mov    %rax,%r15
     563:	49 09 cf             	or     %rcx,%r15
     566:	4d 89 fe             	mov    %r15,%r14
     569:	49 89 c7             	mov    %rax,%r15
     56c:	49 21 cf             	and    %rcx,%r15
     56f:	49 21 d6             	and    %rdx,%r14
     572:	4d 09 fe             	or     %r15,%r14
     575:	4c 8b 7c 24 68       	mov    0x68(%rsp),%r15
     57a:	4c 03 7b 40          	add    0x40(%rbx),%r15
     57e:	4d 01 f0             	add    %r14,%r8
     581:	4f 8d 34 0f          	lea    (%r15,%r9,1),%r14
     585:	49 89 f7             	mov    %rsi,%r15
     588:	4d 01 e8             	add    %r13,%r8
     58b:	4d 89 d5             	mov    %r10,%r13
     58e:	49 c1 c7 17          	rol    $0x17,%r15
     592:	4d 31 dd             	xor    %r11,%r13
     595:	49 21 f5             	and    %rsi,%r13
     598:	4d 31 d5             	xor    %r10,%r13
     59b:	4f 8d 4c 35 00       	lea    0x0(%r13,%r14,1),%r9
     5a0:	49 89 f5             	mov    %rsi,%r13
     5a3:	49 c1 cd 0e          	ror    $0xe,%r13
     5a7:	4d 89 ee             	mov    %r13,%r14
     5aa:	49 89 f5             	mov    %rsi,%r13
     5ad:	49 c1 cd 12          	ror    $0x12,%r13
     5b1:	4d 31 f5             	xor    %r14,%r13
     5b4:	4d 31 fd             	xor    %r15,%r13
     5b7:	4d 89 c7             	mov    %r8,%r15
     5ba:	4d 01 cd             	add    %r9,%r13
     5bd:	4e 8d 0c 28          	lea    (%rax,%r13,1),%r9
     5c1:	4c 89 c0             	mov    %r8,%rax
     5c4:	48 c1 c8 1c          	ror    $0x1c,%rax
     5c8:	49 c1 c7 19          	rol    $0x19,%r15
     5cc:	49 89 c6             	mov    %rax,%r14
     5cf:	4c 89 c0             	mov    %r8,%rax
     5d2:	48 c1 c0 1e          	rol    $0x1e,%rax
     5d6:	4c 31 f0             	xor    %r14,%rax
     5d9:	4c 31 f8             	xor    %r15,%rax
     5dc:	49 89 d7             	mov    %rdx,%r15
     5df:	4d 09 c7             	or     %r8,%r15
     5e2:	4d 89 fe             	mov    %r15,%r14
     5e5:	49 89 d7             	mov    %rdx,%r15
     5e8:	4d 21 c7             	and    %r8,%r15
     5eb:	49 21 ce             	and    %rcx,%r14
     5ee:	4d 09 fe             	or     %r15,%r14
     5f1:	4d 89 cf             	mov    %r9,%r15
     5f4:	4c 01 f0             	add    %r14,%rax
     5f7:	4c 8b 74 24 58       	mov    0x58(%rsp),%r14
     5fc:	4c 03 73 48          	add    0x48(%rbx),%r14
     600:	49 c1 c7 17          	rol    $0x17,%r15
     604:	4c 01 e8             	add    %r13,%rax
     607:	4d 89 dd             	mov    %r11,%r13
     60a:	4d 01 d6             	add    %r10,%r14
     60d:	49 31 f5             	xor    %rsi,%r13
     610:	4d 21 cd             	and    %r9,%r13
     613:	4d 31 dd             	xor    %r11,%r13
     616:	4f 8d 54 35 00       	lea    0x0(%r13,%r14,1),%r10
     61b:	4d 89 cd             	mov    %r9,%r13
     61e:	49 c1 cd 0e          	ror    $0xe,%r13
     622:	4d 89 ee             	mov    %r13,%r14
     625:	4d 89 cd             	mov    %r9,%r13
     628:	49 c1 cd 12          	ror    $0x12,%r13
     62c:	4d 31 f5             	xor    %r14,%r13
     62f:	4d 31 fd             	xor    %r15,%r13
     632:	49 89 c7             	mov    %rax,%r15
     635:	4d 01 d5             	add    %r10,%r13
     638:	49 c1 c7 19          	rol    $0x19,%r15
     63c:	4e 8d 14 2a          	lea    (%rdx,%r13,1),%r10
     640:	48 89 c2             	mov    %rax,%rdx
     643:	48 c1 ca 1c          	ror    $0x1c,%rdx
     647:	49 89 d6             	mov    %rdx,%r14
     64a:	48 89 c2             	mov    %rax,%rdx
     64d:	48 c1 c2 1e          	rol    $0x1e,%rdx
     651:	4c 31 f2             	xor    %r14,%rdx
     654:	4c 31 fa             	xor    %r15,%rdx
     657:	49 89 cf             	mov    %rcx,%r15
     65a:	49 09 c7             	or     %rax,%r15
     65d:	4d 89 fe             	mov    %r15,%r14
     660:	49 89 cf             	mov    %rcx,%r15
     663:	49 21 c7             	and    %rax,%r15
     666:	4d 21 c6             	and    %r8,%r14
     669:	4d 09 fe             	or     %r15,%r14
     66c:	4c 8b 7b 50          	mov    0x50(%rbx),%r15
     670:	4c 01 f2             	add    %r14,%rdx
     673:	4c 01 ea             	add    %r13,%rdx
     676:	49 89 f5             	mov    %rsi,%r13
     679:	49 01 ef             	add    %rbp,%r15
     67c:	4d 31 cd             	xor    %r9,%r13
     67f:	4f 8d 34 1f          	lea    (%r15,%r11,1),%r14
     683:	4d 89 d7             	mov    %r10,%r15
     686:	4d 21 d5             	and    %r10,%r13
     689:	49 c1 c7 17          	rol    $0x17,%r15
     68d:	49 31 f5             	xor    %rsi,%r13
     690:	4f 8d 5c 35 00       	lea    0x0(%r13,%r14,1),%r11
     695:	4d 89 d5             	mov    %r10,%r13
     698:	49 c1 cd 0e          	ror    $0xe,%r13
     69c:	4d 89 ee             	mov    %r13,%r14
     69f:	4d 89 d5             	mov    %r10,%r13
     6a2:	49 c1 cd 12          	ror    $0x12,%r13
     6a6:	4d 31 f5             	xor    %r14,%r13
     6a9:	4d 31 fd             	xor    %r15,%r13
     6ac:	49 89 d7             	mov    %rdx,%r15
     6af:	4d 01 dd             	add    %r11,%r13
     6b2:	49 c1 c7 19          	rol    $0x19,%r15
     6b6:	4e 8d 1c 29          	lea    (%rcx,%r13,1),%r11
     6ba:	48 89 d1             	mov    %rdx,%rcx
     6bd:	48 c1 c9 1c          	ror    $0x1c,%rcx
     6c1:	49 89 ce             	mov    %rcx,%r14
     6c4:	48 89 d1             	mov    %rdx,%rcx
     6c7:	48 c1 c1 1e          	rol    $0x1e,%rcx
     6cb:	4c 31 f1             	xor    %r14,%rcx
     6ce:	4c 31 f9             	xor    %r15,%rcx
     6d1:	4d 89 c7             	mov    %r8,%r15
     6d4:	49 09 d7             	or     %rdx,%r15
     6d7:	4d 89 fe             	mov    %r15,%r14
     6da:	4d 89 c7             	mov    %r8,%r15
     6dd:	49 21 d7             	and    %rdx,%r15
     6e0:	49 21 c6             	and    %rax,%r14
     6e3:	4d 09 fe             	or     %r15,%r14
     6e6:	4c 8b 7b 58          	mov    0x58(%rbx),%r15
     6ea:	4c 01 f1             	add    %r14,%rcx
     6ed:	4c 01 e9             	add    %r13,%rcx
     6f0:	4d 89 cd             	mov    %r9,%r13
     6f3:	4d 01 e7             	add    %r12,%r15
     6f6:	4d 31 d5             	xor    %r10,%r13
     6f9:	4d 8d 34 37          	lea    (%r15,%rsi,1),%r14
     6fd:	4d 89 df             	mov    %r11,%r15
     700:	4d 21 dd             	and    %r11,%r13
     703:	49 c1 c7 17          	rol    $0x17,%r15
     707:	4d 31 cd             	xor    %r9,%r13
     70a:	4b 8d 74 35 00       	lea    0x0(%r13,%r14,1),%rsi
     70f:	4d 89 dd             	mov    %r11,%r13
     712:	49 c1 cd 0e          	ror    $0xe,%r13
     716:	4d 89 ee             	mov    %r13,%r14
     719:	4d 89 dd             	mov    %r11,%r13
     71c:	49 c1 cd 12          	ror    $0x12,%r13
     720:	4d 31 f5             	xor    %r14,%r13
     723:	4d 31 fd             	xor    %r15,%r13
     726:	49 89 cf             	mov    %rcx,%r15
     729:	49 01 f5             	add    %rsi,%r13
     72c:	4b 8d 34 28          	lea    (%r8,%r13,1),%rsi
     730:	49 89 c8             	mov    %rcx,%r8
     733:	49 c1 c8 1c          	ror    $0x1c,%r8
     737:	49 c1 c7 19          	rol    $0x19,%r15
     73b:	4d 89 c6             	mov    %r8,%r14
     73e:	49 89 c8             	mov    %rcx,%r8
     741:	49 c1 c0 1e          	rol    $0x1e,%r8
     745:	4d 31 f0             	xor    %r14,%r8
     748:	4d 31 f8             	xor    %r15,%r8
     74b:	49 89 c7             	mov    %rax,%r15
     74e:	49 09 cf             	or     %rcx,%r15
     751:	4d 89 fe             	mov    %r15,%r14
     754:	49 89 c7             	mov    %rax,%r15
     757:	49 21 cf             	and    %rcx,%r15
     75a:	49 21 d6             	and    %rdx,%r14
     75d:	4d 09 fe             	or     %r15,%r14
     760:	4c 8b bc 24 80 00 00 	mov    0x80(%rsp),%r15
     767:	00 
     768:	4c 03 7b 60          	add    0x60(%rbx),%r15
     76c:	4d 01 f0             	add    %r14,%r8
     76f:	4f 8d 34 0f          	lea    (%r15,%r9,1),%r14
     773:	49 89 f7             	mov    %rsi,%r15
     776:	4d 01 e8             	add    %r13,%r8
     779:	4d 89 d5             	mov    %r10,%r13
     77c:	49 c1 c7 17          	rol    $0x17,%r15
     780:	4d 31 dd             	xor    %r11,%r13
     783:	49 21 f5             	and    %rsi,%r13
     786:	4d 31 d5             	xor    %r10,%r13
     789:	4f 8d 4c 35 00       	lea    0x0(%r13,%r14,1),%r9
     78e:	49 89 f5             	mov    %rsi,%r13
     791:	49 c1 cd 0e          	ror    $0xe,%r13
     795:	4d 89 ee             	mov    %r13,%r14
     798:	49 89 f5             	mov    %rsi,%r13
     79b:	49 c1 cd 12          	ror    $0x12,%r13
     79f:	4d 31 f5             	xor    %r14,%r13
     7a2:	4d 31 fd             	xor    %r15,%r13
     7a5:	4d 89 c7             	mov    %r8,%r15
     7a8:	4d 01 cd             	add    %r9,%r13
     7ab:	4d 89 c1             	mov    %r8,%r9
     7ae:	49 c1 c7 19          	rol    $0x19,%r15
     7b2:	49 c1 c9 1c          	ror    $0x1c,%r9
     7b6:	4c 01 e8             	add    %r13,%rax
     7b9:	4d 89 ce             	mov    %r9,%r14
     7bc:	4d 89 c1             	mov    %r8,%r9
     7bf:	49 c1 c1 1e          	rol    $0x1e,%r9
     7c3:	4d 31 f1             	xor    %r14,%r9
     7c6:	4d 31 f9             	xor    %r15,%r9
     7c9:	49 89 d7             	mov    %rdx,%r15
     7cc:	4d 09 c7             	or     %r8,%r15
     7cf:	4d 89 fe             	mov    %r15,%r14
     7d2:	49 89 d7             	mov    %rdx,%r15
     7d5:	4d 21 c7             	and    %r8,%r15
     7d8:	49 21 ce             	and    %rcx,%r14
     7db:	4d 09 fe             	or     %r15,%r14
     7de:	49 89 c7             	mov    %rax,%r15
     7e1:	4d 01 f1             	add    %r14,%r9
     7e4:	4c 8b 74 24 78       	mov    0x78(%rsp),%r14
     7e9:	4d 01 e9             	add    %r13,%r9
     7ec:	4d 89 dd             	mov    %r11,%r13
     7ef:	4c 03 73 68          	add    0x68(%rbx),%r14
     7f3:	49 c1 c7 17          	rol    $0x17,%r15
     7f7:	49 31 f5             	xor    %rsi,%r13
     7fa:	4d 01 d6             	add    %r10,%r14
     7fd:	49 21 c5             	and    %rax,%r13
     800:	4d 31 dd             	xor    %r11,%r13
     803:	4f 8d 54 35 00       	lea    0x0(%r13,%r14,1),%r10
     808:	49 89 c5             	mov    %rax,%r13
     80b:	49 c1 cd 0e          	ror    $0xe,%r13
     80f:	4d 89 ee             	mov    %r13,%r14
     812:	49 89 c5             	mov    %rax,%r13
     815:	49 c1 cd 12          	ror    $0x12,%r13
     819:	4d 31 f5             	xor    %r14,%r13
     81c:	4d 31 fd             	xor    %r15,%r13
     81f:	4d 89 cf             	mov    %r9,%r15
     822:	4d 01 d5             	add    %r10,%r13
     825:	4d 89 ca             	mov    %r9,%r10
     828:	49 c1 c7 19          	rol    $0x19,%r15
     82c:	49 c1 ca 1c          	ror    $0x1c,%r10
     830:	4c 01 ea             	add    %r13,%rdx
     833:	4d 89 d6             	mov    %r10,%r14
     836:	4d 89 ca             	mov    %r9,%r10
     839:	49 c1 c2 1e          	rol    $0x1e,%r10
     83d:	4d 31 f2             	xor    %r14,%r10
     840:	4d 31 fa             	xor    %r15,%r10
     843:	49 89 cf             	mov    %rcx,%r15
     846:	4d 09 cf             	or     %r9,%r15
     849:	4d 89 fe             	mov    %r15,%r14
     84c:	49 89 cf             	mov    %rcx,%r15
     84f:	4d 21 c6             	and    %r8,%r14
     852:	4d 21 cf             	and    %r9,%r15
     855:	4d 09 fe             	or     %r15,%r14
     858:	49 89 d7             	mov    %rdx,%r15
     85b:	4d 01 f2             	add    %r14,%r10
     85e:	4c 8b 74 24 60       	mov    0x60(%rsp),%r14
     863:	4c 03 73 70          	add    0x70(%rbx),%r14
     867:	4d 01 ea             	add    %r13,%r10
     86a:	49 89 f5             	mov    %rsi,%r13
     86d:	4d 01 de             	add    %r11,%r14
     870:	49 31 c5             	xor    %rax,%r13
     873:	49 21 d5             	and    %rdx,%r13
     876:	49 31 f5             	xor    %rsi,%r13
     879:	4f 8d 5c 35 00       	lea    0x0(%r13,%r14,1),%r11
     87e:	49 89 d5             	mov    %rdx,%r13
     881:	49 c1 cd 0e          	ror    $0xe,%r13
     885:	4d 89 ee             	mov    %r13,%r14
     888:	49 89 d5             	mov    %rdx,%r13
     88b:	49 c1 cd 12          	ror    $0x12,%r13
     88f:	4d 31 f5             	xor    %r14,%r13
     892:	49 c1 c7 17          	rol    $0x17,%r15
     896:	4d 31 fd             	xor    %r15,%r13
     899:	4d 89 d7             	mov    %r10,%r15
     89c:	4d 01 dd             	add    %r11,%r13
     89f:	4d 89 d3             	mov    %r10,%r11
     8a2:	49 c1 c7 19          	rol    $0x19,%r15
     8a6:	49 c1 cb 1c          	ror    $0x1c,%r11
     8aa:	4c 01 e9             	add    %r13,%rcx
     8ad:	4d 89 de             	mov    %r11,%r14
     8b0:	4d 89 d3             	mov    %r10,%r11
     8b3:	49 c1 c3 1e          	rol    $0x1e,%r11
     8b7:	4d 31 f3             	xor    %r14,%r11
     8ba:	4d 31 fb             	xor    %r15,%r11
     8bd:	4d 89 c7             	mov    %r8,%r15
     8c0:	4d 09 d7             	or     %r10,%r15
     8c3:	4d 89 fe             	mov    %r15,%r14
     8c6:	4d 89 c7             	mov    %r8,%r15
     8c9:	4d 21 d7             	and    %r10,%r15
     8cc:	4d 21 ce             	and    %r9,%r14
     8cf:	4d 09 fe             	or     %r15,%r14
     8d2:	4c 8b 7b 78          	mov    0x78(%rbx),%r15
     8d6:	4d 01 f3             	add    %r14,%r11
     8d9:	4d 01 eb             	add    %r13,%r11
     8dc:	49 89 c5             	mov    %rax,%r13
     8df:	49 01 ff             	add    %rdi,%r15
     8e2:	49 31 d5             	xor    %rdx,%r13
     8e5:	4d 8d 34 37          	lea    (%r15,%rsi,1),%r14
     8e9:	49 89 cf             	mov    %rcx,%r15
     8ec:	49 21 cd             	and    %rcx,%r13
     8ef:	49 c1 c7 17          	rol    $0x17,%r15
     8f3:	49 31 c5             	xor    %rax,%r13
     8f6:	4b 8d 74 35 00       	lea    0x0(%r13,%r14,1),%rsi
     8fb:	49 89 cd             	mov    %rcx,%r13
     8fe:	49 c1 cd 0e          	ror    $0xe,%r13
     902:	4d 89 ee             	mov    %r13,%r14
     905:	49 89 cd             	mov    %rcx,%r13
     908:	49 c1 cd 12          	ror    $0x12,%r13
     90c:	4d 31 f5             	xor    %r14,%r13
     90f:	4d 31 fd             	xor    %r15,%r13
     912:	4d 89 df             	mov    %r11,%r15
     915:	49 01 f5             	add    %rsi,%r13
     918:	4c 89 de             	mov    %r11,%rsi
     91b:	49 c1 c7 19          	rol    $0x19,%r15
     91f:	48 c1 ce 1c          	ror    $0x1c,%rsi
     923:	4d 01 e8             	add    %r13,%r8
     926:	49 89 f6             	mov    %rsi,%r14
     929:	4c 89 de             	mov    %r11,%rsi
     92c:	48 c1 c6 1e          	rol    $0x1e,%rsi
     930:	4c 31 f6             	xor    %r14,%rsi
     933:	4c 31 fe             	xor    %r15,%rsi
     936:	4d 89 cf             	mov    %r9,%r15
     939:	4d 09 df             	or     %r11,%r15
     93c:	4d 89 fe             	mov    %r15,%r14
     93f:	4d 89 cf             	mov    %r9,%r15
     942:	4d 21 d6             	and    %r10,%r14
     945:	4d 21 df             	and    %r11,%r15
     948:	4d 09 fe             	or     %r15,%r14
     94b:	4c 01 f6             	add    %r14,%rsi
     94e:	4c 01 ee             	add    %r13,%rsi
     951:	4c 8d ac 24 d0 02 00 	lea    0x2d0(%rsp),%r13
     958:	00 
     959:	4c 39 eb             	cmp    %r13,%rbx
     95c:	0f 84 16 05 00 00    	je     e78 <sha2_512_compress+0xe78>
     962:	4c 8b 6c 24 20       	mov    0x20(%rsp),%r13
     967:	4c 8b 74 24 20       	mov    0x20(%rsp),%r14
     96c:	48 83 eb 80          	sub    $0xffffffffffffff80,%rbx
     970:	49 c1 cd 08          	ror    $0x8,%r13
     974:	49 d1 ce             	ror    $1,%r14
     977:	4d 31 ee             	xor    %r13,%r14
     97a:	4c 8b 6c 24 20       	mov    0x20(%rsp),%r13
     97f:	49 c1 ed 07          	shr    $0x7,%r13
     983:	4d 31 f5             	xor    %r14,%r13
     986:	4c 8b 74 24 70       	mov    0x70(%rsp),%r14
     98b:	4c 03 74 24 58       	add    0x58(%rsp),%r14
     990:	4d 01 f5             	add    %r14,%r13
     993:	4c 8b 74 24 60       	mov    0x60(%rsp),%r14
     998:	4d 89 f7             	mov    %r14,%r15
     99b:	49 c1 ce 13          	ror    $0x13,%r14
     99f:	49 c1 c7 03          	rol    $0x3,%r15
     9a3:	4d 31 fe             	xor    %r15,%r14
     9a6:	4c 8b 7c 24 60       	mov    0x60(%rsp),%r15
     9ab:	49 c1 ef 06          	shr    $0x6,%r15
     9af:	4d 31 fe             	xor    %r15,%r14
     9b2:	4d 01 f5             	add    %r14,%r13
     9b5:	4c 8b 74 24 28       	mov    0x28(%rsp),%r14
     9ba:	4c 89 6c 24 70       	mov    %r13,0x70(%rsp)
     9bf:	4c 8b 6c 24 28       	mov    0x28(%rsp),%r13
     9c4:	49 d1 ce             	ror    $1,%r14
     9c7:	49 c1 cd 08          	ror    $0x8,%r13
     9cb:	4d 31 ee             	xor    %r13,%r14
     9ce:	4c 8b 6c 24 28       	mov    0x28(%rsp),%r13
     9d3:	49 c1 ed 07          	shr    $0x7,%r13
     9d7:	4d 31 f5             	xor    %r14,%r13
     9da:	4c 8b 74 24 20       	mov    0x20(%rsp),%r14
     9df:	49 01 ee             	add    %rbp,%r14
     9e2:	4d 01 f5             	add    %r14,%r13
     9e5:	49 89 fe             	mov    %rdi,%r14
     9e8:	49 c1 c6 03          	rol    $0x3,%r14
     9ec:	4d 89 f7             	mov    %r14,%r15
     9ef:	49 89 fe             	mov    %rdi,%r14
     9f2:	49 c1 ce 13          	ror    $0x13,%r14
     9f6:	4d 31 fe             	xor    %r15,%r14
     9f9:	49 89 ff             	mov    %rdi,%r15
     9fc:	49 c1 ef 06          	shr    $0x6,%r15
     a00:	4d 31 fe             	xor    %r15,%r14
     a03:	4d 01 f5             	add    %r14,%r13
     a06:	4c 8b 74 24 30       	mov    0x30(%rsp),%r14
     a0b:	4c 89 6c 24 20       	mov    %r13,0x20(%rsp)
     a10:	4c 8b 6c 24 30       	mov    0x30(%rsp),%r13
     a15:	49 d1 ce             	ror    $1,%r14
     a18:	49 c1 cd 08          	ror    $0x8,%r13
     a1c:	4d 31 ee             	xor    %r13,%r14
     a1f:	4c 8b 6c 24 30       	mov    0x30(%rsp),%r13
     a24:	49 c1 ed 07          	shr    $0x7,%r13
     a28:	4d 31 f5             	xor    %r14,%r13
     a2b:	4c 8b 74 24 28       	mov    0x28(%rsp),%r14
     a30:	4d 01 e6             	add    %r12,%r14
     a33:	4d 01 f5             	add    %r14,%r13
     a36:	4c 8b 74 24 70       	mov    0x70(%rsp),%r14
     a3b:	4d 89 f7             	mov    %r14,%r15
     a3e:	49 c1 ce 13          	ror    $0x13,%r14
     a42:	49 c1 c7 03          	rol    $0x3,%r15
     a46:	4d 31 fe             	xor    %r15,%r14
     a49:	4c 8b 7c 24 70       	mov    0x70(%rsp),%r15
     a4e:	49 c1 ef 06          	shr    $0x6,%r15
     a52:	4d 31 fe             	xor    %r15,%r14
     a55:	4c 8b 7c 24 30       	mov    0x30(%rsp),%r15
     a5a:	4c 03 bc 24 80 00 00 	add    0x80(%rsp),%r15
     a61:	00 
     a62:	4d 01 f5             	add    %r14,%r13
     a65:	4c 8b 74 24 38       	mov    0x38(%rsp),%r14
     a6a:	4c 89 6c 24 28       	mov    %r13,0x28(%rsp)
     a6f:	4c 8b 6c 24 38       	mov    0x38(%rsp),%r13
     a74:	49 d1 ce             	ror    $1,%r14
     a77:	49 c1 cd 08          	ror    $0x8,%r13
     a7b:	4d 31 ee             	xor    %r13,%r14
     a7e:	4c 8b 6c 24 38       	mov    0x38(%rsp),%r13
     a83:	49 c1 ed 07          	shr    $0x7,%r13
     a87:	4d 31 f5             	xor    %r14,%r13
     a8a:	4c 8b 74 24 20       	mov    0x20(%rsp),%r14
     a8f:	4d 01 fd             	add    %r15,%r13
     a92:	4d 89 f7             	mov    %r14,%r15
     a95:	49 c1 ce 13          	ror    $0x13,%r14
     a99:	49 c1 c7 03          	rol    $0x3,%r15
     a9d:	4d 31 fe             	xor    %r15,%r14
     aa0:	4c 8b 7c 24 20       	mov    0x20(%rsp),%r15
     aa5:	49 c1 ef 06          	shr    $0x6,%r15
     aa9:	4d 31 fe             	xor    %r15,%r14
     aac:	4d 01 f5             	add    %r14,%r13
     aaf:	4c 8b 74 24 40       	mov    0x40(%rsp),%r14
     ab4:	4c 89 6c 24 30       	mov    %r13,0x30(%rsp)
     ab9:	4c 8b 6c 24 40       	mov    0x40(%rsp),%r13
     abe:	49 d1 ce             	ror    $1,%r14
     ac1:	49 c1 cd 08          	ror    $0x8,%r13
     ac5:	4d 31 ee             	xor    %r13,%r14
     ac8:	4c 8b 6c 24 40       	mov    0x40(%rsp),%r13
     acd:	49 c1 ed 07          	shr    $0x7,%r13
     ad1:	4d 31 f5             	xor    %r14,%r13
     ad4:	4c 8b 74 24 38       	mov    0x38(%rsp),%r14
     ad9:	4c 03 74 24 78       	add    0x78(%rsp),%r14
     ade:	4d 01 f5             	add    %r14,%r13
     ae1:	4c 8b 74 24 28       	mov    0x28(%rsp),%r14
     ae6:	4d 89 f7             	mov    %r14,%r15
     ae9:	49 c1 ce 13          	ror    $0x13,%r14
     aed:	49 c1 c7 03          	rol    $0x3,%r15
     af1:	4d 31 fe             	xor    %r15,%r14
     af4:	4c 8b 7c 24 28       	mov    0x28(%rsp),%r15
     af9:	49 c1 ef 06          	shr    $0x6,%r15
     afd:	4d 31 fe             	xor    %r15,%r14
     b00:	4d 01 f5             	add    %r14,%r13
     b03:	4c 8b 74 24 48       	mov    0x48(%rsp),%r14
     b08:	4c 89 6c 24 38       	mov    %r13,0x38(%rsp)
     b0d:	4c 8b 6c 24 48       	mov    0x48(%rsp),%r13
     b12:	49 d1 ce             	ror    $1,%r14
     b15:	49 c1 cd 08          	ror    $0x8,%r13
     b19:	4d 31 ee             	xor    %r13,%r14
     b1c:	4c 8b 6c 24 48       	mov    0x48(%rsp),%r13
     b21:	49 c1 ed 07          	shr    $0x7,%r13
     b25:	4d 31 f5             	xor    %r14,%r13
     b28:	4c 8b 74 24 40       	mov    0x40(%rsp),%r14
     b2d:	4c 03 74 24 60       	add    0x60(%rsp),%r14
     b32:	4d 01 f5             	add    %r14,%r13
     b35:	4c 8b 74 24 30       	mov    0x30(%rsp),%r14
     b3a:	4d 89 f7             	mov    %r14,%r15
     b3d:	49 c1 ce 13          	ror    $0x13,%r14
     b41:	49 c1 c7 03          	rol    $0x3,%r15
     b45:	4d 31 fe             	xor    %r15,%r14
     b48:	4c 8b 7c 24 30       	mov    0x30(%rsp),%r15
     b4d:	49 c1 ef 06          	shr    $0x6,%r15
     b51:	4d 31 fe             	xor    %r15,%r14
     b54:	4d 01 f5             	add    %r14,%r13
     b57:	4c 8b 74 24 50       	mov    0x50(%rsp),%r14
     b5c:	4c 89 6c 24 40       	mov    %r13,0x40(%rsp)
     b61:	4c 8b 6c 24 50       	mov    0x50(%rsp),%r13
     b66:	49 d1 ce             	ror    $1,%r14
     b69:	49 c1 cd 08          	ror    $0x8,%r13
     b6d:	4d 31 ee             	xor    %r13,%r14
     b70:	4c 8b 6c 24 50       	mov    0x50(%rsp),%r13
     b75:	49 c1 ed 07          	shr    $0x7,%r13
     b79:	4d 31 f5             	xor    %r14,%r13
     b7c:	4c 8b 74 24 48       	mov    0x48(%rsp),%r14
     b81:	49 01 fe             	add    %rdi,%r14
     b84:	4d 01 f5             	add    %r14,%r13
     b87:	4c 8b 74 24 38       	mov    0x38(%rsp),%r14
     b8c:	4d 89 f7             	mov    %r14,%r15
     b8f:	49 c1 ce 13          	ror    $0x13,%r14
     b93:	49 c1 c7 03          	rol    $0x3,%r15
     b97:	4d 31 fe             	xor    %r15,%r14
     b9a:	4c 8b 7c 24 38       	mov    0x38(%rsp),%r15
     b9f:	49 c1 ef 06          	shr    $0x6,%r15
     ba3:	4d 31 fe             	xor    %r15,%r14
     ba6:	4d 01 f5             	add    %r14,%r13
     ba9:	4c 8b 74 24 68       	mov    0x68(%rsp),%r14
     bae:	4c 89 6c 24 48       	mov    %r13,0x48(%rsp)
     bb3:	4c 8b 6c 24 68       	mov    0x68(%rsp),%r13
     bb8:	49 c1 ce 08          	ror    $0x8,%r14
     bbc:	49 d1 cd             	ror    $1,%r13
     bbf:	4d 31 f5             	xor    %r14,%r13
     bc2:	4c 8b 74 24 68       	mov    0x68(%rsp),%r14
     bc7:	49 c1 ee 07          	shr    $0x7,%r14
     bcb:	4d 31 f5             	xor    %r14,%r13
     bce:	4c 8b 74 24 40       	mov    0x40(%rsp),%r14
     bd3:	4c 03 6c 24 50       	add    0x50(%rsp),%r13
     bd8:	4c 03 6c 24 70       	add    0x70(%rsp),%r13
     bdd:	4d 89 f7             	mov    %r14,%r15
     be0:	49 c1 ce 13          	ror    $0x13,%r14
     be4:	49 c1 c7 03          	rol    $0x3,%r15
     be8:	4d 31 fe             	xor    %r15,%r14
     beb:	4c 8b 7c 24 40       	mov    0x40(%rsp),%r15
     bf0:	49 c1 ef 06          	shr    $0x6,%r15
     bf4:	4d 31 fe             	xor    %r15,%r14
     bf7:	4d 01 f5             	add    %r14,%r13
     bfa:	4c 8b 74 24 58       	mov    0x58(%rsp),%r14
     bff:	4c 89 6c 24 50       	mov    %r13,0x50(%rsp)
     c04:	4c 8b 6c 24 58       	mov    0x58(%rsp),%r13
     c09:	49 c1 ce 08          	ror    $0x8,%r14
     c0d:	49 d1 cd             	ror    $1,%r13
     c10:	4d 31 f5             	xor    %r14,%r13
     c13:	4c 8b 74 24 58       	mov    0x58(%rsp),%r14
     c18:	49 c1 ee 07          	shr    $0x7,%r14
     c1c:	4d 31 f5             	xor    %r14,%r13
     c1f:	4c 03 6c 24 68       	add    0x68(%rsp),%r13
     c24:	4c 03 6c 24 20       	add    0x20(%rsp),%r13
     c29:	4c 8b 74 24 48       	mov    0x48(%rsp),%r14
     c2e:	4d 89 f7             	mov    %r14,%r15
     c31:	49 c1 ce 13          	ror    $0x13,%r14
     c35:	49 c1 c7 03          	rol    $0x3,%r15
     c39:	4d 31 fe             	xor    %r15,%r14
     c3c:	4c 8b 7c 24 48       	mov    0x48(%rsp),%r15
     c41:	49 c1 ef 06          	shr    $0x6,%r15
     c45:	4d 31 fe             	xor    %r15,%r14
     c48:	4d 01 f5             	add    %r14,%r13
     c4b:	4c 89 6c 24 68       	mov    %r13,0x68(%rsp)
     c50:	49 89 ed             	mov    %rbp,%r13
     c53:	49 c1 cd 08          	ror    $0x8,%r13
     c57:	4d 89 ee             	mov    %r13,%r14
     c5a:	49 89 ed             	mov    %rbp,%r13
     c5d:	49 d1 cd             	ror    $1,%r13
     c60:	4d 31 f5             	xor    %r14,%r13
     c63:	49 89 ee             	mov    %rbp,%r14
     c66:	49 c1 ee 07          	shr    $0x7,%r14
     c6a:	4d 31 f5             	xor    %r14,%r13
     c6d:	4c 8b 74 24 50       	mov    0x50(%rsp),%r14
     c72:	4c 03 6c 24 58       	add    0x58(%rsp),%r13
     c77:	4c 03 6c 24 28       	add    0x28(%rsp),%r13
     c7c:	4d 89 f7             	mov    %r14,%r15
     c7f:	49 c1 ce 13          	ror    $0x13,%r14
     c83:	49 c1 c7 03          	rol    $0x3,%r15
     c87:	4d 31 fe             	xor    %r15,%r14
     c8a:	4c 8b 7c 24 50       	mov    0x50(%rsp),%r15
     c8f:	49 c1 ef 06          	shr    $0x6,%r15
     c93:	4d 31 fe             	xor    %r15,%r14
     c96:	4c 8b bc 24 80 00 00 	mov    0x80(%rsp),%r15
     c9d:	00 
     c9e:	4d 01 f5             	add    %r14,%r13
     ca1:	4c 89 6c 24 58       	mov    %r13,0x58(%rsp)
     ca6:	4d 89 e5             	mov    %r12,%r13
     ca9:	49 c1 cd 08          	ror    $0x8,%r13
     cad:	4d 89 ee             	mov    %r13,%r14
     cb0:	4d 89 e5             	mov    %r12,%r13
     cb3:	49 d1 cd             	ror    $1,%r13
     cb6:	4d 31 f5             	xor    %r14,%r13
     cb9:	4d 89 e6             	mov    %r12,%r14
     cbc:	49 c1 ee 07          	shr    $0x7,%r14
     cc0:	4d 31 f5             	xor    %r14,%r13
     cc3:	4c 8b 74 24 68       	mov    0x68(%rsp),%r14
     cc8:	49 01 ed             	add    %rbp,%r13
     ccb:	48 8b 6c 24 30       	mov    0x30(%rsp),%rbp
     cd0:	49 c1 c6 03          	rol    $0x3,%r14
     cd4:	4c 01 ed             	add    %r13,%rbp
     cd7:	4c 8b 6c 24 68       	mov    0x68(%rsp),%r13
     cdc:	49 c1 cd 13          	ror    $0x13,%r13
     ce0:	4d 31 f5             	xor    %r14,%r13
     ce3:	4c 8b 74 24 68       	mov    0x68(%rsp),%r14
     ce8:	49 c1 ee 06          	shr    $0x6,%r14
     cec:	4d 31 f5             	xor    %r14,%r13
     cef:	4d 89 fe             	mov    %r15,%r14
     cf2:	4c 01 ed             	add    %r13,%rbp
     cf5:	4d 89 fd             	mov    %r15,%r13
     cf8:	49 c1 ce 08          	ror    $0x8,%r14
     cfc:	49 d1 cd             	ror    $1,%r13
     cff:	4d 31 f5             	xor    %r14,%r13
     d02:	4d 89 fe             	mov    %r15,%r14
     d05:	49 c1 ee 07          	shr    $0x7,%r14
     d09:	4d 31 f5             	xor    %r14,%r13
     d0c:	4d 01 e5             	add    %r12,%r13
     d0f:	4c 8b 64 24 38       	mov    0x38(%rsp),%r12
     d14:	4d 01 ec             	add    %r13,%r12
     d17:	4c 8b 6c 24 58       	mov    0x58(%rsp),%r13
     d1c:	4d 89 ee             	mov    %r13,%r14
     d1f:	49 c1 cd 13          	ror    $0x13,%r13
     d23:	49 c1 c6 03          	rol    $0x3,%r14
     d27:	4d 31 f5             	xor    %r14,%r13
     d2a:	4c 8b 74 24 58       	mov    0x58(%rsp),%r14
     d2f:	49 c1 ee 06          	shr    $0x6,%r14
     d33:	4d 31 f5             	xor    %r14,%r13
     d36:	4d 01 ec             	add    %r13,%r12
     d39:	4c 8b 6c 24 78       	mov    0x78(%rsp),%r13
     d3e:	4d 89 ee             	mov    %r13,%r14
     d41:	49 d1 cd             	ror    $1,%r13
     d44:	49 c1 ce 08          	ror    $0x8,%r14
     d48:	4d 31 f5             	xor    %r14,%r13
     d4b:	4c 8b 74 24 78       	mov    0x78(%rsp),%r14
     d50:	49 c1 ee 07          	shr    $0x7,%r14
     d54:	4d 31 f5             	xor    %r14,%r13
     d57:	49 89 ee             	mov    %rbp,%r14
     d5a:	4d 01 fd             	add    %r15,%r13
     d5d:	49 89 ef             	mov    %rbp,%r15
     d60:	49 c1 ce 13          	ror    $0x13,%r14
     d64:	4c 03 6c 24 40       	add    0x40(%rsp),%r13
     d69:	49 c1 c7 03          	rol    $0x3,%r15
     d6d:	4d 31 fe             	xor    %r15,%r14
     d70:	49 89 ef             	mov    %rbp,%r15
     d73:	49 c1 ef 06          	shr    $0x6,%r15
     d77:	4d 31 fe             	xor    %r15,%r14
     d7a:	4d 89 e7             	mov    %r12,%r15
     d7d:	4d 01 f5             	add    %r14,%r13
     d80:	4c 8b 74 24 60       	mov    0x60(%rsp),%r14
     d85:	49 c1 c7 03          	rol    $0x3,%r15
     d89:	4c 89 ac 24 80 00 00 	mov    %r13,0x80(%rsp)
     d90:	00 
     d91:	4c 8b 6c 24 60       	mov    0x60(%rsp),%r13
     d96:	49 c1 ce 08          	ror    $0x8,%r14
     d9a:	49 d1 cd             	ror    $1,%r13
     d9d:	4d 31 f5             	xor    %r14,%r13
     da0:	4c 8b 74 24 60       	mov    0x60(%rsp),%r14
     da5:	49 c1 ee 07          	shr    $0x7,%r14
     da9:	4d 31 f5             	xor    %r14,%r13
     dac:	4d 89 e6             	mov    %r12,%r14
     daf:	4c 03 6c 24 78       	add    0x78(%rsp),%r13
     db4:	4c 03 6c 24 48       	add    0x48(%rsp),%r13
     db9:	49 c1 ce 13          	ror    $0x13,%r14
     dbd:	4d 31 fe             	xor    %r15,%r14
     dc0:	4d 89 e7             	mov    %r12,%r15
     dc3:	49 c1 ef 06          	shr    $0x6,%r15
     dc7:	4d 31 fe             	xor    %r15,%r14
     dca:	4d 01 f5             	add    %r14,%r13
     dcd:	4c 89 6c 24 78       	mov    %r13,0x78(%rsp)
     dd2:	49 89 fd             	mov    %rdi,%r13
     dd5:	49 c1 cd 08          	ror    $0x8,%r13
     dd9:	4d 89 ee             	mov    %r13,%r14
     ddc:	49 89 fd             	mov    %rdi,%r13
     ddf:	49 d1 cd             	ror    $1,%r13
     de2:	4d 31 f5             	xor    %r14,%r13
     de5:	49 89 fe             	mov    %rdi,%r14
     de8:	49 c1 ee 07          	shr    $0x7,%r14
     dec:	4d 31 f5             	xor    %r14,%r13
     def:	4c 8b b4 24 80 00 00 	mov    0x80(%rsp),%r14
     df6:	00 
     df7:	4c 03 6c 24 60       	add    0x60(%rsp),%r13
     dfc:	4c 03 6c 24 50       	add    0x50(%rsp),%r13
     e01:	4d 89 f7             	mov    %r14,%r15
     e04:	49 c1 ce 13          	ror    $0x13,%r14
     e08:	49 c1 c7 03          	rol    $0x3,%r15
     e0c:	4d 31 fe             	xor    %r15,%r14
     e0f:	4c 8b bc 24 80 00 00 	mov    0x80(%rsp),%r15
     e16:	00 
     e17:	49 c1 ef 06          	shr    $0x6,%r15
     e1b:	4d 31 fe             	xor    %r15,%r14
     e1e:	4c 8b 7c 24 70       	mov    0x70(%rsp),%r15
     e23:	4d 01 f5             	add    %r14,%r13
     e26:	4c 89 6c 24 60       	mov    %r13,0x60(%rsp)
     e2b:	4d 89 fe             	mov    %r15,%r14
     e2e:	4d 89 fd             	mov    %r15,%r13
     e31:	49 c1 ef 07          	shr    $0x7,%r15
     e35:	49 c1 ce 08          	ror    $0x8,%r14
     e39:	49 d1 cd             	ror    $1,%r13
     e3c:	4d 31 f5             	xor    %r14,%r13
     e3f:	4d 31 fd             	xor    %r15,%r13
     e42:	4c 8b 7c 24 68       	mov    0x68(%rsp),%r15
     e47:	49 01 fd             	add    %rdi,%r13
     e4a:	4b 8d 7c 3d 00       	lea    0x0(%r13,%r15,1),%rdi
     e4f:	4c 8b 7c 24 78       	mov    0x78(%rsp),%r15
     e54:	4d 89 fe             	mov    %r15,%r14
     e57:	4d 89 fd             	mov    %r15,%r13
     e5a:	49 c1 ef 06          	shr    $0x6,%r15
     e5e:	49 c1 c6 03          	rol    $0x3,%r14
     e62:	49 c1 cd 13          	ror    $0x13,%r13
     e66:	4d 31 f5             	xor    %r14,%r13
     e69:	4d 31 fd             	xor    %r15,%r13
     e6c:	4c 01 ef             	add    %r13,%rdi
     e6f:	e9 49 f3 ff ff       	jmp    1bd <sha2_512_compress+0x1bd>
     e74:	0f 1f 40 00          	nopl   0x0(%rax)
     e78:	48 8b bc 24 a0 03 00 	mov    0x3a0(%rsp),%rdi
     e7f:	00 
     e80:	48 03 b4 24 c8 00 00 	add    0xc8(%rsp),%rsi
     e87:	00 
     e88:	4c 03 94 24 b8 00 00 	add    0xb8(%rsp),%r10
     e8f:	00 
     e90:	4c 03 9c 24 c0 00 00 	add    0xc0(%rsp),%r11
     e97:	00 
     e98:	48 0f ce             	bswap  %rsi
     e9b:	4c 03 8c 24 b0 00 00 	add    0xb0(%rsp),%r9
     ea2:	00 
     ea3:	4c 03 84 24 a8 00 00 	add    0xa8(%rsp),%r8
     eaa:	00 
     eab:	49 0f cb             	bswap  %r11
     eae:	49 0f ca             	bswap  %r10
     eb1:	48 03 8c 24 a0 00 00 	add    0xa0(%rsp),%rcx
     eb8:	00 
     eb9:	49 0f c9             	bswap  %r9
     ebc:	49 0f c8             	bswap  %r8
     ebf:	48 89 37             	mov    %rsi,(%rdi)
     ec2:	48 03 94 24 98 00 00 	add    0x98(%rsp),%rdx
     ec9:	00 
     eca:	48 03 84 24 90 00 00 	add    0x90(%rsp),%rax
     ed1:	00 
     ed2:	48 0f c9             	bswap  %rcx
     ed5:	4c 89 5f 08          	mov    %r11,0x8(%rdi)
     ed9:	48 0f ca             	bswap  %rdx
     edc:	48 0f c8             	bswap  %rax
     edf:	4c 89 57 10          	mov    %r10,0x10(%rdi)
     ee3:	4c 89 4f 18          	mov    %r9,0x18(%rdi)
     ee7:	4c 89 47 20          	mov    %r8,0x20(%rdi)
     eeb:	48 89 4f 28          	mov    %rcx,0x28(%rdi)
     eef:	48 89 57 30          	mov    %rdx,0x30(%rdi)
     ef3:	48 89 47 38          	mov    %rax,0x38(%rdi)
     ef7:	48 81 c4 58 03 00 00 	add    $0x358,%rsp
     efe:	5b                   	pop    %rbx
     eff:	5e                   	pop    %rsi
     f00:	5f                   	pop    %rdi
     f01:	5d                   	pop    %rbp
     f02:	41 5c                	pop    %r12
     f04:	41 5d                	pop    %r13
     f06:	41 5e                	pop    %r14
     f08:	41 5f                	pop    %r15
     f0a:	c3                   	ret
     f0b:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)

0000000000000f10 <sha2_512_init>:
     f10:	48 83 ec 48          	sub    $0x48,%rsp
     f14:	66 0f 6f 05 00 00 00 	movdqa 0x0(%rip),%xmm0        # f1c <sha2_512_init+0xc>
     f1b:	00 
			f18: IMAGE_REL_AMD64_REL32	.rdata
     f1c:	0f 11 01             	movups %xmm0,(%rcx)
     f1f:	66 0f 6f 05 10 00 00 	movdqa 0x10(%rip),%xmm0        # f37 <sha2_512_init+0x27>
     f26:	00 
			f23: IMAGE_REL_AMD64_REL32	.rdata
     f27:	0f 11 41 10          	movups %xmm0,0x10(%rcx)
     f2b:	66 0f 6f 05 20 00 00 	movdqa 0x20(%rip),%xmm0        # f53 <sha2_512_init+0x43>
     f32:	00 
			f2f: IMAGE_REL_AMD64_REL32	.rdata
     f33:	0f 11 41 20          	movups %xmm0,0x20(%rcx)
     f37:	66 0f 6f 05 30 00 00 	movdqa 0x30(%rip),%xmm0        # f6f <sha2_384_init+0xf>
     f3e:	00 
			f3b: IMAGE_REL_AMD64_REL32	.rdata
     f3f:	0f 11 41 30          	movups %xmm0,0x30(%rcx)
     f43:	66 0f ef c0          	pxor   %xmm0,%xmm0
     f47:	0f 11 81 00 01 00 00 	movups %xmm0,0x100(%rcx)
     f4e:	48 83 c4 48          	add    $0x48,%rsp
     f52:	c3                   	ret
     f53:	66 90                	xchg   %ax,%ax
     f55:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     f5c:	00 00 00 00 

0000000000000f60 <sha2_384_init>:
     f60:	48 83 ec 48          	sub    $0x48,%rsp
     f64:	66 0f 6f 05 40 00 00 	movdqa 0x40(%rip),%xmm0        # fac <sha2_384_init+0x4c>
     f6b:	00 
			f68: IMAGE_REL_AMD64_REL32	.rdata
     f6c:	0f 11 01             	movups %xmm0,(%rcx)
     f6f:	66 0f 6f 05 50 00 00 	movdqa 0x50(%rip),%xmm0        # fc7 <sha2_512_224_init+0x17>
     f76:	00 
			f73: IMAGE_REL_AMD64_REL32	.rdata
     f77:	0f 11 41 10          	movups %xmm0,0x10(%rcx)
     f7b:	66 0f 6f 05 60 00 00 	movdqa 0x60(%rip),%xmm0        # fe3 <sha2_512_224_init+0x33>
     f82:	00 
			f7f: IMAGE_REL_AMD64_REL32	.rdata
     f83:	0f 11 41 20          	movups %xmm0,0x20(%rcx)
     f87:	66 0f 6f 05 70 00 00 	movdqa 0x70(%rip),%xmm0        # fff <sha2_512_224_init+0x4f>
     f8e:	00 
			f8b: IMAGE_REL_AMD64_REL32	.rdata
     f8f:	0f 11 41 30          	movups %xmm0,0x30(%rcx)
     f93:	66 0f ef c0          	pxor   %xmm0,%xmm0
     f97:	0f 11 81 00 01 00 00 	movups %xmm0,0x100(%rcx)
     f9e:	48 83 c4 48          	add    $0x48,%rsp
     fa2:	c3                   	ret
     fa3:	66 90                	xchg   %ax,%ax
     fa5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     fac:	00 00 00 00 

0000000000000fb0 <sha2_512_224_init>:
     fb0:	48 83 ec 48          	sub    $0x48,%rsp
     fb4:	66 0f 6f 05 80 00 00 	movdqa 0x80(%rip),%xmm0        # 103c <sha2_512_256_init+0x3c>
     fbb:	00 
			fb8: IMAGE_REL_AMD64_REL32	.rdata
     fbc:	0f 11 01             	movups %xmm0,(%rcx)
     fbf:	66 0f 6f 05 90 00 00 	movdqa 0x90(%rip),%xmm0        # 1057 <sha2_512_copy+0x7>
     fc6:	00 
			fc3: IMAGE_REL_AMD64_REL32	.rdata
     fc7:	0f 11 41 10          	movups %xmm0,0x10(%rcx)
     fcb:	66 0f 6f 05 a0 00 00 	movdqa 0xa0(%rip),%xmm0        # 1073 <sha2_512_update+0x3>
     fd2:	00 
			fcf: IMAGE_REL_AMD64_REL32	.rdata
     fd3:	0f 11 41 20          	movups %xmm0,0x20(%rcx)
     fd7:	66 0f 6f 05 b0 00 00 	movdqa 0xb0(%rip),%xmm0        # 108f <sha2_512_update+0x1f>
     fde:	00 
			fdb: IMAGE_REL_AMD64_REL32	.rdata
     fdf:	0f 11 41 30          	movups %xmm0,0x30(%rcx)
     fe3:	66 0f ef c0          	pxor   %xmm0,%xmm0
     fe7:	0f 11 81 00 01 00 00 	movups %xmm0,0x100(%rcx)
     fee:	48 83 c4 48          	add    $0x48,%rsp
     ff2:	c3                   	ret
     ff3:	66 90                	xchg   %ax,%ax
     ff5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     ffc:	00 00 00 00 

0000000000001000 <sha2_512_256_init>:
    1000:	48 83 ec 48          	sub    $0x48,%rsp
    1004:	66 0f 6f 05 c0 00 00 	movdqa 0xc0(%rip),%xmm0        # 10cc <sha2_512_update+0x5c>
    100b:	00 
			1008: IMAGE_REL_AMD64_REL32	.rdata
    100c:	0f 11 01             	movups %xmm0,(%rcx)
    100f:	66 0f 6f 05 d0 00 00 	movdqa 0xd0(%rip),%xmm0        # 10e7 <sha2_512_update+0x77>
    1016:	00 
			1013: IMAGE_REL_AMD64_REL32	.rdata
    1017:	0f 11 41 10          	movups %xmm0,0x10(%rcx)
    101b:	66 0f 6f 05 e0 00 00 	movdqa 0xe0(%rip),%xmm0        # 1103 <sha2_512_update+0x93>
    1022:	00 
			101f: IMAGE_REL_AMD64_REL32	.rdata
    1023:	0f 11 41 20          	movups %xmm0,0x20(%rcx)
    1027:	66 0f 6f 05 f0 00 00 	movdqa 0xf0(%rip),%xmm0        # 111f <sha2_512_update+0xaf>
    102e:	00 
			102b: IMAGE_REL_AMD64_REL32	.rdata
    102f:	0f 11 41 30          	movups %xmm0,0x30(%rcx)
    1033:	66 0f ef c0          	pxor   %xmm0,%xmm0
    1037:	0f 11 81 00 01 00 00 	movups %xmm0,0x100(%rcx)
    103e:	48 83 c4 48          	add    $0x48,%rsp
    1042:	c3                   	ret
    1043:	66 90                	xchg   %ax,%ax
    1045:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
    104c:	00 00 00 00 

0000000000001050 <sha2_512_copy>:
    1050:	f3 0f 6f 82 00 01 00 	movdqu 0x100(%rdx),%xmm0
    1057:	00 
    1058:	66 49 0f 7e c0       	movq   %xmm0,%r8
    105d:	49 83 c0 40          	add    $0x40,%r8
    1061:	0f 11 81 00 01 00 00 	movups %xmm0,0x100(%rcx)
    1068:	e9 00 00 00 00       	jmp    106d <sha2_512_copy+0x1d>
			1069: IMAGE_REL_AMD64_REL32	memcpy
    106d:	0f 1f 00             	nopl   (%rax)

0000000000001070 <sha2_512_update>:
    1070:	41 56                	push   %r14
    1072:	41 54                	push   %r12
    1074:	55                   	push   %rbp
    1075:	57                   	push   %rdi
    1076:	56                   	push   %rsi
    1077:	53                   	push   %rbx
    1078:	48 83 ec 28          	sub    $0x28,%rsp
    107c:	48 89 ce             	mov    %rcx,%rsi
    107f:	49 89 d4             	mov    %rdx,%r12
    1082:	4c 89 c7             	mov    %r8,%rdi
    1085:	4d 85 c0             	test   %r8,%r8
    1088:	0f 84 59 01 00 00    	je     11e7 <sha2_512_update+0x177>
    108e:	48 8b a9 00 01 00 00 	mov    0x100(%rcx),%rbp
    1095:	bb 80 00 00 00       	mov    $0x80,%ebx
    109a:	4c 01 81 08 01 00 00 	add    %r8,0x108(%rcx)
    10a1:	48 29 eb             	sub    %rbp,%rbx
    10a4:	49 39 d8             	cmp    %rbx,%r8
    10a7:	0f 82 d3 01 00 00    	jb     1280 <sha2_512_update+0x210>
    10ad:	48 85 ed             	test   %rbp,%rbp
    10b0:	0f 85 92 01 00 00    	jne    1248 <sha2_512_update+0x1d8>
    10b6:	48 83 ff 7f          	cmp    $0x7f,%rdi
    10ba:	0f 86 96 00 00 00    	jbe    1156 <sha2_512_update+0xe6>
    10c0:	48 89 fd             	mov    %rdi,%rbp
    10c3:	4c 89 e3             	mov    %r12,%rbx
    10c6:	48 c1 ed 07          	shr    $0x7,%rbp
    10ca:	4c 8d 75 ff          	lea    -0x1(%rbp),%r14
    10ce:	48 c1 e5 07          	shl    $0x7,%rbp
    10d2:	4c 01 e5             	add    %r12,%rbp
    10d5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
    10dc:	00 00 00 00 
    10e0:	f3 0f 6f 03          	movdqu (%rbx),%xmm0
    10e4:	48 89 f1             	mov    %rsi,%rcx
    10e7:	48 83 eb 80          	sub    $0xffffffffffffff80,%rbx
    10eb:	0f 11 46 40          	movups %xmm0,0x40(%rsi)
    10ef:	f3 0f 6f 43 90       	movdqu -0x70(%rbx),%xmm0
    10f4:	0f 11 46 50          	movups %xmm0,0x50(%rsi)
    10f8:	f3 0f 6f 43 a0       	movdqu -0x60(%rbx),%xmm0
    10fd:	0f 11 46 60          	movups %xmm0,0x60(%rsi)
    1101:	f3 0f 6f 43 b0       	movdqu -0x50(%rbx),%xmm0
    1106:	0f 11 46 70          	movups %xmm0,0x70(%rsi)
    110a:	f3 0f 6f 43 c0       	movdqu -0x40(%rbx),%xmm0
    110f:	0f 11 86 80 00 00 00 	movups %xmm0,0x80(%rsi)
    1116:	f3 0f 6f 43 d0       	movdqu -0x30(%rbx),%xmm0
    111b:	0f 11 86 90 00 00 00 	movups %xmm0,0x90(%rsi)
    1122:	f3 0f 6f 43 e0       	movdqu -0x20(%rbx),%xmm0
    1127:	0f 11 86 a0 00 00 00 	movups %xmm0,0xa0(%rsi)
    112e:	f3 0f 6f 43 f0       	movdqu -0x10(%rbx),%xmm0
    1133:	0f 11 86 b0 00 00 00 	movups %xmm0,0xb0(%rsi)
    113a:	e8 c1 ee ff ff       	call   0 <sha2_512_compress>
    113f:	48 39 eb             	cmp    %rbp,%rbx
    1142:	75 9c                	jne    10e0 <sha2_512_update+0x70>
    1144:	4c 89 f0             	mov    %r14,%rax
    1147:	83 e7 7f             	and    $0x7f,%edi
    114a:	48 c1 e0 07          	shl    $0x7,%rax
    114e:	4d 8d a4 04 80 00 00 	lea    0x80(%r12,%rax,1),%r12
    1155:	00 
    1156:	89 f8                	mov    %edi,%eax
    1158:	83 ff 40             	cmp    $0x40,%edi
    115b:	0f 82 97 00 00 00    	jb     11f8 <sha2_512_update+0x188>
    1161:	89 f8                	mov    %edi,%eax
    1163:	48 8d 54 06 40       	lea    0x40(%rsi,%rax,1),%rdx
    1168:	4c 01 e0             	add    %r12,%rax
    116b:	f3 0f 6f 40 c0       	movdqu -0x40(%rax),%xmm0
    1170:	0f 11 42 c0          	movups %xmm0,-0x40(%rdx)
    1174:	f3 0f 6f 40 d0       	movdqu -0x30(%rax),%xmm0
    1179:	0f 11 42 d0          	movups %xmm0,-0x30(%rdx)
    117d:	f3 0f 6f 40 e0       	movdqu -0x20(%rax),%xmm0
    1182:	0f 11 42 e0          	movups %xmm0,-0x20(%rdx)
    1186:	f3 0f 6f 40 f0       	movdqu -0x10(%rax),%xmm0
    118b:	8d 47 ff             	lea    -0x1(%rdi),%eax
    118e:	0f 11 42 f0          	movups %xmm0,-0x10(%rdx)
    1192:	83 f8 40             	cmp    $0x40,%eax
    1195:	72 49                	jb     11e0 <sha2_512_update+0x170>
    1197:	83 e0 c0             	and    $0xffffffc0,%eax
    119a:	31 c9                	xor    %ecx,%ecx
    119c:	89 ca                	mov    %ecx,%edx
    119e:	83 c1 40             	add    $0x40,%ecx
    11a1:	f3 41 0f 6f 1c 14    	movdqu (%r12,%rdx,1),%xmm3
    11a7:	f3 41 0f 6f 54 14 10 	movdqu 0x10(%r12,%rdx,1),%xmm2
    11ae:	f3 41 0f 6f 4c 14 20 	movdqu 0x20(%r12,%rdx,1),%xmm1
    11b5:	f3 41 0f 6f 44 14 30 	movdqu 0x30(%r12,%rdx,1),%xmm0
    11bc:	0f 11 5c 16 40       	movups %xmm3,0x40(%rsi,%rdx,1)
    11c1:	0f 11 54 16 50       	movups %xmm2,0x50(%rsi,%rdx,1)
    11c6:	0f 11 4c 16 60       	movups %xmm1,0x60(%rsi,%rdx,1)
    11cb:	0f 11 44 16 70       	movups %xmm0,0x70(%rsi,%rdx,1)
    11d0:	39 c1                	cmp    %eax,%ecx
    11d2:	72 c8                	jb     119c <sha2_512_update+0x12c>
    11d4:	90                   	nop
    11d5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
    11dc:	00 00 00 00 
    11e0:	48 89 be 00 01 00 00 	mov    %rdi,0x100(%rsi)
    11e7:	48 83 c4 28          	add    $0x28,%rsp
    11eb:	5b                   	pop    %rbx
    11ec:	5e                   	pop    %rsi
    11ed:	5f                   	pop    %rdi
    11ee:	5d                   	pop    %rbp
    11ef:	41 5c                	pop    %r12
    11f1:	41 5e                	pop    %r14
    11f3:	c3                   	ret
    11f4:	0f 1f 40 00          	nopl   0x0(%rax)
    11f8:	40 f6 c7 20          	test   $0x20,%dil
    11fc:	0f 85 b3 00 00 00    	jne    12b5 <sha2_512_update+0x245>
    1202:	40 f6 c7 10          	test   $0x10,%dil
    1206:	0f 85 df 00 00 00    	jne    12eb <sha2_512_update+0x27b>
    120c:	40 f6 c7 08          	test   $0x8,%dil
    1210:	0f 85 88 00 00 00    	jne    129e <sha2_512_update+0x22e>
    1216:	40 f6 c7 04          	test   $0x4,%dil
    121a:	0f 85 e6 00 00 00    	jne    1306 <sha2_512_update+0x296>
    1220:	85 ff                	test   %edi,%edi
    1222:	74 bc                	je     11e0 <sha2_512_update+0x170>
    1224:	41 0f b6 04 24       	movzbl (%r12),%eax
    1229:	88 46 40             	mov    %al,0x40(%rsi)
    122c:	40 f6 c7 02          	test   $0x2,%dil
    1230:	74 ae                	je     11e0 <sha2_512_update+0x170>
    1232:	89 f8                	mov    %edi,%eax
    1234:	41 0f b7 54 04 fe    	movzwl -0x2(%r12,%rax,1),%edx
    123a:	66 89 54 06 3e       	mov    %dx,0x3e(%rsi,%rax,1)
    123f:	eb 9f                	jmp    11e0 <sha2_512_update+0x170>
    1241:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
    1248:	48 8d 4c 29 40       	lea    0x40(%rcx,%rbp,1),%rcx
    124d:	49 89 d8             	mov    %rbx,%r8
    1250:	48 8d 7c 3d 80       	lea    -0x80(%rbp,%rdi,1),%rdi
    1255:	49 01 dc             	add    %rbx,%r12
    1258:	e8 00 00 00 00       	call   125d <sha2_512_update+0x1ed>
			1259: IMAGE_REL_AMD64_REL32	memcpy
    125d:	48 89 f1             	mov    %rsi,%rcx
    1260:	e8 9b ed ff ff       	call   0 <sha2_512_compress>
    1265:	48 c7 86 00 01 00 00 	movq   $0x0,0x100(%rsi)
    126c:	00 00 00 00 
    1270:	48 83 ff 7f          	cmp    $0x7f,%rdi
    1274:	0f 87 46 fe ff ff    	ja     10c0 <sha2_512_update+0x50>
    127a:	e9 d7 fe ff ff       	jmp    1156 <sha2_512_update+0xe6>
    127f:	90                   	nop
    1280:	48 8d 4c 29 40       	lea    0x40(%rcx,%rbp,1),%rcx
    1285:	e8 00 00 00 00       	call   128a <sha2_512_update+0x21a>
			1286: IMAGE_REL_AMD64_REL32	memcpy
    128a:	48 01 be 00 01 00 00 	add    %rdi,0x100(%rsi)
    1291:	48 83 c4 28          	add    $0x28,%rsp
    1295:	5b                   	pop    %rbx
    1296:	5e                   	pop    %rsi
    1297:	5f                   	pop    %rdi
    1298:	5d                   	pop    %rbp
    1299:	41 5c                	pop    %r12
    129b:	41 5e                	pop    %r14
    129d:	c3                   	ret
    129e:	49 8b 14 24          	mov    (%r12),%rdx
    12a2:	48 89 56 40          	mov    %rdx,0x40(%rsi)
    12a6:	49 8b 54 04 f8       	mov    -0x8(%r12,%rax,1),%rdx
    12ab:	48 89 54 06 38       	mov    %rdx,0x38(%rsi,%rax,1)
    12b0:	e9 2b ff ff ff       	jmp    11e0 <sha2_512_update+0x170>
    12b5:	f3 41 0f 6f 04 24    	movdqu (%r12),%xmm0
    12bb:	48 8d 54 06 60       	lea    0x60(%rsi,%rax,1),%rdx
    12c0:	49 8d 44 04 20       	lea    0x20(%r12,%rax,1),%rax
    12c5:	0f 11 46 40          	movups %xmm0,0x40(%rsi)
    12c9:	f3 41 0f 6f 44 24 10 	movdqu 0x10(%r12),%xmm0
    12d0:	0f 11 46 50          	movups %xmm0,0x50(%rsi)
    12d4:	f3 0f 6f 40 c0       	movdqu -0x40(%rax),%xmm0
    12d9:	0f 11 42 c0          	movups %xmm0,-0x40(%rdx)
    12dd:	f3 0f 6f 40 d0       	movdqu -0x30(%rax),%xmm0
    12e2:	0f 11 42 d0          	movups %xmm0,-0x30(%rdx)
    12e6:	e9 f5 fe ff ff       	jmp    11e0 <sha2_512_update+0x170>
    12eb:	f3 41 0f 6f 04 24    	movdqu (%r12),%xmm0
    12f1:	0f 11 46 40          	movups %xmm0,0x40(%rsi)
    12f5:	f3 41 0f 6f 44 04 f0 	movdqu -0x10(%r12,%rax,1),%xmm0
    12fc:	0f 11 44 06 30       	movups %xmm0,0x30(%rsi,%rax,1)
    1301:	e9 da fe ff ff       	jmp    11e0 <sha2_512_update+0x170>
    1306:	41 8b 14 24          	mov    (%r12),%edx
    130a:	89 56 40             	mov    %edx,0x40(%rsi)
    130d:	41 8b 54 04 fc       	mov    -0x4(%r12,%rax,1),%edx
    1312:	89 54 06 3c          	mov    %edx,0x3c(%rsi,%rax,1)
    1316:	e9 c5 fe ff ff       	jmp    11e0 <sha2_512_update+0x170>
    131b:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)

0000000000001320 <sha2_512_final_pad>:
    1320:	53                   	push   %rbx
    1321:	48 83 ec 20          	sub    $0x20,%rsp
    1325:	41 b8 80 00 00 00    	mov    $0x80,%r8d
    132b:	48 8b 91 00 01 00 00 	mov    0x100(%rcx),%rdx
    1332:	48 8d 42 01          	lea    0x1(%rdx),%rax
    1336:	49 29 c0             	sub    %rax,%r8
    1339:	c6 44 11 40 80       	movb   $0x80,0x40(%rcx,%rdx,1)
    133e:	48 89 cb             	mov    %rcx,%rbx
    1341:	48 8d 4c 01 40       	lea    0x40(%rcx,%rax,1),%rcx
    1346:	48 83 f8 70          	cmp    $0x70,%rax
    134a:	0f 87 c8 00 00 00    	ja     1418 <sha2_512_final_pad+0xf8>
    1350:	44 89 c0             	mov    %r8d,%eax
    1353:	66 0f ef c0          	pxor   %xmm0,%xmm0
    1357:	41 83 f8 40          	cmp    $0x40,%r8d
    135b:	73 6b                	jae    13c8 <sha2_512_final_pad+0xa8>
    135d:	41 f6 c0 20          	test   $0x20,%r8b
    1361:	0f 85 f6 00 00 00    	jne    145d <sha2_512_final_pad+0x13d>
    1367:	41 f6 c0 10          	test   $0x10,%r8b
    136b:	0f 85 02 01 00 00    	jne    1473 <sha2_512_final_pad+0x153>
    1371:	41 f6 c0 08          	test   $0x8,%r8b
    1375:	0f 85 05 01 00 00    	jne    1480 <sha2_512_final_pad+0x160>
    137b:	41 f6 c0 04          	test   $0x4,%r8b
    137f:	0f 85 10 01 00 00    	jne    1495 <sha2_512_final_pad+0x175>
    1385:	45 85 c0             	test   %r8d,%r8d
    1388:	0f 85 b2 00 00 00    	jne    1440 <sha2_512_final_pad+0x120>
    138e:	48 8b 83 08 01 00 00 	mov    0x108(%rbx),%rax
    1395:	48 c1 e0 03          	shl    $0x3,%rax
    1399:	74 21                	je     13bc <sha2_512_final_pad+0x9c>
    139b:	48 8d 93 bf 00 00 00 	lea    0xbf(%rbx),%rdx
    13a2:	0f 1f 00             	nopl   (%rax)
    13a5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
    13ac:	00 00 00 00 
    13b0:	88 02                	mov    %al,(%rdx)
    13b2:	48 83 ea 01          	sub    $0x1,%rdx
    13b6:	48 c1 e8 08          	shr    $0x8,%rax
    13ba:	75 f4                	jne    13b0 <sha2_512_final_pad+0x90>
    13bc:	48 83 c4 20          	add    $0x20,%rsp
    13c0:	5b                   	pop    %rbx
    13c1:	c3                   	ret
    13c2:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
    13c8:	44 89 c0             	mov    %r8d,%eax
    13cb:	0f 11 44 01 c0       	movups %xmm0,-0x40(%rcx,%rax,1)
    13d0:	0f 11 44 01 d0       	movups %xmm0,-0x30(%rcx,%rax,1)
    13d5:	0f 11 44 01 e0       	movups %xmm0,-0x20(%rcx,%rax,1)
    13da:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    13df:	41 8d 40 ff          	lea    -0x1(%r8),%eax
    13e3:	83 f8 40             	cmp    $0x40,%eax
    13e6:	72 a6                	jb     138e <sha2_512_final_pad+0x6e>
    13e8:	83 e0 c0             	and    $0xffffffc0,%eax
    13eb:	31 d2                	xor    %edx,%edx
    13ed:	41 89 d0             	mov    %edx,%r8d
    13f0:	83 c2 40             	add    $0x40,%edx
    13f3:	42 0f 11 04 01       	movups %xmm0,(%rcx,%r8,1)
    13f8:	42 0f 11 44 01 10    	movups %xmm0,0x10(%rcx,%r8,1)
    13fe:	42 0f 11 44 01 20    	movups %xmm0,0x20(%rcx,%r8,1)
    1404:	42 0f 11 44 01 30    	movups %xmm0,0x30(%rcx,%r8,1)
    140a:	39 c2                	cmp    %eax,%edx
    140c:	72 df                	jb     13ed <sha2_512_final_pad+0xcd>
    140e:	e9 7b ff ff ff       	jmp    138e <sha2_512_final_pad+0x6e>
    1413:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
    1418:	31 d2                	xor    %edx,%edx
    141a:	e8 00 00 00 00       	call   141f <sha2_512_final_pad+0xff>
			141b: IMAGE_REL_AMD64_REL32	memset
    141f:	48 89 d9             	mov    %rbx,%rcx
    1422:	e8 d9 eb ff ff       	call   0 <sha2_512_compress>
    1427:	48 8d 4b 40          	lea    0x40(%rbx),%rcx
    142b:	41 b8 80 00 00 00    	mov    $0x80,%r8d
    1431:	e9 1a ff ff ff       	jmp    1350 <sha2_512_final_pad+0x30>
    1436:	66 2e 0f 1f 84 00 00 	cs nopw 0x0(%rax,%rax,1)
    143d:	00 00 00 
    1440:	c6 01 00             	movb   $0x0,(%rcx)
    1443:	41 f6 c0 02          	test   $0x2,%r8b
    1447:	0f 84 41 ff ff ff    	je     138e <sha2_512_final_pad+0x6e>
    144d:	45 89 c0             	mov    %r8d,%r8d
    1450:	31 c0                	xor    %eax,%eax
    1452:	66 42 89 44 01 fe    	mov    %ax,-0x2(%rcx,%r8,1)
    1458:	e9 31 ff ff ff       	jmp    138e <sha2_512_final_pad+0x6e>
    145d:	0f 11 01             	movups %xmm0,(%rcx)
    1460:	0f 11 41 10          	movups %xmm0,0x10(%rcx)
    1464:	0f 11 44 01 e0       	movups %xmm0,-0x20(%rcx,%rax,1)
    1469:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    146e:	e9 1b ff ff ff       	jmp    138e <sha2_512_final_pad+0x6e>
    1473:	0f 11 01             	movups %xmm0,(%rcx)
    1476:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    147b:	e9 0e ff ff ff       	jmp    138e <sha2_512_final_pad+0x6e>
    1480:	48 c7 01 00 00 00 00 	movq   $0x0,(%rcx)
    1487:	48 c7 44 01 f8 00 00 	movq   $0x0,-0x8(%rcx,%rax,1)
    148e:	00 00 
    1490:	e9 f9 fe ff ff       	jmp    138e <sha2_512_final_pad+0x6e>
    1495:	c7 01 00 00 00 00    	movl   $0x0,(%rcx)
    149b:	c7 44 01 fc 00 00 00 	movl   $0x0,-0x4(%rcx,%rax,1)
    14a2:	00 
    14a3:	e9 e6 fe ff ff       	jmp    138e <sha2_512_final_pad+0x6e>
    14a8:	0f 1f 84 00 00 00 00 	nopl   0x0(%rax,%rax,1)
    14af:	00 

00000000000014b0 <sha2_512_final_len>:
    14b0:	57                   	push   %rdi
    14b1:	56                   	push   %rsi
    14b2:	53                   	push   %rbx
    14b3:	48 83 ec 20          	sub    $0x20,%rsp
    14b7:	48 89 d6             	mov    %rdx,%rsi
    14ba:	48 8b 91 00 01 00 00 	mov    0x100(%rcx),%rdx
    14c1:	4c 89 c7             	mov    %r8,%rdi
    14c4:	48 89 cb             	mov    %rcx,%rbx
    14c7:	41 b8 80 00 00 00    	mov    $0x80,%r8d
    14cd:	48 8d 42 01          	lea    0x1(%rdx),%rax
    14d1:	c6 44 11 40 80       	movb   $0x80,0x40(%rcx,%rdx,1)
    14d6:	49 29 c0             	sub    %rax,%r8
    14d9:	48 8d 4c 01 40       	lea    0x40(%rcx,%rax,1),%rcx
    14de:	48 83 f8 70          	cmp    $0x70,%rax
    14e2:	0f 87 d8 00 00 00    	ja     15c0 <sha2_512_final_len+0x110>
    14e8:	44 89 c0             	mov    %r8d,%eax
    14eb:	66 0f ef c0          	pxor   %xmm0,%xmm0
    14ef:	41 83 f8 40          	cmp    $0x40,%r8d
    14f3:	73 7b                	jae    1570 <sha2_512_final_len+0xc0>
    14f5:	41 f6 c0 20          	test   $0x20,%r8b
    14f9:	0f 85 fe 00 00 00    	jne    15fd <sha2_512_final_len+0x14d>
    14ff:	41 f6 c0 10          	test   $0x10,%r8b
    1503:	0f 85 0a 01 00 00    	jne    1613 <sha2_512_final_len+0x163>
    1509:	41 f6 c0 08          	test   $0x8,%r8b
    150d:	0f 85 0d 01 00 00    	jne    1620 <sha2_512_final_len+0x170>
    1513:	41 f6 c0 04          	test   $0x4,%r8b
    1517:	0f 85 18 01 00 00    	jne    1635 <sha2_512_final_len+0x185>
    151d:	45 85 c0             	test   %r8d,%r8d
    1520:	0f 85 ba 00 00 00    	jne    15e0 <sha2_512_final_len+0x130>
    1526:	48 8b 83 08 01 00 00 	mov    0x108(%rbx),%rax
    152d:	48 c1 e0 03          	shl    $0x3,%rax
    1531:	74 19                	je     154c <sha2_512_final_len+0x9c>
    1533:	48 8d 93 bf 00 00 00 	lea    0xbf(%rbx),%rdx
    153a:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
    1540:	88 02                	mov    %al,(%rdx)
    1542:	48 83 ea 01          	sub    $0x1,%rdx
    1546:	48 c1 e8 08          	shr    $0x8,%rax
    154a:	75 f4                	jne    1540 <sha2_512_final_len+0x90>
    154c:	48 89 d9             	mov    %rbx,%rcx
    154f:	e8 ac ea ff ff       	call   0 <sha2_512_compress>
    1554:	49 89 f8             	mov    %rdi,%r8
    1557:	48 89 da             	mov    %rbx,%rdx
    155a:	48 89 f1             	mov    %rsi,%rcx
    155d:	48 83 c4 20          	add    $0x20,%rsp
    1561:	5b                   	pop    %rbx
    1562:	5e                   	pop    %rsi
    1563:	5f                   	pop    %rdi
    1564:	e9 00 00 00 00       	jmp    1569 <sha2_512_final_len+0xb9>
			1565: IMAGE_REL_AMD64_REL32	memcpy
    1569:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
    1570:	44 89 c0             	mov    %r8d,%eax
    1573:	0f 11 44 01 c0       	movups %xmm0,-0x40(%rcx,%rax,1)
    1578:	0f 11 44 01 d0       	movups %xmm0,-0x30(%rcx,%rax,1)
    157d:	0f 11 44 01 e0       	movups %xmm0,-0x20(%rcx,%rax,1)
    1582:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    1587:	41 8d 40 ff          	lea    -0x1(%r8),%eax
    158b:	83 f8 40             	cmp    $0x40,%eax
    158e:	72 96                	jb     1526 <sha2_512_final_len+0x76>
    1590:	83 e0 c0             	and    $0xffffffc0,%eax
    1593:	31 d2                	xor    %edx,%edx
    1595:	41 89 d0             	mov    %edx,%r8d
    1598:	83 c2 40             	add    $0x40,%edx
    159b:	42 0f 11 04 01       	movups %xmm0,(%rcx,%r8,1)
    15a0:	42 0f 11 44 01 10    	movups %xmm0,0x10(%rcx,%r8,1)
    15a6:	42 0f 11 44 01 20    	movups %xmm0,0x20(%rcx,%r8,1)
    15ac:	42 0f 11 44 01 30    	movups %xmm0,0x30(%rcx,%r8,1)
    15b2:	39 c2                	cmp    %eax,%edx
    15b4:	72 df                	jb     1595 <sha2_512_final_len+0xe5>
    15b6:	e9 6b ff ff ff       	jmp    1526 <sha2_512_final_len+0x76>
    15bb:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
    15c0:	31 d2                	xor    %edx,%edx
    15c2:	e8 00 00 00 00       	call   15c7 <sha2_512_final_len+0x117>
			15c3: IMAGE_REL_AMD64_REL32	memset
    15c7:	48 89 d9             	mov    %rbx,%rcx
    15ca:	e8 31 ea ff ff       	call   0 <sha2_512_compress>
    15cf:	48 8d 4b 40          	lea    0x40(%rbx),%rcx
    15d3:	41 b8 80 00 00 00    	mov    $0x80,%r8d
    15d9:	e9 0a ff ff ff       	jmp    14e8 <sha2_512_final_len+0x38>
    15de:	66 90                	xchg   %ax,%ax
    15e0:	c6 01 00             	movb   $0x0,(%rcx)
    15e3:	41 f6 c0 02          	test   $0x2,%r8b
    15e7:	0f 84 39 ff ff ff    	je     1526 <sha2_512_final_len+0x76>
    15ed:	45 89 c0             	mov    %r8d,%r8d
    15f0:	31 c0                	xor    %eax,%eax
    15f2:	66 42 89 44 01 fe    	mov    %ax,-0x2(%rcx,%r8,1)
    15f8:	e9 29 ff ff ff       	jmp    1526 <sha2_512_final_len+0x76>
    15fd:	0f 11 01             	movups %xmm0,(%rcx)
    1600:	0f 11 41 10          	movups %xmm0,0x10(%rcx)
    1604:	0f 11 44 01 e0       	movups %xmm0,-0x20(%rcx,%rax,1)
    1609:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    160e:	e9 13 ff ff ff       	jmp    1526 <sha2_512_final_len+0x76>
    1613:	0f 11 01             	movups %xmm0,(%rcx)
    1616:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    161b:	e9 06 ff ff ff       	jmp    1526 <sha2_512_final_len+0x76>
    1620:	48 c7 01 00 00 00 00 	movq   $0x0,(%rcx)
    1627:	48 c7 44 01 f8 00 00 	movq   $0x0,-0x8(%rcx,%rax,1)
    162e:	00 00 
    1630:	e9 f1 fe ff ff       	jmp    1526 <sha2_512_final_len+0x76>
    1635:	c7 01 00 00 00 00    	movl   $0x0,(%rcx)
    163b:	c7 44 01 fc 00 00 00 	movl   $0x0,-0x4(%rcx,%rax,1)
    1642:	00 
    1643:	e9 de fe ff ff       	jmp    1526 <sha2_512_final_len+0x76>
    1648:	0f 1f 84 00 00 00 00 	nopl   0x0(%rax,%rax,1)
    164f:	00 

0000000000001650 <sha2_512>:
    1650:	41 57                	push   %r15
    1652:	41 56                	push   %r14
    1654:	41 55                	push   %r13
    1656:	41 54                	push   %r12
    1658:	55                   	push   %rbp
    1659:	57                   	push   %rdi
    165a:	56                   	push   %rsi
    165b:	53                   	push   %rbx
    165c:	48 81 ec 88 01 00 00 	sub    $0x188,%rsp
    1663:	0f 29 b4 24 70 01 00 	movaps %xmm6,0x170(%rsp)
    166a:	00 
    166b:	66 0f 6f 05 30 00 00 	movdqa 0x30(%rip),%xmm0        # 16a3 <sha2_512+0x53>
    1672:	00 
			166f: IMAGE_REL_AMD64_REL32	.rdata
    1673:	66 0f 6f 1d 00 00 00 	movdqa 0x0(%rip),%xmm3        # 167b <sha2_512+0x2b>
    167a:	00 
			1677: IMAGE_REL_AMD64_REL32	.rdata
    167b:	66 0f 6f 15 10 00 00 	movdqa 0x10(%rip),%xmm2        # 1693 <sha2_512+0x43>
    1682:	00 
			167f: IMAGE_REL_AMD64_REL32	.rdata
    1683:	66 0f 6f 0d 20 00 00 	movdqa 0x20(%rip),%xmm1        # 16ab <sha2_512+0x5b>
    168a:	00 
			1687: IMAGE_REL_AMD64_REL32	.rdata
    168b:	0f 29 44 24 50       	movaps %xmm0,0x50(%rsp)
    1690:	49 89 cc             	mov    %rcx,%r12
    1693:	49 89 d6             	mov    %rdx,%r14
    1696:	4c 89 c7             	mov    %r8,%rdi
    1699:	0f 29 84 24 90 00 00 	movaps %xmm0,0x90(%rsp)
    16a0:	00 
    16a1:	66 0f ef c0          	pxor   %xmm0,%xmm0
    16a5:	0f 29 5c 24 20       	movaps %xmm3,0x20(%rsp)
    16aa:	0f 29 54 24 30       	movaps %xmm2,0x30(%rsp)
    16af:	0f 29 4c 24 40       	movaps %xmm1,0x40(%rsp)
    16b4:	0f 29 5c 24 60       	movaps %xmm3,0x60(%rsp)
    16b9:	0f 29 54 24 70       	movaps %xmm2,0x70(%rsp)
    16be:	0f 29 8c 24 80 00 00 	movaps %xmm1,0x80(%rsp)
    16c5:	00 
    16c6:	0f 29 84 24 60 01 00 	movaps %xmm0,0x160(%rsp)
    16cd:	00 
    16ce:	4d 85 c0             	test   %r8,%r8
    16d1:	0f 84 79 02 00 00    	je     1950 <sha2_512+0x300>
    16d7:	4c 89 84 24 68 01 00 	mov    %r8,0x168(%rsp)
    16de:	00 
    16df:	49 83 f8 7f          	cmp    $0x7f,%r8
    16e3:	0f 86 a7 02 00 00    	jbe    1990 <sha2_512+0x340>
    16e9:	4d 89 c5             	mov    %r8,%r13
    16ec:	48 89 d3             	mov    %rdx,%rbx
    16ef:	48 8d 6c 24 60       	lea    0x60(%rsp),%rbp
    16f4:	49 c1 ed 07          	shr    $0x7,%r13
    16f8:	48 8d b4 24 a0 00 00 	lea    0xa0(%rsp),%rsi
    16ff:	00 
    1700:	4d 8d 7d ff          	lea    -0x1(%r13),%r15
    1704:	49 c1 e5 07          	shl    $0x7,%r13
    1708:	49 01 d5             	add    %rdx,%r13
    170b:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
    1710:	f3 0f 6f 03          	movdqu (%rbx),%xmm0
    1714:	48 89 e9             	mov    %rbp,%rcx
    1717:	48 83 eb 80          	sub    $0xffffffffffffff80,%rbx
    171b:	0f 29 06             	movaps %xmm0,(%rsi)
    171e:	f3 0f 6f 43 90       	movdqu -0x70(%rbx),%xmm0
    1723:	0f 29 46 10          	movaps %xmm0,0x10(%rsi)
    1727:	f3 0f 6f 43 a0       	movdqu -0x60(%rbx),%xmm0
    172c:	0f 29 46 20          	movaps %xmm0,0x20(%rsi)
    1730:	f3 0f 6f 43 b0       	movdqu -0x50(%rbx),%xmm0
    1735:	0f 29 46 30          	movaps %xmm0,0x30(%rsi)
    1739:	f3 0f 6f 43 c0       	movdqu -0x40(%rbx),%xmm0
    173e:	0f 29 46 40          	movaps %xmm0,0x40(%rsi)
    1742:	f3 0f 6f 43 d0       	movdqu -0x30(%rbx),%xmm0
    1747:	0f 29 46 50          	movaps %xmm0,0x50(%rsi)
    174b:	f3 0f 6f 43 e0       	movdqu -0x20(%rbx),%xmm0
    1750:	0f 29 46 60          	movaps %xmm0,0x60(%rsi)
    1754:	f3 0f 6f 43 f0       	movdqu -0x10(%rbx),%xmm0
    1759:	0f 29 46 70          	movaps %xmm0,0x70(%rsi)
    175d:	e8 9e e8 ff ff       	call   0 <sha2_512_compress>
    1762:	4c 39 eb             	cmp    %r13,%rbx
    1765:	75 a9                	jne    1710 <sha2_512+0xc0>
    1767:	4c 89 f8             	mov    %r15,%rax
    176a:	83 e7 7f             	and    $0x7f,%edi
    176d:	49 89 f1             	mov    %rsi,%r9
    1770:	48 c1 e0 07          	shl    $0x7,%rax
    1774:	89 f9                	mov    %edi,%ecx
    1776:	49 8d 94 06 80 00 00 	lea    0x80(%r14,%rax,1),%rdx
    177d:	00 
    177e:	48 89 d0             	mov    %rdx,%rax
    1781:	83 ff 40             	cmp    $0x40,%edi
    1784:	0f 83 16 01 00 00    	jae    18a0 <sha2_512+0x250>
    178a:	83 e1 3f             	and    $0x3f,%ecx
    178d:	74 15                	je     17a4 <sha2_512+0x154>
    178f:	31 d2                	xor    %edx,%edx
    1791:	41 89 d0             	mov    %edx,%r8d
    1794:	83 c2 01             	add    $0x1,%edx
    1797:	46 0f b6 14 00       	movzbl (%rax,%r8,1),%r10d
    179c:	47 88 14 01          	mov    %r10b,(%r9,%r8,1)
    17a0:	39 ca                	cmp    %ecx,%edx
    17a2:	72 ed                	jb     1791 <sha2_512+0x141>
    17a4:	48 8d 47 01          	lea    0x1(%rdi),%rax
    17a8:	41 b8 80 00 00 00    	mov    $0x80,%r8d
    17ae:	c6 84 3c a0 00 00 00 	movb   $0x80,0xa0(%rsp,%rdi,1)
    17b5:	80 
    17b6:	49 29 c0             	sub    %rax,%r8
    17b9:	48 8d 0c 06          	lea    (%rsi,%rax,1),%rcx
    17bd:	48 83 f8 70          	cmp    $0x70,%rax
    17c1:	76 18                	jbe    17db <sha2_512+0x18b>
    17c3:	31 d2                	xor    %edx,%edx
    17c5:	e8 00 00 00 00       	call   17ca <sha2_512+0x17a>
			17c6: IMAGE_REL_AMD64_REL32	memset
    17ca:	48 89 e9             	mov    %rbp,%rcx
    17cd:	e8 2e e8 ff ff       	call   0 <sha2_512_compress>
    17d2:	48 89 f1             	mov    %rsi,%rcx
    17d5:	41 b8 80 00 00 00    	mov    $0x80,%r8d
    17db:	44 89 c0             	mov    %r8d,%eax
    17de:	66 0f ef c0          	pxor   %xmm0,%xmm0
    17e2:	41 83 f8 40          	cmp    $0x40,%r8d
    17e6:	0f 83 0c 01 00 00    	jae    18f8 <sha2_512+0x2a8>
    17ec:	41 f6 c0 20          	test   $0x20,%r8b
    17f0:	0f 85 24 02 00 00    	jne    1a1a <sha2_512+0x3ca>
    17f6:	41 f6 c0 10          	test   $0x10,%r8b
    17fa:	0f 85 30 02 00 00    	jne    1a30 <sha2_512+0x3e0>
    1800:	41 f6 c0 08          	test   $0x8,%r8b
    1804:	0f 85 33 02 00 00    	jne    1a3d <sha2_512+0x3ed>
    180a:	41 f6 c0 04          	test   $0x4,%r8b
    180e:	0f 85 3e 02 00 00    	jne    1a52 <sha2_512+0x402>
    1814:	45 85 c0             	test   %r8d,%r8d
    1817:	0f 85 53 01 00 00    	jne    1970 <sha2_512+0x320>
    181d:	48 8b 84 24 68 01 00 	mov    0x168(%rsp),%rax
    1824:	00 
    1825:	48 c1 e0 03          	shl    $0x3,%rax
    1829:	74 15                	je     1840 <sha2_512+0x1f0>
    182b:	48 89 ea             	mov    %rbp,%rdx
    182e:	66 90                	xchg   %ax,%ax
    1830:	88 82 bf 00 00 00    	mov    %al,0xbf(%rdx)
    1836:	48 83 ea 01          	sub    $0x1,%rdx
    183a:	48 c1 e8 08          	shr    $0x8,%rax
    183e:	75 f0                	jne    1830 <sha2_512+0x1e0>
    1840:	48 89 e9             	mov    %rbp,%rcx
    1843:	e8 b8 e7 ff ff       	call   0 <sha2_512_compress>
    1848:	66 0f 6f 44 24 60    	movdqa 0x60(%rsp),%xmm0
    184e:	41 0f 11 04 24       	movups %xmm0,(%r12)
    1853:	66 0f 6f 44 24 70    	movdqa 0x70(%rsp),%xmm0
    1859:	41 0f 11 44 24 10    	movups %xmm0,0x10(%r12)
    185f:	66 0f 6f 84 24 80 00 	movdqa 0x80(%rsp),%xmm0
    1866:	00 00 
    1868:	41 0f 11 44 24 20    	movups %xmm0,0x20(%r12)
    186e:	66 0f 6f 84 24 90 00 	movdqa 0x90(%rsp),%xmm0
    1875:	00 00 
    1877:	41 0f 11 44 24 30    	movups %xmm0,0x30(%r12)
    187d:	0f 28 b4 24 70 01 00 	movaps 0x170(%rsp),%xmm6
    1884:	00 
    1885:	48 81 c4 88 01 00 00 	add    $0x188,%rsp
    188c:	5b                   	pop    %rbx
    188d:	5e                   	pop    %rsi
    188e:	5f                   	pop    %rdi
    188f:	5d                   	pop    %rbp
    1890:	41 5c                	pop    %r12
    1892:	41 5d                	pop    %r13
    1894:	41 5e                	pop    %r14
    1896:	41 5f                	pop    %r15
    1898:	c3                   	ret
    1899:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
    18a0:	41 89 f9             	mov    %edi,%r9d
    18a3:	31 c0                	xor    %eax,%eax
    18a5:	41 83 e1 c0          	and    $0xffffffc0,%r9d
    18a9:	41 89 c0             	mov    %eax,%r8d
    18ac:	83 c0 40             	add    $0x40,%eax
    18af:	f3 42 0f 6f 1c 02    	movdqu (%rdx,%r8,1),%xmm3
    18b5:	f3 42 0f 6f 54 02 10 	movdqu 0x10(%rdx,%r8,1),%xmm2
    18bc:	f3 42 0f 6f 4c 02 20 	movdqu 0x20(%rdx,%r8,1),%xmm1
    18c3:	f3 42 0f 6f 44 02 30 	movdqu 0x30(%rdx,%r8,1),%xmm0
    18ca:	42 0f 29 1c 06       	movaps %xmm3,(%rsi,%r8,1)
    18cf:	42 0f 29 54 06 10    	movaps %xmm2,0x10(%rsi,%r8,1)
    18d5:	42 0f 29 4c 06 20    	movaps %xmm1,0x20(%rsi,%r8,1)
    18db:	42 0f 29 44 06 30    	movaps %xmm0,0x30(%rsi,%r8,1)
    18e1:	44 39 c8             	cmp    %r9d,%eax
    18e4:	72 c3                	jb     18a9 <sha2_512+0x259>
    18e6:	4c 8d 0c 06          	lea    (%rsi,%rax,1),%r9
    18ea:	48 01 d0             	add    %rdx,%rax
    18ed:	e9 98 fe ff ff       	jmp    178a <sha2_512+0x13a>
    18f2:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
    18f8:	44 89 c0             	mov    %r8d,%eax
    18fb:	0f 11 44 01 c0       	movups %xmm0,-0x40(%rcx,%rax,1)
    1900:	0f 11 44 01 d0       	movups %xmm0,-0x30(%rcx,%rax,1)
    1905:	0f 11 44 01 e0       	movups %xmm0,-0x20(%rcx,%rax,1)
    190a:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    190f:	41 8d 40 ff          	lea    -0x1(%r8),%eax
    1913:	83 f8 40             	cmp    $0x40,%eax
    1916:	0f 82 01 ff ff ff    	jb     181d <sha2_512+0x1cd>
    191c:	83 e0 c0             	and    $0xffffffc0,%eax
    191f:	31 d2                	xor    %edx,%edx
    1921:	41 89 d0             	mov    %edx,%r8d
    1924:	83 c2 40             	add    $0x40,%edx
    1927:	42 0f 11 04 01       	movups %xmm0,(%rcx,%r8,1)
    192c:	42 0f 11 44 01 10    	movups %xmm0,0x10(%rcx,%r8,1)
    1932:	42 0f 11 44 01 20    	movups %xmm0,0x20(%rcx,%r8,1)
    1938:	42 0f 11 44 01 30    	movups %xmm0,0x30(%rcx,%r8,1)
    193e:	39 c2                	cmp    %eax,%edx
    1940:	72 df                	jb     1921 <sha2_512+0x2d1>
    1942:	e9 d6 fe ff ff       	jmp    181d <sha2_512+0x1cd>
    1947:	66 0f 1f 84 00 00 00 	nopw   0x0(%rax,%rax,1)
    194e:	00 00 
    1950:	c6 84 24 a0 00 00 00 	movb   $0x80,0xa0(%rsp)
    1957:	80 
    1958:	41 b8 7f 00 00 00    	mov    $0x7f,%r8d
    195e:	48 8d 6c 24 60       	lea    0x60(%rsp),%rbp
    1963:	48 8d 8c 24 a1 00 00 	lea    0xa1(%rsp),%rcx
    196a:	00 
    196b:	e9 6b fe ff ff       	jmp    17db <sha2_512+0x18b>
    1970:	c6 01 00             	movb   $0x0,(%rcx)
    1973:	41 f6 c0 02          	test   $0x2,%r8b
    1977:	0f 84 a0 fe ff ff    	je     181d <sha2_512+0x1cd>
    197d:	45 89 c0             	mov    %r8d,%r8d
    1980:	31 c0                	xor    %eax,%eax
    1982:	66 42 89 44 01 fe    	mov    %ax,-0x2(%rcx,%r8,1)
    1988:	e9 90 fe ff ff       	jmp    181d <sha2_512+0x1cd>
    198d:	0f 1f 00             	nopl   (%rax)
    1990:	48 8d b4 24 a0 00 00 	lea    0xa0(%rsp),%rsi
    1997:	00 
    1998:	48 89 d0             	mov    %rdx,%rax
    199b:	49 89 f0             	mov    %rsi,%r8
    199e:	83 ff 40             	cmp    $0x40,%edi
    19a1:	73 30                	jae    19d3 <sha2_512+0x383>
    19a3:	41 89 f9             	mov    %edi,%r9d
    19a6:	41 83 e1 3f          	and    $0x3f,%r9d
    19aa:	74 15                	je     19c1 <sha2_512+0x371>
    19ac:	31 d2                	xor    %edx,%edx
    19ae:	89 d1                	mov    %edx,%ecx
    19b0:	83 c2 01             	add    $0x1,%edx
    19b3:	44 0f b6 14 08       	movzbl (%rax,%rcx,1),%r10d
    19b8:	45 88 14 08          	mov    %r10b,(%r8,%rcx,1)
    19bc:	44 39 ca             	cmp    %r9d,%edx
    19bf:	72 ed                	jb     19ae <sha2_512+0x35e>
    19c1:	48 03 bc 24 60 01 00 	add    0x160(%rsp),%rdi
    19c8:	00 
    19c9:	48 8d 6c 24 60       	lea    0x60(%rsp),%rbp
    19ce:	e9 d1 fd ff ff       	jmp    17a4 <sha2_512+0x154>
    19d3:	89 f9                	mov    %edi,%ecx
    19d5:	31 c0                	xor    %eax,%eax
    19d7:	83 e1 c0             	and    $0xffffffc0,%ecx
    19da:	89 c2                	mov    %eax,%edx
    19dc:	83 c0 40             	add    $0x40,%eax
    19df:	f3 41 0f 6f 1c 16    	movdqu (%r14,%rdx,1),%xmm3
    19e5:	f3 41 0f 6f 54 16 10 	movdqu 0x10(%r14,%rdx,1),%xmm2
    19ec:	f3 41 0f 6f 4c 16 20 	movdqu 0x20(%r14,%rdx,1),%xmm1
    19f3:	f3 41 0f 6f 44 16 30 	movdqu 0x30(%r14,%rdx,1),%xmm0
    19fa:	0f 29 1c 16          	movaps %xmm3,(%rsi,%rdx,1)
    19fe:	0f 29 54 16 10       	movaps %xmm2,0x10(%rsi,%rdx,1)
    1a03:	0f 29 4c 16 20       	movaps %xmm1,0x20(%rsi,%rdx,1)
    1a08:	0f 29 44 16 30       	movaps %xmm0,0x30(%rsi,%rdx,1)
    1a0d:	39 c8                	cmp    %ecx,%eax
    1a0f:	72 c9                	jb     19da <sha2_512+0x38a>
    1a11:	4c 8d 04 06          	lea    (%rsi,%rax,1),%r8
    1a15:	4c 01 f0             	add    %r14,%rax
    1a18:	eb 89                	jmp    19a3 <sha2_512+0x353>
    1a1a:	0f 11 01             	movups %xmm0,(%rcx)
    1a1d:	0f 11 41 10          	movups %xmm0,0x10(%rcx)
    1a21:	0f 11 44 01 e0       	movups %xmm0,-0x20(%rcx,%rax,1)
    1a26:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    1a2b:	e9 ed fd ff ff       	jmp    181d <sha2_512+0x1cd>
    1a30:	0f 11 01             	movups %xmm0,(%rcx)
    1a33:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    1a38:	e9 e0 fd ff ff       	jmp    181d <sha2_512+0x1cd>
    1a3d:	48 c7 01 00 00 00 00 	movq   $0x0,(%rcx)
    1a44:	48 c7 44 01 f8 00 00 	movq   $0x0,-0x8(%rcx,%rax,1)
    1a4b:	00 00 
    1a4d:	e9 cb fd ff ff       	jmp    181d <sha2_512+0x1cd>
    1a52:	c7 01 00 00 00 00    	movl   $0x0,(%rcx)
    1a58:	c7 44 01 fc 00 00 00 	movl   $0x0,-0x4(%rcx,%rax,1)
    1a5f:	00 
    1a60:	e9 b8 fd ff ff       	jmp    181d <sha2_512+0x1cd>
    1a65:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
    1a6c:	00 00 00 00 

0000000000001a70 <sha2_384>:
    1a70:	41 57                	push   %r15
    1a72:	41 56                	push   %r14
    1a74:	41 55                	push   %r13
    1a76:	41 54                	push   %r12
    1a78:	55                   	push   %rbp
    1a79:	57                   	push   %rdi
    1a7a:	56                   	push   %rsi
    1a7b:	53                   	push   %rbx
    1a7c:	48 81 ec 88 01 00 00 	sub    $0x188,%rsp
    1a83:	0f 29 b4 24 70 01 00 	movaps %xmm6,0x170(%rsp)
    1a8a:	00 
    1a8b:	66 0f 6f 05 70 00 00 	movdqa 0x70(%rip),%xmm0        # 1b03 <sha2_384+0x93>
    1a92:	00 
			1a8f: IMAGE_REL_AMD64_REL32	.rdata
    1a93:	66 0f 6f 1d 40 00 00 	movdqa 0x40(%rip),%xmm3        # 1adb <sha2_384+0x6b>
    1a9a:	00 
			1a97: IMAGE_REL_AMD64_REL32	.rdata
    1a9b:	66 0f 6f 15 50 00 00 	movdqa 0x50(%rip),%xmm2        # 1af3 <sha2_384+0x83>
    1aa2:	00 
			1a9f: IMAGE_REL_AMD64_REL32	.rdata
    1aa3:	66 0f 6f 0d 60 00 00 	movdqa 0x60(%rip),%xmm1        # 1b0b <sha2_384+0x9b>
    1aaa:	00 
			1aa7: IMAGE_REL_AMD64_REL32	.rdata
    1aab:	0f 29 44 24 50       	movaps %xmm0,0x50(%rsp)
    1ab0:	49 89 cc             	mov    %rcx,%r12
    1ab3:	49 89 d6             	mov    %rdx,%r14
    1ab6:	4c 89 c7             	mov    %r8,%rdi
    1ab9:	0f 29 84 24 90 00 00 	movaps %xmm0,0x90(%rsp)
    1ac0:	00 
    1ac1:	66 0f ef c0          	pxor   %xmm0,%xmm0
    1ac5:	0f 29 5c 24 20       	movaps %xmm3,0x20(%rsp)
    1aca:	0f 29 54 24 30       	movaps %xmm2,0x30(%rsp)
    1acf:	0f 29 4c 24 40       	movaps %xmm1,0x40(%rsp)
    1ad4:	0f 29 5c 24 60       	movaps %xmm3,0x60(%rsp)
    1ad9:	0f 29 54 24 70       	movaps %xmm2,0x70(%rsp)
    1ade:	0f 29 8c 24 80 00 00 	movaps %xmm1,0x80(%rsp)
    1ae5:	00 
    1ae6:	0f 29 84 24 60 01 00 	movaps %xmm0,0x160(%rsp)
    1aed:	00 
    1aee:	4d 85 c0             	test   %r8,%r8
    1af1:	0f 84 69 02 00 00    	je     1d60 <sha2_384+0x2f0>
    1af7:	4c 89 84 24 68 01 00 	mov    %r8,0x168(%rsp)
    1afe:	00 
    1aff:	49 83 f8 7f          	cmp    $0x7f,%r8
    1b03:	0f 86 97 02 00 00    	jbe    1da0 <sha2_384+0x330>
    1b09:	4d 89 c5             	mov    %r8,%r13
    1b0c:	48 89 d3             	mov    %rdx,%rbx
    1b0f:	48 8d 6c 24 60       	lea    0x60(%rsp),%rbp
    1b14:	49 c1 ed 07          	shr    $0x7,%r13
    1b18:	48 8d b4 24 a0 00 00 	lea    0xa0(%rsp),%rsi
    1b1f:	00 
    1b20:	4d 8d 7d ff          	lea    -0x1(%r13),%r15
    1b24:	49 c1 e5 07          	shl    $0x7,%r13
    1b28:	49 01 d5             	add    %rdx,%r13
    1b2b:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
    1b30:	f3 0f 6f 03          	movdqu (%rbx),%xmm0
    1b34:	48 89 e9             	mov    %rbp,%rcx
    1b37:	48 83 eb 80          	sub    $0xffffffffffffff80,%rbx
    1b3b:	0f 29 06             	movaps %xmm0,(%rsi)
    1b3e:	f3 0f 6f 43 90       	movdqu -0x70(%rbx),%xmm0
    1b43:	0f 29 46 10          	movaps %xmm0,0x10(%rsi)
    1b47:	f3 0f 6f 43 a0       	movdqu -0x60(%rbx),%xmm0
    1b4c:	0f 29 46 20          	movaps %xmm0,0x20(%rsi)
    1b50:	f3 0f 6f 43 b0       	movdqu -0x50(%rbx),%xmm0
    1b55:	0f 29 46 30          	movaps %xmm0,0x30(%rsi)
    1b59:	f3 0f 6f 43 c0       	movdqu -0x40(%rbx),%xmm0
    1b5e:	0f 29 46 40          	movaps %xmm0,0x40(%rsi)
    1b62:	f3 0f 6f 43 d0       	movdqu -0x30(%rbx),%xmm0
    1b67:	0f 29 46 50          	movaps %xmm0,0x50(%rsi)
    1b6b:	f3 0f 6f 43 e0       	movdqu -0x20(%rbx),%xmm0
    1b70:	0f 29 46 60          	movaps %xmm0,0x60(%rsi)
    1b74:	f3 0f 6f 43 f0       	movdqu -0x10(%rbx),%xmm0
    1b79:	0f 29 46 70          	movaps %xmm0,0x70(%rsi)
    1b7d:	e8 7e e4 ff ff       	call   0 <sha2_512_compress>
    1b82:	4c 39 eb             	cmp    %r13,%rbx
    1b85:	75 a9                	jne    1b30 <sha2_384+0xc0>
    1b87:	4c 89 f8             	mov    %r15,%rax
    1b8a:	83 e7 7f             	and    $0x7f,%edi
    1b8d:	49 89 f1             	mov    %rsi,%r9
    1b90:	48 c1 e0 07          	shl    $0x7,%rax
    1b94:	89 f9                	mov    %edi,%ecx
    1b96:	49 8d 94 06 80 00 00 	lea    0x80(%r14,%rax,1),%rdx
    1b9d:	00 
    1b9e:	48 89 d0             	mov    %rdx,%rax
    1ba1:	83 ff 40             	cmp    $0x40,%edi
    1ba4:	0f 83 06 01 00 00    	jae    1cb0 <sha2_384+0x240>
    1baa:	83 e1 3f             	and    $0x3f,%ecx
    1bad:	74 15                	je     1bc4 <sha2_384+0x154>
    1baf:	31 d2                	xor    %edx,%edx
    1bb1:	41 89 d0             	mov    %edx,%r8d
    1bb4:	83 c2 01             	add    $0x1,%edx
    1bb7:	46 0f b6 14 00       	movzbl (%rax,%r8,1),%r10d
    1bbc:	47 88 14 01          	mov    %r10b,(%r9,%r8,1)
    1bc0:	39 ca                	cmp    %ecx,%edx
    1bc2:	72 ed                	jb     1bb1 <sha2_384+0x141>
    1bc4:	48 8d 47 01          	lea    0x1(%rdi),%rax
    1bc8:	41 b8 80 00 00 00    	mov    $0x80,%r8d
    1bce:	c6 84 3c a0 00 00 00 	movb   $0x80,0xa0(%rsp,%rdi,1)
    1bd5:	80 
    1bd6:	49 29 c0             	sub    %rax,%r8
    1bd9:	48 8d 0c 06          	lea    (%rsi,%rax,1),%rcx
    1bdd:	48 83 f8 70          	cmp    $0x70,%rax
    1be1:	76 18                	jbe    1bfb <sha2_384+0x18b>
    1be3:	31 d2                	xor    %edx,%edx
    1be5:	e8 00 00 00 00       	call   1bea <sha2_384+0x17a>
			1be6: IMAGE_REL_AMD64_REL32	memset
    1bea:	48 89 e9             	mov    %rbp,%rcx
    1bed:	e8 0e e4 ff ff       	call   0 <sha2_512_compress>
    1bf2:	48 89 f1             	mov    %rsi,%rcx
    1bf5:	41 b8 80 00 00 00    	mov    $0x80,%r8d
    1bfb:	44 89 c0             	mov    %r8d,%eax
    1bfe:	66 0f ef c0          	pxor   %xmm0,%xmm0
    1c02:	41 83 f8 40          	cmp    $0x40,%r8d
    1c06:	0f 83 fc 00 00 00    	jae    1d08 <sha2_384+0x298>
    1c0c:	41 f6 c0 20          	test   $0x20,%r8b
    1c10:	0f 85 14 02 00 00    	jne    1e2a <sha2_384+0x3ba>
    1c16:	41 f6 c0 10          	test   $0x10,%r8b
    1c1a:	0f 85 20 02 00 00    	jne    1e40 <sha2_384+0x3d0>
    1c20:	41 f6 c0 08          	test   $0x8,%r8b
    1c24:	0f 85 23 02 00 00    	jne    1e4d <sha2_384+0x3dd>
    1c2a:	41 f6 c0 04          	test   $0x4,%r8b
    1c2e:	0f 85 2e 02 00 00    	jne    1e62 <sha2_384+0x3f2>
    1c34:	45 85 c0             	test   %r8d,%r8d
    1c37:	0f 85 43 01 00 00    	jne    1d80 <sha2_384+0x310>
    1c3d:	48 8b 84 24 68 01 00 	mov    0x168(%rsp),%rax
    1c44:	00 
    1c45:	48 c1 e0 03          	shl    $0x3,%rax
    1c49:	74 15                	je     1c60 <sha2_384+0x1f0>
    1c4b:	48 89 ea             	mov    %rbp,%rdx
    1c4e:	66 90                	xchg   %ax,%ax
    1c50:	88 82 bf 00 00 00    	mov    %al,0xbf(%rdx)
    1c56:	48 83 ea 01          	sub    $0x1,%rdx
    1c5a:	48 c1 e8 08          	shr    $0x8,%rax
    1c5e:	75 f0                	jne    1c50 <sha2_384+0x1e0>
    1c60:	48 89 e9             	mov    %rbp,%rcx
    1c63:	e8 98 e3 ff ff       	call   0 <sha2_512_compress>
    1c68:	66 0f 6f 44 24 60    	movdqa 0x60(%rsp),%xmm0
    1c6e:	41 0f 11 04 24       	movups %xmm0,(%r12)
    1c73:	66 0f 6f 44 24 70    	movdqa 0x70(%rsp),%xmm0
    1c79:	41 0f 11 44 24 10    	movups %xmm0,0x10(%r12)
    1c7f:	66 0f 6f 84 24 80 00 	movdqa 0x80(%rsp),%xmm0
    1c86:	00 00 
    1c88:	41 0f 11 44 24 20    	movups %xmm0,0x20(%r12)
    1c8e:	0f 28 b4 24 70 01 00 	movaps 0x170(%rsp),%xmm6
    1c95:	00 
    1c96:	48 81 c4 88 01 00 00 	add    $0x188,%rsp
    1c9d:	5b                   	pop    %rbx
    1c9e:	5e                   	pop    %rsi
    1c9f:	5f                   	pop    %rdi
    1ca0:	5d                   	pop    %rbp
    1ca1:	41 5c                	pop    %r12
    1ca3:	41 5d                	pop    %r13
    1ca5:	41 5e                	pop    %r14
    1ca7:	41 5f                	pop    %r15
    1ca9:	c3                   	ret
    1caa:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
    1cb0:	41 89 f9             	mov    %edi,%r9d
    1cb3:	31 c0                	xor    %eax,%eax
    1cb5:	41 83 e1 c0          	and    $0xffffffc0,%r9d
    1cb9:	41 89 c0             	mov    %eax,%r8d
    1cbc:	83 c0 40             	add    $0x40,%eax
    1cbf:	f3 42 0f 6f 1c 02    	movdqu (%rdx,%r8,1),%xmm3
    1cc5:	f3 42 0f 6f 54 02 10 	movdqu 0x10(%rdx,%r8,1),%xmm2
    1ccc:	f3 42 0f 6f 4c 02 20 	movdqu 0x20(%rdx,%r8,1),%xmm1
    1cd3:	f3 42 0f 6f 44 02 30 	movdqu 0x30(%rdx,%r8,1),%xmm0
    1cda:	42 0f 29 1c 06       	movaps %xmm3,(%rsi,%r8,1)
    1cdf:	42 0f 29 54 06 10    	movaps %xmm2,0x10(%rsi,%r8,1)
    1ce5:	42 0f 29 4c 06 20    	movaps %xmm1,0x20(%rsi,%r8,1)
    1ceb:	42 0f 29 44 06 30    	movaps %xmm0,0x30(%rsi,%r8,1)
    1cf1:	44 39 c8             	cmp    %r9d,%eax
    1cf4:	72 c3                	jb     1cb9 <sha2_384+0x249>
    1cf6:	4c 8d 0c 06          	lea    (%rsi,%rax,1),%r9
    1cfa:	48 01 d0             	add    %rdx,%rax
    1cfd:	e9 a8 fe ff ff       	jmp    1baa <sha2_384+0x13a>
    1d02:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
    1d08:	44 89 c0             	mov    %r8d,%eax
    1d0b:	0f 11 44 01 c0       	movups %xmm0,-0x40(%rcx,%rax,1)
    1d10:	0f 11 44 01 d0       	movups %xmm0,-0x30(%rcx,%rax,1)
    1d15:	0f 11 44 01 e0       	movups %xmm0,-0x20(%rcx,%rax,1)
    1d1a:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    1d1f:	41 8d 40 ff          	lea    -0x1(%r8),%eax
    1d23:	83 f8 40             	cmp    $0x40,%eax
    1d26:	0f 82 11 ff ff ff    	jb     1c3d <sha2_384+0x1cd>
    1d2c:	83 e0 c0             	and    $0xffffffc0,%eax
    1d2f:	31 d2                	xor    %edx,%edx
    1d31:	41 89 d0             	mov    %edx,%r8d
    1d34:	83 c2 40             	add    $0x40,%edx
    1d37:	42 0f 11 04 01       	movups %xmm0,(%rcx,%r8,1)
    1d3c:	42 0f 11 44 01 10    	movups %xmm0,0x10(%rcx,%r8,1)
    1d42:	42 0f 11 44 01 20    	movups %xmm0,0x20(%rcx,%r8,1)
    1d48:	42 0f 11 44 01 30    	movups %xmm0,0x30(%rcx,%r8,1)
    1d4e:	39 c2                	cmp    %eax,%edx
    1d50:	72 df                	jb     1d31 <sha2_384+0x2c1>
    1d52:	e9 e6 fe ff ff       	jmp    1c3d <sha2_384+0x1cd>
    1d57:	66 0f 1f 84 00 00 00 	nopw   0x0(%rax,%rax,1)
    1d5e:	00 00 
    1d60:	c6 84 24 a0 00 00 00 	movb   $0x80,0xa0(%rsp)
    1d67:	80 
    1d68:	41 b8 7f 00 00 00    	mov    $0x7f,%r8d
    1d6e:	48 8d 6c 24 60       	lea    0x60(%rsp),%rbp
    1d73:	48 8d 8c 24 a1 00 00 	lea    0xa1(%rsp),%rcx
    1d7a:	00 
    1d7b:	e9 7b fe ff ff       	jmp    1bfb <sha2_384+0x18b>
    1d80:	c6 01 00             	movb   $0x0,(%rcx)
    1d83:	41 f6 c0 02          	test   $0x2,%r8b
    1d87:	0f 84 b0 fe ff ff    	je     1c3d <sha2_384+0x1cd>
    1d8d:	45 89 c0             	mov    %r8d,%r8d
    1d90:	31 c0                	xor    %eax,%eax
    1d92:	66 42 89 44 01 fe    	mov    %ax,-0x2(%rcx,%r8,1)
    1d98:	e9 a0 fe ff ff       	jmp    1c3d <sha2_384+0x1cd>
    1d9d:	0f 1f 00             	nopl   (%rax)
    1da0:	48 8d b4 24 a0 00 00 	lea    0xa0(%rsp),%rsi
    1da7:	00 
    1da8:	48 89 d0             	mov    %rdx,%rax
    1dab:	49 89 f0             	mov    %rsi,%r8
    1dae:	83 ff 40             	cmp    $0x40,%edi
    1db1:	73 30                	jae    1de3 <sha2_384+0x373>
    1db3:	41 89 f9             	mov    %edi,%r9d
    1db6:	41 83 e1 3f          	and    $0x3f,%r9d
    1dba:	74 15                	je     1dd1 <sha2_384+0x361>
    1dbc:	31 d2                	xor    %edx,%edx
    1dbe:	89 d1                	mov    %edx,%ecx
    1dc0:	83 c2 01             	add    $0x1,%edx
    1dc3:	44 0f b6 14 08       	movzbl (%rax,%rcx,1),%r10d
    1dc8:	45 88 14 08          	mov    %r10b,(%r8,%rcx,1)
    1dcc:	44 39 ca             	cmp    %r9d,%edx
    1dcf:	72 ed                	jb     1dbe <sha2_384+0x34e>
    1dd1:	48 03 bc 24 60 01 00 	add    0x160(%rsp),%rdi
    1dd8:	00 
    1dd9:	48 8d 6c 24 60       	lea    0x60(%rsp),%rbp
    1dde:	e9 e1 fd ff ff       	jmp    1bc4 <sha2_384+0x154>
    1de3:	89 f9                	mov    %edi,%ecx
    1de5:	31 c0                	xor    %eax,%eax
    1de7:	83 e1 c0             	and    $0xffffffc0,%ecx
    1dea:	89 c2                	mov    %eax,%edx
    1dec:	83 c0 40             	add    $0x40,%eax
    1def:	f3 41 0f 6f 1c 16    	movdqu (%r14,%rdx,1),%xmm3
    1df5:	f3 41 0f 6f 54 16 10 	movdqu 0x10(%r14,%rdx,1),%xmm2
    1dfc:	f3 41 0f 6f 4c 16 20 	movdqu 0x20(%r14,%rdx,1),%xmm1
    1e03:	f3 41 0f 6f 44 16 30 	movdqu 0x30(%r14,%rdx,1),%xmm0
    1e0a:	0f 29 1c 16          	movaps %xmm3,(%rsi,%rdx,1)
    1e0e:	0f 29 54 16 10       	movaps %xmm2,0x10(%rsi,%rdx,1)
    1e13:	0f 29 4c 16 20       	movaps %xmm1,0x20(%rsi,%rdx,1)
    1e18:	0f 29 44 16 30       	movaps %xmm0,0x30(%rsi,%rdx,1)
    1e1d:	39 c8                	cmp    %ecx,%eax
    1e1f:	72 c9                	jb     1dea <sha2_384+0x37a>
    1e21:	4c 8d 04 06          	lea    (%rsi,%rax,1),%r8
    1e25:	4c 01 f0             	add    %r14,%rax
    1e28:	eb 89                	jmp    1db3 <sha2_384+0x343>
    1e2a:	0f 11 01             	movups %xmm0,(%rcx)
    1e2d:	0f 11 41 10          	movups %xmm0,0x10(%rcx)
    1e31:	0f 11 44 01 e0       	movups %xmm0,-0x20(%rcx,%rax,1)
    1e36:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    1e3b:	e9 fd fd ff ff       	jmp    1c3d <sha2_384+0x1cd>
    1e40:	0f 11 01             	movups %xmm0,(%rcx)
    1e43:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    1e48:	e9 f0 fd ff ff       	jmp    1c3d <sha2_384+0x1cd>
    1e4d:	48 c7 01 00 00 00 00 	movq   $0x0,(%rcx)
    1e54:	48 c7 44 01 f8 00 00 	movq   $0x0,-0x8(%rcx,%rax,1)
    1e5b:	00 00 
    1e5d:	e9 db fd ff ff       	jmp    1c3d <sha2_384+0x1cd>
    1e62:	c7 01 00 00 00 00    	movl   $0x0,(%rcx)
    1e68:	c7 44 01 fc 00 00 00 	movl   $0x0,-0x4(%rcx,%rax,1)
    1e6f:	00 
    1e70:	e9 c8 fd ff ff       	jmp    1c3d <sha2_384+0x1cd>
    1e75:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
    1e7c:	00 00 00 00 

0000000000001e80 <sha2_512_224>:
    1e80:	41 57                	push   %r15
    1e82:	41 56                	push   %r14
    1e84:	41 55                	push   %r13
    1e86:	41 54                	push   %r12
    1e88:	55                   	push   %rbp
    1e89:	57                   	push   %rdi
    1e8a:	56                   	push   %rsi
    1e8b:	53                   	push   %rbx
    1e8c:	48 81 ec 88 01 00 00 	sub    $0x188,%rsp
    1e93:	0f 29 b4 24 70 01 00 	movaps %xmm6,0x170(%rsp)
    1e9a:	00 
    1e9b:	66 0f 6f 05 b0 00 00 	movdqa 0xb0(%rip),%xmm0        # 1f53 <sha2_512_224+0xd3>
    1ea2:	00 
			1e9f: IMAGE_REL_AMD64_REL32	.rdata
    1ea3:	66 0f 6f 1d 80 00 00 	movdqa 0x80(%rip),%xmm3        # 1f2b <sha2_512_224+0xab>
    1eaa:	00 
			1ea7: IMAGE_REL_AMD64_REL32	.rdata
    1eab:	66 0f 6f 15 90 00 00 	movdqa 0x90(%rip),%xmm2        # 1f43 <sha2_512_224+0xc3>
    1eb2:	00 
			1eaf: IMAGE_REL_AMD64_REL32	.rdata
    1eb3:	66 0f 6f 0d a0 00 00 	movdqa 0xa0(%rip),%xmm1        # 1f5b <sha2_512_224+0xdb>
    1eba:	00 
			1eb7: IMAGE_REL_AMD64_REL32	.rdata
    1ebb:	0f 29 44 24 50       	movaps %xmm0,0x50(%rsp)
    1ec0:	49 89 cc             	mov    %rcx,%r12
    1ec3:	49 89 d6             	mov    %rdx,%r14
    1ec6:	4c 89 c7             	mov    %r8,%rdi
    1ec9:	0f 29 84 24 90 00 00 	movaps %xmm0,0x90(%rsp)
    1ed0:	00 
    1ed1:	66 0f ef c0          	pxor   %xmm0,%xmm0
    1ed5:	0f 29 5c 24 20       	movaps %xmm3,0x20(%rsp)
    1eda:	0f 29 54 24 30       	movaps %xmm2,0x30(%rsp)
    1edf:	0f 29 4c 24 40       	movaps %xmm1,0x40(%rsp)
    1ee4:	0f 29 5c 24 60       	movaps %xmm3,0x60(%rsp)
    1ee9:	0f 29 54 24 70       	movaps %xmm2,0x70(%rsp)
    1eee:	0f 29 8c 24 80 00 00 	movaps %xmm1,0x80(%rsp)
    1ef5:	00 
    1ef6:	0f 29 84 24 60 01 00 	movaps %xmm0,0x160(%rsp)
    1efd:	00 
    1efe:	4d 85 c0             	test   %r8,%r8
    1f01:	0f 84 59 02 00 00    	je     2160 <sha2_512_224+0x2e0>
    1f07:	4c 89 84 24 68 01 00 	mov    %r8,0x168(%rsp)
    1f0e:	00 
    1f0f:	49 83 f8 7f          	cmp    $0x7f,%r8
    1f13:	0f 86 87 02 00 00    	jbe    21a0 <sha2_512_224+0x320>
    1f19:	4d 89 c5             	mov    %r8,%r13
    1f1c:	48 89 d3             	mov    %rdx,%rbx
    1f1f:	48 8d 6c 24 60       	lea    0x60(%rsp),%rbp
    1f24:	49 c1 ed 07          	shr    $0x7,%r13
    1f28:	48 8d b4 24 a0 00 00 	lea    0xa0(%rsp),%rsi
    1f2f:	00 
    1f30:	4d 8d 7d ff          	lea    -0x1(%r13),%r15
    1f34:	49 c1 e5 07          	shl    $0x7,%r13
    1f38:	49 01 d5             	add    %rdx,%r13
    1f3b:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
    1f40:	f3 0f 6f 03          	movdqu (%rbx),%xmm0
    1f44:	48 89 e9             	mov    %rbp,%rcx
    1f47:	48 83 eb 80          	sub    $0xffffffffffffff80,%rbx
    1f4b:	0f 29 06             	movaps %xmm0,(%rsi)
    1f4e:	f3 0f 6f 43 90       	movdqu -0x70(%rbx),%xmm0
    1f53:	0f 29 46 10          	movaps %xmm0,0x10(%rsi)
    1f57:	f3 0f 6f 43 a0       	movdqu -0x60(%rbx),%xmm0
    1f5c:	0f 29 46 20          	movaps %xmm0,0x20(%rsi)
    1f60:	f3 0f 6f 43 b0       	movdqu -0x50(%rbx),%xmm0
    1f65:	0f 29 46 30          	movaps %xmm0,0x30(%rsi)
    1f69:	f3 0f 6f 43 c0       	movdqu -0x40(%rbx),%xmm0
    1f6e:	0f 29 46 40          	movaps %xmm0,0x40(%rsi)
    1f72:	f3 0f 6f 43 d0       	movdqu -0x30(%rbx),%xmm0
    1f77:	0f 29 46 50          	movaps %xmm0,0x50(%rsi)
    1f7b:	f3 0f 6f 43 e0       	movdqu -0x20(%rbx),%xmm0
    1f80:	0f 29 46 60          	movaps %xmm0,0x60(%rsi)
    1f84:	f3 0f 6f 43 f0       	movdqu -0x10(%rbx),%xmm0
    1f89:	0f 29 46 70          	movaps %xmm0,0x70(%rsi)
    1f8d:	e8 6e e0 ff ff       	call   0 <sha2_512_compress>
    1f92:	4c 39 eb             	cmp    %r13,%rbx
    1f95:	75 a9                	jne    1f40 <sha2_512_224+0xc0>
    1f97:	4c 89 f8             	mov    %r15,%rax
    1f9a:	83 e7 7f             	and    $0x7f,%edi
    1f9d:	49 89 f1             	mov    %rsi,%r9
    1fa0:	48 c1 e0 07          	shl    $0x7,%rax
    1fa4:	89 f9                	mov    %edi,%ecx
    1fa6:	49 8d 94 06 80 00 00 	lea    0x80(%r14,%rax,1),%rdx
    1fad:	00 
    1fae:	48 89 d0             	mov    %rdx,%rax
    1fb1:	83 ff 40             	cmp    $0x40,%edi
    1fb4:	0f 83 f6 00 00 00    	jae    20b0 <sha2_512_224+0x230>
    1fba:	83 e1 3f             	and    $0x3f,%ecx
    1fbd:	74 15                	je     1fd4 <sha2_512_224+0x154>
    1fbf:	31 d2                	xor    %edx,%edx
    1fc1:	41 89 d0             	mov    %edx,%r8d
    1fc4:	83 c2 01             	add    $0x1,%edx
    1fc7:	46 0f b6 14 00       	movzbl (%rax,%r8,1),%r10d
    1fcc:	47 88 14 01          	mov    %r10b,(%r9,%r8,1)
    1fd0:	39 ca                	cmp    %ecx,%edx
    1fd2:	72 ed                	jb     1fc1 <sha2_512_224+0x141>
    1fd4:	48 8d 47 01          	lea    0x1(%rdi),%rax
    1fd8:	41 b8 80 00 00 00    	mov    $0x80,%r8d
    1fde:	c6 84 3c a0 00 00 00 	movb   $0x80,0xa0(%rsp,%rdi,1)
    1fe5:	80 
    1fe6:	49 29 c0             	sub    %rax,%r8
    1fe9:	48 8d 0c 06          	lea    (%rsi,%rax,1),%rcx
    1fed:	48 83 f8 70          	cmp    $0x70,%rax
    1ff1:	76 18                	jbe    200b <sha2_512_224+0x18b>
    1ff3:	31 d2                	xor    %edx,%edx
    1ff5:	e8 00 00 00 00       	call   1ffa <sha2_512_224+0x17a>
			1ff6: IMAGE_REL_AMD64_REL32	memset
    1ffa:	48 89 e9             	mov    %rbp,%rcx
    1ffd:	e8 fe df ff ff       	call   0 <sha2_512_compress>
    2002:	48 89 f1             	mov    %rsi,%rcx
    2005:	41 b8 80 00 00 00    	mov    $0x80,%r8d
    200b:	44 89 c0             	mov    %r8d,%eax
    200e:	66 0f ef c0          	pxor   %xmm0,%xmm0
    2012:	41 83 f8 40          	cmp    $0x40,%r8d
    2016:	0f 83 ec 00 00 00    	jae    2108 <sha2_512_224+0x288>
    201c:	41 f6 c0 20          	test   $0x20,%r8b
    2020:	0f 85 04 02 00 00    	jne    222a <sha2_512_224+0x3aa>
    2026:	41 f6 c0 10          	test   $0x10,%r8b
    202a:	0f 85 10 02 00 00    	jne    2240 <sha2_512_224+0x3c0>
    2030:	41 f6 c0 08          	test   $0x8,%r8b
    2034:	0f 85 13 02 00 00    	jne    224d <sha2_512_224+0x3cd>
    203a:	41 f6 c0 04          	test   $0x4,%r8b
    203e:	0f 85 1e 02 00 00    	jne    2262 <sha2_512_224+0x3e2>
    2044:	45 85 c0             	test   %r8d,%r8d
    2047:	0f 85 33 01 00 00    	jne    2180 <sha2_512_224+0x300>
    204d:	48 8b 84 24 68 01 00 	mov    0x168(%rsp),%rax
    2054:	00 
    2055:	48 c1 e0 03          	shl    $0x3,%rax
    2059:	74 15                	je     2070 <sha2_512_224+0x1f0>
    205b:	48 89 ea             	mov    %rbp,%rdx
    205e:	66 90                	xchg   %ax,%ax
    2060:	88 82 bf 00 00 00    	mov    %al,0xbf(%rdx)
    2066:	48 83 ea 01          	sub    $0x1,%rdx
    206a:	48 c1 e8 08          	shr    $0x8,%rax
    206e:	75 f0                	jne    2060 <sha2_512_224+0x1e0>
    2070:	48 89 e9             	mov    %rbp,%rcx
    2073:	e8 88 df ff ff       	call   0 <sha2_512_compress>
    2078:	66 0f 6f 44 24 60    	movdqa 0x60(%rsp),%xmm0
    207e:	41 0f 11 04 24       	movups %xmm0,(%r12)
    2083:	f3 0f 6f 44 24 6c    	movdqu 0x6c(%rsp),%xmm0
    2089:	41 0f 11 44 24 0c    	movups %xmm0,0xc(%r12)
    208f:	0f 28 b4 24 70 01 00 	movaps 0x170(%rsp),%xmm6
    2096:	00 
    2097:	48 81 c4 88 01 00 00 	add    $0x188,%rsp
    209e:	5b                   	pop    %rbx
    209f:	5e                   	pop    %rsi
    20a0:	5f                   	pop    %rdi
    20a1:	5d                   	pop    %rbp
    20a2:	41 5c                	pop    %r12
    20a4:	41 5d                	pop    %r13
    20a6:	41 5e                	pop    %r14
    20a8:	41 5f                	pop    %r15
    20aa:	c3                   	ret
    20ab:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
    20b0:	41 89 f9             	mov    %edi,%r9d
    20b3:	31 c0                	xor    %eax,%eax
    20b5:	41 83 e1 c0          	and    $0xffffffc0,%r9d
    20b9:	41 89 c0             	mov    %eax,%r8d
    20bc:	83 c0 40             	add    $0x40,%eax
    20bf:	f3 42 0f 6f 1c 02    	movdqu (%rdx,%r8,1),%xmm3
    20c5:	f3 42 0f 6f 54 02 10 	movdqu 0x10(%rdx,%r8,1),%xmm2
    20cc:	f3 42 0f 6f 4c 02 20 	movdqu 0x20(%rdx,%r8,1),%xmm1
    20d3:	f3 42 0f 6f 44 02 30 	movdqu 0x30(%rdx,%r8,1),%xmm0
    20da:	42 0f 29 1c 06       	movaps %xmm3,(%rsi,%r8,1)
    20df:	42 0f 29 54 06 10    	movaps %xmm2,0x10(%rsi,%r8,1)
    20e5:	42 0f 29 4c 06 20    	movaps %xmm1,0x20(%rsi,%r8,1)
    20eb:	42 0f 29 44 06 30    	movaps %xmm0,0x30(%rsi,%r8,1)
    20f1:	44 39 c8             	cmp    %r9d,%eax
    20f4:	72 c3                	jb     20b9 <sha2_512_224+0x239>
    20f6:	4c 8d 0c 06          	lea    (%rsi,%rax,1),%r9
    20fa:	48 01 d0             	add    %rdx,%rax
    20fd:	e9 b8 fe ff ff       	jmp    1fba <sha2_512_224+0x13a>
    2102:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
    2108:	44 89 c0             	mov    %r8d,%eax
    210b:	0f 11 44 01 c0       	movups %xmm0,-0x40(%rcx,%rax,1)
    2110:	0f 11 44 01 d0       	movups %xmm0,-0x30(%rcx,%rax,1)
    2115:	0f 11 44 01 e0       	movups %xmm0,-0x20(%rcx,%rax,1)
    211a:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    211f:	41 8d 40 ff          	lea    -0x1(%r8),%eax
    2123:	83 f8 40             	cmp    $0x40,%eax
    2126:	0f 82 21 ff ff ff    	jb     204d <sha2_512_224+0x1cd>
    212c:	83 e0 c0             	and    $0xffffffc0,%eax
    212f:	31 d2                	xor    %edx,%edx
    2131:	41 89 d0             	mov    %edx,%r8d
    2134:	83 c2 40             	add    $0x40,%edx
    2137:	42 0f 11 04 01       	movups %xmm0,(%rcx,%r8,1)
    213c:	42 0f 11 44 01 10    	movups %xmm0,0x10(%rcx,%r8,1)
    2142:	42 0f 11 44 01 20    	movups %xmm0,0x20(%rcx,%r8,1)
    2148:	42 0f 11 44 01 30    	movups %xmm0,0x30(%rcx,%r8,1)
    214e:	39 c2                	cmp    %eax,%edx
    2150:	72 df                	jb     2131 <sha2_512_224+0x2b1>
    2152:	e9 f6 fe ff ff       	jmp    204d <sha2_512_224+0x1cd>
    2157:	66 0f 1f 84 00 00 00 	nopw   0x0(%rax,%rax,1)
    215e:	00 00 
    2160:	c6 84 24 a0 00 00 00 	movb   $0x80,0xa0(%rsp)
    2167:	80 
    2168:	41 b8 7f 00 00 00    	mov    $0x7f,%r8d
    216e:	48 8d 6c 24 60       	lea    0x60(%rsp),%rbp
    2173:	48 8d 8c 24 a1 00 00 	lea    0xa1(%rsp),%rcx
    217a:	00 
    217b:	e9 8b fe ff ff       	jmp    200b <sha2_512_224+0x18b>
    2180:	c6 01 00             	movb   $0x0,(%rcx)
    2183:	41 f6 c0 02          	test   $0x2,%r8b
    2187:	0f 84 c0 fe ff ff    	je     204d <sha2_512_224+0x1cd>
    218d:	45 89 c0             	mov    %r8d,%r8d
    2190:	31 c0                	xor    %eax,%eax
    2192:	66 42 89 44 01 fe    	mov    %ax,-0x2(%rcx,%r8,1)
    2198:	e9 b0 fe ff ff       	jmp    204d <sha2_512_224+0x1cd>
    219d:	0f 1f 00             	nopl   (%rax)
    21a0:	48 8d b4 24 a0 00 00 	lea    0xa0(%rsp),%rsi
    21a7:	00 
    21a8:	48 89 d0             	mov    %rdx,%rax
    21ab:	49 89 f0             	mov    %rsi,%r8
    21ae:	83 ff 40             	cmp    $0x40,%edi
    21b1:	73 30                	jae    21e3 <sha2_512_224+0x363>
    21b3:	41 89 f9             	mov    %edi,%r9d
    21b6:	41 83 e1 3f          	and    $0x3f,%r9d
    21ba:	74 15                	je     21d1 <sha2_512_224+0x351>
    21bc:	31 d2                	xor    %edx,%edx
    21be:	89 d1                	mov    %edx,%ecx
    21c0:	83 c2 01             	add    $0x1,%edx
    21c3:	44 0f b6 14 08       	movzbl (%rax,%rcx,1),%r10d
    21c8:	45 88 14 08          	mov    %r10b,(%r8,%rcx,1)
    21cc:	44 39 ca             	cmp    %r9d,%edx
    21cf:	72 ed                	jb     21be <sha2_512_224+0x33e>
    21d1:	48 03 bc 24 60 01 00 	add    0x160(%rsp),%rdi
    21d8:	00 
    21d9:	48 8d 6c 24 60       	lea    0x60(%rsp),%rbp
    21de:	e9 f1 fd ff ff       	jmp    1fd4 <sha2_512_224+0x154>
    21e3:	89 f9                	mov    %edi,%ecx
    21e5:	31 c0                	xor    %eax,%eax
    21e7:	83 e1 c0             	and    $0xffffffc0,%ecx
    21ea:	89 c2                	mov    %eax,%edx
    21ec:	83 c0 40             	add    $0x40,%eax
    21ef:	f3 41 0f 6f 1c 16    	movdqu (%r14,%rdx,1),%xmm3
    21f5:	f3 41 0f 6f 54 16 10 	movdqu 0x10(%r14,%rdx,1),%xmm2
    21fc:	f3 41 0f 6f 4c 16 20 	movdqu 0x20(%r14,%rdx,1),%xmm1
    2203:	f3 41 0f 6f 44 16 30 	movdqu 0x30(%r14,%rdx,1),%xmm0
    220a:	0f 29 1c 16          	movaps %xmm3,(%rsi,%rdx,1)
    220e:	0f 29 54 16 10       	movaps %xmm2,0x10(%rsi,%rdx,1)
    2213:	0f 29 4c 16 20       	movaps %xmm1,0x20(%rsi,%rdx,1)
    2218:	0f 29 44 16 30       	movaps %xmm0,0x30(%rsi,%rdx,1)
    221d:	39 c8                	cmp    %ecx,%eax
    221f:	72 c9                	jb     21ea <sha2_512_224+0x36a>
    2221:	4c 8d 04 06          	lea    (%rsi,%rax,1),%r8
    2225:	4c 01 f0             	add    %r14,%rax
    2228:	eb 89                	jmp    21b3 <sha2_512_224+0x333>
    222a:	0f 11 01             	movups %xmm0,(%rcx)
    222d:	0f 11 41 10          	movups %xmm0,0x10(%rcx)
    2231:	0f 11 44 01 e0       	movups %xmm0,-0x20(%rcx,%rax,1)
    2236:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    223b:	e9 0d fe ff ff       	jmp    204d <sha2_512_224+0x1cd>
    2240:	0f 11 01             	movups %xmm0,(%rcx)
    2243:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    2248:	e9 00 fe ff ff       	jmp    204d <sha2_512_224+0x1cd>
    224d:	48 c7 01 00 00 00 00 	movq   $0x0,(%rcx)
    2254:	48 c7 44 01 f8 00 00 	movq   $0x0,-0x8(%rcx,%rax,1)
    225b:	00 00 
    225d:	e9 eb fd ff ff       	jmp    204d <sha2_512_224+0x1cd>
    2262:	c7 01 00 00 00 00    	movl   $0x0,(%rcx)
    2268:	c7 44 01 fc 00 00 00 	movl   $0x0,-0x4(%rcx,%rax,1)
    226f:	00 
    2270:	e9 d8 fd ff ff       	jmp    204d <sha2_512_224+0x1cd>
    2275:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
    227c:	00 00 00 00 

0000000000002280 <sha2_512_256>:
    2280:	41 57                	push   %r15
    2282:	41 56                	push   %r14
    2284:	41 55                	push   %r13
    2286:	41 54                	push   %r12
    2288:	55                   	push   %rbp
    2289:	57                   	push   %rdi
    228a:	56                   	push   %rsi
    228b:	53                   	push   %rbx
    228c:	48 81 ec 88 01 00 00 	sub    $0x188,%rsp
    2293:	0f 29 b4 24 70 01 00 	movaps %xmm6,0x170(%rsp)
    229a:	00 
    229b:	66 0f 6f 05 f0 00 00 	movdqa 0xf0(%rip),%xmm0        # 2393 <sha2_512_256+0x113>
    22a2:	00 
			229f: IMAGE_REL_AMD64_REL32	.rdata
    22a3:	66 0f 6f 1d c0 00 00 	movdqa 0xc0(%rip),%xmm3        # 236b <sha2_512_256+0xeb>
    22aa:	00 
			22a7: IMAGE_REL_AMD64_REL32	.rdata
    22ab:	66 0f 6f 15 d0 00 00 	movdqa 0xd0(%rip),%xmm2        # 2383 <sha2_512_256+0x103>
    22b2:	00 
			22af: IMAGE_REL_AMD64_REL32	.rdata
    22b3:	66 0f 6f 0d e0 00 00 	movdqa 0xe0(%rip),%xmm1        # 239b <sha2_512_256+0x11b>
    22ba:	00 
			22b7: IMAGE_REL_AMD64_REL32	.rdata
    22bb:	0f 29 44 24 50       	movaps %xmm0,0x50(%rsp)
    22c0:	49 89 cc             	mov    %rcx,%r12
    22c3:	49 89 d6             	mov    %rdx,%r14
    22c6:	4c 89 c7             	mov    %r8,%rdi
    22c9:	0f 29 84 24 90 00 00 	movaps %xmm0,0x90(%rsp)
    22d0:	00 
    22d1:	66 0f ef c0          	pxor   %xmm0,%xmm0
    22d5:	0f 29 5c 24 20       	movaps %xmm3,0x20(%rsp)
    22da:	0f 29 54 24 30       	movaps %xmm2,0x30(%rsp)
    22df:	0f 29 4c 24 40       	movaps %xmm1,0x40(%rsp)
    22e4:	0f 29 5c 24 60       	movaps %xmm3,0x60(%rsp)
    22e9:	0f 29 54 24 70       	movaps %xmm2,0x70(%rsp)
    22ee:	0f 29 8c 24 80 00 00 	movaps %xmm1,0x80(%rsp)
    22f5:	00 
    22f6:	0f 29 84 24 60 01 00 	movaps %xmm0,0x160(%rsp)
    22fd:	00 
    22fe:	4d 85 c0             	test   %r8,%r8
    2301:	0f 84 59 02 00 00    	je     2560 <sha2_512_256+0x2e0>
    2307:	4c 89 84 24 68 01 00 	mov    %r8,0x168(%rsp)
    230e:	00 
    230f:	49 83 f8 7f          	cmp    $0x7f,%r8
    2313:	0f 86 87 02 00 00    	jbe    25a0 <sha2_512_256+0x320>
    2319:	4d 89 c5             	mov    %r8,%r13
    231c:	48 89 d3             	mov    %rdx,%rbx
    231f:	48 8d 6c 24 60       	lea    0x60(%rsp),%rbp
    2324:	49 c1 ed 07          	shr    $0x7,%r13
    2328:	48 8d b4 24 a0 00 00 	lea    0xa0(%rsp),%rsi
    232f:	00 
    2330:	4d 8d 7d ff          	lea    -0x1(%r13),%r15
    2334:	49 c1 e5 07          	shl    $0x7,%r13
    2338:	49 01 d5             	add    %rdx,%r13
    233b:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
    2340:	f3 0f 6f 03          	movdqu (%rbx),%xmm0
    2344:	48 89 e9             	mov    %rbp,%rcx
    2347:	48 83 eb 80          	sub    $0xffffffffffffff80,%rbx
    234b:	0f 29 06             	movaps %xmm0,(%rsi)
    234e:	f3 0f 6f 43 90       	movdqu -0x70(%rbx),%xmm0
    2353:	0f 29 46 10          	movaps %xmm0,0x10(%rsi)
    2357:	f3 0f 6f 43 a0       	movdqu -0x60(%rbx),%xmm0
    235c:	0f 29 46 20          	movaps %xmm0,0x20(%rsi)
    2360:	f3 0f 6f 43 b0       	movdqu -0x50(%rbx),%xmm0
    2365:	0f 29 46 30          	movaps %xmm0,0x30(%rsi)
    2369:	f3 0f 6f 43 c0       	movdqu -0x40(%rbx),%xmm0
    236e:	0f 29 46 40          	movaps %xmm0,0x40(%rsi)
    2372:	f3 0f 6f 43 d0       	movdqu -0x30(%rbx),%xmm0
    2377:	0f 29 46 50          	movaps %xmm0,0x50(%rsi)
    237b:	f3 0f 6f 43 e0       	movdqu -0x20(%rbx),%xmm0
    2380:	0f 29 46 60          	movaps %xmm0,0x60(%rsi)
    2384:	f3 0f 6f 43 f0       	movdqu -0x10(%rbx),%xmm0
    2389:	0f 29 46 70          	movaps %xmm0,0x70(%rsi)
    238d:	e8 6e dc ff ff       	call   0 <sha2_512_compress>
    2392:	4c 39 eb             	cmp    %r13,%rbx
    2395:	75 a9                	jne    2340 <sha2_512_256+0xc0>
    2397:	4c 89 f8             	mov    %r15,%rax
    239a:	83 e7 7f             	and    $0x7f,%edi
    239d:	49 89 f1             	mov    %rsi,%r9
    23a0:	48 c1 e0 07          	shl    $0x7,%rax
    23a4:	89 f9                	mov    %edi,%ecx
    23a6:	49 8d 94 06 80 00 00 	lea    0x80(%r14,%rax,1),%rdx
    23ad:	00 
    23ae:	48 89 d0             	mov    %rdx,%rax
    23b1:	83 ff 40             	cmp    $0x40,%edi
    23b4:	0f 83 f6 00 00 00    	jae    24b0 <sha2_512_256+0x230>
    23ba:	83 e1 3f             	and    $0x3f,%ecx
    23bd:	74 15                	je     23d4 <sha2_512_256+0x154>
    23bf:	31 d2                	xor    %edx,%edx
    23c1:	41 89 d0             	mov    %edx,%r8d
    23c4:	83 c2 01             	add    $0x1,%edx
    23c7:	46 0f b6 14 00       	movzbl (%rax,%r8,1),%r10d
    23cc:	47 88 14 01          	mov    %r10b,(%r9,%r8,1)
    23d0:	39 ca                	cmp    %ecx,%edx
    23d2:	72 ed                	jb     23c1 <sha2_512_256+0x141>
    23d4:	48 8d 47 01          	lea    0x1(%rdi),%rax
    23d8:	41 b8 80 00 00 00    	mov    $0x80,%r8d
    23de:	c6 84 3c a0 00 00 00 	movb   $0x80,0xa0(%rsp,%rdi,1)
    23e5:	80 
    23e6:	49 29 c0             	sub    %rax,%r8
    23e9:	48 8d 0c 06          	lea    (%rsi,%rax,1),%rcx
    23ed:	48 83 f8 70          	cmp    $0x70,%rax
    23f1:	76 18                	jbe    240b <sha2_512_256+0x18b>
    23f3:	31 d2                	xor    %edx,%edx
    23f5:	e8 00 00 00 00       	call   23fa <sha2_512_256+0x17a>
			23f6: IMAGE_REL_AMD64_REL32	memset
    23fa:	48 89 e9             	mov    %rbp,%rcx
    23fd:	e8 fe db ff ff       	call   0 <sha2_512_compress>
    2402:	48 89 f1             	mov    %rsi,%rcx
    2405:	41 b8 80 00 00 00    	mov    $0x80,%r8d
    240b:	44 89 c0             	mov    %r8d,%eax
    240e:	66 0f ef c0          	pxor   %xmm0,%xmm0
    2412:	41 83 f8 40          	cmp    $0x40,%r8d
    2416:	0f 83 ec 00 00 00    	jae    2508 <sha2_512_256+0x288>
    241c:	41 f6 c0 20          	test   $0x20,%r8b
    2420:	0f 85 04 02 00 00    	jne    262a <sha2_512_256+0x3aa>
    2426:	41 f6 c0 10          	test   $0x10,%r8b
    242a:	0f 85 10 02 00 00    	jne    2640 <sha2_512_256+0x3c0>
    2430:	41 f6 c0 08          	test   $0x8,%r8b
    2434:	0f 85 13 02 00 00    	jne    264d <sha2_512_256+0x3cd>
    243a:	41 f6 c0 04          	test   $0x4,%r8b
    243e:	0f 85 1e 02 00 00    	jne    2662 <sha2_512_256+0x3e2>
    2444:	45 85 c0             	test   %r8d,%r8d
    2447:	0f 85 33 01 00 00    	jne    2580 <sha2_512_256+0x300>
    244d:	48 8b 84 24 68 01 00 	mov    0x168(%rsp),%rax
    2454:	00 
    2455:	48 c1 e0 03          	shl    $0x3,%rax
    2459:	74 15                	je     2470 <sha2_512_256+0x1f0>
    245b:	48 89 ea             	mov    %rbp,%rdx
    245e:	66 90                	xchg   %ax,%ax
    2460:	88 82 bf 00 00 00    	mov    %al,0xbf(%rdx)
    2466:	48 83 ea 01          	sub    $0x1,%rdx
    246a:	48 c1 e8 08          	shr    $0x8,%rax
    246e:	75 f0                	jne    2460 <sha2_512_256+0x1e0>
    2470:	48 89 e9             	mov    %rbp,%rcx
    2473:	e8 88 db ff ff       	call   0 <sha2_512_compress>
    2478:	66 0f 6f 44 24 60    	movdqa 0x60(%rsp),%xmm0
    247e:	41 0f 11 04 24       	movups %xmm0,(%r12)
    2483:	66 0f 6f 44 24 70    	movdqa 0x70(%rsp),%xmm0
    2489:	41 0f 11 44 24 10    	movups %xmm0,0x10(%r12)
    248f:	0f 28 b4 24 70 01 00 	movaps 0x170(%rsp),%xmm6
    2496:	00 
    2497:	48 81 c4 88 01 00 00 	add    $0x188,%rsp
    249e:	5b                   	pop    %rbx
    249f:	5e                   	pop    %rsi
    24a0:	5f                   	pop    %rdi
    24a1:	5d                   	pop    %rbp
    24a2:	41 5c                	pop    %r12
    24a4:	41 5d                	pop    %r13
    24a6:	41 5e                	pop    %r14
    24a8:	41 5f                	pop    %r15
    24aa:	c3                   	ret
    24ab:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
    24b0:	41 89 f9             	mov    %edi,%r9d
    24b3:	31 c0                	xor    %eax,%eax
    24b5:	41 83 e1 c0          	and    $0xffffffc0,%r9d
    24b9:	41 89 c0             	mov    %eax,%r8d
    24bc:	83 c0 40             	add    $0x40,%eax
    24bf:	f3 42 0f 6f 1c 02    	movdqu (%rdx,%r8,1),%xmm3
    24c5:	f3 42 0f 6f 54 02 10 	movdqu 0x10(%rdx,%r8,1),%xmm2
    24cc:	f3 42 0f 6f 4c 02 20 	movdqu 0x20(%rdx,%r8,1),%xmm1
    24d3:	f3 42 0f 6f 44 02 30 	movdqu 0x30(%rdx,%r8,1),%xmm0
    24da:	42 0f 29 1c 06       	movaps %xmm3,(%rsi,%r8,1)
    24df:	42 0f 29 54 06 10    	movaps %xmm2,0x10(%rsi,%r8,1)
    24e5:	42 0f 29 4c 06 20    	movaps %xmm1,0x20(%rsi,%r8,1)
    24eb:	42 0f 29 44 06 30    	movaps %xmm0,0x30(%rsi,%r8,1)
    24f1:	44 39 c8             	cmp    %r9d,%eax
    24f4:	72 c3                	jb     24b9 <sha2_512_256+0x239>
    24f6:	4c 8d 0c 06          	lea    (%rsi,%rax,1),%r9
    24fa:	48 01 d0             	add    %rdx,%rax
    24fd:	e9 b8 fe ff ff       	jmp    23ba <sha2_512_256+0x13a>
    2502:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
    2508:	44 89 c0             	mov    %r8d,%eax
    250b:	0f 11 44 01 c0       	movups %xmm0,-0x40(%rcx,%rax,1)
    2510:	0f 11 44 01 d0       	movups %xmm0,-0x30(%rcx,%rax,1)
    2515:	0f 11 44 01 e0       	movups %xmm0,-0x20(%rcx,%rax,1)
    251a:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    251f:	41 8d 40 ff          	lea    -0x1(%r8),%eax
    2523:	83 f8 40             	cmp    $0x40,%eax
    2526:	0f 82 21 ff ff ff    	jb     244d <sha2_512_256+0x1cd>
    252c:	83 e0 c0             	and    $0xffffffc0,%eax
    252f:	31 d2                	xor    %edx,%edx
    2531:	41 89 d0             	mov    %edx,%r8d
    2534:	83 c2 40             	add    $0x40,%edx
    2537:	42 0f 11 04 01       	movups %xmm0,(%rcx,%r8,1)
    253c:	42 0f 11 44 01 10    	movups %xmm0,0x10(%rcx,%r8,1)
    2542:	42 0f 11 44 01 20    	movups %xmm0,0x20(%rcx,%r8,1)
    2548:	42 0f 11 44 01 30    	movups %xmm0,0x30(%rcx,%r8,1)
    254e:	39 c2                	cmp    %eax,%edx
    2550:	72 df                	jb     2531 <sha2_512_256+0x2b1>
    2552:	e9 f6 fe ff ff       	jmp    244d <sha2_512_256+0x1cd>
    2557:	66 0f 1f 84 00 00 00 	nopw   0x0(%rax,%rax,1)
    255e:	00 00 
    2560:	c6 84 24 a0 00 00 00 	movb   $0x80,0xa0(%rsp)
    2567:	80 
    2568:	41 b8 7f 00 00 00    	mov    $0x7f,%r8d
    256e:	48 8d 6c 24 60       	lea    0x60(%rsp),%rbp
    2573:	48 8d 8c 24 a1 00 00 	lea    0xa1(%rsp),%rcx
    257a:	00 
    257b:	e9 8b fe ff ff       	jmp    240b <sha2_512_256+0x18b>
    2580:	c6 01 00             	movb   $0x0,(%rcx)
    2583:	41 f6 c0 02          	test   $0x2,%r8b
    2587:	0f 84 c0 fe ff ff    	je     244d <sha2_512_256+0x1cd>
    258d:	45 89 c0             	mov    %r8d,%r8d
    2590:	31 c0                	xor    %eax,%eax
    2592:	66 42 89 44 01 fe    	mov    %ax,-0x2(%rcx,%r8,1)
    2598:	e9 b0 fe ff ff       	jmp    244d <sha2_512_256+0x1cd>
    259d:	0f 1f 00             	nopl   (%rax)
    25a0:	48 8d b4 24 a0 00 00 	lea    0xa0(%rsp),%rsi
    25a7:	00 
    25a8:	48 89 d0             	mov    %rdx,%rax
    25ab:	49 89 f0             	mov    %rsi,%r8
    25ae:	83 ff 40             	cmp    $0x40,%edi
    25b1:	73 30                	jae    25e3 <sha2_512_256+0x363>
    25b3:	41 89 f9             	mov    %edi,%r9d
    25b6:	41 83 e1 3f          	and    $0x3f,%r9d
    25ba:	74 15                	je     25d1 <sha2_512_256+0x351>
    25bc:	31 d2                	xor    %edx,%edx
    25be:	89 d1                	mov    %edx,%ecx
    25c0:	83 c2 01             	add    $0x1,%edx
    25c3:	44 0f b6 14 08       	movzbl (%rax,%rcx,1),%r10d
    25c8:	45 88 14 08          	mov    %r10b,(%r8,%rcx,1)
    25cc:	44 39 ca             	cmp    %r9d,%edx
    25cf:	72 ed                	jb     25be <sha2_512_256+0x33e>
    25d1:	48 03 bc 24 60 01 00 	add    0x160(%rsp),%rdi
    25d8:	00 
    25d9:	48 8d 6c 24 60       	lea    0x60(%rsp),%rbp
    25de:	e9 f1 fd ff ff       	jmp    23d4 <sha2_512_256+0x154>
    25e3:	89 f9                	mov    %edi,%ecx
    25e5:	31 c0                	xor    %eax,%eax
    25e7:	83 e1 c0             	and    $0xffffffc0,%ecx
    25ea:	89 c2                	mov    %eax,%edx
    25ec:	83 c0 40             	add    $0x40,%eax
    25ef:	f3 41 0f 6f 1c 16    	movdqu (%r14,%rdx,1),%xmm3
    25f5:	f3 41 0f 6f 54 16 10 	movdqu 0x10(%r14,%rdx,1),%xmm2
    25fc:	f3 41 0f 6f 4c 16 20 	movdqu 0x20(%r14,%rdx,1),%xmm1
    2603:	f3 41 0f 6f 44 16 30 	movdqu 0x30(%r14,%rdx,1),%xmm0
    260a:	0f 29 1c 16          	movaps %xmm3,(%rsi,%rdx,1)
    260e:	0f 29 54 16 10       	movaps %xmm2,0x10(%rsi,%rdx,1)
    2613:	0f 29 4c 16 20       	movaps %xmm1,0x20(%rsi,%rdx,1)
    2618:	0f 29 44 16 30       	movaps %xmm0,0x30(%rsi,%rdx,1)
    261d:	39 c8                	cmp    %ecx,%eax
    261f:	72 c9                	jb     25ea <sha2_512_256+0x36a>
    2621:	4c 8d 04 06          	lea    (%rsi,%rax,1),%r8
    2625:	4c 01 f0             	add    %r14,%rax
    2628:	eb 89                	jmp    25b3 <sha2_512_256+0x333>
    262a:	0f 11 01             	movups %xmm0,(%rcx)
    262d:	0f 11 41 10          	movups %xmm0,0x10(%rcx)
    2631:	0f 11 44 01 e0       	movups %xmm0,-0x20(%rcx,%rax,1)
    2636:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    263b:	e9 0d fe ff ff       	jmp    244d <sha2_512_256+0x1cd>
    2640:	0f 11 01             	movups %xmm0,(%rcx)
    2643:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    2648:	e9 00 fe ff ff       	jmp    244d <sha2_512_256+0x1cd>
    264d:	48 c7 01 00 00 00 00 	movq   $0x0,(%rcx)
    2654:	48 c7 44 01 f8 00 00 	movq   $0x0,-0x8(%rcx,%rax,1)
    265b:	00 00 
    265d:	e9 eb fd ff ff       	jmp    244d <sha2_512_256+0x1cd>
    2662:	c7 01 00 00 00 00    	movl   $0x0,(%rcx)
    2668:	c7 44 01 fc 00 00 00 	movl   $0x0,-0x4(%rcx,%rax,1)
    266f:	00 
    2670:	e9 d8 fd ff ff       	jmp    244d <sha2_512_256+0x1cd>
    2675:	90                   	nop
    2676:	90                   	nop
    2677:	90                   	nop
    2678:	90                   	nop
    2679:	90                   	nop
    267a:	90                   	nop
    267b:	90                   	nop
    267c:	90                   	nop
    267d:	90                   	nop
    267e:	90                   	nop
    267f:	90                   	nop
