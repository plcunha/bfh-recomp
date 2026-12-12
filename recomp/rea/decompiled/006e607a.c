// 006e607a FUN_006e607a [[006e607a, 006e60f6]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_006e607a(void)

{
  int iVar1;
  int *piVar2;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(4);
  iVar1 = (**(code **)(*(int *)(*(int *)(extraout_ECX + 0x10) + 0x2a4) + 0x24))();
  if (iVar1 != 0) {
    piVar2 = (int *)(**(code **)(**(int **)(*(int *)(extraout_ECX + 0x10) + 0x2f8) + 0x24))();
    *(int **)(unaff_EBP + -0x10) = piVar2;
    *(undefined4 *)(unaff_EBP + -4) = 0;
    if (piVar2 != (int *)0x0) {
      (**(code **)(*(int *)(extraout_ECX + -0x194) + 0x4c))(_DAT_00ea1ee4,piVar2);
      (**(code **)(*(int *)(extraout_ECX + -0x194) + 0x54))(0x1802,0);
    }
    *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
    if (piVar2 != (int *)0x0) {
      (**(code **)(*piVar2 + 8))();
    }
  }
  *(undefined1 *)(extraout_ECX + 0xcc) = *(undefined1 *)(unaff_EBP + 8);
  return;
}


