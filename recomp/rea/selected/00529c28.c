// 00529c28 FUN_00529c28 [[00529c28, 00529c92]]

float * __fastcall FUN_00529c28(int param_1)

{
  undefined4 uVar1;
  int *piVar2;
  float *pfVar3;
  float10 fVar4;
  
  if (*(int *)(param_1 + 0x20) == 0) {
    *(undefined1 *)(param_1 + 0xa0) = 1;
    piVar2 = (int *)FUN_0092ae43();
    pfVar3 = (float *)(param_1 + 0xa4);
    fVar4 = (float10)(**(code **)(*piVar2 + 0x220))();
    *pfVar3 = (float)fVar4;
  }
  else {
    if (*(int *)(param_1 + 0x20) == 1) {
      uVar1 = **(undefined4 **)(param_1 + 0x24);
      *(undefined1 *)(param_1 + 0xa0) = 0;
      piVar2 = (int *)FUN_0092ae43();
      (**(code **)(*piVar2 + 0x19c))(uVar1);
    }
    pfVar3 = (float *)0x0;
  }
  return pfVar3;
}


