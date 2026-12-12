// 007b380f FUN_007b380f [[007b380f, 007b381f] [007b3821, 007b3824]]

int __fastcall FUN_007b380f(int param_1)

{
  *(int *)(param_1 + 8) = *(int *)(param_1 + 8) + -1;
  if (*(int *)(param_1 + 8) == 0) {
                    /* WARNING: Subroutine does not return */
    _bf_free_memory_hfe_dice__YAXPAX_Z(param_1);
  }
  return *(int *)(param_1 + 8);
}


