// 006ee131 FUN_006ee131 [[006ee131, 006ee151]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

uint __fastcall FUN_006ee131(int param_1)

{
  uint in_EAX;
  int *piVar1;
  uint uVar2;
  
  if (*(int *)(param_1 + 0x28) != 0) {
    piVar1 = (int *)(**(code **)(**(int **)(param_1 + 0x28) + 0xc))(_DAT_00d3a944);
                    /* WARNING: Could not recover jumptable at 0x006ee149. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar2 = (**(code **)(*piVar1 + 0xa4))();
    return uVar2;
  }
  return in_EAX & 0xffffff00;
}


