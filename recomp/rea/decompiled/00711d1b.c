// 00711d1b FUN_00711d1b [[00711d1b, 00711d71]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_00711d1b(int param_1)

{
  int iVar1;
  undefined4 uVar2;
  int *piVar3;
  
  if (*(char *)(*(int *)(param_1 + 0x88) + 0x34) != '\0') {
    for (piVar3 = *(int **)(*(int *)(param_1 + -4) + 0x34); piVar3 != (int *)0x0;
        piVar3 = (int *)piVar3[0xd]) {
      iVar1 = (**(code **)(*piVar3 + 0xc))(_DAT_00e99878);
      if (iVar1 != 0) {
        FUN_00711b58();
        piVar3 = (int *)(param_1 + 0x78);
        *piVar3 = *piVar3 + 1;
        if (9 < *piVar3) {
          *piVar3 = 0;
        }
        uVar2 = FUN_008649c7();
        *(undefined4 *)(param_1 + 0x50 + *piVar3 * 4) = uVar2;
        return;
      }
    }
  }
  return;
}


