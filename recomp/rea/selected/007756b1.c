// 007756b1 FUN_007756b1 [[007756b1, 007756c7]]

void __fastcall FUN_007756b1(int param_1)

{
  float10 fVar1;
  
  if (*(char *)(param_1 + 0xc) == '\0') {
    fVar1 = (float10)FUN_00864982();
    *(float *)(param_1 + 0x10) = (float)fVar1;
    *(undefined1 *)(param_1 + 0xc) = 1;
  }
  return;
}


