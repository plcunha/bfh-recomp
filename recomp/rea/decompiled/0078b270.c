// 0078b270 FUN_0078b270 [[0078b270, 0078b2a3]]

/* WARNING: Function: __EH_epilog3 replaced with injection: EH_epilog3 */

void FUN_0078b270(void)

{
  int unaff_EBP;
  
  FUN_008adf27(0);
  *(undefined4 *)(unaff_EBP + -4) = 0;
  FUN_006716a3(unaff_EBP + 8);
  *(undefined4 *)(unaff_EBP + -4) = 0xffffffff;
  if (*(int **)(unaff_EBP + 8) != (int *)0x0) {
    (**(code **)(**(int **)(unaff_EBP + 8) + 8))();
  }
  return;
}


