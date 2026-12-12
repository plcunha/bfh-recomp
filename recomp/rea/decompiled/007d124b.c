// 007d124b FUN_007d124b [[007d124b, 007d1286] [007d1288, 007d1299]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_007d124b(int param_1,int *param_2)

{
  undefined4 uVar1;
  
  if ((*(char *)(param_1 + 0xc) != '\0') && (param_2 != (int *)0x0)) {
    uVar1 = (**(code **)(*param_2 + 0x18))(&param_2);
    FUN_004a4436(uVar1);
    if ((param_2 != (int *)0x0) && (*param_2 = *param_2 + -1, *param_2 == 0)) {
                    /* WARNING: Subroutine does not return */
      _bf_free_memory_hfe_dice__YAXPAX_Z(param_2);
    }
    *(undefined4 *)(param_1 + 0xa4) = *_DAT_0112e298;
  }
  return;
}


