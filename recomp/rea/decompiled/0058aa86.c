// 0058aa86 FUN_0058aa86 [[0058aa86, 0058aa90]]

void __thiscall FUN_0058aa86(int param_1,undefined4 *param_2)

{
  undefined4 uVar1;
  undefined4 uVar2;
  
  uVar1 = param_2[1];
  uVar2 = param_2[2];
  *(undefined4 *)(param_1 + 0x18c) = *param_2;
  *(undefined4 *)(param_1 + 400) = uVar1;
  *(undefined4 *)(param_1 + 0x194) = uVar2;
  return;
}


