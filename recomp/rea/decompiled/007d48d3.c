// 007d48d3 FUN_007d48d3 [[007d48d3, 007d49cf]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 __thiscall FUN_007d48d3(int *param_1,float param_2,undefined4 *param_3)

{
  char cVar1;
  undefined4 uVar2;
  float10 fVar3;
  undefined4 uStack_40;
  undefined4 uStack_3c;
  undefined4 uStack_38;
  undefined4 uStack_34;
  undefined4 uStack_30;
  undefined4 uStack_2c;
  undefined4 uStack_28;
  undefined4 uStack_24;
  undefined4 uStack_20;
  undefined4 uStack_1c;
  undefined4 uStack_18;
  undefined4 uStack_14;
  undefined4 uStack_10;
  undefined4 uStack_c;
  float fStack_8;
  
  fStack_8 = param_2 / (float)_DAT_00d784c8;
  fVar3 = (float10)FUN_007d1a33(fStack_8);
  fStack_8 = (float)((float10)1 - fVar3);
  uStack_20 = 0;
  uStack_1c = 0;
  uStack_18 = 0;
  uStack_14 = 0;
  uStack_10 = 0;
  uStack_c = 0;
  uStack_34 = 0x3f800000;
  uStack_24 = 0x3f800000;
  uStack_40 = 0;
  uStack_3c = 0;
  uStack_38 = 0;
  uStack_30 = 0;
  uStack_2c = 0;
  uStack_28 = 0;
  cVar1 = FUN_007d423f(param_2,&uStack_40,&uStack_30,&uStack_20,&uStack_14,param_3);
  if (cVar1 == '\0') {
    if (param_3 != (undefined4 *)0x0) {
      *param_3 = 0xffffffff;
    }
    uVar2 = (**(code **)(*param_1 + 0x34))();
  }
  else {
    FUN_0084f8bb(&uStack_40,&uStack_30,fStack_8);
    if ((_DAT_011d8fb8 & 1) == 0) {
      _DAT_011d8fb8 = _DAT_011d8fb8 | 1;
      FUN_00469c37();
    }
    FUN_0084f7ab(0x11d8f78);
    FUN_00488a41(&uStack_20,&uStack_14,fStack_8);
    uVar2 = 0x11d8f78;
  }
  return uVar2;
}


