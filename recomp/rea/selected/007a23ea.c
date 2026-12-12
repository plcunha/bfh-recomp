// 007a23ea FUN_007a23ea [[007a23ea, 007a24da]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_007a23ea(void)

{
  int iVar1;
  int *piVar2;
  undefined4 uVar3;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0);
  iVar1 = *(int *)(unaff_EBP + 8);
  *(int *)(extraout_ECX + 0x10) = iVar1;
  if ((*(int *)(extraout_ECX + 0x24) != 0) && (iVar1 != 0)) {
    iVar1 = (**(code **)(**(int **)(iVar1 + 0x24) + 0x10))();
    if (iVar1 == DAT_00e99668) {
      (**(code **)(**(int **)(extraout_ECX + 0x24) + 0xc4))();
      piVar2 = (int *)thunk_FUN_004f854d();
      if (piVar2 != (int *)0x0) {
        (**(code **)(*piVar2 + 0x5c))(0x100);
        (**(code **)(*piVar2 + 0x5c))(0x80);
        if (*(int *)(extraout_ECX + 0x20) != 0x1b) {
          iVar1 = FUN_0040329c(0x28);
          *(int *)(unaff_EBP + 8) = iVar1;
          *(undefined4 *)(unaff_EBP + -4) = 0;
          if (iVar1 == 0) {
            uVar3 = 0;
          }
          else {
            uVar3 = (**(code **)(**(int **)(extraout_ECX + 0x24) + 0xc4))();
            uVar3 = FUN_007a221c(*(undefined4 *)(extraout_ECX + 0x1c),_DAT_00d2b170,
                                 *(undefined4 *)(extraout_ECX + 0x20),0x10000,uVar3);
          }
          iVar1 = *piVar2;
          *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
          (**(code **)(iVar1 + 0x40))(uVar3);
        }
        (**(code **)(*piVar2 + 0x54))(9);
        (**(code **)(*piVar2 + 0x6c))(*(undefined4 *)(extraout_ECX + 0x18),_DAT_00d2b170);
      }
    }
  }
  return;
}


