// 00711ad2 FUN_00711ad2 [[00711ad2, 00711ae4]]

float10 __fastcall FUN_00711ad2(int param_1)

{
  if (*(char *)(param_1 + 0x7c) != '\0') {
    return (float10)*(float *)(*(int *)(param_1 + 0x88) + 0x38);
  }
  return (float10)1;
}


