// 006ef570 FUN_006ef570 [[006ef570, 006ef5b5]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 * __fastcall FUN_006ef570(int param_1)

{
  int *piVar1;
  undefined4 *puVar2;
  
  if (*(int *)(param_1 + 0x28) != 0) {
    piVar1 = (int *)(**(code **)(**(int **)(param_1 + 0x28) + 0xc))(_DAT_00d3a944);
                    /* WARNING: Could not recover jumptable at 0x006ef588. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    puVar2 = (undefined4 *)(**(code **)(*piVar1 + 0xa0))();
    return puVar2;
  }
  puVar2 = (undefined4 *)FUN_0040329c(0x14);
  if (puVar2 != (undefined4 *)0x0) {
    *puVar2 = 0;
    puVar2[1] = 0x3f800000;
    *(undefined1 *)(puVar2 + 3) = 0;
    puVar2[2] = 0;
    puVar2[4] = 0x759dc150;
    return puVar2;
  }
  return (undefined4 *)0x0;
}


