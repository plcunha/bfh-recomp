// 0072ad51 FUN_0072ad51 [[0072ad51, 0072aed1]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_0072ad51(int *param_1)

{
  char cVar1;
  int iVar2;
  int *piVar3;
  undefined4 uVar4;
  
  if (*(char *)(param_1[0x14] + 100) != '\0') {
    cVar1 = (**(code **)(*param_1 + 0x98))();
    if (cVar1 != '\0') {
      cVar1 = (**(code **)(*param_1 + 0xdc))();
      if (cVar1 == '\0') {
        iVar2 = (**(code **)(*(int *)(param_1[-1] + 0x1c4) + 0x84))(0);
        if (iVar2 != 0) {
          piVar3 = (int *)FUN_0091caa0();
          if (piVar3 != (int *)0x0) {
            iVar2 = (**(code **)(*(int *)piVar3[9] + 0x10))();
            if (iVar2 == _DAT_00e99668) {
              iVar2 = (**(code **)(*piVar3 + 0xc))(_DAT_00e9982c);
              if (iVar2 != 0) {
                iVar2 = *(int *)(param_1[-1] + 0x1c4);
                uVar4 = FUN_006a62f1(0);
                (**(code **)(iVar2 + 0xfc))(uVar4);
              }
            }
          }
        }
        goto LAB_0072aeb7;
      }
    }
  }
  if (*(char *)(param_1[0x14] + 0x40) != '\0') {
    cVar1 = (**(code **)(*param_1 + 0x98))();
    if (cVar1 != '\0') {
      cVar1 = (**(code **)(param_1[-4] + 0x40))();
      if (cVar1 == '\0') {
        cVar1 = (**(code **)(*(int *)(param_1[-1] + 0x1c4) + 0x194))();
        if (cVar1 == '\0') {
          iVar2 = (**(code **)(*(int *)(param_1[-1] + 0x1c4) + 0x84))(0);
          if (iVar2 != 0) {
            piVar3 = (int *)FUN_0091caa0();
            if (piVar3 != (int *)0x0) {
              iVar2 = (**(code **)(*(int *)piVar3[9] + 0x10))();
              if (iVar2 == _DAT_00e99668) {
                piVar3 = (int *)(**(code **)(*piVar3 + 0xc))(_DAT_00e9982c);
                if (piVar3 != (int *)0x0) {
                  iVar2 = *(int *)(param_1[-1] + 0x1c4);
                  uVar4 = (**(code **)(*piVar3 + 0x1bc))(param_1[-1]);
                  uVar4 = FUN_006a62f1(uVar4);
                  (**(code **)(iVar2 + 0xfc))(uVar4);
                }
              }
            }
          }
        }
      }
    }
  }
LAB_0072aeb7:
  if ((char)param_1[0x12] != '\0') {
                    /* WARNING: Could not recover jumptable at 0x0072aec8. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    (**(code **)(param_1[-4] + 0x44))();
    return;
  }
  return;
}


