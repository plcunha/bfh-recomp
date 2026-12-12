// 006ee17a FUN_006ee17a [[006ee17a, 006ee19a]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

uint __fastcall FUN_006ee17a(int param_1)

{
  uint in_EAX;
  int *piVar1;
  uint uVar2;
  
  if (*(int *)(param_1 + 0x28) != 0) {
    piVar1 = (int *)(**(code **)(**(int **)(param_1 + 0x28) + 0xc))(_DAT_00d3a944);
                    /* WARNING: Could not recover jumptable at 0x006ee192. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar2 = (**(code **)(*piVar1 + 0xa8))();
    return uVar2;
  }
  return in_EAX & 0xffffff00;
}


