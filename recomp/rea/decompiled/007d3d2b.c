// 007d3d2b FUN_007d3d2b [[007d3d2b, 007d3d35]]

void __thiscall FUN_007d3d2b(int param_1,undefined4 *param_2)

{
  undefined4 uVar1;
  undefined4 uVar2;
  
  uVar1 = param_2[1];
  uVar2 = param_2[2];
  *(undefined4 *)(param_1 + 0x104) = *param_2;
  *(undefined4 *)(param_1 + 0x108) = uVar1;
  *(undefined4 *)(param_1 + 0x10c) = uVar2;
  return;
}


