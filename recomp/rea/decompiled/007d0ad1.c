// 007d0ad1 FUN_007d0ad1 [[007d0ad1, 007d0af3]]

int * __fastcall FUN_007d0ad1(int *param_1)

{
  char cVar1;
  int *piVar2;
  
  if ((char)param_1[3] != '\0') {
    cVar1 = (**(code **)(*param_1 + 0x14c))();
    if (cVar1 == '\0') {
      return param_1 + 0x2a;
    }
  }
  piVar2 = (int *)FUN_0084f4ff();
  return piVar2;
}


