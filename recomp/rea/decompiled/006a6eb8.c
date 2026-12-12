// 006a6eb8 FUN_006a6eb8 [[006a6eb8, 006a6efc]]

undefined4 __thiscall FUN_006a6eb8(int *param_1,int param_2)

{
  int *piVar1;
  undefined4 uVar2;
  uint uVar3;
  
  uVar3 = 0;
  if (param_1[0x37] - param_1[0x36] >> 2 != 0) {
    piVar1 = (int *)param_1[0x36];
    do {
      if (*piVar1 == param_2) {
        uVar2 = (**(code **)(*param_1 + 0x1c))(uVar3);
        return uVar2;
      }
      uVar3 = uVar3 + 1;
      piVar1 = piVar1 + 1;
    } while (uVar3 < (uint)(param_1[0x37] - param_1[0x36] >> 2));
  }
  return 0;
}


