// 007d2159 FUN_007d2159 [[007d2159, 007d2235]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_007d2159(int *param_1,float *param_2,undefined4 param_3)

{
  float *pfVar1;
  int iVar2;
  int *piVar3;
  undefined4 uStack_1c;
  undefined4 uStack_18;
  undefined4 uStack_14;
  float fStack_10;
  float fStack_c;
  float fStack_8;
  
  if ((char)param_1[3] != '\0') {
    iVar2 = (**(code **)(*param_1 + 0x2c))();
    if ((iVar2 == 0) || ((char)param_1[0x4f] == '\0')) {
      (**(code **)(*param_1 + 0x7c))(param_3);
      pfVar1 = (float *)param_1[0x48];
      fStack_10 = -*pfVar1;
      fStack_c = -pfVar1[1];
      fStack_8 = -pfVar1[2];
      (**(code **)(*param_1 + 0x34))();
      FUN_004f8292(&fStack_10,&fStack_10);
      fStack_10 = *param_2 + fStack_10;
      fStack_c = param_2[1] + fStack_c;
      fStack_8 = param_2[2] + fStack_8;
      uStack_1c = 0;
      uStack_18 = 0;
      uStack_14 = 0;
      FUN_006cbcd1(&fStack_10,param_3);
      (**(code **)(*param_1 + 0x1d4))(&uStack_1c);
      if (*_DAT_0112e400 != 0) {
        (**(code **)(*param_1 + 0x40))();
        (**(code **)(*param_1 + 0x40))();
      }
    }
    else {
      piVar3 = (int *)(**(code **)(*param_1 + 0x2c))();
      (**(code **)(*piVar3 + 0xa4))(param_2,param_3);
    }
  }
  return;
}


