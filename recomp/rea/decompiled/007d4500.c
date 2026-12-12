// 007d4500 FUN_007d4500 [[007d4500, 007d4535] [007d4539, 007d4550]]

void FUN_007d4500(int *param_1)

{
  undefined4 uVar1;
  
  if (param_1 == (int *)0x0) {
    param_1 = (int *)0x0;
    FUN_004a4436(&param_1);
  }
  else {
    uVar1 = (**(code **)(*param_1 + 0x18))(&param_1);
    FUN_004a4436(uVar1);
    if ((param_1 != (int *)0x0) && (*param_1 = *param_1 + -1, *param_1 == 0)) {
                    /* WARNING: Subroutine does not return */
      _bf_free_memory_hfe_dice__YAXPAX_Z(param_1);
    }
  }
  return;
}


