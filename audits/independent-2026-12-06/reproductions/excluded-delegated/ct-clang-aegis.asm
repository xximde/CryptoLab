
H:\code\Projects\CryptoLab\audits\independent-2026-12-06\reproductions\ct-clang-aegis.obj:     file format pe-x86-64


Disassembly of section .text:

0000000000000000 <cf_aegis_upstream_verify_16>:
   0:	48 83 ec 18          	sub    $0x18,%rsp
   4:	48 89 4c 24 10       	mov    %rcx,0x10(%rsp)
   9:	48 89 54 24 08       	mov    %rdx,0x8(%rsp)
   e:	66 c7 44 24 04 00 00 	movw   $0x0,0x4(%rsp)
  15:	66 c7 44 24 06 00 00 	movw   $0x0,0x6(%rsp)
  1c:	31 c0                	xor    %eax,%eax
  1e:	66 90                	xchg   %ax,%ax
  20:	48 8b 4c 24 10       	mov    0x10(%rsp),%rcx
  25:	0f b6 0c 01          	movzbl (%rcx,%rax,1),%ecx
  29:	48 8b 54 24 08       	mov    0x8(%rsp),%rdx
  2e:	0f b6 14 02          	movzbl (%rdx,%rax,1),%edx
  32:	30 ca                	xor    %cl,%dl
  34:	0f b6 ca             	movzbl %dl,%ecx
  37:	66 09 4c 24 04       	or     %cx,0x4(%rsp)
  3c:	48 8b 4c 24 10       	mov    0x10(%rsp),%rcx
  41:	0f b6 4c 01 01       	movzbl 0x1(%rcx,%rax,1),%ecx
  46:	48 8b 54 24 08       	mov    0x8(%rsp),%rdx
  4b:	0f b6 54 02 01       	movzbl 0x1(%rdx,%rax,1),%edx
  50:	30 ca                	xor    %cl,%dl
  52:	0f b6 ca             	movzbl %dl,%ecx
  55:	66 09 4c 24 04       	or     %cx,0x4(%rsp)
  5a:	48 83 c0 02          	add    $0x2,%rax
  5e:	48 83 f8 10          	cmp    $0x10,%rax
  62:	75 bc                	jne    20 <cf_aegis_upstream_verify_16+0x20>
  64:	0f b7 44 24 04       	movzwl 0x4(%rsp),%eax
  69:	66 89 44 24 04       	mov    %ax,0x4(%rsp)
  6e:	66 ff 4c 24 04       	decw   0x4(%rsp)
  73:	0f b7 44 24 04       	movzwl 0x4(%rsp),%eax
  78:	0f b7 c0             	movzwl %ax,%eax
  7b:	0f b7 4c 24 06       	movzwl 0x6(%rsp),%ecx
  80:	0f b7 c9             	movzwl %cx,%ecx
  83:	c1 e8 0f             	shr    $0xf,%eax
  86:	c1 e9 02             	shr    $0x2,%ecx
  89:	31 c1                	xor    %eax,%ecx
  8b:	66 89 4c 24 04       	mov    %cx,0x4(%rsp)
  90:	0f b7 44 24 04       	movzwl 0x4(%rsp),%eax
  95:	0f b7 c0             	movzwl %ax,%eax
  98:	ff c8                	dec    %eax
  9a:	48 83 c4 18          	add    $0x18,%rsp
  9e:	c3                   	ret
  9f:	90                   	nop

00000000000000a0 <cf_aegis_upstream_verify_32>:
  a0:	48 83 ec 18          	sub    $0x18,%rsp
  a4:	48 89 4c 24 10       	mov    %rcx,0x10(%rsp)
  a9:	48 89 54 24 08       	mov    %rdx,0x8(%rsp)
  ae:	66 c7 44 24 04 00 00 	movw   $0x0,0x4(%rsp)
  b5:	66 c7 44 24 06 00 00 	movw   $0x0,0x6(%rsp)
  bc:	31 c0                	xor    %eax,%eax
  be:	66 90                	xchg   %ax,%ax
  c0:	48 8b 4c 24 10       	mov    0x10(%rsp),%rcx
  c5:	0f b6 0c 01          	movzbl (%rcx,%rax,1),%ecx
  c9:	48 8b 54 24 08       	mov    0x8(%rsp),%rdx
  ce:	0f b6 14 02          	movzbl (%rdx,%rax,1),%edx
  d2:	30 ca                	xor    %cl,%dl
  d4:	0f b6 ca             	movzbl %dl,%ecx
  d7:	66 09 4c 24 04       	or     %cx,0x4(%rsp)
  dc:	48 8b 4c 24 10       	mov    0x10(%rsp),%rcx
  e1:	0f b6 4c 01 01       	movzbl 0x1(%rcx,%rax,1),%ecx
  e6:	48 8b 54 24 08       	mov    0x8(%rsp),%rdx
  eb:	0f b6 54 02 01       	movzbl 0x1(%rdx,%rax,1),%edx
  f0:	30 ca                	xor    %cl,%dl
  f2:	0f b6 ca             	movzbl %dl,%ecx
  f5:	66 09 4c 24 04       	or     %cx,0x4(%rsp)
  fa:	48 83 c0 02          	add    $0x2,%rax
  fe:	48 83 f8 20          	cmp    $0x20,%rax
 102:	75 bc                	jne    c0 <cf_aegis_upstream_verify_32+0x20>
 104:	0f b7 44 24 04       	movzwl 0x4(%rsp),%eax
 109:	66 89 44 24 04       	mov    %ax,0x4(%rsp)
 10e:	66 ff 4c 24 04       	decw   0x4(%rsp)
 113:	0f b7 44 24 04       	movzwl 0x4(%rsp),%eax
 118:	0f b7 c0             	movzwl %ax,%eax
 11b:	0f b7 4c 24 06       	movzwl 0x6(%rsp),%ecx
 120:	0f b7 c9             	movzwl %cx,%ecx
 123:	c1 e8 0f             	shr    $0xf,%eax
 126:	c1 e9 02             	shr    $0x2,%ecx
 129:	31 c1                	xor    %eax,%ecx
 12b:	66 89 4c 24 04       	mov    %cx,0x4(%rsp)
 130:	0f b7 44 24 04       	movzwl 0x4(%rsp),%eax
 135:	0f b7 c0             	movzwl %ax,%eax
 138:	ff c8                	dec    %eax
 13a:	48 83 c4 18          	add    $0x18,%rsp
 13e:	c3                   	ret
