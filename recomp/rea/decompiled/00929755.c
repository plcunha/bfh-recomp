// 00929755 FUN_00929755 [[00929755, 0092977e]]

void __fastcall FUN_00929755(int *param_1)

{
  uint uVar1;
  int *piVar2;
  
  uVar1 = (**(code **)(*param_1 + 0x44))();
  if ((uVar1 & 0x20) == 0) {
    piVar2 = (int *)(**(code **)(*param_1 + 0x50))();
    if (piVar2 != (int *)0x0) {
      (**(code **)(*piVar2 + 0x1c))();
                    /* WARNING: Could not recover jumptable at 0x0092977a. Too many branches */
                    /* WARNING: Treating indirect jump as call */
      (**(code **)(*piVar2 + 0x34))();
      return;
    }
  }
  return;
}


