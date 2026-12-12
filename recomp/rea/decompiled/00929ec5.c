// 00929ec5 FUN_00929ec5 [[00929ec5, 00929f33]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_00929ec5(int param_1,int *param_2)

{
  int *piVar1;
  int iVar2;
  int *piVar3;
  int *piVar4;
  undefined4 uVar5;
  
  piVar4 = *(int **)(param_1 + 0x50);
  piVar1 = (int *)*piVar4;
  while (piVar1 != piVar4) {
    piVar4 = (int *)piVar1[4];
    piVar3 = (int *)(**(code **)(*piVar4 + 0xc))(_DAT_00e99834);
    if (piVar3 != (int *)0x0) {
      (**(code **)(*piVar3 + 0x20))(param_2);
      piVar4 = (int *)(**(code **)(*piVar4 + 0xc))(_DAT_00e99598);
      if (piVar4 != (int *)0x0) {
        iVar2 = *param_2;
        uVar5 = (**(code **)(*piVar4 + 0x10))(0);
        (**(code **)(iVar2 + 0x4c))(uVar5);
      }
    }
    FUN_0092a3a4();
    piVar4 = *(int **)(param_1 + 0x50);
  }
  return;
}


