// 0061ad39 FUN_0061ad39 [[0061ad39, 0061adc0]]

undefined4 __fastcall FUN_0061ad39(int param_1)

{
  int *piVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  undefined4 uVar6;
  undefined4 uVar7;
  
  if (*(int *)(param_1 + 0x20) == 6) {
    uVar2 = **(undefined4 **)(param_1 + 0x24);
    uVar3 = **(undefined4 **)(param_1 + 0x28);
    uVar4 = **(undefined4 **)(param_1 + 0x2c);
    uVar5 = **(undefined4 **)(param_1 + 0x30);
    uVar6 = **(undefined4 **)(param_1 + 0x34);
    uVar7 = **(undefined4 **)(param_1 + 0x38);
    *(undefined1 *)(param_1 + 0xa0) = 0;
    piVar1 = (int *)FUN_0091cc55(uVar2,uVar3,uVar4,uVar5,uVar6,uVar7);
    (**(code **)(*piVar1 + 0x100))(uVar2,uVar3,uVar4,uVar5,uVar6,uVar7);
  }
  return 0;
}


