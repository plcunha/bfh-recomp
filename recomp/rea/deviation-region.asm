
/root/bfh-originals/archive-org/exe/bfheroes.exe:     file format pei-i386


Disassembly of section .text:

00712ded <.text+0x311ded>:
  712ded:	83 7c 24 04 00       	cmp    DWORD PTR [esp+0x4],0x0
  712df2:	0f 9f c0             	setg   al
  712df5:	88 41 3c             	mov    BYTE PTR [ecx+0x3c],al
  712df8:	c2 04 00             	ret    0x4
  712dfb:	c6 41 3c 00          	mov    BYTE PTR [ecx+0x3c],0x0
  712dff:	c3                   	ret
  712e00:	c6 41 3c 00          	mov    BYTE PTR [ecx+0x3c],0x0
  712e04:	c2 04 00             	ret    0x4
  712e07:	55                   	push   ebp
  712e08:	8b ec                	mov    ebp,esp
  712e0a:	51                   	push   ecx
  712e0b:	8b 41 48             	mov    eax,DWORD PTR [ecx+0x48]
  712e0e:	d9 40 58             	fld    DWORD PTR [eax+0x58]
  712e11:	d8 48 14             	fmul   DWORD PTR [eax+0x14]
  712e14:	d9 5d fc             	fstp   DWORD PTR [ebp-0x4]
  712e17:	d9 45 fc             	fld    DWORD PTR [ebp-0x4]
  712e1a:	c9                   	leave
  712e1b:	c3                   	ret
  712e1c:	55                   	push   ebp
  712e1d:	8b ec                	mov    ebp,esp
  712e1f:	51                   	push   ecx
  712e20:	8b 41 48             	mov    eax,DWORD PTR [ecx+0x48]
  712e23:	d9 40 14             	fld    DWORD PTR [eax+0x14]
  712e26:	d8 40 10             	fadd   DWORD PTR [eax+0x10]
  712e29:	d8 40 30             	fadd   DWORD PTR [eax+0x30]
  712e2c:	d8 40 40             	fadd   DWORD PTR [eax+0x40]
  712e2f:	d8 40 4c             	fadd   DWORD PTR [eax+0x4c]
  712e32:	d8 48 50             	fmul   DWORD PTR [eax+0x50]
  712e35:	d9 5d fc             	fstp   DWORD PTR [ebp-0x4]
  712e38:	d9 45 fc             	fld    DWORD PTR [ebp-0x4]
  712e3b:	c9                   	leave
  712e3c:	c3                   	ret
  712e3d:	d9 44 24 04          	fld    DWORD PTR [esp+0x4]
  712e41:	d9 59 30             	fstp   DWORD PTR [ecx+0x30]
  712e44:	d9 44 24 08          	fld    DWORD PTR [esp+0x8]
  712e48:	d9 59 24             	fstp   DWORD PTR [ecx+0x24]
  712e4b:	d9 44 24 0c          	fld    DWORD PTR [esp+0xc]
  712e4f:	d9 59 28             	fstp   DWORD PTR [ecx+0x28]
  712e52:	d9 44 24 10          	fld    DWORD PTR [esp+0x10]
  712e56:	d9 59 2c             	fstp   DWORD PTR [ecx+0x2c]
  712e59:	c2 10 00             	ret    0x10
  712e5c:	d9 44 24 04          	fld    DWORD PTR [esp+0x4]
  712e60:	d9 59 40             	fstp   DWORD PTR [ecx+0x40]
  712e63:	d9 44 24 08          	fld    DWORD PTR [esp+0x8]
  712e67:	d9 59 34             	fstp   DWORD PTR [ecx+0x34]
  712e6a:	d9 44 24 0c          	fld    DWORD PTR [esp+0xc]
  712e6e:	d9 59 38             	fstp   DWORD PTR [ecx+0x38]
  712e71:	d9 44 24 10          	fld    DWORD PTR [esp+0x10]
  712e75:	d9 59 3c             	fstp   DWORD PTR [ecx+0x3c]
  712e78:	c2 10 00             	ret    0x10
  712e7b:	d9 44 24 04          	fld    DWORD PTR [esp+0x4]
  712e7f:	d9 59 4c             	fstp   DWORD PTR [ecx+0x4c]
  712e82:	d9 44 24 08          	fld    DWORD PTR [esp+0x8]
  712e86:	d9 59 44             	fstp   DWORD PTR [ecx+0x44]
  712e89:	d9 44 24 0c          	fld    DWORD PTR [esp+0xc]
  712e8d:	d9 59 48             	fstp   DWORD PTR [ecx+0x48]
  712e90:	c2 0c 00             	ret    0xc
  712e93:	56                   	push   esi
  712e94:	57                   	push   edi
  712e95:	8b 7c 24 0c          	mov    edi,DWORD PTR [esp+0xc]
  712e99:	57                   	push   edi
  712e9a:	8b f1                	mov    esi,ecx
  712e9c:	e8 e9 97 01 00       	call   0x72c68a
  712ea1:	d9 ee                	fldz
  712ea3:	c7 06 6c da e0 00    	mov    DWORD PTR [esi],0xe0da6c
  712ea9:	c7 46 10 b4 d9 e0 00 	mov    DWORD PTR [esi+0x10],0xe0d9b4
  712eb0:	c7 46 30 01 00 00 00 	mov    DWORD PTR [esi+0x30],0x1
  712eb7:	d9 56 34             	fst    DWORD PTR [esi+0x34]
  712eba:	d9 56 38             	fst    DWORD PTR [esi+0x38]
  712ebd:	c6 46 4c 00          	mov    BYTE PTR [esi+0x4c],0x0
  712ec1:	d9 56 3c             	fst    DWORD PTR [esi+0x3c]
  712ec4:	8b c6                	mov    eax,esi
  712ec6:	d9 e8                	fld1
  712ec8:	d9 56 40             	fst    DWORD PTR [esi+0x40]
  712ecb:	d9 56 44             	fst    DWORD PTR [esi+0x44]
  712ece:	d9 5e 48             	fstp   DWORD PTR [esi+0x48]
  712ed1:	c7 46 50 50 c1 9d 75 	mov    DWORD PTR [esi+0x50],0x759dc150
  712ed8:	89 7e 58             	mov    DWORD PTR [esi+0x58],edi
  712edb:	5f                   	pop    edi
  712edc:	d9 5e 54             	fstp   DWORD PTR [esi+0x54]
  712edf:	5e                   	pop    esi
  712ee0:	c2 04 00             	ret    0x4
  712ee3:	56                   	push   esi
  712ee4:	8b f1                	mov    esi,ecx
  712ee6:	e8 24 98 01 00       	call   0x72c70f
  712eeb:	d9 ee                	fldz
  712eed:	c7 06 c4 da e0 00    	mov    DWORD PTR [esi],0xe0dac4
  712ef3:	c7 46 04 ac da e0 00 	mov    DWORD PTR [esi+0x4],0xe0daac
  712efa:	c7 46 20 01 00 00 00 	mov    DWORD PTR [esi+0x20],0x1
  712f01:	d9 56 24             	fst    DWORD PTR [esi+0x24]
  712f04:	d9 56 28             	fst    DWORD PTR [esi+0x28]
  712f07:	8b c6                	mov    eax,esi
  712f09:	d9 56 2c             	fst    DWORD PTR [esi+0x2c]
  712f0c:	d9 56 30             	fst    DWORD PTR [esi+0x30]
  712f0f:	d9 56 34             	fst    DWORD PTR [esi+0x34]
  712f12:	d9 56 38             	fst    DWORD PTR [esi+0x38]
  712f15:	d9 56 3c             	fst    DWORD PTR [esi+0x3c]
  712f18:	d9 56 40             	fst    DWORD PTR [esi+0x40]
  712f1b:	d9 56 44             	fst    DWORD PTR [esi+0x44]
  712f1e:	d9 56 48             	fst    DWORD PTR [esi+0x48]
  712f21:	d9 5e 4c             	fstp   DWORD PTR [esi+0x4c]
  712f24:	d9 e8                	fld1
  712f26:	d9 56 50             	fst    DWORD PTR [esi+0x50]
  712f29:	d9 56 54             	fst    DWORD PTR [esi+0x54]
  712f2c:	d9 56 58             	fst    DWORD PTR [esi+0x58]
  712f2f:	d9 56 5c             	fst    DWORD PTR [esi+0x5c]
  712f32:	d9 5e 60             	fstp   DWORD PTR [esi+0x60]
  712f35:	5e                   	pop    esi
  712f36:	c3                   	ret
  712f37:	6a 04                	push   0x4
  712f39:	b8 b5 1e c4 00       	mov    eax,0xc41eb5
  712f3e:	e8 e4 af 19 00       	call   0x8adf27
  712f43:	8b f1                	mov    esi,ecx
  712f45:	6a 5c                	push   0x5c
  712f47:	e8 50 03 cf ff       	call   0x40329c
  712f4c:	59                   	pop    ecx
  712f4d:	8b c8                	mov    ecx,eax
  712f4f:	89 4d f0             	mov    DWORD PTR [ebp-0x10],ecx
  712f52:	33 c0                	xor    eax,eax
  712f54:	89 45 fc             	mov    DWORD PTR [ebp-0x4],eax
  712f57:	3b c8                	cmp    ecx,eax
  712f59:	74 06                	je     0x712f61
  712f5b:	56                   	push   esi
  712f5c:	e8 32 ff ff ff       	call   0x712e93
  712f61:	e8 99 b0 19 00       	call   0x8adfff
  712f66:	c3                   	ret
  712f67:	55                   	push   ebp
  712f68:	8b ec                	mov    ebp,esp
  712f6a:	83 ec 18             	sub    esp,0x18
  712f6d:	53                   	push   ebx
  712f6e:	56                   	push   esi
  712f6f:	8b f1                	mov    esi,ecx
  712f71:	8b 4e fc             	mov    ecx,DWORD PTR [esi-0x4]
  712f74:	57                   	push   edi
  712f75:	c6 46 14 01          	mov    BYTE PTR [esi+0x14],0x1
  712f79:	e8 22 9b 20 00       	call   0x91caa0
  712f7e:	8b f8                	mov    edi,eax
  712f80:	33 db                	xor    ebx,ebx
  712f82:	3b fb                	cmp    edi,ebx
  712f84:	0f 84 fa 02 00 00    	je     0x713284
  712f8a:	8b 4f 24             	mov    ecx,DWORD PTR [edi+0x24]
  712f8d:	3b cb                	cmp    ecx,ebx
  712f8f:	0f 84 ef 02 00 00    	je     0x713284
  712f95:	8b 01                	mov    eax,DWORD PTR [ecx]
  712f97:	ff 50 10             	call   DWORD PTR [eax+0x10]
  712f9a:	3b 05 68 96 e9 00    	cmp    eax,DWORD PTR ds:0xe99668
  712fa0:	0f 85 de 02 00 00    	jne    0x713284
  712fa6:	53                   	push   ebx
  712fa7:	8d 4d 08             	lea    ecx,[ebp+0x8]
  712faa:	e8 22 53 e0 ff       	call   0x5182d1
  712faf:	d9 5d f0             	fstp   DWORD PTR [ebp-0x10]
  712fb2:	6a 04                	push   0x4
  712fb4:	8d 4d 08             	lea    ecx,[ebp+0x8]
  712fb7:	e8 15 53 e0 ff       	call   0x5182d1
  712fbc:	d9 5d e8             	fstp   DWORD PTR [ebp-0x18]
  712fbf:	6a 05                	push   0x5
  712fc1:	8d 4d 08             	lea    ecx,[ebp+0x8]
  712fc4:	e8 08 53 e0 ff       	call   0x5182d1
  712fc9:	d9 5d ec             	fstp   DWORD PTR [ebp-0x14]
  712fcc:	d9 ee                	fldz
  712fce:	6a 03                	push   0x3
  712fd0:	d9 55 fc             	fst    DWORD PTR [ebp-0x4]
  712fd3:	8d 4d 08             	lea    ecx,[ebp+0x8]
  712fd6:	d9 5d f8             	fstp   DWORD PTR [ebp-0x8]
  712fd9:	e8 f3 52 e0 ff       	call   0x5182d1
  712fde:	d9 e1                	fabs
  712fe0:	d9 5d f4             	fstp   DWORD PTR [ebp-0xc]
  712fe3:	d9 45 f4             	fld    DWORD PTR [ebp-0xc]
  712fe6:	d9 05 7c 27 d7 00    	fld    DWORD PTR ds:0xd7277c
  712fec:	d8 d1                	fcom   st(1)
  712fee:	df e0                	fnstsw ax
  712ff0:	dd d9                	fstp   st(1)
  712ff2:	d9 ee                	fldz
  712ff4:	f6 c4 05             	test   ah,0x5
  712ff7:	7a 0b                	jp     0x713004
  712ff9:	8b 46 48             	mov    eax,DWORD PTR [esi+0x48]
  712ffc:	d9 40 34             	fld    DWORD PTR [eax+0x34]
  712fff:	d8 c1                	fadd   st,st(1)
  713001:	d9 5d fc             	fstp   DWORD PTR [ebp-0x4]
  713004:	d9 45 f0             	fld    DWORD PTR [ebp-0x10]
  713007:	d9 e1                	fabs
  713009:	d9 5d f0             	fstp   DWORD PTR [ebp-0x10]
  71300c:	d9 45 f0             	fld    DWORD PTR [ebp-0x10]
  71300f:	d8 da                	fcomp  st(2)
  713011:	df e0                	fnstsw ax
  713013:	f6 c4 41             	test   ah,0x41
  713016:	75 0c                	jne    0x713024
  713018:	8b 46 48             	mov    eax,DWORD PTR [esi+0x48]
  71301b:	d9 40 38             	fld    DWORD PTR [eax+0x38]
  71301e:	d8 45 fc             	fadd   DWORD PTR [ebp-0x4]
  713021:	d9 5d fc             	fstp   DWORD PTR [ebp-0x4]
  713024:	d9 ee                	fldz
  713026:	8b 4e 48             	mov    ecx,DWORD PTR [esi+0x48]
  713029:	d8 55 fc             	fcom   DWORD PTR [ebp-0x4]
  71302c:	df e0                	fnstsw ax
  71302e:	d9 46 28             	fld    DWORD PTR [esi+0x28]
  713031:	f6 c4 44             	test   ah,0x44
  713034:	7a 1b                	jp     0x713051
  713036:	d8 61 3c             	fsub   DWORD PTR [ecx+0x3c]
  713039:	d9 5d fc             	fstp   DWORD PTR [ebp-0x4]
  71303c:	d9 45 fc             	fld    DWORD PTR [ebp-0x4]
  71303f:	d9 5e 28             	fstp   DWORD PTR [esi+0x28]
  713042:	d8 55 fc             	fcom   DWORD PTR [ebp-0x4]
  713045:	df e0                	fnstsw ax
  713047:	f6 c4 41             	test   ah,0x41
  71304a:	75 51                	jne    0x71309d
  71304c:	d9 56 28             	fst    DWORD PTR [esi+0x28]
  71304f:	eb 4c                	jmp    0x71309d
  713051:	d9 41 40             	fld    DWORD PTR [ecx+0x40]
  713054:	de d9                	fcompp
  713056:	df e0                	fnstsw ax
  713058:	d9 46 28             	fld    DWORD PTR [esi+0x28]
  71305b:	f6 c4 41             	test   ah,0x41
  71305e:	75 20                	jne    0x713080
  713060:	d8 45 fc             	fadd   DWORD PTR [ebp-0x4]
  713063:	d9 5d fc             	fstp   DWORD PTR [ebp-0x4]
  713066:	d9 45 fc             	fld    DWORD PTR [ebp-0x4]
  713069:	d9 5e 28             	fstp   DWORD PTR [esi+0x28]
  71306c:	d9 41 40             	fld    DWORD PTR [ecx+0x40]
  71306f:	d9 45 fc             	fld    DWORD PTR [ebp-0x4]
  713072:	d8 d9                	fcomp  st(1)
  713074:	df e0                	fnstsw ax
  713076:	f6 c4 41             	test   ah,0x41
  713079:	75 20                	jne    0x71309b
  71307b:	d9 5e 28             	fstp   DWORD PTR [esi+0x28]
  71307e:	eb 1d                	jmp    0x71309d
  713080:	d8 61 3c             	fsub   DWORD PTR [ecx+0x3c]
  713083:	d9 5d fc             	fstp   DWORD PTR [ebp-0x4]
  713086:	d9 45 fc             	fld    DWORD PTR [ebp-0x4]
  713089:	d9 5e 28             	fstp   DWORD PTR [esi+0x28]
  71308c:	d9 41 40             	fld    DWORD PTR [ecx+0x40]
  71308f:	d9 45 fc             	fld    DWORD PTR [ebp-0x4]
  713092:	d8 d9                	fcomp  st(1)
  713094:	df e0                	fnstsw ax
  713096:	f6 c4 05             	test   ah,0x5
  713099:	7b e0                	jnp    0x71307b
  71309b:	dd d8                	fstp   st(0)
  71309d:	d9 45 ec             	fld    DWORD PTR [ebp-0x14]
  7130a0:	d9 e1                	fabs
  7130a2:	d9 5d fc             	fstp   DWORD PTR [ebp-0x4]
  7130a5:	d9 ca                	fxch   st(2)
  7130a7:	d8 55 fc             	fcom   DWORD PTR [ebp-0x4]
  7130aa:	df e0                	fnstsw ax
  7130ac:	f6 c4 05             	test   ah,0x5
  7130af:	7a 0b                	jp     0x7130bc
  7130b1:	d9 41 24             	fld    DWORD PTR [ecx+0x24]
  7130b4:	d8 4d fc             	fmul   DWORD PTR [ebp-0x4]
  7130b7:	d8 c2                	fadd   st,st(2)
  7130b9:	d9 5d f8             	fstp   DWORD PTR [ebp-0x8]
  7130bc:	d9 45 e8             	fld    DWORD PTR [ebp-0x18]
  7130bf:	d9 e1                	fabs
  7130c1:	d9 5d fc             	fstp   DWORD PTR [ebp-0x4]
  7130c4:	d8 5d fc             	fcomp  DWORD PTR [ebp-0x4]
  7130c7:	df e0                	fnstsw ax
  7130c9:	f6 c4 05             	test   ah,0x5
  7130cc:	7a 0c                	jp     0x7130da
  7130ce:	d9 41 28             	fld    DWORD PTR [ecx+0x28]
  7130d1:	d8 4d fc             	fmul   DWORD PTR [ebp-0x4]
  7130d4:	d8 45 f8             	fadd   DWORD PTR [ebp-0x8]
  7130d7:	d9 5d f8             	fstp   DWORD PTR [ebp-0x8]
  7130da:	d9 c1                	fld    st(1)
  7130dc:	d8 5d f8             	fcomp  DWORD PTR [ebp-0x8]
  7130df:	df e0                	fnstsw ax
  7130e1:	d9 46 24             	fld    DWORD PTR [esi+0x24]
  7130e4:	f6 c4 44             	test   ah,0x44
  7130e7:	7a 13                	jp     0x7130fc
  7130e9:	d8 61 2c             	fsub   DWORD PTR [ecx+0x2c]
  7130ec:	d9 5d f8             	fstp   DWORD PTR [ebp-0x8]
  7130ef:	d9 45 f8             	fld    DWORD PTR [ebp-0x8]
  7130f2:	d9 5e 24             	fstp   DWORD PTR [esi+0x24]
  7130f5:	d9 c9                	fxch   st(1)
  7130f7:	d8 55 f8             	fcom   DWORD PTR [ebp-0x8]
  7130fa:	eb 34                	jmp    0x713130
  7130fc:	d9 41 30             	fld    DWORD PTR [ecx+0x30]
  7130ff:	de d9                	fcompp
  713101:	df e0                	fnstsw ax
  713103:	f6 c4 41             	test   ah,0x41
  713106:	75 34                	jne    0x71313c
  713108:	d9 45 f8             	fld    DWORD PTR [ebp-0x8]
  71310b:	d8 61 2c             	fsub   DWORD PTR [ecx+0x2c]
  71310e:	d8 46 24             	fadd   DWORD PTR [esi+0x24]
  713111:	d9 5d f8             	fstp   DWORD PTR [ebp-0x8]
  713114:	d9 45 f8             	fld    DWORD PTR [ebp-0x8]
  713117:	d9 5e 24             	fstp   DWORD PTR [esi+0x24]
  71311a:	d9 41 30             	fld    DWORD PTR [ecx+0x30]
  71311d:	d9 45 f8             	fld    DWORD PTR [ebp-0x8]
  713120:	d8 d9                	fcomp  st(1)
  713122:	df e0                	fnstsw ax
  713124:	f6 c4 41             	test   ah,0x41
  713127:	74 31                	je     0x71315a
  713129:	dd d8                	fstp   st(0)
  71312b:	d9 c9                	fxch   st(1)
  71312d:	d8 55 f8             	fcom   DWORD PTR [ebp-0x8]
  713130:	df e0                	fnstsw ax
  713132:	f6 c4 41             	test   ah,0x41
  713135:	75 2c                	jne    0x713163
  713137:	d9 56 24             	fst    DWORD PTR [esi+0x24]
  71313a:	eb 27                	jmp    0x713163
  71313c:	d9 46 24             	fld    DWORD PTR [esi+0x24]
  71313f:	d8 61 2c             	fsub   DWORD PTR [ecx+0x2c]
  713142:	d9 5d f8             	fstp   DWORD PTR [ebp-0x8]
  713145:	d9 45 f8             	fld    DWORD PTR [ebp-0x8]
  713148:	d9 5e 24             	fstp   DWORD PTR [esi+0x24]
  71314b:	d9 41 30             	fld    DWORD PTR [ecx+0x30]
  71314e:	d9 45 f8             	fld    DWORD PTR [ebp-0x8]
  713151:	d8 d9                	fcomp  st(1)
  713153:	df e0                	fnstsw ax
  713155:	f6 c4 05             	test   ah,0x5
  713158:	7a 05                	jp     0x71315f
  71315a:	d9 5e 24             	fstp   DWORD PTR [esi+0x24]
  71315d:	eb 02                	jmp    0x713161
  71315f:	dd d8                	fstp   st(0)
  713161:	d9 c9                	fxch   st(1)
  713163:	38 9d 20 01 00 00    	cmp    BYTE PTR [ebp+0x120],bl
  713169:	74 5d                	je     0x7131c8
  71316b:	d9 41 44             	fld    DWORD PTR [ecx+0x44]
  71316e:	de c2                	faddp  st(2),st
  713170:	d9 c9                	fxch   st(1)
  713172:	d9 9d 20 01 00 00    	fstp   DWORD PTR [ebp+0x120]
  713178:	d8 95 20 01 00 00    	fcom   DWORD PTR [ebp+0x120]
  71317e:	df e0                	fnstsw ax
  713180:	f6 c4 44             	test   ah,0x44
  713183:	7b 45                	jnp    0x7131ca
  713185:	d9 46 2c             	fld    DWORD PTR [esi+0x2c]
  713188:	d9 41 4c             	fld    DWORD PTR [ecx+0x4c]
  71318b:	de d9                	fcompp
  71318d:	df e0                	fnstsw ax
  71318f:	f6 c4 41             	test   ah,0x41
  713192:	75 67                	jne    0x7131fb
  713194:	d9 85 20 01 00 00    	fld    DWORD PTR [ebp+0x120]
  71319a:	d8 61 48             	fsub   DWORD PTR [ecx+0x48]
  71319d:	d8 46 2c             	fadd   DWORD PTR [esi+0x2c]
  7131a0:	d9 9d 20 01 00 00    	fstp   DWORD PTR [ebp+0x120]
  7131a6:	d9 85 20 01 00 00    	fld    DWORD PTR [ebp+0x120]
  7131ac:	d9 5e 2c             	fstp   DWORD PTR [esi+0x2c]
  7131af:	d9 41 4c             	fld    DWORD PTR [ecx+0x4c]
  7131b2:	d9 85 20 01 00 00    	fld    DWORD PTR [ebp+0x120]
  7131b8:	d8 d9                	fcomp  st(1)
  7131ba:	df e0                	fnstsw ax
  7131bc:	f6 c4 41             	test   ah,0x41
  7131bf:	75 26                	jne    0x7131e7
  7131c1:	dd d9                	fstp   st(1)
  7131c3:	d9 5e 2c             	fstp   DWORD PTR [esi+0x2c]
  7131c6:	eb 5e                	jmp    0x713226
  7131c8:	dd d9                	fstp   st(1)
  7131ca:	d9 46 2c             	fld    DWORD PTR [esi+0x2c]
  7131cd:	d8 61 48             	fsub   DWORD PTR [ecx+0x48]
  7131d0:	d9 9d 20 01 00 00    	fstp   DWORD PTR [ebp+0x120]
  7131d6:	d9 85 20 01 00 00    	fld    DWORD PTR [ebp+0x120]
  7131dc:	d9 5e 2c             	fstp   DWORD PTR [esi+0x2c]
  7131df:	d8 95 20 01 00 00    	fcom   DWORD PTR [ebp+0x120]
  7131e5:	eb 08                	jmp    0x7131ef
  7131e7:	dd d8                	fstp   st(0)
  7131e9:	d8 95 20 01 00 00    	fcom   DWORD PTR [ebp+0x120]
  7131ef:	df e0                	fnstsw ax
  7131f1:	f6 c4 41             	test   ah,0x41
  7131f4:	75 2e                	jne    0x713224
  7131f6:	d9 5e 2c             	fstp   DWORD PTR [esi+0x2c]
  7131f9:	eb 2b                	jmp    0x713226
  7131fb:	dd d8                	fstp   st(0)
  7131fd:	d9 46 2c             	fld    DWORD PTR [esi+0x2c]
  713200:	d8 61 48             	fsub   DWORD PTR [ecx+0x48]
  713203:	d9 9d 20 01 00 00    	fstp   DWORD PTR [ebp+0x120]
  713209:	d9 85 20 01 00 00    	fld    DWORD PTR [ebp+0x120]
  71320f:	d9 5e 2c             	fstp   DWORD PTR [esi+0x2c]
  713212:	d9 41 4c             	fld    DWORD PTR [ecx+0x4c]
  713215:	d9 85 20 01 00 00    	fld    DWORD PTR [ebp+0x120]
  71321b:	d8 d9                	fcomp  st(1)
  71321d:	df e0                	fnstsw ax
  71321f:	f6 c4 05             	test   ah,0x5
  713222:	7b 9f                	jnp    0x7131c3
  713224:	dd d8                	fstp   st(0)
  713226:	8d 8f 9c 01 00 00    	lea    ecx,[edi+0x19c]
  71322c:	8b 01                	mov    eax,DWORD PTR [ecx]
  71322e:	ff 50 40             	call   DWORD PTR [eax+0x40]
  713231:	39 5f 34             	cmp    DWORD PTR [edi+0x34],ebx
  713234:	75 0d                	jne    0x713243
  713236:	8b 4f 50             	mov    ecx,DWORD PTR [edi+0x50]
  713239:	38 99 f9 00 00 00    	cmp    BYTE PTR [ecx+0xf9],bl
  71323f:	75 02                	jne    0x713243
  713241:	33 c0                	xor    eax,eax
  713243:	2b c3                	sub    eax,ebx
  713245:	74 09                	je     0x713250
  713247:	48                   	dec    eax
  713248:	74 2a                	je     0x713274
  71324a:	48                   	dec    eax
  71324b:	74 1f                	je     0x71326c
  71324d:	48                   	dec    eax
  71324e:	75 09                	jne    0x713259
  713250:	8b 46 48             	mov    eax,DWORD PTR [esi+0x48]
  713253:	d9 40 50             	fld    DWORD PTR [eax+0x50]
  713256:	d9 5e 30             	fstp   DWORD PTR [esi+0x30]
  713259:	38 5e 3c             	cmp    BYTE PTR [esi+0x3c],bl
  71325c:	74 1e                	je     0x71327c
  71325e:	8b 46 48             	mov    eax,DWORD PTR [esi+0x48]
  713261:	d9 40 5c             	fld    DWORD PTR [eax+0x5c]
  713264:	d9 5e 34             	fstp   DWORD PTR [esi+0x34]
  713267:	d9 40 60             	fld    DWORD PTR [eax+0x60]
  71326a:	eb 15                	jmp    0x713281
  71326c:	8b 46 48             	mov    eax,DWORD PTR [esi+0x48]
  71326f:	d9 40 58             	fld    DWORD PTR [eax+0x58]
  713272:	eb e2                	jmp    0x713256
  713274:	8b 46 48             	mov    eax,DWORD PTR [esi+0x48]
  713277:	d9 40 54             	fld    DWORD PTR [eax+0x54]
  71327a:	eb da                	jmp    0x713256
  71327c:	d9 e8                	fld1
  71327e:	d9 56 34             	fst    DWORD PTR [esi+0x34]
  713281:	d9 5e 38             	fstp   DWORD PTR [esi+0x38]
  713284:	38 9d 24 01 00 00    	cmp    BYTE PTR [ebp+0x124],bl
  71328a:	75 4f                	jne    0x7132db
  71328c:	8b 4e 48             	mov    ecx,DWORD PTR [esi+0x48]
  71328f:	d9 46 08             	fld    DWORD PTR [esi+0x8]
  713292:	d8 61 0c             	fsub   DWORD PTR [ecx+0xc]
  713295:	d9 9d 20 01 00 00    	fstp   DWORD PTR [ebp+0x120]
  71329b:	d9 85 20 01 00 00    	fld    DWORD PTR [ebp+0x120]
  7132a1:	d9 5e 08             	fstp   DWORD PTR [esi+0x8]
  7132a4:	d9 ee                	fldz
  7132a6:	d8 51 08             	fcom   DWORD PTR [ecx+0x8]
  7132a9:	df e0                	fnstsw ax
  7132ab:	f6 c4 05             	test   ah,0x5
  7132ae:	7a 12                	jp     0x7132c2
  7132b0:	d8 95 20 01 00 00    	fcom   DWORD PTR [ebp+0x120]
  7132b6:	df e0                	fnstsw ax
  7132b8:	f6 c4 41             	test   ah,0x41
  7132bb:	75 05                	jne    0x7132c2
  7132bd:	d9 5e 08             	fstp   DWORD PTR [esi+0x8]
  7132c0:	eb 19                	jmp    0x7132db
  7132c2:	d8 51 08             	fcom   DWORD PTR [ecx+0x8]
  7132c5:	df e0                	fnstsw ax
  7132c7:	f6 c4 41             	test   ah,0x41
  7132ca:	75 0d                	jne    0x7132d9
  7132cc:	d8 95 20 01 00 00    	fcom   DWORD PTR [ebp+0x120]
  7132d2:	df e0                	fnstsw ax
  7132d4:	f6 c4 05             	test   ah,0x5
  7132d7:	7b e4                	jnp    0x7132bd
  7132d9:	dd d8                	fstp   st(0)
  7132db:	8b 46 48             	mov    eax,DWORD PTR [esi+0x48]
  7132de:	d9 40 14             	fld    DWORD PTR [eax+0x14]
  7132e1:	8b 46 fc             	mov    eax,DWORD PTR [esi-0x4]
  7132e4:	d8 4e 38             	fmul   DWORD PTR [esi+0x38]
  7132e7:	d8 46 08             	fadd   DWORD PTR [esi+0x8]
  7132ea:	d8 46 28             	fadd   DWORD PTR [esi+0x28]
  7132ed:	d8 46 24             	fadd   DWORD PTR [esi+0x24]
  7132f0:	d8 46 2c             	fadd   DWORD PTR [esi+0x2c]
  7132f3:	d8 4e 30             	fmul   DWORD PTR [esi+0x30]
  7132f6:	d8 4e 34             	fmul   DWORD PTR [esi+0x34]
  7132f9:	d9 5e 04             	fstp   DWORD PTR [esi+0x4]
  7132fc:	3b c3                	cmp    eax,ebx
  7132fe:	74 27                	je     0x713327
  713300:	8d 88 c4 01 00 00    	lea    ecx,[eax+0x1c4]
  713306:	8b 01                	mov    eax,DWORD PTR [ecx]
  713308:	53                   	push   ebx
  713309:	ff 90 84 00 00 00    	call   DWORD PTR [eax+0x84]
  71330f:	3b c3                	cmp    eax,ebx
  713311:	74 14                	je     0x713327
  713313:	8b 10                	mov    edx,DWORD PTR [eax]
  713315:	8b c8                	mov    ecx,eax
  713317:	ff 52 70             	call   DWORD PTR [edx+0x70]
  71331a:	84 c0                	test   al,al
  71331c:	74 09                	je     0x713327
  71331e:	d9 46 44             	fld    DWORD PTR [esi+0x44]
  713321:	d8 46 04             	fadd   DWORD PTR [esi+0x4]
  713324:	d9 5e 04             	fstp   DWORD PTR [esi+0x4]
  713327:	5f                   	pop    edi
  713328:	5e                   	pop    esi
  713329:	5b                   	pop    ebx
  71332a:	c9                   	leave
  71332b:	c2 20 01             	ret    0x120
  71332e:	68 a0 00 00 00       	push   0xa0
  713333:	b8 e5 1e c4 00       	mov    eax,0xc41ee5
  713338:	e8 53 ac 19 00       	call   0x8adf90
  71333d:	8b 7d 08             	mov    edi,DWORD PTR [ebp+0x8]
  713340:	6a 01                	push   0x1
  713342:	8b f1                	mov    esi,ecx
  713344:	6a 02                	push   0x2
  713346:	8d 8d 54 ff ff ff    	lea    ecx,[ebp-0xac]
  71334c:	ff 15 30 95 2b 01    	call   DWORD PTR ds:0x12b9530
  713352:	83 65 fc 00          	and    DWORD PTR [ebp-0x4],0x0
  713356:	57                   	push   edi
  713357:	8b ce                	mov    ecx,esi
  713359:	e8 dd 93 01 00       	call   0x72c73b
  71335e:	84 c0                	test   al,al
  713360:	75 1c                	jne    0x71337e
  713362:	32 db                	xor    bl,bl
  713364:	83 4d fc ff          	or     DWORD PTR [ebp-0x4],0xffffffff
  713368:	8d 8d 54 ff ff ff    	lea    ecx,[ebp-0xac]
  71336e:	ff 15 1c 95 2b 01    	call   DWORD PTR ds:0x12b951c
  713374:	8a c3                	mov    al,bl
  713376:	e8 98 ac 19 00       	call   0x8ae013
  71337b:	c2 04 00             	ret    0x4
  71337e:	ff 35 00 96 2b 01    	push   DWORD PTR ds:0x12b9600
  713384:	d9 46 28             	fld    DWORD PTR [esi+0x28]
  713387:	8d 85 54 ff ff ff    	lea    eax,[ebp-0xac]
  71338d:	51                   	push   ecx
  71338e:	d9 1c 24             	fstp   DWORD PTR [esp]
  713391:	68 00 d8 e0 00       	push   0xe0d800
  713396:	d9 46 24             	fld    DWORD PTR [esi+0x24]
  713399:	51                   	push   ecx
  71339a:	d9 1c 24             	fstp   DWORD PTR [esp]
  71339d:	68 04 d8 e0 00       	push   0xe0d804
  7133a2:	d9 46 20             	fld    DWORD PTR [esi+0x20]
  7133a5:	51                   	push   ecx
  7133a6:	d9 1c 24             	fstp   DWORD PTR [esp]
  7133a9:	68 08 d8 e0 00       	push   0xe0d808
  7133ae:	d9 46 2c             	fld    DWORD PTR [esi+0x2c]
  7133b1:	51                   	push   ecx
  7133b2:	d9 1c 24             	fstp   DWORD PTR [esp]
  7133b5:	68 0c d8 e0 00       	push   0xe0d80c
  7133ba:	50                   	push   eax
  7133bb:	e8 12 dd ce ff       	call   0x4010d2
  7133c0:	59                   	pop    ecx
  7133c1:	59                   	pop    ecx
  7133c2:	8b c8                	mov    ecx,eax
  7133c4:	ff 15 ec 95 2b 01    	call   DWORD PTR ds:0x12b95ec
  7133ca:	50                   	push   eax
  7133cb:	e8 02 dd ce ff       	call   0x4010d2
  7133d0:	59                   	pop    ecx
  7133d1:	59                   	pop    ecx
  7133d2:	8b c8                	mov    ecx,eax
  7133d4:	ff 15 ec 95 2b 01    	call   DWORD PTR ds:0x12b95ec
  7133da:	50                   	push   eax
  7133db:	e8 f2 dc ce ff       	call   0x4010d2
  7133e0:	59                   	pop    ecx
  7133e1:	59                   	pop    ecx
  7133e2:	8b c8                	mov    ecx,eax
  7133e4:	ff 15 ec 95 2b 01    	call   DWORD PTR ds:0x12b95ec
  7133ea:	50                   	push   eax
  7133eb:	e8 e2 dc ce ff       	call   0x4010d2
  7133f0:	59                   	pop    ecx
  7133f1:	59                   	pop    ecx
  7133f2:	8b c8                	mov    ecx,eax
  7133f4:	ff 15 ec 95 2b 01    	call   DWORD PTR ds:0x12b95ec
  7133fa:	8b c8                	mov    ecx,eax
  7133fc:	ff 15 fc 95 2b 01    	call   DWORD PTR ds:0x12b95fc
  713402:	d9 46 38             	fld    DWORD PTR [esi+0x38]
  713405:	ff 35 00 96 2b 01    	push   DWORD PTR ds:0x12b9600
  71340b:	8d 85 54 ff ff ff    	lea    eax,[ebp-0xac]
  713411:	51                   	push   ecx
  713412:	d9 1c 24             	fstp   DWORD PTR [esp]
  713415:	68 34 d8 e0 00       	push   0xe0d834
  71341a:	d9 46 34             	fld    DWORD PTR [esi+0x34]
  71341d:	51                   	push   ecx
  71341e:	d9 1c 24             	fstp   DWORD PTR [esp]
  713421:	68 38 d8 e0 00       	push   0xe0d838
  713426:	d9 46 30             	fld    DWORD PTR [esi+0x30]
  713429:	51                   	push   ecx
  71342a:	d9 1c 24             	fstp   DWORD PTR [esp]
  71342d:	68 3c d8 e0 00       	push   0xe0d83c
  713432:	d9 46 3c             	fld    DWORD PTR [esi+0x3c]
  713435:	51                   	push   ecx
  713436:	d9 1c 24             	fstp   DWORD PTR [esp]
  713439:	68 40 d8 e0 00       	push   0xe0d840
  71343e:	50                   	push   eax
  71343f:	e8 8e dc ce ff       	call   0x4010d2
  713444:	59                   	pop    ecx
  713445:	59                   	pop    ecx
  713446:	8b c8                	mov    ecx,eax
  713448:	ff 15 ec 95 2b 01    	call   DWORD PTR ds:0x12b95ec
  71344e:	50                   	push   eax
  71344f:	e8 7e dc ce ff       	call   0x4010d2
  713454:	59                   	pop    ecx
  713455:	59                   	pop    ecx
  713456:	8b c8                	mov    ecx,eax
  713458:	ff 15 ec 95 2b 01    	call   DWORD PTR ds:0x12b95ec
  71345e:	50                   	push   eax
  71345f:	e8 6e dc ce ff       	call   0x4010d2
  713464:	59                   	pop    ecx
  713465:	59                   	pop    ecx
  713466:	8b c8                	mov    ecx,eax
  713468:	ff 15 ec 95 2b 01    	call   DWORD PTR ds:0x12b95ec
  71346e:	50                   	push   eax
  71346f:	e8 5e dc ce ff       	call   0x4010d2
  713474:	59                   	pop    ecx
  713475:	59                   	pop    ecx
  713476:	8b c8                	mov    ecx,eax
  713478:	ff 15 ec 95 2b 01    	call   DWORD PTR ds:0x12b95ec
  71347e:	8b c8                	mov    ecx,eax
  713480:	ff 15 fc 95 2b 01    	call   DWORD PTR ds:0x12b95fc
  713486:	d9 46 44             	fld    DWORD PTR [esi+0x44]
  713489:	ff 35 00 96 2b 01    	push   DWORD PTR ds:0x12b9600
  71348f:	8d 85 54 ff ff ff    	lea    eax,[ebp-0xac]
  713495:	51                   	push   ecx
  713496:	d9 1c 24             	fstp   DWORD PTR [esp]
  713499:	68 68 d8 e0 00       	push   0xe0d868
  71349e:	d9 46 40             	fld    DWORD PTR [esi+0x40]
  7134a1:	51                   	push   ecx
  7134a2:	d9 1c 24             	fstp   DWORD PTR [esp]
  7134a5:	68 6c d8 e0 00       	push   0xe0d86c
  7134aa:	d9 46 48             	fld    DWORD PTR [esi+0x48]
  7134ad:	51                   	push   ecx
  7134ae:	d9 1c 24             	fstp   DWORD PTR [esp]
  7134b1:	68 70 d8 e0 00       	push   0xe0d870
  7134b6:	50                   	push   eax
  7134b7:	e8 16 dc ce ff       	call   0x4010d2
  7134bc:	59                   	pop    ecx
  7134bd:	59                   	pop    ecx
  7134be:	8b c8                	mov    ecx,eax
  7134c0:	ff 15 ec 95 2b 01    	call   DWORD PTR ds:0x12b95ec
  7134c6:	50                   	push   eax
  7134c7:	e8 06 dc ce ff       	call   0x4010d2
  7134cc:	59                   	pop    ecx
  7134cd:	59                   	pop    ecx
  7134ce:	8b c8                	mov    ecx,eax
  7134d0:	ff 15 ec 95 2b 01    	call   DWORD PTR ds:0x12b95ec
  7134d6:	50                   	push   eax
  7134d7:	e8 f6 db ce ff       	call   0x4010d2
  7134dc:	59                   	pop    ecx
  7134dd:	59                   	pop    ecx
  7134de:	8b c8                	mov    ecx,eax
  7134e0:	ff 15 ec 95 2b 01    	call   DWORD PTR ds:0x12b95ec
  7134e6:	8b c8                	mov    ecx,eax
  7134e8:	ff 15 fc 95 2b 01    	call   DWORD PTR ds:0x12b95fc
  7134ee:	d9 e8                	fld1
  7134f0:	d8 5e 4c             	fcomp  DWORD PTR [esi+0x4c]
  7134f3:	df e0                	fnstsw ax
  7134f5:	f6 c4 44             	test   ah,0x44
  7134f8:	7b 30                	jnp    0x71352a
  7134fa:	ff 35 00 96 2b 01    	push   DWORD PTR ds:0x12b9600
  713500:	d9 46 4c             	fld    DWORD PTR [esi+0x4c]
  713503:	8d 85 54 ff ff ff    	lea    eax,[ebp-0xac]
  713509:	51                   	push   ecx
  71350a:	d9 1c 24             	fstp   DWORD PTR [esp]
  71350d:	68 98 d8 e0 00       	push   0xe0d898
  713512:	50                   	push   eax
  713513:	e8 ba db ce ff       	call   0x4010d2
  713518:	59                   	pop    ecx
  713519:	59                   	pop    ecx
  71351a:	8b c8                	mov    ecx,eax
  71351c:	ff 15 ec 95 2b 01    	call   DWORD PTR ds:0x12b95ec
  713522:	8b c8                	mov    ecx,eax
  713524:	ff 15 fc 95 2b 01    	call   DWORD PTR ds:0x12b95fc
  71352a:	d9 e8                	fld1
  71352c:	d8 5e 50             	fcomp  DWORD PTR [esi+0x50]
  71352f:	df e0                	fnstsw ax
  713531:	f6 c4 44             	test   ah,0x44
  713534:	7b 30                	jnp    0x713566
  713536:	ff 35 00 96 2b 01    	push   DWORD PTR ds:0x12b9600
  71353c:	d9 46 50             	fld    DWORD PTR [esi+0x50]
  71353f:	8d 85 54 ff ff ff    	lea    eax,[ebp-0xac]
  713545:	51                   	push   ecx
  713546:	d9 1c 24             	fstp   DWORD PTR [esp]
  713549:	68 c0 d8 e0 00       	push   0xe0d8c0
  71354e:	50                   	push   eax
  71354f:	e8 7e db ce ff       	call   0x4010d2
  713554:	59                   	pop    ecx
  713555:	59                   	pop    ecx
  713556:	8b c8                	mov    ecx,eax
  713558:	ff 15 ec 95 2b 01    	call   DWORD PTR ds:0x12b95ec
  71355e:	8b c8                	mov    ecx,eax
  713560:	ff 15 fc 95 2b 01    	call   DWORD PTR ds:0x12b95fc
  713566:	d9 e8                	fld1
  713568:	d8 5e 54             	fcomp  DWORD PTR [esi+0x54]
  71356b:	df e0                	fnstsw ax
  71356d:	f6 c4 44             	test   ah,0x44
  713570:	7b 30                	jnp    0x7135a2
  713572:	ff 35 00 96 2b 01    	push   DWORD PTR ds:0x12b9600
  713578:	d9 46 54             	fld    DWORD PTR [esi+0x54]
  71357b:	8d 85 54 ff ff ff    	lea    eax,[ebp-0xac]
  713581:	51                   	push   ecx
  713582:	d9 1c 24             	fstp   DWORD PTR [esp]
  713585:	68 e8 d8 e0 00       	push   0xe0d8e8
  71358a:	50                   	push   eax
  71358b:	e8 42 db ce ff       	call   0x4010d2
  713590:	59                   	pop    ecx
  713591:	59                   	pop    ecx
  713592:	8b c8                	mov    ecx,eax
  713594:	ff 15 ec 95 2b 01    	call   DWORD PTR ds:0x12b95ec
  71359a:	8b c8                	mov    ecx,eax
  71359c:	ff 15 fc 95 2b 01    	call   DWORD PTR ds:0x12b95fc
  7135a2:	d9 e8                	fld1
  7135a4:	d8 5e 58             	fcomp  DWORD PTR [esi+0x58]
  7135a7:	df e0                	fnstsw ax
  7135a9:	f6 c4 44             	test   ah,0x44
  7135ac:	7b 30                	jnp    0x7135de
  7135ae:	ff 35 00 96 2b 01    	push   DWORD PTR ds:0x12b9600
  7135b4:	d9 46 58             	fld    DWORD PTR [esi+0x58]
  7135b7:	8d 85 54 ff ff ff    	lea    eax,[ebp-0xac]
  7135bd:	51                   	push   ecx
  7135be:	d9 1c 24             	fstp   DWORD PTR [esp]
  7135c1:	68 0c d9 e0 00       	push   0xe0d90c
  7135c6:	50                   	push   eax
  7135c7:	e8 06 db ce ff       	call   0x4010d2
  7135cc:	59                   	pop    ecx
  7135cd:	59                   	pop    ecx
  7135ce:	8b c8                	mov    ecx,eax
  7135d0:	ff 15 ec 95 2b 01    	call   DWORD PTR ds:0x12b95ec
  7135d6:	8b c8                	mov    ecx,eax
  7135d8:	ff 15 fc 95 2b 01    	call   DWORD PTR ds:0x12b95fc
  7135de:	d9 e8                	fld1
  7135e0:	d8 5e 5c             	fcomp  DWORD PTR [esi+0x5c]
  7135e3:	df e0                	fnstsw ax
  7135e5:	f6 c4 44             	test   ah,0x44
  7135e8:	7b 30                	jnp    0x71361a
  7135ea:	ff 35 00 96 2b 01    	push   DWORD PTR ds:0x12b9600
  7135f0:	d9 46 5c             	fld    DWORD PTR [esi+0x5c]
  7135f3:	8d 85 54 ff ff ff    	lea    eax,[ebp-0xac]
  7135f9:	51                   	push   ecx
  7135fa:	d9 1c 24             	fstp   DWORD PTR [esp]
  7135fd:	68 34 d9 e0 00       	push   0xe0d934
  713602:	50                   	push   eax
  713603:	e8 ca da ce ff       	call   0x4010d2
  713608:	59                   	pop    ecx
  713609:	59                   	pop    ecx
  71360a:	8b c8                	mov    ecx,eax
  71360c:	ff 15 ec 95 2b 01    	call   DWORD PTR ds:0x12b95ec
  713612:	8b c8                	mov    ecx,eax
  713614:	ff 15 fc 95 2b 01    	call   DWORD PTR ds:0x12b95fc
  71361a:	8d 45 d4             	lea    eax,[ebp-0x2c]
  71361d:	50                   	push   eax
  71361e:	8d 8d 54 ff ff ff    	lea    ecx,[ebp-0xac]
  713624:	ff 15 24 95 2b 01    	call   DWORD PTR ds:0x12b9524
  71362a:	83 7d ec 10          	cmp    DWORD PTR [ebp-0x14],0x10
  71362e:	8b 45 d8             	mov    eax,DWORD PTR [ebp-0x28]
  713631:	c6 45 fc 01          	mov    BYTE PTR [ebp-0x4],0x1
  713635:	73 03                	jae    0x71363a
  713637:	8d 45 d8             	lea    eax,[ebp-0x28]
  71363a:	8b 75 e8             	mov    esi,DWORD PTR [ebp-0x18]
  71363d:	8b 17                	mov    edx,DWORD PTR [edi]
  71363f:	56                   	push   esi
  713640:	50                   	push   eax
  713641:	8b cf                	mov    ecx,edi
  713643:	ff 52 14             	call   DWORD PTR [edx+0x14]
  713646:	3b c6                	cmp    eax,esi
  713648:	8d 4d d4             	lea    ecx,[ebp-0x2c]
  71364b:	0f 94 c3             	sete   bl
  71364e:	c6 45 fc 00          	mov    BYTE PTR [ebp-0x4],0x0
  713652:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  713658:	e9 07 fd ff ff       	jmp    0x713364
