// 00835a4d FUN_00835a4d [[00835a4d, 00835b18]]

void FUN_00835a4d(int param_1)

{
  int *piVar1;
  int iVar2;
  int *piVar3;
  int iVar4;
  uint uVar5;
  uint uStack_110;
  int aiStack_10c [64];
  undefined4 uStack_c;
  undefined4 uStack_8;
  
  iVar4 = 0;
  uStack_c = FUN_008ae610();
  FUN_008ae646();
  uStack_8 = FUN_008ae610();
  piVar3 = *(int **)(param_1 + 4);
  piVar1 = *(int **)(param_1 + 8);
  uStack_110 = 0;
  do {
    if (piVar3 == piVar1) {
      Ordinal_18(iVar4 + 1,&uStack_110,0,0,&uStack_c);
      return;
    }
    iVar2 = *piVar3;
    uVar5 = 0;
    if (uStack_110 != 0) {
      do {
        if (aiStack_10c[uVar5] == *(int *)(iVar2 + 0x14)) break;
        uVar5 = uVar5 + 1;
      } while (uVar5 < uStack_110);
    }
    if ((uVar5 == uStack_110) && (uStack_110 < 0x40)) {
      aiStack_10c[uVar5] = *(int *)(iVar2 + 0x14);
      uStack_110 = uStack_110 + 1;
    }
    if (iVar4 < *(int *)(iVar2 + 0x14)) {
      iVar4 = *(int *)(iVar2 + 0x14);
    }
    piVar3 = piVar3 + 1;
  } while( true );
}


