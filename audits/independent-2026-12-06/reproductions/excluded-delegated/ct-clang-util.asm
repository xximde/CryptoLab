
H:\code\Projects\CryptoLab\audits\independent-2026-12-06\reproductions\ct-clang-util.obj:     file format pe-x86-64


Disassembly of section .text:

0000000000000000 <cf_scrub>:
   0:	48 85 c9             	test   %rcx,%rcx
   3:	0f 94 c0             	sete   %al
   6:	48 85 d2             	test   %rdx,%rdx
   9:	41 0f 94 c0          	sete   %r8b
   d:	41 08 c0             	or     %al,%r8b
  10:	75 7a                	jne    8c <cf_scrub+0x8c>
  12:	89 d0                	mov    %edx,%eax
  14:	83 e0 07             	and    $0x7,%eax
  17:	48 83 fa 08          	cmp    $0x8,%rdx
  1b:	73 05                	jae    22 <cf_scrub+0x22>
  1d:	45 31 c0             	xor    %r8d,%r8d
  20:	eb 4b                	jmp    6d <cf_scrub+0x6d>
  22:	48 83 e2 f8          	and    $0xfffffffffffffff8,%rdx
  26:	45 31 c0             	xor    %r8d,%r8d
  29:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
  30:	42 c6 04 01 00       	movb   $0x0,(%rcx,%r8,1)
  35:	42 c6 44 01 01 00    	movb   $0x0,0x1(%rcx,%r8,1)
  3b:	42 c6 44 01 02 00    	movb   $0x0,0x2(%rcx,%r8,1)
  41:	42 c6 44 01 03 00    	movb   $0x0,0x3(%rcx,%r8,1)
  47:	42 c6 44 01 04 00    	movb   $0x0,0x4(%rcx,%r8,1)
  4d:	42 c6 44 01 05 00    	movb   $0x0,0x5(%rcx,%r8,1)
  53:	42 c6 44 01 06 00    	movb   $0x0,0x6(%rcx,%r8,1)
  59:	42 c6 44 01 07 00    	movb   $0x0,0x7(%rcx,%r8,1)
  5f:	49 83 c0 08          	add    $0x8,%r8
  63:	4c 39 c2             	cmp    %r8,%rdx
  66:	75 c8                	jne    30 <cf_scrub+0x30>
  68:	48 85 c0             	test   %rax,%rax
  6b:	74 1f                	je     8c <cf_scrub+0x8c>
  6d:	4c 01 c1             	add    %r8,%rcx
  70:	31 d2                	xor    %edx,%edx
  72:	66 66 66 66 66 2e 0f 	data16 data16 data16 data16 cs nopw 0x0(%rax,%rax,1)
  79:	1f 84 00 00 00 00 00 
  80:	c6 04 11 00          	movb   $0x0,(%rcx,%rdx,1)
  84:	48 ff c2             	inc    %rdx
  87:	48 39 d0             	cmp    %rdx,%rax
  8a:	75 f4                	jne    80 <cf_scrub+0x80>
  8c:	c3                   	ret
  8d:	0f 1f 00             	nopl   (%rax)

0000000000000090 <cf_ct_eq>:
  90:	31 c0                	xor    %eax,%eax
  92:	48 85 c9             	test   %rcx,%rcx
  95:	0f 84 bb 00 00 00    	je     156 <cf_ct_eq+0xc6>
  9b:	48 85 d2             	test   %rdx,%rdx
  9e:	0f 84 b2 00 00 00    	je     156 <cf_ct_eq+0xc6>
  a4:	4d 85 c0             	test   %r8,%r8
  a7:	74 10                	je     b9 <cf_ct_eq+0x29>
  a9:	49 83 f8 08          	cmp    $0x8,%r8
  ad:	73 10                	jae    bf <cf_ct_eq+0x2f>
  af:	45 31 c9             	xor    %r9d,%r9d
  b2:	31 c0                	xor    %eax,%eax
  b4:	e9 80 00 00 00       	jmp    139 <cf_ct_eq+0xa9>
  b9:	b8 01 00 00 00       	mov    $0x1,%eax
  be:	c3                   	ret
  bf:	4d 89 c1             	mov    %r8,%r9
  c2:	49 83 e1 f8          	and    $0xfffffffffffffff8,%r9
  c6:	66 0f ef c9          	pxor   %xmm1,%xmm1
  ca:	31 c0                	xor    %eax,%eax
  cc:	66 0f ef d2          	pxor   %xmm2,%xmm2
  d0:	66 0f ef c0          	pxor   %xmm0,%xmm0
  d4:	66 66 66 2e 0f 1f 84 	data16 data16 cs nopw 0x0(%rax,%rax,1)
  db:	00 00 00 00 00 
  e0:	44 8b 14 02          	mov    (%rdx,%rax,1),%r10d
  e4:	44 8b 5c 02 04       	mov    0x4(%rdx,%rax,1),%r11d
  e9:	44 33 14 01          	xor    (%rcx,%rax,1),%r10d
  ed:	66 41 0f 6e da       	movd   %r10d,%xmm3
  f2:	44 33 5c 01 04       	xor    0x4(%rcx,%rax,1),%r11d
  f7:	66 41 0f 6e e3       	movd   %r11d,%xmm4
  fc:	66 0f 60 d9          	punpcklbw %xmm1,%xmm3
 100:	66 0f 61 d9          	punpcklwd %xmm1,%xmm3
 104:	66 0f eb d3          	por    %xmm3,%xmm2
 108:	66 0f 60 e1          	punpcklbw %xmm1,%xmm4
 10c:	66 0f 61 e1          	punpcklwd %xmm1,%xmm4
 110:	66 0f eb c4          	por    %xmm4,%xmm0
 114:	48 83 c0 08          	add    $0x8,%rax
 118:	49 39 c1             	cmp    %rax,%r9
 11b:	75 c3                	jne    e0 <cf_ct_eq+0x50>
 11d:	66 0f eb c2          	por    %xmm2,%xmm0
 121:	66 0f 70 c8 ee       	pshufd $0xee,%xmm0,%xmm1
 126:	66 0f eb c8          	por    %xmm0,%xmm1
 12a:	66 0f 70 c1 55       	pshufd $0x55,%xmm1,%xmm0
 12f:	66 0f eb c1          	por    %xmm1,%xmm0
 133:	66 0f 7e c0          	movd   %xmm0,%eax
 137:	eb 13                	jmp    14c <cf_ct_eq+0xbc>
 139:	46 0f b6 14 0a       	movzbl (%rdx,%r9,1),%r10d
 13e:	46 32 14 09          	xor    (%rcx,%r9,1),%r10b
 142:	45 0f b6 d2          	movzbl %r10b,%r10d
 146:	44 09 d0             	or     %r10d,%eax
 149:	49 ff c1             	inc    %r9
 14c:	4d 39 c8             	cmp    %r9,%r8
 14f:	75 e8                	jne    139 <cf_ct_eq+0xa9>
 151:	ff c8                	dec    %eax
 153:	c1 e8 1f             	shr    $0x1f,%eax
 156:	c3                   	ret
 157:	66 0f 1f 84 00 00 00 	nopw   0x0(%rax,%rax,1)
 15e:	00 00 

0000000000000160 <cf_ct_cpy>:
 160:	56                   	push   %rsi
 161:	57                   	push   %rdi
 162:	53                   	push   %rbx
 163:	48 85 c9             	test   %rcx,%rcx
 166:	0f 94 c0             	sete   %al
 169:	48 85 d2             	test   %rdx,%rdx
 16c:	41 0f 94 c2          	sete   %r10b
 170:	41 08 c2             	or     %al,%r10b
 173:	4d 85 c0             	test   %r8,%r8
 176:	0f 94 c0             	sete   %al
 179:	44 08 d0             	or     %r10b,%al
 17c:	0f 85 98 00 00 00    	jne    21a <cf_ct_cpy+0xba>
 182:	44 89 c8             	mov    %r9d,%eax
 185:	f6 d0                	not    %al
 187:	49 83 f8 04          	cmp    $0x4,%r8
 18b:	72 1b                	jb     1a8 <cf_ct_cpy+0x48>
 18d:	4e 8d 14 01          	lea    (%rcx,%r8,1),%r10
 191:	4e 8d 1c 02          	lea    (%rdx,%r8,1),%r11
 195:	4c 39 d9             	cmp    %r11,%rcx
 198:	41 0f 92 c3          	setb   %r11b
 19c:	4c 39 d2             	cmp    %r10,%rdx
 19f:	41 0f 92 c2          	setb   %r10b
 1a3:	45 84 d3             	test   %r10b,%r11b
 1a6:	74 76                	je     21e <cf_ct_cpy+0xbe>
 1a8:	45 31 d2             	xor    %r10d,%r10d
 1ab:	4d 8d 5a 01          	lea    0x1(%r10),%r11
 1af:	41 f6 c0 01          	test   $0x1,%r8b
 1b3:	74 19                	je     1ce <cf_ct_cpy+0x6e>
 1b5:	42 0f b6 1c 11       	movzbl (%rcx,%r10,1),%ebx
 1ba:	20 c3                	and    %al,%bl
 1bc:	42 0f b6 34 12       	movzbl (%rdx,%r10,1),%esi
 1c1:	44 20 ce             	and    %r9b,%sil
 1c4:	40 08 de             	or     %bl,%sil
 1c7:	42 88 34 11          	mov    %sil,(%rcx,%r10,1)
 1cb:	4d 89 da             	mov    %r11,%r10
 1ce:	4d 39 d8             	cmp    %r11,%r8
 1d1:	74 47                	je     21a <cf_ct_cpy+0xba>
 1d3:	66 66 66 66 2e 0f 1f 	data16 data16 data16 cs nopw 0x0(%rax,%rax,1)
 1da:	84 00 00 00 00 00 
 1e0:	46 0f b6 1c 11       	movzbl (%rcx,%r10,1),%r11d
 1e5:	41 20 c3             	and    %al,%r11b
 1e8:	42 0f b6 1c 12       	movzbl (%rdx,%r10,1),%ebx
 1ed:	44 20 cb             	and    %r9b,%bl
 1f0:	44 08 db             	or     %r11b,%bl
 1f3:	42 88 1c 11          	mov    %bl,(%rcx,%r10,1)
 1f7:	46 0f b6 5c 11 01    	movzbl 0x1(%rcx,%r10,1),%r11d
 1fd:	41 20 c3             	and    %al,%r11b
 200:	42 0f b6 5c 12 01    	movzbl 0x1(%rdx,%r10,1),%ebx
 206:	44 20 cb             	and    %r9b,%bl
 209:	44 08 db             	or     %r11b,%bl
 20c:	42 88 5c 11 01       	mov    %bl,0x1(%rcx,%r10,1)
 211:	49 83 c2 02          	add    $0x2,%r10
 215:	4d 39 d0             	cmp    %r10,%r8
 218:	75 c6                	jne    1e0 <cf_ct_cpy+0x80>
 21a:	5b                   	pop    %rbx
 21b:	5f                   	pop    %rdi
 21c:	5e                   	pop    %rsi
 21d:	c3                   	ret
 21e:	45 0f b6 d9          	movzbl %r9b,%r11d
 222:	49 83 f8 20          	cmp    $0x20,%r8
 226:	73 08                	jae    230 <cf_ct_cpy+0xd0>
 228:	45 31 d2             	xor    %r10d,%r10d
 22b:	e9 95 00 00 00       	jmp    2c5 <cf_ct_cpy+0x165>
 230:	4d 89 c2             	mov    %r8,%r10
 233:	49 83 e2 e0          	and    $0xffffffffffffffe0,%r10
 237:	66 41 0f 6e c3       	movd   %r11d,%xmm0
 23c:	66 0f 60 c0          	punpcklbw %xmm0,%xmm0
 240:	f2 0f 70 c0 00       	pshuflw $0x0,%xmm0,%xmm0
 245:	66 0f 70 c0 44       	pshufd $0x44,%xmm0,%xmm0
 24a:	31 f6                	xor    %esi,%esi
 24c:	0f b6 f8             	movzbl %al,%edi
 24f:	66 0f 6e cf          	movd   %edi,%xmm1
 253:	66 0f 60 c9          	punpcklbw %xmm1,%xmm1
 257:	f2 0f 70 c9 00       	pshuflw $0x0,%xmm1,%xmm1
 25c:	66 0f 70 c9 44       	pshufd $0x44,%xmm1,%xmm1
 261:	66 66 66 66 66 66 2e 	data16 data16 data16 data16 data16 cs nopw 0x0(%rax,%rax,1)
 268:	0f 1f 84 00 00 00 00 
 26f:	00 
 270:	f3 0f 6f 14 31       	movdqu (%rcx,%rsi,1),%xmm2
 275:	f3 0f 6f 5c 31 10    	movdqu 0x10(%rcx,%rsi,1),%xmm3
 27b:	66 0f db d1          	pand   %xmm1,%xmm2
 27f:	66 0f db d9          	pand   %xmm1,%xmm3
 283:	f3 0f 6f 24 32       	movdqu (%rdx,%rsi,1),%xmm4
 288:	f3 0f 6f 6c 32 10    	movdqu 0x10(%rdx,%rsi,1),%xmm5
 28e:	66 0f db e0          	pand   %xmm0,%xmm4
 292:	66 0f eb e2          	por    %xmm2,%xmm4
 296:	66 0f db e8          	pand   %xmm0,%xmm5
 29a:	66 0f eb eb          	por    %xmm3,%xmm5
 29e:	f3 0f 7f 24 31       	movdqu %xmm4,(%rcx,%rsi,1)
 2a3:	f3 0f 7f 6c 31 10    	movdqu %xmm5,0x10(%rcx,%rsi,1)
 2a9:	48 83 c6 20          	add    $0x20,%rsi
 2ad:	49 39 f2             	cmp    %rsi,%r10
 2b0:	75 be                	jne    270 <cf_ct_cpy+0x110>
 2b2:	4d 39 d0             	cmp    %r10,%r8
 2b5:	0f 84 5f ff ff ff    	je     21a <cf_ct_cpy+0xba>
 2bb:	41 f6 c0 1c          	test   $0x1c,%r8b
 2bf:	0f 84 e6 fe ff ff    	je     1ab <cf_ct_cpy+0x4b>
 2c5:	4c 89 d6             	mov    %r10,%rsi
 2c8:	4d 89 c2             	mov    %r8,%r10
 2cb:	49 83 e2 fc          	and    $0xfffffffffffffffc,%r10
 2cf:	66 41 0f 6e c3       	movd   %r11d,%xmm0
 2d4:	66 0f 60 c0          	punpcklbw %xmm0,%xmm0
 2d8:	f2 0f 70 c0 00       	pshuflw $0x0,%xmm0,%xmm0
 2dd:	44 0f b6 d8          	movzbl %al,%r11d
 2e1:	66 41 0f 6e cb       	movd   %r11d,%xmm1
 2e6:	66 0f 60 c9          	punpcklbw %xmm1,%xmm1
 2ea:	f2 0f 70 c9 00       	pshuflw $0x0,%xmm1,%xmm1
 2ef:	90                   	nop
 2f0:	66 0f 6e 14 31       	movd   (%rcx,%rsi,1),%xmm2
 2f5:	66 0f db d1          	pand   %xmm1,%xmm2
 2f9:	66 0f 6e 1c 32       	movd   (%rdx,%rsi,1),%xmm3
 2fe:	66 0f db d8          	pand   %xmm0,%xmm3
 302:	66 0f eb da          	por    %xmm2,%xmm3
 306:	66 0f 7e 1c 31       	movd   %xmm3,(%rcx,%rsi,1)
 30b:	48 83 c6 04          	add    $0x4,%rsi
 30f:	49 39 f2             	cmp    %rsi,%r10
 312:	75 dc                	jne    2f0 <cf_ct_cpy+0x190>
 314:	4d 39 d0             	cmp    %r10,%r8
 317:	0f 84 fd fe ff ff    	je     21a <cf_ct_cpy+0xba>
 31d:	e9 89 fe ff ff       	jmp    1ab <cf_ct_cpy+0x4b>
 322:	66 66 66 66 66 2e 0f 	data16 data16 data16 data16 cs nopw 0x0(%rax,%rax,1)
 329:	1f 84 00 00 00 00 00 

0000000000000330 <cf_load16_le>:
 330:	0f b7 01             	movzwl (%rcx),%eax
 333:	c3                   	ret
 334:	66 66 66 2e 0f 1f 84 	data16 data16 cs nopw 0x0(%rax,%rax,1)
 33b:	00 00 00 00 00 

0000000000000340 <cf_load32_le>:
 340:	8b 01                	mov    (%rcx),%eax
 342:	c3                   	ret
 343:	66 66 66 66 2e 0f 1f 	data16 data16 data16 cs nopw 0x0(%rax,%rax,1)
 34a:	84 00 00 00 00 00 

0000000000000350 <cf_load64_le>:
 350:	48 8b 01             	mov    (%rcx),%rax
 353:	c3                   	ret
 354:	66 66 66 2e 0f 1f 84 	data16 data16 cs nopw 0x0(%rax,%rax,1)
 35b:	00 00 00 00 00 

0000000000000360 <cf_load16_be>:
 360:	0f b7 01             	movzwl (%rcx),%eax
 363:	66 c1 c0 08          	rol    $0x8,%ax
 367:	c3                   	ret
 368:	0f 1f 84 00 00 00 00 	nopl   0x0(%rax,%rax,1)
 36f:	00 

0000000000000370 <cf_load32_be>:
 370:	8b 01                	mov    (%rcx),%eax
 372:	0f c8                	bswap  %eax
 374:	c3                   	ret
 375:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
 37c:	00 00 00 00 

0000000000000380 <cf_load64_be>:
 380:	48 8b 01             	mov    (%rcx),%rax
 383:	48 0f c8             	bswap  %rax
 386:	c3                   	ret
 387:	66 0f 1f 84 00 00 00 	nopw   0x0(%rax,%rax,1)
 38e:	00 00 

0000000000000390 <cf_store16_le>:
 390:	66 89 11             	mov    %dx,(%rcx)
 393:	c3                   	ret
 394:	66 66 66 2e 0f 1f 84 	data16 data16 cs nopw 0x0(%rax,%rax,1)
 39b:	00 00 00 00 00 

00000000000003a0 <cf_store32_le>:
 3a0:	89 11                	mov    %edx,(%rcx)
 3a2:	c3                   	ret
 3a3:	66 66 66 66 2e 0f 1f 	data16 data16 data16 cs nopw 0x0(%rax,%rax,1)
 3aa:	84 00 00 00 00 00 

00000000000003b0 <cf_store64_le>:
 3b0:	48 89 11             	mov    %rdx,(%rcx)
 3b3:	c3                   	ret
 3b4:	66 66 66 2e 0f 1f 84 	data16 data16 cs nopw 0x0(%rax,%rax,1)
 3bb:	00 00 00 00 00 

00000000000003c0 <cf_store16_be>:
 3c0:	66 c1 c2 08          	rol    $0x8,%dx
 3c4:	66 89 11             	mov    %dx,(%rcx)
 3c7:	c3                   	ret
 3c8:	0f 1f 84 00 00 00 00 	nopl   0x0(%rax,%rax,1)
 3cf:	00 

00000000000003d0 <cf_store32_be>:
 3d0:	0f ca                	bswap  %edx
 3d2:	89 11                	mov    %edx,(%rcx)
 3d4:	c3                   	ret
 3d5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
 3dc:	00 00 00 00 

00000000000003e0 <cf_store64_be>:
 3e0:	48 0f ca             	bswap  %rdx
 3e3:	48 89 11             	mov    %rdx,(%rcx)
 3e6:	c3                   	ret
 3e7:	66 0f 1f 84 00 00 00 	nopw   0x0(%rax,%rax,1)
 3ee:	00 00 

00000000000003f0 <cf_add_overflow_u64>:
 3f0:	b8 01 00 00 00       	mov    $0x1,%eax
 3f5:	48 01 d1             	add    %rdx,%rcx
 3f8:	72 0a                	jb     404 <cf_add_overflow_u64+0x14>
 3fa:	31 c0                	xor    %eax,%eax
 3fc:	4d 85 c0             	test   %r8,%r8
 3ff:	74 03                	je     404 <cf_add_overflow_u64+0x14>
 401:	49 89 08             	mov    %rcx,(%r8)
 404:	c3                   	ret
 405:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
 40c:	00 00 00 00 

0000000000000410 <cf_mul_overflow_u64>:
 410:	49 89 d1             	mov    %rdx,%r9
 413:	48 85 c9             	test   %rcx,%rcx
 416:	74 0d                	je     425 <cf_mul_overflow_u64+0x15>
 418:	48 89 c8             	mov    %rcx,%rax
 41b:	49 f7 e1             	mul    %r9
 41e:	b8 01 00 00 00       	mov    $0x1,%eax
 423:	70 0e                	jo     433 <cf_mul_overflow_u64+0x23>
 425:	31 c0                	xor    %eax,%eax
 427:	4d 85 c0             	test   %r8,%r8
 42a:	74 07                	je     433 <cf_mul_overflow_u64+0x23>
 42c:	4c 0f af c9          	imul   %rcx,%r9
 430:	4d 89 08             	mov    %r9,(%r8)
 433:	c3                   	ret
 434:	66 66 66 2e 0f 1f 84 	data16 data16 cs nopw 0x0(%rax,%rax,1)
 43b:	00 00 00 00 00 

0000000000000440 <cf_size_to_u32>:
 440:	48 89 c8             	mov    %rcx,%rax
 443:	48 c1 e8 20          	shr    $0x20,%rax
 447:	b8 01 00 00 00       	mov    $0x1,%eax
 44c:	75 09                	jne    457 <cf_size_to_u32+0x17>
 44e:	31 c0                	xor    %eax,%eax
 450:	48 85 d2             	test   %rdx,%rdx
 453:	74 02                	je     457 <cf_size_to_u32+0x17>
 455:	89 0a                	mov    %ecx,(%rdx)
 457:	c3                   	ret
 458:	0f 1f 84 00 00 00 00 	nopl   0x0(%rax,%rax,1)
 45f:	00 

0000000000000460 <cf_spans_overlap>:
 460:	31 c0                	xor    %eax,%eax
 462:	48 85 c9             	test   %rcx,%rcx
 465:	74 38                	je     49f <cf_spans_overlap+0x3f>
 467:	4d 85 c0             	test   %r8,%r8
 46a:	74 33                	je     49f <cf_spans_overlap+0x3f>
 46c:	48 85 d2             	test   %rdx,%rdx
 46f:	74 2e                	je     49f <cf_spans_overlap+0x3f>
 471:	4d 85 c9             	test   %r9,%r9
 474:	74 29                	je     49f <cf_spans_overlap+0x3f>
 476:	48 89 c8             	mov    %rcx,%rax
 479:	4c 29 c0             	sub    %r8,%rax
 47c:	49 89 c2             	mov    %rax,%r10
 47f:	49 f7 da             	neg    %r10
 482:	45 31 db             	xor    %r11d,%r11d
 485:	49 39 d2             	cmp    %rdx,%r10
 488:	41 0f 92 c3          	setb   %r11b
 48c:	31 d2                	xor    %edx,%edx
 48e:	4c 39 c8             	cmp    %r9,%rax
 491:	0f 92 c2             	setb   %dl
 494:	4c 39 c1             	cmp    %r8,%rcx
 497:	44 0f 43 da          	cmovae %edx,%r11d
 49b:	41 0f b6 c3          	movzbl %r11b,%eax
 49f:	c3                   	ret

00000000000004a0 <cf_check_input>:
 4a0:	48 85 d2             	test   %rdx,%rdx
 4a3:	0f 95 c0             	setne  %al
 4a6:	48 85 c9             	test   %rcx,%rcx
 4a9:	0f 94 c1             	sete   %cl
 4ac:	20 c1                	and    %al,%cl
 4ae:	0f b6 c1             	movzbl %cl,%eax
 4b1:	f7 d8                	neg    %eax
 4b3:	c3                   	ret
 4b4:	66 66 66 2e 0f 1f 84 	data16 data16 cs nopw 0x0(%rax,%rax,1)
 4bb:	00 00 00 00 00 

00000000000004c0 <cf_check_bounds>:
 4c0:	48 39 d1             	cmp    %rdx,%rcx
 4c3:	0f 92 c0             	setb   %al
 4c6:	4c 39 c1             	cmp    %r8,%rcx
 4c9:	0f 97 c1             	seta   %cl
 4cc:	08 c1                	or     %al,%cl
 4ce:	0f b6 c1             	movzbl %cl,%eax
 4d1:	f7 d8                	neg    %eax
 4d3:	c3                   	ret
