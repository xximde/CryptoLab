
H:\code\Projects\CryptoLab\audits\independent-2026-12-06\reproductions\ct-gcc-sodium.obj:     file format pe-x86-64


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
  30:	48 83 ec 28          	sub    $0x28,%rsp
  34:	31 c0                	xor    %eax,%eax
  36:	48 89 4c 24 10       	mov    %rcx,0x10(%rsp)
  3b:	48 89 54 24 18       	mov    %rdx,0x18(%rsp)
  40:	31 d2                	xor    %edx,%edx
  42:	66 89 44 24 0c       	mov    %ax,0xc(%rsp)
  47:	66 89 54 24 0e       	mov    %dx,0xe(%rsp)
  4c:	31 d2                	xor    %edx,%edx
  4e:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
  54:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
  5b:	00 00 00 00 
  5f:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
  66:	00 00 00 00 
  6a:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
  71:	00 00 00 00 
  75:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
  7c:	00 00 00 00 
  80:	48 8b 44 24 10       	mov    0x10(%rsp),%rax
  85:	48 01 d0             	add    %rdx,%rax
  88:	0f b6 00             	movzbl (%rax),%eax
  8b:	48 8b 4c 24 18       	mov    0x18(%rsp),%rcx
  90:	48 01 d1             	add    %rdx,%rcx
  93:	48 83 c2 01          	add    $0x1,%rdx
  97:	0f b6 09             	movzbl (%rcx),%ecx
  9a:	31 c8                	xor    %ecx,%eax
  9c:	0f b6 c0             	movzbl %al,%eax
  9f:	66 09 44 24 0c       	or     %ax,0xc(%rsp)
  a4:	48 83 fa 10          	cmp    $0x10,%rdx
  a8:	75 d6                	jne    80 <cf_libsodium_upstream_crypto_verify_16+0x50>
  aa:	66 83 6c 24 0c 01    	subw   $0x1,0xc(%rsp)
  b0:	0f b7 44 24 0c       	movzwl 0xc(%rsp),%eax
  b5:	66 c1 e8 0d          	shr    $0xd,%ax
  b9:	66 33 44 24 0e       	xor    0xe(%rsp),%ax
  be:	66 c1 e8 02          	shr    $0x2,%ax
  c2:	66 89 44 24 0c       	mov    %ax,0xc(%rsp)
  c7:	0f b7 44 24 0c       	movzwl 0xc(%rsp),%eax
  cc:	83 e8 01             	sub    $0x1,%eax
  cf:	48 83 c4 28          	add    $0x28,%rsp
  d3:	c3                   	ret
  d4:	90                   	nop
  d5:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
  dc:	00 00 00 00 

00000000000000e0 <cf_libsodium_upstream_crypto_verify_32>:
  e0:	48 83 ec 28          	sub    $0x28,%rsp
  e4:	31 c0                	xor    %eax,%eax
  e6:	48 89 4c 24 10       	mov    %rcx,0x10(%rsp)
  eb:	48 89 54 24 18       	mov    %rdx,0x18(%rsp)
  f0:	31 d2                	xor    %edx,%edx
  f2:	66 89 44 24 0c       	mov    %ax,0xc(%rsp)
  f7:	66 89 54 24 0e       	mov    %dx,0xe(%rsp)
  fc:	31 d2                	xor    %edx,%edx
  fe:	66 90                	xchg   %ax,%ax
 100:	48 8b 44 24 10       	mov    0x10(%rsp),%rax
 105:	48 01 d0             	add    %rdx,%rax
 108:	0f b6 00             	movzbl (%rax),%eax
 10b:	48 8b 4c 24 18       	mov    0x18(%rsp),%rcx
 110:	48 01 d1             	add    %rdx,%rcx
 113:	48 83 c2 01          	add    $0x1,%rdx
 117:	0f b6 09             	movzbl (%rcx),%ecx
 11a:	31 c8                	xor    %ecx,%eax
 11c:	0f b6 c0             	movzbl %al,%eax
 11f:	66 09 44 24 0c       	or     %ax,0xc(%rsp)
 124:	48 83 fa 20          	cmp    $0x20,%rdx
 128:	75 d6                	jne    100 <cf_libsodium_upstream_crypto_verify_32+0x20>
 12a:	66 83 6c 24 0c 01    	subw   $0x1,0xc(%rsp)
 130:	0f b7 44 24 0c       	movzwl 0xc(%rsp),%eax
 135:	66 c1 e8 0d          	shr    $0xd,%ax
 139:	66 33 44 24 0e       	xor    0xe(%rsp),%ax
 13e:	66 c1 e8 02          	shr    $0x2,%ax
 142:	66 89 44 24 0c       	mov    %ax,0xc(%rsp)
 147:	0f b7 44 24 0c       	movzwl 0xc(%rsp),%eax
 14c:	83 e8 01             	sub    $0x1,%eax
 14f:	48 83 c4 28          	add    $0x28,%rsp
 153:	c3                   	ret
 154:	90                   	nop
 155:	66 66 2e 0f 1f 84 00 	data16 cs nopw 0x0(%rax,%rax,1)
 15c:	00 00 00 00 

0000000000000160 <cf_libsodium_upstream_crypto_verify_64>:
 160:	48 83 ec 28          	sub    $0x28,%rsp
 164:	31 c0                	xor    %eax,%eax
 166:	48 89 4c 24 10       	mov    %rcx,0x10(%rsp)
 16b:	48 89 54 24 18       	mov    %rdx,0x18(%rsp)
 170:	31 d2                	xor    %edx,%edx
 172:	66 89 44 24 0c       	mov    %ax,0xc(%rsp)
 177:	66 89 54 24 0e       	mov    %dx,0xe(%rsp)
 17c:	31 d2                	xor    %edx,%edx
 17e:	66 90                	xchg   %ax,%ax
 180:	48 8b 44 24 10       	mov    0x10(%rsp),%rax
 185:	48 01 d0             	add    %rdx,%rax
 188:	0f b6 00             	movzbl (%rax),%eax
 18b:	48 8b 4c 24 18       	mov    0x18(%rsp),%rcx
 190:	48 01 d1             	add    %rdx,%rcx
 193:	48 83 c2 01          	add    $0x1,%rdx
 197:	0f b6 09             	movzbl (%rcx),%ecx
 19a:	31 c8                	xor    %ecx,%eax
 19c:	0f b6 c0             	movzbl %al,%eax
 19f:	66 09 44 24 0c       	or     %ax,0xc(%rsp)
 1a4:	48 83 fa 40          	cmp    $0x40,%rdx
 1a8:	75 d6                	jne    180 <cf_libsodium_upstream_crypto_verify_64+0x20>
 1aa:	66 83 6c 24 0c 01    	subw   $0x1,0xc(%rsp)
 1b0:	0f b7 44 24 0c       	movzwl 0xc(%rsp),%eax
 1b5:	66 c1 e8 0d          	shr    $0xd,%ax
 1b9:	66 33 44 24 0e       	xor    0xe(%rsp),%ax
 1be:	66 c1 e8 02          	shr    $0x2,%ax
 1c2:	66 89 44 24 0c       	mov    %ax,0xc(%rsp)
 1c7:	0f b7 44 24 0c       	movzwl 0xc(%rsp),%eax
 1cc:	83 e8 01             	sub    $0x1,%eax
 1cf:	48 83 c4 28          	add    $0x28,%rsp
 1d3:	c3                   	ret
 1d4:	90                   	nop
 1d5:	90                   	nop
 1d6:	90                   	nop
 1d7:	90                   	nop
 1d8:	90                   	nop
 1d9:	90                   	nop
 1da:	90                   	nop
 1db:	90                   	nop
 1dc:	90                   	nop
 1dd:	90                   	nop
 1de:	90                   	nop
 1df:	90                   	nop
 1e0:	90                   	nop
 1e1:	90                   	nop
 1e2:	90                   	nop
 1e3:	90                   	nop
 1e4:	90                   	nop
 1e5:	90                   	nop
 1e6:	90                   	nop
 1e7:	90                   	nop
 1e8:	90                   	nop
 1e9:	90                   	nop
 1ea:	90                   	nop
 1eb:	90                   	nop
 1ec:	90                   	nop
 1ed:	90                   	nop
 1ee:	90                   	nop
 1ef:	90                   	nop
 1f0:	90                   	nop
 1f1:	90                   	nop
 1f2:	90                   	nop
 1f3:	90                   	nop
 1f4:	90                   	nop
 1f5:	90                   	nop
 1f6:	90                   	nop
 1f7:	90                   	nop
 1f8:	90                   	nop
 1f9:	90                   	nop
 1fa:	90                   	nop
 1fb:	90                   	nop
 1fc:	90                   	nop
 1fd:	90                   	nop
 1fe:	90                   	nop
 1ff:	90                   	nop
