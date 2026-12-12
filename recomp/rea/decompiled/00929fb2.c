// 00929fb2 FUN_00929fb2 [[00929fb2, 0092a00f]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_00929fb2(int param_1,undefined4 param_2,int *param_3)

{
  int *piVar1;
  int *piVar2;
  
  piVar1 = param_3;
  if (param_3 == (int *)0x0) {
    FUN_0092ad56(&param_2);
  }
  else {
    param_3 = (int *)(param_1 + 0x4c);
    FUN_0092ac6a(&param_2);
    piVar2 = (int *)(**(code **)(*piVar1 + 0xc))(_DAT_00e99834);
    (**(code **)(*piVar2 + 0x24))(param_1);
    FUN_0092ac6a(&param_2);
    FUN_0092a1fb(piVar2);
    (**(code **)*piVar1)();
  }
  return;
}


