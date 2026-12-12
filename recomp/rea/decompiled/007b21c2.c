// 007b21c2 FUN_007b21c2 [[007b21c2, 007b220c]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_007b21c2(int *param_1,int *param_2)

{
  char cVar1;
  int *piVar2;
  int iVar3;
  
  param_1[3] = (int)param_2;
  piVar2 = (int *)(**(code **)(*param_2 + 0xc))(_DAT_00e997fc);
  if (piVar2 != (int *)0x0) {
    cVar1 = (**(code **)(*piVar2 + 0xf8))();
    if (cVar1 == '\0') {
      iVar3 = (**(code **)(*param_1 + 0x40))();
      if (0 < *(int *)(iVar3 + 8)) {
        iVar3 = param_2[8];
        FUN_007b9d56(iVar3);
        FUN_007b9d14(iVar3);
      }
    }
  }
  return;
}


