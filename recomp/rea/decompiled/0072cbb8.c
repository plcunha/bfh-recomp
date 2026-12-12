// 0072cbb8 FUN_0072cbb8 [[0072cbb8, 0072cbdc] [0072cbde, 0072cbe3]]

undefined4 * __thiscall FUN_0072cbb8(undefined4 *param_1,byte param_2)

{
  undefined4 *puVar1;
  
  puVar1 = param_1 + -4;
  *param_1 = &UNK_00e1623c;
  *puVar1 = &UNK_00e09eac;
  if ((param_2 & 1) != 0) {
                    /* WARNING: Subroutine does not return */
    _bf_free_memory_hfe_dice__YAXPAX_Z(puVar1);
  }
  return puVar1;
}


