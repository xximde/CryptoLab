
H:\code\Projects\CryptoLab\audits\independent-2026-12-06\reproductions\ct-gcc-aegis.obj:     file format pe-x86-64


Disassembly of section .text:

0000000000000000 <cf_aegis_upstream_verify_16>:
   0:	48 83 ec 28          	sub    $0x28,%rsp
   4:	31 c0                	xor    %eax,%eax
   6:	48 89 4c 24 10       	mov    %rcx,0x10(%rsp)
   b:	48 89 54 24 18       	mov    %rdx,0x18(%rsp)
  10:	31 d2                	xor    %edx,%edx
  12:	66 89 44 24 0c       	mov    %ax,0xc(%rsp)
  17:	66 89 54 24 0e       	mov    %dx,0xe(%rsp)
  1c:	31 d2                	xor    %edx,%edx
  1e:	90                   	nop
  1f:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
  26:	00 00 00 00 
  2a:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
  31:	00 00 00 00 
  35:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
  3c:	00 00 00 00 
  40:	48 8b 44 24 10       	mov    0x10(%rsp),%rax
  45:	48 01 d0             	add    %rdx,%rax
  48:	0f b6 00             	movzbl (%rax),%eax
  4b:	48 8b 4c 24 18       	mov    0x18(%rsp),%rcx
  50:	48 01 d1             	add    %rdx,%rcx
  53:	48 83 c2 01          	add    $0x1,%rdx
  57:	0f b6 09             	movzbl (%rcx),%ecx
  5a:	31 c8                	xor    %ecx,%eax
  5c:	0f b6 c0             	movzbl %al,%eax
  5f:	66 09 44 24 0c       	or     %ax,0xc(%rsp)
  64:	48 83 fa 10          	cmp    $0x10,%rdx
  68:	75 d6                	jne    40 <cf_aegis_upstream_verify_16+0x40>
  6a:	0f b7 44 24 0c       	movzwl 0xc(%rsp),%eax
  6f:	66 89 44 24 0c       	mov    %ax,0xc(%rsp)
  74:	66 83 6c 24 0c 01    	subw   $0x1,0xc(%rsp)
  7a:	0f b7 44 24 0c       	movzwl 0xc(%rsp),%eax
  7f:	66 c1 e8 0d          	shr    $0xd,%ax
  83:	66 33 44 24 0e       	xor    0xe(%rsp),%ax
  88:	66 c1 e8 02          	shr    $0x2,%ax
  8c:	66 89 44 24 0c       	mov    %ax,0xc(%rsp)
  91:	0f b7 44 24 0c       	movzwl 0xc(%rsp),%eax
  96:	83 e8 01             	sub    $0x1,%eax
  99:	48 83 c4 28          	add    $0x28,%rsp
  9d:	c3                   	ret
  9e:	66 90                	xchg   %ax,%ax

00000000000000a0 <cf_aegis_upstream_verify_32>:
  a0:	48 83 ec 28          	sub    $0x28,%rsp
  a4:	31 c0                	xor    %eax,%eax
  a6:	48 89 4c 24 10       	mov    %rcx,0x10(%rsp)
  ab:	48 89 54 24 18       	mov    %rdx,0x18(%rsp)
  b0:	31 d2                	xor    %edx,%edx
  b2:	66 89 44 24 0c       	mov    %ax,0xc(%rsp)
  b7:	66 89 54 24 0e       	mov    %dx,0xe(%rsp)
  bc:	31 d2                	xor    %edx,%edx
  be:	66 90                	xchg   %ax,%ax
  c0:	48 8b 44 24 10       	mov    0x10(%rsp),%rax
  c5:	48 01 d0             	add    %rdx,%rax
  c8:	0f b6 00             	movzbl (%rax),%eax
  cb:	48 8b 4c 24 18       	mov    0x18(%rsp),%rcx
  d0:	48 01 d1             	add    %rdx,%rcx
  d3:	48 83 c2 01          	add    $0x1,%rdx
  d7:	0f b6 09             	movzbl (%rcx),%ecx
  da:	31 c8                	xor    %ecx,%eax
  dc:	0f b6 c0             	movzbl %al,%eax
  df:	66 09 44 24 0c       	or     %ax,0xc(%rsp)
  e4:	48 83 fa 20          	cmp    $0x20,%rdx
  e8:	75 d6                	jne    c0 <cf_aegis_upstream_verify_32+0x20>
  ea:	0f b7 44 24 0c       	movzwl 0xc(%rsp),%eax
  ef:	66 89 44 24 0c       	mov    %ax,0xc(%rsp)
  f4:	66 83 6c 24 0c 01    	subw   $0x1,0xc(%rsp)
  fa:	0f b7 44 24 0c       	movzwl 0xc(%rsp),%eax
  ff:	66 c1 e8 0d          	shr    $0xd,%ax
 103:	66 33 44 24 0e       	xor    0xe(%rsp),%ax
 108:	66 c1 e8 02          	shr    $0x2,%ax
 10c:	66 89 44 24 0c       	mov    %ax,0xc(%rsp)
 111:	0f b7 44 24 0c       	movzwl 0xc(%rsp),%eax
 116:	83 e8 01             	sub    $0x1,%eax
 119:	48 83 c4 28          	add    $0x28,%rsp
 11d:	c3                   	ret
 11e:	90                   	nop
 11f:	90                   	nop
 120:	90                   	nop
 121:	90                   	nop
 122:	90                   	nop
 123:	90                   	nop
 124:	90                   	nop
 125:	90                   	nop
 126:	90                   	nop
 127:	90                   	nop
 128:	90                   	nop
 129:	90                   	nop
 12a:	90                   	nop
 12b:	90                   	nop
 12c:	90                   	nop
 12d:	90                   	nop
 12e:	90                   	nop
 12f:	90                   	nop
 130:	90                   	nop
 131:	90                   	nop
 132:	90                   	nop
 133:	90                   	nop
 134:	90                   	nop
 135:	90                   	nop
 136:	90                   	nop
 137:	90                   	nop
 138:	90                   	nop
 139:	90                   	nop
 13a:	90                   	nop
 13b:	90                   	nop
 13c:	90                   	nop
 13d:	90                   	nop
 13e:	90                   	nop
 13f:	90                   	nop
