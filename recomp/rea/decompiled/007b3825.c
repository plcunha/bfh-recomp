// 007b3825 FUN_007b3825 [[007b3825, 007b382c]]

int __fastcall FUN_007b3825(int param_1)

{
  *(int *)(param_1 + 4) = *(int *)(param_1 + 4) + -1;
  if (*(int *)(param_1 + 4) == 0) {
                    /* WARNING: Subroutine does not return */
    _bf_free_memory_hfe_dice__YAXPAX_Z(param_1 + -4);
  }
  return *(int *)(param_1 + 4);
}


