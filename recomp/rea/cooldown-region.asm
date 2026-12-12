
/root/bfh-originals/archive-org/exe/bfheroes.exe:     file format pei-i386


Disassembly of section .text:

00775254 <.text+0x374254>:
  775254:	8b 41 08             	mov    eax,DWORD PTR [ecx+0x8]
  775257:	c3                   	ret
  775258:	8b c1                	mov    eax,ecx
  77525a:	8b 4c 24 04          	mov    ecx,DWORD PTR [esp+0x4]
  77525e:	3b 0d 80 8f e7 00    	cmp    ecx,DWORD PTR ds:0xe78f80
  775264:	74 2c                	je     0x775292
  775266:	3b 0d 98 95 e9 00    	cmp    ecx,DWORD PTR ds:0xe99598
  77526c:	74 24                	je     0x775292
  77526e:	3b 0d 30 ab d3 00    	cmp    ecx,DWORD PTR ds:0xd3ab30
  775274:	75 09                	jne    0x77527f
  775276:	85 c0                	test   eax,eax
  775278:	74 16                	je     0x775290
  77527a:	83 c0 04             	add    eax,0x4
  77527d:	eb 13                	jmp    0x775292
  77527f:	3b 0d 38 ab d3 00    	cmp    ecx,DWORD PTR ds:0xd3ab38
  775285:	75 09                	jne    0x775290
  775287:	85 c0                	test   eax,eax
  775289:	74 05                	je     0x775290
  77528b:	83 c0 18             	add    eax,0x18
  77528e:	eb 02                	jmp    0x775292
  775290:	33 c0                	xor    eax,eax
  775292:	c2 04 00             	ret    0x4
  775295:	a1 38 ab d3 00       	mov    eax,ds:0xd3ab38
  77529a:	c3                   	ret
  77529b:	32 c0                	xor    al,al
  77529d:	c3                   	ret
  77529e:	c2 04 00             	ret    0x4
  7752a1:	83 e9 04             	sub    ecx,0x4
  7752a4:	e9 af ff ff ff       	jmp    0x775258
  7752a9:	83 e9 18             	sub    ecx,0x18
  7752ac:	e9 a7 ff ff ff       	jmp    0x775258
  7752b1:	ff 41 1c             	inc    DWORD PTR [ecx+0x1c]
  7752b4:	8b 41 1c             	mov    eax,DWORD PTR [ecx+0x1c]
  7752b7:	c3                   	ret
  7752b8:	8b 41 1c             	mov    eax,DWORD PTR [ecx+0x1c]
  7752bb:	c3                   	ret
  7752bc:	ff 49 1c             	dec    DWORD PTR [ecx+0x1c]
  7752bf:	56                   	push   esi
  7752c0:	8b 71 1c             	mov    esi,DWORD PTR [ecx+0x1c]
  7752c3:	85 f6                	test   esi,esi
  7752c5:	75 07                	jne    0x7752ce
  7752c7:	51                   	push   ecx
  7752c8:	e8 f5 df c8 ff       	call   0x4032c2
  7752cd:	59                   	pop    ecx
  7752ce:	8b c6                	mov    eax,esi
  7752d0:	5e                   	pop    esi
  7752d1:	c3                   	ret
  7752d2:	83 e9 18             	sub    ecx,0x18
  7752d5:	e9 d7 ff ff ff       	jmp    0x7752b1
  7752da:	83 e9 04             	sub    ecx,0x4
  7752dd:	e9 d6 ff ff ff       	jmp    0x7752b8
  7752e2:	83 e9 18             	sub    ecx,0x18
  7752e5:	e9 d2 ff ff ff       	jmp    0x7752bc
  7752ea:	83 e9 04             	sub    ecx,0x4
  7752ed:	e9 bf ff ff ff       	jmp    0x7752b1
  7752f2:	83 e9 04             	sub    ecx,0x4
  7752f5:	e9 c2 ff ff ff       	jmp    0x7752bc
  7752fa:	83 e9 18             	sub    ecx,0x18
  7752fd:	e9 b6 ff ff ff       	jmp    0x7752b8
  775302:	8b c1                	mov    eax,ecx
  775304:	8b 4c 24 04          	mov    ecx,DWORD PTR [esp+0x4]
  775308:	3b 0d 80 8f e7 00    	cmp    ecx,DWORD PTR ds:0xe78f80
  77530e:	74 2c                	je     0x77533c
  775310:	3b 0d 34 98 e9 00    	cmp    ecx,DWORD PTR ds:0xe99834
  775316:	74 24                	je     0x77533c
  775318:	3b 0d 28 ab d3 00    	cmp    ecx,DWORD PTR ds:0xd3ab28
  77531e:	75 09                	jne    0x775329
  775320:	85 c0                	test   eax,eax
  775322:	74 16                	je     0x77533a
  775324:	83 c0 04             	add    eax,0x4
  775327:	eb 13                	jmp    0x77533c
  775329:	3b 0d 40 ab d3 00    	cmp    ecx,DWORD PTR ds:0xd3ab40
  77532f:	75 09                	jne    0x77533a
  775331:	85 c0                	test   eax,eax
  775333:	74 05                	je     0x77533a
  775335:	83 c0 24             	add    eax,0x24
  775338:	eb 02                	jmp    0x77533c
  77533a:	33 c0                	xor    eax,eax
  77533c:	c2 04 00             	ret    0x4
  77533f:	a1 44 ab d3 00       	mov    eax,ds:0xd3ab44
  775344:	c3                   	ret
  775345:	a1 40 ab d3 00       	mov    eax,ds:0xd3ab40
  77534a:	c3                   	ret
  77534b:	8b 44 24 04          	mov    eax,DWORD PTR [esp+0x4]
  77534f:	89 41 14             	mov    DWORD PTR [ecx+0x14],eax
  775352:	c2 04 00             	ret    0x4
  775355:	8b 41 14             	mov    eax,DWORD PTR [ecx+0x14]
  775358:	c3                   	ret
  775359:	83 e9 24             	sub    ecx,0x24
  77535c:	e9 a1 ff ff ff       	jmp    0x775302
  775361:	83 e9 04             	sub    ecx,0x4
  775364:	e9 99 ff ff ff       	jmp    0x775302
  775369:	ff 41 28             	inc    DWORD PTR [ecx+0x28]
  77536c:	8b 41 28             	mov    eax,DWORD PTR [ecx+0x28]
  77536f:	c3                   	ret
  775370:	8b 41 28             	mov    eax,DWORD PTR [ecx+0x28]
  775373:	c3                   	ret
  775374:	83 c1 08             	add    ecx,0x8
  775377:	ff 25 10 95 2b 01    	jmp    DWORD PTR ds:0x12b9510
  77537d:	83 e9 04             	sub    ecx,0x4
  775380:	e9 e4 ff ff ff       	jmp    0x775369
  775385:	83 e9 24             	sub    ecx,0x24
  775388:	e9 dc ff ff ff       	jmp    0x775369
  77538d:	83 e9 04             	sub    ecx,0x4
  775390:	e9 db ff ff ff       	jmp    0x775370
  775395:	83 e9 24             	sub    ecx,0x24
  775398:	e9 d3 ff ff ff       	jmp    0x775370
  77539d:	56                   	push   esi
  77539e:	8b f1                	mov    esi,ecx
  7753a0:	8d 4e 08             	lea    ecx,[esi+0x8]
  7753a3:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  7753a9:	f6 44 24 08 01       	test   BYTE PTR [esp+0x8],0x1
  7753ae:	74 07                	je     0x7753b7
  7753b0:	56                   	push   esi
  7753b1:	e8 0c df c8 ff       	call   0x4032c2
  7753b6:	59                   	pop    ecx
  7753b7:	8b c6                	mov    eax,esi
  7753b9:	5e                   	pop    esi
  7753ba:	c2 04 00             	ret    0x4
  7753bd:	ff 49 28             	dec    DWORD PTR [ecx+0x28]
  7753c0:	56                   	push   esi
  7753c1:	8b 71 28             	mov    esi,DWORD PTR [ecx+0x28]
  7753c4:	85 f6                	test   esi,esi
  7753c6:	75 07                	jne    0x7753cf
  7753c8:	6a 01                	push   0x1
  7753ca:	e8 ce ff ff ff       	call   0x77539d
  7753cf:	8b c6                	mov    eax,esi
  7753d1:	5e                   	pop    esi
  7753d2:	c3                   	ret
  7753d3:	83 e9 04             	sub    ecx,0x4
  7753d6:	e9 e2 ff ff ff       	jmp    0x7753bd
  7753db:	83 e9 24             	sub    ecx,0x24
  7753de:	e9 da ff ff ff       	jmp    0x7753bd
  7753e3:	8b c1                	mov    eax,ecx
  7753e5:	c7 00 34 e9 e2 00    	mov    DWORD PTR [eax],0xe2e934
  7753eb:	c3                   	ret
  7753ec:	8b c1                	mov    eax,ecx
  7753ee:	c7 00 50 e9 e2 00    	mov    DWORD PTR [eax],0xe2e950
  7753f4:	c3                   	ret
  7753f5:	56                   	push   esi
  7753f6:	8b f1                	mov    esi,ecx
  7753f8:	80 7e 0c 00          	cmp    BYTE PTR [esi+0xc],0x0
  7753fc:	75 0c                	jne    0x77540a
  7753fe:	e8 7f f5 0e 00       	call   0x864982
  775403:	d9 5e 10             	fstp   DWORD PTR [esi+0x10]
  775406:	c6 46 0c 01          	mov    BYTE PTR [esi+0xc],0x1
  77540a:	5e                   	pop    esi
  77540b:	c3                   	ret
  77540c:	80 79 0c 00          	cmp    BYTE PTR [ecx+0xc],0x0
  775410:	74 04                	je     0x775416
  775412:	c6 41 0c 00          	mov    BYTE PTR [ecx+0xc],0x0
  775416:	c3                   	ret
  775417:	8a 41 0c             	mov    al,BYTE PTR [ecx+0xc]
  77541a:	c3                   	ret
  77541b:	55                   	push   ebp
  77541c:	8b ec                	mov    ebp,esp
  77541e:	51                   	push   ecx
  77541f:	51                   	push   ecx
  775420:	56                   	push   esi
  775421:	8b f1                	mov    esi,ecx
  775423:	80 7e 24 00          	cmp    BYTE PTR [esi+0x24],0x0
  775427:	74 39                	je     0x775462
  775429:	e8 54 f5 0e 00       	call   0x864982
  77542e:	d9 5d fc             	fstp   DWORD PTR [ebp-0x4]
  775431:	8b 46 20             	mov    eax,DWORD PTR [esi+0x20]
  775434:	d9 45 fc             	fld    DWORD PTR [ebp-0x4]
  775437:	8d 48 24             	lea    ecx,[eax+0x24]
  77543a:	dd 5d f8             	fstp   QWORD PTR [ebp-0x8]
  77543d:	8b 01                	mov    eax,DWORD PTR [ecx]
  77543f:	ff 50 14             	call   DWORD PTR [eax+0x14]
  775442:	d8 46 28             	fadd   DWORD PTR [esi+0x28]
  775445:	dc 5d f8             	fcomp  QWORD PTR [ebp-0x8]
  775448:	df e0                	fnstsw ax
  77544a:	f6 c4 05             	test   ah,0x5
  77544d:	7a 13                	jp     0x775462
  77544f:	8d 4e 04             	lea    ecx,[esi+0x4]
  775452:	8b 01                	mov    eax,DWORD PTR [ecx]
  775454:	ff 50 10             	call   DWORD PTR [eax+0x10]
  775457:	8d 88 70 01 00 00    	lea    ecx,[eax+0x170]
  77545d:	8b 01                	mov    eax,DWORD PTR [ecx]
  77545f:	ff 50 2c             	call   DWORD PTR [eax+0x2c]
  775462:	5e                   	pop    esi
  775463:	c9                   	leave
  775464:	c2 04 00             	ret    0x4
  775467:	56                   	push   esi
  775468:	57                   	push   edi
  775469:	8b 7c 24 0c          	mov    edi,DWORD PTR [esp+0xc]
  77546d:	8b f1                	mov    esi,ecx
  77546f:	85 ff                	test   edi,edi
  775471:	74 05                	je     0x775478
  775473:	8d 47 04             	lea    eax,[edi+0x4]
  775476:	eb 02                	jmp    0x77547a
  775478:	33 c0                	xor    eax,eax
  77547a:	50                   	push   eax
  77547b:	e8 18 e3 03 00       	call   0x7b3798
  775480:	d9 05 70 b1 d2 00    	fld    DWORD PTR ds:0xd2b170
  775486:	c7 46 18 50 e9 e2 00 	mov    DWORD PTR [esi+0x18],0xe2e950
  77548d:	c7 06 ac e9 e2 00    	mov    DWORD PTR [esi],0xe2e9ac
  775493:	c7 46 04 90 e9 e2 00 	mov    DWORD PTR [esi+0x4],0xe2e990
  77549a:	c7 46 18 70 e9 e2 00 	mov    DWORD PTR [esi+0x18],0xe2e970
  7754a1:	c7 46 1c 01 00 00 00 	mov    DWORD PTR [esi+0x1c],0x1
  7754a8:	d9 5e 28             	fstp   DWORD PTR [esi+0x28]
  7754ab:	89 7e 20             	mov    DWORD PTR [esi+0x20],edi
  7754ae:	5f                   	pop    edi
  7754af:	c6 46 24 00          	mov    BYTE PTR [esi+0x24],0x0
  7754b3:	8b c6                	mov    eax,esi
  7754b5:	5e                   	pop    esi
  7754b6:	c2 04 00             	ret    0x4
  7754b9:	56                   	push   esi
  7754ba:	8b f1                	mov    esi,ecx
  7754bc:	e8 2f fd ff ff       	call   0x7751f0
  7754c1:	d9 05 70 b1 d2 00    	fld    DWORD PTR ds:0xd2b170
  7754c7:	c7 46 24 34 e9 e2 00 	mov    DWORD PTR [esi+0x24],0xe2e934
  7754ce:	c7 06 24 ea e2 00    	mov    DWORD PTR [esi],0xe2ea24
  7754d4:	c7 46 04 08 ea e2 00 	mov    DWORD PTR [esi+0x4],0xe2ea08
  7754db:	c7 46 24 ec e9 e2 00 	mov    DWORD PTR [esi+0x24],0xe2e9ec
  7754e2:	c7 46 28 01 00 00 00 	mov    DWORD PTR [esi+0x28],0x1
  7754e9:	d9 5e 2c             	fstp   DWORD PTR [esi+0x2c]
  7754ec:	8b c6                	mov    eax,esi
  7754ee:	5e                   	pop    esi
  7754ef:	c3                   	ret
  7754f0:	6a 04                	push   0x4
  7754f2:	b8 7a 90 c4 00       	mov    eax,0xc4907a
  7754f7:	e8 2b 8a 13 00       	call   0x8adf27
  7754fc:	8b f1                	mov    esi,ecx
  7754fe:	6a 2c                	push   0x2c
  775500:	e8 97 dd c8 ff       	call   0x40329c
  775505:	59                   	pop    ecx
  775506:	8b c8                	mov    ecx,eax
  775508:	89 4d f0             	mov    DWORD PTR [ebp-0x10],ecx
  77550b:	33 c0                	xor    eax,eax
  77550d:	89 45 fc             	mov    DWORD PTR [ebp-0x4],eax
  775510:	3b c8                	cmp    ecx,eax
  775512:	74 06                	je     0x77551a
  775514:	56                   	push   esi
  775515:	e8 4d ff ff ff       	call   0x775467
  77551a:	e8 e0 8a 13 00       	call   0x8adfff
  77551f:	c3                   	ret
  775520:	8b c1                	mov    eax,ecx
  775522:	8b 4c 24 04          	mov    ecx,DWORD PTR [esp+0x4]
  775526:	3b 0d 80 8f e7 00    	cmp    ecx,DWORD PTR ds:0xe78f80
  77552c:	74 2c                	je     0x77555a
  77552e:	3b 0d 98 95 e9 00    	cmp    ecx,DWORD PTR ds:0xe99598
  775534:	74 24                	je     0x77555a
  775536:	3b 0d 30 ab d3 00    	cmp    ecx,DWORD PTR ds:0xd3ab30
  77553c:	75 09                	jne    0x775547
  77553e:	85 c0                	test   eax,eax
  775540:	74 16                	je     0x775558
  775542:	83 c0 04             	add    eax,0x4
  775545:	eb 13                	jmp    0x77555a
  775547:	3b 0d 48 ab d3 00    	cmp    ecx,DWORD PTR ds:0xd3ab48
  77554d:	75 09                	jne    0x775558
  77554f:	85 c0                	test   eax,eax
  775551:	74 05                	je     0x775558
  775553:	83 c0 18             	add    eax,0x18
  775556:	eb 02                	jmp    0x77555a
  775558:	33 c0                	xor    eax,eax
  77555a:	c2 04 00             	ret    0x4
  77555d:	a1 48 ab d3 00       	mov    eax,ds:0xd3ab48
  775562:	c3                   	ret
  775563:	b0 01                	mov    al,0x1
  775565:	c3                   	ret
  775566:	83 e9 04             	sub    ecx,0x4
  775569:	e9 b2 ff ff ff       	jmp    0x775520
  77556e:	83 e9 18             	sub    ecx,0x18
  775571:	e9 aa ff ff ff       	jmp    0x775520
  775576:	ff 41 1c             	inc    DWORD PTR [ecx+0x1c]
  775579:	8b 41 1c             	mov    eax,DWORD PTR [ecx+0x1c]
  77557c:	c3                   	ret
  77557d:	8b 41 1c             	mov    eax,DWORD PTR [ecx+0x1c]
  775580:	c3                   	ret
  775581:	ff 49 1c             	dec    DWORD PTR [ecx+0x1c]
  775584:	56                   	push   esi
  775585:	8b 71 1c             	mov    esi,DWORD PTR [ecx+0x1c]
  775588:	85 f6                	test   esi,esi
  77558a:	75 07                	jne    0x775593
  77558c:	51                   	push   ecx
  77558d:	e8 30 dd c8 ff       	call   0x4032c2
  775592:	59                   	pop    ecx
  775593:	8b c6                	mov    eax,esi
  775595:	5e                   	pop    esi
  775596:	c3                   	ret
  775597:	83 e9 04             	sub    ecx,0x4
  77559a:	e9 de ff ff ff       	jmp    0x77557d
  77559f:	83 e9 18             	sub    ecx,0x18
  7755a2:	e9 da ff ff ff       	jmp    0x775581
  7755a7:	83 e9 04             	sub    ecx,0x4
  7755aa:	e9 c7 ff ff ff       	jmp    0x775576
  7755af:	83 e9 04             	sub    ecx,0x4
  7755b2:	e9 ca ff ff ff       	jmp    0x775581
  7755b7:	83 e9 18             	sub    ecx,0x18
  7755ba:	e9 be ff ff ff       	jmp    0x77557d
  7755bf:	83 e9 18             	sub    ecx,0x18
  7755c2:	e9 af ff ff ff       	jmp    0x775576
  7755c7:	8b c1                	mov    eax,ecx
  7755c9:	8b 4c 24 04          	mov    ecx,DWORD PTR [esp+0x4]
  7755cd:	3b 0d 80 8f e7 00    	cmp    ecx,DWORD PTR ds:0xe78f80
  7755d3:	74 2c                	je     0x775601
  7755d5:	3b 0d 34 98 e9 00    	cmp    ecx,DWORD PTR ds:0xe99834
  7755db:	74 24                	je     0x775601
  7755dd:	3b 0d 28 ab d3 00    	cmp    ecx,DWORD PTR ds:0xd3ab28
  7755e3:	75 09                	jne    0x7755ee
  7755e5:	85 c0                	test   eax,eax
  7755e7:	74 16                	je     0x7755ff
  7755e9:	83 c0 04             	add    eax,0x4
  7755ec:	eb 13                	jmp    0x775601
  7755ee:	3b 0d 50 ab d3 00    	cmp    ecx,DWORD PTR ds:0xd3ab50
  7755f4:	75 09                	jne    0x7755ff
  7755f6:	85 c0                	test   eax,eax
  7755f8:	74 05                	je     0x7755ff
  7755fa:	83 c0 24             	add    eax,0x24
  7755fd:	eb 02                	jmp    0x775601
  7755ff:	33 c0                	xor    eax,eax
  775601:	c2 04 00             	ret    0x4
  775604:	a1 54 ab d3 00       	mov    eax,ds:0xd3ab54
  775609:	c3                   	ret
  77560a:	a1 50 ab d3 00       	mov    eax,ds:0xd3ab50
  77560f:	c3                   	ret
  775610:	d9 44 24 04          	fld    DWORD PTR [esp+0x4]
  775614:	d9 59 08             	fstp   DWORD PTR [ecx+0x8]
  775617:	c2 04 00             	ret    0x4
  77561a:	d9 41 08             	fld    DWORD PTR [ecx+0x8]
  77561d:	c3                   	ret
  77561e:	83 e9 04             	sub    ecx,0x4
  775621:	e9 a1 ff ff ff       	jmp    0x7755c7
  775626:	83 e9 24             	sub    ecx,0x24
  775629:	e9 99 ff ff ff       	jmp    0x7755c7
  77562e:	ff 41 28             	inc    DWORD PTR [ecx+0x28]
  775631:	8b 41 28             	mov    eax,DWORD PTR [ecx+0x28]
  775634:	c3                   	ret
  775635:	8b 41 28             	mov    eax,DWORD PTR [ecx+0x28]
  775638:	c3                   	ret
  775639:	83 c1 08             	add    ecx,0x8
  77563c:	ff 25 10 95 2b 01    	jmp    DWORD PTR ds:0x12b9510
  775642:	83 e9 04             	sub    ecx,0x4
  775645:	e9 eb ff ff ff       	jmp    0x775635
  77564a:	83 e9 24             	sub    ecx,0x24
  77564d:	e9 e3 ff ff ff       	jmp    0x775635
  775652:	83 e9 04             	sub    ecx,0x4
  775655:	e9 d4 ff ff ff       	jmp    0x77562e
  77565a:	83 e9 24             	sub    ecx,0x24
  77565d:	e9 cc ff ff ff       	jmp    0x77562e
  775662:	56                   	push   esi
  775663:	8b f1                	mov    esi,ecx
  775665:	8d 4e 08             	lea    ecx,[esi+0x8]
  775668:	ff 15 10 95 2b 01    	call   DWORD PTR ds:0x12b9510
  77566e:	f6 44 24 08 01       	test   BYTE PTR [esp+0x8],0x1
  775673:	74 07                	je     0x77567c
  775675:	56                   	push   esi
  775676:	e8 47 dc c8 ff       	call   0x4032c2
  77567b:	59                   	pop    ecx
  77567c:	8b c6                	mov    eax,esi
  77567e:	5e                   	pop    esi
  77567f:	c2 04 00             	ret    0x4
  775682:	ff 49 28             	dec    DWORD PTR [ecx+0x28]
  775685:	56                   	push   esi
  775686:	8b 71 28             	mov    esi,DWORD PTR [ecx+0x28]
  775689:	85 f6                	test   esi,esi
  77568b:	75 07                	jne    0x775694
  77568d:	6a 01                	push   0x1
  77568f:	e8 ce ff ff ff       	call   0x775662
  775694:	8b c6                	mov    eax,esi
  775696:	5e                   	pop    esi
  775697:	c3                   	ret
  775698:	83 e9 04             	sub    ecx,0x4
  77569b:	e9 e2 ff ff ff       	jmp    0x775682
  7756a0:	83 e9 24             	sub    ecx,0x24
  7756a3:	e9 da ff ff ff       	jmp    0x775682
  7756a8:	8b c1                	mov    eax,ecx
  7756aa:	c7 00 7c ea e2 00    	mov    DWORD PTR [eax],0xe2ea7c
  7756b0:	c3                   	ret
  7756b1:	56                   	push   esi
  7756b2:	8b f1                	mov    esi,ecx
  7756b4:	80 7e 0c 00          	cmp    BYTE PTR [esi+0xc],0x0
  7756b8:	75 0c                	jne    0x7756c6
  7756ba:	e8 c3 f2 0e 00       	call   0x864982
  7756bf:	d9 5e 10             	fstp   DWORD PTR [esi+0x10]
  7756c2:	c6 46 0c 01          	mov    BYTE PTR [esi+0xc],0x1
  7756c6:	5e                   	pop    esi
  7756c7:	c3                   	ret
  7756c8:	80 79 0c 00          	cmp    BYTE PTR [ecx+0xc],0x0
  7756cc:	74 04                	je     0x7756d2
  7756ce:	c6 41 0c 00          	mov    BYTE PTR [ecx+0xc],0x0
  7756d2:	c3                   	ret
  7756d3:	8a 41 0c             	mov    al,BYTE PTR [ecx+0xc]
  7756d6:	c3                   	ret
  7756d7:	55                   	push   ebp
  7756d8:	8b ec                	mov    ebp,esp
  7756da:	51                   	push   ecx
  7756db:	51                   	push   ecx
  7756dc:	56                   	push   esi
  7756dd:	8b f1                	mov    esi,ecx
  7756df:	80 7e 24 00          	cmp    BYTE PTR [esi+0x24],0x0
  7756e3:	74 2e                	je     0x775713
  7756e5:	e8 98 f2 0e 00       	call   0x864982
  7756ea:	d9 5d fc             	fstp   DWORD PTR [ebp-0x4]
  7756ed:	8b 46 20             	mov    eax,DWORD PTR [esi+0x20]
  7756f0:	d9 45 fc             	fld    DWORD PTR [ebp-0x4]
  7756f3:	8d 48 24             	lea    ecx,[eax+0x24]
  7756f6:	dd 5d f8             	fstp   QWORD PTR [ebp-0x8]
  7756f9:	8b 01                	mov    eax,DWORD PTR [ecx]
  7756fb:	ff 50 14             	call   DWORD PTR [eax+0x14]
  7756fe:	d8 46 28             	fadd   DWORD PTR [esi+0x28]
  775701:	dc 5d f8             	fcomp  QWORD PTR [ebp-0x8]
  775704:	df e0                	fnstsw ax
  775706:	f6 c4 05             	test   ah,0x5
  775709:	7a 08                	jp     0x775713
  77570b:	8d 4e 18             	lea    ecx,[esi+0x18]
  77570e:	8b 01                	mov    eax,DWORD PTR [ecx]
  775710:	ff 50 14             	call   DWORD PTR [eax+0x14]
  775713:	5e                   	pop    esi
  775714:	c9                   	leave
  775715:	c2 04 00             	ret    0x4
  775718:	56                   	push   esi
  775719:	57                   	push   edi
  77571a:	8b 7c 24 0c          	mov    edi,DWORD PTR [esp+0xc]
  77571e:	8b f1                	mov    esi,ecx
  775720:	85 ff                	test   edi,edi
  775722:	74 05                	je     0x775729
  775724:	8d 47 04             	lea    eax,[edi+0x4]
  775727:	eb 02                	jmp    0x77572b
  775729:	33 c0                	xor    eax,eax
  77572b:	50                   	push   eax
  77572c:	e8 67 e0 03 00       	call   0x7b3798
  775731:	d9 05 70 b1 d2 00    	fld    DWORD PTR ds:0xd2b170
  775737:	c7 46 18 7c ea e2 00 	mov    DWORD PTR [esi+0x18],0xe2ea7c
  77573e:	c7 06 f4 ea e2 00    	mov    DWORD PTR [esi],0xe2eaf4
  775744:	c7 46 04 d8 ea e2 00 	mov    DWORD PTR [esi+0x4],0xe2ead8
  77574b:	c7 46 18 b8 ea e2 00 	mov    DWORD PTR [esi+0x18],0xe2eab8
  775752:	c7 46 1c 01 00 00 00 	mov    DWORD PTR [esi+0x1c],0x1
  775759:	d9 5e 28             	fstp   DWORD PTR [esi+0x28]
  77575c:	89 7e 20             	mov    DWORD PTR [esi+0x20],edi
  77575f:	5f                   	pop    edi
  775760:	c6 46 24 00          	mov    BYTE PTR [esi+0x24],0x0
  775764:	8b c6                	mov    eax,esi
  775766:	5e                   	pop    esi
  775767:	c2 04 00             	ret    0x4
  77576a:	6a 04                	push   0x4
  77576c:	b8 9f 90 c4 00       	mov    eax,0xc4909f
  775771:	e8 b1 87 13 00       	call   0x8adf27
  775776:	8b f1                	mov    esi,ecx
  775778:	6a 2c                	push   0x2c
  77577a:	e8 1d db c8 ff       	call   0x40329c
  77577f:	59                   	pop    ecx
  775780:	8b c8                	mov    ecx,eax
  775782:	89 4d f0             	mov    DWORD PTR [ebp-0x10],ecx
  775785:	33 c0                	xor    eax,eax
  775787:	89 45 fc             	mov    DWORD PTR [ebp-0x4],eax
  77578a:	3b c8                	cmp    ecx,eax
  77578c:	74 06                	je     0x775794
  77578e:	56                   	push   esi
  77578f:	e8 84 ff ff ff       	call   0x775718
  775794:	e8 66 88 13 00       	call   0x8adfff
  775799:	c3                   	ret
  77579a:	56                   	push   esi
  77579b:	8b f1                	mov    esi,ecx
  77579d:	e8 4e fa ff ff       	call   0x7751f0
  7757a2:	d9 05 70 b1 d2 00    	fld    DWORD PTR ds:0xd2b170
  7757a8:	c7 46 24 9c ea e2 00 	mov    DWORD PTR [esi+0x24],0xe2ea9c
  7757af:	c7 06 6c eb e2 00    	mov    DWORD PTR [esi],0xe2eb6c
  7757b5:	c7 46 04 50 eb e2 00 	mov    DWORD PTR [esi+0x4],0xe2eb50
  7757bc:	c7 46 24 34 eb e2 00 	mov    DWORD PTR [esi+0x24],0xe2eb34
  7757c3:	c7 46 28 01 00 00 00 	mov    DWORD PTR [esi+0x28],0x1
  7757ca:	d9 5e 2c             	fstp   DWORD PTR [esi+0x2c]
  7757cd:	8b c6                	mov    eax,esi
  7757cf:	5e                   	pop    esi
  7757d0:	c3                   	ret
  7757d1:	8b c1                	mov    eax,ecx
  7757d3:	c7 00 9c ea e2 00    	mov    DWORD PTR [eax],0xe2ea9c
  7757d9:	c3                   	ret
  7757da:	8b c1                	mov    eax,ecx
  7757dc:	8b 4c 24 04          	mov    ecx,DWORD PTR [esp+0x4]
  7757e0:	3b 0d 80 8f e7 00    	cmp    ecx,DWORD PTR ds:0xe78f80
  7757e6:	74 2c                	je     0x775814
  7757e8:	3b 0d 98 95 e9 00    	cmp    ecx,DWORD PTR ds:0xe99598
  7757ee:	74 24                	je     0x775814
  7757f0:	3b 0d 30 ab d3 00    	cmp    ecx,DWORD PTR ds:0xd3ab30
  7757f6:	75 09                	jne    0x775801
  7757f8:	85 c0                	test   eax,eax
  7757fa:	74 16                	je     0x775812
  7757fc:	83 c0 04             	add    eax,0x4
  7757ff:	eb 13                	jmp    0x775814
  775801:	3b 0d 58 ab d3 00    	cmp    ecx,DWORD PTR ds:0xd3ab58
  775807:	75 09                	jne    0x775812
  775809:	85 c0                	test   eax,eax
  77580b:	74 05                	je     0x775812
  77580d:	83 c0 18             	add    eax,0x18
  775810:	eb 02                	jmp    0x775814
  775812:	33 c0                	xor    eax,eax
  775814:	c2 04 00             	ret    0x4
  775817:	a1 58 ab d3 00       	mov    eax,ds:0xd3ab58
  77581c:	c3                   	ret
  77581d:	b0 01                	mov    al,0x1
  77581f:	c3                   	ret
  775820:	83 e9 18             	sub    ecx,0x18
  775823:	e9 b2 ff ff ff       	jmp    0x7757da
  775828:	83 e9 04             	sub    ecx,0x4
  77582b:	e9 aa ff ff ff       	jmp    0x7757da
  775830:	ff 41 1c             	inc    DWORD PTR [ecx+0x1c]
  775833:	8b 41 1c             	mov    eax,DWORD PTR [ecx+0x1c]
  775836:	c3                   	ret
  775837:	8b 41 1c             	mov    eax,DWORD PTR [ecx+0x1c]
  77583a:	c3                   	ret
