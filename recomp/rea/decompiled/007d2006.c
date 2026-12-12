// 007d2006 FUN_007d2006 [[007d2006, 007d2072]]

void __thiscall FUN_007d2006(int *param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  int *piVar2;
  undefined4 uStack_10;
  undefined4 uStack_c;
  undefined4 uStack_8;
  
  if ((char)param_1[3] != '\0') {
    iVar1 = (**(code **)(*param_1 + 0x2c))();
    if ((iVar1 == 0) || ((char)param_1[0x4f] == '\0')) {
      (**(code **)(*param_1 + 0x60))(param_3);
      uStack_10 = 0;
      uStack_c = 0;
      uStack_8 = 0;
      FUN_006cbcd1(param_2,param_3);
      (**(code **)(*param_1 + 0x70))(&uStack_10);
    }
    else {
      piVar2 = (int *)(**(code **)(*param_1 + 0x2c))();
      (**(code **)(*piVar2 + 0x9c))(param_2,param_3);
    }
  }
  return;
}


