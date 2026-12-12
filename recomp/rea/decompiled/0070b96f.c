// 0070b96f FUN_0070b96f [[0070b96f, 0070ba3c]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_0070b96f(int param_1)

{
  char cVar1;
  int *piVar2;
  int *piVar3;
  int iVar4;
  int iVar5;
  float10 fVar6;
  undefined4 unaff_retaddr;
  
  piVar2 = (int *)(**(code **)(*(int *)(*(int *)(param_1 + -4) + 0x1c4) + 0x84))(0);
  if (piVar2 != (int *)0x0) {
    (**(code **)(*piVar2 + 0xc4))();
    piVar3 = (int *)thunk_FUN_004f854d();
    if (piVar3 != (int *)0x0) {
      (**(code **)(*piVar3 + 0x58))(*(undefined4 *)(param_1 + -4));
    }
    (**(code **)(*piVar2 + 0x4e4))();
  }
  if ((*(int *)(param_1 + -4) != 0) && (iVar4 = *(int *)(*(int *)(param_1 + -4) + 0x34), iVar4 != 0)
     ) {
    iVar4 = (**(code **)(**(int **)(iVar4 + 0x24) + 0x10))();
    if (iVar4 == _DAT_00e99668) {
      iVar4 = *(int *)(*(int *)(param_1 + -4) + 0x34);
      iVar5 = (**(code **)(*(int *)(iVar4 + 0x194) + 0x7c))(0);
      if (iVar5 == *(int *)(param_1 + -4)) {
        piVar2 = (int *)(iVar4 + 0x19c);
        cVar1 = (**(code **)(*piVar2 + 0x7c))();
        if (cVar1 == '\0') {
          cVar1 = (**(code **)(*piVar2 + 0x80))();
          if (cVar1 == '\0') {
            iVar4 = (**(code **)(*piVar2 + 0x8c))();
            if (iVar4 == 0) goto LAB_0070ba22;
          }
        }
      }
    }
  }
  fVar6 = (float10)FUN_00864982();
  *(float *)(param_1 + 100) = (float)fVar6;
LAB_0070ba22:
  *(undefined4 *)(param_1 + 0x60) = *(undefined4 *)(param_1 + 0x5c);
  *(undefined4 *)(param_1 + 0x5c) = 0;
  FUN_0072aeda(unaff_retaddr);
  return;
}


