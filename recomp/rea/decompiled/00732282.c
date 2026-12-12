// 00732282 FUN_00732282 [[00732282, 0073229b]]

undefined4 FUN_00732282(int param_1)

{
  uint uVar1;
  
  uVar1 = *(ushort *)(param_1 + 0x400) + 1;
  return CONCAT31((int3)(uVar1 >> 8),'\x01' - (0x200 < uVar1));
}


