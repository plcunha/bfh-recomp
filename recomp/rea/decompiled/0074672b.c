// 0074672b FUN_0074672b [[0074672b, 007467c6] [007467c8, 007468e3]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_0074672b(int *param_1,int *param_2)

{
  int iVar1;
  char cVar2;
  int *piVar3;
  undefined4 uVar4;
  int *piVar5;
  uint uVar6;
  undefined1 auStack_24 [12];
  int *piStack_18;
  int *piStack_14;
  int *piStack_10;
  int iStack_c;
  int *piStack_8;
  
  iStack_c = 0;
  piVar3 = (int *)param_1[0x95];
  piStack_10 = param_1;
  piStack_8 = piVar3;
  (**(code **)(*param_1 + 0x28))();
  if (piVar3 != (int *)param_1[0x96]) {
    do {
      iVar1 = *piVar3;
      if (*(int *)(iVar1 + 0x20) == 0) {
        piVar3 = (int *)0x0;
      }
      else {
        piVar3 = *(int **)(*(int *)(iVar1 + 0x20) + 4);
      }
      if (piVar3 == (int *)0x0) {
        piVar3 = (int *)(**(code **)(*_DAT_011fd0b0 + 0x3c))(iVar1 + 4);
        if (piVar3 == (int *)0x0) {
          uVar4 = FUN_0092fb5f(&piStack_18);
          FUN_006d1c53(uVar4);
          piVar5 = piStack_18;
        }
        else {
          uVar4 = FUN_0092fb5f(&piStack_14);
          FUN_006d1c53(uVar4);
          piVar5 = piStack_14;
        }
        if ((piVar5 != (int *)0x0) && (*piVar5 = *piVar5 + -1, *piVar5 == 0)) {
                    /* WARNING: Subroutine does not return */
          _bf_free_memory_hfe_dice__YAXPAX_Z(piVar5);
        }
        if (piVar3 != (int *)0x0) goto LAB_007467d0;
LAB_0074689f:
        cVar2 = FUN_0046659c();
        if (cVar2 == '\0') {
          FUN_00859255(2);
        }
      }
      else {
LAB_007467d0:
        if (piVar3 == piStack_10) goto LAB_0074689f;
        piVar5 = (int *)(**(code **)(*piVar3 + 0xc))(&UNK_00985fd2);
        if (piVar5 != (int *)0x0) {
          (**(code **)(*piVar5 + 0x7c))(iVar1 + 0x28);
        }
        piVar3 = (int *)(**(code **)(*piVar3 + 0x50))();
        if (piVar3 != (int *)0x0) {
          (**(code **)(*piVar3 + 0x110))(iStack_c);
          (**(code **)(*param_2 + 0xf0))(piVar3);
          piVar5 = (int *)(**(code **)(*(int *)piVar3[9] + 0xc))(_DAT_00e99574);
          if (((piVar5 == (int *)0x0) ||
              (uVar6 = (**(code **)(*(int *)piVar3[9] + 0x44))(), (uVar6 & 0x1000) == 0)) ||
             (*(char *)(iVar1 + 0x68) != '\0')) {
            (**(code **)(*piVar3 + 0xe8))(iVar1 + 0x28);
          }
          else {
            uVar4 = (**(code **)(*piVar5 + 0x2c))(auStack_24);
            FUN_00487dee(uVar4);
            (**(code **)(*piVar3 + 0xe8))(iVar1 + 0x28);
            *(undefined1 *)(iVar1 + 0x68) = 1;
          }
          (**(code **)(*piVar3 + 0x1c))();
          if (piVar3[0x11] != 0) {
            piVar5 = (int *)FUN_0091cb47();
            (**(code **)(*piVar5 + 0x148))(piVar3);
          }
        }
      }
      piVar3 = piStack_8 + 1;
      iStack_c = iStack_c + 1;
      piStack_8 = piVar3;
    } while (piVar3 != (int *)piStack_10[0x96]);
  }
  return;
}


