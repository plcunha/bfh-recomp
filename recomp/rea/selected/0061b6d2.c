// 0061b6d2 FUN_0061b6d2 [[0061b6d2, 0061b73b]]

undefined4 __fastcall FUN_0061b6d2(int param_1)

{
  int *piVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  
  if (*(int *)(param_1 + 0x20) == 4) {
    uVar2 = **(undefined4 **)(param_1 + 0x24);
    uVar3 = **(undefined4 **)(param_1 + 0x28);
    uVar4 = **(undefined4 **)(param_1 + 0x2c);
    uVar5 = **(undefined4 **)(param_1 + 0x30);
    *(undefined1 *)(param_1 + 0xa0) = 0;
    piVar1 = (int *)FUN_0091cc55(uVar2,uVar3,uVar4,uVar5);
    (**(code **)(*piVar1 + 0x144))(uVar2,uVar3,uVar4,uVar5);
  }
  return 0;
}


