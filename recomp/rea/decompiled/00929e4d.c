// 00929e4d FUN_00929e4d [[00929e4d, 00929ec4]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_00929e4d(int param_1,int *param_2)

{
  int *piVar1;
  int iVar2;
  int *piVar3;
  undefined4 uVar4;
  
  piVar3 = *(int **)(param_1 + 0x50);
  piVar1 = (int *)*piVar3;
  while (piVar1 != piVar3) {
    piVar3 = (int *)(**(code **)(*(int *)piVar1[4] + 0xc))(_DAT_00e99834);
    if (piVar3 != (int *)0x0) {
      (**(code **)(*piVar3 + 0x1c))(param_2);
      piVar3 = (int *)(**(code **)(*piVar3 + 0x18))();
      if (piVar3 != (int *)0x0) {
        iVar2 = *param_2;
        uVar4 = (**(code **)(*piVar3 + 0x10))(piVar3);
        (**(code **)(iVar2 + 0x4c))(uVar4);
        (**(code **)(*piVar3 + 8))();
      }
    }
    FUN_0092a3a4();
    piVar3 = *(int **)(param_1 + 0x50);
  }
  return;
}


