// 0072b268 FUN_0072b268 [[0072b268, 0072b2c1]]

uint __thiscall FUN_0072b268(int *param_1,char param_2)

{
  int *piVar1;
  uint uVar2;
  int iVar3;
  
  if (((param_2 != '\0') && (uVar2 = param_1[0x14], *(char *)(uVar2 + 0x28) != '\0')) ||
     (uVar2 = (**(code **)(*param_1 + 0xdc))(), (char)uVar2 != '\0')) {
    return uVar2 & 0xffffff00;
  }
  if (*(int *)(param_1[0x14] + 0x3c) == 0) {
    iVar3 = 1;
  }
  else {
    if (param_1[0xe] != 0) goto LAB_0072b2b6;
    piVar1 = (int *)param_1[2];
    iVar3 = (**(code **)(*param_1 + 0xe8))();
    iVar3 = iVar3 - *piVar1;
  }
  param_1[0xf] = iVar3;
  param_1[0xe] = iVar3;
LAB_0072b2b6:
  uVar2 = (**(code **)(param_1[-4] + 0x40))();
  return uVar2;
}


