
/root/bfh-originals/archive-org/exe/bfheroes.exe:     file format pei-i386


Disassembly of section .text:

00529c80 <.text+0x128c80>:
  529c80:	8b 10                	mov    edx,DWORD PTR [eax]
  529c82:	51                   	push   ecx
  529c83:	8b c8                	mov    ecx,eax
  529c85:	d9 1c 24             	fstp   DWORD PTR [esp]
  529c88:	ff 92 9c 01 00 00    	call   DWORD PTR [edx+0x19c]
  529c8e:	33 c0                	xor    eax,eax
  529c90:	5e                   	pop    esi
  529c91:	c9                   	leave
  529c92:	c3                   	ret
  529c93:	8b 44 24 04          	mov    eax,DWORD PTR [esp+0x4]
  529c97:	83 20 00             	and    DWORD PTR [eax],0x0
  529c9a:	83 60 04 00          	and    DWORD PTR [eax+0x4],0x0
  529c9e:	c2 04 00             	ret    0x4
  529ca1:	6a 3c                	push   0x3c
  529ca3:	b8 1d 87 bd 00       	mov    eax,0xbd871d
  529ca8:	e8 7a 42 38 00       	call   0x8adf27
  529cad:	83 65 f0 00          	and    DWORD PTR [ebp-0x10],0x0
  529cb1:	8d 4d b8             	lea    ecx,[ebp-0x48]
  529cb4:	ff 15 2c 95 2b 01    	call   DWORD PTR ds:0x12b952c
  529cba:	8b f0                	mov    esi,eax
  529cbc:	33 db                	xor    ebx,ebx
  529cbe:	43                   	inc    ebx
  529cbf:	8d 4d d4             	lea    ecx,[ebp-0x2c]
  529cc2:	89 5d fc             	mov    DWORD PTR [ebp-0x4],ebx
  529cc5:	ff 15 2c 95 2b 01    	call   DWORD PTR ds:0x12b952c
  529ccb:	8b 4d 08             	mov    ecx,DWORD PTR [ebp+0x8]
  529cce:	56                   	push   esi
  529ccf:	50                   	push   eax
  529cd0:	c6 45 fc 02          	mov    BYTE PTR [ebp-0x4],0x2
  529cd4:	e8 68 7b ee ff       	call   0x411841
  529cd9:	8d 4d d4             	lea    ecx,[ebp-0x2c]
  529cdc:	89 5d f0             	mov    DWORD PTR [ebp-0x10],ebx
  529cdf:	88 5d fc             	mov    BYTE PTR [ebp-0x4],bl
  529ce2:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  529ce8:	8d 4d b8             	lea    ecx,[ebp-0x48]
  529ceb:	c6 45 fc 00          	mov    BYTE PTR [ebp-0x4],0x0
  529cef:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  529cf5:	8b 45 08             	mov    eax,DWORD PTR [ebp+0x8]
  529cf8:	e8 02 43 38 00       	call   0x8adfff
  529cfd:	c2 04 00             	ret    0x4
  529d00:	f6 44 24 04 01       	test   BYTE PTR [esp+0x4],0x1
  529d05:	56                   	push   esi
  529d06:	8b f1                	mov    esi,ecx
  529d08:	c7 06 14 b2 d2 00    	mov    DWORD PTR [esi],0xd2b214
  529d0e:	74 07                	je     0x529d17
  529d10:	56                   	push   esi
  529d11:	e8 ac 95 ed ff       	call   0x4032c2
  529d16:	59                   	pop    ecx
  529d17:	8b c6                	mov    eax,esi
  529d19:	5e                   	pop    esi
  529d1a:	c2 04 00             	ret    0x4
  529d1d:	6a 08                	push   0x8
  529d1f:	b8 40 87 bd 00       	mov    eax,0xbd8740
  529d24:	e8 fe 41 38 00       	call   0x8adf27
  529d29:	8b f1                	mov    esi,ecx
  529d2b:	89 75 f0             	mov    DWORD PTR [ebp-0x10],esi
  529d2e:	a1 e0 23 1e 01       	mov    eax,ds:0x11e23e0
  529d33:	89 46 08             	mov    DWORD PTR [esi+0x8],eax
  529d36:	c7 46 0c 78 aa d7 00 	mov    DWORD PTR [esi+0xc],0xd7aa78
  529d3d:	33 c0                	xor    eax,eax
  529d3f:	40                   	inc    eax
  529d40:	c7 06 f4 a9 d7 00    	mov    DWORD PTR [esi],0xd7a9f4
  529d46:	88 86 a1 00 00 00    	mov    BYTE PTR [esi+0xa1],al
  529d4c:	89 46 04             	mov    DWORD PTR [esi+0x4],eax
  529d4f:	8b 15 e4 23 1e 01    	mov    edx,DWORD PTR ds:0x11e23e4
  529d55:	33 c9                	xor    ecx,ecx
  529d57:	89 56 10             	mov    DWORD PTR [esi+0x10],edx
  529d5a:	8a 15 e8 23 1e 01    	mov    dl,BYTE PTR ds:0x11e23e8
  529d60:	bf 24 b7 d2 00       	mov    edi,0xd2b724
  529d65:	56                   	push   esi
  529d66:	89 4d fc             	mov    DWORD PTR [ebp-0x4],ecx
  529d69:	88 56 14             	mov    BYTE PTR [esi+0x14],dl
  529d6c:	89 4e 18             	mov    DWORD PTR [esi+0x18],ecx
  529d6f:	89 46 1c             	mov    DWORD PTR [esi+0x1c],eax
  529d72:	89 7e 4c             	mov    DWORD PTR [esi+0x4c],edi
  529d75:	88 8e a0 00 00 00    	mov    BYTE PTR [esi+0xa0],cl
  529d7b:	e8 ab b5 ff ff       	call   0x52532b
  529d80:	83 ec 1c             	sub    esp,0x1c
  529d83:	8b cc                	mov    ecx,esp
  529d85:	89 65 ec             	mov    DWORD PTR [ebp-0x14],esp
  529d88:	57                   	push   edi
  529d89:	89 7e 50             	mov    DWORD PTR [esi+0x50],edi
  529d8c:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  529d92:	8b ce                	mov    ecx,esi
  529d94:	e8 28 cf ee ff       	call   0x416cc1
  529d99:	89 46 78             	mov    DWORD PTR [esi+0x78],eax
  529d9c:	8b c6                	mov    eax,esi
  529d9e:	e8 5c 42 38 00       	call   0x8adfff
  529da3:	c3                   	ret
  529da4:	68 84 00 00 00       	push   0x84
  529da9:	b8 67 87 bd 00       	mov    eax,0xbd8767
  529dae:	e8 74 41 38 00       	call   0x8adf27
  529db3:	8b f1                	mov    esi,ecx
  529db5:	83 65 f0 00          	and    DWORD PTR [ebp-0x10],0x0
  529db9:	80 be a0 00 00 00 00 	cmp    BYTE PTR [esi+0xa0],0x0
  529dc0:	74 4b                	je     0x529e0d
  529dc2:	6a 01                	push   0x1
  529dc4:	6a 02                	push   0x2
  529dc6:	8d 8d 70 ff ff ff    	lea    ecx,[ebp-0x90]
  529dcc:	ff 15 30 95 2b 01    	call   DWORD PTR ds:0x12b9530
  529dd2:	d9 86 a4 00 00 00    	fld    DWORD PTR [esi+0xa4]
  529dd8:	83 65 fc 00          	and    DWORD PTR [ebp-0x4],0x0
  529ddc:	51                   	push   ecx
  529ddd:	8d 8d 70 ff ff ff    	lea    ecx,[ebp-0x90]
  529de3:	d9 1c 24             	fstp   DWORD PTR [esp]
  529de6:	ff 15 ec 95 2b 01    	call   DWORD PTR ds:0x12b95ec
  529dec:	ff 75 08             	push   DWORD PTR [ebp+0x8]
  529def:	8d 8d 70 ff ff ff    	lea    ecx,[ebp-0x90]
  529df5:	ff 15 24 95 2b 01    	call   DWORD PTR ds:0x12b9524
  529dfb:	83 4d fc ff          	or     DWORD PTR [ebp-0x4],0xffffffff
  529dff:	8d 8d 70 ff ff ff    	lea    ecx,[ebp-0x90]
  529e05:	ff 15 1c 95 2b 01    	call   DWORD PTR ds:0x12b951c
  529e0b:	eb 09                	jmp    0x529e16
  529e0d:	8b 4d 08             	mov    ecx,DWORD PTR [ebp+0x8]
  529e10:	ff 15 2c 95 2b 01    	call   DWORD PTR ds:0x12b952c
  529e16:	8b 45 08             	mov    eax,DWORD PTR [ebp+0x8]
  529e19:	e8 e1 41 38 00       	call   0x8adfff
  529e1e:	c2 04 00             	ret    0x4
  529e21:	8b 0d 68 96 e9 00    	mov    ecx,DWORD PTR ds:0xe99668
  529e27:	e8 17 10 40 00       	call   0x92ae43
  529e2c:	f7 d8                	neg    eax
  529e2e:	1b c0                	sbb    eax,eax
  529e30:	f7 d8                	neg    eax
  529e32:	c3                   	ret
  529e33:	32 c0                	xor    al,al
  529e35:	c3                   	ret
  529e36:	32 c0                	xor    al,al
  529e38:	c2 04 00             	ret    0x4
  529e3b:	68 84 00 00 00       	push   0x84
  529e40:	b8 91 87 bd 00       	mov    eax,0xbd8791
  529e45:	e8 dd 40 38 00       	call   0x8adf27
  529e4a:	8b f9                	mov    edi,ecx
  529e4c:	83 7d 08 01          	cmp    DWORD PTR [ebp+0x8],0x1
  529e50:	75 3c                	jne    0x529e8e
  529e52:	6a 01                	push   0x1
  529e54:	6a 01                	push   0x1
  529e56:	ff 75 0c             	push   DWORD PTR [ebp+0xc]
  529e59:	8d 8d 70 ff ff ff    	lea    ecx,[ebp-0x90]
  529e5f:	ff 15 38 95 2b 01    	call   DWORD PTR ds:0x12b9538
  529e65:	83 65 fc 00          	and    DWORD PTR [ebp-0x4],0x0
  529e69:	be 00 96 17 01       	mov    esi,0x1179600
  529e6e:	56                   	push   esi
  529e6f:	8d 8d 70 ff ff ff    	lea    ecx,[ebp-0x90]
  529e75:	ff 15 d8 95 2b 01    	call   DWORD PTR ds:0x12b95d8
  529e7b:	83 4d fc ff          	or     DWORD PTR [ebp-0x4],0xffffffff
  529e7f:	8d 8d 70 ff ff ff    	lea    ecx,[ebp-0x90]
  529e85:	89 77 24             	mov    DWORD PTR [edi+0x24],esi
  529e88:	ff 15 18 95 2b 01    	call   DWORD PTR ds:0x12b9518
  529e8e:	e8 6c 41 38 00       	call   0x8adfff
  529e93:	c2 08 00             	ret    0x8
  529e96:	55                   	push   ebp
  529e97:	8b ec                	mov    ebp,esp
  529e99:	51                   	push   ecx
  529e9a:	56                   	push   esi
  529e9b:	8b f1                	mov    esi,ecx
  529e9d:	8b 46 20             	mov    eax,DWORD PTR [esi+0x20]
  529ea0:	85 c0                	test   eax,eax
  529ea2:	75 28                	jne    0x529ecc
  529ea4:	c6 86 a0 00 00 00 01 	mov    BYTE PTR [esi+0xa0],0x1
  529eab:	8b 0d 68 96 e9 00    	mov    ecx,DWORD PTR ds:0xe99668
  529eb1:	e8 8d 0f 40 00       	call   0x92ae43
  529eb6:	8b 10                	mov    edx,DWORD PTR [eax]
  529eb8:	8b c8                	mov    ecx,eax
  529eba:	81 c6 a4 00 00 00    	add    esi,0xa4
  529ec0:	ff 92 24 02 00 00    	call   DWORD PTR [edx+0x224]
  529ec6:	d9 1e                	fstp   DWORD PTR [esi]
  529ec8:	8b c6                	mov    eax,esi
  529eca:	eb 32                	jmp    0x529efe
  529ecc:	83 f8 01             	cmp    eax,0x1
  529ecf:	75                   	.byte 0x75
