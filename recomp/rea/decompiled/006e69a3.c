// 006e69a3 FUN_006e69a3 [[006e69a3, 006e69d5] [006e69d9, 006e69ed]]

void FUN_006e69a3(int *param_1)

{
  undefined4 uVar1;
  
  if (param_1 == (int *)0x0) {
    param_1 = (int *)0x0;
    FUN_0050163c(&param_1);
  }
  else {
    uVar1 = (**(code **)(*param_1 + 0x18))(&param_1);
    FUN_0050163c(uVar1);
    if ((param_1 != (int *)0x0) && (*param_1 = *param_1 + -1, *param_1 == 0)) {
                    /* WARNING: Subroutine does not return */
      _bf_free_memory_hfe_dice__YAXPAX_Z(param_1);
    }
  }
  return;
}


