// 00d41f0c FUN_00d41f0c [[00d41f0c, 00d421a6]]

/* WARNING: Control flow encountered bad instruction data */
/* WARNING: Instruction at (ram,0x00d4213a) overlaps instruction at (ram,0x00d42137)
    */
/* WARNING: Unable to track spacebase fully for stack */
/* WARNING: Removing unreachable block (ram,0x00d41f20) */
/* WARNING: Removing unreachable block (ram,0x00d41f28) */
/* WARNING: Removing unreachable block (ram,0x00d41f4a) */
/* WARNING: Removing unreachable block (ram,0x00d41fc1) */
/* WARNING: Removing unreachable block (ram,0x00d41f78) */
/* WARNING: Removing unreachable block (ram,0x00d41f52) */
/* WARNING: Removing unreachable block (ram,0x00d41f8c) */
/* WARNING: Removing unreachable block (ram,0x00d41f8d) */
/* WARNING: Removing unreachable block (ram,0x00d41f8f) */
/* WARNING: Removing unreachable block (ram,0x00d42003) */
/* WARNING: Removing unreachable block (ram,0x00d41fba) */
/* WARNING: Removing unreachable block (ram,0x00d4209a) */

void __fastcall
FUN_00d41f0c(undefined4 param_1,undefined2 param_2,int param_3,undefined4 param_4,int param_5,
            undefined2 param_6,byte param_7,undefined4 param_8,undefined4 param_9,char *param_10,
            byte *param_11,byte *param_12,undefined4 param_13,int param_14,byte *param_15,
            byte *param_16,byte *param_17,byte *param_18,byte *param_19,undefined4 param_20,
            int param_21,byte *param_22,byte *param_23,byte *param_24)

{
  ushort *puVar1;
  char *pcVar2;
  byte *pbVar3;
  undefined1 uVar4;
  longlong lVar5;
  int iVar6;
  byte in_AL;
  byte bVar7;
  char cVar8;
  undefined4 uVar10;
  byte *pbVar11;
  undefined4 uVar12;
  byte *pbVar13;
  int *piVar14;
  char cVar16;
  undefined2 uVar17;
  byte *pbVar18;
  byte *pbVar19;
  char cVar21;
  int unaff_EBX;
  int iVar20;
  short sVar22;
  undefined4 *puVar23;
  undefined4 *puVar24;
  int *piVar25;
  undefined4 *puVar26;
  undefined1 *unaff_EBP;
  byte *pbVar27;
  undefined1 *unaff_ESI;
  undefined4 *puVar28;
  undefined4 *puVar29;
  int iVar30;
  undefined4 *puVar31;
  byte *pbVar32;
  char *pcVar33;
  undefined2 in_SS;
  int in_GS_OFFSET;
  bool bVar34;
  byte in_AF;
  bool bVar35;
  bool bVar36;
  byte in_TF;
  byte in_IF;
  byte in_NT;
  byte in_AC;
  byte in_VIF;
  byte in_VIP;
  byte in_ID;
  undefined1 *unaff_retaddr;
  byte bVar9;
  byte bVar15;
  
  out(*unaff_ESI,param_2);
  out(unaff_ESI[1],param_2);
  *(byte *)(unaff_EBX + 0x68) = *(byte *)(unaff_EBX + 0x68) & in_AL;
  out(*unaff_retaddr,param_6);
  out(unaff_retaddr[1],param_6);
  uVar4 = in(param_6);
  *unaff_EBP = uVar4;
  *(byte *)(param_3 + 0x65) = *(byte *)(param_3 + 0x65) & param_7;
  *(char *)(param_5 + 0x3a) = *(char *)(param_5 + 0x3a) + (char)((uint)param_8 >> 8);
  uVar12 = in(param_6);
  *(undefined4 *)(unaff_EBP + 1) = uVar12;
  out(*(undefined4 *)(unaff_retaddr + 2),param_6);
  out(unaff_retaddr[6],param_6);
  puVar23 = (undefined4 *)(*(int *)(param_3 + 0x79) * 0x5c);
  uVar12 = in(param_6);
  *(undefined4 *)*puVar23 = uVar12;
  if ((longlong)(int)((longlong)*(int *)(puVar23[2] + 0x2e) * 0x6f726568) !=
      (longlong)*(int *)(puVar23[2] + 0x2e) * 0x6f726568) {
    sVar22 = (short)(puVar23 + 9);
    puVar31 = (undefined4 *)segment(in_SS,sVar22);
    segment(in_SS,sVar22 + 4);
    segment(in_SS,sVar22 + 8);
    segment(in_SS,sVar22 + 0xc);
    segment(in_SS,sVar22 + 0x10);
    puVar28 = (undefined4 *)segment(in_SS,sVar22 + 0x14);
    segment(in_SS,sVar22 + 0x18);
    puVar29 = (undefined4 *)segment(in_SS,sVar22 + 0x1c);
    uVar10 = *puVar29;
    uVar12 = in((short)*puVar28);
    *(undefined4 *)*puVar31 = uVar12;
    iVar20 = *(int *)CONCAT22((short)((uint)(puVar23 + 9) >> 0x10),sVar22 + 0x20);
    *(undefined4 *)(iVar20 + -4) = uVar10;
    sVar22 = (short)(iVar20 + -4);
    puVar28 = (undefined4 *)segment(in_SS,sVar22);
    puVar28 = (undefined4 *)*puVar28;
    segment(in_SS,sVar22 + 4);
    segment(in_SS,sVar22 + 8);
    segment(in_SS,sVar22 + 0xc);
    segment(in_SS,sVar22 + 0x10);
    puVar31 = (undefined4 *)segment(in_SS,sVar22 + 0x14);
    uVar17 = (undefined2)*puVar31;
    segment(in_SS,sVar22 + 0x18);
    puVar31 = (undefined4 *)segment(in_SS,sVar22 + 0x1c);
    uVar12 = *puVar31;
    piVar25 = (int *)CONCAT22((short)((uint)(iVar20 + -4) >> 0x10),sVar22 + 0x20);
code_r0x00d4202c:
    uVar10 = in(uVar17);
    *puVar28 = uVar10;
    iVar20 = *piVar25;
    *(undefined4 *)(iVar20 + -4) = uVar12;
    *(undefined2 *)(iVar20 + -6) = 0x425c;
    *(undefined4 *)(iVar20 + 0x1a) = 0x646f435c;
    pbVar18 = *(byte **)(iVar20 + 0x12);
    pcVar33 = *(char **)(iVar20 + -2);
    goto code_r0x00d420b8;
  }
  iVar20 = puVar23[9];
  *(undefined4 *)(iVar20 + 0x20) = 0x646f435c;
  puVar31 = *(undefined4 **)(iVar20 + 0x20);
  uVar12 = in((short)*(undefined4 *)(iVar20 + 0x18) + 1);
  **(undefined4 **)(iVar20 + 4) = uVar12;
  sVar22 = (short)*puVar31;
  puVar31 = (undefined4 *)segment(in_SS,sVar22);
  puVar28 = (undefined4 *)segment(in_SS,sVar22 + 4);
  puVar28 = (undefined4 *)*puVar28;
  puVar29 = (undefined4 *)segment(in_SS,sVar22 + 8);
  pbVar27 = (byte *)*puVar29;
  segment(in_SS,sVar22 + 0xc);
  piVar14 = (int *)segment(in_SS,sVar22 + 0x10);
  iVar20 = *piVar14;
  puVar29 = (undefined4 *)segment(in_SS,sVar22 + 0x14);
  pbVar18 = (byte *)*puVar29;
  puVar29 = (undefined4 *)segment(in_SS,sVar22 + 0x18);
  pbVar13 = (byte *)*puVar29;
  puVar29 = (undefined4 *)segment(in_SS,sVar22 + 0x1c);
  pbVar11 = (byte *)*puVar29;
  pcVar33 = (char *)((undefined4 *)*puVar31 + 1);
  uVar17 = SUB42(pbVar18,0);
  uVar12 = in(uVar17);
  *(undefined4 *)*puVar31 = uVar12;
  puVar1 = (ushort *)(pbVar11 + 0x70);
  sVar22 = ((ushort)puVar28 & 3) - (*puVar1 & 3);
  *puVar1 = *puVar1 + (ushort)(0 < sVar22) * sVar22;
  *pbVar11 = *pbVar11 + (char)pbVar11;
  pbVar32 = (byte *)((int)puVar28 + 0x65);
  bVar9 = (byte)((uint)pbVar13 >> 8);
  bVar34 = CARRY1(*pbVar32,bVar9);
  *pbVar32 = *pbVar32 + bVar9;
  bVar36 = (char)*pbVar32 < '\0';
  bVar35 = true;
  puVar31 = puVar28;
  if (*pbVar32 == 0) {
LAB_00d42067:
    uVar17 = SUB42(pbVar18,0);
    if (!bVar35) {
      pbVar32 = (byte *)(puVar31 + 1);
      out(*puVar31,uVar17);
      if (!bVar36) {
        bVar35 = true;
        if (bVar34) goto code_r0x00d42110;
        out(*pbVar32,uVar17);
        puVar1 = (ushort *)(pbVar11 + 0x5c);
        sVar22 = ((ushort)pbVar27 & 3) - (*puVar1 & 3);
        *puVar1 = *puVar1 + (ushort)(0 < sVar22) * sVar22;
        out(*(undefined4 *)((int)puVar31 + 5),uVar17);
        goto code_r0x00d420b8;
      }
      cVar8 = in(uVar17);
      *pcVar33 = cVar8;
      cVar8 = in(uVar17);
      pcVar33[1] = cVar8;
      cVar8 = in(uVar17);
      pcVar33[2] = cVar8;
      bVar36 = true;
      param_16 = pbVar11;
      goto LAB_00d42070;
    }
    pcVar2 = pcVar33 + 1;
    cVar8 = in(uVar17);
    *pcVar33 = cVar8;
    pbVar11[in_GS_OFFSET] = pbVar11[in_GS_OFFSET] + (char)pbVar11;
code_r0x00d420df:
    pcVar2[0x53] = pcVar2[0x53] + (char)pbVar11;
    uVar12 = in((short)param_22);
    *(undefined4 *)param_17 = uVar12;
    pbVar27 = param_19 + -1;
    pbVar32 = param_18 + 4;
    out(*(undefined4 *)param_18,(short)param_22);
    pbVar11 = param_24;
    pbVar13 = param_23;
    pbVar18 = param_22;
    iVar20 = param_21;
  }
  else {
    bVar34 = pbVar11 < (byte *)0x7465673e;
    pbVar11 = pbVar11 + -0x7465673e;
    puVar29 = (undefined4 *)((int)puVar28 + -1);
    bVar36 = (int)puVar29 < 0;
    bVar35 = puVar29 == (undefined4 *)0x0;
    if (!bVar35) {
      puVar31 = (undefined4 *)((int)puVar28 + 3);
      out(*puVar29,uVar17);
      if (!bVar34) {
        pbVar13 = pbVar13 + -1;
        *pbVar13 = *pbVar13 - (char)((uint)pbVar13 >> 8);
        DAT_6f69203d = DAT_6f69203d & (byte)((uint)iVar20 >> 8);
        out(*(undefined4 *)((int)puVar28 + 1),uVar17);
        out(*(undefined1 *)((int)puVar28 + 5),uVar17);
        pcVar2 = (char *)(in_GS_OFFSET + iVar20 + 0x3a);
        *pcVar2 = *pcVar2 + (char)((uint)pbVar11 >> 8);
        uVar12 = in(uVar17);
        *(undefined4 *)pcVar33 = uVar12;
        out(*(undefined4 *)((int)puVar28 + 6),uVar17);
        out(*(undefined1 *)((int)puVar28 + 10),uVar17);
        puVar24 = (undefined4 *)(*(int *)(pbVar27 + 0x79) * 0x5c);
        uVar12 = in(uVar17);
        *(undefined4 *)*puVar24 = uVar12;
        iVar30 = puVar24[2];
        iVar20 = puVar24[5];
        lVar5 = (longlong)*(int *)(iVar30 + 0x2e) * 0x6f726568;
        if ((int)lVar5 != lVar5) {
          sVar22 = (short)(puVar24 + 9);
          puVar28 = (undefined4 *)segment(in_SS,sVar22);
          puVar28 = (undefined4 *)*puVar28;
          segment(in_SS,sVar22 + 4);
          segment(in_SS,sVar22 + 8);
          segment(in_SS,sVar22 + 0xc);
          segment(in_SS,sVar22 + 0x10);
          puVar31 = (undefined4 *)segment(in_SS,sVar22 + 0x14);
          uVar17 = (undefined2)*puVar31;
          segment(in_SS,sVar22 + 0x18);
          puVar31 = (undefined4 *)segment(in_SS,sVar22 + 0x1c);
          uVar12 = *puVar31;
          piVar25 = (int *)CONCAT22((short)((uint)(puVar24 + 9) >> 0x10),sVar22 + 0x20);
          goto code_r0x00d4202c;
        }
        iVar6 = puVar24[9];
        *(undefined4 *)(iVar6 + -4) = 0x65;
        puVar1 = (ushort *)(iVar20 + 0x5c + iVar30 * 2);
        sVar22 = ((ushort)iVar30 & 3) - (*puVar1 & 3);
        *puVar1 = *puVar1 + (ushort)(0 < sVar22) * sVar22;
        iVar20 = *(int *)(iVar6 + -4);
        *(undefined4 *)(iVar20 + 0x20) = 0x646f435c;
        puVar31 = *(undefined4 **)(iVar20 + 0x20);
        uVar12 = in((short)*(undefined4 *)(iVar20 + 0x18) + 1);
        **(undefined4 **)(iVar20 + 4) = uVar12;
        sVar22 = (short)*puVar31;
        puVar29 = (undefined4 *)segment(in_SS,sVar22);
        puVar31 = (undefined4 *)segment(in_SS,sVar22 + 4);
        puVar31 = (undefined4 *)*puVar31;
        puVar28 = (undefined4 *)segment(in_SS,sVar22 + 8);
        pbVar27 = (byte *)*puVar28;
        segment(in_SS,sVar22 + 0xc);
        piVar14 = (int *)segment(in_SS,sVar22 + 0x10);
        iVar20 = *piVar14;
        puVar28 = (undefined4 *)segment(in_SS,sVar22 + 0x14);
        pbVar18 = (byte *)*puVar28;
        puVar28 = (undefined4 *)segment(in_SS,sVar22 + 0x18);
        pbVar13 = (byte *)*puVar28;
        puVar28 = (undefined4 *)segment(in_SS,sVar22 + 0x1c);
        pbVar11 = (byte *)*puVar28;
        pcVar33 = (char *)((undefined4 *)*puVar29 + 1);
        uVar12 = in((short)pbVar18);
        *(undefined4 *)*puVar29 = uVar12;
        puVar1 = (ushort *)(pbVar11 + 0x70);
        sVar22 = ((ushort)puVar31 & 3) - (*puVar1 & 3);
        *puVar1 = *puVar1 + (ushort)(0 < sVar22) * sVar22;
        *pbVar11 = *pbVar11 + (char)pbVar11;
        pbVar32 = pbVar27 + 0x73;
        bVar9 = (byte)((uint)pbVar11 >> 8);
        bVar34 = CARRY1(*pbVar32,bVar9);
        *pbVar32 = *pbVar32 + bVar9;
        bVar36 = (char)*pbVar32 < '\0';
        bVar35 = *pbVar32 == 0;
      }
      goto LAB_00d42067;
    }
LAB_00d42070:
    pbVar18 = param_15;
    if (!bVar36) {
      param_17 = (byte *)0x656c6369;
      pcVar33 = param_10;
code_r0x00d420b8:
      uVar12 = in((short)pbVar18 + 1);
      *(undefined4 *)pcVar33 = uVar12;
      sVar22 = (short)param_17;
      puVar31 = (undefined4 *)segment(in_SS,sVar22);
      puVar28 = (undefined4 *)segment(in_SS,sVar22 + 4);
      param_18 = (byte *)*puVar28;
      segment(in_SS,sVar22 + 8);
      segment(in_SS,sVar22 + 0xc);
      segment(in_SS,sVar22 + 0x10);
      puVar28 = (undefined4 *)segment(in_SS,sVar22 + 0x14);
      segment(in_SS,sVar22 + 0x18);
      puVar29 = (undefined4 *)segment(in_SS,sVar22 + 0x1c);
      pbVar11 = (byte *)*puVar29;
      pcVar2 = (char *)((undefined4 *)*puVar31 + 1);
      uVar12 = in((short)*puVar28);
      *(undefined4 *)*puVar31 = uVar12;
      puVar1 = (ushort *)(pbVar11 + 0x70);
      sVar22 = ((ushort)param_18 & 3) - (*puVar1 & 3);
      *puVar1 = *puVar1 + (ushort)(0 < sVar22) * sVar22;
      *pbVar11 = *pbVar11 + (char)pbVar11;
      param_18[0x61] = param_18[0x61] + (char)((uint)pbVar11 >> 8);
      param_17 = (byte *)0x656c6369;
      *pbVar11 = *pbVar11 + (char)pbVar11;
      goto code_r0x00d420df;
    }
    pbVar11 = param_17;
    pbVar13 = param_16;
    iVar20 = param_14;
    pbVar27 = param_12;
    pbVar32 = param_11;
    if (!bVar34) {
      *param_17 = *param_17 + (char)param_17;
      *(char *)(param_14 + 0x3a) = *(char *)(param_14 + 0x3a) + (char)((uint)param_17 >> 8);
      uVar17 = SUB42(param_15,0);
      uVar12 = in(uVar17);
      *(undefined4 *)param_10 = uVar12;
      out(*(undefined4 *)param_11,uVar17);
      out(param_11[4],uVar17);
      puVar26 = (undefined4 *)(*(int *)(param_12 + 0x79) * 0x5c);
      uVar12 = in(uVar17);
      *(undefined4 *)*puVar26 = uVar12;
      pcVar33 = (char *)puVar26[1];
      pbVar18 = (byte *)puVar26[6];
      if ((longlong)(int)((longlong)*(int *)(puVar26[2] + 0x2e) * 0x6f726568) !=
          (longlong)*(int *)(puVar26[2] + 0x2e) * 0x6f726568) {
        sVar22 = (short)(puVar26 + 9);
        puVar31 = (undefined4 *)segment(in_SS,sVar22);
        puVar28 = (undefined4 *)segment(in_SS,sVar22 + 4);
        pbVar32 = (byte *)*puVar28;
        puVar28 = (undefined4 *)segment(in_SS,sVar22 + 8);
        pbVar27 = (byte *)*puVar28;
        segment(in_SS,sVar22 + 0xc);
        piVar14 = (int *)segment(in_SS,sVar22 + 0x10);
        iVar20 = *piVar14;
        puVar28 = (undefined4 *)segment(in_SS,sVar22 + 0x14);
        pbVar18 = (byte *)*puVar28;
        puVar28 = (undefined4 *)segment(in_SS,sVar22 + 0x18);
        pbVar13 = (byte *)*puVar28;
        puVar28 = (undefined4 *)segment(in_SS,sVar22 + 0x1c);
        pbVar11 = (byte *)*puVar28;
        pcVar33 = (char *)((undefined4 *)*puVar31 + 1);
        uVar12 = in((short)pbVar18);
        *(undefined4 *)*puVar31 = uVar12;
        *pbVar11 = *pbVar11 + (char)pbVar11;
        *pbVar11 = *pbVar11 + (char)pbVar11;
        pbVar3 = pbVar11 + 0x3e;
        bVar9 = (byte)((uint)pbVar18 >> 8);
        bVar35 = CARRY1(*pbVar3,bVar9);
        *pbVar3 = *pbVar3 + bVar9;
        goto code_r0x00d42110;
      }
      goto code_r0x00d420b8;
    }
  }
  pbVar3 = pbVar11 + in_GS_OFFSET;
  bVar9 = *pbVar3;
  cVar8 = (char)pbVar11;
  *pbVar3 = *pbVar3 + cVar8;
  uVar17 = SUB42(pbVar18,0);
  if (SCARRY1(bVar9,cVar8)) {
    out(uVar17,pbVar11);
  }
  else if (*pbVar3 == 0) {
    pbVar32 = pbVar32 + 1;
    pbVar11[-0x10ffb964] = pbVar11[-0x10ffb964] + (char)((uint)pbVar18 >> 8);
  }
  else {
    uVar12 = in(uVar17);
    *(undefined4 *)param_18 = uVar12;
    cVar16 = (char)((uint)pbVar11 >> 8);
    param_18[0x74] = param_18[0x74] + cVar16;
    uVar12 = in(uVar17);
    *(undefined4 *)(param_18 + 4) = uVar12;
    param_19 = (byte *)0x68746f;
    *pbVar11 = *pbVar11 + cVar8;
    pbVar3 = param_18 + 0x70;
    *pbVar3 = *pbVar3 + cVar16;
    uVar12 = in(uVar17);
    *(undefined4 *)param_18 = uVar12;
    pcVar33 = (char *)0x68746f;
    pbVar19 = pbVar18;
    if (*pbVar3 == 0) goto LAB_00d4217b;
    do {
      bVar7 = (byte)pbVar11;
      *pbVar11 = *pbVar11 + bVar7;
      *pbVar11 = *pbVar11 + bVar7;
      bVar35 = CARRY1(*pbVar11,bVar7);
      bVar9 = *pbVar11;
      *pbVar11 = *pbVar11 + bVar7;
      if (SCARRY1(bVar9,bVar7)) goto LAB_00d4214e;
code_r0x00d42110:
      pbVar11 = pbVar11 + 1;
    } while (bVar35 || pbVar11 == (byte *)0x0);
    bVar15 = (byte)((uint)pbVar18 >> 8);
    *(char *)(iVar20 + -100) = *(char *)(iVar20 + -100) + bVar15;
    cVar21 = (char)((uint)iVar20 >> 8);
    pbVar18[-100] = pbVar18[-100] + cVar21;
    pbVar32[-0x62] = pbVar32[-0x62] + cVar21;
    pbVar27 = pbVar27 + -0x6bffb9a3;
    bVar7 = *pbVar27;
    bVar9 = *pbVar27;
    *pbVar27 = *pbVar27 + bVar15;
    pbVar27 = (byte *)((uint)(in_NT & 1) * 0x4000 | (uint)SCARRY1(bVar9,bVar15) * 0x800 |
                       (uint)(in_IF & 1) * 0x200 | (uint)(in_TF & 1) * 0x100 |
                       (uint)((char)*pbVar27 < '\0') * 0x80 | (uint)(*pbVar27 == 0) * 0x40 |
                       (uint)(in_AF & 1) * 0x10 | (uint)((POPCOUNT(*pbVar27) & 1U) == 0) * 4 |
                       (uint)CARRY1(bVar7,bVar15) | (uint)(in_ID & 1) * 0x200000 |
                       (uint)(in_VIP & 1) * 0x100000 | (uint)(in_VIF & 1) * 0x80000 |
                      (uint)(in_AC & 1) * 0x40000);
    cVar16 = (char)pbVar18 + (char)pbVar13;
    pbVar18 = (byte *)CONCAT31((int3)((uint)pbVar18 >> 8),cVar16);
    *pbVar18 = *pbVar18 + cVar16;
    *pcVar33 = *pcVar33 + (char)((uint)pbVar11 >> 8);
    pbVar27[0x1500590e] = pbVar27[0x1500590e] + (char)iVar20;
    bVar9 = (byte)((uint)pbVar11 | 0xf7d0059);
    cVar8 = bVar9 + (byte)param_18;
    pbVar11 = (byte *)CONCAT31((int3)(((uint)pbVar11 | 0xf7d0059) >> 8),cVar8);
    if (CARRY1(bVar9,(byte)param_18) || cVar8 == '\0') {
      cRam7d00590d = cRam7d00590d + cVar16;
      pbVar11 = (byte *)((uint)pbVar11 | 0x76c80059);
      *(char *)(iVar20 + -100) = *(char *)(iVar20 + -100) + bVar15;
      param_18 = param_19;
    }
    else {
      *(char *)(iVar20 + -100) = *(char *)(iVar20 + -100) + bVar15;
    }
    pbVar32 = pbVar32 + 6;
    pbVar18[-100] = pbVar18[-100] + cVar21;
    pbVar13 = param_18;
LAB_00d4214e:
    cVar8 = (char)((uint)iVar20 >> 8);
    pbVar32[-99] = pbVar32[-99] + cVar8;
    pbVar27[-0x4fffb9a3] = pbVar27[-0x4fffb9a3] + (char)((uint)pbVar18 >> 8);
    pbVar32 = pbVar32 + 3;
    iVar20 = CONCAT22((short)((uint)iVar20 >> 0x10),
                      CONCAT11(cVar8 + (char)((uint)pbVar13 >> 8),(char)iVar20));
  }
  pbVar11[-2] = pbVar11[-2] + (char)pbVar18;
  bVar9 = (byte)iVar20;
  cVar8 = (char)((uint)iVar20 >> 8) + (char)((uint)param_19 >> 8);
  iVar20 = CONCAT22((short)((uint)iVar20 >> 0x10),CONCAT11(cVar8,bVar9));
  pbVar32 = pbVar32 + 2;
  pbVar13[(int)pbVar18] = pbVar13[(int)pbVar18] + cVar8;
  pbVar19 = (byte *)CONCAT31((int3)((uint)pbVar18 >> 8),(char)pbVar18 + (char)((uint)param_21 >> 8))
  ;
  do {
    pbVar32 = pbVar32 + 1;
    (param_19 + 0x10e70059)[(int)pbVar19] =
         (param_19 + 0x10e70059)[(int)pbVar19] + (char)((uint)pbVar18 >> 8);
    bVar7 = *param_19;
    *param_19 = *param_19 + bVar9;
    pbVar11 = param_19;
    pbVar13 = param_23;
    pbVar27 = param_22;
  } while (!CARRY1(bVar7,bVar9) && *param_19 != 0);
LAB_00d4217b:
  cVar8 = (char)((uint)pbVar19 >> 8);
  *(char *)(iVar20 + -100) = *(char *)(iVar20 + -100) + cVar8;
  cVar16 = (char)((uint)iVar20 >> 8);
  pbVar19[-100] = pbVar19[-100] + cVar16;
  pbVar32[-0x62] = pbVar32[-0x62] + cVar16;
  pbVar27 = pbVar27 + -0x33ffb9a3;
  bVar9 = *pbVar27;
  *pbVar27 = *pbVar27 + cVar8;
  bVar7 = (byte)pbVar13;
  pbVar32[iVar20 * 2 + 4] = pbVar32[iVar20 * 2 + 4] + bVar7;
  pbVar11[-2] = pbVar11[-2] + (char)pbVar19;
  bVar15 = (byte)((uint)pbVar13 >> 8);
  piVar14 = (int *)CONCAT22((short)((uint)pbVar13 >> 0x10),CONCAT11(bVar15 + bVar7,bVar7));
  *piVar14 = *piVar14 +
             CONCAT22((short)((uint)iVar20 >> 0x10),
                      CONCAT11(cVar16 + ((byte)((uint)(in_NT & 1) * 0x4000 >> 8) |
                                         (byte)((uint)SCARRY1(bVar9,cVar8) * 0x800 >> 8) |
                                         (byte)((uint)(in_IF & 1) * 0x200 >> 8) |
                                        (byte)((uint)(in_TF & 1) * 0x100 >> 8)),(char)iVar20)) +
             (uint)CARRY1(bVar15,bVar7);
                    /* WARNING: Bad instruction - Truncating control flow here */
  halt_baddata();
}


