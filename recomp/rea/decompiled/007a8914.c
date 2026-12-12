// 007a8914 FUN_007a8914 [[007a82fa, 007a83c6] [007a8914, 007a8934]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_007a8914(int *param_1)

{
  param_1[0xae] = 0;
  param_1[0xaf] = 0;
  param_1[0xad] = 0;
  param_1[0xb0] = 0;
  param_1[0xa7] = _DAT_00d2b170;
  param_1[0x98] = 0;
  param_1[0x99] = 0;
  param_1[0x9a] = 0;
  param_1[0x9f] = 0;
  param_1[0x9b] = 0;
  param_1[0x9c] = 0;
  *(undefined1 *)(param_1 + 0x97) = 0;
  param_1[0x9d] = 0;
  *(undefined1 *)((int)param_1 + 0x25d) = 0;
  param_1[0x9e] = 0;
  param_1[0xa4] = 1;
  param_1[0xa3] = 0;
  *(undefined1 *)(param_1 + 0xa1) = 0;
  param_1[0xa0] = 0;
  param_1[0xa2] = 0;
  param_1[0xa5] = 0;
  param_1[0xa6] = 0;
  param_1[0xab] = 0;
  param_1[0xa9] = 0;
  *(undefined1 *)(param_1 + 0xac) = 0;
  FUN_008793de(0,1,0);
  FUN_007a81b3();
  *(undefined1 *)((int)param_1 + 0x20d) = 1;
  (**(code **)(*param_1 + 0x54))(0,0x800);
  if ((int *)param_1[0x22] != (int *)0x0) {
    (**(code **)(*(int *)param_1[0x22] + 0x40))(0);
  }
  return;
}


