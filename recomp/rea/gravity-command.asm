
/root/bfh-originals/archive-org/exe/bfheroes.exe:     file format pei-i386


Disassembly of section .text:

007bb520 <.text+0x3ba520>:
  7bb520:	15 1c 95 2b 01       	adc    eax,0x12b951c
  7bb525:	eb 09                	jmp    0x7bb530
  7bb527:	8b 4d 08             	mov    ecx,DWORD PTR [ebp+0x8]
  7bb52a:	ff 15 2c 95 2b 01    	call   DWORD PTR ds:0x12b952c
  7bb530:	8b 45 08             	mov    eax,DWORD PTR [ebp+0x8]
  7bb533:	e8 c7 2a 0f 00       	call   0x8adfff
  7bb538:	c2 04 00             	ret    0x4
  7bb53b:	33 c0                	xor    eax,eax
  7bb53d:	39 05 34 6a 1d 01    	cmp    DWORD PTR ds:0x11d6a34,eax
  7bb543:	0f 95 c0             	setne  al
  7bb546:	c3                   	ret
  7bb547:	32 c0                	xor    al,al
  7bb549:	c3                   	ret
  7bb54a:	32 c0                	xor    al,al
  7bb54c:	c2 04 00             	ret    0x4
  7bb54f:	68 84 00 00 00       	push   0x84
  7bb554:	b8 1b 12 c5 00       	mov    eax,0xc5121b
  7bb559:	e8 c9 29 0f 00       	call   0x8adf27
  7bb55e:	8b f9                	mov    edi,ecx
  7bb560:	83 7d 08 01          	cmp    DWORD PTR [ebp+0x8],0x1
  7bb564:	75 3c                	jne    0x7bb5a2
  7bb566:	6a 01                	push   0x1
  7bb568:	6a 01                	push   0x1
  7bb56a:	ff 75 0c             	push   DWORD PTR [ebp+0xc]
  7bb56d:	8d 8d 70 ff ff ff    	lea    ecx,[ebp-0x90]
  7bb573:	ff 15 38 95 2b 01    	call   DWORD PTR ds:0x12b9538
  7bb579:	83 65 fc 00          	and    DWORD PTR [ebp-0x4],0x0
  7bb57d:	be dc 81 1d 01       	mov    esi,0x11d81dc
  7bb582:	56                   	push   esi
  7bb583:	8d 8d 70 ff ff ff    	lea    ecx,[ebp-0x90]
  7bb589:	ff 15 d8 95 2b 01    	call   DWORD PTR ds:0x12b95d8
  7bb58f:	83 4d fc ff          	or     DWORD PTR [ebp-0x4],0xffffffff
  7bb593:	8d 8d 70 ff ff ff    	lea    ecx,[ebp-0x90]
  7bb599:	89 77 24             	mov    DWORD PTR [edi+0x24],esi
  7bb59c:	ff 15 18 95 2b 01    	call   DWORD PTR ds:0x12b9518
  7bb5a2:	e8 58 2a 0f 00       	call   0x8adfff
  7bb5a7:	c2 08 00             	ret    0x8
  7bb5aa:	55                   	push   ebp
  7bb5ab:	8b ec                	mov    ebp,esp
  7bb5ad:	51                   	push   ecx
  7bb5ae:	8b 41 20             	mov    eax,DWORD PTR [ecx+0x20]
  7bb5b1:	85 c0                	test   eax,eax
  7bb5b3:	75 20                	jne    0x7bb5d5
  7bb5b5:	56                   	push   esi
  7bb5b6:	c6 81 a0 00 00 00 01 	mov    BYTE PTR [ecx+0xa0],0x1
  7bb5bd:	8d b1 a4 00 00 00    	lea    esi,[ecx+0xa4]
  7bb5c3:	8b 0d 34 6a 1d 01    	mov    ecx,DWORD PTR ds:0x11d6a34
  7bb5c9:	8b 01                	mov    eax,DWORD PTR [ecx]
  7bb5cb:	ff 50 1c             	call   DWORD PTR [eax+0x1c]
  7bb5ce:	d9 1e                	fstp   DWORD PTR [esi]
  7bb5d0:	8b c6                	mov    eax,esi
  7bb5d2:	5e                   	pop    esi
  7bb5d3:	c9                   	leave
  7bb5d4:	c3                   	ret
  7bb5d5:	83 f8 01             	cmp    eax,0x1
  7bb5d8:	75 21                	jne    0x7bb5fb
  7bb5da:	8b 41 24             	mov    eax,DWORD PTR [ecx+0x24]
  7bb5dd:	d9 00                	fld    DWORD PTR [eax]
  7bb5df:	c6 81 a0 00 00 00 00 	mov    BYTE PTR [ecx+0xa0],0x0
  7bb5e6:	8b 0d 34 6a 1d 01    	mov    ecx,DWORD PTR ds:0x11d6a34
  7bb5ec:	d9 5d fc             	fstp   DWORD PTR [ebp-0x4]
  7bb5ef:	d9 45 fc             	fld    DWORD PTR [ebp-0x4]
  7bb5f2:	8b 01                	mov    eax,DWORD PTR [ecx]
  7bb5f4:	51                   	push   ecx
  7bb5f5:	d9 1c 24             	fstp   DWORD PTR [esp]
  7bb5f8:	ff 50 18             	call   DWORD PTR [eax+0x18]
  7bb5fb:	33 c0                	xor    eax,eax
  7bb5fd:	c9                   	leave
  7bb5fe:	c3                   	ret
  7bb5ff:	8b 44 24 04          	mov    eax,DWORD PTR [esp+0x4]
  7bb603:	83 20 00             	and    DWORD PTR [eax],0x0
  7bb606:	83 60 04 00          	and    DWORD PTR [eax+0x4],0x0
  7bb60a:	c2 04 00             	ret    0x4
  7bb60d:	6a 3c                	push   0x3c
  7bb60f:	b8 64 12 c5 00       	mov    eax,0xc51264
  7bb614:	e8 0e 29 0f 00       	call   0x8adf27
  7bb619:	83 65 f0 00          	and    DWORD PTR [ebp-0x10],0x0
  7bb61d:	8d 4d b8             	lea    ecx,[ebp-0x48]
  7bb620:	ff 15 2c 95 2b 01    	call   DWORD PTR ds:0x12b952c
  7bb626:	8b f0                	mov    esi,eax
  7bb628:	33 db                	xor    ebx,ebx
  7bb62a:	43                   	inc    ebx
  7bb62b:	8d 4d d4             	lea    ecx,[ebp-0x2c]
  7bb62e:	89                   	.byte 0x89
  7bb62f:	5d                   	pop    ebp
