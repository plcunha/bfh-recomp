// 007d38d8 FUN_007d38d8 [[007d38d8, 007d3a10]]

void __thiscall FUN_007d38d8(int *param_1,undefined4 param_2,float *param_3)

{
  int iVar1;
  undefined4 uVar2;
  float *pfVar3;
  undefined1 auStack_38 [12];
  float fStack_2c;
  float fStack_28;
  float fStack_24;
  float fStack_20;
  float fStack_1c;
  float fStack_18;
  float fStack_14;
  float fStack_10;
  float fStack_c;
  float fStack_8;
  
  if ((char)param_1[3] != '\0') {
    iVar1 = (**(code **)(*param_1 + 0x2c))();
    if ((iVar1 == 0) || ((char)param_1[0x4f] == '\0')) {
      fStack_8 = (float)param_1[0x47];
      fStack_14 = (float)param_1[0x3b] * fStack_8;
      fStack_10 = (float)param_1[0x3c] * fStack_8;
      fStack_c = (float)param_1[0x3d] * fStack_8;
      fStack_20 = *param_3 + fStack_14;
      fStack_1c = param_3[1] + fStack_10;
      fStack_18 = param_3[2] + fStack_c;
      uVar2 = FUN_0065b1f5(&fStack_2c,(float)(param_1[0x47] + 1));
      FUN_004128d2(uVar2);
      pfVar3 = &fStack_2c;
      (**(code **)(*param_1 + 0x40))(pfVar3,param_2);
      FUN_00492e69(pfVar3,param_2);
      fStack_14 = 0.0;
      fStack_10 = 0.0;
      fStack_c = 0.0;
      FUN_006cbcd1(&fStack_2c,param_3);
      fStack_8 = (float)param_1[0x47];
      fStack_18 = (float)(int)fStack_8;
      fStack_20 = (float)param_1[0x3e] * fStack_18;
      fStack_1c = (float)param_1[0x3f] * fStack_18;
      fStack_18 = (float)param_1[0x40] * fStack_18;
      fStack_2c = fStack_20 + fStack_14;
      fStack_28 = fStack_1c + fStack_10;
      fStack_24 = fStack_18 + fStack_c;
      uVar2 = FUN_0065b1f5(auStack_38,(float)((int)fStack_8 + 1));
      FUN_004128d2(uVar2);
      param_1[0x47] = param_1[0x47] + 1;
    }
  }
  return;
}


