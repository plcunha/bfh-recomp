// 0092b8d3 FUN_0092b8d3 [[0092b8d3, 0092b90d]]

int __fastcall FUN_0092b8d3(int param_1)

{
  undefined4 uVar1;
  
  if ((*(uint *)(param_1 + 0x14) & 0x88000) == 0x80000) {
    uVar1 = (**(code **)(**(int **)(param_1 + 0x34) + 0x78))();
    FUN_008500ca(*(undefined4 *)(param_1 + 0xf4),uVar1);
  }
  *(uint *)(param_1 + 0x14) = *(uint *)(param_1 + 0x14) & 0xfff7ffff;
  return param_1 + 0xb0;
}


