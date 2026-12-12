// 006ee56f FUN_006ee56f [[006ee56f, 006ee595]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

float10 __fastcall FUN_006ee56f(int *param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(**(code **)(*param_1 + 0x1fc))();
  if (piVar1 != (int *)0x0) {
    iVar2 = (**(code **)(*piVar1 + 0x5c))(_DAT_00e9972c);
    if (iVar2 != 0) {
      return (float10)(*(float *)(iVar2 + 0xc) * _DAT_01123cc8);
    }
  }
  return (float10)0;
}


