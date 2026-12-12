
/root/bfh-originals/archive-org/exe/bfheroes.exe:     file format pei-i386


Disassembly of section .text:

00409780 <.text+0x8780>:
  409780:	01 8d 55 f3 52 8d    	add    DWORD PTR [ebp-0x72ad0cab],ecx
  409786:	55                   	push   ebp
  409787:	d0 52 89             	rcl    BYTE PTR [edx-0x77],1
  40978a:	5d                   	pop    ebp
  40978b:	fc                   	cld
  40978c:	ff 50 54             	call   DWORD PTR [eax+0x54]
  40978f:	83 ce ff             	or     esi,0xffffffff
  409792:	8d 4d d0             	lea    ecx,[ebp-0x30]
  409795:	89 75 fc             	mov    DWORD PTR [ebp-0x4],esi
  409798:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  40979e:	68 0c 66 d2 00       	push   0xd2660c
  4097a3:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  4097a6:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  4097ac:	33 ff                	xor    edi,edi
  4097ae:	47                   	inc    edi
  4097af:	68 1c 66 d2 00       	push   0xd2661c
  4097b4:	8d 4d d0             	lea    ecx,[ebp-0x30]
  4097b7:	89 7d fc             	mov    DWORD PTR [ebp-0x4],edi
  4097ba:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  4097c0:	8b 0d 5c f1 1d 01    	mov    ecx,DWORD PTR ds:0x11df15c
  4097c6:	8b 01                	mov    eax,DWORD PTR [ecx]
  4097c8:	8d 55 b4             	lea    edx,[ebp-0x4c]
  4097cb:	52                   	push   edx
  4097cc:	8d 55 d0             	lea    edx,[ebp-0x30]
  4097cf:	52                   	push   edx
  4097d0:	c6 45 fc 02          	mov    BYTE PTR [ebp-0x4],0x2
  4097d4:	ff 50 44             	call   DWORD PTR [eax+0x44]
  4097d7:	8d 4d d0             	lea    ecx,[ebp-0x30]
  4097da:	c6 45 fc 01          	mov    BYTE PTR [ebp-0x4],0x1
  4097de:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  4097e4:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  4097e7:	89 75 fc             	mov    DWORD PTR [ebp-0x4],esi
  4097ea:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  4097f0:	68 2c 66 d2 00       	push   0xd2662c
  4097f5:	8d 4d d0             	lea    ecx,[ebp-0x30]
  4097f8:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  4097fe:	68 9c 64 d2 00       	push   0xd2649c
  409803:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  409806:	c7 45 fc 03 00 00 00 	mov    DWORD PTR [ebp-0x4],0x3
  40980d:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  409813:	8b 0d 5c f1 1d 01    	mov    ecx,DWORD PTR ds:0x11df15c
  409819:	8b 01                	mov    eax,DWORD PTR [ecx]
  40981b:	8d 55 d0             	lea    edx,[ebp-0x30]
  40981e:	52                   	push   edx
  40981f:	8d 55 b4             	lea    edx,[ebp-0x4c]
  409822:	52                   	push   edx
  409823:	c6 45 fc 04          	mov    BYTE PTR [ebp-0x4],0x4
  409827:	ff 50 44             	call   DWORD PTR [eax+0x44]
  40982a:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  40982d:	c6 45 fc 03          	mov    BYTE PTR [ebp-0x4],0x3
  409831:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  409837:	8d 4d d0             	lea    ecx,[ebp-0x30]
  40983a:	89 75 fc             	mov    DWORD PTR [ebp-0x4],esi
  40983d:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  409843:	68 34 66 d2 00       	push   0xd26634
  409848:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  40984b:	c7 45 ec 1e 00 00 00 	mov    DWORD PTR [ebp-0x14],0x1e
  409852:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  409858:	8b 0d 1c c6 1d 01    	mov    ecx,DWORD PTR ds:0x11dc61c
  40985e:	53                   	push   ebx
  40985f:	57                   	push   edi
  409860:	8d 45 ec             	lea    eax,[ebp-0x14]
  409863:	50                   	push   eax
  409864:	8d 45 b4             	lea    eax,[ebp-0x4c]
  409867:	50                   	push   eax
  409868:	c7 45 fc 05 00 00 00 	mov    DWORD PTR [ebp-0x4],0x5
  40986f:	e8 eb c0 00 00       	call   0x41595f
  409874:	89 75 fc             	mov    DWORD PTR [ebp-0x4],esi
  409877:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  40987a:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  409880:	68 24 65 d2 00       	push   0xd26524
  409885:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  409888:	c6 45 f3 01          	mov    BYTE PTR [ebp-0xd],0x1
  40988c:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  409892:	8b 0d 1c c6 1d 01    	mov    ecx,DWORD PTR ds:0x11dc61c
  409898:	53                   	push   ebx
  409899:	57                   	push   edi
  40989a:	8d 45 f3             	lea    eax,[ebp-0xd]
  40989d:	50                   	push   eax
  40989e:	8d 45 b4             	lea    eax,[ebp-0x4c]
  4098a1:	50                   	push   eax
  4098a2:	c7 45 fc 06 00 00 00 	mov    DWORD PTR [ebp-0x4],0x6
  4098a9:	e8 15 c2 00 00       	call   0x415ac3
  4098ae:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  4098b1:	89 75 fc             	mov    DWORD PTR [ebp-0x4],esi
  4098b4:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  4098ba:	68 94 65 d2 00       	push   0xd26594
  4098bf:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  4098c2:	c7 45 ec 64 00 00 00 	mov    DWORD PTR [ebp-0x14],0x64
  4098c9:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  4098cf:	8b 0d 1c c6 1d 01    	mov    ecx,DWORD PTR ds:0x11dc61c
  4098d5:	53                   	push   ebx
  4098d6:	57                   	push   edi
  4098d7:	8d 45 ec             	lea    eax,[ebp-0x14]
  4098da:	50                   	push   eax
  4098db:	8d 45 b4             	lea    eax,[ebp-0x4c]
  4098de:	50                   	push   eax
  4098df:	c7 45 fc 07 00 00 00 	mov    DWORD PTR [ebp-0x4],0x7
  4098e6:	e8 26 c1 00 00       	call   0x415a11
  4098eb:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  4098ee:	89 75 fc             	mov    DWORD PTR [ebp-0x4],esi
  4098f1:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  4098f7:	68 4c 66 d2 00       	push   0xd2664c
  4098fc:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  4098ff:	c7 45 ec b0 04 00 00 	mov    DWORD PTR [ebp-0x14],0x4b0
  409906:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  40990c:	8b 0d 1c c6 1d 01    	mov    ecx,DWORD PTR ds:0x11dc61c
  409912:	53                   	push   ebx
  409913:	57                   	push   edi
  409914:	8d 45 ec             	lea    eax,[ebp-0x14]
  409917:	50                   	push   eax
  409918:	8d 45 b4             	lea    eax,[ebp-0x4c]
  40991b:	50                   	push   eax
  40991c:	c7 45 fc 08 00 00 00 	mov    DWORD PTR [ebp-0x4],0x8
  409923:	e8 e9 c0 00 00       	call   0x415a11
  409928:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  40992b:	89 75 fc             	mov    DWORD PTR [ebp-0x4],esi
  40992e:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  409934:	d9 05 ec b0 d2 00    	fld    DWORD PTR ds:0xd2b0ec
  40993a:	68 60 66 d2 00       	push   0xd26660
  40993f:	d9 5d ec             	fstp   DWORD PTR [ebp-0x14]
  409942:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  409945:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  40994b:	8b 0d 1c c6 1d 01    	mov    ecx,DWORD PTR ds:0x11dc61c
  409951:	53                   	push   ebx
  409952:	57                   	push   edi
  409953:	8d 45 ec             	lea    eax,[ebp-0x14]
  409956:	50                   	push   eax
  409957:	8d 45 b4             	lea    eax,[ebp-0x4c]
  40995a:	50                   	push   eax
  40995b:	c7 45 fc 09 00 00 00 	mov    DWORD PTR [ebp-0x4],0x9
  409962:	e8 44 bf 00 00       	call   0x4158ab
  409967:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  40996a:	89 75 fc             	mov    DWORD PTR [ebp-0x4],esi
  40996d:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  409973:	68 80 66 d2 00       	push   0xd26680
  409978:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  40997b:	c7 45 ec 96 00 00 00 	mov    DWORD PTR [ebp-0x14],0x96
  409982:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  409988:	53                   	push   ebx
  409989:	57                   	push   edi
  40998a:	8d 45 ec             	lea    eax,[ebp-0x14]
  40998d:	c7 45 fc 0a 00 00 00 	mov    DWORD PTR [ebp-0x4],0xa
  409994:	50                   	push   eax
  409995:	8b 0d 1c c6 1d 01    	mov    ecx,DWORD PTR ds:0x11dc61c
  40999b:	8d 45 b4             	lea    eax,[ebp-0x4c]
  40999e:	50                   	push   eax
  40999f:	e8 56 be 00 00       	call   0x4157fa
  4099a4:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  4099a7:	89 75 fc             	mov    DWORD PTR [ebp-0x4],esi
  4099aa:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  4099b0:	68 9c 66 d2 00       	push   0xd2669c
  4099b5:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  4099b8:	c7 45 ec 64 00 00 00 	mov    DWORD PTR [ebp-0x14],0x64
  4099bf:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  4099c5:	8b 0d 1c c6 1d 01    	mov    ecx,DWORD PTR ds:0x11dc61c
  4099cb:	53                   	push   ebx
  4099cc:	57                   	push   edi
  4099cd:	8d 45 ec             	lea    eax,[ebp-0x14]
  4099d0:	50                   	push   eax
  4099d1:	8d 45 b4             	lea    eax,[ebp-0x4c]
  4099d4:	50                   	push   eax
  4099d5:	c7 45 fc 0b 00 00 00 	mov    DWORD PTR [ebp-0x4],0xb
  4099dc:	e8 19 be 00 00       	call   0x4157fa
  4099e1:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  4099e4:	89 75 fc             	mov    DWORD PTR [ebp-0x4],esi
  4099e7:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  4099ed:	68 b8 66 d2 00       	push   0xd266b8
  4099f2:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  4099f5:	c6 45 f3 01          	mov    BYTE PTR [ebp-0xd],0x1
  4099f9:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  4099ff:	8b 0d 1c c6 1d 01    	mov    ecx,DWORD PTR ds:0x11dc61c
  409a05:	53                   	push   ebx
  409a06:	57                   	push   edi
  409a07:	8d 45 f3             	lea    eax,[ebp-0xd]
  409a0a:	50                   	push   eax
  409a0b:	8d 45 b4             	lea    eax,[ebp-0x4c]
  409a0e:	50                   	push   eax
  409a0f:	c7 45 fc 0c 00 00 00 	mov    DWORD PTR [ebp-0x4],0xc
  409a16:	e8 a8 c0 00 00       	call   0x415ac3
  409a1b:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  409a1e:	89 75 fc             	mov    DWORD PTR [ebp-0x4],esi
  409a21:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  409a27:	68 d8 66 d2 00       	push   0xd266d8
  409a2c:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  409a2f:	c7 45 ec 0a 00 00 00 	mov    DWORD PTR [ebp-0x14],0xa
  409a36:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  409a3c:	8b 0d 1c c6 1d 01    	mov    ecx,DWORD PTR ds:0x11dc61c
  409a42:	53                   	push   ebx
  409a43:	57                   	push   edi
  409a44:	8d 45 ec             	lea    eax,[ebp-0x14]
  409a47:	50                   	push   eax
  409a48:	8d 45 b4             	lea    eax,[ebp-0x4c]
  409a4b:	50                   	push   eax
  409a4c:	c7 45 fc 0d 00 00 00 	mov    DWORD PTR [ebp-0x4],0xd
  409a53:	e8 a2 bd 00 00       	call   0x4157fa
  409a58:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  409a5b:	89 75 fc             	mov    DWORD PTR [ebp-0x4],esi
  409a5e:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  409a64:	68 e8 66 d2 00       	push   0xd266e8
  409a69:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  409a6c:	c7 45 ec 64 00 00 00 	mov    DWORD PTR [ebp-0x14],0x64
  409a73:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  409a79:	8b 0d 1c c6 1d 01    	mov    ecx,DWORD PTR ds:0x11dc61c
  409a7f:	53                   	push   ebx
  409a80:	57                   	push   edi
  409a81:	8d 45 ec             	lea    eax,[ebp-0x14]
  409a84:	50                   	push   eax
  409a85:	8d 45 b4             	lea    eax,[ebp-0x4c]
  409a88:	50                   	push   eax
  409a89:	c7 45 fc 0e 00 00 00 	mov    DWORD PTR [ebp-0x4],0xe
  409a90:	e8 65 bd 00 00       	call   0x4157fa
  409a95:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  409a98:	89 75 fc             	mov    DWORD PTR [ebp-0x4],esi
  409a9b:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  409aa1:	68 04 67 d2 00       	push   0xd26704
  409aa6:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  409aa9:	c7 45 ec e8 03 00 00 	mov    DWORD PTR [ebp-0x14],0x3e8
  409ab0:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  409ab6:	c7 45 fc 0f 00 00 00 	mov    DWORD PTR [ebp-0x4],0xf
  409abd:	8b 0d 1c c6 1d 01    	mov    ecx,DWORD PTR ds:0x11dc61c
  409ac3:	53                   	push   ebx
  409ac4:	57                   	push   edi
  409ac5:	8d 45 ec             	lea    eax,[ebp-0x14]
  409ac8:	50                   	push   eax
  409ac9:	8d 45 b4             	lea    eax,[ebp-0x4c]
  409acc:	50                   	push   eax
  409acd:	e8 28 bd 00 00       	call   0x4157fa
  409ad2:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  409ad5:	89 75 fc             	mov    DWORD PTR [ebp-0x4],esi
  409ad8:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  409ade:	68 20 67 d2 00       	push   0xd26720
  409ae3:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  409ae6:	88 5d f3             	mov    BYTE PTR [ebp-0xd],bl
  409ae9:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  409aef:	8b 0d 1c c6 1d 01    	mov    ecx,DWORD PTR ds:0x11dc61c
  409af5:	53                   	push   ebx
  409af6:	53                   	push   ebx
  409af7:	8d 45 f3             	lea    eax,[ebp-0xd]
  409afa:	50                   	push   eax
  409afb:	8d 45 b4             	lea    eax,[ebp-0x4c]
  409afe:	50                   	push   eax
  409aff:	c7 45 fc 10 00 00 00 	mov    DWORD PTR [ebp-0x4],0x10
  409b06:	e8 b8 bf 00 00       	call   0x415ac3
  409b0b:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  409b0e:	89 75 fc             	mov    DWORD PTR [ebp-0x4],esi
  409b11:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  409b17:	68 3c 67 d2 00       	push   0xd2673c
  409b1c:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  409b1f:	c6 45 f3 01          	mov    BYTE PTR [ebp-0xd],0x1
  409b23:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  409b29:	8b 0d 1c c6 1d 01    	mov    ecx,DWORD PTR ds:0x11dc61c
  409b2f:	53                   	push   ebx
  409b30:	53                   	push   ebx
  409b31:	8d 45 f3             	lea    eax,[ebp-0xd]
  409b34:	50                   	push   eax
  409b35:	8d 45 b4             	lea    eax,[ebp-0x4c]
  409b38:	50                   	push   eax
  409b39:	c7 45 fc 11 00 00 00 	mov    DWORD PTR [ebp-0x4],0x11
  409b40:	e8 7e bf 00 00       	call   0x415ac3
  409b45:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  409b48:	89 75 fc             	mov    DWORD PTR [ebp-0x4],esi
  409b4b:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  409b51:	68 58 67 d2 00       	push   0xd26758
  409b56:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  409b59:	88 5d f3             	mov    BYTE PTR [ebp-0xd],bl
  409b5c:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  409b62:	8b 0d 1c c6 1d 01    	mov    ecx,DWORD PTR ds:0x11dc61c
  409b68:	53                   	push   ebx
  409b69:	53                   	push   ebx
  409b6a:	8d 45 f3             	lea    eax,[ebp-0xd]
  409b6d:	50                   	push   eax
  409b6e:	8d 45 b4             	lea    eax,[ebp-0x4c]
  409b71:	50                   	push   eax
  409b72:	c7 45 fc 12 00 00 00 	mov    DWORD PTR [ebp-0x4],0x12
  409b79:	e8 f7 bf 00 00       	call   0x415b75
  409b7e:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  409b81:	89 75 fc             	mov    DWORD PTR [ebp-0x4],esi
  409b84:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  409b8a:	68 6c 67 d2 00       	push   0xd2676c
  409b8f:	8d 4d d0             	lea    ecx,[ebp-0x30]
  409b92:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  409b98:	68 80 67 d2 00       	push   0xd26780
  409b9d:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  409ba0:	c7 45 fc 13 00 00 00 	mov    DWORD PTR [ebp-0x4],0x13
  409ba7:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  409bad:	8b 0d 1c c6 1d 01    	mov    ecx,DWORD PTR ds:0x11dc61c
  409bb3:	53                   	push   ebx
  409bb4:	57                   	push   edi
  409bb5:	8d 45 d0             	lea    eax,[ebp-0x30]
  409bb8:	50                   	push   eax
  409bb9:	8d 45 b4             	lea    eax,[ebp-0x4c]
  409bbc:	50                   	push   eax
  409bbd:	c6 45 fc 14          	mov    BYTE PTR [ebp-0x4],0x14
  409bc1:	e8 61 c0 00 00       	call   0x415c27
  409bc6:	c6 45 fc 13          	mov    BYTE PTR [ebp-0x4],0x13
  409bca:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  409bcd:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  409bd3:	8d 4d d0             	lea    ecx,[ebp-0x30]
  409bd6:	89 75 fc             	mov    DWORD PTR [ebp-0x4],esi
  409bd9:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  409bdf:	68 90 67 d2 00       	push   0xd26790
  409be4:	8d 4d b4             	lea    ecx,[ebp-0x4c]
  409be7:	c7 45 ec 52 03 00 00 	mov    DWORD PTR [ebp-0x14],0x352
  409bee:	ff 15 14 95 2b 01    	call   DWORD PTR ds:0x12b9514
  409bf4:	8b 0d 5c f1 1d 01    	mov    ecx,DWORD PTR ds:0x11df15c
  409bfa:	8b 01                	mov    eax,DWORD PTR [ecx]
  409bfc:	8d 55 ec             	lea    edx,[ebp-0x14]
  409bff:	52                   	push   edx
