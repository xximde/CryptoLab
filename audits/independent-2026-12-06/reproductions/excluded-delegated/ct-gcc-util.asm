
H:\code\Projects\CryptoLab\audits\independent-2026-12-06\reproductions\ct-gcc-util.obj:     file format pe-x86-64


Disassembly of section .text:

0000000000000000 <cf_scrub>:
   0:	48 85 c9             	test   %rcx,%rcx
   3:	74 2b                	je     30 <cf_scrub+0x30>
   5:	48 85 d2             	test   %rdx,%rdx
   8:	74 26                	je     30 <cf_scrub+0x30>
   a:	48 8d 04 11          	lea    (%rcx,%rdx,1),%rax
   e:	83 e2 01             	and    $0x1,%edx
  11:	74 0d                	je     20 <cf_scrub+0x20>
  13:	c6 01 00             	movb   $0x0,(%rcx)
  16:	48 83 c1 01          	add    $0x1,%rcx
  1a:	48 39 c1             	cmp    %rax,%rcx
  1d:	74 11                	je     30 <cf_scrub+0x30>
  1f:	90                   	nop
  20:	c6 01 00             	movb   $0x0,(%rcx)
  23:	48 83 c1 02          	add    $0x2,%rcx
  27:	c6 41 ff 00          	movb   $0x0,-0x1(%rcx)
  2b:	48 39 c1             	cmp    %rax,%rcx
  2e:	75 f0                	jne    20 <cf_scrub+0x20>
  30:	c3                   	ret
  31:	0f 1f 40 00          	nopl   0x0(%rax)
  35:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
  3c:	00 00 00 00 

0000000000000040 <cf_ct_eq>:
  40:	48 83 ec 18          	sub    $0x18,%rsp
  44:	49 89 d1             	mov    %rdx,%r9
  47:	48 85 c9             	test   %rcx,%rcx
  4a:	0f 84 a8 01 00 00    	je     1f8 <cf_ct_eq+0x1b8>
  50:	48 85 d2             	test   %rdx,%rdx
  53:	0f 84 9f 01 00 00    	je     1f8 <cf_ct_eq+0x1b8>
  59:	4d 85 c0             	test   %r8,%r8
  5c:	0f 84 9e 01 00 00    	je     200 <cf_ct_eq+0x1c0>
  62:	49 8d 40 ff          	lea    -0x1(%r8),%rax
  66:	66 0f ef c9          	pxor   %xmm1,%xmm1
  6a:	48 83 f8 0e          	cmp    $0xe,%rax
  6e:	0f 86 93 01 00 00    	jbe    207 <cf_ct_eq+0x1c7>
  74:	4c 89 c2             	mov    %r8,%rdx
  77:	31 c0                	xor    %eax,%eax
  79:	48 83 e2 f0          	and    $0xfffffffffffffff0,%rdx
  7d:	0f 1f 00             	nopl   (%rax)
  80:	f3 41 0f 6f 04 01    	movdqu (%r9,%rax,1),%xmm0
  86:	f3 0f 6f 1c 01       	movdqu (%rcx,%rax,1),%xmm3
  8b:	48 83 c0 10          	add    $0x10,%rax
  8f:	66 0f ef c3          	pxor   %xmm3,%xmm0
  93:	66 0f eb c8          	por    %xmm0,%xmm1
  97:	48 39 c2             	cmp    %rax,%rdx
  9a:	75 e4                	jne    80 <cf_ct_eq+0x40>
  9c:	66 0f 6f c1          	movdqa %xmm1,%xmm0
  a0:	66 0f 73 d8 08       	psrldq $0x8,%xmm0
  a5:	66 0f eb c1          	por    %xmm1,%xmm0
  a9:	66 0f 6f d0          	movdqa %xmm0,%xmm2
  ad:	66 0f 73 da 04       	psrldq $0x4,%xmm2
  b2:	66 0f eb c2          	por    %xmm2,%xmm0
  b6:	66 0f 6f d0          	movdqa %xmm0,%xmm2
  ba:	66 0f 73 da 02       	psrldq $0x2,%xmm2
  bf:	66 0f eb c2          	por    %xmm2,%xmm0
  c3:	66 0f 6f d0          	movdqa %xmm0,%xmm2
  c7:	66 0f 73 da 01       	psrldq $0x1,%xmm2
  cc:	66 0f eb c2          	por    %xmm2,%xmm0
  d0:	66 0f 7e c0          	movd   %xmm0,%eax
  d4:	49 39 d0             	cmp    %rdx,%r8
  d7:	0f 84 0a 01 00 00    	je     1e7 <cf_ct_eq+0x1a7>
  dd:	66 0f 6f c1          	movdqa %xmm1,%xmm0
  e1:	66 0f 73 d9 08       	psrldq $0x8,%xmm1
  e6:	66 0f eb c8          	por    %xmm0,%xmm1
  ea:	4d 89 c2             	mov    %r8,%r10
  ed:	49 29 d2             	sub    %rdx,%r10
  f0:	4d 8d 5a ff          	lea    -0x1(%r10),%r11
  f4:	49 83 fb 06          	cmp    $0x6,%r11
  f8:	76 59                	jbe    153 <cf_ct_eq+0x113>
  fa:	f3 0f 7e 04 11       	movq   (%rcx,%rdx,1),%xmm0
  ff:	f3 41 0f 7e 14 11    	movq   (%r9,%rdx,1),%xmm2
 105:	4d 89 d3             	mov    %r10,%r11
 108:	49 83 e3 f8          	and    $0xfffffffffffffff8,%r11
 10c:	41 83 e2 07          	and    $0x7,%r10d
 110:	66 0f ef c2          	pxor   %xmm2,%xmm0
 114:	66 0f eb c8          	por    %xmm0,%xmm1
 118:	66 0f 6f c1          	movdqa %xmm1,%xmm0
 11c:	66 0f 73 d0 20       	psrlq  $0x20,%xmm0
 121:	66 0f eb c1          	por    %xmm1,%xmm0
 125:	66 0f 6f c8          	movdqa %xmm0,%xmm1
 129:	66 0f 73 d1 10       	psrlq  $0x10,%xmm1
 12e:	66 0f eb c8          	por    %xmm0,%xmm1
 132:	66 0f 6f c1          	movdqa %xmm1,%xmm0
 136:	66 0f 73 d0 08       	psrlq  $0x8,%xmm0
 13b:	66 0f eb c8          	por    %xmm0,%xmm1
 13f:	66 48 0f 7e c8       	movq   %xmm1,%rax
 144:	66 0f d6 4c 24 08    	movq   %xmm1,0x8(%rsp)
 14a:	0f 84 97 00 00 00    	je     1e7 <cf_ct_eq+0x1a7>
 150:	4c 01 da             	add    %r11,%rdx
 153:	44 0f b6 14 11       	movzbl (%rcx,%rdx,1),%r10d
 158:	45 32 14 11          	xor    (%r9,%rdx,1),%r10b
 15c:	44 09 d0             	or     %r10d,%eax
 15f:	4c 8d 52 01          	lea    0x1(%rdx),%r10
 163:	4d 39 c2             	cmp    %r8,%r10
 166:	73 7f                	jae    1e7 <cf_ct_eq+0x1a7>
 168:	45 0f b6 54 11 01    	movzbl 0x1(%r9,%rdx,1),%r10d
 16e:	44 32 54 11 01       	xor    0x1(%rcx,%rdx,1),%r10b
 173:	44 09 d0             	or     %r10d,%eax
 176:	4c 8d 52 02          	lea    0x2(%rdx),%r10
 17a:	4d 39 c2             	cmp    %r8,%r10
 17d:	73 68                	jae    1e7 <cf_ct_eq+0x1a7>
 17f:	44 0f b6 54 11 02    	movzbl 0x2(%rcx,%rdx,1),%r10d
 185:	45 32 54 11 02       	xor    0x2(%r9,%rdx,1),%r10b
 18a:	44 09 d0             	or     %r10d,%eax
 18d:	4c 8d 52 03          	lea    0x3(%rdx),%r10
 191:	4d 39 c2             	cmp    %r8,%r10
 194:	73 51                	jae    1e7 <cf_ct_eq+0x1a7>
 196:	44 0f b6 54 11 03    	movzbl 0x3(%rcx,%rdx,1),%r10d
 19c:	45 32 54 11 03       	xor    0x3(%r9,%rdx,1),%r10b
 1a1:	44 09 d0             	or     %r10d,%eax
 1a4:	4c 8d 52 04          	lea    0x4(%rdx),%r10
 1a8:	4d 39 c2             	cmp    %r8,%r10
 1ab:	73 3a                	jae    1e7 <cf_ct_eq+0x1a7>
 1ad:	44 0f b6 54 11 04    	movzbl 0x4(%rcx,%rdx,1),%r10d
 1b3:	45 32 54 11 04       	xor    0x4(%r9,%rdx,1),%r10b
 1b8:	44 09 d0             	or     %r10d,%eax
 1bb:	4c 8d 52 05          	lea    0x5(%rdx),%r10
 1bf:	4d 39 c2             	cmp    %r8,%r10
 1c2:	73 23                	jae    1e7 <cf_ct_eq+0x1a7>
 1c4:	44 0f b6 54 11 05    	movzbl 0x5(%rcx,%rdx,1),%r10d
 1ca:	45 32 54 11 05       	xor    0x5(%r9,%rdx,1),%r10b
 1cf:	44 09 d0             	or     %r10d,%eax
 1d2:	4c 8d 52 06          	lea    0x6(%rdx),%r10
 1d6:	4d 39 c2             	cmp    %r8,%r10
 1d9:	73 0c                	jae    1e7 <cf_ct_eq+0x1a7>
 1db:	0f b6 4c 11 06       	movzbl 0x6(%rcx,%rdx,1),%ecx
 1e0:	41 32 4c 11 06       	xor    0x6(%r9,%rdx,1),%cl
 1e5:	09 c8                	or     %ecx,%eax
 1e7:	0f b6 c0             	movzbl %al,%eax
 1ea:	83 e8 01             	sub    $0x1,%eax
 1ed:	c1 e8 1f             	shr    $0x1f,%eax
 1f0:	48 83 c4 18          	add    $0x18,%rsp
 1f4:	c3                   	ret
 1f5:	0f 1f 00             	nopl   (%rax)
 1f8:	31 c0                	xor    %eax,%eax
 1fa:	48 83 c4 18          	add    $0x18,%rsp
 1fe:	c3                   	ret
 1ff:	90                   	nop
 200:	b8 01 00 00 00       	mov    $0x1,%eax
 205:	eb e9                	jmp    1f0 <cf_ct_eq+0x1b0>
 207:	31 d2                	xor    %edx,%edx
 209:	31 c0                	xor    %eax,%eax
 20b:	e9 da fe ff ff       	jmp    ea <cf_ct_eq+0xaa>

0000000000000210 <cf_ct_cpy>:
 210:	53                   	push   %rbx
 211:	48 85 c9             	test   %rcx,%rcx
 214:	0f 84 c0 01 00 00    	je     3da <cf_ct_cpy+0x1ca>
 21a:	48 85 d2             	test   %rdx,%rdx
 21d:	0f 84 b7 01 00 00    	je     3da <cf_ct_cpy+0x1ca>
 223:	4d 85 c0             	test   %r8,%r8
 226:	0f 84 ae 01 00 00    	je     3da <cf_ct_cpy+0x1ca>
 22c:	4d 8d 50 ff          	lea    -0x1(%r8),%r10
 230:	49 83 fa 06          	cmp    $0x6,%r10
 234:	0f 86 a6 01 00 00    	jbe    3e0 <cf_ct_cpy+0x1d0>
 23a:	48 89 c8             	mov    %rcx,%rax
 23d:	48 29 d0             	sub    %rdx,%rax
 240:	48 83 e8 01          	sub    $0x1,%rax
 244:	48 83 f8 0e          	cmp    $0xe,%rax
 248:	0f 86 92 01 00 00    	jbe    3e0 <cf_ct_cpy+0x1d0>
 24e:	49 83 fa 0e          	cmp    $0xe,%r10
 252:	0f 86 ca 01 00 00    	jbe    422 <cf_ct_cpy+0x212>
 258:	66 41 0f 6e d1       	movd   %r9d,%xmm2
 25d:	4d 89 c2             	mov    %r8,%r10
 260:	31 c0                	xor    %eax,%eax
 262:	66 0f 60 d2          	punpcklbw %xmm2,%xmm2
 266:	49 83 e2 f0          	and    $0xfffffffffffffff0,%r10
 26a:	66 0f 61 d2          	punpcklwd %xmm2,%xmm2
 26e:	66 0f 70 d2 00       	pshufd $0x0,%xmm2,%xmm2
 273:	66 90                	xchg   %ax,%ax
 275:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
 27c:	00 00 00 00 
 280:	f3 0f 6f 0c 01       	movdqu (%rcx,%rax,1),%xmm1
 285:	f3 0f 6f 04 02       	movdqu (%rdx,%rax,1),%xmm0
 28a:	66 0f ef c1          	pxor   %xmm1,%xmm0
 28e:	66 0f db c2          	pand   %xmm2,%xmm0
 292:	66 0f ef c1          	pxor   %xmm1,%xmm0
 296:	0f 11 04 01          	movups %xmm0,(%rcx,%rax,1)
 29a:	48 83 c0 10          	add    $0x10,%rax
 29e:	4c 39 d0             	cmp    %r10,%rax
 2a1:	75 dd                	jne    280 <cf_ct_cpy+0x70>
 2a3:	4d 39 d0             	cmp    %r10,%r8
 2a6:	0f 84 2e 01 00 00    	je     3da <cf_ct_cpy+0x1ca>
 2ac:	4d 89 c3             	mov    %r8,%r11
 2af:	4d 29 d3             	sub    %r10,%r11
 2b2:	49 8d 43 ff          	lea    -0x1(%r11),%rax
 2b6:	48 83 f8 06          	cmp    $0x6,%rax
 2ba:	76 41                	jbe    2fd <cf_ct_cpy+0xed>
 2bc:	41 0f b6 c1          	movzbl %r9b,%eax
 2c0:	f3 42 0f 7e 14 11    	movq   (%rcx,%r10,1),%xmm2
 2c6:	f3 42 0f 7e 04 12    	movq   (%rdx,%r10,1),%xmm0
 2cc:	88 c4                	mov    %al,%ah
 2ce:	66 0f 6e d8          	movd   %eax,%xmm3
 2d2:	66 0f ef c2          	pxor   %xmm2,%xmm0
 2d6:	4c 89 d8             	mov    %r11,%rax
 2d9:	f2 0f 70 cb 00       	pshuflw $0x0,%xmm3,%xmm1
 2de:	48 83 e0 f8          	and    $0xfffffffffffffff8,%rax
 2e2:	41 83 e3 07          	and    $0x7,%r11d
 2e6:	66 0f db c1          	pand   %xmm1,%xmm0
 2ea:	66 0f ef c2          	pxor   %xmm2,%xmm0
 2ee:	66 42 0f d6 04 11    	movq   %xmm0,(%rcx,%r10,1)
 2f4:	0f 84 e0 00 00 00    	je     3da <cf_ct_cpy+0x1ca>
 2fa:	49 01 c2             	add    %rax,%r10
 2fd:	42 0f b6 1c 11       	movzbl (%rcx,%r10,1),%ebx
 302:	42 0f b6 04 12       	movzbl (%rdx,%r10,1),%eax
 307:	31 d8                	xor    %ebx,%eax
 309:	44 21 c8             	and    %r9d,%eax
 30c:	31 d8                	xor    %ebx,%eax
 30e:	42 88 04 11          	mov    %al,(%rcx,%r10,1)
 312:	49 8d 42 01          	lea    0x1(%r10),%rax
 316:	4c 39 c0             	cmp    %r8,%rax
 319:	0f 83 bb 00 00 00    	jae    3da <cf_ct_cpy+0x1ca>
 31f:	0f b6 1c 01          	movzbl (%rcx,%rax,1),%ebx
 323:	46 0f b6 5c 12 01    	movzbl 0x1(%rdx,%r10,1),%r11d
 329:	41 31 db             	xor    %ebx,%r11d
 32c:	45 21 cb             	and    %r9d,%r11d
 32f:	41 31 db             	xor    %ebx,%r11d
 332:	44 88 1c 01          	mov    %r11b,(%rcx,%rax,1)
 336:	49 8d 42 02          	lea    0x2(%r10),%rax
 33a:	4c 39 c0             	cmp    %r8,%rax
 33d:	0f 83 97 00 00 00    	jae    3da <cf_ct_cpy+0x1ca>
 343:	0f b6 1c 01          	movzbl (%rcx,%rax,1),%ebx
 347:	46 0f b6 5c 12 02    	movzbl 0x2(%rdx,%r10,1),%r11d
 34d:	41 31 db             	xor    %ebx,%r11d
 350:	45 21 cb             	and    %r9d,%r11d
 353:	41 31 db             	xor    %ebx,%r11d
 356:	44 88 1c 01          	mov    %r11b,(%rcx,%rax,1)
 35a:	49 8d 42 03          	lea    0x3(%r10),%rax
 35e:	4c 39 c0             	cmp    %r8,%rax
 361:	73 77                	jae    3da <cf_ct_cpy+0x1ca>
 363:	0f b6 1c 01          	movzbl (%rcx,%rax,1),%ebx
 367:	46 0f b6 5c 12 03    	movzbl 0x3(%rdx,%r10,1),%r11d
 36d:	41 31 db             	xor    %ebx,%r11d
 370:	45 21 cb             	and    %r9d,%r11d
 373:	41 31 db             	xor    %ebx,%r11d
 376:	44 88 1c 01          	mov    %r11b,(%rcx,%rax,1)
 37a:	49 8d 42 04          	lea    0x4(%r10),%rax
 37e:	4c 39 c0             	cmp    %r8,%rax
 381:	73 57                	jae    3da <cf_ct_cpy+0x1ca>
 383:	0f b6 1c 01          	movzbl (%rcx,%rax,1),%ebx
 387:	46 0f b6 5c 12 04    	movzbl 0x4(%rdx,%r10,1),%r11d
 38d:	41 31 db             	xor    %ebx,%r11d
 390:	45 21 cb             	and    %r9d,%r11d
 393:	41 31 db             	xor    %ebx,%r11d
 396:	44 88 1c 01          	mov    %r11b,(%rcx,%rax,1)
 39a:	49 8d 42 05          	lea    0x5(%r10),%rax
 39e:	4c 39 c0             	cmp    %r8,%rax
 3a1:	73 37                	jae    3da <cf_ct_cpy+0x1ca>
 3a3:	0f b6 1c 01          	movzbl (%rcx,%rax,1),%ebx
 3a7:	46 0f b6 5c 12 05    	movzbl 0x5(%rdx,%r10,1),%r11d
 3ad:	41 31 db             	xor    %ebx,%r11d
 3b0:	45 21 cb             	and    %r9d,%r11d
 3b3:	41 31 db             	xor    %ebx,%r11d
 3b6:	44 88 1c 01          	mov    %r11b,(%rcx,%rax,1)
 3ba:	49 8d 42 06          	lea    0x6(%r10),%rax
 3be:	4c 39 c0             	cmp    %r8,%rax
 3c1:	73 17                	jae    3da <cf_ct_cpy+0x1ca>
 3c3:	48 01 c8             	add    %rcx,%rax
 3c6:	42 0f b6 5c 12 06    	movzbl 0x6(%rdx,%r10,1),%ebx
 3cc:	0f b6 08             	movzbl (%rax),%ecx
 3cf:	31 cb                	xor    %ecx,%ebx
 3d1:	89 da                	mov    %ebx,%edx
 3d3:	44 21 ca             	and    %r9d,%edx
 3d6:	31 ca                	xor    %ecx,%edx
 3d8:	88 10                	mov    %dl,(%rax)
 3da:	5b                   	pop    %rbx
 3db:	c3                   	ret
 3dc:	0f 1f 40 00          	nopl   0x0(%rax)
 3e0:	31 c0                	xor    %eax,%eax
 3e2:	0f 1f 84 00 00 00 00 	nopl   0x0(%rax,%rax,1)
 3e9:	00 
 3ea:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
 3f1:	00 00 00 00 
 3f5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
 3fc:	00 00 00 00 
 400:	44 0f b6 1c 01       	movzbl (%rcx,%rax,1),%r11d
 405:	44 0f b6 14 02       	movzbl (%rdx,%rax,1),%r10d
 40a:	45 31 da             	xor    %r11d,%r10d
 40d:	45 21 ca             	and    %r9d,%r10d
 410:	45 31 da             	xor    %r11d,%r10d
 413:	44 88 14 01          	mov    %r10b,(%rcx,%rax,1)
 417:	48 83 c0 01          	add    $0x1,%rax
 41b:	49 39 c0             	cmp    %rax,%r8
 41e:	75 e0                	jne    400 <cf_ct_cpy+0x1f0>
 420:	5b                   	pop    %rbx
 421:	c3                   	ret
 422:	4d 89 c3             	mov    %r8,%r11
 425:	45 31 d2             	xor    %r10d,%r10d
 428:	e9 8f fe ff ff       	jmp    2bc <cf_ct_cpy+0xac>
 42d:	0f 1f 00             	nopl   (%rax)

0000000000000430 <cf_load16_le>:
 430:	0f b7 01             	movzwl (%rcx),%eax
 433:	c3                   	ret
 434:	90                   	nop
 435:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
 43c:	00 00 00 00 

0000000000000440 <cf_load32_le>:
 440:	8b 01                	mov    (%rcx),%eax
 442:	c3                   	ret
 443:	66 90                	xchg   %ax,%ax
 445:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
 44c:	00 00 00 00 

0000000000000450 <cf_load64_le>:
 450:	48 8b 01             	mov    (%rcx),%rax
 453:	c3                   	ret
 454:	90                   	nop
 455:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
 45c:	00 00 00 00 

0000000000000460 <cf_load16_be>:
 460:	0f b7 01             	movzwl (%rcx),%eax
 463:	66 c1 c0 08          	rol    $0x8,%ax
 467:	c3                   	ret
 468:	0f 1f 84 00 00 00 00 	nopl   0x0(%rax,%rax,1)
 46f:	00 

0000000000000470 <cf_load32_be>:
 470:	8b 01                	mov    (%rcx),%eax
 472:	0f c8                	bswap  %eax
 474:	c3                   	ret
 475:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
 47c:	00 00 00 00 

0000000000000480 <cf_load64_be>:
 480:	48 8b 01             	mov    (%rcx),%rax
 483:	48 0f c8             	bswap  %rax
 486:	c3                   	ret
 487:	66 0f 1f 84 00 00 00 	nopw   0x0(%rax,%rax,1)
 48e:	00 00 

0000000000000490 <cf_store16_le>:
 490:	66 89 11             	mov    %dx,(%rcx)
 493:	c3                   	ret
 494:	90                   	nop
 495:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
 49c:	00 00 00 00 

00000000000004a0 <cf_store32_le>:
 4a0:	89 11                	mov    %edx,(%rcx)
 4a2:	c3                   	ret
 4a3:	66 90                	xchg   %ax,%ax
 4a5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
 4ac:	00 00 00 00 

00000000000004b0 <cf_store64_le>:
 4b0:	48 89 11             	mov    %rdx,(%rcx)
 4b3:	c3                   	ret
 4b4:	90                   	nop
 4b5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
 4bc:	00 00 00 00 

00000000000004c0 <cf_store16_be>:
 4c0:	66 c1 c2 08          	rol    $0x8,%dx
 4c4:	66 89 11             	mov    %dx,(%rcx)
 4c7:	c3                   	ret
 4c8:	0f 1f 84 00 00 00 00 	nopl   0x0(%rax,%rax,1)
 4cf:	00 

00000000000004d0 <cf_store32_be>:
 4d0:	0f ca                	bswap  %edx
 4d2:	89 11                	mov    %edx,(%rcx)
 4d4:	c3                   	ret
 4d5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
 4dc:	00 00 00 00 

00000000000004e0 <cf_store64_be>:
 4e0:	48 0f ca             	bswap  %rdx
 4e3:	48 89 11             	mov    %rdx,(%rcx)
 4e6:	c3                   	ret
 4e7:	66 0f 1f 84 00 00 00 	nopw   0x0(%rax,%rax,1)
 4ee:	00 00 

00000000000004f0 <cf_add_overflow_u64>:
 4f0:	48 01 ca             	add    %rcx,%rdx
 4f3:	72 0b                	jb     500 <cf_add_overflow_u64+0x10>
 4f5:	4d 85 c0             	test   %r8,%r8
 4f8:	74 03                	je     4fd <cf_add_overflow_u64+0xd>
 4fa:	49 89 10             	mov    %rdx,(%r8)
 4fd:	31 c0                	xor    %eax,%eax
 4ff:	c3                   	ret
 500:	b8 01 00 00 00       	mov    $0x1,%eax
 505:	c3                   	ret
 506:	66 2e 0f 1f 84 00 00 	cs nopw 0x0(%rax,%rax,1)
 50d:	00 00 00 

0000000000000510 <cf_mul_overflow_u64>:
 510:	49 89 d1             	mov    %rdx,%r9
 513:	48 85 c9             	test   %rcx,%rcx
 516:	74 08                	je     520 <cf_mul_overflow_u64+0x10>
 518:	48 89 c8             	mov    %rcx,%rax
 51b:	49 f7 e1             	mul    %r9
 51e:	70 0f                	jo     52f <cf_mul_overflow_u64+0x1f>
 520:	4d 85 c0             	test   %r8,%r8
 523:	74 07                	je     52c <cf_mul_overflow_u64+0x1c>
 525:	49 0f af c9          	imul   %r9,%rcx
 529:	49 89 08             	mov    %rcx,(%r8)
 52c:	31 c0                	xor    %eax,%eax
 52e:	c3                   	ret
 52f:	b8 01 00 00 00       	mov    $0x1,%eax
 534:	c3                   	ret
 535:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
 53c:	00 00 00 00 

0000000000000540 <cf_size_to_u32>:
 540:	b8 01 00 00 00       	mov    $0x1,%eax
 545:	49 89 c8             	mov    %rcx,%r8
 548:	49 c1 e8 20          	shr    $0x20,%r8
 54c:	75 09                	jne    557 <cf_size_to_u32+0x17>
 54e:	48 85 d2             	test   %rdx,%rdx
 551:	74 02                	je     555 <cf_size_to_u32+0x15>
 553:	89 0a                	mov    %ecx,(%rdx)
 555:	31 c0                	xor    %eax,%eax
 557:	c3                   	ret
 558:	0f 1f 84 00 00 00 00 	nopl   0x0(%rax,%rax,1)
 55f:	00 

0000000000000560 <cf_spans_overlap>:
 560:	48 85 c9             	test   %rcx,%rcx
 563:	74 23                	je     588 <cf_spans_overlap+0x28>
 565:	4d 85 c0             	test   %r8,%r8
 568:	74 1e                	je     588 <cf_spans_overlap+0x28>
 56a:	48 85 d2             	test   %rdx,%rdx
 56d:	74 19                	je     588 <cf_spans_overlap+0x28>
 56f:	4d 85 c9             	test   %r9,%r9
 572:	74 14                	je     588 <cf_spans_overlap+0x28>
 574:	4c 39 c1             	cmp    %r8,%rcx
 577:	73 17                	jae    590 <cf_spans_overlap+0x30>
 579:	49 29 c8             	sub    %rcx,%r8
 57c:	31 c0                	xor    %eax,%eax
 57e:	49 39 d0             	cmp    %rdx,%r8
 581:	0f 92 c0             	setb   %al
 584:	c3                   	ret
 585:	0f 1f 00             	nopl   (%rax)
 588:	31 c0                	xor    %eax,%eax
 58a:	c3                   	ret
 58b:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
 590:	4c 29 c1             	sub    %r8,%rcx
 593:	31 c0                	xor    %eax,%eax
 595:	4c 39 c9             	cmp    %r9,%rcx
 598:	0f 92 c0             	setb   %al
 59b:	c3                   	ret
 59c:	0f 1f 40 00          	nopl   0x0(%rax)

00000000000005a0 <cf_check_input>:
 5a0:	48 85 c9             	test   %rcx,%rcx
 5a3:	0f 95 c0             	setne  %al
 5a6:	48 85 d2             	test   %rdx,%rdx
 5a9:	0f 94 c2             	sete   %dl
 5ac:	09 d0                	or     %edx,%eax
 5ae:	0f b6 c0             	movzbl %al,%eax
 5b1:	83 e8 01             	sub    $0x1,%eax
 5b4:	c3                   	ret
 5b5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
 5bc:	00 00 00 00 

00000000000005c0 <cf_check_bounds>:
 5c0:	48 39 d1             	cmp    %rdx,%rcx
 5c3:	0f 92 c0             	setb   %al
 5c6:	49 39 c8             	cmp    %rcx,%r8
 5c9:	0f 92 c2             	setb   %dl
 5cc:	09 d0                	or     %edx,%eax
 5ce:	0f b6 c0             	movzbl %al,%eax
 5d1:	f7 d8                	neg    %eax
 5d3:	c3                   	ret
 5d4:	90                   	nop
 5d5:	90                   	nop
 5d6:	90                   	nop
 5d7:	90                   	nop
 5d8:	90                   	nop
 5d9:	90                   	nop
 5da:	90                   	nop
 5db:	90                   	nop
 5dc:	90                   	nop
 5dd:	90                   	nop
 5de:	90                   	nop
 5df:	90                   	nop
 5e0:	90                   	nop
 5e1:	90                   	nop
 5e2:	90                   	nop
 5e3:	90                   	nop
 5e4:	90                   	nop
 5e5:	90                   	nop
 5e6:	90                   	nop
 5e7:	90                   	nop
 5e8:	90                   	nop
 5e9:	90                   	nop
 5ea:	90                   	nop
 5eb:	90                   	nop
 5ec:	90                   	nop
 5ed:	90                   	nop
 5ee:	90                   	nop
 5ef:	90                   	nop
 5f0:	90                   	nop
 5f1:	90                   	nop
 5f2:	90                   	nop
 5f3:	90                   	nop
 5f4:	90                   	nop
 5f5:	90                   	nop
 5f6:	90                   	nop
 5f7:	90                   	nop
 5f8:	90                   	nop
 5f9:	90                   	nop
 5fa:	90                   	nop
 5fb:	90                   	nop
 5fc:	90                   	nop
 5fd:	90                   	nop
 5fe:	90                   	nop
 5ff:	90                   	nop
