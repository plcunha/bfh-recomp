// 007d3dd5 FUN_007d3dd5 [[007d3dd5, 007d3dec]]

int __fastcall FUN_007d3dd5(int param_1)

{
  int iVar1;
  
  if (*(char *)(param_1 + 0x114) != '\0') {
                    /* WARNING: Could not recover jumptable at 0x007d3de3. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    iVar1 = (**(code **)(**(int **)(param_1 + 0x10) + 0x78))();
    return iVar1;
  }
  return param_1 + 0xd4;
}


