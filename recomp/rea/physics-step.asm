
/root/bfh-originals/archive-org/exe/bfheroes.exe:     file format pei-i386


Disassembly of section .text:

007d4182 <.text+0x3d3182>:
  7d4182:	83 ec 14             	sub    esp,0x14
  7d4185:	56                   	push   esi
  7d4186:	8b f1                	mov    esi,ecx
  7d4188:	83 be 18 01 00 00 00 	cmp    DWORD PTR [esi+0x118],0x0
  7d418f:	0f 84 a5 00 00 00    	je     0x7d423a
  7d4195:	8b 06                	mov    eax,DWORD PTR [esi]
  7d4197:	57                   	push   edi
  7d4198:	ff 50 34             	call   DWORD PTR [eax+0x34]
  7d419b:	8b 8e 1c 01 00 00    	mov    ecx,DWORD PTR [esi+0x11c]
  7d41a1:	6b c9 28             	imul   ecx,ecx,0x28
  7d41a4:	03 8e 18 01 00 00    	add    ecx,DWORD PTR [esi+0x118]
  7d41aa:	8b f8                	mov    edi,eax
  7d41ac:	8d 47 30             	lea    eax,[edi+0x30]
  7d41af:	50                   	push   eax
  7d41b0:	e8 1d e7 c3 ff       	call   0x4128d2
  7d41b5:	57                   	push   edi
  7d41b6:	8d 4c 24 10          	lea    ecx,[esp+0x10]
  7d41ba:	e8 bf 48 cb ff       	call   0x488a7e
  7d41bf:	8b 8e 18 01 00 00    	mov    ecx,DWORD PTR [esi+0x118]
  7d41c5:	50                   	push   eax
  7d41c6:	8b 86 1c 01 00 00    	mov    eax,DWORD PTR [esi+0x11c]
  7d41cc:	6b c0 28             	imul   eax,eax,0x28
  7d41cf:	8d 4c 08 0c          	lea    ecx,[eax+ecx*1+0xc]
  7d41d3:	e8 dd d1 f5 ff       	call   0x7313b5
  7d41d8:	8b 46 10             	mov    eax,DWORD PTR [esi+0x10]
  7d41db:	8d 88 9c 01 00 00    	lea    ecx,[eax+0x19c]
  7d41e1:	8b 01                	mov    eax,DWORD PTR [ecx]
  7d41e3:	ff 50 40             	call   DWORD PTR [eax+0x40]
  7d41e6:	8b 8e 1c 01 00 00    	mov    ecx,DWORD PTR [esi+0x11c]
  7d41ec:	8b 96 18 01 00 00    	mov    edx,DWORD PTR [esi+0x118]
  7d41f2:	6b c9 28             	imul   ecx,ecx,0x28
  7d41f5:	88 44 11 1c          	mov    BYTE PTR [ecx+edx*1+0x1c],al
  7d41f9:	e8 c9 07 09 00       	call   0x8649c7
  7d41fe:	89 44 24 08          	mov    DWORD PTR [esp+0x8],eax
  7d4202:	db 44 24 08          	fild   DWORD PTR [esp+0x8]
  7d4206:	85 c0                	test   eax,eax
  7d4208:	7d 06                	jge    0x7d4210
  7d420a:	dc 05 88 b1 d2 00    	fadd   QWORD PTR ds:0xd2b188
  7d4210:	8b 86 1c 01 00 00    	mov    eax,DWORD PTR [esi+0x11c]
  7d4216:	8b 8e 18 01 00 00    	mov    ecx,DWORD PTR [esi+0x118]
  7d421c:	6b c0 28             	imul   eax,eax,0x28
  7d421f:	5f                   	pop    edi
  7d4220:	dd 5c 08 20          	fstp   QWORD PTR [eax+ecx*1+0x20]
  7d4224:	ff 86 1c 01 00 00    	inc    DWORD PTR [esi+0x11c]
  7d422a:	83 be 1c 01 00 00 10 	cmp    DWORD PTR [esi+0x11c],0x10
  7d4231:	75 07                	jne    0x7d423a
  7d4233:	83 a6 1c 01 00 00 00 	and    DWORD PTR [esi+0x11c],0x0
  7d423a:	5e                   	pop    esi
  7d423b:	83 c4 14             	add    esp,0x14
  7d423e:	c3                   	ret
  7d423f:	55                   	push   ebp
  7d4240:	8b ec                	mov    ebp,esp
  7d4242:	56                   	push   esi
  7d4243:	8b f1                	mov    esi,ecx
  7d4245:	80 7e 0c 00          	cmp    BYTE PTR [esi+0xc],0x0
  7d4249:	0f 84 d9 00 00 00    	je     0x7d4328
  7d424f:	83 be 18 01 00 00 00 	cmp    DWORD PTR [esi+0x118],0x0
  7d4256:	0f 84 cc 00 00 00    	je     0x7d4328
  7d425c:	d9 05 74 b1 d2 00    	fld    DWORD PTR ds:0xd2b174
  7d4262:	d8 5d 08             	fcomp  DWORD PTR [ebp+0x8]
  7d4265:	df e0                	fnstsw ax
  7d4267:	f6 c4 01             	test   ah,0x1
  7d426a:	0f 84 b8 00 00 00    	je     0x7d4328
  7d4270:	d9 45 08             	fld    DWORD PTR [ebp+0x8]
  7d4273:	53                   	push   ebx
  7d4274:	dc 35 c8 84 d7 00    	fdiv   QWORD PTR ds:0xd784c8
  7d427a:	8b 9e 1c 01 00 00    	mov    ebx,DWORD PTR [esi+0x11c]
  7d4280:	57                   	push   edi
  7d4281:	51                   	push   ecx
  7d4282:	8d 4d 08             	lea    ecx,[ebp+0x8]
  7d4285:	d9 5d 08             	fstp   DWORD PTR [ebp+0x8]
  7d4288:	d9 45 08             	fld    DWORD PTR [ebp+0x8]
  7d428b:	d9 1c 24             	fstp   DWORD PTR [esp]
  7d428e:	e8 a0 d7 ff ff       	call   0x7d1a33
  7d4293:	dd d8                	fstp   st(0)
  7d4295:	d9 45 08             	fld    DWORD PTR [ebp+0x8]
  7d4298:	e8 73 a3 0d 00       	call   0x8ae610
  7d429d:	83 f8 0e             	cmp    eax,0xe
  7d42a0:	7e 03                	jle    0x7d42a5
  7d42a2:	6a 0e                	push   0xe
  7d42a4:	58                   	pop    eax
  7d42a5:	2b d8                	sub    ebx,eax
  7d42a7:	79 05                	jns    0x7d42ae
  7d42a9:	83 c3 10             	add    ebx,0x10
  7d42ac:	78 05                	js     0x7d42b3
  7d42ae:	83 fb 10             	cmp    ebx,0x10
  7d42b1:	7c 03                	jl     0x7d42b6
  7d42b3:	6a 0f                	push   0xf
  7d42b5:	5b                   	pop    ebx
  7d42b6:	8d 7b ff             	lea    edi,[ebx-0x1]
  7d42b9:	85 ff                	test   edi,edi
  7d42bb:	7d 03                	jge    0x7d42c0
  7d42bd:	6a 0f                	push   0xf
  7d42bf:	5f                   	pop    edi
  7d42c0:	8b 86 18 01 00 00    	mov    eax,DWORD PTR [esi+0x118]
  7d42c6:	6b ff 28             	imul   edi,edi,0x28
  7d42c9:	8b 4d 14             	mov    ecx,DWORD PTR [ebp+0x14]
  7d42cc:	03 c7                	add    eax,edi
  7d42ce:	50                   	push   eax
  7d42cf:	e8 fe e5 c3 ff       	call   0x4128d2
  7d42d4:	6b db 28             	imul   ebx,ebx,0x28
  7d42d7:	8b 86 18 01 00 00    	mov    eax,DWORD PTR [esi+0x118]
  7d42dd:	8b 4d 18             	mov    ecx,DWORD PTR [ebp+0x18]
  7d42e0:	03 c3                	add    eax,ebx
  7d42e2:	50                   	push   eax
  7d42e3:	e8 ea e5 c3 ff       	call   0x4128d2
  7d42e8:	8b 86 18 01 00 00    	mov    eax,DWORD PTR [esi+0x118]
  7d42ee:	8b 4d 0c             	mov    ecx,DWORD PTR [ebp+0xc]
  7d42f1:	8d 44 07 0c          	lea    eax,[edi+eax*1+0xc]
  7d42f5:	50                   	push   eax
  7d42f6:	e8 ba d0 f5 ff       	call   0x7313b5
  7d42fb:	8b 86 18 01 00 00    	mov    eax,DWORD PTR [esi+0x118]
  7d4301:	8b 4d 10             	mov    ecx,DWORD PTR [ebp+0x10]
  7d4304:	8d 44 03 0c          	lea    eax,[ebx+eax*1+0xc]
  7d4308:	50                   	push   eax
  7d4309:	e8 a7 d0 f5 ff       	call   0x7313b5
  7d430e:	8b 45 1c             	mov    eax,DWORD PTR [ebp+0x1c]
  7d4311:	85 c0                	test   eax,eax
  7d4313:	74 0d                	je     0x7d4322
  7d4315:	8b 8e 18 01 00 00    	mov    ecx,DWORD PTR [esi+0x118]
  7d431b:	0f b6 4c 0f 1c       	movzx  ecx,BYTE PTR [edi+ecx*1+0x1c]
  7d4320:	89 08                	mov    DWORD PTR [eax],ecx
  7d4322:	5f                   	pop    edi
  7d4323:	b0 01                	mov    al,0x1
  7d4325:	5b                   	pop    ebx
  7d4326:	eb 02                	jmp    0x7d432a
  7d4328:	32 c0                	xor    al,al
  7d432a:	5e                   	pop    esi
  7d432b:	5d                   	pop    ebp
  7d432c:	c2 18 00             	ret    0x18
  7d432f:	80 79 0c 00          	cmp    BYTE PTR [ecx+0xc],0x0
  7d4333:	74 24                	je     0x7d4359
  7d4335:	56                   	push   esi
  7d4336:	ff 74 24 08          	push   DWORD PTR [esp+0x8]
  7d433a:	8d b1 c4 00 00 00    	lea    esi,[ecx+0xc4]
  7d4340:	8b ce                	mov    ecx,esi
  7d4342:	e8 8b e5 c3 ff       	call   0x4128d2
  7d4347:	d9 05 d8 37 e5 00    	fld    DWORD PTR ds:0xe537d8
  7d434d:	51                   	push   ecx
  7d434e:	8b ce                	mov    ecx,esi
  7d4350:	d9 1c 24             	fstp   DWORD PTR [esp]
  7d4353:	e8 7e da ef ff       	call   0x6d1dd6
  7d4358:	5e                   	pop    esi
  7d4359:	c2 04 00             	ret    0x4
