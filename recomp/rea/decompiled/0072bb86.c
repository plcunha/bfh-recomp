// 0072bb86 FUN_0072bb86 [[0072bb86, 0072bc1d]]

void __fastcall FUN_0072bb86(int *param_1)

{
  undefined4 *puVar1;
  int iVar2;
  char cVar3;
  int *piVar4;
  int iVar5;
  undefined4 uVar6;
  int iVar7;
  int *piStack_8;
  
  piStack_8 = param_1;
  piVar4 = (int *)FUN_006eeef3();
  if ((piVar4 == (int *)0x0) || (cVar3 = (**(code **)(*piVar4 + 0x3f0))(), cVar3 != '\0')) {
    piVar4 = (int *)param_1[2];
    iVar5 = (**(code **)(*param_1 + 0xe8))();
    if (*piVar4 != iVar5) {
      puVar1 = (undefined4 *)param_1[2];
      uVar6 = (**(code **)(*param_1 + 0xe8))();
      *puVar1 = uVar6;
    }
    iVar5 = param_1[3];
    iVar2 = param_1[2];
    iVar7 = (**(code **)(*param_1 + 0xec))();
    if (iVar5 - iVar2 >> 2 != iVar7) {
      iVar5 = param_1[3];
      iVar2 = param_1[2];
      iVar7 = (**(code **)(*param_1 + 0xec))();
      iVar7 = iVar7 - (iVar5 - iVar2 >> 2);
      if (0 < iVar7) {
        do {
          piStack_8 = (int *)(**(code **)(*param_1 + 0xe8))();
          FUN_00452620(&piStack_8);
          iVar7 = iVar7 + -1;
        } while (iVar7 != 0);
      }
    }
  }
  return;
}


