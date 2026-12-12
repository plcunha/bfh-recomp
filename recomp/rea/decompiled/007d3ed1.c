// 007d3ed1 FUN_007d3ed1 [[007d3ed1, 007d3f57]]

void __fastcall FUN_007d3ed1(int param_1)

{
  undefined4 uVar1;
  float fStack_14;
  float fStack_10;
  float fStack_c;
  float fStack_8;
  
  if (*(char *)(param_1 + 0xc) != '\0') {
    fStack_8 = (float)*(int *)(param_1 + 0xd0);
    fStack_14 = *(float *)(param_1 + 0xc4) * fStack_8;
    fStack_10 = *(float *)(param_1 + 200) * fStack_8;
    fStack_c = *(float *)(param_1 + 0xcc) * fStack_8;
    uVar1 = FUN_0065b1f5(&fStack_14,(float)(*(int *)(param_1 + 0xd0) + 1));
    FUN_004128d2(uVar1);
    *(int *)(param_1 + 0xd0) = *(int *)(param_1 + 0xd0) + 1;
  }
  return;
}


