// 007a3187 FUN_007a3187 [[007a3187, 007a3361]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_007a3187(void)

{
  undefined4 uVar1;
  int *piVar2;
  char cVar3;
  short sVar4;
  undefined4 uVar5;
  undefined4 uVar6;
  int *piVar7;
  int iVar8;
  int iVar9;
  int *piVar10;
  int extraout_ECX;
  int unaff_EBP;
  
  FUN_008adf27(0x14);
  piVar10 = *(int **)(unaff_EBP + 8);
  if ((piVar10 != (int *)0x0) && (*(int *)(extraout_ECX + 0x24) != 0)) {
    cVar3 = (**(code **)(*DAT_0116f628 + 0x158))();
    if (cVar3 != '\0') {
      uVar5 = (**(code **)(**(int **)(extraout_ECX + 0x24) + 0x60))();
      uVar6 = *(undefined4 *)(extraout_ECX + 0x1c);
      uVar1 = *(undefined4 *)(extraout_ECX + 0x24);
      *(undefined4 *)(unaff_EBP + -0x10) = uVar5;
      iVar8 = *DAT_0116f628;
      uVar6 = (**(code **)(*piVar10 + 0xc4))(uVar6,uVar1,0x49,0x18,0,0,1);
      (**(code **)(iVar8 + 0x11c))(uVar6);
      if (*(int *)(extraout_ECX + 0x2c) != 0x1b) {
        cVar3 = (**(code **)(*piVar10 + 0x3c0))();
        if (cVar3 == '\0') {
          (**(code **)(*piVar10 + 0xc4))();
          piVar7 = (int *)thunk_FUN_004f854d();
          if (piVar7 != (int *)0x0) {
            iVar8 = FUN_0040329c(0x28);
            *(int *)(unaff_EBP + 8) = iVar8;
            *(undefined4 *)(unaff_EBP + -4) = 0;
            if (iVar8 == 0) {
              uVar6 = 0;
            }
            else {
              uVar6 = (**(code **)(*piVar10 + 0xc4))();
              uVar6 = FUN_007a221c(*(undefined4 *)(extraout_ECX + 0x28),_DAT_00d2b170,
                                   *(undefined4 *)(extraout_ECX + 0x2c),4,uVar6);
            }
            iVar8 = *piVar7;
            *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
            (**(code **)(iVar8 + 0x40))(uVar6);
          }
        }
      }
      iVar8 = (**(code **)(*piVar10 + 0x60))();
      if (iVar8 == 0xff) {
        (**(code **)(*DAT_011df164 + 0x14))(2,0x5e,unaff_EBP + -0x10,0);
      }
      else {
        iVar9 = FUN_0040329c(0x54);
        *(int *)(unaff_EBP + 8) = iVar9;
        *(undefined4 *)(unaff_EBP + -4) = 1;
        if (iVar9 == 0) {
          uVar6 = 0;
        }
        else {
          uVar6 = FUN_00590f63(2,0x5e,0,unaff_EBP + -0x10,4,0);
        }
        iVar9 = *DAT_0116e390;
        *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
        (**(code **)(iVar9 + 0x98))(iVar8,uVar6);
      }
      iVar8 = *piVar10;
      *(undefined1 *)(unaff_EBP + 0xb) = 0;
      (**(code **)(iVar8 + 0xc4))();
      piVar10 = (int *)thunk_FUN_004f854d();
      if (piVar10 != (int *)0x0) {
        (**(code **)(*piVar10 + 0x4c))(unaff_EBP + -0x20);
        piVar7 = *(int **)(unaff_EBP + -0x1c);
        *(undefined4 *)(unaff_EBP + -4) = 2;
        if (piVar7 != *(int **)(unaff_EBP + -0x18)) {
          do {
            piVar2 = (int *)*piVar7;
            if (piVar2 != (int *)0x0) {
              sVar4 = (**(code **)(*piVar2 + 4))();
              if (sVar4 == 2) {
                *(undefined1 *)(unaff_EBP + 0xb) = 1;
                piVar2[3] = 0;
              }
            }
            piVar7 = piVar7 + 1;
          } while (piVar7 != *(int **)(unaff_EBP + -0x18));
          if (*(char *)(unaff_EBP + 0xb) != '\0') {
            (**(code **)(*piVar10 + 0x5c))(1);
          }
        }
        FUN_006c2498();
      }
    }
  }
  return;
}


