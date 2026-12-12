// 00775851 FUN_00775851 [[00775851, 00775858]]

int __fastcall FUN_00775851(int param_1)

{
  *(int *)(param_1 + 0x18) = *(int *)(param_1 + 0x18) + -1;
  if (*(int *)(param_1 + 0x18) == 0) {
                    /* WARNING: Subroutine does not return */
    _bf_free_memory_hfe_dice__YAXPAX_Z(param_1 + -4);
  }
  return *(int *)(param_1 + 0x18);
}


