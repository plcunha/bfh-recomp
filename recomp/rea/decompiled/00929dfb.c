// 00929dfb FUN_00929dfb [[00929dfb, 00929e4c]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int * __thiscall FUN_00929dfb(int param_1,int param_2)

{
  int *piVar1;
  int *piVar2;
  int iVar3;
  
  piVar2 = *(int **)(param_1 + 0x50);
  piVar1 = (int *)*piVar2;
  while( true ) {
    if (piVar1 == piVar2) {
      return (int *)0x0;
    }
    piVar2 = (int *)(**(code **)(*(int *)piVar1[4] + 0xc))(_DAT_00e99834);
    if ((piVar2 != (int *)0x0) && (iVar3 = (**(code **)(*piVar2 + 0x10))(), iVar3 == param_2))
    break;
    FUN_0092a3a4();
    piVar2 = *(int **)(param_1 + 0x50);
  }
  return piVar2;
}


