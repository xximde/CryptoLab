
H:\code\Projects\CryptoLab\audits\independent-2026-12-06\reproductions\ct-gcc-sha2_256.obj:     file format pe-x86-64


Disassembly of section .text:

0000000000000000 <sha2_256_compress>:
       0:	41 57                	push   %r15
       2:	41 56                	push   %r14
       4:	41 55                	push   %r13
       6:	41 54                	push   %r12
       8:	55                   	push   %rbp
       9:	57                   	push   %rdi
       a:	56                   	push   %rsi
       b:	53                   	push   %rbx
       c:	48 81 ec 68 01 00 00 	sub    $0x168,%rsp
      13:	66 0f 6f 05 00 00 00 	movdqa 0x0(%rip),%xmm0        # 1b <sha2_256_compress+0x1b>
      1a:	00 
			17: IMAGE_REL_AMD64_REL32	.rdata
      1b:	0f 29 44 24 60       	movaps %xmm0,0x60(%rsp)
      20:	66 0f 6f 05 10 00 00 	movdqa 0x10(%rip),%xmm0        # 38 <sha2_256_compress+0x38>
      27:	00 
			24: IMAGE_REL_AMD64_REL32	.rdata
      28:	48 89 cf             	mov    %rcx,%rdi
      2b:	0f 29 44 24 70       	movaps %xmm0,0x70(%rsp)
      30:	66 0f 6f 05 20 00 00 	movdqa 0x20(%rip),%xmm0        # 58 <sha2_256_compress+0x58>
      37:	00 
			34: IMAGE_REL_AMD64_REL32	.rdata
      38:	0f 29 84 24 80 00 00 	movaps %xmm0,0x80(%rsp)
      3f:	00 
      40:	66 0f 6f 05 30 00 00 	movdqa 0x30(%rip),%xmm0        # 78 <sha2_256_compress+0x78>
      47:	00 
			44: IMAGE_REL_AMD64_REL32	.rdata
      48:	0f 29 84 24 90 00 00 	movaps %xmm0,0x90(%rsp)
      4f:	00 
      50:	66 0f 6f 05 40 00 00 	movdqa 0x40(%rip),%xmm0        # 98 <sha2_256_compress+0x98>
      57:	00 
			54: IMAGE_REL_AMD64_REL32	.rdata
      58:	0f 29 84 24 a0 00 00 	movaps %xmm0,0xa0(%rsp)
      5f:	00 
      60:	66 0f 6f 05 50 00 00 	movdqa 0x50(%rip),%xmm0        # b8 <sha2_256_compress+0xb8>
      67:	00 
			64: IMAGE_REL_AMD64_REL32	.rdata
      68:	0f 29 84 24 b0 00 00 	movaps %xmm0,0xb0(%rsp)
      6f:	00 
      70:	66 0f 6f 05 60 00 00 	movdqa 0x60(%rip),%xmm0        # d8 <sha2_256_compress+0xd8>
      77:	00 
			74: IMAGE_REL_AMD64_REL32	.rdata
      78:	0f 29 84 24 c0 00 00 	movaps %xmm0,0xc0(%rsp)
      7f:	00 
      80:	66 0f 6f 05 70 00 00 	movdqa 0x70(%rip),%xmm0        # f8 <sha2_256_compress+0xf8>
      87:	00 
			84: IMAGE_REL_AMD64_REL32	.rdata
      88:	0f 29 84 24 d0 00 00 	movaps %xmm0,0xd0(%rsp)
      8f:	00 
      90:	66 0f 6f 05 80 00 00 	movdqa 0x80(%rip),%xmm0        # 118 <sha2_256_compress+0x118>
      97:	00 
			94: IMAGE_REL_AMD64_REL32	.rdata
      98:	0f 29 84 24 e0 00 00 	movaps %xmm0,0xe0(%rsp)
      9f:	00 
      a0:	66 0f 6f 05 90 00 00 	movdqa 0x90(%rip),%xmm0        # 138 <sha2_256_compress+0x138>
      a7:	00 
			a4: IMAGE_REL_AMD64_REL32	.rdata
      a8:	0f 29 84 24 f0 00 00 	movaps %xmm0,0xf0(%rsp)
      af:	00 
      b0:	66 0f 6f 05 a0 00 00 	movdqa 0xa0(%rip),%xmm0        # 158 <sha2_256_compress+0x158>
      b7:	00 
			b4: IMAGE_REL_AMD64_REL32	.rdata
      b8:	0f 29 84 24 00 01 00 	movaps %xmm0,0x100(%rsp)
      bf:	00 
      c0:	66 0f 6f 05 b0 00 00 	movdqa 0xb0(%rip),%xmm0        # 178 <sha2_256_compress+0x178>
      c7:	00 
			c4: IMAGE_REL_AMD64_REL32	.rdata
      c8:	0f 29 84 24 10 01 00 	movaps %xmm0,0x110(%rsp)
      cf:	00 
      d0:	66 0f 6f 05 c0 00 00 	movdqa 0xc0(%rip),%xmm0        # 198 <sha2_256_compress+0x198>
      d7:	00 
			d4: IMAGE_REL_AMD64_REL32	.rdata
      d8:	0f 29 84 24 20 01 00 	movaps %xmm0,0x120(%rsp)
      df:	00 
      e0:	66 0f 6f 05 d0 00 00 	movdqa 0xd0(%rip),%xmm0        # 1b8 <sha2_256_compress+0x1b8>
      e7:	00 
			e4: IMAGE_REL_AMD64_REL32	.rdata
      e8:	0f 29 84 24 30 01 00 	movaps %xmm0,0x130(%rsp)
      ef:	00 
      f0:	66 0f 6f 05 e0 00 00 	movdqa 0xe0(%rip),%xmm0        # 1d8 <sha2_256_compress+0x1d8>
      f7:	00 
			f4: IMAGE_REL_AMD64_REL32	.rdata
      f8:	0f 29 84 24 40 01 00 	movaps %xmm0,0x140(%rsp)
      ff:	00 
     100:	66 0f 6f 05 f0 00 00 	movdqa 0xf0(%rip),%xmm0        # 1f8 <sha2_256_compress+0x1f8>
     107:	00 
			104: IMAGE_REL_AMD64_REL32	.rdata
     108:	0f 29 84 24 50 01 00 	movaps %xmm0,0x150(%rsp)
     10f:	00 
     110:	8b 01                	mov    (%rcx),%eax
     112:	0f c8                	bswap  %eax
     114:	41 89 c5             	mov    %eax,%r13d
     117:	8b 41 04             	mov    0x4(%rcx),%eax
     11a:	45 89 eb             	mov    %r13d,%r11d
     11d:	0f c8                	bswap  %eax
     11f:	41 89 c6             	mov    %eax,%r14d
     122:	8b 41 08             	mov    0x8(%rcx),%eax
     125:	45 89 f2             	mov    %r14d,%r10d
     128:	0f c8                	bswap  %eax
     12a:	41 89 c7             	mov    %eax,%r15d
     12d:	8b 41 0c             	mov    0xc(%rcx),%eax
     130:	45 89 f9             	mov    %r15d,%r9d
     133:	0f c8                	bswap  %eax
     135:	89 44 24 40          	mov    %eax,0x40(%rsp)
     139:	89 c6                	mov    %eax,%esi
     13b:	8b 41 10             	mov    0x10(%rcx),%eax
     13e:	0f c8                	bswap  %eax
     140:	89 44 24 44          	mov    %eax,0x44(%rsp)
     144:	41 89 c0             	mov    %eax,%r8d
     147:	8b 41 14             	mov    0x14(%rcx),%eax
     14a:	0f c8                	bswap  %eax
     14c:	89 44 24 48          	mov    %eax,0x48(%rsp)
     150:	89 c1                	mov    %eax,%ecx
     152:	8b 47 18             	mov    0x18(%rdi),%eax
     155:	0f c8                	bswap  %eax
     157:	89 44 24 4c          	mov    %eax,0x4c(%rsp)
     15b:	89 c2                	mov    %eax,%edx
     15d:	8b 47 1c             	mov    0x1c(%rdi),%eax
     160:	0f c8                	bswap  %eax
     162:	89 c3                	mov    %eax,%ebx
     164:	89 44 24 50          	mov    %eax,0x50(%rsp)
     168:	8b 47 20             	mov    0x20(%rdi),%eax
     16b:	0f c8                	bswap  %eax
     16d:	89 44 24 30          	mov    %eax,0x30(%rsp)
     171:	8b 47 24             	mov    0x24(%rdi),%eax
     174:	0f c8                	bswap  %eax
     176:	89 44 24 0c          	mov    %eax,0xc(%rsp)
     17a:	8b 47 28             	mov    0x28(%rdi),%eax
     17d:	0f c8                	bswap  %eax
     17f:	89 44 24 10          	mov    %eax,0x10(%rsp)
     183:	8b 47 2c             	mov    0x2c(%rdi),%eax
     186:	0f c8                	bswap  %eax
     188:	89 44 24 14          	mov    %eax,0x14(%rsp)
     18c:	8b 47 30             	mov    0x30(%rdi),%eax
     18f:	0f c8                	bswap  %eax
     191:	89 44 24 18          	mov    %eax,0x18(%rsp)
     195:	8b 47 34             	mov    0x34(%rdi),%eax
     198:	0f c8                	bswap  %eax
     19a:	89 44 24 2c          	mov    %eax,0x2c(%rsp)
     19e:	8b 47 38             	mov    0x38(%rdi),%eax
     1a1:	0f c8                	bswap  %eax
     1a3:	89 44 24 1c          	mov    %eax,0x1c(%rsp)
     1a7:	8b 47 3c             	mov    0x3c(%rdi),%eax
     1aa:	0f c8                	bswap  %eax
     1ac:	89 c5                	mov    %eax,%ebp
     1ae:	8b 47 40             	mov    0x40(%rdi),%eax
     1b1:	0f c8                	bswap  %eax
     1b3:	41 89 c4             	mov    %eax,%r12d
     1b6:	8b 47 44             	mov    0x44(%rdi),%eax
     1b9:	0f c8                	bswap  %eax
     1bb:	89 44 24 34          	mov    %eax,0x34(%rsp)
     1bf:	8b 47 48             	mov    0x48(%rdi),%eax
     1c2:	0f c8                	bswap  %eax
     1c4:	89 44 24 08          	mov    %eax,0x8(%rsp)
     1c8:	8b 47 4c             	mov    0x4c(%rdi),%eax
     1cb:	44 89 7c 24 54       	mov    %r15d,0x54(%rsp)
     1d0:	0f c8                	bswap  %eax
     1d2:	89 44 24 20          	mov    %eax,0x20(%rsp)
     1d6:	8b 47 50             	mov    0x50(%rdi),%eax
     1d9:	44 89 74 24 58       	mov    %r14d,0x58(%rsp)
     1de:	0f c8                	bswap  %eax
     1e0:	89 44 24 24          	mov    %eax,0x24(%rsp)
     1e4:	8b 47 54             	mov    0x54(%rdi),%eax
     1e7:	44 89 6c 24 5c       	mov    %r13d,0x5c(%rsp)
     1ec:	0f c8                	bswap  %eax
     1ee:	89 44 24 38          	mov    %eax,0x38(%rsp)
     1f2:	8b 47 58             	mov    0x58(%rdi),%eax
     1f5:	48 89 bc 24 b0 01 00 	mov    %rdi,0x1b0(%rsp)
     1fc:	00 
     1fd:	0f c8                	bswap  %eax
     1ff:	89 44 24 28          	mov    %eax,0x28(%rsp)
     203:	8b 47 5c             	mov    0x5c(%rdi),%eax
     206:	0f c8                	bswap  %eax
     208:	89 44 24 3c          	mov    %eax,0x3c(%rsp)
     20c:	8b 7c 24 3c          	mov    0x3c(%rsp),%edi
     210:	89 d8                	mov    %ebx,%eax
     212:	48 8d 5c 24 60       	lea    0x60(%rsp),%rbx
     217:	41 89 cd             	mov    %ecx,%r13d
     21a:	44 8b 74 24 30       	mov    0x30(%rsp),%r14d
     21f:	44 03 33             	add    (%rbx),%r14d
     222:	45 89 c7             	mov    %r8d,%r15d
     225:	41 31 d5             	xor    %edx,%r13d
     228:	41 c1 cf 0b          	ror    $0xb,%r15d
     22c:	45 21 c5             	and    %r8d,%r13d
     22f:	41 31 d5             	xor    %edx,%r13d
     232:	03 54 24 0c          	add    0xc(%rsp),%edx
     236:	03 53 04             	add    0x4(%rbx),%edx
     239:	45 01 f5             	add    %r14d,%r13d
     23c:	45 89 c6             	mov    %r8d,%r14d
     23f:	41 c1 ce 06          	ror    $0x6,%r14d
     243:	45 31 fe             	xor    %r15d,%r14d
     246:	45 89 c7             	mov    %r8d,%r15d
     249:	41 c1 c7 07          	rol    $0x7,%r15d
     24d:	45 31 fe             	xor    %r15d,%r14d
     250:	45 89 df             	mov    %r11d,%r15d
     253:	45 01 f5             	add    %r14d,%r13d
     256:	41 c1 c7 0a          	rol    $0xa,%r15d
     25a:	41 01 c5             	add    %eax,%r13d
     25d:	44 89 d8             	mov    %r11d,%eax
     260:	c1 c8 0d             	ror    $0xd,%eax
     263:	44 01 ee             	add    %r13d,%esi
     266:	41 89 c6             	mov    %eax,%r14d
     269:	44 89 d8             	mov    %r11d,%eax
     26c:	c1 c8 02             	ror    $0x2,%eax
     26f:	44 31 f0             	xor    %r14d,%eax
     272:	44 31 f8             	xor    %r15d,%eax
     275:	45 89 df             	mov    %r11d,%r15d
     278:	45 09 cf             	or     %r9d,%r15d
     27b:	45 89 fe             	mov    %r15d,%r14d
     27e:	45 89 df             	mov    %r11d,%r15d
     281:	45 21 cf             	and    %r9d,%r15d
     284:	45 21 d6             	and    %r10d,%r14d
     287:	45 09 fe             	or     %r15d,%r14d
     28a:	45 89 d7             	mov    %r10d,%r15d
     28d:	44 01 f0             	add    %r14d,%eax
     290:	44 01 e8             	add    %r13d,%eax
     293:	45 89 c5             	mov    %r8d,%r13d
     296:	41 31 cd             	xor    %ecx,%r13d
     299:	41 21 f5             	and    %esi,%r13d
     29c:	41 31 cd             	xor    %ecx,%r13d
     29f:	44 01 ea             	add    %r13d,%edx
     2a2:	41 89 f5             	mov    %esi,%r13d
     2a5:	41 c1 cd 0b          	ror    $0xb,%r13d
     2a9:	45 89 ee             	mov    %r13d,%r14d
     2ac:	41 89 f5             	mov    %esi,%r13d
     2af:	41 c1 cd 06          	ror    $0x6,%r13d
     2b3:	45 31 f5             	xor    %r14d,%r13d
     2b6:	41 89 f6             	mov    %esi,%r14d
     2b9:	41 21 c7             	and    %eax,%r15d
     2bc:	03 4c 24 10          	add    0x10(%rsp),%ecx
     2c0:	41 c1 c6 07          	rol    $0x7,%r14d
     2c4:	03 4b 08             	add    0x8(%rbx),%ecx
     2c7:	45 31 f5             	xor    %r14d,%r13d
     2ca:	41 01 d5             	add    %edx,%r13d
     2cd:	89 c2                	mov    %eax,%edx
     2cf:	c1 ca 0d             	ror    $0xd,%edx
     2d2:	45 01 e9             	add    %r13d,%r9d
     2d5:	41 89 d6             	mov    %edx,%r14d
     2d8:	89 c2                	mov    %eax,%edx
     2da:	c1 ca 02             	ror    $0x2,%edx
     2dd:	44 31 f2             	xor    %r14d,%edx
     2e0:	41 89 c6             	mov    %eax,%r14d
     2e3:	41 c1 c6 0a          	rol    $0xa,%r14d
     2e7:	44 31 f2             	xor    %r14d,%edx
     2ea:	45 89 d6             	mov    %r10d,%r14d
     2ed:	41 09 c6             	or     %eax,%r14d
     2f0:	45 21 de             	and    %r11d,%r14d
     2f3:	45 09 fe             	or     %r15d,%r14d
     2f6:	45 89 cf             	mov    %r9d,%r15d
     2f9:	44 01 f2             	add    %r14d,%edx
     2fc:	41 c1 c7 07          	rol    $0x7,%r15d
     300:	44 01 ea             	add    %r13d,%edx
     303:	45 89 c5             	mov    %r8d,%r13d
     306:	41 31 f5             	xor    %esi,%r13d
     309:	45 21 cd             	and    %r9d,%r13d
     30c:	45 31 c5             	xor    %r8d,%r13d
     30f:	44 01 e9             	add    %r13d,%ecx
     312:	45 89 cd             	mov    %r9d,%r13d
     315:	41 c1 cd 0b          	ror    $0xb,%r13d
     319:	45 89 ee             	mov    %r13d,%r14d
     31c:	45 89 cd             	mov    %r9d,%r13d
     31f:	41 c1 cd 06          	ror    $0x6,%r13d
     323:	45 31 f5             	xor    %r14d,%r13d
     326:	45 31 fd             	xor    %r15d,%r13d
     329:	41 89 d7             	mov    %edx,%r15d
     32c:	41 01 cd             	add    %ecx,%r13d
     32f:	89 d1                	mov    %edx,%ecx
     331:	c1 c9 0d             	ror    $0xd,%ecx
     334:	45 01 ea             	add    %r13d,%r10d
     337:	41 89 ce             	mov    %ecx,%r14d
     33a:	89 d1                	mov    %edx,%ecx
     33c:	c1 c9 02             	ror    $0x2,%ecx
     33f:	44 31 f1             	xor    %r14d,%ecx
     342:	41 c1 c7 0a          	rol    $0xa,%r15d
     346:	44 03 44 24 14       	add    0x14(%rsp),%r8d
     34b:	44 03 43 0c          	add    0xc(%rbx),%r8d
     34f:	44 31 f9             	xor    %r15d,%ecx
     352:	45 89 df             	mov    %r11d,%r15d
     355:	41 09 d7             	or     %edx,%r15d
     358:	45 89 fe             	mov    %r15d,%r14d
     35b:	45 89 df             	mov    %r11d,%r15d
     35e:	41 21 d7             	and    %edx,%r15d
     361:	41 21 c6             	and    %eax,%r14d
     364:	45 09 fe             	or     %r15d,%r14d
     367:	41 89 c7             	mov    %eax,%r15d
     36a:	44 01 f1             	add    %r14d,%ecx
     36d:	44 01 e9             	add    %r13d,%ecx
     370:	41 89 f5             	mov    %esi,%r13d
     373:	45 31 cd             	xor    %r9d,%r13d
     376:	41 21 cf             	and    %ecx,%r15d
     379:	45 21 d5             	and    %r10d,%r13d
     37c:	41 31 f5             	xor    %esi,%r13d
     37f:	45 01 e8             	add    %r13d,%r8d
     382:	45 89 d5             	mov    %r10d,%r13d
     385:	41 c1 cd 0b          	ror    $0xb,%r13d
     389:	45 89 ee             	mov    %r13d,%r14d
     38c:	45 89 d5             	mov    %r10d,%r13d
     38f:	41 c1 cd 06          	ror    $0x6,%r13d
     393:	45 31 f5             	xor    %r14d,%r13d
     396:	45 89 d6             	mov    %r10d,%r14d
     399:	41 c1 c6 07          	rol    $0x7,%r14d
     39d:	45 31 f5             	xor    %r14d,%r13d
     3a0:	45 01 c5             	add    %r8d,%r13d
     3a3:	41 89 c8             	mov    %ecx,%r8d
     3a6:	41 c1 c8 0d          	ror    $0xd,%r8d
     3aa:	45 01 eb             	add    %r13d,%r11d
     3ad:	45 89 c6             	mov    %r8d,%r14d
     3b0:	41 89 c8             	mov    %ecx,%r8d
     3b3:	41 c1 c8 02          	ror    $0x2,%r8d
     3b7:	45 31 f0             	xor    %r14d,%r8d
     3ba:	41 89 ce             	mov    %ecx,%r14d
     3bd:	41 c1 c6 0a          	rol    $0xa,%r14d
     3c1:	45 31 f0             	xor    %r14d,%r8d
     3c4:	41 89 c6             	mov    %eax,%r14d
     3c7:	41 09 ce             	or     %ecx,%r14d
     3ca:	41 21 d6             	and    %edx,%r14d
     3cd:	45 09 fe             	or     %r15d,%r14d
     3d0:	41 89 d7             	mov    %edx,%r15d
     3d3:	45 01 f0             	add    %r14d,%r8d
     3d6:	44 8b 74 24 18       	mov    0x18(%rsp),%r14d
     3db:	45 01 e8             	add    %r13d,%r8d
     3de:	45 89 cd             	mov    %r9d,%r13d
     3e1:	45 31 d5             	xor    %r10d,%r13d
     3e4:	44 03 73 10          	add    0x10(%rbx),%r14d
     3e8:	45 21 c7             	and    %r8d,%r15d
     3eb:	45 21 dd             	and    %r11d,%r13d
     3ee:	41 01 f6             	add    %esi,%r14d
     3f1:	45 31 cd             	xor    %r9d,%r13d
     3f4:	43 8d 74 35 00       	lea    0x0(%r13,%r14,1),%esi
     3f9:	45 89 dd             	mov    %r11d,%r13d
     3fc:	41 c1 cd 0b          	ror    $0xb,%r13d
     400:	45 89 ee             	mov    %r13d,%r14d
     403:	45 89 dd             	mov    %r11d,%r13d
     406:	41 c1 cd 06          	ror    $0x6,%r13d
     40a:	45 31 f5             	xor    %r14d,%r13d
     40d:	45 89 de             	mov    %r11d,%r14d
     410:	41 c1 c6 07          	rol    $0x7,%r14d
     414:	45 31 f5             	xor    %r14d,%r13d
     417:	41 01 f5             	add    %esi,%r13d
     41a:	42 8d 34 28          	lea    (%rax,%r13,1),%esi
     41e:	44 89 c0             	mov    %r8d,%eax
     421:	c1 c8 0d             	ror    $0xd,%eax
     424:	41 89 c6             	mov    %eax,%r14d
     427:	44 89 c0             	mov    %r8d,%eax
     42a:	c1 c8 02             	ror    $0x2,%eax
     42d:	44 31 f0             	xor    %r14d,%eax
     430:	45 89 c6             	mov    %r8d,%r14d
     433:	41 c1 c6 0a          	rol    $0xa,%r14d
     437:	44 31 f0             	xor    %r14d,%eax
     43a:	41 89 d6             	mov    %edx,%r14d
     43d:	45 09 c6             	or     %r8d,%r14d
     440:	41 21 ce             	and    %ecx,%r14d
     443:	45 09 fe             	or     %r15d,%r14d
     446:	44 8b 7c 24 2c       	mov    0x2c(%rsp),%r15d
     44b:	44 03 7b 14          	add    0x14(%rbx),%r15d
     44f:	44 01 f0             	add    %r14d,%eax
     452:	47 8d 34 0f          	lea    (%r15,%r9,1),%r14d
     456:	41 89 cf             	mov    %ecx,%r15d
     459:	44 01 e8             	add    %r13d,%eax
     45c:	45 89 d5             	mov    %r10d,%r13d
     45f:	45 31 dd             	xor    %r11d,%r13d
     462:	41 21 f5             	and    %esi,%r13d
     465:	45 31 d5             	xor    %r10d,%r13d
     468:	47 8d 4c 35 00       	lea    0x0(%r13,%r14,1),%r9d
     46d:	41 89 f5             	mov    %esi,%r13d
     470:	41 c1 cd 0b          	ror    $0xb,%r13d
     474:	45 89 ee             	mov    %r13d,%r14d
     477:	41 89 f5             	mov    %esi,%r13d
     47a:	41 c1 cd 06          	ror    $0x6,%r13d
     47e:	45 31 f5             	xor    %r14d,%r13d
     481:	41 89 f6             	mov    %esi,%r14d
     484:	41 c1 c6 07          	rol    $0x7,%r14d
     488:	45 31 f5             	xor    %r14d,%r13d
     48b:	45 01 cd             	add    %r9d,%r13d
     48e:	46 8d 0c 2a          	lea    (%rdx,%r13,1),%r9d
     492:	89 c2                	mov    %eax,%edx
     494:	c1 ca 0d             	ror    $0xd,%edx
     497:	41 21 c7             	and    %eax,%r15d
     49a:	41 89 d6             	mov    %edx,%r14d
     49d:	89 c2                	mov    %eax,%edx
     49f:	c1 ca 02             	ror    $0x2,%edx
     4a2:	44 31 f2             	xor    %r14d,%edx
     4a5:	41 89 c6             	mov    %eax,%r14d
     4a8:	41 c1 c6 0a          	rol    $0xa,%r14d
     4ac:	44 31 f2             	xor    %r14d,%edx
     4af:	41 89 ce             	mov    %ecx,%r14d
     4b2:	41 09 c6             	or     %eax,%r14d
     4b5:	45 21 c6             	and    %r8d,%r14d
     4b8:	45 09 fe             	or     %r15d,%r14d
     4bb:	45 89 cf             	mov    %r9d,%r15d
     4be:	44 01 f2             	add    %r14d,%edx
     4c1:	44 8b 74 24 1c       	mov    0x1c(%rsp),%r14d
     4c6:	44 03 73 18          	add    0x18(%rbx),%r14d
     4ca:	41 c1 c7 07          	rol    $0x7,%r15d
     4ce:	44 01 ea             	add    %r13d,%edx
     4d1:	45 89 dd             	mov    %r11d,%r13d
     4d4:	45 01 d6             	add    %r10d,%r14d
     4d7:	41 31 f5             	xor    %esi,%r13d
     4da:	45 21 cd             	and    %r9d,%r13d
     4dd:	45 31 dd             	xor    %r11d,%r13d
     4e0:	47 8d 54 35 00       	lea    0x0(%r13,%r14,1),%r10d
     4e5:	45 89 cd             	mov    %r9d,%r13d
     4e8:	41 c1 cd 0b          	ror    $0xb,%r13d
     4ec:	45 89 ee             	mov    %r13d,%r14d
     4ef:	45 89 cd             	mov    %r9d,%r13d
     4f2:	41 c1 cd 06          	ror    $0x6,%r13d
     4f6:	45 31 f5             	xor    %r14d,%r13d
     4f9:	45 31 fd             	xor    %r15d,%r13d
     4fc:	41 89 d7             	mov    %edx,%r15d
     4ff:	45 01 d5             	add    %r10d,%r13d
     502:	41 c1 c7 0a          	rol    $0xa,%r15d
     506:	46 8d 14 29          	lea    (%rcx,%r13,1),%r10d
     50a:	89 d1                	mov    %edx,%ecx
     50c:	c1 c9 0d             	ror    $0xd,%ecx
     50f:	41 89 ce             	mov    %ecx,%r14d
     512:	89 d1                	mov    %edx,%ecx
     514:	c1 c9 02             	ror    $0x2,%ecx
     517:	44 31 f1             	xor    %r14d,%ecx
     51a:	44 31 f9             	xor    %r15d,%ecx
     51d:	45 89 c7             	mov    %r8d,%r15d
     520:	41 09 d7             	or     %edx,%r15d
     523:	45 89 fe             	mov    %r15d,%r14d
     526:	45 89 c7             	mov    %r8d,%r15d
     529:	41 21 d7             	and    %edx,%r15d
     52c:	41 21 c6             	and    %eax,%r14d
     52f:	45 09 fe             	or     %r15d,%r14d
     532:	44 8b 7b 1c          	mov    0x1c(%rbx),%r15d
     536:	44 01 f1             	add    %r14d,%ecx
     539:	44 01 e9             	add    %r13d,%ecx
     53c:	41 89 f5             	mov    %esi,%r13d
     53f:	41 01 ef             	add    %ebp,%r15d
     542:	45 31 cd             	xor    %r9d,%r13d
     545:	47 8d 34 1f          	lea    (%r15,%r11,1),%r14d
     549:	45 89 d7             	mov    %r10d,%r15d
     54c:	45 21 d5             	and    %r10d,%r13d
     54f:	41 c1 c7 07          	rol    $0x7,%r15d
     553:	41 31 f5             	xor    %esi,%r13d
     556:	47 8d 5c 35 00       	lea    0x0(%r13,%r14,1),%r11d
     55b:	45 89 d5             	mov    %r10d,%r13d
     55e:	41 c1 cd 0b          	ror    $0xb,%r13d
     562:	45 89 ee             	mov    %r13d,%r14d
     565:	45 89 d5             	mov    %r10d,%r13d
     568:	41 c1 cd 06          	ror    $0x6,%r13d
     56c:	45 31 f5             	xor    %r14d,%r13d
     56f:	45 31 fd             	xor    %r15d,%r13d
     572:	41 89 cf             	mov    %ecx,%r15d
     575:	45 01 dd             	add    %r11d,%r13d
     578:	41 c1 c7 0a          	rol    $0xa,%r15d
     57c:	47 8d 1c 28          	lea    (%r8,%r13,1),%r11d
     580:	41 89 c8             	mov    %ecx,%r8d
     583:	41 c1 c8 0d          	ror    $0xd,%r8d
     587:	45 89 c6             	mov    %r8d,%r14d
     58a:	41 89 c8             	mov    %ecx,%r8d
     58d:	41 c1 c8 02          	ror    $0x2,%r8d
     591:	45 31 f0             	xor    %r14d,%r8d
     594:	45 31 f8             	xor    %r15d,%r8d
     597:	41 89 c7             	mov    %eax,%r15d
     59a:	41 09 cf             	or     %ecx,%r15d
     59d:	45 89 fe             	mov    %r15d,%r14d
     5a0:	41 89 c7             	mov    %eax,%r15d
     5a3:	41 21 cf             	and    %ecx,%r15d
     5a6:	41 21 d6             	and    %edx,%r14d
     5a9:	45 09 fe             	or     %r15d,%r14d
     5ac:	44 8b 7b 20          	mov    0x20(%rbx),%r15d
     5b0:	45 01 f0             	add    %r14d,%r8d
     5b3:	45 01 e8             	add    %r13d,%r8d
     5b6:	45 89 cd             	mov    %r9d,%r13d
     5b9:	45 01 e7             	add    %r12d,%r15d
     5bc:	45 31 d5             	xor    %r10d,%r13d
     5bf:	45 8d 34 37          	lea    (%r15,%rsi,1),%r14d
     5c3:	45 89 df             	mov    %r11d,%r15d
     5c6:	45 21 dd             	and    %r11d,%r13d
     5c9:	41 c1 c7 07          	rol    $0x7,%r15d
     5cd:	45 31 cd             	xor    %r9d,%r13d
     5d0:	43 8d 74 35 00       	lea    0x0(%r13,%r14,1),%esi
     5d5:	45 89 dd             	mov    %r11d,%r13d
     5d8:	41 c1 cd 0b          	ror    $0xb,%r13d
     5dc:	45 89 ee             	mov    %r13d,%r14d
     5df:	45 89 dd             	mov    %r11d,%r13d
     5e2:	41 c1 cd 06          	ror    $0x6,%r13d
     5e6:	45 31 f5             	xor    %r14d,%r13d
     5e9:	45 31 fd             	xor    %r15d,%r13d
     5ec:	45 89 c7             	mov    %r8d,%r15d
     5ef:	41 01 f5             	add    %esi,%r13d
     5f2:	42 8d 34 28          	lea    (%rax,%r13,1),%esi
     5f6:	44 89 c0             	mov    %r8d,%eax
     5f9:	c1 c8 0d             	ror    $0xd,%eax
     5fc:	41 c1 c7 0a          	rol    $0xa,%r15d
     600:	41 89 c6             	mov    %eax,%r14d
     603:	44 89 c0             	mov    %r8d,%eax
     606:	c1 c8 02             	ror    $0x2,%eax
     609:	44 31 f0             	xor    %r14d,%eax
     60c:	44 31 f8             	xor    %r15d,%eax
     60f:	41 89 d7             	mov    %edx,%r15d
     612:	45 09 c7             	or     %r8d,%r15d
     615:	45 89 fe             	mov    %r15d,%r14d
     618:	41 89 d7             	mov    %edx,%r15d
     61b:	45 21 c7             	and    %r8d,%r15d
     61e:	41 21 ce             	and    %ecx,%r14d
     621:	45 09 fe             	or     %r15d,%r14d
     624:	41 89 f7             	mov    %esi,%r15d
     627:	44 01 f0             	add    %r14d,%eax
     62a:	44 8b 74 24 34       	mov    0x34(%rsp),%r14d
     62f:	44 03 73 24          	add    0x24(%rbx),%r14d
     633:	41 c1 c7 07          	rol    $0x7,%r15d
     637:	44 01 e8             	add    %r13d,%eax
     63a:	45 89 d5             	mov    %r10d,%r13d
     63d:	45 01 ce             	add    %r9d,%r14d
     640:	45 31 dd             	xor    %r11d,%r13d
     643:	41 21 f5             	and    %esi,%r13d
     646:	45 31 d5             	xor    %r10d,%r13d
     649:	47 8d 4c 35 00       	lea    0x0(%r13,%r14,1),%r9d
     64e:	41 89 f5             	mov    %esi,%r13d
     651:	41 c1 cd 0b          	ror    $0xb,%r13d
     655:	45 89 ee             	mov    %r13d,%r14d
     658:	41 89 f5             	mov    %esi,%r13d
     65b:	41 c1 cd 06          	ror    $0x6,%r13d
     65f:	45 31 f5             	xor    %r14d,%r13d
     662:	45 31 fd             	xor    %r15d,%r13d
     665:	41 89 c7             	mov    %eax,%r15d
     668:	45 01 cd             	add    %r9d,%r13d
     66b:	41 c1 c7 0a          	rol    $0xa,%r15d
     66f:	46 8d 0c 2a          	lea    (%rdx,%r13,1),%r9d
     673:	89 c2                	mov    %eax,%edx
     675:	c1 ca 0d             	ror    $0xd,%edx
     678:	41 89 d6             	mov    %edx,%r14d
     67b:	89 c2                	mov    %eax,%edx
     67d:	c1 ca 02             	ror    $0x2,%edx
     680:	44 31 f2             	xor    %r14d,%edx
     683:	44 31 fa             	xor    %r15d,%edx
     686:	41 89 cf             	mov    %ecx,%r15d
     689:	41 09 c7             	or     %eax,%r15d
     68c:	45 89 fe             	mov    %r15d,%r14d
     68f:	41 89 cf             	mov    %ecx,%r15d
     692:	41 21 c7             	and    %eax,%r15d
     695:	45 21 c6             	and    %r8d,%r14d
     698:	45 09 fe             	or     %r15d,%r14d
     69b:	44 8b 7c 24 08       	mov    0x8(%rsp),%r15d
     6a0:	44 01 f2             	add    %r14d,%edx
     6a3:	44 01 ea             	add    %r13d,%edx
     6a6:	45 89 dd             	mov    %r11d,%r13d
     6a9:	44 03 7b 28          	add    0x28(%rbx),%r15d
     6ad:	41 31 f5             	xor    %esi,%r13d
     6b0:	47 8d 34 17          	lea    (%r15,%r10,1),%r14d
     6b4:	45 89 cf             	mov    %r9d,%r15d
     6b7:	45 21 cd             	and    %r9d,%r13d
     6ba:	41 c1 c7 07          	rol    $0x7,%r15d
     6be:	45 31 dd             	xor    %r11d,%r13d
     6c1:	47 8d 54 35 00       	lea    0x0(%r13,%r14,1),%r10d
     6c6:	45 89 cd             	mov    %r9d,%r13d
     6c9:	41 c1 cd 0b          	ror    $0xb,%r13d
     6cd:	45 89 ee             	mov    %r13d,%r14d
     6d0:	45 89 cd             	mov    %r9d,%r13d
     6d3:	41 c1 cd 06          	ror    $0x6,%r13d
     6d7:	45 31 f5             	xor    %r14d,%r13d
     6da:	45 31 fd             	xor    %r15d,%r13d
     6dd:	41 89 d7             	mov    %edx,%r15d
     6e0:	45 01 d5             	add    %r10d,%r13d
     6e3:	41 c1 c7 0a          	rol    $0xa,%r15d
     6e7:	46 8d 14 29          	lea    (%rcx,%r13,1),%r10d
     6eb:	89 d1                	mov    %edx,%ecx
     6ed:	c1 c9 0d             	ror    $0xd,%ecx
     6f0:	41 89 ce             	mov    %ecx,%r14d
     6f3:	89 d1                	mov    %edx,%ecx
     6f5:	c1 c9 02             	ror    $0x2,%ecx
     6f8:	44 31 f1             	xor    %r14d,%ecx
     6fb:	44 31 f9             	xor    %r15d,%ecx
     6fe:	45 89 c7             	mov    %r8d,%r15d
     701:	41 09 d7             	or     %edx,%r15d
     704:	45 89 fe             	mov    %r15d,%r14d
     707:	45 89 c7             	mov    %r8d,%r15d
     70a:	41 21 d7             	and    %edx,%r15d
     70d:	41 21 c6             	and    %eax,%r14d
     710:	45 09 fe             	or     %r15d,%r14d
     713:	45 89 d7             	mov    %r10d,%r15d
     716:	44 01 f1             	add    %r14d,%ecx
     719:	44 8b 74 24 20       	mov    0x20(%rsp),%r14d
     71e:	44 03 73 2c          	add    0x2c(%rbx),%r14d
     722:	41 c1 c7 07          	rol    $0x7,%r15d
     726:	44 01 e9             	add    %r13d,%ecx
     729:	41 89 f5             	mov    %esi,%r13d
     72c:	45 01 de             	add    %r11d,%r14d
     72f:	45 31 cd             	xor    %r9d,%r13d
     732:	45 21 d5             	and    %r10d,%r13d
     735:	41 31 f5             	xor    %esi,%r13d
     738:	47 8d 5c 35 00       	lea    0x0(%r13,%r14,1),%r11d
     73d:	45 89 d5             	mov    %r10d,%r13d
     740:	41 c1 cd 0b          	ror    $0xb,%r13d
     744:	45 89 ee             	mov    %r13d,%r14d
     747:	45 89 d5             	mov    %r10d,%r13d
     74a:	41 c1 cd 06          	ror    $0x6,%r13d
     74e:	45 31 f5             	xor    %r14d,%r13d
     751:	45 31 fd             	xor    %r15d,%r13d
     754:	41 89 cf             	mov    %ecx,%r15d
     757:	45 01 dd             	add    %r11d,%r13d
     75a:	41 c1 c7 0a          	rol    $0xa,%r15d
     75e:	47 8d 1c 28          	lea    (%r8,%r13,1),%r11d
     762:	41 89 c8             	mov    %ecx,%r8d
     765:	41 c1 c8 0d          	ror    $0xd,%r8d
     769:	45 89 c6             	mov    %r8d,%r14d
     76c:	41 89 c8             	mov    %ecx,%r8d
     76f:	41 c1 c8 02          	ror    $0x2,%r8d
     773:	45 31 f0             	xor    %r14d,%r8d
     776:	45 31 f8             	xor    %r15d,%r8d
     779:	41 89 c7             	mov    %eax,%r15d
     77c:	41 09 cf             	or     %ecx,%r15d
     77f:	45 89 fe             	mov    %r15d,%r14d
     782:	41 89 c7             	mov    %eax,%r15d
     785:	41 21 cf             	and    %ecx,%r15d
     788:	41 21 d6             	and    %edx,%r14d
     78b:	45 09 fe             	or     %r15d,%r14d
     78e:	44 8b 7c 24 24       	mov    0x24(%rsp),%r15d
     793:	44 03 7b 30          	add    0x30(%rbx),%r15d
     797:	45 01 f0             	add    %r14d,%r8d
     79a:	45 8d 34 37          	lea    (%r15,%rsi,1),%r14d
     79e:	41 89 d7             	mov    %edx,%r15d
     7a1:	45 01 e8             	add    %r13d,%r8d
     7a4:	45 89 cd             	mov    %r9d,%r13d
     7a7:	45 31 d5             	xor    %r10d,%r13d
     7aa:	45 21 c7             	and    %r8d,%r15d
     7ad:	45 21 dd             	and    %r11d,%r13d
     7b0:	45 31 cd             	xor    %r9d,%r13d
     7b3:	43 8d 74 35 00       	lea    0x0(%r13,%r14,1),%esi
     7b8:	45 89 dd             	mov    %r11d,%r13d
     7bb:	41 c1 cd 0b          	ror    $0xb,%r13d
     7bf:	45 89 ee             	mov    %r13d,%r14d
     7c2:	45 89 dd             	mov    %r11d,%r13d
     7c5:	41 c1 cd 06          	ror    $0x6,%r13d
     7c9:	45 31 f5             	xor    %r14d,%r13d
     7cc:	45 89 de             	mov    %r11d,%r14d
     7cf:	41 c1 c6 07          	rol    $0x7,%r14d
     7d3:	45 31 f5             	xor    %r14d,%r13d
     7d6:	41 01 f5             	add    %esi,%r13d
     7d9:	44 89 c6             	mov    %r8d,%esi
     7dc:	c1 ce 0d             	ror    $0xd,%esi
     7df:	44 01 e8             	add    %r13d,%eax
     7e2:	41 89 f6             	mov    %esi,%r14d
     7e5:	44 89 c6             	mov    %r8d,%esi
     7e8:	c1 ce 02             	ror    $0x2,%esi
     7eb:	44 31 f6             	xor    %r14d,%esi
     7ee:	45 89 c6             	mov    %r8d,%r14d
     7f1:	41 c1 c6 0a          	rol    $0xa,%r14d
     7f5:	44 31 f6             	xor    %r14d,%esi
     7f8:	41 89 d6             	mov    %edx,%r14d
     7fb:	45 09 c6             	or     %r8d,%r14d
     7fe:	41 21 ce             	and    %ecx,%r14d
     801:	45 09 fe             	or     %r15d,%r14d
     804:	41 89 c7             	mov    %eax,%r15d
     807:	44 01 f6             	add    %r14d,%esi
     80a:	44 8b 74 24 38       	mov    0x38(%rsp),%r14d
     80f:	44 03 73 34          	add    0x34(%rbx),%r14d
     813:	41 c1 c7 07          	rol    $0x7,%r15d
     817:	44 01 ee             	add    %r13d,%esi
     81a:	45 89 d5             	mov    %r10d,%r13d
     81d:	45 01 ce             	add    %r9d,%r14d
     820:	45 31 dd             	xor    %r11d,%r13d
     823:	41 21 c5             	and    %eax,%r13d
     826:	45 31 d5             	xor    %r10d,%r13d
     829:	47 8d 4c 35 00       	lea    0x0(%r13,%r14,1),%r9d
     82e:	41 89 c5             	mov    %eax,%r13d
     831:	41 c1 cd 0b          	ror    $0xb,%r13d
     835:	45 89 ee             	mov    %r13d,%r14d
     838:	41 89 c5             	mov    %eax,%r13d
     83b:	41 c1 cd 06          	ror    $0x6,%r13d
     83f:	45 31 f5             	xor    %r14d,%r13d
     842:	45 31 fd             	xor    %r15d,%r13d
     845:	41 89 f7             	mov    %esi,%r15d
     848:	45 01 cd             	add    %r9d,%r13d
     84b:	41 89 f1             	mov    %esi,%r9d
     84e:	41 c1 c7 0a          	rol    $0xa,%r15d
     852:	41 c1 c9 0d          	ror    $0xd,%r9d
     856:	44 01 ea             	add    %r13d,%edx
     859:	45 89 ce             	mov    %r9d,%r14d
     85c:	41 89 f1             	mov    %esi,%r9d
     85f:	41 c1 c9 02          	ror    $0x2,%r9d
     863:	45 31 f1             	xor    %r14d,%r9d
     866:	45 31 f9             	xor    %r15d,%r9d
     869:	41 89 cf             	mov    %ecx,%r15d
     86c:	41 09 f7             	or     %esi,%r15d
     86f:	45 89 fe             	mov    %r15d,%r14d
     872:	41 89 cf             	mov    %ecx,%r15d
     875:	45 21 c6             	and    %r8d,%r14d
     878:	41 21 f7             	and    %esi,%r15d
     87b:	45 09 fe             	or     %r15d,%r14d
     87e:	41 89 d7             	mov    %edx,%r15d
     881:	45 01 f1             	add    %r14d,%r9d
     884:	44 8b 74 24 28       	mov    0x28(%rsp),%r14d
     889:	44 03 73 38          	add    0x38(%rbx),%r14d
     88d:	45 01 e9             	add    %r13d,%r9d
     890:	45 89 dd             	mov    %r11d,%r13d
     893:	45 01 d6             	add    %r10d,%r14d
     896:	41 31 c5             	xor    %eax,%r13d
     899:	41 21 d5             	and    %edx,%r13d
     89c:	45 31 dd             	xor    %r11d,%r13d
     89f:	47 8d 54 35 00       	lea    0x0(%r13,%r14,1),%r10d
     8a4:	41 89 d5             	mov    %edx,%r13d
     8a7:	41 c1 cd 0b          	ror    $0xb,%r13d
     8ab:	45 89 ee             	mov    %r13d,%r14d
     8ae:	41 89 d5             	mov    %edx,%r13d
     8b1:	41 c1 cd 06          	ror    $0x6,%r13d
     8b5:	45 31 f5             	xor    %r14d,%r13d
     8b8:	41 c1 c7 07          	rol    $0x7,%r15d
     8bc:	45 31 fd             	xor    %r15d,%r13d
     8bf:	45 89 cf             	mov    %r9d,%r15d
     8c2:	45 01 d5             	add    %r10d,%r13d
     8c5:	45 89 ca             	mov    %r9d,%r10d
     8c8:	41 c1 c7 0a          	rol    $0xa,%r15d
     8cc:	41 c1 ca 0d          	ror    $0xd,%r10d
     8d0:	44 01 e9             	add    %r13d,%ecx
     8d3:	45 89 d6             	mov    %r10d,%r14d
     8d6:	45 89 ca             	mov    %r9d,%r10d
     8d9:	41 c1 ca 02          	ror    $0x2,%r10d
     8dd:	45 31 f2             	xor    %r14d,%r10d
     8e0:	45 31 fa             	xor    %r15d,%r10d
     8e3:	45 89 c7             	mov    %r8d,%r15d
     8e6:	45 09 cf             	or     %r9d,%r15d
     8e9:	45 89 fe             	mov    %r15d,%r14d
     8ec:	45 89 c7             	mov    %r8d,%r15d
     8ef:	45 21 cf             	and    %r9d,%r15d
     8f2:	41 21 f6             	and    %esi,%r14d
     8f5:	45 09 fe             	or     %r15d,%r14d
     8f8:	44 8b 7b 3c          	mov    0x3c(%rbx),%r15d
     8fc:	45 01 f2             	add    %r14d,%r10d
     8ff:	45 01 ea             	add    %r13d,%r10d
     902:	41 89 c5             	mov    %eax,%r13d
     905:	41 01 ff             	add    %edi,%r15d
     908:	41 31 d5             	xor    %edx,%r13d
     90b:	47 8d 34 1f          	lea    (%r15,%r11,1),%r14d
     90f:	41 89 cf             	mov    %ecx,%r15d
     912:	41 21 cd             	and    %ecx,%r13d
     915:	41 c1 c7 07          	rol    $0x7,%r15d
     919:	41 31 c5             	xor    %eax,%r13d
     91c:	47 8d 5c 35 00       	lea    0x0(%r13,%r14,1),%r11d
     921:	41 89 cd             	mov    %ecx,%r13d
     924:	41 c1 cd 0b          	ror    $0xb,%r13d
     928:	45 89 ee             	mov    %r13d,%r14d
     92b:	41 89 cd             	mov    %ecx,%r13d
     92e:	41 c1 cd 06          	ror    $0x6,%r13d
     932:	45 31 f5             	xor    %r14d,%r13d
     935:	45 31 fd             	xor    %r15d,%r13d
     938:	45 89 d7             	mov    %r10d,%r15d
     93b:	45 01 dd             	add    %r11d,%r13d
     93e:	45 89 d3             	mov    %r10d,%r11d
     941:	41 c1 c7 0a          	rol    $0xa,%r15d
     945:	41 c1 cb 0d          	ror    $0xd,%r11d
     949:	45 01 e8             	add    %r13d,%r8d
     94c:	45 89 de             	mov    %r11d,%r14d
     94f:	45 89 d3             	mov    %r10d,%r11d
     952:	41 c1 cb 02          	ror    $0x2,%r11d
     956:	45 31 f3             	xor    %r14d,%r11d
     959:	45 31 fb             	xor    %r15d,%r11d
     95c:	41 89 f7             	mov    %esi,%r15d
     95f:	45 09 d7             	or     %r10d,%r15d
     962:	45 89 fe             	mov    %r15d,%r14d
     965:	41 89 f7             	mov    %esi,%r15d
     968:	45 21 ce             	and    %r9d,%r14d
     96b:	45 21 d7             	and    %r10d,%r15d
     96e:	45 09 fe             	or     %r15d,%r14d
     971:	45 01 f3             	add    %r14d,%r11d
     974:	45 01 eb             	add    %r13d,%r11d
     977:	4c 8d ac 24 20 01 00 	lea    0x120(%rsp),%r13
     97e:	00 
     97f:	4c 39 eb             	cmp    %r13,%rbx
     982:	0f 84 10 05 00 00    	je     e98 <sha2_256_compress+0xe98>
     988:	44 8b 6c 24 0c       	mov    0xc(%rsp),%r13d
     98d:	44 8b 74 24 0c       	mov    0xc(%rsp),%r14d
     992:	48 83 c3 40          	add    $0x40,%rbx
     996:	41 c1 c5 0e          	rol    $0xe,%r13d
     99a:	41 c1 ce 07          	ror    $0x7,%r14d
     99e:	45 31 ee             	xor    %r13d,%r14d
     9a1:	44 8b 6c 24 0c       	mov    0xc(%rsp),%r13d
     9a6:	41 c1 ed 03          	shr    $0x3,%r13d
     9aa:	45 31 f5             	xor    %r14d,%r13d
     9ad:	44 8b 74 24 30       	mov    0x30(%rsp),%r14d
     9b2:	44 03 74 24 34       	add    0x34(%rsp),%r14d
     9b7:	45 01 f5             	add    %r14d,%r13d
     9ba:	44 8b 74 24 28       	mov    0x28(%rsp),%r14d
     9bf:	45 89 f7             	mov    %r14d,%r15d
     9c2:	41 c1 c6 0f          	rol    $0xf,%r14d
     9c6:	41 c1 c7 0d          	rol    $0xd,%r15d
     9ca:	45 31 fe             	xor    %r15d,%r14d
     9cd:	44 8b 7c 24 28       	mov    0x28(%rsp),%r15d
     9d2:	41 c1 ef 0a          	shr    $0xa,%r15d
     9d6:	45 31 fe             	xor    %r15d,%r14d
     9d9:	44 8b 7c 24 0c       	mov    0xc(%rsp),%r15d
     9de:	44 03 7c 24 08       	add    0x8(%rsp),%r15d
     9e3:	45 01 f5             	add    %r14d,%r13d
     9e6:	44 8b 74 24 10       	mov    0x10(%rsp),%r14d
     9eb:	44 89 6c 24 30       	mov    %r13d,0x30(%rsp)
     9f0:	44 8b 6c 24 10       	mov    0x10(%rsp),%r13d
     9f5:	41 c1 ce 07          	ror    $0x7,%r14d
     9f9:	41 c1 c5 0e          	rol    $0xe,%r13d
     9fd:	45 31 ee             	xor    %r13d,%r14d
     a00:	44 8b 6c 24 10       	mov    0x10(%rsp),%r13d
     a05:	41 c1 ed 03          	shr    $0x3,%r13d
     a09:	45 31 f5             	xor    %r14d,%r13d
     a0c:	41 89 fe             	mov    %edi,%r14d
     a0f:	45 01 fd             	add    %r15d,%r13d
     a12:	41 89 ff             	mov    %edi,%r15d
     a15:	41 c1 c6 0f          	rol    $0xf,%r14d
     a19:	41 c1 c7 0d          	rol    $0xd,%r15d
     a1d:	45 31 fe             	xor    %r15d,%r14d
     a20:	41 89 ff             	mov    %edi,%r15d
     a23:	41 c1 ef 0a          	shr    $0xa,%r15d
     a27:	45 31 fe             	xor    %r15d,%r14d
     a2a:	45 01 f5             	add    %r14d,%r13d
     a2d:	44 8b 74 24 14       	mov    0x14(%rsp),%r14d
     a32:	44 89 6c 24 0c       	mov    %r13d,0xc(%rsp)
     a37:	44 8b 6c 24 14       	mov    0x14(%rsp),%r13d
     a3c:	41 c1 ce 07          	ror    $0x7,%r14d
     a40:	41 c1 c5 0e          	rol    $0xe,%r13d
     a44:	45 31 ee             	xor    %r13d,%r14d
     a47:	44 8b 6c 24 14       	mov    0x14(%rsp),%r13d
     a4c:	41 c1 ed 03          	shr    $0x3,%r13d
     a50:	45 31 f5             	xor    %r14d,%r13d
     a53:	44 8b 74 24 10       	mov    0x10(%rsp),%r14d
     a58:	44 03 74 24 20       	add    0x20(%rsp),%r14d
     a5d:	45 01 f5             	add    %r14d,%r13d
     a60:	44 8b 74 24 30       	mov    0x30(%rsp),%r14d
     a65:	45 89 f7             	mov    %r14d,%r15d
     a68:	41 c1 c6 0f          	rol    $0xf,%r14d
     a6c:	41 c1 c7 0d          	rol    $0xd,%r15d
     a70:	45 31 fe             	xor    %r15d,%r14d
     a73:	44 8b 7c 24 30       	mov    0x30(%rsp),%r15d
     a78:	41 c1 ef 0a          	shr    $0xa,%r15d
     a7c:	45 31 fe             	xor    %r15d,%r14d
     a7f:	44 8b 7c 24 14       	mov    0x14(%rsp),%r15d
     a84:	44 03 7c 24 24       	add    0x24(%rsp),%r15d
     a89:	45 01 f5             	add    %r14d,%r13d
     a8c:	44 8b 74 24 18       	mov    0x18(%rsp),%r14d
     a91:	44 89 6c 24 10       	mov    %r13d,0x10(%rsp)
     a96:	44 8b 6c 24 18       	mov    0x18(%rsp),%r13d
     a9b:	41 c1 ce 07          	ror    $0x7,%r14d
     a9f:	41 c1 c5 0e          	rol    $0xe,%r13d
     aa3:	45 31 ee             	xor    %r13d,%r14d
     aa6:	44 8b 6c 24 18       	mov    0x18(%rsp),%r13d
     aab:	41 c1 ed 03          	shr    $0x3,%r13d
     aaf:	45 31 f5             	xor    %r14d,%r13d
     ab2:	44 8b 74 24 0c       	mov    0xc(%rsp),%r14d
     ab7:	45 01 fd             	add    %r15d,%r13d
     aba:	45 89 f7             	mov    %r14d,%r15d
     abd:	41 c1 c6 0f          	rol    $0xf,%r14d
     ac1:	41 c1 c7 0d          	rol    $0xd,%r15d
     ac5:	45 31 fe             	xor    %r15d,%r14d
     ac8:	44 8b 7c 24 0c       	mov    0xc(%rsp),%r15d
     acd:	41 c1 ef 0a          	shr    $0xa,%r15d
     ad1:	45 31 fe             	xor    %r15d,%r14d
     ad4:	45 01 f5             	add    %r14d,%r13d
     ad7:	44 8b 74 24 2c       	mov    0x2c(%rsp),%r14d
     adc:	44 89 6c 24 14       	mov    %r13d,0x14(%rsp)
     ae1:	44 8b 6c 24 2c       	mov    0x2c(%rsp),%r13d
     ae6:	41 c1 ce 07          	ror    $0x7,%r14d
     aea:	41 c1 c5 0e          	rol    $0xe,%r13d
     aee:	45 31 ee             	xor    %r13d,%r14d
     af1:	44 8b 6c 24 2c       	mov    0x2c(%rsp),%r13d
     af6:	41 c1 ed 03          	shr    $0x3,%r13d
     afa:	45 31 f5             	xor    %r14d,%r13d
     afd:	44 8b 74 24 18       	mov    0x18(%rsp),%r14d
     b02:	44 03 74 24 38       	add    0x38(%rsp),%r14d
     b07:	45 01 f5             	add    %r14d,%r13d
     b0a:	44 8b 74 24 10       	mov    0x10(%rsp),%r14d
     b0f:	45 89 f7             	mov    %r14d,%r15d
     b12:	41 c1 c6 0f          	rol    $0xf,%r14d
     b16:	41 c1 c7 0d          	rol    $0xd,%r15d
     b1a:	45 31 fe             	xor    %r15d,%r14d
     b1d:	44 8b 7c 24 10       	mov    0x10(%rsp),%r15d
     b22:	41 c1 ef 0a          	shr    $0xa,%r15d
     b26:	45 31 fe             	xor    %r15d,%r14d
     b29:	45 01 f5             	add    %r14d,%r13d
     b2c:	44 8b 74 24 1c       	mov    0x1c(%rsp),%r14d
     b31:	44 89 6c 24 18       	mov    %r13d,0x18(%rsp)
     b36:	44 8b 6c 24 1c       	mov    0x1c(%rsp),%r13d
     b3b:	41 c1 ce 07          	ror    $0x7,%r14d
     b3f:	41 c1 c5 0e          	rol    $0xe,%r13d
     b43:	45 31 ee             	xor    %r13d,%r14d
     b46:	44 8b 6c 24 1c       	mov    0x1c(%rsp),%r13d
     b4b:	41 c1 ed 03          	shr    $0x3,%r13d
     b4f:	45 31 f5             	xor    %r14d,%r13d
     b52:	44 8b 74 24 2c       	mov    0x2c(%rsp),%r14d
     b57:	44 03 74 24 28       	add    0x28(%rsp),%r14d
     b5c:	45 01 f5             	add    %r14d,%r13d
     b5f:	44 8b 74 24 14       	mov    0x14(%rsp),%r14d
     b64:	45 89 f7             	mov    %r14d,%r15d
     b67:	41 c1 c6 0f          	rol    $0xf,%r14d
     b6b:	41 c1 c7 0d          	rol    $0xd,%r15d
     b6f:	45 31 fe             	xor    %r15d,%r14d
     b72:	44 8b 7c 24 14       	mov    0x14(%rsp),%r15d
     b77:	41 c1 ef 0a          	shr    $0xa,%r15d
     b7b:	45 31 fe             	xor    %r15d,%r14d
     b7e:	45 01 f5             	add    %r14d,%r13d
     b81:	41 89 ee             	mov    %ebp,%r14d
     b84:	44 89 6c 24 2c       	mov    %r13d,0x2c(%rsp)
     b89:	41 89 ed             	mov    %ebp,%r13d
     b8c:	41 c1 ce 07          	ror    $0x7,%r14d
     b90:	41 c1 c5 0e          	rol    $0xe,%r13d
     b94:	45 31 ee             	xor    %r13d,%r14d
     b97:	41 89 ed             	mov    %ebp,%r13d
     b9a:	41 c1 ed 03          	shr    $0x3,%r13d
     b9e:	45 31 f5             	xor    %r14d,%r13d
     ba1:	44 8b 74 24 1c       	mov    0x1c(%rsp),%r14d
     ba6:	41 01 fe             	add    %edi,%r14d
     ba9:	45 01 f5             	add    %r14d,%r13d
     bac:	44 8b 74 24 18       	mov    0x18(%rsp),%r14d
     bb1:	45 89 f7             	mov    %r14d,%r15d
     bb4:	41 c1 c6 0f          	rol    $0xf,%r14d
     bb8:	41 c1 c7 0d          	rol    $0xd,%r15d
     bbc:	45 31 fe             	xor    %r15d,%r14d
     bbf:	44 8b 7c 24 18       	mov    0x18(%rsp),%r15d
     bc4:	41 c1 ef 0a          	shr    $0xa,%r15d
     bc8:	45 31 fe             	xor    %r15d,%r14d
     bcb:	44 8b 7c 24 34       	mov    0x34(%rsp),%r15d
     bd0:	45 01 f5             	add    %r14d,%r13d
     bd3:	45 89 e6             	mov    %r12d,%r14d
     bd6:	44 89 6c 24 1c       	mov    %r13d,0x1c(%rsp)
     bdb:	45 89 e5             	mov    %r12d,%r13d
     bde:	41 c1 c6 0e          	rol    $0xe,%r14d
     be2:	41 c1 cd 07          	ror    $0x7,%r13d
     be6:	45 31 f5             	xor    %r14d,%r13d
     be9:	45 89 e6             	mov    %r12d,%r14d
     bec:	41 c1 ee 03          	shr    $0x3,%r14d
     bf0:	45 31 f5             	xor    %r14d,%r13d
     bf3:	44 8b 74 24 2c       	mov    0x2c(%rsp),%r14d
     bf8:	41 01 ed             	add    %ebp,%r13d
     bfb:	8b 6c 24 30          	mov    0x30(%rsp),%ebp
     bff:	41 c1 c6 0d          	rol    $0xd,%r14d
     c03:	44 01 ed             	add    %r13d,%ebp
     c06:	44 8b 6c 24 2c       	mov    0x2c(%rsp),%r13d
     c0b:	41 c1 c5 0f          	rol    $0xf,%r13d
     c0f:	45 31 f5             	xor    %r14d,%r13d
     c12:	44 8b 74 24 2c       	mov    0x2c(%rsp),%r14d
     c17:	41 c1 ee 0a          	shr    $0xa,%r14d
     c1b:	45 31 f5             	xor    %r14d,%r13d
     c1e:	45 89 fe             	mov    %r15d,%r14d
     c21:	44 01 ed             	add    %r13d,%ebp
     c24:	45 89 fd             	mov    %r15d,%r13d
     c27:	41 c1 c6 0e          	rol    $0xe,%r14d
     c2b:	41 c1 cd 07          	ror    $0x7,%r13d
     c2f:	45 31 f5             	xor    %r14d,%r13d
     c32:	45 89 fe             	mov    %r15d,%r14d
     c35:	41 c1 ee 03          	shr    $0x3,%r14d
     c39:	45 31 f5             	xor    %r14d,%r13d
     c3c:	45 01 e5             	add    %r12d,%r13d
     c3f:	44 8b 64 24 0c       	mov    0xc(%rsp),%r12d
     c44:	45 01 ec             	add    %r13d,%r12d
     c47:	44 8b 6c 24 1c       	mov    0x1c(%rsp),%r13d
     c4c:	45 89 ee             	mov    %r13d,%r14d
     c4f:	41 c1 c5 0f          	rol    $0xf,%r13d
     c53:	41 c1 c6 0d          	rol    $0xd,%r14d
     c57:	45 31 f5             	xor    %r14d,%r13d
     c5a:	44 8b 74 24 1c       	mov    0x1c(%rsp),%r14d
     c5f:	41 c1 ee 0a          	shr    $0xa,%r14d
     c63:	45 31 f5             	xor    %r14d,%r13d
     c66:	45 01 ec             	add    %r13d,%r12d
     c69:	44 8b 6c 24 08       	mov    0x8(%rsp),%r13d
     c6e:	45 89 ee             	mov    %r13d,%r14d
     c71:	41 c1 cd 07          	ror    $0x7,%r13d
     c75:	41 c1 c6 0e          	rol    $0xe,%r14d
     c79:	45 31 f5             	xor    %r14d,%r13d
     c7c:	44 8b 74 24 08       	mov    0x8(%rsp),%r14d
     c81:	41 c1 ee 03          	shr    $0x3,%r14d
     c85:	45 31 f5             	xor    %r14d,%r13d
     c88:	41 89 ee             	mov    %ebp,%r14d
     c8b:	41 c1 c6 0d          	rol    $0xd,%r14d
     c8f:	45 01 fd             	add    %r15d,%r13d
     c92:	44 03 6c 24 10       	add    0x10(%rsp),%r13d
     c97:	45 89 f7             	mov    %r14d,%r15d
     c9a:	41 89 ee             	mov    %ebp,%r14d
     c9d:	41 c1 c6 0f          	rol    $0xf,%r14d
     ca1:	45 31 fe             	xor    %r15d,%r14d
     ca4:	41 89 ef             	mov    %ebp,%r15d
     ca7:	41 c1 ef 0a          	shr    $0xa,%r15d
     cab:	45 31 fe             	xor    %r15d,%r14d
     cae:	45 01 f5             	add    %r14d,%r13d
     cb1:	44 8b 74 24 20       	mov    0x20(%rsp),%r14d
     cb6:	44 89 6c 24 34       	mov    %r13d,0x34(%rsp)
     cbb:	44 8b 6c 24 20       	mov    0x20(%rsp),%r13d
     cc0:	41 c1 c6 0e          	rol    $0xe,%r14d
     cc4:	41 c1 cd 07          	ror    $0x7,%r13d
     cc8:	45 31 f5             	xor    %r14d,%r13d
     ccb:	44 8b 74 24 20       	mov    0x20(%rsp),%r14d
     cd0:	41 c1 ee 03          	shr    $0x3,%r14d
     cd4:	45 31 f5             	xor    %r14d,%r13d
     cd7:	45 89 e6             	mov    %r12d,%r14d
     cda:	44 03 6c 24 08       	add    0x8(%rsp),%r13d
     cdf:	44 03 6c 24 14       	add    0x14(%rsp),%r13d
     ce4:	41 c1 c6 0d          	rol    $0xd,%r14d
     ce8:	45 89 f7             	mov    %r14d,%r15d
     ceb:	45 89 e6             	mov    %r12d,%r14d
     cee:	41 c1 c6 0f          	rol    $0xf,%r14d
     cf2:	45 31 fe             	xor    %r15d,%r14d
     cf5:	45 89 e7             	mov    %r12d,%r15d
     cf8:	41 c1 ef 0a          	shr    $0xa,%r15d
     cfc:	45 31 fe             	xor    %r15d,%r14d
     cff:	45 01 f5             	add    %r14d,%r13d
     d02:	44 8b 74 24 24       	mov    0x24(%rsp),%r14d
     d07:	44 89 6c 24 08       	mov    %r13d,0x8(%rsp)
     d0c:	44 8b 6c 24 24       	mov    0x24(%rsp),%r13d
     d11:	41 c1 c6 0e          	rol    $0xe,%r14d
     d15:	41 c1 cd 07          	ror    $0x7,%r13d
     d19:	45 31 f5             	xor    %r14d,%r13d
     d1c:	44 8b 74 24 24       	mov    0x24(%rsp),%r14d
     d21:	41 c1 ee 03          	shr    $0x3,%r14d
     d25:	45 31 f5             	xor    %r14d,%r13d
     d28:	44 8b 74 24 34       	mov    0x34(%rsp),%r14d
     d2d:	44 03 6c 24 20       	add    0x20(%rsp),%r13d
     d32:	44 03 6c 24 18       	add    0x18(%rsp),%r13d
     d37:	45 89 f7             	mov    %r14d,%r15d
     d3a:	41 c1 c6 0f          	rol    $0xf,%r14d
     d3e:	41 c1 c7 0d          	rol    $0xd,%r15d
     d42:	45 31 fe             	xor    %r15d,%r14d
     d45:	44 8b 7c 24 34       	mov    0x34(%rsp),%r15d
     d4a:	41 c1 ef 0a          	shr    $0xa,%r15d
     d4e:	45 31 fe             	xor    %r15d,%r14d
     d51:	45 01 f5             	add    %r14d,%r13d
     d54:	44 8b 74 24 38       	mov    0x38(%rsp),%r14d
     d59:	44 89 6c 24 20       	mov    %r13d,0x20(%rsp)
     d5e:	44 8b 6c 24 38       	mov    0x38(%rsp),%r13d
     d63:	41 c1 c6 0e          	rol    $0xe,%r14d
     d67:	41 c1 cd 07          	ror    $0x7,%r13d
     d6b:	45 31 f5             	xor    %r14d,%r13d
     d6e:	44 8b 74 24 38       	mov    0x38(%rsp),%r14d
     d73:	41 c1 ee 03          	shr    $0x3,%r14d
     d77:	45 31 f5             	xor    %r14d,%r13d
     d7a:	44 8b 74 24 08       	mov    0x8(%rsp),%r14d
     d7f:	44 03 6c 24 24       	add    0x24(%rsp),%r13d
     d84:	44 03 6c 24 2c       	add    0x2c(%rsp),%r13d
     d89:	45 89 f7             	mov    %r14d,%r15d
     d8c:	41 c1 c6 0f          	rol    $0xf,%r14d
     d90:	41 c1 c7 0d          	rol    $0xd,%r15d
     d94:	45 31 fe             	xor    %r15d,%r14d
     d97:	44 8b 7c 24 08       	mov    0x8(%rsp),%r15d
     d9c:	41 c1 ef 0a          	shr    $0xa,%r15d
     da0:	45 31 fe             	xor    %r15d,%r14d
     da3:	45 01 f5             	add    %r14d,%r13d
     da6:	44 8b 74 24 28       	mov    0x28(%rsp),%r14d
     dab:	44 89 6c 24 24       	mov    %r13d,0x24(%rsp)
     db0:	44 8b 6c 24 28       	mov    0x28(%rsp),%r13d
     db5:	41 c1 c6 0e          	rol    $0xe,%r14d
     db9:	41 c1 cd 07          	ror    $0x7,%r13d
     dbd:	45 31 f5             	xor    %r14d,%r13d
     dc0:	44 8b 74 24 28       	mov    0x28(%rsp),%r14d
     dc5:	41 c1 ee 03          	shr    $0x3,%r14d
     dc9:	45 31 f5             	xor    %r14d,%r13d
     dcc:	44 8b 74 24 20       	mov    0x20(%rsp),%r14d
     dd1:	44 03 6c 24 38       	add    0x38(%rsp),%r13d
     dd6:	44 03 6c 24 1c       	add    0x1c(%rsp),%r13d
     ddb:	45 89 f7             	mov    %r14d,%r15d
     dde:	41 c1 c6 0f          	rol    $0xf,%r14d
     de2:	41 c1 c7 0d          	rol    $0xd,%r15d
     de6:	45 31 fe             	xor    %r15d,%r14d
     de9:	44 8b 7c 24 20       	mov    0x20(%rsp),%r15d
     dee:	41 c1 ef 0a          	shr    $0xa,%r15d
     df2:	45 31 fe             	xor    %r15d,%r14d
     df5:	45 01 f5             	add    %r14d,%r13d
     df8:	41 89 fe             	mov    %edi,%r14d
     dfb:	44 89 6c 24 38       	mov    %r13d,0x38(%rsp)
     e00:	41 89 fd             	mov    %edi,%r13d
     e03:	41 c1 c6 0e          	rol    $0xe,%r14d
     e07:	41 c1 cd 07          	ror    $0x7,%r13d
     e0b:	45 31 f5             	xor    %r14d,%r13d
     e0e:	41 89 fe             	mov    %edi,%r14d
     e11:	41 c1 ee 03          	shr    $0x3,%r14d
     e15:	45 31 f5             	xor    %r14d,%r13d
     e18:	44 8b 74 24 24       	mov    0x24(%rsp),%r14d
     e1d:	44 03 6c 24 28       	add    0x28(%rsp),%r13d
     e22:	41 01 ed             	add    %ebp,%r13d
     e25:	45 89 f7             	mov    %r14d,%r15d
     e28:	41 c1 c6 0f          	rol    $0xf,%r14d
     e2c:	41 c1 c7 0d          	rol    $0xd,%r15d
     e30:	45 31 fe             	xor    %r15d,%r14d
     e33:	44 8b 7c 24 24       	mov    0x24(%rsp),%r15d
     e38:	41 c1 ef 0a          	shr    $0xa,%r15d
     e3c:	45 31 fe             	xor    %r15d,%r14d
     e3f:	45 01 ee             	add    %r13d,%r14d
     e42:	44 89 74 24 28       	mov    %r14d,0x28(%rsp)
     e47:	44 8b 7c 24 30       	mov    0x30(%rsp),%r15d
     e4c:	45 89 fe             	mov    %r15d,%r14d
     e4f:	45 89 fd             	mov    %r15d,%r13d
     e52:	41 c1 ef 03          	shr    $0x3,%r15d
     e56:	41 c1 c6 0e          	rol    $0xe,%r14d
     e5a:	41 c1 cd 07          	ror    $0x7,%r13d
     e5e:	45 31 f5             	xor    %r14d,%r13d
     e61:	45 31 fd             	xor    %r15d,%r13d
     e64:	44 8b 7c 24 38       	mov    0x38(%rsp),%r15d
     e69:	41 01 fd             	add    %edi,%r13d
     e6c:	43 8d 7c 25 00       	lea    0x0(%r13,%r12,1),%edi
     e71:	45 89 fe             	mov    %r15d,%r14d
     e74:	45 89 fd             	mov    %r15d,%r13d
     e77:	41 c1 ef 0a          	shr    $0xa,%r15d
     e7b:	41 c1 c6 0d          	rol    $0xd,%r14d
     e7f:	41 c1 c5 0f          	rol    $0xf,%r13d
     e83:	45 31 f5             	xor    %r14d,%r13d
     e86:	45 31 fd             	xor    %r15d,%r13d
     e89:	44 01 ef             	add    %r13d,%edi
     e8c:	e9 86 f3 ff ff       	jmp    217 <sha2_256_compress+0x217>
     e91:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
     e98:	8b 5c 24 44          	mov    0x44(%rsp),%ebx
     e9c:	48 8b bc 24 b0 01 00 	mov    0x1b0(%rsp),%rdi
     ea3:	00 
     ea4:	44 03 4c 24 54       	add    0x54(%rsp),%r9d
     ea9:	44 03 5c 24 5c       	add    0x5c(%rsp),%r11d
     eae:	41 01 d8             	add    %ebx,%r8d
     eb1:	8b 5c 24 48          	mov    0x48(%rsp),%ebx
     eb5:	41 0f c9             	bswap  %r9d
     eb8:	44 89 4f 08          	mov    %r9d,0x8(%rdi)
     ebc:	44 8b 4c 24 40       	mov    0x40(%rsp),%r9d
     ec1:	44 03 54 24 58       	add    0x58(%rsp),%r10d
     ec6:	41 0f cb             	bswap  %r11d
     ec9:	41 0f c8             	bswap  %r8d
     ecc:	01 d9                	add    %ebx,%ecx
     ece:	8b 5c 24 4c          	mov    0x4c(%rsp),%ebx
     ed2:	41 0f ca             	bswap  %r10d
     ed5:	44 89 1f             	mov    %r11d,(%rdi)
     ed8:	41 01 f1             	add    %esi,%r9d
     edb:	0f c9                	bswap  %ecx
     edd:	44 89 57 04          	mov    %r10d,0x4(%rdi)
     ee1:	01 da                	add    %ebx,%edx
     ee3:	8b 5c 24 50          	mov    0x50(%rsp),%ebx
     ee7:	41 0f c9             	bswap  %r9d
     eea:	44 89 47 10          	mov    %r8d,0x10(%rdi)
     eee:	0f ca                	bswap  %edx
     ef0:	44 89 4f 0c          	mov    %r9d,0xc(%rdi)
     ef4:	01 d8                	add    %ebx,%eax
     ef6:	89 4f 14             	mov    %ecx,0x14(%rdi)
     ef9:	0f c8                	bswap  %eax
     efb:	89 57 18             	mov    %edx,0x18(%rdi)
     efe:	89 47 1c             	mov    %eax,0x1c(%rdi)
     f01:	48 81 c4 68 01 00 00 	add    $0x168,%rsp
     f08:	5b                   	pop    %rbx
     f09:	5e                   	pop    %rsi
     f0a:	5f                   	pop    %rdi
     f0b:	5d                   	pop    %rbp
     f0c:	41 5c                	pop    %r12
     f0e:	41 5d                	pop    %r13
     f10:	41 5e                	pop    %r14
     f12:	41 5f                	pop    %r15
     f14:	c3                   	ret
     f15:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
     f1c:	00 00 00 00 

0000000000000f20 <sha2_256_init>:
     f20:	48 83 ec 28          	sub    $0x28,%rsp
     f24:	66 0f 6f 05 00 01 00 	movdqa 0x100(%rip),%xmm0        # 102c <sha2_256_update+0x8c>
     f2b:	00 
			f28: IMAGE_REL_AMD64_REL32	.rdata
     f2c:	0f 11 01             	movups %xmm0,(%rcx)
     f2f:	66 0f 6f 05 10 01 00 	movdqa 0x110(%rip),%xmm0        # 1047 <sha2_256_update+0xa7>
     f36:	00 
			f33: IMAGE_REL_AMD64_REL32	.rdata
     f37:	0f 11 41 10          	movups %xmm0,0x10(%rcx)
     f3b:	66 0f ef c0          	pxor   %xmm0,%xmm0
     f3f:	0f 11 81 80 00 00 00 	movups %xmm0,0x80(%rcx)
     f46:	48 83 c4 28          	add    $0x28,%rsp
     f4a:	c3                   	ret
     f4b:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)

0000000000000f50 <sha2_224_init>:
     f50:	48 83 ec 28          	sub    $0x28,%rsp
     f54:	66 0f 6f 05 20 01 00 	movdqa 0x120(%rip),%xmm0        # 107c <sha2_256_update+0xdc>
     f5b:	00 
			f58: IMAGE_REL_AMD64_REL32	.rdata
     f5c:	0f 11 01             	movups %xmm0,(%rcx)
     f5f:	66 0f 6f 05 30 01 00 	movdqa 0x130(%rip),%xmm0        # 1097 <sha2_256_update+0xf7>
     f66:	00 
			f63: IMAGE_REL_AMD64_REL32	.rdata
     f67:	0f 11 41 10          	movups %xmm0,0x10(%rcx)
     f6b:	66 0f ef c0          	pxor   %xmm0,%xmm0
     f6f:	0f 11 81 80 00 00 00 	movups %xmm0,0x80(%rcx)
     f76:	48 83 c4 28          	add    $0x28,%rsp
     f7a:	c3                   	ret
     f7b:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)

0000000000000f80 <sha2_256_copy>:
     f80:	f3 0f 6f 82 80 00 00 	movdqu 0x80(%rdx),%xmm0
     f87:	00 
     f88:	66 49 0f 7e c0       	movq   %xmm0,%r8
     f8d:	49 83 c0 20          	add    $0x20,%r8
     f91:	0f 11 81 80 00 00 00 	movups %xmm0,0x80(%rcx)
     f98:	e9 00 00 00 00       	jmp    f9d <sha2_256_copy+0x1d>
			f99: IMAGE_REL_AMD64_REL32	memcpy
     f9d:	0f 1f 00             	nopl   (%rax)

0000000000000fa0 <sha2_256_update>:
     fa0:	41 56                	push   %r14
     fa2:	41 54                	push   %r12
     fa4:	55                   	push   %rbp
     fa5:	57                   	push   %rdi
     fa6:	56                   	push   %rsi
     fa7:	53                   	push   %rbx
     fa8:	48 83 ec 28          	sub    $0x28,%rsp
     fac:	48 89 ce             	mov    %rcx,%rsi
     faf:	49 89 d4             	mov    %rdx,%r12
     fb2:	4c 89 c7             	mov    %r8,%rdi
     fb5:	4d 85 c0             	test   %r8,%r8
     fb8:	0f 84 29 01 00 00    	je     10e7 <sha2_256_update+0x147>
     fbe:	48 8b a9 80 00 00 00 	mov    0x80(%rcx),%rbp
     fc5:	bb 40 00 00 00       	mov    $0x40,%ebx
     fca:	4c 01 81 88 00 00 00 	add    %r8,0x88(%rcx)
     fd1:	48 29 eb             	sub    %rbp,%rbx
     fd4:	49 39 d8             	cmp    %rbx,%r8
     fd7:	0f 82 a3 01 00 00    	jb     1180 <sha2_256_update+0x1e0>
     fdd:	48 85 ed             	test   %rbp,%rbp
     fe0:	0f 85 62 01 00 00    	jne    1148 <sha2_256_update+0x1a8>
     fe6:	48 83 ff 3f          	cmp    $0x3f,%rdi
     fea:	76 67                	jbe    1053 <sha2_256_update+0xb3>
     fec:	48 89 fd             	mov    %rdi,%rbp
     fef:	4c 89 e3             	mov    %r12,%rbx
     ff2:	48 c1 ed 06          	shr    $0x6,%rbp
     ff6:	4c 8d 75 ff          	lea    -0x1(%rbp),%r14
     ffa:	48 c1 e5 06          	shl    $0x6,%rbp
     ffe:	4c 01 e5             	add    %r12,%rbp
    1001:	0f 1f 40 00          	nopl   0x0(%rax)
    1005:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
    100c:	00 00 00 00 
    1010:	f3 0f 6f 03          	movdqu (%rbx),%xmm0
    1014:	48 89 f1             	mov    %rsi,%rcx
    1017:	48 83 c3 40          	add    $0x40,%rbx
    101b:	0f 11 46 20          	movups %xmm0,0x20(%rsi)
    101f:	f3 0f 6f 43 d0       	movdqu -0x30(%rbx),%xmm0
    1024:	0f 11 46 30          	movups %xmm0,0x30(%rsi)
    1028:	f3 0f 6f 43 e0       	movdqu -0x20(%rbx),%xmm0
    102d:	0f 11 46 40          	movups %xmm0,0x40(%rsi)
    1031:	f3 0f 6f 43 f0       	movdqu -0x10(%rbx),%xmm0
    1036:	0f 11 46 50          	movups %xmm0,0x50(%rsi)
    103a:	e8 c1 ef ff ff       	call   0 <sha2_256_compress>
    103f:	48 39 eb             	cmp    %rbp,%rbx
    1042:	75 cc                	jne    1010 <sha2_256_update+0x70>
    1044:	4c 89 f0             	mov    %r14,%rax
    1047:	83 e7 3f             	and    $0x3f,%edi
    104a:	48 c1 e0 06          	shl    $0x6,%rax
    104e:	4d 8d 64 04 40       	lea    0x40(%r12,%rax,1),%r12
    1053:	89 f8                	mov    %edi,%eax
    1055:	83 ff 40             	cmp    $0x40,%edi
    1058:	0f 82 9a 00 00 00    	jb     10f8 <sha2_256_update+0x158>
    105e:	89 f8                	mov    %edi,%eax
    1060:	48 8d 54 06 20       	lea    0x20(%rsi,%rax,1),%rdx
    1065:	4c 01 e0             	add    %r12,%rax
    1068:	f3 0f 6f 40 c0       	movdqu -0x40(%rax),%xmm0
    106d:	0f 11 42 c0          	movups %xmm0,-0x40(%rdx)
    1071:	f3 0f 6f 40 d0       	movdqu -0x30(%rax),%xmm0
    1076:	0f 11 42 d0          	movups %xmm0,-0x30(%rdx)
    107a:	f3 0f 6f 40 e0       	movdqu -0x20(%rax),%xmm0
    107f:	0f 11 42 e0          	movups %xmm0,-0x20(%rdx)
    1083:	f3 0f 6f 40 f0       	movdqu -0x10(%rax),%xmm0
    1088:	8d 47 ff             	lea    -0x1(%rdi),%eax
    108b:	0f 11 42 f0          	movups %xmm0,-0x10(%rdx)
    108f:	83 f8 40             	cmp    $0x40,%eax
    1092:	72 4c                	jb     10e0 <sha2_256_update+0x140>
    1094:	83 e0 c0             	and    $0xffffffc0,%eax
    1097:	31 c9                	xor    %ecx,%ecx
    1099:	89 ca                	mov    %ecx,%edx
    109b:	83 c1 40             	add    $0x40,%ecx
    109e:	f3 41 0f 6f 1c 14    	movdqu (%r12,%rdx,1),%xmm3
    10a4:	f3 41 0f 6f 54 14 10 	movdqu 0x10(%r12,%rdx,1),%xmm2
    10ab:	f3 41 0f 6f 4c 14 20 	movdqu 0x20(%r12,%rdx,1),%xmm1
    10b2:	f3 41 0f 6f 44 14 30 	movdqu 0x30(%r12,%rdx,1),%xmm0
    10b9:	0f 11 5c 16 20       	movups %xmm3,0x20(%rsi,%rdx,1)
    10be:	0f 11 54 16 30       	movups %xmm2,0x30(%rsi,%rdx,1)
    10c3:	0f 11 4c 16 40       	movups %xmm1,0x40(%rsi,%rdx,1)
    10c8:	0f 11 44 16 50       	movups %xmm0,0x50(%rsi,%rdx,1)
    10cd:	39 c1                	cmp    %eax,%ecx
    10cf:	72 c8                	jb     1099 <sha2_256_update+0xf9>
    10d1:	0f 1f 40 00          	nopl   0x0(%rax)
    10d5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
    10dc:	00 00 00 00 
    10e0:	48 89 be 80 00 00 00 	mov    %rdi,0x80(%rsi)
    10e7:	48 83 c4 28          	add    $0x28,%rsp
    10eb:	5b                   	pop    %rbx
    10ec:	5e                   	pop    %rsi
    10ed:	5f                   	pop    %rdi
    10ee:	5d                   	pop    %rbp
    10ef:	41 5c                	pop    %r12
    10f1:	41 5e                	pop    %r14
    10f3:	c3                   	ret
    10f4:	0f 1f 40 00          	nopl   0x0(%rax)
    10f8:	40 f6 c7 20          	test   $0x20,%dil
    10fc:	0f 85 b3 00 00 00    	jne    11b5 <sha2_256_update+0x215>
    1102:	40 f6 c7 10          	test   $0x10,%dil
    1106:	0f 85 df 00 00 00    	jne    11eb <sha2_256_update+0x24b>
    110c:	40 f6 c7 08          	test   $0x8,%dil
    1110:	0f 85 88 00 00 00    	jne    119e <sha2_256_update+0x1fe>
    1116:	40 f6 c7 04          	test   $0x4,%dil
    111a:	0f 85 e6 00 00 00    	jne    1206 <sha2_256_update+0x266>
    1120:	85 ff                	test   %edi,%edi
    1122:	74 bc                	je     10e0 <sha2_256_update+0x140>
    1124:	41 0f b6 04 24       	movzbl (%r12),%eax
    1129:	88 46 20             	mov    %al,0x20(%rsi)
    112c:	40 f6 c7 02          	test   $0x2,%dil
    1130:	74 ae                	je     10e0 <sha2_256_update+0x140>
    1132:	89 f8                	mov    %edi,%eax
    1134:	41 0f b7 54 04 fe    	movzwl -0x2(%r12,%rax,1),%edx
    113a:	66 89 54 06 1e       	mov    %dx,0x1e(%rsi,%rax,1)
    113f:	eb 9f                	jmp    10e0 <sha2_256_update+0x140>
    1141:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
    1148:	48 8d 4c 29 20       	lea    0x20(%rcx,%rbp,1),%rcx
    114d:	49 89 d8             	mov    %rbx,%r8
    1150:	48 8d 7c 3d c0       	lea    -0x40(%rbp,%rdi,1),%rdi
    1155:	49 01 dc             	add    %rbx,%r12
    1158:	e8 00 00 00 00       	call   115d <sha2_256_update+0x1bd>
			1159: IMAGE_REL_AMD64_REL32	memcpy
    115d:	48 89 f1             	mov    %rsi,%rcx
    1160:	e8 9b ee ff ff       	call   0 <sha2_256_compress>
    1165:	48 c7 86 80 00 00 00 	movq   $0x0,0x80(%rsi)
    116c:	00 00 00 00 
    1170:	48 83 ff 3f          	cmp    $0x3f,%rdi
    1174:	0f 87 72 fe ff ff    	ja     fec <sha2_256_update+0x4c>
    117a:	e9 d4 fe ff ff       	jmp    1053 <sha2_256_update+0xb3>
    117f:	90                   	nop
    1180:	48 8d 4c 29 20       	lea    0x20(%rcx,%rbp,1),%rcx
    1185:	e8 00 00 00 00       	call   118a <sha2_256_update+0x1ea>
			1186: IMAGE_REL_AMD64_REL32	memcpy
    118a:	48 01 be 80 00 00 00 	add    %rdi,0x80(%rsi)
    1191:	48 83 c4 28          	add    $0x28,%rsp
    1195:	5b                   	pop    %rbx
    1196:	5e                   	pop    %rsi
    1197:	5f                   	pop    %rdi
    1198:	5d                   	pop    %rbp
    1199:	41 5c                	pop    %r12
    119b:	41 5e                	pop    %r14
    119d:	c3                   	ret
    119e:	49 8b 14 24          	mov    (%r12),%rdx
    11a2:	48 89 56 20          	mov    %rdx,0x20(%rsi)
    11a6:	49 8b 54 04 f8       	mov    -0x8(%r12,%rax,1),%rdx
    11ab:	48 89 54 06 18       	mov    %rdx,0x18(%rsi,%rax,1)
    11b0:	e9 2b ff ff ff       	jmp    10e0 <sha2_256_update+0x140>
    11b5:	f3 41 0f 6f 04 24    	movdqu (%r12),%xmm0
    11bb:	48 8d 54 06 40       	lea    0x40(%rsi,%rax,1),%rdx
    11c0:	49 8d 44 04 20       	lea    0x20(%r12,%rax,1),%rax
    11c5:	0f 11 46 20          	movups %xmm0,0x20(%rsi)
    11c9:	f3 41 0f 6f 44 24 10 	movdqu 0x10(%r12),%xmm0
    11d0:	0f 11 46 30          	movups %xmm0,0x30(%rsi)
    11d4:	f3 0f 6f 40 c0       	movdqu -0x40(%rax),%xmm0
    11d9:	0f 11 42 c0          	movups %xmm0,-0x40(%rdx)
    11dd:	f3 0f 6f 40 d0       	movdqu -0x30(%rax),%xmm0
    11e2:	0f 11 42 d0          	movups %xmm0,-0x30(%rdx)
    11e6:	e9 f5 fe ff ff       	jmp    10e0 <sha2_256_update+0x140>
    11eb:	f3 41 0f 6f 04 24    	movdqu (%r12),%xmm0
    11f1:	0f 11 46 20          	movups %xmm0,0x20(%rsi)
    11f5:	f3 41 0f 6f 44 04 f0 	movdqu -0x10(%r12,%rax,1),%xmm0
    11fc:	0f 11 44 06 10       	movups %xmm0,0x10(%rsi,%rax,1)
    1201:	e9 da fe ff ff       	jmp    10e0 <sha2_256_update+0x140>
    1206:	41 8b 14 24          	mov    (%r12),%edx
    120a:	89 56 20             	mov    %edx,0x20(%rsi)
    120d:	41 8b 54 04 fc       	mov    -0x4(%r12,%rax,1),%edx
    1212:	89 54 06 1c          	mov    %edx,0x1c(%rsi,%rax,1)
    1216:	e9 c5 fe ff ff       	jmp    10e0 <sha2_256_update+0x140>
    121b:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)

0000000000001220 <sha2_256_final_pad>:
    1220:	53                   	push   %rbx
    1221:	48 83 ec 20          	sub    $0x20,%rsp
    1225:	41 b8 40 00 00 00    	mov    $0x40,%r8d
    122b:	48 8b 91 80 00 00 00 	mov    0x80(%rcx),%rdx
    1232:	48 8d 42 01          	lea    0x1(%rdx),%rax
    1236:	49 29 c0             	sub    %rax,%r8
    1239:	c6 44 11 20 80       	movb   $0x80,0x20(%rcx,%rdx,1)
    123e:	48 89 cb             	mov    %rcx,%rbx
    1241:	48 8d 4c 01 20       	lea    0x20(%rcx,%rax,1),%rcx
    1246:	48 83 f8 38          	cmp    $0x38,%rax
    124a:	0f 87 b0 00 00 00    	ja     1300 <sha2_256_final_pad+0xe0>
    1250:	44 89 c0             	mov    %r8d,%eax
    1253:	66 0f ef c0          	pxor   %xmm0,%xmm0
    1257:	41 83 f8 40          	cmp    $0x40,%r8d
    125b:	73 5b                	jae    12b8 <sha2_256_final_pad+0x98>
    125d:	41 f6 c0 20          	test   $0x20,%r8b
    1261:	0f 85 d6 00 00 00    	jne    133d <sha2_256_final_pad+0x11d>
    1267:	41 f6 c0 10          	test   $0x10,%r8b
    126b:	0f 85 e2 00 00 00    	jne    1353 <sha2_256_final_pad+0x133>
    1271:	41 f6 c0 08          	test   $0x8,%r8b
    1275:	0f 85 e5 00 00 00    	jne    1360 <sha2_256_final_pad+0x140>
    127b:	41 f6 c0 04          	test   $0x4,%r8b
    127f:	0f 85 f0 00 00 00    	jne    1375 <sha2_256_final_pad+0x155>
    1285:	45 85 c0             	test   %r8d,%r8d
    1288:	0f 85 92 00 00 00    	jne    1320 <sha2_256_final_pad+0x100>
    128e:	48 8b 83 88 00 00 00 	mov    0x88(%rbx),%rax
    1295:	48 c1 e0 03          	shl    $0x3,%rax
    1299:	74 11                	je     12ac <sha2_256_final_pad+0x8c>
    129b:	48 8d 53 5f          	lea    0x5f(%rbx),%rdx
    129f:	90                   	nop
    12a0:	88 02                	mov    %al,(%rdx)
    12a2:	48 83 ea 01          	sub    $0x1,%rdx
    12a6:	48 c1 e8 08          	shr    $0x8,%rax
    12aa:	75 f4                	jne    12a0 <sha2_256_final_pad+0x80>
    12ac:	48 83 c4 20          	add    $0x20,%rsp
    12b0:	5b                   	pop    %rbx
    12b1:	c3                   	ret
    12b2:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
    12b8:	44 89 c0             	mov    %r8d,%eax
    12bb:	0f 11 44 01 c0       	movups %xmm0,-0x40(%rcx,%rax,1)
    12c0:	0f 11 44 01 d0       	movups %xmm0,-0x30(%rcx,%rax,1)
    12c5:	0f 11 44 01 e0       	movups %xmm0,-0x20(%rcx,%rax,1)
    12ca:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    12cf:	41 8d 40 ff          	lea    -0x1(%r8),%eax
    12d3:	83 f8 40             	cmp    $0x40,%eax
    12d6:	72 b6                	jb     128e <sha2_256_final_pad+0x6e>
    12d8:	83 e0 c0             	and    $0xffffffc0,%eax
    12db:	31 d2                	xor    %edx,%edx
    12dd:	41 89 d0             	mov    %edx,%r8d
    12e0:	83 c2 40             	add    $0x40,%edx
    12e3:	42 0f 11 04 01       	movups %xmm0,(%rcx,%r8,1)
    12e8:	42 0f 11 44 01 10    	movups %xmm0,0x10(%rcx,%r8,1)
    12ee:	42 0f 11 44 01 20    	movups %xmm0,0x20(%rcx,%r8,1)
    12f4:	42 0f 11 44 01 30    	movups %xmm0,0x30(%rcx,%r8,1)
    12fa:	39 c2                	cmp    %eax,%edx
    12fc:	72 df                	jb     12dd <sha2_256_final_pad+0xbd>
    12fe:	eb 8e                	jmp    128e <sha2_256_final_pad+0x6e>
    1300:	31 d2                	xor    %edx,%edx
    1302:	e8 00 00 00 00       	call   1307 <sha2_256_final_pad+0xe7>
			1303: IMAGE_REL_AMD64_REL32	memset
    1307:	48 89 d9             	mov    %rbx,%rcx
    130a:	e8 f1 ec ff ff       	call   0 <sha2_256_compress>
    130f:	48 8d 4b 20          	lea    0x20(%rbx),%rcx
    1313:	41 b8 40 00 00 00    	mov    $0x40,%r8d
    1319:	e9 32 ff ff ff       	jmp    1250 <sha2_256_final_pad+0x30>
    131e:	66 90                	xchg   %ax,%ax
    1320:	c6 01 00             	movb   $0x0,(%rcx)
    1323:	41 f6 c0 02          	test   $0x2,%r8b
    1327:	0f 84 61 ff ff ff    	je     128e <sha2_256_final_pad+0x6e>
    132d:	45 89 c0             	mov    %r8d,%r8d
    1330:	31 c0                	xor    %eax,%eax
    1332:	66 42 89 44 01 fe    	mov    %ax,-0x2(%rcx,%r8,1)
    1338:	e9 51 ff ff ff       	jmp    128e <sha2_256_final_pad+0x6e>
    133d:	0f 11 01             	movups %xmm0,(%rcx)
    1340:	0f 11 41 10          	movups %xmm0,0x10(%rcx)
    1344:	0f 11 44 01 e0       	movups %xmm0,-0x20(%rcx,%rax,1)
    1349:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    134e:	e9 3b ff ff ff       	jmp    128e <sha2_256_final_pad+0x6e>
    1353:	0f 11 01             	movups %xmm0,(%rcx)
    1356:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    135b:	e9 2e ff ff ff       	jmp    128e <sha2_256_final_pad+0x6e>
    1360:	48 c7 01 00 00 00 00 	movq   $0x0,(%rcx)
    1367:	48 c7 44 01 f8 00 00 	movq   $0x0,-0x8(%rcx,%rax,1)
    136e:	00 00 
    1370:	e9 19 ff ff ff       	jmp    128e <sha2_256_final_pad+0x6e>
    1375:	c7 01 00 00 00 00    	movl   $0x0,(%rcx)
    137b:	c7 44 01 fc 00 00 00 	movl   $0x0,-0x4(%rcx,%rax,1)
    1382:	00 
    1383:	e9 06 ff ff ff       	jmp    128e <sha2_256_final_pad+0x6e>
    1388:	0f 1f 84 00 00 00 00 	nopl   0x0(%rax,%rax,1)
    138f:	00 

0000000000001390 <sha2_256_final_len>:
    1390:	57                   	push   %rdi
    1391:	56                   	push   %rsi
    1392:	53                   	push   %rbx
    1393:	48 83 ec 20          	sub    $0x20,%rsp
    1397:	48 89 d6             	mov    %rdx,%rsi
    139a:	48 8b 91 80 00 00 00 	mov    0x80(%rcx),%rdx
    13a1:	4c 89 c7             	mov    %r8,%rdi
    13a4:	48 89 cb             	mov    %rcx,%rbx
    13a7:	41 b8 40 00 00 00    	mov    $0x40,%r8d
    13ad:	48 8d 42 01          	lea    0x1(%rdx),%rax
    13b1:	c6 44 11 20 80       	movb   $0x80,0x20(%rcx,%rdx,1)
    13b6:	49 29 c0             	sub    %rax,%r8
    13b9:	48 8d 4c 01 20       	lea    0x20(%rcx,%rax,1),%rcx
    13be:	48 83 f8 38          	cmp    $0x38,%rax
    13c2:	0f 87 d8 00 00 00    	ja     14a0 <sha2_256_final_len+0x110>
    13c8:	44 89 c0             	mov    %r8d,%eax
    13cb:	66 0f ef c0          	pxor   %xmm0,%xmm0
    13cf:	41 83 f8 40          	cmp    $0x40,%r8d
    13d3:	73 7b                	jae    1450 <sha2_256_final_len+0xc0>
    13d5:	41 f6 c0 20          	test   $0x20,%r8b
    13d9:	0f 85 fe 00 00 00    	jne    14dd <sha2_256_final_len+0x14d>
    13df:	41 f6 c0 10          	test   $0x10,%r8b
    13e3:	0f 85 0a 01 00 00    	jne    14f3 <sha2_256_final_len+0x163>
    13e9:	41 f6 c0 08          	test   $0x8,%r8b
    13ed:	0f 85 0d 01 00 00    	jne    1500 <sha2_256_final_len+0x170>
    13f3:	41 f6 c0 04          	test   $0x4,%r8b
    13f7:	0f 85 18 01 00 00    	jne    1515 <sha2_256_final_len+0x185>
    13fd:	45 85 c0             	test   %r8d,%r8d
    1400:	0f 85 ba 00 00 00    	jne    14c0 <sha2_256_final_len+0x130>
    1406:	48 8b 83 88 00 00 00 	mov    0x88(%rbx),%rax
    140d:	48 c1 e0 03          	shl    $0x3,%rax
    1411:	74 19                	je     142c <sha2_256_final_len+0x9c>
    1413:	48 8d 53 5f          	lea    0x5f(%rbx),%rdx
    1417:	66 0f 1f 84 00 00 00 	nopw   0x0(%rax,%rax,1)
    141e:	00 00 
    1420:	88 02                	mov    %al,(%rdx)
    1422:	48 83 ea 01          	sub    $0x1,%rdx
    1426:	48 c1 e8 08          	shr    $0x8,%rax
    142a:	75 f4                	jne    1420 <sha2_256_final_len+0x90>
    142c:	48 89 d9             	mov    %rbx,%rcx
    142f:	e8 cc eb ff ff       	call   0 <sha2_256_compress>
    1434:	49 89 f8             	mov    %rdi,%r8
    1437:	48 89 da             	mov    %rbx,%rdx
    143a:	48 89 f1             	mov    %rsi,%rcx
    143d:	48 83 c4 20          	add    $0x20,%rsp
    1441:	5b                   	pop    %rbx
    1442:	5e                   	pop    %rsi
    1443:	5f                   	pop    %rdi
    1444:	e9 00 00 00 00       	jmp    1449 <sha2_256_final_len+0xb9>
			1445: IMAGE_REL_AMD64_REL32	memcpy
    1449:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
    1450:	44 89 c0             	mov    %r8d,%eax
    1453:	0f 11 44 01 c0       	movups %xmm0,-0x40(%rcx,%rax,1)
    1458:	0f 11 44 01 d0       	movups %xmm0,-0x30(%rcx,%rax,1)
    145d:	0f 11 44 01 e0       	movups %xmm0,-0x20(%rcx,%rax,1)
    1462:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    1467:	41 8d 40 ff          	lea    -0x1(%r8),%eax
    146b:	83 f8 40             	cmp    $0x40,%eax
    146e:	72 96                	jb     1406 <sha2_256_final_len+0x76>
    1470:	83 e0 c0             	and    $0xffffffc0,%eax
    1473:	31 d2                	xor    %edx,%edx
    1475:	41 89 d0             	mov    %edx,%r8d
    1478:	83 c2 40             	add    $0x40,%edx
    147b:	42 0f 11 04 01       	movups %xmm0,(%rcx,%r8,1)
    1480:	42 0f 11 44 01 10    	movups %xmm0,0x10(%rcx,%r8,1)
    1486:	42 0f 11 44 01 20    	movups %xmm0,0x20(%rcx,%r8,1)
    148c:	42 0f 11 44 01 30    	movups %xmm0,0x30(%rcx,%r8,1)
    1492:	39 c2                	cmp    %eax,%edx
    1494:	72 df                	jb     1475 <sha2_256_final_len+0xe5>
    1496:	e9 6b ff ff ff       	jmp    1406 <sha2_256_final_len+0x76>
    149b:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
    14a0:	31 d2                	xor    %edx,%edx
    14a2:	e8 00 00 00 00       	call   14a7 <sha2_256_final_len+0x117>
			14a3: IMAGE_REL_AMD64_REL32	memset
    14a7:	48 89 d9             	mov    %rbx,%rcx
    14aa:	e8 51 eb ff ff       	call   0 <sha2_256_compress>
    14af:	48 8d 4b 20          	lea    0x20(%rbx),%rcx
    14b3:	41 b8 40 00 00 00    	mov    $0x40,%r8d
    14b9:	e9 0a ff ff ff       	jmp    13c8 <sha2_256_final_len+0x38>
    14be:	66 90                	xchg   %ax,%ax
    14c0:	c6 01 00             	movb   $0x0,(%rcx)
    14c3:	41 f6 c0 02          	test   $0x2,%r8b
    14c7:	0f 84 39 ff ff ff    	je     1406 <sha2_256_final_len+0x76>
    14cd:	45 89 c0             	mov    %r8d,%r8d
    14d0:	31 c0                	xor    %eax,%eax
    14d2:	66 42 89 44 01 fe    	mov    %ax,-0x2(%rcx,%r8,1)
    14d8:	e9 29 ff ff ff       	jmp    1406 <sha2_256_final_len+0x76>
    14dd:	0f 11 01             	movups %xmm0,(%rcx)
    14e0:	0f 11 41 10          	movups %xmm0,0x10(%rcx)
    14e4:	0f 11 44 01 e0       	movups %xmm0,-0x20(%rcx,%rax,1)
    14e9:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    14ee:	e9 13 ff ff ff       	jmp    1406 <sha2_256_final_len+0x76>
    14f3:	0f 11 01             	movups %xmm0,(%rcx)
    14f6:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    14fb:	e9 06 ff ff ff       	jmp    1406 <sha2_256_final_len+0x76>
    1500:	48 c7 01 00 00 00 00 	movq   $0x0,(%rcx)
    1507:	48 c7 44 01 f8 00 00 	movq   $0x0,-0x8(%rcx,%rax,1)
    150e:	00 00 
    1510:	e9 f1 fe ff ff       	jmp    1406 <sha2_256_final_len+0x76>
    1515:	c7 01 00 00 00 00    	movl   $0x0,(%rcx)
    151b:	c7 44 01 fc 00 00 00 	movl   $0x0,-0x4(%rcx,%rax,1)
    1522:	00 
    1523:	e9 de fe ff ff       	jmp    1406 <sha2_256_final_len+0x76>
    1528:	0f 1f 84 00 00 00 00 	nopl   0x0(%rax,%rax,1)
    152f:	00 

0000000000001530 <sha2_256>:
    1530:	41 57                	push   %r15
    1532:	41 56                	push   %r14
    1534:	41 55                	push   %r13
    1536:	41 54                	push   %r12
    1538:	55                   	push   %rbp
    1539:	57                   	push   %rdi
    153a:	56                   	push   %rsi
    153b:	53                   	push   %rbx
    153c:	48 81 ec e8 00 00 00 	sub    $0xe8,%rsp
    1543:	0f 29 b4 24 d0 00 00 	movaps %xmm6,0xd0(%rsp)
    154a:	00 
    154b:	66 0f 6f 05 10 01 00 	movdqa 0x110(%rip),%xmm0        # 1663 <sha2_256+0x133>
    1552:	00 
			154f: IMAGE_REL_AMD64_REL32	.rdata
    1553:	66 0f 6f 0d 00 01 00 	movdqa 0x100(%rip),%xmm1        # 165b <sha2_256+0x12b>
    155a:	00 
			1557: IMAGE_REL_AMD64_REL32	.rdata
    155b:	0f 29 44 24 30       	movaps %xmm0,0x30(%rsp)
    1560:	49 89 cc             	mov    %rcx,%r12
    1563:	49 89 d6             	mov    %rdx,%r14
    1566:	4c 89 c7             	mov    %r8,%rdi
    1569:	0f 29 44 24 50       	movaps %xmm0,0x50(%rsp)
    156e:	66 0f ef c0          	pxor   %xmm0,%xmm0
    1572:	0f 29 4c 24 20       	movaps %xmm1,0x20(%rsp)
    1577:	0f 29 4c 24 40       	movaps %xmm1,0x40(%rsp)
    157c:	0f 29 84 24 c0 00 00 	movaps %xmm0,0xc0(%rsp)
    1583:	00 
    1584:	4d 85 c0             	test   %r8,%r8
    1587:	0f 84 d3 01 00 00    	je     1760 <sha2_256+0x230>
    158d:	4c 89 84 24 c8 00 00 	mov    %r8,0xc8(%rsp)
    1594:	00 
    1595:	49 83 f8 3f          	cmp    $0x3f,%r8
    1599:	0f 86 19 02 00 00    	jbe    17b8 <sha2_256+0x288>
    159f:	4d 89 c5             	mov    %r8,%r13
    15a2:	48 8d 74 24 60       	lea    0x60(%rsp),%rsi
    15a7:	48 8d 6c 24 40       	lea    0x40(%rsp),%rbp
    15ac:	48 89 d3             	mov    %rdx,%rbx
    15af:	49 c1 ed 06          	shr    $0x6,%r13
    15b3:	4d 8d 7d ff          	lea    -0x1(%r13),%r15
    15b7:	49 c1 e5 06          	shl    $0x6,%r13
    15bb:	49 01 d5             	add    %rdx,%r13
    15be:	66 90                	xchg   %ax,%ax
    15c0:	f3 0f 6f 03          	movdqu (%rbx),%xmm0
    15c4:	48 89 e9             	mov    %rbp,%rcx
    15c7:	48 83 c3 40          	add    $0x40,%rbx
    15cb:	0f 29 06             	movaps %xmm0,(%rsi)
    15ce:	f3 0f 6f 43 d0       	movdqu -0x30(%rbx),%xmm0
    15d3:	0f 29 46 10          	movaps %xmm0,0x10(%rsi)
    15d7:	f3 0f 6f 43 e0       	movdqu -0x20(%rbx),%xmm0
    15dc:	0f 29 46 20          	movaps %xmm0,0x20(%rsi)
    15e0:	f3 0f 6f 43 f0       	movdqu -0x10(%rbx),%xmm0
    15e5:	0f 29 46 30          	movaps %xmm0,0x30(%rsi)
    15e9:	e8 12 ea ff ff       	call   0 <sha2_256_compress>
    15ee:	4c 39 eb             	cmp    %r13,%rbx
    15f1:	75 cd                	jne    15c0 <sha2_256+0x90>
    15f3:	4c 89 f8             	mov    %r15,%rax
    15f6:	48 89 fa             	mov    %rdi,%rdx
    15f9:	48 c1 e0 06          	shl    $0x6,%rax
    15fd:	83 e2 3f             	and    $0x3f,%edx
    1600:	4d 8d 44 06 40       	lea    0x40(%r14,%rax,1),%r8
    1605:	83 e7 3f             	and    $0x3f,%edi
    1608:	74 14                	je     161e <sha2_256+0xee>
    160a:	31 c0                	xor    %eax,%eax
    160c:	89 c1                	mov    %eax,%ecx
    160e:	83 c0 01             	add    $0x1,%eax
    1611:	45 0f b6 0c 08       	movzbl (%r8,%rcx,1),%r9d
    1616:	44 88 0c 0e          	mov    %r9b,(%rsi,%rcx,1)
    161a:	39 f8                	cmp    %edi,%eax
    161c:	72 ee                	jb     160c <sha2_256+0xdc>
    161e:	48 8d 42 01          	lea    0x1(%rdx),%rax
    1622:	41 b8 40 00 00 00    	mov    $0x40,%r8d
    1628:	c6 44 14 60 80       	movb   $0x80,0x60(%rsp,%rdx,1)
    162d:	49 29 c0             	sub    %rax,%r8
    1630:	48 8d 0c 06          	lea    (%rsi,%rax,1),%rcx
    1634:	48 83 f8 38          	cmp    $0x38,%rax
    1638:	0f 87 02 01 00 00    	ja     1740 <sha2_256+0x210>
    163e:	44 89 c0             	mov    %r8d,%eax
    1641:	66 0f ef c0          	pxor   %xmm0,%xmm0
    1645:	41 83 f8 40          	cmp    $0x40,%r8d
    1649:	0f 83 a1 00 00 00    	jae    16f0 <sha2_256+0x1c0>
    164f:	41 f6 c0 20          	test   $0x20,%r8b
    1653:	0f 85 44 01 00 00    	jne    179d <sha2_256+0x26d>
    1659:	41 f6 c0 10          	test   $0x10,%r8b
    165d:	0f 85 8b 01 00 00    	jne    17ee <sha2_256+0x2be>
    1663:	41 f6 c0 08          	test   $0x8,%r8b
    1667:	0f 85 8e 01 00 00    	jne    17fb <sha2_256+0x2cb>
    166d:	41 f6 c0 04          	test   $0x4,%r8b
    1671:	0f 85 99 01 00 00    	jne    1810 <sha2_256+0x2e0>
    1677:	45 85 c0             	test   %r8d,%r8d
    167a:	0f 85 00 01 00 00    	jne    1780 <sha2_256+0x250>
    1680:	48 8b 84 24 c8 00 00 	mov    0xc8(%rsp),%rax
    1687:	00 
    1688:	48 c1 e0 03          	shl    $0x3,%rax
    168c:	74 1f                	je     16ad <sha2_256+0x17d>
    168e:	48 89 ea             	mov    %rbp,%rdx
    1691:	0f 1f 40 00          	nopl   0x0(%rax)
    1695:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
    169c:	00 00 00 00 
    16a0:	88 42 5f             	mov    %al,0x5f(%rdx)
    16a3:	48 83 ea 01          	sub    $0x1,%rdx
    16a7:	48 c1 e8 08          	shr    $0x8,%rax
    16ab:	75 f3                	jne    16a0 <sha2_256+0x170>
    16ad:	48 89 e9             	mov    %rbp,%rcx
    16b0:	e8 4b e9 ff ff       	call   0 <sha2_256_compress>
    16b5:	66 0f 6f 44 24 40    	movdqa 0x40(%rsp),%xmm0
    16bb:	41 0f 11 04 24       	movups %xmm0,(%r12)
    16c0:	66 0f 6f 44 24 50    	movdqa 0x50(%rsp),%xmm0
    16c6:	41 0f 11 44 24 10    	movups %xmm0,0x10(%r12)
    16cc:	0f 28 b4 24 d0 00 00 	movaps 0xd0(%rsp),%xmm6
    16d3:	00 
    16d4:	48 81 c4 e8 00 00 00 	add    $0xe8,%rsp
    16db:	5b                   	pop    %rbx
    16dc:	5e                   	pop    %rsi
    16dd:	5f                   	pop    %rdi
    16de:	5d                   	pop    %rbp
    16df:	41 5c                	pop    %r12
    16e1:	41 5d                	pop    %r13
    16e3:	41 5e                	pop    %r14
    16e5:	41 5f                	pop    %r15
    16e7:	c3                   	ret
    16e8:	0f 1f 84 00 00 00 00 	nopl   0x0(%rax,%rax,1)
    16ef:	00 
    16f0:	44 89 c0             	mov    %r8d,%eax
    16f3:	0f 11 44 01 c0       	movups %xmm0,-0x40(%rcx,%rax,1)
    16f8:	0f 11 44 01 d0       	movups %xmm0,-0x30(%rcx,%rax,1)
    16fd:	0f 11 44 01 e0       	movups %xmm0,-0x20(%rcx,%rax,1)
    1702:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    1707:	41 8d 40 ff          	lea    -0x1(%r8),%eax
    170b:	83 f8 40             	cmp    $0x40,%eax
    170e:	0f 82 6c ff ff ff    	jb     1680 <sha2_256+0x150>
    1714:	83 e0 c0             	and    $0xffffffc0,%eax
    1717:	31 d2                	xor    %edx,%edx
    1719:	41 89 d0             	mov    %edx,%r8d
    171c:	83 c2 40             	add    $0x40,%edx
    171f:	42 0f 11 04 01       	movups %xmm0,(%rcx,%r8,1)
    1724:	42 0f 11 44 01 10    	movups %xmm0,0x10(%rcx,%r8,1)
    172a:	42 0f 11 44 01 20    	movups %xmm0,0x20(%rcx,%r8,1)
    1730:	42 0f 11 44 01 30    	movups %xmm0,0x30(%rcx,%r8,1)
    1736:	39 c2                	cmp    %eax,%edx
    1738:	72 df                	jb     1719 <sha2_256+0x1e9>
    173a:	e9 41 ff ff ff       	jmp    1680 <sha2_256+0x150>
    173f:	90                   	nop
    1740:	31 d2                	xor    %edx,%edx
    1742:	e8 00 00 00 00       	call   1747 <sha2_256+0x217>
			1743: IMAGE_REL_AMD64_REL32	memset
    1747:	48 89 e9             	mov    %rbp,%rcx
    174a:	e8 b1 e8 ff ff       	call   0 <sha2_256_compress>
    174f:	48 89 f1             	mov    %rsi,%rcx
    1752:	41 b8 40 00 00 00    	mov    $0x40,%r8d
    1758:	e9 e1 fe ff ff       	jmp    163e <sha2_256+0x10e>
    175d:	0f 1f 00             	nopl   (%rax)
    1760:	c6 44 24 60 80       	movb   $0x80,0x60(%rsp)
    1765:	48 8d 4c 24 61       	lea    0x61(%rsp),%rcx
    176a:	41 b8 3f 00 00 00    	mov    $0x3f,%r8d
    1770:	48 8d 6c 24 40       	lea    0x40(%rsp),%rbp
    1775:	e9 c4 fe ff ff       	jmp    163e <sha2_256+0x10e>
    177a:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
    1780:	c6 01 00             	movb   $0x0,(%rcx)
    1783:	41 f6 c0 02          	test   $0x2,%r8b
    1787:	0f 84 f3 fe ff ff    	je     1680 <sha2_256+0x150>
    178d:	45 89 c0             	mov    %r8d,%r8d
    1790:	31 c0                	xor    %eax,%eax
    1792:	66 42 89 44 01 fe    	mov    %ax,-0x2(%rcx,%r8,1)
    1798:	e9 e3 fe ff ff       	jmp    1680 <sha2_256+0x150>
    179d:	0f 11 01             	movups %xmm0,(%rcx)
    17a0:	0f 11 41 10          	movups %xmm0,0x10(%rcx)
    17a4:	0f 11 44 01 e0       	movups %xmm0,-0x20(%rcx,%rax,1)
    17a9:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    17ae:	e9 cd fe ff ff       	jmp    1680 <sha2_256+0x150>
    17b3:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
    17b8:	44 89 c1             	mov    %r8d,%ecx
    17bb:	48 8d 74 24 60       	lea    0x60(%rsp),%rsi
    17c0:	83 e1 3f             	and    $0x3f,%ecx
    17c3:	74 14                	je     17d9 <sha2_256+0x2a9>
    17c5:	31 c0                	xor    %eax,%eax
    17c7:	89 c2                	mov    %eax,%edx
    17c9:	83 c0 01             	add    $0x1,%eax
    17cc:	45 0f b6 04 16       	movzbl (%r14,%rdx,1),%r8d
    17d1:	44 88 04 16          	mov    %r8b,(%rsi,%rdx,1)
    17d5:	39 c8                	cmp    %ecx,%eax
    17d7:	72 ee                	jb     17c7 <sha2_256+0x297>
    17d9:	48 03 bc 24 c0 00 00 	add    0xc0(%rsp),%rdi
    17e0:	00 
    17e1:	48 8d 6c 24 40       	lea    0x40(%rsp),%rbp
    17e6:	48 89 fa             	mov    %rdi,%rdx
    17e9:	e9 30 fe ff ff       	jmp    161e <sha2_256+0xee>
    17ee:	0f 11 01             	movups %xmm0,(%rcx)
    17f1:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    17f6:	e9 85 fe ff ff       	jmp    1680 <sha2_256+0x150>
    17fb:	48 c7 01 00 00 00 00 	movq   $0x0,(%rcx)
    1802:	48 c7 44 01 f8 00 00 	movq   $0x0,-0x8(%rcx,%rax,1)
    1809:	00 00 
    180b:	e9 70 fe ff ff       	jmp    1680 <sha2_256+0x150>
    1810:	c7 01 00 00 00 00    	movl   $0x0,(%rcx)
    1816:	c7 44 01 fc 00 00 00 	movl   $0x0,-0x4(%rcx,%rax,1)
    181d:	00 
    181e:	e9 5d fe ff ff       	jmp    1680 <sha2_256+0x150>
    1823:	66 90                	xchg   %ax,%ax
    1825:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
    182c:	00 00 00 00 

0000000000001830 <sha2_224>:
    1830:	41 57                	push   %r15
    1832:	41 56                	push   %r14
    1834:	41 55                	push   %r13
    1836:	41 54                	push   %r12
    1838:	55                   	push   %rbp
    1839:	57                   	push   %rdi
    183a:	56                   	push   %rsi
    183b:	53                   	push   %rbx
    183c:	48 81 ec e8 00 00 00 	sub    $0xe8,%rsp
    1843:	0f 29 b4 24 d0 00 00 	movaps %xmm6,0xd0(%rsp)
    184a:	00 
    184b:	66 0f 6f 05 30 01 00 	movdqa 0x130(%rip),%xmm0        # 1983 <sha2_224+0x153>
    1852:	00 
			184f: IMAGE_REL_AMD64_REL32	.rdata
    1853:	66 0f 6f 0d 20 01 00 	movdqa 0x120(%rip),%xmm1        # 197b <sha2_224+0x14b>
    185a:	00 
			1857: IMAGE_REL_AMD64_REL32	.rdata
    185b:	0f 29 44 24 30       	movaps %xmm0,0x30(%rsp)
    1860:	49 89 cc             	mov    %rcx,%r12
    1863:	49 89 d6             	mov    %rdx,%r14
    1866:	4c 89 c7             	mov    %r8,%rdi
    1869:	0f 29 44 24 50       	movaps %xmm0,0x50(%rsp)
    186e:	66 0f ef c0          	pxor   %xmm0,%xmm0
    1872:	0f 29 4c 24 20       	movaps %xmm1,0x20(%rsp)
    1877:	0f 29 4c 24 40       	movaps %xmm1,0x40(%rsp)
    187c:	0f 29 84 24 c0 00 00 	movaps %xmm0,0xc0(%rsp)
    1883:	00 
    1884:	4d 85 c0             	test   %r8,%r8
    1887:	0f 84 d3 01 00 00    	je     1a60 <sha2_224+0x230>
    188d:	4c 89 84 24 c8 00 00 	mov    %r8,0xc8(%rsp)
    1894:	00 
    1895:	49 83 f8 3f          	cmp    $0x3f,%r8
    1899:	0f 86 19 02 00 00    	jbe    1ab8 <sha2_224+0x288>
    189f:	4d 89 c5             	mov    %r8,%r13
    18a2:	48 8d 74 24 60       	lea    0x60(%rsp),%rsi
    18a7:	48 8d 6c 24 40       	lea    0x40(%rsp),%rbp
    18ac:	48 89 d3             	mov    %rdx,%rbx
    18af:	49 c1 ed 06          	shr    $0x6,%r13
    18b3:	4d 8d 7d ff          	lea    -0x1(%r13),%r15
    18b7:	49 c1 e5 06          	shl    $0x6,%r13
    18bb:	49 01 d5             	add    %rdx,%r13
    18be:	66 90                	xchg   %ax,%ax
    18c0:	f3 0f 6f 03          	movdqu (%rbx),%xmm0
    18c4:	48 89 e9             	mov    %rbp,%rcx
    18c7:	48 83 c3 40          	add    $0x40,%rbx
    18cb:	0f 29 06             	movaps %xmm0,(%rsi)
    18ce:	f3 0f 6f 43 d0       	movdqu -0x30(%rbx),%xmm0
    18d3:	0f 29 46 10          	movaps %xmm0,0x10(%rsi)
    18d7:	f3 0f 6f 43 e0       	movdqu -0x20(%rbx),%xmm0
    18dc:	0f 29 46 20          	movaps %xmm0,0x20(%rsi)
    18e0:	f3 0f 6f 43 f0       	movdqu -0x10(%rbx),%xmm0
    18e5:	0f 29 46 30          	movaps %xmm0,0x30(%rsi)
    18e9:	e8 12 e7 ff ff       	call   0 <sha2_256_compress>
    18ee:	4c 39 eb             	cmp    %r13,%rbx
    18f1:	75 cd                	jne    18c0 <sha2_224+0x90>
    18f3:	4c 89 f8             	mov    %r15,%rax
    18f6:	48 89 fa             	mov    %rdi,%rdx
    18f9:	48 c1 e0 06          	shl    $0x6,%rax
    18fd:	83 e2 3f             	and    $0x3f,%edx
    1900:	4d 8d 44 06 40       	lea    0x40(%r14,%rax,1),%r8
    1905:	83 e7 3f             	and    $0x3f,%edi
    1908:	74 14                	je     191e <sha2_224+0xee>
    190a:	31 c0                	xor    %eax,%eax
    190c:	89 c1                	mov    %eax,%ecx
    190e:	83 c0 01             	add    $0x1,%eax
    1911:	45 0f b6 0c 08       	movzbl (%r8,%rcx,1),%r9d
    1916:	44 88 0c 0e          	mov    %r9b,(%rsi,%rcx,1)
    191a:	39 f8                	cmp    %edi,%eax
    191c:	72 ee                	jb     190c <sha2_224+0xdc>
    191e:	48 8d 42 01          	lea    0x1(%rdx),%rax
    1922:	41 b8 40 00 00 00    	mov    $0x40,%r8d
    1928:	c6 44 14 60 80       	movb   $0x80,0x60(%rsp,%rdx,1)
    192d:	49 29 c0             	sub    %rax,%r8
    1930:	48 8d 0c 06          	lea    (%rsi,%rax,1),%rcx
    1934:	48 83 f8 38          	cmp    $0x38,%rax
    1938:	0f 87 02 01 00 00    	ja     1a40 <sha2_224+0x210>
    193e:	44 89 c0             	mov    %r8d,%eax
    1941:	66 0f ef c0          	pxor   %xmm0,%xmm0
    1945:	41 83 f8 40          	cmp    $0x40,%r8d
    1949:	0f 83 a1 00 00 00    	jae    19f0 <sha2_224+0x1c0>
    194f:	41 f6 c0 20          	test   $0x20,%r8b
    1953:	0f 85 44 01 00 00    	jne    1a9d <sha2_224+0x26d>
    1959:	41 f6 c0 10          	test   $0x10,%r8b
    195d:	0f 85 8b 01 00 00    	jne    1aee <sha2_224+0x2be>
    1963:	41 f6 c0 08          	test   $0x8,%r8b
    1967:	0f 85 8e 01 00 00    	jne    1afb <sha2_224+0x2cb>
    196d:	41 f6 c0 04          	test   $0x4,%r8b
    1971:	0f 85 99 01 00 00    	jne    1b10 <sha2_224+0x2e0>
    1977:	45 85 c0             	test   %r8d,%r8d
    197a:	0f 85 00 01 00 00    	jne    1a80 <sha2_224+0x250>
    1980:	48 8b 84 24 c8 00 00 	mov    0xc8(%rsp),%rax
    1987:	00 
    1988:	48 c1 e0 03          	shl    $0x3,%rax
    198c:	74 1f                	je     19ad <sha2_224+0x17d>
    198e:	48 89 ea             	mov    %rbp,%rdx
    1991:	0f 1f 40 00          	nopl   0x0(%rax)
    1995:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
    199c:	00 00 00 00 
    19a0:	88 42 5f             	mov    %al,0x5f(%rdx)
    19a3:	48 83 ea 01          	sub    $0x1,%rdx
    19a7:	48 c1 e8 08          	shr    $0x8,%rax
    19ab:	75 f3                	jne    19a0 <sha2_224+0x170>
    19ad:	48 89 e9             	mov    %rbp,%rcx
    19b0:	e8 4b e6 ff ff       	call   0 <sha2_256_compress>
    19b5:	66 0f 6f 44 24 40    	movdqa 0x40(%rsp),%xmm0
    19bb:	41 0f 11 04 24       	movups %xmm0,(%r12)
    19c0:	f3 0f 6f 44 24 4c    	movdqu 0x4c(%rsp),%xmm0
    19c6:	41 0f 11 44 24 0c    	movups %xmm0,0xc(%r12)
    19cc:	0f 28 b4 24 d0 00 00 	movaps 0xd0(%rsp),%xmm6
    19d3:	00 
    19d4:	48 81 c4 e8 00 00 00 	add    $0xe8,%rsp
    19db:	5b                   	pop    %rbx
    19dc:	5e                   	pop    %rsi
    19dd:	5f                   	pop    %rdi
    19de:	5d                   	pop    %rbp
    19df:	41 5c                	pop    %r12
    19e1:	41 5d                	pop    %r13
    19e3:	41 5e                	pop    %r14
    19e5:	41 5f                	pop    %r15
    19e7:	c3                   	ret
    19e8:	0f 1f 84 00 00 00 00 	nopl   0x0(%rax,%rax,1)
    19ef:	00 
    19f0:	44 89 c0             	mov    %r8d,%eax
    19f3:	0f 11 44 01 c0       	movups %xmm0,-0x40(%rcx,%rax,1)
    19f8:	0f 11 44 01 d0       	movups %xmm0,-0x30(%rcx,%rax,1)
    19fd:	0f 11 44 01 e0       	movups %xmm0,-0x20(%rcx,%rax,1)
    1a02:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    1a07:	41 8d 40 ff          	lea    -0x1(%r8),%eax
    1a0b:	83 f8 40             	cmp    $0x40,%eax
    1a0e:	0f 82 6c ff ff ff    	jb     1980 <sha2_224+0x150>
    1a14:	83 e0 c0             	and    $0xffffffc0,%eax
    1a17:	31 d2                	xor    %edx,%edx
    1a19:	41 89 d0             	mov    %edx,%r8d
    1a1c:	83 c2 40             	add    $0x40,%edx
    1a1f:	42 0f 11 04 01       	movups %xmm0,(%rcx,%r8,1)
    1a24:	42 0f 11 44 01 10    	movups %xmm0,0x10(%rcx,%r8,1)
    1a2a:	42 0f 11 44 01 20    	movups %xmm0,0x20(%rcx,%r8,1)
    1a30:	42 0f 11 44 01 30    	movups %xmm0,0x30(%rcx,%r8,1)
    1a36:	39 c2                	cmp    %eax,%edx
    1a38:	72 df                	jb     1a19 <sha2_224+0x1e9>
    1a3a:	e9 41 ff ff ff       	jmp    1980 <sha2_224+0x150>
    1a3f:	90                   	nop
    1a40:	31 d2                	xor    %edx,%edx
    1a42:	e8 00 00 00 00       	call   1a47 <sha2_224+0x217>
			1a43: IMAGE_REL_AMD64_REL32	memset
    1a47:	48 89 e9             	mov    %rbp,%rcx
    1a4a:	e8 b1 e5 ff ff       	call   0 <sha2_256_compress>
    1a4f:	48 89 f1             	mov    %rsi,%rcx
    1a52:	41 b8 40 00 00 00    	mov    $0x40,%r8d
    1a58:	e9 e1 fe ff ff       	jmp    193e <sha2_224+0x10e>
    1a5d:	0f 1f 00             	nopl   (%rax)
    1a60:	c6 44 24 60 80       	movb   $0x80,0x60(%rsp)
    1a65:	48 8d 4c 24 61       	lea    0x61(%rsp),%rcx
    1a6a:	41 b8 3f 00 00 00    	mov    $0x3f,%r8d
    1a70:	48 8d 6c 24 40       	lea    0x40(%rsp),%rbp
    1a75:	e9 c4 fe ff ff       	jmp    193e <sha2_224+0x10e>
    1a7a:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
    1a80:	c6 01 00             	movb   $0x0,(%rcx)
    1a83:	41 f6 c0 02          	test   $0x2,%r8b
    1a87:	0f 84 f3 fe ff ff    	je     1980 <sha2_224+0x150>
    1a8d:	45 89 c0             	mov    %r8d,%r8d
    1a90:	31 c0                	xor    %eax,%eax
    1a92:	66 42 89 44 01 fe    	mov    %ax,-0x2(%rcx,%r8,1)
    1a98:	e9 e3 fe ff ff       	jmp    1980 <sha2_224+0x150>
    1a9d:	0f 11 01             	movups %xmm0,(%rcx)
    1aa0:	0f 11 41 10          	movups %xmm0,0x10(%rcx)
    1aa4:	0f 11 44 01 e0       	movups %xmm0,-0x20(%rcx,%rax,1)
    1aa9:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    1aae:	e9 cd fe ff ff       	jmp    1980 <sha2_224+0x150>
    1ab3:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
    1ab8:	44 89 c1             	mov    %r8d,%ecx
    1abb:	48 8d 74 24 60       	lea    0x60(%rsp),%rsi
    1ac0:	83 e1 3f             	and    $0x3f,%ecx
    1ac3:	74 14                	je     1ad9 <sha2_224+0x2a9>
    1ac5:	31 c0                	xor    %eax,%eax
    1ac7:	89 c2                	mov    %eax,%edx
    1ac9:	83 c0 01             	add    $0x1,%eax
    1acc:	45 0f b6 04 16       	movzbl (%r14,%rdx,1),%r8d
    1ad1:	44 88 04 16          	mov    %r8b,(%rsi,%rdx,1)
    1ad5:	39 c8                	cmp    %ecx,%eax
    1ad7:	72 ee                	jb     1ac7 <sha2_224+0x297>
    1ad9:	48 03 bc 24 c0 00 00 	add    0xc0(%rsp),%rdi
    1ae0:	00 
    1ae1:	48 8d 6c 24 40       	lea    0x40(%rsp),%rbp
    1ae6:	48 89 fa             	mov    %rdi,%rdx
    1ae9:	e9 30 fe ff ff       	jmp    191e <sha2_224+0xee>
    1aee:	0f 11 01             	movups %xmm0,(%rcx)
    1af1:	0f 11 44 01 f0       	movups %xmm0,-0x10(%rcx,%rax,1)
    1af6:	e9 85 fe ff ff       	jmp    1980 <sha2_224+0x150>
    1afb:	48 c7 01 00 00 00 00 	movq   $0x0,(%rcx)
    1b02:	48 c7 44 01 f8 00 00 	movq   $0x0,-0x8(%rcx,%rax,1)
    1b09:	00 00 
    1b0b:	e9 70 fe ff ff       	jmp    1980 <sha2_224+0x150>
    1b10:	c7 01 00 00 00 00    	movl   $0x0,(%rcx)
    1b16:	c7 44 01 fc 00 00 00 	movl   $0x0,-0x4(%rcx,%rax,1)
    1b1d:	00 
    1b1e:	e9 5d fe ff ff       	jmp    1980 <sha2_224+0x150>
    1b23:	90                   	nop
    1b24:	90                   	nop
    1b25:	90                   	nop
    1b26:	90                   	nop
    1b27:	90                   	nop
    1b28:	90                   	nop
    1b29:	90                   	nop
    1b2a:	90                   	nop
    1b2b:	90                   	nop
    1b2c:	90                   	nop
    1b2d:	90                   	nop
    1b2e:	90                   	nop
    1b2f:	90                   	nop
