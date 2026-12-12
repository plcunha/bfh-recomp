// 006b05b1 FUN_006b05b1 [[006b05b1, 006b05b8]]

undefined4 __thiscall FUN_006b05b1(int param_1,int param_2)

{
  int *piVar1;
  undefined4 uVar2;
  uint uVar3;
  
  uVar3 = 0;
  if (*(int *)(param_1 + 0xd8) - *(int *)(param_1 + 0xd4) >> 2 != 0) {
    piVar1 = *(int **)(param_1 + 0xd4);
    do {
      if (*piVar1 == param_2) {
        uVar2 = (**(code **)(*(int *)(param_1 + -4) + 0x1c))(uVar3);
        return uVar2;
      }
      uVar3 = uVar3 + 1;
      piVar1 = piVar1 + 1;
    } while (uVar3 < (uint)(*(int *)(param_1 + 0xd8) - *(int *)(param_1 + 0xd4) >> 2));
  }
  return 0;
}


