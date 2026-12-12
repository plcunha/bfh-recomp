// 00d2ba18 FUN_00d2ba18 [[00d2ba18, 00d2ba7f]]

/* WARNING: Control flow encountered bad instruction data */

void __fastcall FUN_00d2ba18(undefined2 *param_1,char *param_2)

{
  ushort *puVar1;
  byte *pbVar2;
  undefined4 uVar3;
  short sVar4;
  byte bVar5;
  int in_EAX;
  int iVar6;
  undefined2 *puVar7;
  byte bVar9;
  int unaff_EBX;
  char *pcVar8;
  undefined2 *unaff_EBP;
  undefined4 *unaff_EDI;
  undefined2 in_ES;
  int unaff_FS_OFFSET;
  int in_GS_OFFSET;
  
  puVar1 = (ushort *)((int)unaff_EDI + in_EAX * 2 + 0x61);
  sVar4 = ((short)*(undefined4 *)(unaff_FS_OFFSET + unaff_EBX + 99) * 0x6e6f & 3U) - (*puVar1 & 3);
  *puVar1 = *puVar1 + (ushort)(0 < sVar4) * sVar4;
  uVar3 = in((short)param_2);
  *unaff_EDI = uVar3;
  pbVar2 = (byte *)(in_GS_OFFSET + in_EAX);
  bVar9 = *pbVar2;
  bVar5 = (byte)in_EAX;
  *pbVar2 = *pbVar2 + bVar5;
  bVar9 = (char)((uint)unaff_EBX >> 8) << 1 | CARRY1(bVar9,bVar5);
  iVar6 = CONCAT22((short)((uint)in_EAX >> 0x10),
                   CONCAT11((char)((uint)in_EAX >> 8) + (char)param_2,bVar5));
  pcVar8 = (char *)CONCAT31(CONCAT21((short)((uint)unaff_EBX >> 0x10),bVar9),0x41);
  *pcVar8 = *pcVar8 + (char)((uint)param_1 >> 8);
  *param_1 = in_ES;
  *param_1 = in_ES;
  puVar7 = (undefined2 *)
           CONCAT31((int3)((uint)param_1 >> 8),
                    (byte)param_1 ^ *(byte *)(param_1 + iVar6 + 0x20c61b00));
  *param_2 = *param_2 + bVar9;
  *puVar7 = in_ES;
  *puVar7 = in_ES;
  *puVar7 = in_ES;
  *puVar7 = in_ES;
  *puVar7 = in_ES;
  *puVar7 = in_ES;
  *unaff_EBP = in_ES;
  *unaff_EBP = in_ES;
  puVar1 = unaff_EBP + iVar6 + 0x20c6a600;
  sVar4 = ((ushort)unaff_EBP & 3) - (*puVar1 & 3);
  *puVar1 = *puVar1 + (ushort)(0 < sVar4) * sVar4;
  pcVar8[-0x74] = pcVar8[-0x74] + (char)((uint)(param_2 + 1) >> 8);
  puVar7 = (undefined2 *)((int)unaff_EBP + 1);
  param_2[-0x6effbe73] = param_2[-0x6effbe73] + (char)puVar7;
  *puVar7 = in_ES;
  *puVar7 = in_ES;
  *puVar7 = in_ES;
                    /* WARNING: Bad instruction - Truncating control flow here */
  halt_baddata();
}


