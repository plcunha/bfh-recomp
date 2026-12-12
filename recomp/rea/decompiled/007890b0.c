// 007890b0 FUN_007890b0 [[007890b0, 00789100]]

undefined4 FUN_007890b0(undefined4 param_1)

{
  char cVar1;
  int *piVar2;
  undefined4 uVar3;
  
  piVar2 = (int *)FUN_00475a7c();
  piVar2 = (int *)(**(code **)(*piVar2 + 0x34))();
  piVar2 = (int *)(**(code **)(*piVar2 + 4))(param_1);
  if (piVar2 != (int *)0x0) {
    FUN_007887e5();
    cVar1 = FUN_0078865f(piVar2);
    if (cVar1 != '\0') {
      uVar3 = (**(code **)(*piVar2 + 4))();
      FUN_00787c0e(uVar3);
      return 1;
    }
  }
  return 0;
}


