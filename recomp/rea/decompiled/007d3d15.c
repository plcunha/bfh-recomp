// 007d3d15 FUN_007d3d15 [[007d3d15, 007d3d1f]]

void __thiscall FUN_007d3d15(int param_1,undefined4 *param_2)

{
  undefined4 uVar1;
  undefined4 uVar2;
  
  uVar1 = param_2[1];
  uVar2 = param_2[2];
  *(undefined4 *)(param_1 + 0x124) = *param_2;
  *(undefined4 *)(param_1 + 0x128) = uVar1;
  *(undefined4 *)(param_1 + 300) = uVar2;
  return;
}


