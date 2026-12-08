
H:\code\Projects\CryptoLab\audits\independent-2026-12-06\reproductions\ct-gcc-slh_dsa.obj:     file format pe-x86-64


Disassembly of section .text:

0000000000000000 <fors_sign>:
       0:	41 57                	push   %r15
       2:	41 56                	push   %r14
       4:	41 55                	push   %r13
       6:	41 54                	push   %r12
       8:	55                   	push   %rbp
       9:	57                   	push   %rdi
       a:	56                   	push   %rsi
       b:	53                   	push   %rbx
       c:	48 81 ec a8 02 00 00 	sub    $0x2a8,%rsp
      13:	48 8b 31             	mov    (%rcx),%rsi
      16:	8b 46 08             	mov    0x8(%rsi),%eax
      19:	4d 89 c2             	mov    %r8,%r10
      1c:	44 8b 46 1c          	mov    0x1c(%rsi),%r8d
      20:	48 89 44 24 30       	mov    %rax,0x30(%rsp)
      25:	49 89 cc             	mov    %rcx,%r12
      28:	48 89 94 24 f8 02 00 	mov    %rdx,0x2f8(%rsp)
      2f:	00 
      30:	8b 56 18             	mov    0x18(%rsi),%edx
      33:	4d 85 c0             	test   %r8,%r8
      36:	0f 84 42 02 00 00    	je     27e <fors_sign+0x27e>
      3c:	89 d1                	mov    %edx,%ecx
      3e:	41 b9 01 00 00 00    	mov    $0x1,%r9d
      44:	4a 8d 7c 84 50       	lea    0x50(%rsp,%r8,4),%rdi
      49:	45 31 c0             	xor    %r8d,%r8d
      4c:	41 d3 e1             	shl    %cl,%r9d
      4f:	48 8d 5c 24 50       	lea    0x50(%rsp),%rbx
      54:	31 c9                	xor    %ecx,%ecx
      56:	45 8d 59 ff          	lea    -0x1(%r9),%r11d
      5a:	45 31 c9             	xor    %r9d,%r9d
      5d:	eb 15                	jmp    74 <fors_sign+0x74>
      5f:	90                   	nop
      60:	49 83 c1 01          	add    $0x1,%r9
      64:	41 c1 e0 08          	shl    $0x8,%r8d
      68:	83 c1 08             	add    $0x8,%ecx
      6b:	43 0f b6 44 0a ff    	movzbl -0x1(%r10,%r9,1),%eax
      71:	41 01 c0             	add    %eax,%r8d
      74:	39 d1                	cmp    %edx,%ecx
      76:	72 e8                	jb     60 <fors_sign+0x60>
      78:	29 d1                	sub    %edx,%ecx
      7a:	44 89 c0             	mov    %r8d,%eax
      7d:	48 83 c3 04          	add    $0x4,%rbx
      81:	d3 e8                	shr    %cl,%eax
      83:	44 21 d8             	and    %r11d,%eax
      86:	89 43 fc             	mov    %eax,-0x4(%rbx)
      89:	48 39 fb             	cmp    %rdi,%rbx
      8c:	75 e6                	jne    74 <fors_sign+0x74>
      8e:	31 ed                	xor    %ebp,%ebp
      90:	48 89 f0             	mov    %rsi,%rax
      93:	89 d1                	mov    %edx,%ecx
      95:	48 89 ee             	mov    %rbp,%rsi
      98:	48 89 c5             	mov    %rax,%rbp
      9b:	44 8b 6c b4 50       	mov    0x50(%rsp,%rsi,4),%r13d
      a0:	89 f0                	mov    %esi,%eax
      a2:	89 74 24 40          	mov    %esi,0x40(%rsp)
      a6:	45 31 c0             	xor    %r8d,%r8d
      a9:	49 8b 94 24 88 00 00 	mov    0x88(%r12),%rdx
      b0:	00 
      b1:	d3 e0                	shl    %cl,%eax
      b3:	4c 89 e1             	mov    %r12,%rcx
      b6:	44 01 e8             	add    %r13d,%eax
      b9:	0f c8                	bswap  %eax
      bb:	89 42 1c             	mov    %eax,0x1c(%rdx)
      be:	48 8b 94 24 f8 02 00 	mov    0x2f8(%rsp),%rdx
      c5:	00 
      c6:	ff 55 40             	call   *0x40(%rbp)
      c9:	8b 4d 18             	mov    0x18(%rbp),%ecx
      cc:	48 8b 44 24 30       	mov    0x30(%rsp),%rax
      d1:	48 01 84 24 f8 02 00 	add    %rax,0x2f8(%rsp)
      d8:	00 
      d9:	85 c9                	test   %ecx,%ecx
      db:	0f 84 8a 01 00 00    	je     26b <fors_sign+0x26b>
      e1:	44 89 6c 24 44       	mov    %r13d,0x44(%rsp)
      e6:	48 89 74 24 48       	mov    %rsi,0x48(%rsp)
      eb:	31 f6                	xor    %esi,%esi
      ed:	48 89 6c 24 38       	mov    %rbp,0x38(%rsp)
      f2:	4c 89 e5             	mov    %r12,%rbp
      f5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
      fc:	00 00 00 00 
     100:	8b 7c 24 40          	mov    0x40(%rsp),%edi
     104:	29 f1                	sub    %esi,%ecx
     106:	8b 44 24 44          	mov    0x44(%rsp),%eax
     10a:	89 74 24 2c          	mov    %esi,0x2c(%rsp)
     10e:	48 89 ac 24 f0 02 00 	mov    %rbp,0x2f0(%rsp)
     115:	00 
     116:	4c 8b 75 00          	mov    0x0(%rbp),%r14
     11a:	bb ff ff ff ff       	mov    $0xffffffff,%ebx
     11f:	31 ed                	xor    %ebp,%ebp
     121:	d3 e7                	shl    %cl,%edi
     123:	89 f1                	mov    %esi,%ecx
     125:	d3 e8                	shr    %cl,%eax
     127:	83 f0 01             	xor    $0x1,%eax
     12a:	01 c7                	add    %eax,%edi
     12c:	b8 01 00 00 00       	mov    $0x1,%eax
     131:	d3 e0                	shl    %cl,%eax
     133:	d3 e7                	shl    %cl,%edi
     135:	89 44 24 24          	mov    %eax,0x24(%rsp)
     139:	89 7c 24 28          	mov    %edi,0x28(%rsp)
     13d:	48 8b bc 24 f0 02 00 	mov    0x2f0(%rsp),%rdi
     144:	00 
     145:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     14c:	00 00 00 00 
     150:	8b 44 24 28          	mov    0x28(%rsp),%eax
     154:	41 89 ec             	mov    %ebp,%r12d
     157:	41 b8 01 00 00 00    	mov    $0x1,%r8d
     15d:	48 89 f9             	mov    %rdi,%rcx
     160:	8d 73 01             	lea    0x1(%rbx),%esi
     163:	44 8d 2c 28          	lea    (%rax,%rbp,1),%r13d
     167:	48 8b 87 88 00 00 00 	mov    0x88(%rdi),%rax
     16e:	44 89 ea             	mov    %r13d,%edx
     171:	0f ca                	bswap  %edx
     173:	89 50 1c             	mov    %edx,0x1c(%rax)
     176:	89 da                	mov    %ebx,%edx
     178:	48 c1 e2 05          	shl    $0x5,%rdx
     17c:	85 db                	test   %ebx,%ebx
     17e:	48 8d 94 14 e0 00 00 	lea    0xe0(%rsp,%rdx,1),%rdx
     185:	00 
     186:	48 0f 48 94 24 f8 02 	cmovs  0x2f8(%rsp),%rdx
     18d:	00 00 
     18f:	41 ff 56 40          	call   *0x40(%r14)
     193:	41 83 e4 01          	and    $0x1,%r12d
     197:	0f 84 8d 00 00 00    	je     22a <fors_sign+0x22a>
     19d:	48 63 db             	movslq %ebx,%rbx
     1a0:	ba 00 00 00 01       	mov    $0x1000000,%edx
     1a5:	41 89 f1             	mov    %esi,%r9d
     1a8:	48 c1 e3 05          	shl    $0x5,%rbx
     1ac:	4c 8d bc 1c e0 00 00 	lea    0xe0(%rsp,%rbx,1),%r15
     1b3:	00 
     1b4:	48 8b 9c 24 f8 02 00 	mov    0x2f8(%rsp),%rbx
     1bb:	00 
     1bc:	eb 35                	jmp    1f3 <fors_sign+0x1f3>
     1be:	66 90                	xchg   %ax,%ax
     1c0:	41 8d 51 fe          	lea    -0x2(%r9),%edx
     1c4:	48 89 f9             	mov    %rdi,%rcx
     1c7:	4d 89 f9             	mov    %r15,%r9
     1ca:	48 c1 e2 05          	shl    $0x5,%rdx
     1ce:	48 8d 94 14 e0 00 00 	lea    0xe0(%rsp,%rdx,1),%rdx
     1d5:	00 
     1d6:	49 89 d0             	mov    %rdx,%r8
     1d9:	41 ff 56 68          	call   *0x68(%r14)
     1dd:	44 0f a3 e5          	bt     %r12d,%ebp
     1e1:	73 47                	jae    22a <fors_sign+0x22a>
     1e3:	41 83 c4 01          	add    $0x1,%r12d
     1e7:	49 83 ef 20          	sub    $0x20,%r15
     1eb:	41 89 f1             	mov    %esi,%r9d
     1ee:	44 89 e2             	mov    %r12d,%edx
     1f1:	0f ca                	bswap  %edx
     1f3:	4c 8b 87 88 00 00 00 	mov    0x88(%rdi),%r8
     1fa:	44 89 e8             	mov    %r13d,%eax
     1fd:	44 89 e1             	mov    %r12d,%ecx
     200:	41 8d 71 ff          	lea    -0x1(%r9),%esi
     204:	d3 e8                	shr    %cl,%eax
     206:	0f c8                	bswap  %eax
     208:	41 89 50 18          	mov    %edx,0x18(%r8)
     20c:	41 89 40 1c          	mov    %eax,0x1c(%r8)
     210:	85 f6                	test   %esi,%esi
     212:	7f ac                	jg     1c0 <fors_sign+0x1c0>
     214:	4d 89 f9             	mov    %r15,%r9
     217:	49 89 d8             	mov    %rbx,%r8
     21a:	48 89 da             	mov    %rbx,%rdx
     21d:	48 89 f9             	mov    %rdi,%rcx
     220:	41 ff 56 68          	call   *0x68(%r14)
     224:	44 0f a3 e5          	bt     %r12d,%ebp
     228:	72 b9                	jb     1e3 <fors_sign+0x1e3>
     22a:	89 f3                	mov    %esi,%ebx
     22c:	83 c5 01             	add    $0x1,%ebp
     22f:	39 6c 24 24          	cmp    %ebp,0x24(%rsp)
     233:	0f 85 17 ff ff ff    	jne    150 <fors_sign+0x150>
     239:	48 8b 44 24 30       	mov    0x30(%rsp),%rax
     23e:	48 01 84 24 f8 02 00 	add    %rax,0x2f8(%rsp)
     245:	00 
     246:	48 89 fd             	mov    %rdi,%rbp
     249:	48 8b 44 24 38       	mov    0x38(%rsp),%rax
     24e:	8b 74 24 2c          	mov    0x2c(%rsp),%esi
     252:	8b 48 18             	mov    0x18(%rax),%ecx
     255:	83 c6 01             	add    $0x1,%esi
     258:	39 ce                	cmp    %ecx,%esi
     25a:	0f 82 a0 fe ff ff    	jb     100 <fors_sign+0x100>
     260:	48 8b 74 24 48       	mov    0x48(%rsp),%rsi
     265:	49 89 fc             	mov    %rdi,%r12
     268:	48 89 c5             	mov    %rax,%rbp
     26b:	44 8b 45 1c          	mov    0x1c(%rbp),%r8d
     26f:	48 83 c6 01          	add    $0x1,%rsi
     273:	44 39 c6             	cmp    %r8d,%esi
     276:	0f 82 1f fe ff ff    	jb     9b <fors_sign+0x9b>
     27c:	89 ca                	mov    %ecx,%edx
     27e:	48 8b 44 24 30       	mov    0x30(%rsp),%rax
     283:	83 c2 01             	add    $0x1,%edx
     286:	49 0f af c0          	imul   %r8,%rax
     28a:	48 0f af c2          	imul   %rdx,%rax
     28e:	48 81 c4 a8 02 00 00 	add    $0x2a8,%rsp
     295:	5b                   	pop    %rbx
     296:	5e                   	pop    %rsi
     297:	5f                   	pop    %rdi
     298:	5d                   	pop    %rbp
     299:	41 5c                	pop    %r12
     29b:	41 5d                	pop    %r13
     29d:	41 5e                	pop    %r14
     29f:	41 5f                	pop    %r15
     2a1:	c3                   	ret
     2a2:	0f 1f 00             	nopl   (%rax)
     2a5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     2ac:	00 00 00 00 

00000000000002b0 <fors_pk_from_sig>:
     2b0:	41 57                	push   %r15
     2b2:	41 56                	push   %r14
     2b4:	41 55                	push   %r13
     2b6:	41 54                	push   %r12
     2b8:	55                   	push   %rbp
     2b9:	57                   	push   %rdi
     2ba:	56                   	push   %rsi
     2bb:	53                   	push   %rbx
     2bc:	48 81 ec 38 05 00 00 	sub    $0x538,%rsp
     2c3:	4c 8b 39             	mov    (%rcx),%r15
     2c6:	45 8b 6f 08          	mov    0x8(%r15),%r13d
     2ca:	4c 89 cb             	mov    %r9,%rbx
     2cd:	45 8b 4f 1c          	mov    0x1c(%r15),%r9d
     2d1:	49 89 ce             	mov    %rcx,%r14
     2d4:	4c 89 c7             	mov    %r8,%rdi
     2d7:	48 89 94 24 88 05 00 	mov    %rdx,0x588(%rsp)
     2de:	00 
     2df:	4c 8d a4 24 d0 00 00 	lea    0xd0(%rsp),%r12
     2e6:	00 
     2e7:	4d 85 c9             	test   %r9,%r9
     2ea:	0f 84 66 01 00 00    	je     456 <fors_pk_from_sig+0x1a6>
     2f0:	45 8b 47 18          	mov    0x18(%r15),%r8d
     2f4:	bd 01 00 00 00       	mov    $0x1,%ebp
     2f9:	48 8d 74 24 40       	lea    0x40(%rsp),%rsi
     2fe:	31 d2                	xor    %edx,%edx
     300:	4e 8d 4c 8c 40       	lea    0x40(%rsp,%r9,4),%r9
     305:	45 31 db             	xor    %r11d,%r11d
     308:	44 89 c1             	mov    %r8d,%ecx
     30b:	d3 e5                	shl    %cl,%ebp
     30d:	31 c9                	xor    %ecx,%ecx
     30f:	83 ed 01             	sub    $0x1,%ebp
     312:	eb 1e                	jmp    332 <fors_pk_from_sig+0x82>
     314:	90                   	nop
     315:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     31c:	00 00 00 00 
     320:	49 83 c3 01          	add    $0x1,%r11
     324:	c1 e2 08             	shl    $0x8,%edx
     327:	83 c1 08             	add    $0x8,%ecx
     32a:	42 0f b6 44 1b ff    	movzbl -0x1(%rbx,%r11,1),%eax
     330:	01 c2                	add    %eax,%edx
     332:	44 39 c1             	cmp    %r8d,%ecx
     335:	72 e9                	jb     320 <fors_pk_from_sig+0x70>
     337:	44 29 c1             	sub    %r8d,%ecx
     33a:	89 d0                	mov    %edx,%eax
     33c:	48 83 c6 04          	add    $0x4,%rsi
     340:	d3 e8                	shr    %cl,%eax
     342:	21 e8                	and    %ebp,%eax
     344:	89 46 fc             	mov    %eax,-0x4(%rsi)
     347:	49 39 f1             	cmp    %rsi,%r9
     34a:	75 e6                	jne    332 <fors_pk_from_sig+0x82>
     34c:	4c 8d a4 24 d0 00 00 	lea    0xd0(%rsp),%r12
     353:	00 
     354:	31 f6                	xor    %esi,%esi
     356:	44 89 c1             	mov    %r8d,%ecx
     359:	4c 89 64 24 38       	mov    %r12,0x38(%rsp)
     35e:	4c 89 e5             	mov    %r12,%rbp
     361:	49 89 fc             	mov    %rdi,%r12
     364:	90                   	nop
     365:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     36c:	00 00 00 00 
     370:	8b 44 b4 40          	mov    0x40(%rsp,%rsi,4),%eax
     374:	89 f7                	mov    %esi,%edi
     376:	49 8b 96 88 00 00 00 	mov    0x88(%r14),%rdx
     37d:	4d 89 e0             	mov    %r12,%r8
     380:	d3 e7                	shl    %cl,%edi
     382:	4d 01 ec             	add    %r13,%r12
     385:	01 c7                	add    %eax,%edi
     387:	c7 42 18 00 00 00 00 	movl   $0x0,0x18(%rdx)
     38e:	89 f9                	mov    %edi,%ecx
     390:	89 44 24 2c          	mov    %eax,0x2c(%rsp)
     394:	0f c9                	bswap  %ecx
     396:	89 4a 1c             	mov    %ecx,0x1c(%rdx)
     399:	4c 89 f1             	mov    %r14,%rcx
     39c:	48 89 ea             	mov    %rbp,%rdx
     39f:	41 ff 57 60          	call   *0x60(%r15)
     3a3:	41 8b 4f 18          	mov    0x18(%r15),%ecx
     3a7:	85 c9                	test   %ecx,%ecx
     3a9:	0f 84 8c 00 00 00    	je     43b <fors_pk_from_sig+0x18b>
     3af:	4c 89 a4 24 90 05 00 	mov    %r12,0x590(%rsp)
     3b6:	00 
     3b7:	ba 00 00 00 01       	mov    $0x1000000,%edx
     3bc:	4d 89 fc             	mov    %r15,%r12
     3bf:	48 8b 9c 24 90 05 00 	mov    0x590(%rsp),%rbx
     3c6:	00 
     3c7:	48 89 74 24 30       	mov    %rsi,0x30(%rsp)
     3cc:	45 31 ff             	xor    %r15d,%r15d
     3cf:	89 fe                	mov    %edi,%esi
     3d1:	eb 28                	jmp    3fb <fors_pk_from_sig+0x14b>
     3d3:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
     3d8:	49 89 d9             	mov    %rbx,%r9
     3db:	49 89 e8             	mov    %rbp,%r8
     3de:	4c 89 f1             	mov    %r14,%rcx
     3e1:	48 89 ea             	mov    %rbp,%rdx
     3e4:	4c 01 eb             	add    %r13,%rbx
     3e7:	ff d0                	call   *%rax
     3e9:	41 8b 4c 24 18       	mov    0x18(%r12),%ecx
     3ee:	39 cf                	cmp    %ecx,%edi
     3f0:	73 3e                	jae    430 <fors_pk_from_sig+0x180>
     3f2:	41 8d 57 02          	lea    0x2(%r15),%edx
     3f6:	41 89 ff             	mov    %edi,%r15d
     3f9:	0f ca                	bswap  %edx
     3fb:	41 8d 7f 01          	lea    0x1(%r15),%edi
     3ff:	89 f0                	mov    %esi,%eax
     401:	4d 8b 86 88 00 00 00 	mov    0x88(%r14),%r8
     408:	89 f9                	mov    %edi,%ecx
     40a:	d3 e8                	shr    %cl,%eax
     40c:	8b 4c 24 2c          	mov    0x2c(%rsp),%ecx
     410:	41 89 50 18          	mov    %edx,0x18(%r8)
     414:	0f c8                	bswap  %eax
     416:	41 89 40 1c          	mov    %eax,0x1c(%r8)
     41a:	49 8b 44 24 68       	mov    0x68(%r12),%rax
     41f:	44 0f a3 f9          	bt     %r15d,%ecx
     423:	73 b3                	jae    3d8 <fors_pk_from_sig+0x128>
     425:	49 89 e9             	mov    %rbp,%r9
     428:	49 89 d8             	mov    %rbx,%r8
     42b:	eb b1                	jmp    3de <fors_pk_from_sig+0x12e>
     42d:	0f 1f 00             	nopl   (%rax)
     430:	48 8b 74 24 30       	mov    0x30(%rsp),%rsi
     435:	4d 89 e7             	mov    %r12,%r15
     438:	49 89 dc             	mov    %rbx,%r12
     43b:	41 8b 57 1c          	mov    0x1c(%r15),%edx
     43f:	48 83 c6 01          	add    $0x1,%rsi
     443:	4c 01 ed             	add    %r13,%rbp
     446:	39 d6                	cmp    %edx,%esi
     448:	0f 82 22 ff ff ff    	jb     370 <fors_pk_from_sig+0xc0>
     44e:	4c 8b 64 24 38       	mov    0x38(%rsp),%r12
     453:	41 89 d1             	mov    %edx,%r9d
     456:	49 8b 96 88 00 00 00 	mov    0x88(%r14),%rdx
     45d:	4d 0f af cd          	imul   %r13,%r9
     461:	4d 89 e0             	mov    %r12,%r8
     464:	4c 89 f1             	mov    %r14,%rcx
     467:	c7 42 10 00 00 00 04 	movl   $0x4000000,0x10(%rdx)
     46e:	48 c7 42 18 00 00 00 	movq   $0x0,0x18(%rdx)
     475:	00 
     476:	48 8b 94 24 88 05 00 	mov    0x588(%rsp),%rdx
     47d:	00 
     47e:	41 ff 57 70          	call   *0x70(%r15)
     482:	90                   	nop
     483:	48 81 c4 38 05 00 00 	add    $0x538,%rsp
     48a:	5b                   	pop    %rbx
     48b:	5e                   	pop    %rsi
     48c:	5f                   	pop    %rdi
     48d:	5d                   	pop    %rbp
     48e:	41 5c                	pop    %r12
     490:	41 5d                	pop    %r13
     492:	41 5e                	pop    %r14
     494:	41 5f                	pop    %r15
     496:	c3                   	ret
     497:	66 0f 1f 84 00 00 00 	nopw   0x0(%rax,%rax,1)
     49e:	00 00 

00000000000004a0 <split_digest>:
     4a0:	57                   	push   %rdi
     4a1:	56                   	push   %rsi
     4a2:	53                   	push   %rbx
     4a3:	41 8b 41 1c          	mov    0x1c(%r9),%eax
     4a7:	41 0f af 41 18       	imul   0x18(%r9),%eax
     4ac:	83 c0 07             	add    $0x7,%eax
     4af:	c1 e8 03             	shr    $0x3,%eax
     4b2:	49 89 d3             	mov    %rdx,%r11
     4b5:	49 89 ca             	mov    %rcx,%r10
     4b8:	49 8d 34 00          	lea    (%r8,%rax,1),%rsi
     4bc:	41 8b 41 0c          	mov    0xc(%r9),%eax
     4c0:	45 8b 41 14          	mov    0x14(%r9),%r8d
     4c4:	8d 50 07             	lea    0x7(%rax),%edx
     4c7:	31 c0                	xor    %eax,%eax
     4c9:	44 29 c2             	sub    %r8d,%edx
     4cc:	41 83 c0 07          	add    $0x7,%r8d
     4d0:	89 d1                	mov    %edx,%ecx
     4d2:	41 c1 e8 03          	shr    $0x3,%r8d
     4d6:	c1 e9 03             	shr    $0x3,%ecx
     4d9:	74 38                	je     513 <split_digest+0x73>
     4db:	0f b6 06             	movzbl (%rsi),%eax
     4de:	83 f9 01             	cmp    $0x1,%ecx
     4e1:	74 30                	je     513 <split_digest+0x73>
     4e3:	89 cf                	mov    %ecx,%edi
     4e5:	48 8d 56 01          	lea    0x1(%rsi),%rdx
     4e9:	48 01 f7             	add    %rsi,%rdi
     4ec:	66 0f 1f 84 00 00 00 	nopw   0x0(%rax,%rax,1)
     4f3:	00 00 
     4f5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     4fc:	00 00 00 00 
     500:	0f b6 1a             	movzbl (%rdx),%ebx
     503:	48 c1 e0 08          	shl    $0x8,%rax
     507:	48 83 c2 01          	add    $0x1,%rdx
     50b:	48 01 d8             	add    %rbx,%rax
     50e:	48 39 d7             	cmp    %rdx,%rdi
     511:	75 ed                	jne    500 <split_digest+0x60>
     513:	49 89 02             	mov    %rax,(%r10)
     516:	45 85 c0             	test   %r8d,%r8d
     519:	74 3c                	je     557 <split_digest+0xb7>
     51b:	89 ca                	mov    %ecx,%edx
     51d:	48 01 d6             	add    %rdx,%rsi
     520:	0f b6 16             	movzbl (%rsi),%edx
     523:	48 8d 4e 01          	lea    0x1(%rsi),%rcx
     527:	49 8d 1c 30          	lea    (%r8,%rsi,1),%rbx
     52b:	41 83 f8 01          	cmp    $0x1,%r8d
     52f:	74 67                	je     598 <split_digest+0xf8>
     531:	0f 1f 40 00          	nopl   0x0(%rax)
     535:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     53c:	00 00 00 00 
     540:	44 0f b6 01          	movzbl (%rcx),%r8d
     544:	48 c1 e2 08          	shl    $0x8,%rdx
     548:	48 83 c1 01          	add    $0x1,%rcx
     54c:	4c 01 c2             	add    %r8,%rdx
     54f:	48 39 cb             	cmp    %rcx,%rbx
     552:	75 ec                	jne    540 <split_digest+0xa0>
     554:	41 89 d0             	mov    %edx,%r8d
     557:	45 89 03             	mov    %r8d,(%r11)
     55a:	41 8b 59 14          	mov    0x14(%r9),%ebx
     55e:	41 8b 49 0c          	mov    0xc(%r9),%ecx
     562:	29 d9                	sub    %ebx,%ecx
     564:	83 f9 40             	cmp    $0x40,%ecx
     567:	74 13                	je     57c <split_digest+0xdc>
     569:	48 c7 c2 ff ff ff ff 	mov    $0xffffffffffffffff,%rdx
     570:	48 d3 e2             	shl    %cl,%rdx
     573:	48 f7 d2             	not    %rdx
     576:	48 21 c2             	and    %rax,%rdx
     579:	49 89 12             	mov    %rdx,(%r10)
     57c:	89 d9                	mov    %ebx,%ecx
     57e:	b8 01 00 00 00       	mov    $0x1,%eax
     583:	d3 e0                	shl    %cl,%eax
     585:	83 e8 01             	sub    $0x1,%eax
     588:	44 21 c0             	and    %r8d,%eax
     58b:	41 89 03             	mov    %eax,(%r11)
     58e:	5b                   	pop    %rbx
     58f:	5e                   	pop    %rsi
     590:	5f                   	pop    %rdi
     591:	c3                   	ret
     592:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
     598:	44 0f b6 c2          	movzbl %dl,%r8d
     59c:	eb b9                	jmp    557 <split_digest+0xb7>
     59e:	66 90                	xchg   %ax,%ax

00000000000005a0 <wots_csum>:
     5a0:	41 57                	push   %r15
     5a2:	41 56                	push   %r14
     5a4:	41 55                	push   %r13
     5a6:	41 54                	push   %r12
     5a8:	55                   	push   %rbp
     5a9:	57                   	push   %rdi
     5aa:	56                   	push   %rsi
     5ab:	53                   	push   %rbx
     5ac:	48 83 ec 28          	sub    $0x28,%rsp
     5b0:	4c 89 c5             	mov    %r8,%rbp
     5b3:	45 8b 40 08          	mov    0x8(%r8),%r8d
     5b7:	49 89 d3             	mov    %rdx,%r11
     5ba:	31 d2                	xor    %edx,%edx
     5bc:	44 8b 55 20          	mov    0x20(%rbp),%r10d
     5c0:	48 89 ce             	mov    %rcx,%rsi
     5c3:	47 8d 64 c2 ff       	lea    -0x1(%r10,%r8,8),%r12d
     5c8:	44 89 d1             	mov    %r10d,%ecx
     5cb:	41 83 e8 09          	sub    $0x9,%r8d
     5cf:	44 89 e0             	mov    %r12d,%eax
     5d2:	41 f7 f2             	div    %r10d
     5d5:	ba 01 00 00 00       	mov    $0x1,%edx
     5da:	d3 e2                	shl    %cl,%edx
     5dc:	8d 5a ff             	lea    -0x1(%rdx),%ebx
     5df:	41 89 c5             	mov    %eax,%r13d
     5e2:	41 83 f8 7f          	cmp    $0x7f,%r8d
     5e6:	77 0a                	ja     5f2 <wots_csum+0x52>
     5e8:	41 83 fa 04          	cmp    $0x4,%r10d
     5ec:	0f 84 65 02 00 00    	je     857 <wots_csum+0x2b7>
     5f2:	45 89 e8             	mov    %r13d,%r8d
     5f5:	44 0f af c3          	imul   %ebx,%r8d
     5f9:	44 39 c2             	cmp    %r8d,%edx
     5fc:	0f 83 45 02 00 00    	jae    847 <wots_csum+0x2a7>
     602:	b8 01 00 00 00       	mov    $0x1,%eax
     607:	44 89 d1             	mov    %r10d,%ecx
     60a:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
     610:	d3 e2                	shl    %cl,%edx
     612:	83 c0 01             	add    $0x1,%eax
     615:	44 39 c2             	cmp    %r8d,%edx
     618:	72 f6                	jb     610 <wots_csum+0x70>
     61a:	41 89 ca             	mov    %ecx,%r10d
     61d:	41 89 c7             	mov    %eax,%r15d
     620:	45 89 ee             	mov    %r13d,%r14d
     623:	4d 85 f6             	test   %r14,%r14
     626:	0f 84 f5 01 00 00    	je     821 <wots_csum+0x281>
     62c:	4c 89 74 24 08       	mov    %r14,0x8(%rsp)
     631:	49 89 f0             	mov    %rsi,%r8
     634:	4a 8d 3c b6          	lea    (%rsi,%r14,4),%rdi
     638:	31 d2                	xor    %edx,%edx
     63a:	31 c9                	xor    %ecx,%ecx
     63c:	45 31 c9             	xor    %r9d,%r9d
     63f:	eb 32                	jmp    673 <wots_csum+0xd3>
     641:	66 0f 1f 84 00 00 00 	nopw   0x0(%rax,%rax,1)
     648:	00 00 
     64a:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     651:	00 00 00 00 
     655:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     65c:	00 00 00 00 
     660:	49 83 c1 01          	add    $0x1,%r9
     664:	c1 e2 08             	shl    $0x8,%edx
     667:	83 c1 08             	add    $0x8,%ecx
     66a:	47 0f b6 74 0b ff    	movzbl -0x1(%r11,%r9,1),%r14d
     670:	44 01 f2             	add    %r14d,%edx
     673:	44 39 d1             	cmp    %r10d,%ecx
     676:	72 e8                	jb     660 <wots_csum+0xc0>
     678:	44 29 d1             	sub    %r10d,%ecx
     67b:	41 89 d6             	mov    %edx,%r14d
     67e:	49 83 c0 04          	add    $0x4,%r8
     682:	41 d3 ee             	shr    %cl,%r14d
     685:	41 21 de             	and    %ebx,%r14d
     688:	45 89 70 fc          	mov    %r14d,-0x4(%r8)
     68c:	4c 39 c7             	cmp    %r8,%rdi
     68f:	75 e2                	jne    673 <wots_csum+0xd3>
     691:	44 8b 4d 20          	mov    0x20(%rbp),%r9d
     695:	bb 01 00 00 00       	mov    $0x1,%ebx
     69a:	4c 8b 74 24 08       	mov    0x8(%rsp),%r14
     69f:	44 89 c9             	mov    %r9d,%ecx
     6a2:	41 0f af c1          	imul   %r9d,%eax
     6a6:	d3 e3                	shl    %cl,%ebx
     6a8:	83 eb 01             	sub    $0x1,%ebx
     6ab:	45 39 d4             	cmp    %r10d,%r12d
     6ae:	0f 82 8c 01 00 00    	jb     840 <wots_csum+0x2a0>
     6b4:	89 c1                	mov    %eax,%ecx
     6b6:	41 8d 55 ff          	lea    -0x1(%r13),%edx
     6ba:	f7 d9                	neg    %ecx
     6bc:	83 e1 07             	and    $0x7,%ecx
     6bf:	83 fa 02             	cmp    $0x2,%edx
     6c2:	0f 86 9f 01 00 00    	jbe    867 <wots_csum+0x2c7>
     6c8:	45 89 ea             	mov    %r13d,%r10d
     6cb:	66 0f 6e e3          	movd   %ebx,%xmm4
     6cf:	66 0f ef c0          	pxor   %xmm0,%xmm0
     6d3:	48 89 f2             	mov    %rsi,%rdx
     6d6:	41 c1 ea 02          	shr    $0x2,%r10d
     6da:	45 89 d0             	mov    %r10d,%r8d
     6dd:	49 c1 e0 04          	shl    $0x4,%r8
     6e1:	49 01 f0             	add    %rsi,%r8
     6e4:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
     6ea:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     6f1:	00 00 00 00 
     6f5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     6fc:	00 00 00 00 
     700:	f3 0f 6f 1a          	movdqu (%rdx),%xmm3
     704:	66 0f 70 cc 00       	pshufd $0x0,%xmm4,%xmm1
     709:	48 83 c2 10          	add    $0x10,%rdx
     70d:	66 0f fa cb          	psubd  %xmm3,%xmm1
     711:	66 0f fe c1          	paddd  %xmm1,%xmm0
     715:	49 39 d0             	cmp    %rdx,%r8
     718:	75 e6                	jne    700 <wots_csum+0x160>
     71a:	66 0f 6f c8          	movdqa %xmm0,%xmm1
     71e:	46 8d 04 95 00 00 00 	lea    0x0(,%r10,4),%r8d
     725:	00 
     726:	66 0f 73 d9 08       	psrldq $0x8,%xmm1
     72b:	66 0f fe c1          	paddd  %xmm1,%xmm0
     72f:	66 0f 6f c8          	movdqa %xmm0,%xmm1
     733:	66 0f 73 d9 04       	psrldq $0x4,%xmm1
     738:	66 0f fe c1          	paddd  %xmm1,%xmm0
     73c:	66 0f 7e c2          	movd   %xmm0,%edx
     740:	45 39 c5             	cmp    %r8d,%r13d
     743:	74 29                	je     76e <wots_csum+0x1ce>
     745:	45 89 c2             	mov    %r8d,%r10d
     748:	01 da                	add    %ebx,%edx
     74a:	42 2b 14 96          	sub    (%rsi,%r10,4),%edx
     74e:	45 8d 50 01          	lea    0x1(%r8),%r10d
     752:	45 39 ea             	cmp    %r13d,%r10d
     755:	73 17                	jae    76e <wots_csum+0x1ce>
     757:	42 2b 14 96          	sub    (%rsi,%r10,4),%edx
     75b:	41 83 c0 02          	add    $0x2,%r8d
     75f:	01 da                	add    %ebx,%edx
     761:	45 39 e8             	cmp    %r13d,%r8d
     764:	73 08                	jae    76e <wots_csum+0x1ce>
     766:	89 df                	mov    %ebx,%edi
     768:	42 2b 3c 86          	sub    (%rsi,%r8,4),%edi
     76c:	01 fa                	add    %edi,%edx
     76e:	d3 e2                	shl    %cl,%edx
     770:	44 8d 40 07          	lea    0x7(%rax),%r8d
     774:	c7 44 24 1c 00 00 00 	movl   $0x0,0x1c(%rsp)
     77b:	00 
     77c:	41 c1 e8 03          	shr    $0x3,%r8d
     780:	74 31                	je     7b3 <wots_csum+0x213>
     782:	44 89 c1             	mov    %r8d,%ecx
     785:	83 e9 01             	sub    $0x1,%ecx
     788:	74 25                	je     7af <wots_csum+0x20f>
     78a:	89 c9                	mov    %ecx,%ecx
     78c:	41 83 e8 02          	sub    $0x2,%r8d
     790:	48 8d 44 0c 1c       	lea    0x1c(%rsp,%rcx,1),%rax
     795:	48 8d 4c 0c 1b       	lea    0x1b(%rsp,%rcx,1),%rcx
     79a:	4c 29 c1             	sub    %r8,%rcx
     79d:	0f 1f 00             	nopl   (%rax)
     7a0:	88 10                	mov    %dl,(%rax)
     7a2:	48 83 e8 01          	sub    $0x1,%rax
     7a6:	48 c1 ea 08          	shr    $0x8,%rdx
     7aa:	48 39 c1             	cmp    %rax,%rcx
     7ad:	75 f1                	jne    7a0 <wots_csum+0x200>
     7af:	88 54 24 1c          	mov    %dl,0x1c(%rsp)
     7b3:	4d 85 ff             	test   %r15,%r15
     7b6:	74 58                	je     810 <wots_csum+0x270>
     7b8:	4e 8d 1c b6          	lea    (%rsi,%r14,4),%r11
     7bc:	4d 01 fe             	add    %r15,%r14
     7bf:	31 c0                	xor    %eax,%eax
     7c1:	31 c9                	xor    %ecx,%ecx
     7c3:	4a 8d 34 b6          	lea    (%rsi,%r14,4),%rsi
     7c7:	31 d2                	xor    %edx,%edx
     7c9:	4c 8d 54 24 1b       	lea    0x1b(%rsp),%r10
     7ce:	eb 22                	jmp    7f2 <wots_csum+0x252>
     7d0:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
     7d5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     7dc:	00 00 00 00 
     7e0:	48 83 c2 01          	add    $0x1,%rdx
     7e4:	c1 e0 08             	shl    $0x8,%eax
     7e7:	83 c1 08             	add    $0x8,%ecx
     7ea:	45 0f b6 04 12       	movzbl (%r10,%rdx,1),%r8d
     7ef:	44 01 c0             	add    %r8d,%eax
     7f2:	44 39 c9             	cmp    %r9d,%ecx
     7f5:	72 e9                	jb     7e0 <wots_csum+0x240>
     7f7:	44 29 c9             	sub    %r9d,%ecx
     7fa:	41 89 c0             	mov    %eax,%r8d
     7fd:	49 83 c3 04          	add    $0x4,%r11
     801:	41 d3 e8             	shr    %cl,%r8d
     804:	41 21 d8             	and    %ebx,%r8d
     807:	45 89 43 fc          	mov    %r8d,-0x4(%r11)
     80b:	49 39 f3             	cmp    %rsi,%r11
     80e:	75 e2                	jne    7f2 <wots_csum+0x252>
     810:	48 83 c4 28          	add    $0x28,%rsp
     814:	5b                   	pop    %rbx
     815:	5e                   	pop    %rsi
     816:	5f                   	pop    %rdi
     817:	5d                   	pop    %rbp
     818:	41 5c                	pop    %r12
     81a:	41 5d                	pop    %r13
     81c:	41 5e                	pop    %r14
     81e:	41 5f                	pop    %r15
     820:	c3                   	ret
     821:	41 0f af c2          	imul   %r10d,%eax
     825:	45 39 d4             	cmp    %r10d,%r12d
     828:	72 13                	jb     83d <wots_csum+0x29d>
     82a:	89 c1                	mov    %eax,%ecx
     82c:	89 da                	mov    %ebx,%edx
     82e:	45 89 d1             	mov    %r10d,%r9d
     831:	2b 16                	sub    (%rsi),%edx
     833:	f7 d9                	neg    %ecx
     835:	83 e1 07             	and    $0x7,%ecx
     838:	e9 31 ff ff ff       	jmp    76e <wots_csum+0x1ce>
     83d:	45 89 d1             	mov    %r10d,%r9d
     840:	31 d2                	xor    %edx,%edx
     842:	e9 29 ff ff ff       	jmp    770 <wots_csum+0x1d0>
     847:	41 bf 01 00 00 00    	mov    $0x1,%r15d
     84d:	b8 01 00 00 00       	mov    $0x1,%eax
     852:	e9 c9 fd ff ff       	jmp    620 <wots_csum+0x80>
     857:	41 bf 03 00 00 00    	mov    $0x3,%r15d
     85d:	b8 03 00 00 00       	mov    $0x3,%eax
     862:	e9 b9 fd ff ff       	jmp    620 <wots_csum+0x80>
     867:	45 31 c0             	xor    %r8d,%r8d
     86a:	31 d2                	xor    %edx,%edx
     86c:	e9 d4 fe ff ff       	jmp    745 <wots_csum+0x1a5>
     871:	0f 1f 40 00          	nopl   0x0(%rax)
     875:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     87c:	00 00 00 00 

0000000000000880 <wots_pk_from_sig>:
     880:	41 57                	push   %r15
     882:	41 56                	push   %r14
     884:	41 55                	push   %r13
     886:	41 54                	push   %r12
     888:	55                   	push   %rbp
     889:	57                   	push   %rdi
     88a:	56                   	push   %rsi
     88b:	53                   	push   %rbx
     88c:	48 81 ec b8 09 00 00 	sub    $0x9b8,%rsp
     893:	48 8b 31             	mov    (%rcx),%rsi
     896:	44 8b 66 08          	mov    0x8(%rsi),%r12d
     89a:	48 8d 7c 24 40       	lea    0x40(%rsp),%rdi
     89f:	48 89 94 24 08 0a 00 	mov    %rdx,0xa08(%rsp)
     8a6:	00 
     8a7:	49 89 ce             	mov    %rcx,%r14
     8aa:	4c 89 ca             	mov    %r9,%rdx
     8ad:	48 89 f9             	mov    %rdi,%rcx
     8b0:	4c 89 c3             	mov    %r8,%rbx
     8b3:	49 89 f0             	mov    %rsi,%r8
     8b6:	e8 e5 fc ff ff       	call   5a0 <wots_csum>
     8bb:	8b 4e 20             	mov    0x20(%rsi),%ecx
     8be:	31 d2                	xor    %edx,%edx
     8c0:	42 8d 44 e1 ff       	lea    -0x1(%rcx,%r12,8),%eax
     8c5:	f7 f1                	div    %ecx
     8c7:	ba 01 00 00 00       	mov    $0x1,%edx
     8cc:	d3 e2                	shl    %cl,%edx
     8ce:	41 89 d0             	mov    %edx,%r8d
     8d1:	8d 52 ff             	lea    -0x1(%rdx),%edx
     8d4:	89 54 24 34          	mov    %edx,0x34(%rsp)
     8d8:	41 89 c7             	mov    %eax,%r15d
     8db:	8b 46 08             	mov    0x8(%rsi),%eax
     8de:	8d 50 f7             	lea    -0x9(%rax),%edx
     8e1:	83 fa 7f             	cmp    $0x7f,%edx
     8e4:	77 09                	ja     8ef <wots_pk_from_sig+0x6f>
     8e6:	83 f9 04             	cmp    $0x4,%ecx
     8e9:	0f 84 e3 00 00 00    	je     9d2 <wots_pk_from_sig+0x152>
     8ef:	8d 44 c1 ff          	lea    -0x1(%rcx,%rax,8),%eax
     8f3:	31 d2                	xor    %edx,%edx
     8f5:	f7 f1                	div    %ecx
     8f7:	44 89 c2             	mov    %r8d,%edx
     8fa:	41 b8 01 00 00 00    	mov    $0x1,%r8d
     900:	0f af 44 24 34       	imul   0x34(%rsp),%eax
     905:	39 c2                	cmp    %eax,%edx
     907:	73 11                	jae    91a <wots_pk_from_sig+0x9a>
     909:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
     910:	d3 e2                	shl    %cl,%edx
     912:	41 83 c0 01          	add    $0x1,%r8d
     916:	39 c2                	cmp    %eax,%edx
     918:	72 f6                	jb     910 <wots_pk_from_sig+0x90>
     91a:	45 01 c7             	add    %r8d,%r15d
     91d:	0f 84 9d 00 00 00    	je     9c0 <wots_pk_from_sig+0x140>
     923:	48 8d 84 24 50 01 00 	lea    0x150(%rsp),%rax
     92a:	00 
     92b:	49 89 dd             	mov    %rbx,%r13
     92e:	45 89 ff             	mov    %r15d,%r15d
     931:	31 db                	xor    %ebx,%ebx
     933:	48 89 44 24 38       	mov    %rax,0x38(%rsp)
     938:	48 89 c5             	mov    %rax,%rbp
     93b:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
     940:	49 8b 86 88 00 00 00 	mov    0x88(%r14),%rax
     947:	89 d9                	mov    %ebx,%ecx
     949:	44 8b 0c 9f          	mov    (%rdi,%rbx,4),%r9d
     94d:	4d 89 e8             	mov    %r13,%r8
     950:	c1 e1 18             	shl    $0x18,%ecx
     953:	48 83 c3 01          	add    $0x1,%rbx
     957:	48 89 ea             	mov    %rbp,%rdx
     95a:	4d 01 e5             	add    %r12,%r13
     95d:	89 48 18             	mov    %ecx,0x18(%rax)
     960:	8b 44 24 34          	mov    0x34(%rsp),%eax
     964:	4c 89 f1             	mov    %r14,%rcx
     967:	4c 01 e5             	add    %r12,%rbp
     96a:	44 29 c8             	sub    %r9d,%eax
     96d:	89 44 24 20          	mov    %eax,0x20(%rsp)
     971:	ff 56 30             	call   *0x30(%rsi)
     974:	4c 39 fb             	cmp    %r15,%rbx
     977:	75 c7                	jne    940 <wots_pk_from_sig+0xc0>
     979:	49 0f af dc          	imul   %r12,%rbx
     97d:	49 89 d9             	mov    %rbx,%r9
     980:	49 8b 86 88 00 00 00 	mov    0x88(%r14),%rax
     987:	4c 8b 44 24 38       	mov    0x38(%rsp),%r8
     98c:	4c 89 f1             	mov    %r14,%rcx
     98f:	48 8b 94 24 08 0a 00 	mov    0xa08(%rsp),%rdx
     996:	00 
     997:	c7 40 10 00 00 00 01 	movl   $0x1000000,0x10(%rax)
     99e:	48 c7 40 18 00 00 00 	movq   $0x0,0x18(%rax)
     9a5:	00 
     9a6:	ff 56 70             	call   *0x70(%rsi)
     9a9:	90                   	nop
     9aa:	48 81 c4 b8 09 00 00 	add    $0x9b8,%rsp
     9b1:	5b                   	pop    %rbx
     9b2:	5e                   	pop    %rsi
     9b3:	5f                   	pop    %rdi
     9b4:	5d                   	pop    %rbp
     9b5:	41 5c                	pop    %r12
     9b7:	41 5d                	pop    %r13
     9b9:	41 5e                	pop    %r14
     9bb:	41 5f                	pop    %r15
     9bd:	c3                   	ret
     9be:	66 90                	xchg   %ax,%ax
     9c0:	48 8d 84 24 50 01 00 	lea    0x150(%rsp),%rax
     9c7:	00 
     9c8:	45 31 c9             	xor    %r9d,%r9d
     9cb:	48 89 44 24 38       	mov    %rax,0x38(%rsp)
     9d0:	eb ae                	jmp    980 <wots_pk_from_sig+0x100>
     9d2:	41 b8 03 00 00 00    	mov    $0x3,%r8d
     9d8:	e9 3d ff ff ff       	jmp    91a <wots_pk_from_sig+0x9a>
     9dd:	0f 1f 00             	nopl   (%rax)

00000000000009e0 <wots_sign.isra.0>:
     9e0:	41 56                	push   %r14
     9e2:	41 55                	push   %r13
     9e4:	41 54                	push   %r12
     9e6:	55                   	push   %rbp
     9e7:	57                   	push   %rdi
     9e8:	56                   	push   %rsi
     9e9:	53                   	push   %rbx
     9ea:	48 81 ec 30 01 00 00 	sub    $0x130,%rsp
     9f1:	4c 8b 21             	mov    (%rcx),%r12
     9f4:	45 8b 74 24 08       	mov    0x8(%r12),%r14d
     9f9:	48 89 cd             	mov    %rcx,%rbp
     9fc:	41 8b 4c 24 20       	mov    0x20(%r12),%ecx
     a01:	48 89 d6             	mov    %rdx,%rsi
     a04:	31 d2                	xor    %edx,%edx
     a06:	4d 89 c2             	mov    %r8,%r10
     a09:	42 8d 44 f1 ff       	lea    -0x1(%rcx,%r14,8),%eax
     a0e:	f7 f1                	div    %ecx
     a10:	41 89 c5             	mov    %eax,%r13d
     a13:	41 8d 46 f7          	lea    -0x9(%r14),%eax
     a17:	83 f8 7f             	cmp    $0x7f,%eax
     a1a:	77 09                	ja     a25 <wots_sign.isra.0+0x45>
     a1c:	83 f9 04             	cmp    $0x4,%ecx
     a1f:	0f 84 87 00 00 00    	je     aac <wots_sign.isra.0+0xcc>
     a25:	ba 01 00 00 00       	mov    $0x1,%edx
     a2a:	bb 01 00 00 00       	mov    $0x1,%ebx
     a2f:	d3 e2                	shl    %cl,%edx
     a31:	44 8d 4a ff          	lea    -0x1(%rdx),%r9d
     a35:	45 0f af cd          	imul   %r13d,%r9d
     a39:	44 39 ca             	cmp    %r9d,%edx
     a3c:	73 0c                	jae    a4a <wots_sign.isra.0+0x6a>
     a3e:	66 90                	xchg   %ax,%ax
     a40:	d3 e2                	shl    %cl,%edx
     a42:	83 c3 01             	add    $0x1,%ebx
     a45:	44 39 ca             	cmp    %r9d,%edx
     a48:	72 f6                	jb     a40 <wots_sign.isra.0+0x60>
     a4a:	4d 89 e0             	mov    %r12,%r8
     a4d:	4c 89 d2             	mov    %r10,%rdx
     a50:	48 8d 4c 24 20       	lea    0x20(%rsp),%rcx
     a55:	e8 46 fb ff ff       	call   5a0 <wots_csum>
     a5a:	41 01 dd             	add    %ebx,%r13d
     a5d:	74 3b                	je     a9a <wots_sign.isra.0+0xba>
     a5f:	48 8d 5c 24 20       	lea    0x20(%rsp),%rbx
     a64:	45 89 ed             	mov    %r13d,%r13d
     a67:	31 ff                	xor    %edi,%edi
     a69:	4e 8d 2c ab          	lea    (%rbx,%r13,4),%r13
     a6d:	0f 1f 00             	nopl   (%rax)
     a70:	48 8b 85 88 00 00 00 	mov    0x88(%rbp),%rax
     a77:	44 8b 03             	mov    (%rbx),%r8d
     a7a:	48 89 f2             	mov    %rsi,%rdx
     a7d:	48 89 e9             	mov    %rbp,%rcx
     a80:	48 83 c3 04          	add    $0x4,%rbx
     a84:	4c 01 f6             	add    %r14,%rsi
     a87:	89 78 18             	mov    %edi,0x18(%rax)
     a8a:	81 c7 00 00 00 01    	add    $0x1000000,%edi
     a90:	41 ff 54 24 38       	call   *0x38(%r12)
     a95:	4c 39 eb             	cmp    %r13,%rbx
     a98:	75 d6                	jne    a70 <wots_sign.isra.0+0x90>
     a9a:	48 81 c4 30 01 00 00 	add    $0x130,%rsp
     aa1:	5b                   	pop    %rbx
     aa2:	5e                   	pop    %rsi
     aa3:	5f                   	pop    %rdi
     aa4:	5d                   	pop    %rbp
     aa5:	41 5c                	pop    %r12
     aa7:	41 5d                	pop    %r13
     aa9:	41 5e                	pop    %r14
     aab:	c3                   	ret
     aac:	bb 03 00 00 00       	mov    $0x3,%ebx
     ab1:	eb 97                	jmp    a4a <wots_sign.isra.0+0x6a>
     ab3:	66 90                	xchg   %ax,%ax
     ab5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     abc:	00 00 00 00 

0000000000000ac0 <xmss_pk_from_sig>:
     ac0:	41 57                	push   %r15
     ac2:	41 56                	push   %r14
     ac4:	41 55                	push   %r13
     ac6:	41 54                	push   %r12
     ac8:	55                   	push   %rbp
     ac9:	57                   	push   %rdi
     aca:	56                   	push   %rsi
     acb:	53                   	push   %rbx
     acc:	48 83 ec 28          	sub    $0x28,%rsp
     ad0:	4c 8b 31             	mov    (%rcx),%r14
     ad3:	48 8b 81 88 00 00 00 	mov    0x88(%rcx),%rax
     ada:	45 8b 6e 08          	mov    0x8(%r14),%r13d
     ade:	c7 40 10 00 00 00 00 	movl   $0x0,0x10(%rax)
     ae5:	48 c7 40 18 00 00 00 	movq   $0x0,0x18(%rax)
     aec:	00 
     aed:	48 89 d5             	mov    %rdx,%rbp
     af0:	44 89 c2             	mov    %r8d,%edx
     af3:	4d 89 cf             	mov    %r9,%r15
     af6:	45 89 c4             	mov    %r8d,%r12d
     af9:	0f ca                	bswap  %edx
     afb:	89 50 14             	mov    %edx,0x14(%rax)
     afe:	4d 89 f8             	mov    %r15,%r8
     b01:	48 89 ea             	mov    %rbp,%rdx
     b04:	4c 8b 8c 24 90 00 00 	mov    0x90(%rsp),%r9
     b0b:	00 
     b0c:	48 89 cf             	mov    %rcx,%rdi
     b0f:	e8 6c fd ff ff       	call   880 <wots_pk_from_sig>
     b14:	45 8b 46 08          	mov    0x8(%r14),%r8d
     b18:	41 8b 4e 20          	mov    0x20(%r14),%ecx
     b1c:	31 d2                	xor    %edx,%edx
     b1e:	4c 8b 97 88 00 00 00 	mov    0x88(%rdi),%r10
     b25:	66 0f 6f 05 00 00 00 	movdqa 0x0(%rip),%xmm0        # b2d <xmss_pk_from_sig+0x6d>
     b2c:	00 
			b29: IMAGE_REL_AMD64_REL32	.rdata
     b2d:	42 8d 44 c1 ff       	lea    -0x1(%rcx,%r8,8),%eax
     b32:	41 83 e8 09          	sub    $0x9,%r8d
     b36:	f7 f1                	div    %ecx
     b38:	41 0f 11 42 10       	movups %xmm0,0x10(%r10)
     b3d:	41 83 f8 7f          	cmp    $0x7f,%r8d
     b41:	77 09                	ja     b4c <xmss_pk_from_sig+0x8c>
     b43:	83 f9 04             	cmp    $0x4,%ecx
     b46:	0f 84 bc 00 00 00    	je     c08 <xmss_pk_from_sig+0x148>
     b4c:	ba 01 00 00 00       	mov    $0x1,%edx
     b51:	41 b8 01 00 00 00    	mov    $0x1,%r8d
     b57:	d3 e2                	shl    %cl,%edx
     b59:	44 8d 4a ff          	lea    -0x1(%rdx),%r9d
     b5d:	44 0f af c8          	imul   %eax,%r9d
     b61:	44 39 ca             	cmp    %r9d,%edx
     b64:	73 15                	jae    b7b <xmss_pk_from_sig+0xbb>
     b66:	66 2e 0f 1f 84 00 00 	cs nopw 0x0(%rax,%rax,1)
     b6d:	00 00 00 
     b70:	d3 e2                	shl    %cl,%edx
     b72:	41 83 c0 01          	add    $0x1,%r8d
     b76:	44 39 ca             	cmp    %r9d,%edx
     b79:	72 f5                	jb     b70 <xmss_pk_from_sig+0xb0>
     b7b:	41 8b 56 14          	mov    0x14(%r14),%edx
     b7f:	85 d2                	test   %edx,%edx
     b81:	74 74                	je     bf7 <xmss_pk_from_sig+0x137>
     b83:	44 01 c0             	add    %r8d,%eax
     b86:	31 f6                	xor    %esi,%esi
     b88:	89 c0                	mov    %eax,%eax
     b8a:	49 0f af c5          	imul   %r13,%rax
     b8e:	49 01 c7             	add    %rax,%r15
     b91:	b8 00 00 00 01       	mov    $0x1000000,%eax
     b96:	eb 2d                	jmp    bc5 <xmss_pk_from_sig+0x105>
     b98:	0f 1f 84 00 00 00 00 	nopl   0x0(%rax,%rax,1)
     b9f:	00 
     ba0:	4d 89 f9             	mov    %r15,%r9
     ba3:	49 89 e8             	mov    %rbp,%r8
     ba6:	48 89 ea             	mov    %rbp,%rdx
     ba9:	48 89 f9             	mov    %rdi,%rcx
     bac:	ff d0                	call   *%rax
     bae:	41 3b 5e 14          	cmp    0x14(%r14),%ebx
     bb2:	73 43                	jae    bf7 <xmss_pk_from_sig+0x137>
     bb4:	4c 8b 97 88 00 00 00 	mov    0x88(%rdi),%r10
     bbb:	8d 46 02             	lea    0x2(%rsi),%eax
     bbe:	4d 01 ef             	add    %r13,%r15
     bc1:	89 de                	mov    %ebx,%esi
     bc3:	0f c8                	bswap  %eax
     bc5:	8d 5e 01             	lea    0x1(%rsi),%ebx
     bc8:	41 89 42 18          	mov    %eax,0x18(%r10)
     bcc:	44 89 e0             	mov    %r12d,%eax
     bcf:	89 d9                	mov    %ebx,%ecx
     bd1:	d3 e8                	shr    %cl,%eax
     bd3:	41 0f a3 f4          	bt     %esi,%r12d
     bd7:	0f c8                	bswap  %eax
     bd9:	41 89 42 1c          	mov    %eax,0x1c(%r10)
     bdd:	49 8b 46 68          	mov    0x68(%r14),%rax
     be1:	73 bd                	jae    ba0 <xmss_pk_from_sig+0xe0>
     be3:	49 89 e9             	mov    %rbp,%r9
     be6:	4d 89 f8             	mov    %r15,%r8
     be9:	48 89 ea             	mov    %rbp,%rdx
     bec:	48 89 f9             	mov    %rdi,%rcx
     bef:	ff d0                	call   *%rax
     bf1:	41 3b 5e 14          	cmp    0x14(%r14),%ebx
     bf5:	72 bd                	jb     bb4 <xmss_pk_from_sig+0xf4>
     bf7:	48 83 c4 28          	add    $0x28,%rsp
     bfb:	5b                   	pop    %rbx
     bfc:	5e                   	pop    %rsi
     bfd:	5f                   	pop    %rdi
     bfe:	5d                   	pop    %rbp
     bff:	41 5c                	pop    %r12
     c01:	41 5d                	pop    %r13
     c03:	41 5e                	pop    %r14
     c05:	41 5f                	pop    %r15
     c07:	c3                   	ret
     c08:	41 b8 03 00 00 00    	mov    $0x3,%r8d
     c0e:	e9 68 ff ff ff       	jmp    b7b <xmss_pk_from_sig+0xbb>
     c13:	66 90                	xchg   %ax,%ax
     c15:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     c1c:	00 00 00 00 

0000000000000c20 <xmss_node>:
     c20:	41 57                	push   %r15
     c22:	41 56                	push   %r14
     c24:	41 55                	push   %r13
     c26:	41 54                	push   %r12
     c28:	55                   	push   %rbp
     c29:	57                   	push   %rdi
     c2a:	56                   	push   %rsi
     c2b:	53                   	push   %rbx
     c2c:	48 81 ec e8 09 00 00 	sub    $0x9e8,%rsp
     c33:	0f 29 b4 24 d0 09 00 	movaps %xmm6,0x9d0(%rsp)
     c3a:	00 
     c3b:	48 8b 31             	mov    (%rcx),%rsi
     c3e:	8b 46 08             	mov    0x8(%rsi),%eax
     c41:	48 89 cb             	mov    %rcx,%rbx
     c44:	8b 4e 20             	mov    0x20(%rsi),%ecx
     c47:	49 89 c2             	mov    %rax,%r10
     c4a:	48 89 44 24 38       	mov    %rax,0x38(%rsp)
     c4f:	48 89 94 24 38 0a 00 	mov    %rdx,0xa38(%rsp)
     c56:	00 
     c57:	31 d2                	xor    %edx,%edx
     c59:	41 83 ea 09          	sub    $0x9,%r10d
     c5d:	8d 44 c1 ff          	lea    -0x1(%rcx,%rax,8),%eax
     c61:	f7 f1                	div    %ecx
     c63:	ba 01 00 00 00       	mov    $0x1,%edx
     c68:	d3 e2                	shl    %cl,%edx
     c6a:	8d 7a ff             	lea    -0x1(%rdx),%edi
     c6d:	89 7c 24 4c          	mov    %edi,0x4c(%rsp)
     c71:	41 83 fa 7f          	cmp    $0x7f,%r10d
     c75:	77 09                	ja     c80 <xmss_node+0x60>
     c77:	83 f9 04             	cmp    $0x4,%ecx
     c7a:	0f 84 f5 01 00 00    	je     e75 <xmss_node+0x255>
     c80:	44 8b 5c 24 4c       	mov    0x4c(%rsp),%r11d
     c85:	41 bc 01 00 00 00    	mov    $0x1,%r12d
     c8b:	44 0f af d8          	imul   %eax,%r11d
     c8f:	44 39 da             	cmp    %r11d,%edx
     c92:	73 17                	jae    cab <xmss_node+0x8b>
     c94:	90                   	nop
     c95:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     c9c:	00 00 00 00 
     ca0:	d3 e2                	shl    %cl,%edx
     ca2:	41 83 c4 01          	add    $0x1,%r12d
     ca6:	44 39 da             	cmp    %r11d,%edx
     ca9:	72 f5                	jb     ca0 <xmss_node+0x80>
     cab:	41 01 c4             	add    %eax,%r12d
     cae:	44 89 c9             	mov    %r9d,%ecx
     cb1:	b8 01 00 00 00       	mov    $0x1,%eax
     cb6:	31 ff                	xor    %edi,%edi
     cb8:	d3 e0                	shl    %cl,%eax
     cba:	41 d3 e0             	shl    %cl,%r8d
     cbd:	41 be ff ff ff ff    	mov    $0xffffffff,%r14d
     cc3:	f3 0f 7e 35 00 00 00 	movq   0x0(%rip),%xmm6        # ccb <xmss_node+0xab>
     cca:	00 
			cc7: IMAGE_REL_AMD64_REL32	.rdata
     ccb:	89 44 24 48          	mov    %eax,0x48(%rsp)
     ccf:	44 89 e0             	mov    %r12d,%eax
     cd2:	48 0f af 44 24 38    	imul   0x38(%rsp),%rax
     cd8:	44 89 44 24 44       	mov    %r8d,0x44(%rsp)
     cdd:	48 89 44 24 30       	mov    %rax,0x30(%rsp)
     ce2:	0f 1f 00             	nopl   (%rax)
     ce5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     cec:	00 00 00 00 
     cf0:	8b 44 24 44          	mov    0x44(%rsp),%eax
     cf4:	48 8b 8b 88 00 00 00 	mov    0x88(%rbx),%rcx
     cfb:	8d 2c 38             	lea    (%rax,%rdi,1),%ebp
     cfe:	89 ea                	mov    %ebp,%edx
     d00:	0f ca                	bswap  %edx
     d02:	89 51 14             	mov    %edx,0x14(%rcx)
     d05:	45 85 e4             	test   %r12d,%r12d
     d08:	74 56                	je     d60 <xmss_node+0x140>
     d0a:	89 7c 24 2c          	mov    %edi,0x2c(%rsp)
     d0e:	4c 8b 7c 24 38       	mov    0x38(%rsp),%r15
     d13:	45 31 c0             	xor    %r8d,%r8d
     d16:	48 8d bc 24 70 01 00 	lea    0x170(%rsp),%rdi
     d1d:	00 
     d1e:	89 6c 24 40          	mov    %ebp,0x40(%rsp)
     d22:	44 8b 6c 24 4c       	mov    0x4c(%rsp),%r13d
     d27:	31 ed                	xor    %ebp,%ebp
     d29:	eb 0e                	jmp    d39 <xmss_node+0x119>
     d2b:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
     d30:	41 89 e8             	mov    %ebp,%r8d
     d33:	4c 01 ff             	add    %r15,%rdi
     d36:	41 0f c8             	bswap  %r8d
     d39:	83 c5 01             	add    $0x1,%ebp
     d3c:	44 89 41 18          	mov    %r8d,0x18(%rcx)
     d40:	48 89 fa             	mov    %rdi,%rdx
     d43:	48 89 d9             	mov    %rbx,%rcx
     d46:	45 89 e8             	mov    %r13d,%r8d
     d49:	ff 56 38             	call   *0x38(%rsi)
     d4c:	48 8b 8b 88 00 00 00 	mov    0x88(%rbx),%rcx
     d53:	44 39 e5             	cmp    %r12d,%ebp
     d56:	75 d8                	jne    d30 <xmss_node+0x110>
     d58:	8b 7c 24 2c          	mov    0x2c(%rsp),%edi
     d5c:	8b 6c 24 40          	mov    0x40(%rsp),%ebp
     d60:	44 89 f2             	mov    %r14d,%edx
     d63:	45 8d 5e 01          	lea    0x1(%r14),%r11d
     d67:	41 89 ff             	mov    %edi,%r15d
     d6a:	4c 8b 4c 24 30       	mov    0x30(%rsp),%r9
     d6f:	48 c1 e2 05          	shl    $0x5,%rdx
     d73:	c7 41 10 00 00 00 01 	movl   $0x1000000,0x10(%rcx)
     d7a:	45 85 f6             	test   %r14d,%r14d
     d7d:	4c 8d 84 24 70 01 00 	lea    0x170(%rsp),%r8
     d84:	00 
     d85:	48 c7 41 18 00 00 00 	movq   $0x0,0x18(%rcx)
     d8c:	00 
     d8d:	48 8d 54 14 50       	lea    0x50(%rsp,%rdx,1),%rdx
     d92:	48 89 d9             	mov    %rbx,%rcx
     d95:	48 0f 48 94 24 38 0a 	cmovs  0xa38(%rsp),%rdx
     d9c:	00 00 
     d9e:	44 89 5c 24 2c       	mov    %r11d,0x2c(%rsp)
     da3:	ff 56 70             	call   *0x70(%rsi)
     da6:	41 83 e7 01          	and    $0x1,%r15d
     daa:	44 8b 5c 24 2c       	mov    0x2c(%rsp),%r11d
     daf:	0f 84 bb 00 00 00    	je     e70 <xmss_node+0x250>
     db5:	49 63 c6             	movslq %r14d,%rax
     db8:	44 89 64 24 2c       	mov    %r12d,0x2c(%rsp)
     dbd:	ba 00 00 00 01       	mov    $0x1000000,%edx
     dc2:	4c 8b ac 24 38 0a 00 	mov    0xa38(%rsp),%r13
     dc9:	00 
     dca:	48 c1 e0 05          	shl    $0x5,%rax
     dce:	4c 8d 64 04 50       	lea    0x50(%rsp,%rax,1),%r12
     dd3:	eb 32                	jmp    e07 <xmss_node+0x1e7>
     dd5:	0f 1f 00             	nopl   (%rax)
     dd8:	41 8d 53 fe          	lea    -0x2(%r11),%edx
     ddc:	4d 89 e1             	mov    %r12,%r9
     ddf:	48 89 d9             	mov    %rbx,%rcx
     de2:	48 c1 e2 05          	shl    $0x5,%rdx
     de6:	48 8d 54 14 50       	lea    0x50(%rsp,%rdx,1),%rdx
     deb:	49 89 d0             	mov    %rdx,%r8
     dee:	ff 56 68             	call   *0x68(%rsi)
     df1:	44 0f a3 ff          	bt     %r15d,%edi
     df5:	73 49                	jae    e40 <xmss_node+0x220>
     df7:	41 83 c7 01          	add    $0x1,%r15d
     dfb:	49 83 ec 20          	sub    $0x20,%r12
     dff:	45 89 f3             	mov    %r14d,%r11d
     e02:	44 89 fa             	mov    %r15d,%edx
     e05:	0f ca                	bswap  %edx
     e07:	48 8b 83 88 00 00 00 	mov    0x88(%rbx),%rax
     e0e:	44 89 f9             	mov    %r15d,%ecx
     e11:	45 8d 73 ff          	lea    -0x1(%r11),%r14d
     e15:	89 50 18             	mov    %edx,0x18(%rax)
     e18:	89 ea                	mov    %ebp,%edx
     e1a:	d3 ea                	shr    %cl,%edx
     e1c:	66 0f d6 70 10       	movq   %xmm6,0x10(%rax)
     e21:	0f ca                	bswap  %edx
     e23:	89 50 1c             	mov    %edx,0x1c(%rax)
     e26:	45 85 f6             	test   %r14d,%r14d
     e29:	7f ad                	jg     dd8 <xmss_node+0x1b8>
     e2b:	4d 89 e1             	mov    %r12,%r9
     e2e:	4d 89 e8             	mov    %r13,%r8
     e31:	4c 89 ea             	mov    %r13,%rdx
     e34:	48 89 d9             	mov    %rbx,%rcx
     e37:	ff 56 68             	call   *0x68(%rsi)
     e3a:	44 0f a3 ff          	bt     %r15d,%edi
     e3e:	72 b7                	jb     df7 <xmss_node+0x1d7>
     e40:	44 8b 64 24 2c       	mov    0x2c(%rsp),%r12d
     e45:	83 c7 01             	add    $0x1,%edi
     e48:	3b 7c 24 48          	cmp    0x48(%rsp),%edi
     e4c:	0f 85 9e fe ff ff    	jne    cf0 <xmss_node+0xd0>
     e52:	0f 28 b4 24 d0 09 00 	movaps 0x9d0(%rsp),%xmm6
     e59:	00 
     e5a:	48 81 c4 e8 09 00 00 	add    $0x9e8,%rsp
     e61:	5b                   	pop    %rbx
     e62:	5e                   	pop    %rsi
     e63:	5f                   	pop    %rdi
     e64:	5d                   	pop    %rbp
     e65:	41 5c                	pop    %r12
     e67:	41 5d                	pop    %r13
     e69:	41 5e                	pop    %r14
     e6b:	41 5f                	pop    %r15
     e6d:	c3                   	ret
     e6e:	66 90                	xchg   %ax,%ax
     e70:	45 89 de             	mov    %r11d,%r14d
     e73:	eb d0                	jmp    e45 <xmss_node+0x225>
     e75:	41 bc 03 00 00 00    	mov    $0x3,%r12d
     e7b:	e9 2b fe ff ff       	jmp    cab <xmss_node+0x8b>

0000000000000e80 <xmss_sign>:
     e80:	41 57                	push   %r15
     e82:	41 56                	push   %r14
     e84:	41 55                	push   %r13
     e86:	41 54                	push   %r12
     e88:	55                   	push   %rbp
     e89:	57                   	push   %rdi
     e8a:	56                   	push   %rsi
     e8b:	53                   	push   %rbx
     e8c:	48 83 ec 28          	sub    $0x28,%rsp
     e90:	48 8b 29             	mov    (%rcx),%rbp
     e93:	44 8b 65 08          	mov    0x8(%rbp),%r12d
     e97:	48 89 ce             	mov    %rcx,%rsi
     e9a:	8b 4d 20             	mov    0x20(%rbp),%ecx
     e9d:	49 89 d5             	mov    %rdx,%r13
     ea0:	31 d2                	xor    %edx,%edx
     ea2:	4c 89 84 24 80 00 00 	mov    %r8,0x80(%rsp)
     ea9:	00 
     eaa:	4d 89 e0             	mov    %r12,%r8
     ead:	44 89 cf             	mov    %r9d,%edi
     eb0:	42 8d 44 e1 ff       	lea    -0x1(%rcx,%r12,8),%eax
     eb5:	41 83 e8 09          	sub    $0x9,%r8d
     eb9:	f7 f1                	div    %ecx
     ebb:	41 83 f8 7f          	cmp    $0x7f,%r8d
     ebf:	77 09                	ja     eca <xmss_sign+0x4a>
     ec1:	83 f9 04             	cmp    $0x4,%ecx
     ec4:	0f 84 c6 00 00 00    	je     f90 <xmss_sign+0x110>
     eca:	ba 01 00 00 00       	mov    $0x1,%edx
     ecf:	41 b8 01 00 00 00    	mov    $0x1,%r8d
     ed5:	d3 e2                	shl    %cl,%edx
     ed7:	44 8d 4a ff          	lea    -0x1(%rdx),%r9d
     edb:	44 0f af c8          	imul   %eax,%r9d
     edf:	44 39 ca             	cmp    %r9d,%edx
     ee2:	73 17                	jae    efb <xmss_sign+0x7b>
     ee4:	90                   	nop
     ee5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     eec:	00 00 00 00 
     ef0:	d3 e2                	shl    %cl,%edx
     ef2:	41 83 c0 01          	add    $0x1,%r8d
     ef6:	44 39 ca             	cmp    %r9d,%edx
     ef9:	72 f5                	jb     ef0 <xmss_sign+0x70>
     efb:	46 8d 3c 00          	lea    (%rax,%r8,1),%r15d
     eff:	8b 45 14             	mov    0x14(%rbp),%eax
     f02:	4d 0f af fc          	imul   %r12,%r15
     f06:	85 c0                	test   %eax,%eax
     f08:	74 44                	je     f4e <xmss_sign+0xce>
     f0a:	4f 8d 74 3d 00       	lea    0x0(%r13,%r15,1),%r14
     f0f:	31 db                	xor    %ebx,%ebx
     f11:	0f 1f 40 00          	nopl   0x0(%rax)
     f15:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     f1c:	00 00 00 00 
     f20:	89 d9                	mov    %ebx,%ecx
     f22:	41 89 f8             	mov    %edi,%r8d
     f25:	4c 89 f2             	mov    %r14,%rdx
     f28:	41 89 d9             	mov    %ebx,%r9d
     f2b:	41 d3 e8             	shr    %cl,%r8d
     f2e:	48 89 f1             	mov    %rsi,%rcx
     f31:	83 c3 01             	add    $0x1,%ebx
     f34:	4d 01 e6             	add    %r12,%r14
     f37:	41 83 f0 01          	xor    $0x1,%r8d
     f3b:	e8 e0 fc ff ff       	call   c20 <xmss_node>
     f40:	8b 55 14             	mov    0x14(%rbp),%edx
     f43:	39 d3                	cmp    %edx,%ebx
     f45:	72 d9                	jb     f20 <xmss_sign+0xa0>
     f47:	49 0f af d4          	imul   %r12,%rdx
     f4b:	49 01 d7             	add    %rdx,%r15
     f4e:	48 8b 86 88 00 00 00 	mov    0x88(%rsi),%rax
     f55:	0f cf                	bswap  %edi
     f57:	4c 89 ea             	mov    %r13,%rdx
     f5a:	48 89 f1             	mov    %rsi,%rcx
     f5d:	4c 8b 84 24 80 00 00 	mov    0x80(%rsp),%r8
     f64:	00 
     f65:	89 78 14             	mov    %edi,0x14(%rax)
     f68:	c7 40 10 00 00 00 00 	movl   $0x0,0x10(%rax)
     f6f:	48 c7 40 18 00 00 00 	movq   $0x0,0x18(%rax)
     f76:	00 
     f77:	e8 64 fa ff ff       	call   9e0 <wots_sign.isra.0>
     f7c:	4c 89 f8             	mov    %r15,%rax
     f7f:	48 83 c4 28          	add    $0x28,%rsp
     f83:	5b                   	pop    %rbx
     f84:	5e                   	pop    %rsi
     f85:	5f                   	pop    %rdi
     f86:	5d                   	pop    %rbp
     f87:	41 5c                	pop    %r12
     f89:	41 5d                	pop    %r13
     f8b:	41 5e                	pop    %r14
     f8d:	41 5f                	pop    %r15
     f8f:	c3                   	ret
     f90:	41 b8 03 00 00 00    	mov    $0x3,%r8d
     f96:	e9 60 ff ff ff       	jmp    efb <xmss_sign+0x7b>
     f9b:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)

0000000000000fa0 <slh_sign_digest>:
     fa0:	41 57                	push   %r15
     fa2:	41 56                	push   %r14
     fa4:	41 55                	push   %r13
     fa6:	41 54                	push   %r12
     fa8:	55                   	push   %rbp
     fa9:	57                   	push   %rdi
     faa:	56                   	push   %rsi
     fab:	53                   	push   %rbx
     fac:	48 83 ec 78          	sub    $0x78,%rsp
     fb0:	66 0f ef c0          	pxor   %xmm0,%xmm0
     fb4:	48 89 cd             	mov    %rcx,%rbp
     fb7:	48 89 d7             	mov    %rdx,%rdi
     fba:	48 8d 4c 24 48       	lea    0x48(%rsp),%rcx
     fbf:	4d 89 c6             	mov    %r8,%r14
     fc2:	4c 8b 4d 00          	mov    0x0(%rbp),%r9
     fc6:	48 8d 54 24 44       	lea    0x44(%rsp),%rdx
     fcb:	0f 29 44 24 50       	movaps %xmm0,0x50(%rsp)
     fd0:	4c 8d 6c 24 50       	lea    0x50(%rsp),%r13
     fd5:	0f 29 44 24 60       	movaps %xmm0,0x60(%rsp)
     fda:	e8 c1 f4 ff ff       	call   4a0 <split_digest>
     fdf:	48 8b 74 24 48       	mov    0x48(%rsp),%rsi
     fe4:	8b 5c 24 44          	mov    0x44(%rsp),%ebx
     fe8:	4d 89 f0             	mov    %r14,%r8
     feb:	48 8b 95 88 00 00 00 	mov    0x88(%rbp),%rdx
     ff2:	44 8b 7c 24 48       	mov    0x48(%rsp),%r15d
     ff7:	48 89 f0             	mov    %rsi,%rax
     ffa:	48 89 f1             	mov    %rsi,%rcx
     ffd:	48 c1 e8 20          	shr    $0x20,%rax
    1001:	48 c1 e9 38          	shr    $0x38,%rcx
    1005:	41 0f cf             	bswap  %r15d
    1008:	48 c7 02 00 00 00 00 	movq   $0x0,(%rdx)
    100f:	49 89 cc             	mov    %rcx,%r12
    1012:	89 c1                	mov    %eax,%ecx
    1014:	44 89 7a 0c          	mov    %r15d,0xc(%rdx)
    1018:	c1 e1 18             	shl    $0x18,%ecx
    101b:	c7 42 10 00 00 00 03 	movl   $0x3000000,0x10(%rdx)
    1022:	41 09 cc             	or     %ecx,%r12d
    1025:	89 c1                	mov    %eax,%ecx
    1027:	c1 e0 08             	shl    $0x8,%eax
    102a:	48 c7 42 18 00 00 00 	movq   $0x0,0x18(%rdx)
    1031:	00 
    1032:	c1 e9 08             	shr    $0x8,%ecx
    1035:	25 00 00 ff 00       	and    $0xff0000,%eax
    103a:	81 e1 00 ff 00 00    	and    $0xff00,%ecx
    1040:	41 09 cc             	or     %ecx,%r12d
    1043:	48 89 e9             	mov    %rbp,%rcx
    1046:	41 09 c4             	or     %eax,%r12d
    1049:	89 d8                	mov    %ebx,%eax
    104b:	44 89 62 08          	mov    %r12d,0x8(%rdx)
    104f:	0f c8                	bswap  %eax
    1051:	89 42 14             	mov    %eax,0x14(%rdx)
    1054:	48 89 fa             	mov    %rdi,%rdx
    1057:	e8 a4 ef ff ff       	call   0 <fors_sign>
    105c:	4d 89 f1             	mov    %r14,%r9
    105f:	49 89 f8             	mov    %rdi,%r8
    1062:	4c 89 ea             	mov    %r13,%rdx
    1065:	48 89 e9             	mov    %rbp,%rcx
    1068:	48 89 44 24 38       	mov    %rax,0x38(%rsp)
    106d:	e8 3e f2 ff ff       	call   2b0 <fors_pk_from_sig>
    1072:	4c 8b 75 00          	mov    0x0(%rbp),%r14
    1076:	41 89 d9             	mov    %ebx,%r9d
    1079:	4d 89 e8             	mov    %r13,%r8
    107c:	48 8b 85 88 00 00 00 	mov    0x88(%rbp),%rax
    1083:	48 03 7c 24 38       	add    0x38(%rsp),%rdi
    1088:	48 89 e9             	mov    %rbp,%rcx
    108b:	48 89 fa             	mov    %rdi,%rdx
    108e:	44 89 78 0c          	mov    %r15d,0xc(%rax)
    1092:	48 c7 00 00 00 00 00 	movq   $0x0,(%rax)
    1099:	48 c7 40 10 00 00 00 	movq   $0x0,0x10(%rax)
    10a0:	00 
    10a1:	48 c7 40 18 00 00 00 	movq   $0x0,0x18(%rax)
    10a8:	00 
    10a9:	44 89 60 08          	mov    %r12d,0x8(%rax)
    10ad:	e8 ce fd ff ff       	call   e80 <xmss_sign>
    10b2:	49 89 c7             	mov    %rax,%r15
    10b5:	41 8b 46 10          	mov    0x10(%r14),%eax
    10b9:	83 f8 01             	cmp    $0x1,%eax
    10bc:	76 7a                	jbe    1138 <slh_sign_digest+0x198>
    10be:	41 bc 01 00 00 00    	mov    $0x1,%r12d
    10c4:	90                   	nop
    10c5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
    10cc:	00 00 00 00 
    10d0:	4c 89 6c 24 20       	mov    %r13,0x20(%rsp)
    10d5:	49 89 f9             	mov    %rdi,%r9
    10d8:	41 89 d8             	mov    %ebx,%r8d
    10db:	4c 89 ea             	mov    %r13,%rdx
    10de:	48 89 e9             	mov    %rbp,%rcx
    10e1:	bb 01 00 00 00       	mov    $0x1,%ebx
    10e6:	4c 01 ff             	add    %r15,%rdi
    10e9:	e8 d2 f9 ff ff       	call   ac0 <xmss_pk_from_sig>
    10ee:	41 8b 4e 14          	mov    0x14(%r14),%ecx
    10f2:	44 89 e2             	mov    %r12d,%edx
    10f5:	4d 89 e8             	mov    %r13,%r8
    10f8:	48 8b 85 88 00 00 00 	mov    0x88(%rbp),%rax
    10ff:	0f ca                	bswap  %edx
    1101:	41 83 c4 01          	add    $0x1,%r12d
    1105:	d3 e3                	shl    %cl,%ebx
    1107:	83 eb 01             	sub    $0x1,%ebx
    110a:	89 10                	mov    %edx,(%rax)
    110c:	21 f3                	and    %esi,%ebx
    110e:	48 d3 ee             	shr    %cl,%rsi
    1111:	48 89 e9             	mov    %rbp,%rcx
    1114:	48 89 f2             	mov    %rsi,%rdx
    1117:	41 89 d9             	mov    %ebx,%r9d
    111a:	48 0f ca             	bswap  %rdx
    111d:	89 50 08             	mov    %edx,0x8(%rax)
    1120:	89 f2                	mov    %esi,%edx
    1122:	0f ca                	bswap  %edx
    1124:	89 50 0c             	mov    %edx,0xc(%rax)
    1127:	48 89 fa             	mov    %rdi,%rdx
    112a:	e8 51 fd ff ff       	call   e80 <xmss_sign>
    112f:	41 8b 46 10          	mov    0x10(%r14),%eax
    1133:	41 39 c4             	cmp    %eax,%r12d
    1136:	72 98                	jb     10d0 <slh_sign_digest+0x130>
    1138:	49 0f af c7          	imul   %r15,%rax
    113c:	48 03 44 24 38       	add    0x38(%rsp),%rax
    1141:	48 83 c4 78          	add    $0x78,%rsp
    1145:	5b                   	pop    %rbx
    1146:	5e                   	pop    %rsi
    1147:	5f                   	pop    %rdi
    1148:	5d                   	pop    %rbp
    1149:	41 5c                	pop    %r12
    114b:	41 5d                	pop    %r13
    114d:	41 5e                	pop    %r14
    114f:	41 5f                	pop    %r15
    1151:	c3                   	ret
    1152:	0f 1f 00             	nopl   (%rax)
    1155:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
    115c:	00 00 00 00 

0000000000001160 <slh_sig_sz>:
    1160:	56                   	push   %rsi
    1161:	53                   	push   %rbx
    1162:	31 d2                	xor    %edx,%edx
    1164:	8b 41 18             	mov    0x18(%rcx),%eax
    1167:	44 8b 59 08          	mov    0x8(%rcx),%r11d
    116b:	8b 71 10             	mov    0x10(%rcx),%esi
    116e:	44 8d 50 01          	lea    0x1(%rax),%r10d
    1172:	8b 41 0c             	mov    0xc(%rcx),%eax
    1175:	44 0f af 51 1c       	imul   0x1c(%rcx),%r10d
    117a:	8b 49 20             	mov    0x20(%rcx),%ecx
    117d:	8d 58 01             	lea    0x1(%rax),%ebx
    1180:	42 8d 44 d9 ff       	lea    -0x1(%rcx,%r11,8),%eax
    1185:	f7 f1                	div    %ecx
    1187:	41 8d 53 f7          	lea    -0x9(%r11),%edx
    118b:	83 fa 7f             	cmp    $0x7f,%edx
    118e:	77 05                	ja     1195 <slh_sig_sz+0x35>
    1190:	83 f9 04             	cmp    $0x4,%ecx
    1193:	74 39                	je     11ce <slh_sig_sz+0x6e>
    1195:	ba 01 00 00 00       	mov    $0x1,%edx
    119a:	41 b8 01 00 00 00    	mov    $0x1,%r8d
    11a0:	d3 e2                	shl    %cl,%edx
    11a2:	44 8d 4a ff          	lea    -0x1(%rdx),%r9d
    11a6:	44 0f af c8          	imul   %eax,%r9d
    11aa:	44 39 ca             	cmp    %r9d,%edx
    11ad:	73 0c                	jae    11bb <slh_sig_sz+0x5b>
    11af:	90                   	nop
    11b0:	d3 e2                	shl    %cl,%edx
    11b2:	41 83 c0 01          	add    $0x1,%r8d
    11b6:	44 39 ca             	cmp    %r9d,%edx
    11b9:	72 f5                	jb     11b0 <slh_sig_sz+0x50>
    11bb:	44 01 c0             	add    %r8d,%eax
    11be:	41 01 da             	add    %ebx,%r10d
    11c1:	0f af c6             	imul   %esi,%eax
    11c4:	44 01 d0             	add    %r10d,%eax
    11c7:	41 0f af c3          	imul   %r11d,%eax
    11cb:	5b                   	pop    %rbx
    11cc:	5e                   	pop    %rsi
    11cd:	c3                   	ret
    11ce:	41 b8 03 00 00 00    	mov    $0x3,%r8d
    11d4:	eb e5                	jmp    11bb <slh_sig_sz+0x5b>
    11d6:	66 2e 0f 1f 84 00 00 	cs nopw 0x0(%rax,%rax,1)
    11dd:	00 00 00 

00000000000011e0 <slh_verify_digest>:
    11e0:	41 57                	push   %r15
    11e2:	41 56                	push   %r14
    11e4:	41 55                	push   %r13
    11e6:	41 54                	push   %r12
    11e8:	55                   	push   %rbp
    11e9:	57                   	push   %rdi
    11ea:	56                   	push   %rsi
    11eb:	53                   	push   %rbx
    11ec:	48 81 ec 98 00 00 00 	sub    $0x98,%rsp
    11f3:	0f 29 b4 24 80 00 00 	movaps %xmm6,0x80(%rsp)
    11fa:	00 
    11fb:	66 0f ef f6          	pxor   %xmm6,%xmm6
    11ff:	4c 8b a4 24 00 01 00 	mov    0x100(%rsp),%r12
    1206:	00 
    1207:	48 89 cf             	mov    %rcx,%rdi
    120a:	4c 89 e1             	mov    %r12,%rcx
    120d:	4c 89 cb             	mov    %r9,%rbx
    1210:	48 89 d5             	mov    %rdx,%rbp
    1213:	4c 89 c6             	mov    %r8,%rsi
    1216:	0f 29 74 24 40       	movaps %xmm6,0x40(%rsp)
    121b:	0f 29 74 24 50       	movaps %xmm6,0x50(%rsp)
    1220:	e8 3b ff ff ff       	call   1160 <slh_sig_sz>
    1225:	48 39 d8             	cmp    %rbx,%rax
    1228:	b8 00 00 00 00       	mov    $0x0,%eax
    122d:	74 21                	je     1250 <slh_verify_digest+0x70>
    122f:	0f 28 b4 24 80 00 00 	movaps 0x80(%rsp),%xmm6
    1236:	00 
    1237:	48 81 c4 98 00 00 00 	add    $0x98,%rsp
    123e:	5b                   	pop    %rbx
    123f:	5e                   	pop    %rsi
    1240:	5f                   	pop    %rdi
    1241:	5d                   	pop    %rbp
    1242:	41 5c                	pop    %r12
    1244:	41 5d                	pop    %r13
    1246:	41 5e                	pop    %r14
    1248:	41 5f                	pop    %r15
    124a:	c3                   	ret
    124b:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
    1250:	41 8b 44 24 18       	mov    0x18(%r12),%eax
    1255:	45 8b 6c 24 08       	mov    0x8(%r12),%r13d
    125a:	4d 89 e1             	mov    %r12,%r9
    125d:	49 89 e8             	mov    %rbp,%r8
    1260:	48 8d 4c 24 38       	lea    0x38(%rsp),%rcx
    1265:	83 c0 01             	add    $0x1,%eax
    1268:	41 0f af 44 24 1c    	imul   0x1c(%r12),%eax
    126e:	4c 89 ea             	mov    %r13,%rdx
    1271:	49 01 f5             	add    %rsi,%r13
    1274:	83 c0 01             	add    $0x1,%eax
    1277:	0f af c2             	imul   %edx,%eax
    127a:	48 8d 54 24 34       	lea    0x34(%rsp),%rdx
    127f:	48 01 c6             	add    %rax,%rsi
    1282:	e8 19 f2 ff ff       	call   4a0 <split_digest>
    1287:	48 8b 5c 24 38       	mov    0x38(%rsp),%rbx
    128c:	4d 89 e8             	mov    %r13,%r8
    128f:	49 89 e9             	mov    %rbp,%r9
    1292:	44 8b 7c 24 34       	mov    0x34(%rsp),%r15d
    1297:	48 8b 97 88 00 00 00 	mov    0x88(%rdi),%rdx
    129e:	48 89 d8             	mov    %rbx,%rax
    12a1:	48 89 d9             	mov    %rbx,%rcx
    12a4:	44 8b 74 24 38       	mov    0x38(%rsp),%r14d
    12a9:	48 c1 e8 20          	shr    $0x20,%rax
    12ad:	48 c1 e9 38          	shr    $0x38,%rcx
    12b1:	48 c7 02 00 00 00 00 	movq   $0x0,(%rdx)
    12b8:	49 89 cc             	mov    %rcx,%r12
    12bb:	89 c1                	mov    %eax,%ecx
    12bd:	41 0f ce             	bswap  %r14d
    12c0:	c7 42 10 00 00 00 03 	movl   $0x3000000,0x10(%rdx)
    12c7:	c1 e1 18             	shl    $0x18,%ecx
    12ca:	44 89 72 0c          	mov    %r14d,0xc(%rdx)
    12ce:	41 09 cc             	or     %ecx,%r12d
    12d1:	89 c1                	mov    %eax,%ecx
    12d3:	c1 e0 08             	shl    $0x8,%eax
    12d6:	48 c7 42 18 00 00 00 	movq   $0x0,0x18(%rdx)
    12dd:	00 
    12de:	c1 e9 08             	shr    $0x8,%ecx
    12e1:	25 00 00 ff 00       	and    $0xff0000,%eax
    12e6:	81 e1 00 ff 00 00    	and    $0xff00,%ecx
    12ec:	41 09 cc             	or     %ecx,%r12d
    12ef:	48 89 f9             	mov    %rdi,%rcx
    12f2:	41 09 c4             	or     %eax,%r12d
    12f5:	44 89 f8             	mov    %r15d,%eax
    12f8:	0f c8                	bswap  %eax
    12fa:	44 89 62 08          	mov    %r12d,0x8(%rdx)
    12fe:	89 42 14             	mov    %eax,0x14(%rdx)
    1301:	48 8d 54 24 40       	lea    0x40(%rsp),%rdx
    1306:	e8 a5 ef ff ff       	call   2b0 <fors_pk_from_sig>
    130b:	48 8d 54 24 40       	lea    0x40(%rsp),%rdx
    1310:	4c 8b 2f             	mov    (%rdi),%r13
    1313:	45 89 f8             	mov    %r15d,%r8d
    1316:	48 8b 87 88 00 00 00 	mov    0x88(%rdi),%rax
    131d:	0f 29 74 24 60       	movaps %xmm6,0x60(%rsp)
    1322:	48 89 f9             	mov    %rdi,%rcx
    1325:	49 89 f1             	mov    %rsi,%r9
    1328:	0f 29 74 24 70       	movaps %xmm6,0x70(%rsp)
    132d:	44 89 70 0c          	mov    %r14d,0xc(%rax)
    1331:	4c 8d 74 24 60       	lea    0x60(%rsp),%r14
    1336:	48 c7 00 00 00 00 00 	movq   $0x0,(%rax)
    133d:	48 c7 40 10 00 00 00 	movq   $0x0,0x10(%rax)
    1344:	00 
    1345:	48 c7 40 18 00 00 00 	movq   $0x0,0x18(%rax)
    134c:	00 
    134d:	44 89 60 08          	mov    %r12d,0x8(%rax)
    1351:	48 89 54 24 20       	mov    %rdx,0x20(%rsp)
    1356:	4c 89 f2             	mov    %r14,%rdx
    1359:	e8 62 f7 ff ff       	call   ac0 <xmss_pk_from_sig>
    135e:	45 8b 45 08          	mov    0x8(%r13),%r8d
    1362:	41 8b 4d 20          	mov    0x20(%r13),%ecx
    1366:	31 d2                	xor    %edx,%edx
    1368:	42 8d 44 c1 ff       	lea    -0x1(%rcx,%r8,8),%eax
    136d:	f7 f1                	div    %ecx
    136f:	41 8d 50 f7          	lea    -0x9(%r8),%edx
    1373:	83 fa 7f             	cmp    $0x7f,%edx
    1376:	77 09                	ja     1381 <slh_verify_digest+0x1a1>
    1378:	83 f9 04             	cmp    $0x4,%ecx
    137b:	0f 84 c1 00 00 00    	je     1442 <slh_verify_digest+0x262>
    1381:	ba 01 00 00 00       	mov    $0x1,%edx
    1386:	41 b9 01 00 00 00    	mov    $0x1,%r9d
    138c:	d3 e2                	shl    %cl,%edx
    138e:	44 8d 52 ff          	lea    -0x1(%rdx),%r10d
    1392:	44 0f af d0          	imul   %eax,%r10d
    1396:	44 39 d2             	cmp    %r10d,%edx
    1399:	73 10                	jae    13ab <slh_verify_digest+0x1cb>
    139b:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
    13a0:	d3 e2                	shl    %cl,%edx
    13a2:	41 83 c1 01          	add    $0x1,%r9d
    13a6:	44 39 d2             	cmp    %r10d,%edx
    13a9:	72 f5                	jb     13a0 <slh_verify_digest+0x1c0>
    13ab:	41 83 7d 10 01       	cmpl   $0x1,0x10(%r13)
    13b0:	76 77                	jbe    1429 <slh_verify_digest+0x249>
    13b2:	41 8b 4d 14          	mov    0x14(%r13),%ecx
    13b6:	ba 00 00 00 01       	mov    $0x1000000,%edx
    13bb:	41 bf 01 00 00 00    	mov    $0x1,%r15d
    13c1:	8d 2c 01             	lea    (%rcx,%rax,1),%ebp
    13c4:	44 01 cd             	add    %r9d,%ebp
    13c7:	41 0f af e8          	imul   %r8d,%ebp
    13cb:	eb 0c                	jmp    13d9 <slh_verify_digest+0x1f9>
    13cd:	0f 1f 00             	nopl   (%rax)
    13d0:	41 8b 4d 14          	mov    0x14(%r13),%ecx
    13d4:	44 89 fa             	mov    %r15d,%edx
    13d7:	0f ca                	bswap  %edx
    13d9:	41 b8 01 00 00 00    	mov    $0x1,%r8d
    13df:	48 8b 87 88 00 00 00 	mov    0x88(%rdi),%rax
    13e6:	48 01 ee             	add    %rbp,%rsi
    13e9:	41 83 c7 01          	add    $0x1,%r15d
    13ed:	41 d3 e0             	shl    %cl,%r8d
    13f0:	49 89 f1             	mov    %rsi,%r9
    13f3:	41 83 e8 01          	sub    $0x1,%r8d
    13f7:	89 10                	mov    %edx,(%rax)
    13f9:	41 21 d8             	and    %ebx,%r8d
    13fc:	48 d3 eb             	shr    %cl,%rbx
    13ff:	48 89 f9             	mov    %rdi,%rcx
    1402:	48 89 da             	mov    %rbx,%rdx
    1405:	48 0f ca             	bswap  %rdx
    1408:	89 50 08             	mov    %edx,0x8(%rax)
    140b:	89 da                	mov    %ebx,%edx
    140d:	0f ca                	bswap  %edx
    140f:	89 50 0c             	mov    %edx,0xc(%rax)
    1412:	4c 89 f2             	mov    %r14,%rdx
    1415:	4c 89 74 24 20       	mov    %r14,0x20(%rsp)
    141a:	e8 a1 f6 ff ff       	call   ac0 <xmss_pk_from_sig>
    141f:	45 3b 7d 10          	cmp    0x10(%r13),%r15d
    1423:	72 ab                	jb     13d0 <slh_verify_digest+0x1f0>
    1425:	45 8b 45 08          	mov    0x8(%r13),%r8d
    1429:	48 8d 57 68          	lea    0x68(%rdi),%rdx
    142d:	4c 89 f1             	mov    %r14,%rcx
    1430:	e8 00 00 00 00       	call   1435 <slh_verify_digest+0x255>
			1431: IMAGE_REL_AMD64_REL32	memcmp
    1435:	85 c0                	test   %eax,%eax
    1437:	0f 94 c0             	sete   %al
    143a:	0f b6 c0             	movzbl %al,%eax
    143d:	e9 ed fd ff ff       	jmp    122f <slh_verify_digest+0x4f>
    1442:	41 b9 03 00 00 00    	mov    $0x3,%r9d
    1448:	e9 5e ff ff ff       	jmp    13ab <slh_verify_digest+0x1cb>
    144d:	0f 1f 00             	nopl   (%rax)

0000000000001450 <slh_alg_id>:
    1450:	48 8b 01             	mov    (%rcx),%rax
    1453:	c3                   	ret
    1454:	90                   	nop
    1455:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
    145c:	00 00 00 00 

0000000000001460 <slh_pk_sz>:
    1460:	8b 41 08             	mov    0x8(%rcx),%eax
    1463:	01 c0                	add    %eax,%eax
    1465:	89 c0                	mov    %eax,%eax
    1467:	c3                   	ret
    1468:	0f 1f 84 00 00 00 00 	nopl   0x0(%rax,%rax,1)
    146f:	00 

0000000000001470 <slh_sk_sz>:
    1470:	8b 41 08             	mov    0x8(%rcx),%eax
    1473:	8d 04 85 00 00 00 00 	lea    0x0(,%rax,4),%eax
    147a:	c3                   	ret
    147b:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)

0000000000001480 <slh_keygen_internal>:
    1480:	41 55                	push   %r13
    1482:	41 54                	push   %r12
    1484:	55                   	push   %rbp
    1485:	57                   	push   %rdi
    1486:	56                   	push   %rsi
    1487:	53                   	push   %rbx
    1488:	48 81 ec 78 02 00 00 	sub    $0x278,%rsp
    148f:	48 8b ac 24 d8 02 00 	mov    0x2d8(%rsp),%rbp
    1496:	00 
    1497:	8b 5d 08             	mov    0x8(%rbp),%ebx
    149a:	4d 89 cd             	mov    %r9,%r13
    149d:	49 89 cc             	mov    %rcx,%r12
    14a0:	48 89 d7             	mov    %rdx,%rdi
    14a3:	4c 89 c2             	mov    %r8,%rdx
    14a6:	49 89 d8             	mov    %rbx,%r8
    14a9:	49 8d 34 5c          	lea    (%r12,%rbx,2),%rsi
    14ad:	e8 00 00 00 00       	call   14b2 <slh_keygen_internal+0x32>
			14ae: IMAGE_REL_AMD64_REL32	memcpy
    14b2:	49 89 d8             	mov    %rbx,%r8
    14b5:	4c 89 ea             	mov    %r13,%rdx
    14b8:	49 8d 0c 1c          	lea    (%r12,%rbx,1),%rcx
    14bc:	e8 00 00 00 00       	call   14c1 <slh_keygen_internal+0x41>
			14bd: IMAGE_REL_AMD64_REL32	memcpy
    14c1:	48 8b 94 24 d0 02 00 	mov    0x2d0(%rsp),%rdx
    14c8:	00 
    14c9:	49 89 d8             	mov    %rbx,%r8
    14cc:	48 89 f1             	mov    %rsi,%rcx
    14cf:	e8 00 00 00 00       	call   14d4 <slh_keygen_internal+0x54>
			14d0: IMAGE_REL_AMD64_REL32	memcpy
    14d4:	49 89 d8             	mov    %rbx,%r8
    14d7:	31 d2                	xor    %edx,%edx
    14d9:	48 8d 0c 1e          	lea    (%rsi,%rbx,1),%rcx
    14dd:	e8 00 00 00 00       	call   14e2 <slh_keygen_internal+0x62>
			14de: IMAGE_REL_AMD64_REL32	memset
    14e2:	49 89 e9             	mov    %rbp,%r9
    14e5:	4d 89 e0             	mov    %r12,%r8
    14e8:	31 d2                	xor    %edx,%edx
    14ea:	48 8d 4c 24 20       	lea    0x20(%rsp),%rcx
    14ef:	ff 55 28             	call   *0x28(%rbp)
    14f2:	8b 4d 10             	mov    0x10(%rbp),%ecx
    14f5:	48 8b 84 24 a8 00 00 	mov    0xa8(%rsp),%rax
    14fc:	00 
    14fd:	49 89 d8             	mov    %rbx,%r8
    1500:	8d 51 ff             	lea    -0x1(%rcx),%edx
    1503:	48 c7 40 04 00 00 00 	movq   $0x0,0x4(%rax)
    150a:	00 
    150b:	48 89 f9             	mov    %rdi,%rcx
    150e:	0f ca                	bswap  %edx
    1510:	48 c7 40 0c 00 00 00 	movq   $0x0,0xc(%rax)
    1517:	00 
    1518:	89 10                	mov    %edx,(%rax)
    151a:	48 8b 94 24 d0 02 00 	mov    0x2d0(%rsp),%rdx
    1521:	00 
    1522:	48 c7 40 14 00 00 00 	movq   $0x0,0x14(%rax)
    1529:	00 
    152a:	c7 40 1c 00 00 00 00 	movl   $0x0,0x1c(%rax)
    1531:	e8 00 00 00 00       	call   1536 <slh_keygen_internal+0xb6>
			1532: IMAGE_REL_AMD64_REL32	memcpy
    1536:	44 8b 4d 14          	mov    0x14(%rbp),%r9d
    153a:	45 31 c0             	xor    %r8d,%r8d
    153d:	48 8d 14 1f          	lea    (%rdi,%rbx,1),%rdx
    1541:	48 8d 4c 24 20       	lea    0x20(%rsp),%rcx
    1546:	e8 d5 f6 ff ff       	call   c20 <xmss_node>
    154b:	49 89 d8             	mov    %rbx,%r8
    154e:	48 8d 14 1f          	lea    (%rdi,%rbx,1),%rdx
    1552:	48 8d 0c 1e          	lea    (%rsi,%rbx,1),%rcx
    1556:	e8 00 00 00 00       	call   155b <slh_keygen_internal+0xdb>
			1557: IMAGE_REL_AMD64_REL32	memcpy
    155b:	31 c0                	xor    %eax,%eax
    155d:	48 81 c4 78 02 00 00 	add    $0x278,%rsp
    1564:	5b                   	pop    %rbx
    1565:	5e                   	pop    %rsi
    1566:	5f                   	pop    %rdi
    1567:	5d                   	pop    %rbp
    1568:	41 5c                	pop    %r12
    156a:	41 5d                	pop    %r13
    156c:	c3                   	ret
    156d:	0f 1f 00             	nopl   (%rax)

0000000000001570 <slh_keygen>:
    1570:	41 55                	push   %r13
    1572:	41 54                	push   %r12
    1574:	55                   	push   %rbp
    1575:	57                   	push   %rdi
    1576:	56                   	push   %rsi
    1577:	53                   	push   %rbx
    1578:	48 81 ec 98 02 00 00 	sub    $0x298,%rsp
    157f:	41 8b 59 08          	mov    0x8(%r9),%ebx
    1583:	48 8d 34 1b          	lea    (%rbx,%rbx,1),%rsi
    1587:	49 89 cc             	mov    %rcx,%r12
    158a:	48 89 d5             	mov    %rdx,%rbp
    158d:	48 8d 14 1e          	lea    (%rsi,%rbx,1),%rdx
    1591:	4c 89 cf             	mov    %r9,%rdi
    1594:	41 ff d0             	call   *%r8
    1597:	41 89 c5             	mov    %eax,%r13d
    159a:	85 c0                	test   %eax,%eax
    159c:	0f 85 ae 00 00 00    	jne    1650 <slh_keygen+0xe0>
    15a2:	4c 01 e6             	add    %r12,%rsi
    15a5:	49 89 d8             	mov    %rbx,%r8
    15a8:	48 89 e9             	mov    %rbp,%rcx
    15ab:	48 89 f2             	mov    %rsi,%rdx
    15ae:	e8 00 00 00 00       	call   15b3 <slh_keygen+0x43>
			15af: IMAGE_REL_AMD64_REL32	memcpy
    15b3:	49 89 d8             	mov    %rbx,%r8
    15b6:	31 d2                	xor    %edx,%edx
    15b8:	48 8d 0c 1e          	lea    (%rsi,%rbx,1),%rcx
    15bc:	e8 00 00 00 00       	call   15c1 <slh_keygen+0x51>
			15bd: IMAGE_REL_AMD64_REL32	memset
    15c1:	49 89 f9             	mov    %rdi,%r9
    15c4:	4d 89 e0             	mov    %r12,%r8
    15c7:	31 d2                	xor    %edx,%edx
    15c9:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    15ce:	ff 57 28             	call   *0x28(%rdi)
    15d1:	8b 4f 10             	mov    0x10(%rdi),%ecx
    15d4:	44 8b 4f 14          	mov    0x14(%rdi),%r9d
    15d8:	45 31 c0             	xor    %r8d,%r8d
    15db:	48 8b 84 24 c8 00 00 	mov    0xc8(%rsp),%rax
    15e2:	00 
    15e3:	8d 51 ff             	lea    -0x1(%rcx),%edx
    15e6:	48 8d 4c 24 40       	lea    0x40(%rsp),%rcx
    15eb:	48 c7 40 04 00 00 00 	movq   $0x0,0x4(%rax)
    15f2:	00 
    15f3:	0f ca                	bswap  %edx
    15f5:	48 c7 40 0c 00 00 00 	movq   $0x0,0xc(%rax)
    15fc:	00 
    15fd:	89 10                	mov    %edx,(%rax)
    15ff:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
    1604:	48 c7 40 14 00 00 00 	movq   $0x0,0x14(%rax)
    160b:	00 
    160c:	c7 40 1c 00 00 00 00 	movl   $0x0,0x1c(%rax)
    1613:	e8 08 f6 ff ff       	call   c20 <xmss_node>
    1618:	49 89 d8             	mov    %rbx,%r8
    161b:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
    1620:	48 8d 0c 1e          	lea    (%rsi,%rbx,1),%rcx
    1624:	e8 00 00 00 00       	call   1629 <slh_keygen+0xb9>
			1625: IMAGE_REL_AMD64_REL32	memcpy
    1629:	48 8d 4c 1d 00       	lea    0x0(%rbp,%rbx,1),%rcx
    162e:	49 89 d8             	mov    %rbx,%r8
    1631:	48 8d 54 24 20       	lea    0x20(%rsp),%rdx
    1636:	e8 00 00 00 00       	call   163b <slh_keygen+0xcb>
			1637: IMAGE_REL_AMD64_REL32	memcpy
    163b:	44 89 e8             	mov    %r13d,%eax
    163e:	48 81 c4 98 02 00 00 	add    $0x298,%rsp
    1645:	5b                   	pop    %rbx
    1646:	5e                   	pop    %rsi
    1647:	5f                   	pop    %rdi
    1648:	5d                   	pop    %rbp
    1649:	41 5c                	pop    %r12
    164b:	41 5d                	pop    %r13
    164d:	c3                   	ret
    164e:	66 90                	xchg   %ax,%ax
    1650:	4c 8d 04 9d 00 00 00 	lea    0x0(,%rbx,4),%r8
    1657:	00 
    1658:	31 d2                	xor    %edx,%edx
    165a:	4c 89 e1             	mov    %r12,%rcx
    165d:	41 bd ff ff ff ff    	mov    $0xffffffff,%r13d
    1663:	e8 00 00 00 00       	call   1668 <slh_keygen+0xf8>
			1664: IMAGE_REL_AMD64_REL32	memset
    1668:	eb d1                	jmp    163b <slh_keygen+0xcb>
    166a:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)

0000000000001670 <slh_sign_internal>:
    1670:	41 54                	push   %r12
    1672:	55                   	push   %rbp
    1673:	57                   	push   %rdi
    1674:	56                   	push   %rsi
    1675:	53                   	push   %rbx
    1676:	48 81 ec d0 02 00 00 	sub    $0x2d0,%rsp
    167d:	48 8b b4 24 28 03 00 	mov    0x328(%rsp),%rsi
    1684:	00 
    1685:	48 89 cb             	mov    %rcx,%rbx
    1688:	48 89 d5             	mov    %rdx,%rbp
    168b:	4d 89 c4             	mov    %r8,%r12
    168e:	31 d2                	xor    %edx,%edx
    1690:	4d 89 c8             	mov    %r9,%r8
    1693:	48 8d 8c 24 80 00 00 	lea    0x80(%rsp),%rcx
    169a:	00 
    169b:	49 89 f1             	mov    %rsi,%r9
    169e:	ff 56 28             	call   *0x28(%rsi)
    16a1:	8b 7e 08             	mov    0x8(%rsi),%edi
    16a4:	49 89 e9             	mov    %rbp,%r9
    16a7:	48 89 da             	mov    %rbx,%rdx
    16aa:	48 83 bc 24 20 03 00 	cmpq   $0x0,0x320(%rsp)
    16b1:	00 00 
    16b3:	4c 89 64 24 20       	mov    %r12,0x20(%rsp)
    16b8:	48 8d 8c 24 80 00 00 	lea    0x80(%rsp),%rcx
    16bf:	00 
    16c0:	4c 8d 84 24 c8 00 00 	lea    0xc8(%rsp),%r8
    16c7:	00 
    16c8:	48 c7 44 24 30 00 01 	movq   $0x100,0x30(%rsp)
    16cf:	00 00 
    16d1:	4c 0f 45 84 24 20 03 	cmovne 0x320(%rsp),%r8
    16d8:	00 00 
    16da:	48 c7 44 24 28 00 00 	movq   $0x0,0x28(%rsp)
    16e1:	00 00 
    16e3:	ff 56 58             	call   *0x58(%rsi)
    16e6:	49 89 e9             	mov    %rbp,%r9
    16e9:	49 89 d8             	mov    %rbx,%r8
    16ec:	48 8d 54 24 40       	lea    0x40(%rsp),%rdx
    16f1:	48 8d 8c 24 80 00 00 	lea    0x80(%rsp),%rcx
    16f8:	00 
    16f9:	4c 89 64 24 20       	mov    %r12,0x20(%rsp)
    16fe:	48 c7 44 24 30 00 01 	movq   $0x100,0x30(%rsp)
    1705:	00 00 
    1707:	48 c7 44 24 28 00 00 	movq   $0x0,0x28(%rsp)
    170e:	00 00 
    1710:	ff 56 48             	call   *0x48(%rsi)
    1713:	48 8d 14 3b          	lea    (%rbx,%rdi,1),%rdx
    1717:	4c 8d 44 24 40       	lea    0x40(%rsp),%r8
    171c:	48 8d 8c 24 80 00 00 	lea    0x80(%rsp),%rcx
    1723:	00 
    1724:	e8 77 f8 ff ff       	call   fa0 <slh_sign_digest>
    1729:	48 01 f8             	add    %rdi,%rax
    172c:	48 81 c4 d0 02 00 00 	add    $0x2d0,%rsp
    1733:	5b                   	pop    %rbx
    1734:	5e                   	pop    %rsi
    1735:	5f                   	pop    %rdi
    1736:	5d                   	pop    %rbp
    1737:	41 5c                	pop    %r12
    1739:	c3                   	ret
    173a:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)

0000000000001740 <slh_sign>:
    1740:	41 55                	push   %r13
    1742:	41 54                	push   %r12
    1744:	55                   	push   %rbp
    1745:	57                   	push   %rdi
    1746:	56                   	push   %rsi
    1747:	53                   	push   %rbx
    1748:	48 81 ec d8 02 00 00 	sub    $0x2d8,%rsp
    174f:	66 0f ef c0          	pxor   %xmm0,%xmm0
    1753:	31 c0                	xor    %eax,%eax
    1755:	4c 8b a4 24 48 03 00 	mov    0x348(%rsp),%r12
    175c:	00 
    175d:	c6 44 24 70 00       	movb   $0x0,0x70(%rsp)
    1762:	48 89 cb             	mov    %rcx,%rbx
    1765:	48 89 d6             	mov    %rdx,%rsi
    1768:	4c 89 c7             	mov    %r8,%rdi
    176b:	4c 89 cd             	mov    %r9,%rbp
    176e:	0f 29 44 24 40       	movaps %xmm0,0x40(%rsp)
    1773:	0f 29 44 24 50       	movaps %xmm0,0x50(%rsp)
    1778:	0f 29 44 24 60       	movaps %xmm0,0x60(%rsp)
    177d:	48 81 bc 24 30 03 00 	cmpq   $0xff,0x330(%rsp)
    1784:	00 ff 00 00 00 
    1789:	0f 87 ab 00 00 00    	ja     183a <slh_sign+0xfa>
    178f:	31 d2                	xor    %edx,%edx
    1791:	4c 8b 84 24 38 03 00 	mov    0x338(%rsp),%r8
    1798:	00 
    1799:	4d 89 e1             	mov    %r12,%r9
    179c:	48 8d 8c 24 80 00 00 	lea    0x80(%rsp),%rcx
    17a3:	00 
    17a4:	41 ff 54 24 28       	call   *0x28(%r12)
    17a9:	45 8b 6c 24 08       	mov    0x8(%r12),%r13d
    17ae:	49 89 f1             	mov    %rsi,%r9
    17b1:	48 89 da             	mov    %rbx,%rdx
    17b4:	48 8b 84 24 30 03 00 	mov    0x330(%rsp),%rax
    17bb:	00 
    17bc:	48 8d 8c 24 80 00 00 	lea    0x80(%rsp),%rcx
    17c3:	00 
    17c4:	48 83 bc 24 40 03 00 	cmpq   $0x0,0x340(%rsp)
    17cb:	00 00 
    17cd:	48 89 6c 24 28       	mov    %rbp,0x28(%rsp)
    17d2:	48 89 7c 24 20       	mov    %rdi,0x20(%rsp)
    17d7:	4c 8d 84 24 c8 00 00 	lea    0xc8(%rsp),%r8
    17de:	00 
    17df:	4c 0f 45 84 24 40 03 	cmovne 0x340(%rsp),%r8
    17e6:	00 00 
    17e8:	48 89 44 24 30       	mov    %rax,0x30(%rsp)
    17ed:	41 ff 54 24 58       	call   *0x58(%r12)
    17f2:	49 89 f1             	mov    %rsi,%r9
    17f5:	49 89 d8             	mov    %rbx,%r8
    17f8:	48 8d 54 24 40       	lea    0x40(%rsp),%rdx
    17fd:	48 8b 84 24 30 03 00 	mov    0x330(%rsp),%rax
    1804:	00 
    1805:	48 8d 8c 24 80 00 00 	lea    0x80(%rsp),%rcx
    180c:	00 
    180d:	48 89 6c 24 28       	mov    %rbp,0x28(%rsp)
    1812:	48 89 7c 24 20       	mov    %rdi,0x20(%rsp)
    1817:	48 89 44 24 30       	mov    %rax,0x30(%rsp)
    181c:	41 ff 54 24 48       	call   *0x48(%r12)
    1821:	4a 8d 14 2b          	lea    (%rbx,%r13,1),%rdx
    1825:	4c 8d 44 24 40       	lea    0x40(%rsp),%r8
    182a:	48 8d 8c 24 80 00 00 	lea    0x80(%rsp),%rcx
    1831:	00 
    1832:	e8 69 f7 ff ff       	call   fa0 <slh_sign_digest>
    1837:	4c 01 e8             	add    %r13,%rax
    183a:	48 81 c4 d8 02 00 00 	add    $0x2d8,%rsp
    1841:	5b                   	pop    %rbx
    1842:	5e                   	pop    %rsi
    1843:	5f                   	pop    %rdi
    1844:	5d                   	pop    %rbp
    1845:	41 5c                	pop    %r12
    1847:	41 5d                	pop    %r13
    1849:	c3                   	ret
    184a:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)

0000000000001850 <slh_verify_internal>:
    1850:	41 54                	push   %r12
    1852:	55                   	push   %rbp
    1853:	57                   	push   %rdi
    1854:	56                   	push   %rsi
    1855:	53                   	push   %rbx
    1856:	48 81 ec e0 02 00 00 	sub    $0x2e0,%rsp
    185d:	48 8b b4 24 38 03 00 	mov    0x338(%rsp),%rsi
    1864:	00 
    1865:	48 89 cf             	mov    %rcx,%rdi
    1868:	48 89 f1             	mov    %rsi,%rcx
    186b:	48 89 d5             	mov    %rdx,%rbp
    186e:	4c 89 c3             	mov    %r8,%rbx
    1871:	4d 89 cc             	mov    %r9,%r12
    1874:	e8 e7 f8 ff ff       	call   1160 <slh_sig_sz>
    1879:	49 89 c2             	mov    %rax,%r10
    187c:	31 c0                	xor    %eax,%eax
    187e:	4d 39 e2             	cmp    %r12,%r10
    1881:	75 6a                	jne    18ed <slh_verify_internal+0x9d>
    1883:	4c 89 54 24 48       	mov    %r10,0x48(%rsp)
    1888:	48 8b 94 24 30 03 00 	mov    0x330(%rsp),%rdx
    188f:	00 
    1890:	49 89 f1             	mov    %rsi,%r9
    1893:	45 31 c0             	xor    %r8d,%r8d
    1896:	48 8d 8c 24 90 00 00 	lea    0x90(%rsp),%rcx
    189d:	00 
    189e:	ff 56 28             	call   *0x28(%rsi)
    18a1:	49 89 f9             	mov    %rdi,%r9
    18a4:	49 89 d8             	mov    %rbx,%r8
    18a7:	48 8d 54 24 50       	lea    0x50(%rsp),%rdx
    18ac:	48 8d 8c 24 90 00 00 	lea    0x90(%rsp),%rcx
    18b3:	00 
    18b4:	48 89 6c 24 20       	mov    %rbp,0x20(%rsp)
    18b9:	48 c7 44 24 30 00 01 	movq   $0x100,0x30(%rsp)
    18c0:	00 00 
    18c2:	48 c7 44 24 28 00 00 	movq   $0x0,0x28(%rsp)
    18c9:	00 00 
    18cb:	ff 56 48             	call   *0x48(%rsi)
    18ce:	48 89 74 24 20       	mov    %rsi,0x20(%rsp)
    18d3:	4c 8b 4c 24 48       	mov    0x48(%rsp),%r9
    18d8:	49 89 d8             	mov    %rbx,%r8
    18db:	48 8d 54 24 50       	lea    0x50(%rsp),%rdx
    18e0:	48 8d 8c 24 90 00 00 	lea    0x90(%rsp),%rcx
    18e7:	00 
    18e8:	e8 f3 f8 ff ff       	call   11e0 <slh_verify_digest>
    18ed:	48 81 c4 e0 02 00 00 	add    $0x2e0,%rsp
    18f4:	5b                   	pop    %rbx
    18f5:	5e                   	pop    %rsi
    18f6:	5f                   	pop    %rdi
    18f7:	5d                   	pop    %rbp
    18f8:	41 5c                	pop    %r12
    18fa:	c3                   	ret
    18fb:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)

0000000000001900 <slh_verify>:
    1900:	56                   	push   %rsi
    1901:	53                   	push   %rbx
    1902:	48 81 ec e8 02 00 00 	sub    $0x2e8,%rsp
    1909:	48 89 8c 24 00 03 00 	mov    %rcx,0x300(%rsp)
    1910:	00 
    1911:	48 89 d6             	mov    %rdx,%rsi
    1914:	4c 89 c3             	mov    %r8,%rbx
    1917:	48 81 bc 24 28 03 00 	cmpq   $0xff,0x328(%rsp)
    191e:	00 ff 00 00 00 
    1923:	76 13                	jbe    1938 <slh_verify+0x38>
    1925:	31 c0                	xor    %eax,%eax
    1927:	48 81 c4 e8 02 00 00 	add    $0x2e8,%rsp
    192e:	5b                   	pop    %rbx
    192f:	5e                   	pop    %rsi
    1930:	c3                   	ret
    1931:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
    1938:	48 8b 8c 24 38 03 00 	mov    0x338(%rsp),%rcx
    193f:	00 
    1940:	4c 89 4c 24 48       	mov    %r9,0x48(%rsp)
    1945:	e8 16 f8 ff ff       	call   1160 <slh_sig_sz>
    194a:	48 3b 44 24 48       	cmp    0x48(%rsp),%rax
    194f:	75 d4                	jne    1925 <slh_verify+0x25>
    1951:	4c 8b 8c 24 38 03 00 	mov    0x338(%rsp),%r9
    1958:	00 
    1959:	48 89 44 24 48       	mov    %rax,0x48(%rsp)
    195e:	45 31 c0             	xor    %r8d,%r8d
    1961:	48 8d 8c 24 90 00 00 	lea    0x90(%rsp),%rcx
    1968:	00 
    1969:	48 8b 94 24 30 03 00 	mov    0x330(%rsp),%rdx
    1970:	00 
    1971:	41 ff 51 28          	call   *0x28(%r9)
    1975:	48 8b 84 24 28 03 00 	mov    0x328(%rsp),%rax
    197c:	00 
    197d:	49 89 d8             	mov    %rbx,%r8
    1980:	48 89 74 24 20       	mov    %rsi,0x20(%rsp)
    1985:	48 8b 94 24 20 03 00 	mov    0x320(%rsp),%rdx
    198c:	00 
    198d:	4c 8b 8c 24 00 03 00 	mov    0x300(%rsp),%r9
    1994:	00 
    1995:	48 8d 8c 24 90 00 00 	lea    0x90(%rsp),%rcx
    199c:	00 
    199d:	48 89 44 24 30       	mov    %rax,0x30(%rsp)
    19a2:	48 8b 84 24 38 03 00 	mov    0x338(%rsp),%rax
    19a9:	00 
    19aa:	48 89 54 24 28       	mov    %rdx,0x28(%rsp)
    19af:	48 8d 54 24 50       	lea    0x50(%rsp),%rdx
    19b4:	ff 50 48             	call   *0x48(%rax)
    19b7:	4c 8b 4c 24 48       	mov    0x48(%rsp),%r9
    19bc:	49 89 d8             	mov    %rbx,%r8
    19bf:	48 8d 54 24 50       	lea    0x50(%rsp),%rdx
    19c4:	48 8b 84 24 38 03 00 	mov    0x338(%rsp),%rax
    19cb:	00 
    19cc:	48 8d 8c 24 90 00 00 	lea    0x90(%rsp),%rcx
    19d3:	00 
    19d4:	48 89 44 24 20       	mov    %rax,0x20(%rsp)
    19d9:	e8 02 f8 ff ff       	call   11e0 <slh_verify_digest>
    19de:	48 81 c4 e8 02 00 00 	add    $0x2e8,%rsp
    19e5:	5b                   	pop    %rbx
    19e6:	5e                   	pop    %rsi
    19e7:	c3                   	ret
    19e8:	90                   	nop
    19e9:	90                   	nop
    19ea:	90                   	nop
    19eb:	90                   	nop
    19ec:	90                   	nop
    19ed:	90                   	nop
    19ee:	90                   	nop
    19ef:	90                   	nop
    19f0:	90                   	nop
    19f1:	90                   	nop
    19f2:	90                   	nop
    19f3:	90                   	nop
    19f4:	90                   	nop
    19f5:	90                   	nop
    19f6:	90                   	nop
    19f7:	90                   	nop
    19f8:	90                   	nop
    19f9:	90                   	nop
    19fa:	90                   	nop
    19fb:	90                   	nop
    19fc:	90                   	nop
    19fd:	90                   	nop
    19fe:	90                   	nop
    19ff:	90                   	nop
