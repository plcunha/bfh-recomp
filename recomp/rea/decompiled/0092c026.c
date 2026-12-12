// 0092c026 FUN_0092c026 [[0092c026, 0092c079]]

int __fastcall FUN_0092c026(int *param_1)

{
  int iVar1;
  undefined4 uVar2;
  
  if (param_1[0x3c] == 0) {
    iVar1 = FUN_0040329c(0x40);
    if (iVar1 == 0) {
      iVar1 = 0;
    }
    else {
      iVar1 = FUN_00469c37();
    }
    param_1[0x3c] = iVar1;
  }
  if ((param_1[5] & 0x10000000U) != 0) {
    uVar2 = (**(code **)(*param_1 + 0x78))();
    FUN_0084fe17(uVar2);
    param_1[5] = param_1[5] & 0xefffffff;
  }
  return param_1[0x3c];
}


