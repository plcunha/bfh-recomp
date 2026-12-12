// 0070b846 FUN_0070b846 [[0070b846, 0070b8a8]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 __fastcall FUN_0070b846(int *param_1)

{
  float fVar1;
  float fVar2;
  undefined2 extraout_var;
  undefined4 uVar3;
  float10 fVar4;
  float10 fVar5;
  
  if ((_DAT_00d2b170 != *(float *)(param_1[0x16] + 0x74)) && (_DAT_00d2b170 != (float)param_1[0x19])
     ) {
    fVar1 = *(float *)(param_1[0x16] + 0x74);
    fVar2 = (float)param_1[0x19];
    fVar4 = (float10)FUN_00864982();
    fVar5 = (float10)(fVar1 + fVar2);
    if (fVar4 < fVar5 || (fVar4 == fVar5) != 0) {
      return CONCAT22(extraout_var,
                      (ushort)(fVar4 < fVar5) << 8 | (ushort)(NAN(fVar4) || NAN(fVar5)) << 10 |
                      (ushort)(fVar4 == fVar5) << 0xe);
    }
  }
  fVar5 = (float10)(**(code **)(*param_1 + 0x28))();
  fVar4 = (float10)*(float *)(param_1[0x16] + 0x6c);
  uVar3 = CONCAT22((short)((uint)param_1[0x16] >> 0x10),
                   (ushort)(fVar4 < fVar5) << 8 | (ushort)(NAN(fVar4) || NAN(fVar5)) << 10 |
                   (ushort)(fVar4 == fVar5) << 0xe);
  if ((!NAN(fVar4) && !NAN(fVar5)) && fVar4 < fVar5 != (fVar4 == fVar5)) {
    uVar3 = FUN_0072acf5();
  }
  return uVar3;
}


