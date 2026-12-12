// 0092be9f FUN_0092be9f [[0092be9f, 0092bf31]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_0092be9f(int param_1,undefined4 param_2)

{
  undefined4 uVar1;
  float10 fVar2;
  
  if (*(int *)(param_1 + 0x34) == 0) {
    FUN_00478dfc(param_2);
  }
  else {
    FUN_0044e15a(*(int *)(param_1 + 0xf4) + 0x30);
    uVar1 = (**(code **)(**(int **)(param_1 + 0x34) + 0x7c))();
    FUN_008500ca(param_2,uVar1);
    fVar2 = (float10)FUN_0048f7f6();
    if ((float10)_DAT_00dcade0 < fVar2) {
      FUN_0091cb1d();
    }
  }
  FUN_0092b45c();
  return;
}


