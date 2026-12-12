// 0077583b FUN_0077583b [[0077583b, 0077584b] [0077584d, 00775850]]

int __fastcall FUN_0077583b(int param_1)

{
  *(int *)(param_1 + 0x1c) = *(int *)(param_1 + 0x1c) + -1;
  if (*(int *)(param_1 + 0x1c) == 0) {
                    /* WARNING: Subroutine does not return */
    _bf_free_memory_hfe_dice__YAXPAX_Z(param_1);
  }
  return *(int *)(param_1 + 0x1c);
}


