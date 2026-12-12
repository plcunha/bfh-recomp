// 00727abd FUN_00727abd [[00727abd, 00727b40]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 __fastcall FUN_00727abd(int param_1)

{
  float fVar1;
  int *piVar2;
  int iVar3;
  undefined4 uVar4;
  float10 fVar5;
  
  fVar1 = *(float *)(*(int *)(param_1 + 0x8c) + 0xa0);
  if (fVar1 == 0.0) {
    uVar4 = CONCAT31((int3)(CONCAT22((short)((uint)*(int *)(param_1 + 0x8c) >> 0x10),
                                     (ushort)(0.0 < fVar1) << 8 | (ushort)NAN(fVar1) << 10 |
                                     (ushort)(fVar1 == 0.0) << 0xe) >> 8),1);
  }
  else {
    piVar2 = (int *)FUN_0091cb47();
    iVar3 = (**(code **)(*piVar2 + 0x78))();
    fVar5 = (float10)FUN_0048f7d2(iVar3 + 0x10);
    fVar5 = (float10)FUN_006c96d9((float)fVar5);
    if (*(float *)(*(int *)(param_1 + 0x8c) + 0xa0) <= (float)(fVar5 * (float10)_DAT_00e15550)) {
      uVar4 = 0;
    }
    else {
      uVar4 = 1;
    }
  }
  return uVar4;
}


