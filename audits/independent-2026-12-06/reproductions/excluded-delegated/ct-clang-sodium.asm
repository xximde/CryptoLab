
H:\code\Projects\CryptoLab\audits\independent-2026-12-06\reproductions\ct-clang-sodium.obj:     file format pe-x86-64


Disassembly of section .text:

0000000000000000 <cf_libsodium_upstream_crypto_verify_16_bytes>:
   0:	b8 10 00 00 00       	mov    $0x10,%eax
   5:	c3                   	ret
   6:	66 2e 0f 1f 84 00 00 	cs nopw 0x0(%rax,%rax,1)
   d:	00 00 00 

0000000000000010 <cf_libsodium_upstream_crypto_verify_32_bytes>:
  10:	b8 20 00 00 00       	mov    $0x20,%eax
  15:	c3                   	ret
  16:	66 2e 0f 1f 84 00 00 	cs nopw 0x0(%rax,%rax,1)
  1d:	00 00 00 

0000000000000020 <cf_libsodium_upstream_crypto_verify_64_bytes>:
  20:	b8 40 00 00 00       	mov    $0x40,%eax
  25:	c3                   	ret
  26:	66 2e 0f 1f 84 00 00 	cs nopw 0x0(%rax,%rax,1)
  2d:	00 00 00 

0000000000000030 <cf_libsodium_upstream_crypto_verify_16>:
  30:	48 83 ec 18          	sub    $0x18,%rsp
  34:	48 89 4c 24 10       	mov    %rcx,0x10(%rsp)
  39:	48 89 54 24 08       	mov    %rdx,0x8(%rsp)
  3e:	66 c7 44 24 04 00 00 	movw   $0x0,0x4(%rsp)
  45:	66 c7 44 24 06 00 00 	movw   $0x0,0x6(%rsp)
  4c:	31 c0                	xor    %eax,%eax
  4e:	66 90                	xchg   %ax,%ax
  50:	48 8b 4c 24 10       	mov    0x10(%rsp),%rcx
  55:	0f b6 0c 01          	movzbl (%rcx,%rax,1),%ecx
  59:	48 8b 54 24 08       	mov    0x8(%rsp),%rdx
  5e:	0f b6 14 02          	movzbl (%rdx,%rax,1),%edx
  62:	30 ca                	xor    %cl,%dl
  64:	0f b6 ca             	movzbl %dl,%ecx
  67:	66 09 4c 24 04       	or     %cx,0x4(%rsp)
  6c:	48 8b 4c 24 10       	mov    0x10(%rsp),%rcx
  71:	0f b6 4c 01 01       	movzbl 0x1(%rcx,%rax,1),%ecx
  76:	48 8b 54 24 08       	mov    0x8(%rsp),%rdx
  7b:	0f b6 54 02 01       	movzbl 0x1(%rdx,%rax,1),%edx
  80:	30 ca                	xor    %cl,%dl
  82:	0f b6 ca             	movzbl %dl,%ecx
  85:	66 09 4c 24 04       	or     %cx,0x4(%rsp)
  8a:	48 83 c0 02          	add    $0x2,%rax
  8e:	48 83 f8 10          	cmp    $0x10,%rax
  92:	75 bc                	jne    50 <cf_libsodium_upstream_crypto_verify_16+0x20>
  94:	66 ff 4c 24 04       	decw   0x4(%rsp)
  99:	0f b7 44 24 04       	movzwl 0x4(%rsp),%eax
  9e:	0f b7 c0             	movzwl %ax,%eax
  a1:	0f b7 4c 24 06       	movzwl 0x6(%rsp),%ecx
  a6:	0f b7 c9             	movzwl %cx,%ecx
  a9:	c1 e8 0f             	shr    $0xf,%eax
  ac:	c1 e9 02             	shr    $0x2,%ecx
  af:	31 c1                	xor    %eax,%ecx
  b1:	66 89 4c 24 04       	mov    %cx,0x4(%rsp)
  b6:	0f b7 44 24 04       	movzwl 0x4(%rsp),%eax
  bb:	0f b7 c0             	movzwl %ax,%eax
  be:	ff c8                	dec    %eax
  c0:	48 83 c4 18          	add    $0x18,%rsp
  c4:	c3                   	ret
  c5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
  cc:	00 00 00 00 

00000000000000d0 <cf_libsodium_upstream_crypto_verify_32>:
  d0:	48 83 ec 18          	sub    $0x18,%rsp
  d4:	48 89 4c 24 10       	mov    %rcx,0x10(%rsp)
  d9:	48 89 54 24 08       	mov    %rdx,0x8(%rsp)
  de:	66 c7 44 24 04 00 00 	movw   $0x0,0x4(%rsp)
  e5:	66 c7 44 24 06 00 00 	movw   $0x0,0x6(%rsp)
  ec:	31 c0                	xor    %eax,%eax
  ee:	66 90                	xchg   %ax,%ax
  f0:	48 8b 4c 24 10       	mov    0x10(%rsp),%rcx
  f5:	0f b6 0c 01          	movzbl (%rcx,%rax,1),%ecx
  f9:	48 8b 54 24 08       	mov    0x8(%rsp),%rdx
  fe:	0f b6 14 02          	movzbl (%rdx,%rax,1),%edx
 102:	30 ca                	xor    %cl,%dl
 104:	0f b6 ca             	movzbl %dl,%ecx
 107:	66 09 4c 24 04       	or     %cx,0x4(%rsp)
 10c:	48 8b 4c 24 10       	mov    0x10(%rsp),%rcx
 111:	0f b6 4c 01 01       	movzbl 0x1(%rcx,%rax,1),%ecx
 116:	48 8b 54 24 08       	mov    0x8(%rsp),%rdx
 11b:	0f b6 54 02 01       	movzbl 0x1(%rdx,%rax,1),%edx
 120:	30 ca                	xor    %cl,%dl
 122:	0f b6 ca             	movzbl %dl,%ecx
 125:	66 09 4c 24 04       	or     %cx,0x4(%rsp)
 12a:	48 83 c0 02          	add    $0x2,%rax
 12e:	48 83 f8 20          	cmp    $0x20,%rax
 132:	75 bc                	jne    f0 <cf_libsodium_upstream_crypto_verify_32+0x20>
 134:	66 ff 4c 24 04       	decw   0x4(%rsp)
 139:	0f b7 44 24 04       	movzwl 0x4(%rsp),%eax
 13e:	0f b7 c0             	movzwl %ax,%eax
 141:	0f b7 4c 24 06       	movzwl 0x6(%rsp),%ecx
 146:	0f b7 c9             	movzwl %cx,%ecx
 149:	c1 e8 0f             	shr    $0xf,%eax
 14c:	c1 e9 02             	shr    $0x2,%ecx
 14f:	31 c1                	xor    %eax,%ecx
 151:	66 89 4c 24 04       	mov    %cx,0x4(%rsp)
 156:	0f b7 44 24 04       	movzwl 0x4(%rsp),%eax
 15b:	0f b7 c0             	movzwl %ax,%eax
 15e:	ff c8                	dec    %eax
 160:	48 83 c4 18          	add    $0x18,%rsp
 164:	c3                   	ret
 165:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
 16c:	00 00 00 00 

0000000000000170 <cf_libsodium_upstream_crypto_verify_64>:
 170:	48 83 ec 18          	sub    $0x18,%rsp
 174:	48 89 4c 24 10       	mov    %rcx,0x10(%rsp)
 179:	48 89 54 24 08       	mov    %rdx,0x8(%rsp)
 17e:	66 c7 44 24 04 00 00 	movw   $0x0,0x4(%rsp)
 185:	66 c7 44 24 06 00 00 	movw   $0x0,0x6(%rsp)
 18c:	31 c0                	xor    %eax,%eax
 18e:	66 90                	xchg   %ax,%ax
 190:	48 8b 4c 24 10       	mov    0x10(%rsp),%rcx
 195:	0f b6 0c 01          	movzbl (%rcx,%rax,1),%ecx
 199:	48 8b 54 24 08       	mov    0x8(%rsp),%rdx
 19e:	0f b6 14 02          	movzbl (%rdx,%rax,1),%edx
 1a2:	30 ca                	xor    %cl,%dl
 1a4:	0f b6 ca             	movzbl %dl,%ecx
 1a7:	66 09 4c 24 04       	or     %cx,0x4(%rsp)
 1ac:	48 8b 4c 24 10       	mov    0x10(%rsp),%rcx
 1b1:	0f b6 4c 01 01       	movzbl 0x1(%rcx,%rax,1),%ecx
 1b6:	48 8b 54 24 08       	mov    0x8(%rsp),%rdx
 1bb:	0f b6 54 02 01       	movzbl 0x1(%rdx,%rax,1),%edx
 1c0:	30 ca                	xor    %cl,%dl
 1c2:	0f b6 ca             	movzbl %dl,%ecx
 1c5:	66 09 4c 24 04       	or     %cx,0x4(%rsp)
 1ca:	48 83 c0 02          	add    $0x2,%rax
 1ce:	48 83 f8 40          	cmp    $0x40,%rax
 1d2:	75 bc                	jne    190 <cf_libsodium_upstream_crypto_verify_64+0x20>
 1d4:	66 ff 4c 24 04       	decw   0x4(%rsp)
 1d9:	0f b7 44 24 04       	movzwl 0x4(%rsp),%eax
 1de:	0f b7 c0             	movzwl %ax,%eax
 1e1:	0f b7 4c 24 06       	movzwl 0x6(%rsp),%ecx
 1e6:	0f b7 c9             	movzwl %cx,%ecx
 1e9:	c1 e8 0f             	shr    $0xf,%eax
 1ec:	c1 e9 02             	shr    $0x2,%ecx
 1ef:	31 c1                	xor    %eax,%ecx
 1f1:	66 89 4c 24 04       	mov    %cx,0x4(%rsp)
 1f6:	0f b7 44 24 04       	movzwl 0x4(%rsp),%eax
 1fb:	0f b7 c0             	movzwl %ax,%eax
 1fe:	ff c8                	dec    %eax
 200:	48 83 c4 18          	add    $0x18,%rsp
 204:	c3                   	ret
