00d2ba18 IMUL ESI,dword ptr FS:[EBX + 0x63],0x656e6e6f
00d2ba20 ARPL word ptr [EDI + EAX*0x2 + 0x61],SI
00d2ba24 INSD ES:EDI,DX
00d2ba25 ADD byte ptr GS:[EAX],AL
00d2ba28 RCL BH,0x1
00d2ba2a ADD AH,DL
00d2ba2d MOV BL,0x41
00d2ba2f ADD byte ptr [EBX],CH
00d2ba31 MOV word ptr [ECX],ES
00d2ba34 MOV word ptr CS:[ECX],ES
00d2ba38 XOR CL,byte ptr [ECX + EAX*0x2 + 0x418c3600]
00d2ba3f ADD byte ptr [EDX],BH
00d2ba41 MOV word ptr [ECX],ES
00d2ba44 MOV word ptr DS:[ECX],ES
00d2ba48 INC EDX
00d2ba49 MOV word ptr [ECX],ES
00d2ba4c INC ESI
00d2ba4d MOV word ptr [ECX],ES
00d2ba50 PUSH ECX
00d2ba51 MOV word ptr [ECX],ES
00d2ba54 PUSH EBP
00d2ba55 MOV word ptr [ECX],ES
00d2ba58 POP ECX
00d2ba59 MOV word ptr [ECX],ES
00d2ba5c POP ESI
00d2ba5d MOV word ptr [ECX],ES
00d2ba60 ARPL word ptr [ECX + EAX*0x2 + 0x418d4c00],CX
00d2ba67 ADD byte ptr [EBX + -0x74],DH
00d2ba6a INC ECX
00d2ba6b ADD byte ptr [EDX + 0x9100418c],CL
00d2ba71 MOV word ptr [ECX],ES
00d2ba74 CWDE
00d2ba75 MOV word ptr [ECX],ES
00d2ba78 MOV AL,[0xa500418c]
00d2ba7d MOV word ptr [ECX],ES
