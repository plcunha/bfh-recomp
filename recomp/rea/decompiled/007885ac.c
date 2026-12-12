// 007885ac FUN_007885ac [[007885ac, 007885b3]]

int * __thiscall FUN_007885ac(int param_1,int *param_2)

{
  int *piVar1;
  
  piVar1 = (int *)(param_1 + 0x48);
  if (param_2 != (int *)0x0) {
    (**(code **)(*param_2 + 4))();
  }
  if ((int *)*piVar1 != (int *)0x0) {
    (**(code **)(*(int *)*piVar1 + 8))();
  }
  *piVar1 = (int)param_2;
  return piVar1;
}


