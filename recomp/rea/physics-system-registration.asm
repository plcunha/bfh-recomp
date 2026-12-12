
/root/bfh-originals/archive-org/exe/bfheroes.exe:     file format pei-i386


Disassembly of section .text:

007bf760 <.text+0x3be760>:
  7bf760:	f0 88 5d fc          	lock mov BYTE PTR [ebp-0x4],bl
  7bf764:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  7bf76a:	8d 4d b8             	lea    ecx,[ebp-0x48]
  7bf76d:	c6 45 fc 00          	mov    BYTE PTR [ebp-0x4],0x0
  7bf771:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  7bf777:	8b 45 08             	mov    eax,DWORD PTR [ebp+0x8]
  7bf77a:	e8 80 e8 0e 00       	call   0x8adfff
  7bf77f:	c2 04 00             	ret    0x4
  7bf782:	f6 44 24 04 01       	test   BYTE PTR [esp+0x4],0x1
  7bf787:	56                   	push   esi
  7bf788:	8b f1                	mov    esi,ecx
  7bf78a:	c7 06 14 b2 d2 00    	mov    DWORD PTR [esi],0xd2b214
  7bf790:	74 07                	je     0x7bf799
  7bf792:	56                   	push   esi
  7bf793:	e8 2a 3b c4 ff       	call   0x4032c2
  7bf798:	59                   	pop    ecx
  7bf799:	8b c6                	mov    eax,esi
  7bf79b:	5e                   	pop    esi
  7bf79c:	c2 04 00             	ret    0x4
  7bf79f:	68 90 00 00 00       	push   0x90
  7bf7a4:	b8 40 28 c5 00       	mov    eax,0xc52840
  7bf7a9:	e8 79 e7 0e 00       	call   0x8adf27
  7bf7ae:	68 fc 1d e5 00       	push   0xe51dfc
  7bf7b3:	8d 4d d8             	lea    ecx,[ebp-0x28]
  7bf7b6:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  7bf7bc:	83 65 fc 00          	and    DWORD PTR [ebp-0x4],0x0
  7bf7c0:	6a 01                	push   0x1
  7bf7c2:	ff 35 5c 3a e5 00    	push   DWORD PTR ds:0xe53a5c
  7bf7c8:	8d 45 d8             	lea    eax,[ebp-0x28]
  7bf7cb:	ff 35 58 3a e5 00    	push   DWORD PTR ds:0xe53a58
  7bf7d1:	8d 4d ac             	lea    ecx,[ebp-0x54]
  7bf7d4:	68 34 6a 1d 01       	push   0x11d6a34
  7bf7d9:	50                   	push   eax
  7bf7da:	e8 1d 6e c4 ff       	call   0x4065fc
  7bf7df:	8b 75 08             	mov    esi,DWORD PTR [ebp+0x8]
  7bf7e2:	50                   	push   eax
  7bf7e3:	8b ce                	mov    ecx,esi
  7bf7e5:	c6 45 fc 01          	mov    BYTE PTR [ebp-0x4],0x1
  7bf7e9:	e8 14 d0 c8 ff       	call   0x44c802
  7bf7ee:	8d 4d ac             	lea    ecx,[ebp-0x54]
  7bf7f1:	c6 45 fc 00          	mov    BYTE PTR [ebp-0x4],0x0
  7bf7f5:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  7bf7fb:	83 4d fc ff          	or     DWORD PTR [ebp-0x4],0xffffffff
  7bf7ff:	8d 4d d8             	lea    ecx,[ebp-0x28]
  7bf802:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  7bf808:	68 e8 1d e5 00       	push   0xe51de8
  7bf80d:	8d 4d d8             	lea    ecx,[ebp-0x28]
  7bf810:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  7bf816:	6a 01                	push   0x1
  7bf818:	ff 35 9c 3a e5 00    	push   DWORD PTR ds:0xe53a9c
  7bf81e:	8d 45 d8             	lea    eax,[ebp-0x28]
  7bf821:	ff 35 98 3a e5 00    	push   DWORD PTR ds:0xe53a98
  7bf827:	8d 4d ac             	lea    ecx,[ebp-0x54]
  7bf82a:	68 2c 6a 1d 01       	push   0x11d6a2c
  7bf82f:	50                   	push   eax
  7bf830:	c7 45 fc 02 00 00 00 	mov    DWORD PTR [ebp-0x4],0x2
  7bf837:	e8 c0 6d c4 ff       	call   0x4065fc
  7bf83c:	50                   	push   eax
  7bf83d:	8b ce                	mov    ecx,esi
  7bf83f:	c6 45 fc 03          	mov    BYTE PTR [ebp-0x4],0x3
  7bf843:	e8 ba cf c8 ff       	call   0x44c802
  7bf848:	8d 4d ac             	lea    ecx,[ebp-0x54]
  7bf84b:	c6 45 fc 02          	mov    BYTE PTR [ebp-0x4],0x2
  7bf84f:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  7bf855:	83 4d fc ff          	or     DWORD PTR [ebp-0x4],0xffffffff
  7bf859:	8d 4d d8             	lea    ecx,[ebp-0x28]
  7bf85c:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  7bf862:	68 d0 1d e5 00       	push   0xe51dd0
  7bf867:	8d 4d d8             	lea    ecx,[ebp-0x28]
  7bf86a:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  7bf870:	6a 01                	push   0x1
  7bf872:	ff 35 a4 3a e5 00    	push   DWORD PTR ds:0xe53aa4
  7bf878:	8d 45 d8             	lea    eax,[ebp-0x28]
  7bf87b:	ff                   	.byte 0xff
  7bf87c:	35                   	.byte 0x35
  7bf87d:	a0                   	.byte 0xa0
  7bf87e:	3a e5                	cmp    ah,ch
