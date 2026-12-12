// 007d1a90 FUN_007d1a90 [[007d1a90, 007d1aa7]]

int __fastcall FUN_007d1a90(int param_1)

{
  int iVar1;
  
  if (*(char *)(param_1 + 0x234) != '\0') {
                    /* WARNING: Could not recover jumptable at 0x007d1a9e. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    iVar1 = (**(code **)(**(int **)(param_1 + 0x10) + 0x78))();
    return iVar1;
  }
  return param_1 + 500;
}


