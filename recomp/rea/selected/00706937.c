// 00706937 FUN_00706937 [[00706937, 007069e0]]

char __thiscall FUN_00706937(int *param_1,undefined4 param_2,undefined4 param_3)

{
  int *piVar1;
  int iVar2;
  int iVar3;
  
  param_2._3_1_ = FUN_00727719(param_2,param_3);
  if (((((param_2._3_1_ != '\0') && (*(char *)(param_1[0x62] + 0xd5) != '\0')) &&
       (piVar1 = (int *)(**(code **)(*(int *)(param_1[-1] + 0x1c4) + 0x84))(0), piVar1 != (int *)0x0
       )) && ((iVar2 = (**(code **)(*piVar1 + 0x54))(), iVar2 != 0 &&
              (iVar3 = (**(code **)(**(int **)(iVar2 + 0x24) + 0x10))(), iVar3 == DAT_00e99668))))
     && (iVar2 = (**(code **)(*(int *)(iVar2 + 0x19c) + 0x40))(), iVar2 != 2)) {
    param_2._3_1_ = '\0';
  }
  if (((char)param_3 == '\0') && (param_2._3_1_ != '\0')) {
    *(undefined1 *)(param_1 + 0x5a) = 0;
  }
  if ((*(char *)(param_1[0x62] + 0xec) != '\0') &&
     (iVar2 = (**(code **)(*param_1 + 0xdc))(), 1 < iVar2)) {
    param_2._3_1_ = '\0';
  }
  return param_2._3_1_;
}


