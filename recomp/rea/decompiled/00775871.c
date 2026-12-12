// 00775871 FUN_00775871 [[00775871, 00775878]]

int __fastcall FUN_00775871(int param_1)

{
  *(int *)(param_1 + 4) = *(int *)(param_1 + 4) + -1;
  if (*(int *)(param_1 + 4) == 0) {
                    /* WARNING: Subroutine does not return */
    _bf_free_memory_hfe_dice__YAXPAX_Z(param_1 + -0x18);
  }
  return *(int *)(param_1 + 4);
}


