
/root/bfh-originals/archive-org/exe/bfheroes.exe:     file format pei-i386


Disassembly of section .text:

006e78fc <.text+0x2e68fc>:
  6e78fc:	55                   	push   ebp
  6e78fd:	8b ec                	mov    ebp,esp
  6e78ff:	d9 ee                	fldz
  6e7901:	83 ec 14             	sub    esp,0x14
  6e7904:	d8 55 14             	fcom   DWORD PTR [ebp+0x14]
  6e7907:	56                   	push   esi
  6e7908:	8b f1                	mov    esi,ecx
  6e790a:	df e0                	fnstsw ax
  6e790c:	f6 c4 05             	test   ah,0x5
  6e790f:	7a 28                	jp     0x6e7939
  6e7911:	8b 46 10             	mov    eax,DWORD PTR [esi+0x10]
  6e7914:	8d 88 14 03 00 00    	lea    ecx,[eax+0x314]
  6e791a:	d8 19                	fcomp  DWORD PTR [ecx]
  6e791c:	df e0                	fnstsw ax
  6e791e:	f6 c4 05             	test   ah,0x5
  6e7921:	7a 18                	jp     0x6e793b
  6e7923:	d9 01                	fld    DWORD PTR [ecx]
  6e7925:	dc 35 20 45 d4 00    	fdiv   QWORD PTR ds:0xd44520
  6e792b:	d8 4d 14             	fmul   DWORD PTR [ebp+0x14]
  6e792e:	d9 5d 14             	fstp   DWORD PTR [ebp+0x14]
  6e7931:	d9 45 14             	fld    DWORD PTR [ebp+0x14]
  6e7934:	e9 4a 01 00 00       	jmp    0x6e7a83
  6e7939:	dd d8                	fstp   st(0)
  6e793b:	8d 45 08             	lea    eax,[ebp+0x8]
  6e793e:	50                   	push   eax
  6e793f:	8d 45 ec             	lea    eax,[ebp-0x14]
  6e7942:	50                   	push   eax
  6e7943:	8d 4e 78             	lea    ecx,[esi+0x78]
  6e7946:	e8 1e b5 da ff       	call   0x492e69
  6e794b:	8b c8                	mov    ecx,eax
  6e794d:	e8 a4 7e da ff       	call   0x48f7f6
  6e7952:	e8 eb 6e 1c 00       	call   0x8ae842
  6e7957:	d9 5d 14             	fstp   DWORD PTR [ebp+0x14]
  6e795a:	d9 45 14             	fld    DWORD PTR [ebp+0x14]
  6e795d:	8b 4e 10             	mov    ecx,DWORD PTR [esi+0x10]
  6e7960:	d9 5d 14             	fstp   DWORD PTR [ebp+0x14]
  6e7963:	d9 45 14             	fld    DWORD PTR [ebp+0x14]
  6e7966:	d9 81 68 03 00 00    	fld    DWORD PTR [ecx+0x368]
  6e796c:	d8 d9                	fcomp  st(1)
  6e796e:	df e0                	fnstsw ax
  6e7970:	f6 c4 05             	test   ah,0x5
  6e7973:	7a 19                	jp     0x6e798e
  6e7975:	dd d8                	fstp   st(0)
  6e7977:	51                   	push   ecx
  6e7978:	d9 81 70 03 00 00    	fld    DWORD PTR [ecx+0x370]
  6e797e:	51                   	push   ecx
  6e797f:	d9 5c 24 04          	fstp   DWORD PTR [esp+0x4]
  6e7983:	d9 81 6c 03 00 00    	fld    DWORD PTR [ecx+0x36c]
  6e7989:	e9 e7 00 00 00       	jmp    0x6e7a75
  6e798e:	d9 81 68 03 00 00    	fld    DWORD PTR [ecx+0x368]
  6e7994:	d8 d9                	fcomp  st(1)
  6e7996:	df e0                	fnstsw ax
  6e7998:	f6 c4 41             	test   ah,0x41
  6e799b:	75 60                	jne    0x6e79fd
  6e799d:	d9 81 5c 03 00 00    	fld    DWORD PTR [ecx+0x35c]
  6e79a3:	d8 d9                	fcomp  st(1)
  6e79a5:	df e0                	fnstsw ax
  6e79a7:	f6 c4 05             	test   ah,0x5
  6e79aa:	7a 51                	jp     0x6e79fd
  6e79ac:	d8 a1 5c 03 00 00    	fsub   DWORD PTR [ecx+0x35c]
  6e79b2:	8d 81 64 03 00 00    	lea    eax,[ecx+0x364]
  6e79b8:	d9 5d 14             	fstp   DWORD PTR [ebp+0x14]
  6e79bb:	d9 45 14             	fld    DWORD PTR [ebp+0x14]
  6e79be:	d9 81 68 03 00 00    	fld    DWORD PTR [ecx+0x368]
  6e79c4:	d8 a1 5c 03 00 00    	fsub   DWORD PTR [ecx+0x35c]
  6e79ca:	de f9                	fdivp  st(1),st
  6e79cc:	d9 5d 14             	fstp   DWORD PTR [ebp+0x14]
  6e79cf:	d9 81 6c 03 00 00    	fld    DWORD PTR [ecx+0x36c]
  6e79d5:	d8 a1 60 03 00 00    	fsub   DWORD PTR [ecx+0x360]
  6e79db:	d9 5d fc             	fstp   DWORD PTR [ebp-0x4]
  6e79de:	d9 45 fc             	fld    DWORD PTR [ebp-0x4]
  6e79e1:	d8 4d 14             	fmul   DWORD PTR [ebp+0x14]
  6e79e4:	d8 81 60 03 00 00    	fadd   DWORD PTR [ecx+0x360]
  6e79ea:	d9 5d fc             	fstp   DWORD PTR [ebp-0x4]
  6e79ed:	d9 81 70 03 00 00    	fld    DWORD PTR [ecx+0x370]
  6e79f3:	d8 20                	fsub   DWORD PTR [eax]
  6e79f5:	d9 5d f8             	fstp   DWORD PTR [ebp-0x8]
  6e79f8:	d9 45 f8             	fld    DWORD PTR [ebp-0x8]
  6e79fb:	eb 64                	jmp    0x6e7a61
  6e79fd:	d9 05 c0 be df 00    	fld    DWORD PTR ds:0xdfbec0
  6e7a03:	d8 99 5c 03 00 00    	fcomp  DWORD PTR [ecx+0x35c]
  6e7a09:	df e0                	fnstsw ax
  6e7a0b:	f6 c4 41             	test   ah,0x41
  6e7a0e:	75 16                	jne    0x6e7a26
  6e7a10:	dd d8                	fstp   st(0)
  6e7a12:	51                   	push   ecx
  6e7a13:	d9 81 58 03 00 00    	fld    DWORD PTR [ecx+0x358]
  6e7a19:	51                   	push   ecx
  6e7a1a:	d9 5c 24 04          	fstp   DWORD PTR [esp+0x4]
  6e7a1e:	d9 81 54 03 00 00    	fld    DWORD PTR [ecx+0x354]
  6e7a24:	eb 4f                	jmp    0x6e7a75
  6e7a26:	d8 b1 5c 03 00 00    	fdiv   DWORD PTR [ecx+0x35c]
  6e7a2c:	8d 81 58 03 00 00    	lea    eax,[ecx+0x358]
  6e7a32:	d9 5d 14             	fstp   DWORD PTR [ebp+0x14]
  6e7a35:	d9 81 60 03 00 00    	fld    DWORD PTR [ecx+0x360]
  6e7a3b:	d8 a1 54 03 00 00    	fsub   DWORD PTR [ecx+0x354]
  6e7a41:	d9 5d f8             	fstp   DWORD PTR [ebp-0x8]
  6e7a44:	d9 45 f8             	fld    DWORD PTR [ebp-0x8]
  6e7a47:	d8 4d 14             	fmul   DWORD PTR [ebp+0x14]
  6e7a4a:	d8 81 54 03 00 00    	fadd   DWORD PTR [ecx+0x354]
  6e7a50:	d9 5d fc             	fstp   DWORD PTR [ebp-0x4]
  6e7a53:	d9 81 64 03 00 00    	fld    DWORD PTR [ecx+0x364]
  6e7a59:	d8 20                	fsub   DWORD PTR [eax]
  6e7a5b:	d9 5d f8             	fstp   DWORD PTR [ebp-0x8]
  6e7a5e:	d9 45 f8             	fld    DWORD PTR [ebp-0x8]
  6e7a61:	d8 4d 14             	fmul   DWORD PTR [ebp+0x14]
  6e7a64:	51                   	push   ecx
  6e7a65:	51                   	push   ecx
  6e7a66:	d8 00                	fadd   DWORD PTR [eax]
  6e7a68:	d9 5d 14             	fstp   DWORD PTR [ebp+0x14]
  6e7a6b:	d9 45 14             	fld    DWORD PTR [ebp+0x14]
  6e7a6e:	d9 5c 24 04          	fstp   DWORD PTR [esp+0x4]
  6e7a72:	d9 45 fc             	fld    DWORD PTR [ebp-0x4]
  6e7a75:	8d 8e 6c fe ff ff    	lea    ecx,[esi-0x194]
  6e7a7b:	d9 1c 24             	fstp   DWORD PTR [esp]
  6e7a7e:	e8 57 e3 ff ff       	call   0x6e5dda
  6e7a83:	5e                   	pop    esi
  6e7a84:	c9                   	leave
  6e7a85:	c2 10 00             	ret    0x10
