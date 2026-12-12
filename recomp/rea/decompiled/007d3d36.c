// 007d3d36 FUN_007d3d36 [[007d3d36, 007d3d40]]

void __thiscall FUN_007d3d36(int param_1,undefined4 *param_2)

{
  undefined4 uVar1;
  undefined4 uVar2;
  
  uVar1 = param_2[1];
  uVar2 = param_2[2];
  *(undefined4 *)(param_1 + 0x110) = *param_2;
  *(undefined4 *)(param_1 + 0x114) = uVar1;
  *(undefined4 *)(param_1 + 0x118) = uVar2;
  return;
}


