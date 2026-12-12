
/root/bfh-originals/archive-org/exe/bfheroes.exe:     file format pei-i386


Disassembly of section .text:

0079de00 <.text+0x39ce00>:
  79de00:	36 5f                	ss pop edi
  79de02:	89 76 08             	mov    DWORD PTR [esi+0x8],esi
  79de05:	5e                   	pop    esi
  79de06:	c3                   	ret
  79de07:	8b c1                	mov    eax,ecx
  79de09:	c2 08 00             	ret    0x8
  79de0c:	c3                   	ret
  79de0d:	55                   	push   ebp
  79de0e:	8b ec                	mov    ebp,esp
  79de10:	51                   	push   ecx
  79de11:	56                   	push   esi
  79de12:	8b f1                	mov    esi,ecx
  79de14:	8b 46 04             	mov    eax,DWORD PTR [esi+0x4]
  79de17:	8b 4d 0c             	mov    ecx,DWORD PTR [ebp+0xc]
  79de1a:	3b 08                	cmp    ecx,DWORD PTR [eax]
  79de1c:	75 13                	jne    0x79de31
  79de1e:	39 45 10             	cmp    DWORD PTR [ebp+0x10],eax
  79de21:	75 0e                	jne    0x79de31
  79de23:	8b ce                	mov    ecx,esi
  79de25:	e8 b7 ff ff ff       	call   0x79dde1
  79de2a:	8b 46 04             	mov    eax,DWORD PTR [esi+0x4]
  79de2d:	8b 08                	mov    ecx,DWORD PTR [eax]
  79de2f:	eb 25                	jmp    0x79de56
  79de31:	3b 4d 10             	cmp    ecx,DWORD PTR [ebp+0x10]
  79de34:	74 20                	je     0x79de56
  79de36:	57                   	push   edi
  79de37:	8b f9                	mov    edi,ecx
  79de39:	8d 4d 0c             	lea    ecx,[ebp+0xc]
  79de3c:	e8 e1 fa ff ff       	call   0x79d922
  79de41:	57                   	push   edi
  79de42:	8d 45 fc             	lea    eax,[ebp-0x4]
  79de45:	50                   	push   eax
  79de46:	8b ce                	mov    ecx,esi
  79de48:	e8 31 fc ff ff       	call   0x79da7e
  79de4d:	8b 4d 0c             	mov    ecx,DWORD PTR [ebp+0xc]
  79de50:	3b 4d 10             	cmp    ecx,DWORD PTR [ebp+0x10]
  79de53:	75 e2                	jne    0x79de37
  79de55:	5f                   	pop    edi
  79de56:	8b 45 08             	mov    eax,DWORD PTR [ebp+0x8]
  79de59:	89 08                	mov    DWORD PTR [eax],ecx
  79de5b:	5e                   	pop    esi
  79de5c:	c9                   	leave
  79de5d:	c2 0c 00             	ret    0xc
  79de60:	8b c1                	mov    eax,ecx
  79de62:	c2 08 00             	ret    0x8
  79de65:	56                   	push   esi
  79de66:	8b f1                	mov    esi,ecx
  79de68:	e8 4f ff ff ff       	call   0x79ddbc
  79de6d:	8b c6                	mov    eax,esi
  79de6f:	5e                   	pop    esi
  79de70:	c2 08 00             	ret    0x8
  79de73:	51                   	push   ecx
  79de74:	56                   	push   esi
  79de75:	8b f1                	mov    esi,ecx
  79de77:	8b 46 04             	mov    eax,DWORD PTR [esi+0x4]
  79de7a:	8b 08                	mov    ecx,DWORD PTR [eax]
  79de7c:	50                   	push   eax
  79de7d:	51                   	push   ecx
  79de7e:	8d 44 24 0c          	lea    eax,[esp+0xc]
  79de82:	50                   	push   eax
  79de83:	8b ce                	mov    ecx,esi
  79de85:	e8 83 ff ff ff       	call   0x79de0d
  79de8a:	ff 76 04             	push   DWORD PTR [esi+0x4]
  79de8d:	e8 30 54 c6 ff       	call   0x4032c2
  79de92:	83 66 04 00          	and    DWORD PTR [esi+0x4],0x0
  79de96:	83 66 08 00          	and    DWORD PTR [esi+0x8],0x0
  79de9a:	59                   	pop    ecx
  79de9b:	5e                   	pop    esi
  79de9c:	59                   	pop    ecx
  79de9d:	c3                   	ret
  79de9e:	e9 d0 ff ff ff       	jmp    0x79de73
  79dea3:	e9 cb ff ff ff       	jmp    0x79de73
  79dea8:	56                   	push   esi
  79dea9:	8b f1                	mov    esi,ecx
  79deab:	e8 0c ff ff ff       	call   0x79ddbc
  79deb0:	8b c6                	mov    eax,esi
  79deb2:	5e                   	pop    esi
  79deb3:	c3                   	ret
  79deb4:	56                   	push   esi
  79deb5:	8b f1                	mov    esi,ecx
  79deb7:	e8 5a f8 ff ff       	call   0x79d716
  79debc:	f6 44 24 08 01       	test   BYTE PTR [esp+0x8],0x1
  79dec1:	74 07                	je     0x79deca
  79dec3:	56                   	push   esi
  79dec4:	e8 f9 53 c6 ff       	call   0x4032c2
  79dec9:	59                   	pop    ecx
  79deca:	8b c6                	mov    eax,esi
  79decc:	5e                   	pop    esi
  79decd:	c2 04 00             	ret    0x4
  79ded0:	8b 44 24 04          	mov    eax,DWORD PTR [esp+0x4]
  79ded4:	83 f8 06             	cmp    eax,0x6
  79ded7:	75 10                	jne    0x79dee9
  79ded9:	33 c0                	xor    eax,eax
  79dedb:	39 01                	cmp    DWORD PTR [ecx],eax
  79dedd:	c7 01 02 00 00 00    	mov    DWORD PTR [ecx],0x2
  79dee3:	0f 9f c0             	setg   al
  79dee6:	83 c0 07             	add    eax,0x7
  79dee9:	c2 04 00             	ret    0x4
  79deec:	ff 09                	dec    DWORD PTR [ecx]
  79deee:	8b 01                	mov    eax,DWORD PTR [ecx]
  79def0:	f7 d8                	neg    eax
  79def2:	1b c0                	sbb    eax,eax
  79def4:	83 e0 40             	and    eax,0x40
  79def7:	83 c0 09             	add    eax,0x9
  79defa:	c3                   	ret
  79defb:	83 21 00             	and    DWORD PTR [ecx],0x0
  79defe:	c3                   	ret
  79deff:	8b c1                	mov    eax,ecx
  79df01:	83 20 00             	and    DWORD PTR [eax],0x0
  79df04:	c3                   	ret
  79df05:	8d 41 34             	lea    eax,[ecx+0x34]
  79df08:	c3                   	ret
  79df09:	8b 44 24 04          	mov    eax,DWORD PTR [esp+0x4]
  79df0d:	83 61 04 00          	and    DWORD PTR [ecx+0x4],0x0
  79df11:	83 61 08 00          	and    DWORD PTR [ecx+0x8],0x0
  79df15:	89 41 0c             	mov    DWORD PTR [ecx+0xc],eax
  79df18:	c2 04 00             	ret    0x4
  79df1b:	56                   	push   esi
  79df1c:	8b f1                	mov    esi,ecx
  79df1e:	8b 4e 04             	mov    ecx,DWORD PTR [esi+0x4]
  79df21:	85 c9                	test   ecx,ecx
  79df23:	74 0f                	je     0x79df34
  79df25:	8b 01                	mov    eax,DWORD PTR [ecx]
  79df27:	6a 01                	push   0x1
  79df29:	ff 50 30             	call   DWORD PTR [eax+0x30]
  79df2c:	83 66 04 00          	and    DWORD PTR [esi+0x4],0x0
  79df30:	83 66 08 00          	and    DWORD PTR [esi+0x8],0x0
  79df34:	5e                   	pop    esi
  79df35:	c3                   	ret
  79df36:	56                   	push   esi
  79df37:	8b f1                	mov    esi,ecx
  79df39:	83 7e 04 00          	cmp    DWORD PTR [esi+0x4],0x0
  79df3d:	74 17                	je     0x79df56
  79df3f:	8b 4e 04             	mov    ecx,DWORD PTR [esi+0x4]
  79df42:	ff 74 24 08          	push   DWORD PTR [esp+0x8]
  79df46:	8b 01                	mov    eax,DWORD PTR [ecx]
  79df48:	ff 90 e8 00 00 00    	call   DWORD PTR [eax+0xe8]
  79df4e:	8b 4e 04             	mov    ecx,DWORD PTR [esi+0x4]
  79df51:	8b 01                	mov    eax,DWORD PTR [ecx]
  79df53:	ff 50 78             	call   DWORD PTR [eax+0x78]
  79df56:	5e                   	pop    esi
  79df57:	c2 04 00             	ret    0x4
  79df5a:	53                   	push   ebx
  79df5b:	8b 5c 24 08          	mov    ebx,DWORD PTR [esp+0x8]
  79df5f:	56                   	push   esi
  79df60:	8b f1                	mov    esi,ecx
  79df62:	85 db                	test   ebx,ebx
  79df64:	74 63                	je     0x79dfc9
  79df66:	83 7e 04 00          	cmp    DWORD PTR [esi+0x4],0x0
  79df6a:	75 5d                	jne    0x79dfc9
  79df6c:	83 7b 48 00          	cmp    DWORD PTR [ebx+0x48],0x0
  79df70:	74 57                	je     0x79dfc9
  79df72:	8b 0d b0 d0 1f 01    	mov    ecx,DWORD PTR ds:0x11fd0b0
  79df78:	8b 01                	mov    eax,DWORD PTR [ecx]
  79df7a:	8d 53 34             	lea    edx,[ebx+0x34]
  79df7d:	52                   	push   edx
  79df7e:	ff 50 3c             	call   DWORD PTR [eax+0x3c]
  79df81:	85 c0                	test   eax,eax
  79df83:	74 44                	je     0x79dfc9
  79df85:	8b 10                	mov    edx,DWORD PTR [eax]
  79df87:	8b c8                	mov    ecx,eax
  79df89:	ff 52 50             	call   DWORD PTR [edx+0x50]
  79df8c:	89 46 04             	mov    DWORD PTR [esi+0x4],eax
  79df8f:	85 c0                	test   eax,eax
  79df91:	74 36                	je     0x79dfc9
  79df93:	8b 10                	mov    edx,DWORD PTR [eax]
  79df95:	57                   	push   edi
  79df96:	8b c8                	mov    ecx,eax
  79df98:	ff 52 1c             	call   DWORD PTR [edx+0x1c]
  79df9b:	8b 4e 04             	mov    ecx,DWORD PTR [esi+0x4]
  79df9e:	8b 01                	mov    eax,DWORD PTR [ecx]
  79dfa0:	bf 00 01 00 00       	mov    edi,0x100
  79dfa5:	57                   	push   edi
  79dfa6:	6a 02                	push   0x2
  79dfa8:	ff 50 54             	call   DWORD PTR [eax+0x54]
  79dfab:	8b 4e 04             	mov    ecx,DWORD PTR [esi+0x4]
  79dfae:	57                   	push   edi
  79dfaf:	6a 02                	push   0x2
  79dfb1:	5a                   	pop    edx
  79dfb2:	e8 2f eb 17 00       	call   0x91cae6
  79dfb7:	8b 4e 0c             	mov    ecx,DWORD PTR [esi+0xc]
  79dfba:	ff 76 04             	push   DWORD PTR [esi+0x4]
  79dfbd:	8b 01                	mov    eax,DWORD PTR [ecx]
  79dfbf:	ff 90 f0 00 00 00    	call   DWORD PTR [eax+0xf0]
  79dfc5:	89 5e 08             	mov    DWORD PTR [esi+0x8],ebx
  79dfc8:	5f                   	pop    edi
  79dfc9:	5e                   	pop    esi
  79dfca:	5b                   	pop    ebx
  79dfcb:	c2 04 00             	ret    0x4
  79dfce:	83 7c 24 04 00       	cmp    DWORD PTR [esp+0x4],0x0
  79dfd3:	74 12                	je     0x79dfe7
  79dfd5:	8b 41 08             	mov    eax,DWORD PTR [ecx+0x8]
  79dfd8:	85 c0                	test   eax,eax
  79dfda:	74 0b                	je     0x79dfe7
  79dfdc:	3b 44 24 04          	cmp    eax,DWORD PTR [esp+0x4]
  79dfe0:	75 05                	jne    0x79dfe7
  79dfe2:	e8 34 ff ff ff       	call   0x79df1b
  79dfe7:	c2 04 00             	ret    0x4
  79dfea:	c7 01 9c e5 de 00    	mov    DWORD PTR [ecx],0xdee59c
  79dff0:	e9 26 ff ff ff       	jmp    0x79df1b
  79dff5:	32 c0                	xor    al,al
  79dff7:	c6 41 1c 01          	mov    BYTE PTR [ecx+0x1c],0x1
  79dffb:	38 44 24 04          	cmp    BYTE PTR [esp+0x4],al
  79dfff:	74 08                	je     0x79e009
  79e001:	38 41 1e             	cmp    BYTE PTR [ecx+0x1e],al
  79e004:	75 03                	jne    0x79e009
  79e006:	88 41 1c             	mov    BYTE PTR [ecx+0x1c],al
  79e009:	c2 04 00             	ret    0x4
  79e00c:	32 c0                	xor    al,al
  79e00e:	88 41 1c             	mov    BYTE PTR [ecx+0x1c],al
  79e011:	88 41 1d             	mov    BYTE PTR [ecx+0x1d],al
  79e014:	88 41 1e             	mov    BYTE PTR [ecx+0x1e],al
  79e017:	c3                   	ret
  79e018:	d9 44 24 04          	fld    DWORD PTR [esp+0x4]
  79e01c:	d9 59 18             	fstp   DWORD PTR [ecx+0x18]
  79e01f:	c2 04 00             	ret    0x4
  79e022:	d9 ee                	fldz
  79e024:	8b c1                	mov    eax,ecx
  79e026:	d9 10                	fst    DWORD PTR [eax]
  79e028:	32 c9                	xor    cl,cl
  79e02a:	d9 50 04             	fst    DWORD PTR [eax+0x4]
  79e02d:	88 48 1c             	mov    BYTE PTR [eax+0x1c],cl
  79e030:	d9 e8                	fld1
  79e032:	88 48 1d             	mov    BYTE PTR [eax+0x1d],cl
  79e035:	d9 50 14             	fst    DWORD PTR [eax+0x14]
  79e038:	88 48 1e             	mov    BYTE PTR [eax+0x1e],cl
  79e03b:	d9 50 0c             	fst    DWORD PTR [eax+0xc]
  79e03e:	d9 50 10             	fst    DWORD PTR [eax+0x10]
  79e041:	d9 58 18             	fstp   DWORD PTR [eax+0x18]
  79e044:	d9 58 08             	fstp   DWORD PTR [eax+0x8]
  79e047:	c3                   	ret
  79e048:	55                   	push   ebp
  79e049:	8b ec                	mov    ebp,esp
  79e04b:	d9 05 98 b0 d2 00    	fld    DWORD PTR ds:0xd2b098
  79e051:	53                   	push   ebx
  79e052:	56                   	push   esi
  79e053:	8b f1                	mov    esi,ecx
  79e055:	d8 1e                	fcomp  DWORD PTR [esi]
  79e057:	57                   	push   edi
  79e058:	6a 49                	push   0x49
  79e05a:	32 db                	xor    bl,bl
  79e05c:	5f                   	pop    edi
  79e05d:	df e0                	fnstsw ax
  79e05f:	f6 c4 01             	test   ah,0x1
  79e062:	74 08                	je     0x79e06c
  79e064:	88 5d 0b             	mov    BYTE PTR [ebp+0xb],bl
  79e067:	38 5d 08             	cmp    BYTE PTR [ebp+0x8],bl
  79e06a:	74 04                	je     0x79e070
  79e06c:	c6 45 0b 01          	mov    BYTE PTR [ebp+0xb],0x1
  79e070:	d9 ee                	fldz
  79e072:	38 5e 1e             	cmp    BYTE PTR [esi+0x1e],bl
  79e075:	75 60                	jne    0x79e0d7
  79e077:	d8 56 04             	fcom   DWORD PTR [esi+0x4]
  79e07a:	df e0                	fnstsw ax
  79e07c:	f6 c4 05             	test   ah,0x5
  79e07f:	7a 2e                	jp     0x79e0af
  79e081:	d8 5d 0c             	fcomp  DWORD PTR [ebp+0xc]
  79e084:	df e0                	fnstsw ax
  79e086:	f6 c4 01             	test   ah,0x1
  79e089:	75 2b                	jne    0x79e0b6
  79e08b:	d9 e8                	fld1
  79e08d:	51                   	push   ecx
  79e08e:	51                   	push   ecx
  79e08f:	d9 5c 24 04          	fstp   DWORD PTR [esp+0x4]
  79e093:	d9 45 10             	fld    DWORD PTR [ebp+0x10]
  79e096:	d8 76 04             	fdiv   DWORD PTR [esi+0x4]
  79e099:	d8 4e 10             	fmul   DWORD PTR [esi+0x10]
  79e09c:	d8 46 18             	fadd   DWORD PTR [esi+0x18]
  79e09f:	d9 5d 10             	fstp   DWORD PTR [ebp+0x10]
  79e0a2:	d9 45 10             	fld    DWORD PTR [ebp+0x10]
  79e0a5:	d9 1c 24             	fstp   DWORD PTR [esp]
  79e0a8:	e8 a0 2f d6 ff       	call   0x50104d
  79e0ad:	eb 04                	jmp    0x79e0b3
  79e0af:	dd d8                	fstp   st(0)
  79e0b1:	d9 e8                	fld1
  79e0b3:	d9 5e 18             	fstp   DWORD PTR [esi+0x18]
  79e0b6:	38 5e 1c             	cmp    BYTE PTR [esi+0x1c],bl
  79e0b9:	74 6d                	je     0x79e128
  79e0bb:	d9 46 18             	fld    DWORD PTR [esi+0x18]
  79e0be:	d9 46 08             	fld    DWORD PTR [esi+0x8]
  79e0c1:	de d9                	fcompp
  79e0c3:	df e0                	fnstsw ax
  79e0c5:	f6 c4 41             	test   ah,0x41
  79e0c8:	7a 5e                	jp     0x79e128
  79e0ca:	38 5d 0b             	cmp    BYTE PTR [ebp+0xb],bl
  79e0cd:	75 59                	jne    0x79e128
  79e0cf:	c6 46 1e 01          	mov    BYTE PTR [esi+0x1e],0x1
  79e0d3:	6a 2a                	push   0x2a
  79e0d5:	eb 50                	jmp    0x79e127
  79e0d7:	51                   	push   ecx
  79e0d8:	51                   	push   ecx
  79e0d9:	d9 5c 24 04          	fstp   DWORD PTR [esp+0x4]
  79e0dd:	d9 46 18             	fld    DWORD PTR [esi+0x18]
  79e0e0:	d9 46 14             	fld    DWORD PTR [esi+0x14]
  79e0e3:	d8 4d 10             	fmul   DWORD PTR [ebp+0x10]
  79e0e6:	d8 36                	fdiv   DWORD PTR [esi]
  79e0e8:	d8 4e 0c             	fmul   DWORD PTR [esi+0xc]
  79e0eb:	de e9                	fsubp  st(1),st
  79e0ed:	d9 5d 10             	fstp   DWORD PTR [ebp+0x10]
  79e0f0:	d9 45 10             	fld    DWORD PTR [ebp+0x10]
  79e0f3:	d9 1c 24             	fstp   DWORD PTR [esp]
  79e0f6:	e8 c8 92 ce ff       	call   0x4873c3
  79e0fb:	d9 5d 10             	fstp   DWORD PTR [ebp+0x10]
  79e0fe:	d9 45 10             	fld    DWORD PTR [ebp+0x10]
  79e101:	d9 5e 18             	fstp   DWORD PTR [esi+0x18]
  79e104:	38 5e 1c             	cmp    BYTE PTR [esi+0x1c],bl
  79e107:	74 0c                	je     0x79e115
  79e109:	d9 ee                	fldz
  79e10b:	d8 5d 10             	fcomp  DWORD PTR [ebp+0x10]
  79e10e:	df e0                	fnstsw ax
  79e110:	f6 c4 01             	test   ah,0x1
  79e113:	75 03                	jne    0x79e118
  79e115:	88 5e 1e             	mov    BYTE PTR [esi+0x1e],bl
  79e118:	38 5d 0b             	cmp    BYTE PTR [ebp+0xb],bl
  79e11b:	74 03                	je     0x79e120
  79e11d:	88 5e 1e             	mov    BYTE PTR [esi+0x1e],bl
  79e120:	38 5e 1e             	cmp    BYTE PTR [esi+0x1e],bl
  79e123:	75 03                	jne    0x79e128
  79e125:	6a 2b                	push   0x2b
  79e127:	5f                   	pop    edi
  79e128:	8b c7                	mov    eax,edi
  79e12a:	5f                   	pop    edi
  79e12b:	88 5e 1c             	mov    BYTE PTR [esi+0x1c],bl
  79e12e:	5e                   	pop    esi
  79e12f:	5b                   	pop    ebx
  79e130:	5d                   	pop    ebp
  79e131:	c2 0c 00             	ret    0xc
  79e134:	55                   	push   ebp
  79e135:	8b ec                	mov    ebp,esp
  79e137:	d9 45 08             	fld    DWORD PTR [ebp+0x8]
  79e13a:	d9 19                	fstp   DWORD PTR [ecx]
  79e13c:	d9 45 0c             	fld    DWORD PTR [ebp+0xc]
  79e13f:	d9 59 04             	fstp   DWORD PTR [ecx+0x4]
  79e142:	d9 45 10             	fld    DWORD PTR [ebp+0x10]
  79e145:	d9 59 08             	fstp   DWORD PTR [ecx+0x8]
  79e148:	d9 45 14             	fld    DWORD PTR [ebp+0x14]
  79e14b:	d9 59 0c             	fstp   DWORD PTR [ecx+0xc]
  79e14e:	d9 45 18             	fld    DWORD PTR [ebp+0x18]
  79e151:	d9 59 10             	fstp   DWORD PTR [ecx+0x10]
  79e154:	5d                   	pop    ebp
  79e155:	c2 14 00             	ret    0x14
  79e158:	8b 81 90 01 00 00    	mov    eax,DWORD PTR [ecx+0x190]
  79e15e:	c3                   	ret
  79e15f:	8b 81 94 01 00 00    	mov    eax,DWORD PTR [ecx+0x194]
  79e165:	c3                   	ret
  79e166:	8b 81 98 01 00 00    	mov    eax,DWORD PTR [ecx+0x198]
  79e16c:	c3                   	ret
  79e16d:	8b 81 9c 01 00 00    	mov    eax,DWORD PTR [ecx+0x19c]
  79e173:	c3                   	ret
  79e174:	8b 81 a0 01 00 00    	mov    eax,DWORD PTR [ecx+0x1a0]
  79e17a:	c3                   	ret
  79e17b:	8b 81 a4 01 00 00    	mov    eax,DWORD PTR [ecx+0x1a4]
  79e181:	c3                   	ret
  79e182:	8b 81 a8 01 00 00    	mov    eax,DWORD PTR [ecx+0x1a8]
  79e188:	c3                   	ret
  79e189:	8b c1                	mov    eax,ecx
  79e18b:	c7 00 0c 25 e4 00    	mov    DWORD PTR [eax],0xe4250c
  79e191:	c3                   	ret
  79e192:	32 c0                	xor    al,al
  79e194:	c3                   	ret
  79e195:	d9 44 24 04          	fld    DWORD PTR [esp+0x4]
  79e199:	51                   	push   ecx
  79e19a:	d9 1c 24             	fstp   DWORD PTR [esp]
  79e19d:	e8 8f eb 18 00       	call   0x92cd31
  79e1a2:	c2 08 00             	ret    0x8
  79e1a5:	8b 41 10             	mov    eax,DWORD PTR [ecx+0x10]
  79e1a8:	8d 48 74             	lea    ecx,[eax+0x74]
  79e1ab:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e1ad:	ff 60 14             	jmp    DWORD PTR [eax+0x14]
  79e1b0:	8b 49 28             	mov    ecx,DWORD PTR [ecx+0x28]
  79e1b3:	85 c9                	test   ecx,ecx
  79e1b5:	74 0c                	je     0x79e1c3
  79e1b7:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e1b9:	ff 50 18             	call   DWORD PTR [eax+0x18]
  79e1bc:	84 c0                	test   al,al
  79e1be:	74 03                	je     0x79e1c3
  79e1c0:	32 c0                	xor    al,al
  79e1c2:	c3                   	ret
  79e1c3:	b0 01                	mov    al,0x1
  79e1c5:	c3                   	ret
  79e1c6:	8b 81 80 01 00 00    	mov    eax,DWORD PTR [ecx+0x180]
  79e1cc:	8b 80 84 00 00 00    	mov    eax,DWORD PTR [eax+0x84]
  79e1d2:	c3                   	ret
  79e1d3:	8d 81 a0 01 00 00    	lea    eax,[ecx+0x1a0]
  79e1d9:	83 38 00             	cmp    DWORD PTR [eax],0x0
  79e1dc:	75 04                	jne    0x79e1e2
  79e1de:	33 c0                	xor    eax,eax
  79e1e0:	40                   	inc    eax
  79e1e1:	c3                   	ret
  79e1e2:	8b 00                	mov    eax,DWORD PTR [eax]
  79e1e4:	8b 10                	mov    edx,DWORD PTR [eax]
  79e1e6:	8b c8                	mov    ecx,eax
  79e1e8:	ff 62 1c             	jmp    DWORD PTR [edx+0x1c]
  79e1eb:	56                   	push   esi
  79e1ec:	8b f1                	mov    esi,ecx
  79e1ee:	83 be a0 01 00 00 00 	cmp    DWORD PTR [esi+0x1a0],0x0
  79e1f5:	74 39                	je     0x79e230
  79e1f7:	8b 8e a0 01 00 00    	mov    ecx,DWORD PTR [esi+0x1a0]
  79e1fd:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e1ff:	ff 50 1c             	call   DWORD PTR [eax+0x1c]
  79e202:	39 44 24 08          	cmp    DWORD PTR [esp+0x8],eax
  79e206:	75 28                	jne    0x79e230
  79e208:	8d 8e 70 01 00 00    	lea    ecx,[esi+0x170]
  79e20e:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e210:	ff 50 28             	call   DWORD PTR [eax+0x28]
  79e213:	84 c0                	test   al,al
  79e215:	74 19                	je     0x79e230
  79e217:	80 7c 24 0c 00       	cmp    BYTE PTR [esp+0xc],0x0
  79e21c:	8b 8e a0 01 00 00    	mov    ecx,DWORD PTR [esi+0x1a0]
  79e222:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e224:	74 05                	je     0x79e22b
  79e226:	ff 50 20             	call   DWORD PTR [eax+0x20]
  79e229:	eb 07                	jmp    0x79e232
  79e22b:	ff 50 24             	call   DWORD PTR [eax+0x24]
  79e22e:	eb 02                	jmp    0x79e232
  79e230:	d9 e8                	fld1
  79e232:	5e                   	pop    esi
  79e233:	c2 08 00             	ret    0x8
  79e236:	55                   	push   ebp
  79e237:	8b ec                	mov    ebp,esp
  79e239:	56                   	push   esi
  79e23a:	8b f1                	mov    esi,ecx
  79e23c:	8b 4d 08             	mov    ecx,DWORD PTR [ebp+0x8]
  79e23f:	85 c9                	test   ecx,ecx
  79e241:	74 2c                	je     0x79e26f
  79e243:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e245:	8d 55 08             	lea    edx,[ebp+0x8]
  79e248:	52                   	push   edx
  79e249:	ff 50 18             	call   DWORD PTR [eax+0x18]
  79e24c:	50                   	push   eax
  79e24d:	8d 8e 8c 01 00 00    	lea    ecx,[esi+0x18c]
  79e253:	e8 e4 33 d6 ff       	call   0x50163c
  79e258:	8b 45 08             	mov    eax,DWORD PTR [ebp+0x8]
  79e25b:	85 c0                	test   eax,eax
  79e25d:	74 23                	je     0x79e282
  79e25f:	ff 08                	dec    DWORD PTR [eax]
  79e261:	83 38 00             	cmp    DWORD PTR [eax],0x0
  79e264:	75 1c                	jne    0x79e282
  79e266:	50                   	push   eax
  79e267:	e8 56 50 c6 ff       	call   0x4032c2
  79e26c:	59                   	pop    ecx
  79e26d:	eb 13                	jmp    0x79e282
  79e26f:	83 65 08 00          	and    DWORD PTR [ebp+0x8],0x0
  79e273:	8d 45 08             	lea    eax,[ebp+0x8]
  79e276:	50                   	push   eax
  79e277:	8d 8e 8c 01 00 00    	lea    ecx,[esi+0x18c]
  79e27d:	e8 ba 33 d6 ff       	call   0x50163c
  79e282:	5e                   	pop    esi
  79e283:	5d                   	pop    ebp
  79e284:	c2 04 00             	ret    0x4
  79e287:	8b 81 8c 01 00 00    	mov    eax,DWORD PTR [ecx+0x18c]
  79e28d:	85 c0                	test   eax,eax
  79e28f:	74 04                	je     0x79e295
  79e291:	8b 40 04             	mov    eax,DWORD PTR [eax+0x4]
  79e294:	c3                   	ret
  79e295:	33 c0                	xor    eax,eax
  79e297:	c3                   	ret
  79e298:	55                   	push   ebp
  79e299:	8b ec                	mov    ebp,esp
  79e29b:	53                   	push   ebx
  79e29c:	56                   	push   esi
  79e29d:	57                   	push   edi
  79e29e:	ff 75 08             	push   DWORD PTR [ebp+0x8]
  79e2a1:	8b f9                	mov    edi,ecx
  79e2a3:	8d 9f 90 fe ff ff    	lea    ebx,[edi-0x170]
  79e2a9:	8b cb                	mov    ecx,ebx
  79e2ab:	e8 86 ff ff ff       	call   0x79e236
  79e2b0:	8b 4d 0c             	mov    ecx,DWORD PTR [ebp+0xc]
  79e2b3:	e8 88 a0 d5 ff       	call   0x4f8340
  79e2b8:	8b 30                	mov    esi,DWORD PTR [eax]
  79e2ba:	89 45 08             	mov    DWORD PTR [ebp+0x8],eax
  79e2bd:	8b 07                	mov    eax,DWORD PTR [edi]
  79e2bf:	8b cf                	mov    ecx,edi
  79e2c1:	83 c6 10             	add    esi,0x10
  79e2c4:	ff 50 30             	call   DWORD PTR [eax+0x30]
  79e2c7:	8b 4d 08             	mov    ecx,DWORD PTR [ebp+0x8]
  79e2ca:	50                   	push   eax
  79e2cb:	53                   	push   ebx
  79e2cc:	ff 16                	call   DWORD PTR [esi]
  79e2ce:	5f                   	pop    edi
  79e2cf:	5e                   	pop    esi
  79e2d0:	5b                   	pop    ebx
  79e2d1:	5d                   	pop    ebp
  79e2d2:	c2 08 00             	ret    0x8
  79e2d5:	56                   	push   esi
  79e2d6:	8b f1                	mov    esi,ecx
  79e2d8:	8b 06                	mov    eax,DWORD PTR [esi]
  79e2da:	ff 50 2c             	call   DWORD PTR [eax+0x2c]
  79e2dd:	81 c6 90 fe ff ff    	add    esi,0xfffffe90
  79e2e3:	6a 00                	push   0x0
  79e2e5:	8b ce                	mov    ecx,esi
  79e2e7:	e8 4a ff ff ff       	call   0x79e236
  79e2ec:	8b 4c 24 0c          	mov    ecx,DWORD PTR [esp+0xc]
  79e2f0:	e8 4b a0 d5 ff       	call   0x4f8340
  79e2f5:	8b 10                	mov    edx,DWORD PTR [eax]
  79e2f7:	56                   	push   esi
  79e2f8:	8b c8                	mov    ecx,eax
  79e2fa:	ff 52 18             	call   DWORD PTR [edx+0x18]
  79e2fd:	5e                   	pop    esi
  79e2fe:	c2 08 00             	ret    0x8
  79e301:	6a 14                	push   0x14
  79e303:	b8 df f0 c4 00       	mov    eax,0xc4f0df
  79e308:	e8 1a fc 10 00       	call   0x8adf27
  79e30d:	8b f1                	mov    esi,ecx
  79e30f:	80 7e 14 00          	cmp    BYTE PTR [esi+0x14],0x0
  79e313:	0f 85 1e 01 00 00    	jne    0x79e437
  79e319:	8b 46 20             	mov    eax,DWORD PTR [esi+0x20]
  79e31c:	8b 4e 28             	mov    ecx,DWORD PTR [esi+0x28]
  79e31f:	8b 5e 24             	mov    ebx,DWORD PTR [esi+0x24]
  79e322:	8b 7e 2c             	mov    edi,DWORD PTR [esi+0x2c]
  79e325:	89 45 f0             	mov    DWORD PTR [ebp-0x10],eax
  79e328:	8b 46 30             	mov    eax,DWORD PTR [esi+0x30]
  79e32b:	89 45 ec             	mov    DWORD PTR [ebp-0x14],eax
  79e32e:	8b 46 34             	mov    eax,DWORD PTR [esi+0x34]
  79e331:	89 45 e8             	mov    DWORD PTR [ebp-0x18],eax
  79e334:	8b 46 38             	mov    eax,DWORD PTR [esi+0x38]
  79e337:	89 45 e0             	mov    DWORD PTR [ebp-0x20],eax
  79e33a:	85 c9                	test   ecx,ecx
  79e33c:	74 10                	je     0x79e34e
  79e33e:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e340:	ff 50 18             	call   DWORD PTR [eax+0x18]
  79e343:	84 c0                	test   al,al
  79e345:	74 07                	je     0x79e34e
  79e347:	32 c0                	xor    al,al
  79e349:	e9 eb 00 00 00       	jmp    0x79e439
  79e34e:	85 ff                	test   edi,edi
  79e350:	74 24                	je     0x79e376
  79e352:	8b 0d 28 f6 16 01    	mov    ecx,DWORD PTR ds:0x116f628
  79e358:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e35a:	ff 90 58 01 00 00    	call   DWORD PTR [eax+0x158]
  79e360:	84 c0                	test   al,al
  79e362:	74 0b                	je     0x79e36f
  79e364:	8b 07                	mov    eax,DWORD PTR [edi]
  79e366:	8b cf                	mov    ecx,edi
  79e368:	ff 50 1c             	call   DWORD PTR [eax+0x1c]
  79e36b:	85 c0                	test   eax,eax
  79e36d:	7e d8                	jle    0x79e347
  79e36f:	8b 07                	mov    eax,DWORD PTR [edi]
  79e371:	8b cf                	mov    ecx,edi
  79e373:	ff 50 10             	call   DWORD PTR [eax+0x10]
  79e376:	85 db                	test   ebx,ebx
  79e378:	74 07                	je     0x79e381
  79e37a:	8b 03                	mov    eax,DWORD PTR [ebx]
  79e37c:	8b cb                	mov    ecx,ebx
  79e37e:	ff 50 10             	call   DWORD PTR [eax+0x10]
  79e381:	8b 4d f0             	mov    ecx,DWORD PTR [ebp-0x10]
  79e384:	85 c9                	test   ecx,ecx
  79e386:	74 05                	je     0x79e38d
  79e388:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e38a:	ff 50 10             	call   DWORD PTR [eax+0x10]
  79e38d:	8b 4d ec             	mov    ecx,DWORD PTR [ebp-0x14]
  79e390:	85 c9                	test   ecx,ecx
  79e392:	74 05                	je     0x79e399
  79e394:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e396:	ff 50 10             	call   DWORD PTR [eax+0x10]
  79e399:	8b 4d e8             	mov    ecx,DWORD PTR [ebp-0x18]
  79e39c:	85 c9                	test   ecx,ecx
  79e39e:	74 05                	je     0x79e3a5
  79e3a0:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e3a2:	ff 50 10             	call   DWORD PTR [eax+0x10]
  79e3a5:	8b 4d e0             	mov    ecx,DWORD PTR [ebp-0x20]
  79e3a8:	85 c9                	test   ecx,ecx
  79e3aa:	74 05                	je     0x79e3b1
  79e3ac:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e3ae:	ff 50 10             	call   DWORD PTR [eax+0x10]
  79e3b1:	8b 0d 28 f6 16 01    	mov    ecx,DWORD PTR ds:0x116f628
  79e3b7:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e3b9:	ff 90 58 01 00 00    	call   DWORD PTR [eax+0x158]
  79e3bf:	84 c0                	test   al,al
  79e3c1:	74 70                	je     0x79e433
  79e3c3:	8d 8e 90 fe ff ff    	lea    ecx,[esi-0x170]
  79e3c9:	e8 b9 fe ff ff       	call   0x79e287
  79e3ce:	85 c0                	test   eax,eax
  79e3d0:	74 61                	je     0x79e433
  79e3d2:	e8 b0 fe ff ff       	call   0x79e287
  79e3d7:	8b 10                	mov    edx,DWORD PTR [eax]
  79e3d9:	8b c8                	mov    ecx,eax
  79e3db:	ff 52 60             	call   DWORD PTR [edx+0x60]
  79e3de:	8b f8                	mov    edi,eax
  79e3e0:	8b 46 10             	mov    eax,DWORD PTR [esi+0x10]
  79e3e3:	8b 80 84 00 00 00    	mov    eax,DWORD PTR [eax+0x84]
  79e3e9:	6a 54                	push   0x54
  79e3eb:	89 45 e4             	mov    DWORD PTR [ebp-0x1c],eax
  79e3ee:	c6 45 e8 01          	mov    BYTE PTR [ebp-0x18],0x1
  79e3f2:	e8 a5 4e c6 ff       	call   0x40329c
  79e3f7:	59                   	pop    ecx
  79e3f8:	89 45 e0             	mov    DWORD PTR [ebp-0x20],eax
  79e3fb:	33 c9                	xor    ecx,ecx
  79e3fd:	89 4d fc             	mov    DWORD PTR [ebp-0x4],ecx
  79e400:	3b c1                	cmp    eax,ecx
  79e402:	74 19                	je     0x79e41d
  79e404:	d9 ee                	fldz
  79e406:	51                   	push   ecx
  79e407:	d9 1c 24             	fstp   DWORD PTR [esp]
  79e40a:	8d 55 e4             	lea    edx,[ebp-0x1c]
  79e40d:	6a 08                	push   0x8
  79e40f:	52                   	push   edx
  79e410:	51                   	push   ecx
  79e411:	6a 2b                	push   0x2b
  79e413:	51                   	push   ecx
  79e414:	8b c8                	mov    ecx,eax
  79e416:	e8 48 2b df ff       	call   0x590f63
  79e41b:	eb 02                	jmp    0x79e41f
  79e41d:	33 c0                	xor    eax,eax
  79e41f:	8b 0d 90 e3 16 01    	mov    ecx,DWORD PTR ds:0x116e390
  79e425:	8b 11                	mov    edx,DWORD PTR [ecx]
  79e427:	83 4d fc ff          	or     DWORD PTR [ebp-0x4],0xffffffff
  79e42b:	50                   	push   eax
  79e42c:	57                   	push   edi
  79e42d:	ff 92 98 00 00 00    	call   DWORD PTR [edx+0x98]
  79e433:	c6 46 14 01          	mov    BYTE PTR [esi+0x14],0x1
  79e437:	b0 01                	mov    al,0x1
  79e439:	e8 c1 fb 10 00       	call   0x8adfff
  79e43e:	c3                   	ret
  79e43f:	6a 14                	push   0x14
  79e441:	b8 04 f1 c4 00       	mov    eax,0xc4f104
  79e446:	e8 dc fa 10 00       	call   0x8adf27
  79e44b:	8b f1                	mov    esi,ecx
  79e44d:	80 7e 14 00          	cmp    BYTE PTR [esi+0x14],0x0
  79e451:	0f 84 f6 00 00 00    	je     0x79e54d
  79e457:	8b 46 28             	mov    eax,DWORD PTR [esi+0x28]
  79e45a:	8b 4e 24             	mov    ecx,DWORD PTR [esi+0x24]
  79e45d:	8b 5e 20             	mov    ebx,DWORD PTR [esi+0x20]
  79e460:	8b 7e 2c             	mov    edi,DWORD PTR [esi+0x2c]
  79e463:	89 45 e0             	mov    DWORD PTR [ebp-0x20],eax
  79e466:	8b 46 30             	mov    eax,DWORD PTR [esi+0x30]
  79e469:	89 45 f0             	mov    DWORD PTR [ebp-0x10],eax
  79e46c:	8b 46 34             	mov    eax,DWORD PTR [esi+0x34]
  79e46f:	89 45 ec             	mov    DWORD PTR [ebp-0x14],eax
  79e472:	8b 46 38             	mov    eax,DWORD PTR [esi+0x38]
  79e475:	89 45 e8             	mov    DWORD PTR [ebp-0x18],eax
  79e478:	85 c9                	test   ecx,ecx
  79e47a:	74 05                	je     0x79e481
  79e47c:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e47e:	ff 50 14             	call   DWORD PTR [eax+0x14]
  79e481:	85 ff                	test   edi,edi
  79e483:	74 07                	je     0x79e48c
  79e485:	8b 07                	mov    eax,DWORD PTR [edi]
  79e487:	8b cf                	mov    ecx,edi
  79e489:	ff 50 14             	call   DWORD PTR [eax+0x14]
  79e48c:	85 db                	test   ebx,ebx
  79e48e:	74 07                	je     0x79e497
  79e490:	8b 03                	mov    eax,DWORD PTR [ebx]
  79e492:	8b cb                	mov    ecx,ebx
  79e494:	ff 50 14             	call   DWORD PTR [eax+0x14]
  79e497:	8b 4d f0             	mov    ecx,DWORD PTR [ebp-0x10]
  79e49a:	85 c9                	test   ecx,ecx
  79e49c:	74 05                	je     0x79e4a3
  79e49e:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e4a0:	ff 50 14             	call   DWORD PTR [eax+0x14]
  79e4a3:	8b 4d ec             	mov    ecx,DWORD PTR [ebp-0x14]
  79e4a6:	85 c9                	test   ecx,ecx
  79e4a8:	74 05                	je     0x79e4af
  79e4aa:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e4ac:	ff 50 14             	call   DWORD PTR [eax+0x14]
  79e4af:	8b 4d e8             	mov    ecx,DWORD PTR [ebp-0x18]
  79e4b2:	85 c9                	test   ecx,ecx
  79e4b4:	74 05                	je     0x79e4bb
  79e4b6:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e4b8:	ff 50 14             	call   DWORD PTR [eax+0x14]
  79e4bb:	8b 4d e0             	mov    ecx,DWORD PTR [ebp-0x20]
  79e4be:	85 c9                	test   ecx,ecx
  79e4c0:	74 05                	je     0x79e4c7
  79e4c2:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e4c4:	ff 50 10             	call   DWORD PTR [eax+0x10]
  79e4c7:	8b 0d 28 f6 16 01    	mov    ecx,DWORD PTR ds:0x116f628
  79e4cd:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e4cf:	ff 90 58 01 00 00    	call   DWORD PTR [eax+0x158]
  79e4d5:	84 c0                	test   al,al
  79e4d7:	74 70                	je     0x79e549
  79e4d9:	8d 8e 90 fe ff ff    	lea    ecx,[esi-0x170]
  79e4df:	e8 a3 fd ff ff       	call   0x79e287
  79e4e4:	85 c0                	test   eax,eax
  79e4e6:	74 61                	je     0x79e549
  79e4e8:	e8 9a fd ff ff       	call   0x79e287
  79e4ed:	8b 10                	mov    edx,DWORD PTR [eax]
  79e4ef:	8b c8                	mov    ecx,eax
  79e4f1:	ff 52 60             	call   DWORD PTR [edx+0x60]
  79e4f4:	8b f8                	mov    edi,eax
  79e4f6:	8b 46 10             	mov    eax,DWORD PTR [esi+0x10]
  79e4f9:	8b 80 84 00 00 00    	mov    eax,DWORD PTR [eax+0x84]
  79e4ff:	6a 54                	push   0x54
  79e501:	89 45 e4             	mov    DWORD PTR [ebp-0x1c],eax
  79e504:	c6 45 e8 00          	mov    BYTE PTR [ebp-0x18],0x0
  79e508:	e8 8f 4d c6 ff       	call   0x40329c
  79e50d:	59                   	pop    ecx
  79e50e:	89 45 e0             	mov    DWORD PTR [ebp-0x20],eax
  79e511:	33 c9                	xor    ecx,ecx
  79e513:	89 4d fc             	mov    DWORD PTR [ebp-0x4],ecx
  79e516:	3b c1                	cmp    eax,ecx
  79e518:	74 19                	je     0x79e533
  79e51a:	d9 ee                	fldz
  79e51c:	51                   	push   ecx
  79e51d:	d9 1c 24             	fstp   DWORD PTR [esp]
  79e520:	8d 55 e4             	lea    edx,[ebp-0x1c]
  79e523:	6a 08                	push   0x8
  79e525:	52                   	push   edx
  79e526:	51                   	push   ecx
  79e527:	6a 2b                	push   0x2b
  79e529:	51                   	push   ecx
  79e52a:	8b c8                	mov    ecx,eax
  79e52c:	e8 32 2a df ff       	call   0x590f63
  79e531:	eb 02                	jmp    0x79e535
  79e533:	33 c0                	xor    eax,eax
  79e535:	8b 0d 90 e3 16 01    	mov    ecx,DWORD PTR ds:0x116e390
  79e53b:	8b 11                	mov    edx,DWORD PTR [ecx]
  79e53d:	83 4d fc ff          	or     DWORD PTR [ebp-0x4],0xffffffff
  79e541:	50                   	push   eax
  79e542:	57                   	push   edi
  79e543:	ff 92 98 00 00 00    	call   DWORD PTR [edx+0x98]
  79e549:	c6 46 14 00          	mov    BYTE PTR [esi+0x14],0x0
  79e54d:	e8 ad fa 10 00       	call   0x8adfff
  79e552:	c3                   	ret
  79e553:	55                   	push   ebp
  79e554:	8b ec                	mov    ebp,esp
  79e556:	83 7d 08 00          	cmp    DWORD PTR [ebp+0x8],0x0
  79e55a:	56                   	push   esi
  79e55b:	8b f1                	mov    esi,ecx
  79e55d:	0f 85 0e 01 00 00    	jne    0x79e671
  79e563:	8b 45 0c             	mov    eax,DWORD PTR [ebp+0xc]
  79e566:	83 e8 2a             	sub    eax,0x2a
  79e569:	53                   	push   ebx
  79e56a:	57                   	push   edi
  79e56b:	0f 84 8a 00 00 00    	je     0x79e5fb
  79e571:	48                   	dec    eax
  79e572:	0f 85 f7 00 00 00    	jne    0x79e66f
  79e578:	8b 0d 28 f6 16 01    	mov    ecx,DWORD PTR ds:0x116f628
  79e57e:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e580:	ff 90 58 01 00 00    	call   DWORD PTR [eax+0x158]
  79e586:	84 c0                	test   al,al
  79e588:	0f 85 e1 00 00 00    	jne    0x79e66f
  79e58e:	8b 5d 14             	mov    ebx,DWORD PTR [ebp+0x14]
  79e591:	8b 46 08             	mov    eax,DWORD PTR [esi+0x8]
  79e594:	8b 0b                	mov    ecx,DWORD PTR [ebx]
  79e596:	3b 88 84 00 00 00    	cmp    ecx,DWORD PTR [eax+0x84]
  79e59c:	0f 85 cd 00 00 00    	jne    0x79e66f
  79e5a2:	8b 0d b4 d0 1f 01    	mov    ecx,DWORD PTR ds:0x11fd0b4
  79e5a8:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e5aa:	ff 50 30             	call   DWORD PTR [eax+0x30]
  79e5ad:	8d 8e 88 fe ff ff    	lea    ecx,[esi-0x178]
  79e5b3:	8b f8                	mov    edi,eax
  79e5b5:	e8 cd fc ff ff       	call   0x79e287
  79e5ba:	85 ff                	test   edi,edi
  79e5bc:	0f 84 ad 00 00 00    	je     0x79e66f
  79e5c2:	85 c0                	test   eax,eax
  79e5c4:	0f 84 a5 00 00 00    	je     0x79e66f
  79e5ca:	8b 10                	mov    edx,DWORD PTR [eax]
  79e5cc:	8b c8                	mov    ecx,eax
  79e5ce:	ff 52 60             	call   DWORD PTR [edx+0x60]
  79e5d1:	8b 17                	mov    edx,DWORD PTR [edi]
  79e5d3:	8b cf                	mov    ecx,edi
  79e5d5:	89 45 14             	mov    DWORD PTR [ebp+0x14],eax
  79e5d8:	ff 52 60             	call   DWORD PTR [edx+0x60]
  79e5db:	8b 4d 14             	mov    ecx,DWORD PTR [ebp+0x14]
  79e5de:	3b c1                	cmp    eax,ecx
  79e5e0:	0f 85 89 00 00 00    	jne    0x79e66f
  79e5e6:	80 7b 04 00          	cmp    BYTE PTR [ebx+0x4],0x0
  79e5ea:	8d 4e f8             	lea    ecx,[esi-0x8]
  79e5ed:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e5ef:	74 05                	je     0x79e5f6
  79e5f1:	ff 50 28             	call   DWORD PTR [eax+0x28]
  79e5f4:	eb 79                	jmp    0x79e66f
  79e5f6:	ff 50 2c             	call   DWORD PTR [eax+0x2c]
  79e5f9:	eb 74                	jmp    0x79e66f
  79e5fb:	8b 0d 28 f6 16 01    	mov    ecx,DWORD PTR ds:0x116f628
  79e601:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e603:	ff 90 58 01 00 00    	call   DWORD PTR [eax+0x158]
  79e609:	84 c0                	test   al,al
  79e60b:	74 62                	je     0x79e66f
  79e60d:	8d 5e f8             	lea    ebx,[esi-0x8]
  79e610:	8b 03                	mov    eax,DWORD PTR [ebx]
  79e612:	8b cb                	mov    ecx,ebx
  79e614:	ff 50 34             	call   DWORD PTR [eax+0x34]
  79e617:	84 c0                	test   al,al
  79e619:	74 54                	je     0x79e66f
  79e61b:	8b 7d 14             	mov    edi,DWORD PTR [ebp+0x14]
  79e61e:	85 ff                	test   edi,edi
  79e620:	74 4d                	je     0x79e66f
  79e622:	8d 8e 88 fe ff ff    	lea    ecx,[esi-0x178]
  79e628:	e8 5a fc ff ff       	call   0x79e287
  79e62d:	85 c0                	test   eax,eax
  79e62f:	74 3e                	je     0x79e66f
  79e631:	8b 10                	mov    edx,DWORD PTR [eax]
  79e633:	8b c8                	mov    ecx,eax
  79e635:	ff 52 60             	call   DWORD PTR [edx+0x60]
  79e638:	0f b6 4f 03          	movzx  ecx,BYTE PTR [edi+0x3]
  79e63c:	3b c8                	cmp    ecx,eax
  79e63e:	75 2f                	jne    0x79e66f
  79e640:	80 7f 08 00          	cmp    BYTE PTR [edi+0x8],0x0
  79e644:	8b 76 18             	mov    esi,DWORD PTR [esi+0x18]
  79e647:	74 26                	je     0x79e66f
  79e649:	85 f6                	test   esi,esi
  79e64b:	74 22                	je     0x79e66f
  79e64d:	8b 03                	mov    eax,DWORD PTR [ebx]
  79e64f:	8b cb                	mov    ecx,ebx
  79e651:	ff 50 28             	call   DWORD PTR [eax+0x28]
  79e654:	84 c0                	test   al,al
  79e656:	74 17                	je     0x79e66f
  79e658:	0f b7 0f             	movzx  ecx,WORD PTR [edi]
  79e65b:	8b 06                	mov    eax,DWORD PTR [esi]
  79e65d:	89 4d 14             	mov    DWORD PTR [ebp+0x14],ecx
  79e660:	51                   	push   ecx
  79e661:	8b ce                	mov    ecx,esi
  79e663:	db 45 14             	fild   DWORD PTR [ebp+0x14]
  79e666:	d9 1c 24             	fstp   DWORD PTR [esp]
  79e669:	ff 77 0c             	push   DWORD PTR [edi+0xc]
  79e66c:	ff 50 1c             	call   DWORD PTR [eax+0x1c]
  79e66f:	5f                   	pop    edi
  79e670:	5b                   	pop    ebx
  79e671:	5e                   	pop    esi
  79e672:	5d                   	pop    ebp
  79e673:	c2 10 00             	ret    0x10
  79e676:	81 c1 90 fe ff ff    	add    ecx,0xfffffe90
  79e67c:	e8 06 fc ff ff       	call   0x79e287
  79e681:	85 c0                	test   eax,eax
  79e683:	75 04                	jne    0x79e689
  79e685:	83 c8 ff             	or     eax,0xffffffff
  79e688:	c3                   	ret
  79e689:	e8 f9 fb ff ff       	call   0x79e287
  79e68e:	8b 10                	mov    edx,DWORD PTR [eax]
  79e690:	8b c8                	mov    ecx,eax
  79e692:	ff 62 60             	jmp    DWORD PTR [edx+0x60]
  79e695:	55                   	push   ebp
  79e696:	8b ec                	mov    ebp,esp
  79e698:	56                   	push   esi
  79e699:	ff 75 0c             	push   DWORD PTR [ebp+0xc]
  79e69c:	8b f1                	mov    esi,ecx
  79e69e:	8d 45 0c             	lea    eax,[ebp+0xc]
  79e6a1:	50                   	push   eax
  79e6a2:	8d 4e 38             	lea    ecx,[esi+0x38]
  79e6a5:	e8 74 08 00 00       	call   0x79ef1e
  79e6aa:	8b 45 0c             	mov    eax,DWORD PTR [ebp+0xc]
  79e6ad:	3b 46 3c             	cmp    eax,DWORD PTR [esi+0x3c]
  79e6b0:	5e                   	pop    esi
  79e6b1:	75 04                	jne    0x79e6b7
  79e6b3:	33 c0                	xor    eax,eax
  79e6b5:	eb 0b                	jmp    0x79e6c2
  79e6b7:	8b 48 28             	mov    ecx,DWORD PTR [eax+0x28]
  79e6ba:	ff 75 08             	push   DWORD PTR [ebp+0x8]
  79e6bd:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e6bf:	ff 50 0c             	call   DWORD PTR [eax+0xc]
  79e6c2:	5d                   	pop    ebp
  79e6c3:	c2 08 00             	ret    0x8
  79e6c6:	6a 40                	push   0x40
  79e6c8:	b8 31 f1 c4 00       	mov    eax,0xc4f131
  79e6cd:	e8 be f8 10 00       	call   0x8adf90
  79e6d2:	a1 38 ab d3 00       	mov    eax,ds:0xd3ab38
  79e6d7:	8b f1                	mov    esi,ecx
  79e6d9:	8b 16                	mov    edx,DWORD PTR [esi]
  79e6db:	50                   	push   eax
  79e6dc:	50                   	push   eax
  79e6dd:	ff 52 50             	call   DWORD PTR [edx+0x50]
  79e6e0:	8b 16                	mov    edx,DWORD PTR [esi]
  79e6e2:	89 86 90 01 00 00    	mov    DWORD PTR [esi+0x190],eax
  79e6e8:	a1 48 ab d3 00       	mov    eax,ds:0xd3ab48
  79e6ed:	50                   	push   eax
  79e6ee:	50                   	push   eax
  79e6ef:	8b ce                	mov    ecx,esi
  79e6f1:	ff 52 50             	call   DWORD PTR [edx+0x50]
  79e6f4:	8b 16                	mov    edx,DWORD PTR [esi]
  79e6f6:	89 86 94 01 00 00    	mov    DWORD PTR [esi+0x194],eax
  79e6fc:	a1 58 ab d3 00       	mov    eax,ds:0xd3ab58
  79e701:	50                   	push   eax
  79e702:	50                   	push   eax
  79e703:	8b ce                	mov    ecx,esi
  79e705:	ff 52 50             	call   DWORD PTR [edx+0x50]
  79e708:	8b 16                	mov    edx,DWORD PTR [esi]
  79e70a:	89 86 98 01 00 00    	mov    DWORD PTR [esi+0x198],eax
  79e710:	a1 68 ab d3 00       	mov    eax,ds:0xd3ab68
  79e715:	50                   	push   eax
  79e716:	50                   	push   eax
  79e717:	8b ce                	mov    ecx,esi
  79e719:	ff 52 50             	call   DWORD PTR [edx+0x50]
  79e71c:	8b 16                	mov    edx,DWORD PTR [esi]
  79e71e:	89 86 9c 01 00 00    	mov    DWORD PTR [esi+0x19c],eax
  79e724:	a1 88 ab d3 00       	mov    eax,ds:0xd3ab88
  79e729:	50                   	push   eax
  79e72a:	50                   	push   eax
  79e72b:	8b ce                	mov    ecx,esi
  79e72d:	ff 52 50             	call   DWORD PTR [edx+0x50]
  79e730:	8b 16                	mov    edx,DWORD PTR [esi]
  79e732:	89 86 a0 01 00 00    	mov    DWORD PTR [esi+0x1a0],eax
  79e738:	a1 98 ab d3 00       	mov    eax,ds:0xd3ab98
  79e73d:	50                   	push   eax
  79e73e:	50                   	push   eax
  79e73f:	8b ce                	mov    ecx,esi
  79e741:	ff 52 50             	call   DWORD PTR [edx+0x50]
  79e744:	8b 16                	mov    edx,DWORD PTR [esi]
  79e746:	89 86 a4 01 00 00    	mov    DWORD PTR [esi+0x1a4],eax
  79e74c:	a1 a8 ab d3 00       	mov    eax,ds:0xd3aba8
  79e751:	50                   	push   eax
  79e752:	50                   	push   eax
  79e753:	8b ce                	mov    ecx,esi
  79e755:	ff 52 50             	call   DWORD PTR [edx+0x50]
  79e758:	8d be ac 01 00 00    	lea    edi,[esi+0x1ac]
  79e75e:	8b cf                	mov    ecx,edi
  79e760:	89 86 a8 01 00 00    	mov    DWORD PTR [esi+0x1a8],eax
  79e766:	e8 0d 0d 00 00       	call   0x79f478
  79e76b:	8b 86 28 01 00 00    	mov    eax,DWORD PTR [esi+0x128]
  79e771:	8b 08                	mov    ecx,DWORD PTR [eax]
  79e773:	89 4d d0             	mov    DWORD PTR [ebp-0x30],ecx
  79e776:	3b c8                	cmp    ecx,eax
  79e778:	0f 84 9d 00 00 00    	je     0x79e81b
  79e77e:	8b 49 10             	mov    ecx,DWORD PTR [ecx+0x10]
  79e781:	85 c9                	test   ecx,ecx
  79e783:	74 7f                	je     0x79e804
  79e785:	ff 35 30 ab d3 00    	push   DWORD PTR ds:0xd3ab30
  79e78b:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e78d:	ff 50 0c             	call   DWORD PTR [eax+0xc]
  79e790:	8b d8                	mov    ebx,eax
  79e792:	85 db                	test   ebx,ebx
  79e794:	74 6e                	je     0x79e804
  79e796:	8b 03                	mov    eax,DWORD PTR [ebx]
  79e798:	8b cb                	mov    ecx,ebx
  79e79a:	ff 50 14             	call   DWORD PTR [eax+0x14]
  79e79d:	8b 10                	mov    edx,DWORD PTR [eax]
  79e79f:	8b c8                	mov    ecx,eax
  79e7a1:	ff 52 10             	call   DWORD PTR [edx+0x10]
  79e7a4:	50                   	push   eax
  79e7a5:	8d 4d d4             	lea    ecx,[ebp-0x2c]
  79e7a8:	ff 15 40 95 2b 01    	call   DWORD PTR ds:0x12b9540
  79e7ae:	83 65 fc 00          	and    DWORD PTR [ebp-0x4],0x0
  79e7b2:	83 7d e8 00          	cmp    DWORD PTR [ebp-0x18],0x0
  79e7b6:	75 32                	jne    0x79e7ea
  79e7b8:	ff b6 b4 01 00 00    	push   DWORD PTR [esi+0x1b4]
  79e7be:	8d 45 b4             	lea    eax,[ebp-0x4c]
  79e7c1:	68 70 23 e4 00       	push   0xe42370
  79e7c6:	50                   	push   eax
  79e7c7:	e8 32 ac 0b 00       	call   0x8593fe
  79e7cc:	83 c4 0c             	add    esp,0xc
  79e7cf:	50                   	push   eax
  79e7d0:	8d 4d d4             	lea    ecx,[ebp-0x2c]
  79e7d3:	c6 45 fc 01          	mov    BYTE PTR [ebp-0x4],0x1
  79e7d7:	ff 15 20 95 2b 01    	call   DWORD PTR ds:0x12b9520
  79e7dd:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  79e7e0:	c6 45 fc 00          	mov    BYTE PTR [ebp-0x4],0x0
  79e7e4:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  79e7ea:	8d 45 d4             	lea    eax,[ebp-0x2c]
  79e7ed:	50                   	push   eax
  79e7ee:	8b cf                	mov    ecx,edi
  79e7f0:	e8 45 0e 00 00       	call   0x79f63a
  79e7f5:	83 4d fc ff          	or     DWORD PTR [ebp-0x4],0xffffffff
  79e7f9:	8d 4d d4             	lea    ecx,[ebp-0x2c]
  79e7fc:	89 18                	mov    DWORD PTR [eax],ebx
  79e7fe:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  79e804:	8d 4d d0             	lea    ecx,[ebp-0x30]
  79e807:	e8 31 04 00 00       	call   0x79ec3d
  79e80c:	8b 4d d0             	mov    ecx,DWORD PTR [ebp-0x30]
  79e80f:	3b 8e 28 01 00 00    	cmp    ecx,DWORD PTR [esi+0x128]
  79e815:	0f 85 63 ff ff ff    	jne    0x79e77e
  79e81b:	e8 f3 f7 10 00       	call   0x8ae013
  79e820:	c3                   	ret
  79e821:	56                   	push   esi
  79e822:	8b f1                	mov    esi,ecx
  79e824:	85 f6                	test   esi,esi
  79e826:	74 08                	je     0x79e830
  79e828:	8d 86 78 01 00 00    	lea    eax,[esi+0x178]
  79e82e:	eb 02                	jmp    0x79e832
  79e830:	33 c0                	xor    eax,eax
  79e832:	8b 0d 64 f1 1d 01    	mov    ecx,DWORD PTR ds:0x11df164
  79e838:	8b 11                	mov    edx,DWORD PTR [ecx]
  79e83a:	6a 00                	push   0x0
  79e83c:	50                   	push   eax
  79e83d:	6a 00                	push   0x0
  79e83f:	ff 52 30             	call   DWORD PTR [edx+0x30]
  79e842:	8b ce                	mov    ecx,esi
  79e844:	5e                   	pop    esi
  79e845:	e9 7c fe ff ff       	jmp    0x79e6c6
  79e84a:	56                   	push   esi
  79e84b:	8b f1                	mov    esi,ecx
  79e84d:	e8 74 fe ff ff       	call   0x79e6c6
  79e852:	85 f6                	test   esi,esi
  79e854:	74 08                	je     0x79e85e
  79e856:	8d 86 78 01 00 00    	lea    eax,[esi+0x178]
  79e85c:	eb 02                	jmp    0x79e860
  79e85e:	33 c0                	xor    eax,eax
  79e860:	8b 0d 64 f1 1d 01    	mov    ecx,DWORD PTR ds:0x11df164
  79e866:	8b 11                	mov    edx,DWORD PTR [ecx]
  79e868:	50                   	push   eax
  79e869:	6a 00                	push   0x0
  79e86b:	ff 52 34             	call   DWORD PTR [edx+0x34]
  79e86e:	5e                   	pop    esi
  79e86f:	c3                   	ret
  79e870:	6a 04                	push   0x4
  79e872:	b8 6c f1 c4 00       	mov    eax,0xc4f16c
  79e877:	e8 ab f6 10 00       	call   0x8adf27
  79e87c:	8b f1                	mov    esi,ecx
  79e87e:	89 75 f0             	mov    DWORD PTR [ebp-0x10],esi
  79e881:	8b 7d 08             	mov    edi,DWORD PTR [ebp+0x8]
  79e884:	57                   	push   edi
  79e885:	e8 58 f4 18 00       	call   0x92dce2
  79e88a:	8d 86 70 01 00 00    	lea    eax,[esi+0x170]
  79e890:	c7 00 fc f6 df 00    	mov    DWORD PTR [eax],0xdff6fc
  79e896:	8d 8e 74 01 00 00    	lea    ecx,[esi+0x174]
  79e89c:	c7 01 0c 25 e4 00    	mov    DWORD PTR [ecx],0xe4250c
  79e8a2:	8d 96 78 01 00 00    	lea    edx,[esi+0x178]
  79e8a8:	c7 02 78 60 d2 00    	mov    DWORD PTR [edx],0xd26078
  79e8ae:	c7 01 10 27 e4 00    	mov    DWORD PTR [ecx],0xe42710
  79e8b4:	c7 06 8c 25 e4 00    	mov    DWORD PTR [esi],0xe4258c
  79e8ba:	c7 86 a8 00 00 00 70 	mov    DWORD PTR [esi+0xa8],0xe42570
  79e8c1:	25 e4 00 
  79e8c4:	c7 00 2c 25 e4 00    	mov    DWORD PTR [eax],0xe4252c
  79e8ca:	c7 02 24 25 e4 00    	mov    DWORD PTR [edx],0xe42524
  79e8d0:	c7 86 7c 01 00 00 01 	mov    DWORD PTR [esi+0x17c],0x1
  79e8d7:	00 00 00 
  79e8da:	33 db                	xor    ebx,ebx
  79e8dc:	8d 4f 74             	lea    ecx,[edi+0x74]
  79e8df:	89 be 80 01 00 00    	mov    DWORD PTR [esi+0x180],edi
  79e8e5:	88 9e 84 01 00 00    	mov    BYTE PTR [esi+0x184],bl
  79e8eb:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e8ed:	89 5d fc             	mov    DWORD PTR [ebp-0x4],ebx
  79e8f0:	ff 50 1c             	call   DWORD PTR [eax+0x1c]
  79e8f3:	89 86 88 01 00 00    	mov    DWORD PTR [esi+0x188],eax
  79e8f9:	89 9e 8c 01 00 00    	mov    DWORD PTR [esi+0x18c],ebx
  79e8ff:	8d 8e ac 01 00 00    	lea    ecx,[esi+0x1ac]
  79e905:	c6 45 fc 01          	mov    BYTE PTR [ebp-0x4],0x1
  79e909:	89 9e 90 01 00 00    	mov    DWORD PTR [esi+0x190],ebx
  79e90f:	89 9e 94 01 00 00    	mov    DWORD PTR [esi+0x194],ebx
  79e915:	89 9e 98 01 00 00    	mov    DWORD PTR [esi+0x198],ebx
  79e91b:	89 9e 9c 01 00 00    	mov    DWORD PTR [esi+0x19c],ebx
  79e921:	89 9e a0 01 00 00    	mov    DWORD PTR [esi+0x1a0],ebx
  79e927:	89 9e a4 01 00 00    	mov    DWORD PTR [esi+0x1a4],ebx
  79e92d:	89 9e a8 01 00 00    	mov    DWORD PTR [esi+0x1a8],ebx
  79e933:	e8 3d 06 00 00       	call   0x79ef75
  79e938:	8b c6                	mov    eax,esi
  79e93a:	e8 c0 f6 10 00       	call   0x8adfff
  79e93f:	c2 04 00             	ret    0x4
  79e942:	6a 04                	push   0x4
  79e944:	b8 ab f1 c4 00       	mov    eax,0xc4f1ab
  79e949:	e8 d9 f5 10 00       	call   0x8adf27
  79e94e:	8b f1                	mov    esi,ecx
  79e950:	89 75 f0             	mov    DWORD PTR [ebp-0x10],esi
  79e953:	c7 06 8c 25 e4 00    	mov    DWORD PTR [esi],0xe4258c
  79e959:	c7 86 a8 00 00 00 70 	mov    DWORD PTR [esi+0xa8],0xe42570
  79e960:	25 e4 00 
  79e963:	c7 86 70 01 00 00 2c 	mov    DWORD PTR [esi+0x170],0xe4252c
  79e96a:	25 e4 00 
  79e96d:	c7 86 74 01 00 00 10 	mov    DWORD PTR [esi+0x174],0xe42710
  79e974:	27 e4 00 
  79e977:	c7 86 78 01 00 00 24 	mov    DWORD PTR [esi+0x178],0xe42524
  79e97e:	25 e4 00 
  79e981:	c7 45 fc 02 00 00 00 	mov    DWORD PTR [ebp-0x4],0x2
  79e988:	e8 bd fe ff ff       	call   0x79e84a
  79e98d:	8d 8e ac 01 00 00    	lea    ecx,[esi+0x1ac]
  79e993:	c6 45 fc 01          	mov    BYTE PTR [ebp-0x4],0x1
  79e997:	e8 0c 0d 00 00       	call   0x79f6a8
  79e99c:	8b 86 8c 01 00 00    	mov    eax,DWORD PTR [esi+0x18c]
  79e9a2:	85 c0                	test   eax,eax
  79e9a4:	74 0b                	je     0x79e9b1
  79e9a6:	ff 08                	dec    DWORD PTR [eax]
  79e9a8:	75 07                	jne    0x79e9b1
  79e9aa:	50                   	push   eax
  79e9ab:	e8 12 49 c6 ff       	call   0x4032c2
  79e9b0:	59                   	pop    ecx
  79e9b1:	83 4d fc ff          	or     DWORD PTR [ebp-0x4],0xffffffff
  79e9b5:	8b ce                	mov    ecx,esi
  79e9b7:	e8 a6 ec 18 00       	call   0x92d662
  79e9bc:	e8 3e f6 10 00       	call   0x8adfff
  79e9c1:	c3                   	ret
  79e9c2:	56                   	push   esi
  79e9c3:	8b f1                	mov    esi,ecx
  79e9c5:	e8 06 e2 18 00       	call   0x92cbd0
  79e9ca:	8b ce                	mov    ecx,esi
  79e9cc:	5e                   	pop    esi
  79e9cd:	e9 4f fe ff ff       	jmp    0x79e821
  79e9d2:	56                   	push   esi
  79e9d3:	8b f1                	mov    esi,ecx
  79e9d5:	e8 76 e3 18 00       	call   0x92cd50
  79e9da:	8b ce                	mov    ecx,esi
  79e9dc:	5e                   	pop    esi
  79e9dd:	e9 3f fe ff ff       	jmp    0x79e821
  79e9e2:	56                   	push   esi
  79e9e3:	8b f1                	mov    esi,ecx
  79e9e5:	e8 c3 e8 18 00       	call   0x92d2ad
  79e9ea:	8b ce                	mov    ecx,esi
  79e9ec:	5e                   	pop    esi
  79e9ed:	e9 58 fe ff ff       	jmp    0x79e84a
  79e9f2:	8b 41 08             	mov    eax,DWORD PTR [ecx+0x8]
  79e9f5:	c3                   	ret
  79e9f6:	8b 01                	mov    eax,DWORD PTR [ecx]
  79e9f8:	8b 4c 24 04          	mov    ecx,DWORD PTR [esp+0x4]
  79e9fc:	2b 01                	sub    eax,DWORD PTR [ecx]
  79e9fe:	f7 d8                	neg    eax
  79ea00:	1b c0                	sbb    eax,eax
  79ea02:	40                   	inc    eax
  79ea03:	c2 04 00             	ret    0x4
  79ea06:	ff 25 10 95 2b 01    	jmp    DWORD PTR ds:0x12b9510
  79ea0c:	c3                   	ret
  79ea0d:	8b c1                	mov    eax,ecx
  79ea0f:	c3                   	ret
  79ea10:	8b 01                	mov    eax,DWORD PTR [ecx]
  79ea12:	8b 4c 24 04          	mov    ecx,DWORD PTR [esp+0x4]
  79ea16:	2b 01                	sub    eax,DWORD PTR [ecx]
  79ea18:	f7 d8                	neg    eax
  79ea1a:	1b c0                	sbb    eax,eax
  79ea1c:	40                   	inc    eax
  79ea1d:	c2 04 00             	ret    0x4
  79ea20:	8b c1                	mov    eax,ecx
  79ea22:	8b 4c 24 04          	mov    ecx,DWORD PTR [esp+0x4]
  79ea26:	89 08                	mov    DWORD PTR [eax],ecx
  79ea28:	c2 04 00             	ret    0x4
  79ea2b:	8b 01                	mov    eax,DWORD PTR [ecx]
  79ea2d:	c3                   	ret
  79ea2e:	56                   	push   esi
  79ea2f:	ff 74 24 08          	push   DWORD PTR [esp+0x8]
  79ea33:	8b f1                	mov    esi,ecx
  79ea35:	ff 15 40 95 2b 01    	call   DWORD PTR ds:0x12b9540
  79ea3b:	8b 44 24 0c          	mov    eax,DWORD PTR [esp+0xc]
  79ea3f:	8b 00                	mov    eax,DWORD PTR [eax]
  79ea41:	89 46 1c             	mov    DWORD PTR [esi+0x1c],eax
  79ea44:	8b c6                	mov    eax,esi
  79ea46:	5e                   	pop    esi
  79ea47:	c2 08 00             	ret    0x8
  79ea4a:	8b c1                	mov    eax,ecx
  79ea4c:	c3                   	ret
  79ea4d:	8d 41 2d             	lea    eax,[ecx+0x2d]
  79ea50:	c3                   	ret
  79ea51:	8b c1                	mov    eax,ecx
  79ea53:	c3                   	ret
  79ea54:	8d 41 04             	lea    eax,[ecx+0x4]
  79ea57:	c3                   	ret
  79ea58:	8d 41 08             	lea    eax,[ecx+0x8]
  79ea5b:	c3                   	ret
  79ea5c:	8d 41 0c             	lea    eax,[ecx+0xc]
  79ea5f:	c3                   	ret
  79ea60:	8b c1                	mov    eax,ecx
  79ea62:	c3                   	ret
  79ea63:	8b c1                	mov    eax,ecx
  79ea65:	c2 04 00             	ret    0x4
  79ea68:	ff 74 24 04          	push   DWORD PTR [esp+0x4]
  79ea6c:	e8 51 48 c6 ff       	call   0x4032c2
  79ea71:	59                   	pop    ecx
  79ea72:	c2 08 00             	ret    0x8
  79ea75:	8b c1                	mov    eax,ecx
  79ea77:	8b 4c 24 04          	mov    ecx,DWORD PTR [esp+0x4]
  79ea7b:	89 08                	mov    DWORD PTR [eax],ecx
  79ea7d:	c2 04 00             	ret    0x4
  79ea80:	8b c1                	mov    eax,ecx
  79ea82:	8b 4c 24 04          	mov    ecx,DWORD PTR [esp+0x4]
  79ea86:	89 08                	mov    DWORD PTR [eax],ecx
  79ea88:	c2 04 00             	ret    0x4
  79ea8b:	8b c1                	mov    eax,ecx
  79ea8d:	83 20 00             	and    DWORD PTR [eax],0x0
  79ea90:	c3                   	ret
  79ea91:	8d 41 15             	lea    eax,[ecx+0x15]
  79ea94:	c3                   	ret
  79ea95:	8d 41 04             	lea    eax,[ecx+0x4]
  79ea98:	c3                   	ret
  79ea99:	8d 41 08             	lea    eax,[ecx+0x8]
  79ea9c:	c3                   	ret
  79ea9d:	8d 41 0c             	lea    eax,[ecx+0xc]
  79eaa0:	c3                   	ret
  79eaa1:	8b c1                	mov    eax,ecx
  79eaa3:	eb 02                	jmp    0x79eaa7
  79eaa5:	8b c2                	mov    eax,edx
  79eaa7:	8b 10                	mov    edx,DWORD PTR [eax]
  79eaa9:	80 7a 15 00          	cmp    BYTE PTR [edx+0x15],0x0
  79eaad:	74 f6                	je     0x79eaa5
  79eaaf:	c3                   	ret
  79eab0:	8d 41 2c             	lea    eax,[ecx+0x2c]
  79eab3:	c3                   	ret
  79eab4:	8b 44 24 04          	mov    eax,DWORD PTR [esp+0x4]
  79eab8:	8b 4c 24 08          	mov    ecx,DWORD PTR [esp+0x8]
  79eabc:	89 08                	mov    DWORD PTR [eax],ecx
  79eabe:	c2 08 00             	ret    0x8
  79eac1:	8b 01                	mov    eax,DWORD PTR [ecx]
  79eac3:	8b 54 24 04          	mov    edx,DWORD PTR [esp+0x4]
  79eac7:	33 c9                	xor    ecx,ecx
  79eac9:	3b 02                	cmp    eax,DWORD PTR [edx]
  79eacb:	0f 95 c1             	setne  cl
  79eace:	8a c1                	mov    al,cl
  79ead0:	c2 04 00             	ret    0x4
  79ead3:	8b c1                	mov    eax,ecx
  79ead5:	8b 4c 24 04          	mov    ecx,DWORD PTR [esp+0x4]
  79ead9:	8b 09                	mov    ecx,DWORD PTR [ecx]
  79eadb:	89 08                	mov    DWORD PTR [eax],ecx
  79eadd:	8b 4c 24 08          	mov    ecx,DWORD PTR [esp+0x8]
  79eae1:	8a 09                	mov    cl,BYTE PTR [ecx]
  79eae3:	88 48 04             	mov    BYTE PTR [eax+0x4],cl
  79eae6:	c2 08 00             	ret    0x8
  79eae9:	8b c1                	mov    eax,ecx
  79eaeb:	eb 02                	jmp    0x79eaef
  79eaed:	8b c2                	mov    eax,edx
  79eaef:	8b 50 08             	mov    edx,DWORD PTR [eax+0x8]
  79eaf2:	80 7a 2d 00          	cmp    BYTE PTR [edx+0x2d],0x0
  79eaf6:	74 f5                	je     0x79eaed
  79eaf8:	c3                   	ret
  79eaf9:	8b c1                	mov    eax,ecx
  79eafb:	eb 02                	jmp    0x79eaff
  79eafd:	8b c2                	mov    eax,edx
  79eaff:	8b 10                	mov    edx,DWORD PTR [eax]
  79eb01:	80 7a 2d 00          	cmp    BYTE PTR [edx+0x2d],0x0
  79eb05:	74 f6                	je     0x79eafd
  79eb07:	c3                   	ret
  79eb08:	b8 ff ff ff 07       	mov    eax,0x7ffffff
  79eb0d:	c3                   	ret
  79eb0e:	56                   	push   esi
  79eb0f:	57                   	push   edi
  79eb10:	8b 7c 24 0c          	mov    edi,DWORD PTR [esp+0xc]
  79eb14:	57                   	push   edi
  79eb15:	8b f1                	mov    esi,ecx
  79eb17:	ff 15 40 95 2b 01    	call   DWORD PTR ds:0x12b9540
  79eb1d:	8b 47 1c             	mov    eax,DWORD PTR [edi+0x1c]
  79eb20:	89 46 1c             	mov    DWORD PTR [esi+0x1c],eax
  79eb23:	5f                   	pop    edi
  79eb24:	8b c6                	mov    eax,esi
  79eb26:	5e                   	pop    esi
  79eb27:	c2 04 00             	ret    0x4
  79eb2a:	8b c1                	mov    eax,ecx
  79eb2c:	c2 04 00             	ret    0x4
  79eb2f:	8b 01                	mov    eax,DWORD PTR [ecx]
  79eb31:	c3                   	ret
  79eb32:	c3                   	ret
  79eb33:	8b c1                	mov    eax,ecx
  79eb35:	c2 04 00             	ret    0x4
  79eb38:	8b c1                	mov    eax,ecx
  79eb3a:	c2 04 00             	ret    0x4
  79eb3d:	55                   	push   ebp
  79eb3e:	8b ec                	mov    ebp,esp
  79eb40:	83 ec 10             	sub    esp,0x10
  79eb43:	85 c9                	test   ecx,ecx
  79eb45:	77 0e                	ja     0x79eb55
  79eb47:	33 c9                	xor    ecx,ecx
  79eb49:	6b c9 30             	imul   ecx,ecx,0x30
  79eb4c:	51                   	push   ecx
  79eb4d:	e8 4a 47 c6 ff       	call   0x40329c
  79eb52:	59                   	pop    ecx
  79eb53:	c9                   	leave
  79eb54:	c3                   	ret
  79eb55:	83 c8 ff             	or     eax,0xffffffff
  79eb58:	33 d2                	xor    edx,edx
  79eb5a:	f7 f1                	div    ecx
  79eb5c:	83 f8 30             	cmp    eax,0x30
  79eb5f:	73 e8                	jae    0x79eb49
  79eb61:	83 65 fc 00          	and    DWORD PTR [ebp-0x4],0x0
  79eb65:	8d 45 fc             	lea    eax,[ebp-0x4]
  79eb68:	50                   	push   eax
  79eb69:	8d 4d f0             	lea    ecx,[ebp-0x10]
  79eb6c:	ff 15 08 99 2b 01    	call   DWORD PTR ds:0x12b9908
  79eb72:	68 48 4f fb 00       	push   0xfb4f48
  79eb77:	8d 45 f0             	lea    eax,[ebp-0x10]
  79eb7a:	50                   	push   eax
  79eb7b:	c7 45 f0 54 60 d2 00 	mov    DWORD PTR [ebp-0x10],0xd26054
  79eb82:	e8 c5 f4 10 00       	call   0x8ae04c
  79eb87:	cc                   	int3
  79eb88:	85 c9                	test   ecx,ecx
  79eb8a:	74 04                	je     0x79eb90
  79eb8c:	8b 02                	mov    eax,DWORD PTR [edx]
  79eb8e:	89 01                	mov    DWORD PTR [ecx],eax
  79eb90:	c3                   	ret
  79eb91:	83 c1 0c             	add    ecx,0xc
  79eb94:	ff 25 10 95 2b 01    	jmp    DWORD PTR ds:0x12b9510
  79eb9a:	8b 49 04             	mov    ecx,DWORD PTR [ecx+0x4]
  79eb9d:	8b 44 24 04          	mov    eax,DWORD PTR [esp+0x4]
  79eba1:	89 08                	mov    DWORD PTR [eax],ecx
  79eba3:	c2 04 00             	ret    0x4
  79eba6:	8b 01                	mov    eax,DWORD PTR [ecx]
  79eba8:	8b 54 24 04          	mov    edx,DWORD PTR [esp+0x4]
  79ebac:	33 c9                	xor    ecx,ecx
  79ebae:	3b 02                	cmp    eax,DWORD PTR [edx]
  79ebb0:	0f 95 c1             	setne  cl
  79ebb3:	8a c1                	mov    al,cl
  79ebb5:	c2 04 00             	ret    0x4
  79ebb8:	c3                   	ret
  79ebb9:	8b 41 04             	mov    eax,DWORD PTR [ecx+0x4]
  79ebbc:	c3                   	ret
  79ebbd:	8d 41 0c             	lea    eax,[ecx+0xc]
  79ebc0:	c3                   	ret
  79ebc1:	8b 49 04             	mov    ecx,DWORD PTR [ecx+0x4]
  79ebc4:	8b 44 24 04          	mov    eax,DWORD PTR [esp+0x4]
  79ebc8:	89 08                	mov    DWORD PTR [eax],ecx
  79ebca:	c2 04 00             	ret    0x4
  79ebcd:	8b 41 04             	mov    eax,DWORD PTR [ecx+0x4]
  79ebd0:	c3                   	ret
  79ebd1:	8b 41 04             	mov    eax,DWORD PTR [ecx+0x4]
  79ebd4:	83 c0 08             	add    eax,0x8
  79ebd7:	c3                   	ret
  79ebd8:	8b 41 04             	mov    eax,DWORD PTR [ecx+0x4]
  79ebdb:	83 c0 04             	add    eax,0x4
  79ebde:	c3                   	ret
  79ebdf:	8b c1                	mov    eax,ecx
  79ebe1:	8b 4c 24 04          	mov    ecx,DWORD PTR [esp+0x4]
  79ebe5:	89 08                	mov    DWORD PTR [eax],ecx
  79ebe7:	c2 04 00             	ret    0x4
  79ebea:	8b 01                	mov    eax,DWORD PTR [ecx]
  79ebec:	83 c0 0c             	add    eax,0xc
  79ebef:	c3                   	ret
  79ebf0:	8b 41 04             	mov    eax,DWORD PTR [ecx+0x4]
  79ebf3:	8b 08                	mov    ecx,DWORD PTR [eax]
  79ebf5:	8b 44 24 04          	mov    eax,DWORD PTR [esp+0x4]
  79ebf9:	89 08                	mov    DWORD PTR [eax],ecx
  79ebfb:	c2 04 00             	ret    0x4
  79ebfe:	8b 41 04             	mov    eax,DWORD PTR [ecx+0x4]
  79ec01:	56                   	push   esi
  79ec02:	8b 70 04             	mov    esi,DWORD PTR [eax+0x4]
  79ec05:	57                   	push   edi
  79ec06:	8b f8                	mov    edi,eax
  79ec08:	eb 1d                	jmp    0x79ec27
  79ec0a:	ff 74 24 0c          	push   DWORD PTR [esp+0xc]
  79ec0e:	8d 46 0c             	lea    eax,[esi+0xc]
  79ec11:	50                   	push   eax
  79ec12:	ff 15 a0 95 2b 01    	call   DWORD PTR ds:0x12b95a0
  79ec18:	59                   	pop    ecx
  79ec19:	59                   	pop    ecx
  79ec1a:	84 c0                	test   al,al
  79ec1c:	74 05                	je     0x79ec23
  79ec1e:	8b 76 08             	mov    esi,DWORD PTR [esi+0x8]
  79ec21:	eb 04                	jmp    0x79ec27
  79ec23:	8b fe                	mov    edi,esi
  79ec25:	8b 36                	mov    esi,DWORD PTR [esi]
  79ec27:	80 7e 2d 00          	cmp    BYTE PTR [esi+0x2d],0x0
  79ec2b:	74 dd                	je     0x79ec0a
  79ec2d:	8b c7                	mov    eax,edi
  79ec2f:	5f                   	pop    edi
  79ec30:	5e                   	pop    esi
  79ec31:	c2 04 00             	ret    0x4
  79ec34:	c2 04 00             	ret    0x4
  79ec37:	8b 01                	mov    eax,DWORD PTR [ecx]
  79ec39:	83 c0 0c             	add    eax,0xc
  79ec3c:	c3                   	ret
  79ec3d:	8b 01                	mov    eax,DWORD PTR [ecx]
  79ec3f:	53                   	push   ebx
  79ec40:	32 db                	xor    bl,bl
  79ec42:	38 58 15             	cmp    BYTE PTR [eax+0x15],bl
  79ec45:	75 2a                	jne    0x79ec71
  79ec47:	8b 50 08             	mov    edx,DWORD PTR [eax+0x8]
  79ec4a:	38 5a 15             	cmp    BYTE PTR [edx+0x15],bl
  79ec4d:	75 18                	jne    0x79ec67
  79ec4f:	eb 02                	jmp    0x79ec53
  79ec51:	8b d0                	mov    edx,eax
  79ec53:	8b 02                	mov    eax,DWORD PTR [edx]
  79ec55:	38 58 15             	cmp    BYTE PTR [eax+0x15],bl
  79ec58:	74 f7                	je     0x79ec51
  79ec5a:	89 11                	mov    DWORD PTR [ecx],edx
  79ec5c:	5b                   	pop    ebx
  79ec5d:	c3                   	ret
  79ec5e:	8b 11                	mov    edx,DWORD PTR [ecx]
  79ec60:	3b 50 08             	cmp    edx,DWORD PTR [eax+0x8]
  79ec63:	75 0a                	jne    0x79ec6f
  79ec65:	89 01                	mov    DWORD PTR [ecx],eax
  79ec67:	8b 40 04             	mov    eax,DWORD PTR [eax+0x4]
  79ec6a:	38 58 15             	cmp    BYTE PTR [eax+0x15],bl
  79ec6d:	74 ef                	je     0x79ec5e
  79ec6f:	89 01                	mov    DWORD PTR [ecx],eax
  79ec71:	5b                   	pop    ebx
  79ec72:	c3                   	ret
  79ec73:	b8 ff ff ff 07       	mov    eax,0x7ffffff
  79ec78:	c3                   	ret
  79ec79:	8b 54 24 04          	mov    edx,DWORD PTR [esp+0x4]
  79ec7d:	8b 42 08             	mov    eax,DWORD PTR [edx+0x8]
  79ec80:	56                   	push   esi
  79ec81:	8b 30                	mov    esi,DWORD PTR [eax]
  79ec83:	89 72 08             	mov    DWORD PTR [edx+0x8],esi
  79ec86:	8b 30                	mov    esi,DWORD PTR [eax]
  79ec88:	80 7e 2d 00          	cmp    BYTE PTR [esi+0x2d],0x0
  79ec8c:	75 03                	jne    0x79ec91
  79ec8e:	89 56 04             	mov    DWORD PTR [esi+0x4],edx
  79ec91:	8b 72 04             	mov    esi,DWORD PTR [edx+0x4]
  79ec94:	89 70 04             	mov    DWORD PTR [eax+0x4],esi
  79ec97:	8b 49 04             	mov    ecx,DWORD PTR [ecx+0x4]
  79ec9a:	5e                   	pop    esi
  79ec9b:	3b 51 04             	cmp    edx,DWORD PTR [ecx+0x4]
  79ec9e:	75 05                	jne    0x79eca5
  79eca0:	89 41 04             	mov    DWORD PTR [ecx+0x4],eax
  79eca3:	eb 0e                	jmp    0x79ecb3
  79eca5:	8b 4a 04             	mov    ecx,DWORD PTR [edx+0x4]
  79eca8:	3b 11                	cmp    edx,DWORD PTR [ecx]
  79ecaa:	75 04                	jne    0x79ecb0
  79ecac:	89 01                	mov    DWORD PTR [ecx],eax
  79ecae:	eb 03                	jmp    0x79ecb3
  79ecb0:	89 41 08             	mov    DWORD PTR [ecx+0x8],eax
  79ecb3:	89 10                	mov    DWORD PTR [eax],edx
  79ecb5:	89 42 04             	mov    DWORD PTR [edx+0x4],eax
  79ecb8:	c2 04 00             	ret    0x4
  79ecbb:	8b 54 24 04          	mov    edx,DWORD PTR [esp+0x4]
  79ecbf:	8b 02                	mov    eax,DWORD PTR [edx]
  79ecc1:	56                   	push   esi
  79ecc2:	8b 70 08             	mov    esi,DWORD PTR [eax+0x8]
  79ecc5:	89 32                	mov    DWORD PTR [edx],esi
  79ecc7:	8b 70 08             	mov    esi,DWORD PTR [eax+0x8]
  79ecca:	80 7e 2d 00          	cmp    BYTE PTR [esi+0x2d],0x0
  79ecce:	75 03                	jne    0x79ecd3
  79ecd0:	89 56 04             	mov    DWORD PTR [esi+0x4],edx
  79ecd3:	8b 72 04             	mov    esi,DWORD PTR [edx+0x4]
  79ecd6:	89 70 04             	mov    DWORD PTR [eax+0x4],esi
  79ecd9:	8b 49 04             	mov    ecx,DWORD PTR [ecx+0x4]
  79ecdc:	5e                   	pop    esi
  79ecdd:	3b 51 04             	cmp    edx,DWORD PTR [ecx+0x4]
  79ece0:	75 05                	jne    0x79ece7
  79ece2:	89 41 04             	mov    DWORD PTR [ecx+0x4],eax
  79ece5:	eb 0f                	jmp    0x79ecf6
  79ece7:	8b 4a 04             	mov    ecx,DWORD PTR [edx+0x4]
  79ecea:	3b 51 08             	cmp    edx,DWORD PTR [ecx+0x8]
  79eced:	75 05                	jne    0x79ecf4
  79ecef:	89 41 08             	mov    DWORD PTR [ecx+0x8],eax
  79ecf2:	eb 02                	jmp    0x79ecf6
  79ecf4:	89 01                	mov    DWORD PTR [ecx],eax
  79ecf6:	89 50 08             	mov    DWORD PTR [eax+0x8],edx
  79ecf9:	89 42 04             	mov    DWORD PTR [edx+0x4],eax
  79ecfc:	c2 04 00             	ret    0x4
  79ecff:	8b 01                	mov    eax,DWORD PTR [ecx]
  79ed01:	53                   	push   ebx
  79ed02:	32 db                	xor    bl,bl
  79ed04:	38 58 2d             	cmp    BYTE PTR [eax+0x2d],bl
  79ed07:	74 05                	je     0x79ed0e
  79ed09:	8b 40 08             	mov    eax,DWORD PTR [eax+0x8]
  79ed0c:	eb 2e                	jmp    0x79ed3c
  79ed0e:	8b 10                	mov    edx,DWORD PTR [eax]
  79ed10:	38 5a 2d             	cmp    BYTE PTR [edx+0x2d],bl
  79ed13:	75 18                	jne    0x79ed2d
  79ed15:	eb 02                	jmp    0x79ed19
  79ed17:	8b d0                	mov    edx,eax
  79ed19:	8b 42 08             	mov    eax,DWORD PTR [edx+0x8]
  79ed1c:	38 58 2d             	cmp    BYTE PTR [eax+0x2d],bl
  79ed1f:	74 f6                	je     0x79ed17
  79ed21:	89 11                	mov    DWORD PTR [ecx],edx
  79ed23:	5b                   	pop    ebx
  79ed24:	c3                   	ret
  79ed25:	8b 11                	mov    edx,DWORD PTR [ecx]
  79ed27:	3b 10                	cmp    edx,DWORD PTR [eax]
  79ed29:	75 0a                	jne    0x79ed35
  79ed2b:	89 01                	mov    DWORD PTR [ecx],eax
  79ed2d:	8b 40 04             	mov    eax,DWORD PTR [eax+0x4]
  79ed30:	38 58 2d             	cmp    BYTE PTR [eax+0x2d],bl
  79ed33:	74 f0                	je     0x79ed25
  79ed35:	8b 11                	mov    edx,DWORD PTR [ecx]
  79ed37:	38 5a 2d             	cmp    BYTE PTR [edx+0x2d],bl
  79ed3a:	75 02                	jne    0x79ed3e
  79ed3c:	89 01                	mov    DWORD PTR [ecx],eax
  79ed3e:	5b                   	pop    ebx
  79ed3f:	c3                   	ret
  79ed40:	8b 01                	mov    eax,DWORD PTR [ecx]
  79ed42:	53                   	push   ebx
  79ed43:	32 db                	xor    bl,bl
  79ed45:	38 58 2d             	cmp    BYTE PTR [eax+0x2d],bl
  79ed48:	75 2a                	jne    0x79ed74
  79ed4a:	8b 50 08             	mov    edx,DWORD PTR [eax+0x8]
  79ed4d:	38 5a 2d             	cmp    BYTE PTR [edx+0x2d],bl
  79ed50:	75 18                	jne    0x79ed6a
  79ed52:	eb 02                	jmp    0x79ed56
  79ed54:	8b d0                	mov    edx,eax
  79ed56:	8b 02                	mov    eax,DWORD PTR [edx]
  79ed58:	38 58 2d             	cmp    BYTE PTR [eax+0x2d],bl
  79ed5b:	74 f7                	je     0x79ed54
  79ed5d:	89 11                	mov    DWORD PTR [ecx],edx
  79ed5f:	5b                   	pop    ebx
  79ed60:	c3                   	ret
  79ed61:	8b 11                	mov    edx,DWORD PTR [ecx]
  79ed63:	3b 50 08             	cmp    edx,DWORD PTR [eax+0x8]
  79ed66:	75 0a                	jne    0x79ed72
  79ed68:	89 01                	mov    DWORD PTR [ecx],eax
  79ed6a:	8b 40 04             	mov    eax,DWORD PTR [eax+0x4]
  79ed6d:	38 58 2d             	cmp    BYTE PTR [eax+0x2d],bl
  79ed70:	74 ef                	je     0x79ed61
  79ed72:	89 01                	mov    DWORD PTR [ecx],eax
  79ed74:	5b                   	pop    ebx
  79ed75:	c3                   	ret
  79ed76:	8b 4c 24 04          	mov    ecx,DWORD PTR [esp+0x4]
  79ed7a:	33 d2                	xor    edx,edx
  79ed7c:	e8 bc fd ff ff       	call   0x79eb3d
  79ed81:	c2 04 00             	ret    0x4
  79ed84:	8b 44 24 04          	mov    eax,DWORD PTR [esp+0x4]
  79ed88:	85 c0                	test   eax,eax
  79ed8a:	74 08                	je     0x79ed94
  79ed8c:	8b 4c 24 08          	mov    ecx,DWORD PTR [esp+0x8]
  79ed90:	8b 09                	mov    ecx,DWORD PTR [ecx]
  79ed92:	89 08                	mov    DWORD PTR [eax],ecx
  79ed94:	c2 08 00             	ret    0x8
  79ed97:	55                   	push   ebp
  79ed98:	8b ec                	mov    ebp,esp
  79ed9a:	8b 45 08             	mov    eax,DWORD PTR [ebp+0x8]
  79ed9d:	56                   	push   esi
  79ed9e:	ff 75 14             	push   DWORD PTR [ebp+0x14]
  79eda1:	8b f1                	mov    esi,ecx
  79eda3:	89 06                	mov    DWORD PTR [esi],eax
  79eda5:	8b 45 0c             	mov    eax,DWORD PTR [ebp+0xc]
  79eda8:	89 46 04             	mov    DWORD PTR [esi+0x4],eax
  79edab:	8b 45 10             	mov    eax,DWORD PTR [ebp+0x10]
  79edae:	8d 4e 0c             	lea    ecx,[esi+0xc]
  79edb1:	89 46 08             	mov    DWORD PTR [esi+0x8],eax
  79edb4:	e8 55 fd ff ff       	call   0x79eb0e
  79edb9:	8a 45 18             	mov    al,BYTE PTR [ebp+0x18]
  79edbc:	88 46 2c             	mov    BYTE PTR [esi+0x2c],al
  79edbf:	c6 46 2d 00          	mov    BYTE PTR [esi+0x2d],0x0
  79edc3:	8b c6                	mov    eax,esi
  79edc5:	5e                   	pop    esi
  79edc6:	5d                   	pop    ebp
  79edc7:	c2 14 00             	ret    0x14
  79edca:	8b c1                	mov    eax,ecx
  79edcc:	c2 08 00             	ret    0x8
  79edcf:	56                   	push   esi
  79edd0:	8b f1                	mov    esi,ecx
  79edd2:	8d 4e 0c             	lea    ecx,[esi+0xc]
  79edd5:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  79eddb:	f6 44 24 08 01       	test   BYTE PTR [esp+0x8],0x1
  79ede0:	74 07                	je     0x79ede9
  79ede2:	56                   	push   esi
  79ede3:	e8 da 44 c6 ff       	call   0x4032c2
  79ede8:	59                   	pop    ecx
  79ede9:	8b c6                	mov    eax,esi
  79edeb:	5e                   	pop    esi
  79edec:	c2 04 00             	ret    0x4
  79edef:	8b 41 04             	mov    eax,DWORD PTR [ecx+0x4]
  79edf2:	8b 08                	mov    ecx,DWORD PTR [eax]
  79edf4:	8b 44 24 04          	mov    eax,DWORD PTR [esp+0x4]
  79edf8:	89 08                	mov    DWORD PTR [eax],ecx
  79edfa:	c2 04 00             	ret    0x4
  79edfd:	8b 49 04             	mov    ecx,DWORD PTR [ecx+0x4]
  79ee00:	8b 44 24 04          	mov    eax,DWORD PTR [esp+0x4]
  79ee04:	89 08                	mov    DWORD PTR [eax],ecx
  79ee06:	c2 04 00             	ret    0x4
  79ee09:	8b 01                	mov    eax,DWORD PTR [ecx]
  79ee0b:	83 c0 0c             	add    eax,0xc
  79ee0e:	c3                   	ret
  79ee0f:	c3                   	ret
  79ee10:	ff 74 24 08          	push   DWORD PTR [esp+0x8]
  79ee14:	e8 e5 fd ff ff       	call   0x79ebfe
  79ee19:	8b 4c 24 04          	mov    ecx,DWORD PTR [esp+0x4]
  79ee1d:	89 01                	mov    DWORD PTR [ecx],eax
  79ee1f:	8b c1                	mov    eax,ecx
  79ee21:	c2 08 00             	ret    0x8
  79ee24:	ff 74 24 08          	push   DWORD PTR [esp+0x8]
  79ee28:	e8 d1 fd ff ff       	call   0x79ebfe
  79ee2d:	8b 4c 24 04          	mov    ecx,DWORD PTR [esp+0x4]
  79ee31:	89 01                	mov    DWORD PTR [ecx],eax
  79ee33:	8b c1                	mov    eax,ecx
  79ee35:	c2 08 00             	ret    0x8
  79ee38:	8b 01                	mov    eax,DWORD PTR [ecx]
  79ee3a:	83 c0 0c             	add    eax,0xc
  79ee3d:	c3                   	ret
  79ee3e:	56                   	push   esi
  79ee3f:	8b f1                	mov    esi,ecx
  79ee41:	e8 f7 fd ff ff       	call   0x79ec3d
  79ee46:	8b c6                	mov    eax,esi
  79ee48:	5e                   	pop    esi
  79ee49:	c3                   	ret
  79ee4a:	8b 01                	mov    eax,DWORD PTR [ecx]
  79ee4c:	83 c0 0c             	add    eax,0xc
  79ee4f:	c3                   	ret
  79ee50:	56                   	push   esi
  79ee51:	8b f1                	mov    esi,ecx
  79ee53:	e8 e8 fe ff ff       	call   0x79ed40
  79ee58:	8b c6                	mov    eax,esi
  79ee5a:	5e                   	pop    esi
  79ee5b:	c3                   	ret
  79ee5c:	56                   	push   esi
  79ee5d:	8b f1                	mov    esi,ecx
  79ee5f:	e8 9b fe ff ff       	call   0x79ecff
  79ee64:	8b c6                	mov    eax,esi
  79ee66:	5e                   	pop    esi
  79ee67:	c3                   	ret
  79ee68:	33 c9                	xor    ecx,ecx
  79ee6a:	33 d2                	xor    edx,edx
  79ee6c:	41                   	inc    ecx
  79ee6d:	e8 cb fc ff ff       	call   0x79eb3d
  79ee72:	33 d2                	xor    edx,edx
  79ee74:	3b c2                	cmp    eax,edx
  79ee76:	74 02                	je     0x79ee7a
  79ee78:	89 10                	mov    DWORD PTR [eax],edx
  79ee7a:	8d 48 04             	lea    ecx,[eax+0x4]
  79ee7d:	3b ca                	cmp    ecx,edx
  79ee7f:	74 02                	je     0x79ee83
  79ee81:	89 11                	mov    DWORD PTR [ecx],edx
  79ee83:	8d 48 08             	lea    ecx,[eax+0x8]
  79ee86:	3b ca                	cmp    ecx,edx
  79ee88:	74 02                	je     0x79ee8c
  79ee8a:	89 11                	mov    DWORD PTR [ecx],edx
  79ee8c:	c6 40 2c 01          	mov    BYTE PTR [eax+0x2c],0x1
  79ee90:	88 50 2d             	mov    BYTE PTR [eax+0x2d],dl
  79ee93:	c3                   	ret
  79ee94:	6a 0c                	push   0xc
  79ee96:	b8 d4 f1 c4 00       	mov    eax,0xc4f1d4
  79ee9b:	e8 ba f0 10 00       	call   0x8adf5a
  79eea0:	33 c9                	xor    ecx,ecx
  79eea2:	33 d2                	xor    edx,edx
  79eea4:	41                   	inc    ecx
  79eea5:	e8 93 fc ff ff       	call   0x79eb3d
  79eeaa:	83 65 fc 00          	and    DWORD PTR [ebp-0x4],0x0
  79eeae:	8b f0                	mov    esi,eax
  79eeb0:	89 75 ec             	mov    DWORD PTR [ebp-0x14],esi
  79eeb3:	89 75 e8             	mov    DWORD PTR [ebp-0x18],esi
  79eeb6:	c6 45 fc 01          	mov    BYTE PTR [ebp-0x4],0x1
  79eeba:	85 f6                	test   esi,esi
  79eebc:	74 16                	je     0x79eed4
  79eebe:	ff 75 18             	push   DWORD PTR [ebp+0x18]
  79eec1:	8b ce                	mov    ecx,esi
  79eec3:	ff 75 14             	push   DWORD PTR [ebp+0x14]
  79eec6:	ff 75 10             	push   DWORD PTR [ebp+0x10]
  79eec9:	ff 75 0c             	push   DWORD PTR [ebp+0xc]
  79eecc:	ff 75 08             	push   DWORD PTR [ebp+0x8]
  79eecf:	e8 c3 fe ff ff       	call   0x79ed97
  79eed4:	8b c6                	mov    eax,esi
  79eed6:	e8 24 f1 10 00       	call   0x8adfff
  79eedb:	c2 14 00             	ret    0x14
  79eede:	ff 75 ec             	push   DWORD PTR [ebp-0x14]
  79eee1:	e8 dc 43 c6 ff       	call   0x4032c2
  79eee6:	59                   	pop    ecx
  79eee7:	6a 00                	push   0x0
  79eee9:	6a 00                	push   0x0
  79eeeb:	e8 5c f1 10 00       	call   0x8ae04c
  79eef0:	cc                   	int3
  79eef1:	56                   	push   esi
  79eef2:	8b f1                	mov    esi,ecx
  79eef4:	e8 06 fe ff ff       	call   0x79ecff
  79eef9:	8b c6                	mov    eax,esi
  79eefb:	5e                   	pop    esi
  79eefc:	c3                   	ret
  79eefd:	8b 01                	mov    eax,DWORD PTR [ecx]
  79eeff:	56                   	push   esi
  79ef00:	8b 74 24 08          	mov    esi,DWORD PTR [esp+0x8]
  79ef04:	89 06                	mov    DWORD PTR [esi],eax
  79ef06:	e8 35 fe ff ff       	call   0x79ed40
  79ef0b:	8b c6                	mov    eax,esi
  79ef0d:	5e                   	pop    esi
  79ef0e:	c2 08 00             	ret    0x8
  79ef11:	8b c1                	mov    eax,ecx
  79ef13:	c2 08 00             	ret    0x8
  79ef16:	6a 00                	push   0x0
  79ef18:	e8 b2 fe ff ff       	call   0x79edcf
  79ef1d:	c3                   	ret
  79ef1e:	55                   	push   ebp
  79ef1f:	8b ec                	mov    ebp,esp
  79ef21:	51                   	push   ecx
  79ef22:	56                   	push   esi
  79ef23:	ff 75 0c             	push   DWORD PTR [ebp+0xc]
  79ef26:	8b f1                	mov    esi,ecx
  79ef28:	e8 d1 fc ff ff       	call   0x79ebfe
  79ef2d:	89 45 fc             	mov    DWORD PTR [ebp-0x4],eax
  79ef30:	3b 46 04             	cmp    eax,DWORD PTR [esi+0x4]
  79ef33:	74 18                	je     0x79ef4d
  79ef35:	83 c0 0c             	add    eax,0xc
  79ef38:	50                   	push   eax
  79ef39:	ff 75 0c             	push   DWORD PTR [ebp+0xc]
  79ef3c:	ff 15 a0 95 2b 01    	call   DWORD PTR ds:0x12b95a0
  79ef42:	59                   	pop    ecx
  79ef43:	59                   	pop    ecx
  79ef44:	84 c0                	test   al,al
  79ef46:	75 05                	jne    0x79ef4d
  79ef48:	8d 45 fc             	lea    eax,[ebp-0x4]
  79ef4b:	eb 09                	jmp    0x79ef56
  79ef4d:	8b 46 04             	mov    eax,DWORD PTR [esi+0x4]
  79ef50:	89 45 0c             	mov    DWORD PTR [ebp+0xc],eax
  79ef53:	8d 45 0c             	lea    eax,[ebp+0xc]
  79ef56:	8b 08                	mov    ecx,DWORD PTR [eax]
  79ef58:	8b 45 08             	mov    eax,DWORD PTR [ebp+0x8]
  79ef5b:	89 08                	mov    DWORD PTR [eax],ecx
  79ef5d:	5e                   	pop    esi
  79ef5e:	c9                   	leave
  79ef5f:	c2 08 00             	ret    0x8
  79ef62:	8b 01                	mov    eax,DWORD PTR [ecx]
  79ef64:	83 c0 0c             	add    eax,0xc
  79ef67:	c3                   	ret
  79ef68:	56                   	push   esi
  79ef69:	8b f1                	mov    esi,ecx
  79ef6b:	e8 cd fc ff ff       	call   0x79ec3d
  79ef70:	8b c6                	mov    eax,esi
  79ef72:	5e                   	pop    esi
  79ef73:	c3                   	ret
  79ef74:	c3                   	ret
  79ef75:	56                   	push   esi
  79ef76:	8b f1                	mov    esi,ecx
  79ef78:	e8 eb fe ff ff       	call   0x79ee68
  79ef7d:	8d 4e 04             	lea    ecx,[esi+0x4]
  79ef80:	89 01                	mov    DWORD PTR [ecx],eax
  79ef82:	c6 40 2d 01          	mov    BYTE PTR [eax+0x2d],0x1
  79ef86:	8b 01                	mov    eax,DWORD PTR [ecx]
  79ef88:	89 40 04             	mov    DWORD PTR [eax+0x4],eax
  79ef8b:	8b 01                	mov    eax,DWORD PTR [ecx]
  79ef8d:	89 00                	mov    DWORD PTR [eax],eax
  79ef8f:	8b 09                	mov    ecx,DWORD PTR [ecx]
  79ef91:	89 49 08             	mov    DWORD PTR [ecx+0x8],ecx
  79ef94:	83 66 08 00          	and    DWORD PTR [esi+0x8],0x0
  79ef98:	5e                   	pop    esi
  79ef99:	c3                   	ret
  79ef9a:	6a 44                	push   0x44
  79ef9c:	b8 f8 f1 c4 00       	mov    eax,0xc4f1f8
  79efa1:	e8 81 ef 10 00       	call   0x8adf27
  79efa6:	8b f9                	mov    edi,ecx
  79efa8:	81 7f 08 fe ff ff 07 	cmp    DWORD PTR [edi+0x8],0x7fffffe
  79efaf:	72 33                	jb     0x79efe4
  79efb1:	68 9c b0 d2 00       	push   0xd2b09c
  79efb6:	8d 4d d8             	lea    ecx,[ebp-0x28]
  79efb9:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  79efbf:	83 65 fc 00          	and    DWORD PTR [ebp-0x4],0x0
  79efc3:	8d 45 d8             	lea    eax,[ebp-0x28]
  79efc6:	50                   	push   eax
  79efc7:	8d 4d b0             	lea    ecx,[ebp-0x50]
  79efca:	e8 c2 53 c6 ff       	call   0x404391
  79efcf:	68 50 4e fb 00       	push   0xfb4e50
  79efd4:	8d 45 b0             	lea    eax,[ebp-0x50]
  79efd7:	50                   	push   eax
  79efd8:	c7 45 b0 6c 60 d2 00 	mov    DWORD PTR [ebp-0x50],0xd2606c
  79efdf:	e8 68 f0 10 00       	call   0x8ae04c
  79efe4:	8b 47 04             	mov    eax,DWORD PTR [edi+0x4]
  79efe7:	8b 75 10             	mov    esi,DWORD PTR [ebp+0x10]
  79efea:	6a 00                	push   0x0
  79efec:	ff 75 14             	push   DWORD PTR [ebp+0x14]
  79efef:	50                   	push   eax
  79eff0:	56                   	push   esi
  79eff1:	50                   	push   eax
  79eff2:	e8 9d fe ff ff       	call   0x79ee94
  79eff7:	ff 47 08             	inc    DWORD PTR [edi+0x8]
  79effa:	8b d8                	mov    ebx,eax
  79effc:	8b 47 04             	mov    eax,DWORD PTR [edi+0x4]
  79efff:	3b                   	.byte 0x3b
