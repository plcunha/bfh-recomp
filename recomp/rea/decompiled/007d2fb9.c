// 007d2fb9 FUN_007d2fb9 [[007d2fb9, 007d30cb]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_007d2fb9(int *param_1,float *param_2,undefined4 param_3)

{
  float *pfVar1;
  int iVar2;
  int *piVar3;
  float fStack_10;
  float fStack_c;
  float fStack_8;
  
  if ((char)param_1[3] != '\0') {
    iVar2 = (**(code **)(*param_1 + 0x2c))();
    if ((iVar2 == 0) || ((char)param_1[0x4f] == '\0')) {
      FUN_00487dee(param_3);
      FUN_006d1dd6(_DAT_00e537d8);
      pfVar1 = (float *)param_1[0x48];
      fStack_10 = -*pfVar1;
      fStack_c = -pfVar1[1];
      fStack_8 = -pfVar1[2];
      (**(code **)(*param_1 + 0x34))();
      FUN_004f8292(&fStack_10,&fStack_10);
      fStack_10 = *param_2 + fStack_10;
      fStack_c = param_2[1] + fStack_c;
      fStack_8 = param_2[2] + fStack_8;
      FUN_006cbcd1(&fStack_10,param_3);
      param_1[0x35] = (int)((float)param_1[0x35] + 0.0);
      param_1[0x36] = (int)((float)param_1[0x36] + 0.0);
      param_1[0x37] = (int)((float)param_1[0x37] + 0.0);
      FUN_006d1dd6(_DAT_00e537d8);
      if (*_DAT_0112e408 != 0) {
        (**(code **)(*param_1 + 0x40))();
        (**(code **)(*param_1 + 0x40))();
      }
    }
    else {
      piVar3 = (int *)(**(code **)(*param_1 + 0x2c))();
      (**(code **)(*piVar3 + 0xd4))(param_2,param_3);
    }
  }
  return;
}


