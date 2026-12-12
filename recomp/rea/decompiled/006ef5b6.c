// 006ef5b6 FUN_006ef5b6 [[006ef5b6, 006ef5dc]]

undefined4 * __fastcall FUN_006ef5b6(int param_1)

{
  undefined4 *puVar1;
  int iVar2;
  undefined4 *puVar3;
  
  if (*(int *)(param_1 + 0x14) != 0) {
                    /* WARNING: Could not recover jumptable at 0x006ef5c1. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    puVar1 = (undefined4 *)(**(code **)(**(int **)(param_1 + 0x14) + 0xd8))();
    return puVar1;
  }
  puVar1 = (undefined4 *)FUN_0040329c(0x40);
  if (puVar1 != (undefined4 *)0x0) {
    iVar2 = 3;
    puVar3 = puVar1 + 2;
    do {
      puVar3[-2] = 0;
      puVar3[-1] = 0;
      *puVar3 = 0;
      iVar2 = iVar2 + -1;
      puVar3[1] = 0;
      puVar3 = puVar3 + 4;
    } while (-1 < iVar2);
    puVar1[0xf] = 0x3f800000;
    puVar1[10] = 0x3f800000;
    puVar1[5] = 0x3f800000;
    *puVar1 = 0x3f800000;
    return puVar1;
  }
  return (undefined4 *)0x0;
}


