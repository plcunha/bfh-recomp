// 007d2073 FUN_007d2073 [[007d2073, 007d2158]]

void __thiscall FUN_007d2073(int *param_1,float *param_2,undefined4 param_3)

{
  int iVar1;
  int *piVar2;
  float *pfVar3;
  undefined4 uStack_28;
  undefined4 uStack_24;
  undefined4 uStack_20;
  float fStack_1c;
  float fStack_18;
  float fStack_14;
  float fStack_10;
  float fStack_c;
  float fStack_8;
  
  if ((char)param_1[3] != '\0') {
    iVar1 = (**(code **)(*param_1 + 0x2c))();
    if ((iVar1 == 0) || ((char)param_1[0x4f] == '\0')) {
      (**(code **)(*param_1 + 0x7c))(param_3);
      pfVar3 = (float *)param_1[0x48];
      fStack_10 = -*pfVar3;
      fStack_c = -pfVar3[1];
      fStack_8 = -pfVar3[2];
      (**(code **)(*param_1 + 0x34))();
      FUN_004f8292(&fStack_10,&fStack_10);
      pfVar3 = (float *)(**(code **)(*param_1 + 0x40))();
      fStack_1c = *param_2 - *pfVar3;
      fStack_18 = param_2[1] - pfVar3[1];
      fStack_14 = param_2[2] - pfVar3[2];
      fStack_10 = fStack_1c + fStack_10;
      fStack_c = fStack_18 + fStack_c;
      fStack_8 = fStack_14 + fStack_8;
      uStack_28 = 0;
      uStack_24 = 0;
      uStack_20 = 0;
      FUN_006cbcd1(&fStack_10,param_3);
      (**(code **)(*param_1 + 0x1d4))(&uStack_28);
    }
    else {
      piVar2 = (int *)(**(code **)(*param_1 + 0x2c))();
      (**(code **)(*piVar2 + 0xa0))(param_2,param_3);
    }
  }
  return;
}


