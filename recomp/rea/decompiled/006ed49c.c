// 006ed49c FUN_006ed49c [[006ed49c, 006ed4c6]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 __fastcall FUN_006ed49c(int param_1)

{
  int *piVar1;
  undefined4 uVar2;
  
  if ((*(int *)(param_1 + 0x6c) != 0) && (*(int *)(param_1 + 0x60) != *(int *)(param_1 + 0x74))) {
    piVar1 = (int *)(**(code **)(**(int **)(param_1 + 0x68) + 0xc))(_DAT_00e995bc);
                    /* WARNING: Could not recover jumptable at 0x006ed4bc. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar2 = (**(code **)(*piVar1 + 0x1c))();
    return uVar2;
  }
  return *(undefined4 *)(param_1 + 8 + *(int *)(param_1 + 0x14) * 4);
}


