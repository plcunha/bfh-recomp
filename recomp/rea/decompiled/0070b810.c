// 0070b810 FUN_0070b810 [[0070b810, 0070b845]]

undefined4 __thiscall FUN_0070b810(int *param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  undefined2 extraout_var;
  undefined4 uVar2;
  float10 fVar3;
  float10 fVar4;
  
  iVar1 = param_1[0x16];
  fVar3 = (float10)(**(code **)(*param_1 + 0x28))();
  fVar4 = (float10)*(float *)(iVar1 + 0x6c);
  uVar2 = CONCAT22(extraout_var,
                   (ushort)(fVar4 < fVar3) << 8 | (ushort)(NAN(fVar4) || NAN(fVar3)) << 10 |
                   (ushort)(fVar4 == fVar3) << 0xe);
  if ((fVar4 < fVar3 || (fVar4 == fVar3) != 0) || (*(char *)(iVar1 + 0x7a) == '\0')) {
    uVar2 = FUN_0072aaa4(param_2,param_3);
  }
  return uVar2;
}


