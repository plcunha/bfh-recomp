// 007a39b4 FUN_007a39b4 [[007a39b4, 007a3c51]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

void FUN_007a39b4(void)

{
  char cVar1;
  short sVar2;
  int *piVar3;
  undefined4 uVar4;
  int iVar5;
  undefined4 *puVar6;
  int iVar7;
  int *piVar8;
  int extraout_ECX;
  undefined4 *puVar9;
  int unaff_EBP;
  
  FUN_008adf27(0x34);
  *(undefined4 *)(extraout_ECX + 0x10) = *(undefined4 *)(unaff_EBP + 8);
  if (*(int *)(extraout_ECX + 0x24) != 0) {
    cVar1 = (**(code **)(*DAT_0116f628 + 0x158))();
    if (cVar1 != '\0') {
      iVar7 = **(int **)(extraout_ECX + 0x24);
      *(undefined4 *)(unaff_EBP + 8) = *(undefined4 *)(extraout_ECX + 0x1c);
      (**(code **)(iVar7 + 0x60))();
      *(undefined4 *)(unaff_EBP + -0x2c) = 0;
      *(undefined4 *)(unaff_EBP + -0x28) = 0;
      *(undefined4 *)(unaff_EBP + -0x24) = 0;
      *(undefined4 *)(unaff_EBP + -4) = 0;
      FUN_00920419(0x1000200);
      piVar3 = (int *)(**(code **)(**(int **)(extraout_ECX + 0x24) + 0x54))();
      iVar7 = *DAT_011fd0ac;
      uVar4 = (**(code **)(*piVar3 + 0x60))
                        (*(undefined4 *)(extraout_ECX + 0x18),unaff_EBP + -0x30,unaff_EBP + -0x20,0)
      ;
      (**(code **)(iVar7 + 0x4c))(uVar4);
      iVar7 = *(int *)(unaff_EBP + -0x2c);
      *(int *)(unaff_EBP + -0x10) = iVar7;
      while (iVar7 != *(int *)(unaff_EBP + -0x28)) {
        piVar3 = (int *)**(int **)(unaff_EBP + -0x10);
        iVar7 = (**(code **)(*(int *)piVar3[9] + 0x10))();
        if (iVar7 == DAT_00e99668) {
          piVar3 = (int *)(**(code **)(piVar3[0x65] + 0x10))();
          if (piVar3 != (int *)0x0) {
            cVar1 = (**(code **)(*piVar3 + 0x7c))();
            if ((cVar1 != '\0') && (piVar8 = *(int **)(extraout_ECX + 0x24), piVar8 != piVar3)) {
              uVar4 = (**(code **)(*piVar3 + 0x108))();
              iVar7 = *piVar8;
              *(undefined4 *)(unaff_EBP + -0x14) = uVar4;
              iVar7 = (**(code **)(iVar7 + 0x108))();
              if (iVar7 == *(int *)(unaff_EBP + -0x14)) {
                FUN_007a3187(piVar3);
                *(float *)(unaff_EBP + 8) =
                     *(float *)(extraout_ECX + 0x20) + *(float *)(unaff_EBP + 8);
              }
            }
          }
        }
        else {
          piVar3 = (int *)(**(code **)(*piVar3 + 0xc))(DAT_00e9982c);
          if (piVar3 != (int *)0x0) {
            iVar7 = (**(code **)(*piVar3 + 0x68))();
            *(int *)(unaff_EBP + -0x18) = iVar7;
            puVar6 = *(undefined4 **)(iVar7 + 4);
            puVar9 = (undefined4 *)*puVar6;
            *(undefined4 **)(unaff_EBP + -0x14) = puVar9;
            while (puVar9 != puVar6) {
              piVar3 = (int *)puVar9[4];
              if (piVar3 != (int *)0x0) {
                cVar1 = (**(code **)(*piVar3 + 0x18))(0);
                if (cVar1 != '\0') {
                  piVar3 = (int *)(**(code **)(*piVar3 + 0x10))();
                  if (piVar3 != (int *)0x0) {
                    cVar1 = (**(code **)(*piVar3 + 0x7c))();
                    if ((cVar1 != '\0') && (*(int **)(extraout_ECX + 0x24) != piVar3)) {
                      iVar7 = (**(code **)(**(int **)(extraout_ECX + 0x24) + 0x108))();
                      iVar5 = (**(code **)(*piVar3 + 0x108))();
                      if (iVar7 == iVar5) {
                        FUN_007a3187(piVar3);
                        *(float *)(unaff_EBP + 8) =
                             *(float *)(extraout_ECX + 0x20) + *(float *)(unaff_EBP + 8);
                      }
                    }
                  }
                }
              }
              FUN_0046b872();
              puVar6 = *(undefined4 **)(*(int *)(unaff_EBP + -0x18) + 4);
              puVar9 = *(undefined4 **)(unaff_EBP + -0x14);
            }
          }
        }
        *(int *)(unaff_EBP + -0x10) = *(int *)(unaff_EBP + -0x10) + 4;
        iVar7 = *(int *)(unaff_EBP + -0x10);
      }
      if (*(int *)(extraout_ECX + 0x10) != 0) {
        iVar7 = (**(code **)(**(int **)(*(int *)(extraout_ECX + 0x10) + 0x24) + 0x10))();
        if (iVar7 == DAT_00e99668) {
          (**(code **)(**(int **)(extraout_ECX + 0x24) + 0xc4))();
          piVar3 = (int *)thunk_FUN_004f854d();
          (**(code **)(*DAT_0116f628 + 0x11c))
                    (*(undefined4 *)(extraout_ECX + 0x10),*(undefined4 *)(unaff_EBP + 8),
                     *(undefined4 *)(extraout_ECX + 0x24),0x49,0x18,0,0,1);
          *(undefined1 *)(unaff_EBP + 0xb) = 0;
          if (piVar3 != (int *)0x0) {
            (**(code **)(*piVar3 + 0x4c))(unaff_EBP + -0x40);
            piVar8 = *(int **)(unaff_EBP + -0x3c);
            *(undefined1 *)(unaff_EBP + -4) = 1;
            *(int **)(unaff_EBP + -0x14) = piVar8;
            if (piVar8 != *(int **)(unaff_EBP + -0x38)) {
              do {
                piVar8 = (int *)*piVar8;
                if (piVar8 != (int *)0x0) {
                  sVar2 = (**(code **)(*piVar8 + 4))();
                  if (sVar2 == 2) {
                    piVar8[3] = 0;
                    (**(code **)(*DAT_0116f628 + 0xf8))(*(undefined4 *)(extraout_ECX + 0x24));
                    *(undefined1 *)(unaff_EBP + 0xb) = 1;
                  }
                }
                piVar8 = (int *)(*(int *)(unaff_EBP + -0x14) + 4);
                *(int **)(unaff_EBP + -0x14) = piVar8;
              } while (piVar8 != *(int **)(unaff_EBP + -0x38));
              if (*(char *)(unaff_EBP + 0xb) != '\0') {
                (**(code **)(*piVar3 + 0x5c))(1);
              }
            }
            FUN_006c2498();
          }
        }
      }
      FUN_004140da();
    }
  }
  return;
}


